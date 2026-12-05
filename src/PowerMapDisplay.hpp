#pragma once

#include "plugin.hpp"
#include "AmbiPowerMap.hpp"
#include "SphericalCoordinates.hpp"

#include <cstdint>
#include <string>
#include <vector>


namespace sp4t {


/** Screen showing a map of the sound field over the sphere: how much sound
 * arrives from each direction, as a colour map, with the dB colour scale it is
 * read on.
 *
 * The widget is independent of any module: its owner sets the view, the colour
 * map and the dynamic range, and hands it a new map whenever one comes in, e.g.
 * from ModuleWidget::step() (UI thread).
 *
 * The map itself is drawn as an image, which is refilled only when something it
 * depends on changes: a lookup table from image pixels to grid cells is built
 * once per view and size, so filling it is a few multiply-adds and a colour
 * lookup per pixel. The graticules, the labels and the colour scale are drawn
 * as vectors over it.
 *
 * The screen can have any size. Its content is designed for a screen of
 * REFERENCE_SIZE and is scaled uniformly (fonts, strokes, margins) by the
 * smallest ratio between the actual and the reference width or height, as
 * AmbisonicDisplay does.
 */
struct PowerMapDisplay : TransparentWidget {
	/** The projections the map can be shown in. */
	enum View {
		VIEW_CARTESIAN,
		VIEW_HAMMER,
		VIEW_CIRCLES,
		NUM_VIEWS
	};

	/** What 0 dB, the top of the colour scale, stands for. */
	enum ScaleMode {
		/** A fixed 5 V RMS, so that a quiet field shows as a quiet field. Only
		 * the beamformer maps carry a level; a subspace map is read against its
		 * own peak whatever this says. */
		SCALE_ABSOLUTE,
		/** The peak of the map itself. */
		SCALE_RELATIVE,
		NUM_SCALE_MODES
	};

	enum ColorMap {
		COLOR_INFERNO,
		COLOR_AYU,
		NUM_COLOR_MAPS
	};

	/** What the screen has to show. */
	enum State {
		/** The graticule and the labels alone, as a module sits in the browser. */
		STATE_EMPTY,
		STATE_MAP,
		/** Nothing coming in: drawn as the empty graticule, with no message. */
		STATE_NO_INPUT,
		STATE_NOT_AMBISONIC
	};

	/** 87.984 x 64.5 mm, in px. */
	static const Vec REFERENCE_SIZE;

	/** Menu labels, in View / ScaleMode / ColorMap order. */
	static std::vector<std::string> getViewLabels();
	static std::vector<std::string> getScaleModeLabels();
	static std::vector<std::string> getColorMapLabels();
	/** What the VIEW display shows, in View order. */
	static std::vector<std::string> getViewTexts();

	int view = VIEW_HAMMER;
	int scaleMode = SCALE_ABSOLUTE;
	int colorMap = COLOR_INFERNO;
	/** Direction labels and graticule numbers; the graticule itself stays. */
	bool showLabels = true;
	/** Dynamic range of the colour scale, in dB below the peak of the map. */
	float rangeDb = 35.f;
	int state = STATE_EMPTY;

	/** When the screen was last drawn, which the owner passes on to its map
	 * thread: there is no point computing a map nobody is looking at. */
	double drawnTime = 0.0;

	~PowerMapDisplay() override;

	/** Replaces the map on screen: AmbiPowerMap::GRID_SIZE linear powers
	 * normalized to a peak of 1, with the value that peak stands for and
	 * whether it is a power in volts squared. */
	void setMap(const float* values, float peak, bool absolute, bool blank);

	void drawLayer(const DrawArgs& args, int layer) override;
	void onContextDestroy(const ContextDestroyEvent& e) override;

private:
	enum {
		NUM_CIRCLES = 3,
		/** Grid cells one image pixel reads: two where a view folds two
		 * hemispheres onto one disc. */
		MAX_SAMPLES = 2,
	};

	/** Geometry of a view, in reference units. */
	struct Layout {
		/** Cartesian and Hammer: the plot, centred on `center` and spanning
		 * `a` horizontally and `b` vertically, each a half-extent. */
		Vec center;
		float a = 0.f, b = 0.f;
		/** Circles: side, top and front, left to right. */
		Vec circleCenter[NUM_CIRCLES];
		float circleRadius[NUM_CIRCLES] = {};
		/** What the map image covers. */
		Rect plot;
	};

	/** One grid cell of the analysis grid and the bilinear weights of a pixel
	 * within it, i.e. a sample of the map. */
	struct Sample {
		/** Cell at the top left, or -1 where the view shows nothing. */
		int32_t base;
		float fx, fy;
	};

	/** Grid cell and weights of a direction. */
	static Sample sampleOf(Direction direction);
	/** The direction a point of one of the three discs of the circles view
	 * stands for. */
	static Direction circleDirection(int circle, float u, float v, float w);

	Layout layoutOf(Vec size) const;

	/** Builds the pixel-to-grid table of the current view and size, and the
	 * image that goes with it. */
	void buildTable(Vec size);
	/** Fills the image from the map through the colour map. */
	void fillImage(NVGcontext* vg);
	/** Position on the colour scale of a linear power, 0 at the floor and 1 at
	 * the peak of the map. */
	float scalePosition(float value) const;

	void drawCartesian(NVGcontext* vg, const Layout& layout);
	void drawHammer(NVGcontext* vg, const Layout& layout);
	void drawCircles(NVGcontext* vg, const Layout& layout);
	void drawScale(NVGcontext* vg, Vec size);
	void drawMessage(NVGcontext* vg, const Layout& layout);

	/** Whether the colour scale is reading the map against the fixed reference,
	 * i.e. whether its top is 0 dB rather than the peak of the map. */
	bool absoluteScale() const;

	/** The map on screen, which a freeze leaves as it is. */
	std::vector<float> map;
	bool haveMap = false;
	bool mapBlank = true;
	/** The power the normalized values are a fraction of, and whether that is
	 * a power in volts squared. */
	float mapPeak = 0.f;
	bool mapAbsolute = false;

	std::vector<Sample> table;
	int samplesPerPixel = 1;
	int imageWidth = 0;
	int imageHeight = 0;
	/** The view and the size the table was built for. */
	int tableView = -1;
	Vec tableSize;

	std::vector<uint8_t> pixels;
	int image = -1;
	bool imageDirty = true;
	/** Set when the image no longer has the size of the table and has to be
	 * created again, which needs the NanoVG context. */
	bool imageRecreate = false;
	/** The colour map, the range and the scale the image was filled with. */
	int imageColorMap = -1;
	int imageScaleMode = -1;
	float imageRange = 0.f;
};


} // namespace sp4t
