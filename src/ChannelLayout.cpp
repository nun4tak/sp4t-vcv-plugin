#include "ChannelLayout.hpp"

#include "ScreenStyle.hpp"

#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <vector>


namespace sp4t {


namespace {

const float TOP = 45.f;
/** Elevation of a cube vertex, which the tetrahedron takes four of, to the
 * precision of SAF's own t-design. */
const float CUBE_ELEV = 35.2643897f;
const float ICO_ELEV = 26.565f;

/** The degree-4 and degree-5 t-designs of SAF are the same twelve points. */
const float TD5_A = 31.7174744f;
const float TD5_B = 58.2825256f;
const float TD5_C = 121.7174744f;

/** The layouts of Channels Out and Channels In. */
const ChannelLayout::Preset CHANNEL_PRESETS[] = {
	{"Stereo", 2, {{30, 0, false}, {-30, 0, false}}},
	{"LCR", 3, {{30, 0, false}, {-30, 0, false}, {0, 0, false}}},
	{"Quad", 4, {{45, 0, false}, {-45, 0, false}, {135, 0, false}, {-135, 0, false}}},
	{"5.0", 5, {{30, 0, false}, {-30, 0, false}, {0, 0, false}, {110, 0, false}, {-110, 0, false}}},
	{"5.1", 6, {{30, 0, false}, {-30, 0, false}, {0, 0, false}, {0, 0, true}, {110, 0, false}, {-110, 0, false}}},
	{"7.0",
	 7,
	 {{30, 0, false},
	  {-30, 0, false},
	  {0, 0, false},
	  {90, 0, false},
	  {-90, 0, false},
	  {135, 0, false},
	  {-135, 0, false}}},
	{"7.1",
	 8,
	 {{30, 0, false},
	  {-30, 0, false},
	  {0, 0, false},
	  {0, 0, true},
	  {90, 0, false},
	  {-90, 0, false},
	  {135, 0, false},
	  {-135, 0, false}}},
	{"5.1.4",
	 10,
	 {{30, 0, false},
	  {-30, 0, false},
	  {0, 0, false},
	  {0, 0, true},
	  {110, 0, false},
	  {-110, 0, false},
	  {45, TOP, false},
	  {-45, TOP, false},
	  {135, TOP, false},
	  {-135, TOP, false}}},
	{"7.1.4",
	 12,
	 {{30, 0, false},
	  {-30, 0, false},
	  {0, 0, false},
	  {0, 0, true},
	  {90, 0, false},
	  {-90, 0, false},
	  {135, 0, false},
	  {-135, 0, false},
	  {45, TOP, false},
	  {-45, TOP, false},
	  {135, TOP, false},
	  {-135, TOP, false}}},
	{"Hexagon",
	 6,
	 {{0, 0, false}, {60, 0, false}, {120, 0, false}, {180, 0, false}, {-120, 0, false}, {-60, 0, false}}},
	{"Octagon",
	 8,
	 {{0, 0, false},
	  {45, 0, false},
	  {90, 0, false},
	  {135, 0, false},
	  {180, 0, false},
	  {-135, 0, false},
	  {-90, 0, false},
	  {-45, 0, false}}},
	{"Ring 12",
	 12,
	 {{0, 0, false},
	  {30, 0, false},
	  {60, 0, false},
	  {90, 0, false},
	  {120, 0, false},
	  {150, 0, false},
	  {180, 0, false},
	  {-150, 0, false},
	  {-120, 0, false},
	  {-90, 0, false},
	  {-60, 0, false},
	  {-30, 0, false}}},
	{"Ring 16",
	 16,
	 {{0, 0, false},
	  {22.5f, 0, false},
	  {45, 0, false},
	  {67.5f, 0, false},
	  {90, 0, false},
	  {112.5f, 0, false},
	  {135, 0, false},
	  {157.5f, 0, false},
	  {180, 0, false},
	  {-157.5f, 0, false},
	  {-135, 0, false},
	  {-112.5f, 0, false},
	  {-90, 0, false},
	  {-67.5f, 0, false},
	  {-45, 0, false},
	  {-22.5f, 0, false}}},
	{"Tetrahedron",
	 4,
	 {{45, CUBE_ELEV, false}, {-45, -CUBE_ELEV, false}, {135, -CUBE_ELEV, false}, {-135, CUBE_ELEV, false}}},
	{"Octahedron",
	 6,
	 {{0, 0, false}, {90, 0, false}, {180, 0, false}, {-90, 0, false}, {0, 90, false}, {0, -90, false}}},
	{"Cube",
	 8,
	 {{45, CUBE_ELEV, false},
	  {-45, CUBE_ELEV, false},
	  {135, CUBE_ELEV, false},
	  {-135, CUBE_ELEV, false},
	  {45, -CUBE_ELEV, false},
	  {-45, -CUBE_ELEV, false},
	  {135, -CUBE_ELEV, false},
	  {-135, -CUBE_ELEV, false}}},
	{"Icosahedron",
	 12,
	 {{0, 90, false},
	  {0, ICO_ELEV, false},
	  {72, ICO_ELEV, false},
	  {144, ICO_ELEV, false},
	  {-144, ICO_ELEV, false},
	  {-72, ICO_ELEV, false},
	  {36, -ICO_ELEV, false},
	  {108, -ICO_ELEV, false},
	  {180, -ICO_ELEV, false},
	  {-108, -ICO_ELEV, false},
	  {-36, -ICO_ELEV, false},
	  {0, -90, false}}},
	{"T-design 1", 2, {{0, 0, false}, {180, 0, false}}},
	{"T-design 2",
	 4,
	 {{45, CUBE_ELEV, false}, {-45, -CUBE_ELEV, false}, {135, -CUBE_ELEV, false}, {-135, CUBE_ELEV, false}}},
	{"T-design 3",
	 6,
	 {{0, 0, false}, {180, 0, false}, {90, 0, false}, {-90, 0, false}, {0, 90, false}, {0, -90, false}}},
	{"T-design 4",
	 12,
	 {{0, -TD5_A, false},
	  {-TD5_B, 0, false},
	  {-90, TD5_B, false},
	  {0, TD5_A, false},
	  {-TD5_C, 0, false},
	  {90, -TD5_B, false},
	  {180, -TD5_A, false},
	  {TD5_C, 0, false},
	  {90, TD5_B, false},
	  {180, TD5_A, false},
	  {TD5_B, 0, false},
	  {-90, -TD5_B, false}}},
	{"T-design 5",
	 12,
	 {{0, -TD5_A, false},
	  {-TD5_B, 0, false},
	  {-90, TD5_B, false},
	  {0, TD5_A, false},
	  {-TD5_C, 0, false},
	  {90, -TD5_B, false},
	  {180, -TD5_A, false},
	  {TD5_C, 0, false},
	  {90, TD5_B, false},
	  {180, TD5_A, false},
	  {TD5_B, 0, false},
	  {-90, -TD5_B, false}}},
};

/** The beams of Beams Out: the geometries of Ambisonic microphone arrays,
 * under generic names. Each one holds the directions of the channel preset of
 * the same solid, in the same order, so that a beam layout and a speaker
 * layout of one solid match channel by channel; arrays of more capsules than
 * the sixteen beams of the module are left out. */
const ChannelLayout::Preset BEAM_PRESETS[] = {
	{"Tetrahedral",
	 4,
	 {{45, CUBE_ELEV, false}, {-45, -CUBE_ELEV, false}, {135, -CUBE_ELEV, false}, {-135, CUBE_ELEV, false}}},
	{"Octahedral",
	 6,
	 {{0, 0, false}, {90, 0, false}, {180, 0, false}, {-90, 0, false}, {0, 90, false}, {0, -90, false}}},
	{"Cubic",
	 8,
	 {{45, CUBE_ELEV, false},
	  {-45, CUBE_ELEV, false},
	  {135, CUBE_ELEV, false},
	  {-135, CUBE_ELEV, false},
	  {45, -CUBE_ELEV, false},
	  {-45, -CUBE_ELEV, false},
	  {135, -CUBE_ELEV, false},
	  {-135, -CUBE_ELEV, false}}},
	{"Icosahedral",
	 12,
	 {{0, 90, false},
	  {0, ICO_ELEV, false},
	  {72, ICO_ELEV, false},
	  {144, ICO_ELEV, false},
	  {-144, ICO_ELEV, false},
	  {-72, ICO_ELEV, false},
	  {36, -ICO_ELEV, false},
	  {108, -ICO_ELEV, false},
	  {180, -ICO_ELEV, false},
	  {-108, -ICO_ELEV, false},
	  {-36, -ICO_ELEV, false},
	  {0, -90, false}}},
};

/** Dimmer than SCREEN_TEXT_DIM: the rows that carry nothing. */
const NVGcolor UNUSED_COLOR = nvgRGB(0x4d, 0x53, 0x5c);

const float VALUE_FONT_SIZE = 10.5f;

/** Sets a parameter, recording the change so that it can be undone. */
void setParam(Module* module, int paramId, float value, history::ComplexAction* group) {
	float oldValue = module->params[paramId].getValue();
	if (oldValue == value)
		return;
	module->params[paramId].setValue(value);

	history::ParamChange* change = new history::ParamChange;
	change->moduleId = module->id;
	change->paramId = paramId;
	change->oldValue = oldValue;
	change->newValue = value;
	group->push(change);
}

/** Runs `edit` over the parameters as one undoable step. */
template <typename Edit> void editParams(const std::string& name, const Edit& edit) {
	history::ComplexAction* group = new history::ComplexAction;
	group->name = name;
	edit(group);
	if (group->isEmpty())
		delete group;
	else
		APP->history->push(group);
}

/** Selects the screen font on `vg`, or returns false when it is not loaded. */
bool selectValueFont(NVGcontext* vg, float fontSize) {
	std::shared_ptr<window::Font> font = APP->window->loadFont(asset::system(LABEL_FONT));
	if (!font)
		return false;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, fontSize);
	nvgTextAlign(vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	return true;
}

/** Where a centred string starts, the font being already selected. */
float centredLeft(NVGcontext* vg, const std::string& text, float centreX) {
	float bounds[4];
	nvgTextBounds(vg, 0, 0, text.c_str(), NULL, bounds);
	return centreX - (bounds[2] - bounds[0]) / 2.f;
}

/** Draws `text` centred in a cell, and returns the x it starts at. */
float drawCentered(NVGcontext* vg, const std::string& text, Vec centre, float fontSize, NVGcolor color) {
	if (!selectValueFont(vg, fontSize))
		return centre.x;
	float left = centredLeft(vg, text, centre.x);
	nvgFillColor(vg, color);
	nvgText(vg, left, centre.y, text.c_str(), NULL);
	return left;
}

} // namespace


const NVGcolor CHANNEL_COLOR = nvgRGB(0xd4, 0xbf, 0xff);
const NVGcolor CHANNEL_LFE_COLOR = nvgRGB(0xff, 0xb4, 0x54);
const NVGcolor BEAM_COLOR = nvgRGB(0xaa, 0xd9, 0x4c);

const ChannelLayout::Style ChannelLayout::CHANNEL_STYLE = {
	CHANNEL_PRESETS,
	(int) (sizeof(CHANNEL_PRESETS) / sizeof(CHANNEL_PRESETS[0])),
	2, // Quad
	true,
	"Channel",
	"NO DIRECTIONAL CHANNEL",
	CHANNEL_COLOR,
	45.6f,
	29.6f,
	{3.5f, 7.0f},
	{14.7f, 13.6f},
	{30.1f, 13.6f},
	{41.7f, 7.6f},
};

const ChannelLayout::Style ChannelLayout::BEAM_STYLE = {
	BEAM_PRESETS,
	(int) (sizeof(BEAM_PRESETS) / sizeof(BEAM_PRESETS[0])),
	0, // Tetrahedral
	false,
	"Beam",
	"NO BEAM",
	BEAM_COLOR,
	45.6f,
	26.2f,
	{4.0f, 8.0f},
	{17.4f, 16.0f},
	{36.2f, 16.0f},
	{0.f, 0.f},
};


void setParamUndoable(Module* module, int paramId, float value, const std::string& name) {
	if (!module)
		return;
	editParams(name, [&](history::ComplexAction* group) { setParam(module, paramId, value, group); });
}


// ------------------------------------------------------------- the layout ---

void ChannelLayout::config(Module* module, int azParam, int elevParam, int stateParam, const Style& style) {
	this->module = module;
	this->azParam = azParam;
	this->elevParam = elevParam;
	this->stateParam = stateParam;
	this->style = &style;
	lastPreset = style.defaultPreset;

	const Preset& preset = style.presets[style.defaultPreset];
	std::vector<std::string> states = {"Unused", style.item};
	if (style.lfe)
		states = {"Unused", "Directional", "LFE", "LFE"};

	for (int c = 0; c < NUM_CHANNELS; c++) {
		bool used = c < preset.numChannels;
		float az = used ? preset.channels[c].azimuth : 0.f;
		float elev = used ? preset.channels[c].elevation : 0.f;
		int initial = !used ? UNUSED : (preset.channels[c].lfe ? LFE : DIRECTIONAL);

		module->configParam(azParam + c, -180.f, 180.f, az, string::f("%s %d azimuth", style.item, c + 1), "°");
		module->configParam(elevParam + c, -90.f, 90.f, elev, string::f("%s %d elevation", style.item, c + 1), "°");
		module->configSwitch(stateParam + c,
		                     0.f,
		                     (float) (states.size() - 1),
		                     (float) initial,
		                     string::f("%s %d", style.item, c + 1),
		                     states);

		// A layout is typed in, not rolled: "Randomize" leaves it alone.
		module->paramQuantities[azParam + c]->randomizeEnabled = false;
		module->paramQuantities[elevParam + c]->randomizeEnabled = false;
		module->paramQuantities[stateParam + c]->randomizeEnabled = false;
	}
}


int ChannelLayout::state(int channel) {
	if (module)
		return (int) std::round(module->params[stateParam + channel].getValue());
	const Preset& preset = style->presets[style->defaultPreset];
	if (channel >= preset.numChannels)
		return UNUSED;
	return preset.channels[channel].lfe ? LFE : DIRECTIONAL;
}


float ChannelLayout::angle(int channel, bool elevation) {
	if (module)
		return module->params[(elevation ? elevParam : azParam) + channel].getValue();
	const Preset& preset = style->presets[style->defaultPreset];
	if (channel >= preset.numChannels)
		return 0.f;
	return elevation ? preset.channels[channel].elevation : preset.channels[channel].azimuth;
}


int ChannelLayout::usedChannels() {
	int used = 0;
	for (int c = 0; c < NUM_CHANNELS; c++) {
		if (state(c) != UNUSED)
			used = c + 1;
	}
	return used;
}


namespace {

/** Whether the channels hold the layout of preset `p`. */
bool presetMatches(ChannelLayout* layout, int p) {
	const ChannelLayout::Preset& preset = layout->style->presets[p];
	bool match = true;
	for (int c = 0; c < ChannelLayout::NUM_CHANNELS && match; c++) {
		int state = layout->state(c);
		if (c >= preset.numChannels) {
			match = state == ChannelLayout::UNUSED;
			continue;
		}
		if (preset.channels[c].lfe) {
			match = ChannelLayout::isLfe(state);
			continue;
		}
		if (state != ChannelLayout::DIRECTIONAL) {
			match = false;
			continue;
		}
		match = std::fabs(layout->angle(c, false) - preset.channels[c].azimuth) < 0.05f
		        && std::fabs(layout->angle(c, true) - preset.channels[c].elevation) < 0.05f;
	}
	return match;
}

} // namespace


int ChannelLayout::matchingPreset() {
	if (!module)
		return style->defaultPreset;
	// The preset the layout was loaded from wins, so that picking one of two
	// presets holding the same layout shows the name that was picked.
	if (lastPreset >= 0 && lastPreset < style->numPresets && presetMatches(this, lastPreset))
		return lastPreset;
	for (int p = 0; p < style->numPresets; p++) {
		if (presetMatches(this, p))
			return p;
	}
	return -1;
}


void ChannelLayout::apply(int index) {
	if (!module || index < 0 || index >= style->numPresets)
		return;
	const Preset& preset = style->presets[index];
	lastPreset = index;
	editParams(string::f("load %s layout", preset.name), [&](history::ComplexAction* group) {
		for (int c = 0; c < NUM_CHANNELS; c++) {
			bool used = c < preset.numChannels;
			int next = !used ? UNUSED : (preset.channels[c].lfe ? LFE : DIRECTIONAL);
			setParam(module, azParam + c, used ? preset.channels[c].azimuth : 0.f, group);
			setParam(module, elevParam + c, used ? preset.channels[c].elevation : 0.f, group);
			setParam(module, stateParam + c, (float) next, group);
		}
	});
}


void ChannelLayout::stepPreset(int delta) {
	int current = matchingPreset();
	if (current < 0)
		apply(delta > 0 ? 0 : style->numPresets - 1);
	else
		apply((current + delta + style->numPresets) % style->numPresets);
}


void ChannelLayout::clear(int channel) {
	if (!module)
		return;
	editParams(string::f("clear %s", string::lowercase(style->item)),
	           [&](history::ComplexAction* group) { setParam(module, stateParam + channel, (float) UNUSED, group); });
}


void ChannelLayout::reset() {
	page = 0;
	lastPreset = style->defaultPreset;
	screenPageOnly = false;
}


void ChannelLayout::toJson(json_t* rootJ) {
	json_object_set_new(rootJ, "page", json_integer(page));
	json_object_set_new(rootJ, "lastPreset", json_integer(lastPreset));
	json_object_set_new(rootJ, "screenPageOnly", json_boolean(screenPageOnly));
}


void ChannelLayout::fromJson(json_t* rootJ) {
	json_t* pageJ = json_object_get(rootJ, "page");
	if (pageJ)
		page = math::clamp((int) json_integer_value(pageJ), 0, (int) NUM_PAGES - 1);
	json_t* lastPresetJ = json_object_get(rootJ, "lastPreset");
	if (lastPresetJ)
		lastPreset = math::clamp((int) json_integer_value(lastPresetJ), -1, style->numPresets - 1);
	json_t* screenPageOnlyJ = json_object_get(rootJ, "screenPageOnly");
	if (screenPageOnlyJ)
		screenPageOnly = json_boolean_value(screenPageOnlyJ);
}


// ----------------------------------------------------------- the widgets ---

/** One editable angle of the channel table.
 *
 * The text is only a view of the parameter: it is refreshed from it while the
 * field is not being edited, and parsed back into it on Enter or when the
 * field loses the focus, which is also when an out-of-range value is clamped
 * and an unparsable one goes back to what it was.
 */
struct ChannelAngleField : LedDisplayTextField {
	ChannelLayout* layout = nullptr;
	ChannelTable* table = nullptr;
	int channel = 0;
	bool elevation = false;

