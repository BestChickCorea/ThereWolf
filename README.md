<h1 align="center"><a href="https://bestchickcorea.github.io/ThereWolf/"><img src="web/art/poster.svg" width="360" alt="ThereWolf: a wolf howls inside a ringed moon, its voice winding out in ribbons"><br>ThereWolf</a></h1>

<p align="center"><b><a href="https://bestchickcorea.github.io/ThereWolf/emu/">Play it in your browser</a> · <a href="https://bestchickcorea.github.io/ThereWolf/install/">Install it</a> · <a href="https://bestchickcorea.github.io/ThereWolf/manual/">Read the guide</a></b></p>


An air theremin for the M-VAVE FM-1, played with an **Android phone**: hold it as a **WAND**, or lay it down and play over it with a bare **HAND**.
Or with no phone at all: **MINI**, a hand close over the FM-1's own keys.
0.7.0 has been tested on one FM-1, by its maker (see the release notes, which also say what has not been tried).

<p><img src="docs/img/screen-wand.png" width="180" alt="The FM-1's screen in WAND: the note as it sounds, over a ribbon of notes">
<img src="docs/img/screen-hand.png" width="180" alt="The FM-1's screen in HAND">
<img src="docs/img/screen-mini.png" width="180" alt="The FM-1's screen in MINI: a bare hand over the keys">
<img src="docs/img/screen-controls.png" width="180" alt="MOD MATRIX: what a movement does"></p>

**It is very new.** WAND, HAND and MINI all play on the one FM-1 it has been tried on, MINI well on a USB cable and poorly on battery.
Expect changes, and please open an issue with what you find.

You need an M-VAVE FM-1, a computer with Chrome to install from, and for WAND and HAND an Android phone with Chrome. An iPhone's browsers have no Web Bluetooth.

## Start

1. Back up the FM-1 with M-Flasher. Open [the installer](https://bestchickcorea.github.io/ThereWolf/install/) in Chrome or Edge on a computer and press Install.
2. On the phone, open https://bestchickcorea.github.io/ThereWolf/phone/ in Chrome, press Connect and choose FM-1.
3. Turn MASTER low, then up as you play.

**WAND:** nose up is higher. Face down is silent. **HAND:** tap HAND on the phone (or SEL on the FM-1), lay the phone face up and hold an open hand
over it: 18 cm is the lowest note, 75 cm the highest. Closing the hand fades the sound. The camera works in the page; no picture is kept or sent.

**MINI:** SEL until MINI is lit, then take your hand away for three seconds while it learns the room. It feels a hand to about 5 cm: touching the keys is the
lowest note, 5 cm the highest, and farther is silence. It hears the mains hum your body carries, so it is best on a USB cable. On battery the hum is several times weaker:
expect 2 to 4 cm and a slower answer, and lay the FM-1 on a table rather than holding it. GLO shows what it hears, with a hand / the room alone. Its RANGE is its own (1 octave). Eleven keys in the middle don't play in it; the others do.

**MINI's test**, to see what it gets in your room: GLO, then REC, and hold a hand where the screen says for 48 seconds. The FM-1 keeps it until it is switched off, and
Claude's helper on a computer (`tools/therewolf-mcp`) reads it over USB as a SEND capture of 60 seconds. HUM reads MINI live.

## The FM-1

| | |
| --- | --- |
| SEL | WAND, HAND or MINI |
| PLAY | sound on or off |
| REC | teach the reach: go to your lowest note, REC, your highest, REC |
| PRESETS | the built-in sounds. Your range, key, octave and reach stay |
| ALGORITHM, SELECT | the voice, the key |
| OCT − + | the octave, of your hand's range and of the keys together |
| SAVE | keeps everything for the next time (lit when something isn't kept) |

Buttons with pages; press again for the next. The four boxes on the screen are knobs 1 to 4, left to right. Hold GLO for large print.

| | |
| --- | --- |
| HOME | PLAY: voice, range, scale, pull. SOUND: brightness, vowel, drive, the keys' level |
| EDIT | NOTES: key, octave, scale, pull to notes. GLIDE: up, down, curve, direction. REACH: RESPONSE (SMOOTH, QUICK, FASTEST), notes by your hand or the keys |
| ENV | FADE: what makes the sound (always, the thumb pad or an open hand, the other hand on the keys), fade in and out |
| LFO | VIBRATO: your own, always, or when you hold still. MOD MATRIX: K1 picks a movement, K2 what it changes, K3 how much |
| FX | echo, space, shimmer |
| ARP | ARPEGGIO: pattern, steps, chord, span (in octaves). TIME: tempo, length, swing, rhythm. MIX: its level, the gliding voice's, ring, accent. AIR: whether your hand sets the notes or the speed |
| GLO | large print, the screen's color, the phone's link and how often it talks (30 MS is slow, 8 to 15 good), how busy the FM-1 is, the version |

**RESPONSE**: QUICK is the usual. FASTEST overshoots a little when a HAND stops suddenly. GLIDE (EDIT) adds its own time on top.

**ARP** starts an arpeggio on your hand's note, from the notes of your scale. With no scale the whole chord slides with your hand. Hold ARP to stop it. Hold ARP and tap
PLAY in time for the tempo. A MIDI clock, by USB or the TRS socket, sets it by itself.

**PULL TO NOTES** needs a scale: 0% glides freely, 50% leans towards the notes, 100% stands on them. **KEYS HELD** as the scale uses the keys you hold.
**KEYS HAND** lets the other hand play: rested on the keys it is strong, lifted it fades. Eleven keys in the middle don't play while it is used.
The **MOD MATRIX** can send tilt or height, roll (the phone's or your hand's), how near the phone is, the thumb pad, shaking, how open the hand is, its slide left to right, and the hand on the keys to
volume, brightness, vowel, vibrato, bend, echo, space, shimmer, or the arpeggio's speed or length.

**MIDI OUT** (GLO twice) plays your computer over USB: notes with pitch bend on one channel, or MPE, with your movements as controllers. The guide lists them.

Not yet: the looper, the sequencer, MIDI over Bluetooth, a clock out.

## Files

`app/` the firmware, `web/wand.html` the phone's page, `measuring/` the build that first measured what an FM-1 can sense, with its helper for
Claude, `web/` the site's pages, `docs/PROTOCOL.md` what the phone, the FM-1 and a computer say to each other. The hooks added to fm1-base are in `tools/patches`.

## Build

Linux x64: `tools/setup_open_tc.sh` fetches the open compiler, then `./build.sh` fetches fm1-base at the commit used, runs the tests in the simulator and
writes `dist/`. It needs Python 3, Node, a C compiler and git; with Playwright and Chrome it tests the installer page too, and with Zig 0.17 (`ZIG=`) it
makes the emulator and the web site in `build/pages` (Python needs Pillow and segno). `tools/publish_pages.sh` puts that on the `gh-pages` branch.

MPL-2.0. Unofficial: not made or endorsed by M-VAVE. Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) with [pi32v2-llvm](https://github.com/jvitkauskas/pi32v2-llvm). The hand tracker is Google's
MediaPipe Hands (Apache-2.0), which the page fetches from jsDelivr.
