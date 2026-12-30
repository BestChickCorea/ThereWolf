# The phone and ThereWolf 0.1 and later

Bluetooth MIDI. From the page, on channels 1 to 7 as pitch bends of 14 bits: 1 the main reading, 2, 3, 4 the pose's number (last: it closes a pose, and comes
back on channel 16, from 0.2 one in eight), 5 the round trip in 0.1 ms, 6 and 7 the thumb across and up, 8 the hand's speed (0.05 cm/s from 8192, just before its pose), 9 the hand's roll (90 degrees a side, from 8192; from 0.3). Channel 1 also: note 60 the thumb touching, CC 64 face down or no hand,
CC 102 the page's mode (0 WAND, 1 HAND), CC 104 teach (0 the lowest note, 1 the highest), CC 105 the hand's shape (1 a fist, 2 to 5 one to four fingers, 6 open, 7 a pinch; from 0.4.1). To the phone, from 0.4.1: CC 105 whether shapes count (1 fingers, 2 a pinch, 3 both), CC 106 a new note (2: the key's own), to buzz for, CC 107 what a pinch keeps going (0 nothing, 1 held, 2 frozen; 3 and 4 the same, while the pinch lasts).

| | channel 1 | 2 | 3 |
| --- | --- | --- | --- |
| WAND | tilt, -90..90 degrees | roll, -180..180 | shake, 0.01 m/s² |
| HAND | height, 0.01 cm | how open, 0..1 | left to right, 0..1 |

From the FM-1, on channel 16: CC 103 "I am 0.1 or later" (until CC 102 comes), CC 102 its SEL switched. A page that hasn't heard 103 sends HAND dressed as
WAND, for the measuring build.

# PAINT (from 0.8.0)

The FM-1 to the phone, channel 16: CC 109 which wave is drawn (1 to 4 a tone, 5 the wobble, 0 the page is closed), then the wave as it is, `AF` point (0 to 63) height
(0 to 127, 64 the middle); CC 110 its REC is held (1) or not. From the phone, channel 1: CC 108 1 a stroke begins, `A0` point height for each point drawn, four to a
packet, CC 108 0 it is over. A page from before 0.8 ignores it all.

# SCAN (from 0.9.0)

The FM-1's CC 103 is 2 or more, not 1, where it takes this; the phone's page offers SCAN only then. The phone, channel 1: CC 112 1 to 4, the `A0` points after it are for that
tone, whichever is on the page; CC 112 0 it is over. Each tone is heard as it comes, and is YOURS from then on. A CC 108 also ends it. No picture is ever sent: only
4 times 64 heights.

LIVE, where CC 103 is 3: CC 113 1 begins it, and the FM-1 keeps a copy of its four tones. Then CC 112 and `A0` as above, on and on, only the points that have moved, in
any order. It sounds with no hand there, and leaves MORPH alone. CC 113 2: what is there now is kept. CC 113 0, or the link lost: the copy comes back.

# STRUM and songs (from 0.10.0)

The FM-1 to the phone, channel 16: CC 114 how many strings, + 64 when there is a song to choose chords from (0: no strings, the thumb has its pad again); CC 116 a chord's number
(1 to 8; 0 what the strings are, without a song), CC 117 its root (0 to 11, C is 0), CC 118 its kind (`KIND_SHORT` in `app/params.inc`; 0 an empty place); CC 115 the chord that is on now.
From the phone, channel 1: CC 116 1 "I know STRUM", CC 115 1 a stroke begins, then `A1` string velocity for each string it crosses; CC 114 1 to 8 chooses a chord, 127 the next.

# READ THE FM-1 (from 0.8.2)

The phone, channel 1: CC 111 1 it wants the screen's words from now on, 2 all of this page now, 0 no more. The FM-1, channel 16, only while asked: `EE` a b, two letters
of ASCII at a time; 1 1 begins a text (and drops one half sent), a 0 in either place ends it. At most 8 letters every 15 ms.

# MIDI OUT (from 0.7.0)

Over USB, off until GLO's second page turns it on. Notes: a new one goes on before the last goes off, so a mono synth slides. ONE CHANNEL: every voice on the
chosen channel, bend 2 semitones. MPE: lower zone of 7; the gliding voice on 2, keys or choir on 3 to 6, the arpeggio on 7 and 8, bend 48, the breath as channel
pressure. Both set the bend range themselves (RPN 0) when switched on. Drums on 10: 36, 38, 42, 46 (open), 47 (tuned). Controllers, at most 90 a second and only when they
change, on the chosen channel or on 1: 11 breath, 74 bright, 70 vowel, 16 height or tilt, 17 roll, 18 open or thumb up, 19 slide or thumb across.

# CLOCK OUT, and MIDI IN (from 0.12.0)

MIDI OUT 3, 4 and 5 (CLOCK ONLY, ONE CHANNEL and MPE with it) send F8, 24 a beat, stopped too. FA goes a millisecond before the first tick of a beat, when the drums, a track or a
genre start; FC when they stop. A 10 kHz timer sends each at its moment. Meanwhile a clock from USB is not followed; one from the TRS socket is, and is passed on. In: F8, FA
(from the beginning), FB (on from here) and FC, by USB or the TRS socket. The music goes with the first F8 after FA or FB. No song position.

Controllers in, by USB or the TRS socket, on the chosen channel: 0 to 127 over all the control has. 70 and 74 are not taken from USB while notes go out. 120 to 127, and notes, do nothing.

<!-- MIDI IN TABLE -->

| CC | Control |
| --- | --- |
| 1 | Vibrato depth, as a mod wheel. It switches vibrato on |
| 5 | Glide, up and down |
| 7 | Hand level |
| 12 | Echo time |
| 14 | Drive |
| 15 | Shimmer |
| 20 | Voice |
| 21 | Scale |
| 22 | Key |
| 23 | Pull to notes |
| 24 | Arpeggio pattern |
| 25 | Arpeggio steps |
| 26 | Arpeggio level |
| 27 | Drums off, on |
| 28 | Busy |
| 29 | Drum level |
| 30 | Duck |
| 31 | Punch |
| 70, 89 | Vowel |
| 72 | Fade out |
| 73 | Fade in |
| 74, 88 | Brightness |
| 75 | Size |
| 76 | Vibrato rate |
| 78 | Vibrato wait |
| 85 | Wild |
| 86 | Keys level |
| 87 | Tempo, 40 to 240 |
| 91 | Space |
| 94 | Echo |

<!-- END OF MIDI IN -->

# MINI over USB (from 0.2.2)

The measuring build's `01`, `02` and `40` below, with only the antenna's rounds filled in and nothing sent by the other rows (8192). Chosen source SEND, a capture
plays back the 48 s test kept by GLO's REC, faster than it was made: 14544 rounds, 8 s each at nothing near, 3, 2, 1, 0 cm, nothing near; the first 3 s of each are
marked 126, on the way there. The USB flag is the test's own. Any other source: the rounds as they come (nothing if MINI or KEYS HAND isn't on).