	ChannelAngleField() {
		fontPath = asset::system(LABEL_FONT);
		bgColor = nvgRGBA(0, 0, 0, 0);
		color = SCREEN_TEXT;
		textOffset = Vec(0, 0);
	}

	int state() const { return layout->state(channel); }
	bool editable() const { return layout->module && !ChannelLayout::isLfe(state()); }
	bool focused() const { return APP->event->selectedWidget == this; }

	int angleParam() const { return (elevation ? layout->elevParam : layout->azParam) + channel; }
	int otherParam() const { return (elevation ? layout->azParam : layout->elevParam) + channel; }
	float limit() const { return elevation ? 90.f : 180.f; }

	/** Takes the text back from the parameter. */
	void refresh() {
		if (state() != ChannelLayout::DIRECTIONAL) {
			text = "";
			cursor = selection = 0;
			return;
		}
		std::string value = string::f("%.1f", layout->angle(channel, elevation));
		if (value == text)
			return;
		text = value;
		cursor = selection = (int) text.size();
	}

	void commit() {
		if (!editable())
			return;
		std::string trimmed = string::trim(text);
		if (trimmed.empty()) {
			// An emptied field gives the channel up.
			if (state() != ChannelLayout::UNUSED)
				layout->clear(channel);
			refresh();
			return;
		}

		float value = 0.f;
		try {
			size_t end = 0;
			value = std::stof(trimmed, &end);
			if (string::trim(trimmed.substr(end)) != "")
				throw std::invalid_argument("trailing characters");
		}
		catch (const std::exception&) {
			// Unparsable: back to the value the parameter still holds.
			refresh();
			return;
		}

		value = math::clamp(value, -limit(), limit());
		bool wasUnused = state() == ChannelLayout::UNUSED;
		ChannelLayout* l = layout;
		int c = channel;
		int angle = angleParam();
		int other = otherParam();
		Module* module = l->module;
		editParams(string::f("set %s angle", string::lowercase(l->style->item)), [&](history::ComplexAction* group) {
			setParam(module, angle, value, group);
			// A row is never half set: the other angle starts at zero.
			if (wasUnused) {
				setParam(module, other, 0.f, group);
				setParam(module, l->stateParam + c, (float) ChannelLayout::DIRECTIONAL, group);
			}
		});
		refresh();
	}

