# POLY-8P

On the display the firmware is called `JX-8P`.

Firmware for the M-VAVE FM-1 with the sound of the 1985 8P analogue poly (version 0.3.4-alpha), continued from the fm1-synths firmware. Four parts (A–D) play at once, each with its own sound, level and MIDI channel; they share a pool of **4 voices**. Also on board: arpeggiator, chord mode, step sequencer, live loop, delay, reverb and 8 sets. Updating from the fm1-synths version keeps your own sounds, sets, sequences and the last state.

## Controls at a glance

| Control | Action |
|---|---|
| KNOB 1–4 | the four cells at the bottom of the display |
| SELECT | page back / forward (all pages sit in one row) |
| PRESETS | sound back / forward; past the end of a group into the next one. **EDIT + PRESETS:** INIT, the neutral starting point |
| ALGORITHM | select part A–D |
| OCT − / OCT + | octave of the keys (−3 … +3) |
| OCT − and OCT + together | all notes off |
| Note keys | play the selected part |

The rule everywhere: left = less / back, right = more / forward. A knob starts at the current value; turned fast it takes bigger steps (on values with many steps).

Page buttons (EDIT, ENV, LFO, FX, ARP, SEQ, GLO):

- **tap** opens the button's pages; tap again: its next page. Coming from another button, its first page always opens (the important values are there; on EDIT the filter).
- **hold** puts the four most important values on KNOB 1–4 at once, whatever page is shown (footer "HOLD: …"). Let go: the knobs belong to the page again.

| Hold button | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| EDIT | X-MOD | 2 TUNE (DCO-2) | MIX 1 | MIX 2 |
| ENV | 1 ATTACK | 1 DECAY | 2 ATTACK | 2 RELEASE |
| LFO | RATE | DELAY | PITCH (DCO-1) | FILTER |
| FX | delay send | reverb send | delay TIME | CHORUS |
| ARP | ARP | MODE | RATE | CHORD |
| SEQ | SEQ | RATE | GATE | SHIFT |
| GLO | level A | level B | level C | level D |

Other buttons:

| Button | short | held |
|---|---|---|
| HOME | pages PLAY and MIX; in the save dialog: cancel | 1 s: bring back the edits dropped by the last sound change |
| SEL | pages SOUNDS and SETS | |
| SAVE | save the sound (on SETS: save a set); in the dialog: OK | 1 s: save as |
| PLAY | transport START / STOP (START in green); during a live recording: drop the pass | |
| REC | live loop; on the page SEQ: step recording | |

The top of the display always shows all four parts (sound, sounding voices, a red dot for unsaved changes); the bottom shows the page name and the octave. SAVE blinks while there are unsaved changes, REC blinks while recording, PLAY flashes on the beat while the transport runs.

## Pages

