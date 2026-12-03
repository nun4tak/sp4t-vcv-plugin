#pragma once

#include <string>
#include <vector>


namespace sp4t {


/** Ambisonic decoder for up to sixteen virtual microphones (beams) pointed in
 * arbitrary directions.
 *
 * Input signals follow the ambiX convention (ACN channel ordering, SN3D
 * normalization). Each beam is one output: what a virtual microphone of the
 * chosen pattern, placed at the centre of the scene and pointed in the
 * direction of the beam, would pick up. All the beams share one pattern and
 * one order.
 *
 * The beams are those of SAF's `beamformer` example (cardioid, hypercardioid
 * and max-rE weighted hypercardioid), applied sample by sample rather than
 * over a frame, so that the module adds no latency. The weights of SAF are
 * computed directly from the formulas of beamWeights() below, which allocate
 * nothing.
 *
 * Like AmbiEncoder, the gains are recomputed once every `blockSize` samples
 * and linearly interpolated in between, which avoids zipper noise when the
 * pattern is changed or a preset is loaded. No memory is allocated after
 * construction.
 */
struct AmbiBeamformer {
	enum {
		MAX_ORDER = 3,
		MAX_NUM_SH = (MAX_ORDER + 1) * (MAX_ORDER + 1),
		MAX_BEAMS = 16,
	};

	/** The beam patterns of SAF's beamformer, sharpest last. */
	enum Pattern {
		CARDIOID,
		HYPERCARDIOID,
		MAX_RE,
		NUM_PATTERNS
	};

	explicit AmbiBeamformer(int maxNumBeams = MAX_BEAMS, int blockSize = 32);

	/** Clears the gain interpolation state. */
	void reset();

	/** Sets the Ambisonic order of the input signal (clamped to 1..MAX_ORDER).
	 * The order of a signal that is no longer coming in is kept, so that the
	 * beams stay what they were. */
	void setInputOrder(int order);
	int getInputOrder() const { return inputOrder; }
	/** Number of input channels, i.e., (inputOrder + 1)^2. */
	int getNumSH() const { return numSH; }

	/** Sets the order of the beams, or 0 (the default) to follow the order of
	 * the input, i.e., the sharpest beams it allows.
	 *
	 * Beyond the order of the input, the weights of the orders the input does
	 * not carry are dropped, as SAF's beamformer does by feeding it silent
	 * channels: the beams then come out quieter, which is left as it is. */
	void setOrder(int order);
	int getOrder() const { return order; }
	/** The order the beams are actually those of. */
	int getBeamOrder() const { return order > 0 ? order : inputOrder; }

	void setPattern(int pattern);
	int getPattern() const { return pattern; }

	/** Sets the number of beams in play (clamped to 1..maxNumBeams), i.e., how
	 * many samples process() writes. */
	void setNumBeams(int numBeams);
	int getNumBeams() const { return numBeams; }

	/** Takes a beam out of play, its output fading to silence: a gap in the
	 * beams, which the owner leaves unused. */
	void setBeamActive(int index, bool active);

	/** Sets the direction a beam points to, in degrees.
	 *
	 * Azimuth is anticlockwise from the front (+x) toward the left (+y) and is
	 * wrapped to [-180, 180]. Elevation is upward (+z) and clamped to [-90, 90].
	 */
	void setBeamDirection(int index, float azimuth, float elevation);

	/** Decodes one sample.
	 *
	 * @param in  getNumSH() input samples
	 * @param out getNumBeams() output samples
	 */
	void process(const float* in, float* out);

private:
	void updateGains();

	int maxNumBeams;
	int blockSize;
	int inputOrder = 1;
	int numSH = 4;
	int order = 0;
	int pattern = CARDIOID;
	int numBeams = 1;

	/** Beam [azimuth, elevation] in degrees, FLAT: maxNumBeams x 2 */
	std::vector<float> directions;
	std::vector<char> active;
	std::vector<char> dirty;
	/** Set when the weights of every beam have to be computed again, i.e. when
	 * the order or the pattern changed. */
	bool allDirty = true;

	/** Decoding gains, FLAT: maxNumBeams x MAX_NUM_SH */
	std::vector<float> targetGains;
	std::vector<float> gains;
	std::vector<float> gainSteps;
	int samplesUntilUpdate = 0;
	bool jumpToTarget = true;
};


/** The beam order, as the ORDER display of a module shows it and as its menus
 * name it: the values of setOrder(), 0 (AUTO) being the order of the input. */
extern const std::vector<std::string> BEAM_ORDER_TEXT;
extern const std::vector<std::string> BEAM_ORDER_NAMES;

/** The beam patterns, in Pattern order, named in full on the PATTERN display
 * and in the menus. */
extern const std::vector<std::string> BEAM_PATTERN_NAMES;


/** Weights g_n (n = 0..order) of one Ambisonic order each, of a beam of that
 * order and pattern, normalised so that they sum to one, i.e., unity gain in
 * the look direction. They are the coefficients c_n of SAF's beamWeights*()
 * functions, with g_n = c_n sqrt((2n+1) / 4pi).
 *
 * @param weights order + 1 values
 */
void beamWeights(int order, int pattern, float* weights);

/** Response of such a beam `angle` degrees off its look direction, i.e. the
 * ideal beam of that order and pattern. A beam of an order higher than the
 * order of the input comes out quieter and slightly misshapen, the weights
 * above the input order meeting no input channel; that is not what this
 * returns. */
float beamResponse(int order, int pattern, float angle);


} // namespace sp4t
