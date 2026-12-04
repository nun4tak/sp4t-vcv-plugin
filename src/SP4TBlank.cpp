#include "plugin.hpp"

#include <algorithm>
#include <cmath>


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


/** The panel itself: the plugin's panel colour, the brand text standing on end
 * in the middle of it, and the usual panel border.
 *
 * Nothing here comes from an exported panel in res/, since the width is not
 * known until the module is placed: the background is filled in C++ and the
 * brand text alone is artwork (res/components/SP4TBrandVertical.svg).
 */
struct SP4TBlankPanel : widget::Widget {
	widget::FramebufferWidget* fb;
	widget::SvgWidget* brand;
	app::PanelBorder* panelBorder;
	std::shared_ptr<window::Svg> lightSvg;
	std::shared_ptr<window::Svg> darkSvg;
	bool dark = false;

	SP4TBlankPanel() {
		lightSvg = Svg::load(asset::plugin(pluginInstance, "res/components/SP4TBrandVertical.svg"));
		darkSvg = Svg::load(asset::plugin(pluginInstance, "res/components/SP4TBrandVertical-dark.svg"));

		fb = new widget::FramebufferWidget;
		addChild(fb);
		brand = new widget::SvgWidget;
		fb->addChild(brand);
		dark = settings::preferDarkPanels;
		brand->setSvg(dark ? darkSvg : lightSvg);
		fb->box.size = brand->box.size;

		panelBorder = new app::PanelBorder;
		addChild(panelBorder);
	}

	void step() override {
		if (dark != settings::preferDarkPanels) {
			dark = settings::preferDarkPanels;
			brand->setSvg(dark ? darkSvg : lightSvg);
			fb->setDirty();
		}
		// The brand text is centred on the panel and left out of a panel too
		// narrow to hold it with some air on either side. Only the framebuffer
		// moves, so the text itself is not redrawn on a resize.
		fb->box.pos = box.size.div(2).minus(fb->box.size.div(2)).round();
		fb->setVisible(box.size.x >= fb->box.size.x + mm2px(2.f));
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
		// One arrow halfway up the grip, pointing out of the panel, where
		// VCV's own blank panel has a pair of vertical grooves. It is the
		// triangle the panels draw to show a normalled jack: 1.5 mm on a side,
		// in the grey of the panel line art.
		const float side = mm2px(1.5f);
		float tip = right ? (box.size.x + side) / 2.f : (box.size.x - side) / 2.f;
		float base = right ? tip - side : tip + side;
		float y = box.size.y / 2.f;

		nvgBeginPath(args.vg);
		nvgMoveTo(args.vg, tip, y);
		nvgLineTo(args.vg, base, y - side / 2.f);
		nvgLineTo(args.vg, base, y + side / 2.f);
		nvgClosePath(args.vg);
		nvgFillColor(args.vg, settings::preferDarkPanels ? nvgRGB(0x61, 0x67, 0x6f) : nvgRGB(0x73, 0x7a, 0x83));
		nvgFill(args.vg);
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
