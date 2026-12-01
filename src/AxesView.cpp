#include "AxesView.hpp"

#include "ScreenStyle.hpp"

#include <algorithm>
#include <cmath>


namespace sp4t {


namespace {

/** Camera direction, from the center toward the eye. */
const float CAMERA_AZIMUTH = 30.f * DEG2RAD;
const float CAMERA_ELEVATION = 30.f * DEG2RAD;

const Vector3 FIELD_AXES[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
const char* const AXIS_NAMES[3] = {"X", "Y", "Z"};

const float LABEL_FONT_SIZE = 16.f;
/** Cap height of a name. */
const float LABEL_HALF_HEIGHT = 0.35f * LABEL_FONT_SIZE;
/** Advance of one glyph of the screen font, generously, and how far a name
 * reaches right of its anchor: a primed name is anchored on its first glyph
 * (see RotationDisplay), so it extends one and a half glyphs past it. */
const float GLYPH_ADVANCE = 0.60f * LABEL_FONT_SIZE;
const float LABEL_RIGHT_REACH = 1.5f * GLYPH_ADVANCE;
/** Between an arrowhead and the name that trails it. */
const float LABEL_GAP = 11.f;
const float ARROW_LENGTH = 6.f;
const float ARROW_HALF_WIDTH = 2.6f;
const float AXIS_WIDTH = 1.4f;
/** How close to an edge a name may come. */
const float EDGE_PADDING = 3.f;
/** How much of the centering below to apply. Putting the bounding box of the
 * ink dead center overshoots: the names weigh much less than the axis lines,
 * which are symmetric about the origin to begin with, so the eye places the
 * middle of the figure between the two. */
const float CENTERING_FRACTION = 0.5f;

} // namespace


bool AxesView::fit(Vec size) {
	right = {-std::sin(CAMERA_AZIMUTH), std::cos(CAMERA_AZIMUTH), 0.f};
	up = {-std::sin(CAMERA_ELEVATION) * std::cos(CAMERA_AZIMUTH),
	      -std::sin(CAMERA_ELEVATION) * std::sin(CAMERA_AZIMUTH),
	      std::cos(CAMERA_ELEVATION)};

	Vec c = size.div(2);
	// Half-length of the axes: short enough that the names and the arrowheads
	// are what the eye reads first, and never so long that a name of an arrow
	// drawn over the axes falls off the screen, which it could do in any
	// direction.
	//
	// Vertically that takes one name's reach, plus what the centering below
	// spends: it moves the origin down by its fraction of half of what the lone
	// Z name adds above the plot. Horizontally a name reaches further right than
	// left, so that side sets the limit.
	radius = std::min(std::min(c.y - (1.f + CENTERING_FRACTION / 2.f) * (LABEL_GAP + LABEL_HALF_HEIGHT) - EDGE_PADDING,
	                           c.x - LABEL_GAP - LABEL_RIGHT_REACH - EDGE_PADDING),
	                  0.62f * std::min(c.x, c.y));
	if (radius <= 0.f)
		return false;

	// Moves the origin part of the way onto the ink the field axes put on the
	// screen. The axis lines are diameters and so symmetric about the origin,
	// but only the positive end of each axis carries a name: with this camera
	// the Y name sits further to the right than the X name does to the left,
	// and the Z name stands alone above the plot. Only the field axes take
	// part, so both shifts are constants and the origin does not move as what
	// is drawn over them changes.
	Vec inkMin(0.f, 0.f);
	Vec inkMax(0.f, 0.f);
	for (int i = 0; i < 3; i++) {
		Vec tip = tipOffset(FIELD_AXES[i]);
		inkMin = inkMin.min(Vec(-std::fabs(tip.x), -std::fabs(tip.y)));
		inkMax = inkMax.max(Vec(std::fabs(tip.x), std::fabs(tip.y)));
		// A plain name is centered on its anchor.
		Vec name = nameOffset(FIELD_AXES[i]);
		inkMin = inkMin.min(name.minus(Vec(GLYPH_ADVANCE / 2.f, LABEL_HALF_HEIGHT)));
		inkMax = inkMax.max(name.plus(Vec(GLYPH_ADVANCE / 2.f, LABEL_HALF_HEIGHT)));
	}
	// Never so far that a name drawn over the axes leaves the screen: one can
	// point anywhere, so its reach is the same in every direction. The radius
	// above leaves room for the shift, so this only bites on a smaller screen.
	Vec limit(std::max(c.x - radius - LABEL_GAP - GLYPH_ADVANCE / 2.f - EDGE_PADDING, 0.f),
	          std::max(c.y - radius - LABEL_GAP - LABEL_HALF_HEIGHT - EDGE_PADDING, 0.f));
	Vec shift = inkMin.plus(inkMax).div(2.f).mult(CENTERING_FRACTION);
	c.x -= math::clamp(shift.x, -limit.x, limit.x);
	c.y -= math::clamp(shift.y, -limit.y, limit.y);
	center = c;
	return true;
}


Vec AxesView::tipOffset(const Vector3& v) const {
	return Vec(radius * dot(v, right), -radius * dot(v, up));
}


Vec AxesView::screenDirection(const Vector3& v) const {
	Vec d(dot(v, right), -dot(v, up));
	float norm = d.norm();
	return norm > 1e-4f ? d.div(norm) : Vec(0.f, -1.f);
}


Vec AxesView::nameOffset(const Vector3& v) const {
	// Anchoring a name to the tip instead of a fixed ring keeps its gap to the
	// arrowhead constant while a rotation foreshortens the axis, which is
	// otherwise visible as the name drifting toward and away from its arrow.
	return tipOffset(v).plus(screenDirection(v).mult(LABEL_GAP));
}


void AxesView::drawArrow(NVGcontext* vg, Vec from, const Vector3& v, NVGcolor color) const {
	Vec tip = project(v);
	Vec d = tip.minus(center);
	// A direction pointing at the camera collapses onto the center, where a dot
	// reads better than an arrow with no length.
	if (d.norm() < ARROW_LENGTH) {
		nvgBeginPath(vg);
		nvgCircle(vg, center.x, center.y, ARROW_HALF_WIDTH);
		nvgFillColor(vg, color);
		nvgFill(vg);
		return;
	}
	Vec u = d.normalize();
	Vec n(-u.y, u.x);
	Vec base = tip.minus(u.mult(ARROW_LENGTH));

	nvgBeginPath(vg);
	nvgMoveTo(vg, from.x, from.y);
	nvgLineTo(vg, base.x, base.y);
	nvgStrokeColor(vg, color);
	nvgStrokeWidth(vg, AXIS_WIDTH);
	nvgStroke(vg);

	nvgBeginPath(vg);
	nvgMoveTo(vg, tip.x, tip.y);
	nvgLineTo(vg, base.x + n.x * ARROW_HALF_WIDTH, base.y + n.y * ARROW_HALF_WIDTH);
	nvgLineTo(vg, base.x - n.x * ARROW_HALF_WIDTH, base.y - n.y * ARROW_HALF_WIDTH);
	nvgClosePath(vg);
	nvgFillColor(vg, color);
	nvgFill(vg);
}


void AxesView::drawDiameter(NVGcontext* vg, const Vector3& axis, NVGcolor color) const {
	drawArrow(vg, project(Vector3{-axis.x, -axis.y, -axis.z}), axis, color);
}


void AxesView::drawRay(NVGcontext* vg, const Vector3& v, NVGcolor color) const {
	drawArrow(vg, center, v, color);
}


void AxesView::drawFieldAxes(NVGcontext* vg) const {
	for (int i = 0; i < 3; i++)
		drawDiameter(vg, FIELD_AXES[i], SCREEN_OUTLINE);
}


void AxesView::drawFieldNames(NVGcontext* vg) const {
	for (int i = 0; i < 3; i++)
		drawName(vg, center.plus(nameOffset(FIELD_AXES[i])), AXIS_NAMES[i], SCREEN_TEXT);
}


void AxesView::drawName(NVGcontext* vg, Vec p, const char* text, NVGcolor color, int align) const {
	drawText(vg, LABEL_FONT, LABEL_FONT_SIZE, color, align, p, text);
}


float AxesView::nameAdvance(NVGcontext* vg, const char* text) const {
	std::shared_ptr<window::Font> font = APP->window->loadFont(asset::system(LABEL_FONT));
	if (!font)
		return 0.f;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, LABEL_FONT_SIZE);
	float bounds[4] = {0.f, 0.f, 0.f, 0.f};
	return nvgTextBounds(vg, 0.f, 0.f, text, NULL, bounds);
}


} // namespace sp4t
