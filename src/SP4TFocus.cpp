#include "plugin.hpp"
#include "components.hpp"
#include "AmbiBeamformer.hpp"
#include "AmbiEncoder.hpp"
#include "AmbisonicDisplay.hpp"
#include "BeamPatternInset.hpp"
#include "ChannelLayout.hpp"
#include "ParamChoice.hpp"
#include "SpinHost.hpp"
#include "SphericalCoordinates.hpp"

#include <algorithm>
#include <cmath>


namespace {

using Beamformer = sp4t::AmbiBeamformer;
using Encoder = sp4t::AmbiEncoder;

/** What the one beam is labelled on the screen, after the BEAM output it comes
 * out of (Beams Out numbers its sixteen). It is drawn in the beam green of
 * Beams Out, and circled in Cut, where that direction is taken out of the
 * field rather than kept. */
const char* const BEAM_LABEL = "B";

/** How fast the Keep / Cut crossfade travels, in units per second (5 ms, as
 * the flip ramp of the Flip module). At fully wet the two modes are a whole
 * signal apart -- Keep returns a source on target where Cut removes it -- so
 * the switch clicks without it. */
const float MODE_RAMP_RATE = 1.f / 0.005f;

} // namespace


struct SP4TFocus : Module, sp4t::SpinHost {
	enum ParamId {
		AZIMUTH_PARAM,
		ELEVATION_PARAM,
		DRY_WET_PARAM,
		AZIMUTH_CV_PARAM,
		ELEVATION_CV_PARAM,
		DRY_WET_CV_PARAM,
		CUT_PARAM,
		ORDER_PARAM,
		PATTERN_PARAM,
		AZIMUTH_CV_SWITCH_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AZIMUTH_CV_INPUT,
		ELEVATION_CV_INPUT,
		DRY_WET_CV_INPUT,
		LEVEL_INPUT,
		AMBI_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		BEAM_OUTPUT,
		AMBI_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	/** One beam, pointed at the target direction. */
	Beamformer beamformer;
	/** One source, at the same direction: the beam put back into the field. */
	Encoder encoder;
	dsp::ClockDivider controlDivider;

	/** Number of channels of the input signal, and how many of them the
	 * re-encoding covers, read at control rate. */
	int numChannels = 0;
	int numSH = 4;
	/** Dry/wet, i.e. in Cut the depth of the cut, read at control rate. */
	float wet = 1.f;
	/** Where the switch stands, and where the crossfade between the two modes
	 * has got to (0: Keep, 1: Cut). */
	bool cut = false;
	float cutAmount = 0.f;
	/** Whether the crossfade is moving, i.e. whether it must be advanced. */
	bool ramping = false;
	/** The two modes as the one pair of gains below, set with them. */
	float dryGain = 0.f;
	float wetGain = 1.f;

	/** The target direction, as the screen shows it. */
	sp4t::Direction target = {0.f, 0.f};
	/** sp4t::AmbisonicDisplay::ViewMode */
	int viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;
	/** sp4t::AmbisonicDisplay source label scale. */
	float labelScale = 1.f;

	/** Set while there is nothing to filter or nowhere to send it. */
	bool idle = false;

