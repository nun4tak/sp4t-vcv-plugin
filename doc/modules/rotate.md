# SP4T Rotate

```{image} ../images/modules_exported/SP4T-Rotate.png
:alt: SP4T Rotate
:class: module-panel
```

*Rotates the whole sound field.*

An exact, lossless rotation of the 3D sound field encoded in the input ambisonic
signal **AMB**, around the three axes:

| Angle | Axis | What it does | Range |
|---|---|---|---|
| **Yaw** | Z (vertical) | turns the scene left/right | ±180° |
| **Pitch** | Y (left–right) | tilts the scene up/down | ±90° |
| **Roll** | X (front–back) | tilts the scene sideways | ±180° |

The three CV inputs are normalled from left to right, so one CV can drive all
three angles, each through its own attenuverter and `+`/`-` direction switch.

The screen shows the original X,Y,Z axes (grey) and the rotated X',Y',Z' axes
(orange).

## Technical specifications

- **Width**: 8 HP
- **Inputs**:
  - AMB
  - CVs: YAW, PITCH and ROLL (bipolar)
- **Outputs**:
  - AMB
- **Parameters**:
  - YAW, PITCH and ROLL knobs, each with a trim and sign switch
