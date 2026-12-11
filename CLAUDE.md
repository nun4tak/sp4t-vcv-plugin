# Nun4tak SP4T VCV Rack plugin

A VCV Rack plugin that provides modules for Ambisonic 3D spatial audio.

## Project configuration and build

All instructions can be found in the README.md file. Prefer running configure
and compile commands via the pixi tool when possible (e.g., when a pixi task
exists). You can still suggests adding pixi tasks for common tasks. 

Module C++ source files are in the `src/` folder and module panel + component
SVG files are in the `res/` folder.

## General Design

All the ambisonic signals generated or processed by the modules of this plugin
use the ACN channel ordering, SN3D normalization conventions ("ambiX" format),
unless otherwise specified. See https://ambisonics.ch/learn/ambisonics-formats/
for more details. Ambisonic signals are carried out using VCV-Rack polyphonic
cables with either 4 channels (order 1, FOA), 9 channels (order 2, HOA-2) or 16
channels (order 3, HOA-3). For example in the case of FOA the polyphonic cable
channels correspond to:

- 1st channel: omni-directional signal
- 2nd channel: left-right component (Y axis)
- 3rd channel: top-down component (Z axis)
- 4th channel: front-rear component (X axis)

Follow VCV-Rack's standard conventions for voltages, as described in
https://vcvrack.com/manual/VoltageStandards.

The module audio processing kernels are implemented with the help of the
"Spatial Audio Framework" (SAF):

- source: https://github.com/leomccormack/Spatial_Audio_Framework
- documentaion: https://leomccormack.github.io/Spatial_Audio_Framework 

SAF is added here has a git submodule in the "SDKs" directory. Use SAF when it
is possible instead of re-implementing ambisonic audio processing features
from-scratch. Check the examples provided with SAF. Don't forget that VCV-Rack
audio kernels' process audio sample per sample (no buffer).

Notes on the name of the modules:

- All modules of this plugin have the same "SP4T" prefix.
- The name of the module in the C++ source is like "SP4TModuleName" where
  ModuleName is in PascalCase
- The module slug in `plugin.json` is obtained by converting PascalCase above
  with hyphens, e.g., "SP4T-Module-Name"
- The name of the module shown on the panel (SVG file) and in any documentation
  is obtained by converting PascalCase above with spaces, e.g., "SP4T Module
  Name"

Notes on the general design of the module panels (SVG files):

Use the panel SVG files found in `res/proto` as a reference. They should already
follow the following general guidelines.

- Follow the recommendations here: https://vcvrack.com/manual/Panel, with some exceptions:
  - Do not convert any text or font into paths when generating or editing SVG
    files. Keep them as objects so these can be edited manually if needed
  - Do not use fancy patterns, and keep color gradients to the deliberate
    exceptions below. Only simple linear gradients, as Rack does not render
    radial ones (which is why the spherical harmonic illustrations are flat):
    - the channel cell backgrounds of the Gain, Mute, Split and Merge panels: a
      vertical linear gradient, `gradientUnits="userSpaceOnUse"`, from the panel
      background color at the top of the cell to the cell color at the bottom,
      one gradient per row of the grid. The cell opacity still encodes the
      Ambisonic order (1.0 / 0.8 / 0.5 / 0.25 for order 0 / 1 / 2 / 3)
    - spherical harmonic function illustrations
