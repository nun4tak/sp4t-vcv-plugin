#include "PolarPattern.hpp"


namespace sp4t {


namespace {

const float DASH_LENGTH = 5.f;
const float DASH_GAP = 3.5f;

} // namespace


void strokeRun(NVGcontext* vg, const Vec* points, int n, const PatternStyle& style, bool positive) {
	if (n < 2)
		return;
	NVGcolor fill = positive ? style.fill : style.invertedFill;
	nvgStrokeColor(vg, positive ? style.color : style.inverted);
	nvgBeginPath(vg);
	nvgMoveTo(vg, points[0].x, points[0].y);

	if (positive || !style.dashInverted) {
		for (int i = 1; i < n; i++)
			nvgLineTo(vg, points[i].x, points[i].y);
		if (fill.a > 0.f) {
			nvgFillColor(vg, fill);
			nvgFill(vg);
		}
		nvgStroke(vg);
		return;
	}

	// `left` is how much of the current dash, or of the gap after it, is still
	// to run; the pen turns over wherever that falls inside a segment.
	bool penDown = true;
	float left = DASH_LENGTH;
	for (int i = 1; i < n; i++) {
		Vec from = points[i - 1];
		Vec to = points[i];
		float remaining = to.minus(from).norm();
		if (remaining <= 0.f)
			continue;
		while (remaining > left) {
			Vec p = from.plus(to.minus(from).mult(left / remaining));
			if (penDown) {
				nvgLineTo(vg, p.x, p.y);
				nvgStroke(vg);
			}
			else {
				nvgBeginPath(vg);
				nvgMoveTo(vg, p.x, p.y);
			}
			penDown = !penDown;
			remaining -= left;
			from = p;
			left = penDown ? DASH_LENGTH : DASH_GAP;
		}
		left -= remaining;
		if (penDown)
			nvgLineTo(vg, to.x, to.y);
	}
	if (penDown)
		nvgStroke(vg);
}


} // namespace sp4t
