#include "plugin.hpp"
#include "components.hpp"
#include "AmbiPowerMap.hpp"
#include "ParamChoice.hpp"
#include "PowerMapDisplay.hpp"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>


namespace {

using PowerMap = sp4t::AmbiPowerMap;
using Display = sp4t::PowerMapDisplay;

/** The view, as the VIEW display shows it and as the menus name it. Kept here
 * rather than taken from the display each time: the screen displays hold a
 * pointer to the list they show. */
const std::vector<std::string> VIEW_TEXT = sp4t::PowerMapDisplay::getViewTexts();
const std::vector<std::string> VIEW_NAMES = sp4t::PowerMapDisplay::getViewLabels();

/** The analysis method, named in full on the METHOD display and in the menus. */
const std::vector<std::string> METHOD_TEXT = {"PWD", "MVDR", "MUSIC", "MIN-NORM"};
const std::vector<std::string> METHOD_NAMES = {
	"PWD (plane-wave decomposition)",
	"MVDR (minimum variance)",
	"MUSIC",
	"Min-norm",
};

/** The analysis order, as the menu names it. */
const std::vector<std::string> ORDER_NAMES = {"Auto (the order of the input)", "1st", "2nd", "3rd"};

/** How many sources the subspace methods look for. */
const std::vector<std::string> SOURCES_NAMES = {"1", "2", "3", "4", "5", "6", "7", "8"};

/** Corner frequencies of the band the analysis runs on, 0 for no filter. */
const std::vector<std::string> HIGHPASS_NAMES = {"Off", "100 Hz", "200 Hz", "500 Hz"};
const float HIGHPASS_HZ[] = {0.f, 100.f, 200.f, 500.f};
const std::vector<std::string> LOWPASS_NAMES = {"Off", "2 kHz", "4 kHz", "8 kHz"};
const float LOWPASS_HZ[] = {0.f, 2000.f, 4000.f, 8000.f};

/** Range of the averaging time, in seconds, as the exponents of two the knob
 * runs over: logarithmic, so that the short times the knob starts on have as
 * much travel as the long ones.
 *
 * The default is the geometric mean of the two ends, which puts it at twelve
 * o'clock -- which is why the bottom end is 5 ms rather than the 10 ms the
 * range would otherwise start at. */
const float TIME_MIN = 0.005f;
const float TIME_MAX = 2.f;
const float TIME_DEFAULT = 0.1f;

/** Range of the dynamic range of the screen, in dB, its default likewise at
 * twelve o'clock, i.e. halfway along a knob that is linear. */
const float RANGE_MIN = 10.f;
const float RANGE_MAX = 60.f;
const float RANGE_DEFAULT = 0.5f * (RANGE_MIN + RANGE_MAX);

/** Maps the screen has to go without before the map thread gives up on it, in
 * seconds: the screen is not being drawn, so nobody is looking at it. */
const double DRAW_TIMEOUT = 1.0;

/** Between two passes of the map thread. It sleeps on a condition variable,
 * which the destructor uses to stop it at once. */
const std::chrono::microseconds MAP_PERIOD(16667);

} // namespace


struct SP4TPowerMap : Module {
	enum ParamId {
		VIEW_PARAM,
		METHOD_PARAM,
		RANGE_PARAM,
		TIME_PARAM,
		FREEZE_BUTTON_PARAM,
		FREEZE_MODE_SWITCH_PARAM,
		ORDER_PARAM,
		SOURCES_PARAM,
		HIGHPASS_PARAM,
		LOWPASS_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		AMBI_INPUT,
		FREEZE_CV_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		AMBI_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		CH1_LED_LIGHT,
		CH2_LED_LIGHT,
		CH3_LED_LIGHT,
		CH4_LED_LIGHT,
		CH5_LED_LIGHT,
		CH6_LED_LIGHT,
		CH7_LED_LIGHT,
		CH8_LED_LIGHT,
		CH9_LED_LIGHT,
		CH10_LED_LIGHT,
		CH11_LED_LIGHT,
		CH12_LED_LIGHT,
		CH13_LED_LIGHT,
		CH14_LED_LIGHT,
		CH15_LED_LIGHT,
		CH16_LED_LIGHT,
		LIGHTS_LEN
	};

