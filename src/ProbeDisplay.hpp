#pragma once

#include "plugin.hpp"
#include "SphericalCoordinates.hpp"


namespace sp4t {


/** Screen showing where a probe is aimed and what it measures: the x, y, z axes
 * of the field in grey, the target direction as a purple arrow from the origin
 * to the unit sphere with the region of its acceptance around it, and the
 * energy flow the analysis reads as a second arrow, whose length is D/T.
 *
 * The region is the cap the cone of ON AXIS cuts out of the unit sphere: the
 * circle where the two meet, with two arcs running from the target out to it,
 * which say that it is a piece of the sphere rather than a ring drawn around
 * the arrow. It is filled with the same purple, the more opaque the higher
 * ON AXIS reads, so the region lights up as the sound comes on target -- the
 * flow arrow alone, which can be short or point anywhere, shows that far less
 * clearly.
 *
 * Drawn in the view AxesView lays out, which the Follow and Rotate screens
 * share, so the three figures are the same size and the origin never moves.
 *
 * The widget is independent of any module: its owner sets the target, the cone
 * and the flow, e.g. from ModuleWidget::step() (UI thread). The values it
 * starts on are what the module browser shows, i.e. the target at the front
 * with the cone of the default Q and a flow at an illustrative direction
 * inside it.
 */
struct ProbeDisplay : TransparentWidget {
	/** The direction the pickup is aimed at, a unit vector. */
	Vector3 target = {1.f, 0.f, 0.f};
	/** Half-angle of the cone drawn around the target, in degrees: the angle
	 * off target at which ON AXIS falls to half. */
	float halfAngle = 60.f;
	/** The ON AXIS measurement, 0 to 1, which the region is lit by. */
	float onAxis = 0.69f;
	/** The energy flow I / E: its direction, and its length D/T. The value it
	 * starts on is 20 degrees left and 15 up, at a D/T of 0.76. */
	Vector3 flow = {0.690f, 0.251f, 0.197f};
	/** Set while there is a field being measured, i.e. cleared when nothing is
	 * patched or the field is silent, and the flow arrow has nothing to show.
	 * The target and its region are drawn either way: they are where the probe
	 * looks, whether or not anything is coming in. */
	bool measuring = true;

	void drawLayer(const DrawArgs& args, int layer) override;

private:
	void drawField(NVGcontext* vg, Vec size);
};


} // namespace sp4t
