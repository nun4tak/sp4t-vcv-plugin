# SP4T XY-MS Out

```{image} ../images/modules_exported/SP4T-XY-MS-Out.png
:alt: SP4T XY-MS Out
:class: module-panel
```

*Decodes the sound field to stereo with a pair of virtual coincident
microphones (X/Y or M/S).*

This module decodes the input sound field **AMB** with two coincident virtual
microphones placed at the centre of the sound field, in the horizontal plane.
The switch below the screen on the panel selects the kind of pair, X/Y or M/S:

- **X/Y**: two identical microphones with a pick-up pattern set by **PATTERN**
  (see below) and angled apart by **SPREAD** (the angle between each of them and
  the front axis).
- **M/S**: a mid microphone facing front and a side microphone, a figure-8
  facing left. **SPREAD** sets their balance, i.e., the stereo width — 0° is
  the mid microphone alone (mono), 45° the classic M/S balance, 90° the side
  microphone alone. **PATTERN** applies to the mid microphone only; the side one
  is always a figure-8.

The **L** and **R** outputs of this module always carry the left and right
stereo channels. In **X/Y** mode they correspond to the raw signals picked up by
the two virtual microphones, whereas in **M/S** mode they correspond to
Left/Right decoded from the Mid/Side raw signals.

The screen on the panel draws the pattern of each microphone in the horizontal
plane (lobes of inverted polarity are dashed).

The pair or microphones always faces front and there is no orientation control.
To aim or tilt it, turn the whole field with [Rotate](rotate.md) before this
module. For a decode to a pair of speakers, see [Stereo Out](stereo-out.md); for
headphones, [Ears Out](ears-out.md); for more than two microphones, or for
patterns sharper than a first-order one, [Beams Out](beams-out.md).

```{admonition} 1st-order, horizontal ambisonic channels
:class: note

The module takes an input signal of any order but uses only the first-order
horizontal channels (W, X and Y). The virtual microphones here pick up no more
than the first-order part of the sound field.
```

## Microphone pattern

**PATTERN** sweeps the pattern continuously from omni through cardioid and
hypercardioid to figure-8, so the classic coincident techniques (see below) are
all available from the same two knobs.

| Pattern | PATTERN | Front/rear pickup |
|---|---|---|
| Omni | 0 | equal all around |
| Subcardioid | 0.3 | front-weighted, no null |
| Cardioid | 0.5 | null at the rear |
| Supercardioid | 0.634 | nulls at ±125°, small inverted rear lobe |
| Hypercardioid | 0.75 | nulls at ±110°, larger inverted rear lobe |
| Figure-8 | 1 | nulls at the sides, rear lobe inverted |

The microphones have ideal patterns, the same at every frequency. A real
first-order microphone cannot deliver that: its pattern loses accuracy at high
frequencies.

## Usual techniques

The table below shows all the common coincident techniques this module can
reproduce, depending on the mode (X/Y or M/S), **PATTERN** and **SPREAD**.

| Technique | Pair | PATTERN | SPREAD | What it picks up | Mono compatibility |
|---|---|---|---|---|---|
| X/Y cardioid 90° | X/Y | 0.5 | 45° | Front-weighted, rear rejected. Stable, fairly narrow image, little room sound. | No inverted lobe, nothing cancels. |
| X/Y cardioid 110–135° | X/Y | 0.5 | 55–67.5° | Wider image, slightly weaker centre. | The centre drops a little. |
| X/Y super/hypercardioid | X/Y | 0.634–0.75 | 50–60° | Narrower, more focused image; the small rear lobes add some room sound. | Rear sources partly inverted, and partly cancelled. |
| Blumlein | X/Y (or M/S with a figure-8 mid) | 1 | 45° | Full 360° pickup. Accurate front image; the rear quadrant is mirrored (rear-left comes out on the right); room sound from every direction. | Side quadrants inverted between L and R: the reverb partly cancels and side sources disappear. |
| M/S cardioid | M/S | 0.5 | 30–60° | Natural image, width set by SPREAD; the centre stays at full level. | The mono sum is the mid microphone. |
| M/S hypercardioid | M/S | 0.75 | 30–60° | Less room sound, narrower centre. | The rear lobe of the mid is inverted; the sum is still the mid microphone. |
| M/S omni | M/S | 0 | 45° | The same as two back-to-back cardioids at ±90°: very wide, room sound from all directions, weak centre. | The mono sum is the omni mid. |
| M/S figure-8 | M/S | 1 | any | The same as an X/Y figure-8 pair at ±SPREAD (Blumlein at 45°). | As Blumlein. |
| Omni or subcardioid pair | X/Y | 0 / 0.3 | any | Omni gives the same signal on both outputs; subcardioid a narrow image with a lot of room sound. | Nothing cancels. |

All of these are coincident techniques: **L** and **R** differ in level and
polarity only, never in time, so nothing comb-filters in mono. What does cancel
in mono comes from the inverted lobes of the supercardioid, hypercardioid and
figure-8 patterns, which subtract what arrives in them.

In M/S mode, **SPREAD** does not change what reaches the mono sum — that is
the mid microphone, scaled down as the spread goes up — so the width can be
set without affecting mono compatibility. In X/Y mode it changes both the
width and the mono sum.

## Output level

Turning **PATTERN** up narrows the microphones, which then pick up less of a
diffuse field: up to 4.8 dB less at figure-8 than at omni. **Diffuse-field level
compensation** (context menu) takes that difference out, so that the overall
level stays about the same across the range of the knob. It is off by default,
the plain microphone behaviour being the reference.

## Technical specifications

- **Width**: 8 HP
- **Inputs**:
  - AMB
  - CVs: PATTERN and SPREAD (both unipolar)
- **Outputs**:
  - L, R
- **Parameters**:
  - PATTERN (0–1, default 0.5 = cardioid) and SPREAD (0–90°, default 45°)
    knobs, each with an attenuverter for its CV input
  - X/Y or M/S pair switch
- **Context menu**:
  - Diffuse-field level compensation (off by default)
