#include "plugin.hpp"
#include "components.hpp"
#include "AmbiDirectionTracker.hpp"
#include "FollowDisplay.hpp"
#include "ParamChoice.hpp"
#include "SphericalCoordinates.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>


namespace {

using Tracker = sp4t::AmbiDirectionTracker;
using Display = sp4t::FollowDisplay;

/** The analysis order, as the menu names it. */
const std::vector<std::string> ORDER_NAMES = {"Auto (the order of the input)", "1st", "2nd", "3rd"};

/** How long the sector energies and intensities are averaged over, i.e. the
 * floor of the reaction time of the estimate. */
const std::vector<std::string> ANALYSIS_TIME_NAMES = {"10 ms", "20 ms", "50 ms", "100 ms"};
const float ANALYSIS_TIME_S[] = {0.01f, 0.02f, 0.05f, 0.1f};
const int ANALYSIS_TIME_DEFAULT = 1;

/** Reaction time of the slew: T = SLEW_MIN x SLEW_DECADES^v over the travel of
 * the knob, i.e. 1 ms to 10 s, which puts 100 ms at twelve o'clock. */
const float SLEW_MIN = 0.001f;
const float SLEW_RANGE = 10000.f;

/** What the slew CV adds to the knob position, per volt: two decades per 5 V,
 * so that a +/-5 V CV sweeps the whole range from the default position. */
const float SLEW_CV_SCALE = 0.1f;

/** How fast the D/T output may move, in volts per second: its full scale in
 * 5 ms. The analysis is slower than that by its own averaging, so this only
 * bites where D/T would otherwise step -- the input jack going, which stops
 * the analysis where it stands, and a change of winning sector. */
const float DT_SLEW_RATE = 10.f / 0.005f;

/** Ends of the two filter sweeps, in Hz. Each knob has its "Off" at an end stop
 * -- the low-pass at full right, the high-pass at full left -- so that both
 * start out of the way, and the frequency it reaches next to that stop is one
 * the ear hardly misses either. */
const float LOWPASS_MIN_HZ = 1000.f;
const float LOWPASS_RANGE = 20.f;
const float HIGHPASS_MIN_HZ = 20.f;
const float HIGHPASS_RANGE = 100.f;

/** Cutoff of a filter knob, in Hz, or 0 at its "Off" end stop. */
float filterCutoff(bool highpass, float position) {
	if (highpass)
		return position <= 0.f ? 0.f : HIGHPASS_MIN_HZ * std::pow(HIGHPASS_RANGE, position);
	return position >= 1.f ? 0.f : LOWPASS_MIN_HZ * std::pow(LOWPASS_RANGE, position);
}

/** Where a cutoff in Hz sits on a filter knob, 0 meaning "Off". */
float filterPosition(bool highpass, float hz) {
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

/** A parameter as a slider in the right-click menu: the two filters have no
 * room left on the panel, which the freeze button and its CV input took. */
struct ParamSlider : ui::Slider {
	explicit ParamSlider(ParamQuantity* pq) {
		quantity = pq; // not owned
		box.size.x = 200.f;
	}
};

} // namespace


struct SP4TFollow : Module {
	enum ParamId {
		SLEW_PARAM,
		SLEW_MODE_PARAM,
		LOWPASS_PARAM,
		HIGHPASS_PARAM,
		ORDER_PARAM,
		ANALYSIS_TIME_PARAM,
		FREEZE_BUTTON_PARAM,
		FREEZE_MODE_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AMBI_INPUT,
		SLEW_CV_INPUT,
		FREEZE_CV_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		X_OUTPUT,
		Y_OUTPUT,
		Z_OUTPUT,
		AZIMUTH_OUTPUT,
		ELEVATION_OUTPUT,
		/** The panel calls it D/T: the direct-to-total energy ratio of the
		 * field, i.e. the intensity the analysis reads. */
		DT_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	Tracker tracker;
	sp4t::SphericalSlew slew;
	/** Keeps the D/T output off its steps, see DT_SLEW_RATE. */
	dsp::SlewLimiter dtSlew;
	dsp::ClockDivider controlDivider;
	dsp::SchmittTrigger freezeTrigger;