From 0.8.3 (22), source 6 (TWO ROWS): while it captures, rows PA7 and PA8 both listen and nothing plays. Each round is PA7's 11 readings summed, then PA8's 10
(columns 1 to 10) summed, as they are: not + 8192, though `decode` takes 8192 off all the same. `tools/two_rows.mjs` uses it; `docs/MEASUREMENTS.md` has what was found.

# Testing it over USB (from 0.3.0, build 9)

Frames `F0 7D 54 57 <cmd> … F7`, answered by the same with cmd + 40 (hex). `app/remote.inc` has them all; `tools/therewolf-mcp/check.mjs` uses them. `10 1` starts a test: the
settings are copied. `10 0`, or 5 s of silence, puts them back. In a test: `13` sets a value, `15` holds buttons, `16` turns a knob, `17` holds keys, `18` is a made-up phone's
pose (the real one is not listened to). SAVE does nothing. Any time: `11` the state, `12` every value, `14` one parameter, `19` the screen, `1C` a movement, `1D 1` lets MIDI OUT speak in a test, and counts its messages, `1E` draws, and from build 30 strums: pairs `7C` string plucks one, `7B 0` a stroke begins, `7B n` chooses chord n. `5B`, the live values, ends from build 30 with the chord's number, how many strings were plucked (7 bits), how many there are, the lowest one's note; then the track's part (0 none), its energy (0 to 100), its layers (1 pad, 2 bass, 4 arpeggio, 8 tune) and how often it has gone round.

**A page of controls** (`1F op …`, from 0.9.0 build 29; `web/controls.js`): any time but during a test, and for good, as the knobs do it. Answered `5F op ok …`, ok 0 while a test runs.
`0 p v v` sets a value (v + 8192, low 7 bits first), `1 n` a built-in sound, `2 m` WAND, HAND or MINI, `3 0/1` the sound off or on, `4` SAVE, `5 s 0/1` whether a movement's left does the same as its
right. `6 p` and `7` only ask: what a control can be, and the sounds, by name, each ended by a 0. An older ThereWolf doesn't answer.

# The measuring build's readings over USB

SysEx, all frames `F0 7D 54 57 <cmd> … F7`. Numbers are 7 bits a byte, the low bits first. The code: `app/app.c`
(`stream`, `app_sysex`) and `tools/therewolf-mcp/protocol.mjs`.

| From the computer | |
| --- | --- |
| `01` | who are you; answered `41`, version, text. Any frame keeps the readings coming for 5 s |
| `02 p v v` | p 0 the source (0 SEND, 1 HUM, 2 PHONE, 3 ROOM, 4 TILT, 5 DISTANCE), 1 the distance in cm (126 moving, 127 nothing near), 2 capture v seconds (0 stops), 3 the tone, 4 teach far (0) or near (1) |
| `04 i` | capture i of those kept with no computer listening: `45`, i, how many, source, distance, USB, readings (2), number (2), battery (2), then hum, sent and level: mean x 500 + 2^20 (3), spread x 5000 + 2^20 (3) |
| `05` | forget them |
| `03` | the networks: a `43` each (index, channel, −dBm, beacons, name), then `44` (how many, the channel) |

`40`, 25 a second: sequence, time (5 bytes, ms), flags (1 WAND, 2 capturing, 4 countdown, 8 a USB host powers it, 16 a phone linked, 32
its page listening, 64 tone), source, distance, capture number (2), battery in 4 mV (2), position (2), readings lost; then four lists, each its count first:

- the antenna's rounds, 10000 / 33 = 303.03 a second: 11 readings of 10 bits summed (2), then the readings while the other rows sent less
  those while they didn't, + 8192 (2). Which slots send swaps each round, so take an even number of rounds. (0.0.1: one reading each)
- Bluetooth packets: age in ms, RSSI2 (3), RSSI1 (3), channel byte
- beacons: age, network index, −dBm
- poses: age, tilt, roll, shake (0.01 m/s²), number, round trip in 0.1 ms (0 none), 2 bytes each

and the thumb: bit 0 touching, bit 1 face down, x (2), y (2).

RSSI2 is the radio's own word. fm1-base's notes give dBm = 21 − (w & 63) − T[w >> 8 & 63], with the table T unknown. We take T as
its index, so "strength" here is relative and only roughly a dB a unit.
