# SP4TFocus Module

## Description

Ambisonic spatial filter: one steerable beam, kept or cut out of the field.

The module takes an ambisonic input signal (polyphonic cable) and points one
beam (virtual microphone) at a target direction, set with AZ and ELEV. The beam
is the BEAM output, a mono signal, as one beam of BEAMS OUT, but steered by CV.
The AMB output is the field filtered by the beam:

- KEEP: the beam re-encoded at the target direction, i.e., only what comes
  from there, mixed back with the original field by DRY/WET. A spatial
  band-pass.
- CUT: the original field minus the beam re-encoded at the target direction,
  i.e., everything but what comes from there. A spatial band-reject, DRY/WET
  setting how deep the cut is.

The width of the beam, the filter's Q, is set by ORDER and PATTERN, as on BEAMS
OUT. The LEVEL input is a VCA on the beam, normalled to unity: patched with
PROBE's ON AXIS output, it opens the filter only while a source is on target
(see "Focus and Probe").

Focus has no analysis and no gate of its own (decided 2026-12-02): it is the
filter, PROBE is the side-chain, and anything else (a threshold, attack and
release) is done by the modules that already do it.

| Ordinary audio | SP4T |
|---|---|
| Filter: band-pass, band-reject; Q | FOCUS in KEEP, CUT; ORDER and PATTERN |
| Envelope follower, side-chain | PROBE; its Q |
| VCA | FOCUS's LEVEL input, or a polyphonic VCA on any field |
| Pitch tracker | FOLLOW |

Naming: C++ `SP4TFocus`, slug `SP4T-Focus`, panel title "SP4T · FOCUS".

### Signal path

```
AMB in ─┬─> beam at the target (ORDER, PATTERN) ──> b ──× G ──> BEAM out
        │                                                │
        │                                  re-encode at the target ──> F = b G Y(u)
        │                                                │
KEEP:  AMB out = (1 − w) × AMB in + w × F
CUT:   AMB out = AMB in − w × F

G = LEVEL / 10 V (normalled to 10 V, i.e. 1), w = DRY/WET
```

The output stage was decided on 2026-12-02: the AMB output is the beam
re-encoded at the target, which is what a filter does. The alternative, the
original field times a gain, is a direction-keyed gate rather than a focus
(everything ducks together); it remains available as PROBE's ON AXIS into a
polyphonic VCA on the field.

| Option | AMB output | What it sounds like | Cost |
|---|---|---|---|
| Re-encoded beam (chosen) | the beam, re-encoded at the target direction | a spotlight: off-target sound is gone, what is kept collapses to a point | the spatial texture of the kept sound is lost |
| Gated field | the original field times the gain | the scene stays a scene, but everything ducks together when the loudest thing is off target | a direction-keyed gate, not a focus: PROBE's ON AXIS into a polyphonic VCA |

### KEEP and CUT

A switch (decided 2026-12-02). In CUT the module subtracts the re-encoded beam
from the input instead of replacing it. A plane wave from the target then
cancels exactly, at any order and with any pattern, provided the beam has unity
gain on axis, which every pattern of `AmbiBeamformer` has: the beam of a plane
wave s Y(u) from the target is s, and its re-encoding s Y(u) is exactly what
came in. Broadband, no delay, no comb filtering, one multiply-accumulate per
channel. Three consequences:

- The hole is as wide as the beam. A source 30 degrees off target has a scaled
  copy of itself subtracted at the target direction, so it loses level and its
  image pulls towards the target. A spatial notch is the beam, as a frequency
  notch is an allpass minus a band-pass: CUT wants the highest order the input
  carries, and at first order it removes most of the scene.
- A gate on the beam earns its keep here more than in KEEP: with PROBE's
  ON AXIS patched into LEVEL, nothing is removed while nothing is on target, so
  the damage to the neighbourhood happens only in the moments it buys
  something.
- DRY/WET becomes the depth of the cut for free: fully wet removes the source,
  halfway attenuates it by about 6 dB. It is the same control doing the same job
  in both modes.

In CUT the BEAM output carries what was taken out while AMB carries everything
else, which makes Focus a spatial splitter: extract a source, process it,
re-encode it somewhere else.

### Focus and Probe

PROBE's ON AXIS patched into LEVEL does exactly what one module with an
internal gate would, in both modes, with G = ON AXIS / 10 V:

```
KEEP:  AMB out = (1 − w) × in + w × G × b × Y(u)
CUT:   AMB out = in − w × G × b × Y(u)
BEAM out = b × G
```

Chaining the audio does not: FOCUS into PROBE feeds it a single plane wave from
the target, so PROBE always measures full scale; a field gated before FOCUS is
right in KEEP, but in CUT it gives G (in − w F), the whole scene ducking while
the target sounds. ON AXIS into the DRY/WET CV instead is a third effect in
KEEP: the beam while the target sounds, the whole scene otherwise.

Analyse one field, gate another: PROBE on field A, FOCUS (or a polyphonic VCA)
on field B, e.g. to duck the music by the direction of the voice.

## Specifications

- Width: 10 HP
- 1 AMB Ambisonic jack input (polyphonic), 1 AMB Ambisonic jack output
  (polyphonic, as many channels as the input)
- 1 BEAM jack output (mono)
- 1 screen, with the beam pattern inset of BEAMS OUT
- ORDER and PATTERN displays, as on BEAMS OUT:
  - ORDER: AUTO (default: the order of the input), 1, 2, 3, capped at the
    order of the input (see ORDER)
  - PATTERN: Cardioid (default), Hypercardioid, Max-rE
- AZ group:
  - 1 large knob AZ: the azimuth of the target, -180 to 180 degrees, default 0
  - 1 small knob (trim): attenuverter of the AZ CV, -100% to 100%, default 0
  - 1 CV jack input AZ (bipolar)
- ELEV group:
  - 1 large knob ELEV: the elevation of the target, -90 to 90 degrees,
    default 0
  - 1 small knob (trim): attenuverter of the ELEV CV, -100% to 100%, default 0
  - 1 CV jack input ELEV (bipolar)
- DRY/WET group:
  - 1 large knob DRY/WET: 0% to 100%, default 100% (fully wet)
  - 1 small knob (trim): attenuverter of the DRY/WET CV, -100% to 100%,
    default 0, as on FLIP
  - 1 CV jack input DRY/WET (unipolar, 10 V for the whole range)
- 1 switch KEEP / CUT, top KEEP (default), bottom CUT
- 1 CV jack input LEVEL, 0 to 10 V, normalled to 10 V
- Right-click menu:
  - azimuth direction: "Positive = left (Ambisonic)" (default), "Positive =
    right" (see AZ and ELEV)
  - beam order and beam pattern, as on BEAMS OUT
  - 3D view mode, as on BEAMS OUT
  - source label size (choice of 60, 80, 100 or 120%, as in Stereo In)

Directions follow the conventions of the plugin: x to the front, y to the
left, z to the top; azimuth anticlockwise from the front (positive to the
left), elevation positive upward.

### AZ and ELEV

As on STEREO IN and PROBE: the angle is the knob plus the CV times its
attenuverter, 5 V spanning 180 degrees of azimuth or 90 of elevation, i.e. 36
and 18 degrees per volt, the scale of FOLLOW's AZ and ELEV outputs, so FOLLOW
patches straight in with the attenuverters at 100%. The azimuth wraps around
beyond +/-180 degrees; the elevation is clamped to +/-90. The attenuverters
default to 0, as on STEREO IN: a CV does nothing until they are turned up.

The azimuth direction is a menu option rather than STEREO IN's panel switch:
there is no room for the switch between the AZ knob and its trim (decided
2026-12-03). It flips the sum of knob and CV, as STEREO IN's switch does.
FOLLOW outputs the Ambisonic convention, so with "Positive = right" FOCUS aims
at the mirror image of what FOLLOW found.

### ORDER

ORDER and PATTERN are BEAMS OUT's, with one difference: the order of the beam
is capped at the order of the input. BEAMS OUT lets a beam above the input
order come out quieter (up to 12 dB with hypercardioid, see its design doc),
which in CUT would leave the target only partly cancelled. So in FOCUS, ORDER
can only make the beam wider than the input allows, never quieter. The ORDER
display shows the selected value, as on BEAMS OUT; the beam pattern inset shows
the beam actually applied, i.e. of the capped order.

### DRY/WET

The knob and its trim behave as FLIP's DRY/WET (decided 2026-12-03): w = knob
+ attenuverter x CV / 10 V, clamped to [0, 1]. The CV is unipolar, its full
scale of 10 V spanning the whole range, and the trim is an attenuverter
(-100% to 100%, default 0), so that a CV can also take the effect down from the
fully wet default.

