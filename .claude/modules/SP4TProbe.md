# SP4TProbe Module

## Description

Ambisonic directional probe: how much of the sound comes from *there*?

The module takes an ambisonic input signal (polyphonic cable) and measures the
flow of sound energy through a pickup (virtual microphone) oriented at a given
target direction, set with AZ and ELEV. It outputs two CVs: D/T, how coherent
the sound captured by the pickup is, and ON AXIS, the same measurement
weighted by how close that sound comes to the target direction, made steeper
by Q. It has no audio output.

Probe is the side-chain of FOCUS, as an envelope follower is that of a VCA:
ON AXIS patched into FOCUS's LEVEL input gates the beam by the presence of a
source on target, in KEEP and in CUT alike. Anything else (a threshold, attack
and release) is done by the modules that already do it, outside: a comparator
on ON AXIS for a hard gate, a slew limiter for an envelope (decided
2026-12-02).

It is FOLLOW's counterpart. FOLLOW finds where the sound comes from; PROBE is
told where to look and says how much comes from there. The name is that of the
acoustic sound intensity probe, which measures pressure and particle velocity
at a point to get the intensity vector: exactly what this module does.

Naming: C++ `SP4TProbe`, slug `SP4T-Probe`, panel title "SP4T · PROBE".

### What it measures

As the manual should put it:

> PROBE measures the flow of sound energy through a pickup (virtual
> microphone) oriented at a given target direction. At analysis order 1 the
> pickup is omnidirectional and captures the whole sound field; at orders 2 and
> 3 it has a max-rE pattern (of order 1 or 2 respectively), narrowing what it
> captures to the region around the target. Two measurements are made:
>
> - D/T (Direct-to-Total ratio): it has a high value when the sound captured by
>   the pickup is dominated by a single coherent source (\*), regardless of
>   where exactly that source comes from.
> - ON AXIS: it is the same measurement weighted by how close that source is to
>   the target direction; it equals D/T when the source comes exactly from the
>   target direction and decreases gradually as the source moves away: to
>   about half at 60 degrees off target, and to zero at 90 degrees and beyond. Q
>   makes that fall-off steeper.
>
> (\*) PROBE works best with a single coherent source in the region it
> measures. Two or more similar sources at distinct directions (within the
> region captured by the pickup) are measured as one source at their
> energy-weighted average direction, with a lower D/T the further apart they
> are. The worst case is two equally loud sources in opposite directions: at
> 1st order analysis they cancel each other and D/T equals 0 (at orders 2 and 3
> the pickup largely rejects a source opposite the target, so it mostly
> concerns sources inside the region measured).

In terms of the analysis, with s the pressure signal of the pickup, v = (vx,
vy, vz) its three velocity signals (the same pattern times x, y and z), < > the
average over the analysis time and u the unit vector of the target:

```
I = < s v >                         intensity vector: where the energy flows
E = < (s^2 + |v|^2) / 2 >           energy

D/T     = |I| / E                   0 ... 1
a       = (I . u) / E = D/T cos(theta)
ON AXIS = max(a, 0)^k               k set by Q, 1 ... 16
```

theta being the angle between the energy flow and the target. For a single
clean source theta degrees off target, ON AXIS = cos(theta)^k, half level at
theta_half = acos(0.5^(1/k)): 60 degrees at k = 1, 33 at k = 4, 17 at k = 16.

The pickup is one order below the analysis order, since its velocity signals
need one order more than its pattern:

| Analysis order | Pickup | D/T is |
|---|---|---|
| 1 | order 0, omnidirectional: W and the three dipoles themselves | global, the whole field |
| 2 | order 1, max-rE, roughly a hemisphere | loosely local |
| 3 | order 2, max-rE | local |

So at order 1 the target does not change D/T at all, which then equals
FOLLOW's D/T at order 1; it enters only through the projection in ON AXIS.

### ON AXIS and Q

ON AXIS is a single output (decided 2026-12-02). At minimum Q (k = 1) it is
the raw measurement, so a second, unshaped output would add nothing, and Q's
CV input makes the one output more useful than two fixed ones. Q plays the
part of a band-pass filter's Q around the target, narrowing the acceptance and
steepening its edge together, which is why it is called Q (rather than SLOPE,
which BLUR SHARP uses the other way round, or DEPTH).

