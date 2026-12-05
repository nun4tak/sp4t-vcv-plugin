#include "plugin.hpp"
#include "components.hpp"
#include "AmbisonicDisplay.hpp"
#include "AmbiEncoder.hpp"
#include "ChannelLayout.hpp"

#include <algorithm>
#include <cmath>
#include <string>


namespace {

using Encoder = sp4t::AmbiEncoder;
using Layout = sp4t::ChannelLayout;

enum {
	NUM_CHANNELS = Layout::NUM_CHANNELS,
	NUM_PAGES = Layout::NUM_PAGES,
};

/** What becomes of the channels marked as LFE, which have no direction to be
 * encoded from. */
enum LfeMode {
	/** Added to the omni (W) channel, where a non-directional signal belongs
	 * and where SP4T Channels Out takes its own LFE feed from. */
	LFE_OMNI,
	LFE_IGNORED,
	NUM_LFE_MODES
};

} // namespace


struct SP4TChannelsIn : Module {
	enum ParamId {
		PREV_LAYOUT_PARAM,
		NEXT_LAYOUT_PARAM,
		PREV_PAGE_PARAM,
		NEXT_PAGE_PARAM,
		ORDER_PARAM,
		CH_AZ_PARAM,
		CH_ELEV_PARAM = CH_AZ_PARAM + NUM_CHANNELS,
		CH_STATE_PARAM = CH_ELEV_PARAM + NUM_CHANNELS,
		PARAMS_LEN = CH_STATE_PARAM + NUM_CHANNELS
	};
	enum InputId {
		CH_INPUT,
		POLY_INPUT = CH_INPUT + NUM_CHANNELS,
		INPUTS_LEN
	};
	enum OutputId {
		AMBI_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		CH_LED_LIGHT,
		PAGE_LED_LIGHT = CH_LED_LIGHT + NUM_CHANNELS,
		LIGHTS_LEN = PAGE_LED_LIGHT + NUM_PAGES
	};

	Encoder encoder{NUM_CHANNELS};
	dsp::ClockDivider controlDivider;
	dsp::ClockDivider lightDivider;

	/** The channels this module encodes from, shared with Channels Out. */
	Layout layout;

	/** sp4t::AmbisonicDisplay::ViewMode */
	int viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;
	/** sp4t::AmbisonicDisplay source label scale. */
	float labelScale = 1.f;
	int lfeMode = LFE_OMNI;

	/** The channel each encoder source reads, and how many there are: only
	 * the directional channels are encoded, packed from the first source. */
	int sourceChannel[NUM_CHANNELS] = {};
	int numSources = 0;
	/** Channels carrying the LFE feed, and those in use at all. */
	bool lfeChannel[NUM_CHANNELS] = {};
	bool usedChannel[NUM_CHANNELS] = {};

	/** Peak of each channel input since the last light update. */
	float peaks[NUM_CHANNELS] = {};

	/** Set while there is nothing to encode. */
	bool idle = false;

	SP4TChannelsIn() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configButton(PREV_LAYOUT_PARAM, "Previous layout");
		configButton(NEXT_LAYOUT_PARAM, "Next layout");
		configButton(PREV_PAGE_PARAM, "Previous page");
		configButton(NEXT_PAGE_PARAM, "Next page");
		configSwitch(ORDER_PARAM, 0.f, 2.f, 0.f, "Ambisonic order", {"1st (FOA)", "2nd (HOA-2)", "3rd (HOA-3)"});
		// "Randomize" would press the buttons, which turns the page or loads
		// a layout.
		for (int p = PREV_LAYOUT_PARAM; p <= NEXT_PAGE_PARAM; p++)
			paramQuantities[p]->randomizeEnabled = false;

		layout.config(this, CH_AZ_PARAM, CH_ELEV_PARAM, CH_STATE_PARAM);
		for (int c = 0; c < NUM_CHANNELS; c++) {
			configInput(CH_INPUT + c, string::f("Channel %d", c + 1));
			configLight(CH_LED_LIGHT + c, string::f("Channel %d level", c + 1));
		}
		configInput(POLY_INPUT, "All channels (polyphonic)");
		configOutput(AMBI_OUTPUT, "Ambisonic (ACN/SN3D)");
		for (int p = 0; p < NUM_PAGES; p++)
			configLight(PAGE_LED_LIGHT + p, string::f("Table page %d", p + 1));

		// Every channel encodes at unity, as the sources of Source4 In do:
		// the levels are the patch's business, not the encoder's.
		encoder.setPostScaling(false);

