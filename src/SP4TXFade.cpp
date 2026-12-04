#include "plugin.hpp"
#include "components.hpp"

#include <algorithm>
#include <cmath>


namespace {

enum {
	/** Channels of a 3rd-order signal, i.e., the widest cable handled. */
	NUM_CHANNELS = 16
};

/** Ramp of the two crossfade gains when Mix moves or the curve is switched, in
 * gain units per second (5 ms, as on Blur Sharp: short enough to feel
 * immediate and long enough to avoid zipper noise). */
const float GAIN_RAMP_RATE = 1.f / 0.005f;

} // namespace


struct SP4TXFade : Module {
	enum ParamId {
		MIX_PARAM,
		MIX_CV_PARAM,
		CURVE_SWITCH_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AMBI_A_INPUT,
		AMBI_B_INPUT,
		MIX_CV_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		AMBI_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	dsp::ClockDivider controlDivider;

	/** Gain of each input, A then B, and the value it ramps to. */
	float gains[2] = {};
	float gainTargets[2] = {};
	/** Whether a gain is ramping, i.e., whether the ramps must be advanced. */
	bool ramping = false;

	/** Channels of each input and of the output, read at control rate. */
	int channels[2] = {};
	int numChannels = 0;

	/** Set while there is nothing to mix or nowhere to send it. */
	bool idle = false;

	SP4TXFade() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configParam(MIX_PARAM, 0.f, 1.f, 0.5f, "Mix (A to B)", "%", 0.f, 100.f);
		configParam(MIX_CV_PARAM, -1.f, 1.f, 0.f, "Mix CV attenuverter", "%", 0.f, 100.f);
		configSwitch(CURVE_SWITCH_PARAM, 0.f, 1.f, 0.f, "Crossfade curve", {"Equal power", "Linear"});

		configInput(AMBI_A_INPUT, "A ambisonic (ACN/SN3D)");
		configInput(AMBI_B_INPUT, "B ambisonic (ACN/SN3D)");
		configInput(MIX_CV_INPUT, "Mix CV");
		configOutput(AMBI_OUTPUT, "Ambisonic (ACN/SN3D)");
		configBypass(AMBI_A_INPUT, AMBI_OUTPUT);

		controlDivider.setDivision(16);
		updateControls();
		snapGains();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		updateControls();
		snapGains();
	}

	/** Puts the gains where they were heading, so that the mix in force is the
	 * one the controls ask for rather than one the ramps were passing through. */
	void snapGains() {
		gains[0] = gainTargets[0];
		gains[1] = gainTargets[1];
		ramping = false;
	}

	/** Reads the knob, the CV input and the curve switch, then the gains they
	 * ask for. None of this needs audio-rate accuracy: what follows it is a
	 * pair of gains that is ramped to anyway. */
	void updateControls() {
		// The order of each input signal is given by the number of channels of
		// its polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3). The
		// output carries the larger of the two: with ACN/SN3D the channels of a
		// lower order are the first ones of a higher order, so the shorter input
		// only has to count as zero above its own.
		channels[0] = inputs[AMBI_A_INPUT].getChannels();
		channels[1] = inputs[AMBI_B_INPUT].getChannels();
		numChannels = std::max(channels[0], channels[1]);
		outputs[AMBI_OUTPUT].setChannels(numChannels);

		// The mix CV is unipolar: its full scale of 10 V spans the whole travel
		// of the knob with the attenuverter wide open, as the dry/wet CV of Flip
		// and Focus does, so a +/-5 V CV moves the mix from the centre to either
		// end.
		float mix =
			params[MIX_PARAM].getValue() + params[MIX_CV_PARAM].getValue() * inputs[MIX_CV_INPUT].getVoltage() / 10.f;
		mix = math::clamp(mix, 0.f, 1.f);

		// Equal power: the two gains cross at -3 dB, which keeps the power
		// constant for uncorrelated signals. Linear: they cross at -6 dB, which
		// keeps the level constant for correlated ones, e.g. the same field
		// before and after an effect. Both reach unity at their own end.
		if (params[CURVE_SWITCH_PARAM].getValue() < 0.5f) {
			float angle = mix * 0.5f * float(M_PI);
			gainTargets[0] = std::cos(angle);
			gainTargets[1] = std::sin(angle);
		}
		else {
			gainTargets[0] = 1.f - mix;
			gainTargets[1] = mix;
		}

		ramping = gains[0] != gainTargets[0] || gains[1] != gainTargets[1];
	}

	void process(const ProcessArgs& args) override {
		// An unpatched input counts as silence, so the module fades from or to
		// nothing with only one of the two patched.
		bool connected = inputs[AMBI_A_INPUT].isConnected() || inputs[AMBI_B_INPUT].isConnected();

		// Read while idle as well, so that a cable plugged back in takes effect
		// at once rather than at the next control tick. It is also what takes
		// the output to 0 channels, i.e. silence, while the module is idle:
		// Rack clears the voltages of a port whose channel count drops.
		if (controlDivider.process() || idle)
			updateControls();

		if (!connected || !outputs[AMBI_OUTPUT].isConnected()) {
			if (!idle) {
				idle = true;
				snapGains();
			}
			return;
		}
		idle = false;

		// Advancing the ramps is skipped while neither gain is moving, which is
		// most of the time.
		if (ramping) {
			float step = args.sampleTime * GAIN_RAMP_RATE;
			ramping = false;
			for (int i = 0; i < 2; i++) {
				float target = gainTargets[i];
				gains[i] = gains[i] < target ? std::fmin(gains[i] + step, target) : std::fmax(gains[i] - step, target);
				ramping = ramping || gains[i] != target;
			}
		}

		// Each input is read up to its own channel count; above it the sum keeps
		// the zeros it starts with.
		float sum[NUM_CHANNELS] = {};
		for (int c = 0; c < channels[0]; c++)
			sum[c] = gains[0] * inputs[AMBI_A_INPUT].getVoltage(c);
		for (int c = 0; c < channels[1]; c++)
			sum[c] += gains[1] * inputs[AMBI_B_INPUT].getVoltage(c);

		for (int c = 0; c < numChannels; c++)
			outputs[AMBI_OUTPUT].setVoltage(sum[c], c);
	}
};


struct SP4TXFadeWidget : ModuleWidget {
	SP4TXFadeWidget(SP4TXFade* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TXFade.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TXFade-dark.svg")));

		// 4 HP: two screws, on the left.
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(10.16, 31.99)), module, SP4TXFade::MIX_PARAM));
		addParam(createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(10.16, 50.422)), module, SP4TXFade::MIX_CV_PARAM));
		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(10.16, 60.901)), module, SP4TXFade::MIX_CV_INPUT));
		addParam(createParamCentered<SP4TSwitchTwo>(mm2px(Vec(12.34, 73.0)), module, SP4TXFade::CURVE_SWITCH_PARAM));

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(5.745, 93.0)), module, SP4TXFade::AMBI_A_INPUT));
		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(14.574, 93.0)), module, SP4TXFade::AMBI_B_INPUT));
		addOutput(createOutputCentered<SP4TAmbiPort>(mm2px(Vec(14.574, 114.0)), module, SP4TXFade::AMBI_OUTPUT));
	}
};


Model* modelNun4takSP4TXFade = createModel<SP4TXFade, SP4TXFadeWidget>("SP4T-XFade");