- Keep the panel design clear, minimal and elegant. Light background is silver
  and black background is dark-grey. Use flat and matte design. Use colors
  inspired by the Ayu theme (https://ayutheme.com/). Avoid using too much colors
  on the panel.
- At the top of the panel, just under the screws, add the name of the module in
  capital letters, with a vertically centered dot surrounded by spaces after
  "SP4T" (e.g., "SP4T · MODULE NAME") and the
  "4" colored in the Ayu theme blue (no subtitle).
- At the bottom of the panel, between the bottom screws, add the
  "\nu.na.tak\" brand text with a bold and bright font, almost as big as the title.
- For the title and "\nu.na.tak\" texts, use a rounded, less common font family
  (e.g., "M PLUS Rounded 1c"). Prefer static (non-variable) font files, which
  render correctly in VCV Rack once converted to paths.
- For small panels less or equal to 6HP: use only two screws (those on the
  left). If necessary, split the prefix "SP4T" with the rest of the title and
  place it next to the top screw ; at the bottom of the panel place the brand
  text next to the screw and, if needed, use the short "\n.tk\" brand text.
- For the control and jack labels, use a common, compact (condensed) but readable
  font family, with a clear and readable font size (not too small) and slightly
  increased letter spacing. Use capital letters.
- The rounded rectangle a panel draws behind a group of jacks (usually the
  outputs) is `fill:#bbbfc3`, `rx="0.809"`, `ry="1.552"` whatever its size.
  The corner radius does not grow with the rectangle: panels that used to
  scale it, and a second grey that used to go with it, were normalised on
  2026-12-04. Leave the same margin on either side of the group, as the blocks
  of Stereo In and Source4 In do.
- That rectangle holds one row of jacks at `y="102.892"` with
  `height="18.093"`, i.e. ending at 120.985, which is where every one of them
  ends whatever it holds. A taller one (Probe's two-line ON AXIS label,
  Follow's several rows of CV outputs, the full-height blocks of Beams Out and
  Channels Out) keeps its own height and grows upward from that same bottom
  edge.
- For the panel components, reuse (for now) Rack's Component Library graphics
  found in https://github.com/VCVRack/Rack/tree/v2/res/ComponentLibrary (CC
  BY-NC 4.0). Use the "Round*" knobs (not the Befaco, Rogan or Davies ones). You
  can modify it in order to get a more flat and matte design, but the position
  of the knobs or switches should stay clear. Surround knobs closely with a thin
  stroke arc drawn on the panel, similarly to the VCV Fundamental modules, with a
  subtle color (low contrast with the panel background). For jacks
  keep the components as-is, except the ambisonic ones (see below).
- A button whose action has no "on" state to show -- stepping through layouts
  or pages -- uses `SP4TActionButton` rather than `SP4TButton`: the same
  metrics, with the dark cap `SP4TButton` only shows while it is held, and a
  press darkening it a shade further. `SP4TButton` and `SP4TLatch` are for the
  buttons that do have a state, whose released cap is the light one. It is the
  one component with frames per theme (`SP4TActionButton_<i>[-dark].svg`,
  loaded by `SP4TThemedSwitch`): the cap that sits well under a light panel is
  all but the colour of a dark one, so the dark frames take it down to the
  near-black of the knob outlines. Everything else about the two sets, the
  bevel included, is the same.
