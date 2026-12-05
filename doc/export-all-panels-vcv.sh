#!/usr/bin/env bash
#
# Render every module with VCV Rack itself into doc/images/modules_exported/,
# one PNG per module named after its slug, plus a thumbnail of each under
# thumbs/. Both come out of Rack rather than one being a resize of the other,
# so the small one is drawn at its own size instead of being squeezed into it.
#
# Rack draws these with its own renderer, panel and widgets together, which is
# what makes them worth having next to doc/images/modules/: those are rebuilt
# from the artwork by make_screenshots.py and are only ever as right as that
# script is.
#
# Usage, from anywhere in the repository:
#
#     pixi run export-all-panels-vcv [zoom] [thumb-zoom]
#
# The zooms default to 2 and 0.5, i.e. a panel 760 px tall and a thumbnail
# 190 px tall. Rack is run once per zoom.
#
# Zoom 1 is a panel 380 px tall, which is 128.5 mm at about 75 dpi: that is
# the size Rack draws it at on an ordinary display, and it looks soft anywhere
# it is then shown bigger -- on a Retina screen, that is everywhere. Render at
# the size the picture will be looked at, or twice it.
#
# Needs VCV Rack installed (set RACK to its binary if this cannot find it) and
# a desktop session: Rack opens a window to render into, so this does not work
# over a plain SSH connection, and its own -h/--headless skips the screenshots
# altogether.
#
# The plugin is copied into a throwaway Rack user directory under build/ (the
# one `cmake --install` makes, no rebuilding) and Rack is pointed at that with
# -u, so it loads this plugin and nothing else: every module it shoots is one
# of ours, your own Rack settings and plugins are left alone, and the panels
# come out as Rack draws them by default rather than as you have it set up.

set -euo pipefail

# Paths are relative to the repository root, whatever the current directory.
cd "$(dirname "$0")/.."

zoom="${1:-2}"
thumb_zoom="${2:-0.5}"
slug="$(sed -n 's/.*"slug"[[:space:]]*:[[:space:]]*"\([^"]*\)".*/\1/p' plugin.json | head -1)"
out="doc/images/modules_exported"
userdir="$PWD/build/rack-screenshots"

# The plugin directory Rack loads from, named as cmake/RackSDK.cmake names it.
case "$(uname -s)" in
	Darwin) os=mac ;;
	Linux) os=lin ;;
	*) os=win ;;
esac
case "$(uname -m)" in
	arm64 | aarch64) cpu=arm64 ;;
	*) cpu=x64 ;;
esac

rack="${RACK:-}"
if [ -z "$rack" ]; then
	for candidate in \
		"/Applications/VCV Rack 2 Free.app/Contents/MacOS/Rack" \
		"/Applications/VCV Rack 2 Pro.app/Contents/MacOS/Rack" \
		"$HOME/Rack2Free/Rack" \
		"$HOME/Rack2Pro/Rack" \
		"$(command -v Rack 2> /dev/null || true)"; do
		if [ -x "$candidate" ]; then
			rack="$candidate"
			break
		fi
	done
fi
if [ -z "$rack" ] || [ ! -x "$rack" ]; then
	echo "VCV Rack not found${rack:+ at '$rack'}. Name its binary in RACK, e.g." >&2
	echo "  RACK='/Applications/VCV Rack 2 Free.app/Contents/MacOS/Rack' pixi run export-all-panels-vcv" >&2
	exit 1
fi

echo "Rack:     $rack"
echo "user dir: $userdir"

# A copy of the plugin directory the build already produced, not a rebuild.
mkdir -p "$userdir"
cmake --install build --prefix "$userdir/plugins-$os-$cpu" > /dev/null

# One run of Rack per size, into a directory of its own. -u is the user
# directory above; -t is what makes Rack shoot every module it can see at that
# zoom and exit instead of opening up.
shoot() {
	local zoom="$1" dest="$2" shots count

	rm -rf "$userdir/screenshots"
	"$rack" -u "$userdir" -t "$zoom"

	# Rack files them per plugin under <user>/screenshots; find the directory
	# rather than spell the layout out, which has moved between Rack versions.
	shots="$(find "$userdir/screenshots" -type d -name "$slug" -print -quit 2> /dev/null || true)"
	if [ -z "$shots" ]; then
		echo "Rack wrote no screenshots for $slug. What it did write:" >&2
		find "$userdir/screenshots" -maxdepth 2 >&2 2> /dev/null || echo "  (nothing at all)" >&2
		echo "Its own account of the run is in $userdir/log.txt" >&2
		exit 1
	fi

	mkdir -p "$dest"
	rm -f "$dest"/*.png
	cp "$shots"/*.png "$dest/"
	count="$(find "$dest" -maxdepth 1 -name '*.png' | wc -l | tr -d ' ')"
	echo "$count modules -> $dest (at ${zoom}x)"
}

shoot "$zoom" "$out"
shoot "$thumb_zoom" "$out/thumbs"
