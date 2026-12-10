# SP4T Mute

```{image} ../images/modules_exported/SP4T-Mute.png
:alt: SP4T Mute
:class: module-panel
```

*Mutes or unmutes ambisonic channels.*

The same grid as [Gain](gain.md), with one button per channel instead (muting
fades very quickly, avoiding clicks).

The switch selects the behaviour of the buttons and CV inputs: MOM
(momentary / gate) or LATCH (latching / trigger, the default).

```{admonition} For experimental purposes only
:class: warning

Ambisonic channels are not like regular "speaker" audio channels! Muting single
channels here affects the spatial image of the sound field.

To mute the sound field in arbitrary directions, first decode the ambisonic
signal into directional audio channels with
[Channels Out](channels-out.md) (SAD decoder), mute some of those and then
encode them back with [Channels In](channels-in.md), using the same layout.
```

## Technical specifications

- **Width**: 10 HP
- **Inputs**:
  - AMB
  - CVs: one per ambisonic channel (gate or trigger)
- **Outputs**:
  - AMB
- **Parameters**:
  - 16 mute buttons, one per ambisonic channel
  - Trigger mode switch (MOM or LATCH, the default)
