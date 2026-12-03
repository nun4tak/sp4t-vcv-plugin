#pragma once

#include <algorithm>
#include <cmath>


namespace sp4t {


/** Conventions and thresholds the Ambisonic analysis kernels share, so that
 * Follow's tracker and Probe's pickup read a field the same way. Both are the
 * active-intensity analysis of SAF's `sldoa` without its filterbank. */

enum {
	ANALYSIS_MAX_ORDER = 3,
	ANALYSIS_MAX_NUM_SH = (ANALYSIS_MAX_ORDER + 1) * (ANALYSIS_MAX_ORDER + 1),
};

/** Scale of each ACN channel from SN3D to N3D, i.e. sqrt(2n+1): the pickup and
 * sector coefficients of SAF are the N3D ones. */
const float N3D_SCALE[ANALYSIS_MAX_NUM_SH] = {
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

/** Takes the three first-order channels of an N3D input back to SN3D, i.e. to
 * the plain x, y, z of the direction, which makes the intensity of a plane wave
 * exactly equal to its energy. Folded into the first-order coefficients rather
 * than applied per sample.
 *
 * The higher orders need nothing of the kind: the velocity rows evaluate to the
 * pattern times the plain x, y or z already (measured, exactly 1.0 at the
 * pattern's own direction at orders 2 and 3). The 1/sqrt(3) that `sldoa`
 * applies belongs to its own sector coefficients, which are a pseudo-inverse
 * fit against N3D dipoles rather than these. */
const float SN3D_DIPOLE = 0.5773503f; // 1 / sqrt(3)

/** Energy below which a field counts as silent, in V^2: about -80 dB re 5 V
 * RMS. Below that there is nothing to measure. */
const float SILENCE_ENERGY = 2.5e-7f;

/** The measurements are faded out over the last decade of energy above that
 * floor (10 dB) rather than gated at it: a source dying away then fades them
 * out with it and a returning one brings them back up, as the output of an
 * envelope follower does, instead of stepping at the threshold. */
const float SILENCE_FADE_DECADES = 1.f;

/** How much of a measurement at this energy survives the silence floor: 0
 * below it, 1 from 10 dB above it. */
inline float silenceFade(float energy) {
	if (energy < SILENCE_ENERGY)
		return 0.f;
	return std::min(std::log10(energy / SILENCE_ENERGY) / SILENCE_FADE_DECADES, 1.f);
}

/** Dot product of the first `n` values of two rows. */
inline float dotRow(const float* a, const float* b, int n) {
	float s = 0.f;
	for (int i = 0; i < n; i++)
		s += a[i] * b[i];
	return s;
}


} // namespace sp4t