	void step() override {
		if (!focused())
			refresh();
		LedDisplayTextField::step();
	}

	void onButton(const ButtonEvent& e) override {
		// The angles of an LFE channel are not editable: the click is left to
		// the row, which answers a right one with its own menu.
		if (!editable())
			return;
		LedDisplayTextField::onButton(e);
	}

	void onAction(const ActionEvent& e) override { commit(); }

	void onDeselect(const DeselectEvent& e) override {
		commit();
		LedDisplayTextField::onDeselect(e);
	}

	void onSelectKey(const SelectKeyEvent& e) override;

	/** The text is drawn centred, so the hit test cannot use the left-aligned
	 * one of the base class. */
	int getTextPosition(Vec mousePos) override {
		NVGcontext* vg = APP->window->vg;
		if (text.empty() || !vg || !selectValueFont(vg, VALUE_FONT_SIZE))
			return 0;
		float left = centredLeft(vg, text, box.size.x / 2.f);
		std::vector<NVGglyphPosition> glyphs(text.size());
		int count = nvgTextGlyphPositions(vg, left, 0.f, text.c_str(), NULL, glyphs.data(), (int) glyphs.size());
		for (int i = 0; i < count; i++) {
			if (mousePos.x < (glyphs[i].minx + glyphs[i].maxx) / 2.f)
				return i;
		}
		return (int) text.size();
	}

