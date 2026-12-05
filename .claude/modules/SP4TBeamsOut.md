# SP4TBeamsOut Module

## Description

A multi-beam Ambisonic decoder: up to 16 virtual microphones (beams) pointed
in arbitrary directions.

The module takes an ambisonic input signal (polyphonic cable) and outputs one
signal per beam, i.e., what a virtual microphone of the chosen pattern would
pick up at the centre of the scene, pointed in the direction of that beam.
Inspired by SPARTA's Beamformer
(https://leomccormack.github.io/sparta-site/docs/plugins/sparta-suite/#beamformer)
and built on the same SAF beam weights (cardioid, hypercardioid and max-rE
weighted hypercardioid), but with at most 16 beams and no latency (purely
time-domain processing, sample per sample).

All the beams share one pattern and one order. The order sets how sharp the
beams are (about 30 to 40% narrower per order), the pattern how width is traded
against side and rear pickup:

- Cardioid: widest, a null straight behind and no inverted lobe.
- Hypercardioid: sharpest, with the largest side and rear lobes, some of them
  of inverted polarity.
- Max-rE: in between, with much smaller side lobes than the hypercardioid.

At order 1, these are the classic first-order microphone patterns (cardioid,
hypercardioid, and close to a supercardioid for max-rE), so the module can
render the virtual capsules of a real Ambisonic microphone (e.g., the four
capsules of a tetrahedral microphone). For a coincident stereo pair with a
continuously variable first-order pattern, see XY-MS Out.

As in Channels Out, the beam directions are fixed: there is no CV control over
them. To steer the beams, rotate the sound field before this module (Rotate
module). The azimuth and elevation of each beam are typed in a table of text
fields on the panel, which is also filled from a few presets of Ambisonic
microphone array geometries.

Each beam has its own output jack, and all of them are also available together
on a polyphonic output jack. Both always carry the same beams, in the same
order.

Naming: C++ `SP4TBeamsOut`, slug `SP4T-Beams-Out`, panel title
"SP4T · BEAMS OUT". The control that loads a set of beam directions is called
LAYOUT, as on Channels Out and Channels In, and the sets it offers presets.

## Specifications

- Width: 14 HP
- 1 AMB Ambisonic jack input (polyphonic)
- 16 audio jack outputs, one per beam (1 to 16)
- 1 POLY audio jack output (polyphonic), carrying beams 1 to N where N is the
  highest used beam (see below)
- 16 LEDs, one per beam output jack
- 4 LEDs showing the current page of the beam table
- 4 buttons (`SP4TActionButton`, the variant with no lit state):
  - previous / next layout
  - previous / next page of the beam table
- 1 screen: 3D view of the beam directions, with an inset showing the beam
  pattern (see below)
- 3 displays (`LedDisplayChoice`), each opening its menu when clicked:
  - LAYOUT: name of the current layout preset, or "Custom"
  - ORDER: beam order, AUTO (default: the order of the input), 1, 2 or 3
  - PATTERN: Cardioid (default), Hypercardioid, Max-rE
- 1 beam table: 16 rows (beams), 4 rows per page, 4 pages always reachable.
  Columns:
  - BEAM: beam number (not editable)
  - AZ: azimuth, text field (-180 to 180 degrees, positive to the left)
  - ELEV: elevation, text field (-90 to 90 degrees, positive to the top)
- Right-click menu options:
  - layout (same list as the LAYOUT display menu)
  - beam order (same as the ORDER display menu)
  - beam pattern (same as the PATTERN display menu)
  - 3D view mode (same options as the Channels Out, Source4 In and Stereo In
    modules)
  - source label size (choice of 60, 80, 100 or 120%, as in Stereo In)
  - show current page only (off by default, as in Channels Out)
- Right-click menu of a table row: clear beam (back to unused)

### Presets

Geometries of Ambisonic microphone arrays, with generic names (no product
names). Larger arrays (e.g., 19 or 32 capsules) need more than 16 beams and are
left out. Each preset uses the same directions, in the same order, as the
Channels Out preset of the same solid (`ChannelLayout.cpp`), so that a beam
layout and a speaker layout of the same solid match channel by channel.

| Preset      | Beams | Directions (azimuth, elevation), in beam order |
|-------------|-------|------------------------------------------------|
| Tetrahedral (default) | 4 | (45, 35.26), (-45, -35.26), (135, -35.26), (-135, 35.26): front-left-up, front-right-down, back-left-down, back-right-up, i.e., the capsules of a tetrahedral (A-format) microphone, in the usual A-format order |
| Octahedral  | 6     | (0, 0), (90, 0), (180, 0), (-90, 0), (0, 90), (0, -90): front, left, back, right, up, down |
| Cubic       | 8     | (±45, 35.26) and (±135, 35.26) on the top face, then the same four directions at -35.26 on the bottom face (front-left, front-right, back-left, back-right) |
| Icosahedral | 12    | up (0, 90); upper ring at elevation 26.57, azimuths 0, 72, 144, -144, -72; lower ring at elevation -26.57, azimuths 36, 108, 180, -108, -36; down (0, -90) |

35.26 is the elevation of a cube vertex (`CUBE_ELEV` in `ChannelLayout.cpp`)
and 26.57 that of an icosahedron vertex (`ICO_ELEV`), to the precision used
there.

A preset sets the directions of all 16 beams; the beams it does not use become
unused. A preset does not change the order or the pattern. The LAYOUT display
shows the name of the preset that matches the current beams, if any, else
"Custom".

## Panel design

The design of the panel is done in the SP4TBeamsOut SVG files (prototype:
`res/proto/SP4TBeamsOutTest01.svg`). It follows the Channels Out panel, with the
same two parts:

- On the left, from top to bottom:
  - the 3D view screen: exactly the same size and place as in Channels Out
    (45.6 x 34.039 mm at (1.728, 11.5) mm)
  - LAYOUT label, then the layout display between the previous / next layout
    buttons, with small triangles between each button and the display (as the
    layout row of Channels Out, 0.4 mm higher)
  - ORDER and PATTERN labels, then their two displays on one row: ORDER above
    the AMB jack column, PATTERN above the PAGE column, so that they line up
    with the bottom row
  - BEAM / AZ / ELEV column labels above the table screen. The table is 26.2 mm
    high (Channels Out: 29.6 mm) and sits close to the PAGE controls below, so
    that they read as one group.
  - the bottom row: the AMB input, then the page controls (previous / next page
    buttons around the 4 page LEDs). The AMB, PAGE and POLY labels share the
    same baseline (y = 107.4 mm, jacks at y = 114 mm, as in the other modules).
- On the right: a grouping block holding the 16 beam output jacks on a 2 x 8
  grid, numbered row by row, each number label centered above its jack with
  the LED at its left. The POLY output is at the bottom of the block. All these
  outputs use plain PJ301M jacks, as they carry beam signals and not an
  ambisonic signal.

Positions of the left column, in mm (y of the label baselines, and top y and
height of the displays):

| Item | Label baseline | Display / table |
|------|----------------|-----------------|
| LAYOUT | 50.0 | x 10.728, y 51.0, 27.6 x 6.0; buttons at (6.528, 54.0) and (42.528, 54.0) |
| ORDER | 61.8 (x 8.756) | x 1.728, y 63.0, 14.056 x 6.0 |
| PATTERN | 61.8 (x 32.628) | x 17.928, y 63.0, 29.4 x 6.0 |
| BEAM / AZ / ELEV | 74.0 (x 5.728 / 19.128 / 37.928) | table: x 1.728, y 75.4, 45.6 x 26.2 |

### Beam table

As the channel table of Channels Out, without the LFE column. Each row is in
one of two states:

- beam: AZ and ELEV show their values (one decimal)
- unused: dim beam number and dim "---" placeholders in both fields

Editing rules (as in Channels Out):

- Typing a value in the AZ field of an unused row sets its ELEV to 0, and the
  other way round, so that a row is never half set.
- Emptying a field and pressing Enter, or "Clear beam" in the row menu, makes
  the row unused.
- A value is parsed and clamped when Enter is pressed or when the field loses
  the focus. If it cannot be parsed, the field goes back to its last value.
- Tab / Shift-Tab move along AZ and ELEV fields and flip to the next / previous
  page past the last / first row of a page.

Columns, in mm from the left edge of the table (centre, width): BEAM (4.0,
8.0), AZ (17.4, 16.0), ELEV (36.2, 16.0).

Any edit that leaves the beams different from all presets shows "Custom" in the
LAYOUT display.

### ORDER display

Shows the selected value only: "AUTO", "1", "2" or "3". The order actually used
is visible in the beam pattern inset (see below).

- AUTO: the beams take the order of the input (1, 2 or 3, from the number of
  channels of the AMB cable), i.e., the sharpest beams the input allows, at
  full level.
- 1, 2 or 3, lower than or equal to the input order: the beams are exactly
  those of that order, at full level. The higher input channels are not used
  (wider beams, on purpose).
- 1, 2 or 3, higher than the input order: as in SAF, the missing input channels
  count as zero. In words for the module documentation:

  > The beams can't be sharper than the input signal allows. If ORDER is set
  > higher than the order of the input, the beams come out quieter (up to 12 dB
  > with hypercardioid) and their shape changes slightly, with more sound
  > picked up from behind. Use AUTO to always get the sharpest beams the input
  > allows, at full level.

  For reference, the level drop in the look direction:

  | Pattern | Order 2 on order-1 input | Order 3 on order-1 input | Order 3 on order-2 input |
  |---|---|---|---|
  | Cardioid | -1.6 dB | -3.1 dB | -0.4 dB |
  | Hypercardioid | -7.0 dB | -12.0 dB | -5.0 dB |
  | Max-rE | -4.1 dB | -7.8 dB | -2.4 dB |

  The hypercardioid keeps exactly the shape of the lower order (it is only
  quieter). The cardioid and max-rE come out a bit narrower than a proper beam
  of the lower order, with a larger rear lobe of inverted polarity (about
  -11 dB for an order-3 cardioid on a first-order input, which has no rear lobe
  at its proper order).

### 3D view screen

Reuse `AmbisonicDisplay`, with the same view modes, settings and menu as
Channels Out and Source4 In. Show the used beams only, labeled with their beam
number, in Ayu green (#AAD94C, the third input colour of Mix3, which becomes a
shared constant next to `CHANNEL_COLOR` in `ChannelLayout.hpp` instead of a
local one in `MixMeterDisplay.cpp`). With no beam at all, the screen says so
("NO BEAM", as "NO DIRECTIONAL CHANNEL" in Channels Out).

#### Beam pattern inset

All beams share one pattern and one order, so instead of drawing a lobe per beam
(too dense), the screen shows one instance of the beam, in its bottom-left
corner (where Channels Out shows its LFE note, which this module does not have):

- The horizontal cross-section of the beam (polar plot), as seen from above,
  pointing up (front), whatever the view mode or the camera of the 3D view.
- dB scale, from 0 dB at the outer edge of the inset down to a -30 dB floor at
  the pivot. A linear scale would make orders 2 and 3 of the three patterns
  look alike: what sets them apart is the side and rear lobes, which are tiny
  in linear.
- No graticules, no axes, no text: the ORDER and PATTERN displays name the
  setting. A small dot marks the pivot (the listening point).
- The card is about 19 x 17 mm, at the same margins from the screen corner as
  the LFE note of Channels Out: only up for a moment, it is drawn big enough to
  read the side and rear lobes off it, with a wide margin (a quarter of the
  radius of the plot) between the lobes and its rim. The rear lobes reach about
  as far as the front at -30 dB, so the pivot sits at about 60% of the height
  of the plot.
- Drawn on a card of its own, over the view: a rounded rectangle filled with
  the screen colour and rimmed with the outline weight of the views, so that it
  hides what is under it rather than tangling with it. A bare outline under the
  graticules was tried first and read as one more curve of the plot, and in the
  XY/Z view it landed on the circle of the directions, which is about its own
  size.
- Because it covers a good part of the directions, it is only up when it has
  something to say: for two seconds whenever the beam it draws changes -- the
  pattern, or the order of the beams, which with AUTO is the order of the input
  -- fading in and out over about 0.15 s. Never of its own accord: a module
  being loaded or put down does not bring it up, which would otherwise get in
  the way of screenshots for no gain. Revealing it on hover instead was tried
  and dropped: the card has to be asked for by what the module does, not by
  where the pointer happens to be.
- On its own ground the beam is drawn plainly: the beam green at 0.9 alpha with
  a 0.15 fill, lobes of inverted polarity in the same green at 0.45 and no fill
  -- a plain dim line, the dashes of the smaller XY-MS Out plot only looking
  ragged at this size. Use the same drawing as that screen all the same: move
  `strokeRun()` out of `MicPatternDisplay.cpp` into a shared helper that takes
  the colours of the two polarities and whether the inverted one is dashed, so
  that the two modules draw patterns alike.
- Shows the beam ORDER and PATTERN ask for, i.e. the ideal beam of that order
  and pattern, and with AUTO the beam of the order of the input. Not what an
  ORDER above the order of the input actually comes out as: a lobe that changed
  shape and size when a cable changed, with neither setting touched, reads as a
  fault. That mismatch is documented instead (see the ORDER display).
- With no input cable, AUTO draws the beam of the order of the last connected
  input, order 1 until there has been one (not saved with the patch). A fixed
  ORDER draws that order.
- Nothing to draw in the module browser (no module): the card only answers a
  change of the beam, and there is none to make there.

## Implementation

### Beams and parameters

Each beam has three parameters with no panel widget (they are edited through
the table): azimuth, elevation and state (unused / beam), i.e., 48 parameters,
plus the order and pattern parameters (edited through their displays and the
menu). Being parameters, they are saved with the patch and the `.vcvm` presets,
reset by "Initialize" and undoable: every edit from the table and the displays
goes through a `history::ParamChange`. Disable randomization on all of them
(`randomizeEnabled = false`), otherwise "Randomize" would scramble the beams.

Enum order (do not change it once released):

- params: PREV_LAYOUT_PARAM, NEXT_LAYOUT_PARAM, PREV_PAGE_PARAM,
  NEXT_PAGE_PARAM, ORDER_PARAM, PATTERN_PARAM, BEAM_AZ_PARAM (x16),
  BEAM_ELEV_PARAM (x16), BEAM_STATE_PARAM (x16)
- inputs: AMBI_INPUT
- outputs: BEAM_OUTPUT (x16), POLY_OUTPUT
- lights: BEAM_LED_LIGHT (x16), PAGE_LED_LIGHT (x4)

The number of beams N is the highest used beam. The POLY output has N channels,
and beam jacks above N are not active. An unused beam at or below N (a gap)
outputs 0 V, on its jack and in the poly cable alike. Its LED stays off.

The current page and the last loaded preset are UI states, saved in
`dataToJson()` / `dataFromJson()`, as in Channels Out.

### Sharing the table with Channels Out and Channels In

Reuse `ChannelLayout` and its widgets (`ChannelTable`, `ChannelLayoutChoice`,
the screen note) rather than copying them. They need a few options, with
defaults that keep Channels Out and Channels In unchanged:

- no LFE: the state parameter has two values (Unused / Beam) and the table has
  no LFE column (column positions and table height given by the module)
- the preset list (Beams Out has its own four presets, which reuse the
  geometry of the Channels Out ones); what the presets are called on the panel
  does not vary, all three modules naming that control LAYOUT
- the item name used in parameter names, tooltips and menus ("Beam" instead of
  "Channel")
- the screen note: the beam pattern inset instead of the LFE note

### Beamforming

Do not use SAF's `beamformer` example processing: it works on frames of
`BEAMFORMER_FRAME_SIZE` samples, which adds latency. Apply the same beams
sample per sample, as a small reusable kernel `sp4t::AmbiBeamformer`
(`src/AmbiBeamformer.hpp/.cpp`), with the same structure as
`sp4t::AmbiEncoder` and `sp4t::AmbiStereoDecoder`: setters for the order, the
pattern and each beam direction, and no allocation after construction.

The beam weights are those of SAF (`beamWeightsCardioid2Spherical`,
`beamWeightsHypercardioid2Spherical` and `beamWeightsMaxEV`, rotated with
`rotateAxisCoeffsReal`). As these allocate, compute the same weights directly,
which is cheap enough for the audio thread. Let g_n (n = 0..N, N the order) be
the per-order weights, normalised so that sum(g_n) = 1, i.e., unity gain in the
look direction:

- cardioid: g_n = (2n+1) N! (N+1)! / ((N+n+1)! (N-n)! (N+1))
- hypercardioid: g_n = (2n+1) / (N+1)^2
- max-rE: g_n = (2n+1) P_n(cos(2.4068 / (N+1.51))), divided by their sum

(These are SAF's coefficients c_n with g_n = c_n sqrt((2n+1) / 4π).) The beam
response at angle γ from the look direction is then sum(g_n P_n(cos γ)).

Thanks to the SN3D addition theorem (sum over m of Y_nm(a) Y_nm(b) = P_n(cos γ)
for SN3D harmonics), the beams apply directly to the SN3D input, with no
normalisation conversion: the gain of input channel (n, m) for a beam looking
at direction d is

w_nm = g_n Y_nm(d)

with Y_nm the SN3D real spherical harmonics, i.e., `getRSH_recur()` (N3D, no
heap allocation for a single direction, as `AmbiEncoder` uses it) divided by
sqrt(2n+1). Check against SAF's weights, and that a source encoded at 5 V in the
direction of a beam comes out at 5 V on that beam, whatever the order and the
pattern.

The input order is given by the number of channels of the polyphonic cable (4,
9 or 16). The beam order N is the input order with AUTO, else the ORDER value.
The weights are those of order N (g_n of order N, n = 0..N):

- N lower than or equal to the input order: input channels above order N are
  not used.
- N higher than the input order: the weights of orders above the input order
  meet no input channel and are dropped, as SAF's beamformer does (it fills the
  missing channels with zeros). Do not renormalise what is left: the level
  drop is the documented behaviour.

The ORDER parameter is a switch with 4 values: 0 = AUTO (default), 1, 2, 3.
Output silence when the input has fewer than 4 channels.

Recompute the weights of a beam only when its direction, the order, the pattern
or the input order changes, at a control tick, and interpolate the gains over
32 samples, as the other kernels do (no zipper noise when switching the
pattern or loading a preset). Processing is one matrix product, at most 16 x 16
multiply-adds per sample.

Things worth stating in the module documentation:

- Hypercardioid and max-rE beams have side and rear lobes of inverted
  polarity: a sound in such a lobe comes out with its polarity flipped.
- The beams have ideal, frequency-independent patterns. With a recording from
  a real microphone array, the beams are less accurate at low frequencies (the
  higher orders of the recording being weaker there) and above the spatial
  aliasing frequency of the array.

### LEDs

The 16 beam LEDs are `SP4TSignalLight`s with the same settings as in Channels
Out (and the Gain module): peak of the beam output, full scale at 5 V with a
cube-root response, small glow (`haloSpread` of 1.5 px). The LEDs of unused
and inactive beams are off.

The 4 page LEDs show the current page of the beam table (one lit at a time).