	/** State of the freeze CV gate, to act on its edges only. */
	bool gateHigh = false;
	/** Set while there is nothing to analyse. */
	bool idle = false;

	/** Sample rate in force, which the slew step is worked out from. */
	float sampleRate = 48000.f;

	/** The azimuth the AZ output is on, in degrees: it is held straight up and
	 * down, where it is undefined. */
	float azimuth = 0.f;
	/** The direction the angle outputs were computed from, so that a direction
	 * that has settled costs no trigonometry. */
	sp4t::Vector3 angleVector = {0.f, 0.f, 0.f};

	/** What the screen shows, set at control rate. */
	sp4t::Vector3 direction = {1.f, 0.f, 0.f};
	sp4t::Vector3 raw = {1.f, 0.f, 0.f};
	bool tracking = false;

	SP4TFollow() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configParam(SLEW_PARAM, 0.f, 1.f, 0.5f, "Slew time", " s", SLEW_RANGE, SLEW_MIN);
		configSwitch(SLEW_MODE_PARAM, 0.f, 1.f, 0.f, "Slew response", {"Linear", "Exponential"});
		// Both filters default to their "Off" end stop, i.e. the analysis is
		// broadband until one of them is dialed in.
		configParam<FilterQuantity>(LOWPASS_PARAM, 0.f, 1.f, 1.f, "Analysis low-pass");
		configParam<FilterQuantity>(HIGHPASS_PARAM, 0.f, 1.f, 0.f, "Analysis high-pass")->highpass = true;
		configSwitch(ORDER_PARAM, 0.f, (float) (ORDER_NAMES.size() - 1), 0.f, "Analysis order", ORDER_NAMES);
		configSwitch(ANALYSIS_TIME_PARAM,
		             0.f,
		             (float) (ANALYSIS_TIME_NAMES.size() - 1),
		             (float) ANALYSIS_TIME_DEFAULT,
		             "Analysis time",
		             ANALYSIS_TIME_NAMES);
		configSwitch(FREEZE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Freeze", {"Off", "On"});
		configSwitch(
			FREEZE_MODE_PARAM, 0.f, 1.f, 1.f, "Freeze button and CV", {"Momentary (gate)", "Latching (trigger)"});
		// The module only looks at a signal: a random analysis order, analysis
		// time or filter setting says nothing about a patch, and the two filters
		// would leave the follower deaf to most of the spectrum.
		paramQuantities[LOWPASS_PARAM]->randomizeEnabled = false;
		paramQuantities[HIGHPASS_PARAM]->randomizeEnabled = false;
		paramQuantities[ORDER_PARAM]->randomizeEnabled = false;
		paramQuantities[ANALYSIS_TIME_PARAM]->randomizeEnabled = false;
		// "Randomize" must not leave the direction frozen either.
		paramQuantities[FREEZE_BUTTON_PARAM]->randomizeEnabled = false;
		paramQuantities[FREEZE_MODE_PARAM]->randomizeEnabled = false;

		configInput(AMBI_INPUT, "Ambisonic (ACN/SN3D)");
		configInput(SLEW_CV_INPUT, "Slew time CV");
		configInput(FREEZE_CV_INPUT, "Freeze gate/trigger");
		configOutput(X_OUTPUT, "X (front) of the direction");
		configOutput(Y_OUTPUT, "Y (left) of the direction");
		configOutput(Z_OUTPUT, "Z (up) of the direction");
		configOutput(AZIMUTH_OUTPUT, "Azimuth");
		configOutput(ELEVATION_OUTPUT, "Elevation");
		configOutput(DT_OUTPUT, "Direct-to-total energy ratio");
		// No bypass route: there is no Ambisonic output to carry the input to.

		dtSlew.setRiseFall(DT_SLEW_RATE, DT_SLEW_RATE);
		controlDivider.setDivision(16);
		updateControls();
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		sampleRate = e.sampleRate;
		tracker.setSampleRate(e.sampleRate);
		updateControls();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		tracker.reset();
		slew.reset();
		dtSlew.reset();
		freezeTrigger.reset();
		gateHigh = false;
		azimuth = 0.f;
		angleVector = {0.f, 0.f, 0.f};
		direction = {1.f, 0.f, 0.f};
		raw = {1.f, 0.f, 0.f};
		tracking = false;
		updateControls();
	}

