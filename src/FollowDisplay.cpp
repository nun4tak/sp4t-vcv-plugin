#include "FollowDisplay.hpp"

#include "AmbisonicDisplay.hpp"
#include "AxesView.hpp"
#include "ChannelLayout.hpp"
#include "ScreenStyle.hpp"

#include <algorithm>


namespace sp4t {


namespace {

/** The direction followed, in the Ayu green of the beams of Beams Out rather
 * than the orange of the Rotate screen, which this one is laid out exactly
 * like: the colour is what tells the two apart at a glance.
 *
 * The raw estimate is the same arrow where the followed one is heading, drawn
 * alike so that the two can be read against each other, and hidden under the
 * bright one once the slew has caught up. It is the same hue taken most of the
 * way to the grey of the axes, and not merely a fainter green: at full
 * saturation it reads as a second direction of its own rather than as where
 * the first one is going. */
const NVGcolor FOLLOWED = BEAM_COLOR;
const NVGcolor RAW = nvgRGBA(0x9d, 0xa6, 0x8c, 0x99);

} // namespace


void FollowDisplay::drawLayer(const DrawArgs& args, int layer) {
	// Scaled as AmbisonicDisplay, so that strokes and fonts match the screens
	// of the other modules.
	float scale =
		std::min(box.size.x / AmbisonicDisplay::REFERENCE_SIZE.x, box.size.y / AmbisonicDisplay::REFERENCE_SIZE.y);
	if (layer == 1 && scale > 0) {
		nvgSave(args.vg);
		nvgScissor(args.vg, 0, 0, box.size.x, box.size.y);
		nvgScale(args.vg, scale, scale);
		drawField(args.vg, box.size.div(scale));
		nvgRestore(args.vg);
	}
	TransparentWidget::drawLayer(args, layer);
}


void FollowDisplay::drawField(NVGcontext* vg, Vec size) {
	AxesView view;
	if (!view.fit(size))
		return;

	view.drawFieldAxes(vg);
	view.drawFieldNames(vg);

	// Under the arrow the outputs are on, which is always drawn: it is where
	// the outputs point, which holds whether or not anything is coming in.
	if (tracking)
		view.drawRay(vg, raw, RAW);
	view.drawRay(vg, direction, FOLLOWED);
}


} // namespace sp4t
