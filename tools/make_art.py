#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""ThereWolf's artwork, drawn here line by line: web/art/poster.svg (the wolf in its moon) and web/art/vine.svg (a divider)."""
import math
from pathlib import Path
out = Path(__file__).resolve().parent.parent / "web/art"
out.mkdir(parents=True, exist_ok=True)
CLARET, DEEP, CREAM, GOLD, SAGE, ROSE = "#6d1a36", "#3a0d1e", "#f8ead0", "#d9a441", "#8fa67a", "#b8455f"
f = lambda v: f"{v:.1f}".rstrip("0").rstrip(".")


def smooth(P, closed=False, k=0.5):
    """a smooth line through P; a point given as (x, y, 1) is a corner"""
    n, d = len(P), f"M{f(P[0][0])} {f(P[0][1])}"
    at = lambda i: P[i % n] if closed else P[max(0, min(n - 1, i))]
    for i in range(n if closed else n - 1):
        a, b, c, e = at(i - 1), at(i), at(i + 1), at(i + 2)
        t = k / 1.5
        b1 = (b[0], b[1]) if len(b) > 2 else (b[0] + (c[0] - a[0]) * t / 2, b[1] + (c[1] - a[1]) * t / 2)
        c1 = (c[0], c[1]) if len(c) > 2 else (c[0] - (e[0] - b[0]) * t / 2, c[1] - (e[1] - b[1]) * t / 2)
        d += f"C{f(b1[0])} {f(b1[1])} {f(c1[0])} {f(c1[1])} {f(c[0])} {f(c[1])}"
    return d + ("Z" if closed else "")


def whip(P, w0, w1, fill):
    """a whiplash stroke: a ribbon through P, w0 wide at its start, swelling and thinning to w1"""
    Q, n = [], 14                              # sample the line
    for i in range(len(P) - 1):
        a, b, c, e = P[max(0, i - 1)], P[i], P[i + 1], P[min(len(P) - 1, i + 2)]
        for j in range(n):
            t = j / n
            Q.append(tuple(0.5 * (2 * b[z] + (c[z] - a[z]) * t + (2 * a[z] - 5 * b[z] + 4 * c[z] - e[z]) * t * t + (3 * b[z] - a[z] - 3 * c[z] + e[z]) * t ** 3) for z in (0, 1)))
    Q.append(P[-1][:2])
    L, R, m = [], [], len(Q) - 1
    for i, (x, y) in enumerate(Q):
        x0, y0 = Q[max(0, i - 1)]; x1, y1 = Q[min(m, i + 1)]
        g = math.hypot(x1 - x0, y1 - y0) or 1; t = i / m
        w = (w0 * (1 - t) + w1 * t) * (0.35 + 0.65 * math.sin(math.pi * min(1, t * 1.15 + .12)) ** 1.0) / 2
        nx, ny = -(y1 - y0) / g * w, (x1 - x0) / g * w
        L.append((x + nx, y + ny)); R.append((x - nx, y - ny))
    pts = L[::3] + [L[-1]] + [R[-1]] + R[::-3]
    return f'<path fill="{fill}" d="{smooth(pts, True, .9)}"/>'


def lily(x, y, a, s, c1=CREAM, c2=ROSE):
    """a bud on a stem's end, turned a degrees"""
    return (f'<g transform="translate({f(x)} {f(y)}) rotate({a}) scale({s})"><path fill="{c1}" d="M0 0C-20 -14 -24 -42 -6 -70C-4 -52 2 -44 6 -40C8 -50 14 -60 26 -66C28 -40 20 -12 0 0Z"/>'
            f'<path fill="{c2}" d="M0 0C-7 -16 -5 -34 3 -48C10 -32 9 -14 0 0Z"/></g>')


