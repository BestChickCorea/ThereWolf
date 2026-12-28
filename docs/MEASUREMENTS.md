# What an FM-1 can sense: measurements

For developers and AI agents who work on the M-VAVE FM-1. Everything here was read from **one real FM-1**, unless it says otherwise. Add your own at the end: how is below.

**How sure is it?** *Measured*: we have the readings. *Seen*: noticed once, with few readings. *Not known*: nobody has tried, or the try settled nothing. Results from a simulator don't belong here.

## In short

| Question | Answer | How sure |
|---|---|---|
| Can the keys feel a bare hand? | Yes, by the mains hum a body carries: clear to 5 cm on a USB cable, gone by 15 cm | Measured |
| And on battery? | Barely: to 2 cm, and about a seventh as strong on touching | Measured |
| Does the steady level of the row change with a hand? | No use | Measured |
| Does sending from the other rows help (SEND)? | No | Measured, on battery |
| Can Wi-Fi strength feel a hand? | No order to it | Measured |
| Can Bluetooth strength tell how far a phone is? | Roughly: to about 60 cm, enough for a swell | Measured |
| A phone's tilt? | Very well: strays 0.05°, 70 ms there and back | Measured |
| A hand over a phone's camera? | Very well: within 0.3 cm, 15 to 40 cm | Measured, few takes |
| Can the keys tell *where* along them a finger is? | Left from middle, yes, and smoothly between, with two rows listening. Not the right end | Measured, one session, USB |
| Do the keys feel a light touch as a press? | No: they are rubber switches | Seen |

## The key matrix

11 columns, scanned one a tick at 10 kHz. Key numbers here count from 0, the lowest, to 26.

| Row pin | Keys | Also on it | Converter channel of its own |
|---|---|---|---|
| PA8 | 0 to 8, the left nine | Buttons 0 (FX) and 1 (SEL) | Yes, 1 |
| PA7 | 9 to 19, the middle eleven | | Yes, 0 |
| PA6 | 20 to 26, the right seven | Four buttons | No. The probe reads it through PA10, an LED line, while it drives the row |

A row listens when its pull-up is off and it is only an input. **Its keys are dead meanwhile.** ThereWolf reads PA7 in one frame of three: 11 readings summed to a round, 10000 / 33 = 303.03 rounds a second. The code is `FM1_INPUT_FIELD` in `tools/patches/felucca-bsp.patch`.

## Row PA7 as an antenna

Values are counts of one 10-bit reading. Hum is the size of the 60 Hz swing (this FM-1 is where mains is 60 Hz). One hand, one place, December 2026.

| Hand | Hum on USB | Hum on battery |
|---|---|---|
| Touching | 4.25 | 0.56 |
| 2 cm | 1.12 | 0.22 |
| 5 cm | 0.74 | 0.10 |
| 10 cm | 0.51 | 0.07 |
| 15 cm | 0.44 | 0.05 |
| Nothing near | 0.43 | 0.06 |

- On USB each distance was recorded once, on battery the nearest four twice.
- **On USB the hum at rest isn't always the same:** 0.43, 0.41, 0.31 and 0.03 in four sessions. Learn it each time.
- **The resting level isn't fixed either:** 431, 552 to 554, and 543, in different builds. Don't build in a number.

### Pressing a listening key, and switching the row back (USB, 0.8.2)

- At rest 543. A hand resting on the keys never took it under 538. **A pressed key holds it at 53 to 62.** So a press shows, even though the key is dead: under 200 for two rounds is a safe sign.
- After a press, or after the row has been keys, it returns exponentially: **time constant 98 ms, about 0.6 s to settle.** Straight after being keys it read 938.
- **Trap: that settling looks like a hand.** 0.8.2 switched the row to keys and back 15 times a second and waited only 13 ms. The hum read 9.48 with nobody there, and 0.06 with the switching stopped. It heard itself, and droned. Switch only on a real press, then wait until it has settled.

### Playing it

- Hovering works better over the middle than at either end (said by the player, 0.8.3). The antenna is only the middle eleven keys, which would explain it.

## SLIDE: pressed keys as a ribbon (0.8.3 build 21, since replaced)

