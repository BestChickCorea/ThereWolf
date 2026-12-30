An air theremin for the M-VAVE FM-1. Still very new.

### New in 0.12.0: MIDI both ways

- **Controllers in.** Thirty of ThereWolf's controls can be turned by MIDI CC, from a computer over USB or from a box in the TRS socket: voice, brightness, vowel, scale, echo, space, the arpeggio, the drums, the mix, tempo and more. The guide has the whole table. GLO's MIDI OUT page names each one as it comes in, and sets the channel.
- **Clock out,** over USB. MIDI OUT has three new settings: CLOCK ONLY, 1 CH + CLOCK and MPE + CLOCK.
- **Start and Stop, both ways.** Yours start and stop ThereWolf's music, and your hand plays on. PLAY sends them when the clock goes out.
- A clock coming into the TRS socket is passed on to the computer, evened out.
- Tested on a real FM-1, with a computer: every controller, Start and Stop both ways, and the clock: exactly 120 BPM, no tick missing, 95% of them within a quarter of a millisecond. Not tried yet: a box in the TRS socket, and a music program following the clock.

### New in 0.11.2: a mix that holds together, and STOP leaves your hand playing

- **PLAY stops only the music.** With the drums, a track or a genre on, a tap stops it and another starts it, and your hand plays on. Hold PLAY for silence; a tap brings everything back. With no music on, PLAY switches the sound off and on, as before.
- **The kick makes the room.** The music, the echo and the space dip under it and swell back within the beat, deeper than before; your hand dips a little. DUCK (SEQ, DRUMS) sets how far.
- **HAND LEVEL** (FX, twice, knob 4) is how loud you are beside the music. Playing never turns the music or the drums down.
- **The sounds are evened out.** Each is brought to about the same loudness. Your own fades stay fades.
- **PUNCH is the glue:** it holds everything together, slowly enough to let the drum hits through. OFF leaves only the balance.
- Less work for the chip, SWARM most of all.
- Tested on a real FM-1: its 1,235 checks passed. The hardest combination takes 88% of the chip.
- 0.11.1 was never released: its changes are in this one.

### New in 0.11.0: a clearer layout

- **Each button asks one thing.** HOME: how you play. EDIT: what it sounds like. ENV: how a note begins, slides and ends. SEQ: what plays along.
- **Moved:** SOUND, TWO SOUNDS and PAINT are on EDIT. STRUM and FINGERS are on HOME, GLIDE on ENV, and TRACK, SONG and SONG CHORDS on SEQ.
- **Fewer pages.** REACH has all of how your movement becomes a note: curve, which way, response, steady hand. TRACK + TIME, the first page of SEQ, has the track, its part, the tempo and the swing.
- **Only the pages you can use.** STRUM is there in WAND and HAND, FINGERS in HAND, CHOIR when NOTES BY is CHOIR, TURING when it is the arpeggio's pattern, SONG CHORDS when you have chosen a song. They are the last of their button, so the others keep their places.
- As with every update, the settings start fresh. Your drawn waves, your own songs and what makes it easier to read and play stay, if you pressed SAVE.

**GENRES: pick a style, and it writes the songs**

- **Twelve genres** on the TRACK knob (SEQ), after the eight tracks: AMBIENT, HOUSE, TECHNO, TRANCE, DRUM + BASS, TRAP, LO-FI, SYNTHWAVE, DUB, REGGAETON, BOSSA NOVA and FUNK.
- **Each shake writes another song** in that genre: tempo, chords, drums, bass, arpeggio, tune, sounds and shape. There are 99 in each, and the same SHAKE number always brings back the same one.
- **Ready to play.** Each genre gives your hand a sound, a scale that fits and a job for every movement. Change any of it, and it stays from song to song. PRESETS puts another sound over it.
- **Leave the genre, and your own settings come back.**
- Tested on a real FM-1: all 1,227 checks passed, three songs of every genre among them. With every layer in, a genre takes 41 to 67% of the chip.

### New in 0.10.0: TRACKS that write themselves, STRUM, and songs

