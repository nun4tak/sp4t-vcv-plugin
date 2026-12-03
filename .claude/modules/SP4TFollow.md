# SP4TFollow Module

## Description

Ambisonic direction follower: where is the sound coming from?

The module takes an ambisonic input signal (polyphonic cable), estimates the
direction the strongest sound arrives from -- its direction of arrival, or DoA
-- and outputs it as CV, both in spherical (azimuth, elevation) and cartesian
(x, y, z) coordinates, along with a D/T output saying how focused the sound
field is around that direction (the D/T output: see Intensity). A SLEW control
sets how quickly the outputs follow a change of direction, with a linear or exponential response. It is the
direction tracking that POWER MAP deliberately leaves out.

Naming: C++ `SP4TFollow`, slug `SP4T-Follow`, panel title "SP4T · FOLLOW".

### Direction of arrival (DoA)

The direction of arrival is the direction a sound comes from, as seen from the
listening point. The estimate used here is the one of SAF's `sldoa` example
(spatially localised active-intensity DoA), without its time-frequency
transform:

- In first order (FOA), the sound field is analysed as a whole: the DoA is
  the direction of the (pseudo-)intensity vector, i.e. the product of the
  omnidirectional channel with the three dipoles, averaged over time. For a
  single source this is its direction exactly. With several sources playing at
  once, first order cannot tell them apart: the result is their energy-weighted
  mean direction, which can point between two sources, where there is nothing.
- In higher order (HOA), the sphere is first split into sectors by
  beamforming, and an intensity vector is computed within each sector. The
  output follows the sector with the most energy, i.e. the loudest region of
  the sound field, and the direction within that sector is still its
  continuous intensity DoA, not the centre of the sector. The higher the order,
  the more and the narrower the sectors (4 at order 2, 9 at order 3), and the
  better two simultaneous sources are separated.

So the same module averages at FOA and picks the maximum at HOA. There is no
switch between the two behaviours; the ORDER menu item can force the analysis
down to order 1 to get the average with an HOA input.

### Intensity (the D/T output)

The length of the intensity vector relative to the energy of the same sector,
between 0 and 1: 1 for a single plane wave (all the energy of the sector comes
from the one direction), towards 0 for a diffuse field or for sources that
balance each other out. It is 1 minus the diffuseness of DirAC-style analysis,
and says how much the direction outputs can be trusted.

It is the jack of this module that behaves like the output of an envelope
follower, and it is shaped to match (2026-12-01): faded out over the last
10 dB of level above the silence floor rather than gated at it, so that a
source dying away takes it down with it instead of stepping at the threshold,
and slew-limited on the way out of the module to its full scale in 5 ms, so
that neither the input jack going nor a change of winning sector can step it.
The direction has no such treatment: a direction has nothing to fade to.

### Outputs on the sphere

The direction outputs are always a unit vector: pure ambisonics knows
directions, not distances, and the plugin stays on the sphere. How focused the
field is goes to the separate D/T output rather than shortening the vector.

## Specifications

