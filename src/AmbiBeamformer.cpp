#include "AmbiBeamformer.hpp"
#include "SphericalCoordinates.hpp"

#include <algorithm>
#include <cmath>

#include "saf.h"


namespace sp4t {


namespace {

float wrapDegrees(float angle) {
	angle = std::fmod(angle + 180.f, 360.f);
	if (angle < 0.f)
		angle += 360.f;
	return angle - 180.f;
}

/** Legendre polynomials P_n(x) up to `order`, by their recurrence. */
void legendre(int order, float x, float* p) {
	p[0] = 1.f;
	if (order >= 1)
		p[1] = x;
	for (int n = 1; n < order; n++)
		p[n + 1] = ((2 * n + 1) * x * p[n] - n * p[n - 1]) / (n + 1);
}

/** Where the max-rE weights sample the Legendre polynomials: the first zero of
 * the Bessel function J_0, over the order plus 1.51, as SAF's
 * getMaxREweights() uses it. */
const float MAX_RE_J0 = 2.4068f;

} // namespace


const std::vector<std::string> BEAM_ORDER_TEXT = {"AUTO", "1", "2", "3"};
const std::vector<std::string> BEAM_ORDER_NAMES = {"Auto (the order of the input)", "1st", "2nd", "3rd"};

const std::vector<std::string> BEAM_PATTERN_NAMES = {"Cardioid", "Hypercardioid", "Max-rE"};


void beamWeights(int order, int pattern, float* weights) {
	int n_max = std::min(std::max(order, 1), (int) AmbiBeamformer::MAX_ORDER);

	if (pattern == AmbiBeamformer::HYPERCARDIOID) {
		// The maximum directivity beam: the orders weighted by how many
		// channels they have, which already sums to (N + 1)^2.
		float scale = 1.f / ((n_max + 1) * (n_max + 1));
		for (int n = 0; n <= n_max; n++)
			weights[n] = (2 * n + 1) * scale;
		return;
	}

	if (pattern == AmbiBeamformer::CARDIOID) {
		// ((1 + cos(angle)) / 2)^N in Legendre form, i.e.
		// g_n = (2n+1) N! (N+1)! / ((N+n+1)! (N-n)! (N+1)), computed by the
		// ratio of one order to the next so that no factorial is needed.
		weights[0] = 1.f / (n_max + 1);
		for (int n = 0; n < n_max; n++)
			weights[n + 1] = weights[n] * (2 * n + 3) * (n_max - n) / ((2 * n + 1) * (n_max + n + 2));
		return;
	}

	// Max-rE: the hypercardioid weights tapered by the Legendre polynomials
	// sampled at the angle of the first zero of J_0, which trades directivity
	// for much smaller side lobes.
	float p[AmbiBeamformer::MAX_ORDER + 1];
	legendre(n_max, std::cos(MAX_RE_J0 / (n_max + 1.51f)), p);
	float sum = 0.f;
	for (int n = 0; n <= n_max; n++) {
		weights[n] = (2 * n + 1) * p[n];
		sum += weights[n];
	}
	if (sum != 0.f) {
		for (int n = 0; n <= n_max; n++)
			weights[n] /= sum;
	}
}


float beamResponse(int order, int pattern, float angle) {
	float weights[AmbiBeamformer::MAX_ORDER + 1];
	beamWeights(order, pattern, weights);

	int n_max = std::min(std::max(order, 1), (int) AmbiBeamformer::MAX_ORDER);
	float p[AmbiBeamformer::MAX_ORDER + 1];
	legendre(n_max, std::cos(angle * DEG2RAD), p);

	float response = 0.f;
	for (int n = 0; n <= n_max; n++)
		response += weights[n] * p[n];
	return response;
}


AmbiBeamformer::AmbiBeamformer(int maxNumBeams, int blockSize)
	: maxNumBeams(std::min(std::max(maxNumBeams, 1), (int) MAX_BEAMS)),
	  blockSize(std::max(blockSize, 1)),
	  directions(2 * this->maxNumBeams, 0.f),
	  active(this->maxNumBeams, 1),
	  dirty(this->maxNumBeams, 1),
	  targetGains(MAX_NUM_SH * this->maxNumBeams, 0.f),
	  gains(MAX_NUM_SH * this->maxNumBeams, 0.f),
	  gainSteps(MAX_NUM_SH * this->maxNumBeams, 0.f) {}


void AmbiBeamformer::reset() {
	allDirty = true;
	samplesUntilUpdate = 0;
	jumpToTarget = true;
}


void AmbiBeamformer::setInputOrder(int newOrder) {
	newOrder = std::min(std::max(newOrder, 1), (int) MAX_ORDER);
	if (newOrder == inputOrder)
		return;
	int previousNumSH = numSH;
	inputOrder = newOrder;
	numSH = (inputOrder + 1) * (inputOrder + 1);

	// The channels the input did not carry fade in from silence: the gains
	// they still hold are those of an earlier order, and process() only walks
	// the channels of the input.
	for (int b = 0; b < maxNumBeams; b++) {
		for (int j = previousNumSH; j < numSH; j++)
			gains[b * MAX_NUM_SH + j] = 0.f;
	}
	allDirty = true;
}


void AmbiBeamformer::setOrder(int newOrder) {
	newOrder = std::min(std::max(newOrder, 0), (int) MAX_ORDER);
	if (newOrder == order)
		return;
	order = newOrder;
	allDirty = true;
}


void AmbiBeamformer::setPattern(int newPattern) {
	newPattern = std::min(std::max(newPattern, 0), (int) NUM_PATTERNS - 1);
	if (newPattern == pattern)
		return;
	pattern = newPattern;
	allDirty = true;
}


void AmbiBeamformer::setNumBeams(int newNumBeams) {
	numBeams = std::min(std::max(newNumBeams, 1), maxNumBeams);
}


void AmbiBeamformer::setBeamActive(int index, bool isActive) {
	if (index < 0 || index >= maxNumBeams)
		return;
	char value = isActive ? 1 : 0;
	if (active[index] == value)
		return;
	active[index] = value;
	dirty[index] = 1;
}


void AmbiBeamformer::setBeamDirection(int index, float azimuth, float elevation) {
	if (index < 0 || index >= maxNumBeams)
		return;

	azimuth = wrapDegrees(azimuth);
	elevation = std::min(std::max(elevation, -90.f), 90.f);

	float* direction = &directions[2 * index];
	if (direction[0] != azimuth || direction[1] != elevation) {
		direction[0] = azimuth;
		direction[1] = elevation;
		dirty[index] = 1;
	}
}


void AmbiBeamformer::updateGains() {
	int beamOrder = getBeamOrder();
	int beamNumSH = (beamOrder + 1) * (beamOrder + 1);

	if (allDirty) {
		std::fill(dirty.begin(), dirty.end(), 1);
		allDirty = false;
	}

	float weights[MAX_ORDER + 1];
	beamWeights(beamOrder, pattern, weights);
	float sh[MAX_NUM_SH];
	for (int b = 0; b < maxNumBeams; b++) {
		if (!dirty[b])
			continue;
		float* target = &targetGains[b * MAX_NUM_SH];
		std::fill(target, target + MAX_NUM_SH, 0.f);
		dirty[b] = 0;
		if (!active[b])
			continue;

		// ACN/N3D spherical harmonics of the look direction (no heap
		// allocation for a single direction), converted to SN3D: the SN3D
		// addition theorem then makes the beam of the weights above, applied
		// straight to the SN3D input with no conversion of its own.
		getRSH_recur(beamOrder, &directions[2 * b], 1, sh);
		for (int j = 0; j < std::min(beamNumSH, numSH); j++) {
			int n = (int) std::floor(std::sqrt((float) j));
			target[j] = weights[n] * sh[j] / std::sqrt(2.f * n + 1.f);
		}
	}

	float invBlockSize = 1.f / blockSize;
	for (int b = 0; b < maxNumBeams; b++) {
		// A beam no output is reading yet takes its gains at once, so that it
		// is in tune the moment it comes into play.
		bool jump = jumpToTarget || b >= numBeams;
		for (int j = 0; j < numSH; j++) {
			int k = b * MAX_NUM_SH + j;
			if (jump) {
				gains[k] = targetGains[k];
				gainSteps[k] = 0.f;
			}
			else {
				gainSteps[k] = (targetGains[k] - gains[k]) * invBlockSize;
			}
		}
	}
	jumpToTarget = false;

	samplesUntilUpdate = blockSize;
}


void AmbiBeamformer::process(const float* in, float* out) {
	if (samplesUntilUpdate <= 0)
		updateGains();

	for (int b = 0; b < numBeams; b++) {
		float* gain = &gains[b * MAX_NUM_SH];
		const float* step = &gainSteps[b * MAX_NUM_SH];
		float sum = 0.f;
		for (int j = 0; j < numSH; j++) {
			sum += gain[j] * in[j];
			gain[j] += step[j];
		}
		out[b] = sum;
	}

	samplesUntilUpdate--;
}


} // namespace sp4t
