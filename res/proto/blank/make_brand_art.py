#!/usr/bin/env python3
"""Write the artwork of the SP4T Blank panel, from an exported panel.

Usage, from the repository root:

    python3 res/proto/blank/make_brand_art.py

Writes res/components/SP4TBrandVertical.svg and -dark.svg: the brand text of
res/SP4TGain[-dark].svg, where the panel export has already converted the font
to paths, rotated a quarter turn counter-clockwise so that it reads bottom to
top, scaled by SCALE, and cropped to the text.

Taking it from a panel rather than from the font is what keeps the glyphs
identical to the brand text of every other panel, and means this needs neither
Inkscape nor the fonts of res/staging. Re-run it only when the brand text or
its size changes; the panel it reads is the one the module draws nothing else
from.
"""
import re
import sys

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


SCALE = 1.5

HEADER = """<?xml version="1.0" encoding="UTF-8"?>
<!-- The "\\nu.na.tak\\" brand text standing on end, reading bottom to top: the
     one piece of artwork on the SP4T Blank panel, which the module widget
     draws centred (the panel is resizable, so C++ fills its background and
     this file holds the text alone). The same glyphs as the brand text
     between the bottom screws of the other panels, half as large again: the
     path is taken from an exported panel, where the font is already
     converted to paths. The document is cropped to the text.
     {theme} theme. Units: mm. -->
"""


def main():
    d = None
    for dark in (False, True):
        panel = 'res/SP4TGain-dark.svg' if dark else 'res/SP4TGain.svg'
        text = open(panel, encoding='utf-8').read()
        el = re.search(r'<path\b[^>]*id="brand"[^>]*/>', text, re.S).group(0)
        this_d = re.search(r'\sd="([^"]*)"', el).group(1)
        fill = re.search(r'fill:(#[0-9a-fA-F]{6})', el).group(1)
        if d is None:
            d = this_d
            x, y, w, h = bbox(d)
            print('brand bbox: x=%s y=%s w=%s h=%s' % tuple(num(v) for v in (x, y, w, h)))
        elif this_d != d:
            sys.exit('the light and dark brand paths differ')

        # rotate(-90) maps (x, y) to (y, -x); the translation puts the rotated
        # bounding box at the origin.
        tf = 'scale(%s) translate(%s,%s) rotate(-90)' % (num(SCALE), num(-y), num(x + w))
        out = ('%s<svg xmlns="http://www.w3.org/2000/svg" version="1.1" '
               'width="%smm" height="%smm" viewBox="0 0 %s %s">\n'
               '  <path transform="%s" d="%s" fill="%s"/>\n'
               '</svg>\n'
               % (HEADER.format(theme='Dark' if dark else 'Light'),
                  num(h * SCALE), num(w * SCALE), num(h * SCALE), num(w * SCALE),
                  tf, d, fill))
        path = 'res/components/SP4TBrandVertical%s.svg' % ('-dark' if dark else '')
        open(path, 'w', encoding='utf-8').write(out)
        print('wrote %s (%d B)' % (path, len(out)))


main()
