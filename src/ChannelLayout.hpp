#pragma once

#include "plugin.hpp"
#include "AmbisonicDisplay.hpp"

#include <string>


namespace sp4t {


/** The table of directions that Channels Out, Channels In and Beams Out share.
 *
 * Sixteen channels, each one unused, directional (an azimuth and an elevation
 * it decodes to or encodes from) or, where the owning module has them, an LFE,
 * which has no direction of its own. They live in three blocks of sixteen
 * parameters on the owning module, so they are saved with the patch and the
 * presets, reset by "Initialize" and undoable; the pieces of UI state (the
 * page on show, the preset the layout came from and what the 3D view shows of
 * it) are saved by the module's own JSON.
 *
 * The widgets below edit a layout rather than a module, which is what lets the
 * modules share one table, one list of presets and one screen note. What each
 * of them makes of the table is its Style (see CHANNEL_STYLE and BEAM_STYLE).
 */
struct ChannelLayout {
	enum {
		NUM_CHANNELS = 16,
		ROWS_PER_PAGE = 4,
		NUM_PAGES = NUM_CHANNELS / ROWS_PER_PAGE,
	};

	/** What a channel carries. The two LFE states differ only in what
	 * toggling LFE off goes back to, which is what the angles of the channel
	 * mean while it is an LFE: a direction it had before, or nothing. */
	enum State {
		UNUSED,
		DIRECTIONAL,
		LFE,
		LFE_WITH_ANGLES,
		NUM_STATES
	};

	static bool isLfe(int state) { return state == LFE || state == LFE_WITH_ANGLES; }

	struct PresetChannel {
		float azimuth;
		float elevation;
		bool lfe;
	};

	struct Preset {
		const char* name;
		int numChannels;
		PresetChannel channels[NUM_CHANNELS];
	};

	/** One column of the table, relative to its left edge, in mm. */
	struct Column {
		float centre;
		float width;
	};

	/** What a module makes of the table: its own presets, whether a row can be
	 * an LFE channel, what one row is called and the geometry of the table. */
	struct Style {
		const Preset* presets;
		int numPresets;
		/** The layout a new module starts with, and what "Initialize" goes
		 * back to. */
		int defaultPreset;
		/** Whether a row can be an LFE channel, i.e. whether the state
		 * parameter has its two LFE values and the table its LFE column. */
		bool lfe;
		/** What one row is called, in parameter names, tooltips and menus. */
		const char* item;
		/** What the 3D view says while no row holds a direction. */
		const char* emptyNote;
		/** Colour the directions are drawn in on the 3D view. */
		NVGcolor color;
		/** Size of the table, in mm. Where it sits is up to the panel. */
		float width;
		float height;
		Column numberColumn;
		Column azimuthColumn;
		Column elevationColumn;
		/** Unused unless `lfe`. */
		Column lfeColumn;
	};

	/** The channel table of Channels Out and Channels In. */
	static const Style CHANNEL_STYLE;
	/** The beam table of Beams Out: no LFE, and the presets are the
	 * geometries of Ambisonic microphone arrays. */
	static const Style BEAM_STYLE;

	/** The module the channels live in, and the first parameter of each of
	 * the three blocks of sixteen. */
	Module* module = nullptr;
	int azParam = 0;
	int elevParam = 0;
	int stateParam = 0;
	/** What the owning module makes of the table; set by config(), and by the
	 * module widget for the layout it stands in with in the browser. */
	const Style* style = &CHANNEL_STYLE;

	/** Page of the table on show. */
	int page = 0;
	/** Whether the 3D view and its note are about the page on show alone
	 * rather than the whole table. Off by default. */
	bool screenPageOnly = false;
	/** The preset the layout was last loaded from. Several presets can hold
	 * the same layout (the tetrahedron is the degree-2 t-design), so the one
	 * that was picked is remembered rather than looked up, and the display
	 * keeps its name until the channels no longer match it. */
	int lastPreset = 0;

	/** Declares the three blocks of parameters, the default layout being the
	 * one of `style.defaultPreset`. */
	void config(Module* module, int azParam, int elevParam, int stateParam, const Style& style = CHANNEL_STYLE);

	/** State of a channel; without a module (the browser) the default layout. */
	int state(int channel);
	/** Angle of a channel; without a module, the default layout's. */
	float angle(int channel, bool elevation);
	/** Highest used channel plus one, i.e. how many channels are in play. */
	int usedChannels();
	/** Whether the 3D view is showing a channel at all, which `screenPageOnly`
	 * narrows to the page on show. */
	bool onScreen(int channel) const { return !screenPageOnly || channel / ROWS_PER_PAGE == page; }

	/** Index of the preset the channels match, or -1 for a custom layout. */
	int matchingPreset();
	/** Loads a preset, as one undoable step. */
	void apply(int preset);
	/** Loads the next (or previous) preset, starting at either end from a
	 * custom layout. */
	void stepPreset(int delta);
	/** Gives a channel up, as one undoable step. */
	void clear(int channel);
	/** Back to the page, preset and screen setting a new module starts on. */
	void reset();

	void toJson(json_t* rootJ);
	void fromJson(json_t* rootJ);
};


/** Ayu purple, telling the channel directions of Channels Out and Channels In
 * apart from the orange sources of the encoders. */
extern const NVGcolor CHANNEL_COLOR;
/** Ayu orange, for the LFE channels. */
extern const NVGcolor CHANNEL_LFE_COLOR;
/** Ayu green, for the beams of Beams Out and the third input of Mix3. */
extern const NVGcolor BEAM_COLOR;


/** Sets a parameter of a module as one undoable step, which is how the table
 * and the screen displays edit the parameters they stand for. */
void setParamUndoable(Module* module, int paramId, float value, const std::string& name);


struct ChannelTableRow;

/** The channel table: four rows on the page the layout is showing. */
struct ChannelTable : widget::Widget {
	ChannelLayout* layout = nullptr;
	ChannelTableRow* rows[ChannelLayout::ROWS_PER_PAGE] = {};

	explicit ChannelTable(ChannelLayout* layout);

	/** Binds the rows to the channels of the page on show. */
	void updateRows();
	void setPage(int page);

	/** Moves the editing focus to the next (or previous) editable angle,
	 * skipping the LFE rows and turning the page when it runs off one. */
	void focusNeighbour(int channel, bool elevation, bool backwards);

	void step() override;
};


/** Name of the layout on show, which opens the preset menu when clicked. */
struct ChannelLayoutChoice : LedDisplayChoice {
	ChannelLayout* layout = nullptr;

	ChannelLayoutChoice();
	void step() override;
	void onAction(const ActionEvent& e) override;
	void drawLayer(const DrawArgs& args, int layer) override;
};


/** The LFE note and the empty-layout message, over the 3D view. */
struct ChannelScreenNote : TransparentWidget {
	ChannelLayout* layout = nullptr;

	void drawLayer(const DrawArgs& args, int layer) override;
};


/** Shows the directional channels on a 3D view, each labelled with its number;
 * only those of the page on show where the layout asks for it. */
void fillChannelDisplay(ChannelLayout* layout, AmbisonicDisplay* display);

/** The preset submenu the modules put in their right-click menu. */
void appendLayoutMenu(Menu* menu, ChannelLayout* layout);


} // namespace sp4t
