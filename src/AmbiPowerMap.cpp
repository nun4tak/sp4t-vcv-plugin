#include "AmbiPowerMap.hpp"

#include "AmbiBeamformer.hpp"

#include <algorithm>
#include <cmath>

#include "saf.h"
// cblas_sgemm(): SAF pulls in whichever BLAS it was configured against.
#include "saf_externals.h"


namespace sp4t {


namespace {

/** Trace of the covariance matrix below which the field counts as silent and
 * the map is blank, in V^2: about -100 dB re 5 V. */
const float SILENCE_TRACE = 2.5e-9f;

/** Covariance snapshots per second, i.e. maps per second while the screen is
 * being drawn. */
const float SNAPSHOT_RATE = 60.f;

/** Diagonal loading of the MVDR map: r = MVDR_REG_PAR trace(C) / nSH, the
 * regularisation SAF's powermap passes to generateMVDRmap(). */
const float MVDR_REG_PAR = 8.f;

/** Floors SAF adds to the subspace maps before inverting them. */
const float MUSIC_EPSILON = 2.23e-10f;
const float MIN_NORM_EPSILON = 2.23e-9f;

/** Directions the map is computed a block at a time: the steering matrix of a
 * block and the product go through the cache together, which a matrix product
 * over all 16,471 of them at once does not. */
const int GRID_BLOCK = 1024;

/** Q of a 2nd-order Butterworth section. */
const float BUTTERWORTH_Q = float(M_SQRT1_2);

/** Scale of each ACN channel from SN3D to N3D, i.e. sqrt(2n+1). */
const float N3D_SCALE[AmbiPowerMap::MAX_NUM_SH] = {
	1.f,
	1.7320508f,
	1.7320508f,
	1.7320508f,
	2.2360680f,
	2.2360680f,
	2.2360680f,
	2.2360680f,
	2.2360680f,
	2.6457513f,
	2.6457513f,
	2.6457513f,
	2.6457513f,
	2.6457513f,
	2.6457513f,
	2.6457513f,
};

/** Dot product of the first `n` values of two rows. */
float dot(const float* a, const float* b, int n) {
	float s = 0.f;
	for (int i = 0; i < n; i++)
		s += a[i] * b[i];
	return s;
}

} // namespace


const float* powerMapGrid() {
	// getRSH() rather than getRSH_recur(): the table is built once, where SAF
	// recommends the slower and more precise of the two.
	static const std::vector<float> grid = [] {
		const int numDirs = AmbiPowerMap::GRID_SIZE;
		const int numSH = AmbiPowerMap::MAX_NUM_SH;
		std::vector<float> dirs(2 * numDirs);
		for (int e = 0; e < AmbiPowerMap::NUM_ELEVATIONS; e++) {
			for (int a = 0; a < AmbiPowerMap::NUM_AZIMUTHS; a++) {
				int i = e * AmbiPowerMap::NUM_AZIMUTHS + a;
				dirs[2 * i] = AmbiPowerMap::gridAzimuth(a);
				dirs[2 * i + 1] = AmbiPowerMap::gridElevation(e);
			}
		}
		std::vector<float> harmonics(numSH * numDirs);
		getRSH(AmbiPowerMap::MAX_ORDER, dirs.data(), numDirs, harmonics.data());

		// SAF lays the harmonics out one channel per row; one direction per row
		// is what the maps read, a direction at a time.
		std::vector<float> table(numDirs * numSH);
		for (int j = 0; j < numSH; j++) {
			for (int i = 0; i < numDirs; i++)
				table[i * numSH + j] = harmonics[j * numDirs + i];
		}
		return table;
	}();
	return grid.data();
}


void AmbiPowerMap::Biquad::clear() {
	for (int l = 0; l < NUM_LANES; l++)
		s1[l] = s2[l] = float_4::zero();
}


void AmbiPowerMap::Biquad::setParameters(bool highpass, float f) {
	f = std::min(std::max(f, 1e-5f), 0.49f);
	float w0 = 2.f * float(M_PI) * f;
	float cosW0 = std::cos(w0);
	float alpha = std::sin(w0) / (2.f * BUTTERWORTH_Q);
	float a0 = 1.f + alpha;
	if (highpass) {
		b0 = (1.f + cosW0) / 2.f / a0;
		b1 = -(1.f + cosW0) / a0;
	}
	else {
		b0 = (1.f - cosW0) / 2.f / a0;
		b1 = (1.f - cosW0) / a0;
	}
	b2 = b0;
	a1 = -2.f * cosW0 / a0;
	a2 = (1.f - alpha) / a0;
}


AmbiPowerMap::AmbiPowerMap()
	: matrix(MAX_NUM_SH * MAX_NUM_SH, 0.f),
	  eigenvectors(MAX_NUM_SH * MAX_NUM_SH, 0.f),
	  loaded(MAX_NUM_SH * MAX_NUM_SH, 0.f),
	  formA(MAX_NUM_SH * MAX_NUM_SH, 0.f),
	  formB(MAX_NUM_SH * MAX_NUM_SH, 0.f),
	  scratch(MAX_NUM_SH * MAX_NUM_SH, 0.f),
	  blockA((size_t) GRID_BLOCK * MAX_NUM_SH, 0.f),
	  blockB((size_t) GRID_BLOCK * MAX_NUM_SH, 0.f) {
	utility_sseig_create(&eigWork, MAX_NUM_SH);
	utility_sinv_create(&invWork, MAX_NUM_SH);
	// Built here rather than on the map thread, where it would stall the first
	// map of the first module of a patch.
	powerMapGrid();
	setSampleRate(sampleRate);
}


AmbiPowerMap::~AmbiPowerMap() {
	utility_sseig_destroy(&eigWork);
	utility_sinv_destroy(&invWork);
}


void AmbiPowerMap::setSampleRate(float newSampleRate) {
	if (!(newSampleRate > 0.f))
		return;
	sampleRate = newSampleRate;
	snapshotPeriod = std::max((int) std::lround(sampleRate / SNAPSHOT_RATE), 1);
	samplesUntilSnapshot = std::min(samplesUntilSnapshot, snapshotPeriod);
	updateAlpha();
	updateFilters();
}


void AmbiPowerMap::setInputOrder(int newOrder) {
	newOrder = std::min(std::max(newOrder, 1), (int) MAX_ORDER);
	if (newOrder == inputOrder)
		return;
	inputOrder = newOrder;
	setOrder(order);
}


void AmbiPowerMap::setOrder(int newOrder) {
	order = std::max(newOrder, 0);
	// Nothing to analyse above the order of the input.
	int newAnalysisOrder = order > 0 ? std::min(order, inputOrder) : inputOrder;
	if (newAnalysisOrder == analysisOrder)
		return;
	analysisOrder = newAnalysisOrder;
	numSH = (analysisOrder + 1) * (analysisOrder + 1);
	// The covariance matrix is packed to the number of channels, so it cannot
	// carry over to another order.
	reset();
}


void AmbiPowerMap::setAveragingTime(float seconds) {
	seconds = std::max(seconds, 1e-4f);
	if (seconds == averagingTime)
		return;
	averagingTime = seconds;
	updateAlpha();
}


void AmbiPowerMap::setBand(float newHighpassHz, float newLowpassHz) {
	newHighpassHz = std::max(newHighpassHz, 0.f);
	newLowpassHz = std::max(newLowpassHz, 0.f);
	if (newHighpassHz == highpassHz && newLowpassHz == lowpassHz)
		return;
	highpassHz = newHighpassHz;
	lowpassHz = newLowpassHz;
	updateFilters();
}


void AmbiPowerMap::updateAlpha() {
	alpha = 1.f - std::exp(-1.f / (averagingTime * sampleRate));
}


void AmbiPowerMap::updateFilters() {
	filtering = highpassHz > 0.f || lowpassHz > 0.f;
	if (highpassHz > 0.f)
		highpass.setParameters(true, highpassHz / sampleRate);
	else
		highpass = Biquad();
	if (lowpassHz > 0.f)
		lowpass.setParameters(false, lowpassHz / sampleRate);
	else
		lowpass = Biquad();
}


void AmbiPowerMap::reset() {
	std::fill(covariance, covariance + MAX_NUM_SH * MAX_NUM_SH, 0.f);
	highpass.clear();
	lowpass.clear();
	samplesUntilSnapshot = snapshotPeriod;
}


void AmbiPowerMap::setMethod(int newMethod) {
	method.store(std::min(std::max(newMethod, 0), (int) NUM_METHODS - 1), std::memory_order_relaxed);
}


void AmbiPowerMap::setNumSources(int newNumSources) {
	numSources.store(std::min(std::max(newNumSources, 1), (int) MAX_NUM_SOURCES), std::memory_order_relaxed);
}


void AmbiPowerMap::process(const float* in) {
	// Four channels at a time, the lanes above the order of the analysis
	// reading the zeros the caller leaves there. SN3D to N3D first, so that the
	// steering vectors of the maps are plain N3D harmonics, as in SAF.
	int lanes = (numSH + LANE - 1) / LANE;
	float_4 x[NUM_LANES];
	for (int l = 0; l < lanes; l++) {
		x[l] = float_4::load(in + LANE * l) * float_4::load(N3D_SCALE + LANE * l);
		if (filtering)
			x[l] = lowpass.process(l, highpass.process(l, x[l]));
	}

	// One-pole average of the outer product. The whole matrix is updated and
	// not just its upper triangle: the two halves are the same values, but a
	// packed triangle has no row of a fixed width to hand to the lanes, and
	// four at a time more than pays for the work done twice.
	float row[MAX_NUM_SH];
	for (int l = 0; l < lanes; l++)
		x[l].store(row + LANE * l);
	for (int i = 0; i < numSH; i++) {
		float_4 xi(row[i]);
		float* target = covariance + i * MAX_NUM_SH;
		for (int l = 0; l < lanes; l++) {
			float_4 value = float_4::load(target + LANE * l);
			value += alpha * (xi * x[l] - value);
			value.store(target + LANE * l);
		}
	}

	if (--samplesUntilSnapshot > 0)
		return;
	samplesUntilSnapshot = snapshotPeriod;

	Covariance& snap = covarianceBuffer.back();
	snap.order = analysisOrder;
	snap.numSH = numSH;
	float trace = 0.f;
	for (int i = 0; i < numSH; i++)
		trace += covariance[i * MAX_NUM_SH + i];
	snap.trace = trace;
	std::copy(covariance, covariance + numSH * MAX_NUM_SH, snap.matrix);
	covarianceBuffer.publish();
}


bool AmbiPowerMap::update() {
	const Covariance* latest = covarianceBuffer.front();
	int wantedMethod = method.load(std::memory_order_relaxed);
	int wantedSources = numSources.load(std::memory_order_relaxed);
	if (latest) {
		snapshot = *latest;
		haveSnapshot = true;
	}
	// With no audio coming in there is no new snapshot, but a method or a
	// number of sources just picked from a menu still has to show.
	else if (!haveSnapshot || (wantedMethod == mappedMethod && wantedSources == mappedNumSources))
		return false;
	mappedMethod = wantedMethod;
	mappedNumSources = wantedSources;

	MapFrame& frame = mapBuffer.back();
	frame.order = snapshot.order;
	frame.method = wantedMethod;
	frame.blank = snapshot.trace < SILENCE_TRACE;
	if (frame.blank) {
		frame.absolute = wantedMethod == METHOD_PWD || wantedMethod == METHOD_MVDR;
		frame.peak = 0.f;
		std::fill(frame.value, frame.value + GRID_SIZE, 0.f);
	}
	else
		fillMap(frame, wantedMethod, wantedSources);
	mapBuffer.publish();
	return true;
}


void AmbiPowerMap::fillMap(MapFrame& frame, int mapMethod, int sources) {
	const int n = snapshot.numSH;
	// The snapshot keeps the stride of the lanes it was accumulated in; the
	// small matrices below are packed n x n, which is what SAF's solvers take.
	float* c = matrix.data();
	for (int i = 0; i < n; i++)
		std::copy(snapshot.matrix + i * MAX_NUM_SH, snapshot.matrix + i * MAX_NUM_SH + n, c + i * n);

	// The beamformer maps are quadratic forms of the steering vector, so each of
	// them boils down to the matrix, or the pair of matrices, those run on. The
	// subspace maps are the inverse of a sum of squared projections onto a set
	// of vectors, which is not written as one quadratic form: near a peak the
	// projections very nearly cancel, and summing the n^2 terms of the form
	// instead of squaring the n of each projection loses the whole value to
	// rounding. See the comments below for how each follows from SAF's own
	// version.
	float* a = formA.data();
	float* b = formB.data();
	float* vectors = scratch.data();
	int numVectors = 0;
	bool ratio = false;
	float epsilon = 0.f;

	switch (mapMethod) {
		case METHOD_MVDR: {
			// SAF's MVDR map is the output power of the MVDR beamformer,
			// w^T C w with w = B y / (y^T B y) and B the inverse of the
			// diagonally loaded C, i.e. (y^T B C B y) / (y^T B y)^2.
			float* loadedC = loaded.data();
			std::copy(c, c + n * n, loadedC);
			float reg = MVDR_REG_PAR * snapshot.trace / (float) n;
			for (int i = 0; i < n; i++)
				loadedC[i * n + i] += reg;
			utility_sinv(invWork, loadedC, b, n);

			float* temp = vectors;
			for (int i = 0; i < n; i++) {
				for (int j = 0; j < n; j++) {
					float s = 0.f;
					for (int m = 0; m < n; m++)
						s += c[i * n + m] * b[m * n + j];
					temp[i * n + j] = s;
				}
			}
			for (int i = 0; i < n; i++) {
				for (int j = 0; j < n; j++) {
					float s = 0.f;
					for (int m = 0; m < n; m++)
						s += b[i * n + m] * temp[m * n + j];
					a[i * n + j] = s;
				}
			}
			ratio = true;
			break;
		}

		case METHOD_MUSIC:
		case METHOD_MIN_NORM: {
			// The eigenvectors, largest eigenvalue first, so that the noise
			// subspace is the last nSH - K of them. SAF sorts them for MUSIC;
			// for min-norm it takes them as LAPACK's general solver returns
			// them, which is in no particular order, although the truncation it
			// then does assumes this one.
			float* v = eigenvectors.data();
			utility_sseig(eigWork, c, n, 1, v, NULL, NULL);
			int k = std::min(std::max(sources, 1), n / 2);

			if (mapMethod == METHOD_MUSIC) {
				// MUSIC: the noise subspace itself, i.e. 1 / ||Vn^T y||^2.
				for (int m = k; m < n; m++, numVectors++) {
					for (int i = 0; i < n; i++)
						vectors[numVectors * n + i] = v[i * n + m];
				}
				epsilon = MUSIC_EPSILON;
			}
			else {
				// Min-norm: the noise subspace collapsed onto the one vector
				// SAF's weights are, its first row taken as the direction, i.e.
				// the first column of the noise projector normalized by its
				// first value.
				float norm = 0.f;
				for (int m = k; m < n; m++)
					norm += v[m] * v[m];
				norm += MIN_NORM_EPSILON;
				for (int i = 0; i < n; i++) {
					float s = 0.f;
					for (int m = k; m < n; m++)
						s += v[i * n + m] * v[m];
					vectors[i] = s / norm;
				}
				numVectors = 1;
				epsilon = MIN_NORM_EPSILON;
			}
			break;
		}

		default: {
			// PWD: the power a beam steered at the direction picks up. SAF
			// steers a hypercardioid, i.e. the plain y^T C y of its 1/nSH
			// steering vectors; the beam here is the max-rE one of Beams Out
			// instead, whose side lobes are far smaller. Squared into a power
			// they all but vanish, which is what keeps a loud source from
			// leaving a ghost of itself on the far side of the map. The price
			// is a wider main lobe, i.e. a blurrier map.
			//
			// A beam of per-order weights g_n reads an N3D channel of order n
			// through g_n / (2n+1), so the whole beam is the diagonal matrix of
			// those factors applied on both sides of the covariance matrix, and
			// each direction is then the same quadratic form as before. The
			// weights sum to one, which is unity gain in the look direction:
			// the map is the mean square a virtual microphone pointed that way
			// would pick up, in volts squared.
			float weights[MAX_ORDER + 1];
			beamWeights(snapshot.order, AmbiBeamformer::MAX_RE, weights);
			float channel[MAX_NUM_SH];
			for (int j = 0; j < n; j++) {
				int degree = (int) std::floor(std::sqrt((float) j));
				channel[j] = weights[degree] / (float) (2 * degree + 1);
			}
			for (int i = 0; i < n; i++) {
				for (int j = 0; j < n; j++)
					a[i * n + j] = c[i * n + j] * channel[i] * channel[j];
			}
			break;
		}
	}

	// Every map is a product of the grid of steering vectors with the matrices
	// above, and then one dot product per direction. Running that product
	// through BLAS, a block of directions at a time, is what makes a map cheap
	// enough to compute sixty times a second.
	const float* grid = powerMapGrid();
	float* value = frame.value;
	float peak = 0.f;

	for (int start = 0; start < GRID_SIZE; start += GRID_BLOCK) {
		int count = std::min((int) GRID_BLOCK, (int) GRID_SIZE - start);
		const float* y = grid + (size_t) start * MAX_NUM_SH;

		if (numVectors > 0) {
			// The subspace maps: the projections of each direction onto the
			// vectors, and the inverse of the sum of their squares. Min-norm
			// projects onto a single vector, which is a matrix-vector product:
			// a matrix product of one column is mostly call overhead.
			if (numVectors == 1) {
				cblas_sgemv(
					CblasRowMajor, CblasNoTrans, count, n, 1.f, y, MAX_NUM_SH, vectors, 1, 0.f, blockA.data(), 1);
			}
			else {
				cblas_sgemm(CblasRowMajor,
				            CblasNoTrans,
				            CblasTrans,
				            count,
				            numVectors,
				            n,
				            1.f,
				            y,
				            MAX_NUM_SH,
				            vectors,
				            n,
				            0.f,
				            blockA.data(),
				            numVectors);
			}
			for (int i = 0; i < count; i++) {
				const float* projections = blockA.data() + (size_t) i * numVectors;
				float p = 1.f / (dot(projections, projections, numVectors) + epsilon);
				value[start + i] = p;
				peak = std::max(peak, p);
			}
			continue;
		}

		// The beamformer maps: the quadratic form y^T A y, which is the dot of
		// each direction with its own row of Y A, and for MVDR the same with
		// the second matrix in the denominator.
		cblas_sgemm(
			CblasRowMajor, CblasNoTrans, CblasNoTrans, count, n, n, 1.f, y, MAX_NUM_SH, a, n, 0.f, blockA.data(), n);
		if (ratio) {
			cblas_sgemm(CblasRowMajor,
			            CblasNoTrans,
			            CblasNoTrans,
			            count,
			            n,
			            n,
			            1.f,
			            y,
			            MAX_NUM_SH,
			            b,
			            n,
			            0.f,
			            blockB.data(),
			            n);
		}
		for (int i = 0; i < count; i++) {
			const float* direction = y + (size_t) i * MAX_NUM_SH;
			float p = dot(direction, blockA.data() + (size_t) i * n, n);
			if (ratio) {
				float denominator = dot(direction, blockB.data() + (size_t) i * n, n);
				p /= denominator * denominator;
			}
			p = std::max(p, 0.f);
			value[start + i] = p;
			peak = std::max(peak, p);
		}
	}

	// The beamformer maps are powers in volts squared, so the screen can show
	// them against a fixed reference; the subspace maps are pseudo-spectra and
	// can only ever be read against their own peak. MVDR keeps the scale of its
	// own distortionless constraint, which SAF's steering vectors carry, so
	// unlike PWD it is not rescaled above.
	frame.absolute = mapMethod == METHOD_PWD || mapMethod == METHOD_MVDR;
	frame.peak = peak;

	// Normalized by its own peak, the absolute value of which goes with it.
	// SAF's min-max normalization is not used: taking the minimum to zero takes
	// it to minus infinity in dB, and the dynamic range of the screen already
	// sets the floor.
	if (peak > 0.f) {
		float scale = 1.f / peak;
		for (int i = 0; i < GRID_SIZE; i++)
			value[i] *= scale;
	}
	else {
		frame.blank = true;
	}
}


} // namespace sp4t