The name ON AXIS (decided 2026-12-02, after ON TARGET, ALIGN, BULLSEYE and
others) is the standard term in optics and instrumentation for something
lying along the centreline of a lens, a microphone or a probe. With the module
called PROBE, the axis is the probe's own, not one of FOLLOW's X, Y and Z.

## Specifications

- Width: 8 HP
- 1 AMB Ambisonic jack input (polyphonic). No AMB output (no thru).
- 1 screen
- AZ group:
  - 1 large knob AZ: the azimuth of the target, -180 to 180 degrees, default 0
  - 1 switch: azimuth direction, top "Positive = left (Ambisonic)" (default),
    bottom "Positive = right", flipping knob and CV together, as on STEREO IN
  - 1 small knob (trim): attenuverter of the AZ CV, -100% to 100%, default 0
  - 1 CV jack input AZ (bipolar)
- ELEV group:
  - 1 large knob ELEV: the elevation of the target, -90 to 90 degrees,
    default 0
  - 1 small knob (trim): attenuverter of the ELEV CV, -100% to 100%, default 0
  - 1 CV jack input ELEV (bipolar)
- Q group:
  - 1 large knob Q: the exponent k, 1 to 16, exponential taper, default 1
    (fully anticlockwise, the raw measurement); the tooltip shows the
    half-level angle (see Q)
  - 1 CV jack input Q, no attenuverter
- 2 CV jack outputs:
  - D/T: 0 to 10 V (unipolar)
  - ON AXIS: 0 to 10 V (unipolar)
- Right-click menu:
  - analysis order: AUTO (default: the order of the input), 1, 2, 3, as on
    FOLLOW; a fixed order above the input's is clamped to it
  - analysis time: 10, 20 (default), 50, 100 ms, as on FOLLOW
  - analysis band: the two filters of the analysis, LP and HP, as sliders, as
    on FOLLOW (decided 2026-12-02; see Filters)
    - LP: low-pass cutoff, 1 kHz to 20 kHz, logarithmic, Off at full right
      (default Off)
    - HP: high-pass cutoff, Off at full left (default Off), then 20 Hz to
      2 kHz, logarithmic

Directions follow the conventions of the plugin: x to the front, y to the
left, z to the top; azimuth anticlockwise from the front (positive to the
left), elevation positive upward.

### AZ and ELEV

As on STEREO IN: the angle is the knob plus the CV times its attenuverter,
5 V spanning 180 degrees of azimuth or 90 of elevation, i.e. 36 and 18
degrees per volt, the scale of FOLLOW's AZ and ELEV outputs, so FOLLOW patches
straight in with the attenuverters at 100%. The azimuth wraps around beyond
+/-180 degrees; the elevation is clamped to +/-90.

The direction switch flips the sum, as on STEREO IN and ROTATE. FOLLOW outputs
the Ambisonic convention, so with the switch on "Positive = right", PROBE aims
at the mirror image of what FOLLOW found.

The attenuverters default to 0, as on STEREO IN: a CV does nothing until they
are turned up.

### Q

Q_PARAM is the knob's normalized position v in [0, 1], k = 16^v, default
fully anticlockwise (v = 0, k = 1: the measurement unshaped). The Q CV adds
CV / 10 to v before clamping, so 0 to 10 V sweeps the whole range from the
default position; the input is not normalled, an unpatched input adding
nothing. A bipolar CV wants the knob at twelve o'clock, around which +/-5 V
sweeps the whole range. There is no attenuverter: attenuate upstream if
needed.

The tooltip shows the half-level angle theta_half = acos(0.5^(1/k)) in degrees
(60 at v = 0, 33 at v = 0.5, 17 at v = 1), a number a user can picture, as a
filter shows its cutoff rather than its Q factor.

### Filters

As on FOLLOW: the analysis is broadband, so LP and HP restrict it to a band,
to probe one kind of sound in a mix, e.g. a voice or a hi-hat, and to keep
rumble (which carries little directional information) out of the measurement.
The same filters are applied to every channel, so the field is not distorted.
They filter the analysis only; PROBE has no audio output.

