#include "plugin.hpp"
#include "components.hpp"
#include "AmbisonicDisplay.hpp"
#include "AmbiSpeakerDecoder.hpp"
#include "ChannelLayout.hpp"

#include <algorithm>
#include <cmath>
#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>
#include <vector>


namespace {

using Decoder = sp4t::AmbiSpeakerDecoder;

using Layout = sp4t::ChannelLayout;

enum {
	NUM_CHANNELS = Layout::NUM_CHANNELS,
	NUM_PAGES = Layout::NUM_PAGES,
};

/** What the LFE channels carry. */
enum LfeMode {
	LFE_SILENT,
	LFE_OMNI,
	NUM_LFE_MODES
};

/** Cutoff of the LFE low-pass, in Hz, and its 4th-order Linkwitz-Riley Q. */
const float LFE_CUTOFF = 120.f;
const float LR4_Q = 0.70710678f;

/** How long the decoder keeps running after the last cable has gone, in
 * seconds: enough for the crossover filters to ring out. */
const float FLUSH_TIME = 0.1f;

const float CROSSOVER_FREQS[] = {200.f, 400.f, 800.f, 1600.f};
const int NUM_CROSSOVER_FREQS = 4;

} // namespace


struct SP4TChannelsOut : Module {
	enum ParamId {
		PREV_LAYOUT_PARAM,
		NEXT_LAYOUT_PARAM,
		PREV_PAGE_PARAM,
		NEXT_PAGE_PARAM,
		CH_AZ_PARAM,
		CH_ELEV_PARAM = CH_AZ_PARAM + NUM_CHANNELS,
		CH_STATE_PARAM = CH_ELEV_PARAM + NUM_CHANNELS,
		PARAMS_LEN = CH_STATE_PARAM + NUM_CHANNELS
	};
	enum InputId {
		AMBI_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		CH_OUTPUT,
		POLY_OUTPUT = CH_OUTPUT + NUM_CHANNELS,
		OUTPUTS_LEN
	};
	enum LightId {
		CH_LED_LIGHT,
		PAGE_LED_LIGHT = CH_LED_LIGHT + NUM_CHANNELS,
		LIGHTS_LEN = PAGE_LED_LIGHT + NUM_PAGES
	};

	Decoder decoder;
	Decoder::Options options;
	dsp::ClockDivider controlDivider;
	dsp::ClockDivider lightDivider;

	/** The channels this module decodes to, shared with Channels In. */
	Layout layout;
	/** sp4t::AmbisonicDisplay::ViewMode */
	int viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;
	/** sp4t::AmbisonicDisplay source label scale. */
	float labelScale = 1.f;
	int lfeMode = LFE_SILENT;

	/** Highest used channel, i.e. how many the POLY output carries. */
	int numChannels = 0;
	/** Channels carrying the LFE feed, read once per control tick. */
	bool lfeChannel[NUM_CHANNELS] = {};

	/** Peak of each channel output since the last light update. */
	float peaks[NUM_CHANNELS] = {};

	/** 4th-order Linkwitz-Riley low-pass of the LFE feed. */
	dsp::BiquadFilter lfeLowPass[2];

	/** Set while the decoding is skipped, i.e. while there is nothing to
	 * decode. */
	bool idle = false;
	int flushSamples = 0;
	int flushLength = 0;

	// Designing a decoding matrix takes a few milliseconds and allocates, so
	// it is left to a worker thread, as in the Ears Out module.
	std::thread worker;
	std::mutex workerMutex;
	std::condition_variable workerCv;
	Decoder::Options workerOptions;
	bool workerDirty = false;
	bool workerQuit = false;

	SP4TChannelsOut() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configButton(PREV_LAYOUT_PARAM, "Previous layout");
		configButton(NEXT_LAYOUT_PARAM, "Next layout");
		configButton(PREV_PAGE_PARAM, "Previous page");
		configButton(NEXT_PAGE_PARAM, "Next page");
		// "Randomize" would press them, which turns the page or loads a layout.
		for (int p = PREV_LAYOUT_PARAM; p <= NEXT_PAGE_PARAM; p++)
			paramQuantities[p]->randomizeEnabled = false;

		layout.config(this, CH_AZ_PARAM, CH_ELEV_PARAM, CH_STATE_PARAM);
		for (int c = 0; c < NUM_CHANNELS; c++) {
			configOutput(CH_OUTPUT + c, string::f("Channel %d", c + 1));
			configLight(CH_LED_LIGHT + c, string::f("Channel %d level", c + 1));
		}

