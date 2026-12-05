#pragma once

#include "plugin.hpp"
#include "ChannelLayout.hpp"
#include "ScreenStyle.hpp"

#include <cmath>
#include <string>
#include <vector>


namespace sp4t {


/** Lists the values of a switch parameter, the one in force checked, and sets
 * it as one undoable step. Shared by the screen displays and the right-click
 * menus, which offer the same lists. */
inline void appendParamMenu(Menu* menu, Module* module, int paramId, const std::string& title,
                            const std::vector<std::string>& names, bool disabled = false) {
	if (!module)
		return;
	int current = (int) std::round(module->params[paramId].getValue());
	for (int i = 0; i < (int) names.size(); i++) {
		MenuItem* item = createCheckMenuItem(
			names[i],
			"",
			[=]() { return i == current; },
			[=]() { setParamUndoable(module, paramId, (float) i, "set " + string::lowercase(title)); });
		item->disabled = disabled;
		menu->addChild(item);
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
	/** Size the value is drawn at. */
	float fontSize = 11.f;
	/** What to show without a module, i.e. in the module browser and in the
	 * pictures Rack renders from it: the value a new module starts with,
	 * which is not always the first of the list. */
	int defaultValue = 0;

	ParamChoice() {
		fontPath = asset::system(LABEL_FONT);
		bgColor = nvgRGBA(0, 0, 0, 0);
		color = SCREEN_TEXT;
		textOffset = Vec(0, 0);
	}

	/** Without a module (the browser) the value a new module starts with. */
	int value() const {
		if (!module)
			return defaultValue;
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
			drawText(args.vg,
			         LABEL_FONT,
			         fontSize,
			         color,
			         NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
			         box.size.div(2),
			         text.c_str());
		OpaqueWidget::drawLayer(args, layer);
	}
};


} // namespace sp4t