- Width: 8 HP
- 1 AMB Ambisonic jack input (polyphonic). No AMB output (no thru).
- 1 screen
- SLEW group:
  - 1 large knob SLEW: the reaction time, 1 ms to 10 s, logarithmic, default
    100 ms (at twelve o'clock)
  - 1 CV jack input SLEW (bipolar), no attenuverter (fixed scale, see SLEW)
  - 1 switch: slew mode, top LIN, bottom EXP, default LIN (asked for on
    2026-12-01, against the EXP this document first specified). Shown on the
    panel by two icons, no text (see Panel design)
- FREEZE group (asked for on 2026-12-01, in the place of the two filter
  knobs, which moved to the menu):
  - 1 CV jack input FREEZE (gate/trigger), no label on the panel
  - 1 button FREEZE, labelled, linked to its jack by a thin line as on POWER
    MAP
- the two filters of the analysis (see Filters), as sliders in the right-click
  menu rather than knobs: there is no room left on the panel, and they are set
  once for a source rather than played
  - LP: low-pass cutoff, 1 kHz to 20 kHz, logarithmic, Off at full right
    (default Off)
  - HP: high-pass cutoff, Off at full left (default Off), then 20 Hz to
    2 kHz, logarithmic
- 6 CV jack outputs:
  - X, Y, Z: the unit vector of the direction, +/-5 V
  - AZ: azimuth, +/-180 degrees on +/-5 V (36 degrees per volt)
  - ELEV: elevation, +/-90 degrees on +/-5 V (18 degrees per volt)
  - D/T: the intensity below, 0 to 10 V (unipolar). Named INT while this
    document was first written; D/T (direct-to-total energy ratio) is what the
    panel says, since what the jack is for is saying how much of the energy
    comes from the one direction, not carrying an intensity vector.
- Right-click menu:
  - order: AUTO (default: the order of the input), 1, 2, 3
  - analysis time: 10, 20 (default), 50, 100 ms (see Analysis)
  - freeze button and CV: momentary (gate) or latching (trigger, the default).
    POWER MAP puts this on a MOM/LATCH switch beside its button; there is no
    room for one here, and latching is what a freeze wants to be by default,
    so the menu carries the choice instead (decided 2026-12-01)
  - analysis band: the HP and LP above, as sliders

Directions follow the conventions of the plugin: x to the front, y to the
left, z to the top; azimuth anticlockwise from the front (positive to the
left), elevation positive upward. AZ and ELEV use the same volts per degree as
the angle CV inputs of ROTATE, so AZ can be patched straight into ROTATE's YAW
CV.

### SLEW

The SLEW time T is the knob plus the CV, in the knob's normalized range
v in [0, 1], T = 1 ms x 10^(4 v): the CV adds CV / 10 to v before clamping,
i.e. two decades per 5 V, so that a +/-5 V CV sweeps the whole range from the
default position. There is no attenuverter: attenuate upstream if needed.

- LIN: the direction moves at a constant angular speed along the great circle
  towards the target, T being the time a half turn (180 degrees) takes.
- EXP: the direction closes a fixed fraction of the remaining angle per unit
  of time, T being the time constant: after T, 63% of the way is covered.

The analysis time (menu) is the floor of the reaction time: with SLEW at its
minimum, the outputs follow the analysis directly.

### Filters

The analysis is broadband, so whatever is loudest over the whole spectrum
wins. LP and HP restrict it to a band: a high-pass keeps rumble and boomy low
end (which also carries little directional information) from pulling the
direction, a low-pass ignores hiss and air, and the two together aim the
follower at one kind of sound, e.g. a voice or a hi-hat. The same filters are
applied to every channel, so the field is not distorted.

Each has its "Off" at an end stop (HP full left, LP full right), so the
default position of both is no filtering. The slider shows "Off" there and the
cutoff in Hz elsewhere, as the tooltip did while they were knobs.

## Panel design

The design of the panel is done in the SP4TFollow SVG files (prototype:
`res/proto/SP4TFollowTest01.svg`, which is the one that decides; the positions
below were taken from it and may have moved since). 8 HP = 40.64 mm.

Everything stands on the three columns of ROTATE (x 8.756, 20.32, 31.884),
in four rows:

- The screen at the top, the same size and position as ROTATE's.
- The SLEW row, level with ROTATE's angle knobs (same label baseline and
  knob centre): the SLEW CV input on the left, the SLEW knob in the centre, the
  mode switch on the right with its icons to its right.
- The input and freeze row: the AMB input, then the FREEZE CV input and the
  FREEZE button, all three centres on one line and the two labels (AMB, and
  FREEZE over the button) on the baseline of the row. The CV input carries no
  label of its own: the thin line joining it to the button, clear of both by
  0.6 mm as on POWER MAP, says what it belongs to.
- The six outputs on one darker block across the width, on two rows: the
  cartesian X, Y, Z on top, the spherical AZ, ELEV, D/T at the bottom, D/T
  standing where the radius would in spherical coordinates.

| Item | Position (mm) |
|------|---------------|
| screen | x 1.728, y 11.5, 37.294 x 34.039 |
| SLEW label / knob | (20.32, 51.575) / (20.32, 58.9), `SP4TRoundLargeKnob` |
| SLEW CV input | (8.756, 58.9), PJ301M |
| slew mode switch | (31.884, 58.9), `SP4TSwitchTwo` |
| AMB label / input | (8.756, 71.344) / (8.756, 77.944), `SP4TAmbiPort` |
| FREEZE CV input | (20.32, 77.944), PJ301M, no label |
| FREEZE label / button | (31.884, 71.344) / (31.884, 77.944), `SP4TButton` |
| freeze line | y 77.944, x 24.933 to 28.638 |
| output block | x 3.732, y 84.59, 33.176 x 36.693 |
| X, Y, Z outputs | x 8.756, 20.32, 31.884; y 96.9 (labels 90.3), PJ301M |
| AZ, ELEV, D/T outputs | x 8.756, 20.32, 31.884; y 114.0 (labels 107.4), PJ301M |