- jack inputs and outputs carrying ambisonic signals (via polyphonic cables)
  must all use the `SP4TAmbiPort` component (`res/components/SP4TAmbiPort.svg`
  and `SP4TAmbiPort-dark.svg`): Rack's PJ301M jack with its outer ring in the
  same Ayu theme blue as the "4" of the title (#22A4E6 on light panels,
  #59C2FF on dark ones). Only that ring is recoloured, so the component keeps
  the stock jack size and no contour is drawn on the panel. Their label must be
  "AMB", for both input and output ambisonic jack ports.

## General implementation notes

In the C++ plugin code, the enum items declared in each module (parameters, CVs,
inputs, outputs, etc.) are named after their corresponding components of the
panel SVG files. Use uppercase characters and underscores for the C++ names.
Avoid changing the order of the items when refactoring (this would break
existing VCV Rack patches, which rely on item index), unless explicitly asked.

Avoid adding too many verbose comments directly in the code. Do not comment
something that can be easily understood just by looking at the code. It is OK to
add one-line comments to clearly distinguish the parts of long blocks of code.
If a comment is useful in general (project-scope), it is better to update this
section instead.

The per-sample `in` buffers the modules hand to a kernel's
`process(const float* in, float* out)` are zero-initialised (`= {}`), and have
to stay that way. The channel count they are filled up to comes from the
kernel, which clamps it, so they are always written in full -- but cppcheck
cannot see that across translation units and reports `uninitvar` at the call,
which fails the toolchain's `make plugin-analyze` -- a check of one's own
before a submission, not part of what the Library builds.
Inline suppressions are no use: that command does not pass `--inline-suppr`.

`--error-exitcode=1` fires on any finding, information severity included, so
`plugin-analyze` fails on the `normalCheckLevelMaxBranches` notices as well --
cppcheck saying it limited its own branch analysis, nothing about the code.
They are not printed at `--check-level=exhaustive`, which is also how to run
the same check here, cppcheck itself needing no install:

    pixi exec --spec cppcheck -- cppcheck src/ -isrc/dep --std=c++11 -j 4 \
        --check-level=exhaustive --error-exitcode=1

## Module Design and implementation

For each module of this plugin, there's a corresponding design document found in
the `.claude/modules` directory. Use that document to build, update and/or
document the corresponding module. Each design document has a title that
corresponds to the module name + " Module" (filename corresponds to the module
name + ".md" file extension) and the following sections:

- description: short (one-line) description followed by a more detailed description
- specifications: module width (number of HPs), parameters (on the module panel
  or accessed via the right-click menu), input/output jacks for either CV, audio
  or ambisonic (polyphonic) signal
- panel design: notes on the panel design, e.g., how jacks and controls are
  arranged, positioned and/or aligned on the panel, the size of the knobs (e.g.,
  big, normal, small trim), screen size (if any)
- implementation: notes on the implementation details

## Continuous integration and distribution

The VCV Library builds open-source plugins itself from a commit hash, with
VCVRack/rack-plugin-toolchain, which runs `make clean`, `make cleandep`,
`make dep` and `make dist` in the plugin directory. The `Makefile` exists only
for that: it translates RACK_DIR, CC, CXX and STRIP into a CMake invocation and
leaves the build itself to CMake, so the sources are described in one place. It
is not used for development; the pixi tasks are.

`.github/workflows/build.yml` builds a `.vcvplugin` bundle per platform, on a
release, on changes to the build configuration, and on demand. Those bundles
are for direct download and for checking that the plugin still builds
everywhere -- what users install through the Plugin Manager is VCV's own build.

Decisions behind both, worth not re-deriving:

- SAF needs a BLAS/LAPACK back end (`SAF_PERFORMANCE_LIB`). Apple Accelerate on
  macOS, OpenBLAS elsewhere. Intel MKL is ruled out: SAF expects a custom-built
  shared library for it, which Windows would not resolve from the plugin
  directory at load time, on top of its proprietary licence and its size.
- OpenBLAS is linked statically, so a bundle needs no library of its own. On
  Linux it is built from source (`NOFORTRAN=1`, which builds LAPACK and LAPACKE
  from the f2c-translated C sources): the distributions' builds are compiled
  with gfortran, and Ubuntu ships no position-independent `libgfortran.a`, so
  linking its runtime into the plugin fails on a TLS relocation in `async.o`.
  LAPACK reaches that runtime through one symbol, `_gfortran_concat_string`,
  which `dgesvd` and friends use. The Makefile's `dep` target builds the same
  thing for the Library's cross builds. Only `libs` and `netlib`: the default
  target goes on to link OpenBLAS's own test programs, which the plugin has
  no use for.
- OpenBLAS is asked for `libs` and then `netlib` in two separate make
  invocations, never both at once. Both write the same archive -- the BLAS
  subdirectories with `ar -ru`, lapack-netlib with `ar` and `ranlib` -- and
  OpenBLAS orders the pair only along the way to its own default target
  (`shared : libs netlib` plus `.NOTPARALLEL : shared`), which naming them as
  goals never goes through. GNU make brings up the goals it is given in
  parallel under `-j`, which the Library's `make dep` passes down, so the two
  raced and ranlib took a SIGBUS off an archive the other `ar` was rewriting
  under it. Nothing is lost by splitting them: each invocation is still
  parallel inside itself.
- The Makefile calls a build cross when the target *machine* differs from the
  host, the CPU included, and not only when the operating system does. The
  toolchain image runs on whatever the host is: on an arm64 Mac its lin-x64
  compiler cross-compiles as well, and without `CMAKE_SYSTEM_NAME` CMake takes
  the host's processor for the target's -- which had `RackSDK.cmake` hand an
  x86_64 compiler `-march=armv8-a+fp+simd`.
- The Makefile also names the `ar` and `ranlib` belonging to the toolchain
  `CC` comes from. The toolchain exports neither, and CMake, left to search for
  them, falls back from the compiler's prefixed name to a plain `ar` -- on a
  Linux build host, binutils, which writes archives in the GNU format. Apple's
  linker reads only the BSD format, so it skipped `libsaf.a` with an "ignoring
  file" warning instead of failing; `-undefined dynamic_lookup`, which the SDK
  links plugins with, then allowed the unresolved symbols and the plugin linked
  with none of SAF in it. The first sign of that is Rack refusing to load the
  bundle, which is why it reached the Library's build before anyone noticed.
- `dist` strips a copy of the plugin taken before the signing step (`presign/`
  in the build directory), not the signed library. Stripping invalidates a
  signature, since the signature covers the bytes of the file; Apple's `strip`
  only warns and drops it, but the cctools `strip` of a cross toolchain can
  stop with "code signature data out of place", because `rcodesign sign` aligns
  the signature and leaves padding where `strip` expects none. Whether there is
  padding depends on where the binary's link edit data ends, so it hits about
  half of all binaries -- the local toolchain rehearsal passed and the
  Library's build of the same commit did not. Strip, then sign is also the
  order the SDK's own `plugin.mk` uses.
- The toolchain builds all four platforms from the one plugin directory in
  turn, and its `make cleandep` only clears the prefix of the platform it is
  about to build, so the Makefile gives each one its own (`dep-$(ARCH_NAME)`)
  and unpacks OpenBLAS inside it. Shared, the Windows build's objects were
  still there for the Linux build that follows it, which then failed to link
  against mingw symbols.
- `SAF_ENABLE_SIMD` is off on Linux and Windows: SAF compiles itself with
  `-march=native` there (`framework/CMakeLists.txt`), which would tie a bundle
  to the machine that built it. On macOS its flags are per-arch baselines.
  Enabling it would mean replacing that `-march=native` with Rack's own
  baseline, which is the only thing in the way -- its AVX and AVX-512 paths are
  gated on `__AVX__`/`__AVX512F__`, which `-march=nehalem` does not define, so
  nothing above the baseline can be emitted. The gain would be confined to the
  element-wise helpers in `saf_utility_veclib.c` that OpenBLAS does not
  provide (`utility_svvmul` and `utility_svvcopy` are the two afSTFT uses),
  whose fallbacks GCC already auto-vectorises, so it is worth measuring before
  believing in.
- `saf` is given `RACK_ARCH_MARCH` in `CMakeLists.txt`, because SAF is
  configured before `RackSDK.cmake` adds that flag for the directory (which is
  deliberate: a single `-march` would break SAF's universal macOS build, so the
  macOS slices get theirs from the patch in `SDKs/`). Without it the library
  was built for the compiler's default architecture -- plain x86-64 on the
  Library's Linux and Windows builds -- while the plugin's own sources were
  built for nehalem. PIC is not part of this: SAF sets
  `CMAKE_POSITION_INDEPENDENT_CODE` itself.
- Windows uses MSYS2's MINGW64 and not the UCRT64 that MSYS2 now recommends:
  Rack and the plugins VCV builds target msvcrt, and Rack deletes widgets and
  modules the plugin allocated, so a plugin on the other C runtime would free
  its memory on the wrong heap.
- The workflow's `library-build` job cross-compiles to Windows through the
  Makefile with the distribution's mingw-w64, as a cheap check that the
  Library's build path still works; it is not VCV's toolchain. Building that
  (VCVRack/rack-plugin-toolchain, the `v2` branch, not `master`, which is still
  Rack v1) takes hours and needs a MacOSX SDK tarball extracted from Xcode for
  its macOS half, so it is a local rehearsal before a submission, not CI.
- There is no `lin-arm64` Rack SDK, so there is no Linux ARM bundle. The Linux
  job builds on the oldest image GitHub offers, which sets the glibc floor
  (2.35 on ubuntu-22.04, against VCV's own 2.23); an older container would
  lower it if that ever matters.

## Documentation

`doc/` holds the manual: Sphinx with myst-parser (Markdown sources) and the
Furo theme, in its own pixi environment (`pixi run doc`). Each module has its
own page in `doc/modules/`, named after the module without the SP4T prefix
(`stereo-in.md`); `doc/modules/index.md` carries the sections common to all of
them and, per category (encoders, decoders, processors, analyzers, utilities),
an intro, a card per module and a hidden toctree of that category's pages.
A new module therefore means a page, a card and a toctree entry, plus a
`manualUrl` in `plugin.json` pointing at `modules/<page>.html`. Furo builds its
left-hand menu from document titles alone, so a page's own sections never show
up there; `conf.py` rebuilds that menu with sections included, through Furo's
`get_navigation_tree`, which is also what adds the fold arrows, and is what
nests each category's pages under its section. It is the one place the theme's
internals are relied on. The cards are an ordinary bullet list in a
`{container}` with the `module-cards` class, styled by `_static/custom.css`,
so Sphinx still resolves their links; colon fences are not enabled here, so
directives use backtick fences.

`doc/_extra/modules.html` is a stand-in, to be deleted: it sits at the address
of the old one-page manual, which is the `manualUrl` every module of the
released plugin still carries, and forwards each old anchor to the page it
became (`#sp4t-<module>` -> `modules/<module>.html`, anything else to the
index with its hash). `html_extra_path` copies it into the site; nothing links
to it. Drop it, `doc/_extra/` and that `conf.py` line once the release with
the new URLs has been out long enough.

`doc/ambisonics.md` is the only home of the introduction to Ambisonics: the
README carried a copy of it until 2026-12-04 and no longer does, so edit that
page directly.

What the README and `doc/index.md` do share is the opening paragraphs
introducing the plugin, which are meant to stay the same text -- port an edit
of either to the other in the same turn. The deliberate differences: the
README's two links out (to Wikipedia for "ambisonic", and to the published
`sp4t.nun4tak.net/ambisonics.html#generalization-of-mid-side-encoding`, the
docutils id) against `doc/index.md`'s own (`ambisonics.md`, and the myst slug
`#generalization-of-midside-encoding`, which drops the slash); the modules
picture as an `<img>` against a `{figure}` with a caption, which numbers it
(Fig. 1, which is why every other figure of the manual counts from 2); the
ambiX note as a plain paragraph under that picture against a footnote `[^1]`
on the shared paragraph, which Sphinx then prints at the foot of the page
(deliberate, and the only mark the shared text does not have in common); and
`doc/index.md`'s `## Contents` heading over the toctree.

