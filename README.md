<h1 align="center"><a href="https://bestchickcorea.github.io/ThereWolf/"><img src="web/art/poster.svg" width="360" alt="ThereWolf: a wolf howls inside a ringed moon, its voice winding out in ribbons"><br>ThereWolf</a></h1>

<p align="center"><b><a href="https://bestchickcorea.github.io/ThereWolf/emu/">Play it in your browser</a> · <a href="https://bestchickcorea.github.io/ThereWolf/install/">Install it</a> · <a href="https://bestchickcorea.github.io/ThereWolf/manual/">Read the guide</a></b></p>


An air theremin for the M-VAVE FM-1, played with an **Android phone**: hold it as a **WAND**, or lay it down and play over it with a bare **HAND**.
Or with no phone at all: **MINI**, a hand close over the FM-1's own keys.
It has been tried on one FM-1, by its maker. 0.12.0 passed its 1,342 automatic checks there, every sound, track and genre among them. The release notes say what has not been tried.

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
expect 2 to 4 cm and a slower answer, and lay the FM-1 on a table rather than holding it. GLO shows what it hears, with a hand / the room alone. Its RANGE is its own (1 octave). A key pressed takes over from the hover as a note of its own.

**SLIDE**, in MINI: turn KNOB 4 one step and take your hands off for three seconds. Then draw a finger along the keys, touching or just above, with no need to press: from the left end to the middle the note
swoops up, and over the seven keys on the right it goes silent. USB cable only. To leave, hold SEL for a second, or turn KNOB 4 back.

**MINI's test**, to see what it gets in your room: GLO, then REC, and hold a hand where the screen says for 48 seconds. The FM-1 keeps it until it is switched off, and
Claude's helper on a computer (`tools/therewolf-mcp`) reads it over USB as a SEND capture of 60 seconds. HUM reads MINI live.

## The FM-1