	void drawLayer(const DrawArgs& args, int layer) override;
};


/** The LFE toggle of a row: a click, or Space once the cell has the focus. */
struct ChannelLfeCell : OpaqueWidget {
	ChannelLayout* layout = nullptr;
	ChannelTable* table = nullptr;
	int channel = 0;

	int state() const { return layout->state(channel); }

	void toggle() {
		if (!layout->module)
			return;
		int current = state();
		int next;
		if (current == ChannelLayout::DIRECTIONAL)
			next = ChannelLayout::LFE_WITH_ANGLES;
		else if (current == ChannelLayout::UNUSED)
			next = ChannelLayout::LFE;
		else
			// Back to the angles the channel had, if it had any.
			next = current == ChannelLayout::LFE_WITH_ANGLES ? ChannelLayout::DIRECTIONAL : ChannelLayout::UNUSED;

		ChannelLayout* l = layout;
		int c = channel;
		Module* module = l->module;
		editParams("toggle LFE channel",
		           [&](history::ComplexAction* group) { setParam(module, l->stateParam + c, (float) next, group); });
	}

	void onButton(const ButtonEvent& e) override;
	void onSelectKey(const SelectKeyEvent& e) override;
	void drawLayer(const DrawArgs& args, int layer) override;
};


/** One row of the channel table: the channel number, its two angles and its
 * LFE toggle. A row is bound to a channel, which changes with the page. */
struct ChannelTableRow : OpaqueWidget {
	ChannelLayout* layout = nullptr;
	ChannelTable* table = nullptr;
	int channel = 0;
	ChannelAngleField* azField = nullptr;
	ChannelAngleField* elevField = nullptr;
	ChannelLfeCell* lfeCell = nullptr;

