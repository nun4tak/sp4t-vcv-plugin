#pragma once

#include <algorithm>
#include <cmath>


namespace sp4t {


const float DEG2RAD = float(M_PI) / 180.f;
const float RAD2DEG = 180.f / float(M_PI);

/** Vector in the ambiX frame: x front, y left, z up. */
struct Vector3 {
	float x, y, z;
};

/** Azimuth (anticlockwise from the front, toward the left) and elevation
 * (upward), in degrees. */
struct Direction {
	float azimuth, elevation;
};

inline float dot(const Vector3& a, const Vector3& b) {
	return a.x * b.x + a.y * b.y + a.z * b.z;
}

inline Vector3 cross(const Vector3& a, const Vector3& b) {
	return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
}

inline float length(const Vector3& v) {
	return std::sqrt(dot(v, v));
}

/** The same direction, of unit length, or the front for a vector too short to
 * have a direction. */
inline Vector3 normalize(const Vector3& v) {
	float norm = length(v);
	return norm > 1e-12f ? Vector3{v.x / norm, v.y / norm, v.z / norm} : Vector3{1.f, 0.f, 0.f};
}

/** Unit vector pointing to the direction given in degrees. */
inline Vector3 directionToVector(float azimuth, float elevation) {
	float a = azimuth * DEG2RAD;
	float e = elevation * DEG2RAD;
	return {std::cos(e) * std::cos(a), std::cos(e) * std::sin(a), std::sin(e)};
}

/** Returns azimuth in [-180, 180] and elevation in [-90, 90]. */
inline Direction vectorToDirection(const Vector3& v) {
	return {std::atan2(v.y, v.x) * RAD2DEG, std::atan2(v.z, std::hypot(v.x, v.y)) * RAD2DEG};
}


/** Slews a direction toward a target one, along the great circle between them
 * and so always on the sphere.
 *
 * Slewing azimuth and elevation separately would take the long way round
 * across the +/-180 degree seam and misbehave near the poles, and the SDK's
 * slew limiters act on each component separately: the linear mode would then
 * move faster diagonally than along an axis, the path would not be a great
 * circle, and a target on the opposite side would be reached through the
 * centre of the sphere. The step below is a few lines and keeps both modes on
 * the sphere. EXPONENTIAL is the law of `dsp::TExponentialFilter`, applied to
 * the angle rather than to the coordinates.
 */
struct SphericalSlew {
	enum Mode {
		/** Constant angular speed: the time is what a half turn takes. */
		LINEAR,
		/** A fixed fraction of the remaining angle per unit of time, i.e. the
		 * time is the time constant. */
		EXPONENTIAL
	};

	/** The direction in force, a unit vector, the front to begin with. */
	Vector3 value = {1.f, 0.f, 0.f};

	/** Sets the response and the reaction time, in seconds, for a sample time
	 * of `deltaTime`: the step one sample takes is worked out here, so that
	 * this can be called at control rate rather than per sample. */
	void setSlew(int newMode, float time, float deltaTime) {
		mode = newMode;
		time = std::max(time, 1e-6f);
		step = mode == LINEAR ? float(M_PI) * deltaTime / time : 1.f - std::exp(-deltaTime / time);
	}

	void reset() { value = {1.f, 0.f, 0.f}; }

	/** Moves one sample toward `target`, a unit vector. */
	const Vector3& process(const Vector3& target) {
		float cosine = dot(value, target);
		// Already there, to within a thousandth of a degree: snap, which also
		// spares the trigonometry once the direction has settled.
		if (cosine >= 0.99999998f) {
			value = target;
			return value;
		}
		float angle = std::acos(std::max(cosine, -1.f));
		float travel = mode == LINEAR ? std::min(angle, step) : angle * step;

		// Toward the target, in the plane of the two: the component of the
		// target perpendicular to where we are.
		Vector3 u = {target.x - cosine * value.x, target.y - cosine * value.y, target.z - cosine * value.z};
		float norm = length(u);
		if (norm > 1e-6f) {
			u = {u.x / norm, u.y / norm, u.z / norm};
		}
		else {
			// The target is (almost) opposite, so the plane is undefined: take
			// the horizontal direction perpendicular to where we are, so that a
			// half turn goes round through the horizon, or the front when we are
			// pointing straight up or down.
			Vector3 horizontal = cross(Vector3{0.f, 0.f, 1.f}, value);
			u = length(horizontal) > 1e-6f ? normalize(horizontal) : Vector3{1.f, 0.f, 0.f};
		}

		float c = std::cos(travel);
		float s = std::sin(travel);
		value = normalize(Vector3{c * value.x + s * u.x, c * value.y + s * u.y, c * value.z + s * u.z});
		return value;
	}

private:
	int mode = EXPONENTIAL;
	/** The angle one sample covers (LINEAR), or the fraction of the remaining
	 * angle it covers (EXPONENTIAL). */
	float step = 1.f;
};


} // namespace sp4t
