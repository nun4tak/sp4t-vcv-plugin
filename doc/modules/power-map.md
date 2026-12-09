# SP4T Power Map

```{image} ../images/modules_exported/SP4T-Power-Map.png
:alt: SP4T Power Map
:class: module-panel
```

*A map of where the sound comes from.*

Shows, on a large screen, how much sound arrives from each direction of the
sphere, as a colour map. It only looks: the input is passed through to the
**AMB** output unchanged and with no latency, so the module can sit anywhere in
a patch, in line with the signal it watches. There is no CV output — this is a
display; [Follow](follow.md) is the module that tracks a direction.

The idea is SPARTA's PowerMap, built on the same
[Spatial Audio Framework](https://github.com/leomccormack/Spatial_Audio_Framework)
maps, with one difference: the map is computed from a single broadband
covariance matrix instead of one per frequency band. No filterbank and no frame
means no latency and very little work on the audio thread, which only
accumulates that matrix. The maps themselves are computed on a thread of their
own, about sixty a second, and only while the screen is on show.

**VIEW** picks the projection, either from the display (click it) or from the
right-click menu:

| View | |
|---|---|
| Hammer (the default) | the whole sphere in one equal-area oval, the front in the middle and the left on the left, so areas compare honestly across the map |
| Circles | three discs side by side: the side view seen from the right of the listener (front on the right), the top view seen from above (front up, left on the left) and the front view seen from behind the listener (left on the left). Each carries the two axes of its own view as arrows, as the screens of the encoders do, and folds two hemispheres onto itself, showing the louder of the two along every line of sight, so no source is ever hidden behind another |
| Cartesian | azimuth across, from 180° on the left to −180° on the right with the front in the middle, and elevation up the side. The flattest to read, at the price of poles stretched the whole width |

**METHOD** picks how the map is computed. The first two are beamformers and
give true relative levels; the last two are subspace methods, whose peaks say
where sources are but not how loud they are:

| Method | |
|---|---|
| PWD (the default) | plane-wave decomposition: the power a beam steered in each direction picks up, using the same max-rE weights as [Beams Out](beams-out.md). The honest one, and the blurriest |
| MVDR | minimum-variance distortionless response: a beam that nulls whatever else is in the field, so sharper than PWD, and still a power |
| MUSIC | a subspace method: very sharp peaks at the source directions |
| Min-norm | a subspace method like MUSIC, with sharper peaks still |

**RANGE** sets the dynamic range on screen, from the top of the colour scale
below the map down to its floor at the left end, 10 to 60 dB, 35 dB at twelve
o'clock. That default suits the absolute scale the screen starts on: a field at
full level fills most of the scale, and a quiet one dims away rather than
falling off the bottom at once.

On the **relative** scale the two families of methods want opposite ends of the
knob, so it is the control to reach for first after changing **METHOD**. A
beamformer map is wide: with two sources at 3rd order about a quarter of the
sphere sits within 12 dB of the peak, and at 1st order a beam covers so much of
the sphere that nearly all of it does — turn **RANGE** down to about 12 dB or
the map is bright everywhere and flat. The subspace maps are the other way
round: their peaks are so narrow that at 3rd order under a thousandth of the
sphere sits within 12 dB of the peak, so they want 36 to 48 dB before anything
but the peaks shows at all.

What 0 dB at the top of the scale means is the **Scale** entry of the
right-click menu:

- **Absolute** (the default) reads the map against a fixed 5 V RMS, the
  full-scale audio level of the plugin's meters, so a quiet sound field shows
  as a quiet sound field and the map goes dark when the sound stops. A source
  at Rack's 5 V peak is a sine of 12.5 V², so it reads −3 dB, as it would on
  any RMS meter; halving its level moves the map 6 dB down the colour scale.
  This works because PWD and MVDR are genuine powers: the peak of the map is
  the mean square a virtual microphone pointed that way would pick up.
- **Relative** normalizes the map to its own peak: 0 dB is the loudest
  direction, whatever the loudness of the field. A quiet field and a loud one
  with the same sources then give exactly the same map, which is what you want
  for reading the *shape* of a field at any gain.

MUSIC and min-norm have no level in them at all — a pseudo-spectrum is not a
power — so they are read against their own peak whichever is selected. The
right end of the colour scale says which is in force: **0 dB** on the absolute
scale, **PEAK** otherwise.

A field below about −100 dB re 5 V counts as silent, and the map is then blank
on either scale.

**TIME** is how long the covariance matrix is averaged over, i.e. how fast the
map follows the sound: 5 ms to 2 s on a logarithmic scale, 100 ms at twelve
o'clock. Short times twitch with every transient; long ones settle into the
average direction of a moving source.

The sixteen LEDs under the right end of the screen are the ACN channels of the
input, one column per order — four, then five, then seven — each showing the
level of its channel. How many columns light up is the order of the signal on
the cable: four LEDs for 1st order, nine for 2nd, all sixteen for 3rd.

**FREEZE** holds the map on screen. The switch beside its CV input sets what the
button and the input do: in **LATCH** a click or a trigger toggles the freeze,
in **MOM** the map is frozen only while the button or the gate is held. The CV
sets the state of the button, as a click does, so the lit cap always shows
whether the screen is frozen, and the freeze is saved with the patch. The
analysis carries on in the background while frozen, so unfreezing shows the
current sound field at once; **RANGE**, the view and the colour map still apply
to the frozen map.

The right-click menu holds the rest:

- **Analysis order**: **AUTO** by default, i.e. the order of the input, which is
  the sharpest map it allows. Setting 1, 2 or 3 below that gives the map that
  order of input would have produced, deliberately blurrier; above it there is
  nothing to analyse, so it is clamped.
- **Number of sources (MUSIC / min-norm)**: how many sources those two assume,
  1 to 8 (capped at half the number of input channels, as in SAF). Greyed out
  with PWD and MVDR, which have no use for it.
- **High-pass** (off, 100, 200 or 500 Hz) and **low-pass** (off, 2, 4 or 8 kHz)
  restrict the analysis to a frequency range — e.g. to keep rumble out of the
  map. They are 2nd-order Butterworth filters applied equally to every channel,
  so they never distort the field, and they change nothing of the **AMB**
  output.
- **Scale**: **Absolute** (the default) or **Relative**, as above.
- **Colour map**: **Inferno** (the default) is matplotlib's perceptually
  uniform map, which runs from a near-black that blends into the screen up
  through purple and orange to a pale yellow; equal steps of colour are equal
  steps of level, so levels can be read off the scale. **Ayu** runs from the
  screen colour showing through, via blue and green, to orange and red:
  deliberately not uniform, so that most of a subspace map shows in blue and
  only the centres of its peaks reach the warm colours.
- **Show map labels** turns the direction names and the graticule numbers off;
  the graticule itself stays.

Worth knowing when reading a map:

- It shows directions, not distances — like ambisonics itself.
- How sharp it can get depends on the order of the input. At 1st order every
  method is blurry, and PWD shows little more than the main direction.
- PWD steers a **max-rE** beam rather than the maximum-directivity
  hypercardioid SPARTA uses. Its main lobe is a little wider, but its side and
  rear lobes are far smaller — and squaring a beam into a power shrinks them
  again — so a loud source no longer leaves a ghost of itself on the far side
  of the map. The levels it reports are unaffected.
- MUSIC and min-norm assume a number of sources: with too few, a source can
  vanish from the map; with too many, spurious peaks appear. Their height means
  nothing — use PWD or MVDR to compare levels.
- The analysis is broadband, so sources playing the same signal (a sound and
  its reflections, or one mono source panned to two places) look like one to
  MVDR, MUSIC and min-norm, which can then put the peak between them.
- On the **relative** scale, and always with the subspace methods, how much of
  the map lights up is **RANGE** and not level: the map is normalized to its
  own peak, so a quiet field looks exactly like a loud one. Turn **RANGE** down
  until the lobes stand out.
- The screen says "NOT AMBISONIC" for a cable with fewer than 4 channels. With
  nothing patched it shows the empty graticule, and a silent field leaves the
  map blank.

## Technical specifications

- **Width**: 18 HP
- **Inputs**:
  - AMB
  - CV: FREEZE (gate or trigger)
- **Outputs**:
  - AMB, the input passed through unchanged
- **Parameters**:
  - RANGE (10 to 60 dB, default 35 dB) and TIME (5 ms to 2 s logarithmic,
    default 100 ms) knobs, both centred on their default
  - VIEW (cartesian, Hammer, circles) and METHOD (PWD, MVDR,
    MUSIC, min-norm) displays (dropdowns)
  - FREEZE button, with a MOM / LATCH switch
- **LEDs**:
  - 16, one per ambisonic channel of the input
- **Context menu**:
  - Display options: scale (`absolute`, 0 dB = 5 V RMS — the default,
    `relative to the peak of the map`), colour map (`Inferno` — the default,
    `Ayu`), show map labels (on by default)
  - View (`cartesian`, `Hammer` — the default, `circles`)
  - Method (`PWD` — the default, `MVDR`, `MUSIC`, `min-norm`)
  - Analysis order (`auto` — the default, `1st`, `2nd`, `3rd`)
  - Number of sources (MUSIC / min-norm) (1 to 8, 1 by default)
  - Analysis band: high-pass (off — the default, 100 Hz, 200 Hz,
    500 Hz), low-pass (off — the default, 2 kHz, 4 kHz, 8 kHz)
