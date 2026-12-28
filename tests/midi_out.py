# SPDX-License-Identifier: MPL-2.0
"""MIDI OUT in the simulator: python3 midi_out.py HOST. Every way of playing, both kinds of MIDI, and a long wander through the controls: what went out is
followed as a synth would. No note may stay on, none may end that was not on, and the bend must land on the pitch that the engine plays."""
import random, re, subprocess, sys, tempfile
HOST, bad, said = sys.argv[1], [], []
class Script:
    def __init__(s): s.o = ["wait 3500", "ble connect"]; s.n = 0; s.pend = []
    def add(s, *a): s.o += a
    def say(s, name): s.o += ["out", "expect mode 9999"]; s.pend.append(name)          # (a line to cut the log at; its FAIL is expected)
    def hand(s, cm, ms, sh=6, op=.6, side=.5, turn=0.0):
        v, r, x, t = int(cm * 100), int(op * 16383), int(side * 16383), int(8192 + turn * 8191)
        for _ in range(ms // 50):
            s.n = s.n + 1 & 127
            s.o += [f"midi BLE E0 {v&127:02X} {v>>7:02X}", f"midi BLE E1 {r&127:02X} {r>>7:02X}", f"midi BLE E2 {x&127:02X} {x>>7:02X}", "midi BLE E7 00 40", f"midi BLE E8 {t&127:02X} {t>>7:02X}", f"midi BLE B0 69 {sh:02X}", f"midi BLE E3 {s.n:02X} 00", "wait 50"]
    def run(s):
        s.say("end")
        with tempfile.TemporaryDirectory() as d:
            open(d + "/s.txt", "w").write("\n".join(s.o) + "\n")
            t = subprocess.run([HOST, d + "/s.txt", d], capture_output=True, text=True).stdout
        cut, parts = [], []
        for l in t.split("\n"):
            if "mode" in l and "9999" in l: parts.append(cut); cut = []
            else: cut.append(l)
        for l in t.split("\n"):
            if l.startswith("FAIL") and "9999" not in l and "noteX" not in l: bad.append(l)
        return dict(zip(s.pend, parts)), t
def msgs(lines):
    return [tuple(int(x, 16) for x in m.groups()) for l in lines for m in [re.search(r"^  out ([0-9A-F]{2}) ([0-9A-F]{2}) ([0-9A-F]{2}) -> USB", l)] if m]
def ok(x, t): said.append(t) if x else bad.append(t)
class Synth:
    def __init__(s): s.on = {}; s.bend = {}; s.cc = {}; s.rng = {}; s.press = {}; s.wrong = []; s.starts = []; s.top = 0
    def take(s, ms):
        for st, a, b in ms:
            k, c = st >> 4, st & 15
            if k == 9 and b:
                if (c, a) in s.on: s.wrong.append(f"note {a} on channel {c+1} began twice")
                s.on[c, a] = b; s.starts.append((c, a, b)); s.top = max(s.top, len(s.on))
            elif k == 8 or k == 9:
                if s.on.pop((c, a), None) is None: s.wrong.append(f"note {a} on channel {c+1} ended, never on")
            elif k == 14: s.bend[c] = ((a | b << 7) - 8192) / 8191
            elif k == 11: s.cc[c, a] = b
            elif k == 13: s.press[c] = a
        return s
def play(*parts):
    y = Synth()
    for p in parts: y.take(msgs(p))
    return y
if __name__ == "__main__":
    # the gliding voice, one channel and MPE: the pitch heard is the engine's
    for mode in (1, 2):
        s = Script(); s.add("midi BLE B0 66 01", "wait 200", "tap GLO", "wait 40", "tap GLO", "wait 40"); s.hand(46, 200); s.say("off"); s.add(f"turn K1 {mode}", f"expect p97 {mode}", "turn K2 2" if mode == 1 else "wait 1"); s.say("begin")
        for i, cm in enumerate((46, 40, 52, 60, 30)): s.hand(cm, 900); s.add("expect noteX 1"); s.say(f"at{i}")
        s.add("shot screen-midi.png" if mode == 2 else "wait 1", "midi BLE B0 40 7F", "wait 1200"); s.say("away"); s.add("midi BLE B0 40 00"); s.hand(46, 600); s.say("back"); s.add("tap PLAY", "wait 300"); s.say("silent"); s.add("tap PLAY", "wait 300"); s.hand(46, 400); s.say("sounds"); s.add("turn K1 -2", "wait 100"); s.say("switched")
        d, raw = s.run();
        name = ("", "ONE CHANNEL", "MPE")[mode]; y = Synth(); want = [float(x) / 100 for x in re.findall(r"noteX == 1, got (-?\d+)", raw)][:5]
        ok(not msgs(d["off"]), f"{name}: nothing while it is off"); y.take(msgs(d["begin"]))
        for i in range(5):
            y.take(msgs(d[f"at{i}"])); ch = 1 if mode == 2 else 2
            ok(len(y.on) == 1, f"{name}: one note at height {i} ({y.on})")
            if len(y.on) == 1:
                (c, a), = y.on; p = a + y.bend.get(c, 0) * (48 if mode == 2 else 2); ok(c == ch, f"{name}: on channel {c+1}"); want and ok(abs(p - want[i]) < 0.35, f"{name}: height {i} sounds {p:.2f}, the engine {want[i]:.2f}")
        for k, n in (("away", 0), ("back", 1), ("silent", 0), ("sounds", 1), ("switched", 0)): y.take(msgs(d[k])); ok(len(y.on) == n, f"{name}: {len(y.on)} notes, {k}")
        ok(not y.wrong, f"{name}: {y.wrong[:3]}")
    # the choir's four, an arpeggio and the drums: what is on, and how often
    for mode in (1, 2):
        name = ("", "ONE CHANNEL", "MPE")[mode]; G = ["tap GLO", "wait 40", "tap GLO", "wait 40", f"turn K1 {mode}", "wait 100"]
        s = Script(); s.add("midi BLE B0 66 01", "wait 200", "turn PRESET 10", *G); s.hand(50, 300); s.add("key 4 down"); s.hand(50, 400); s.add("key 4 up", "expect chord 4"); s.say("chord"); s.add("midi BLE B0 40 7F", "wait 900"); s.say("gone"); d, _ = s.run()
        y = Synth().take(msgs(d["chord"])); ok(len(y.on) == 4 and len({c for c, _ in y.on}) == (4 if mode == 2 else 1), f"{name}: a chord is {sorted(y.on)}"); y.take(msgs(d["gone"])); ok(not y.on and not y.wrong, f"{name}: the choir stops {y.on} {y.wrong}")
        s = Script(); s.add("midi BLE B0 66 01", "wait 200", *G, "press SEQ", "wait 560", "release SEQ", "wait 100"); s.hand(50, 400); s.say("x"); s.hand(50, 4000); s.say("drums"); s.add("press SEQ", "wait 560", "release SEQ", "wait 200", "press ARP", "wait 560", "release ARP", "wait 200"); s.hand(50, 400); s.say("y"); s.hand(50, 4000); s.say("arp"); s.add("expect bpm 9998"); s.say("z"); d, raw = s.run()
        bad[:] = [b for b in bad if "9998" not in b]; bpm = int(re.search(r"9998, got (\d+)", raw)[1])
        t = [m for m in msgs(d["drums"]) if m[0] == 0x99]; ok({m[1] for m in t} <= {36, 38, 42, 46, 47} and len(t) > 12, f"{name}: drums in 4 s: {len(t)}, {sorted({m[1] for m in t})}")
        t = [m for m in msgs(d["arp"]) if m[0] >> 4 == 9 and m[0] != 0x99]; ok(len(t) > 4, f"{name}: arpeggio notes in 4 s at {bpm} bpm: {len(t)}"); y = play(*list(d.values())); ok(not y.wrong, f"{name}: {y.wrong[:3]}")
    # a long wander
    for seed in range(int(sys.argv[2]) if sys.argv[2:] and sys.argv[2].isdigit() else 6):
        r = random.Random(seed); s = Script(); s.add(f"midi BLE B0 66 {r.randint(0,1):02X}", "wait 200", "tap GLO", "wait 40", "tap GLO", "wait 40", f"turn K1 {1 + seed % 2}"); down = set(); j = 0
        for i in range(90):
            q = r.random()
            if q < .45: s.hand(r.uniform(18, 80), r.choice((50, 150, 400)), r.choice((6, 6, 6, 1, 2, 3, 4, 5, 7)), r.random(), r.random(), r.uniform(-1, 1))
            elif q < .65:
                k = r.randrange(1, 25)
                s.add(f"key {k} up" if k in down else f"key {k} down", "wait 60"); down ^= {k}
            elif q < .72: s.add("press ARP", "wait 560", "release ARP", "wait 200")
            elif q < .78: s.add("press SEQ", "wait 560", "release SEQ", "wait 200")
            elif q < .84: s.add(f"turn PRESET {r.choice((-3,-1,1,2,5))}", "wait 60")
            elif q < .87: s.add("tap PLAY", "wait 60")
            elif q < .90: s.add("tap SEL", "wait 100")
            elif q < .94: s.add(f"midi BLE B0 40 {r.choice(('00','7F'))}", "wait 300")
            else: s.add("tap GLO", "wait 30", "tap GLO", "wait 30", f"turn K{r.choice((1,2,4))} {r.choice((-1,1))}", "wait 60")
            if i % 4 == 3: s.say(f"p{j}"); j += 1
        for k in down: s.add(f"key {k} up")
        s.add("wait 100"); s.say("last"); d, raw = s.run(); y = play(*d.values()); m = sum((msgs(v) for v in d.values()), [])
        # what is still on at the end belongs to what still plays: switch it off and it must be quiet
        s.o = s.o[:-2]; s.pend.pop(); s.add("tap HOME", "wait 60", "tap GLO", "wait 40", "tap GLO", "wait 40", "turn K1 -5", "wait 200", "expect p97 0"); d, raw = s.run(); y = play(*d.values())
        ok(not y.on, f"wander {seed}: left on {y.on}"); ok(not y.wrong, f"wander {seed}: {y.wrong[:4]}"); ok(len(y.starts) < 600, f"wander {seed}: {len(y.starts)} notes are too many"); said.append(f"wander {seed}: {len(y.starts)} notes, {y.top} at once, {len(m)} messages")
        ok(len(y.starts) > 1, f"wander {seed}: only {len(y.starts)} notes")
    if "-v" in sys.argv: print("\n".join(said))
    print("\n".join("FAIL " + b for b in bad) if bad else f"ok MIDI OUT: {len(said)} checks"); sys.exit(bool(bad))
