#pragma once

#include <simd/Vector.hpp>

#include <atomic>
#include <vector>


namespace sp4t {

using rack::simd::float_4;


/** Hands the latest value of a fixed-size payload from one writer to one
 * reader, neither of them ever waiting on the other.
 *
 * Three slots, of which the writer always has one that is neither the slot it
 * published last nor the slot the reader says it is holding; with three there
 * is always such a slot, so the writer never has to wait and never overwrites
 * what the reader is looking at. The reader gets a pointer into the slot
 * itself, valid until its next call, and never copies.
 *
 * `T` has to be trivially copyable: a slot is filled in place, and nothing is
 * constructed or destroyed after construction.
 */
template <typename T> struct TripleBuffer {
	/** The slot to fill. Writer only. */
	T& back() {
		int reader = held.load(std::memory_order_acquire);
		int latest = writing;
		for (int s = 0; s < 3; s++) {
			if (s != latest && s != reader) {
				writing = s;
				break;
			}
		}
		return slots[writing];
	}

	/** Makes the slot just filled the latest value. Writer only. */
	void publish() { published.store(writing, std::memory_order_release); }

	/** The latest value, or NULL when nothing new has been published since the
	 * last call. Reader only. */
	const T* front() {
		int slot = published.load(std::memory_order_acquire);
		if (slot < 0 || slot == reading)
			return nullptr;
		// Announced before anything is read from it, so that the writer, which
		// also leaves the slot it published last alone, cannot pick it.
		held.store(slot, std::memory_order_release);
		reading = slot;
		return &slots[slot];
	}

private:
	T slots[3] = {};
	/** The slot holding the latest complete value, -1 until the first one. */
	std::atomic<int> published{-1};
	/** The slot the reader is looking at, -1 until it takes one. */
	std::atomic<int> held{-1};
	/** Slot of the writer and of the reader, private to each of them. */
	int writing = 0;
	int reading = -1;
};


/** Map of the power of a sound field over the sphere, i.e. how much sound
 * arrives from each direction, computed from one broadband covariance matrix
 * of the Ambisonic channels.
 *
 * Input signals follow the ambiX convention (ACN channel ordering, SN3D
 * normalization), which is converted to N3D here so that the steering vectors
 * are plain N3D spherical harmonics, as in SAF.
 *
 * The maps are SAF's powermap maps -- plane-wave decomposition, MVDR, MUSIC
 * and min-norm -- computed from one covariance matrix averaged over the whole
 * spectrum rather than one per frequency band: no filterbank, no frame and no
 * latency, and little work on the audio thread, which only accumulates the
 * covariance (about 140 multiply-adds per sample at order 3, plus the optional
 * band-pass filters).
 *
 * Because the covariance is real (broadband, real signals), the maps are the
 * real-valued versions of SAF's, which take complex matrices for the per-band
 * case.
 *
 * The work splits over three threads and nothing is allocated after
 * construction:
 *
 *   * the audio thread calls process() per sample and publishes a copy of the
 *     covariance matrix every 1/60 s,
 *   * a map thread of the owner's calls update(), which picks the latest
 *     covariance up and computes a map from it,
 *   * the UI thread calls readMap().
 *
 * The handoffs are the TripleBuffer above, so neither the audio thread nor the
 * UI thread ever waits.
 */
struct AmbiPowerMap {
	enum {
		MAX_ORDER = 3,
		MAX_NUM_SH = (MAX_ORDER + 1) * (MAX_ORDER + 1),
		/** The number of sources the subspace methods can be told to look for,
		 * which SAF caps at half the number of channels. */
		MAX_NUM_SOURCES = 8,
		/** Equirectangular analysis grid, every 2 degrees, both edges of each
		 * axis included. */
		NUM_AZIMUTHS = 181,
		NUM_ELEVATIONS = 91,
		GRID_SIZE = NUM_AZIMUTHS * NUM_ELEVATIONS,
	};

	/** The maps of SAF's powermap, sharpest last. */
	enum Method {
		METHOD_PWD,
		METHOD_MVDR,
		METHOD_MUSIC,
		METHOD_MIN_NORM,
		NUM_METHODS
	};

	/** One map, as the UI thread reads it. */
	struct MapFrame {
		/** Ambisonic order the map was computed at. */
		int order;
		/** AmbiPowerMap::Method it was computed with. */
		int method;
		/** Set when the field was silent, i.e. the map is empty. */
		bool blank;
		/** Set when the values mean a power in volts squared, i.e. when the
		 * method is one of the two beamformers. The subspace methods return a
		 * pseudo-spectrum, which has no level in it at all. */
		bool absolute;
		/** The value the map is normalized by, i.e. the power of its loudest
		 * direction (see `absolute` for what it is in). */
		float peak;
		/** Power of each grid direction, normalized so that the peak is 1
		 * (0 when the map is blank). */
		float value[GRID_SIZE];
	};

	/** Direction of a grid cell, in degrees: azimuth from +180 (rear, on the
	 * left of a map) down to -180, elevation from +90 (top) down to -90. */
	static float gridAzimuth(int azimuthIndex) { return 180.f - 2.f * azimuthIndex; }
	static float gridElevation(int elevationIndex) { return 90.f - 2.f * elevationIndex; }

	AmbiPowerMap();
	~AmbiPowerMap();

	/* --------------------------------------------------------- audio thread */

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

	/** Sets the averaging time of the covariance matrix, in seconds, i.e. how
	 * fast the map follows the sound. */
	void setAveragingTime(float seconds);

