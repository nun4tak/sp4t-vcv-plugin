#include "plugin.hpp"
#include "components.hpp"
#include "AmbisonicDisplay.hpp"
#include "AmbiBeamformer.hpp"
#include "BeamPatternInset.hpp"
#include "ChannelLayout.hpp"
#include "ScreenStyle.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>


namespace {

using Beamformer = sp4t::AmbiBeamformer;

using Layout = sp4t::ChannelLayout;

enum {
	NUM_BEAMS = Layout::NUM_CHANNELS,
	NUM_PAGES = Layout::NUM_PAGES,
};

/** The beam order, as the ORDER display shows it and as the menus name it. */
const std::vector<std::string> ORDER_TEXT = {"AUTO", "1", "2", "3"};
const std::vector<std::string> ORDER_NAMES = {"Auto (the order of the input)", "1st", "2nd", "3rd"};

/** The beam pattern, named in full on the PATTERN display and in the menus. */
const std::vector<std::string> PATTERN_NAMES = {"Cardioid", "Hypercardioid", "Max-rE"};

/** Lists the values of a switch parameter, the one in force checked, and sets
 * it as one undoable step. Shared by the screen displays and the right-click
 * menu, which offer the same two lists. */
void appendParamMenu(Menu* menu, Module* module, int paramId, const std::string& title,
                     const std::vector<std::string>& names) {
	int current = (int) std::round(module->params[paramId].getValue());
	for (int i = 0; i < (int) names.size(); i++) {
		menu->addChild(createCheckMenuItem(
			names[i],
			"",
			[=]() { return i == current; },
			[=]() { sp4t::setParamUndoable(module, paramId, (float) i, "set " + string::lowercase(title)); }));
	}
}


/** A switch parameter shown as a name on a screen, which opens the list of its
 * values when clicked, as the layout display does. */
struct ParamChoice : LedDisplayChoice {
	Module* module = nullptr;
	int paramId = 0;
	std::string title;
	/** What the display shows, one per value of the parameter. */
	const std::vector<std::string>* texts = nullptr;
	/** What the menu calls them, where that is not the same. */
	const std::vector<std::string>* names = nullptr;

	ParamChoice() {
		fontPath = asset::system(sp4t::LABEL_FONT);
		bgColor = nvgRGBA(0, 0, 0, 0);
		color = sp4t::SCREEN_TEXT;
		textOffset = Vec(0, 0);
	}

	/** Without a module (the browser) the value a new module starts with. */
	int value() const {
		if (!module)
			return 0;
		return math::clamp((int) std::round(module->params[paramId].getValue()), 0, (int) texts->size() - 1);
	}

	void step() override {
		text = (*texts)[value()];
		LedDisplayChoice::step();
	}

	void onAction(const ActionEvent& e) override {
		if (!module)
			return;
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(title));
		appendParamMenu(menu, module, paramId, title, names ? *names : *texts);
	}

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer == 1)
			sp4t::drawText(args.vg,
			               sp4t::LABEL_FONT,
			               11.f,
			               color,
			               NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
			               box.size.div(2),
			               text.c_str());
		OpaqueWidget::drawLayer(args, layer);
	}
};

} // namespace


struct SP4TBeamsOut : Module {
	enum ParamId {
		PREV_LAYOUT_PARAM,
		NEXT_LAYOUT_PARAM,
		PREV_PAGE_PARAM,
		NEXT_PAGE_PARAM,
		ORDER_PARAM,
		PATTERN_PARAM,
		BEAM_AZ_PARAM,
		BEAM_ELEV_PARAM = BEAM_AZ_PARAM + NUM_BEAMS,
		BEAM_STATE_PARAM = BEAM_ELEV_PARAM + NUM_BEAMS,
		PARAMS_LEN = BEAM_STATE_PARAM + NUM_BEAMS
	};
	enum InputId {
		AMBI_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		BEAM_OUTPUT,
		POLY_OUTPUT = BEAM_OUTPUT + NUM_BEAMS,
		OUTPUTS_LEN
	};
	enum LightId {
		BEAM_LED_LIGHT,
		PAGE_LED_LIGHT = BEAM_LED_LIGHT + NUM_BEAMS,
		LIGHTS_LEN = PAGE_LED_LIGHT + NUM_PAGES
	};

	Beamformer beamformer;
	dsp::ClockDivider controlDivider;
	dsp::ClockDivider lightDivider;

	/** The beams this module decodes to, on the table Channels Out shares. */
	Layout layout;
	/** sp4t::AmbisonicDisplay::ViewMode */
	int viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;