Each has its "Off" at an end stop (HP full left, LP full right), so the
default position of both is no filtering. The slider shows "Off" there and the
cutoff in Hz elsewhere.

## Panel design

The design of the panel is done in the SP4TProbe SVG files (prototype:
`res/proto/SP4TProbeTest01.svg`, approved on 2026-12-02, which is the one that
decides; the positions below were taken from it and may have moved since).
8 HP = 40.64 mm.

ROTATE's panel, with its screen and three columns (x 8.756, 20.32, 31.884):

- The screen at the top, the same size and position as ROTATE's.
- AZ in the first column, as YAW on ROTATE: label, large knob, direction
  switch with its +/- marks, attenuverter, CV input, the line from the knob
  going round the switch down to the attenuverter.
- ELEV in the second column, as PITCH, without the switch: a straight line
  from the knob to the attenuverter.
- Q in the third column: a large knob with no attenuverter, centred on the row
  of AZ's switch, below AZ and ELEV, so that it does not read as a third
  coordinate as ROLL does on ROTATE. Its lower position and the missing trim
  keep it second to AZ and ELEV, which are what you play. A line runs from
  the knob straight down to its CV input.
- No triangles between the CV inputs: they are not normalled, unlike
  ROTATE's (decided 2026-12-02): a target is one direction, not three angles
  of one rotation, so one CV driving both AZ and ELEV has no use.
- The bottom row: the AMB input on the left, then D/T and ON AXIS on one
  darker output block. ON AXIS is on two lines, ON over AXIS, AXIS on the
  baseline of the other jack labels: on one line it is 10.3 mm wide, more than
  a column. The block's top is raised 1.4 mm above ROTATE's to clear ON; its
  right edge is ROTATE's.

| Item | Position (mm) |
|------|---------------|
| screen | x 1.728, y 11.5, 37.294 x 34.039 |
| AZ label / knob | (7.649, 51.575) / (7.647, 58.9), `SP4TRoundLargeKnob` |
| AZ direction switch | (8.306, 72.157), `SP4TSwitchTwo`, + and - to its right |
| AZ attenuverter / CV input | (8.756, 84.493), `SP4TRoundSmallKnob` / (8.756, 94.97), PJ301M |
| ELEV label / knob | (20.32, 51.575) / (20.32, 58.9), `SP4TRoundLargeKnob` |
| ELEV attenuverter / CV input | (20.32, 84.493), `SP4TRoundSmallKnob` / (20.32, 94.97), PJ301M |
| Q label / knob | (31.884, 64.832) / (31.884, 72.157), `SP4TRoundLargeKnob` |
| Q line / CV input | x 31.884, y 78.603 to 90.282 / (31.884, 94.97), PJ301M |
| AMB label / input | (8.756, 107.4) / (8.756, 114.0), `SP4TAmbiPort` |
| output block | x 15.296, y 100.24, 21.612 x 21.043 |
| D/T label / output | (20.32, 107.4) / (20.32, 114.0), PJ301M |
| ON AXIS labels / output | (31.884, 104.2 and 107.4) / (31.884, 114.0), PJ301M |

### Screen

The shared `AxesView` of FOLLOW and ROTATE, with the same camera, stroke
settings and scaling: the x, y, z axes of the field in grey with their names,
and, in Ayu purple (`CHANNEL_COLOR`, #d4bfff, the colour of the channel
directions of CHANNELS IN and CHANNELS OUT; asked for on 2026-12-02), since the
colour is what tells these identically laid-out screens apart:

- the target: its direction from the origin to the unit sphere, and the cone
  around it whose half-angle is the half-level angle set by Q, drawn as the
  circle where it meets the sphere. Turning Q visibly narrows it, the way a
  filter display shows its bandwidth.
- the measured energy flow: an arrow from the origin in the direction of I,
  its length D/T. Outside the cone it is drawn desaturated towards the grey of
  the axes, as FOLLOW's raw arrow; inside it, at full colour. A low ON AXIS
  then shows why: a short arrow is a diffuse field, an arrow outside the cone
  is a source off target.

