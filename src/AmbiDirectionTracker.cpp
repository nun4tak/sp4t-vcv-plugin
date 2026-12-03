#include "AmbiDirectionTracker.hpp"

#include "AmbiAnalysis.hpp"

#include <algorithm>
#include <cmath>

#include "saf.h"


namespace sp4t {

static_assert(AmbiDirectionTracker::MAX_NUM_SH == ChannelBiquad::LANE * ChannelBiquad::NUM_LANES,
              "the filters carry one state per channel of the whole signal");


namespace {

/** How much louder than the sector in force another one has to be to take it
 * over, as a power ratio (1.5 dB): without it two sources of about the same
 * level would make the estimate flicker between them. */
const float SECTOR_HYSTERESIS = 1.4125f;

} // namespace


AmbiDirectionTracker::AmbiDirectionTracker() {
	// One sector matrix per analysis order, so that the audio thread only ever
	// picks a table. Each has 4 rows per sector: the sector pattern, then the
	// three dipoles that are the pattern times x, y and z.
	for (int n = 1; n <= MAX_ORDER; n++) {
		int sectors = n * n;
		int channels = (n + 1) * (n + 1);
		std::vector<float>& coeffs = sectorCoeffs[n - 1];
		coeffs.assign((size_t) 4 * sectors * channels, 0.f);

		if (n == 1) {
			// The whole field is the one sector: the omnidirectional channel and
			// the three dipoles of the input itself, which is what `sldoa` does
			// at first order. Written as a matrix like the others so that there
			// is one code path, and one place where the ACN order of the dipoles
			// (y, z, x) is turned into x, y, z.
			coeffs[0 * channels + 0] = 1.f;
			coeffs[1 * channels + 3] = SN3D_DIPOLE; // x
			coeffs[2 * channels + 1] = SN3D_DIPOLE; // y
			coeffs[3 * channels + 2] = SN3D_DIPOLE; // z
			continue;
		}

		// Sector directions: SAF's spherical covering of the sphere by as many
		// points as there are sectors, as `sldoa` uses.
		std::vector<float> dirs(__HANDLES_SphCovering_dirs_deg[sectors - 1],
		                        __HANDLES_SphCovering_dirs_deg[sectors - 1] + 2 * sectors);

		// Patterns of order n - 1, whose product with a dipole is of order n:
		// the analysis reads exactly the channels the input carries.
		int sectorOrder = n - 1;
		std::vector<float_complex> velocity((size_t) (sectorOrder + 2) * (sectorOrder + 2) * (sectorOrder + 1)
		                                    * (sectorOrder + 1) * 3);
		computeVelCoeffsMtx(sectorOrder, velocity.data());
		computeSectorCoeffsEP(sectorOrder, velocity.data(), SECTOR_PATTERN_MAXRE, dirs.data(), sectors, coeffs.data());
	}

	setSampleRate(sampleRate);
}


void AmbiDirectionTracker::setSampleRate(float newSampleRate) {
	if (!(newSampleRate > 0.f))
		return;
	sampleRate = newSampleRate;
	updateAlpha();
	updateFilters();
}


void AmbiDirectionTracker::setInputOrder(int newOrder) {
	newOrder = std::min(std::max(newOrder, 1), (int) MAX_ORDER);
	if (newOrder == inputOrder)
		return;
	inputOrder = newOrder;
	setOrder(order);
}


void AmbiDirectionTracker::setOrder(int newOrder) {
	order = std::max(newOrder, 0);
	// Nothing to analyse above the order of the input.
	int newAnalysisOrder = order > 0 ? std::min(order, inputOrder) : inputOrder;
	if (newAnalysisOrder == analysisOrder)
		return;
	analysisOrder = newAnalysisOrder;
	numSH = (analysisOrder + 1) * (analysisOrder + 1);
	numSectors = analysisOrder * analysisOrder;
	// The sectors of one order mean nothing to another, so the averages cannot
	// carry over. The direction is kept: it is what the outputs hold.
	sector = 0;
	std::fill(energy, energy + MAX_NUM_SECTORS, 0.f);
	std::fill(intensityVector, intensityVector + MAX_NUM_SECTORS, Vector3{0.f, 0.f, 0.f});
	intensity = 0.f;
	tracking = false;
}


void AmbiDirectionTracker::setAnalysisTime(float seconds) {
	seconds = std::max(seconds, 1e-4f);
	if (seconds == analysisTime)
		return;
	analysisTime = seconds;
	updateAlpha();
}


void AmbiDirectionTracker::setBand(float newHighpassHz, float newLowpassHz) {
	newHighpassHz = std::max(newHighpassHz, 0.f);
	newLowpassHz = std::max(newLowpassHz, 0.f);
	if (newHighpassHz == highpassHz && newLowpassHz == lowpassHz)
		return;
	highpassHz = newHighpassHz;
	lowpassHz = newLowpassHz;
	updateFilters();
}


void AmbiDirectionTracker::updateAlpha() {
	alpha = 1.f - std::exp(-1.f / (analysisTime * sampleRate));
}


void AmbiDirectionTracker::updateFilters() {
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


void AmbiDirectionTracker::reset() {
	std::fill(energy, energy + MAX_NUM_SECTORS, 0.f);
	std::fill(intensityVector, intensityVector + MAX_NUM_SECTORS, Vector3{0.f, 0.f, 0.f});
	highpass.clear();
	lowpass.clear();
	samplesUntilEstimate = 0;
	sector = 0;
	direction = {1.f, 0.f, 0.f};
	intensity = 0.f;
	tracking = false;
}


void AmbiDirectionTracker::process(const float* in) {
	// Four channels at a time, the lanes above the order of the analysis
	// reading the zeros the caller leaves there. SN3D to N3D first, so that the
	// sector coefficients are the N3D ones SAF computes.
	int lanes = (numSH + LANE - 1) / LANE;
	float channel[MAX_NUM_SH];
	for (int l = 0; l < lanes; l++) {
		float_4 x = float_4::load(in + LANE * l) * float_4::load(N3D_SCALE + LANE * l);
		if (filtering)
			x = lowpass.process(l, highpass.process(l, x));
		x.store(channel + LANE * l);
	}

	// Beamform the four signals of each sector, and take them into the one-pole
	// averages: the energy of the sector and its intensity vector.
	const float* coeffs = sectorCoeffs[analysisOrder - 1].data();
	for (int k = 0; k < numSectors; k++) {
		const float* row = coeffs + (size_t) 4 * k * numSH;
		float s0 = dotRow(row, channel, numSH);
		float sx = dotRow(row + numSH, channel, numSH);
		float sy = dotRow(row + 2 * numSH, channel, numSH);
		float sz = dotRow(row + 3 * numSH, channel, numSH);

		energy[k] += alpha * (0.5f * (s0 * s0 + sx * sx + sy * sy + sz * sz) - energy[k]);
		Vector3& i = intensityVector[k];
		i.x += alpha * (s0 * sx - i.x);
		i.y += alpha * (s0 * sy - i.y);
		i.z += alpha * (s0 * sz - i.z);
	}

	if (--samplesUntilEstimate > 0)
		return;
	samplesUntilEstimate = CONTROL_PERIOD;
	updateEstimate();
}


void AmbiDirectionTracker::updateEstimate() {
	float total = 0.f;
	int loudest = 0;
	for (int k = 0; k < numSectors; k++) {
		total += energy[k];
		if (energy[k] > energy[loudest])
			loudest = k;
	}

	// Nothing to go on: the direction stays where it was, which is what the
	// outputs hold, and the intensity says so.
	float fade = silenceFade(total);
	if (fade <= 0.f) {
		intensity = 0.f;
		tracking = false;
		return;
	}

	// The loudest region of the field, which another one takes over only once
	// it is clearly louder.
	if (sector >= numSectors || energy[loudest] > SECTOR_HYSTERESIS * energy[sector])
		sector = loudest;

	const Vector3& i = intensityVector[sector];
	float norm = length(i);
	intensity = fade * std::min(norm / std::max(energy[sector], 1e-30f), 1.f);
	// A field whose intensity cancels out has no direction to give, so the one
	// in force is held; the intensity above already reads near zero.
	if (norm < 1e-12f) {
		tracking = false;
		return;
	}
	direction = {i.x / norm, i.y / norm, i.z / norm};
	tracking = true;
}


} // namespace sp4t
