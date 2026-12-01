#include "PowerMapDisplay.hpp"

#include "ScreenStyle.hpp"
#include "SphericalProjections.hpp"

#include <algorithm>
#include <cmath>


namespace sp4t {


const Vec PowerMapDisplay::REFERENCE_SIZE = mm2px(Vec(87.984f, 64.5f));


namespace {

enum {
	NUM_AZIMUTHS = AmbiPowerMap::NUM_AZIMUTHS,
	NUM_ELEVATIONS = AmbiPowerMap::NUM_ELEVATIONS,
	GRID_SIZE = AmbiPowerMap::GRID_SIZE,
};

/** Resolution of the map image, in pixels per millimetre of panel. The image is
 * scaled to the plot when it is drawn, so this is independent of the zoom. */
const float IMAGE_PX_PER_MM = 4.f;

/** Size of the direction names and of the captions of the circles, and of the
 * graticule numbers and the labels of the colour scale. The screen is wider
 * than the other ones of the plugin, which is why these are not the sizes of
 * ScreenStyle. */
const float LABEL_SIZE = 11.f;
const float SMALL_SIZE = 8.f;

/** Height of a row of labels, i.e. what one takes above or below a plot. */
const float LABEL_ROW = 1.25f * LABEL_SIZE;
/** Between a label and what it labels. */
const float LABEL_GAP = 2.f;
/** Side margin of the plots. */
const float MARGIN = 4.f;
/** Room for the elevation numbers on the left of the cartesian plot. */
const float NUMBER_GUTTER = 15.f;

/** The colour scale at the bottom of the screen: about 40 mm wide, with its
 * two labels on either side of it. */
const float SCALE_WIDTH = 118.f;
const float SCALE_HEIGHT = 6.f;
const float SCALE_LABEL_GAP = 4.f;
const float SCALE_LABEL_ROOM = 26.f;
/** The ends of the scale are read on their own, away from the graticule
 * numbers, so they are set larger than those. */
const float SCALE_LABEL_SIZE = 10.f;
/** Height of the band it takes at the bottom. */
const float SCALE_BAND = 13.f;

/** Radii of the three circles of the circles view, in reference units: about
 * 10 mm for the side and front views and 15 mm for the top one, which is what
 * is left once each rim has room outside it for its axis names. */
const float CIRCLE_RADIUS = 30.f;
const float TOP_CIRCLE_RADIUS = 44.f;

/** Cap height of a label, as a fraction of its size. */
const float LABEL_HALF_HEIGHT = 0.35f * LABEL_SIZE;
/** The arrow at the positive end of an axis, and the gap between that end and
 * the axis name, as on the XY/Z projections of AmbisonicDisplay. */
const float ARROW_LENGTH = 4.f;
const float ARROW_HALF_WIDTH = 1.8f;
const float NAME_GAP = LABEL_HALF_HEIGHT + 2.f;
/** Room an axis name takes outside the rim it points out of. */
const float NAME_ROOM = NAME_GAP + LABEL_HALF_HEIGHT;

const float GRID_WIDTH = 0.5f;
const float OUTLINE_WIDTH = 0.8f;

/** What 0 dB means on the absolute scale: 5 V RMS, i.e. 25 V^2, the full-scale
 * audio level the meters of the plugin are referenced to. A source at Rack's
 * 5 V peak is a sine of 12.5 V^2, so it reads -3 dB, as it would on any RMS
 * meter. */
const float REFERENCE_POWER = 25.f;

/** Stops of the Ayu colour map, which runs from the screen showing through,
 * via the Ayu blues, to its green, orange and red. It is not perceptually
 * uniform on purpose: most of a subspace map shows in blue, and only the
 * centres of its peaks reach the warm colours. */
struct ColorStop {
	float at;
	uint8_t r, g, b, a;
};

const ColorStop AYU_STOPS[] = {
	{0.00f, 0x14, 0x3a, 0x5a, 0x00},
	{0.20f, 0x14, 0x3a, 0x5a, 0xcc},
	{0.45f, 0x39, 0xba, 0xe6, 0xff},
	{0.68f, 0xaa, 0xd9, 0x4c, 0xff},
	{0.85f, 0xff, 0xb4, 0x54, 0xff},
	{1.00f, 0xf0, 0x71, 0x78, 0xff},
};
const int NUM_AYU_STOPS = (int) (sizeof(AYU_STOPS) / sizeof(AYU_STOPS[0]));

/** Matplotlib's inferno (CC0), perceptually uniform and the closest of its
 * uniform maps to the Ayu palette. It starts from a near-black about 6 CIELAB
 * units from the screen colour, so it is drawn opaque: its floor blends into
 * the screen by itself. */
const uint8_t INFERNO[256 * 3] = {
	0x00, 0x00, 0x04, 0x01, 0x00, 0x05, 0x01, 0x01, 0x06, 0x01, 0x01, 0x08, 0x02, 0x01, 0x0a, 0x02, 0x02, 0x0c, 0x02,
	0x02, 0x0e, 0x03, 0x02, 0x10, 0x04, 0x03, 0x12, 0x04, 0x03, 0x14, 0x05, 0x04, 0x17, 0x06, 0x04, 0x19, 0x07, 0x05,
	0x1b, 0x08, 0x05, 0x1d, 0x09, 0x06, 0x1f, 0x0a, 0x07, 0x22, 0x0b, 0x07, 0x24, 0x0c, 0x08, 0x26, 0x0d, 0x08, 0x29,
	0x0e, 0x09, 0x2b, 0x10, 0x09, 0x2d, 0x11, 0x0a, 0x30, 0x12, 0x0a, 0x32, 0x14, 0x0b, 0x34, 0x15, 0x0b, 0x37, 0x16,
	0x0b, 0x39, 0x18, 0x0c, 0x3c, 0x19, 0x0c, 0x3e, 0x1b, 0x0c, 0x41, 0x1c, 0x0c, 0x43, 0x1e, 0x0c, 0x45, 0x1f, 0x0c,
	0x48, 0x21, 0x0c, 0x4a, 0x23, 0x0c, 0x4c, 0x24, 0x0c, 0x4f, 0x26, 0x0c, 0x51, 0x28, 0x0b, 0x53, 0x29, 0x0b, 0x55,
	0x2b, 0x0b, 0x57, 0x2d, 0x0b, 0x59, 0x2f, 0x0a, 0x5b, 0x31, 0x0a, 0x5c, 0x32, 0x0a, 0x5e, 0x34, 0x0a, 0x5f, 0x36,
	0x09, 0x61, 0x38, 0x09, 0x62, 0x39, 0x09, 0x63, 0x3b, 0x09, 0x64, 0x3d, 0x09, 0x65, 0x3e, 0x09, 0x66, 0x40, 0x0a,
	0x67, 0x42, 0x0a, 0x68, 0x44, 0x0a, 0x68, 0x45, 0x0a, 0x69, 0x47, 0x0b, 0x6a, 0x49, 0x0b, 0x6a, 0x4a, 0x0c, 0x6b,
	0x4c, 0x0c, 0x6b, 0x4d, 0x0d, 0x6c, 0x4f, 0x0d, 0x6c, 0x51, 0x0e, 0x6c, 0x52, 0x0e, 0x6d, 0x54, 0x0f, 0x6d, 0x55,
	0x0f, 0x6d, 0x57, 0x10, 0x6e, 0x59, 0x10, 0x6e, 0x5a, 0x11, 0x6e, 0x5c, 0x12, 0x6e, 0x5d, 0x12, 0x6e, 0x5f, 0x13,
	0x6e, 0x61, 0x13, 0x6e, 0x62, 0x14, 0x6e, 0x64, 0x15, 0x6e, 0x65, 0x15, 0x6e, 0x67, 0x16, 0x6e, 0x69, 0x16, 0x6e,
	0x6a, 0x17, 0x6e, 0x6c, 0x18, 0x6e, 0x6d, 0x18, 0x6e, 0x6f, 0x19, 0x6e, 0x71, 0x19, 0x6e, 0x72, 0x1a, 0x6e, 0x74,
	0x1a, 0x6e, 0x75, 0x1b, 0x6e, 0x77, 0x1c, 0x6d, 0x78, 0x1c, 0x6d, 0x7a, 0x1d, 0x6d, 0x7c, 0x1d, 0x6d, 0x7d, 0x1e,
	0x6d, 0x7f, 0x1e, 0x6c, 0x80, 0x1f, 0x6c, 0x82, 0x20, 0x6c, 0x84, 0x20, 0x6b, 0x85, 0x21, 0x6b, 0x87, 0x21, 0x6b,
	0x88, 0x22, 0x6a, 0x8a, 0x22, 0x6a, 0x8c, 0x23, 0x69, 0x8d, 0x23, 0x69, 0x8f, 0x24, 0x69, 0x90, 0x25, 0x68, 0x92,
	0x25, 0x68, 0x93, 0x26, 0x67, 0x95, 0x26, 0x67, 0x97, 0x27, 0x66, 0x98, 0x27, 0x66, 0x9a, 0x28, 0x65, 0x9b, 0x29,
	0x64, 0x9d, 0x29, 0x64, 0x9f, 0x2a, 0x63, 0xa0, 0x2a, 0x63, 0xa2, 0x2b, 0x62, 0xa3, 0x2c, 0x61, 0xa5, 0x2c, 0x60,
	0xa6, 0x2d, 0x60, 0xa8, 0x2e, 0x5f, 0xa9, 0x2e, 0x5e, 0xab, 0x2f, 0x5e, 0xad, 0x30, 0x5d, 0xae, 0x30, 0x5c, 0xb0,
	0x31, 0x5b, 0xb1, 0x32, 0x5a, 0xb3, 0x32, 0x5a, 0xb4, 0x33, 0x59, 0xb6, 0x34, 0x58, 0xb7, 0x35, 0x57, 0xb9, 0x35,
	0x56, 0xba, 0x36, 0x55, 0xbc, 0x37, 0x54, 0xbd, 0x38, 0x53, 0xbf, 0x39, 0x52, 0xc0, 0x3a, 0x51, 0xc1, 0x3a, 0x50,
	0xc3, 0x3b, 0x4f, 0xc4, 0x3c, 0x4e, 0xc6, 0x3d, 0x4d, 0xc7, 0x3e, 0x4c, 0xc8, 0x3f, 0x4b, 0xca, 0x40, 0x4a, 0xcb,
	0x41, 0x49, 0xcc, 0x42, 0x48, 0xce, 0x43, 0x47, 0xcf, 0x44, 0x46, 0xd0, 0x45, 0x45, 0xd2, 0x46, 0x44, 0xd3, 0x47,
	0x43, 0xd4, 0x48, 0x42, 0xd5, 0x4a, 0x41, 0xd7, 0x4b, 0x3f, 0xd8, 0x4c, 0x3e, 0xd9, 0x4d, 0x3d, 0xda, 0x4e, 0x3c,
	0xdb, 0x50, 0x3b, 0xdd, 0x51, 0x3a, 0xde, 0x52, 0x38, 0xdf, 0x53, 0x37, 0xe0, 0x55, 0x36, 0xe1, 0x56, 0x35, 0xe2,
	0x57, 0x34, 0xe3, 0x59, 0x33, 0xe4, 0x5a, 0x31, 0xe5, 0x5c, 0x30, 0xe6, 0x5d, 0x2f, 0xe7, 0x5e, 0x2e, 0xe8, 0x60,
	0x2d, 0xe9, 0x61, 0x2b, 0xea, 0x63, 0x2a, 0xeb, 0x64, 0x29, 0xeb, 0x66, 0x28, 0xec, 0x67, 0x26, 0xed, 0x69, 0x25,
	0xee, 0x6a, 0x24, 0xef, 0x6c, 0x23, 0xef, 0x6e, 0x21, 0xf0, 0x6f, 0x20, 0xf1, 0x71, 0x1f, 0xf1, 0x73, 0x1d, 0xf2,
	0x74, 0x1c, 0xf3, 0x76, 0x1b, 0xf3, 0x78, 0x19, 0xf4, 0x79, 0x18, 0xf5, 0x7b, 0x17, 0xf5, 0x7d, 0x15, 0xf6, 0x7e,
	0x14, 0xf6, 0x80, 0x13, 0xf7, 0x82, 0x12, 0xf7, 0x84, 0x10, 0xf8, 0x85, 0x0f, 0xf8, 0x87, 0x0e, 0xf8, 0x89, 0x0c,
	0xf9, 0x8b, 0x0b, 0xf9, 0x8c, 0x0a, 0xf9, 0x8e, 0x09, 0xfa, 0x90, 0x08, 0xfa, 0x92, 0x07, 0xfa, 0x94, 0x07, 0xfb,
	0x96, 0x06, 0xfb, 0x97, 0x06, 0xfb, 0x99, 0x06, 0xfb, 0x9b, 0x06, 0xfb, 0x9d, 0x07, 0xfc, 0x9f, 0x07, 0xfc, 0xa1,
	0x08, 0xfc, 0xa3, 0x09, 0xfc, 0xa5, 0x0a, 0xfc, 0xa6, 0x0c, 0xfc, 0xa8, 0x0d, 0xfc, 0xaa, 0x0f, 0xfc, 0xac, 0x11,
	0xfc, 0xae, 0x12, 0xfc, 0xb0, 0x14, 0xfc, 0xb2, 0x16, 0xfc, 0xb4, 0x18, 0xfb, 0xb6, 0x1a, 0xfb, 0xb8, 0x1d, 0xfb,
	0xba, 0x1f, 0xfb, 0xbc, 0x21, 0xfb, 0xbe, 0x23, 0xfa, 0xc0, 0x26, 0xfa, 0xc2, 0x28, 0xfa, 0xc4, 0x2a, 0xfa, 0xc6,
	0x2d, 0xf9, 0xc7, 0x2f, 0xf9, 0xc9, 0x32, 0xf9, 0xcb, 0x35, 0xf8, 0xcd, 0x37, 0xf8, 0xcf, 0x3a, 0xf7, 0xd1, 0x3d,
	0xf7, 0xd3, 0x40, 0xf6, 0xd5, 0x43, 0xf6, 0xd7, 0x46, 0xf5, 0xd9, 0x49, 0xf5, 0xdb, 0x4c, 0xf4, 0xdd, 0x4f, 0xf4,
	0xdf, 0x53, 0xf4, 0xe1, 0x56, 0xf3, 0xe3, 0x5a, 0xf3, 0xe5, 0x5d, 0xf2, 0xe6, 0x61, 0xf2, 0xe8, 0x65, 0xf2, 0xea,
	0x69, 0xf1, 0xec, 0x6d, 0xf1, 0xed, 0x71, 0xf1, 0xef, 0x75, 0xf1, 0xf1, 0x79, 0xf2, 0xf2, 0x7d, 0xf2, 0xf4, 0x82,
	0xf3, 0xf5, 0x86, 0xf3, 0xf6, 0x8a, 0xf4, 0xf8, 0x8e, 0xf5, 0xf9, 0x92, 0xf6, 0xfa, 0x96, 0xf8, 0xfb, 0x9a, 0xf9,
	0xfc, 0x9d, 0xfa, 0xfd, 0xa1, 0xfc, 0xff, 0xa4,
};

/** 256 RGBA entries of a colour map, built once. */
const uint8_t* colorTable(int colorMap) {
	static const std::vector<uint8_t> ayu = [] {
		std::vector<uint8_t> table(256 * 4);
		for (int i = 0; i < 256; i++) {
			float t = i / 255.f;
			int s = 0;
			while (s < NUM_AYU_STOPS - 2 && t > AYU_STOPS[s + 1].at)
				s++;
			const ColorStop& lo = AYU_STOPS[s];
			const ColorStop& hi = AYU_STOPS[s + 1];
			float f = hi.at > lo.at ? (t - lo.at) / (hi.at - lo.at) : 0.f;
			f = std::min(std::max(f, 0.f), 1.f);
			table[4 * i + 0] = (uint8_t) std::lround(lo.r + (hi.r - lo.r) * f);
			table[4 * i + 1] = (uint8_t) std::lround(lo.g + (hi.g - lo.g) * f);
			table[4 * i + 2] = (uint8_t) std::lround(lo.b + (hi.b - lo.b) * f);
			table[4 * i + 3] = (uint8_t) std::lround(lo.a + (hi.a - lo.a) * f);
		}
		return table;
	}();
	/** An opaque table out of one of the matplotlib maps above. */
	auto opaque = [](const uint8_t* rgb) {
		std::vector<uint8_t> table(256 * 4);
		for (int i = 0; i < 256; i++) {
			for (int c = 0; c < 3; c++)
				table[4 * i + c] = rgb[3 * i + c];
			table[4 * i + 3] = 0xff;
		}
		return table;
	};
	static const std::vector<uint8_t> inferno = opaque(INFERNO);

	return (colorMap == PowerMapDisplay::COLOR_AYU ? ayu : inferno).data();
}

/** Small, dim label: a graticule number or an end of the colour scale. The
 * screen is wider than the ones drawGridLabel() is sized for. */
void drawSmallLabel(NVGcontext* vg, Vec p, const std::string& text, int align, float size = SMALL_SIZE) {
	drawText(vg, LABEL_FONT, size, SCREEN_TEXT_DIM, align, p, text.c_str());
}

void strokePath(NVGcontext* vg, NVGcolor color, float width) {
	nvgStrokeColor(vg, color);
	nvgStrokeWidth(vg, width);
	nvgStroke(vg);
}

/** One axis of a circle, as a diameter with an arrow at its positive end and
 * its name just outside the rim, drawn as the XY/Z projections of
 * AmbisonicDisplay draw theirs. `name` may be NULL, which leaves the arrow
 * alone.
 */
void drawAxis(NVGcontext* vg, Vec center, float radius, Vec direction, const char* name) {
	Vec tip = center.plus(direction.mult(radius));
	Vec base = tip.minus(direction.mult(ARROW_LENGTH));
	Vec normal(-direction.y, direction.x);

	nvgBeginPath(vg);
	Vec negative = center.minus(direction.mult(radius));
	nvgMoveTo(vg, negative.x, negative.y);
	nvgLineTo(vg, base.x, base.y);
	strokePath(vg, SCREEN_OUTLINE, OUTLINE_WIDTH);

	nvgBeginPath(vg);
	nvgMoveTo(vg, tip.x, tip.y);
	nvgLineTo(vg, base.x + normal.x * ARROW_HALF_WIDTH, base.y + normal.y * ARROW_HALF_WIDTH);
	nvgLineTo(vg, base.x - normal.x * ARROW_HALF_WIDTH, base.y - normal.y * ARROW_HALF_WIDTH);
	nvgClosePath(vg);
	nvgFillColor(vg, SCREEN_OUTLINE);
	nvgFill(vg);

	if (name)
		drawLabel(
			vg, center.plus(direction.mult(radius + NAME_GAP)), name, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE, LABEL_SIZE);
}

} // namespace


std::vector<std::string> PowerMapDisplay::getViewLabels() {
	return {"Cartesian", "Hammer", "Circles (side, top, front)"};
}


std::vector<std::string> PowerMapDisplay::getViewTexts() {
	return {"CARTESIAN", "HAMMER", "CIRCLES"};
}


std::vector<std::string> PowerMapDisplay::getScaleModeLabels() {
	return {"Absolute (0 dB = 5 V RMS)", "Relative (peak of the map)"};
}


std::vector<std::string> PowerMapDisplay::getColorMapLabels() {
	return {"Inferno", "Ayu"};
}


PowerMapDisplay::~PowerMapDisplay() {
	// The context is usually gone by now, in which case onContextDestroy() has
	// already dropped the image.
	if (image >= 0 && APP && APP->window && APP->window->vg)
		nvgDeleteImage(APP->window->vg, image);
	image = -1;
}


void PowerMapDisplay::onContextDestroy(const ContextDestroyEvent& e) {
	if (image >= 0)
		nvgDeleteImage(e.vg, image);
	image = -1;
	imageDirty = true;
	TransparentWidget::onContextDestroy(e);
}


void PowerMapDisplay::setMap(const float* values, float peak, bool absolute, bool blank) {
	if (map.size() != (size_t) GRID_SIZE)
		map.assign(GRID_SIZE, 0.f);
	std::copy(values, values + GRID_SIZE, map.begin());
	haveMap = true;
	mapBlank = blank;
	mapPeak = peak;
	mapAbsolute = absolute;
	imageDirty = true;
}


bool PowerMapDisplay::absoluteScale() const {
	return scaleMode == SCALE_ABSOLUTE && mapAbsolute;
}


PowerMapDisplay::Sample PowerMapDisplay::sampleOf(Direction direction) {
	float azimuthIndex = (180.f - direction.azimuth) / 2.f;
	float elevationIndex = (90.f - direction.elevation) / 2.f;
	int a = math::clamp((int) std::floor(azimuthIndex), 0, (int) NUM_AZIMUTHS - 2);
	int e = math::clamp((int) std::floor(elevationIndex), 0, (int) NUM_ELEVATIONS - 2);
	Sample sample;
	sample.base = e * NUM_AZIMUTHS + a;
	sample.fx = math::clamp(azimuthIndex - a, 0.f, 1.f);
	sample.fy = math::clamp(elevationIndex - e, 0.f, 1.f);
	return sample;
}


/** The direction a point of one of the three discs stands for.
 *
 * Each disc is an orthographic projection along the axis of its view, which
 * folds two hemispheres onto it: `w` is the component along that axis, of either
 * sign. `u` grows to the right of the screen and `v` upward, both in units of
 * the radius.
 */
Direction PowerMapDisplay::circleDirection(int circle, float u, float v, float w) {
	Vector3 vector;
	switch (circle) {
		// Top (XY), seen from above: the front up, the left on the left.
		case 1: vector = {v, -u, w}; break;
		// Front (YZ), seen from behind the listener: the left on the left.
		case 2: vector = {w, -u, v}; break;
		// Side (XZ), seen from the right of the listener: the front on the
		// right, the top up.
		default: vector = {u, w, v}; break;
	}
	return vectorToDirection(vector);
}


float PowerMapDisplay::scalePosition(float value) const {
	if (!(value > 0.f) || !(rangeDb > 0.f))
		return 0.f;
	// The values are a fraction of the peak of the map, so the relative scale
	// reads them as they are; the absolute one puts that peak back and compares
	// it with the fixed reference.
	float level = absoluteScale() ? value * mapPeak / REFERENCE_POWER : value;
	if (!(level > 0.f))
		return 0.f;
	return math::clamp(1.f + 10.f * std::log10(level) / rangeDb, 0.f, 1.f);
}


PowerMapDisplay::Layout PowerMapDisplay::layoutOf(Vec size) const {
	Layout layout;
	// Everything but the colour scale sits above this.
	float bottom = size.y - SCALE_BAND;

	switch (view) {
		case VIEW_CARTESIAN: {
			float width = std::max(size.x - NUMBER_GUTTER - MARGIN, 1.f);
			layout.a = width / 2.f;
			layout.b = layout.a / 2.f;
			float top = std::max((bottom - (2 * layout.b + 2 * LABEL_ROW)) / 2.f, 0.f) + LABEL_ROW;
			layout.center = Vec(NUMBER_GUTTER + layout.a, top + layout.b);
			layout.plot = Rect(Vec(NUMBER_GUTTER, top), Vec(width, 2 * layout.b));
			break;
		}

		case VIEW_HAMMER: {
			float width = std::max(size.x - 2 * MARGIN, 1.f);
			layout.a = width / 2.f;
			layout.b = layout.a / 2.f;
			float top = std::max((bottom - (2 * layout.b + 2 * LABEL_ROW)) / 2.f, 0.f) + LABEL_ROW;
			layout.center = Vec(size.x / 2.f, top + layout.b);
			layout.plot = Rect(Vec(MARGIN, top), Vec(width, 2 * layout.b));
			break;
		}

		default: {
			layout.circleRadius[0] = CIRCLE_RADIUS;
			layout.circleRadius[1] = TOP_CIRCLE_RADIUS;
			layout.circleRadius[2] = CIRCLE_RADIUS;
			// Spread evenly across the width: the same gap at both edges and
			// between the circles. Each circle also needs room beside it for
			// the name of its horizontal axis, which points right out of the
			// side view and left out of the other two.
			float used = 4 * CIRCLE_RADIUS + 2 * TOP_CIRCLE_RADIUS + 3 * NAME_ROOM;
			float gap = std::max((size.x - used) / 4.f, 0.f);
			// Every circle has a vertical axis, so every one needs that room
			// above it as well; the names of the small circles sit lower than
			// the one of the top circle, which is what the block is measured
			// from.
			float top = std::max((bottom - (NAME_ROOM + 2 * TOP_CIRCLE_RADIUS)) / 2.f, 0.f);
			float centerY = top + NAME_ROOM + TOP_CIRCLE_RADIUS;
			layout.circleCenter[0] = Vec(gap + CIRCLE_RADIUS, centerY);
			layout.circleCenter[1] =
				Vec(2 * gap + 2 * CIRCLE_RADIUS + NAME_ROOM + NAME_ROOM + TOP_CIRCLE_RADIUS, centerY);
			layout.circleCenter[2] = Vec(size.x - gap - CIRCLE_RADIUS, centerY);
			layout.plot = Rect(Vec(layout.circleCenter[0].x - CIRCLE_RADIUS, centerY - TOP_CIRCLE_RADIUS),
			                   Vec(layout.circleCenter[2].x + CIRCLE_RADIUS - layout.circleCenter[0].x + CIRCLE_RADIUS,
			                       2 * TOP_CIRCLE_RADIUS));
			break;
		}
	}
	return layout;
}


void PowerMapDisplay::buildTable(Vec size) {
	if (view == tableView && size.equals(tableSize))
		return;
	tableView = view;
	tableSize = size;

	Layout layout = layoutOf(size);
	samplesPerPixel = view == VIEW_CIRCLES ? 2 : 1;
	float pxPerUnit = IMAGE_PX_PER_MM / mm2px(1.f);
	imageWidth = std::max((int) std::lround(layout.plot.size.x * pxPerUnit), 1);
	imageHeight = std::max((int) std::lround(layout.plot.size.y * pxPerUnit), 1);

	Sample nothing = {-1, 0.f, 0.f};
	table.assign((size_t) imageWidth * imageHeight * samplesPerPixel, nothing);
	pixels.assign((size_t) imageWidth * imageHeight * 4, 0);
	imageDirty = true;
	imageRecreate = true;

	for (int py = 0; py < imageHeight; py++) {
		float y = layout.plot.pos.y + (py + 0.5f) * layout.plot.size.y / imageHeight;
		for (int px = 0; px < imageWidth; px++) {
			float x = layout.plot.pos.x + (px + 0.5f) * layout.plot.size.x / imageWidth;
			Sample* sample = &table[((size_t) py * imageWidth + px) * samplesPerPixel];

			if (view == VIEW_CIRCLES) {
				for (int c = 0; c < NUM_CIRCLES; c++) {
					float r = layout.circleRadius[c];
					float u = (x - layout.circleCenter[c].x) / r;
					float v = (layout.circleCenter[c].y - y) / r;
					float squared = u * u + v * v;
					if (squared > 1.f)
						continue;
					float w = std::sqrt(std::max(1.f - squared, 0.f));
					sample[0] = sampleOf(circleDirection(c, u, v, w));
					sample[1] = sampleOf(circleDirection(c, u, v, -w));
					break;
				}
				continue;
			}

			PlanePoint point = {(x - layout.center.x) / layout.a, (layout.center.y - y) / layout.b};
			Direction direction;
			if (view == VIEW_HAMMER) {
				if (!hammerUnproject(point, direction))
					continue;
			}
			else {
				direction = cartesianUnproject(point);
			}
			sample[0] = sampleOf(direction);
		}
	}
}


void PowerMapDisplay::fillImage(NVGcontext* vg) {
	if (imageRecreate && image >= 0) {
		nvgDeleteImage(vg, image);
		image = -1;
	}
	imageRecreate = false;
	if (imageWidth <= 0 || imageHeight <= 0 || map.size() != (size_t) GRID_SIZE)
		return;
	if (!imageDirty && image >= 0 && colorMap == imageColorMap && rangeDb == imageRange && scaleMode == imageScaleMode)
		return;
	imageDirty = false;
	imageColorMap = colorMap;
	imageScaleMode = scaleMode;
	imageRange = rangeDb;

	const uint8_t* colors = colorTable(colorMap);
	const float* values = map.data();
	const Sample* samples = table.data();
	uint8_t* out = pixels.data();
	int numPixels = imageWidth * imageHeight;

	for (int p = 0; p < numPixels; p++, samples += samplesPerPixel, out += 4) {
		// A disc folding two hemispheres shows the louder of the two, so that
		// no source is ever hidden behind another.
		float value = 0.f;
		bool any = false;
		for (int s = 0; s < samplesPerPixel; s++) {
			if (samples[s].base < 0)
				continue;
			any = true;
			const float* v = values + samples[s].base;
			float top = v[0] + (v[1] - v[0]) * samples[s].fx;
			float bottom = v[NUM_AZIMUTHS] + (v[NUM_AZIMUTHS + 1] - v[NUM_AZIMUTHS]) * samples[s].fx;
			value = std::max(value, top + (bottom - top) * samples[s].fy);
		}
		if (!any) {
			out[0] = out[1] = out[2] = out[3] = 0;
			continue;
		}
		const uint8_t* color = colors + 4 * (int) std::lround(255.f * scalePosition(value));
		out[0] = color[0];
		out[1] = color[1];
		out[2] = color[2];
		out[3] = color[3];
	}

	if (image < 0)
		image = nvgCreateImageRGBA(vg, imageWidth, imageHeight, 0, pixels.data());
	else
		nvgUpdateImage(vg, image, pixels.data());
}


void PowerMapDisplay::drawLayer(const DrawArgs& args, int layer) {
	float scale = std::min(box.size.x / REFERENCE_SIZE.x, box.size.y / REFERENCE_SIZE.y);
	if (layer == 1 && scale > 0) {
		// The map thread stops working while nobody is looking at the screen.
		drawnTime = system::getTime();

		nvgSave(args.vg);
		nvgScissor(args.vg, 0, 0, box.size.x, box.size.y);
		nvgScale(args.vg, scale, scale);
		Vec size = box.size.div(scale);

		buildTable(size);
		Layout layout = layoutOf(size);

		if (state == STATE_MAP && haveMap) {
			fillImage(args.vg);
			if (image >= 0) {
				const Rect& plot = layout.plot;
				NVGpaint paint =
					nvgImagePattern(args.vg, plot.pos.x, plot.pos.y, plot.size.x, plot.size.y, 0.f, image, 1.f);
				nvgBeginPath(args.vg);
				nvgRect(args.vg, plot.pos.x, plot.pos.y, plot.size.x, plot.size.y);
				nvgFillPaint(args.vg, paint);
				nvgFill(args.vg);
			}
		}

		switch (view) {
			case VIEW_CARTESIAN: drawCartesian(args.vg, layout); break;
			case VIEW_HAMMER: drawHammer(args.vg, layout); break;
			default: drawCircles(args.vg, layout); break;
		}
		drawScale(args.vg, size);
		if (state == STATE_NO_INPUT || state == STATE_NOT_AMBISONIC)
			drawMessage(args.vg, layout);

		nvgRestore(args.vg);
	}
	TransparentWidget::drawLayer(args, layer);
}


/** Equirectangular projection: azimuth across, +180 degrees on the left and
 * -180 on the right with the front in the middle, elevation up the side. */
void PowerMapDisplay::drawCartesian(NVGcontext* vg, const Layout& layout) {
	const Rect& plot = layout.plot;
	auto project = [&](float azimuth, float elevation) {
		PlanePoint p = cartesianProject(azimuth, elevation);
		return Vec(layout.center.x + layout.a * p.u, layout.center.y - layout.b * p.v);
	};

	nvgBeginPath(vg);
	for (int azimuth = -150; azimuth <= 150; azimuth += 30) {
		if (azimuth == 0)
			continue;
		float x = project(azimuth, 0).x;
		nvgMoveTo(vg, x, plot.pos.y);
		nvgLineTo(vg, x, plot.pos.y + plot.size.y);
	}
	for (int elevation = -60; elevation <= 60; elevation += 30) {
		if (elevation == 0)
			continue;
		float y = project(0, elevation).y;
		nvgMoveTo(vg, plot.pos.x, y);
		nvgLineTo(vg, plot.pos.x + plot.size.x, y);
	}
	strokePath(vg, SCREEN_GRID, GRID_WIDTH);

	// The equator, the front meridian and the border of the plot.
	nvgBeginPath(vg);
	nvgMoveTo(vg, plot.pos.x, layout.center.y);
	nvgLineTo(vg, plot.pos.x + plot.size.x, layout.center.y);
	nvgMoveTo(vg, layout.center.x, plot.pos.y);
	nvgLineTo(vg, layout.center.x, plot.pos.y + plot.size.y);
	nvgRect(vg, plot.pos.x, plot.pos.y, plot.size.x, plot.size.y);
	strokePath(vg, SCREEN_OUTLINE, OUTLINE_WIDTH);

	if (!showLabels)
		return;

	for (int elevation = -60; elevation <= 60; elevation += 30) {
		if (elevation == 0)
			continue;
		float y = project(0, elevation).y;
		drawSmallLabel(
			vg, Vec(plot.pos.x - LABEL_GAP, y), string::f("%d", elevation), NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE);
	}

	static const char* const NAMES[5] = {"REAR", "LEFT", "FRONT", "RIGHT", "REAR"};
	for (int i = 0; i < 5; i++) {
		int azimuth = 180 - 90 * i;
		float x = project(azimuth, 0).x;
		// The two ends would hang off the plot, so they are tucked inside it.
		int align = i == 0 ? NVG_ALIGN_LEFT : (i == 4 ? NVG_ALIGN_RIGHT : NVG_ALIGN_CENTER);
		if (i == 0)
			x += LABEL_GAP;
		else if (i == 4)
			x -= LABEL_GAP;
		drawLabel(vg, Vec(x, layout.center.y - LABEL_GAP), NAMES[i], align | NVG_ALIGN_BOTTOM, LABEL_SIZE);
		drawSmallLabel(vg, Vec(x, layout.center.y + LABEL_GAP), string::f("%d", azimuth), align | NVG_ALIGN_TOP);
	}

	drawLabel(vg, Vec(layout.center.x, plot.pos.y - LABEL_GAP), "TOP", NVG_ALIGN_CENTER | NVG_ALIGN_BOTTOM, LABEL_SIZE);
	drawLabel(vg,
	          Vec(layout.center.x, plot.pos.y + plot.size.y + LABEL_GAP),
	          "BOTTOM",
	          NVG_ALIGN_CENTER | NVG_ALIGN_TOP,
	          LABEL_SIZE);
}


/** Hammer equal-area projection of the whole sphere, the front in the middle
 * and the left on the left. */
void PowerMapDisplay::drawHammer(NVGcontext* vg, const Layout& layout) {
	auto project = [&](float azimuth, float elevation) {
		PlanePoint p = hammerProject(azimuth, elevation);
		return Vec(layout.center.x + layout.a * p.u, layout.center.y - layout.b * p.v);
	};

	nvgBeginPath(vg);
	for (int azimuth = -150; azimuth <= 150; azimuth += 30) {
		for (int k = 0; k <= 36; k++) {
			Vec p = project(azimuth, -90.f + 5.f * k);
			k == 0 ? nvgMoveTo(vg, p.x, p.y) : nvgLineTo(vg, p.x, p.y);
		}
	}
	for (int elevation = -60; elevation <= 60; elevation += 30) {
		for (int k = 0; k <= 72; k++) {
			Vec p = project(-180.f + 5.f * k, (float) elevation);
			k == 0 ? nvgMoveTo(vg, p.x, p.y) : nvgLineTo(vg, p.x, p.y);
		}
	}
	strokePath(vg, SCREEN_GRID, GRID_WIDTH);

	nvgBeginPath(vg);
	nvgEllipse(vg, layout.center.x, layout.center.y, layout.a, layout.b);
	strokePath(vg, SCREEN_OUTLINE, OUTLINE_WIDTH);

	if (!showLabels)
		return;

	for (int elevation = -60; elevation <= 60; elevation += 30) {
		if (elevation == 0)
			continue;
		Vec p = project(0, (float) elevation);
		drawSmallLabel(vg, Vec(p.x + LABEL_GAP, p.y), string::f("%d", elevation), NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
	}

	static const char* const NAMES[5] = {"REAR", "LEFT", "FRONT", "RIGHT", "REAR"};
	for (int i = 0; i < 5; i++) {
		int azimuth = 180 - 90 * i;
		float x = project(azimuth, 0).x;
		int align = i == 0 ? NVG_ALIGN_LEFT : (i == 4 ? NVG_ALIGN_RIGHT : NVG_ALIGN_CENTER);
		if (i == 0)
			x += LABEL_GAP;
		else if (i == 4)
			x -= LABEL_GAP;
		drawLabel(vg, Vec(x, layout.center.y - LABEL_GAP), NAMES[i], align | NVG_ALIGN_BOTTOM, LABEL_SIZE);
		drawSmallLabel(vg, Vec(x, layout.center.y + LABEL_GAP), string::f("%d", azimuth), align | NVG_ALIGN_TOP);
	}

	drawLabel(vg,
	          Vec(layout.center.x, layout.center.y - layout.b - LABEL_GAP),
	          "TOP",
	          NVG_ALIGN_CENTER | NVG_ALIGN_BOTTOM,
	          LABEL_SIZE);
	drawLabel(vg,
	          Vec(layout.center.x, layout.center.y + layout.b + LABEL_GAP),
	          "BOTTOM",
	          NVG_ALIGN_CENTER | NVG_ALIGN_TOP,
	          LABEL_SIZE);
}


/** The side (XZ), top (XY) and front (YZ) views side by side, each an
 * orthographic projection along its own axis. */
void PowerMapDisplay::drawCircles(NVGcontext* vg, const Layout& layout) {
	/** The two axes of each view, as the screen direction they point in and
	 * their name: the side view looks along -y (x to the right, z up), the top
	 * view down -z (x up, y left) and the front view along +x (y left, z up). */
	static const Vec AXIS_DIRECTION[NUM_CIRCLES][2] = {
		{Vec(1.f, 0.f), Vec(0.f, -1.f)},
		{Vec(0.f, -1.f), Vec(-1.f, 0.f)},
		{Vec(-1.f, 0.f), Vec(0.f, -1.f)},
	};
	static const char* const AXIS_NAME[NUM_CIRCLES][2] = {{"X", "Z"}, {"X", "Y"}, {"Y", "Z"}};

	// The circles carry no name of their own: the axis arrows say which view
	// each one is, and how best to label them is still open.
	for (int c = 0; c < NUM_CIRCLES; c++) {
		Vec center = layout.circleCenter[c];
		float r = layout.circleRadius[c];

		// The one parallel of the view, at 45 degrees out of its plane, as the
		// XY projection of AmbisonicDisplay has.
		nvgBeginPath(vg);
		nvgCircle(vg, center.x, center.y, r * std::cos(45 * DEG2RAD));
		strokePath(vg, SCREEN_GRID, GRID_WIDTH);

		nvgBeginPath(vg);
		nvgCircle(vg, center.x, center.y, r);
		strokePath(vg, SCREEN_OUTLINE, OUTLINE_WIDTH);

		// The axes of the view, which also make the cross over the disc.
		for (int a = 0; a < 2; a++)
			drawAxis(vg, center, r, AXIS_DIRECTION[c][a], showLabels ? AXIS_NAME[c][a] : NULL);
	}
}


void PowerMapDisplay::drawScale(NVGcontext* vg, Vec size) {
	float width = std::min(SCALE_WIDTH, std::max(size.x - 2 * (MARGIN + SCALE_LABEL_ROOM), 1.f));
	float x = (size.x - width) / 2.f;
	float y = size.y - SCALE_BAND + (SCALE_BAND - SCALE_HEIGHT) / 2.f - LABEL_GAP;

	// The colour map is not a linear ramp between two colours, so the bar is a
	// strip of steps rather than a NanoVG gradient.
	const int steps = 64;
	const uint8_t* colors = colorTable(colorMap);
	for (int i = 0; i < steps; i++) {
		const uint8_t* color = colors + 4 * (int) std::lround(255.f * (i + 0.5f) / steps);
		nvgBeginPath(vg);
		nvgRect(vg, x + width * i / steps, y, width / steps + 0.5f, SCALE_HEIGHT);
		nvgFillColor(vg, nvgRGBA(color[0], color[1], color[2], color[3]));
		nvgFill(vg);
	}

	nvgBeginPath(vg);
	nvgRect(vg, x, y, width, SCALE_HEIGHT);
	strokePath(vg, SCREEN_GRID, GRID_WIDTH);

	float middle = y + SCALE_HEIGHT / 2.f;
	drawSmallLabel(vg,
	               Vec(x - SCALE_LABEL_GAP, middle),
	               string::f("-%.0f", rangeDb),
	               NVG_ALIGN_RIGHT | NVG_ALIGN_MIDDLE,
	               SCALE_LABEL_SIZE);
	// What the top of the scale is: the fixed reference, or the peak of the map
	// itself, which is all a subspace map can ever be read against.
	drawSmallLabel(vg,
	               Vec(x + width + SCALE_LABEL_GAP, middle),
	               absoluteScale() ? "0 dB" : "PEAK",
	               NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE,
	               SCALE_LABEL_SIZE);
}


void PowerMapDisplay::drawMessage(NVGcontext* vg, const Layout& layout) {
	const char* text = state == STATE_NOT_AMBISONIC ? "NOT AMBISONIC" : "NO INPUT";
	drawText(vg,
	         LABEL_FONT,
	         LABEL_SIZE,
	         SCREEN_TEXT_DIM,
	         NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
	         layout.plot.getCenter(),
	         text);
}


} // namespace sp4t
