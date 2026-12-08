#include "plugin.hpp"
#include "components.hpp"
#include "ParamChoice.hpp"
#include "SpinHost.hpp"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>


namespace {

/** Revolutions per second the FREQ knob spans while the spin runs free, per
 * range. They overlap widely, so that neither range is a cliff away from the
 * other. */
const float FREE_RATE_MIN[] = {1.f / 240.f, 0.1f};
const float FREE_RATE_MAX[] = {25.f, 400.f};
const std::vector<std::string> FREQ_RANGE_NAMES = {
	"Slow (4 min to 40 ms per revolution)",
	"Fast (10 s to 2.5 ms per revolution)",
};
const int FREQ_RANGE_DEFAULT = 1;

/** A ratio of the clock FREQ snaps to in SYNC: `ratio` revolutions per clock,
 * `clocks` of them bringing the spin back to where the pattern started, which
 * is where the phase is realigned on the clock. */
struct SyncRatio {
	float ratio;
	int clocks;
	const char* name;
};
const SyncRatio SYNC_RATIOS[] = {
	{1 / 8.f, 8, "/8"},
	{1 / 6.f, 6, "/6"},
	{1 / 4.f, 4, "/4"},
	{1 / 3.f, 3, "/3"},
	{1 / 2.f, 2, "/2"},
	{2 / 3.f, 3, "x2/3"},
	{1.f, 1, "x1"},
	{3 / 2.f, 2, "x3/2"},
	{2.f, 1, "x2"},
	{3.f, 1, "x3"},
	{4.f, 1, "x4"},
	{6.f, 1, "x6"},
	{8.f, 1, "x8"},
};
const int NUM_SYNC_RATIOS = (int) (sizeof(SYNC_RATIOS) / sizeof(*SYNC_RATIOS));

/** Divisions of a revolution DIV offers, i.e. the steps STEP snaps to.
 * Nine of them, so that the default sits at twelve o'clock. */
const std::vector<std::string> DIV_NAMES = {"2", "3", "4", "6", "8", "12", "16", "24", "32"};
const float DIV_VALUES[] = {2.f, 3.f, 4.f, 6.f, 8.f, 12.f, 16.f, 24.f, 32.f};
const int DIV_DEFAULT = 4;

/** What a map slot may do with the frequency of the spin on its own, for an
 * angle that is to turn faster or slower than the others. */
struct SlotFreq {
	int multiply;
	int divide;
};
const SlotFreq SLOT_FREQS[] = {{1, 8}, {1, 4}, {1, 3}, {1, 2}, {1, 1}, {2, 1}, {3, 1}, {4, 1}, {8, 1}};
const std::vector<std::string> SLOT_FREQ_NAMES = {"/8", "/4", "/3", "/2", "x1", "x2", "x3", "x4", "x8"};
const int SLOT_FREQ_DEFAULT = 4;

/** Master revolutions counted before the count comes round: a multiple of
 * every division a slot can be set to, so that a divided slot always knows
 * which of its own revolutions it is in. */
const int REVOLUTION_CYCLE = 24;

/** How far a synced spin lets its rate stray from the clock's own while it
 * catches up, as a share of that rate: the spin runs a few percent fast or
 * slow until it is in step rather than jumping, the way a hand nudges a
 * turntable. A phase error is never more than half a revolution, so these
 * bounds are also the patterns a resync can take at worst -- one and four --
 * while a small error still takes a single pattern either way. 0 jumps. */
const float RESYNC_DEVIATION[] = {0.f, 0.5f, 0.125f};
const std::vector<std::string> RESYNC_NAMES = {"Instant", "Slewed (fast)", "Slewed (slow)"};
const int RESYNC_DEFAULT = 1;

/** Pulses an external clock sends per beat, which is what the SYNC ratios are
 * of: a clock that ticks once a beat needs 1, one that sends 24 PPQN needs 24.
 * The internal clock is a tick a beat and takes no setting. */
const int CLOCK_PULSES[] = {1, 2, 4, 8, 12, 24};
const std::vector<std::string> CLOCK_PULSE_NAMES = {"1 (a tick a beat)", "2", "4", "8", "12", "24"};
const int CLOCK_PULSES_DEFAULT = 0;

/** How ACC spreads the speed over a revolution. */
enum AccCurve {
	ACC_SINE,
	ACC_LINEAR,
	ACC_POWER,
	ACC_CURVES_LEN,
};
const std::vector<std::string> ACC_CURVE_NAMES = {"Sine", "Linear", "Power"};

/** What the internal clock may be set to, in beats per minute. */
const float BPM_MIN = 20.f;
const float BPM_MAX = 300.f;
const float BPM_DEFAULT = 120.f;

/** The longest period an external clock is measured over, in samples: about
 * three and a half minutes at 48 kHz, and short of 2^24, where a float stops
 * counting whole samples. */
const float MAX_CLOCK_FRAMES = 1e7f;

/** The travel of the FREQ knob at its stopped end that stays stopped, so that
 * stopping is easy to reach, by hand as well as by CV. */
const float FREQ_DEAD_ZONE = 0.03f;

const float TWO_PI = 2.f * float(M_PI);

/** Half-period of the blinking of a map slot LED waiting for a knob, in
 * seconds. */
const float LEARN_BLINK_TIME = 0.25f;

/** The green of a mapped slot, which Rack also draws on the knob the slot
 * points at. */
const NVGcolor MAPPED_COLOR = nvgRGB(0xaa, 0xd9, 0x4c);

/** Text size of the one-row screen, which is 6.1 mm tall. */
const float SCREEN_TEXT_SIZE = 12.f;

/** How far along its travel the FREQ knob sits past the dead zone, in [0, 1],
 * and the direction it asks for (0 while stopped). */
float freqTravel(float position, int* sign) {
	float magnitude = std::fabs(position);
	*sign = magnitude <= FREQ_DEAD_ZONE ? 0 : (position < 0.f ? -1 : 1);
	return math::clamp((magnitude - FREQ_DEAD_ZONE) / (1.f - FREQ_DEAD_ZONE), 0.f, 1.f);
}

/** Revolutions per second while the spin runs free: exponential over the
 * selected range. */
float freeRate(float travel, int range) {
	return FREE_RATE_MIN[range] * std::pow(FREE_RATE_MAX[range] / FREE_RATE_MIN[range], travel);
}

/** The value FREQ picks from a list of `count` of them. */
int listIndex(float travel, int count) {
	return math::clamp((int) std::round(travel * (count - 1)), 0, count - 1);
}

/** A free-running rate as the screen shows it: "2.5 Hz", "250 mHz". */
std::string rateText(float rate) {
	if (rate >= 0.9995f)
		return string::f("%.3g Hz", rate);
	float mhz = rate * 1000.f;
	return mhz < 10.f ? string::f("%.1f mHz", mhz) : string::f("%.0f mHz", mhz);
}

/** A clock ratio as the FREQ menu may be given one: "x2", "*2", "/4", "x2/3",
 * "3/2" or a bare number. 0 for a plain zero, which stops the spin, and -1
 * where it reads as no ratio at all. */
float parseRatio(const std::string& text) {
	std::string t = text;
	if (!t.empty() && (t[0] == 'x' || t[0] == '*'))
		t = t.substr(1);
	float a = 0.f, b = 0.f;
	if (std::sscanf(t.c_str(), "%f/%f", &a, &b) == 2)
		return a >= 0.f && b > 0.f ? a / b : -1.f;
	if (!t.empty() && t[0] == '/' && std::sscanf(t.c_str() + 1, "%f", &b) == 1)
		return b > 0.f ? 1.f / b : -1.f;
	return std::sscanf(t.c_str(), "%f", &a) == 1 && a >= 0.f ? a : -1.f;
}

/** A rate in revolutions per second as the FREQ menu may be given one:
 * "2.5", "2.5 hz", "250 mhz", "1.2 khz", or the time one revolution takes,
 * "10 s", "10 s per revolution", "4 min" -- which is how the tooltip spells
 * anything slower than a hertz. 0 for a plain zero, which stops the spin, and
 * -1 where it reads as no rate at all. */
float parseRate(const std::string& text) {
	float value = 0.f;
	if (std::sscanf(text.c_str(), "%f", &value) != 1 || value < 0.f)
		return -1.f;
	if (value == 0.f)
		return 0.f;
	if (text.find("hz") != std::string::npos) {
		if (text.find("mhz") != std::string::npos)
			return value * 1e-3f;
		if (text.find("khz") != std::string::npos)
			return value * 1e3f;
		return value;
	}
	if (text.find("min") != std::string::npos)
		return 1.f / (value * 60.f);
	if (text.find('s') != std::string::npos)
		return 1.f / value;
	return value;
}


/** The one row of the screen under the FREQ knob: what FREQ asks for, a
 * frequency while the spin runs free and a ratio of the clock while it
 * follows one. The module widget sets the text from the UI thread. */
struct FreqDisplay : TransparentWidget {
	std::string text = "STOP";