		controlDivider.setDivision(16);
		lightDivider.setDivision(256);
		updateControls();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		layout.reset();
		viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;
		labelScale = 1.f;
		lfeMode = LFE_OMNI;
		encoder.reset();
		updateControls();
	}

	/** The signal of a channel: its own jack, or the matching channel of the
	 * polyphonic input when nothing is patched into it. */
	float channelVoltage(int channel) {
		if (inputs[CH_INPUT + channel].isConnected())
			return inputs[CH_INPUT + channel].getVoltage();
		return inputs[POLY_INPUT].getVoltage(channel);
	}

	/** Reads the channel table into the encoder: one source per directional
	 * channel, at the direction that channel was given. */
	void updateControls() {
		numSources = 0;
		for (int c = 0; c < NUM_CHANNELS; c++) {
			int state = layout.state(c);
			usedChannel[c] = state != Layout::UNUSED;
			lfeChannel[c] = Layout::isLfe(state);
			if (state != Layout::DIRECTIONAL)
				continue;
			sourceChannel[numSources] = c;
			encoder.setSourceDirection(numSources, layout.angle(c, false), layout.angle(c, true));
			numSources++;
		}
		// The encoder always has at least one source; with no directional
		// channel it is fed silence.
		encoder.setNumSources(std::max(numSources, 1));
		encoder.setOrder((int) params[ORDER_PARAM].getValue() + 1);
	}

	void process(const ProcessArgs& args) override {
		// Encoding starts as soon as there is something to encode, whether or
		// not the output is patched, so that the LEDs answer the inputs.
		bool connected = inputs[POLY_INPUT].isConnected();
		for (int c = 0; c < NUM_CHANNELS && !connected; c++)
			connected = inputs[CH_INPUT + c].isConnected();

		// The table is read again the moment a cable is plugged back in, so
		// that the encoder does not wait for the next control tick.
		if (controlDivider.process() || (idle && connected))
			updateControls();

		if (!connected) {
			if (!idle) {
				idle = true;
				encoder.reset();
				outputs[AMBI_OUTPUT].setChannels(encoder.getNumSH());
				outputs[AMBI_OUTPUT].clearVoltages();
				for (int c = 0; c < NUM_CHANNELS; c++) {
					peaks[c] = 0.f;
					lights[CH_LED_LIGHT + c].setBrightness(0.f);
				}
			}
			updatePageLights();
			return;
		}
		idle = false;

		// The directional channels become the encoder's sources; the LFE ones
		// have no direction and are summed on their own.
		float in[NUM_CHANNELS] = {};
		float lfeSum = 0.f;
		float voltage[NUM_CHANNELS];
		for (int c = 0; c < NUM_CHANNELS; c++) {
			voltage[c] = usedChannel[c] ? channelVoltage(c) : 0.f;
			peaks[c] = std::fmax(peaks[c], std::fabs(voltage[c]));
			if (lfeChannel[c])
				lfeSum += voltage[c];
		}
		for (int s = 0; s < numSources; s++)
			in[s] = voltage[sourceChannel[s]];

		float out[Encoder::MAX_NUM_SH] = {};
		encoder.process(in, out);

		// An LFE carries no direction, so it goes to the omni channel, which
		// is where a non-directional signal belongs.
		if (lfeMode == LFE_OMNI)
			out[0] += lfeSum;

		int numSH = encoder.getNumSH();
		outputs[AMBI_OUTPUT].setChannels(numSH);
		for (int j = 0; j < numSH; j++)
			outputs[AMBI_OUTPUT].setVoltage(out[j], j);

		// The LEDs show the peak of the audio-rate channel inputs, full scale
		// at 5 V with a cube-root response so that quiet signals still show.
		if (lightDivider.process()) {
			float deltaTime = args.sampleTime * lightDivider.getDivision();
			for (int c = 0; c < NUM_CHANNELS; c++) {
				float brightness = usedChannel[c] ? std::cbrt(std::fmin(peaks[c] / 5.f, 1.f)) : 0.f;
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
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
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
	}
};


struct SP4TChannelsInWidget : ModuleWidget {
	sp4t::AmbisonicDisplay* display;
	sp4t::ChannelTable* table;
	dsp::BooleanTrigger buttonTriggers[4];

	/** Stands in for the module's own layout in the browser, where there is
	 * none: with no module of its own it reads the default one. */
	sp4t::ChannelLayout browserLayout;
	sp4t::ChannelLayout* layout = nullptr;

	SP4TChannelsInWidget(SP4TChannelsIn* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TChannelsIn.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TChannelsIn-dark.svg")));
		layout = module ? &module->layout : &browserLayout;

		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ThemedScrew>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		display = createWidget<sp4t::AmbisonicDisplay>(mm2px(Vec(23.792, 11.5)));
		display->box.size = mm2px(Vec(45.6, 34.039));
		addChild(display);

		sp4t::ChannelScreenNote* note = new sp4t::ChannelScreenNote;
		note->layout = layout;
		note->box.pos = display->box.pos;
		note->box.size = display->box.size;
		addChild(note);

		sp4t::ChannelLayoutChoice* choice = new sp4t::ChannelLayoutChoice;
		choice->layout = layout;
		choice->box.pos = mm2px(Vec(32.792, 52.8));
		choice->box.size = mm2px(Vec(27.6, 6.0));
		addChild(choice);

		addParam(
			createParamCentered<SP4TActionButton>(mm2px(Vec(28.592, 55.8)), module, SP4TChannelsIn::PREV_LAYOUT_PARAM));
		addParam(
			createParamCentered<SP4TActionButton>(mm2px(Vec(64.592, 55.8)), module, SP4TChannelsIn::NEXT_LAYOUT_PARAM));

		table = new sp4t::ChannelTable(layout);
		table->box.pos = mm2px(Vec(23.792, 70.4));
		addChild(table);

		addParam(
			createParamCentered<SP4TActionButton>(mm2px(Vec(28.7, 114.0)), module, SP4TChannelsIn::PREV_PAGE_PARAM));
		addParam(
			createParamCentered<SP4TActionButton>(mm2px(Vec(41.5, 114.0)), module, SP4TChannelsIn::NEXT_PAGE_PARAM));

		// The page LEDs are a 2 x 2 block, read like the channel jacks: pages
		// 1 and 2 on the top row, 3 and 4 below.
		static const float pageX[2] = {33.6f, 36.6f};
		static const float pageY[2] = {112.5f, 115.5f};
		for (int p = 0; p < NUM_PAGES; p++) {
			SP4TSignalLight* light = createLightCentered<SP4TSignalLight>(
				mm2px(Vec(pageX[p % 2], pageY[p / 2])), module, SP4TChannelsIn::PAGE_LED_LIGHT + p);
			light->haloSpread = 1.5f;
			addChild(light);
		}

		addParam(createParamCentered<SP4TSwitchThree>(mm2px(Vec(51.7855, 114.0)), module, SP4TChannelsIn::ORDER_PARAM));
		addOutput(createOutputCentered<SP4TAmbiPort>(mm2px(Vec(64.1, 114.0)), module, SP4TChannelsIn::AMBI_OUTPUT));

		// The channel inputs, two per row, numbered row by row.
		for (int c = 0; c < NUM_CHANNELS; c++) {
			float x = (c % 2) ? 16.85f : 6.6f;
			float ledX = (c % 2) ? 13.75f : 3.5f;
			float y = 19.4f + (c / 2) * 11.25f;
			addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(x, y)), module, SP4TChannelsIn::CH_INPUT + c));
			addChild(createLightCentered<SP4TSignalLight>(
				mm2px(Vec(ledX, 13.55f + (c / 2) * 11.25f)), module, SP4TChannelsIn::CH_LED_LIGHT + c));
		}

		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(11.725, 114.0)), module, SP4TChannelsIn::POLY_INPUT));
	}

	/** The panel buttons are read here rather than in the audio thread: they
	 * turn the page and load layouts, which belongs to the UI (and, for a
	 * layout, to the undo history). */
	void step() override {
		SP4TChannelsIn* module = getModule<SP4TChannelsIn>();
		if (module) {
			if (buttonTriggers[0].process(module->params[SP4TChannelsIn::PREV_LAYOUT_PARAM].getValue() > 0.f))
				layout->stepPreset(-1);
			if (buttonTriggers[1].process(module->params[SP4TChannelsIn::NEXT_LAYOUT_PARAM].getValue() > 0.f))
				layout->stepPreset(1);
			if (buttonTriggers[2].process(module->params[SP4TChannelsIn::PREV_PAGE_PARAM].getValue() > 0.f))
				table->setPage((layout->page + NUM_PAGES - 1) % NUM_PAGES);
			if (buttonTriggers[3].process(module->params[SP4TChannelsIn::NEXT_PAGE_PARAM].getValue() > 0.f))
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
		SP4TChannelsIn* module = getModule<SP4TChannelsIn>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Layout", "", [=](Menu* sub) { sp4t::appendLayoutMenu(sub, layout); }));
		menu->addChild(createIndexPtrSubmenuItem("LFE channels", {"Added to omni (W)", "Ignored"}, &module->lfeMode));
		menu->addChild(
			createIndexPtrSubmenuItem("3D view mode", sp4t::AmbisonicDisplay::getViewModeLabels(), &module->viewMode));
		menu->addChild(sp4t::createLabelScaleMenuItem(&module->labelScale));
		menu->addChild(createBoolPtrMenuItem("Show current page only", "", &layout->screenPageOnly));
	}
};


Model* modelNun4takSP4TChannelsIn = createModel<SP4TChannelsIn, SP4TChannelsInWidget>("SP4T-Channels-In");