		configInput(AMBI_INPUT, "Ambisonic (ACN/SN3D)");
		configOutput(POLY_OUTPUT, "All channels (polyphonic)");
		for (int p = 0; p < NUM_PAGES; p++)
			configLight(PAGE_LED_LIGHT + p, string::f("Table page %d", p + 1));

		controlDivider.setDivision(16);
		lightDivider.setDivision(256);

		worker = std::thread(&SP4TChannelsOut::workerLoop, this);
	}

	~SP4TChannelsOut() {
		{
			std::lock_guard<std::mutex> lock(workerMutex);
			workerQuit = true;
		}
		workerCv.notify_one();
		worker.join();
	}

	void workerLoop() {
		std::unique_lock<std::mutex> lock(workerMutex);
		while (true) {
			workerCv.wait(lock, [this] { return workerQuit || workerDirty; });
			if (workerQuit)
				break;
			Decoder::Options pending = workerOptions;
			workerDirty = false;
			lock.unlock();
			decoder.build(pending);
			lock.lock();
		}
	}

	void requestBuild() {
		{
			std::lock_guard<std::mutex> lock(workerMutex);
			workerOptions = options;
			workerDirty = true;
		}
		workerCv.notify_one();
	}

	/** Reads the channel parameters into the decoding options, and asks for a
	 * new set of matrices if they changed. */
	void updateLayout() {
		Decoder::Options newOptions = options;
		newOptions.numChannels = 0;
		for (int c = 0; c < NUM_CHANNELS; c++) {
			int state = layout.state(c);
			newOptions.isSpeaker[c] = state == Layout::DIRECTIONAL;
			lfeChannel[c] = Layout::isLfe(state);
			newOptions.azimuth[c] = params[CH_AZ_PARAM + c].getValue();
			newOptions.elevation[c] = params[CH_ELEV_PARAM + c].getValue();
			if (state != Layout::UNUSED)
				newOptions.numChannels = c + 1;
		}
		numChannels = newOptions.numChannels;
		setOptions(newOptions);
	}

	void setOptions(const Decoder::Options& newOptions) {
		if (newOptions == options)
			return;
		options = newOptions;
		requestBuild();
	}

	/** Also called when the module is added to the engine, i.e. this is where
	 * the first set of matrices is requested. */
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		Decoder::Options newOptions = options;
		newOptions.sampleRate = e.sampleRate;
		setOptions(newOptions);

		flushLength = (int) (FLUSH_TIME * e.sampleRate);
		float f = LFE_CUTOFF / e.sampleRate;
		for (int i = 0; i < 2; i++)
			lfeLowPass[i].setParameters(dsp::BiquadFilter::LOWPASS, f, LR4_Q, 1.f);
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		layout.reset();
		viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;
		labelScale = 1.f;
		lfeMode = LFE_SILENT;

		Decoder::Options defaults;
		defaults.sampleRate = options.sampleRate;
		options = defaults;
		updateLayout();
		requestBuild();
		decoder.reset();
	}

	void process(const ProcessArgs& args) override {
		if (controlDivider.process() || idle) {
			updateLayout();
			// The order of the input signal is given by the number of channels
			// of the polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3).
			int channels = inputs[AMBI_INPUT].getChannels();
			decoder.setOrder((int) std::floor(std::sqrt((float) channels)) - 1);
		}

		// Decoding starts as soon as there is something to decode, whether or
		// not an output is patched, so that the LEDs answer the input. This is
		// what every decoder of the plugin does.
		bool connected = inputs[AMBI_INPUT].isConnected() && numChannels > 0;

		// Keep decoding until the crossover filters have rung out, so that
		// unplugging a cable does not cut the output short.
		if (connected)
			flushSamples = flushLength;
		else if (flushSamples > 0)
			flushSamples--;

		if (!connected && flushSamples == 0) {
			if (!idle) {
				idle = true;
				decoder.reset();
				lfeLowPass[0].reset();
				lfeLowPass[1].reset();
				for (int c = 0; c < NUM_CHANNELS; c++) {
					peaks[c] = 0.f;
					lights[CH_LED_LIGHT + c].setBrightness(0.f);
					outputs[CH_OUTPUT + c].setVoltage(0.f);
				}
				outputs[POLY_OUTPUT].setChannels(std::max(numChannels, 1));
				outputs[POLY_OUTPUT].clearVoltages();
			}
			updatePageLights();
			return;
		}
		idle = false;

		float in[Decoder::MAX_NUM_SH] = {};
		for (int c = 0; c < decoder.getNumSH(); c++)
			in[c] = inputs[AMBI_INPUT].getVoltage(c);

		float out[Decoder::MAX_CHANNELS];
		decoder.process(in, out);

		// The decoder leaves the rows of the LFE channels silent, so they are
		// filled here: all of them carry the same feed.
		float lfe = 0.f;
		if (lfeMode == LFE_OMNI)
			lfe = lfeLowPass[1].process(lfeLowPass[0].process(in[0]));
		for (int c = 0; c < numChannels; c++) {
			if (lfeChannel[c])
				out[c] = lfe;
		}

		outputs[POLY_OUTPUT].setChannels(std::max(numChannels, 1));
		for (int c = 0; c < NUM_CHANNELS; c++) {
			float v = c < numChannels ? out[c] : 0.f;
			outputs[CH_OUTPUT + c].setVoltage(v);
			if (c < numChannels)
				outputs[POLY_OUTPUT].setVoltage(v, c);
			peaks[c] = std::fmax(peaks[c], std::fabs(v));
		}

		// The LEDs show the peak of the audio-rate channel outputs, full scale
		// at 5 V with a cube-root response so that quiet signals still show.
		if (lightDivider.process()) {
			float deltaTime = args.sampleTime * lightDivider.getDivision();
			for (int c = 0; c < NUM_CHANNELS; c++) {
				float brightness = std::cbrt(std::fmin(peaks[c] / 5.f, 1.f));
				lights[CH_LED_LIGHT + c].setBrightnessSmooth(brightness, deltaTime);
				peaks[c] = 0.f;
			}
		}
		updatePageLights();
	}

	void updatePageLights() {
		for (int p = 0; p < NUM_PAGES; p++)
			lights[PAGE_LED_LIGHT + p].setBrightness(p == layout.page ? 1.f : 0.f);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		layout.toJson(rootJ);
		json_object_set_new(rootJ, "viewMode", json_integer(viewMode));
		json_object_set_new(rootJ, "labelScale", json_real(labelScale));
		json_object_set_new(rootJ, "lfeMode", json_integer(lfeMode));
		json_object_set_new(rootJ, "method", json_integer(options.method));
		json_object_set_new(rootJ, "lowMaxRE", json_boolean(options.lowMaxRE));
		json_object_set_new(rootJ, "highMaxRE", json_boolean(options.highMaxRE));
		json_object_set_new(rootJ, "dualBand", json_boolean(options.dualBand));
		json_object_set_new(rootJ, "crossover", json_real(options.crossover));
		json_object_set_new(rootJ, "lowOrder", json_integer(options.lowOrder));
		json_object_set_new(rootJ, "highOrder", json_integer(options.highOrder));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		Decoder::Options newOptions = options;

		layout.fromJson(rootJ);
		json_t* viewModeJ = json_object_get(rootJ, "viewMode");
		if (viewModeJ)
			viewMode = math::clamp((int) json_integer_value(viewModeJ), 0, sp4t::AmbisonicDisplay::VIEW_MODES_LEN - 1);
		json_t* labelScaleJ = json_object_get(rootJ, "labelScale");
		if (labelScaleJ)
			labelScale = sp4t::snapLabelScale((float) json_number_value(labelScaleJ));
		json_t* lfeModeJ = json_object_get(rootJ, "lfeMode");
		if (lfeModeJ)
			lfeMode = math::clamp((int) json_integer_value(lfeModeJ), 0, (int) NUM_LFE_MODES - 1);

		json_t* methodJ = json_object_get(rootJ, "method");
		if (methodJ) {
			int method = (int) json_integer_value(methodJ);
			if (method >= 0 && method < Decoder::NUM_METHODS)
				newOptions.method = (Decoder::Method) method;
		}
		json_t* lowMaxREJ = json_object_get(rootJ, "lowMaxRE");
		if (lowMaxREJ)
			newOptions.lowMaxRE = json_boolean_value(lowMaxREJ);
		json_t* highMaxREJ = json_object_get(rootJ, "highMaxRE");
		if (highMaxREJ)
			newOptions.highMaxRE = json_boolean_value(highMaxREJ);
		json_t* dualBandJ = json_object_get(rootJ, "dualBand");
		if (dualBandJ)
			newOptions.dualBand = json_boolean_value(dualBandJ);
		json_t* crossoverJ = json_object_get(rootJ, "crossover");
		if (crossoverJ)
			newOptions.crossover = (float) json_number_value(crossoverJ);
		json_t* lowOrderJ = json_object_get(rootJ, "lowOrder");
		if (lowOrderJ)
			newOptions.lowOrder = math::clamp((int) json_integer_value(lowOrderJ), 1, (int) Decoder::MAX_ORDER);
		json_t* highOrderJ = json_object_get(rootJ, "highOrder");
		if (highOrderJ)
			newOptions.highOrder = math::clamp((int) json_integer_value(highOrderJ), 1, (int) Decoder::MAX_ORDER);

		setOptions(newOptions);
	}
};