Unlike FLIP, the mix itself is linear, (1 - w) and w, with no crossfade curve
to choose: in CUT, w is the depth of the cut (in - w F), which only a linear
gain keeps exact, and KEEP uses the same w so that the control means the same
in both modes.

### LEVEL

G = LEVEL / 10 V, clamped to [0, 1], applied to the beam before it is output
and re-encoded: a linear VCA, as PROBE's ON AXIS is linear. Unpatched, the input
is normalled to 10 V, i.e. G = 1, the beam passing untouched. The clamp at 1
keeps CUT from ever subtracting more than what came in. The
first channel of a polyphonic cable is used.

No smoothing, as on a VCA: PROBE's outputs are already slew-limited, and a
stepped CV steps the beam, as it would through any VCA.

### BEAM output

The beam times G, before DRY/WET: 5 V for a 5 V source on target, as on BEAMS
OUT. In CUT it is what was taken out. With no AMB cable it outputs 0 V.

## Panel design

The design of the panel is done in the SP4TFocus SVG files (prototype:
`res/proto/SP4TFocusTest01.svg`, approved on 2026-12-03, which is the one that
decides; the positions below were taken from it and may have moved since).
10 HP = 50.8 mm.

STEREO IN's arrangement, with BEAMS OUT's ORDER and PATTERN row under the
screen:

- The screen at the top, the same size and position as STEREO IN's.
- ORDER and PATTERN under it, as on BEAMS OUT: ORDER as wide as there and
  centred on the AZ column, PATTERN running to the right edge of the screen.
- AZ and ELEV at STEREO IN's columns, without the azimuth direction switch: a
  straight line from the AZ knob to its trim, a bent one from the ELEV knob to
  its trim. That row takes about 11 mm of the height STEREO IN's knobs have, so
  the knobs and trims sit closer together and there are no lines between the
  trims and their CV inputs.
- DRY/WET where SPREAD is, its large knob lower than AZ and ELEV so that its
  longer label fits above it.
- The KEEP/CUT switch in the free slot of the CV row, between ELEV and DRY/WET,
  centred on the trim row, KEEP above and CUT below it, each 1.0 mm from the
  switch (KEEP's baseline above, CUT's cap height below).