	void drawLayer(const DrawArgs& args, int layer) override {
		if (layer != 1)
			return;
		sp4t::drawText(args.vg,
		               sp4t::LABEL_FONT,
		               SCREEN_TEXT_SIZE,
		               sp4t::SCREEN_TEXT,
		               NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE,
		               box.size.div(2),
		               text.c_str());
	}
};


/** The module as the Spin menu names it, i.e. without the prefix every module
 * of this plugin shares. */
std::string moduleLabel(Module* module) {
	std::string name = module->model->name;
	return string::startsWith(name, "SP4T ") ? name.substr(5) : name;
}


/** The FREQ knob, which reads as a rate while the spin runs free and as a
 * ratio of the clock while it is synced -- what the screen shows, spelled
 * out. */
struct FreqQuantity : ParamQuantity {
	int syncParamId = -1;
	const int* freqRange = nullptr;

	std::string getDisplayValueString() override {
		if (!module || !freqRange)
			return ParamQuantity::getDisplayValueString();

		int sign = 0;
		float travel = freqTravel(getValue(), &sign);
		if (sign == 0)
			return "stopped";
		std::string way = sign < 0 ? ", reverse" : "";

		if (module->params[syncParamId].getValue() > 0.5f) {
			const SyncRatio& sync = SYNC_RATIOS[listIndex(travel, NUM_SYNC_RATIOS)];
			return std::string(sync.name) + " of the clock" + way;
		}
		float rate = freeRate(travel, *freqRange);
		return (rate >= 1.f ? string::f("%.3g Hz", rate) : string::f("%.3g s per revolution", 1.f / rate)) + way;
	}

	/** Takes back what the tooltip and the screen show, so that a rate or a
	 * ratio can be typed rather than dialled: "2.5 Hz", "250 mHz" or a bare
	 * number of hertz while the spin runs free, "x2", "/4", "x2/3" or "3/2"
	 * while SYNC is on (the nearest of the ratios SPEED snaps to), either with
	 * a leading "-" or a trailing "reverse", and "stop". The knob is what is
	 * being set, so what is typed is what it asks for on its own, before any
	 * CV. */
	void setDisplayValueString(std::string s) override {
		if (!module || !freqRange) {
			ParamQuantity::setDisplayValueString(s);
			return;
		}

		std::string text = string::lowercase(string::trim(s));
		float sign = 1.f;
		size_t reverse = text.find("reverse");
		if (reverse != std::string::npos)
			text = string::trim(text.substr(0, reverse));
		if (!text.empty() && text[text.size() - 1] == ',')
			text = string::trim(text.substr(0, text.size() - 1));
		if (!text.empty() && text[0] == '-') {
			sign = -1.f;
			text = string::trim(text.substr(1));
		}
		if (reverse != std::string::npos)
			sign = -sign;

		if (text.empty() || text.find("stop") != std::string::npos) {
			setValue(0.f);
			return;
		}

		bool sync = module->params[syncParamId].getValue() > 0.5f;
		float asked = sync ? parseRatio(text) : parseRate(text);
		if (asked < 0.f)
			return;
		if (asked == 0.f) {
			// A plain zero is the other way of asking for a stop.
			setValue(0.f);
			return;
		}

		float travel;
		if (sync) {
			int best = 0;
			for (int i = 1; i < NUM_SYNC_RATIOS; i++) {
				if (std::fabs(std::log(SYNC_RATIOS[i].ratio / asked))
				    < std::fabs(std::log(SYNC_RATIOS[best].ratio / asked)))
					best = i;
			}
			travel = (float) best / (NUM_SYNC_RATIOS - 1);
		}
		else {
			float low = FREE_RATE_MIN[*freqRange], high = FREE_RATE_MAX[*freqRange];
			travel = math::clamp(std::log(asked / low) / std::log(high / low), 0.f, 1.f);
		}

		// Back through the dead zone the knob travel starts past, and never
		// onto its edge: the slowest rate and the smallest ratio land exactly
		// there, which would read as stopped.
		float position = FREQ_DEAD_ZONE + travel * (1.f - FREQ_DEAD_ZONE);
		position = std::max(position, std::nextafter(FREQ_DEAD_ZONE, 1.f));
		setValue(sign * position);
	}
};


/** The internal clock, which SYNC follows while nothing is patched in CLK:
 * a slider in the right-click menu rather than a knob, the panel being 4 HP
 * and the setting one that is made once. */
struct BpmQuantity : Quantity {
	float* bpm = nullptr;

