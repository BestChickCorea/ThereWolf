An air theremin for the M-VAVE FM-1. The first release, and very new.

**Try it in the browser, no FM-1 needed:** https://bestchickcorea.github.io/ThereWolf/emu/ ·
**Install:** https://bestchickcorea.github.io/ThereWolf/install/ (back up your FM-1 first) ·
**Guide:** https://bestchickcorea.github.io/ThereWolf/manual/

### Three ways to play

- **WAND**: hold an Android phone and tilt it. Up is higher, face down is silent.
- **HAND**: lay the phone face up and hold a bare hand over it, 18 to 75 cm. The camera works inside the page; no picture is kept or sent.
- **MINI**: no phone. Hover a hand up to about 5 cm over the FM-1's own keys.

WAND and HAND need https://bestchickcorea.github.io/ThereWolf/phone/ open in Chrome on Android. iPhone browsers have no Web Bluetooth.

### What it does

- Six voices: sine, valve, strings, singer, glass and reed, in seven built-in sounds.
- 16 scales, and a pull to their notes from none at all to standing right on them. Or glide freely.
- Echo, a long space and shimmer. Vibrato of your own, or its own when you hold still.
- Tilt, height, roll, shake, thumb, hand open and hand side to side can each shape the sound.
- REC teaches it your own lowest and highest point.

### Tested on an FM-1

0.2.2 has been played on one FM-1. The rest was tested in the simulator: the engine, the phone's messages, MINI on readings recorded from that FM-1, the
installer, and the emulator in Chrome.

### Known limits

- MINI is good on a USB cable. On battery the signal is much weaker: it feels little until you touch the keys, and is not precise.
- HAND answers a little later than WAND: a phone's camera looks about 12 times a second.
- Eleven keys in the middle don't play while MINI, or KEYS HAND, is on.
- No arpeggiator, chords, looper or MIDI out yet.

### Files

- `therewolf-0.2.2.fwsc`: the firmware, for the installer page or M-Flasher.
- `ThereWolf.Installer.html`: the installer page with the firmware inside. It opens from disk in Chrome or Edge.
- `compiler.txt`, `SHA256SUMS`: what built it, and each file's hash. Built and tested by `./build.sh` from this tag, not on GitHub.

Unofficial: not made or endorsed by M-VAVE. Installing is at your own risk. MPL-2.0.
