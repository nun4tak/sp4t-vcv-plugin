#include "BeamPatternInset.hpp"

#include "AmbisonicDisplay.hpp"
#include "ChannelLayout.hpp"
#include "PolarPattern.hpp"
#include "ScreenStyle.hpp"
#include "SphericalCoordinates.hpp"

#include <algorithm>
#include <cmath>


namespace sp4t {


namespace {

/** Radius of the plot, in the reference units of AmbisonicDisplay: the beam
 * reaches it at 0 dB. The card is only up for a moment, so it is drawn big
 * enough to read the side and rear lobes off it. */
const float PLOT_RADIUS = 21.f;

/** Bottom of the scale, in dB below the gain of the look direction. */
const float FLOOR_DB = 30.f;

/** How far the rear of the plot reaches below the pivot: the rear lobes come
 * close to the front on a dB scale, so the pivot sits at about 60% of the
 * height of the plot. */
const float REAR_REACH = PLOT_RADIUS * 0.4f / 0.6f;

/** Between the plot and the edges of the card, and between the card and the
 * corner of the screen, which is where the LFE note of Channels Out sits. */
const float CARD_PADDING = 7.f;
const float CARD_LEFT = 4.f;
const float CARD_BOTTOM = 4.f;
const float CARD_RADIUS = 2.f;
/** The weight the views give their own outlines, so the rim of the card reads
 * as one of them. */
const float CARD_OUTLINE_WIDTH = 0.8f;

/** The ground of the card: the fill the screens are drawn with on the panels,
 * which is what makes the card hide the view instead of tangling with it. */
const NVGcolor CARD_COLOR = nvgRGB(0x0d, 0x10, 0x17);

const float PATTERN_WIDTH = 1.2f;
const float PIVOT_RADIUS = 1.f;

/** The card has a ground of its own, so the beam is drawn on it plainly. A
 * lobe of inverted polarity is a dim plain line instead: at this size a dashed
 * one, as the smaller plot of XY-MS Out draws it, only looks ragged. */
const float OUTLINE_ALPHA = 0.9f;
const float FILL_ALPHA = 0.15f;
const float INVERTED_ALPHA = 0.45f;

/** How long the beam stays up, and how long it takes to appear and to go, in
 * seconds. */
const double REVEAL_TIME = 2.0;
const float FADE_TIME = 0.15f;

} // namespace


void BeamPatternInset::step() {
	double now = system::getTime();
	float elapsed = lastTime > 0.0 ? (float) (now - lastTime) : 0.f;
	lastTime = now;

	// The card shows itself whenever the beam it draws changes. With AUTO that
	// covers a change of the order of the input, which is then the order of
	// the beam; with a fixed order the cable has no say in what is drawn. Not
	// on the first step, where the beam is only the one the module was loaded
	// with: a module put down shows its directions, not its beam.
	int beamOrder = order > 0 ? order : inputOrder;
	bool first = shownOrder < 0;
	if (!first && (beamOrder != shownOrder || pattern != shownPattern))
		shownUntil = now + REVEAL_TIME;
	shownOrder = beamOrder;
	shownPattern = pattern;

	float target = now < shownUntil ? 1.f : 0.f;
	float by = FADE_TIME > 0.f ? elapsed / FADE_TIME : 1.f;
	visibility = target > visibility ? std::min(visibility + by, target) : std::max(visibility - by, target);

	TransparentWidget::step();
}


void BeamPatternInset::drawLayer(const DrawArgs& args, int layer) {
	// Scaled as AmbisonicDisplay, so that the card keeps its size against the
	// view it is drawn over.
	float scale =
		std::min(box.size.x / AmbisonicDisplay::REFERENCE_SIZE.x, box.size.y / AmbisonicDisplay::REFERENCE_SIZE.y);
	if (layer == 1 && scale > 0 && visibility > 0.f) {
		nvgSave(args.vg);
		nvgScissor(args.vg, 0, 0, box.size.x, box.size.y);
		nvgScale(args.vg, scale, scale);
		nvgGlobalAlpha(args.vg, visibility);
		drawCard(args.vg, box.size.div(scale));
		nvgRestore(args.vg);
	}
	TransparentWidget::drawLayer(args, layer);
}


void BeamPatternInset::drawCard(NVGcontext* vg, Vec size) {
	float width = 2.f * PLOT_RADIUS + 2.f * CARD_PADDING;
	float height = PLOT_RADIUS + REAR_REACH + 2.f * CARD_PADDING;
	Vec corner(CARD_LEFT, size.y - CARD_BOTTOM - height);
	Vec pivot(corner.x + CARD_PADDING + PLOT_RADIUS, corner.y + CARD_PADDING + PLOT_RADIUS);
	int beamOrder = order > 0 ? order : inputOrder;

	// The ground of the card and its rim, which is what tells it apart from
	// the view it covers.
	nvgBeginPath(vg);
	nvgRoundedRect(vg, corner.x, corner.y, width, height, CARD_RADIUS);
	nvgFillColor(vg, CARD_COLOR);
	nvgFill(vg);
	nvgStrokeColor(vg, SCREEN_OUTLINE);
	nvgStrokeWidth(vg, CARD_OUTLINE_WIDTH);
	nvgStroke(vg);

	const float step = 360.f / NUM_PATTERN_STEPS;
	auto gainAt = [&](int i) { return beamResponse(beamOrder, pattern, i * step); };
	// The front is up and the left is on the left, as on the 3D views; a lobe
	// of inverted polarity is drawn on the side it points to all the same,
	// which is what a polar plot shows.
	auto pointAt = [&](int i, float gain) {
		float radius = 0.f;
		if (gain > 0.f) {
			float db = 20.f * std::log10(gain);
			radius = PLOT_RADIUS * math::clamp(1.f + db / FLOOR_DB, 0.f, 1.f);
		}
		float azimuth = i * step * DEG2RAD;
		return Vec(pivot.x - std::sin(azimuth) * radius, pivot.y - std::cos(azimuth) * radius);
	};

	PatternStyle style = {nvgTransRGBAf(BEAM_COLOR, OUTLINE_ALPHA),
	                      nvgTransRGBAf(BEAM_COLOR, FILL_ALPHA),
	                      nvgTransRGBAf(BEAM_COLOR, INVERTED_ALPHA),
	                      nvgRGBA(0, 0, 0, 0),
	                      false};

	nvgStrokeWidth(vg, PATTERN_WIDTH);
	nvgLineJoin(vg, NVG_ROUND);
	nvgLineCap(vg, NVG_ROUND);
	strokePolarCurve(vg, pivot, style, gainAt, pointAt);

	// The pivot, i.e. the listening point the beam looks out from.
	nvgBeginPath(vg);
	nvgCircle(vg, pivot.x, pivot.y, PIVOT_RADIUS);
	nvgFillColor(vg, nvgTransRGBAf(BEAM_COLOR, OUTLINE_ALPHA));
	nvgFill(vg);
}


} // namespace sp4t