*Seen, once, sound off.* A light slide: no key registered in 128 looks. A firm slide: followed from the lowest note for about 2 s, up to key 7 or 8, then nothing. Whether the finger was lifted there or keys 9 and up didn't answer is **not known**. Holding the end keys registered nothing, but the player may not have been ready. As a touch strip, it was no use to the player.

## Two rows: where is the finger? (0.8.3 build 22)

*Measured, 28 December 2026: USB, 60 Hz mains, one hand, one session.* PA8 listens as well as PA7. **Yes: left and middle tell apart, clearly, touching and hovering.** The right end can't be felt.

Share is left / (left + middle), each less its hum at rest.

| Finger | Hum, left row | Hum, middle row | Share |
|---|---|---|---|
| Nothing near | 0.65 ±0.03 | 0.64 ±0.04 | |
| Touching the left end | 1.92, again 1.96 | 0.86, again 0.86 | 0.85, again 0.86 (±0.02) |
| Touching the middle | 0.89, again 0.87 | 2.60, again 2.43 | 0.11, again 0.11 (±0.01) |
| Touching the right end | 0.68, again 0.69 | 0.74, again 0.72 | nothing felt |
| Just above the left end | 1.25 ±0.11 | 0.81 | 0.78 ±0.04 |
| Just above the middle | 0.86 | 1.56 ±0.08 | 0.18 ±0.03 |
| Just above the right end | 0.69 | 0.73 | nothing felt |

- Left and middle differ by 33 times the noise touching, 12 times hovering. The hovers were recorded once, and "just above" wasn't measured in cm.
- **The share hardly depends on how near the finger is,** so it can be the place while left + middle is the nearness.
- **Sliding, it goes over smoothly**, the same both ways: 0.84, 0.81, 0.76, 0.66, 0.54, 0.43, 0.29, 0.15, 0.13 in steps of 0.3 s.
- **But not evenly.** It changes mostly near the seam between the rows (keys 8 and 9), and is nearly flat further along each row. Two wide antennas are no ruler: expect a glide over the part around the seam, not a note for each key. How many keys wide that is was **not measured**.
- **Past the middle row the hum fades to nothing** while the share stays near 0.05. That looks the same as lifting the hand there.
- **The resting level is another one:** 178 left and 151 middle with both rows listening, against 543 for PA7 alone. Why is not known. **So "under 200 is a pressed key" does not hold here.**
- Not known: battery.

**Pressing, while both rows listen** (*measured*, each once, held about 5 s):

| | Level left | Level middle | Hum left | Hum middle |
|---|---|---|---|---|
| Nothing near | 178 | 151 | 0.63 | 0.61 |
| Lowest key held down | **52** | 113 | 3.3 | 0.8 |
| A middle key held down | 177 | **47** | 0.8 | 4.1 |
| SEL held down | 178 | 151 | 0.70 | 0.96 |

- **A pressed key doesn't end the reading.** The row's level falls by 100 and more, but the hum goes on, and is stronger than touching. Only the jump itself has to be waited out: it looks like hum for a moment.
- **SEL can't be seen** while PA8 listens: no level moves. Only the hand that reaches for it is felt, faintly: 0.35 to 0.45 over rest for both rows together, where a finger just above the keys gives 0.7 and more. FX is on the same row and wasn't recorded.

**What ThereWolf makes of it** (SLIDE, 0.8.3 build 23; `sense_slide` in `app/app.c`): the place is the share, the nearness left + middle. When a faint hand lasts 0.45 s, the rows become keys for 50 ms to look for SEL and FX, then settle for about 0.6 s. Played back in the simulator, both recordings work. On the FM-1 the player says it feels good (*seen*, 28 December 2026, build 23) and SEL and FX work from it. It runs only on USB: on battery it is switched off, and nobody has measured the two rows there. MINI's hover still listens with PA7 alone: with both rows, SEL and FX would have to be held there too.