	/** Reads the controls and the slew CV. None of those needs audio-rate
	 * accuracy, and the slew coefficient is worked out here rather than per
	 * sample. */
	void updateControls() {
		// The order of the input signal is given by the number of channels of
		// the polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3). The
		// order of a cable that has gone is kept.
		int channels = inputs[AMBI_INPUT].getChannels();
		if (channels >= 4)
			tracker.setInputOrder((int) std::floor(std::sqrt((float) channels)) - 1);

		tracker.setOrder((int) params[ORDER_PARAM].getValue());
		tracker.setAnalysisTime(ANALYSIS_TIME_S[(int) params[ANALYSIS_TIME_PARAM].getValue()]);
		tracker.setBand(filterCutoff(true, params[HIGHPASS_PARAM].getValue()),
		                filterCutoff(false, params[LOWPASS_PARAM].getValue()));

		// The knob plus the CV, in the normalized travel of the knob: the CV
		// has no attenuverter, so attenuate it upstream if needed.
		float position =
			math::clamp(params[SLEW_PARAM].getValue() + SLEW_CV_SCALE * inputs[SLEW_CV_INPUT].getVoltage(), 0.f, 1.f);
		slew.setSlew((int) std::round(params[SLEW_MODE_PARAM].getValue()),
		             SLEW_MIN * std::pow(SLEW_RANGE, position),
		             1.f / sampleRate);

		// The freeze state is the value of the button, so it is saved with the
		// patch and the lit cap always shows it. The CV sets that state, as a
		// click does: a trigger toggles it in the latching mode, a gate follows
		// it in the momentary one.
		Param& button = params[FREEZE_BUTTON_PARAM];
		bool triggered = freezeTrigger.process(inputs[FREEZE_CV_INPUT].getVoltage(), 0.1f, 1.f);
		bool high = freezeTrigger.isHigh();
		if (params[FREEZE_MODE_PARAM].getValue() > 0.5f) {
			if (triggered)
				button.setValue(button.getValue() > 0.5f ? 0.f : 1.f);
		}
		else if (high != gateHigh) {
			button.setValue(high ? 1.f : 0.f);
		}
		gateHigh = high;

		// What the screen shows, which is also what the outputs are on.
		direction = slew.value;
		raw = tracker.getDirection();
		tracking = tracker.isTracking();
	}

	void process(const ProcessArgs& args) override {
		// Read while idle as well, so that a cable plugged back in takes effect
		// at once rather than at the next control tick.
		if (controlDivider.process() || idle)
			updateControls();

		// The analysis answers the input jack alone, as the other modules that
		// only look at a signal do. With nothing coming in it is reset, which
		// takes the direction back to the front, and D/T says there is nothing
		// to follow.
		if (inputs[AMBI_INPUT].getChannels() < 4) {
			if (!idle) {
				idle = true;
				tracker.reset();
			}
		}
		else {
			idle = false;
			float in[Tracker::MAX_NUM_SH] = {};
			for (int j = 0; j < tracker.getNumSH(); j++)
				in[j] = inputs[AMBI_INPUT].getVoltage(j);
			tracker.process(in);
		}

		// The slew runs either way, so that the outputs of a module losing its
		// input travel home to the front over the slew time rather than jumping
		// there or freezing where they were. Once it has settled it costs a dot
		// product, which is what idling then comes down to.
		//
		// Frozen, it does not run at all: freeze holds the direction the outputs
		// are on, wherever the analysis has moved on to since -- and whether or
		// not there is still an input, an explicit hold outranking the journey
		// home. The analysis itself carries on, so D/T and the dim arrow keep
		// reporting the field and unfreezing sets off from where the outputs
		// are rather than jumping.
		bool frozen = params[FREEZE_BUTTON_PARAM].getValue() > 0.5f;
		const sp4t::Vector3& v = frozen ? slew.value : slew.process(tracker.getDirection());
		outputs[X_OUTPUT].setVoltage(5.f * v.x);
		outputs[Y_OUTPUT].setVoltage(5.f * v.y);
		outputs[Z_OUTPUT].setVoltage(5.f * v.z);
		outputs[DT_OUTPUT].setVoltage(dtSlew.process(args.sampleTime, 10.f * tracker.getIntensity()));

		// The angles of a direction that has settled are the ones already out,
		// so the trigonometry is only done while it is moving.
		if (v.x != angleVector.x || v.y != angleVector.y || v.z != angleVector.z) {
			angleVector = v;
			float horizontal = std::hypot(v.x, v.y);
			// Straight up or down the azimuth is undefined, so the one in force
			// is held rather than swinging to whatever the rounding says.
			if (horizontal > 1e-4f)
				azimuth = std::atan2(v.y, v.x) * sp4t::RAD2DEG;
			float elevation = std::atan2(v.z, horizontal) * sp4t::RAD2DEG;
			// The same volts per degree as the angle CV inputs of Rotate, so
			// that AZ drives its YAW directly.
			outputs[AZIMUTH_OUTPUT].setVoltage(azimuth / 36.f);
			outputs[ELEVATION_OUTPUT].setVoltage(elevation / 18.f);
		}
	}
};


struct SP4TFollowWidget : ModuleWidget {
	Display* display;

