#pragma once

#include <atomic>
#include <cmath>


namespace sp4t {


/** Wraps an angle to [-180, 180). */
inline float spinWrapAngle(float angle) {
	float wrapped = std::fmod(angle + 180.f, 360.f);
	if (wrapped < 0.f)
		wrapped += 360.f;
	return wrapped - 180.f;
}


/** Angle parameters a module lets SP4T Spin turn, and the offsets Spin writes
 * to them.
 *
 * A module mixes this in beside `Module` and declares its spinnable angles in
 * its constructor; Spin reaches it with a `dynamic_cast` on the module its
 * `ParamHandle` points at, and adds its offset to one angle per map slot.
 *
 * The host adds the offset exactly where it adds the CV of that angle, i.e.
 * *before* the direction switch or the sign option, if it has one, and after
 * whatever clamp the knob and the CV are held to: mapping an angle to Spin
 * then does what patching Spin's OUT into its CV input with the attenuverter
 * wide open would, which is the behaviour to match. The one difference is at
 * the poles: a CV stops an elevation there, Spin carries it over and on.
 *
 * Nothing has to be done for that. Every angle simply runs round, and an
 * elevation or a pitch past +/-90 degrees is already the far side of the
 * sphere coming back down -- (azimuth, elevation) and
 * (azimuth + 180, 180 - elevation) are the same direction, and
 * (yaw, pitch, roll) and (yaw + 180, 180 - pitch, roll + 180) the same
 * rotation -- so the trigonometry the hosts already do carries the spin along
 * the meridian by itself. Bringing the angle back into [-90, 90] instead
 * would be the same direction but not the same movement: the stereo pair of
 * Stereo In would swap its two sides as it crossed. */
struct SpinHost {
	enum {
		/** Source4 In has the most of them: four azimuths and four elevations. */
		MAX_SPIN_TARGETS = 8
	};

	SpinHost() { clearSpinOffsets(); }

	virtual ~SpinHost() {}

	/** Index of a parameter among the spinnable ones, -1 when it is not one. */
	int spinTargetIndex(int paramId) const {
		for (int i = 0; i < numSpinTargets; i++) {
			if (spinTargets[i] == paramId)
				return i;
		}
		return -1;
	}

	/** The offset Spin adds to one of the angles, in degrees, written by Spin
	 * and read by the host. Relaxed atomics: Rack may process the two modules
	 * on different engine threads, and neither side reads anything else
	 * alongside the offset. */
	void setSpinOffset(int index, float degrees) {
		if (index >= 0 && index < numSpinTargets)
			spinOffsets[index].store(degrees, std::memory_order_relaxed);
	}

	/** The offset in force for a parameter, 0 when Spin is not spinning it. */
	float getSpinOffset(int paramId) const {
		int index = spinTargetIndex(paramId);
		return index < 0 ? 0.f : spinOffsets[index].load(std::memory_order_relaxed);
	}

	void clearSpinOffsets() {
		for (int i = 0; i < MAX_SPIN_TARGETS; i++)
			spinOffsets[i].store(0.f, std::memory_order_relaxed);
	}

protected:
	/** Declares a spinnable angle. */
	void addSpinTarget(int paramId) {
		if (numSpinTargets < MAX_SPIN_TARGETS)
			spinTargets[numSpinTargets++] = paramId;
	}

private:
	int spinTargets[MAX_SPIN_TARGETS];
	int numSpinTargets = 0;
	std::atomic<float> spinOffsets[MAX_SPIN_TARGETS];
};


} // namespace sp4t
