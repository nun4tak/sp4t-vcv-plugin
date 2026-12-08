#include "plugin.hpp"
#include "components.hpp"
#include "AmbiDirectionProbe.hpp"
#include "AnalysisBand.hpp"
#include "ParamChoice.hpp"
#include "ProbeDisplay.hpp"
#include "SpinHost.hpp"
#include "SphericalCoordinates.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>


namespace {

using Probe = sp4t::AmbiDirectionProbe;
using Display = sp4t::ProbeDisplay;

/** The analysis order, as the menu names it. */
const std::vector<std::string> ORDER_NAMES = {"Auto (the order of the input)", "1st", "2nd", "3rd"};

/** How long the energy and the intensity are averaged over, i.e. the floor of
 * the reaction time of the measurements. */
const std::vector<std::string> ANALYSIS_TIME_NAMES = {"10 ms", "20 ms", "50 ms", "100 ms"};
const float ANALYSIS_TIME_S[] = {0.01f, 0.02f, 0.05f, 0.1f};
const int ANALYSIS_TIME_DEFAULT = 1;

/** Exponent of the ON AXIS output, k = Q_RANGE^v over the travel of the knob,
 * i.e. 1 (the measurement unshaped) to 16. */
const float Q_RANGE = 16.f;

/** What the Q CV adds to the knob position, per volt: the whole range on 10 V,
 * so that 0 to 10 V sweeps it from the default position and a +/-5 V CV does
 * the same from twelve o'clock. */
const float Q_CV_SCALE = 0.1f;

/** How fast the outputs may move, in volts per second: their full scale in
 * 5 ms. The analysis is slower than that by its own averaging, so this only
 * bites where they would otherwise step -- the input jack going, which stops
 * the analysis where it stands, and a jump of Q or of the target. Attack and
 * release belong outside the module, to a slew limiter of its own. */
const float OUTPUT_SLEW_RATE = 10.f / 0.005f;

/** The exponent at a position of the Q knob. */
float qExponent(float position) {
	return std::pow(Q_RANGE, math::clamp(position, 0.f, 1.f));
}

/** The angle off target at which ON AXIS falls to half, in degrees:
 * acos(0.5^(1/k)), i.e. 60 degrees at k = 1, 33 at k = 4 and 17 at k = 16. */
float qHalfAngle(float position) {
	return std::acos(std::pow(0.5f, 1.f / qExponent(position))) * sp4t::RAD2DEG;
}

/** Where a half-level angle in degrees sits on the Q knob. */
float qPosition(float degrees) {
	// The ends are asymptotes -- 90 degrees needs k = 0 and 0 degrees k = inf --
	// so they are reached by the clamp rather than by the logarithms.
	float cosine = math::clamp(std::cos(math::clamp(degrees, 0.f, 90.f) * sp4t::DEG2RAD), 1e-6f, 1.f - 1e-6f);
	float exponent = std::log(0.5f) / std::log(cosine);
	return math::clamp(std::log(exponent) / std::log(Q_RANGE), 0.f, 1.f);
}

/** Q knob: shown as the angle at which ON AXIS falls to half, a number one can
 * picture, as a filter shows its cutoff rather than its Q factor. */
struct QQuantity : ParamQuantity {
	float getDisplayValue() override { return qHalfAngle(getValue()); }

	void setDisplayValue(float displayValue) override { setImmediateValue(qPosition(displayValue)); }

	std::string getDisplayValueString() override { return string::f("%.0f", getDisplayValue()); }
};

} // namespace


struct SP4TProbe : Module, sp4t::SpinHost {
	enum ParamId {
		AZIMUTH_PARAM,
		ELEVATION_PARAM,
		Q_PARAM,
		AZIMUTH_CV_PARAM,
		ELEVATION_CV_PARAM,
		AZIMUTH_CV_SWITCH_PARAM,
		ORDER_PARAM,
		ANALYSIS_TIME_PARAM,
		LOWPASS_PARAM,
		HIGHPASS_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AZIMUTH_CV_INPUT,
		ELEVATION_CV_INPUT,
		Q_CV_INPUT,
		AMBI_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		/** The panel calls it D/T: the direct-to-total energy ratio of what the
		 * pickup captures, i.e. how coherent it is. */
		DT_OUTPUT,
		ON_AXIS_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	Probe probe;
	/** Keeps the two outputs off their steps, see OUTPUT_SLEW_RATE. */
	dsp::SlewLimiter dtSlew;
	dsp::SlewLimiter onAxisSlew;
	dsp::ClockDivider controlDivider;