- **TRACKS:** turn PRESETS past HARP RUN. Eight pieces that write themselves, each ready to play: its sound, chords, bass, drums and a small tune, with your movements already given their jobs. **MOONLIT LAKE** drifts, **PACK HUNT** drives, **NIGHT TRAIN** rolls on a tune that rewrites itself, **GLASS RAIN** is strings for your thumb, **DEEP DEN** is slow and full of echo, **FACE DANCE** plays every part with your own scanned face, **SNOWED IN** is soft and swinging, **HOWL AT DAWN** climbs.
- **You play the solo, and lead.** Roll right for more energy and more layers come in; roll left and they thin out. In HAND, the fingers you hold up let them in (FINGERS: LAYERS), and a pinch freezes it. When you play, the track's tune makes room.
- **Shake, and it is written anew:** other chords, another tune, from the next bar. The same throw is the same piece again.
- Every piece goes through eight parts, from its opening to its top and home, and then writes itself afresh. HOME, six times: TRACK, any track under any sound, and knob 2 goes to another part.
- **STRUM** (EDIT, three times): 5 to 16 strings on the phone for your thumb, or in the air for a hand sliding sideways. The new sound **HARP RUN** starts with it. Reload the phone's page for this.
- **SONGS:** 17 ready ones that follow your key, and four of your own with up to eight chords, for the strings, the choir, the arpeggio and the tracks. The next chord comes with each strum, on the beat, or with a fist; the white keys and the phone pick one. They can go round, back and forth, or wander.
- **Shaking can be switched off:** SEQ until it says SHAKE, knob 3: SHAKES, NOTHING. It also takes a firmer shake now.
- **ENERGY** is a new job in the mod matrix.

### New in 0.9.0: SCAN, a face becomes the sound

- **Scan a face:** with PAINT open, press it on your phone. Four lines across the face, at the forehead, eyes, nose and mouth, become the four drawn tones. Press Keep this when you like them. A picture, a drawing or anything the camera sees works too.
- **LIVE:** the sound follows your face as it moves. Open your mouth, smile, turn your head. Keep this holds the face you have at that moment; turning Live off puts your own tones back.
- The camera works inside the page, and **no picture is kept or sent.** Only the lines go to the FM-1.
- **TOGETHER** (SOUND page, KNOB 4, with the voice PAINTED): all four tones at once, as one richer sound.
- **PARTS** (CHOIR page, KNOB 4, with PAINTED): each note of a chord has a tone of its own, the mouth lowest and the forehead highest. The new sound **FACE CHOIR** starts with it.
- **Every control on one page:** https://bestchickcorea.github.io/ThereWolf/controls/ shows everything inside ThereWolf, named and explained, live on your FM-1 over USB, in Chrome or Edge. Change it there or on the FM-1: each follows the other. The browser version has the same page.
- **Clearer:** the phone shows which wave is a tone you hear and which is the wobble that moves it, and the wobble looks different. The CHOIR page says how to turn CHOIR on.
- Fixed: after a test from a computer, drawn tones were not heard again until something else was drawn.
- Reload the phone's page for this.

### New in 0.8.3: MINI slides, and no longer drones

- **SLIDE:** in MINI, KNOB 4 one step on. Draw a finger along the keys, touching or just above, with no need to press, and the note swoops after it. From the left end to the middle, up to four octaves; the seven keys on the right can't feel you. By USB cable. To leave it, hold SEL for a second.
- **Fixed: a low note that would not stop in MINI,** in 0.8.2. To feel for a pressed key it kept switching its antenna, and heard that as a hand. Now it switches only when a key really is pressed. After a press on the eleven middle keys, the hover takes most of a second to come back.

### New in 0.8.2: tidier, and easier to see, hear and hold

- **Every control has one home.** Fifteen were on two pages; now each is on one, and the guide has a map. PLAY has range, scale, pull and who plays the notes.
- **ARP and SEQ:** a tap only turns their pages. **Hold to start, hold to stop.**
- **The mod matrix speaks each control's own numbers:** WILD 20-70%, not "50%". A control that a movement moves shows how far on its own page too.
- **MINI: press a key, and it takes over** as a new note of its own. Your hover fades under it and comes back when you let go. All 27 keys play now.
- **Hold GLO for large print,** for as long as you hold it. PRINT keeps it on. The words and numbers in the knob boxes are bigger too.
- **Your phone can read the FM-1 to you:** each page, knob and value in big words, or spoken aloud. Reload the phone's page for this.
- **STEADY HAND,** for a hand that trembles. **HOLDING:** how long a hold is. **CALM** pictures, with nothing blinking. A **CONTRAST** color. All of these stay when you install a newer version.

### New in 0.8.1: TWO SOUNDS, and nine new voices

