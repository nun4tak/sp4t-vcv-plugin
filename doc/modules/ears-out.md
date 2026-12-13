# SP4T Ears Out

```{image} ../images/modules_exported/SP4T-Ears-Out.png
:alt: SP4T Ears Out
:class: module-panel
```

*Decodes the sound field to headphones (binaural).*

A binaural decoder, for listening to the whole field over headphones. It has no
built-in head tracking, but you can use the [Rotate](rotate.md) module before it
to turn the scene.

Binaural decoding is aimed at monitoring with headphones: it is designed
assuming complete acoustic isolation between the left and right channels; it
also usually introduces phase shifts and/or applies distinct gain and
colouration between the L/R channels for simulating 3D perception. For other
kinds of monitoring or for further patching of the L/R outputs, it is
recommended to use another stereo decoder such as [Stereo Out](stereo-out.md),
[XY-MS Out](xy-ms-out.md) or [UHJ Out](uhj-out.md).

## Decoding options

Multiple decoding options are available via the module context menu. Note that
some algorithms are included here for completeness, but may not yield good
results or may have more latency.

- **Decoding method**: least-squares (the default), least-squares +
  diffuse-field EQ and spatial resampling keep the measured HRTF phase ;
  time-alignment and magnitude least-squares refit the magnitude above about 2
  kHz and do introduce extra latency.
- **Max-rE weighting**: a gain applied per ambisonic order. It widens the main
  lobe of the decode and lowers its side lobes: although a source is localised a
  little less sharply, less of the field reaches the ears from the wrong
  directions.
- **Diffuse-field covariance matching**: restores the high-frequency energy
  lost when decoding an input of finite spatial resolution.
- **Truncation EQ**: the same correction as a single gain curve, for the
  least-squares decoder only. It is skipped while covariance matching is on.

The last line of the context menu reports the latency of the decoder (for
informational purposes).

## Technical specifications

- **Width**: 4 HP
- **Inputs**:
  - AMB
- **Outputs**:
  - L, R
- **Context menu**:
  - Decoding method (`least-squares` — the default,
    `least-squares + diffuse-field EQ`, `spatial resampling`,
    `time-alignment`, `magnitude least-squares`)
  - Max-rE weighting (on by default)
  - Diffuse-field covariance matching (off by default)
  - Truncation EQ (on by default, for the `least-squares` method only)
  - Decoder latency, reported on the last line