	void setChannel(int c) {
		channel = c;
		azField->channel = c;
		elevField->channel = c;
		if (lfeCell)
			lfeCell->channel = c;
		// The text follows the channel at once: a field that is deselected
		// after the page has turned would otherwise commit the text of the
		// channel it used to show into the one it now shows.
		azField->refresh();
		elevField->refresh();
	}

	void onButton(const ButtonEvent& e) override;
	void drawLayer(const DrawArgs& args, int layer) override;
};


ChannelTable::ChannelTable(ChannelLayout* layout) : layout(layout) {
	const ChannelLayout::Style& style = *layout->style;
	const float rowHeight = style.height / ChannelLayout::ROWS_PER_PAGE;
	box.size = mm2px(Vec(style.width, style.height));

	// A cell of a row, placed in one of the columns of the table.
	auto place = [&](widget::Widget* cell, const ChannelLayout::Column& column) {
		cell->box.size = mm2px(Vec(column.width, rowHeight));
		cell->box.pos = Vec(mm2px(column.centre - column.width / 2.f), 0);
	};

	for (int r = 0; r < ChannelLayout::ROWS_PER_PAGE; r++) {
		ChannelTableRow* row = new ChannelTableRow;
		row->layout = layout;
		row->table = this;
		row->box.pos = Vec(0, mm2px(r * rowHeight));
		row->box.size = Vec(box.size.x, mm2px(rowHeight));

		ChannelAngleField* az = new ChannelAngleField;
		az->layout = layout;
		az->table = this;
		place(az, style.azimuthColumn);
		row->azField = az;
		row->addChild(az);

		ChannelAngleField* elev = new ChannelAngleField;
		elev->layout = layout;
		elev->table = this;
		elev->elevation = true;
		place(elev, style.elevationColumn);
		row->elevField = elev;
		row->addChild(elev);

		// Only the tables that have LFE channels have a column to toggle them.
		if (style.lfe) {
			ChannelLfeCell* lfe = new ChannelLfeCell;
			lfe->layout = layout;
			lfe->table = this;
			place(lfe, style.lfeColumn);
			row->lfeCell = lfe;
			row->addChild(lfe);
		}

		rows[r] = row;
		addChild(row);
	}
	updateRows();
}


void ChannelTable::updateRows() {
	for (int r = 0; r < ChannelLayout::ROWS_PER_PAGE; r++)
		rows[r]->setChannel(layout->page * ChannelLayout::ROWS_PER_PAGE + r);
}


void ChannelTable::setPage(int page) {
	layout->page = math::clamp(page, 0, (int) ChannelLayout::NUM_PAGES - 1);
	updateRows();
}


void ChannelTable::step() {
	// The page can also be turned by the panel buttons or a patch load.
	if (rows[0]->channel != layout->page * ChannelLayout::ROWS_PER_PAGE)
		updateRows();
	Widget::step();
}


void ChannelTable::focusNeighbour(int channel, bool elevation, bool backwards) {
	if (!layout->module)
		return;
	// Two editable fields per channel that is not an LFE one.
	const int slots = ChannelLayout::NUM_CHANNELS * 2;
	int from = channel * 2 + (elevation ? 1 : 0);
	for (int step = 1; step <= slots; step++) {
		int at = ((from + (backwards ? -step : step)) % slots + slots) % slots;
		int targetChannel = at / 2;
		if (ChannelLayout::isLfe(layout->state(targetChannel)))
			continue;
		setPage(targetChannel / ChannelLayout::ROWS_PER_PAGE);
		ChannelTableRow* row = rows[targetChannel % ChannelLayout::ROWS_PER_PAGE];
		ChannelAngleField* field = (at % 2) ? row->elevField : row->azField;
		APP->event->setSelectedWidget(field);
		field->selectAll();
		return;
	}
}


void ChannelAngleField::onSelectKey(const SelectKeyEvent& e) {
	if (e.action == GLFW_PRESS && e.key == GLFW_KEY_TAB && table) {
		// Committed first, so that the row the focus leaves is up to date and
		// the next one is picked from the layout as it then stands.
		commit();
		table->focusNeighbour(channel, elevation, (e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT);
		e.consume(this);
		return;
	}
	LedDisplayTextField::onSelectKey(e);
}


void ChannelAngleField::drawLayer(const DrawArgs& args, int layer) {
	if (layer != 1) {
		LedDisplayTextField::drawLayer(args, layer);
		return;
	}

	int rowState = state();
	Vec centre = box.size.div(2);

	// A row that carries no angle shows a placeholder instead, dimmer when the
	// channel is not used at all than for the "/" of an LFE one.
	if (!focused() && rowState != ChannelLayout::DIRECTIONAL) {
		bool lfe = ChannelLayout::isLfe(rowState);
		drawCentered(args.vg, lfe ? "/" : "---", centre, VALUE_FONT_SIZE, lfe ? SCREEN_TEXT_DIM : UNUSED_COLOR);
		return;
	}

	float left = drawCentered(args.vg, text, centre, VALUE_FONT_SIZE, color);

	// Caret and selection, which the centred text has to be measured for.
	if (!focused())
		return;
	if (!selectValueFont(args.vg, VALUE_FONT_SIZE))
		return;

	std::vector<NVGglyphPosition> glyphs(text.size() + 1);
	int count = nvgTextGlyphPositions(args.vg, left, centre.y, text.c_str(), NULL, glyphs.data(), (int) glyphs.size());
	auto xOf = [&](int index) {
		if (index <= 0)
			return left;
		if (index >= count)
			return count > 0 ? glyphs[count - 1].maxx : left;
		return glyphs[index].x;
	};

	int begin = std::min(cursor, selection);
	int end = std::max(cursor, selection);
	if (begin != end) {
		NVGcolor highlight = color;
		highlight.a = 0.3f;
		nvgBeginPath(args.vg);
		nvgRect(args.vg, xOf(begin), 2.f, xOf(end) - xOf(begin), box.size.y - 4.f);
		nvgFillColor(args.vg, highlight);
		nvgFill(args.vg);
	}
	nvgBeginPath(args.vg);
	nvgRect(args.vg, xOf(cursor), 3.f, 1.f, box.size.y - 6.f);
	nvgFillColor(args.vg, color);
	nvgFill(args.vg);
}


void ChannelLfeCell::onButton(const ButtonEvent& e) {
	if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
		APP->event->setSelectedWidget(this);
		toggle();
		e.consume(this);
		return;
	}
	OpaqueWidget::onButton(e);
}


void ChannelLfeCell::onSelectKey(const SelectKeyEvent& e) {
	if (e.action == GLFW_PRESS) {
		if (e.key == GLFW_KEY_SPACE || e.key == GLFW_KEY_ENTER || e.key == GLFW_KEY_KP_ENTER) {
			toggle();
			e.consume(this);
			return;
		}
		if (e.key == GLFW_KEY_TAB && table) {
			// Leaves along the angles: forwards to the next row, backwards to
			// the elevation of the previous one.
			bool backwards = (e.mods & RACK_MOD_MASK) == GLFW_MOD_SHIFT;
			table->focusNeighbour(channel, !backwards, backwards);
			e.consume(this);
			return;
		}
	}
	OpaqueWidget::onSelectKey(e);
}


void ChannelLfeCell::drawLayer(const DrawArgs& args, int layer) {
	if (layer == 1) {
		int rowState = state();
		Vec centre = box.size.div(2);
		if (ChannelLayout::isLfe(rowState))
			drawCentered(args.vg, "LFE", centre, VALUE_FONT_SIZE, CHANNEL_LFE_COLOR);
		else if (rowState == ChannelLayout::DIRECTIONAL)
			drawCentered(args.vg, "/", centre, VALUE_FONT_SIZE, SCREEN_TEXT_DIM);
		else
			drawCentered(args.vg, "---", centre, VALUE_FONT_SIZE, UNUSED_COLOR);
	}
	OpaqueWidget::drawLayer(args, layer);
}


void ChannelTableRow::onButton(const ButtonEvent& e) {
	// The cells come first: a right click on an editable angle belongs to the
	// text field, which has a menu of its own.
	Widget::onButton(e);
	if (e.getTarget())
		return;

	if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_RIGHT && layout->module) {
		ui::Menu* menu = createMenu();
		menu->addChild(createMenuLabel(string::f("%s %d", layout->style->item, channel + 1)));
		ChannelLayout* l = layout;
		int target = channel;
		menu->addChild(createMenuItem(
			string::f("Clear %s", string::lowercase(l->style->item)), "", [l, target]() { l->clear(target); }));
		e.consume(this);
		return;
	}