	void setValue(float value) override { *bpm = math::clamp(value, BPM_MIN, BPM_MAX); }
	float getValue() override { return *bpm; }
	float getMinValue() override { return BPM_MIN; }
	float getMaxValue() override { return BPM_MAX; }
	float getDefaultValue() override { return BPM_DEFAULT; }
	float getDisplayValue() override { return *bpm; }
	void setDisplayValue(float value) override { setValue(value); }
	std::string getLabel() override { return "Internal clock"; }
	std::string getUnit() override { return " BPM"; }
	int getDisplayPrecision() override { return 4; }
};


struct BpmSlider : ui::Slider {
	explicit BpmSlider(float* bpm) {
		BpmQuantity* q = new BpmQuantity;
		q->bpm = bpm;
		quantity = q;
		box.size.x = 200.f;
	}

	~BpmSlider() override { delete quantity; }
};

} // namespace


struct SP4TSpin : Module {
	enum ParamId {
		SYNC_PARAM,
		STEP_PARAM,
		FREQ_PARAM,
		FREQ_CV_PARAM,
		ACC_PARAM,
		DIV_PARAM,
		RESET_BUTTON_PARAM,
		PARAMS_LEN
	};
	enum InputId {
		FREQ_CV_INPUT,
		CLOCK_INPUT,
		RESET_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		PHASE_OUTPUT,
		OUTPUTS_LEN
	};
	enum {
		NUM_SLOTS = 4
	};
	enum LightId {
		/** Two colors per slot: blue while it waits for a knob, green once it
		 * is mapped. */
		SLOT_LED_LIGHT,
		LIGHTS_LEN = SLOT_LED_LIGHT + 2 * NUM_SLOTS
	};

	/** The angles the spin turns, as Rack's own parameter mappings: one handle
	 * per slot, which marks the mapped knob on its module, holds at most one
	 * slot per angle, and clears itself when the module it points at goes. */
	ParamHandle paramHandles[NUM_SLOTS];
	/** The host of each slot and the index of the angle in it, resolved from
	 * the handle whenever it comes to point somewhere else. */
	Module* resolvedModules[NUM_SLOTS] = {};
	int resolvedParamIds[NUM_SLOTS] = {};
	sp4t::SpinHost* hosts[NUM_SLOTS] = {};
	int targetIndices[NUM_SLOTS] = {};

	/** The slot waiting for a knob to be touched, -1 when none is. Set from the
	 * menu and cleared by the widget, which is what watches the knobs. */
	int learningSlot = -1;

	/** What each slot does with the frequency of the spin, and whether it
	 * turns the other way. Right-click menu, saved with the patch. */
	int slotFreq[NUM_SLOTS] = {};
	bool slotReverse[NUM_SLOTS] = {};

	/** Phase of the spin, in [0, 1) and before ACC. In double: the slow end
	 * of the SLOW range advances it by 3.5e-8 per sample, which a float would
	 * swallow whole near the end of a revolution. */
	double phase = 0.0;
	/** The phase after ACC and, in STEP mode, the snap to the divisions: what
	 * the mapped angles and OUT are given. */
	float warpedPhase = 0.f;
	/** The direction the spin travels in, kept while it is stopped: ACC
	 * accelerates along the direction of travel. */
	int travelSign = 1;
	/** Master revolutions since the last reset, modulo REVOLUTION_CYCLE: a
	 * slot on a divided frequency takes several of them for one of its own,
	 * and this says which one it is in. */
	int revolutions = 0;

	/** The phase error a synced spin is still giving back: how much to add to
	 * the phase each sample, and the samples left of it. Both are worked out
	 * afresh at every pattern; the count is a bound rather than a schedule, so
	 * that a correction cannot outlive the clock that asked for it. */
	double correctionRate = 0.0;
	int correctionSamples = 0;

	/** What FREQ and its CV ask for, at control rate: revolutions per second
	 * where the spin runs free, the ratio of the clock where it follows one,
	 * and the direction (0: stopped). */
	float rate = 0.f;
	int syncIndex = NUM_SYNC_RATIOS / 2;
	int spinSign = 0;
	/** How deep ACC swells and ebbs the speed over a revolution, and the
	 * divisions DIV snaps the phase to in STEP mode. */
	float accDepth = 0.f;
	float divisions = 8.f;

	/** Samples since the last clock trigger, and the period in force: measured
	 * between the last two triggers of an external clock, the period of the
	 * internal one otherwise -- which is also the first guess at an external
	 * clock, before two of its triggers have gone by. */
	float clockFrames = 0.f;
	float clockPeriod = 0.f;
	/** Set once a trigger of the external clock has come in: the first one has
	 * nothing to measure a period against. */
	bool clockSeen = false;
	/** Set once two of its triggers have measured the period. Until then the
	 * phase is left alone: a correction worked out over the guessed period is
	 * one the first real measurement would have to undo. */
	bool clockMeasured = false;
	/** Clock pulses since the start of the current pattern, which the ratios
	 * that take more than one beat are realigned on. */
	int clockCount = 0;

	/** What a synced spin starts over on when it changes: whether SYNC is on,
	 * whether the clock is the one patched into CLK, and the ratio FREQ
	 * picks. */
	bool syncWasOn = false;
	bool clockWasExternal = false;
	int lastSyncIndex = -1;
	/** What a beat is worth in pulses of the clock in force -- the setting for
	 * an external clock, always 1 for the internal one -- and what it was,
	 * which a change of it starts the spin over on. */
	int beatPulses = 1;
	int lastBeatPulses = 1;