	/** Highest used beam, i.e. how many the POLY output carries. */
	int numBeams = 0;
	/** The beams in use, read once per control tick: one below `numBeams` that
	 * is not is a gap, which stays silent and dark. */
	bool usedBeam[NUM_BEAMS] = {};

	/** Peak of each beam output since the last light update. */
	float peaks[NUM_BEAMS] = {};

	/** Set while the beams are skipped, i.e. while there is nothing to decode. */
	bool idle = false;

	SP4TBeamsOut() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configButton(PREV_LAYOUT_PARAM, "Previous layout");
		configButton(NEXT_LAYOUT_PARAM, "Next layout");
		configButton(PREV_PAGE_PARAM, "Previous page");
		configButton(NEXT_PAGE_PARAM, "Next page");
		configSwitch(ORDER_PARAM, 0.f, (float) (ORDER_NAMES.size() - 1), 0.f, "Beam order", ORDER_NAMES);
		configSwitch(PATTERN_PARAM, 0.f, (float) (PATTERN_NAMES.size() - 1), 0.f, "Beam pattern", PATTERN_NAMES);
		// The beams are typed in and the two settings picked from a list, so
		// "Randomize" leaves all of them alone; it would also press the
		// buttons, which turns the page or loads a layout.
		for (int p = PREV_LAYOUT_PARAM; p <= PATTERN_PARAM; p++)
			paramQuantities[p]->randomizeEnabled = false;

		layout.config(this, BEAM_AZ_PARAM, BEAM_ELEV_PARAM, BEAM_STATE_PARAM, Layout::BEAM_STYLE);
		for (int b = 0; b < NUM_BEAMS; b++) {
			configOutput(BEAM_OUTPUT + b, string::f("Beam %d", b + 1));
			configLight(BEAM_LED_LIGHT + b, string::f("Beam %d level", b + 1));
		}

		configInput(AMBI_INPUT, "Ambisonic (ACN/SN3D)");
		configOutput(POLY_OUTPUT, "All beams (polyphonic)");
		for (int p = 0; p < NUM_PAGES; p++)
			configLight(PAGE_LED_LIGHT + p, string::f("Table page %d", p + 1));