	/** ACN channels, i.e. what a 3rd-order cable carries. */
	enum {
		NUM_CHANNELS = 16
	};

	PowerMap powerMap;
	dsp::ClockDivider controlDivider;
	dsp::ClockDivider lightDivider;
	dsp::SchmittTrigger freezeTrigger;

	/** Peak of the input channels since the last light update. */
	float peaks[NUM_CHANNELS] = {};

	/** State of the freeze CV gate, to act on its edges only. */
	bool gateHigh = false;
	/** Set while there is nothing to analyse. */
	bool idle = false;

	/** Display preferences, which are not parameters: they change nothing of
	 * the analysis. sp4t::PowerMapDisplay::ColorMap and the direction labels. */
	int scaleMode = Display::SCALE_ABSOLUTE;
	int colorMap = Display::COLOR_INFERNO;
	bool showLabels = true;

	/** When the screen was last drawn, which the map thread reads: there is no
	 * point computing a map nobody is looking at. */
	std::atomic<double> drawnTime{0.0};

	std::thread mapThread;
	std::mutex mapMutex;
	std::condition_variable mapCondition;
	bool mapRunning = true;

	SP4TPowerMap() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configSwitch(
			VIEW_PARAM, 0.f, (float) (Display::NUM_VIEWS - 1), (float) Display::VIEW_HAMMER, "View", VIEW_NAMES);
		configSwitch(
			METHOD_PARAM, 0.f, (float) (METHOD_NAMES.size() - 1), (float) PowerMap::METHOD_PWD, "Method", METHOD_NAMES);
		// 35 dB by default, which suits the absolute scale the screen starts
		// on: a field at full level then fills most of the scale and a quiet
		// one dims away, where a narrow range would leave anything more than a
		// few dB down in the dark. On the relative scale the beamformer maps
		// want it a good deal lower -- a 3rd-order PWD map of two sources
		// keeps about 80% of the sphere within 12 dB of its peak -- and the
		// subspace maps want it higher still.
		configParam(RANGE_PARAM, RANGE_MIN, RANGE_MAX, RANGE_DEFAULT, "Dynamic range", " dB");
		configParam(TIME_PARAM,
		            std::log2(TIME_MIN),
		            std::log2(TIME_MAX),
		            std::log2(TIME_DEFAULT),
		            "Averaging time",
		            " ms",
		            2.f,
		            1000.f);
		configSwitch(FREEZE_BUTTON_PARAM, 0.f, 1.f, 0.f, "Freeze", {"Off", "On"});
		configSwitch(FREEZE_MODE_SWITCH_PARAM,
		             0.f,
		             1.f,
		             1.f,
		             "Freeze button and CV",
		             {"Momentary (gate)", "Latching (trigger)"});
		configSwitch(ORDER_PARAM, 0.f, (float) (ORDER_NAMES.size() - 1), 0.f, "Analysis order", ORDER_NAMES);
		configSwitch(SOURCES_PARAM, 0.f, (float) (SOURCES_NAMES.size() - 1), 0.f, "Sources", SOURCES_NAMES);
		configSwitch(HIGHPASS_PARAM, 0.f, (float) (HIGHPASS_NAMES.size() - 1), 0.f, "High-pass", HIGHPASS_NAMES);
		configSwitch(LOWPASS_PARAM, 0.f, (float) (LOWPASS_NAMES.size() - 1), 0.f, "Low-pass", LOWPASS_NAMES);
		// Nothing here is worth randomizing: the module only looks at a signal,
		// and "Randomize" must not freeze the screen or blank it.
		for (int p = 0; p < PARAMS_LEN; p++)
			paramQuantities[p]->randomizeEnabled = false;

		for (int c = 0; c < NUM_CHANNELS; c++)
			configLight(CH1_LED_LIGHT + c, string::f("Channel %d level", c + 1));

		configInput(AMBI_INPUT, "Ambisonic (ACN/SN3D)");
		configInput(FREEZE_CV_INPUT, "Freeze gate/trigger");
		configOutput(AMBI_OUTPUT, "Ambisonic (ACN/SN3D)");
		configBypass(AMBI_INPUT, AMBI_OUTPUT);

		controlDivider.setDivision(16);
		lightDivider.setDivision(256);
		updateControls();

