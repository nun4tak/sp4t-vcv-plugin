#include "RotationDisplay.hpp"

#include "AmbisonicDisplay.hpp"
#include "AxesView.hpp"
#include "ScreenStyle.hpp"

#include <algorithm>


namespace sp4t {


namespace {

/** Rotated axes (Ayu orange). */
const NVGcolor ROTATED_AXIS = nvgRGB(0xff, 0xb4, 0x54);

} // namespace


void RotationDisplay::drawLayer(const DrawArgs& args, int layer) {
	// Scaled as AmbisonicDisplay, so that strokes and fonts match the screens
	// of the other modules.
	float scale =
		std::min(box.size.x / AmbisonicDisplay::REFERENCE_SIZE.x, box.size.y / AmbisonicDisplay::REFERENCE_SIZE.y);
	if (layer == 1 && scale > 0) {
		nvgSave(args.vg);
		nvgScissor(args.vg, 0, 0, box.size.x, box.size.y);
		nvgScale(args.vg, scale, scale);
		drawAxes3D(args.vg, box.size.div(scale));
		nvgRestore(args.vg);
	}
	TransparentWidget::drawLayer(args, layer);
}


void RotationDisplay::drawAxes3D(NVGcontext* vg, Vec size) {
	AxesView view;
	if (!view.fit(size))
		return;

	const char* const names[3] = {"X", "Y", "Z"};
	const char* const rotatedNames[3] = {"X'", "Y'", "Z'"};

	// The rotated axes on top, as they are the ones being set.
	view.drawFieldAxes(vg);
	for (int i = 0; i < 3; i++)
		view.drawDiameter(vg, axes[i], ROTATED_AXIS);
	view.drawFieldNames(vg);

	// The names of the rotated axes are placed by the same rule as the field
	// ones, so that at the identity each one lands on its plain counterpart,
	// drawn over it as the axes themselves are. They are aligned on their first
	// glyph rather than centered: a centered "X'" would sit half a character
	// left of the "X" it covers and read as a doubled letter.
	for (int i = 0; i < 3; i++) {
		Vec p = view.center.plus(view.nameOffset(axes[i]));
		view.drawName(vg,
		              Vec(p.x - view.nameAdvance(vg, names[i]) / 2.f, p.y),
		              rotatedNames[i],
		              ROTATED_AXIS,
		              NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	}
}


} // namespace sp4t
