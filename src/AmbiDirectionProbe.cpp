#include "AmbiDirectionProbe.hpp"

#include <algorithm>
#include <cmath>
#include <complex>

#include "saf.h"


namespace sp4t {

static_assert(AmbiDirectionProbe::MAX_NUM_SH == ChannelBiquad::LANE * ChannelBiquad::NUM_LANES,
              "the filters carry one state per channel of the whole signal");


namespace {

/** Number of channels of an Ambisonic signal of this order. */
int numChannels(int order) {
	return (order + 1) * (order + 1);
}

/** The real spherical harmonic basis of SAF is reached from its complex one by
 * the matrix of `complex2realSHMtx()`: a coefficient vector in the real basis
 * is conj(T) times the complex one, so the complex one is T^T times the real
 * one (T is unitary). The velocity matrices of `computeVelCoeffsMtx()` are
 * complex, so they are taken into the real basis by that pair -- which makes
 * them real, the imaginary parts of the y matrix cancelling out.
 *
 * In C++, SAF's `float_complex` is `std::complex<float>`.
 */
float_complex transposed(const std::vector<float_complex>& m, int n, int row, int col) {
	return m[(size_t) col * n + row];
}

} // namespace


AmbiDirectionProbe::AmbiDirectionProbe() {
	// The constant parts of the pickup, one table per analysis order above the
	// first, so that aiming it on the audio thread needs no SAF call and no
	// allocation. The first order needs neither: its pickup is the input
	// itself.
	for (int n = 2; n <= MAX_ORDER; n++) {
		int patternOrder = n - 1;
		int patternSH = numChannels(patternOrder);
		int velocitySH = numChannels(n);

		// A max-rE pattern of order n - 1 aimed at a direction is the weights
		// below times the real spherical harmonics of that direction, which is
		// what `rotateAxisCoeffsReal()` computes. Spread over the channels here
		// so that aiming the pickup is one multiplication per channel.
		std::vector<float> weights((size_t) patternOrder + 1);
		beamWeightsMaxEV(patternOrder, weights.data());
		std::vector<float>& pattern = patternWeights[n - 1];
		pattern.assign((size_t) patternSH, 0.f);
		for (int degree = 0, j = 0; degree <= patternOrder; degree++) {
			float weight = std::sqrt(4.f * float(M_PI) / (2.f * (float) degree + 1.f)) * weights[degree];
			for (int m = -degree; m <= degree; m++, j++)
				pattern[j] = weight;
		}

		// The three velocity rows of that pattern -- the pattern times x, y and
		// z, one order higher -- are a constant matrix times its coefficients,
		// which is what `beamWeightsVelocityPatternsReal()` applies. Taken into
		// the real spherical harmonic basis once here, rather than following the
		// target through SAF, which allocates.
		std::vector<float_complex> velocityCoeffs((size_t) velocitySH * patternSH * 3);
		computeVelCoeffsMtx(patternOrder, velocityCoeffs.data());
		std::vector<float_complex> patternBasis((size_t) patternSH * patternSH);
		std::vector<float_complex> velocityBasis((size_t) velocitySH * velocitySH);
		complex2realSHMtx(patternOrder, patternBasis.data());
		complex2realSHMtx(n, velocityBasis.data());

		std::vector<float>& matrix = velocityMatrix[n - 1];
		matrix.assign((size_t) 3 * velocitySH * patternSH, 0.f);
		std::vector<float_complex> product((size_t) velocitySH * patternSH);
		for (int axis = 0; axis < 3; axis++) {
			for (int k = 0; k < velocitySH; k++) {
				for (int j = 0; j < patternSH; j++) {
					float_complex sum(0.f, 0.f);
					for (int l = 0; l < patternSH; l++)
						sum += velocityCoeffs[((size_t) k * patternSH + l) * 3 + axis]
						       * transposed(patternBasis, patternSH, l, j);
					product[(size_t) k * patternSH + j] = sum;
				}
			}
			for (int i = 0; i < velocitySH; i++) {
				for (int j = 0; j < patternSH; j++) {
					float_complex sum(0.f, 0.f);
					for (int k = 0; k < velocitySH; k++)
						sum +=
							std::conj(velocityBasis[(size_t) i * velocitySH + k]) * product[(size_t) k * patternSH + j];
					matrix[((size_t) axis * velocitySH + i) * patternSH + j] = sum.real();
				}
			}
		}
	}

	updateRows();
	setSampleRate(sampleRate);
}


void AmbiDirectionProbe::setSampleRate(float newSampleRate) {
	if (!(newSampleRate > 0.f))
		return;
	sampleRate = newSampleRate;
	updateAlpha();
	updateFilters();
}


void AmbiDirectionProbe::setInputOrder(int newOrder) {
	newOrder = std::min(std::max(newOrder, 1), (int) MAX_ORDER);
	if (newOrder == inputOrder)
		return;
	inputOrder = newOrder;
	setOrder(order);
}


void AmbiDirectionProbe::setOrder(int newOrder) {
	order = std::max(newOrder, 0);
	// Nothing to analyse above the order of the input.
	int newAnalysisOrder = order > 0 ? std::min(order, inputOrder) : inputOrder;
	if (newAnalysisOrder == analysisOrder)
		return;
	analysisOrder = newAnalysisOrder;
	numSH = numChannels(analysisOrder);
	// Another order is another pickup, so the averages cannot carry over.
	clearAverages();
	updateRows();
}


void AmbiDirectionProbe::setAnalysisTime(float seconds) {
	seconds = std::max(seconds, 1e-4f);
	if (seconds == analysisTime)
		return;
	analysisTime = seconds;
	updateAlpha();
}


void AmbiDirectionProbe::setBand(float newHighpassHz, float newLowpassHz) {
	newHighpassHz = std::max(newHighpassHz, 0.f);
	newLowpassHz = std::max(newLowpassHz, 0.f);
	if (newHighpassHz == highpassHz && newLowpassHz == lowpassHz)
		return;
	highpassHz = newHighpassHz;
	lowpassHz = newLowpassHz;
	updateFilters();
}


void AmbiDirectionProbe::setTarget(const Vector3& newTarget) {
	if (newTarget.x == target.x && newTarget.y == target.y && newTarget.z == target.z)
		return;
	target = newTarget;
	updateRows();
}


void AmbiDirectionProbe::updateAlpha() {
	alpha = 1.f - std::exp(-1.f / (analysisTime * sampleRate));
}


void AmbiDirectionProbe::updateFilters() {
	filtering = highpassHz > 0.f || lowpassHz > 0.f;
	if (highpassHz > 0.f)
		highpass.setParameters(true, highpassHz / sampleRate);
	else
		highpass = ChannelBiquad();
	if (lowpassHz > 0.f)
		lowpass.setParameters(false, lowpassHz / sampleRate);
	else
		lowpass = ChannelBiquad();
}


void AmbiDirectionProbe::updateRows() {
	for (int row = 0; row < 4; row++)
		std::fill(rows[row], rows[row] + MAX_NUM_SH, 0.f);

	if (analysisOrder == 1) {
		// The pickup is omnidirectional, i.e. the whole field: the
		// omnidirectional channel and the three dipoles of the input itself,
		// wherever the target points. Written as rows like the steered ones so
		// that there is one code path, and one place where the ACN order of the
		// dipoles (y, z, x) is turned into x, y, z.
		rows[0][0] = 1.f;
		rows[1][3] = SN3D_DIPOLE; // x
		rows[2][1] = SN3D_DIPOLE; // y
		rows[3][2] = SN3D_DIPOLE; // z
		return;
	}

	// The max-rE pattern of order N - 1 aimed at the target, then its three
	// velocity rows of order N.
	int patternSH = numChannels(analysisOrder - 1);
	Direction d = vectorToDirection(target);
	float dirDeg[2] = {d.azimuth, d.elevation};
	float sh[MAX_NUM_SH];
	getRSH_recur(analysisOrder - 1, dirDeg, 1, sh);

	const std::vector<float>& pattern = patternWeights[analysisOrder - 1];
	for (int j = 0; j < patternSH; j++)
		rows[0][j] = pattern[j] * sh[j];

	const float* matrix = velocityMatrix[analysisOrder - 1].data();
	for (int axis = 0; axis < 3; axis++)
		for (int i = 0; i < numSH; i++)
			rows[axis + 1][i] = dotRow(matrix + ((size_t) axis * numSH + i) * patternSH, rows[0], patternSH);
}


void AmbiDirectionProbe::clearAverages() {
	energy = 0.f;
	intensity = {0.f, 0.f, 0.f};
	directToTotal = 0.f;
	alignment = 0.f;
	flow = {0.f, 0.f, 0.f};
	measuring = false;
}


void AmbiDirectionProbe::reset() {
	clearAverages();
	highpass.clear();
	lowpass.clear();
	samplesUntilMeasurement = 0;
}


void AmbiDirectionProbe::process(const float* in) {
	// Four channels at a time, the lanes above the order of the analysis
	// reading the zeros the caller leaves there. SN3D to N3D first, so that the
	// pickup coefficients are the N3D ones SAF computes.
	int lanes = (numSH + LANE - 1) / LANE;
	float channel[MAX_NUM_SH];
	for (int l = 0; l < lanes; l++) {
		float_4 x = float_4::load(in + LANE * l) * float_4::load(N3D_SCALE + LANE * l);
		if (filtering)
			x = lowpass.process(l, highpass.process(l, x));
		x.store(channel + LANE * l);
	}

	// The four signals of the pickup, into the one-pole averages: its energy
	// and its intensity vector.
	float s = dotRow(rows[0], channel, numSH);
	float vx = dotRow(rows[1], channel, numSH);
	float vy = dotRow(rows[2], channel, numSH);
	float vz = dotRow(rows[3], channel, numSH);

	energy += alpha * (0.5f * (s * s + vx * vx + vy * vy + vz * vz) - energy);
	intensity.x += alpha * (s * vx - intensity.x);
	intensity.y += alpha * (s * vy - intensity.y);
	intensity.z += alpha * (s * vz - intensity.z);

	if (--samplesUntilMeasurement > 0)
		return;
	samplesUntilMeasurement = CONTROL_PERIOD;
	updateMeasurement();
}


void AmbiDirectionProbe::updateMeasurement() {
	// Nothing to measure: both measurements read 0, which is also where the
	// outputs go, and there is no flow to draw.
	float fade = silenceFade(energy);
	if (fade <= 0.f) {
		directToTotal = 0.f;
		alignment = 0.f;
		flow = {0.f, 0.f, 0.f};
		measuring = false;
		return;
	}

	float e = std::max(energy, 1e-30f);
	float norm = length(intensity);
	directToTotal = fade * std::min(norm / e, 1.f);
	// Below 0 the energy flows from behind the target, which is as far off as
	// off gets.
	alignment = fade * std::min(std::max(dot(intensity, target) / e, 0.f), 1.f);

	// The direction the energy flows from, with the length the screen draws it
	// at. A field whose intensity cancels out has no direction to give, and
	// the ratios above already read near zero.
	if (norm < 1e-12f) {
		flow = {0.f, 0.f, 0.f};
		measuring = false;
		return;
	}
	float scale = directToTotal / norm;
	flow = {intensity.x * scale, intensity.y * scale, intensity.z * scale};
	measuring = true;
}


} // namespace sp4t