	// Otherwise the row swallows the click, as an OpaqueWidget would.
	e.stopPropagating();
	if (e.button == GLFW_MOUSE_BUTTON_LEFT)
		e.consume(this);
}


void ChannelTableRow::drawLayer(const DrawArgs& args, int layer) {
	if (layer == 1) {
		int rowState = layout->state(channel);
		NVGcolor color = rowState == ChannelLayout::UNUSED ? UNUSED_COLOR : SCREEN_TEXT_DIM;
		drawCentered(args.vg,
		             string::f("%d", channel + 1),
		             Vec(mm2px(layout->style->numberColumn.centre), box.size.y / 2.f),
		             VALUE_FONT_SIZE,
		             color);
	}
	OpaqueWidget::drawLayer(args, layer);
}


ChannelLayoutChoice::ChannelLayoutChoice() {
	fontPath = asset::system(LABEL_FONT);
	bgColor = nvgRGBA(0, 0, 0, 0);
	color = SCREEN_TEXT;
	textOffset = Vec(0, 0);
}


void ChannelLayoutChoice::step() {
	int preset = layout->matchingPreset();
	text = preset < 0 ? "Custom" : layout->style->presets[preset].name;
	LedDisplayChoice::step();
}


void ChannelLayoutChoice::onAction(const ActionEvent& e) {
	if (!layout->module)
		return;
	ui::Menu* menu = createMenu();
	menu->addChild(createMenuLabel("Layout"));
	appendLayoutMenu(menu, layout);
}