		mapThread = std::thread([this]() { runMapThread(); });
	}

	~SP4TPowerMap() override {
		{
			std::lock_guard<std::mutex> lock(mapMutex);
			mapRunning = false;
		}
		mapCondition.notify_all();
		if (mapThread.joinable())
			mapThread.join();
	}

	/** Computes the maps, off both the audio and the UI thread: one map is a
	 * few million multiply-adds, far too much for either of them. */
	void runMapThread() {
		while (true) {
			{
				std::unique_lock<std::mutex> lock(mapMutex);
				mapCondition.wait_for(lock, MAP_PERIOD);
				if (!mapRunning)
					return;
			}
			if (system::getTime() - drawnTime.load(std::memory_order_relaxed) > DRAW_TIMEOUT)
				continue;
			powerMap.update();
		}
	}

	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		powerMap.setSampleRate(e.sampleRate);
		updateControls();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		scaleMode = Display::SCALE_ABSOLUTE;
		colorMap = Display::COLOR_INFERNO;
		showLabels = true;
		freezeTrigger.reset();
		gateHigh = false;
		powerMap.reset();
		updateControls();
	}

	/** Reads the controls and the freeze CV. None of those needs audio-rate
	 * accuracy: a division of 16 samples is well under the 1 ms of the shortest
	 * trigger of the voltage standard. */
	void updateControls() {
		// The order of the input signal is given by the number of channels of
		// the polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3). The
		// order of a cable that has gone is kept, so that the map on screen
		// stays the one it was analysing.
		int channels = inputs[AMBI_INPUT].getChannels();
		if (channels >= 4)
			powerMap.setInputOrder((int) std::floor(std::sqrt((float) channels)) - 1);

		powerMap.setOrder((int) params[ORDER_PARAM].getValue());
		powerMap.setAveragingTime(std::pow(2.f, params[TIME_PARAM].getValue()));
		powerMap.setBand(HIGHPASS_HZ[(int) params[HIGHPASS_PARAM].getValue()],
		                 LOWPASS_HZ[(int) params[LOWPASS_PARAM].getValue()]);
		powerMap.setMethod((int) params[METHOD_PARAM].getValue());
		powerMap.setNumSources((int) params[SOURCES_PARAM].getValue() + 1);

		// The freeze state is the value of the button, so it is saved with the
		// patch and the lit cap always shows it. The CV sets that state, as a
		// click does: a trigger toggles it in the LATCH position, a gate follows
		// it in the MOM one.
		Param& button = params[FREEZE_BUTTON_PARAM];
		bool triggered = freezeTrigger.process(inputs[FREEZE_CV_INPUT].getVoltage(), 0.1f, 1.f);
		bool high = freezeTrigger.isHigh();
		if (params[FREEZE_MODE_SWITCH_PARAM].getValue() > 0.5f) {
			if (triggered)
				button.setValue(button.getValue() > 0.5f ? 0.f : 1.f);
		}
		else if (high != gateHigh) {
			button.setValue(high ? 1.f : 0.f);
		}
		gateHigh = high;
	}

	void process(const ProcessArgs& args) override {
		// Read while idle as well, so that a cable plugged back in takes effect
		// at once rather than at the next control tick.
		if (controlDivider.process() || idle)
			updateControls();

		// The output carries the input unchanged, whatever the settings and
		// whether or not the map is frozen.
		int channels = inputs[AMBI_INPUT].getChannels();
		outputs[AMBI_OUTPUT].setChannels(channels);
		for (int c = 0; c < channels; c++)
			outputs[AMBI_OUTPUT].setVoltage(inputs[AMBI_INPUT].getVoltage(c), c);

		// The LEDs show the peak of the audio-rate input channels, full scale at
		// 5 V with a cube-root response so that quiet signals still show
		// brightly, as on the decoders. They are the one thing here that an
		// input of fewer than four channels still has something to say about:
		// the channels in use light up whether or not they make an ambisonic
		// signal.
		for (int c = 0; c < std::min(channels, (int) NUM_CHANNELS); c++)
			peaks[c] = std::fmax(peaks[c], std::fabs(inputs[AMBI_INPUT].getVoltage(c)));
		if (lightDivider.process()) {
			float deltaTime = args.sampleTime * lightDivider.getDivision();
			for (int c = 0; c < NUM_CHANNELS; c++) {
				float brightness = c < channels ? std::cbrt(std::fmin(peaks[c] / 5.f, 1.f)) : 0.f;
				lights[CH1_LED_LIGHT + c].setBrightnessSmooth(brightness, deltaTime);
				peaks[c] = 0.f;
			}
		}

		// The analysis answers the input jack alone: the map is what the module
		// is for, so it carries on with the output unpatched.
		if (channels < 4) {
			if (!idle) {
				idle = true;
				powerMap.reset();
			}
			return;
		}
		idle = false;

		float in[PowerMap::MAX_NUM_SH] = {};
		for (int j = 0; j < powerMap.getNumSH(); j++)
			in[j] = inputs[AMBI_INPUT].getVoltage(j);
		powerMap.process(in);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "scaleMode", json_integer(scaleMode));
		json_object_set_new(rootJ, "colorMap", json_integer(colorMap));
		json_object_set_new(rootJ, "showLabels", json_boolean(showLabels));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* scaleModeJ = json_object_get(rootJ, "scaleMode");
		if (scaleModeJ)
			scaleMode = math::clamp((int) json_integer_value(scaleModeJ), 0, (int) Display::NUM_SCALE_MODES - 1);
		json_t* colorMapJ = json_object_get(rootJ, "colorMap");
		if (colorMapJ)
			colorMap = math::clamp((int) json_integer_value(colorMapJ), 0, (int) Display::NUM_COLOR_MAPS - 1);
		json_t* showLabelsJ = json_object_get(rootJ, "showLabels");
		if (showLabelsJ)
			showLabels = json_boolean_value(showLabelsJ);
	}
};


