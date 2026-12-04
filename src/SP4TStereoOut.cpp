#include "plugin.hpp"
#include "components.hpp"
#include "AmbiStereoDecoder.hpp"
#include "ParamChoice.hpp"

#include <cmath>
#include <string>
#include <vector>


namespace {

/** What the decoder reads of the input, as the menu names it. Mid/side is a
 * first-order decode too, from W and Y alone, so the three belong on one
 * list rather than on two switches that can contradict each other. */
const std::vector<std::string> DECODE_ORDER_NAMES = {
	"Auto (the order of the input)",
	"1st",
	"1st (Mid/Side)",
};

enum {
	DECODE_AUTO,
	DECODE_FIRST_ORDER,
	DECODE_MID_SIDE,
};

} // namespace


struct SP4TStereoOut : Module {
	enum ParamId {
		SPREAD_PARAM,
		SPREAD_CV_PARAM,
		DECODE_ORDER_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AMBI_INPUT,
		SPREAD_CV_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		LEFT_OUTPUT,
		RIGHT_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		LEFT_LED_LIGHT,
		RIGHT_LED_LIGHT,
		LIGHTS_LEN
	};

	sp4t::AmbiStereoDecoder decoder;
	dsp::ClockDivider controlDivider;
	dsp::ClockDivider lightDivider;

	/** Holds the diffuse-field level of the output whatever the order of the
	 * input, the level of a first-order max-rE input being the one it keeps. */
	bool levelCompensation = true;
	/** Tapers the orders of the beams, as on Channels Out and Ears Out. */
	bool maxRE = true;

	/** Peak of the output signals since the last light update. */
	float peaks[2] = {0.f, 0.f};

	/** Set while the decoding is skipped, i.e. while there is nothing to
	 * decode. */
	bool idle = false;

	SP4TStereoOut() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(SPREAD_PARAM, 0.f, 90.f, 45.f, "Spread", "°");
		configParam(SPREAD_CV_PARAM, -1.f, 1.f, 0.f, "Spread CV attenuverter", "%", 0.f, 100.f);
		// 1st order is the default: it is what a pair of speakers really
		// carries, and what Channels Out decodes a two-speaker layout at.
		// Auto decodes a higher-order input at its own order, which this module
		// did on its own until now -- a striking effect, but a surprising first
		// impression of the plugin, so it is now asked for rather than given.
		configSwitch(DECODE_ORDER_PARAM,
		             0.f,
		             (float) (DECODE_ORDER_NAMES.size() - 1),
		             (float) DECODE_FIRST_ORDER,
		             "Decoding order",
		             DECODE_ORDER_NAMES);
		// Picked from a list and a convention rather than something to play.
		paramQuantities[DECODE_ORDER_PARAM]->randomizeEnabled = false;

		configInput(AMBI_INPUT, "Ambisonic (ACN/SN3D)");
		configInput(SPREAD_CV_INPUT, "Spread CV");
		configOutput(LEFT_OUTPUT, "Left");
		configOutput(RIGHT_OUTPUT, "Right");
		configLight(LEFT_LED_LIGHT, "Left level");
		configLight(RIGHT_LED_LIGHT, "Right level");