	SP4TFollowWidget(SP4TFollow* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TFollow.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TFollow-dark.svg")));

		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		display = createWidget<Display>(mm2px(Vec(1.728, 11.5)));
		display->box.size = mm2px(Vec(37.294, 34.039));
		addChild(display);

		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(20.32, 58.9)), module, SP4TFollow::SLEW_PARAM));
		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(8.756, 58.9)), module, SP4TFollow::SLEW_CV_INPUT));
		addParam(createParamCentered<SP4TSwitchTwo>(mm2px(Vec(31.884, 58.9)), module, SP4TFollow::SLEW_MODE_PARAM));

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(8.756, 77.944)), module, SP4TFollow::AMBI_INPUT));
		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(20.32, 77.944)), module, SP4TFollow::FREEZE_CV_INPUT));
		SP4TModeButton* freeze =
			createParamCentered<SP4TModeButton>(mm2px(Vec(31.884, 77.944)), module, SP4TFollow::FREEZE_BUTTON_PARAM);
		freeze->modeParamId = SP4TFollow::FREEZE_MODE_PARAM;
		addParam(freeze);

		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(8.756, 96.9)), module, SP4TFollow::X_OUTPUT));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(20.32, 96.9)), module, SP4TFollow::Y_OUTPUT));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(31.884, 96.9)), module, SP4TFollow::Z_OUTPUT));

		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(8.756, 114.0)), module, SP4TFollow::AZIMUTH_OUTPUT));
		addOutput(
			createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(20.32, 114.0)), module, SP4TFollow::ELEVATION_OUTPUT));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(31.884, 114.0)), module, SP4TFollow::DT_OUTPUT));
	}

	void step() override {
		SP4TFollow* module = getModule<SP4TFollow>();
		if (module) {
			display->direction = module->direction;
			display->raw = module->raw;
			display->tracking = module->tracking;
		}
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		SP4TFollow* module = getModule<SP4TFollow>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Analysis order", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TFollow::ORDER_PARAM, "Analysis order", ORDER_NAMES);
		}));
		menu->addChild(createSubmenuItem("Analysis time", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TFollow::ANALYSIS_TIME_PARAM, "Analysis time", ANALYSIS_TIME_NAMES);
		}));
		menu->addChild(createSubmenuItem("Freeze button and CV", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub,
			                      module,
			                      SP4TFollow::FREEZE_MODE_PARAM,
			                      "Freeze button and CV",
			                      {"Momentary (gate)", "Latching (trigger)"});
		}));

		// The band the analysis runs on, as sliders: these two were knobs until
		// the freeze controls took their place on the panel.
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Analysis band"));
		menu->addChild(new ParamSlider(module->paramQuantities[SP4TFollow::HIGHPASS_PARAM]));
		menu->addChild(new ParamSlider(module->paramQuantities[SP4TFollow::LOWPASS_PARAM]));
	}
};


Model* modelNun4takSP4TFollow = createModel<SP4TFollow, SP4TFollowWidget>("SP4T-Follow");
