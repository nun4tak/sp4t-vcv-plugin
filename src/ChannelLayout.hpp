#pragma once

#include "plugin.hpp"
#include "AmbisonicDisplay.hpp"

#include <string>


namespace sp4t {


/** The table of channel directions that Channels Out and Channels In share.
 *
 * Sixteen channels, each one unused, directional (an azimuth and an elevation
 * it decodes to or encodes from) or an LFE, which has no direction of its
 * own. They live in three blocks of sixteen parameters on the owning module,
 * so they are saved with the patch and the presets, reset by "Initialize" and
 * undoable; the two pieces of UI state, the page on show and the preset the
 * layout came from, are saved by the module's own JSON.
 *
 * The widgets below edit a layout rather than a module, which is what lets
 * the two modules share one table, one list of presets and one screen note.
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

	static const Preset PRESETS[];
	static const int NUM_PRESETS;
	/** The layout a new module starts with, and what "Initialize" returns to. */
	static const int DEFAULT_PRESET;

	/** The module the channels live in, and the first parameter of each of
	 * the three blocks of sixteen. */
	Module* module = nullptr;
	int azParam = 0;
	int elevParam = 0;
	int stateParam = 0;

	/** Page of the table on show. */
	int page = 0;
	/** The preset the layout was last loaded from. Several presets can hold
	 * the same layout (the tetrahedron is the degree-2 t-design), so the one
	 * that was picked is remembered rather than looked up, and the display
	 * keeps its name until the channels no longer match it. */
	int lastPreset = 0;

	/** Declares the three blocks of parameters, the default layout being the
	 * one of DEFAULT_PRESET. */
	void config(Module* module, int azParam, int elevParam, int stateParam);

	/** State of a channel; without a module (the browser) the default layout. */
	int state(int channel);
	/** Angle of a channel; without a module, the default layout's. */
	float angle(int channel, bool elevation);
	/** Highest used channel plus one, i.e. how many channels are in play. */
	int usedChannels();

	/** Index of the preset the channels match, or -1 for a custom layout. */
	int matchingPreset();
	/** Loads a preset, as one undoable step. */
	void apply(int preset);
	/** Gives a channel up, as one undoable step. */
	void clear(int channel);
	/** Back to the page and preset a new module starts on. */
	void reset();

	void toJson(json_t* rootJ);
	void fromJson(json_t* rootJ);
};


/** Ayu purple, telling the channel directions of these two modules apart from
 * the orange sources of the encoders. */
extern const NVGcolor CHANNEL_COLOR;
/** Ayu orange, for the LFE channels. */
extern const NVGcolor CHANNEL_LFE_COLOR;

/** Size of the channel table, in mm. Where it sits is up to the panel. */
extern const float CHANNEL_TABLE_W;
extern const float CHANNEL_TABLE_H;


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


/** Shows the directional channels on a 3D view, each labelled with its number. */
void fillChannelDisplay(ChannelLayout* layout, AmbisonicDisplay* display);

/** The preset submenu both modules put in their right-click menu. */
void appendLayoutMenu(Menu* menu, ChannelLayout* layout);


} // namespace sp4t
