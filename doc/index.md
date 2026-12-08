# Nun4tak SP4T

A [VCV Rack](https://vcvrack.com/) plugin providing
[ambisonic](https://en.wikipedia.org/wiki/Ambisonics) 3D spatial audio modules.

SP4T modules also work as stereo effects, typically by encoding one or more
sources into a sound field, processing it by direction, then decoding it back to
L/R channels. This can move and shape a signal in ways simple panning and
[Mid/Side processing](ambisonics.md#generalization-of-midside-encoding) cannot,
especially when that movement uses all three dimensions.

A whole sound field travels on a single polyphonic cable, so it can be patched
as freely as anything else in Rack: decoded to directional channels, treated
with any other modules, then encoded back. This collection of modules covers
what handling a sound field needs: encoding one or many moving sources, round
tripping to and from directional channels, processing the field as a whole
(rotate, flip, blur, sharpen, focus), and a few utilities besides (sound field
visualizer, directional follower, spinner).

Ambisonic input/output signals use the ACN channel ordering and SN3D
normalization conventions (ambiX), unless otherwise specified. One cable carries
4 channels for 1st order, 9 for 2nd, 16 for 3rd.

```{toctree}
:maxdepth: 3

ambisonics
modules/index
```

## Code repository

The source lives at
[github.com/nun4tak/sp4t-vcv-plugin](https://github.com/nun4tak/sp4t-vcv-plugin),
under the GNU General Public License v3. Bugs, questions and ideas are welcome
in the [issue
tracker](https://github.com/nun4tak/sp4t-vcv-plugin/issues).

## Acknowledgement

Most of the ambisonic DSP in these modules relies on the [Spatial Audio
Framework](https://github.com/leomccormack/Spatial_Audio_Framework) (dual ISC /
GNU GPLv2 licence), which also powers the
[SPARTA](https://leomccormack.github.io/sparta-site/) audio plugins. Many thanks to
its developers for making it publicly available!

The [UHJ Out](modules/uhj-out.md) module is implemented thanks to the
[HIIR](http://ldesoras.free.fr/prod.html) library (WTFPL, vendored in this
repository).
