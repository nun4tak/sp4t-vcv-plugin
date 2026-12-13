#include "plugin.hpp"

#include <algorithm>
#include <cmath>
#include <string>


/** Air left under the brand text, in mm: where the bottom of it sits above the
 * bottom edge on every other panel. */
const float BRAND_BOTTOM = 2.382f;


struct SP4TBlank : Module {
	enum ParamId {
		PARAMS_LEN
	};
	enum InputId {
		INPUTS_LEN
	};
	enum OutputId {
		OUTPUTS_LEN
	};
	enum LightId {
		LIGHTS_LEN
	};

	/** Panel width in HP: what a new blank gets, and how narrow it can be dragged. */
	enum {
		DEFAULT_WIDTH = 6,
		MIN_WIDTH = 1
	};

	int width = DEFAULT_WIDTH;

	SP4TBlank() { config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN); }

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "width", json_integer(width));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* widthJ = json_object_get(rootJ, "width");
		if (widthJ)
			width = std::max((int) json_integer_value(widthJ), (int) MIN_WIDTH);
	}
};


/** The panel itself: the plugin's panel colour, the Ambisonic logo in the
 * middle of it, the brand text at the bottom, and the usual panel border.
 *
 * Nothing here comes from an exported panel in res/, since the width is not
 * known until the module is placed: the background is filled in C++ and the
 * logo and the brand text are artwork of their own
 * (res/components/SP4TAmbisonicLogo.svg and SP4TBrand[Short].svg).
 */
struct SP4TBlankPanel : widget::Widget {
	widget::FramebufferWidget* logoFb;
	widget::SvgWidget* logo;
	widget::FramebufferWidget* brandFb;
	widget::SvgWidget* brand;
	app::PanelBorder* panelBorder;
	// Light artwork first, dark second, as settings::preferDarkPanels indexes them.
	std::shared_ptr<window::Svg> logoSvg[2];
	std::shared_ptr<window::Svg> brandSvg[2];
	std::shared_ptr<window::Svg> brandShortSvg[2];
	bool dark = false;

	SP4TBlankPanel() {
		for (int i = 0; i < 2; i++) {
			std::string suffix = i ? "-dark" : "";
			logoSvg[i] = Svg::load(asset::plugin(pluginInstance, "res/components/SP4TAmbisonicLogo" + suffix + ".svg"));
			brandSvg[i] = Svg::load(asset::plugin(pluginInstance, "res/components/SP4TBrand" + suffix + ".svg"));
			brandShortSvg[i] =
				Svg::load(asset::plugin(pluginInstance, "res/components/SP4TBrandShort" + suffix + ".svg"));
		}
		dark = settings::preferDarkPanels;

		logoFb = new widget::FramebufferWidget;
		addChild(logoFb);
		logo = new widget::SvgWidget;
		logo->setSvg(logoSvg[dark]);
		logoFb->addChild(logo);
		logoFb->box.size = logo->box.size;

		brandFb = new widget::FramebufferWidget;
		addChild(brandFb);
		brand = new widget::SvgWidget;
		brand->setSvg(brandSvg[dark]);
		brandFb->addChild(brand);
		brandFb->box.size = brand->box.size;

		panelBorder = new app::PanelBorder;
		addChild(panelBorder);
	}

	void step() override {
		if (dark != settings::preferDarkPanels) {
			dark = settings::preferDarkPanels;
			logo->setSvg(logoSvg[dark]);
			logoFb->setDirty();
		}

		// The logo is centred on the panel and left out of a panel too narrow
		// to hold it with some air on either side. Only the framebuffer moves,
		// so the artwork itself is not redrawn on a resize.
		logoFb->box.pos = box.size.div(2).minus(logoFb->box.size.div(2)).round();
		logoFb->setVisible(box.size.x >= logoFb->box.size.x + mm2px(2.f));

		// The brand text follows the other panels: the full text centred
		// between the bottom screws from 8 HP up (SP4T Rotate and wider), and
		// the short one in the same place at 7 HP, where the screws leave no
		// room for it. Below that the right-hand screws are gone and the text
		// stands against the right edge instead, full at 6 HP (SP4T Flip) and
		// short at 4 and 5 HP (SP4T Smear). A panel of 3 HP or less has none.
		int hp = (int) std::round(box.size.x / RACK_GRID_WIDTH);
		bool full = (hp >= 8 || hp == 6);
		std::shared_ptr<window::Svg> wanted = full ? brandSvg[dark] : brandShortSvg[dark];
		if (brand->svg != wanted) {
			brand->setSvg(wanted);
			brandFb->box.size = brand->box.size;
			brandFb->setDirty();
		}
		brandFb->setVisible(hp >= 4);
		brandFb->box.pos = Vec(hp > 6 ? (box.size.x - brandFb->box.size.x) / 2.f : box.size.x - brandFb->box.size.x,
		                       box.size.y - mm2px(BRAND_BOTTOM) - brandFb->box.size.y)
		                       .round();

		panelBorder->box.size = box.size;
		Widget::step();
	}

	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRect(args.vg, 0.f, 0.f, box.size.x, box.size.y);
		nvgFillColor(args.vg, dark ? nvgRGB(0x2a, 0x2e, 0x35) : nvgRGB(0xd8, 0xdb, 0xdf));
		nvgFill(args.vg);
		Widget::draw(args);
	}
};


/** The grip at either edge of the panel: dragging it widens or narrows the
 * module by whole HP, as on VCV's own blank panel. */
