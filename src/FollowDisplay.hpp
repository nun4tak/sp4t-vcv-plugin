#pragma once

#include "plugin.hpp"
#include "SphericalCoordinates.hpp"


namespace sp4t {


/** Screen showing where the sound is coming from: the x, y, z axes of the field
 * in grey, the direction the outputs are on as a green arrow from the origin
 * to the unit sphere, and the raw estimate of the analysis as the same arrow in
 * a dim, desaturated green, which the bright one can be seen chasing.
 *
 * Drawn in the view AxesView lays out, which the Rotate screen shares, so the
 * two figures are the same size and the origin never moves.
 *
 * The widget is independent of any module: its owner sets the directions, e.g.,
 * from ModuleWidget::step() (UI thread). The values it starts on are what the
 * module browser shows, i.e. one arrow at an illustrative direction.
 */
struct FollowDisplay : TransparentWidget {
	/** The direction the outputs are on, i.e. the slewed one. */
	Vector3 direction = directionToVector(30.f, 20.f);
	/** Where the analysis points, before the slew. */
	Vector3 raw = {1.f, 0.f, 0.f};
	/** Set while the analysis has a direction of its own, i.e. cleared when the
	 * field is silent or nothing is patched, and the dim arrow has nothing to
	 * show. The arrow of the direction is drawn either way: it is what the
	 * outputs are on. */
	bool tracking = false;

	void drawLayer(const DrawArgs& args, int layer) override;

private:
	void drawField(NVGcontext* vg, Vec size);
};


} // namespace sp4t