	/** Set while there is nothing to analyse. */
	bool idle = false;

	/** The ON AXIS measurement, the alignment raised to the power Q sets, which
	 * is control-rate work like the measurement itself. */
	float onAxis = 0.f;

	/** What the screen shows, set at control rate. */
	sp4t::Vector3 target = {1.f, 0.f, 0.f};
	float halfAngle = 60.f;
	sp4t::Vector3 flow = {0.f, 0.f, 0.f};
	bool measuring = false;

	SP4TProbe() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configParam(AZIMUTH_PARAM, -180.f, 180.f, 0.f, "Azimuth", "°");
		configParam(ELEVATION_PARAM, -90.f, 90.f, 0.f, "Elevation", "°");
		// Fully anticlockwise, i.e. k = 1: the output is then the measurement
		// itself, and the CV sweeps the whole range from there.
		configParam<QQuantity>(Q_PARAM, 0.f, 1.f, 0.f, "Q (half-level angle)", "°");
		configParam(AZIMUTH_CV_PARAM, -1.f, 1.f, 0.f, "Azimuth CV attenuverter", "%", 0.f, 100.f);
		configParam(ELEVATION_CV_PARAM, -1.f, 1.f, 0.f, "Elevation CV attenuverter", "%", 0.f, 100.f);
		// The Ambisonic convention (positive azimuth = anticlockwise, i.e., to the
		// left) is the default, which is what Follow's AZ output carries; the
		// other position is more natural for eurorack users, for whom turning
		// the knob to the right moves the target to the right.
		configSwitch(AZIMUTH_CV_SWITCH_PARAM,
		             0.f,
		             1.f,
		             0.f,
		             "Azimuth direction",
		             {"Positive = left (Ambisonic)", "Positive = right"});
		configSwitch(ORDER_PARAM, 0.f, (float) (ORDER_NAMES.size() - 1), 0.f, "Analysis order", ORDER_NAMES);
		configSwitch(ANALYSIS_TIME_PARAM,
		             0.f,
		             (float) (ANALYSIS_TIME_NAMES.size() - 1),
		             (float) ANALYSIS_TIME_DEFAULT,
		             "Analysis time",
		             ANALYSIS_TIME_NAMES);
		// Both filters default to their "Off" end stop, i.e. the analysis is
		// broadband until one of them is dialed in.
		configParam<sp4t::FilterQuantity>(LOWPASS_PARAM, 0.f, 1.f, 1.f, "Analysis low-pass");
		configParam<sp4t::FilterQuantity>(HIGHPASS_PARAM, 0.f, 1.f, 0.f, "Analysis high-pass")->highpass = true;
		// The module only looks at a signal: a random analysis order, analysis
		// time or filter setting says nothing about a patch, and the two filters
		// would leave the probe deaf to most of the spectrum.
		paramQuantities[ORDER_PARAM]->randomizeEnabled = false;
		paramQuantities[ANALYSIS_TIME_PARAM]->randomizeEnabled = false;
		paramQuantities[LOWPASS_PARAM]->randomizeEnabled = false;
		paramQuantities[HIGHPASS_PARAM]->randomizeEnabled = false;

		configInput(AZIMUTH_CV_INPUT, "Azimuth CV");
		configInput(ELEVATION_CV_INPUT, "Elevation CV");
		configInput(Q_CV_INPUT, "Q CV");
		configInput(AMBI_INPUT, "Ambisonic (ACN/SN3D)");
		configOutput(DT_OUTPUT, "Direct-to-total energy ratio");
		configOutput(ON_AXIS_OUTPUT, "On-axis energy");
		// No bypass route: there is no Ambisonic output to carry the input to.