The pickup region at orders 2 and 3 is not drawn: the cone and the arrow carry
what matters, and a third shape would crowd the view (decided 2026-12-02).

States:

- No input cable: the axes and the target with its cone, no arrow.
- Silence (see Analysis): the arrow is hidden, as FOLLOW's dim arrow.
- Module browser: the axes, the target at the front with the cone of the
  default Q, and an arrow at a fixed illustrative direction inside it.

## Implementation

### Parameters and enums

Enum order (do not change it once released):

- params: AZIMUTH_PARAM, ELEVATION_PARAM, Q_PARAM, AZIMUTH_CV_PARAM,
  ELEVATION_CV_PARAM, AZIMUTH_CV_SWITCH_PARAM, ORDER_PARAM,
  ANALYSIS_TIME_PARAM, LOWPASS_PARAM, HIGHPASS_PARAM
- inputs: AZIMUTH_CV_INPUT, ELEVATION_CV_INPUT, Q_CV_INPUT, AMBI_INPUT
- outputs: DT_OUTPUT, ON_AXIS_OUTPUT
- lights: none

The component ids of the prototype panel match these names
(`azimuth-param`, `azimuth-cv-param`, `azimuth-cv-switch`,
`azimuth-cv-input`, `elevation-...`, `q-param`, `q-cv-input`, `ambi-input`,
`dt-output`, `on-axis-output`).

