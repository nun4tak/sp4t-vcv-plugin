#pragma once

#include "plugin.hpp"

#include <cmath>
#include <string>


namespace sp4t {


/** The band the analysis modules (Follow, Probe) restrict what they look at
 * to: a high-pass and a low-pass, each with its "Off" at an end stop -- the
 * low-pass at full right, the high-pass at full left -- so that both start out
 * of the way, and the frequency reached next to that stop is one the ear hardly
 * misses either.
 *
 * Ends of the two sweeps, in Hz.
 */
const float LOWPASS_MIN_HZ = 1000.f;
const float LOWPASS_RANGE = 20.f;
const float HIGHPASS_MIN_HZ = 20.f;
const float HIGHPASS_RANGE = 100.f;


/** Cutoff of a filter knob, in Hz, or 0 at its "Off" end stop. */
inline float filterCutoff(bool highpass, float position) {
	if (highpass)
		return position <= 0.f ? 0.f : HIGHPASS_MIN_HZ * std::pow(HIGHPASS_RANGE, position);
	return position >= 1.f ? 0.f : LOWPASS_MIN_HZ * std::pow(LOWPASS_RANGE, position);
}


/** Where a cutoff in Hz sits on a filter knob, 0 meaning "Off". */
inline float filterPosition(bool highpass, float hz) {
	if (hz <= 0.f)
		return highpass ? 0.f : 1.f;
	float position = highpass ? std::log(hz / HIGHPASS_MIN_HZ) / std::log(HIGHPASS_RANGE)
	                          : std::log(hz / LOWPASS_MIN_HZ) / std::log(LOWPASS_RANGE);
	return math::clamp(position, 0.f, 1.f);
}


/** Filter knob: the cutoff in Hz, and "Off" at the end stop where there is no
 * filter at all. */
struct FilterQuantity : ParamQuantity {
	bool highpass = false;

	float cutoff() { return filterCutoff(highpass, getValue()); }

	float getDisplayValue() override { return cutoff(); }

	void setDisplayValue(float displayValue) override { setImmediateValue(filterPosition(highpass, displayValue)); }

	std::string getDisplayValueString() override {
		float hz = cutoff();
		if (hz <= 0.f)
			return "Off";
		return hz >= 1000.f ? string::f("%.2f kHz", hz / 1000.f) : string::f("%.0f Hz", hz);
	}

	void setDisplayValueString(std::string s) override {
		if (string::lowercase(string::trim(s)) == "off") {
			setImmediateValue(filterPosition(highpass, 0.f));
			return;
		}
		ParamQuantity::setDisplayValueString(s);
	}

	/** The unit is part of the string above, which also has none for "Off". */
	std::string getUnit() override { return ""; }
};


/** A parameter as a slider in the right-click menu, which is where the two
 * filters of an analysis live: they are a setting, not something to play, and
 * neither panel has room left for them. */
struct ParamSlider : ui::Slider {
	explicit ParamSlider(ParamQuantity* pq) {
		quantity = pq; // not owned
		box.size.x = 200.f;
	}
};


} // namespace sp4t