		// The angles SP4T Spin may turn.
		addSpinTarget(AZIMUTH_PARAM);
		addSpinTarget(ELEVATION_PARAM);

		dtSlew.setRiseFall(OUTPUT_SLEW_RATE, OUTPUT_SLEW_RATE);
		onAxisSlew.setRiseFall(OUTPUT_SLEW_RATE, OUTPUT_SLEW_RATE);
		controlDivider.setDivision(16);
		updateControls();
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		probe.setSampleRate(e.sampleRate);
		updateControls();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		probe.reset();
		dtSlew.reset();
		onAxisSlew.reset();
		onAxis = 0.f;
		flow = {0.f, 0.f, 0.f};
		measuring = false;
		updateControls();
	}

	/** Knob value plus the CV input scaled by its attenuverter, where 5 V spans
	 * `range` degrees -- 36 degrees of azimuth and 18 of elevation per volt,
	 * the scale of Follow's AZ and ELEV outputs.
	 *
	 * `clampTo` (0: none) holds what the knob and the CV may ask for, which is
	 * how the elevation stops at the poles. What SP4T Spin adds comes after it
	 * and before the direction switch, where the CV is added, so a spin can
	 * still take the elevation over them. */
	float getAngle(int paramId, int cvParamId, int inputId, float range, float clampTo = 0.f) {
		float cv = inputs[inputId].getVoltage() / 5.f;
		float angle = params[paramId].getValue() + params[cvParamId].getValue() * cv * range;
		if (clampTo > 0.f)
			angle = math::clamp(angle, -clampTo, clampTo);
		return angle + getSpinOffset(paramId);
	}

	/** Reads the controls and the CV inputs. None of this needs audio-rate
	 * accuracy: the measurements it feeds are averaged over the analysis time,
	 * and the outputs are slewed. */
	void updateControls() {
		// The order of the input signal is given by the number of channels of
		// the polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3). The
		// order of a cable that has gone is kept.
		int channels = inputs[AMBI_INPUT].getChannels();
		if (channels >= 4)
			probe.setInputOrder((int) std::floor(std::sqrt((float) channels)) - 1);

		probe.setOrder((int) params[ORDER_PARAM].getValue());
		probe.setAnalysisTime(ANALYSIS_TIME_S[(int) params[ANALYSIS_TIME_PARAM].getValue()]);
		probe.setBand(sp4t::filterCutoff(true, params[HIGHPASS_PARAM].getValue()),
		              sp4t::filterCutoff(false, params[LOWPASS_PARAM].getValue()));

		// Beyond +/-180 degrees, the azimuth wraps around. The switch flips the
		// knob as well as the CV, as on Stereo In and Rotate.
		float azimuth = getAngle(AZIMUTH_PARAM, AZIMUTH_CV_PARAM, AZIMUTH_CV_INPUT, 180.f);
		if (params[AZIMUTH_CV_SWITCH_PARAM].getValue() > 0.5f)
			azimuth = -azimuth;

		// The knob and the CV do not take the elevation past the poles (the rear
		// is reached with the azimuth), while SP4T Spin carries it on round the
		// meridian: past +/-90 degrees it is the far side of the sphere coming
		// back down, which is the direction the probe takes as its target.
		float elevation = getAngle(ELEVATION_PARAM, ELEVATION_CV_PARAM, ELEVATION_CV_INPUT, 90.f, 90.f);
		target = sp4t::directionToVector(azimuth, elevation);
		probe.setTarget(target);

		// The knob plus the CV, in the normalized travel of the knob: there is
		// no attenuverter, so attenuate it upstream if needed.
		float position =
			math::clamp(params[Q_PARAM].getValue() + Q_CV_SCALE * inputs[Q_CV_INPUT].getVoltage(), 0.f, 1.f);
		halfAngle = qHalfAngle(position);
		onAxis = std::pow(probe.getAlignment(), qExponent(position));

		// What the screen shows.
		flow = probe.getFlow();
		measuring = probe.isMeasuring();
	}

