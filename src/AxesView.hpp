#pragma once

#include "plugin.hpp"
#include "SphericalCoordinates.hpp"


namespace sp4t {


/** The 3D view of the sound field that the Rotate and Follow screens are drawn
 * in: one camera, the x, y, z axes of the field as grey diameters with their
 * names, and arrows for whatever each screen puts on top of them.
 *
 * Same camera and stroke settings as the 3D sphere view of AmbisonicDisplay,
 * without the sphere graticules, but with shorter axes and larger names and
 * arrowheads: these screens hold several arrows each and only their directions
 * matter. The figure is laid out for the longest it can get -- an arrow and its
 * name pointing anywhere -- so that the two screens stay the same size and the
 * origin never moves with what is being drawn.
 *
 * Built for a screen of a given size by fit(), in the reference units of
 * AmbisonicDisplay, and holds no state beyond that geometry.
 */
struct AxesView {
	/** Centre of the figure (the origin of the field) and half-length of the
	 * axes, i.e. the radius of the unit sphere on screen. */
	Vec center;
	float radius = 0.f;

	/** Sets the geometry up for a screen of this size. Returns false when there
	 * is no room to draw anything. */
	bool fit(Vec size);

	/** Where a direction of the field lands on the screen, i.e. the point where
	 * it meets the unit sphere. */
	Vec project(const Vector3& v) const { return center.plus(tipOffset(v)); }

	/** The three grey axes of the field, as diameters, and their names. Drawn in
	 * two calls so that a screen can put its own arrows between them. */
	void drawFieldAxes(NVGcontext* vg) const;
	void drawFieldNames(NVGcontext* vg) const;

	/** An axis of the field, as a diameter with an arrow at its positive end. */
	void drawDiameter(NVGcontext* vg, const Vector3& axis, NVGcolor color) const;
	/** A direction, as a single arrow from the origin to the unit sphere. */
	void drawRay(NVGcontext* vg, const Vector3& v, NVGcolor color) const;

	/** The name of a direction, placed as the names of the field axes are: just
	 * past the arrowhead, in the direction the arrow points. */
	Vec nameOffset(const Vector3& v) const;
	void drawName(NVGcontext* vg, Vec p, const char* text, NVGcolor color,
	              int align = NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE) const;
	/** Advance width of a name, to align one name on another. */
	float nameAdvance(NVGcontext* vg, const char* text) const;

private:
	/** Camera basis: the screen right and up directions, in the field frame. */
	Vector3 right = {0.f, 1.f, 0.f};
	Vector3 up = {0.f, 0.f, 1.f};

	Vec tipOffset(const Vector3& v) const;
	/** Screen direction of an axis, with a fallback for an axis pointing at the
	 * camera, whose projection has no direction of its own. */
	Vec screenDirection(const Vector3& v) const;
	/** The arrowhead at `tip`, pointing along `u`, and the line from `from`. */
	void drawArrow(NVGcontext* vg, Vec from, const Vector3& v, NVGcolor color) const;
};


} // namespace sp4t