### Slew mode icons

Instead of LIN/EXP labels, two small line icons to the right of the switch
(at the gap FLIP leaves between its switch and crossfade icons), one level with
each position, drawn in the label colour. Both plot the angle left to travel
against time, i.e. falling to zero (2026-12-04, against the rising curves this
document first specified, which plotted the distance covered: drawn that way up
the EXP curve reads as a logarithm, and the switch looks mislabelled):

- top, LIN: a straight fall, constant angular speed
- bottom, EXP: e^(-t), the angle that decays exponentially -- steep at first,
  flattening out as the target is reached.

The EXP icon is deliberately not the convex "exponential" curve found on many
panels: that one describes shaping a value (out = e^t), whereas the
exponential mode here is an exponential *decay of the remaining distance*
(like an RC filter, and like the SDK's `ExponentialFilter`), whose plot rises
fast and then levels off. The icon shows what the module does.

### Screen

Same camera, stroke settings and scaling as ROTATE's screen
(`RotationDisplay`): the x, y, z axes of the field in grey with their names,
and, in the Ayu green of the beams of BEAMS OUT (`BEAM_COLOR`, asked for on
2026-12-01 in place of the orange this document first specified: the two
screens are laid out identically, so the colour is what tells FOLLOW from
ROTATE at a glance):

- the followed direction (slewed), as an arrow from the origin to the unit
  sphere (a single arrow, not a diameter as the axes are), without a name;
- the raw estimate (before the slew), as the same arrow in the same hue taken
  most of the way to the grey of the axes (about 60% alpha), so that the
  bright one can be seen chasing it. A fainter green at full saturation reads
  as a second direction of its own, which is why it is desaturated and not
  merely dimmed. A dot at the
  point where the raw direction meets the sphere was tried first and read
  poorly: two arrows compare directly, and the dim one disappears under the
  bright one once the slew has caught up.

An arrow pointing at the camera collapses to a dot, as the axes do on ROTATE.

States:

- No input cable: the axes and the bright arrow, which travels home to the
  front (see Outputs), and no dim arrow, nothing being analysed (asked for on
  2026-12-01, against the "axes only" this document first specified: the
  bright arrow is where the outputs point, which holds with no input as well,
  and hiding it would hide the journey home).
- Silence (see Analysis): the bright arrow stays at the direction held; the
  dim one is hidden.
- Module browser: the axes and one arrow at a fixed illustrative direction
  (e.g. azimuth 30, elevation 20 degrees), no dim arrow.

## Implementation

### Parameters and enums

Enum order (do not change it once released):

- params: SLEW_PARAM, SLEW_MODE_PARAM, LOWPASS_PARAM, HIGHPASS_PARAM,
  ORDER_PARAM, ANALYSIS_TIME_PARAM, FREEZE_BUTTON_PARAM, FREEZE_MODE_PARAM
  (the last two appended on 2026-12-01 rather than slotted in beside the
  filters, which keeps the indices of the patches already made)
- inputs: AMBI_INPUT, SLEW_CV_INPUT, FREEZE_CV_INPUT
- outputs: X_OUTPUT, Y_OUTPUT, Z_OUTPUT, AZIMUTH_OUTPUT, ELEVATION_OUTPUT,
  DT_OUTPUT
- lights: none

The component ids of the prototype panel match these names (`slew-param`,
`slew-mode-param`, `lowpass-param`, `highpass-param`, `ambi-input`,
`slew-cv-input`, `x-output` ... `dt-output`).

- `configParam(SLEW_PARAM, 0.f, 1.f, 0.5f, "Slew time", " s", 10000.f,
  0.001f)` (displays 1 ms to 10 s)
- FREEZE_BUTTON_PARAM and FREEZE_MODE_PARAM as on POWER MAP: the button holds
  the state, so it is saved with the patch and the lit cap shows it, and the
  CV sets that state as a click does (`SP4TModeButton` with `modeParamId`)
- `configSwitch(SLEW_MODE_PARAM, 0.f, 1.f, 1.f, "Slew response", {"Linear",
  "Exponential"})`
- LOWPASS_PARAM and HIGHPASS_PARAM: 0 to 1, with a small `ParamQuantity`
  subclass that displays "Off" at the end stop and the cutoff in Hz
  elsewhere (and parses a typed frequency back). LP: f = 1 kHz x 20^v below
  v = 1, Off at v = 1 (default 1). HP: Off at v = 0 (default 0), above it
  f = 20 Hz x 100^v. The cutoff is clamped below about 0.45 x the sample
  rate (20 kHz is above that at 44.1 kHz).

The menu settings (order, analysis time) are parameters with no panel widget,
as the ORDER setting of POWER MAP (`src/ParamChoice.hpp`, `appendParamMenu()`):
saved with the patch, reset by "Initialize", undoable. Randomization is
disabled on them, and on LP and HP.

No `configBypass()`: there is no AMB output. Bypassed, the outputs are
whatever Rack does for a bypassed module with no route (0 V).

The outputs are monophonic (one channel each).

### Analysis kernel

A reusable kernel `sp4t::AmbiDirectionTracker`
(`src/AmbiDirectionTracker.hpp/.cpp`), with the structure of the other
kernels: setters, no allocation after construction on the audio side, and
`process(const float* in)` given MAX_NUM_SH samples, the unused ones zero (the
module's zero-initialised `in` buffer, see CLAUDE.md). Like `AmbiPowerMap` it
may use `rack::simd::float_4` (header-only).

Setup, at construction, for each analysis order N = 1, 2, 3 (so changing the
order is picking a table, with no allocation and no SAF call on the audio
thread):

- K = N^2 sectors (`ORDER2NUMSECTORS` of `sldoa`), directions from SAF's
  `__HANDLES_SphCovering_dirs_deg[K - 1]`.
- For N >= 2, the sector beamforming matrix from SAF's
  `computeVelCoeffsMtx(N - 1)` and `computeSectorCoeffsEP(N - 1, ...,
  SECTOR_PATTERN_MAXRE, ...)`: per sector, one pattern of order N - 1 and three
  "velocity" dipoles of order N (the pattern times x, y, z), i.e. a
  4K x (N + 1)^2 real matrix applied to N3D input. The `sldoa` example builds
  its sector patterns differently (VBAP-tapered patterns fitted on a grid);
  the library function is used here and checked against the example in the
  test below. Check also, in that test, the row layout of the output of
  `computeSectorCoeffsEP` and the channel order of the three dipoles (ACN, i.e.
  y, z, x, in `sldoa`).
- For N = 1, no matrix: the single sector is the input itself (W and the three
  dipoles), as in `sldoa`.

SECTOR_PATTERN_MAXRE it is: with two sources 6 dB apart the three patterns
separate them within a degree or two of each other (MAXRE and PWD trade places
depending on the geometry, CARDIOID is slightly the worst of the three, and
none of them ever follows the quieter source), so max-rE is kept for agreeing
with the weights Beams Out and Power Map's PWD map already use.

Per sample:

1. Take the first (N + 1)^2 input channels, N the analysis order (AUTO: the
   order of the input, given by its channel count; a fixed ORDER above it is
   clamped to it). Convert SN3D to N3D (channels of order n times
   sqrt(2n + 1)).
2. Unless Off, high-pass and low-pass all channels with the same filters
   (2nd-order Butterworth). Reuse POWER MAP's biquad on `float_4` (move it out
   of `AmbiPowerMap` into a small shared header if needed). The coefficients
   follow the knobs at control rate; a filter switched from Off to on starts
   from a cleared state, which is harmless here since the filtered signal only
   feeds the averages, never an output.
3. Beamform the 4K sector signals (order 3: 36 beams of 16 channels, 576
   multiply-adds). No N3D-to-SN3D scaling of the dipoles here, contrary to
   what `sldoa` does to its own: the velocity rows of `computeSectorCoeffsEP`
   already evaluate to the sector pattern times the plain x, y or z (measured,
   exactly 1.0 at every sector direction at orders 2 and 3), so a plane wave
   gives an intensity equal to its energy as they stand. `sldoa` needs the
   1/sqrt(3) because its sector coefficients are a pseudo-inverse fit against
   N3D dipoles instead. The 1/sqrt(3) does apply at order 1, where the dipoles
   are the input's own channels.
4. Per sector k, with s0 the sector pattern and (sx, sy, sz) its dipoles,
   update with a one-pole average of time constant the analysis time:
   - energy E_k = (s0^2 + sx^2 + sy^2 + sz^2) / 2
   - intensity I_k = s0 (sx, sy, sz)

Every 16 samples (control rate, `dsp::ClockDivider` as on ROTATE):

5. Pick the winning sector k* = argmax E_k, with hysteresis: another sector
   takes over only once its energy exceeds that of the current one by 1.5 dB,
   so that two sources of about the same level do not make the output
   flicker between them.
6. The raw direction is I_k* / |I_k*|, the intensity |I_k*| / E_k* (clamped
   to [0, 1]).
7. Silence: if the total energy (sum of E_k, or E of the single FOA sector) is
   below a threshold (-80 dB re 5 V RMS), the raw direction is held at its
   last value and the intensity is 0. Likewise if |I_k*| is too small to give
   a direction. Over the decade of energy above that floor the intensity is
   multiplied by log10(E / floor), i.e. faded in over 10 dB (see Intensity);
   the direction is not faded, only held at the floor.

The estimate needs little averaging for a single source (the intensity of a
plane wave points the right way at every sample); the analysis time matters
for several sources and diffuse fields, where it steadies both the argmax and
the direction. Hence a short default (20 ms).

Work per sample at order 3 is about 600 multiply-adds plus 36 one-pole
updates, of the order of POWER MAP's audio side (~0.1-0.2% of a core); to be
measured the same way.

### Slew

The slew acts on the direction as a unit vector, along great circles, never on
the angles: slewing azimuth and elevation separately would take the long way
round across the +/-180 degree seam and misbehave near the poles. A small
struct of our own (e.g. `sp4t::SphericalSlew` in `src/SphericalCoordinates.hpp`),
stepped every sample:

- theta = angle between the current direction v and the target t (acos of the
  clamped dot product)
- step: LIN, min(theta, pi dt / T); EXP, theta (1 - e^(-dt / T)), with the
  coefficient recomputed at control rate rather than per sample
- rotate v towards t by step in the plane of v and t:
  v' = cos(step) v + sin(step) u, u the unit vector of t - (v.t) v;
  renormalize v' to keep it on the sphere
- when t is (almost) opposite to v, u is undefined: take the horizontal
  direction perpendicular to v (z x v, normalized), or x when v is vertical,
  so that a half turn goes round through the horizon
- when theta is below a small epsilon, snap to the target.

The SDK's slew limiters (`dsp::TSlewLimiter`, `dsp::TExponentialFilter` on a
`float_4` of x, y, z) were considered: they act on each component separately,
so the linear mode would move faster diagonally than along an axis, the path
would not be a great circle, and a target on the opposite side would be
reached through the centre of the sphere. The great-circle step is a few lines
and keeps both modes on the sphere. The EXP mode is the same law as
`TExponentialFilter`, applied to the angle.