		controlDivider.setDivision(16);
		lightDivider.setDivision(256);
		updateControls();
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		layout.reset();
		viewMode = sp4t::AmbisonicDisplay::VIEW_XY_Z_PROJECTIONS;
		beamformer.reset();
		updateControls();
	}

	/** Reads the beam table and the two settings into the beamformer. */
	void updateControls() {
		numBeams = 0;
		for (int b = 0; b < NUM_BEAMS; b++) {
			usedBeam[b] = layout.state(b) != Layout::UNUSED;
			beamformer.setBeamActive(b, usedBeam[b]);
			if (!usedBeam[b])
				continue;
			beamformer.setBeamDirection(b, layout.angle(b, false), layout.angle(b, true));
			numBeams = b + 1;
		}
		// The beamformer always has at least one beam, which is then read by
		// nothing.
		beamformer.setNumBeams(std::max(numBeams, 1));
		beamformer.setOrder((int) params[ORDER_PARAM].getValue());
		beamformer.setPattern((int) params[PATTERN_PARAM].getValue());

		// The order of the input signal is given by the number of channels of
		// the polyphonic cable, i.e., 4 (FOA), 9 (HOA-2) or 16 (HOA-3). The
		// order of a cable that has gone is kept, so that the beam the panel
		// draws stays the one it was decoding.
		int channels = inputs[AMBI_INPUT].getChannels();
		if (channels >= 4)
			beamformer.setInputOrder((int) std::floor(std::sqrt((float) channels)) - 1);
	}

	void process(const ProcessArgs& args) override {
		// Decoding starts as soon as there is something to decode, whether or
		// not an output is patched, so that the LEDs answer the input. This is
		// what every decoder of the plugin does.
		bool connected = inputs[AMBI_INPUT].getChannels() >= 4 && numBeams > 0;

		// Read while idle as well, so that a cable plugged back in or a layout
		// loaded takes effect at once rather than at the next control tick.
		if (controlDivider.process() || idle)
			updateControls();

		if (!connected) {
			if (!idle) {
				idle = true;
				beamformer.reset();
				for (int b = 0; b < NUM_BEAMS; b++) {
					peaks[b] = 0.f;
					lights[BEAM_LED_LIGHT + b].setBrightness(0.f);
					outputs[BEAM_OUTPUT + b].setVoltage(0.f);
				}
				outputs[POLY_OUTPUT].setChannels(std::max(numBeams, 1));
				outputs[POLY_OUTPUT].clearVoltages();
			}
			updatePageLights();
			return;
		}
		idle = false;

		float in[Beamformer::MAX_NUM_SH] = {};
		for (int j = 0; j < beamformer.getNumSH(); j++)
			in[j] = inputs[AMBI_INPUT].getVoltage(j);

		float out[Beamformer::MAX_BEAMS];
		beamformer.process(in, out);

		outputs[POLY_OUTPUT].setChannels(std::max(numBeams, 1));
		for (int b = 0; b < NUM_BEAMS; b++) {
			float v = b < numBeams ? out[b] : 0.f;
			outputs[BEAM_OUTPUT + b].setVoltage(v);
			if (b < numBeams)
				outputs[POLY_OUTPUT].setVoltage(v, b);
			peaks[b] = std::fmax(peaks[b], std::fabs(v));
		}

		// The LEDs show the peak of the audio-rate beam outputs, full scale at
		// 5 V with a cube-root response so that quiet signals still show.
		if (lightDivider.process()) {
			float deltaTime = args.sampleTime * lightDivider.getDivision();
			for (int b = 0; b < NUM_BEAMS; b++) {
				float brightness = usedBeam[b] ? std::cbrt(std::fmin(peaks[b] / 5.f, 1.f)) : 0.f;
				lights[BEAM_LED_LIGHT + b].setBrightnessSmooth(brightness, deltaTime);
				peaks[b] = 0.f;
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
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		layout.fromJson(rootJ);
		json_t* viewModeJ = json_object_get(rootJ, "viewMode");
		if (viewModeJ)
			viewMode = math::clamp((int) json_integer_value(viewModeJ), 0, sp4t::AmbisonicDisplay::VIEW_MODES_LEN - 1);
	}
};


struct SP4TBeamsOutWidget : ModuleWidget {
	sp4t::AmbisonicDisplay* display;
	sp4t::BeamPatternInset* inset;
	sp4t::ChannelTable* table;
	dsp::BooleanTrigger buttonTriggers[4];

	/** Stands in for the module's own beams in the browser, where there is
	 * none: with no module of its own it reads the default layout. */
	sp4t::ChannelLayout browserLayout;
	sp4t::ChannelLayout* layout = nullptr;

	SP4TBeamsOutWidget(SP4TBeamsOut* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TBeamsOut.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TBeamsOut-dark.svg")));
		browserLayout.style = &Layout::BEAM_STYLE;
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

		// The beam sits on a card of its own over the view, which it only
		// covers while it is being shown (see BeamPatternInset).
		inset = createWidget<sp4t::BeamPatternInset>(display->box.pos);
		inset->box.size = display->box.size;
		addChild(inset);

		sp4t::ChannelLayoutChoice* choice = new sp4t::ChannelLayoutChoice;
		choice->layout = layout;
		choice->box.pos = mm2px(Vec(10.728, 51.0));
		choice->box.size = mm2px(Vec(27.6, 6.0));
		addChild(choice);

		addParam(createParamCentered<SP4TButton>(mm2px(Vec(6.528, 54.0)), module, SP4TBeamsOut::PREV_LAYOUT_PARAM));
		addParam(createParamCentered<SP4TButton>(mm2px(Vec(42.528, 54.0)), module, SP4TBeamsOut::NEXT_LAYOUT_PARAM));

		ParamChoice* order = new ParamChoice;
		order->module = module;
		order->paramId = SP4TBeamsOut::ORDER_PARAM;
		order->title = "Beam order";
		order->texts = &ORDER_TEXT;
		order->names = &ORDER_NAMES;
		order->box.pos = mm2px(Vec(1.728, 63.0));
		order->box.size = mm2px(Vec(14.056, 6.0));
		addChild(order);

		ParamChoice* pattern = new ParamChoice;
		pattern->module = module;
		pattern->paramId = SP4TBeamsOut::PATTERN_PARAM;
		pattern->title = "Beam pattern";
		pattern->texts = &PATTERN_NAMES;
		pattern->box.pos = mm2px(Vec(17.928, 63.0));
		pattern->box.size = mm2px(Vec(29.4, 6.0));
		addChild(pattern);

		table = new sp4t::ChannelTable(layout);
		table->box.pos = mm2px(Vec(1.728, 75.4));
		addChild(table);

		addInput(createInputCentered<SP4TAmbiPort>(mm2px(Vec(8.756, 114.0)), module, SP4TBeamsOut::AMBI_INPUT));
		addParam(createParamCentered<SP4TButton>(mm2px(Vec(26.2, 114.0)), module, SP4TBeamsOut::PREV_PAGE_PARAM));
		addParam(createParamCentered<SP4TButton>(mm2px(Vec(39.0, 114.0)), module, SP4TBeamsOut::NEXT_PAGE_PARAM));

		// The page LEDs are a 2 x 2 block, read like the beam jacks: pages 1
		// and 2 on the top row, 3 and 4 below.
		static const float pageX[2] = {31.1f, 34.1f};
		static const float pageY[2] = {112.5f, 115.5f};
		for (int p = 0; p < NUM_PAGES; p++) {
			SP4TSignalLight* light = createLightCentered<SP4TSignalLight>(
				mm2px(Vec(pageX[p % 2], pageY[p / 2])), module, SP4TBeamsOut::PAGE_LED_LIGHT + p);
			light->haloSpread = 1.5f;
			addChild(light);
		}

		// The beam outputs, two per row, numbered row by row.
		for (int b = 0; b < NUM_BEAMS; b++) {
			float x = (b % 2) ? 64.6f : 54.35f;
			float ledX = (b % 2) ? 61.5f : 51.25f;
			float y = 19.4f + (b / 2) * 11.25f;
			addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(x, y)), module, SP4TBeamsOut::BEAM_OUTPUT + b));
			addChild(createLightCentered<SP4TSignalLight>(
				mm2px(Vec(ledX, 13.55f + (b / 2) * 11.25f)), module, SP4TBeamsOut::BEAM_LED_LIGHT + b));
		}

		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(59.475, 114.0)), module, SP4TBeamsOut::POLY_OUTPUT));
	}

	/** The panel buttons are read here rather than in the audio thread: they
	 * turn the page and load layouts, which belongs to the UI (and, for a
	 * layout, to the undo history). */
	void step() override {
		SP4TBeamsOut* module = getModule<SP4TBeamsOut>();
		if (module) {
			if (buttonTriggers[0].process(module->params[SP4TBeamsOut::PREV_LAYOUT_PARAM].getValue() > 0.f))
				layout->stepPreset(-1);
			if (buttonTriggers[1].process(module->params[SP4TBeamsOut::NEXT_LAYOUT_PARAM].getValue() > 0.f))
				layout->stepPreset(1);
			if (buttonTriggers[2].process(module->params[SP4TBeamsOut::PREV_PAGE_PARAM].getValue() > 0.f))
				table->setPage((layout->page + NUM_PAGES - 1) % NUM_PAGES);
			if (buttonTriggers[3].process(module->params[SP4TBeamsOut::NEXT_PAGE_PARAM].getValue() > 0.f))
				table->setPage((layout->page + 1) % NUM_PAGES);

			display->viewMode = module->viewMode;
			inset->order = (int) module->params[SP4TBeamsOut::ORDER_PARAM].getValue();
			inset->pattern = (int) module->params[SP4TBeamsOut::PATTERN_PARAM].getValue();
			// The order the beams are actually applied at, which is what the
			// inset draws: with no cable, the one of the last signal that came
			// in.
			inset->inputOrder = module->beamformer.getInputOrder();
		}

		// Also filled without a module, so that the browser shows the beams a
		// new module starts with rather than an empty screen.
		sp4t::fillChannelDisplay(layout, display);
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		SP4TBeamsOut* module = getModule<SP4TBeamsOut>();

		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Layout", "", [=](Menu* sub) { sp4t::appendLayoutMenu(sub, layout); }));
		menu->addChild(createSubmenuItem("Beam order", "", [=](Menu* sub) {
			appendParamMenu(sub, module, SP4TBeamsOut::ORDER_PARAM, "Beam order", ORDER_NAMES);
		}));
		menu->addChild(createSubmenuItem("Beam pattern", "", [=](Menu* sub) {
			appendParamMenu(sub, module, SP4TBeamsOut::PATTERN_PARAM, "Beam pattern", PATTERN_NAMES);
		}));
		menu->addChild(
			createIndexPtrSubmenuItem("3D view mode", sp4t::AmbisonicDisplay::getViewModeLabels(), &module->viewMode));
	}
};


Model* modelNun4takSP4TBeamsOut = createModel<SP4TBeamsOut, SP4TBeamsOutWidget>("SP4T-Beams-Out");
