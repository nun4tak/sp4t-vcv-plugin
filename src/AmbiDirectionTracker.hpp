#pragma once

#include "ChannelBiquad.hpp"
#include "SphericalCoordinates.hpp"

#include <vector>


namespace sp4t {


/** Direction the strongest sound of an Ambisonic field arrives from, i.e. its
 * direction of arrival (DoA), and how focused the field is around it.
 *
 * Input signals follow the ambiX convention (ACN channel ordering, SN3D
 * normalization), which is converted to N3D here so that the sector
 * coefficients are the plain N3D ones of SAF.
 *
 * The estimate is the one of SAF's `sldoa` example -- spatially localised
 * active-intensity -- without its time-frequency transform, so there is no
 * filterbank, no frame and no latency, and little work on the audio thread:
 *
 *   * In first order the field is analysed as a whole: the direction is that of
 *     the (pseudo-)intensity vector, i.e. the omnidirectional channel times the
 *     three dipoles, averaged over time. For a single source that is its
 *     direction exactly; for several at once, first order cannot tell them
 *     apart and the result is their energy-weighted mean direction.
 *   * In higher order the sphere is split into N^2 sectors by beamforming and an
 *     intensity vector is computed within each. The estimate follows the sector
 *     with the most energy, i.e. the loudest region of the field, and the
 *     direction within it is still its continuous intensity DoA rather than the
 *     centre of the sector.
 *
 * So the same analysis averages at first order and picks the maximum above it.
 *
 * The sector beamforming matrices come from SAF (`computeSectorCoeffsEP()` with
 * max-rE patterns), one per analysis order, built at construction: changing the
 * order picks a table, with no allocation and no SAF call on the audio thread.
 */
struct AmbiDirectionTracker {
	enum {
		MAX_ORDER = 3,
		MAX_NUM_SH = (MAX_ORDER + 1) * (MAX_ORDER + 1),
		/** Sectors at order N, i.e. N^2 (`ORDER2NUMSECTORS` of `sldoa`). */
		MAX_NUM_SECTORS = MAX_ORDER * MAX_ORDER,
	};

	AmbiDirectionTracker();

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

	/** Sets the averaging time of the sector energies and intensities, in
	 * seconds, i.e. the floor of the reaction time of the estimate. */
	void setAnalysisTime(float seconds);

	/** Sets the corner frequencies of the band the analysis runs on, in Hz,
	 * either of them 0 for no filter. The same 2nd-order Butterworth filter is
	 * applied to every channel, so the field is not distorted. */
	void setBand(float highpassHz, float lowpassHz);

	/** Clears the averages and the filters, and takes the direction back to the
	 * front, which is where an analysis with nothing to go on points. */
	void reset();

	/** Takes one sample of each of the getNumSH() channels, and updates the
	 * estimate every CONTROL_PERIOD samples.
	 *
	 * @param in MAX_NUM_SH samples, of which the channels above getNumSH() have
	 *           to be zero: they are read, four lanes at a time, and counted in.
	 */
	void process(const float* in);

	/** The direction the sound arrives from, a unit vector. Held at its last
	 * value while the field is silent, and the front before the first estimate
	 * and after a reset(). */
	const Vector3& getDirection() const { return direction; }

	/** Length of the intensity vector of the winning sector relative to its
	 * energy, between 0 and 1: 1 for a single plane wave, towards 0 for a
	 * diffuse field or for sources that balance each other out. It is 1 minus
	 * the diffuseness of a DirAC-style analysis, and says how much the
	 * direction can be trusted.
	 *
	 * Faded out over the last 10 dB of level above the silence floor, and 0
	 * below it, so that a source dying away takes it down with it. */
	float getIntensity() const { return intensity; }

	/** Set once the analysis has a direction of its own, i.e. cleared while the
	 * field is silent, when getDirection() is only the direction held. */
	bool isTracking() const { return tracking; }

private:
	enum {
		LANE = ChannelBiquad::LANE,
		NUM_LANES = MAX_NUM_SH / LANE,
		/** Samples between two updates of the estimate: the averages are fed
		 * per sample, but picking the winning sector and dividing out the
		 * direction is control-rate work, as on the modules. */
		CONTROL_PERIOD = 16,
	};

	void updateAlpha();
	void updateFilters();
	/** Picks the winning sector and reads the direction off it. */
	void updateEstimate();

	float sampleRate = 48000.f;
	int inputOrder = 1;
	int order = 0;
	int analysisOrder = 1;
	int numSH = 4;
	int numSectors = 1;
	float analysisTime = 0.02f;
	float highpassHz = 0.f;
	float lowpassHz = 0.f;
	/** Coefficient of the one-pole averages. */
	float alpha = 0.f;

	/** Sector beamforming matrices, one per order: 4 rows per sector (the
	 * sector pattern, then its three dipoles along x, y and z) of numSH
	 * coefficients, applied to the N3D input. */
	std::vector<float> sectorCoeffs[MAX_ORDER];

	float energy[MAX_NUM_SECTORS] = {};
	Vector3 intensityVector[MAX_NUM_SECTORS] = {};

	ChannelBiquad highpass;
	ChannelBiquad lowpass;
	bool filtering = false;

	int samplesUntilEstimate = 0;
	/** The sector the estimate follows, kept so that another one has to be
	 * clearly louder to take over. */
	int sector = 0;

	Vector3 direction = {1.f, 0.f, 0.f};
	float intensity = 0.f;
	bool tracking = false;
};


} // namespace sp4t