Initial direction: the front (x = 1), so a fresh module outputs AZ = ELEV = 0.

### Freeze

FREEZE holds the slewed direction, not the analysed one (asked for on
2026-12-01): the slew simply does not step while it is on. The analysis runs
as usual, so D/T and the raw direction keep reporting the field, the dim arrow
of the screen wanders off on its own while the bright one stands still, and
unfreezing sets out from where the outputs are rather than jumping. It
outranks the journey home of a module with no input: an explicit hold is an
explicit hold.

### Outputs

From the slewed unit vector v:

- X, Y, Z: 5 V times each component
- AZ: atan2(y, x) in degrees / 36 V, wrapping at +/-180 degrees (a jump from
  +5 V to -5 V when the direction crosses the rear; X, Y, Z stay continuous).
  Near the poles (horizontal component below about 1e-4) the previous azimuth
  is held, since it is undefined there.
- ELEV: elevation in degrees / 18 V
- D/T: 10 V times the intensity of the current analysis (not slewed)

`vectorToDirection()` of `SphericalCoordinates.hpp` gives azimuth and
elevation with the conventions of the plugin.

With no AMB cable, the analysis stops (no work) and D/T is 0. The analysed
direction goes back to the front, as on a module just placed in a patch, and
the slew keeps running so that the outputs travel there over the slew time
rather than jumping or freezing where they were (asked for on 2026-12-01,
against the "hold the last value" this document first specified). A silent
field is a different matter: the direction is held, see Analysis.

