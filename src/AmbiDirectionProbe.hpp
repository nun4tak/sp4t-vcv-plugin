#pragma once

#include "AmbiAnalysis.hpp"
#include "ChannelBiquad.hpp"
#include "SphericalCoordinates.hpp"

#include <vector>


namespace sp4t {


/** How much of the sound of an Ambisonic field flows through a pickup (a
 * virtual microphone) aimed at a target direction.
 *
 * Input signals follow the ambiX convention (ACN channel ordering, SN3D
 * normalization), which is converted to N3D here so that the pickup
 * coefficients are the plain N3D ones of SAF.
 *
 * This is AmbiDirectionTracker with one sector steered at the target instead of
 * a covering of the sphere picked among: the same active-intensity analysis as
 * SAF's `sldoa` without its time-frequency transform, so there is no
 * filterbank, no frame and no latency. With s the pressure signal of the
 * pickup, v its three velocity signals, < > the average over the analysis time
 * and u the unit vector of the target:
 *
 *     I = < s v >                      where the energy flows
 *     E = < (s^2 + |v|^2) / 2 >        how much there is
 *     D/T = |I| / E                    the pickup hears one coherent source
 *     a   = (I . u) / E                the same, weighted by how close that
 *                                      source comes to the target
 *
 * Both are ratios of quadratic quantities, so any normalization of the pickup
 * cancels out: what matters is the shape of its pattern and that the velocity
 * rows are that same pattern times x, y and z.
 *
 * The pickup is one order below the analysis order, since its velocity signals
 * need one order more than its pattern: omnidirectional at analysis order 1 --
 * the whole field, so the target enters only through the projection in a -- and
 * a max-rE pattern of order 1 or 2 at analysis order 2 or 3, which narrows what
 * is measured to the region around the target.
 *
 * No memory is allocated after construction: the constant parts of the pickup
 * (the max-rE weights of the pattern and the matrices that turn it into its
 * velocity rows) come from SAF once, and aiming it is then a spherical harmonic
 * evaluation and three small matrix products.
 */
struct AmbiDirectionProbe {
	enum {
		MAX_ORDER = ANALYSIS_MAX_ORDER,
		MAX_NUM_SH = ANALYSIS_MAX_NUM_SH,
	};

	AmbiDirectionProbe();

	void setSampleRate(float sampleRate);

	/** Sets the Ambisonic order of the input signal (clamped to 1..MAX_ORDER).
	 * The order of a signal that is no longer coming in is kept. */
	void setInputOrder(int order);
	int getInputOrder() const { return inputOrder; }

	/** Sets the analysis order, or 0 (the default) to follow the order of the
	 * input. There is nothing to analyse above the order of the input, so an
	 * order above it is clamped to it. */
	void setOrder(int order);
	/** The order the analysis actually runs at. */
	int getOrder() const { return analysisOrder; }
	/** Number of input channels the analysis reads, i.e. (getOrder() + 1)^2. */
	int getNumSH() const { return numSH; }

	/** Sets the averaging time of the energy and the intensity, in seconds,
	 * i.e. the floor of the reaction time of the measurements. */
	void setAnalysisTime(float seconds);

	/** Sets the corner frequencies of the band the analysis runs on, in Hz,
	 * either of them 0 for no filter. The same 2nd-order Butterworth filter is
	 * applied to every channel, so the field is not distorted. */
	void setBand(float highpassHz, float lowpassHz);

	/** Aims the pickup, `target` a unit vector. Its rows are rebuilt here, with
	 * no interpolation: they only feed the averages, never an output, so a step
	 * in them is smoothed by the analysis time. */
	void setTarget(const Vector3& target);
	const Vector3& getTarget() const { return target; }

	/** Clears the averages and the filters, and takes the measurements to 0,
	 * which is what a probe with nothing to go on reads. */
	void reset();

	/** Takes one sample of each of the getNumSH() channels, and updates the
	 * measurements every CONTROL_PERIOD samples.
	 *
	 * @param in MAX_NUM_SH samples, of which the channels above getNumSH() have
	 *           to be zero: they are read, four lanes at a time, and counted in.
	 */
	void process(const float* in);

	/** The direct-to-total ratio |I| / E of the pickup, between 0 and 1: 1 when
	 * what it captures is a single coherent source, towards 0 for a diffuse
	 * field or for sources that balance each other out.
	 *
	 * Faded out over the last 10 dB of level above the silence floor, and 0
	 * below it, so that a source dying away takes it down with it. */
	float getDirectToTotal() const { return directToTotal; }

	/** The same measurement weighted by how close the sound comes to the
	 * target, a = (I . u) / E = D/T cos(theta), clamped to [0, 1]: a source
	 * behind the target reads 0. This is what the ON AXIS output raises to the
	 * power Q sets. */
	float getAlignment() const { return alignment; }

	/** The energy flow I / E, i.e. the direction the energy arrives from with
	 * the length getDirectToTotal(), which is what the screen draws. */
	const Vector3& getFlow() const { return flow; }

	/** Set once there is a field to measure, i.e. cleared while it is silent,
	 * when there is no flow to show. */
	bool isMeasuring() const { return measuring; }

private:
	enum {
		LANE = ChannelBiquad::LANE,
		/** Samples between two updates of the measurements: the averages are fed
		 * per sample, but dividing them out is control-rate work, as on the
		 * modules. */
		CONTROL_PERIOD = 16,
	};

	void updateAlpha();
	void updateFilters();
	/** Rebuilds the four rows of the pickup for the target and the order in
	 * force. */
	void updateRows();
	/** Divides the averages out into the measurements. */
	void updateMeasurement();
	/** Clears the averages, which mean nothing across a change of pickup. */
	void clearAverages();

	float sampleRate = 48000.f;
	int inputOrder = 1;
	int order = 0;
	int analysisOrder = 1;
	int numSH = 4;
	float analysisTime = 0.02f;
	float highpassHz = 0.f;
	float lowpassHz = 0.f;
	/** Coefficient of the one-pole averages. */
	float alpha = 0.f;
	Vector3 target = {1.f, 0.f, 0.f};

	/** Weight of each channel of the pickup pattern, per analysis order: the
	 * max-rE weights of order N - 1, spread over the channels of their own
	 * degree, which the spherical harmonics of the target are multiplied by. */
	std::vector<float> patternWeights[MAX_ORDER];
	/** The three constant matrices that turn the pattern row into its velocity
	 * rows, per analysis order: 3 x numSH x numPatternSH, row-major. */
	std::vector<float> velocityMatrix[MAX_ORDER];

	/** The pickup in force: its pattern row, then the three velocity rows that
	 * are the pattern times x, y and z, applied to the N3D input. */
	float rows[4][MAX_NUM_SH] = {};

	float energy = 0.f;
	Vector3 intensity = {0.f, 0.f, 0.f};

	ChannelBiquad highpass;
	ChannelBiquad lowpass;
	bool filtering = false;

	int samplesUntilMeasurement = 0;

	float directToTotal = 0.f;
	float alignment = 0.f;
	Vector3 flow = {0.f, 0.f, 0.f};
	bool measuring = false;
};


} // namespace sp4t
