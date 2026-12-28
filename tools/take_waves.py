# SPDX-License-Identifier: MPL-2.0
"""WAVES' tables, out of Pleroma (same author, MPL-2.0): tools/take_waves.py PLEROMA/app/dsp/wave_data.h app/dsp/waves.h
Eight of its sixteen families: those that differ most from ThereWolf's other voices. 8 waves each, 5 lengths of overtones (64 .. 4), 256 bytes"""
import re, sys
s = open(sys.argv[1]).read()
names = re.findall(r'"(\w+)"', s[s.index("WAVE_FAMILY"):s.index(";", s.index("WAVE_FAMILY"))])
v = [int(x) for x in re.findall(r"-?\d+", s[s.index("= {", s.index("WAVE_DATA[128]")):])]
assert len(v) == 128 * 5 * 256, len(v)
take = ["HOLLOW", "VOCAL", "CHANT", "STRING", "REED", "PHASE", "FOLD", "CHIP"]
o = ["/* SPDX-License-Identifier: MPL-2.0 */", "/* Made by tools/take_waves.py from Pleroma's wavetables. Don't edit. */", "#pragma once", "#include <stdint.h>",
     "static const int8_t WAVES[8][8][5][256] = {"]
for n in take:
    f = names.index(n)
    o.append("{" + ",\n".join("{" + ",".join("{" + ",".join(map(str, v[((f * 8 + w) * 5 + m) * 256:][:256])) + "}" for m in range(5)) + "}" for w in range(8)) + "},")
open(sys.argv[2], "w").write("\n".join(o) + "\n};\n")
