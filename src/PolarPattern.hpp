#pragma once

#include "plugin.hpp"

#include <cmath>


namespace sp4t {


/** Drawing of the polar patterns the module screens show: the virtual
 * microphone pair of XY-MS Out and the beam of Beams Out.
 *
 * A pattern is sampled as a polar curve of signed gains and drawn lobe by
 * lobe, each one in its own polarity. nanovg has no dash support, so a dashed
 * lobe is stroked one dash at a time along the polyline.
 */

/** Samples of a polar curve, i.e., one every two degrees. */
const int NUM_PATTERN_STEPS = 180;

/** How a polar curve is drawn. A fill of no alpha leaves its lobes unfilled;
 * only a closed lobe, i.e. a run that comes back to the point it grew out of,
 * can be filled at all. */
struct PatternStyle {
	/** Lobes of the polarity of the pattern. */
	NVGcolor color;
	NVGcolor fill;
	/** Lobes of inverted polarity, which are drawn fainter. */
	NVGcolor inverted;
	NVGcolor invertedFill;
	/** Whether those are dashed as well: a small plot needs it, a plot with
	 * the room for a dim plain line reads better without. */
	bool dashInverted;
};

/** Strokes one run of a polar curve, in the colours its polarity is given. */
void strokeRun(NVGcontext* vg, const Vec* points, int n, const PatternStyle& style, bool positive);

/** Strokes a whole polar curve, one lobe at a time.
 *
 * `gainAt(i)` is the signed gain at sample `i` of NUM_PATTERN_STEPS and
 * `pointAt(i, gain)` where that sample lands on the screen, `gain` being its
 * magnitude. The curve is cut at its zero crossings, so that each lobe is
 * stroked in one piece and in its own polarity, and grows out of `centre`; a
 * curve that keeps its polarity throughout is one closed loop instead.
 */
template <typename Gain, typename Point>
void strokePolarCurve(NVGcontext* vg, Vec centre, const PatternStyle& style, const Gain& gainAt, const Point& pointAt) {
	// Where the curve first goes through zero, if it does at all. Walking from
	// there keeps every lobe in one piece.
	int start = 0;
	bool split = false;
	for (int i = 0; i < NUM_PATTERN_STEPS && !split; i++) {
		if ((gainAt(i) >= 0.f) != (gainAt((i + 1) % NUM_PATTERN_STEPS) >= 0.f)) {
			start = (i + 1) % NUM_PATTERN_STEPS;
			split = true;
		}
	}
	// A split curve ends on the zero its last lobe runs into; a loop has to
	// come back to the sample it started from.
	int lastStep = split ? NUM_PATTERN_STEPS - 1 : NUM_PATTERN_STEPS;

	// Each lobe is laid out before being stroked, so that its dashes can be
	// walked along it. The two spare points are the centre it grows out of and
	// the one it runs back into.
	Vec run[NUM_PATTERN_STEPS + 3];
	int n = 0;
	bool positive = true;
	for (int k = 0; k <= lastStep; k++) {
		int i = (start + k) % NUM_PATTERN_STEPS;
		float gain = gainAt(i);
		if (n == 0) {
			positive = gain >= 0.f;
			if (split)
				run[n++] = centre;
		}
		run[n++] = pointAt(i, std::fabs(gain));

		if (k == lastStep || (gainAt((i + 1) % NUM_PATTERN_STEPS) >= 0.f) != positive) {
			run[n++] = split ? centre : run[0];
			strokeRun(vg, run, n, style, positive);
			n = 0;
		}
	}
}


} // namespace sp4t