def poster():
    W, H, cx, cy = 640, 800, 320, 300
    s = [f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {W} {H}" role="img" aria-label="A wolf howls inside a great ringed moon, and its voice winds out in long curling ribbons">']
    arch = lambda i: f"M{i} {H - i}V320A{320 - i} {320 - i} 0 0 1 {W - i} 320V{H - i}Z"
    s.append(f'<defs><clipPath id="a"><path d="{arch(14)}"/></clipPath><radialGradient id="g" cx=".5" cy=".42" r=".6"><stop offset="0" stop-color="#fff6e2"/><stop offset="1" stop-color="#f1cf93"/></radialGradient></defs>')
    s.append(f'<path fill="{GOLD}" d="{arch(0)}"/><path fill="{DEEP}" d="{arch(6)}"/><path fill="{CLARET}" d="{arch(14)}"/><g clip-path="url(#a)">')
    # rays behind the halo
    for i in range(48):
        a = i / 48 * 2 * math.pi; b = a + .045
        s.append(f'<path fill="#7d2342" d="M{cx} {cy}L{f(cx + 620 * math.cos(a))} {f(cy + 620 * math.sin(a))}L{f(cx + 620 * math.cos(b))} {f(cy + 620 * math.sin(b))}Z"/>')
    # the halo: a ring of moon phases, then the moon
    s.append(f'<circle cx="{cx}" cy="{cy}" r="252" fill="{GOLD}"/><circle cx="{cx}" cy="{cy}" r="246" fill="{DEEP}"/>')
    n = 24
    for i in range(n):
        a = i / n * 2 * math.pi - math.pi / 2; x, y = cx + 222 * math.cos(a), cy + 222 * math.sin(a); r = 15
        ph = i / n; k = math.cos(2 * math.pi * ph)            # new at the top, full at the foot
        lit = f'M0 {-r}A{r} {r} 0 0 {1 if ph <= .5 else 0} 0 {r}A{f(abs(k) * r)} {r} 0 0 {int((k > 0) != (ph <= .5))} 0 {-r}Z'
        s.append(f'<g transform="translate({f(x)} {f(y)})"><circle r="{r}" fill="{CLARET}" stroke="{GOLD}" stroke-width="1.5"/><path fill="{CREAM}" d="{lit}"/></g>')
    s.append(f'<circle cx="{cx}" cy="{cy}" r="198" fill="{GOLD}"/><circle cx="{cx}" cy="{cy}" r="190" fill="url(#g)"/>')
    # the voice: five ribbons from the muzzle, up over the halo, down the right side and curling at the foot
    for i, (c, w) in enumerate(((GOLD, 13), (CREAM, 9), (ROSE, 12), (CREAM, 7), (GOLD, 9))):
        o = i * 15; cx_, cy_ = 552, 632
        s.append(whip([(364, 204), (420 + o * .1, 150 - o * .1), (490 + o * .4, 122 - o * .55), (548 + o * .6, 196 - o * .3), (548 + o * .7, 318), (506 + o * .95, 430), (490 + o * 1.05, 520 + o * .4), *[(cx_ + (62 - i * 9) * (1 - k * .11) * math.cos(3.3 - k * .78), cy_ + (62 - i * 9) * (1 - k * .11) * math.sin(3.3 - k * .78)) for k in range(8)]], w, 2, c))
    # the wolf
    body = [(150, 830), (138, 720, 1), (156, 690), (140, 610, 1), (166, 578), (160, 508, 1), (188, 476), (188, 412, 1), (212, 384), (214, 344), (204, 306, 1), (200, 280), (166, 238, 1), (208, 238), (246, 246), (268, 238), (290, 222), (300, 200),
            (322, 184), (350, 166), (368, 148), (380, 142, 1), (391, 148), (390, 162), (376, 180), (358, 198), (346, 218, 1), (366, 210), (386, 198), (398, 196, 1), (396, 210), (380, 228), (362, 246), (352, 262, 1), (348, 288), (364, 316, 1), (356, 336), (384, 372, 1), (374, 394), (408, 440, 1), (396, 462), (424, 520, 1), (410, 546), (430, 620, 1), (418, 650), (440, 740, 1), (430, 770), (444, 830)]
    s.append(f'<path fill="{DEEP}" d="{smooth(body, True, .9)}"/>')
    # its near ear laid back, its eye closed, and the mane's lines
    s.append(f'<path fill="{CLARET}" d="M180 244C204 246 226 252 244 268C226 280 204 270 180 244Z"/>')
    s.append(f'<path fill="none" stroke="{GOLD}" stroke-width="3.6" stroke-linecap="round" d="M296 226C306 228 316 222 320 210"/><path fill="none" stroke="{GOLD}" stroke-width="2" stroke-linecap="round" d="M301 229L296 237M309 227L308 235"/>')
    mane = [([(226, 296), (234, 360), (224, 430), (196, 510), (182, 610), (196, 720), (180, 810)], 8, GOLD), ([(250, 292), (258, 364), (248, 440), (220, 520), (212, 620), (228, 720), (214, 810)], 7, ROSE),
            ([(272, 286), (284, 364), (274, 446), (250, 530), (246, 630), (262, 730), (250, 810)], 8, GOLD), ([(294, 278), (308, 366), (302, 450), (282, 536), (282, 636), (298, 730), (288, 810)], 6, CREAM),
            ([(312, 268), (328, 366), (330, 450), (316, 540), (320, 640), (334, 730), (326, 810)], 7, GOLD), ([(328, 264), (344, 380), (358, 460), (352, 550), (358, 640), (370, 730), (364, 810)], 5, ROSE)]
    for P, w, c in mane:
        s.append(whip(P, w, 2.5, c))
    # stems on the left, and buds
    s.append(whip([(40, 830), (62, 720), (104, 640), (112, 560), (72, 500), (44, 440), (62, 380)], 11, 3, SAGE))
    s.append(whip([(86, 830), (94, 740), (134, 680), (128, 610), (92, 580), (76, 610), (96, 630)], 9, 2, SAGE))
    s.append(whip([(64, 720), (30, 670), (34, 600), (60, 580)], 7, 2, SAGE))
    s.append(lily(62, 384, 14, 1.0) + lily(60, 584, 30, .8) + lily(94, 634, 160, .5))
    s.append(whip([(620, 830), (598, 770), (560, 744), (470, 752), (430, 790), (450, 816)], 9, 2, SAGE))
    s.append(lily(472, 752, -70, .7))
    s.append("</g></svg>")
    (out / "poster.svg").write_text("".join(s))


def vine():
    s = ['<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1200 70" aria-hidden="true">']
    for m in ("", ' transform="translate(1200 0) scale(-1 1)"'):
        s.append(f"<g{m}>" + whip([(596, 36), (520, 14), (430, 52), (330, 58), (230, 20), (130, 18), (60, 44), (26, 34), (34, 20), (50, 26)], 9, 2, GOLD)
                 + whip([(470, 40), (420, 14), (370, 18), (362, 36), (378, 38)], 5, 1.6, SAGE) + whip([(270, 36), (240, 58), (190, 60), (176, 46), (190, 42)], 5, 1.6, SAGE) + "</g>")
    s.append(f'<circle cx="600" cy="35" r="17" fill="{GOLD}"/><circle cx="600" cy="35" r="13" fill="{CREAM}"/><path fill="{GOLD}" d="M600 22A13 13 0 0 1 600 48A9 13 0 0 0 600 22Z"/></svg>')
    (out / "vine.svg").write_text("".join(s))


poster(); vine()
