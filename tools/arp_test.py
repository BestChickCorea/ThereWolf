#!/usr/bin/env python3
# SPDX-License-Identifier: MPL-2.0
"""app/tests/arp.txt: the arpeggio on the simulated FM-1: the button, the pages, the hand's root, the scale, tap tempo, a clock."""
from pathlib import Path
o, n = ["# made by tools/arp_test.py", "wait 900", "expect arp 0", "wait 2500", "ble connect", "midi BLE B0 66 00"], 0
deg = lambda d: round((d + 90) / 180 * 16383)
def pose(times, d, roll=0, ms=50, away=0):
    global n
    for _ in range(times):
        n += 1
        for ch, v in ((0, deg(d)), (1, 8192 + round(roll / 180 * 8191)), (2, 0), (3, n)):
            o.append(f"midi BLE E{ch} {v & 127:02X} {v >> 7:02X}")
        o.append(f"wait {ms}")
LO, HI = -45, 60
at = lambda st: LO + (HI - LO) * st / 24          # two octaves up from A2 (45)
pose(20, at(12)); o += ["expect cents >5690", "expect cents <5710", "expect arp 0"]
o += ["tap ARP", "expect page 10", "expect p49 1"]; pose(4, at(12)); o += ["shot arp-big.png"]; pose(40, at(12)); o += ["shot screen-arp.png", "expect arp >56", "tap HOME"]; pose(30, at(12)); o.append("shot screen-arphome.png")
# minor scale: the hand between two notes stands on one of the scale; the chord is a minor one
o += ["tap EDIT", "turn K3 1", "turn K3 1", "turn K3 1", "expect p7 3", "tap ARP", "expect page 10", "expect p49 1", "turn K4 -1", "turn K3 5", "expect p51 5"]
pose(60, at(12.2)); o += ["expect arp >56", "expect arp <70"]
o += ["tap ARP", "expect page 11"]; pose(35, at(12)); o += ["shot screen-arptime.png", "tap ARP", "expect page 12"]; pose(35, at(12)); o += ["shot screen-arpmix.png", "tap ARP", "expect page 13"]; pose(35, at(12)); o += ["shot screen-arpair.png", "tap ARP", "expect page 10"]
# held: off; a tap: on again, the pattern it had
o += ["press ARP"]; pose(16, at(12)); o += ["expect p49 0", "release ARP"]; pose(30, at(12)); o += ["expect arp 0", "tap ARP", "expect p49 1"]; pose(20, at(12)); o.append("expect arp >56")
# ARP held, PLAY tapped twice 500 ms apart: 120 BPM; 400: 150. The arpeggio stays on
for ms, bpm in ((400, 150), (600, 100)):
    o += ["press ARP", "wait 60"]
    for _ in range(3): o += ["press PLAY", "wait 60", "release PLAY", f"wait {ms - 60}"]
    o += ["release ARP", f"expect p53 >{bpm - 7}", f"expect p53 <{bpm + 7}", "expect p49 1"]
# a clock at 90 by USB
o.append("midi USB FA 00 00")
t = 0.0
for i in range(24 * 6):
    t += 60000 / 90 / 24; w = int(t); t -= w; o += ["midi USB F8 00 00", f"wait {w - 2 - (9 if i % 6 == 0 else 0)}"]   # (each message takes the simulator 2 ms)
    if i % 6 == 0: pose(1, at(12), ms=1)
o += ["expect bpm >88", "expect bpm <92"]
pose(30, at(12)); o += ["expect bpm 0"]
# the hand gone (face down): it stops
o.append("midi BLE B0 40 7F"); pose(60, at(12)); o += ["expect arp 0", "midi BLE B0 40 00"]; pose(10, at(12)); o += ["expect arp >56"]
# the sounds that bring an arpeggio, and one that doesn't
for i in range(9): o.append("turn PRESET 1")
o += ["expect sound 9", "expect p49 1", "expect p53 >90"]; pose(60, at(8)); o += ["expect arp >40", "shot arp-slow.png"]
for i in range(9): o.append("turn PRESET -1")
o += ["expect sound 0", "expect p49 0"]
Path(__file__).resolve().parent.parent.joinpath("app/tests/arp.txt").write_text("\n".join(o) + "\n")