### Display widget

`ROTATE`'s camera, axes and arrow drawing move from `RotationDisplay` into a
shared helper (e.g. `src/AxesView.hpp/.cpp`: the camera vectors, the radius
and centering rules, `drawAxis`, the axis names), so that the two screens
cannot drift apart. `RotationDisplay` keeps drawing the rotated axes with it;
a new `sp4t::FollowDisplay` draws the field axes, the slewed arrow and the raw
marker. Drawn in the light layer (layer 1), as the other screens.

The module hands the screen the slewed and raw vectors and a "has input" flag,
set at control rate and read in `ModuleWidget::step()`, as ROTATE does with its
angles.

### Verification

A scratch test linked against `build/libsaf.a`, as for POWER MAP:

- plane waves from known directions at orders 1, 2, 3: the raw direction
  within a fraction of a degree, intensity close to 1
- two uncorrelated sources at different levels: at order 1 the weighted mean
  direction; at orders 2 and 3 the louder one, and the error on its
  direction; then equal levels, to tune the hysteresis
- a diffuse field: intensity near 0
- the sector coefficients against those of the `sldoa` example (shape of the
  patterns, layout, dipole order), and the choice of sector pattern
- the slew: constant angular speed in LIN, time constant in EXP, the
  antipodal case, no drift off the sphere