	SP4TFocus() : beamformer(1), encoder(1) {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configParam(AZIMUTH_PARAM, -180.f, 180.f, 0.f, "Azimuth", "°");
		configParam(ELEVATION_PARAM, -90.f, 90.f, 0.f, "Elevation", "°");
		configParam(DRY_WET_PARAM, 0.f, 1.f, 1.f, "Dry/wet", "%", 0.f, 100.f);
		configParam(AZIMUTH_CV_PARAM, -1.f, 1.f, 0.f, "Azimuth CV attenuverter", "%", 0.f, 100.f);
		configParam(ELEVATION_CV_PARAM, -1.f, 1.f, 0.f, "Elevation CV attenuverter", "%", 0.f, 100.f);
		configParam(DRY_WET_CV_PARAM, -1.f, 1.f, 0.f, "Dry/wet CV attenuverter", "%", 0.f, 100.f);
		configSwitch(CUT_PARAM, 0.f, 1.f, 0.f, "Mode", {"Keep", "Cut"});
		configSwitch(
			ORDER_PARAM, 0.f, (float) (sp4t::BEAM_ORDER_NAMES.size() - 1), 0.f, "Beam order", sp4t::BEAM_ORDER_NAMES);
		configSwitch(PATTERN_PARAM,
		             0.f,
		             (float) (sp4t::BEAM_PATTERN_NAMES.size() - 1),
		             0.f,
		             "Beam pattern",
		             sp4t::BEAM_PATTERN_NAMES);
		// The Ambisonic convention (positive azimuth = anticlockwise, i.e., to the
		// left) is the default, which is what Follow's AZ output carries; the
		// other position is more natural for eurorack users, for whom turning
		// the knob to the right moves the target to the right. A menu item
		// rather than a panel switch: there is no room for one between the AZ
		// knob and its trim.
		configSwitch(AZIMUTH_CV_SWITCH_PARAM,
		             0.f,
		             1.f,
		             0.f,
		             "Azimuth direction",
		             {"Positive = left (Ambisonic)", "Positive = right"});
		// The two settings are picked from a list and the direction option is a
		// convention rather than something to play, so "Randomize" leaves all
		// three alone.
		paramQuantities[ORDER_PARAM]->randomizeEnabled = false;
		paramQuantities[PATTERN_PARAM]->randomizeEnabled = false;
		paramQuantities[AZIMUTH_CV_SWITCH_PARAM]->randomizeEnabled = false;

		configInput(AZIMUTH_CV_INPUT, "Azimuth CV");
		configInput(ELEVATION_CV_INPUT, "Elevation CV");
		configInput(DRY_WET_CV_INPUT, "Dry/wet CV");
		configInput(LEVEL_INPUT, "Level CV")->description = "Normalled to 10 V, i.e. the beam passes untouched";
		configInput(AMBI_INPUT, "Ambisonic (ACN/SN3D)");
		configOutput(BEAM_OUTPUT, "Beam");
		configOutput(AMBI_OUTPUT, "Ambisonic (ACN/SN3D)");
		configBypass(AMBI_INPUT, AMBI_OUTPUT);

		// The angles SP4T Spin may turn.
		addSpinTarget(AZIMUTH_PARAM);
		addSpinTarget(ELEVATION_PARAM);

		controlDivider.setDivision(16);
		updateControls();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;
		labelScale = 1.f;
		beamformer.reset();
		encoder.reset();
		cutAmount = 0.f;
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

	/** Reads the controls and the CV inputs into the two kernels. None of this
	 * needs audio-rate accuracy: both interpolate their gains over 32 samples,
	 * from the same direction and in step with each other, so a plane wave from
	 * a steady target still cancels exactly in Cut. */
	void updateControls() {
		// The order of the input signal is given by the number of channels of
		// the polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3). The
		// order of a cable that has gone is kept, so that the beam the screen
		// draws stays the one it was applying.
		numChannels = inputs[AMBI_INPUT].getChannels();
		if (numChannels >= 4)
			beamformer.setInputOrder((int) std::floor(std::sqrt((float) numChannels)) - 1);
		int inputOrder = beamformer.getInputOrder();
		numSH = beamformer.getNumSH();

		// ORDER can make the beam wider than the input allows, never sharper:
		// above the order of the input a beam comes out quieter (see Beams Out),
		// which in Cut would leave the target only partly cancelled.
		int order = (int) params[ORDER_PARAM].getValue();
		beamformer.setOrder(order > 0 ? std::min(order, inputOrder) : 0);
		beamformer.setPattern((int) params[PATTERN_PARAM].getValue());

		// Beyond +/-180 degrees, the azimuth wraps around. The direction option
		// flips the knob as well as the CV, as Stereo In's switch does.
		float azimuth = getAngle(AZIMUTH_PARAM, AZIMUTH_CV_PARAM, AZIMUTH_CV_INPUT, 180.f);
		if (params[AZIMUTH_CV_SWITCH_PARAM].getValue() > 0.5f)
			azimuth = -azimuth;

		// The knob and the CV do not take the elevation past the poles (the rear
		// is reached with the azimuth), while SP4T Spin carries it on round the
		// meridian: past +/-90 degrees it is the far side of the sphere coming
		// back down, which is the direction the beam takes.
		float elevation = getAngle(ELEVATION_PARAM, ELEVATION_CV_PARAM, ELEVATION_CV_INPUT, 90.f, 90.f);
		beamformer.setBeamDirection(0, azimuth, elevation);

		// The re-encoding is done at the order of the input, whatever the order
		// of the beam: it uses every channel the input carries, which is what
		// makes the cancellation of Cut exact.
		encoder.setOrder(inputOrder);
		encoder.setSourceDirection(0, azimuth, elevation);

		target = sp4t::vectorToDirection(sp4t::directionToVector(azimuth, elevation));

		// The dry/wet CV is unipolar: its full scale of 10 V spans the whole
		// range of the knob with the attenuverter wide open, which turned the
		// other way also takes the effect down from the fully wet default.
		wet = math::clamp(params[DRY_WET_PARAM].getValue()
		                      + params[DRY_WET_CV_PARAM].getValue() * inputs[DRY_WET_CV_INPUT].getVoltage() / 10.f,
		                  0.f,
		                  1.f);
		cut = params[CUT_PARAM].getValue() > 0.5f;
		ramping = cutAmount != (cut ? 1.f : 0.f);
		updateMixGains();
	}

	/** The two modes as one pair of gains, so that the switch can be crossfaded
	 * rather than thrown: Keep is (1 - w) in + w F and Cut is in - w F, which
	 * `m` of the way from one to the other is
	 *
	 *     in (1 - w (1 - m)) + F w (1 - 2m)
	 *
	 * i.e. the same two multiply-adds per channel either way. */
	void updateMixGains() {
		dryGain = 1.f - wet * (1.f - cutAmount);
		wetGain = wet * (1.f - 2.f * cutAmount);
	}

	void process(const ProcessArgs& args) override {
		// Read while idle as well, so that the screen follows the knobs and the
		// CVs with nothing patched, and a cable plugged back in takes effect at
		// once rather than at the next control tick.
		if (controlDivider.process() || idle)
			updateControls();

		// Nothing to filter, or nowhere to send it. The beam has no memory, so
		// there is no tail to let ring out and the work can stop at once; the
		// kernels are reset so that the gains in force on return are the ones
		// the controls ask for.
		if (numChannels < 4 || !(outputs[AMBI_OUTPUT].isConnected() || outputs[BEAM_OUTPUT].isConnected())) {
			if (!idle) {
				idle = true;
				beamformer.reset();
				encoder.reset();
				outputs[BEAM_OUTPUT].setVoltage(0.f);
				outputs[AMBI_OUTPUT].setChannels(0);
			}
			return;
		}
		// The crossfade jumps to where it was heading while the module was idle:
		// a switch thrown meanwhile is already in force on return rather than
		// fading in once it is patched back in.
		if (idle) {
			idle = false;
			cutAmount = cut ? 1.f : 0.f;
			ramping = false;
			updateMixGains();
		}

		// Advancing the crossfade is skipped while the switch sits still, which
		// is nearly always.
		if (ramping) {
			float target = cut ? 1.f : 0.f;
			float step = args.sampleTime * MODE_RAMP_RATE;
			cutAmount = cutAmount < target ? std::fmin(cutAmount + step, target) : std::fmax(cutAmount - step, target);
			updateMixGains();
		}

		float in[Beamformer::MAX_NUM_SH] = {};
		for (int j = 0; j < numSH; j++)
			in[j] = inputs[AMBI_INPUT].getVoltage(j);

		float beams[Beamformer::MAX_BEAMS];
		beamformer.process(in, beams);

		// LEVEL is a plain VCA on the beam, as Probe's ON AXIS output is linear,
		// and is clamped at unity so that Cut never subtracts more than what
		// came in. No smoothing: a stepped CV steps the beam, as it would
		// through any VCA.
		float gain = math::clamp(inputs[LEVEL_INPUT].getNormalVoltage(10.f) / 10.f, 0.f, 1.f);
		float beam = beams[0] * gain;
		outputs[BEAM_OUTPUT].setVoltage(beam);

		// The beam, re-encoded at the target direction: what a filter does, i.e.
		// only the sound that comes from there.
		float encoded[Encoder::MAX_NUM_SH];
		encoder.process(&beam, encoded);

		// Keep: the re-encoded beam mixed back with the field. Cut: the field
		// minus it, where a plane wave from the target cancels exactly and the
		// dry/wet is the depth of the cut. The mix is linear in both, so that
		// the control means the same thing either way.
		outputs[AMBI_OUTPUT].setChannels(numChannels);
		for (int c = 0; c < numChannels; c++) {
			float dry = inputs[AMBI_INPUT].getVoltage(c);
			float wetChannel = c < numSH ? encoded[c] : 0.f;
			outputs[AMBI_OUTPUT].setVoltage(dryGain * dry + wetGain * wetChannel, c);
		}
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "viewMode", json_integer(viewMode));
		json_object_set_new(rootJ, "labelScale", json_real(labelScale));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* viewModeJ = json_object_get(rootJ, "viewMode");
		if (viewModeJ)
			viewMode = math::clamp((int) json_integer_value(viewModeJ), 0, sp4t::AmbisonicDisplay::VIEW_MODES_LEN - 1);
		json_t* labelScaleJ = json_object_get(rootJ, "labelScale");
		if (labelScaleJ)
			labelScale = sp4t::snapLabelScale((float) json_number_value(labelScaleJ));
	}
};


struct SP4TFocusWidget : ModuleWidget {
	sp4t::AmbisonicDisplay* display;
	sp4t::BeamPatternInset* inset;

