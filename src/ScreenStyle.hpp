#pragma once

#include "plugin.hpp"

#include <string>


namespace sp4t {


// Screen colors (Ayu dark), shared by the module screens.
const NVGcolor SCREEN_GRID = nvgRGBA(0x6c, 0x73, 0x80, 0x58);
const NVGcolor SCREEN_GRID_HIDDEN = nvgRGBA(0x6c, 0x73, 0x80, 0x28);
const NVGcolor SCREEN_OUTLINE = nvgRGBA(0x6c, 0x73, 0x80, 0xb0);
const NVGcolor SCREEN_TEXT = nvgRGB(0xd9, 0xd7, 0xce);
const NVGcolor SCREEN_TEXT_DIM = nvgRGB(0x8a, 0x91, 0x99);

const char* const LABEL_FONT = "res/fonts/ShareTechMono-Regular.ttf";
const char* const SOURCE_FONT = "res/fonts/Nunito-Bold.ttf";


inline void drawText(NVGcontext* vg, const char* fontPath, float fontSize, NVGcolor color, int align, Vec p,
                     const char* text) {
	std::shared_ptr<window::Font> font = APP->window->loadFont(asset::system(fontPath));
	if (!font)
		return;
	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, fontSize);
	nvgFillColor(vg, color);
	nvgTextAlign(vg, align);
	nvgText(vg, p.x, p.y, text, NULL);
}


/** Label above a plot (e.g., FRONT, REAR) or naming an axis. */
inline void drawLabel(NVGcontext* vg, Vec p, const char* text, int align, float fontSize = 10.f) {
	drawText(vg, LABEL_FONT, fontSize, SCREEN_TEXT, align, p, text);
}


/** A message in the middle of a screen -- "NOT AMBISONIC", "NO BEAM" -- on a
 * dark plate of its own, so it is read as a message rather than as part of
 * whatever the screen is drawing. The plate is the ground and rim of the beam
 * pattern card, which covers a view the same way. */
inline void drawScreenMessage(NVGcontext* vg, Vec center, const char* text, float fontSize = 10.f) {
	std::shared_ptr<window::Font> font = APP->window->loadFont(asset::system(LABEL_FONT));
	if (!font)
		return;
	const float padX = 6.f, padY = 4.f, radius = 2.f;

	nvgFontFaceId(vg, font->handle);
	nvgFontSize(vg, fontSize);
	nvgTextAlign(vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
	float bounds[4] = {};
	nvgTextBounds(vg, center.x, center.y, text, NULL, bounds);

	nvgBeginPath(vg);
	nvgRoundedRect(vg,
	               bounds[0] - padX,
	               bounds[1] - padY,
	               bounds[2] - bounds[0] + 2.f * padX,
	               bounds[3] - bounds[1] + 2.f * padY,
	               radius);
	nvgFillColor(vg, nvgRGB(0x0d, 0x10, 0x17));
	nvgFill(vg);
	nvgStrokeColor(vg, SCREEN_OUTLINE);
	nvgStrokeWidth(vg, 0.8f);
	nvgStroke(vg);

	nvgFillColor(vg, SCREEN_TEXT_DIM);
	nvgText(vg, center.x, center.y, text, NULL);
}


/** Small, dim label for graticules. */
inline void drawGridLabel(NVGcontext* vg, Vec p, const std::string& text, int align) {
	drawText(vg, LABEL_FONT, 7.f, SCREEN_TEXT_DIM, align, p, text.c_str());
}


} // namespace sp4t