| | |
| --- | --- |
| SEL | WAND, HAND or MINI |
| PLAY | stops and starts the drums, track or genre; your hand plays on. With none of them, sound on or off. Held: silence |
| REC | teach the reach: go to your lowest note, REC, your highest, REC |
| PRESETS | the built-in sounds. Your range, key, octave and reach stay |
| ALGORITHM, SELECT | the voice, the key |
| OCT − + | the octave, of your hand's range and of the keys together |
| SAVE | keeps everything for the next time (lit when something isn't kept) |

Buttons with pages; press again for the next. The four boxes on the screen are knobs 1 to 4, left to right. Hold GLO for large print.

| | |
| --- | --- |
| HOME: how you play | PLAY: range, scale, pull, notes by. REACH: curve, which way, RESPONSE (SMOOTH, QUICK, FASTEST), STEADY HAND. STRUM (WAND, HAND). FINGERS (HAND). CHOIR (with NOTES BY: CHOIR) |
| EDIT: the sound | SOUND. TWO SOUNDS. PAINT |
| ENV: how a note begins, slides, ends | FADE: what makes the sound (always, the thumb pad or an open hand, the other hand on the keys), fade in and out, the keys' level. GLIDE: up, down |
| LFO | VIBRATO. MOD MATRIX: K1 picks a movement, K2 what it changes, K3 how much, in that control's own numbers. WOBBLE |
| FX | ECHO + SPACE. DRIVE + PUNCH |
| ARP | ARPEGGIO, FEEL, MIX, TURING (when it is the pattern). A tap turns the page; **held, it starts or stops the arpeggio** |
| SEQ: what plays along | TRACK + TIME: track, part, tempo, swing. DRUMS, DRUM PATTERN, SHAKE, SONG, SONG CHORDS (with a song). The same: **held, it starts or stops the drums** |
| GLO | PHONE + SCREEN: print, color, calm pictures, how long a hold is. MIDI OUT. **Held: large print while you hold it** |

**RESPONSE**: QUICK is the usual. FASTEST overshoots a little when a HAND stops suddenly. GLIDE (ENV) adds its own time on top.

**Hold ARP** for an arpeggio on your hand's note, from the notes of your scale. With no scale the whole chord slides with your hand. Hold ARP again to stop it. Hold ARP and tap
PLAY in time for the tempo. A MIDI clock, by USB or the TRS socket, sets it by itself, and its Start and Stop work the music.

**TRACKS**: turn PRESETS past HARP RUN for eight pieces that write themselves, each with its sound, chords, bass, drums, a tune, and jobs for your movements. You play over them.
Roll, or the fingers you hold up, let the layers in; a pinch freezes; a shake writes it anew. TRACK (SEQ) puts any of them under any sound.

**GENRES**: twelve more on the TRACK knob, from AMBIENT to FUNK. Each shake writes another song in that genre, 99 in each, with gestures and a lead sound already set up. Leave it, and your own settings come back.

**STRUM** (HOME, three times) gives the phone strings for your thumb, or a hand strings in the air. **SONG** holds up to eight chords for them, the choir, the arpeggio or a track: 17 ready ones, and four of yours.

**PULL TO NOTES** needs a scale: 0% glides freely, 50% leans towards the notes, 100% stands on them. **KEYS HELD** as the scale uses the keys you hold.
**KEYS HAND** lets the other hand play: rested on the keys it is strong, lifted it fades. Eleven keys in the middle don't play while it is used.
**SCAN**, on the PAINT page: press Scan a face on the phone, and the lines of a face, or any picture, become four tones. **LIVE** lets the sound follow the face as it moves. The sound FACE CHOIR gives each note of a chord a tone of its own.
The camera works in the page; no picture is kept or sent.
The **MOD MATRIX** can send tilt or height, roll (the phone's or your hand's), how near the phone is, the thumb pad, shaking, how open the hand is, its slide left to right, and the hand on the keys to
volume, brightness, vowel, vibrato, bend, echo, space, shimmer, or the arpeggio's speed or length.

**MIDI OUT** (GLO twice) plays your computer over USB: notes with pitch bend on one channel, or MPE, with your movements as controllers, and a clock with Start and Stop if you like.

**MIDI IN,** by USB or the TRS socket: thirty controls by CC, clock, Start and Stop. [The guide has the tables](https://bestchickcorea.github.io/ThereWolf/manual/#midi).

**[Every control on one page](https://bestchickcorea.github.io/ThereWolf/controls/)**, named and explained, live on your FM-1 over USB. The browser version has the same page under the synth.

**Easier to see, hear and hold:** large print, a high-contrast color, calm pictures, STEADY HAND for a hand that trembles, longer or shorter holds, and the phone can show
each page, knob and value in big words, or say them aloud. The browser version speaks too.

Not yet: the looper, the sequencer, MIDI over Bluetooth, playing notes that come in.

## Files

`app/` the firmware, `web/wand.html` the phone's page, `measuring/` the build that first measured what an FM-1 can sense, with its helper for
Claude, `web/` the site's pages, `docs/PROTOCOL.md` what the phone, the FM-1 and a computer say to each other. `docs/MEASUREMENTS.md` has what an FM-1 can sense, measured, and how to add to it. The hooks added to fm1-base are in `tools/patches`.

## Build

Linux x64: `tools/setup_open_tc.sh` fetches the open compiler, then `./build.sh` fetches fm1-base at the commit used, runs the tests in the simulator and
writes `dist/`. It needs Python 3, Node, a C compiler and git; with Playwright and Chrome it tests the installer page too, and with Zig 0.17 (`ZIG=`) it
makes the emulator and the web site in `build/pages` (Python needs Pillow and segno). `tools/publish_pages.sh` puts that on the `gh-pages` branch.

MPL-2.0. Unofficial: not made or endorsed by M-VAVE. Built on [fm1-base](https://github.com/charlesvestal/fm1-base) and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) with [pi32v2-llvm](https://github.com/jvitkauskas/pi32v2-llvm). The hand tracker is Google's
MediaPipe Hands (Apache-2.0), which the page fetches from jsDelivr.