	/** The internal clock: its period in samples, and where it is in it. */
	float internalPeriod = 24000.f;
	float internalFrames = 0.f;

	/** Sample rate in force, which the internal clock is worked out from. */
	float sampleRate = 48000.f;

	dsp::SchmittTrigger clockTrigger;
	dsp::SchmittTrigger resetTrigger;
	/** The RESET button of the panel, read here rather than in the widget:
	 * what it does belongs to the spin, not to the UI. */
	dsp::BooleanTrigger resetButtonTrigger;
	dsp::ClockDivider controlDivider;

	/** Where the blinking of a learning slot is in its cycle. */
	float blinkTime = 0.f;

	/** Which of the two free-running ranges FREQ covers, how ACC spreads the
	 * speed over a revolution, and the tempo of the internal clock.
	 * Right-click menu, saved with the patch. */
	int freqRange = FREQ_RANGE_DEFAULT;
	int accCurve = ACC_SINE;
	int resyncMode = RESYNC_DEFAULT;
	int pulsesPerBeat = CLOCK_PULSES_DEFAULT;
	float internalBpm = BPM_DEFAULT;

	/** Set while nothing is mapped and the phase has nowhere to go. */
	bool idle = false;

	SP4TSpin() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		configSwitch(SYNC_PARAM, 0.f, 1.f, 0.f, "Sync", {"Off (FREQ sets the rate)", "On (FREQ sets a clock ratio)"});
		configSwitch(STEP_PARAM, 0.f, 1.f, 0.f, "Step", {"Off (turns continuously)", "On (turns in DIV steps)"});
		FreqQuantity* freq = configParam<FreqQuantity>(FREQ_PARAM, -1.f, 1.f, 0.f, "Frequency");
		freq->syncParamId = SYNC_PARAM;
		freq->freqRange = &freqRange;
		configParam(FREQ_CV_PARAM, -1.f, 1.f, 0.f, "Frequency CV attenuverter", "%", 0.f, 100.f);
		configParam(ACC_PARAM, -1.f, 1.f, 0.f, "Acceleration", "%", 0.f, 100.f);
		configSwitch(DIV_PARAM,
		             0.f,
		             (float) (DIV_NAMES.size() - 1),
		             (float) DIV_DEFAULT,
		             "Divisions per revolution (stepped modes)",
		             DIV_NAMES);
		configButton(RESET_BUTTON_PARAM, "Reset");

		configInput(FREQ_CV_INPUT, "Frequency CV");
		configInput(CLOCK_INPUT, "Clock");
		configInput(RESET_INPUT, "Reset");
		configOutput(PHASE_OUTPUT, "Phase");