The figures of the manual (`doc/images/*.svg`, plus the spherical harmonics
in `res/misc/`) are drawn for the light page and have a dark twin each in
`doc/_static/figures/`, which `doc/_static/custom.css` swaps in wherever the
page is dark -- `content: url()` keyed on the file the page asks for, since
Sphinx puts a figure's `:class:` on its image and gives no way to name a
second file. The twins are not drawn: `doc/make_dark_figures.py` derives them
by mapping the figure's palette, one value per role, so edit the light figure
and re-run it rather than touching a twin. It refuses a drawn figure that
uses a colour outside that palette, which is what keeps the two sets in step.
Both sets are committed; the script is not part of the Sphinx build.

The module pictures in the manual are the PNGs Rack renders (see
`export-all-panels-vcv` below). A second set is kept beside them, which is not
a screenshot at all: `doc/make_screenshots.py` rebuilds the
panel plus its components, taking the positions from the `components` layer of
the staging panels (which is why that layer is worth keeping accurate) and the
artwork from `res/components/` and Rack's library, which it fetches. Re-run it
after changing a panel or adding a module.

It writes SVG, inlining every piece of artwork rather than linking it, so each
picture stands alone and stays sharp at any size. Linking it and rasterising
with Inkscape, as this did at first, blurs the panel: Inkscape rasterises a
linked SVG before scaling it, whatever the export resolution.

