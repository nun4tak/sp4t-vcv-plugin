# SP4T Follow

```{image} ../images/modules_exported/SP4T-Follow.png
:alt: SP4T Follow
:class: module-panel
```

*Tracks the Direction of Arrival (DoA) of a source in the sound field.*

This analyser module estimates the direction from which the strongest sound of
the input **AMB** field arrives -- i.e., its **Direction of Arrival** (DoA) --
returned via the bipolar CV outputs **X**, **Y**, **Z** (unit vector) and
**AZ**, **ELEV** (direction angles) after applying **SLEW**.

```{note}
Read the [section below](DoA-estimation) to better understand how this module
behaves and to what exactly DoA corresponds, there are some caveats!

Here is a short and practical summary: FOLLOW performs reliably when the input
sound field is clearly dominated by a single source / plane wave (e.g., a mono
point source encoded with [Stereo In](stereo-in.md), or a single voice that
is clearly distinct from the diffuse ambience it has been recorded in).
Otherwise, the behaviour of this module may appear erratic, depending on the
input sound field. A higher-order ambisonic sound field (and higher
*analysis order* settings) can mitigate this... unless that
erratic behaviour is the desired effect!
```

The module screen shows two dynamic arrows:

- grey-ish arrow: the *analysis* direction ("instantaneous" reaction, bounded by
  the *analysis time*).
- green arrow: the *slew* direction (equal or slower reaction time), which is
  the one returned via the CV outputs.

The slew arrow catches up with the analysis arrow by travelling along great
circles on the sphere (shortest path), such that **X**, **Y**, **Z** always
represent a unit vector. The overall travelling time is set via **SLEW** and the
switch selects how the angle left to travel decreases over time, as drawn by the
two icons beside it:

- linear: constant angular speed
- exponential: fast at first, then levelling off

The **SLEW** knob has a logarithmic interval between 1 ms and 10 seconds (default:
100 ms, at twelve o'clock). The CV input is bipolar: a ±5 V CV signal sweeps the
whole range from the default value.

The unipolar CV output **D/T** (Direct-to-Total energy ratio) represents how
"focused" the field is. An output of +10 V corresponds to a single, coherent
source while 0 V corresponds to a diffuse field (well... that's true for a single
plane wave dominated sound field analysed at order 1, but not necessarily true
for a complex sound field analysed at higher orders, see below).

In the absence of an input ambisonic signal (no cable connected to **AMB**,
nothing to analyse), the analysis direction is reset to the front (both **AZ**
and **ELEV** equal 0). When the input becomes silent, it stays at the last
estimated DoA and **D/T** falls back to 0.

**FREEZE** holds the slew direction and its CV outputs, while the analysis is
still running (note: **D/T** output is not frozen). A frozen direction stays
frozen even when pulling the **AMB** cable (no reset). The default behaviour of
the **FREEZE** button (CV) is latching (trigger) and can be changed to momentary
(gate) via the context menu.

(DoA-estimation)=
## How DoA estimation works and some important caveats

DoA is the direction of an intensity vector, which represents the net direction
of active acoustic energy flow, derived from sound pressure and particle
velocity and measured over a given time interval (i.e., the *analysis time*).
The computation of that vector depends on the *analysis order*:

- At 1st order, the pseudo-intensity vector (PIV) is computed directly from the
  full-sphere sound field.
- At 2nd and 3rd orders: the sphere is first partitioned into sectors by
  beamforming (max-rE weighting -- 4 sectors at order 2 and 9 sectors at order
  3). An intensity vector is then computed in each of those sectors and the one
  with the maximum energy is finally retained. This technique is called
  Spatially Localized Active Intensity (SLAI).

The computed intensity vector doesn't always point to a real sound source. In
complex sound fields, it may have different meanings, e.g.,

- Two or more similar sources at distinct directions: the direction of the
  intensity vector is a "virtual" centroid direction (average weighted by the
  energy of each source) that doesn't point to any of the real sound sources.
- Similar sources opposite each other (e.g., reverberant rooms or near
  reflective boundaries, a mono source spread and encoded with [Stereo
  In](stereo-in.md)): those sources cancel each other such that PIV's length
  tends towards zero with no meaningful direction, i.e., there's no apparent
  energy flow (standing waves). **D/T** also tends towards zero.
- Diffuse field (e.g., isotropic background noise or late reverberation): those
  uncorrelated sources may carry significant total acoustic energy, but because
  they arrive equally from all directions, their directional components cancel
  out over time. PIV's length and **D/T** both approach zero in a diffuse field
  regardless of how loud the diffuse energy is.

In the first two cases above it is recommended to set *analysis order* to 2, 3
or **AUTO** (via the context menu), since estimating the intensity vectors
independently per sector reduces the risk of interference caused by those
multiple sound sources. In the third case (diffuse field), higher order analysis
will raise the value of **D/T** (computed from the retained sector, here
providing a directional value), which may not be what you expect. Note that
*analysis order* is capped by the order of the input ambisonic field.

Another way to improve the quality of tracking in complex sound fields is to
adjust the low and high frequencies of the *analysis band* (via the context menu
as well) in order to better isolate the source to track from the rest of the
sound field. Those frequencies are used to filter the input field before it is
passed to the DoA estimator.

The *analysis time* can also be changed with the context menu. By default it is
short (20 ms), which works well with single source input sound fields. A longer
time may work better with several sources or diffuse fields.

## Technical specifications

- **Width**: 8 HP
- **Inputs**:
  - AMB
  - CVs: SLEW (bipolar), FREEZE (gate or trigger)
- **Outputs**:
  - CVs: X, Y, Z, AZ and ELEV (bipolar), D/T (unipolar)
- **Parameters**:
  - SLEW (1 ms to 10 s logarithmic, default 100 ms) knob
  - Slew mode switch (linear, the default, or exponential)
  - FREEZE button
- **Context menu**:
  - Analysis order (`auto` — the default, `1st`, `2nd`, `3rd`)
  - Analysis time (10 ms, 20 ms — the default, 50 ms, 100 ms)
  - Analysis band: high-pass, low-pass (both off by default)
  - Freeze button and CV (`momentary / gate`, `latching / trigger` — the
    default)