		for (int s = 0; s < NUM_SLOTS; s++) {
			configLight(SLOT_LED_LIGHT + 2 * s, string::f("Map slot %d", s + 1));
			slotFreq[s] = SLOT_FREQ_DEFAULT;
			targetIndices[s] = -1;
			resolvedParamIds[s] = -1;
			paramHandles[s].color = MAPPED_COLOR;
			paramHandles[s].text = string::f("SP4T Spin %d", s + 1);
			APP->engine->addParamHandle(&paramHandles[s]);
		}
		controlDivider.setDivision(16);
		updateControls();
	}

	~SP4TSpin() {
		for (int s = 0; s < NUM_SLOTS; s++) {
			// The angles the slots were turning go back to their knobs.
			clearOffset(paramHandles[s].moduleId, paramHandles[s].paramId);
			APP->engine->removeParamHandle(&paramHandles[s]);
		}
	}

	/** Initialize leaves the four slots mapped, as it leaves the cables of a
	 * patch connected: what a slot points at is patching rather than a
	 * setting, and "Unmap all" is there for it. The engine is exclusively
	 * locked while this runs, so a ParamHandle could not be updated from here
	 * anyway. */
	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		freqRange = FREQ_RANGE_DEFAULT;
		accCurve = ACC_SINE;
		resyncMode = RESYNC_DEFAULT;
		pulsesPerBeat = CLOCK_PULSES_DEFAULT;
		internalBpm = BPM_DEFAULT;
		learningSlot = -1;
		resetPhase();
		clockSeen = false;
		clockMeasured = false;
		clockTrigger.reset();
		resetTrigger.reset();
		updateControls();
	}

	/** The internal clock is worked out from the sample rate; Rack also sends
	 * this when the module is added. */
	void onSampleRateChange(const SampleRateChangeEvent& e) override {
		sampleRate = e.sampleRate;
		updateControls();
	}

	bool stepped() { return params[STEP_PARAM].getValue() > 0.5f; }
	bool synced() { return params[SYNC_PARAM].getValue() > 0.5f; }

	/** RST, and Initialize: the phase goes back to 0, i.e. the mapped angles
	 * back to their knobs, and the clock division starts over. */
	void resetPhase() {
		phase = 0.0;
		warpedPhase = 0.f;
		revolutions = 0;
		clockCount = 0;
		internalFrames = 0.f;
		correctionRate = 0.0;
		correctionSamples = 0;
	}

	/** Aims the end of the revolution at the start of a pattern, a pattern
	 * being `patternSamples` long and holding `patternRevolutions` of them.
	 *
	 * The spin is never moved: it is given a rate that lands it on a pattern
	 * boundary of its own accord, running a few percent fast or slow until it
	 * does, the way a hand nudges a turntable. The boundary it aims at is the
	 * nearest one that keeps the rate within RESYNC_DEVIATION of the clock's
	 * own, so the further out of step it is the longer it is given, and a
	 * revolution is always travelled whole -- which is what a map slot on a
	 * divided frequency counts to know which of its own revolutions it is in.
	 * The rate is worked out afresh here at every pattern, so the period behind
	 * it can change underneath -- a tempo that moves, or a guessed period
	 * replaced by a measured one -- with no correction left over for the next
	 * pattern to undo.
	 *
	 * Only the menu's own instant setting jumps, and that one has to finish the
	 * revolution it lands in by hand. */
	void alignPhase(float patternSamples, int patternRevolutions) {
		// Signed distance to the start, the short way round: behind it when
		// negative, past it when positive, and never more than half a
		// revolution either way.
		double error = phase > 0.5 ? phase - 1.0 : phase;
		float deviation = RESYNC_DEVIATION[resyncMode];

		if (deviation <= 0.f || patternSamples <= 1.f) {
			correctionRate = 0.0;
			correctionSamples = 0;
			if (spinSign > 0 ? phase > 0.5 : phase < 0.5)
				countRevolutions(spinSign);
			phase = 0.0;
			return;
		}

		// Patterns to spread it over: the error rides on a rate of
		// `patternRevolutions / patternSamples`, so this many of them keep the
		// correction inside its share of it.
		double patterns = std::fabs(error) / (deviation * patternRevolutions);
		int span = std::max(1, (int) std::ceil(patterns));
		// Held for one pattern, the next working out its own: what is left of
		// the error then asks for one pattern fewer, so the rate stays put until
		// the boundary it was aimed at. A clock that stops ticking leaves no
		// correction running on.
		correctionRate = -error / (span * (double) patternSamples);
		correctionSamples = (int) patternSamples + 1;
	}

	bool isMapped() const {
		for (int s = 0; s < NUM_SLOTS; s++) {
			if (paramHandles[s].moduleId >= 0)
				return true;
		}
		return false;
	}

	// --- mapping, from the UI thread: the engine locks exclusively to update a
	// ParamHandle, which process() may not wait on.

	/** Points a slot at an angle, or at nothing (`moduleId` -1). */
	void setSlot(int slot, int64_t moduleId, int paramId) {
		int64_t oldModuleId = paramHandles[slot].moduleId;
		int oldParamId = paramHandles[slot].paramId;
		APP->engine->updateParamHandle(&paramHandles[slot], moduleId, paramId, true);
		// Once the handle has changed, process() no longer writes to the angle
		// the slot leaves, so this is the one offset written from here.
		if (oldModuleId != moduleId || oldParamId != paramId)
			clearOffset(oldModuleId, oldParamId);
	}

	void unmapAll() {
		for (int s = 0; s < NUM_SLOTS; s++)
			setSlot(s, -1, 0);
		learningSlot = -1;
	}

	/** Takes an angle back to its knob. Through the engine rather than the
	 * resolved pointer, which may be stale by the time a module is gone. */
	void clearOffset(int64_t moduleId, int paramId) {
		if (moduleId < 0)
			return;
		sp4t::SpinHost* host = dynamic_cast<sp4t::SpinHost*>(APP->engine->getModule(moduleId));
		if (host)
			host->setSpinOffset(host->spinTargetIndex(paramId), 0.f);
	}

	/** What the menu calls a slot: the module and the angle it points at. */
	std::string slotText(int slot) {
		if (learningSlot == slot)
			return "learning...";
		Module* target = paramHandles[slot].module;
		if (!target)
			return "-";
		ParamQuantity* pq = target->paramQuantities[paramHandles[slot].paramId];
		return moduleLabel(target) + " > " + (pq ? pq->name : "");
	}

	// --- engine

	/** Finds the host of a slot and the angle in it, which its ParamHandle
	 * names as a module and a parameter id. */
	void resolveSlot(int slot) {
		resolvedModules[slot] = paramHandles[slot].module;
		resolvedParamIds[slot] = paramHandles[slot].paramId;
		hosts[slot] = dynamic_cast<sp4t::SpinHost*>(resolvedModules[slot]);
		targetIndices[slot] = hosts[slot] ? hosts[slot]->spinTargetIndex(paramHandles[slot].paramId) : -1;
		// An angle the host does not declare spinnable is no angle at all,
		// which spares the write loop a second test.
		if (targetIndices[slot] < 0)
			hosts[slot] = nullptr;
	}

	void updateControls() {
		float position =
			params[FREQ_PARAM].getValue() + params[FREQ_CV_PARAM].getValue() * inputs[FREQ_CV_INPUT].getVoltage() / 5.f;
		// The CV moves the knob rather than scaling the rate, so that it can
		// take the speed through the center, i.e. stop and reverse the spin.
		position = math::clamp(position, -1.f, 1.f);

		float travel = freqTravel(position, &spinSign);
		rate = freeRate(travel, freqRange);
		syncIndex = listIndex(travel, NUM_SYNC_RATIOS);
		accDepth = params[ACC_PARAM].getValue();
		divisions =
			DIV_VALUES[math::clamp((int) std::round(params[DIV_PARAM].getValue()), 0, (int) DIV_NAMES.size() - 1)];
		if (spinSign != 0)
			travelSign = spinSign;

		// A synced spin starts over rather than carrying on out of step with
		// the clock it is now to follow: when SYNC is switched on, when the
		// clock cable comes or goes, and when FREQ picks another ratio.
		bool sync = synced();
		bool external = inputs[CLOCK_INPUT].isConnected();
		beatPulses = external ? CLOCK_PULSES[pulsesPerBeat] : 1;
		if (sync
		    && (!syncWasOn || external != clockWasExternal || syncIndex != lastSyncIndex
		        || beatPulses != lastBeatPulses))
			resetPhase();
		syncWasOn = sync;
		clockWasExternal = external;
		lastSyncIndex = syncIndex;
		lastBeatPulses = beatPulses;

		internalPeriod = 60.f / internalBpm * sampleRate;
		// The internal clock while nothing is patched in CLK, and the first
		// guess at an external one until two of its triggers have measured it: a
		// beat of the internal tempo, shared out over the pulses a beat of the
		// external clock is set to carry.
		if (!external) {
			clockSeen = false;
			clockMeasured = false;
			clockFrames = 0.f;
		}
		if (!clockMeasured)
			clockPeriod = internalPeriod / beatPulses;

		idle = !isMapped() && !outputs[PHASE_OUTPUT].isConnected();
		updateLights();
	}

	void updateLights() {
		bool blink = blinkTime < LEARN_BLINK_TIME;
		for (int s = 0; s < NUM_SLOTS; s++) {
			bool learning = s == learningSlot;
			lights[SLOT_LED_LIGHT + 2 * s].setBrightness(learning && blink ? 1.f : 0.f);
			// The resolved module rather than the id the handle keeps: Rack
			// leaves a mapping in place when the module it points at goes, so
			// that an undone delete gets it back, and only the module pointer
			// says whether there is anything there to turn.
			lights[SLOT_LED_LIGHT + 2 * s + 1].setBrightness(!learning && paramHandles[s].module ? 1.f : 0.f);
		}
	}

	/** What the screen shows: the ratio of the clock the spin follows, or the
	 * rate it runs at, with a minus sign where it runs in reverse. */
	std::string freqText() {
		if (spinSign == 0)
			return "STOP";
		std::string way = spinSign < 0 ? "-" : "";
		return way + (synced() ? SYNC_RATIOS[syncIndex].name : rateText(rate));
	}

	/** ACC gives the spin a speed that swells and ebbs once per revolution
	 * rather than a constant one, `du'/du = 1 - ACC cos(2 pi u)`, i.e.
	 *
	 *     u' = u - ACC sin(2 pi u) / (2 pi)
	 *
	 * with u counted from the start of the revolution -- the knob position of
	 * the mapped angles -- and along the direction of travel, so that it reads
	 * the same way in reverse.
	 *
	 * A sine rather than a curve of the phase itself (u^a, which this was
	 * first written as): the speed then never steps, not even between one
	 * revolution and the next, where a curve that ends fast and starts slow
	 * jumps. The mean of du'/du is 1 whatever ACC, so the revolution takes the
	 * same time, and du'/du >= 1 - |ACC| >= 0, so the spin never backs up --
	 * at the ends of the knob it comes to a momentary stop instead. */
	float warpPhase(double p) const {
		if (accDepth == 0.f)
			return (float) p;
		float u = travelSign < 0 ? 1.f - (float) p : (float) p;
		// The menu keeps two curves of its own beside the sine, both of which
		// have the same ends and never back up. Linear is a steady
		// acceleration, `du'/du = 1 + ACC (2u - 1)`, and takes the same time;
		// power raises the phase itself, `u^(4^ACC)`, which crowds the
		// revolution toward one end and is the most extreme of the three.
		// Neither matches its speed across the seam between one revolution and
		// the next, which is what the sine is for.
		float warped;
		if (accCurve == ACC_LINEAR)
			warped = u + accDepth * u * (u - 1.f);
		else if (accCurve == ACC_POWER)
			warped = std::pow(u, std::pow(4.f, accDepth));
		else
			warped = u - accDepth * std::sin(TWO_PI * u) / TWO_PI;
		return travelSign < 0 ? 1.f - warped : warped;
	}

	void advancePhase(double increment) {
		phase += increment;
		double turns = std::floor(phase);
		if (turns != 0.0) {
			phase -= turns;
			countRevolutions((int) turns);
		}
	}

	void countRevolutions(int turns) {
		revolutions = ((revolutions + turns) % REVOLUTION_CYCLE + REVOLUTION_CYCLE) % REVOLUTION_CYCLE;
	}

	/** What a slot sends out: the master phase at the slot's own ratio of the
	 * frequency, then ACC, then the division of a stepped spin. A slot left at
	 * x1 takes the phase the spin as a whole is on, which is what OUT carries
	 * and what `warpedPhase` already holds. */
	float slotWarpedPhase(int slot) {
		const SlotFreq& freq = SLOT_FREQS[slotFreq[slot]];
		if (freq.multiply == 1 && freq.divide == 1)
			return warpedPhase;

		double p = phase;
		if (freq.multiply > 1)
			p = p * freq.multiply - std::floor(p * freq.multiply);
		else
			p = (revolutions % freq.divide + p) / freq.divide;

		float warped = warpPhase(p);
		if (stepped())
			warped = std::floor(warped * divisions) / divisions;
		return warped;
	}

	void process(const ProcessArgs& args) override {
		// The blink of a learning slot carries on whatever the rest does.
		blinkTime += args.sampleTime;
		if (blinkTime >= 2.f * LEARN_BLINK_TIME)
			blinkTime -= 2.f * LEARN_BLINK_TIME;

		if (controlDivider.process())
			updateControls();

		// A slot now points somewhere else. The dynamic_cast is only paid when
		// a mapping actually changes, two comparisons the rest of the time.
		for (int s = 0; s < NUM_SLOTS; s++) {
			if (paramHandles[s].module != resolvedModules[s] || paramHandles[s].paramId != resolvedParamIds[s])
				resolveSlot(s);
		}

		bool sync = synced();
		bool external = inputs[CLOCK_INPUT].isConnected();

		// RESET is a trigger in every mode, also while the spin is stopped, and
		// the button beside its jack does the same by hand.
		if (resetTrigger.process(inputs[RESET_INPUT].getVoltage(), 0.1f, 1.f)
		    || resetButtonTrigger.process(params[RESET_BUTTON_PARAM].getValue() > 0.5f))
			resetPhase();

		// The internal clock runs whether or not it is what SYNC follows, so
		// that it is in step with itself when a cable goes.
		internalFrames += 1.f;
		bool internalTick = internalFrames >= internalPeriod;
		if (internalTick) {
			// The remainder is carried over so that the tempo does not drift,
			// except where the period has just been shortened under it.
			internalFrames = internalFrames >= 2.f * internalPeriod ? 0.f : internalFrames - internalPeriod;
		}

		// An external clock is measured between its triggers. The first of
		// them restarts the spin from the knobs at once and keeps the period
		// of the internal clock as a first guess, the second measuring the
		// real one; the clock is read whether or not SYNC is on, so that
		// turning it on does not have to wait for a period.
		bool clockTriggered;
		if (external) {
			// Held short of where a float starts losing whole samples, which
			// is a longer period than any clock has.
			clockFrames = std::min(clockFrames + 1.f, MAX_CLOCK_FRAMES);
			clockTriggered = clockTrigger.process(inputs[CLOCK_INPUT].getVoltage(), 0.1f, 1.f);
			if (clockTriggered) {
				if (clockSeen) {
					clockPeriod = clockFrames;
					clockMeasured = true;
				}
				else
					clockCount = 0;
				clockSeen = true;
				clockFrames = 0.f;
			}
		}
		else {
			clockTriggered = internalTick;
		}

		// Nothing mapped and nowhere to send the phase: nothing to advance it
		// for either, so it stands still until there is.
		if (idle)
			return;

		// The phase is realigned on the clock so that it never drifts from it:
		// on the triggers that start a pattern, which is every clock for the
		// multiplied ratios and every few for the divided ones. A spin FREQ
		// has stopped stays where it is, clock or no clock.
		const SyncRatio& ratio = SYNC_RATIOS[syncIndex];
		// A beat is a pulse of the internal clock and `beatPulses` of an
		// external one; the ratios, and the patterns they are realigned on, are
		// of beats either way.
		float beatPeriod = clockPeriod * beatPulses;
		if (clockTriggered && sync && spinSign != 0) {
			if (clockCount == 0 || clockCount >= ratio.clocks * beatPulses) {
				alignPhase(beatPeriod * ratio.clocks, (int) std::lround((double) ratio.ratio * ratio.clocks));
				clockCount = 1;
			}
			else
				clockCount++;
		}

		if (!sync) {
			advancePhase(spinSign * (double) rate * args.sampleTime);
		}
		else if (beatPeriod > 0.f) {
			// What is left of a phase error rides on the nominal rate, which
			// is what makes the spin run fast or slow until it is in step.
			double correction = 0.0;
			if (correctionSamples > 0) {
				correction = correctionRate;
				correctionSamples--;
			}
			advancePhase(spinSign * (double) ratio.ratio / beatPeriod + correction);
		}

		warpedPhase = warpPhase(phase);

		// Stepped: what the spin sends is held at the DIV divisions of a
		// revolution, the phase running on underneath, so the angles jump from
		// one division to the next as it crosses them -- unevenly in time when
		// ACC is in, evenly round the revolution whatever it is set to.
		if (stepped())
			warpedPhase = std::floor(warpedPhase * divisions) / divisions;

		// Every slot follows the same phase, so that mapping several azimuths
		// turns them together, keeping their positions relative to each other
		// -- unless it has been given a frequency or a direction of its own.
		for (int s = 0; s < NUM_SLOTS; s++) {
			if (!hosts[s])
				continue;
			float offset = sp4t::spinWrapAngle(360.f * slotWarpedPhase(s));
			hosts[s]->setSpinOffset(targetIndices[s], slotReverse[s] ? -offset : offset);
		}

		outputs[PHASE_OUTPUT].setVoltage(10.f * warpedPhase);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "freqRange", json_integer(freqRange));
		json_object_set_new(rootJ, "accCurve", json_integer(accCurve));
		json_object_set_new(rootJ, "resyncMode", json_integer(resyncMode));
		json_object_set_new(rootJ, "pulsesPerBeat", json_integer(pulsesPerBeat));
		json_object_set_new(rootJ, "internalBpm", json_real(internalBpm));

		json_t* slotsJ = json_array();
		for (int s = 0; s < NUM_SLOTS; s++) {
			json_t* slotJ = json_object();
			json_object_set_new(slotJ, "moduleId", json_integer(paramHandles[s].moduleId));
			json_object_set_new(slotJ, "paramId", json_integer(paramHandles[s].paramId));
			json_object_set_new(slotJ, "freq", json_integer(slotFreq[s]));
			json_object_set_new(slotJ, "reverse", json_boolean(slotReverse[s]));
			json_array_append_new(slotsJ, slotJ);
		}
		json_object_set_new(rootJ, "slots", slotsJ);
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* freqRangeJ = json_object_get(rootJ, "freqRange");
		if (freqRangeJ)
			freqRange = math::clamp((int) json_integer_value(freqRangeJ), 0, (int) FREQ_RANGE_NAMES.size() - 1);
		json_t* accCurveJ = json_object_get(rootJ, "accCurve");
		if (accCurveJ)
			accCurve = math::clamp((int) json_integer_value(accCurveJ), 0, ACC_CURVES_LEN - 1);
		json_t* resyncModeJ = json_object_get(rootJ, "resyncMode");
		if (resyncModeJ)
			resyncMode = math::clamp((int) json_integer_value(resyncModeJ), 0, (int) RESYNC_NAMES.size() - 1);
		json_t* pulsesPerBeatJ = json_object_get(rootJ, "pulsesPerBeat");
		if (pulsesPerBeatJ)
			pulsesPerBeat =
				math::clamp((int) json_integer_value(pulsesPerBeatJ), 0, (int) CLOCK_PULSE_NAMES.size() - 1);
		json_t* internalBpmJ = json_object_get(rootJ, "internalBpm");
		if (internalBpmJ)
			internalBpm = math::clamp((float) json_number_value(internalBpmJ), BPM_MIN, BPM_MAX);

		json_t* slotsJ = json_object_get(rootJ, "slots");
		if (!slotsJ)
			return;
		for (int s = 0; s < NUM_SLOTS; s++) {
			json_t* slotJ = json_array_get(slotsJ, s);
			if (!slotJ)
				continue;
			json_t* freqJ = json_object_get(slotJ, "freq");
			if (freqJ)
				slotFreq[s] = math::clamp((int) json_integer_value(freqJ), 0, (int) SLOT_FREQ_NAMES.size() - 1);
			json_t* reverseJ = json_object_get(slotJ, "reverse");
			if (reverseJ)
				slotReverse[s] = json_boolean_value(reverseJ);

			json_t* moduleIdJ = json_object_get(slotJ, "moduleId");
			json_t* paramIdJ = json_object_get(slotJ, "paramId");
			if (!moduleIdJ || !paramIdJ)
				continue;
			int64_t moduleId = json_integer_value(moduleIdJ);
			setSlot(s, moduleId < 0 ? -1 : moduleId, (int) json_integer_value(paramIdJ));
		}
	}
};