	/** Sets the corner frequencies of the band-pass the analysis runs on, in
	 * Hz, either of them 0 for no filter. The same 2nd-order Butterworth
	 * filter is applied to every channel, so the field is not distorted. */
	void setBand(float highpassHz, float lowpassHz);

	/** Clears the covariance matrix and the filters. */
	void reset();

	/** Takes one sample of each of the getNumSH() channels into the covariance
	 * average, and publishes a snapshot of it every 1/60 s.
	 *
	 * @param in MAX_NUM_SH samples, of which the channels above getNumSH() have
	 *           to be zero: they are read, four lanes at a time, and counted in.
	 */
	void process(const float* in);

	/* ------------------------------------------------- map thread, settings */

	/** The method and the number of sources are set from the UI thread and
	 * read by the map thread. */
	void setMethod(int method);
	int getMethod() const { return method.load(std::memory_order_relaxed); }
	void setNumSources(int numSources);
	int getNumSources() const { return numSources.load(std::memory_order_relaxed); }

	/** Computes a map from the latest covariance snapshot and publishes it.
	 * Returns false when there is nothing new to compute. Map thread only. */
	bool update();

	/* ------------------------------------------------------------ UI thread */

	/** The latest map, or NULL when none has been published since the last
	 * call. The pointer stays valid until the next call. UI thread only. */
	const MapFrame* readMap() { return mapBuffer.front(); }

private:
	enum {
		/** Channels of the covariance matrix per SIMD lane, and the lanes a row
		 * of it takes. */
		LANE = 4,
		NUM_LANES = MAX_NUM_SH / LANE,
	};

	/** A snapshot of the covariance matrix, as the map thread reads it. The
	 * matrix is whole and row-major with a fixed stride of MAX_NUM_SH, which is
	 * what lets a row be a whole number of SIMD lanes at any order. */
	struct Covariance {
		int order;
		int numSH;
		float trace;
		float matrix[MAX_NUM_SH * MAX_NUM_SH];
	};

	/** 2nd-order Butterworth section, applied to four channels at a time. Every
	 * channel goes through the same filter, so only the state is per channel. */
	struct Biquad {
		float b0 = 1.f, b1 = 0.f, b2 = 0.f, a1 = 0.f, a2 = 0.f;
		float_4 s1[NUM_LANES] = {};
		float_4 s2[NUM_LANES] = {};

		/** Transposed direct form II, one sample of one lane. */
		float_4 process(int lane, float_4 x) {
			float_4 y = b0 * x + s1[lane];
			s1[lane] = b1 * x - a1 * y + s2[lane];
			s2[lane] = b2 * x - a2 * y;
			return y;
		}
		void clear();
		/** RBJ cookbook low-pass (`highpass` false) or high-pass at `f`, in
		 * cycles per sample, with the Butterworth Q. */
		void setParameters(bool highpass, float f);
	};

	void updateAlpha();
	void updateFilters();

	/* Audio thread. */
	float sampleRate = 48000.f;
	int inputOrder = 1;
	int order = 0;
	int analysisOrder = 1;
	int numSH = 4;
	float averagingTime = 0.1f;
	float highpassHz = 0.f;
	float lowpassHz = 0.f;
	/** Coefficient of the one-pole covariance average. */
	float alpha = 0.f;
	/** The covariance matrix, whole and with the stride of Covariance. */
	float covariance[MAX_NUM_SH * MAX_NUM_SH] = {};
	Biquad highpass;
	Biquad lowpass;
	bool filtering = false;
	int samplesUntilSnapshot = 0;
	int snapshotPeriod = 800;

	/* Map thread. */
	/** The latest snapshot it picked up, kept so that a change of method or of
	 * the number of sources shows at once, even with no audio coming in. */
	Covariance snapshot = {};
	bool haveSnapshot = false;
	int mappedMethod = -1;
	int mappedNumSources = -1;
	/** The covariance matrix of that snapshot, rebuilt whole. */
	std::vector<float> matrix;
	/** Workspace of the methods: the eigenvectors, the diagonally loaded
	 * covariance matrix, the one or two matrices the quadratic forms of the
	 * beamformer maps run on, and a buffer holding either a matrix product or
	 * the vectors a subspace map projects onto. */
	std::vector<float> eigenvectors;
	std::vector<float> loaded;
	std::vector<float> formA;
	std::vector<float> formB;
	std::vector<float> scratch;
	/** The grid steered through those matrices, a block of directions at a
	 * time: the maps are one or two matrix products and a row-wise dot. */
	std::vector<float> blockA;
	std::vector<float> blockB;
	void* eigWork = nullptr;
	void* invWork = nullptr;

	void fillMap(MapFrame& frame, int method, int sources);

	/* Shared. */
	std::atomic<int> method{METHOD_MUSIC};
	std::atomic<int> numSources{1};
	TripleBuffer<Covariance> covarianceBuffer;
	TripleBuffer<MapFrame> mapBuffer;
};


/** N3D spherical harmonics of every direction of the analysis grid, direction
 * by direction: GRID_SIZE rows of MAX_NUM_SH values, so that the values an
 * order reads are the first (N+1)^2 of each row.
 *
 * The table is the same for every module, so it is built once and shared. The
 * overall scale of the harmonics drops out of every map, which is normalized by
 * its own peak, so SAF's 1/nSH is not applied.
 */
const float* powerMapGrid();


} // namespace sp4t