void ChannelLayoutChoice::drawLayer(const DrawArgs& args, int layer) {
	if (layer == 1)
		drawCentered(args.vg, text, box.size.div(2), 11.f, color);
	OpaqueWidget::drawLayer(args, layer);
}


void ChannelScreenNote::drawLayer(const DrawArgs& args, int layer) {
	if (layer != 1) {
		TransparentWidget::drawLayer(args, layer);
		return;
	}

	std::string lfe;
	int directional = 0;
	for (int c = 0; c < ChannelLayout::NUM_CHANNELS; c++) {
		if (!layout->onScreen(c))
			continue;
		int state = layout->state(c);
		if (state == ChannelLayout::DIRECTIONAL)
			directional++;
		else if (ChannelLayout::isLfe(state))
			lfe += (lfe.empty() ? "" : " ") + string::f("%d", c + 1);
	}

	if (directional == 0)
		drawScreenMessage(args.vg, box.size.div(2), layout->style->emptyNote);
	if (!lfe.empty())
		drawText(args.vg,
		         LABEL_FONT,
		         8.f,
		         CHANNEL_LFE_COLOR,
		         NVG_ALIGN_LEFT | NVG_ALIGN_BOTTOM,
		         Vec(5.f, box.size.y - 4.f),
		         ("LFE: " + lfe).c_str());

	TransparentWidget::drawLayer(args, layer);
}


void fillChannelDisplay(ChannelLayout* layout, AmbisonicDisplay* display) {
	display->sources.clear();
	for (int c = 0; c < ChannelLayout::NUM_CHANNELS; c++) {
		if (!layout->onScreen(c) || layout->state(c) != ChannelLayout::DIRECTIONAL)
			continue;
		Direction direction = {layout->angle(c, false), layout->angle(c, true)};
		display->sources.push_back({direction, string::f("%d", c + 1), layout->style->color});
	}
}


void appendLayoutMenu(Menu* menu, ChannelLayout* layout) {
	int current = layout->matchingPreset();
	for (int p = 0; p < layout->style->numPresets; p++)
		menu->addChild(createCheckMenuItem(
			layout->style->presets[p].name, "", [=]() { return p == current; }, [=]() { layout->apply(p); }));
}


} // namespace sp4t