	void process(const ProcessArgs& args) override {
		// Read while idle as well, so that a cable plugged back in takes effect
		// at once rather than at the next control tick.
		if (controlDivider.process() || idle)
			updateControls();

		// The analysis answers the input jack alone, as the other modules that
		// only look at a signal do. With nothing coming in it is reset, and both
		// outputs travel down to 0 through the slew.
		if (inputs[AMBI_INPUT].getChannels() < 4) {
			if (!idle) {
				idle = true;
				probe.reset();
			}
		}
		else {
			idle = false;
			float in[Probe::MAX_NUM_SH] = {};
			for (int j = 0; j < probe.getNumSH(); j++)
				in[j] = inputs[AMBI_INPUT].getVoltage(j);
			probe.process(in);
		}

		outputs[DT_OUTPUT].setVoltage(dtSlew.process(args.sampleTime, 10.f * probe.getDirectToTotal()));
		outputs[ON_AXIS_OUTPUT].setVoltage(onAxisSlew.process(args.sampleTime, 10.f * onAxis));
	}
};


struct SP4TProbeWidget : ModuleWidget {
	Display* display;

	SP4TProbeWidget(SP4TProbe* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TProbe.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TProbe-dark.svg")));

		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		display = createWidget<Display>(mm2px(Vec(1.728, 11.5)));
		display->box.size = mm2px(Vec(37.294, 34.039));
		addChild(display);

		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(7.647, 58.9)), module, SP4TProbe::AZIMUTH_PARAM));
		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(20.32, 58.9)), module, SP4TProbe::ELEVATION_PARAM));
		addParam(
			createParamCentered<SP4TSwitchTwo>(mm2px(Vec(8.306, 72.157)), module, SP4TProbe::AZIMUTH_CV_SWITCH_PARAM));
		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(31.884, 72.157)), module, SP4TProbe::Q_PARAM));

		addParam(
			createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(8.756, 84.493)), module, SP4TProbe::AZIMUTH_CV_PARAM));
		addParam(
			createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(20.32, 84.493)), module, SP4TProbe::ELEVATION_CV_PARAM));

		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(8.756, 94.97)), module, SP4TProbe::AZIMUTH_CV_INPUT));
		addInput(
			createInputCentered<ThemedPJ301MPort>(mm2px(Vec(20.32, 94.97)), module, SP4TProbe::ELEVATION_CV_INPUT));
		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(31.884, 94.97)), module, SP4TProbe::Q_CV_INPUT));

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(8.756, 114.0)), module, SP4TProbe::AMBI_INPUT));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(20.32, 114.0)), module, SP4TProbe::DT_OUTPUT));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(31.884, 114.0)), module, SP4TProbe::ON_AXIS_OUTPUT));
	}

	void step() override {
		SP4TProbe* module = getModule<SP4TProbe>();
		if (module) {
			display->target = module->target;
			display->halfAngle = module->halfAngle;
			display->onAxis = module->onAxis;
			display->flow = module->flow;
			display->measuring = module->measuring;
		}
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		SP4TProbe* module = getModule<SP4TProbe>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Analysis order", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TProbe::ORDER_PARAM, "Analysis order", ORDER_NAMES);
		}));
		menu->addChild(createSubmenuItem("Analysis time", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TProbe::ANALYSIS_TIME_PARAM, "Analysis time", ANALYSIS_TIME_NAMES);
		}));

		// The band the analysis runs on, as sliders: they are a setting rather
		// than something to play, and the panel has no room for them.
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Analysis band"));
		menu->addChild(new sp4t::ParamSlider(module->paramQuantities[SP4TProbe::HIGHPASS_PARAM]));
		menu->addChild(new sp4t::ParamSlider(module->paramQuantities[SP4TProbe::LOWPASS_PARAM]));
	}
};


Model* modelNun4takSP4TProbe = createModel<SP4TProbe, SP4TProbeWidget>("SP4T-Probe");