struct SP4TChannelsOutWidget : ModuleWidget {
	sp4t::AmbisonicDisplay* display;
	sp4t::ChannelTable* table;
	dsp::BooleanTrigger buttonTriggers[4];

	/** Stands in for the module's own layout in the browser, where there is
	 * none: with no module of its own it reads the default one. */
	sp4t::ChannelLayout browserLayout;
	sp4t::ChannelLayout* layout = nullptr;

	SP4TChannelsOutWidget(SP4TChannelsOut* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TChannelsOut.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TChannelsOut-dark.svg")));
		layout = module ? &module->layout : &browserLayout;

		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		display = createWidget<sp4t::AmbisonicDisplay>(mm2px(Vec(1.728, 11.5)));
		display->box.size = mm2px(Vec(45.6, 34.039));
		addChild(display);

		sp4t::ChannelScreenNote* note = new sp4t::ChannelScreenNote;
		note->layout = layout;
		note->box.pos = display->box.pos;
		note->box.size = display->box.size;
		addChild(note);

		sp4t::ChannelLayoutChoice* choice = new sp4t::ChannelLayoutChoice;
		choice->layout = layout;
		choice->box.pos = mm2px(Vec(10.728, 52.8));
		choice->box.size = mm2px(Vec(27.6, 6.0));
		addChild(choice);

		addParam(
			createParamCentered<SP4TActionButton>(mm2px(Vec(6.528, 55.8)), module, SP4TChannelsOut::PREV_LAYOUT_PARAM));
		addParam(createParamCentered<SP4TActionButton>(
			mm2px(Vec(42.528, 55.8)), module, SP4TChannelsOut::NEXT_LAYOUT_PARAM));

		table = new sp4t::ChannelTable(layout);
		table->box.pos = mm2px(Vec(1.728, 70.4));
		addChild(table);

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(8.756, 114.0)), module, SP4TChannelsOut::AMBI_INPUT));
		addParam(
			createParamCentered<SP4TActionButton>(mm2px(Vec(26.2, 114.0)), module, SP4TChannelsOut::PREV_PAGE_PARAM));
		addParam(
			createParamCentered<SP4TActionButton>(mm2px(Vec(39.0, 114.0)), module, SP4TChannelsOut::NEXT_PAGE_PARAM));

		// The page LEDs are a 2 x 2 block, read like the channel jacks: pages
		// 1 and 2 on the top row, 3 and 4 below.
		static const float pageX[2] = {31.1f, 34.1f};
		static const float pageY[2] = {112.5f, 115.5f};
		for (int p = 0; p < NUM_PAGES; p++) {
			SP4TSignalLight* light = createLightCentered<SP4TSignalLight>(
				mm2px(Vec(pageX[p % 2], pageY[p / 2])), module, SP4TChannelsOut::PAGE_LED_LIGHT + p);
			light->haloSpread = 1.5f;
			addChild(light);
		}

		// The channel outputs, two per row, numbered row by row.
		for (int c = 0; c < NUM_CHANNELS; c++) {
			float x = (c % 2) ? 64.6f : 54.35f;
			float ledX = (c % 2) ? 61.5f : 51.25f;
			float y = 19.4f + (c / 2) * 11.25f;
			addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(x, y)), module, SP4TChannelsOut::CH_OUTPUT + c));
			addChild(createLightCentered<SP4TSignalLight>(
				mm2px(Vec(ledX, 13.55f + (c / 2) * 11.25f)), module, SP4TChannelsOut::CH_LED_LIGHT + c));
		}

		addOutput(
			createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(59.475, 114.0)), module, SP4TChannelsOut::POLY_OUTPUT));
	}

	/** The panel buttons are read here rather than in the audio thread: they
	 * turn the page and load layouts, which belongs to the UI (and, for a
	 * layout, to the undo history). */
	void step() override {
		SP4TChannelsOut* module = getModule<SP4TChannelsOut>();
		if (module) {
			if (buttonTriggers[0].process(module->params[SP4TChannelsOut::PREV_LAYOUT_PARAM].getValue() > 0.f))
				layout->stepPreset(-1);
			if (buttonTriggers[1].process(module->params[SP4TChannelsOut::NEXT_LAYOUT_PARAM].getValue() > 0.f))
				layout->stepPreset(1);
			if (buttonTriggers[2].process(module->params[SP4TChannelsOut::PREV_PAGE_PARAM].getValue() > 0.f))
				table->setPage((layout->page + NUM_PAGES - 1) % NUM_PAGES);
			if (buttonTriggers[3].process(module->params[SP4TChannelsOut::NEXT_PAGE_PARAM].getValue() > 0.f))
				table->setPage((layout->page + 1) % NUM_PAGES);

			display->viewMode = module->viewMode;
			display->labelScale = module->labelScale;
		}

		// Also filled without a module, so that the browser shows the layout a
		// new module starts with rather than an empty screen.
		sp4t::fillChannelDisplay(layout, display);
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		SP4TChannelsOut* module = getModule<SP4TChannelsOut>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Layout", "", [=](Menu* sub) { sp4t::appendLayoutMenu(sub, layout); }));

		menu->addChild(createIndexSubmenuItem(
			"Decoding method",
			{"AllRAD", "EPAD", "SAD"},
			[=]() { return (int) module->options.method; },
			[=](int index) {
				Decoder::Options options = module->options;
				options.method = (Decoder::Method) index;
				module->setOptions(options);
			}));

		// Single-band decoding uses the high band's matrix, so its weighting is
		// the one on offer until the crossover splits the two.
		if (!module->options.dualBand) {
			menu->addChild(createBoolMenuItem(
				"Max-rE weighting",
				"",
				[=]() { return module->options.highMaxRE; },
				[=](bool enabled) {
					Decoder::Options options = module->options;
					options.highMaxRE = enabled;
					module->setOptions(options);
				}));
		}

		menu->addChild(createBoolMenuItem(
			"Dual-band decoding",
			"",
			[=]() { return module->options.dualBand; },
			[=](bool enabled) {
				Decoder::Options options = module->options;
				options.dualBand = enabled;
				module->setOptions(options);
			}));

		if (module->options.dualBand) {
			std::vector<std::string> freqLabels;
			int currentFreq = 0;
			for (int i = 0; i < NUM_CROSSOVER_FREQS; i++) {
				freqLabels.push_back(string::f("%.0f Hz", CROSSOVER_FREQS[i]));
				if (CROSSOVER_FREQS[i] == module->options.crossover)
					currentFreq = i;
			}
			menu->addChild(createIndexSubmenuItem(
				"Crossover frequency",
				freqLabels,
				[=]() { return currentFreq; },
				[=](int index) {
					Decoder::Options options = module->options;
					options.crossover = CROSSOVER_FREQS[index];
					module->setOptions(options);
				}));

			menu->addChild(createBoolMenuItem(
				"Low band max-rE",
				"",
				[=]() { return module->options.lowMaxRE; },
				[=](bool enabled) {
					Decoder::Options options = module->options;
					options.lowMaxRE = enabled;
					module->setOptions(options);
				}));
			menu->addChild(createBoolMenuItem(
				"High band max-rE",
				"",
				[=]() { return module->options.highMaxRE; },
				[=](bool enabled) {
					Decoder::Options options = module->options;
					options.highMaxRE = enabled;
					module->setOptions(options);
				}));

			std::vector<std::string> orderLabels = {"1st", "2nd", "3rd"};
			menu->addChild(createIndexSubmenuItem(
				"Low band order",
				orderLabels,
				[=]() { return module->options.lowOrder - 1; },
				[=](int index) {
					Decoder::Options options = module->options;
					options.lowOrder = index + 1;
					module->setOptions(options);
				}));
			menu->addChild(createIndexSubmenuItem(
				"High band order",
				orderLabels,
				[=]() { return module->options.highOrder - 1; },
				[=](int index) {
					Decoder::Options options = module->options;
					options.highOrder = index + 1;
					module->setOptions(options);
				}));
		}

		menu->addChild(createIndexPtrSubmenuItem("LFE feed", {"Silent", "Omni (W) below 120 Hz"}, &module->lfeMode));
		menu->addChild(
			createIndexPtrSubmenuItem("3D view mode", sp4t::AmbisonicDisplay::getViewModeLabels(), &module->viewMode));
		menu->addChild(sp4t::createLabelScaleMenuItem(&module->labelScale));
		menu->addChild(createBoolPtrMenuItem("Show current page only", "", &layout->screenPageOnly));
	}
};


Model* modelNun4takSP4TChannelsOut = createModel<SP4TChannelsOut, SP4TChannelsOutWidget>("SP4T-Channels-Out");
