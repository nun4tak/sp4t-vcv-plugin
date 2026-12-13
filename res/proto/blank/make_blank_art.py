#!/usr/bin/env python3
"""Write the artwork of the SP4T Blank panel.

Usage, from the repository root:

    python3 res/proto/blank/make_blank_art.py

The panel is resizable, so it has no exported panel of its own and the module
widget places these pieces itself:

- res/components/SP4TBrand.svg and SP4TBrandShort.svg (and their -dark
  variants): the "\\nu.na.tak\\" brand text between the bottom screws of the
  other panels, and the short "\\n.tk\\" of the narrow ones, cropped to the
  text. They are taken from res/SP4TGain[-dark].svg and res/SP4TSmear[-dark]
  .svg, where the panel export has already converted the font to paths: that
  is what keeps the glyphs identical to every other panel, and means they
  need none of the fonts of res/staging.
- res/components/SP4TAmbisonicLogo.svg and -dark.svg: the Ambisonic logo of
  the manual (doc/images/AmbisonicLogo.svg), scaled to LOGO_WIDTH and in the
  grey of the panel line art.

Inkscape is needed, for the logo alone: see flattened() for what it is asked
to do and why. Re-run this only when the logo, the brand text or its size
changes; the panels it reads are ones the module draws nothing else from.
"""

import os
import re
import subprocess
import sys
import tempfile

NUM = re.compile(r'[-+]?(?:\d*\.\d+|\d+\.?)(?:[eE][-+]?\d+)?')
CMD = re.compile(r'([MmLlHhVvCcSsQqTtAaZz])([^MmLlHhVvCcSsQqTtAaZz]*)')


def bbox(d):
    xs, ys = [], []
    cur = [0.0, 0.0]
    start = [0.0, 0.0]

    def add(x, y):
        xs.append(x); ys.append(y)

    def quad(p0, p1, p2):
        add(*p0); add(*p2)
        for i in (0, 1):
            den = p0[i] - 2 * p1[i] + p2[i]
            if den == 0:
                continue
            t = (p0[i] - p1[i]) / den
            if 0 < t < 1:
                v = [(1 - t) ** 2 * p0[k] + 2 * (1 - t) * t * p1[k] + t * t * p2[k]
                     for k in (0, 1)]
                add(*v)

    for cmd, args in CMD.findall(d):
        vals = [float(v) for v in NUM.findall(args)]
        rel, c = cmd.islower(), cmd.upper()
        if c == 'Z':
            cur = start[:]
            continue
        i = 0
        while True:
            if c == 'M':
                if i + 1 >= len(vals):
                    break
                x, y = vals[i], vals[i + 1]; i += 2
                cur = [x + cur[0], y + cur[1]] if rel else [x, y]
                if i == 2:
                    start = cur[:]
                    c = 'L'     # further pairs of an M are implicit lineto
                add(*cur)
            elif c == 'L':
                if i + 1 >= len(vals):
                    break
                x, y = vals[i], vals[i + 1]; i += 2
                cur = [x + cur[0], y + cur[1]] if rel else [x, y]
                add(*cur)
            elif c == 'H':
                if i >= len(vals):
                    break
                x = vals[i]; i += 1
                cur = [x + cur[0] if rel else x, cur[1]]
                add(*cur)
            elif c == 'V':
                if i >= len(vals):
                    break
                y = vals[i]; i += 1
                cur = [cur[0], y + cur[1] if rel else y]
                add(*cur)
            elif c == 'Q':
                if i + 3 >= len(vals):
                    break
                p0 = tuple(cur)
                p1 = (vals[i] + (cur[0] if rel else 0), vals[i + 1] + (cur[1] if rel else 0))
                p2 = (vals[i + 2] + (cur[0] if rel else 0), vals[i + 3] + (cur[1] if rel else 0))
                i += 4
                quad(p0, p1, p2)
                cur = list(p2)
            else:
                sys.exit('unhandled command %s' % c)
            if i >= len(vals):
                break
    return min(xs), min(ys), max(xs) - min(xs), max(ys) - min(ys)


def num(v, dec=4):
    s = ('%.*f' % (dec, round(v, dec))).rstrip('0').rstrip('.')
    return s or '0'


# The two brand texts of the panels: what it reads, the panel it is taken
# from, and the component written out of it, cropped to the ink.
BRANDS = (('\\nu.na.tak\\', 'SP4TGain', 'SP4TBrand'),
          ('\\n.tk\\', 'SP4TSmear', 'SP4TBrandShort'))

LOGO = 'doc/images/AmbisonicLogo.svg'
LOGO_WIDTH = 5.0                                 # mm, across the outer circle
LOGO_FILL = {False: '#737a83', True: '#61676f'}  # the grey of the panel line art
# The logo's own colour stroked around what it fills, which gives the thinnest
# of its crescents some body at the size the panel shows them (5 mm is about
# 15 px with Rack at zoom 1).
LOGO_STROKE = 0.15                               # mm

BRAND_HEADER = """<?xml version="1.0" encoding="UTF-8"?>
<!-- The "%(text)s" brand text of the SP4T panels, cropped to the ink: the
     artwork the SP4T Blank panel carries at the bottom, which the module
     widget places itself (the panel is resizable, so it has no exported panel
     of its own). The same glyphs at the same size as the brand text at the
     bottom of %(panel)s, which this is taken from.
     %(theme)s theme. Units: mm. -->
"""

LOGO_HEADER = """<?xml version="1.0" encoding="UTF-8"?>
<!-- The Ambisonic logo, in the middle of the SP4T Blank panel: the logo of
     the manual (doc/images/AmbisonicLogo.svg), scaled to %(width)s mm across
     and in the grey the panels draw their line art in, stroked in the same
     colour so that its thinnest parts hold up at that size. Its overlapping
     circles are cut into the regions they actually fill, which is what Rack
     needs to draw it; see make_blank_art.py. %(theme)s theme. Units: mm. -->
"""

