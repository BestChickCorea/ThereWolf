An air theremin for the M-VAVE FM-1. Still very new.

### New in 0.3.0: the arpeggiator

- Press ARP, and your hand carries a whole arpeggio. It is built from your scale, so it fits wherever you move; with no scale the chord slides with your hand.
- Seven chords, six patterns, up to three octaves, swing, accent, and rhythms such as 3 of 8.
- Hold ARP and tap PLAY for the tempo. A MIDI clock, by USB or the TRS socket, takes over by itself.
- Your hand can set the speed instead of the notes, and roll, thumb or an open hand can change the speed or the length.
- Three new sounds: MOON STEPS, PACK RUN and SLOW HOWL.

### New screens

- Laid out as Subtract 101 and FM 101: four boxes for the four knobs, a live picture of what they shape, and a plain line saying what each one does.
- The mod matrix on one page: each movement, what it changes and by how much. A gold corner on a box shows that a movement works it.
- The keys can play the notes while your tilt or height does another job: bend, volume, brightness. KNOB 4 on the mod matrix.
- OCT− and OCT+ move the keys as well as your hand's range (the keys used to stay put). A setting that can't do anything at the moment is dim, and says why.
- Roll left works as well as roll right: all of the movement counts, and on the mod matrix KNOB 4 chooses whether left does the opposite of right or the same.
- HAND ROLL: turn your flat hand over the camera, as you would roll the phone. HAND SIDE is now called HAND SLIDE. Both go back to the middle when your hand is gone. Reload the phone's page for this.
- DISTANCE is now PHONE NEAR, and only in WAND. Every movement without a job says how to make it. A job for a movement that WAND, HAND or MINI doesn't have no longer acts there.
- BRIGHT works on the SINGER voice: a hum to a bright call. KEYS HAND no longer silences eleven keys while the keys play the notes, and the screen says 11 KEYS REST when it does silence them.
- The whole instrument can be tested from a computer over USB.
- Large print is a choice now: hold GLO for a second and a half. Five colors.

**Try it in the browser, no FM-1 needed:** https://bestchickcorea.github.io/ThereWolf/emu/ ·
**Install:** https://bestchickcorea.github.io/ThereWolf/install/ (back up your FM-1 first) ·
**Guide:** https://bestchickcorea.github.io/ThereWolf/manual/

### Three ways to play

- **WAND**: hold an Android phone and tilt it. Up is higher, face down is silent.
- **HAND**: lay the phone face up and hold a bare hand over it, 18 to 75 cm. The camera works inside the page; no picture is kept or sent.
- **MINI**: no phone. Hover a hand up to about 5 cm over the FM-1's own keys.

WAND and HAND need https://bestchickcorea.github.io/ThereWolf/phone/ open in Chrome on Android. iPhone browsers have no Web Bluetooth.

### What it does

- Six voices: sine, valve, strings, singer, glass and reed, in ten built-in sounds.
- 16 scales, and a pull to their notes from none at all to standing right on them. Or glide freely.
- Echo, a long space and shimmer. Vibrato of your own, or its own when you hold still.
- Tilt, height, roll, shake, thumb, hand open and hand side to side can each shape the sound.
- REC teaches it your own lowest and highest point.

### Tested on an FM-1

TO FILL IN before the release: 0.3.0 has not been played on an FM-1 yet.

### Known limits

- MINI is good on a USB cable. On battery the signal is much weaker: it feels little until you touch the keys, and is not precise.
- HAND answers a little later than WAND: a phone's camera looks about 12 times a second.
- Eleven keys in the middle don't play while MINI, or KEYS HAND, is on.
- No looper, sequencer or MIDI out yet.

### Files

- `therewolf-0.3.0.fwsc`: the firmware, for the installer page or M-Flasher.
- `ThereWolf.Installer.html`: the installer page with the firmware inside. It opens from disk in Chrome or Edge.
- `licences.zip`, `compiler.txt`, `firmware.json`, `SHA256SUMS`: the licences, what built it, what firmware hubs read, and each file's hash.

Built, tested and signed on GitHub from this tag.

Unofficial: not made or endorsed by M-VAVE. Installing is at your own risk. MPL-2.0.
