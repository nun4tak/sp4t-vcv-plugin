# SP4TPowerMap Module

## Description

A sound-field visualiser: a map of where the sound comes from.

The module takes an ambisonic input signal (polyphonic cable) and shows, on a
large screen, how much sound arrives from each direction, as a colour map over
the sphere. It is for visualisation only: the input is passed through
unchanged to the AMB output, so the module can sit inline anywhere in a patch,
and it has no CV output (direction tracking belongs to another module).

Inspired by SPARTA's PowerMap
(https://leomccormack.github.io/sparta-site/docs/plugins/sparta-suite/#powermap)
and built on the same maps, but computed from one broadband covariance matrix
instead of one per frequency band: no filterbank, no frame, no latency, and
very little work on the audio thread. SPARTA's DirASS was considered and
dropped: its beam steering over a dense grid (and up-scaling to order 10) costs
tens of thousands of multiply-adds per sample, too much for a display module.

The map can be shown in three views (projections): Cartesian, Hammer (default)
and three circles (side, top and front views), and computed with one of four
methods:

- PWD (plane-wave decomposition, default): the power of a beam steered in each
  direction, with the max-rE weights of Beams Out rather than SAF's
  hypercardioid. True relative levels, but wide blobs at low orders.
- MVDR (minimum-variance distortionless response): sharper, still a power.
- MUSIC (SAF's own default): a subspace method. Very sharp peaks at the
  source directions, but a pseudo-spectrum, not a power: the height of a peak
  says little about the level of its source.
- Min-Norm: a subspace method like MUSIC, with sharper peaks.

Naming: C++ `SP4TPowerMap`, slug `SP4T-Power-Map`, panel title
"SP4T · POWER MAP".

## Specifications

- Width: 18 HP
- 1 AMB Ambisonic jack input (polyphonic)
- 1 AMB Ambisonic jack output (polyphonic): the input, unchanged
- 1 FREEZE CV jack input (gate or trigger, see FREEZE)
- 1 screen: the map, with a dB colour scale
- 2 displays (`LedDisplayChoice`), each opening its menu when clicked:
  - VIEW: Cartesian, Hammer (default), Circles
  - METHOD: PWD (default), MVDR, MUSIC, Min-Norm
- 2 small knobs:
  - RANGE: the dynamic range shown, from the top of the colour scale down to
    its floor. 10 to 60 dB, default 35 dB (see "Map scale" below)
  - TIME: the averaging time of the covariance matrix, i.e. how fast the map
    follows the sound. 5 ms to 2 s, logarithmic, default 100 ms

  Both intervals are chosen so that the default sits at twelve o'clock: the
  midpoint for RANGE, which is linear, and the geometric mean for TIME, which
  is not. That is what sets the ends -- 10 rather than 6 dB, and 5 rather than
  10 ms.
- 16 LEDs, one per ACN channel of the input, showing its level (the same
  `SP4TSignalLight` and the same peak reading as on the decoders)
- 1 FREEZE button (`SP4TModeButton`): holds the map on screen
- 1 MOM/LATCH switch for the FREEZE button and CV input, default LATCH
- Right-click menu options:
  - view (same list as the VIEW display)
  - method (same list as the METHOD display)
  - order: AUTO (default: the order of the input), 1, 2, 3
  - "Number of sources (MUSIC / min-norm)": the number of sources those two
    assume, 1 (default, as in SAF) to 8, capped at half the number of input
    channels as in SAF. Greyed out with PWD and MVDR
  - high-pass: Off (default), 100 Hz, 200 Hz, 500 Hz
  - low-pass: Off (default), 2 kHz, 4 kHz, 8 kHz
  - scale: Absolute (default, 0 dB = 5 V RMS) or Relative (the peak of the
    map). The subspace methods are relative either way
  - colour map: Inferno (default), Ayu
  - "Show map labels": on (default) / off (direction labels and graticule
    numbers; the graticule itself stays)

### FREEZE

As the buttons of Flip and Mute: the freeze state is the value of the button
param, so it is saved with the patch and the lit cap of the button always
shows it. In the LATCH position, a click or a trigger on the CV input toggles
it; in the MOM position the button is momentary and the map is frozen while
the button is held or the gate is high. The CV sets the state of the button, as
a click does.

While frozen, the screen keeps the last map. The analysis carries on in the
background, so unfreezing shows the current sound field at once, with no
catching up. RANGE, the view and the colour map still apply to the frozen map
(it is kept in its normalised, linear form, not as an image).

## Panel design

The design of the panel is done in the SP4TPowerMap SVG files (prototype:
`res/proto/SP4TPowerMapTest01.svg`). 18 HP = 91.44 mm.

- The screen takes the whole width (88.0 x 64.5 mm at (1.728, 11.5) mm).
- Below it, on the left, the VIEW and METHOD displays, stacked; to their right
  RANGE, TIME and FREEZE, then the channel LEDs.
- Everything right of the displays hangs from two lines: the labels (RANGE,
  TIME, FREEZE and the three LED column numbers) share the baseline of the
  VIEW label, y = 81.034 mm, and the two knobs and the FREEZE button share
  y = 87.846 mm. RANGE, TIME and FREEZE are 14 mm apart (x = 39.9, 53.9 and
  67.9 mm), with 8 mm between the FREEZE button and the LEDs and 5 mm between
  the METHOD display and the RANGE knob.
- The channel LEDs are three columns under the right end of the screen, one
  per order (4, 5 and 7 LEDs), the channels running down each: columns 3.5 mm
  apart at x = 79.145, 82.645 and 86.145 mm, and LEDs 3 mm apart from
  y = 83.7 mm, so that the longest column stops just above the bottom row.
  The last column is short of the right margin of the screen, which it was
  flush with until 2026-12-05: a dot that small sitting 1.7 mm from the edge
  of the panel reads as crowding it, so the whole group moved 3 mm left. Each column carries its
  order number above it, centred, at the font size of the order switch labels
  (2.9 px).
- The bottom row (jack labels at y = 107.4 mm, jacks at y = 114 mm, as in the
  other modules): the AMB input and the AMB output right next to it on a
  darker block (as on Mix3). The FREEZE CV input is not on that row: it sits
  at y = 108.969 mm, at the bottom of its own column.
- The whole FREEZE column stands on one vertical axis (x = 67.9 mm): the label
  and the button on the two lines above, the MOM/LATCH switch below them
  (y = 97.703 mm) and the CV jack below them (y = 108.969 mm), with a thin
  line joining the button to that jack (the switch sits on it), clearing both
  by 0.6 mm.

Positions, in mm (centres for the components; label baselines), taken from the
prototype panel, which is the one that decides:

| Item | Position |
|------|----------|
| screen | x 1.728, y 11.5, 87.984 x 64.5 |
| VIEW label / display | label (16.728, 81.034); display x 1.728, y 82.034, 30.0 x 6.0 |
| METHOD label / display | label (16.728, 92.0); display x 1.728, y 93.0, 30.0 x 6.0 |
| RANGE / TIME labels | (45.477, 86.215) / (59.659, 86.215) |
| RANGE / TIME knobs | (45.478, 91.623) / (59.66, 91.623), `SP4TRoundSmallKnob`, arcs r 3.85 |
| FREEZE label / button | (79.404, 92.0) / (79.404, 96.0), `SP4TModeButton` |
| MOM/LATCH switch | (79.404, 104.316), `SP4TSwitchTwo`; labels right-aligned at x 76.485, y 103.67 (MOM) and 106.82 (LATCH), 2.469 px font, as on Flip |
| FREEZE CV input | (79.404, 114.0) |
| AMB input | (10.065, 114.0), label (10.065, 107.4) |
| AMB output | (22.065, 114.0), label (22.065, 107.4), on a block x 17.041, y 102.6, 10.048 x 18.7 |

Both AMB jacks use `SP4TAmbiPort`; the FREEZE input is a plain PJ301M.

### Screen

Screen colours and fonts as the other screens (`ScreenStyle.hpp`). The
content is designed for the size above and scales uniformly with it, as
`AmbisonicDisplay` does. Directions follow the conventions of the plugin:
x to the front, y to the left, z to the top; azimuth positive to the left.

Every view has the dB colour scale at the bottom of the screen, centred,
about 40 mm wide, labelled "-RANGE" at its left end and "0 dB" at its right
end.

The map is drawn with the screen's background showing through below the
floor (Ayu colour map) or in the darkest colour of the map, which is almost
the screen colour (Inferno).

#### Cartesian

Azimuth on the horizontal axis from 180 (left edge) to -180 (right edge),
front in the centre; elevation from 90 (top) to -90 (bottom). 2:1, filling the
width minus room for the elevation numbers on the left. Graticule every 30
degrees, the equator and the front meridian a bit brighter. Elevation numbers
(60, 30, -30, -60) on the left. On the equator: REAR, LEFT, FRONT, RIGHT, REAR
just above it at azimuths 180, 90, 0, -90 and -180, with their azimuths just
below; TOP above the plot, BOTTOM below it, both centred.

#### Hammer

Equal-area Hammer projection, front in the centre, left on the left. 2:1,
filling the width. Graticule every 30 degrees, outline brighter. Labels as in
the Cartesian view: REAR, LEFT, FRONT, RIGHT, REAR above the equator with their
azimuths below it (the two REAR labels inside the ends of the equator),
elevation numbers along the front meridian, TOP above the north pole and
BOTTOM below the south pole.

#### Circles

Three circles in a row, as on the Voyage Audio Spatial Mic Converter but
without the head: from left to right,

- SIDE (XZ): seen from the right of the listener, front on the right, top up
- TOP (XY): seen from above, front up, left on the left; larger than the
  other two
- FRONT (YZ): seen from behind the listener, left on the left, top up

Each circle is an orthographic projection along its axis, which folds two
hemispheres onto one disc: each point shows the maximum of the map along its
line of sight, so no source is ever hidden.

Each circle is drawn as the XY half of the XY/Z projections of
`AmbisonicDisplay` is, i.e. as the encoders and Beams Out draw theirs: one dim
parallel (at 45 degrees from the plane of the view, the one that projection
has) and the two axes of the view as diameters, each with an arrow at its
positive end and its name just outside the rim -- X and Z for the side view, X and Y for the top one, Y and Z
for the front one. Those diameters are also the cross over the disc.

The circles carry no name of their own for now: the axis arrows already say
which view each one is, and how best to label or illustrate them is still open.

No direction words or letters on the rims either: they were tried on
semi-transparent blocks, with a fade so that they would not sit over a peak,
and the axis arrows say the same thing without anything covering the map. The
ring of ticks the top circle had goes with them -- nothing else on the screens
of the plugin has one.

Radii about 10 mm (side, front) and 15 mm (top), i.e. what is left once every
rim has room outside it for its axis names: those point right out of the side
view and left out of the other two, so three names wide of room comes off the
width. The circles are centred vertically above the colour scale and spread
evenly across it.

### VIEW and METHOD displays

Show the selected value only, in capitals: CARTESIAN, HAMMER, CIRCLES; PWD,
MVDR, MUSIC, MIN-NORM.

### No signal

- No input cable: the screen shows the graticule and labels of the view, and
  nothing else (2026-12-05; it used to say "NO INPUT" in the centre, which
  says no more than the empty graticule does).
- Fewer than 4 channels: "NOT AMBISONIC".
- Silence (trace of the covariance matrix below about -100 dB re 5 V): the
  map is blank (all below the floor), as SAF does.
- Module browser: the graticule and labels of the default view, no map.

## Implementation

### Parameters

The VIEW and METHOD displays and the menu settings that change the analysis
are parameters with no panel widget, as the ORDER and PATTERN displays of
Beams Out, whose `ParamChoice` display widget and `appendParamMenu()` moved to
`src/ParamChoice.hpp` to be shared: saved with the patch and the `.vcvm` presets, reset by
"Initialize" and undoable (every edit goes through a `history::ParamChange`).
Disable randomization on them (`randomizeEnabled = false`), and on RANGE,
TIME and FREEZE as well: "Randomize" must not freeze the screen or blank it.

The scale, the colour map and the labels on/off are display preferences, saved
in `dataToJson()` / `dataFromJson()`.

Enum order (do not change it once released):

- params: VIEW_PARAM, METHOD_PARAM, RANGE_PARAM, TIME_PARAM,
  FREEZE_BUTTON_PARAM, FREEZE_MODE_SWITCH_PARAM, ORDER_PARAM, SOURCES_PARAM,
  HIGHPASS_PARAM, LOWPASS_PARAM
- inputs: AMBI_INPUT, FREEZE_CV_INPUT
- outputs: AMBI_OUTPUT
- lights: CH1_LED_LIGHT ... CH16_LED_LIGHT (the freeze state is the lit cap of
  the button, not a light of its own)

`configBypass(AMBI_INPUT, AMBI_OUTPUT)`. The AMB output always carries the
input channels unchanged (same channel count, no latency), whatever the
settings, frozen or not.

### Analysis

A small reusable kernel, `sp4t::AmbiPowerMap` (`src/AmbiPowerMap.hpp/.cpp`),
with the same structure as the other kernels: setters, no allocation after
construction on the audio side. The band-pass is a Butterworth biquad of its
own rather than `dsp::TBiquadFilter`, which has no four-channel form. Unlike
the other kernels it is not free of Rack, since it uses `rack::simd::float_4`,
but that header is header-only and links nothing: a scratch test against SAF
needs the SDK's `include` and `dep/include` on its include path and still no
libRack.

Both handoffs go through the same wait-free `TripleBuffer<T>`: the writer always
picks a slot that is neither the one it published last nor the one the reader
announced it is holding, which with three slots always exists. The reader gets a
pointer into the slot and copies nothing.

On the audio thread, per sample:

1. Take the first (N+1)^2 input channels, N the analysis order (AUTO: the
   order of the input; a fixed ORDER above the input order is clamped to it,
   there is nothing to analyse above it). Convert SN3D to N3D (multiply the
   channels of order n by sqrt(2n+1)), so that the steering vectors below are
   plain N3D harmonics, as in SAF.
2. If enabled, high-pass and low-pass the channels (2nd-order Butterworth, the
   same filter on every channel so that the field is not distorted).
3. Update the covariance matrix C with a one-pole average of time constant
   TIME: C += a (x x^T - C).

All of that runs on `rack::simd::float_4`, four channels to a lane: the input
and the two filter sections at step 1 and 2, and a whole row of C at step 3.
The matrix is kept whole and row-major with a fixed stride of MAX_NUM_SH rather
than as a packed upper triangle. The triangle halves the arithmetic -- 136
values against 256 at order 3 -- but it has no row of a fixed width to hand to
the lanes, and four at a time more than pays for the work done twice. The fixed
stride is also what lets the lanes run past the order of the analysis into
channels the caller leaves at zero, so there is no tail to handle: hence the
contract that `process()` is given MAX_NUM_SH samples with the unused ones
zero, which is what the module's own `in` buffer is.

Measured on an M-series core, at order 3 and 48 kHz: 0.11% of a core with the
filters off and 0.19% with both on, against 0.3% before the lanes.

Every 1/60 s, publish a copy of C (and the order) to the map thread through a
lock-free triple buffer: the audio thread never waits.

On a map thread owned by the module (started in the constructor, stopped in
the destructor, sleeping on a condition variable between snapshots), for
each new snapshot, while the module's widget has been drawn in the last
second (an atomic timestamp the widget sets: no work when the module is
off-screen):

- Grid: equirectangular, 2 degrees (181 azimuths x 91 elevations, both edges
  included), with the N3D harmonics of every grid direction precomputed once
  for order 3 (lower orders use the first (N+1)^2 of each row). `getRSH()`
  rather than `getRSH_recur()`: this is an initialisation stage, which is what
  SAF recommends the slower and more precise of the two for. The table is the
  same for every module, so it is built once and shared. SAF's 1/nSH scale of
  the steering vectors is not applied: it drops out of every map, which is
  normalized by its own peak.
- PWD: the power of a max-rE beam steered at d, and not the hypercardioid of
  SAF's `generatePWDmap()`: the squared side lobes of a hypercardioid leave a
  ghost of a loud source on the far side of the map, which max-rE all but
  removes, at the price of a wider main lobe. A beam of per-order weights g_n
  reads an N3D channel of order n through g_n / (2n+1), so the beam is the
  diagonal matrix of those factors applied on both sides of C, and each
  direction is the same quadratic form as before: p(d) = y(d)^T (A C A) y(d).
  The weights come from `beamWeights()` of `AmbiBeamformer`, so Beams Out and
  this module cannot drift apart; they sum to one, i.e. unity gain in the look
  direction, which is what the absolute scale rests on.
- MVDR: SAF's map is the output power of the MVDR beamformer and not
  1 / (y^T B y): with B the inverse of the diagonally loaded C and the weights
  w = B y / (y^T B y), `generateMVDRmap()` returns w^T C w, i.e.
  p(d) = (y^T B C B y) / (y^T B y)^2. B and B C B are computed once per map, so
  this is two quadratic forms per direction. The loading is SAF's,
  r = 8 x trace(C) / nSH, the regularisation powermap passes in.
- MUSIC: eigenvectors of C (`utility_sseig()`, sorted descending, workspace
  preallocated); with Vn the eigenvectors of the nSH - K smallest eigenvalues
  (K the number of sources), p(d) = 1 / ||Vn^T y(d)||^2, as
  `generateMUSICmap()`.
- Min-Norm: as `generateMinNormMap()`, i.e. the noise subspace collapsed onto
  the one vector Un = Pn e0 / (Pn)00 (Pn the noise projector) and
  p(d) = 1 / (Un . y(d))^2. SAF takes the eigenvectors of `utility_ceig()`,
  which returns them in no particular order although the truncation that
  follows assumes one; the descending sort of MUSIC is used here for both.
- The two subspace maps are *not* written as the single quadratic form
  y^T (Vn Vn^T) y they are equal to on paper. Near a peak the projections very
  nearly cancel, and summing the nSH^2 terms of the form instead of squaring
  the nSH terms of each projection loses the whole value to rounding: in the
  test below that cost min-norm 9 dB.
- If trace(C) is below the silence threshold, the map is blank.

Checked against SAF (scratch `main()` linked against `build/libsaf.a`, a scene
of two sources and a diffuse field at order 3, the same covariance matrix with
a zero imaginary part and the same steering vectors): PWD, MVDR and MUSIC agree
with `generatePWDmap()`, `generateMVDRmap()` and `generateMUSICmap()` to within
0.0007 dB over the whole grid -- PWD against `generatePWDmap()` given the
max-rE weighted steering vectors, since that function is only ever y^T C y of
whatever it is handed. Min-norm does not, by up to 9 dB near the peak,
where `generateMinNormMap()` is the one losing precision: a double-precision
reference agrees with the kernel to 0.0007 dB.

C is real (broadband, real signals), so these are the real-valued versions of
SAF's maps, which take complex matrices for the per-band case. Implement them
directly on the real C rather than converting to complex for SAF's functions;
use SAF's functions in a test to check the maps against them (C with zero
imaginary part).

Every map is the grid of steering vectors multiplied by those matrices and then
one dot product per direction, so the bulk of it goes to BLAS (`cblas_sgemm`,
through whichever back end SAF was configured against) rather than to a loop of
our own. It runs a block of 1024 directions at a time: the block's steering
vectors and its product go through the cache together, which one product over
all 16,471 directions does not. Min-norm projects onto a single vector and gets
`cblas_sgemv` instead -- a matrix product of one column is mostly call
overhead, and measured slower than the scalar loop it replaced.

Work per map at order 3, measured on an M-series core:

| | before BLAS | with BLAS |
|---|---|---|
| PWD | 1.01 ms | 0.19 ms |
| MVDR | 1.42 ms | 0.36 ms |
| MUSIC | 0.49 ms | 0.21 ms |
| Min-Norm | 0.05 ms | 0.06 ms |

i.e. at most 2.2% of one core at 60 maps per second, against 8.5% before, and
only while the screen is being drawn. If it ever matters, dropping to 30 maps
per second halves it again.

The map is normalised by its maximum (0 dB at the peak) and published, in
linear form, to the widget (lock-free double buffer). SAF's min-max
normalisation is not used: subtracting the minimum makes it 0, i.e. minus
infinity in dB, and RANGE already sets the floor.

### Map scale (RANGE)

The colour of a direction is t = 1 + 10 log10(p / p_ref) / RANGE, clamped to
[0, 1], with p_ref either a fixed 25 V^2 (5 V RMS, the reference the meters of
the plugin use) or the peak of the map itself.

Absolute is the default, so that a quiet field reads as a quiet field: a
relative scale answers a change of level with no change at all on screen, which
reads as a module that is not working. It is only meaningful for the two
beamformer maps, which are powers: the kernel folds SAF's 1/nSH into the PWD
matrix so that its beam is unity-gain on its own axis, and MVDR already carries
the scale of its own distortionless constraint. The peak of either map is then
the mean square a virtual microphone pointed that way would pick up; measured
on a single 5 V sine source, both land within 0.03 dB of 12.5 V^2 at every
order. A subspace map is a pseudo-spectrum and stays relative whatever the
setting, which the right end of the colour scale says: "0 dB" when the fixed
reference is in force, "PEAK" otherwise.

The two families want opposite ends of the knob, measured over the whole grid
with one and with two panned sources:

| Fraction of the sphere within 12 dB of the peak | order 1 | order 2 | order 3 |
|---|---|---|---|
| PWD (max-rE), two sources | 90% | 45% | 26% |
| MVDR, two sources | 78% | 27% | 11% |
| MUSIC / Min-Norm, two sources | < 0.1% | < 0.1% | < 0.1% |

So on the relative scale a wide range leaves a beamformer map in the top of the
colour scale everywhere -- bright, flat and apparently insensitive to the
signal -- while a narrow one leaves a subspace map almost empty: PWD wants
about 12 dB there and the subspace maps 36 to 48, and the manual says so. The
default of 35 dB is for the absolute scale instead, where the question is not
the spread of the map but how far below full scale the screen should still show
something. SAF's "log" variants of MUSIC and Min-Norm are not offered: the
dB scale already does what they do.

### Display widget

`sp4t::PowerMapDisplay` (`src/PowerMapDisplay.hpp/.cpp`), drawn in the light
layer (layer 1), so that the map stays visible when the room is dark, as the
other screens.

- The map is drawn as an RGBA image (`nvgCreateImageRGBA()` /
  `nvgUpdateImage()`, linear filtering) at a fixed resolution of about
  4 px/mm, refilled whenever a new map arrives or RANGE, the colour map or the
  view changes. The image is created in `drawLayer()` (it needs the NanoVG
  context) and deleted on context change (`onContextDestroy`) and in the
  destructor.
- For each view, a lookup table from image pixels to grid cells (cell index
  and bilinear weights; two of them for the circles, one per hemisphere) is
  built once, when the view or the size changes. Filling the image is then a
  few multiply-adds and a colour-map lookup per pixel.
- Graticules, outlines, labels and the colour scale are drawn as vectors over
  the image.
- The projection code is shared with `AmbisonicDisplay`: the Hammer forward and
  inverse projections and the cartesian mapping live in
  `src/SphericalProjections.hpp`, next to `SphericalCoordinates.hpp`, so that
  both screens agree on the conventions. Both work in plane coordinates (u to
  the right of the screen, v upward, each within [-1, 1] over the sphere), which
  a plot turns into pixels with its own half-extents.

### Colour maps

256-entry lookup tables (RGBA):

- Inferno (default, matplotlib's, CC0): perceptually uniform. It starts from a
  near-black which is almost the screen colour (about 6 CIELAB units from
  #0D1017), so it is drawn opaque. Generate the table once from matplotlib and
  keep it in the source.
- Ayu: a ramp from transparent (the screen shows through) through dark blue
  (#143A5A, 0.8 alpha) at 0.20, blue #39BAE6 at 0.45, green #AAD94C at 0.68,
  orange #FFB454 at 0.85, to red #F07178 at 1.0, linear between those stops.
  It is not perceptually uniform: most of a MUSIC map shows in blue, and only
  the centres of the peaks reach the warm colours.

Among matplotlib's viridis, plasma, magma and inferno, magma and inferno are
the closest to the Ayu palette (mean distance of the Ayu accent colours to the
map, in CIELAB), and the only ones whose floor blends into the screen. Only
inferno is offered: magma was tried alongside it and the two are near enough
alike on this screen that having both is a choice without a difference.

### Things worth stating in the module documentation

- The map shows directions, not distances, like ambisonics itself.
- The sharpness of the map depends on the order of the input: at order 1
  every method is blurry, and PWD shows little more than the main direction.
- On the relative scale, and always with the subspace methods, how much of the
  map lights up is RANGE and not level: the map is normalized to its own peak,
  so a quiet field looks exactly like a loud one.
- MUSIC and Min-Norm assume a number of sources (menu): with too few, a
  source can vanish from the map; with too many, spurious peaks appear. Their
  peaks show where sources are, not how loud they are: use PWD or MVDR for
  levels.
- The analysis is broadband: sources that play the same signal (e.g. a sound
  and its reflections, or the two channels of a mono source panned to two
  places) are seen as one by MVDR, MUSIC and Min-Norm, which can then put the
  peak between them. The high-pass and low-pass filters restrict the analysis
  to a frequency range, e.g. to keep low-frequency rumble out of the map.
