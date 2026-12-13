# Nun4tak SP4T

Nun4tak SP4T (pronounced "Nunatak Spat") is a [VCV Rack](https://vcvrack.com/)
plugin providing [ambisonic](ambisonics.md) 3D spatial audio modules.

SP4T modules also work as **stereo effects**, typically by encoding one or more
sources into a sound field, processing it by direction, then decoding it back to
L/R channels (binaural or as a pair of virtual speakers or microphones). This can
move and shape a signal in ways that go far beyond simple panning and [Mid/Side
processing](ambisonics.md#generalization-of-midside-encoding), especially when
that movement uses all three dimensions.

A whole sound field is carried over **a single polyphonic cable** [^1], so it
can be patched (almost) as freely as anything else in Rack: decoded to
directional channels, treated with any other modules, then encoded back. This
collection of modules provides all the basic functionality needed to create and
manipulate a sound field: encode one or many moving sources, round trip to and
from directional channels, process the field as a whole (rotate, flip, blur,
sharpen, focus), and a few utilities besides (sound field visualizer,
directional follower, spinner, insert effect).

In the spirit of modular synthesis, each module of this collection has a
well-defined purpose with a carefully designed panel interface and
CV-controllable parameters. These modules are designed together for flexible
and creative patching.

```{figure} images/sp4t-modules-20261213-indexed.png
:scale: 100%
:name: fig:all-modules
:alt: All SP4T modules
:class: custom-figure-spacing

All modules of the SP4T plugin.
```

[^1]: Ambisonic input/output signals use the ACN channel ordering and SN3D
normalization conventions (ambiX), unless otherwise specified. One cable carries
4 channels for 1st order, 9 for 2nd, 16 for 3rd.

## Getting Started

Pick one of the following pages depending on what you already know about
Ambisonics and on what you want to do with the plugin.

```{container} start-cards

- ![](images/icons/ambisonics.svg)
  [Introduction to Ambisonics](ambisonics.md)  
  For those who are not familiar with Ambisonics yet...
- ![](images/icons/headphones.svg)
  [](coming-from-ordinary-audio.md)  
  For those who are familiar with mono/stereo processing and want to know what
  to use for doing similar processing on a sound field...
- ![](images/icons/book.svg)
  [SP4T Module Reference](modules/index.md)  
  For those who just want to read the manual...
- ![](images/icons/idea.svg)
  [](patching-tips-and-ideas.md)  
  For those who don't know how to start patching with SP4T modules...
```

## Contents

```{toctree}
:maxdepth: 3
:includehidden:

getting-started
ambisonics
coming-from-ordinary-audio
modules/index
patching-tips-and-ideas
```

## Discussion Forum

Feel free to join the discussion about this plugin in the VCV Community forum: 

- [Announcements thread](https://community.vcvrack.com/t/nun4tak-sp4t-releases/26348)
- [Development thread](https://community.vcvrack.com/t/nun4tak-sp4t-development/26247)

## Code repository

The source lives at
[github.com/nun4tak/sp4t-vcv-plugin](https://github.com/nun4tak/sp4t-vcv-plugin),
under the GNU General Public License v3. Bugs, questions and ideas are welcome
in the [issue
tracker](https://github.com/nun4tak/sp4t-vcv-plugin/issues).

## Release notes

Notes for each version can be found on the [releases
page](https://github.com/nun4tak/sp4t-vcv-plugin/releases) of the repository.

## Acknowledgement

Most of the ambisonic DSP in these modules relies on the [Spatial Audio
Framework](https://github.com/leomccormack/Spatial_Audio_Framework) (dual ISC /
GNU GPLv2 licence), which also powers the
[SPARTA](https://leomccormack.github.io/sparta-site/) audio plugins. Many thanks to
its developers for making it publicly available!

The [UHJ Out](modules/uhj-out.md) module is implemented thanks to the
[HIIR](http://ldesoras.free.fr/prod.html) library (WTFPL, vendored in this
repository).