- The bottom row: the AMB input, the LEVEL input (where STEREO IN's R input
  is), then BEAM (where STEREO IN's order switch is) and the AMB output on a
  darker output block. The block keeps STEREO IN's left edge, and its right edge
  is as far from the AMB output as the left one is from BEAM, so both jacks sit
  centred in it; it no longer lines up with the screen.

| Item | Position (mm) |
|------|---------------|
| screen | x 1.728, y 11.5, 47.344 x 34.039 |
| ORDER label / display | (8.756, 49.5) / x 1.728, y 50.5, 14.056 x 6.0 |
| PATTERN label / display | (33.5, 49.5) / x 17.928, y 50.5, 31.144 x 6.0 |
| AZ label / knob | (8.756, 60.6) / (8.756, 68.2), `SP4TRoundLargeKnob` |
| ELEV label / knob | (25.4, 60.6) / (25.4, 68.2), `SP4TRoundLargeKnob` |
| DRY/WET label / knob | (42.044, 64.687) / (42.044, 72.0), `SP4TRoundLargeKnob` |
| trims AZ, ELEV, DRY/WET | x 8.756, 19.852, 42.044; y 86.2, `SP4TRoundSmallKnob` |
| CV inputs AZ, ELEV, DRY/WET | x 8.756, 19.852, 42.044; y 94.903, PJ301M |
| KEEP/CUT switch | (30.948, 86.2), `SP4TSwitchTwo`; KEEP baseline 81.71, CUT baseline 93.0 |
| AMB input | (8.756, 114.0), `SP4TAmbiPort` |
| LEVEL input | (19.852, 114.0), PJ301M |
| output block | x 26.224, y 101.335, 20.772 x 19.948 |
| BEAM output | (31.19, 114.0), PJ301M |
| AMB output | (42.03, 114.0), `SP4TAmbiPort` |
| jack labels | y 107.4 |

The component ids of the prototype are those of the enums below
(`azimuth-param`, `dry-wet-cv-input`, `cut-param`, `level-input`,
`beam-output`, ...). ORDER and PATTERN are drawn by the module (only their dark
grounds are in the SVG).

### Screen

BEAMS OUT's 3D view, `AmbisonicDisplay`, with the same view modes, settings
and menu, showing the one beam, at the target direction, in the beam green of
BEAMS OUT (`BEAM_COLOR`, #AAD94C; asked for on 2026-12-03). It follows the
direction actually applied, knob and CV, so a CV-driven target can be watched
moving.

The beam pattern inset of BEAMS OUT (`BeamPatternInset`), unchanged: the
horizontal cross-section of the beam, up for two seconds when the pattern or the
order applied changes. It is given the capped order (see ORDER).

States:

- No input cable: the beam at the target, as with one; the inset draws the
  order of the last input that came in, as on BEAMS OUT.
- Module browser: the beam at the front.

## Implementation

### Parameters and enums

Enum order (do not change it once released):

- params: AZIMUTH_PARAM, ELEVATION_PARAM, DRY_WET_PARAM, AZIMUTH_CV_PARAM,
  ELEVATION_CV_PARAM, DRY_WET_CV_PARAM, CUT_PARAM, ORDER_PARAM, PATTERN_PARAM,
  AZIMUTH_CV_SWITCH_PARAM
- inputs: AZIMUTH_CV_INPUT, ELEVATION_CV_INPUT, DRY_WET_CV_INPUT, LEVEL_INPUT,
  AMBI_INPUT
- outputs: BEAM_OUTPUT, AMBI_OUTPUT
- lights: none

- AZIMUTH_PARAM, ELEVATION_PARAM and their attenuverters exactly as STEREO IN's
  and PROBE's.
- AZIMUTH_CV_SWITCH_PARAM as STEREO IN's and PROBE's switch
  (`configSwitch(..., {"Positive = left (Ambisonic)", "Positive = right"})`),
  but with no panel widget: a menu item through `appendParamMenu()`, as
  FOLLOW's and PROBE's menu settings. Being a parameter, it is saved with the
  patch, reset by "Initialize" and undoable, which SOURCE4 IN's JSON flag is
  not. Randomization disabled on it.
- DRY_WET_PARAM and DRY_WET_CV_PARAM exactly as FLIP's
  (`configParam(DRY_WET_PARAM, 0.f, 1.f, 1.f, "Dry/wet", "%", 0.f, 100.f)`,
  `configParam(DRY_WET_CV_PARAM, -1.f, 1.f, 0.f, "Dry/wet CV attenuverter",
  "%", 0.f, 100.f)`), and `configInput(DRY_WET_CV_INPUT, "Dry/wet CV")`.
- CUT_PARAM: `configSwitch(CUT_PARAM, 0.f, 1.f, 0.f, "Mode", {"Keep",
  "Cut"})`.
- ORDER_PARAM and PATTERN_PARAM exactly as BEAMS OUT's (same names and values,
  `ORDER_TEXT`, `ORDER_NAMES`, `PATTERN_NAMES` shared rather than copied),
  edited through `ParamChoice` displays and the menu. Randomization disabled on
  them.
- `configInput(LEVEL_INPUT, "Level")` with a description saying it is normalled
  to 10 V.
- `configBypass(AMBI_INPUT, AMBI_OUTPUT)`.

The 3D view mode is a UI state saved in `dataToJson()` / `dataFromJson()`, as on
BEAMS OUT.

### Processing

Reuse the kernels: `sp4t::AmbiBeamformer` with one beam, and
`sp4t::AmbiEncoder` with one source, both with their gain interpolation over 32
samples, so that a moving target or a pattern change does not zip.

At control rate (every 16 samples, `dsp::ClockDivider`, as on every other
module of the plugin; the gain interpolation of the two kernels is its own 32
samples):

1. The input order from the channel count of the AMB cable (4, 9 or 16; under
   4, the outputs are silent).
2. The target direction from the knobs, CVs and the direction option.
3. The beamformer's order: min(ORDER, input order), the input order with AUTO;
   its pattern; its one beam direction.
4. The encoder's source direction, the same target, at the input order: the
   re-encoding uses every channel of the input, whatever the beam order, which
   is what makes the cancellation exact.
5. w from DRY/WET.

Per sample:

1. b = the beam (one dot product, at most 16 multiply-adds).
2. G from LEVEL (10 V when unpatched); BEAM out = b G.
3. F = the encoder's gains times b G (16 multiplies).
4. AMB out, channel by channel: (1 - w) in + w F in KEEP, in - w F in CUT.

About 50 multiply-adds per sample at order 3.

The beam and encoder gains interpolate over the same 32 samples from the same
direction, so a plane wave from a moving target still cancels in CUT up to the
step of one control block; a fast-moving target leaves a residue at the
speed of the motion, which is to be expected.

### Verification

A scratch test, as for the other kernels:

- a plane wave from the target, at orders 1, 2, 3 and with each pattern: in
  KEEP fully wet, AMB out equal to the input and BEAM out equal to its level;
  in CUT fully wet, AMB out below -90 dB
- the same with ORDER above the input order: still cancelled (the cap)
- CUT at half DRY/WET: the target 6 dB down
- a source off target: its level in KEEP and CUT against the pattern of the
  beam, at a few angles
- LEVEL unpatched: G = 1; at 5 V: half
- CPU at order 3
- `cppcheck` as described in CLAUDE.md.

### Things worth stating in the module documentation

- KEEP is a spatial band-pass, CUT a band-reject; ORDER and PATTERN set the
  width as a filter's Q does (PROBE's Q does the same for the measurement,
  continuously).