SVG = ('%s<svg xmlns="http://www.w3.org/2000/svg" version="1.1" '
       'width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
       '  %s\n'
       '</svg>\n')


def write(path, text):
    open(path, 'w', encoding='utf-8').write(text)
    print('wrote %s (%d B)' % (path, len(text)))


def brand_of(panel):
    """The brand text of an exported panel, as (d, fill)."""
    text = open('res/%s.svg' % panel, encoding='utf-8').read()
    el = re.search(r'<path\b[^>]*id="brand"[^>]*/>', text, re.S).group(0)
    return (re.search(r'\sd="([^"]*)"', el).group(1),
            re.search(r'fill:(#[0-9a-fA-F]{6})', el).group(1))


def write_brands():
    for text, panel, name in BRANDS:
        d = None
        for dark in (False, True):
            suffix = '-dark' if dark else ''
            this_d, fill = brand_of(panel + suffix)
            if d is None:
                d = this_d
                x, y, w, h = bbox(d)
                print('%s: %s x %s mm' % (name, num(w), num(h)))
            elif this_d != d:
                sys.exit('the light and dark brand paths of %s differ' % panel)

            path = '<path transform="translate(%s,%s)" d="%s" fill="%s"/>' % (
                num(-x), num(-y), d, fill)
            header = BRAND_HEADER % {'text': text, 'panel': panel,
                                     'theme': 'Dark' if dark else 'Light'}
            write('res/components/%s%s.svg' % (name, suffix),
                  SVG % (header, num(w), num(h), num(w), num(h), path))


def flattened(d):
    """The logo's overlapping circles, cut into the regions they fill.

    Rack draws an SVG through nanosvg and nanovg, neither of which has a fill
    rule: it works out for itself whether a subpath is a hole, by counting
    what a ray cast from it crosses, which holds only as long as the subpaths
    do not cross each other. The logo is six overlapping circles filled
    even-odd, which came out of that as a plain disc.

    Inkscape's exclusion is the way out, two paths at a time: the even-odd
    region of the six is what repeated exclusion builds up, and it leaves
    regions that no longer overlap. Taken all six at once it would not -- that
    keeps the parts covered exactly once, not the parts covered an odd number
    of times.
    """
    circles = ['M' + part for part in d.split('M') if part.strip()]
    out = circles[0]
    for circle in circles[1:]:
        with tempfile.TemporaryDirectory() as tmp:
            source = os.path.join(tmp, 'in.svg')
            result = os.path.join(tmp, 'out.svg')
            open(source, 'w', encoding='utf-8').write(
                '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1 1">'
                '<path d="%s"/><path d="%s"/></svg>' % (out, circle))
            subprocess.run(['inkscape', '--actions=select-all;path-exclusion;'
                            'export-filename:%s;export-plain-svg;export-overwrite;'
                            'export-do' % result, source],
                           check=True, capture_output=True)
            paths = re.findall(r'<path\b[^>]*?\sd="([^"]*)"', open(result).read(), re.S)
        if len(paths) != 1:
            sys.exit('the exclusion left %d paths, expected one' % len(paths))
        out = paths[0]
    return out


def write_logo():
    """The logo of the manual, flattened, scaled and recoloured for the panel.

    Both the logo and what the exclusions leave of it are cut from circles
    drawn as four cubics each, so every number in the path is one coordinate
    of a point the curve passes through or of a control point lying on a
    circle's own bounding box: the two parities of the number stream are the x
    and the y of the drawing, and their extremes are its corners. Every
    command it uses takes whole points, which is what keeps those parities in
    step. The scale is applied to the coordinates themselves rather than left
    to a transform, which keeps the file to the one path.
    """
    text = open(LOGO, encoding='utf-8').read()
    d = flattened(re.search(r'<path\b[^>]*?\sd="([^"]*)"', text, re.S).group(1))
    # The command letters are what is left once the numbers are taken out
    # (an exponent carries an "e" of its own).
    if set(NUM.sub('', d)) - set('MCLZz ,'):
        sys.exit('the logo path has a command beyond M, C, L and Z')

    # Half the stroke falls outside what the path encloses, and the document is
    # what the module widget places and what a framebuffer then clips to, so
    # the drawing is scaled to leave room for it and moved in by as much.
    vals = [float(v) for v in NUM.findall(d)]
    low = [min(vals[0::2]), min(vals[1::2])]
    size = [max(vals[0::2]) - low[0], max(vals[1::2]) - low[1]]
    scale = (LOGO_WIDTH - LOGO_STROKE) / size[0]
    height = size[1] * scale + LOGO_STROKE

    i = [0]

    def moved(m):
        v = (float(m.group(0)) - low[i[0] % 2]) * scale + LOGO_STROKE / 2
        i[0] += 1
        return num(v)

    d = NUM.sub(moved, d)
    print('logo: %s x %s mm' % (num(LOGO_WIDTH), num(height)))
    for dark in (False, True):
        path = ('<path d="%s" fill="%s" fill-rule="evenodd" stroke="%s" '
                'stroke-width="%s" stroke-linejoin="round"/>'
                % (d, LOGO_FILL[dark], LOGO_FILL[dark], num(LOGO_STROKE)))
        header = LOGO_HEADER % {'width': num(LOGO_WIDTH),
                                'theme': 'Dark' if dark else 'Light'}
        write('res/components/SP4TAmbisonicLogo%s.svg' % ('-dark' if dark else ''),
              SVG % (header, num(LOGO_WIDTH), num(height),
                     num(LOGO_WIDTH), num(height), path))


def main():
    write_brands()
    write_logo()


main()
