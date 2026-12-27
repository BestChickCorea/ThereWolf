/* SPDX-License-Identifier: MPL-2.0
 * Hand shapes from the tracker's 21 points: which fingers are up, a fist, an open hand, a pinch. One set of code for every page
 * that watches a hand (tools/make_pages.py puts it in them). Points: { x, y, z } on one scale (pixels, or metres).
 * 0 wrist; thumb 1-4; pointing finger 5-8; middle 9-12; ring 13-16; little 17-20; each from its knuckle to its tip */
'use strict';
const FINGERS = (() => {
  const d = (a, b) => Math.hypot(a.x - b.x, a.y - b.y, (a.z || 0) - (b.z || 0));
  const NAMES = { fist: 'FIST', 1: '1 FINGER', 2: '2 FINGERS', 3: '3 FINGERS', 4: '4 FINGERS', open: 'OPEN', pinch: 'PINCH' };
  /* what the shapes are told by. up: each finger's tip, how far past its middle joint it is from the wrist, in palms (+ straight, - curled).
   * thumb: how far its tip is out from the pointing finger's knuckle and the hand's side. pinch: thumb tip to pointing tip, as seen in the
   * picture. With the other fingers curled a pinch can't be told from a fist */
  function measure(p) {
    const palm = Math.max(d(p[0], p[9]), d(p[0], p[5]) * 1.03, d(p[0], p[17]) * 1.12, d(p[5], p[17]) * 1.35) || 1;
    const up = [5, 9, 13, 17].map(k => (d(p[0], p[k + 3]) - d(p[0], p[k + 1])) / palm);
    return { up, thumb: Math.min(d(p[4], p[5]), d(p[4], p[9])) / palm, pinch: Math.hypot(p[4].x - p[8].x, p[4].y - p[8].y) / palm, palm };
  }
  /* one look, with the last answer's fingers (they need more to change than to stay) */
  function look(m, was) {
    const up = m.up.map((v, i) => v > (was && was.up[i] ? 0.04 : 0.16));
    /* two pinches. All fingers coming down to the thumb: the tips lie together in the picture (their depth is too rough to ask for), the
     * pointing finger isn't at full length, and the others aren't curled. Or an OK sign: the pointing finger down, the other three up */
    const had = was && was.shape === 'pinch', rest = m.up.slice(1);
    const pinch = (m.pinch < (had ? 0.66 : 0.54) && m.up[0] < (had ? 0.42 : 0.36) && rest.every(v => v > 0.03))
      || (m.up[0] < (had ? 0.16 : 0.08) && rest.every(v => v > 0.16));
    const thumb = m.thumb > (was && was.thumb ? 0.42 : 0.52), n = up.filter(Boolean).length;
    const shape = pinch ? 'pinch' : n === 0 ? 'fist' : n === 4 && thumb ? 'open' : n;
    return { up, thumb, shape };
  }
  /* follows a hand: a new shape counts once two looks agree; a pinch once four do, since a hand
   * that opens or closes passes through one. see(points) -> the shape */
  function reader() {
    let now = null, next = null, times = 0;
    return {
      see(p) {
        const m = measure(p), l = look(m, now);
        if (!now || l.shape === now.shape) { now = l; next = null; } else if (next === l.shape) { if (++times >= (l.shape === 'pinch' ? 4 : 2)) { now = l; next = null; } } else { next = l.shape; times = 1; }
        return { shape: now.shape, raw: l.shape, m };
      },
      lost() { now = next = null; },
    };
  }
  return { NAMES, measure, look, reader };
})();
if (typeof module !== 'undefined') module.exports = FINGERS;