		controlDivider.setDivision(16);
		lightDivider.setDivision(256);
		updateControls();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		levelCompensation = true;
		maxRE = true;
		idle = false;
		decoder.reset();
		updateControls();
	}

	void updateControls() {
		// The order of the input signal is given by the number of channels of
		// the polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3).
		int channels = inputs[AMBI_INPUT].getChannels();
		int order = (int) std::floor(std::sqrt((float) channels)) - 1;
		int mode = (int) std::round(params[DECODE_ORDER_PARAM].getValue());
		decoder.setOrder(mode == DECODE_AUTO ? order : 1);
		decoder.setCrudeMode(mode == DECODE_MID_SIDE);

		float cv = inputs[SPREAD_CV_INPUT].getVoltage() / 10.f;
		decoder.setSpread(params[SPREAD_PARAM].getValue() + params[SPREAD_CV_PARAM].getValue() * cv * 90.f);
		decoder.setLevelCompensation(levelCompensation);
		decoder.setMaxRE(maxRE);
	}

	void process(const ProcessArgs& args) override {
		// Decoding starts as soon as there is something to decode, whether or
		// not an output is patched, so that the LEDs answer the input. This is
		// what every decoder of the plugin does.
		bool connected = inputs[AMBI_INPUT].isConnected();

		// The controls are read even while the module sits unpatched, and again
		// the moment a cable is plugged back in, so that the decoder does not
		// wait for the next tick.
		if (controlDivider.process() || (idle && connected))
			updateControls();

		if (!connected) {
			if (!idle) {
				idle = true;
				// The gains in force when the module is patched back in are the
				// ones its controls ask for, not the ones it was interpolating
				// through when it was unpatched.
				decoder.reset();
				outputs[LEFT_OUTPUT].setVoltage(0.f);
				outputs[RIGHT_OUTPUT].setVoltage(0.f);
				for (int i = 0; i < 2; i++) {
					peaks[i] = 0.f;
					lights[LEFT_LED_LIGHT + i].setBrightness(0.f);
				}
			}
			return;
		}
		idle = false;

		float in[sp4t::AmbiStereoDecoder::MAX_NUM_SH] = {};
		for (int c = 0; c < decoder.getNumSH(); c++)
			in[c] = inputs[AMBI_INPUT].getVoltage(c);

		float out[sp4t::AmbiStereoDecoder::NUM_CHANNELS];
		decoder.process(in, out);

		outputs[LEFT_OUTPUT].setVoltage(out[0]);
		outputs[RIGHT_OUTPUT].setVoltage(out[1]);

		// The LEDs show the peak of the audio-rate output signals, full scale at
		// 5 V with a cube-root response so that quiet signals still show brightly.
		for (int i = 0; i < 2; i++)
			peaks[i] = std::fmax(peaks[i], std::fabs(out[i]));
		if (lightDivider.process()) {
			float deltaTime = args.sampleTime * lightDivider.getDivision();
			for (int i = 0; i < 2; i++) {
				float brightness = std::cbrt(std::fmin(peaks[i] / 5.f, 1.f));
				lights[LEFT_LED_LIGHT + i].setBrightnessSmooth(brightness, deltaTime);
				peaks[i] = 0.f;
			}
		}
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "levelCompensation", json_boolean(levelCompensation));
		json_object_set_new(rootJ, "maxRE", json_boolean(maxRE));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		// Absent from a patch saved before the compensation existed, which then
		// loads with it on: a first-order patch sounds exactly as it did, and a
		// higher-order one comes up to the level of one.
		json_t* levelCompensationJ = json_object_get(rootJ, "levelCompensation");
		if (levelCompensationJ)
			levelCompensation = json_boolean_value(levelCompensationJ);
		// Absent from a patch saved before the option existed, which then loads
		// with the weighting on, as it was wired in before.
		json_t* maxREJ = json_object_get(rootJ, "maxRE");
		if (maxREJ)
			maxRE = json_boolean_value(maxREJ);
		// Crude mode used to be a flag of its own; it is now a value of the
		// decoding order parameter, whose default has moved to 1st order since.
		// The flag marks a patch from before either change: it decoded at the
		// order of its input unless crude mode was on, and that is what it goes
		// on doing. Such a patch carries no value for the parameter, so the two
		// cannot disagree whichever of them Rack restores first.
		json_t* crudeModeJ = json_object_get(rootJ, "crudeMode");
		if (crudeModeJ)
			params[DECODE_ORDER_PARAM].setValue(
				(float) (json_boolean_value(crudeModeJ) ? DECODE_MID_SIDE : DECODE_AUTO));
	}
};


struct SP4TStereoOutWidget : ModuleWidget {
	SP4TStereoOutWidget(SP4TStereoOut* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TStereoOut.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TStereoOut-dark.svg")));

		// 4 HP: two screws, on the left.
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addChild(
			createLightCentered<SP4TSignalLight>(mm2px(Vec(5.713, 30.611)), module, SP4TStereoOut::LEFT_LED_LIGHT));
		addChild(
			createLightCentered<SP4TSignalLight>(mm2px(Vec(14.608, 30.611)), module, SP4TStereoOut::RIGHT_LED_LIGHT));

		addParam(
			createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(10.16, 55.627)), module, SP4TStereoOut::SPREAD_PARAM));
		addParam(
			createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(10.16, 68.142)), module, SP4TStereoOut::SPREAD_CV_PARAM));
		addInput(
			createInputCentered<ThemedPJ301MPort>(mm2px(Vec(10.16, 78.621)), module, SP4TStereoOut::SPREAD_CV_INPUT));

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(10.16, 94.588)), module, SP4TStereoOut::AMBI_INPUT));

		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(5.745, 114.0)), module, SP4TStereoOut::LEFT_OUTPUT));
		addOutput(
			createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(14.574, 114.0)), module, SP4TStereoOut::RIGHT_OUTPUT));
	}

	void appendContextMenu(Menu* menu) override {
		SP4TStereoOut* module = getModule<SP4TStereoOut>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Decoding order", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TStereoOut::DECODE_ORDER_PARAM, "Decoding order", DECODE_ORDER_NAMES);
		}));
		// Mid/Side decodes through a fixed two-channel matrix: no higher orders
		// to taper, and no order for the level to depend on. Neither option is
		// in force there, so both read as off and say so, keeping their setting
		// for when the decoding order leaves Mid/Side.
		bool midSide =
			(int) std::round(module->params[SP4TStereoOut::DECODE_ORDER_PARAM].getValue()) == DECODE_MID_SIDE;

		MenuItem* weighting = createBoolMenuItem(
			"Max-rE weighting",
			midSide ? "not in Mid/Side" : "",
			[=]() { return module->maxRE && !midSide; },
			[=](bool enabled) { module->maxRE = enabled; });
		weighting->disabled = midSide;
		menu->addChild(weighting);

		MenuItem* compensation = createBoolMenuItem(
			"Diffuse-field level compensation",
			midSide ? "not in Mid/Side" : "",
			[=]() { return module->levelCompensation && !midSide; },
			[=](bool enabled) { module->levelCompensation = enabled; });
		compensation->disabled = midSide;
		menu->addChild(compensation);
	}
};


Model* modelNun4takSP4TStereoOut = createModel<SP4TStereoOut, SP4TStereoOutWidget>("SP4T-Stereo-Out");