- CPU at order 3 with and without the filters
- `cppcheck` as described in CLAUDE.md.

### Things worth stating in the module documentation

- What DoA means, and the FOA/HOA difference above: the average of the
  sources at first order, the loudest region at higher orders. ORDER 1 gives
  the average with any input.
- With two sources of about the same level, the output switches from one to
  the other as their levels cross (with a little hysteresis); the SLEW then
  sets how fast it travels between them.
- The analysis is broadband: sources playing the same signal (a sound and its
  reflections, a mono source panned to two places) are seen as one, which can
  pull the direction between them. The LP and HP knobs restrict the analysis
  to a frequency range, e.g. to follow one instrument in a mix by its band.
- D/T says how much to trust the direction: a low D/T means a diffuse field
  or several sources balancing out. It measures the field and not the lag of
  the slew, so one source reads full scale however far behind the outputs are
  (asked about on 2026-12-01).
- AZ jumps at the rear (+/-180 degrees); use X, Y, Z for smooth modulation
  across it. AZ is undefined straight up or down and is held there.
- AZ into ROTATE's YAW CV with the attenuverter at -100% turns the followed
  source to the front. Adding ELEV into PITCH (+100%) brings it to the horizon
  only when the azimuth is near 0: ROTATE applies pitch before yaw, so the two
  do not compose into "look at the source" in general.
- The EXP response rises fast then levels off (the icon), the LIN one moves at
  constant speed; T is the time constant for EXP and the half-turn time for LIN.

### Open points

- Analysis time: a menu item, as specified (10, 20, 50, 100 ms).
- Silence threshold: -80 dB re 5 V RMS on the total sector energy, as above,
  with the 10 dB fade of the intensity above it.
- Silence holds the direction rather than taking it home to the front, which
  is what losing the input cable does (confirmed 2026-12-01): a gap between
  notes is a musical event and would otherwise swing the direction home and
  out again on every one, where losing the cable is a patch event. This is
  what a pitch tracker does with its pitch CV, D/T playing the part of its
  gate.
- D/T does not follow the SLEW, as specified.
- Whether the arrow on the screen should be dimmed when it points away from
  the camera, to help read depth: not done.
- D/T above 1st order is read within the winning sector, which is itself
  directional, so a diffuse field still reads fairly high there (measured with
  64 uncorrelated sources: 0.13 at order 1, 0.55 at order 2, 0.82 at order 3).
  Normalizing by the total energy of the field instead would make it a
  diffuseness measure at every order, at the price of the plane-wave value no
  longer being 1 above 1st order. Left as specified, and stated in the manual.
- Measured cost per sample (release build, one source, 48 kHz): 0.05% of a
  core at order 1, 0.23% at order 2, 0.38% at order 3, the filters adding
  about 0.01%.