- **TWO SOUNDS** (HOME, three times): a second sound along with your hand, or for the arpeggio or the keys, with its own level and brightness.
- **Struck:** BELLS, from wood through glass and bell to gong, and PLUCK, a string. In a scale, your hand plucks each note it reaches.
- **Held:** ANALOG with sync and a sub, WAVES (64 waves from Pleroma), FM, ORGAN with a rotor, SCANNED, SWARM and WIND.
- Each has up to two controls of its own, on the page after CHOIR, and in the mod matrix for your hand.
- Seven new sounds: WOLF HARP, BELL WOODS, SYNC FANG, DEEP WAVES, NIGHT CHAPEL, HIVE MOON and NORTH WIND.
- Fixed: a wobble stayed on when you went from CAVE PAINTING to another sound.

### New in 0.8.0: PAINT

- **Draw a line on your phone, and it is the sound you play.** You hear it as you draw. In HAND, hold REC and draw in the air with one fingertip.
- Four drawn tones, and MORPH melts one into the next. Put it on your wrist. ALGORITHM has them as PAINTED, and the new sound CAVE PAINTING starts with them.
- Drawn waves stay clean on high notes. Ready shapes to start from: hill, ramp, square, ripples and more.
- **WOBBLE:** a slow shape, drawn or chosen, that moves brightness, volume, bend or any other control, in time with the drums or a MIDI clock.
- Reload the phone's page for this.

### New in 0.7.0: MIDI out

- **Play your computer with your hand,** over USB. Choose ThereWolf as the MIDI input in your music software, press GLO twice and turn knob 1.
- **ONE CHANNEL** works with nearly everything, with slides as pitch bend (2 semitones). **MPE** gives each note its own channel and whole glides (48 semitones).
- Chords, arpeggios and drums go out as notes, the drums on channel 10. Your movements go out as controllers; SEND ONLY picks one, for MIDI learn.
- OWN SOUND turns the FM-1's own voice off. It is all off until you turn it on. No clock goes out yet; a clock coming in still leads.

### Also new: SHAKE

- **Shake the phone, or wave your hand from side to side,** while the drums or an arpeggio play, and the pattern comes back shaken: rolls, soft extra hits, rests, octaves, long and short notes.
- **WILD** goes from the plain pattern to wild and always back again. Put it on your wrist.
- There are 99 shakes, and the same number always sounds the same. **Hold SAVE to keep** one: it becomes the new plain pattern.
- The notes always fit your scale, the kick always stays, and it keeps time with a MIDI clock. (Holding SAVE used to save; now a tap does.)

### New in 0.5.0: drums and Turing

- **Drums:** press SEQ. A kick, a snare, a hat and a tuned drum in your key, made from scratch, in three kits. Each has a Euclidean rhythm of its own: so many hits, spread evenly over so many steps.
- **BUSY** takes all four from a bare kick to very full, and goes well on your hand. DUCK dips everything else under the kick.
- **Turing:** an arpeggio pattern that slowly rewrites itself, in your scale. Your hand moves the whole tune, and can set how fast it changes. The sound SLEEPWALK starts with it.
- Drums, arpeggio and Turing keep one time: their own, or a MIDI clock's.

### And your fingers: pinch and freeze

- **Fingers:** in HAND, with a choir, each finger you raise lets in one more note of the chord. A fist is silence, an open hand is all of it. **Or let in the drums,** one finger at a time.
- **Pinch** to hold the sound just as it is, and take your hand away: turn knobs, or change the chord. A quick pinch stays until the next one; or keep pinching, and open your hand to let go. Both screens say so all the while.
- **Or pinch to freeze it:** the sound hangs in the air, and you play on over it.
- All three are on a new page, ENV twice, and off until you turn them on.
- **The phone buzzes** when it sees a shape you're using, and in WAND at each new note of your scale. A button turns it off. Reload the phone's page for all of this.

### New in 0.4.0: CHOIR

- **Hold a chord on the keys, and your hand sings it,** with any of the six voices, in WAND, HAND and MINI. No hand, no sound. One chord melts into the next.
- One key plays a whole chord from your scale. **Or play your own:** two keys or more sing just those notes, and with ONE KEY on ITS NOTE every key is only itself. The chord stays when you let go, and its keys light up. The screen names it.
- Two new sounds to start from: MOON CHOIR and TIDE.
- **SINGER is a mouth.** In HAND, opening your hand moves its vowel. A new page, MOUTH, has SIZE (a child to a giant), WHISPER, and BLEND, for how differently a choir's four singers hold their mouths. SIZE and WHISPER can go on your hand too.
- PUNCH, a compressor with one knob: FX, twice.
- **Every new build starts fresh,** with its own settings and not the ones saved by the build before. The print size and color stay.

