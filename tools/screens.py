#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""app/tests/screens.txt: the simulator script that takes the guide's pictures (docs/img)."""
from pathlib import Path
o, n = ["# made by tools/screens.py: the guide's pictures", "wait 900", "shot screen-start.png", "wait 2500", "ble connect"], 0
b = lambda ch, v: o.append(f"midi BLE E{ch} {v & 127:02X} {v >> 7:02X}")
def pose(times, a, r, s, ms=50):
    global n
    for _ in range(times):
        n += 1; b(0, a); b(1, r); b(2, s); b(3, n); o.append(f"wait {ms}")
deg = lambda d: round((d + 90) / 180 * 16383)
def tap(k, shot=None, hold=None):
    o.append(f"tap {k}")
    pose(30, *hold) if hold else o.append("wait 1500")
    if shot: o.append(f"shot screen-{shot}.png")
W = (deg(24), deg(0) * 1 // 1, 300)
o.append("midi BLE B0 66 00"); pose(40, *W); o.append("shot screen-wand.png")
tap("HOME", "sound", W); tap("EDIT", "notes", W); tap("EDIT", "glide", W); tap("EDIT", "reach", W)
tap("ENV", "fade", W); tap("LFO", "vibrato", W); tap("LFO", None, W)
o += ["turn K1 1"]; pose(30, *W); o += ["turn K2 5"]; pose(30, *W); o.append("shot screen-controls.png")
tap("FX", "fx", W); tap("GLO", "phone", W)
tap("LFO", None, W); tap("LFO", None, W); o += ["turn K1 -1"]; pose(30, *W); o.append("shot screen-matrix2.png")
o += ["turn K2 3", "expect p27 3"]; pose(5, *W); o.append("shot screen-dead.png"); o += ["turn K2 4"]; pose(5, *W); o.append("shot screen-shares.png")
o += ["turn K2 -7", "turn K3 -8", "expect p27 0", "expect p28 0"]; pose(5, *W)
o += ["turn K4 1", "expect p13 1"]; pose(30, *W); o.append("shot screen-free.png")
o += ["turn K2 5", "expect p28 40"]; pose(5, *W); o += ["key 10 down"]; pose(30, *W); o.append("shot screen-keysplay.png")
o += ["key 10 up", "turn K2 -5", "turn K3 -8", "tap HOME"]; pose(30, *W); o.append("shot screen-keyshome.png"); tap("EDIT", "keysnotes", W); tap("LFO", None, W); tap("LFO", None, W)
o += ["turn K4 -1", "expect p13 0", "expect p27 0", "expect p28 0"]; pose(5, *W)
tap("HOME", None, W); o.append("turn K2 1"); pose(4, *W); o.append("shot screen-turn.png"); o.append("turn K2 -1"); pose(30, *W)
o.append("press GLO"); pose(40, *W); o += ["release GLO", "expect p62 1", "tap HOME"]; pose(40, *W); o.append("shot screen-large.png")
o.append("turn K2 1"); pose(8, *W); o.append("shot screen-largeturn.png"); o.append("turn K2 -1"); pose(30, *W)
for k, nm in (("EDIT", "largenotes"), ("LFO", None), ("LFO", "largematrix"), ("GLO", "largeglo"), ("ARP", "largearp")): tap(k, nm, W)
o.append("press ARP"); pose(16, *W); o.append("release ARP")
o.append("press GLO"); pose(40, *W); o += ["release GLO", "expect p62 0", "tap HOME"]; pose(30, *W)
tap("REC", None, None); 
pose(20, *W); o.append("shot screen-teach.png"); 
tap("REC", None, W); tap("REC", None, (deg(60), 8192, 0)); tap("REC", None, (deg(60), 8192, 0))
H = (4620, 14000, 8192)
o.append("midi BLE B0 66 01"); pose(80, *H); o += ["turn PRESET 2"]; pose(60, *H); o.append("shot screen-hand.png")
o += ["turn PRESET -2", "wait 200", "tap SEL", "wait 9000", "shot screen-mini.png", "wait 200"]
Path(__file__).resolve().parent.parent.joinpath("app/tests/screens.txt").write_text("\n".join(o) + "\n")