In the order SELECT steps through them (the sound pages follow the original's panel):

| Button | Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|---|
| HOME | PLAY | CUTOFF | RESO | ENV | RELEASE (ENV-2) |
| HOME | MIX | level A | level B | level C | level D |
| EDIT | VCF | CUTOFF | RESO | ENV | HPF |
| EDIT | VCF 2 | LFO | KEY | ENV MD | DYNA |
| EDIT | DCO-1 | RANGE | WAVE | TUNE | LFO |
| EDIT | DCO-2 | RANGE | WAVE | X-MOD | TUNE |
| EDIT | DCO-2 FINE | FINE | LFO | | |
| EDIT | DCO ENV | DCO-1 | DCO-2 | ENV | DYNA |
| EDIT | MIXER | DCO-1 | DCO-2 | ENV | ENV MD |
| ENV | ENV-1 | ATTACK | DECAY | SUSTAIN | RELEASE |
| ENV | ENV-2 | ATTACK | DECAY | SUSTAIN | RELEASE |
| ENV | VCA | LEVEL | MODE | DYNA | VOLUME |
| ENV | ENV KEY | 1 KEY | 2 KEY | SNAP | RETRIG |
| LFO | LFO | RATE | DELAY | WAVE | SYNC |
| LFO | LFO 2 | SHAPE | KEYSYNC | | |
| FX | CHORUS | CHORUS | MODE | DELAY (send) | REVERB (send) |
| FX | CHORUS 2 | RATE | | | |
| FX | DELAY | TIME | FEEDBK | TONE | LEVEL |
| FX | DELAY 2 | SYNC | PING | MOD | |
| FX | REVERB | SIZE | DECAY | DAMP | LEVEL |
| FX | REVERB 2 | TYPE | MOD | | |
| ARP | ARP | ARP | MODE | RATE | OCTAVES |
| ARP | ARP 2 | GATE | HOLD | TEMPO | |
| ARP | CHORD | CHORD | MODE | | |
| SEQ | SEQ | SEQ | RATE | GATE | SHIFT |
| SEQ | LOOP | LOOP | BARS | LONGER | SHORTER |
| GLO | VOICE | MODE | GLIDE | TIME | SHIFT |
| GLO | VOICE 2 | UNI DET | DRIFT | | |
| GLO | TEMPO | TEMPO | SOURCE | SEND | |
| GLO | MIDI | channel A | channel B | channel C | channel D |
| GLO | SYSTEM | TEST | SOUND | CORES | ANIMATION |
| SEL | SOUNDS | GROUP | | | |
| SEL | SETS | SET | LOAD | | |

Notes:

- WAVE: NOISE, SQUARE, PULSE, SAW. X-MOD: OFF, SYNC1, SYNC2, XMOD. ENV modes: 2 DOWN, 2 UP, 1 DOWN, 1 UP. VCA MODE: GATE or ENV2.
- LFO RATE is shown in Hz; with SYNC on, RATE sets a note value. LFO WAVE: S&H (sample & hold, "RANDOM" on the JX-8P), SQUARE, SINE; with SYNC, S&H steps once per note value.
- CHORD: OFF or a chord (m7, SUS2, MIN, 5+8, SUS4, 7TH, MAJ, m7b5); one key then plays the whole chord. MODE: POLY, CHORD, MONO, UNISON.
- ARP MODE: UP, DOWN, UP/DN, RAND, ORDER; OCTAVES 1–4.
- MIDI channels: OMNI or 1–16, factory setting A = 1, B = 2, C = 3, D = 4.
- SYSTEM shows the version and the load. TEST is a load test: it plays 1–8 voices and for that loads the factory sound chosen with SOUND onto parts A–C. CORES: one or two processor cores. Leave TEST at OFF for playing. ANIMATION: the little boxer on/off (saved).

## Sounds and presets

Sounds are sorted into groups. KNOB 1 (GROUP) on the page SOUNDS jumps to the start of a group; PRESETS steps sound by sound. Order of the groups:

1. **EIGENE** (own): first the 7 presets from the app (STRINGS 01, HI STRI 01, SYNTH B 01, PG8X IN 01–03, SPRUNG ODE), then the sounds saved on the device.
2. **INIT**: INIT TONE, the neutral starting point (one saw, filter open, attack 0, no modulation, no drift, sends closed), then PG8X INIT. **Hold EDIT and turn PRESETS** to load INIT TONE directly; "INIT" shows briefly at the bottom.
3. The 64 factory tones in BASS, LEAD, SEQUENCE, ZAPS, STAB, KEYS, BELLS, STR+BRASS, PAD, FX+PERC, RISERS (empty groups are skipped). Own sounds and the app presets also appear in their group.

A changed sound carries a red dot until it is saved. If you change the sound with unsaved edits, HOME (hold 1 s) brings them back.

## Parts and sets

ALGORITHM selects part A–D; the keys play the selected part, MIDI plays each part on its channel. Levels on MIX (or hold GLO), channels on MIDI. At the very first start: A POLY SYNTH, B E. BASS, C STRINGS 1, D PIANO 1.

A **set** stores the whole setup: all four parts with their sounds as they sound right now (unsaved edits included), channel, level and arp, plus delay, reverb, tempo and clock. 8 places. Sequences and loops are not part of it.

1. Tap SEL twice: page SETS.
2. KNOB 1 chooses the place.
3. KNOB 2 to the right loads the set; to the left brings back the state before loading (once).
4. To save: press SAVE on the page SETS. KNOB 1 cursor, KNOB 2 letter, KNOB 4 place; SAVE = OK, HOME = cancel. A used place is replaced.

## Sequencer and live recording

### Live loop (page LOOP)

One loop per part, for the selected part:

- **Tap REC once**: recording starts at once, the display jumps to LOOP.
- **Tap REC twice quickly**: one bar of count-in ("COUNT IN"), then recording.
- **REC again**: the recording is kept ("LOOP KEPT").
- **Tap PLAY** while recording: the running pass is dropped ("PASS DROPPED").

The first recording into an empty loop sets its length: whole bars, at most 16 (at 16 bars it ends by itself). Then the loop plays; every further recording adds to it (overdub). Each finished pass stays, PLAY only drops the running one. Notes are quantised to 1/16 and play as long as they were held.

Page LOOP:

| KNOB | Value |
|---|---|
| 1 LOOP | the part's loop ON / OFF |
| 2 BARS | length in bars; 0 = EMPTY (loop erased) |
| 3 LONGER | how BARS lengthens: REPEAT (repeat the content) or EMPTY (empty bars) |
| 4 SHORTER | how BARS shortens: START (keep the beginning) or END (keep the end) |

The loop runs at the tempo (page TEMPO or MIDI clock). PLAY stops the transport and with it the loops; START begins again at bar 1. REC with the transport stopped starts it again. After power-on all loops are OFF; the saved loops are still there, KNOB 1 switches them back on.

### Step sequencer (page SEQ)

One sequencer per part with up to 64 steps. The SEQ button shows LOOP first; tap again: page SEQ.

1. On the page SEQ press **REC**: recording starts for the selected part.
2. Every key is the next step. A key pressed while the one before is still held: tied (legato). The **top key**: a rest. **GLO + key**: the note before one step longer. MIDI notes on the part's channel count as well.
3. **REC** again: done, the sequence plays.

REC on the page SEQ starts a new sequence as soon as a key is played. REC and REC again without playing a key keeps the old sequence ("NOTHING RECORDED: SEQ KEPT"). To clear: **hold EDIT + REC** on the page SEQ ("SEQ CLEARED"). Changing the part (ALGORITHM) ends the recording.

KNOB 1 SEQ on/off, 2 RATE (note value), 3 GATE, 4 SHIFT (transpose). While the sequence plays, the keys transpose it (C4 = no shift). It runs at the tempo or with the MIDI clock; PLAY starts (from step 1) and stops.

### Tempo and clock (GLO, page TEMPO)

TEMPO 40–240 BPM. SOURCE: AUTO (follow an incoming MIDI clock, else own tempo), INT, MIDI. SEND: OFF or USB (send clock and START/STOP over USB). When a clock ends, the device goes on at its last tempo ("TEMPO KEPT").

## Saving

- **Storage per firmware:** this firmware has its own storage area. Switching between firmwares with the web installer keeps everything: coming back, you find your sounds, sequences, loops and last state again. On the first start of this version the data of the previous version is taken over.
- **MEMORY FULL** at power-on: all storage areas are taken. **OCT −/+** picks another firmware whose data may go, **SAVE** twice releases it (it then starts empty). **HOME** starts without saving.
- **SAVE short**: saves the selected part's sound to its place. A factory sound (an app preset too) stays unchanged; it is copied to the next free own place ("SAVED: USER 03"). A changed INIT TONE opens the dialog.
- **Hold SAVE 1 s**: save as. KNOB 1 CURSOR, KNOB 2 LETTER, KNOB 3 GROUP, KNOB 4 PLACE; SAVE = OK, HOME = cancel.
- 40 places for own sounds, names up to 10 characters. "MEMORY FULL": no place free.
- While saving, the sound drops out briefly (about 50 ms).
- **The last state** (the parts' sounds with unsaved edits, levels, channels, arp, effects, tempo, part, octave, page), the sequences and the loops are stored automatically, but only in a pause in playing: no note, no running arp or loop, about 1 s of silence.

## Effects

- **CHORUS** belongs to the sound: CHORUS OFF, I, II; MODE JX, I+II, FREE; RATE on the second CHORUS page.
- **Delay and reverb** exist once for the whole device. Each sound feeds them through its sends (page CHORUS: DELAY, REVERB).
- DELAY: TIME (up to 600 MS; with SYNC a note value, then also at most 0.6 s), FEEDBK, TONE, LEVEL, PING (ping-pong), MOD.
- REVERB: SIZE, DECAY, DAMP, LEVEL, TYPE (SPACE, ROOM, PLATE), MOD.

## Tips

- **Battery:** the small battery at the bottom right above OCT shows the charge in 3 bars; while charging it is green and runs, when empty it blinks red. SYSTEM shows the raw value at the top right ("BAT …") for setting the limits on the unit.
- **Animation:** at power-on the dancer dances once in large size (any key skips it); then, small, only on the pages PLAY, ARP and SEQ, at the right in a free spot (scope and notes make room, she covers nothing). She dances in time while something plays (transport, arp, sequence, loop or held keys); otherwise she stands still. SYSTEM: ANIM ON/OFF (saved).
- Before switching off, stop the transport (PLAY) and wait two seconds so the last state is stored.
- Something hangs: press OCT − and OCT + together.
- Pitch bend and the modulation wheel are not used.
- Rescue: holding OCT − while switching on starts only the update mode (no sound); a firmware can then be installed again.