struct SP4TPowerMapWidget : ModuleWidget {
	Display* display;

	SP4TPowerMapWidget(SP4TPowerMap* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TPowerMap.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TPowerMap-dark.svg")));

		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		display = createWidget<Display>(mm2px(Vec(1.728, 11.5)));
		display->box.size = mm2px(Vec(87.984, 64.5));
		addChild(display);

		sp4t::ParamChoice* viewChoice = new sp4t::ParamChoice;
		viewChoice->module = module;
		viewChoice->paramId = SP4TPowerMap::VIEW_PARAM;
		viewChoice->title = "View";
		viewChoice->defaultValue = Display::VIEW_HAMMER;
		viewChoice->texts = &VIEW_TEXT;
		viewChoice->names = &VIEW_NAMES;
		viewChoice->box.pos = mm2px(Vec(1.728, 82.034));
		viewChoice->box.size = mm2px(Vec(30.0, 6.0));
		addChild(viewChoice);

		sp4t::ParamChoice* methodChoice = new sp4t::ParamChoice;
		methodChoice->module = module;
		methodChoice->paramId = SP4TPowerMap::METHOD_PARAM;
		methodChoice->title = "Method";
		methodChoice->texts = &METHOD_TEXT;
		methodChoice->names = &METHOD_NAMES;
		methodChoice->box.pos = mm2px(Vec(1.728, 93.0));
		methodChoice->box.size = mm2px(Vec(30.0, 6.0));
		addChild(methodChoice);

		addParam(createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(39.9, 87.846)), module, SP4TPowerMap::RANGE_PARAM));
		addParam(createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(53.9, 87.846)), module, SP4TPowerMap::TIME_PARAM));

		SP4TModeButton* freeze =
			createParamCentered<SP4TModeButton>(mm2px(Vec(67.9, 87.846)), module, SP4TPowerMap::FREEZE_BUTTON_PARAM);
		freeze->modeParamId = SP4TPowerMap::FREEZE_MODE_SWITCH_PARAM;
		addParam(freeze);
		addParam(createParamCentered<SP4TSwitchTwo>(
			mm2px(Vec(67.9, 97.703)), module, SP4TPowerMap::FREEZE_MODE_SWITCH_PARAM));

		// One LED per ACN channel of the input, in three columns under the
		// right end of the screen, one per order: the four channels of a
		// 1st-order signal, the five more of a 2nd-order one and the seven of
		// a 3rd-order one, the channels running down each column and the
		// column number on the panel above it.
		const int columnChannels[] = {4, 5, 7};
		const float ledX[] = {79.145f, 82.645f, 86.145f};
		const float ledY = 83.7f;
		for (int col = 0, c = 0; col < 3; col++) {
			for (int i = 0; i < columnChannels[col]; i++, c++) {
				// The LEDs are 3 mm apart, so the glow stops right after the
				// rim, as on Gain.
				SP4TSignalLight* light = createLightCentered<SP4TSignalLight>(
					mm2px(Vec(ledX[col], ledY + 3.f * i)), module, SP4TPowerMap::CH1_LED_LIGHT + c);
				light->haloSpread = 1.5f;
				addChild(light);
			}
		}

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(10.065, 114.0)), module, SP4TPowerMap::AMBI_INPUT));
		addOutput(createOutputCentered<SP4TAmbiPort>(mm2px(Vec(22.065, 114.0)), module, SP4TPowerMap::AMBI_OUTPUT));
		addInput(
			createInputCentered<ThemedPJ301MPort>(mm2px(Vec(67.9, 108.969)), module, SP4TPowerMap::FREEZE_CV_INPUT));
	}

	void step() override {
		SP4TPowerMap* module = getModule<SP4TPowerMap>();
		if (module) {
			display->view = (int) module->params[SP4TPowerMap::VIEW_PARAM].getValue();
			display->rangeDb = module->params[SP4TPowerMap::RANGE_PARAM].getValue();
			display->scaleMode = module->scaleMode;
			display->colorMap = module->colorMap;
			display->showLabels = module->showLabels;

			int channels = module->inputs[SP4TPowerMap::AMBI_INPUT].getChannels();
			display->state = channels == 0  ? Display::STATE_NO_INPUT
			                 : channels < 4 ? Display::STATE_NOT_AMBISONIC
			                                : Display::STATE_MAP;

			// A frozen screen keeps the map it has; the analysis carries on in
			// the background, so unfreezing shows the sound field at once.
			const PowerMap::MapFrame* frame = module->powerMap.readMap();
			bool frozen = module->params[SP4TPowerMap::FREEZE_BUTTON_PARAM].getValue() > 0.5f;
			if (frame && !frozen)
				display->setMap(frame->value, frame->peak, frame->absolute, frame->blank);

			module->drawnTime.store(display->drawnTime, std::memory_order_relaxed);
		}
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		SP4TPowerMap* module = getModule<SP4TPowerMap>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("View", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TPowerMap::VIEW_PARAM, "View", VIEW_NAMES);
		}));
		menu->addChild(createSubmenuItem("Method", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TPowerMap::METHOD_PARAM, "Method", METHOD_NAMES);
		}));
		menu->addChild(createSubmenuItem("Analysis order", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TPowerMap::ORDER_PARAM, "Analysis order", ORDER_NAMES);
		}));
		// The number of sources is what the subspace methods look for; the two
		// beamformers have no use for it.
		int method = (int) module->params[SP4TPowerMap::METHOD_PARAM].getValue();
		bool subspace = method == PowerMap::METHOD_MUSIC || method == PowerMap::METHOD_MIN_NORM;
		menu->addChild(createSubmenuItem("Number of sources (MUSIC / min-norm)", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TPowerMap::SOURCES_PARAM, "Sources", SOURCES_NAMES, !subspace);
		}));
		menu->addChild(createSubmenuItem("High-pass", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TPowerMap::HIGHPASS_PARAM, "High-pass", HIGHPASS_NAMES);
		}));
		menu->addChild(createSubmenuItem("Low-pass", "", [=](Menu* sub) {
			sp4t::appendParamMenu(sub, module, SP4TPowerMap::LOWPASS_PARAM, "Low-pass", LOWPASS_NAMES);
		}));
		menu->addChild(createIndexPtrSubmenuItem("Scale", Display::getScaleModeLabels(), &module->scaleMode));
		menu->addChild(createIndexPtrSubmenuItem("Colour map", Display::getColorMapLabels(), &module->colorMap));
		menu->addChild(createBoolPtrMenuItem("Show map labels", "", &module->showLabels));
	}
};


Model* modelNun4takSP4TPowerMap = createModel<SP4TPowerMap, SP4TPowerMapWidget>("SP4T-Power-Map");