struct SP4TBlankResizeHandle : OpaqueWidget {
	SP4TBlank* module = NULL;
	bool right = false;
	Vec dragPos;
	Rect originalBox;

	SP4TBlankResizeHandle() { box.size = Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT); }

	void onDragStart(const DragStartEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		dragPos = APP->scene->rack->getMousePos();
		ModuleWidget* mw = getAncestorOfType<ModuleWidget>();
		assert(mw);
		originalBox = mw->box;
	}

	void onDragMove(const DragMoveEvent& e) override {
		ModuleWidget* mw = getAncestorOfType<ModuleWidget>();
		assert(mw);

		float deltaX = APP->scene->rack->getMousePos().x - dragPos.x;
		Rect newBox = originalBox;
		Rect oldBox = mw->box;

		newBox.size.x =
			std::fmax(originalBox.size.x + (right ? deltaX : -deltaX), SP4TBlank::MIN_WIDTH * RACK_GRID_WIDTH);
		newBox.size.x = std::round(newBox.size.x / RACK_GRID_WIDTH) * RACK_GRID_WIDTH;
		// Dragging the left handle moves the module as well as resizing it.
		if (!right)
			newBox.pos.x = originalBox.pos.x + originalBox.size.x - newBox.size.x;

		// Keep the new box only if the module still fits where it is.
		mw->box = newBox;
		if (!APP->scene->rack->requestModulePos(mw, newBox.pos))
			mw->box = oldBox;
		if (module)
			module->width = (int) std::round(mw->box.size.x / RACK_GRID_WIDTH);
	}

	void draw(const DrawArgs& args) override {
		// One faint groove down the middle of the grip, where VCV's own blank
		// panel has a pair of them: a hairline in the grey the panels fill the
		// rectangle behind a group of jacks with. It stops clear of the screws
		// and of the brand text, which the right-hand one would otherwise run
		// into: one HP for the screw, and 2 mm of air under it.
		const float margin = RACK_GRID_WIDTH + mm2px(2.f);
		float x = std::round(box.size.x / 2.f) + 0.5f;

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, x, margin);
		nvgLineTo(args.vg, x, box.size.y - margin);
		nvgStrokeWidth(args.vg, 1.f);
		nvgStrokeColor(args.vg, settings::preferDarkPanels ? nvgRGB(0x1a, 0x1e, 0x25) : nvgRGB(0xbb, 0xbf, 0xc3));
		nvgStroke(args.vg);
	}
};


struct SP4TBlankWidget : ModuleWidget {
	SP4TBlankPanel* blankPanel;
	SP4TBlankResizeHandle* handles[2];
	Widget* screws[4];

	SP4TBlankWidget(SP4TBlank* module) {
		setModule(module);

		blankPanel = new SP4TBlankPanel;
		blankPanel->box.size = Vec(SP4TBlank::DEFAULT_WIDTH * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
		setPanel(blankPanel);

		// A module loaded from a patch has its width already, and it has to be
		// taken here rather than in step(): the widget is placed as soon as it
		// is added to the rack, with RackWidget::setModulePosForce(), which
		// shoves aside whatever the box overlaps on the way in. Left until the
		// first step(), that box is still the default width, and the modules to
		// the right of a narrower blank end up moved by the difference.
		if (module)
			box.size.x = module->width * RACK_GRID_WIDTH;

		for (int i = 0; i < 2; i++) {
			handles[i] = new SP4TBlankResizeHandle;
			handles[i]->module = module;
			handles[i]->right = (i == 1);
			addChild(handles[i]);
		}

		// Two columns of two: left first, then right. Their x follows the
		// width of the panel, in step().
		for (int i = 0; i < 4; i++) {
			screws[i] = createWidget<ThemedScrew>(Vec(0, i % 2 ? RACK_GRID_HEIGHT - RACK_GRID_WIDTH : 0));
			addChild(screws[i]);
		}
	}

	void step() override {
		SP4TBlank* blank = getModule<SP4TBlank>();
		if (blank)
			box.size.x = blank->width * RACK_GRID_WIDTH;
		blankPanel->box.size = box.size;

		// A handle is one HP wide, unless that would leave nothing in the
		// middle of the panel to drag the module by.
		float handleWidth = std::min((float) RACK_GRID_WIDTH, box.size.x / 3.f);
		for (int i = 0; i < 2; i++)
			handles[i]->box.size.x = handleWidth;
		handles[1]->box.pos.x = box.size.x - handleWidth;

		// The plugin puts its screws one HP in from the edge and leaves out the
		// right-hand pair on a panel of 6 HP or less. A panel of 2 HP or less
		// has no room for that inset, so it gets one centred column instead.
		float left =
			(box.size.x <= 2 * RACK_GRID_WIDTH) ? (box.size.x - RACK_GRID_WIDTH) / 2.f : (float) RACK_GRID_WIDTH;
		bool wide = box.size.x > 6 * RACK_GRID_WIDTH;
		for (int i = 0; i < 4; i++) {
			bool rightColumn = (i >= 2);
			screws[i]->box.pos.x = rightColumn ? box.size.x - 2 * RACK_GRID_WIDTH : left;
			screws[i]->setVisible(wide || !rightColumn);
		}

		ModuleWidget::step();
	}
};


Model* modelNun4takSP4TBlank = createModel<SP4TBlank, SP4TBlankWidget>("SP4T-Blank");
