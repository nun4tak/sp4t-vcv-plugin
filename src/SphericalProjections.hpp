#pragma once

#include "SphericalCoordinates.hpp"

#include <cmath>


namespace sp4t {


/** A direction projected onto the plane of a screen, in units of the half-width
 * and the half-height of the plot: `u` grows to the right of the screen, `v`
 * upward, and both stay within [-1, 1] over the whole sphere.
 *
 * A plot centred on `c` and spanning `2 a` by `2 b` draws the point at
 * (c.x + a u, c.y - b v).
 */
struct PlanePoint {
	float u, v;
};


/** Equirectangular (cartesian) projection: azimuth on the horizontal axis,
 * +180 degrees at the left edge and -180 at the right (the front in the
 * centre), elevation on the vertical axis. */
inline PlanePoint cartesianProject(float azimuth, float elevation) {
	return {-azimuth / 180.f, elevation / 90.f};
}


inline Direction cartesianUnproject(PlanePoint p) {
	return {-180.f * p.u, 90.f * p.v};
}


/** Hammer equal-area projection of the whole sphere, the front in the centre
 * and the left on the left. The sphere fills the unit disc of the (u, v) plane,
 * with the +/-180 degrees meridian on its rim. */
inline PlanePoint hammerProject(float azimuth, float elevation) {
	float halfLambda = azimuth * DEG2RAD / 2.f;
	float phi = elevation * DEG2RAD;
	float denom = std::sqrt(1.f + std::cos(phi) * std::cos(halfLambda));
	return {-std::cos(phi) * std::sin(halfLambda) / denom, std::sin(phi) / denom};
}


/** The direction a point of that plane stands for, or false for a point outside
 * the unit disc, which the projection does not reach. */
inline bool hammerUnproject(PlanePoint p, Direction& direction) {
	float rho2 = p.u * p.u + p.v * p.v;
	// The rim is exactly the unit circle, which the poles and the +/-180
	// degrees meridian land on: the tolerance keeps rounding from pushing them
	// outside the projection.
	if (rho2 > 1.f + 1e-3f)
		return false;
	float z = std::sqrt(std::fmax(1.f - rho2 / 2.f, 0.f));
	float sinPhi = float(M_SQRT2) * z * p.v;
	direction.elevation = std::asin(std::fmin(std::fmax(sinPhi, -1.f), 1.f)) * RAD2DEG;
	direction.azimuth = -2.f * std::atan2(float(M_SQRT2) * z * p.u, 2.f * z * z - 1.f) * RAD2DEG;
	return true;
}


} // namespace sp4t