How it is read: PA7 in frame 1 of three, PA8 1.1 ms later in frame 2, columns 1 to 10 (column 0 is the volume knob's turn). The LEDs are dark in both. The code is `field` 3. Readings: `measurements/two rows on usb 1`.

What nearly went wrong: the hand arrived about 4 s after each step's words began, and the first report averaged the wrong moments. It said "barely apart". `tools/two_rows.mjs` now allows for it.

## The phone, the radio and the camera

- **Tilt** (Android, Chrome, `web/wand.html`): 50 poses a second, 0% missed, 23 ms apart usually, 75 ms at the longest. There and back 69 to 70 ms, 85 ms or less for 95 in 100. Held still it strays 0.05°, 0.01 semitones over two octaves.
- **Bluetooth strength**, phone moved away: 102 touching, 90 at 10 cm, 80 at 20, 78 at 40, 74 at 60, 67 at 80, the same as far away. Relative units, about a decibel each. With the phone still and a hand between: no order.
- **Wi-Fi beacons**, hand over the screen, 8 networks: about 2 dB of change in all, in no order. One moved 8 dB, but its repeats disagreed.
- **Camera** (hand height): 15.3, 20.2, 30.3 and 39.9 cm for 15, 20, 30 and 40. New heights came about 12 a second then, and 26 to 27 on the later finger page.

## Where the readings are

The two recordings SLIDE is tested with are in the source: `tests/data/rows_slide.txt` and `rows_press.txt`, a line a round, PA7's sum then PA8's.

Everything is in one file, [`measurements/ThereWolf raw data.zip`](../measurements/ThereWolf%20raw%20data.zip): the original files, and the readings as spreadsheets (CSV) with a READ ME.

In its `sessions/`, a folder a session (the tools here write theirs to `measurements/`): `frames.jsonl`, `steps.jsonl`, `kept.json` or `readings.json` (every reading), `session.json` (firmware, date, notes) and `report.md`. Read the notes: some takes are marked to be left out. **The reports' own verdicts can be too kind:** "could play a melody" in `keys on usb 1` is wrong, and its note says why.

| Folder | What | Firmware |
|---|---|---|
| `keys on usb 1` | PA7, 11 distances, USB | 0.0.1 |
| `send on usb 1`, `send on battery 1` | PA7 with the other rows sending | 0.0.2 |
| `room on usb 1` | Wi-Fi beacons | 0.0.2 |
| `wand 1` | Tilt and Bluetooth strength | 0.0.2 |
| `camera hand 1` | Hand height by camera | 0.0.2 |
| `nothing near on usb 1` | PA7 with nobody near, 10 s | 0.3.0 |
| `drone on usb 1` | PA7 hearing its own switching | 0.8.2 |
| `press on usb 1` | PA7: resting, holding, tapping, sliding | 0.8.2 |
| `slide keys on usb 1` | SLIDE, by pressed keys | 0.8.3 (21) |
| `two rows on usb 1` | PA7 and PA8 both listening: touching, hovering, sliding | 0.8.3 (22) |
| `two rows pressed on usb 1` | The same, with keys and SEL held down | 0.8.3 (22) |

## Measuring

- **Two rows**, about 65 s, spoken on a Mac: `node tools/two_rows.mjs "measurements/two rows on usb 1" "a note"`, after `npm install` in `tools/therewolf-mcp`. FM-1 on USB, ThereWolf 0.8.3 build 22 or later. It plays nothing and saves nothing on the FM-1. With `--press` first, it looks at pressed keys and SEL instead, about 45 s.
- **Everything else:** the build in `measuring/`, with its Claude extension. How the readings travel: `docs/PROTOCOL.md`.

Rules that saved us from wrong answers:

1. Begin and end with nothing near, and **record each place twice.** Without repeats, drift passes for a hand.
2. Keep USB and battery in sessions of their own.
3. **Look at the readings over time before you average.** With spoken steps the hand comes about 4 s after the words begin.
4. Tell the person exactly where to hold the hand, and check that they are ready. We lost two steps to that.
5. Write down what didn't work too.

## Add yours

Copy this to the end, keep the folder with the readings, and correct "In short" if your result changes it. Don't delete an older result: say what replaces it.

```
## Title: the question it answers
Date, who measured (a name or handle you're happy to make public), which FM-1 (a different one from ours?)
Firmware and build. USB or battery. What else was plugged in. Mains 50 or 60 Hz.
How: what was held where, for how long, how many times.
Result: a table, with units and the spread.
What it means, and how sure: measured, seen, or not known.
What went wrong, or was left out, and why.
Readings: measurements/<folder>
```