	SP4TFocusWidget(SP4TFocus* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TFocus.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TFocus-dark.svg")));

		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		display = createWidget<sp4t::AmbisonicDisplay>(mm2px(Vec(1.728, 11.5)));
		display->box.size = mm2px(Vec(47.344, 34.039));
		// Also the screen of the module browser, where step() has no module to
		// read: the beam sits at the front, kept.
		display->sources = {{{0.f, 0.f}, BEAM_LABEL, sp4t::BEAM_COLOR}};
		addChild(display);

		// The beam sits on a card of its own over the view, which it only covers
		// while it is being shown (see BeamPatternInset).
		inset = createWidget<sp4t::BeamPatternInset>(display->box.pos);
		inset->box.size = display->box.size;
		addChild(inset);

		sp4t::ParamChoice* order = new sp4t::ParamChoice;
		order->module = module;
		order->paramId = SP4TFocus::ORDER_PARAM;
		order->title = "Beam order";
		order->texts = &sp4t::BEAM_ORDER_TEXT;
		order->names = &sp4t::BEAM_ORDER_NAMES;
		order->box.pos = mm2px(Vec(1.728, 50.5));
		order->box.size = mm2px(Vec(14.056, 6.0));
		addChild(order);

		sp4t::ParamChoice* pattern = new sp4t::ParamChoice;
		pattern->module = module;
		pattern->paramId = SP4TFocus::PATTERN_PARAM;
		pattern->title = "Beam pattern";
		pattern->texts = &sp4t::BEAM_PATTERN_NAMES;
		pattern->box.pos = mm2px(Vec(17.928, 50.5));
		pattern->box.size = mm2px(Vec(31.144, 6.0));
		addChild(pattern);

		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(8.756, 68.2)), module, SP4TFocus::AZIMUTH_PARAM));
		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(25.4, 68.2)), module, SP4TFocus::ELEVATION_PARAM));
		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(42.044, 72.0)), module, SP4TFocus::DRY_WET_PARAM));

		addParam(createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(8.756, 86.2)), module, SP4TFocus::AZIMUTH_CV_PARAM));
		addParam(
			createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(19.852, 86.2)), module, SP4TFocus::ELEVATION_CV_PARAM));
		addParam(
			createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(42.044, 86.2)), module, SP4TFocus::DRY_WET_CV_PARAM));
		addParam(createParamCentered<SP4TSwitchTwo>(mm2px(Vec(30.948, 86.2)), module, SP4TFocus::CUT_PARAM));

		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(8.756, 94.903)), module, SP4TFocus::AZIMUTH_CV_INPUT));
		addInput(
			createInputCentered<ThemedPJ301MPort>(mm2px(Vec(19.852, 94.903)), module, SP4TFocus::ELEVATION_CV_INPUT));
		addInput(
			createInputCentered<ThemedPJ301MPort>(mm2px(Vec(42.044, 94.903)), module, SP4TFocus::DRY_WET_CV_INPUT));

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(8.756, 114.0)), module, SP4TFocus::AMBI_INPUT));
		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(19.852, 114.0)), module, SP4TFocus::LEVEL_INPUT));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(31.19, 114.0)), module, SP4TFocus::BEAM_OUTPUT));
		addOutput(createOutputCentered<SP4TAmbiPort>(mm2px(Vec(42.03, 114.0)), module, SP4TFocus::AMBI_OUTPUT));
	}

	/** Shows the target direction and the beam actually applied. */
	void step() override {
		SP4TFocus* module = getModule<SP4TFocus>();
		if (module) {
			display->viewMode = module->viewMode;
			display->labelScale = module->labelScale;
			display->boundaryReference = module->target;
			display->sources = {{module->target, BEAM_LABEL, sp4t::BEAM_COLOR, module->cut}};

			// The card draws the beam as it is applied, i.e. of the capped order
			// (see updateControls): unlike on Beams Out, the beam here really
			// does change with the order of the input, so the card comes up to
			// say so.
			inset->order = module->beamformer.getOrder();
			inset->pattern = module->beamformer.getPattern();
			inset->inputOrder = module->beamformer.getInputOrder();
		}
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		SP4TFocus* module = getModule<SP4TFocus>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Azimuth direction", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub,
			                      module,
			                      SP4TFocus::AZIMUTH_CV_SWITCH_PARAM,
			                      "Azimuth direction",
			                      {"Positive = left (Ambisonic)", "Positive = right"});
		}));
		menu->addChild(createSubmenuItem("Beam order", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TFocus::ORDER_PARAM, "Beam order", sp4t::BEAM_ORDER_NAMES);
		}));
		menu->addChild(createSubmenuItem("Beam pattern", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TFocus::PATTERN_PARAM, "Beam pattern", sp4t::BEAM_PATTERN_NAMES);
		}));
		menu->addChild(
			createIndexPtrSubmenuItem("3D view mode", sp4t::AmbisonicDisplay::getViewModeLabels(), &module->viewMode));
		menu->addChild(sp4t::createLabelScaleMenuItem(&module->labelScale));
	}
};


Model* modelNun4takSP4TFocus = createModel<SP4TFocus, SP4TFocusWidget>("SP4T-Focus");