Inlining means the editor leftovers have to be stripped first (`sodipodi:` and
`inkscape:` attributes, `<metadata>`): carried over, they put the picture in
namespaces the document does not declare, which makes it invalid XML, and a
browser then draws nothing at all while Inkscape still renders it happily. The
script parses each picture before writing it, so that cannot ship again.

`pixi run export-all-panels-vcv [zoom] [thumb-zoom]` is the other way round:
it copies the built plugin into a throwaway Rack user directory under `build/`
(`cmake --install` with a prefix of its own -- a copy, not a rebuild) and has
Rack shoot every module itself (`Rack -u <dir> -t <zoom>`), into
`doc/images/modules_exported/` at 2x and its `thumbs/` at 0.5x. The manual
uses both: the full one at the top of each module page, the thumbnail on its
card in the index. They are committed, so re-run this after a panel changes
-- the SVG set above is then the second opinion on it, no longer what the
pages show. It needs Rack installed (`RACK=<binary>` if the script cannot
find it) and a desktop session, since Rack opens a window to render into.

`-t` takes one zoom, so that is one run of Rack per size -- which is the
point: a thumbnail is rendered at its size rather than resized down from the
large one. Zoom 1 is a panel 380 px tall, i.e. 128.5 mm at about 75 dpi, and
looks soft wherever it is then shown larger, so the full set is rendered at
twice the size it is meant to be looked at.

The throwaway user directory is the point of the exercise and not just
tidiness: Rack shoots every module it can see, so a directory holding this
plugin alone is one where everything it writes is ours, and Rack's own
defaults -- light panels, Pixel ratio Auto -- decide how they look, rather
than however the machine's Rack happens to be set up. The `plugins-<arch>`
name the plugin has to be installed under is spelled out again there from
`uname`, mirroring `cmake/RackSDK.cmake`.

Rack shoots a module with no `Module` behind it, as the browser shows it, so
anything a widget only fills in from the module in `step()` comes out at its
default. That is what `sp4t::ParamChoice::defaultValue` is for: without it a
display shows the first value of its list, which on Power Map's VIEW meant
"CARTESIAN" over a Hammer screen. Lights come out lit, which is Rack's own
doing and how the browser shows them too.