- The hole in CUT is as wide as the beam: sources near the target lose level
  and their images pull towards it. CUT wants the highest order the input
  carries.
- Hypercardioid and max-rE beams have side and rear lobes of inverted
  polarity. In KEEP, a sound in such a lobe comes out inverted at the target;
  in CUT it is *added* at the target rather than removed.
- ORDER cannot make the beam sharper than the input allows; above the input
  order it is capped.
- In CUT, BEAM carries what was removed and AMB everything else: a spatial
  splitter.
- DRY/WET in CUT is the depth of the cut.
- LEVEL is a VCA on the beam: PROBE's ON AXIS into it gates the filter by the
  presence of a source on target. A gated field (everything ducking together)
  is PROBE into a polyphonic VCA instead.
- FOLLOW into AZ and ELEV wants the azimuth direction on "Positive = left
  (Ambisonic)" and the attenuverters at 100%.

### Settled while implementing (2026-12-03)

- The beam's marker on the screen is the letter "B", after the BEAM output it
  comes out of (BEAMS OUT numbers its sixteen).
- The screen in CUT: the same marker, in the same beam green, with a thin
  circle around it. `AmbisonicDisplay::Source` gained a `ring` flag for that,
  drawn at 0.58 of the label size. A dimmed green was tried first and was not
  visible enough (Benoit, 2026-12-03); dimming is also awkward there, since the
  display sets the alpha of a source itself to fade the rear hemisphere, so it
  would have to be a darker colour rather than a transparent one.
- The inset is given the order actually applied, i.e. the capped one, so it
  comes up when a cable of a lower order caps ORDER. That is the opposite of
  BEAMS OUT, where the beam does not change with the cable; here it does.
- KEEP / CUT is crossfaded over 5 ms, at FLIP's ramp rate (asked for on
  2026-12-03, the switch being audibly clicky: fully wet with a source on
  target the two modes are a whole signal apart). The two are written as one
  pair of gains so that the crossfade costs nothing per channel:

      dry gain = 1 - w (1 - m)
      wet gain = w (1 - 2m)

  with m the crossfade, 0 in KEEP and 1 in CUT. It is the switch and not the
  ramp that the screen marker follows. The ramp jumps to its target while the
  module is idle, as FLIP's does.
- ORDER_TEXT, ORDER_NAMES and PATTERN_NAMES moved out of `SP4TBeamsOut.cpp` to
  `sp4t::BEAM_ORDER_TEXT`, `BEAM_ORDER_NAMES` and `BEAM_PATTERN_NAMES` in
  `AmbiBeamformer.hpp`, shared by the two modules.

Verified with a scratch program against the kernels (see the section above):
KEEP fully wet on target returns the input and 5 V on BEAM at every order and
pattern; CUT fully wet leaves the input 130 dB down, including with ORDER above
the order of the input; CUT at half DRY/WET takes the target down 6.02 dB;
LEVEL at 5 V halves the beam and at 0 V leaves the field untouched; the beam
off axis matches `beamResponse()` at every angle and pattern, inverted lobes
included. Throwing the switch fully wet on a 440 Hz source on target, the
largest step of the output falls from 4.58 V to 0.288 V, which is the slope of
that sine itself, i.e. the discontinuity is gone.
