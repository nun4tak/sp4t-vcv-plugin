#pragma once

#include "plugin.hpp"
#include "AmbiBeamformer.hpp"


namespace sp4t {


/** The beam of Beams Out, drawn small in the bottom-left corner of its 3D
 * view, as an inset card.
 *
 * All the beams of that module share one pattern and one order, so one
 * instance of the beam is shown instead of a lobe per beam, which would make
 * the screen unreadable. It is the horizontal cross-section of the beam as
 * seen from above, pointing up (front) whatever the view mode or the camera of
 * the view it is drawn over, on a dB scale: 0 dB at the outer edge down to a
 * -30 dB floor at the pivot, a linear scale making the orders of the three
 * patterns look alike. What sets them apart is the side and rear lobes, which
 * are tiny in linear.
 *
 * There is no graticule, axis or text: the ORDER and PATTERN displays of the
 * panel name the setting, and what is drawn is the beam the two of them ask
 * for -- with AUTO, the beam of the order of the input. An ORDER above the
 * order of the input gets a quieter and slightly wider beam than the one
 * drawn, which is documented rather than shown: a lobe that changed shape
 * with the cable, while ORDER and PATTERN stayed put, read as a fault.
 *
 * The card is drawn over the view, on a ground of its own, rather than into
 * it: a bare outline tangles with the graticules of every view mode, and in
 * the XY/Z one it lands on the circle of the directions, which is about its
 * own size. It covers a good part of the view, so it is only shown when it
 * has something to say: for a couple of seconds whenever the beam it draws
 * changes, and never of its own accord, a module that has just been loaded
 * included.
 *
 * The widget is independent of any module, its owner setting the three values
 * below, e.g., from ModuleWidget::step() (UI thread).
 */
struct BeamPatternInset : TransparentWidget {
	/** AmbiBeamformer::Pattern */
	int pattern = AmbiBeamformer::CARDIOID;
	/** Order of the beams, 0 to follow the input. */
	int order = 0;
	/** Order of the input signal the beams are applied to, i.e., of the last
	 * signal that came in while there is no cable. */
	int inputOrder = 1;

	void step() override;
	void drawLayer(const DrawArgs& args, int layer) override;

private:
	void drawCard(NVGcontext* vg, Vec size);

	/** 0 hidden, 1 fully shown; moves between the two over FADE_TIME. */
	float visibility = 0.f;
	double lastTime = 0.0;
	/** Shown until this time. */
	double shownUntil = 0.0;
	/** The beam the card last drew, to notice that it changed. */
	int shownOrder = -1;
	int shownPattern = -1;
};


} // namespace sp4t