struct SP4TSpinWidget : ModuleWidget {
	FreqDisplay* display;

	SP4TSpinWidget(SP4TSpin* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SP4TSpin.svg"),
		                     asset::plugin(pluginInstance, "res/SP4TSpin-dark.svg")));

		// 4 HP: two screws, on the left.
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ThemedScrew>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addParam(createParamCentered<SP4TRoundLargeKnob>(mm2px(Vec(10.16, 25.989)), module, SP4TSpin::FREQ_PARAM));

		// The map slots sit under FREQ, two either side of the line that comes
		// down from it. They are 2.6 mm apart within a pair, so their glow is
		// held in as on the dense LED blocks of the other panels.
		static const float slotX[SP4TSpin::NUM_SLOTS] = {4.446f, 7.046f, 13.274f, 15.874f};
		for (int s = 0; s < SP4TSpin::NUM_SLOTS; s++) {
			SP4TSlotLight* light = createLightCentered<SP4TSlotLight>(
				mm2px(Vec(slotX[s], 34.071)), module, SP4TSpin::SLOT_LED_LIGHT + 2 * s);
			light->haloSpread = 1.5f;
			addChild(light);
		}

		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(5.745, 40.971)), module, SP4TSpin::FREQ_CV_INPUT));
		addParam(createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(14.574, 40.971)), module, SP4TSpin::FREQ_CV_PARAM));

		display = createWidget<FreqDisplay>(mm2px(Vec(1.728, 48.39)));
		display->box.size = mm2px(Vec(16.864, 6.1));
		addChild(display);

		addParam(createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(5.745, 66.0)), module, SP4TSpin::ACC_PARAM));
		addParam(createParamCentered<SP4TRoundSmallKnob>(mm2px(Vec(14.574, 66.0)), module, SP4TSpin::DIV_PARAM));

		addParam(createParamCentered<SP4TLatch>(mm2px(Vec(5.745, 80.3)), module, SP4TSpin::SYNC_PARAM));
		addParam(createParamCentered<SP4TLatch>(mm2px(Vec(14.574, 80.3)), module, SP4TSpin::STEP_PARAM));

		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(5.745, 95.4)), module, SP4TSpin::RESET_INPUT));
		addParam(createParamCentered<SP4TActionButton>(mm2px(Vec(14.574, 95.4)), module, SP4TSpin::RESET_BUTTON_PARAM));

		addInput(createInputCentered<ThemedPJ301MPort>(mm2px(Vec(5.745, 114.0)), module, SP4TSpin::CLOCK_INPUT));
		addOutput(createOutputCentered<ThemedPJ301MPort>(mm2px(Vec(14.574, 114.0)), module, SP4TSpin::PHASE_OUTPUT));
	}

	/** A slot that is learning takes the first spinnable angle touched. The
	 * knobs are watched here and not in the audio thread, which may not take
	 * the engine lock a mapping is made under. */
	void step() override {
		SP4TSpin* module = getModule<SP4TSpin>();
		if (module) {
			if (module->learningSlot >= 0)
				learn(module);
			display->text = module->freqText();
		}
		ModuleWidget::step();
	}

	void learn(SP4TSpin* module) {
		ParamWidget* touched = APP->scene->rack->getTouchedParam();
		if (!touched || !touched->module)
			return;
		sp4t::SpinHost* host = dynamic_cast<sp4t::SpinHost*>(touched->module);
		// Anything else than an angle its module declares spinnable is ignored,
		// and the slot keeps waiting.
		if (!host || host->spinTargetIndex(touched->paramId) < 0)
			return;

		APP->scene->rack->setTouchedParam(NULL);
		module->setSlot(module->learningSlot, touched->module->id, touched->paramId);
		module->learningSlot = -1;
	}

	/** One submenu per map slot: learning, the spinnable angles of the patch to
	 * pick from, and unmapping. Mapping is only ever done from here, so that a
	 * stray click on the panel cannot remap or unmap a slot. */
	void appendSlotMenu(Menu* menu, SP4TSpin* module, int slot) {
		menu->addChild(createCheckMenuItem(
			"Learn",
			"",
			[=]() { return module->learningSlot == slot; },
			[=]() {
				module->learningSlot = module->learningSlot == slot ? -1 : slot;
				// A knob touched before Learn was chosen is not one the user
				// means to map.
				APP->scene->rack->setTouchedParam(NULL);
			}));

		MenuItem* unmap = createMenuItem("Unmap", "", [=]() { module->setSlot(slot, -1, 0); });
		unmap->disabled = module->paramHandles[slot].moduleId < 0;
		menu->addChild(unmap);

		// What this angle does with the spin the four slots share.
		menu->addChild(new MenuSeparator);
		menu->addChild(createIndexSubmenuItem(
			"Frequency",
			SLOT_FREQ_NAMES,
			[=]() { return module->slotFreq[slot]; },
			[=](int index) { module->slotFreq[slot] = index; }));
		menu->addChild(createBoolMenuItem(
			"Reverse",
			"",
			[=]() { return module->slotReverse[slot]; },
			[=](bool enabled) { module->slotReverse[slot] = enabled; }));
	}

	void appendContextMenu(Menu* menu) override {
		SP4TSpin* module = getModule<SP4TSpin>();

		menu->addChild(new MenuSeparator);
		for (int slot = 0; slot < SP4TSpin::NUM_SLOTS; slot++) {
			menu->addChild(createSubmenuItem(string::f("Map %d", slot + 1), module->slotText(slot), [=](Menu* submenu) {
				appendSlotMenu(submenu, module, slot);
			}));
		}

		menu->addChild(new MenuSeparator);
		MenuItem* unmapAll = createMenuItem("Unmap all", "", [=]() { module->unmapAll(); });
		unmapAll->disabled = !module->isMapped();
		menu->addChild(unmapAll);

		menu->addChild(new MenuSeparator);

		// Following a clock, FREQ picks a ratio and the free-running ranges
		// say nothing.
		MenuItem* range = createIndexSubmenuItem(
			"Frequency range",
			FREQ_RANGE_NAMES,
			[=]() { return module->freqRange; },
			[=](int index) { module->freqRange = index; });
		range->disabled = module->synced();
		menu->addChild(range);

		MenuItem* resync = createIndexSubmenuItem(
			"Resync mode",
			RESYNC_NAMES,
			[=]() { return module->resyncMode; },
			[=](int index) { module->resyncMode = index; });
		resync->disabled = !module->synced();
		menu->addChild(resync);

		// Only an external clock has pulses to count: the internal one is a tick
		// a beat.
		MenuItem* pulses = createIndexSubmenuItem(
			"External clock PPQN",
			CLOCK_PULSE_NAMES,
			[=]() { return module->pulsesPerBeat; },
			[=](int index) { module->pulsesPerBeat = index; });
		pulses->disabled = !module->inputs[SP4TSpin::CLOCK_INPUT].isConnected();
		menu->addChild(pulses);

		menu->addChild(createIndexSubmenuItem(
			"Acceleration curve",
			ACC_CURVE_NAMES,
			[=]() { return module->accCurve; },
			[=](int index) { module->accCurve = index; }));

		// The clock SYNC follows while nothing is patched in CLK.
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuLabel("Internal clock"));
		menu->addChild(new BpmSlider(&module->internalBpm));
	}
};


Model* modelNun4takSP4TSpin = createModel<SP4TSpin, SP4TSpinWidget>("SP4T-Spin");
