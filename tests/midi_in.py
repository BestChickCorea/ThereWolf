# SPDX-License-Identifier: MPL-2.0
"""MIDI IN and CLOCK OUT in the simulator: python3 midi_in.py HOST. Every controller of the table turns its control over all it has, on its channel only;
the guide's table says the same as the firmware; a clock's Start and Stop are PLAY's; ours goes out with Start and Stop, and isn't followed when it comes back."""
import re, subprocess, sys, tempfile, pathlib
HOST, bad, n = sys.argv[1], [], 0
top = pathlib.Path(__file__).resolve().parent.parent
def run(lines):
    with tempfile.TemporaryDirectory() as d:
        open(d + "/s.txt", "w").write("\n".join(["wait 3500", *lines]) + "\n")
        return subprocess.run([HOST, d + "/s.txt", d], capture_output=True, text=True).stdout
def check(name, lines):
    global n
    t = run(lines); n += len(re.findall(r"^  ok ", t, re.M)); bad.extend(f"{name}: {l}" for l in t.split("\n") if l.startswith(("FAIL", "line ")))
    return t
src = (top / "app/midi_in.inc").read_text(); par = (top / "app/params.inc").read_text()
table = [(int(a), b) for a, b in re.findall(r"\{(\d+), (P_\w+)\}", src.split("CC_IN[] = {")[1].split("};")[0])]
assert len(table) == 32 and len({c for c, _ in table}) == 32
# the number of each control, and its ends, as the firmware tells a computer
PN = {k: int(v) for k, v in re.findall(r"(\w+): (\d+)", re.search(r"const P = \{(.*?)\}", (top / "tools/therewolf-mcp/check.mjs").read_text(), re.S)[1])}
names = re.sub(r"/\*.*?\*/", "", re.search(r"enum \{\s*P_VOICE.*?P_N\b", par, re.S)[0], flags=re.S); num, at = {}, 0
for tok in re.split(r"[,{]", names):
    m = re.match(r"\s*(P_\w+)\s*(?:=\s*(.+?))?\s*$", tok, re.S)
    if m:
        if m[2]: at = eval(m[2], {}, {**num, "SRC_N": 9, "DR_N": 4})
        num[m[1]] = at; at += 1
for k, v in PN.items():
    if "P_" + k in num and num["P_" + k] != v: bad.append(f"the test counts P_{k} as {num['P_' + k]}, the check as {v}")
CONST = {"V_N": 16, "ARP_N": 8}
def ends(p):
    m = re.search(r"\[" + p + r"\] = \{\"[^\"]*\", (\w+), ([\w -]+), ([\w -]+),", par)
    f = lambda x: eval(x, {}, {**CONST, "SCALE_N": len(re.search(r"SCALE_NAME\[[^\]]*\] = \{(.*?)\}", par, re.S)[1].split(","))})
    return f(m[2]), f(m[3])
low, high, other = [], [], []
for cc, p in table:
    lo, hi = ends(p); i = num[p]
    low += [f"midi USB B0 {cc:02X} 00", "wait 40", f"expect p{i} {lo}"]; high += [f"midi TRS B0 {cc:02X} 7F", "wait 40", f"expect p{i} {hi}"]
    other += [f"midi USB B0 {cc:02X} 00", "wait 40", f"midi USB B1 {cc:02X} 7F", f"midi USB 90 {cc:02X} 7F", "wait 40", f"expect p{i} {lo}"]
check("to the low end", low); check("to the high end", high); check("another channel, or a note", other)
check("the channel chosen", ["tap GLO", "wait 40", "tap GLO", "wait 40", "turn K2 4", "midi USB B4 4A 7F", "wait 40", "expect p1 100", "midi USB B0 4A 00", "wait 40", "expect p1 100"])
# while MIDI OUT plays, what it sends isn't taken back from the computer; 88 is, and so is the small jack
check("an echo", ["tap GLO", "wait 40", "tap GLO", "wait 40", "midi USB B0 58 00", "wait 40", "turn K1 1", "midi USB B0 4A 7F", "wait 40", "expect p1 0", "midi USB B0 58 40", "wait 40", "expect p1 50", "midi TRS B0 4A 7F", "wait 40", "expect p1 100"])
# the end of notes and resets, as software sends them when it stops: nothing changes, and the sound goes on
check("all notes off", [*(f"midi USB B0 {c:02X} 00" for c in range(120, 128)), "wait 60", "expect sounding 1"])
seq = ["press SEQ", "wait 560", "release SEQ", "wait 200", "expect p73 1"]
for port in ("USB", "TRS"):
    F8, FA, FB, FC = (f"midi {port} {x} 00 00" for x in ("F8", "FA", "FB", "FC")); tick = [F8, "wait 20"]
    check(f"Start and Stop by {port}", [*seq, "expect band 1", *tick * 48, FC, "wait 40", "expect band 0", "expect sounding 1", *tick * 5, "expect band 0", FA, *tick * 1, "expect band 1", *tick * 30, FC, "wait 40", "expect band 0", FB, *tick * 2, "expect band 1",
        "tap PLAY", "wait 40", "expect band 0", FC, "wait 40", "tap PLAY", "wait 40", "expect band 1"])
check("Stop with no music", ["midi USB FC 00 00", "wait 40", "expect band 1", *seq, "expect band 1"])
out = ["tap GLO", "wait 40", "tap GLO", "wait 40", "turn K1 3", "wait 100", "expect p97 3"]
t = check("CLOCK ONLY", [*out, "out", "expect p97 3", "wait 1000", *seq, "wait 2000", "tap PLAY", "wait 300", "out"])
sent = re.findall(r"^  out (\w\w) .*USB", t[t.rindex("ok p97"):], re.M)
if sent != ["FA", "FC"]: bad.append(f"CLOCK ONLY sends {sent[:9]}, not a Start and a Stop"); n += 1
def ticks(lines): return [int(x) for x in re.findall(r"clocks_out == -1, got (\d+)", run(lines))]
a = ticks([*out, "expect clocks_out -1", "wait 10000", "expect clocks_out -1", *seq, "expect clocks_out -1", "wait 10000", "expect clocks_out -1"])
for x, y in ((0, 1), (2, 3)):
    n += 1
    if abs(a[y] - a[x] - 480) > 2: bad.append(f"at 120 BPM {a[y] - a[x]} ticks in 10 s, not 480")
off = ticks([*seq, "wait 1000", "expect clocks_out -1"]); n += 1
if off != [0]: bad.append(f"MIDI OUT off, and {off} ticks go out")
# our own clock sent back, late, at another tempo: not followed by USB, followed by the small jack
check("its own clock back", [*out, *["midi USB F8 00 00", "wait 30"] * 40, "midi USB FA 00 00", "midi USB FC 00 00", "expect bpm 0", *["midi TRS F8 00 00", "wait 23"] * 40, "expect bpm 100"])
# the guide and the protocol say what the firmware does
for f in ("docs/guide.html", "docs/PROTOCOL.md"):
    said = re.search(r"MIDI IN TABLE(.*?)END OF MIDI IN", (top / f).read_text(), re.S); n += 1
    got = {int(x) for c in re.findall(r"(?:<tr><td>|^\| )([\d, and]+)(?:</td>| \|)", said[1], re.M) for x in re.findall(r"\d+", c)} if said else set()
    if got != {c for c, _ in table}: bad.append(f"{f}: its table has {sorted(got ^ {c for c, _ in table})} otherwise than the firmware")
print("\n".join(bad[:30]) if bad else f"ok midi in: {n} checks"); sys.exit(bool(bad))