- AZIMUTH_PARAM, ELEVATION_PARAM, the two attenuverters and the switch exactly
  as STEREO IN's (`configParam(AZIMUTH_PARAM, -180.f, 180.f, 0.f, "Azimuth",
  "°")`, `configSwitch(AZIMUTH_CV_SWITCH_PARAM, 0.f, 1.f, 0.f, "Azimuth
  direction", {"Positive = left (Ambisonic)", "Positive = right"})`, ...).
- Q_PARAM: 0 to 1, default 0, with a small `ParamQuantity` subclass that
  displays the half-level angle in degrees (and parses a typed angle back,
  clamped to the range).
- LOWPASS_PARAM and HIGHPASS_PARAM exactly as FOLLOW's: 0 to 1, with its
  `FilterQuantity` (Off at the end stop, the cutoff in Hz elsewhere, a typed
  frequency parsed back). LP: f = 1 kHz x 20^v below v = 1, Off at v = 1
  (default 1). HP: Off at v = 0 (default 0), above it f = 20 Hz x 100^v. The
  cutoff is clamped below about 0.45 x the sample rate. Move `FilterQuantity`
  out of `SP4TFollow.cpp` into a shared header rather than copying it.
- The menu settings (order, analysis time, LP, HP) are parameters with no
  panel widget, as on FOLLOW (`src/ParamChoice.hpp`, `appendParamMenu()`, and
  FOLLOW's sliders for LP and HP): saved with the patch, reset by
  "Initialize", undoable. Randomization is disabled on them.

No `configBypass()`: there is no AMB output. The outputs are monophonic (one
channel each).

### Analysis kernel

A reusable kernel `sp4t::AmbiDirectionProbe`
(`src/AmbiDirectionProbe.hpp/.cpp`), with the structure of the other kernels:
setters, no allocation after construction on the audio side, and
`process(const float* in)` given MAX_NUM_SH samples, the unused ones zero (the
module's zero-initialised `in` buffer, see CLAUDE.md). It is
`AmbiDirectionTracker` with one sector, steered at the target instead of
picked among a fixed covering, so it shares its conventions and as much of its
code as can be factored out (the SN3D-to-N3D scaling, the energy and
intensity averages, the silence floor and fade).

The pickup, for analysis order N:

- N = 1: no matrix, the input itself: W and the three dipoles times
  1/sqrt(3) after the N3D conversion, i.e. the plain x, y, z, exactly as
  `AmbiDirectionTracker` does at first order.
- N >= 2: four rows of (N + 1)^2 coefficients: a max-rE pattern of order
  N - 1 aimed at u, and its three velocity rows of order N (the pattern times
  x, y, z). `computeSectorCoeffsEP()` builds exactly these, but allocates, so
  it cannot follow a CV on the audio thread. Instead: the pattern row is the
  max-rE weights of order N - 1 times the real spherical harmonics of u, and
  the velocity rows follow from it through the constant matrices of
  `computeVelCoeffsMtx(N - 1)`, computed once at construction. Checked against
  `computeSectorCoeffsEP()` for the same direction in the test.

The scale of the rows does not matter: D/T and a are ratios of quadratic
quantities, so any normalization of the pattern cancels out. What matters is
the shape of the pattern and that the velocity rows are that same pattern
times x, y, z.

The rows are recomputed at control rate when the target or the order changes,
without interpolation: they only feed averages, never an output, so a step in
them is smoothed by the analysis time.

Per sample, at analysis order N (AUTO: the order of the input, given by its
channel count; a fixed order above it clamped to it):

1. Take the first (N + 1)^2 input channels, convert SN3D to N3D.
2. Unless Off, high-pass and low-pass all channels with the same filters
   (2nd-order Butterworth, `src/ChannelBiquad.hpp`, as FOLLOW). The
   coefficients follow the sliders at control rate; a filter switched from Off
   to on starts from a cleared state, harmless since the filtered signal only
   feeds the averages.
3. Apply the four rows: s and v (order 3: 64 multiply-adds).
4. Update with a one-pole average of time constant the analysis time:
   E = (s^2 + |v|^2) / 2, I = s v.

Every 16 samples (control rate, `dsp::ClockDivider`):

5. D/T = |I| / E, a = (I . u) / E, both clamped to [0, 1] (a below 0, a
   source behind the target, is 0).
6. Silence: below the floor of FOLLOW (-80 dB re 5 V RMS on E), both are 0,
   and over the 10 dB above it both are faded in by log10(E / floor), as
   FOLLOW's D/T (see `AmbiDirectionTracker.cpp`).
7. ON AXIS = a^k.

Work per sample at order 3 is about 70 multiply-adds and one one-pole update,
plus the filters when on (16 channels, as on FOLLOW): much less than FOLLOW,
which beamforms nine sectors.

### Outputs

- D/T: 10 V times D/T
- ON AXIS: 10 V times a^k

Both slew-limited on the way out to their full scale in 5 ms, as FOLLOW's D/T
(`DT_SLEW_RATE`), so that neither the input cable going, nor the control-rate
steps, nor a jump of Q's CV can step them. Nothing else smooths them: attack
and release are done outside (decided 2026-12-02).

With no AMB cable the analysis stops (no work) and both outputs fall to 0
through the slew.

### Display widget

A new `sp4t::ProbeDisplay`, drawn with `AxesView` as `FollowDisplay` is, in the
light layer (layer 1). The module hands it the target vector, the half-level
angle, the vector I / E (its direction and its length D/T), and "has input"
and "silent" flags, set at control rate and read in `ModuleWidget::step()`.

The cone's circle on the unit sphere is drawn as a polyline of points
cos(theta_half) u + sin(theta_half) (cos(phi) e1 + sin(phi) e2), e1 and e2 an
orthonormal pair perpendicular to u, projected with the camera of `AxesView`.

### Verification

A scratch test linked against `build/libsaf.a`, as for FOLLOW:

- the steered pickup rows against `computeSectorCoeffsEP()` for the same
  direction, at orders 2 and 3, up to a scale factor
- a plane wave from the target at orders 1, 2, 3: D/T and ON AXIS close to 1
- a plane wave theta degrees off target: ON AXIS close to cos(theta)^k at
  order 1, and the same at orders 2 and 3 as long as the source is inside the
  pickup
- two uncorrelated sources: the in-between direction and the lower D/T; two
  equal sources in opposite directions at order 1: D/T close to 0
- a diffuse field (e.g. 64 uncorrelated sources) at orders 1, 2, 3: D/T and
  ON AXIS (see Open points)
- PROBE aimed with FOLLOW's AZ and ELEV at the same input: ON AXIS equal to
  FOLLOW's D/T at order 1, close to it above (FOLLOW measures in the nearest of
  its fixed sectors, not one aimed at the source)
- CPU at order 3 with and without the filters
- `cppcheck` as described in CLAUDE.md.

### Things worth stating in the module documentation

- The paragraph and footnote of "What it measures", as written.
- D/T says the pickup hears one coherent source, ON AXIS that it comes from
  the target; ON AXIS / D/T is the cosine of the aim error at minimum Q,
  enough to servo the aim without FOLLOW.
- At order 1 the pickup is the whole field: D/T does not depend on the target
  there.
- What it can and cannot do: one source at a time, excellent, and far
  narrower than any beam at order 3; a mix, it ducks, it does not separate
  (one broadband gain cannot pull one source out from under another); a
  reverberant field, D/T falls and ON AXIS with it, and high Q is unusable
  there.
- ON AXIS into FOCUS's LEVEL gates the beam by the presence of a source on
  target, in both modes; a comparator on ON AXIS makes a hard gate, a slew
  limiter an envelope with attack and release.
- Analyse one field, gate another: PROBE on field A, FOCUS or a polyphonic VCA
  on field B (duck the music by the direction of the voice).
- FOCUS's ORDER and PATTERN and PROBE's Q both play the role of a filter's Q,
  the first in steps, the second continuously.
- The direction switch flips the knob as well as the CV: FOLLOW into PROBE
  wants it on "Positive = left (Ambisonic)".
- The analysis is broadband unless LP and HP say otherwise: they aim the
  measurement at one kind of sound, e.g. to duck by a voice and not by the
  drums playing from the same direction.

### Open points

Both were settled when the module was built (2026-12-02); the measurements are
from the scratch check described under Verification.

- **A diffuse field above order 1: left as it is, as FOLLOW does, and stated in
  the manual.** Measured with 64 uncorrelated sources: D/T 0.015 at order 1,
  0.57 at order 2, 0.78 at order 3, with ON AXIS reading as high as D/T at
  orders 2 and 3, since the pickup is aimed at the target and the flow it sees
  points there. So "a reverberant field, ON AXIS falls" holds at order 1 only,
  and Q is what pushes it down above (0.78 becomes 0.37 at k = 4 and 0.02 at
  k = 16). The two alternatives weighed and set aside were normalizing by the
  energy of the whole field, which costs a plane wave its 1.0 above order 1,
  and subtracting the pickup's diffuse-field baseline, which would make the two
  modules disagree about what D/T means.
- **Q's default: fully anticlockwise, k = 1.** The default output is the
  measurement itself, unshaped, equal to FOLLOW's D/T when aimed (measured:
  0.772 against 0.772 at order 1). Twelve o'clock (k = 4), as most knobs of the
  plugin, was weighed and set aside. The CV adds to the knob and is not
  normalled (an unpatched input is 0 V), as every parameter CV of the plugin:
  from the default, 0 to 10 V sweeps the whole range, and a bipolar CV wants
  the knob turned up to its centre first.

## Measured

- The steered pickup rows match `computeSectorCoeffsEP()` for the same
  direction at orders 2 and 3, up to the scale factor each folds in
  (worst entry error below 1e-6 at five directions, the poles included).
- A plane wave from the target reads D/T = 1 and ON AXIS = 1 at every order.
- A plane wave off target reads ON AXIS = cos(theta)^k **exactly, at every
  order**, not only while the source is inside the pickup: the pattern divides
  out of the ratio. What the narrower pickup changes is how much of the *rest*
  of the field is measured alongside the source, which is where it earns its
  keep.
- Two uncorrelated sources 80 degrees apart at order 1: the flow points
  between them (azimuth 0.25 degrees off the bisector) with D/T 0.775.
  Two equal sources in opposite directions at order 1: D/T 0.005.
- CPU at order 3, read off Rack's meter: 0.1% against FOLLOW's 0.7% on the
  same input, which is the ratio of the work -- 4 rows of 16 channels and one
  pair of averages per sample against FOLLOW's 9 sectors of the same (64
  against 576 multiply-adds). The filters cost the same on both. (The scratch
  bench put the two at 0.12% and 0.23%: both are inflated and their ratio
  compressed, because generating 16 random channels per sample sits inside the
  timed loop and costs more than either kernel. Rack's meter is the figure to
  quote.)