### New in 0.3.1: clean and even

- **No more distortion on loud notes.** SINGER, SLOW HOWL and CLASSIC with a chord held were the worst. A limiter now turns a peak down just before it comes, and the echo no longer cuts off loud sounds. DRIVE still growls when you ask it to.
- **SINGER is as loud on every note.** Some notes used to ring out ten times stronger than others.
- The six voices are about as loud as each other, and the ten sounds much closer than they were. Most are a little quieter than in 0.3.0: turn MASTER up.

### From 0.3.0: the arpeggiator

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
- HAND ROLL: turn your flat hand over the camera, as you would roll the phone. HAND SIDE is now called HAND SLIDE. Both go back to the middle when your hand is gone. Reload the phone's page for this; the FM-1 says so when the page is too old.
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

- Sixteen voices, one of them your own drawing or a face, and two at a time. Twenty-two built-in sounds.
- 16 scales, and a pull to their notes from none at all to standing right on them. Or glide freely.
- Echo, a long space and shimmer. Vibrato of your own, or its own when you hold still.
- Tilt, height, roll, shake, thumb, hand open and hand slide can each shape the sound.
- REC teaches it your own lowest and highest point.

### Tested on an FM-1

With 0.12.0, build 39, on one FM-1 on a USB cable:

- 1,342 checks run over USB, passed (one of them in a second run, after the check itself was corrected: it had counted the clock's ticks over a little more time than it reckoned with): every button and knob on every page in WAND, HAND and MINI, a made-up phone and hand sent to every job in the mod matrix, CHOIR in every voice, two sounds at once, PAINT, a live face, the page of controls, fingers and pinches, the drums, SHAKE, STRUM, songs, the eight tracks, three songs of every genre, and MIDI OUT: 67 notes reached the computer.
- The engine takes 13 to 58 % of the chip with the built-in sounds and tracks as they start, up to 71 % with every layer of a track in, and at most 79 % (ORGAN) with four keys, a full arpeggio, the drums at their busiest and every effect. The hardest is a face choir with SWARM along as a second sound, 82 % (88 % in 0.11.2, with a phone linked); sixteen strings of SWARM with everything on take 70 %: if it crackles, turn the second sound off first.

By hand, with 0.9.0 and an Android phone:

- Scan a face and LIVE, with a real face on an Android phone: the sound keeps up with the mouth, and does not tremble.
- MIDI with a music program, Caustic 3: MIDI OUT plays it, set to ONE CHANNEL or to MPE, and its clock sets ThereWolf's tempo.
- The page of controls, in Chrome on a Mac over USB: it connects, a change is on the FM-1 at once, and Undo takes it back.
- SLIDE played by hand, with SEL and FX used from it. It was built from readings of that FM-1: what each row of keys feels of a finger, in `docs/MEASUREMENTS.md`, which is new and open to yours.

This release is build 39 (GLO shows it). In the simulator, all its tests pass, among them 1,329 checks over a simulated USB cable. For 0.9.0, 8,559 comparisons of the sound found no lit control that does nothing, and no dim one that does something.

Checked over USB, but with no report yet of playing them by hand with a phone: STRUM, songs, tracks and genres. Not tried yet: MIDI OUT with a synth made for MPE, and, on an FM-1, MINI's hover on battery since 0.2.2.

### Known limits

- MINI is good on a USB cable. On battery the signal is much weaker: the hover feels little until you touch the keys, and SLIDE says it needs the cable.
- SLIDE can't feel the seven keys on the right, and its pitch moves most around the ninth key. While it listens, SEL and FX have to be held for about a second.
- After a press on the eleven middle keys, MINI's hover takes most of a second to come back.
- HAND answers a little later than WAND: it waits for the phone's camera, and for the page to find your hand in the picture.
- Eleven keys in the middle don't play while KEYS HAND is on.
- No looper yet. MIDI goes out over USB only: the TRS socket is an input. Notes that come in aren't played.

### Files

- `therewolf-0.12.0.fwsc`: the firmware, for the installer page or M-Flasher.
- `ThereWolf.Installer.html`: the installer page with the firmware inside. It opens from disk in Chrome or Edge.
- `licences.zip`, `compiler.txt`, `firmware.json`, `SHA256SUMS`: the licences, what built it, what firmware hubs read, and each file's hash.

Built, tested and signed on GitHub from this tag.

Unofficial: not made or endorsed by M-VAVE. Installing is at your own risk. MPL-2.0.
