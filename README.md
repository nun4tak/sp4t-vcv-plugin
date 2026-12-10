# Nun4tak SP4T

Nun4tak SP4T (pronounced "Nunatak Spat") is a [VCV Rack](https://vcvrack.com/)
plugin providing [ambisonic](https://en.wikipedia.org/wiki/Ambisonics) 3D
spatial audio modules.

SP4T modules also work as **stereo effects**, typically by encoding one or more
sources into a sound field, processing it by direction, then decoding it back to
L/R channels (binaural or as a pair of virtual speakers or microphones). This
can move and shape a signal in ways that go far beyond simple panning and
[Mid/Side
processing](https://sp4t.nun4tak.net/ambisonics.html#generalization-of-mid-side-encoding),
especially when that movement uses all three dimensions.

A whole sound field is carried over **a single polyphonic cable**, so it can be
patched (almost) as freely as anything else in Rack: decoded to directional
channels, treated with any other modules, then encoded back. This collection of
modules provides all the basic functionality needed to create and manipulate a
sound field: encode one or many moving sources, round trip to and from
directional channels, process the field as a whole (rotate, flip, blur, sharpen,
focus), and a few utilities besides (sound field visualizer, directional
follower, spinner, insert effect).

In the spirit of modular synthesis, each module of this collection has a
well-defined purpose with a carefully designed panel interface and
CV-controllable parameters. These modules are designed together for flexible
and creative patching.

<img src="doc/images/sp4t-modules-20261208-indexed.png" alt="SP4T modules" width="100%">

Ambisonic input/output signals use the ACN channel ordering and SN3D
normalization conventions (ambiX), unless otherwise specified. One cable carries
4 channels for 1st order, 9 for 2nd, 16 for 3rd.

## Documentation

Documentation on this plugin can be found here:

https://sp4t.nun4tak.net

It contains:

- an [introduction to Ambisonics](https://sp4t.nun4tak.net/ambisonics.html)
- the [modules manual](https://sp4t.nun4tak.net/modules/index.html)
- an [ambisonic operations vs. ordinary audio
  processing](https://sp4t.nun4tak.net/coming-from-ordinary-audio.html) helper
  guide
- [patching tips and
  ideas](https://sp4t.nun4tak.net/patching-tips-and-ideas.html) (forthcoming,
  contributions welcome)

## Plugin Modules

### Encoders

- **SP4T Stereo In** — Encodes one panned mono or stereo point source.
- **SP4T Source4 In** — Ambisonic encoder for up to four point sources, or 64
  with polyphonic cables.
- **SP4T Channels In** — Encodes up to 16 channels of a speaker or microphone
  layout into a sound field.

### Decoders

- **SP4T Stereo Out** — Decodes the sound field to a pair of stereo speakers.
- **SP4T Ears Out** — Decodes the sound field to headphones (binaural).
- **SP4T XY-MS Out** — Decodes the sound field to stereo with a pair of virtual
  coincident microphones (X/Y or M/S).
- **SP4T UHJ Out** — Decodes (transcodes) the sound field to two-channel UHJ
  stereo.
- **SP4T Channels Out** — Decodes the sound field to a layout of up to 16
  output channels (speakers, virtual microphones, LFE).
- **SP4T Beams Out** — Decodes the sound field with up to 16 virtual
  microphones (beams) pointed in arbitrary directions.

### Processors

- **SP4T Rotate** — Rotates the whole sound field.
- **SP4T Flip** — Mirrors the sound field across one or more axes.
- **SP4T Blur Sharp** — Blurs or sharpens the sound field.
- **SP4T Focus** — Filters the sound field around one given direction.

### Analyzers

- **SP4T Power Map** — Ambisonic sound field visualizer.
- **SP4T Follow** — Tracks the Direction of Arrival (DoA) of a source in the
  sound field.
- **SP4T Probe** — Analyses how much energy of the sound field is concentrated
  around a given direction.

### Utilities

- **SP4T Mix3** — Mixes up to three ambisonic signals into one.
- **SP4T XFade** — Crossfades between two ambisonic signals.
- **SP4T Gain** — Sets the gain of each ambisonic channel.
- **SP4T Mute** — Mutes or unmutes ambisonic channels.
- **SP4T Split Insert** — Two effect inserts, one for the omni part of the field
  and one for the rest.
- **SP4T Split** — Splits an ambisonic signal into its separate channels.
- **SP4T Merge** — Builds an ambisonic signal from separate channels.
- **SP4T Smear** — Decorrelates the channels of a polyphonic signal.
- **SP4T Spin** — Spins the angles of the other modules.
- **SP4T Blank** — A resizable blank panel.

## Release notes

Notes for each version can be found on the [releases
page](https://github.com/nun4tak/sp4t-vcv-plugin/releases) of this repository.

## Requirements

- [VCV Rack SDK](https://vcvrack.com/Rack#sdk) 2.6.6, unpacked as
  `SDKs/Rack-SDK` (not vendored in this repo)
- CMake 3.19 or newer and a C/C++ toolchain
- Optional: [pixi](https://pixi.sh), which provides CMake and the task shortcuts
  below

Download the SDK for your platform, replacing `mac-arm64` with `mac-x64`,
`lin-x64` or `win-x64` as needed:

```sh
curl -L -o Rack-SDK.zip https://vcvrack.com/downloads/Rack-SDK-2.6.6-mac-arm64.zip
unzip -d SDKs Rack-SDK.zip
```

## Configure, build, install

```sh
pixi run configure   # cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
pixi run build       # cmake --build build --parallel 4
pixi run install     # cmake --install build
pixi run dist        # cmake --build build --target plugin_dist
pixi run clean       # cmake -E rm -rf build
```

Configuring also writes a `build/compile_commands.json` compilation database
(`-DCMAKE_EXPORT_COMPILE_COMMANDS=ON`). `pixi run compile-commands` configures
and symlinks it into the repository root, where language servers look for it:

```sh
pixi run compile-commands   # -> compile_commands.json (git-ignored symlink)
```

`build` and `dist` configure first, and `install` builds first, so
`pixi run install` is enough from a clean checkout. Without pixi, run the CMake
commands shown in the comments directly.

## Module panels

Panel SVGs are edited in `res/staging/`, where text is kept as editable text
objects. Rack does not render SVG text, so convert it to paths before building:

```sh
# one panel at a time, named after its SVG file without the extension;
# both the light and the dark version are exported (requires Inkscape)
pixi run export-panel SP4TGain   # res/staging/SP4TGain[-dark].svg -> res/
```

The exported files in `res/` are generated: edit the staging files instead. The
task runs `res/staging/export-panel.sh`, which also drops the panel's
`components` layer (a positioning aid: Rack draws those widgets from
`res/components/`). Fonts used by the panels but not installed by default (e.g.,
M PLUS Rounded 1c, SIL OFL) are shipped in `res/staging/fonts/`, which the
script makes available to Inkscape via `res/staging/fonts/fonts.conf`.

## Build output

`build` produces a ready-to-load plugin directory at `build/Nun4tak/`. `install`
copies it into the Rack user plugin folder, which defaults to
`~/Library/Application Support/Rack2/plugins-mac-arm64` on macOS,
`$XDG_DATA_HOME/Rack2/plugins-lin-x64` on Linux and
`%LOCALAPPDATA%/Rack2/plugins-win-x64` on Windows. Restart Rack afterwards.
`dist` writes a distributable `.vcvplugin` archive to `build/dist/`.

If the SDK lives elsewhere, pass `-DRACK_SDK_DIR=<path>` when configuring. To
install to a different folder, pass `-DCMAKE_INSTALL_PREFIX=<path>`. For a debug
build, configure with `-DCMAKE_BUILD_TYPE=Debug`.

## Code formatting and linting

A [prek](https://prek.j178.dev) commit hooks (e.g., code formatting) are
configured in `.pre-commit-config.yaml`). Install it once per clone, and run the
hooks by hand over the whole repository with `prek`:

```sh
pixi run install-prek-hooks   # prek install -> .git/hooks/pre-commit
pixi run prek                 # prek run --all-files
```

## Build documentation

The manual — an ambisonics primer and a page on each module — is written in
Markdown under `doc/` and built with Sphinx:

```sh
pixi run doc   # -> doc/_build/html
```

The module pictures in the manual are rendered by Rack itself, so they need
rebuilding after a panel changes (it needs Rack installed — set the `RACK`
environment variable to its binary if the script cannot find it — and a desktop
session, since Rack opens a window to render the modules):

```sh
# -> doc/images/modules_exported/ at 2x (760 px tall) and its thumbs/ at 0.5x
pixi run export-all-panels-vcv
pixi run export-all-panels-vcv 4 1      # ... at other zooms
```

`doc/make_screenshots.py` builds a second set, `doc/images/modules/`, by
redrawing the panel and its components as one SVG:

```sh
python3 doc/make_screenshots.py   # -> doc/images/modules/
```

## Licences

This software is licensed under the **GNU GPL v3.0 only**. The license is
included in the file "LICENSE" in this repository.

It contains 3rd party software vendored in the `SDKs` directory: **[Spatial
Audio Framework](https://github.com/leomccormack/Spatial_Audio_Framework)**
licensed under dual ISC / GNU GPLv2 and
**[HIIR](http://ldesoras.free.fr/prod.html) 1.30** licensed under WTFPL.

Plugin bundles distributed as GitHub packages are built against the VCV Rack SDK
(GNU GPLv3 license). Linux and Windows packages are also statically linked
against OpenBLAS and LAPACK (both BSD-3-Clause license).

The panel and component SVG files and the module pictures built from them are
copyright © Benoît Bovy and licensed under [**CC BY-NC-SA
4.0**](https://creativecommons.org/licenses/by-nc-sa/4.0/). It contains derived
work from the VCV Rack Component Library graphics licensed under CC BY-NC 4.0.
It also contains the fonts Barlow Condensed and M PLUS Rounded, both licensed
under Open Font License 1.1.

## Disclaimer

The development of this plugin has been AI assisted. It has *not* been "vibe"
coded.

The module panels added in the early releases have been carefully designed
and/or edited by hand. AI has been used only for minor ajustements, fixes and
more complex drawings such as the spherical harmonic functions.

The code of this plugin has been written using AI, with careful human
interaction, review and testing. Most of the ambisonic DSP relies on the
[Spatial Audio
Framework](https://github.com/leomccormack/Spatial_Audio_Framework) that is also
used by the [SPARTA](https://github.com/leomccormack/SPARTA) audio plugins. Many
thanks to the developers of those tools for making them available publicly!

The UHJ Out module is implemented thanks to the
[HIIR](http://ldesoras.free.fr/prod.html) library.

The documentation has been written and edited mostly by me.

I'm an experienced software developer who is pretty familiar with concepts and
tricks used in real-time audio-DSP programming, but I don't have yet a strong
expertise in this domain! This project is also a good way of getting myself into
ambisonics and the development of VCV rack plugins, an exciting and fun
experience! There may be bugs or mistakes as I'm still learning those things. If
you find any, please do not hesitate to report it!
