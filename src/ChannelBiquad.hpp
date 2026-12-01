#pragma once

#include <simd/Vector.hpp>

#include <algorithm>
#include <cmath>


namespace sp4t {

using rack::simd::float_4;


/** 2nd-order Butterworth section applied to the Ambisonic channels of a
 * signal, four at a time. Every channel goes through the same filter, so only
 * the state is per channel and the field is not distorted.
 *
 * Shared by the analysis modules, which band-limit what they look at without
 * touching any audio path.
 */
struct ChannelBiquad {
	enum {
		/** Channels per SIMD lane, and the lanes 16 channels take. */
		LANE = 4,
		NUM_LANES = 4,
	};

	float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
	float_4 s1[NUM_LANES] = {};
	float_4 s2[NUM_LANES] = {};

	/** Transposed direct form II, one sample of one lane. */
	float_4 process(int lane, float_4 x) {
		float_4 y = b0 * x + s1[lane];
		s1[lane] = b1 * x - a1 * y + s2[lane];
		s2[lane] = b2 * x - a2 * y;
		return y;
	}

	void clear() {
		for (int l = 0; l < NUM_LANES; l++)
			s1[l] = s2[l] = float_4::zero();
	}

	/** RBJ cookbook low-pass (`highpass` false) or high-pass at `f`, in cycles
	 * per sample, with the Butterworth Q. */
	void setParameters(bool highpass, float f) {
		const float butterworthQ = float(M_SQRT1_2);
		f = std::min(std::max(f, 1e-5f), 0.49f);
		float w0 = 2.f * float(M_PI) * f;
		float cosW0 = std::cos(w0);
		float alpha = std::sin(w0) / (2.f * butterworthQ);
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
};


} // namespace sp4t
