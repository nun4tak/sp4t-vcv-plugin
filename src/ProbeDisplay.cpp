#include "ProbeDisplay.hpp"

#include "AmbisonicDisplay.hpp"
#include "AxesView.hpp"
#include "ChannelLayout.hpp"
#include "ScreenStyle.hpp"

#include <algorithm>
#include <cmath>


namespace sp4t {


namespace {

/** The target, in the Ayu purple of the channel directions of Channels In and
 * Channels Out rather than the orange of the Rotate screen or the green of
 * Follow's, which this one is laid out exactly like: the colour is what tells
 * these screens apart at a glance. */
const NVGcolor TARGET = CHANNEL_COLOR;
/** The outline of the region ON AXIS accepts, which is a region rather than a
 * direction, so it is drawn fainter than the arrow at its axis. */
const NVGcolor REGION = nvgRGBA(0xd4, 0xbf, 0xff, 0x90);
/** How opaque the region is filled at ON AXIS full scale. Enough that the
 * region reads as lit, little enough that the axes under it stay grey. */
const int REGION_FILL_ALPHA = 0x50;
/** The energy flow: the same hue taken most of the way to the grey of the
 * axes, as Follow draws its raw estimate. At full saturation it would read as
 * a second target rather than as something being measured, which is also why
 * it keeps this colour wherever it points -- what says the flow is on target
 * is the region lighting up, not the arrow changing colour. */
const NVGcolor FLOW = nvgRGBA(0x9b, 0x95, 0xb9, 0x99);

/** The two arcs across the region, dimmer than its outline: they are there to
 * say that it is a piece of the sphere, which they do at a glance, and at the
 * outline's weight they crowd the arrows that matter. */
const NVGcolor REGION_ARC = nvgRGBA(0xd4, 0xbf, 0xff, 0x48);

const float REGION_WIDTH = 1.f;
/** Points of the circle where the cone meets the unit sphere. */
const int REGION_SEGMENTS = 64;
/** Points of each of the two arcs running across the region through the
 * target, rim to rim. */
const int ARC_SEGMENTS = 32;

/** The point `t` radians from the target along the bearing `phi`, on the unit
 * sphere: the region is drawn out of these. */
Vector3 capPoint(const Vector3& u, const Vector3& e1, const Vector3& e2, float t, float phi) {
	float c = std::cos(t);
	float s1 = std::sin(t) * std::cos(phi);
	float s2 = std::sin(t) * std::sin(phi);
	return {c * u.x + s1 * e1.x + s2 * e2.x, c * u.y + s1 * e1.y + s2 * e2.y, c * u.z + s1 * e1.z + s2 * e2.z};
}

} // namespace


void ProbeDisplay::drawLayer(const DrawArgs& args, int layer) {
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


void ProbeDisplay::drawField(NVGcontext* vg, Vec size) {
	AxesView view;
	if (!view.fit(size))
		return;

	Vector3 u = normalize(target);

	// An orthonormal pair perpendicular to the target, which the region is laid
	// out on. The camera is orthographic, so the circle projects to an ellipse
	// with no need to sort anything by depth.
	Vector3 e1 = cross(Vector3{0.f, 0.f, 1.f}, u);
	if (length(e1) < 1e-3f)
		e1 = cross(Vector3{1.f, 0.f, 0.f}, u);
	e1 = normalize(e1);
	Vector3 e2 = normalize(cross(u, e1));
	float a = math::clamp(halfAngle, 0.f, 180.f) * DEG2RAD;

	Vec rim[REGION_SEGMENTS];
	for (int i = 0; i < REGION_SEGMENTS; i++)
		rim[i] = view.project(capPoint(u, e1, e2, a, 2.f * float(M_PI) * (float) i / (float) REGION_SEGMENTS));

	// The region itself, under the axes so that those stay readable through it:
	// how much of it is lit is ON AXIS, so it comes up as the sound comes on
	// target and is gone when nothing is being measured.
	float lit = math::clamp(onAxis, 0.f, 1.f);
	if (lit > 0.f) {
		nvgBeginPath(vg);
		nvgMoveTo(vg, rim[0].x, rim[0].y);
		for (int i = 1; i < REGION_SEGMENTS; i++)
			nvgLineTo(vg, rim[i].x, rim[i].y);
		nvgClosePath(vg);
		nvgFillColor(vg, nvgRGBA(0xd4, 0xbf, 0xff, (int) (REGION_FILL_ALPHA * lit)));
		nvgFill(vg);
	}

	view.drawFieldAxes(vg);
	view.drawFieldNames(vg);

	// Its outline, and two arcs crossing at the target: without them the circle
	// reads as a ring drawn around the arrow rather than as the piece of the
	// sphere it stands for.
	nvgStrokeColor(vg, REGION);
	nvgStrokeWidth(vg, REGION_WIDTH);
	nvgBeginPath(vg);
	nvgMoveTo(vg, rim[0].x, rim[0].y);
	for (int i = 1; i < REGION_SEGMENTS; i++)
		nvgLineTo(vg, rim[i].x, rim[i].y);
	nvgClosePath(vg);
	nvgStroke(vg);

	// Two of them, at right angles to each other: a pair at opposite bearings
	// would be two halves of one great circle, which joins up into a single
	// curve across the region and says nothing the outline does not.
	nvgStrokeColor(vg, REGION_ARC);
	for (int arc = 0; arc < 2; arc++) {
		float phi = arc == 0 ? 0.f : float(M_PI) / 2.f;
		nvgBeginPath(vg);
		for (int i = 0; i <= ARC_SEGMENTS; i++) {
			float t = a * (2.f * (float) i / (float) ARC_SEGMENTS - 1.f);
			Vec point = view.project(capPoint(u, e1, e2, t, phi));
			if (i == 0)
				nvgMoveTo(vg, point.x, point.y);
			else
				nvgLineTo(vg, point.x, point.y);
		}
		nvgStroke(vg);
	}

	view.drawRay(vg, u, TARGET);

	// Over the target, which is always drawn: the flow is what is being
	// measured, and the purple arrow is the one the probe is aimed along.
	if (measuring)
		view.drawRay(vg, flow, FLOW);
}


} // namespace sp4t
