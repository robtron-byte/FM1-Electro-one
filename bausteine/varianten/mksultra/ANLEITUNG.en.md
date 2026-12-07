# ALPHA ULTRA

On the display the firmware is called `MKS ULTRA`.

This firmware turns the M-VAVE FM-1 into the ALPHA ULTRA, a recreation of the 1985 Alpha synth and its rack module “50”, with DCO, sub oscillator, noise, filter with high-pass, an envelope with four times and three levels, LFO, unison, chorus, EQ, delay, reverb and the sound engine's own arpeggiator. This version plays **three voices**. On top come a step sequencer and live recording (LOOP). Version 0.2.0-alpha.

## Controls at a glance

- **KNOB 1–4** set the four fields at the bottom of the display. Knobs start from the current value; turning fast takes bigger steps.
- **SELECT** steps through all pages, **PRESETS** chooses the sound.
- Tap **HOME, EDIT, ENV, LFO, FX, ARP, SEQ, GLO**: the first page of that button; tap again: the next one. The light shows the active button.
- **Hold** a button (EDIT, ENV, LFO, FX, ARP, SEQ, GLO): `HOLD: …` appears at the bottom and KNOB 1–4 set the four most important values of that button.
- **SEL**: the sound list.
- **OCT −** / **OCT +**: octave −3 to +3. Both together: all notes off.
- Everywhere: left = less, quieter, shorter; right = more, louder, longer.
- Short taps for frequent things, long holds for rare ones: tap **PLAY** = start/stop, hold **PLAY** = arp HOLD, hold **SAVE** = save as, hold **HOME** for 1 s = bring back the edits of the sound you last left.
- The top of the display shows the sound; a dot and `EDITED` mean unsaved changes (SAVE then blinks).
- Knobs show 0 to 100; switches show their step as a number.
- The keys play at a fixed velocity of 100; MIDI notes keep their velocity.

## Pages

| Button | Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|---|
| HOME | PLAY (name, oscilloscope) | CUTOFF | RESO | ENV | RELEASE |
| HOME | PERFORM | VOLUME | GLIDE | OCTAVE | CHORUS |
| EDIT | VCF | CUTOFF | RESO | ENV | KYBD |
| EDIT | VCF 2 | LFO | ENV MODE | HPF | AFTERT |
| EDIT | VCF 3 | BOOST | BOOST HZ | NO DC | LEVEL |
| EDIT | DCO | PULSE | SAW | SUB | RANGE |
| EDIT | DCO 2 | SUB LVL | NOISE | PWM | PWM RATE |
| EDIT | DCO MOD | LFO | ENV | ENV MODE | AFTERT |
| EDIT | SPECIAL | SAW VOL | PLS VOL | SYNC | TUNE |
| EDIT | SPECIAL 2 | FINE | ENV | LFO | |
| EDIT | UNISON | UNISON | DETUNE | SPREAD | R-ROBIN |
| ENV | ENV (picture) | T1 | L1 | T2 | L2 |
| ENV | ENV 2 (picture) | T3 | L3 | T4 | KEY FLW |
| ENV | VCA | VCA MODE | LEVEL | AFTERT | |
| LFO | LFO | RATE | DELAY | WAVE (SINE TRI SAW SQR S&H NOISE) | SYNC |
| LFO | LFO 2 | TRIGGER | INVERT | | |
| LFO | CONTROL | BEND | MW VCF | MW PITCH | MW WAH |
| FX | CHORUS + EQ | CHORUS | RATE | EQ FREQ | EQ GAIN |
| FX | DELAY | MIX | TIME | FEEDBK | SYNC |
| FX | DELAY 2 | SPREAD | TONE | EQ Q | |
| FX | REVERB | MIX | SIZE | PREDLY | TONE |
| ARP | ARP | MODE | RATE | RANGE | SYNC |
| SEQ | SEQUENCER | SEQ | RATE | GATE | SHIFT |
| SEQ | LOOP | LOOP | BARS | LONGER | SHORTER |
| GLO | GLIDE | MODE | TIME | TIMEMODE | CHORDORG |
| GLO | TEMPO | TEMPO | CLOCK (AUTO INT MIDI) | SEND | MIDI CH |
| GLO | VOICES | VOICES | FINE | BEND | LEVEL |
| GLO | SYSTEM (version, load) | LEVEL | ANIM | | |
| SEL | SOUNDS (list) | | | | |

The firmware is built with three voices: VOICES above 3 plays like 3. Presets with more voices (e.g. chords with four or six notes) play the three most recent notes. To fit three voices on the FM-1, filter and oscillator run a little coarser than the original (filter at twice instead of four times, oscillator at once instead of twice the sample rate); very high notes therefore sound slightly rougher.

Held buttons:

| Hold | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| EDIT | PULSE | SAW | SUB | PWM |
| ENV | T1 | T3 | L3 | T4 |
| LFO | RATE | DELAY | PITCH | FILTER |
| FX | CHORUS | DELAY | TIME | REVERB |
| ARP | MODE | RATE | RANGE | SYNC |
| SEQ | SEQ | RATE | GATE | SHIFT |
| GLO | VOLUME | GLIDE | OCTAVE | VOICES |

## Sounds and presets

- 213 presets: 6 own presets first (group **USER**), then four groups: **BANK A** (64), **BANK B** (70), **MKS** (53), **VESSEL** (20). Plus **INIT**: the neutral starting point for your own sounds (saw only, filter open without resonance, envelope attack 0 / decay medium / sustain full / release short, no modulation, sends 0). Hold **EDIT** and turn **PRESETS** to load INIT at once (display `INIT`).
- After the very first start, the first of the own presets plays, “041 Lead 6 short”. It plays with its arpeggiator on: as long as its note keeps sounding after you let go, there is no pause in playing, and sequences, loops and the last state are not saved automatically (SAVE for sounds works). So before switching off, choose another sound or switch the arpeggiator off.
- 36 places for your own sounds.
- Turn **PRESETS**: right = next sound, left = previous; at the end of a group it moves on to the next group. Order: USER (the own presets), INIT, BANK A, BANK B, MKS, VESSEL, then OWN (all your own). Your own sounds also appear in the group they were saved under.
- **SEL** shows the list of the current group.
- If you leave an edited sound without saving, hold **HOME** for 1 s to bring the edits back.

## Sequencer and live recording (LOOP)

**Arpeggiator** (ARP button): the sound engine's arpeggiator, part of the sound. MODE 0 = off, higher values switch it on; RATE, RANGE, SYNC.

**Step sequencer** (SEQUENCER page, up to 64 steps):

1. Go to the SEQUENCER page with **SEQ** and tap **REC**.
2. Each key is one step. Pressing a key while the previous one is still held = tied. The top key = rest. **GLO** + key = the previous note one step longer. MIDI notes are recorded the same way.
3. **REC** ends the recording; the sequence plays at once.

- Tapping **SEQ** on the SEQUENCER page switches the sequencer on/off (once a sequence exists). The SEQ light shows it is running.
- While it runs, the keys transpose the sequence (C4 = unchanged); SHIFT shows the transposition (−24 to +24).
- RATE = note value of a step, GATE = note length.

**Live recording LOOP** (REC on any page except SEQUENCER):

- Tap **REC** once: recording starts at once and the display jumps to the LOOP page. If the clock was stopped, it starts again.
- Tap **REC** twice quickly (within 0.4 s): one bar count-in (display `COUNT IN`), then recording.
- **REC** while recording: keep it (`LOOP KEPT`).
- Tap **PLAY** while recording: the current pass is dropped (`PASS DROPPED`); during the count-in it cancels.
- The first recording into an empty loop sets its length: rounded to whole bars, at most 16 bars (then it ends by itself). The loop starts when you press REC, or after the count-in.
- If a loop exists, REC adds to it (overdub). Every complete pass stays; PLAY drops only the pass that is running. New notes are heard from the next pass on.
- Quantised to 1/16, each note as long as it was held. Recorded are the keys you play and MIDI notes; while the sequencer runs, the keys only transpose and are not recorded.
- LOOP page: **LOOP** on/off, **BARS** = length (`EMPTY` = 0 = erase the loop, otherwise 1–16), **LONGER** = how lengthening fills (`REPEAT` repeats the content, `EMPTY` leaves it empty), **SHORTER** = what stays when shortening (`START` or `END`).
- Tapping **SEQ** on the LOOP page switches the loop on/off once it has bars.
- The loop follows start/stop (tap **PLAY**); start plays it from the beginning.
- REC blinks while recording.

## Saving

- **Storage per firmware:** this firmware has its own storage area. Switching between firmwares with the web installer keeps everything: coming back, you find your sounds, sequences, loops and last state again. On the first start of this version the data of the previous version is taken over.
- **MEMORY FULL** at power-on: all storage areas are taken. **OCT −/+** picks another firmware whose data may go, **SAVE** twice releases it (it then starts empty). **HOME** starts without saving.
- **SAVE** short: one of your own sounds is overwritten in its place (`SAVED`). For a preset, "save as" opens.
- **SAVE** long (1 s): save as. KNOB 1 = CURSOR, KNOB 2 = LETTER (space, A–Z, 0–9, `-`, `+`, `.`), KNOB 3 = GROUP, KNOB 4 = PLACE (01–36). The display warns when the place is taken. **SAVE** = OK, **HOME** = cancel. Name up to 10 characters, not empty.
- Stored in the sound: all sound values including chorus, EQ, delay, reverb and arpeggiator.
- Saved automatically (no SAVE needed): the state at power-off (sound with edits, page, octave, tempo, clock, MIDI channel), the sequences and the loops. This happens about 1.5 s after a change, but only during a pause in playing. So before switching off, stop (sequencer, loop) and wait a moment.
- After switching on, the sequencer and LOOP are off; switch them on with SEQ or on their page.

## Effects

All effects are part of the sound and come from the sound engine:

- **Chorus**: CHORUS on/off, RATE (page CHORUS + EQ; CHORUS also on PERFORM).
- **EQ** (one bell filter): EQ FREQ, EQ GAIN (−24 to +24), EQ Q (page DELAY 2).
- **Delay**: MIX, TIME, FEEDBK, SYNC (to tempo), SPREAD, TONE.
- **Reverb**: MIX, SIZE, PREDLY, TONE.

## Tips

- To change page when SEQ switches on/off on its page: turn **SELECT**.
- MIDI over USB and TRS: channel under GLO, TEMPO, MIDI CH (`OMNI` = all). Pitch bend and mod wheel (CC 1) go to the sound (BEND, MW VCF, MW PITCH, MW WAH). CLOCK `AUTO` follows an incoming MIDI clock, `INT` never, `MIDI` always; SEND outputs the clock.
- Rescue: hold **OCT −** while switching on to start only the update mode (no sound) and install a firmware again.
- Animation: at power-on the figure appears briefly (any button, note or knob skips it). Small, it sits at the bottom right of HOME, SEQ and ARP in its own space that covers nothing (if the steps or arp bars reach that far, it stays away). It moves in time as soon as a sequence, an arp, a loop or PLAY runs, and also while you play keys. Switch it off or on under GLO, SYSTEM, ANIM (saved).

## New in 0.2.4-alpha

- **Page order**: the important things first, the filter leads its page; each button always opens its first page; switching the part (or the sound engine) stays in the same area.

## New in 0.2.3-alpha

- **LFO S&H** (sample & hold, one random value per cycle): WAVE now shows names instead of numbers (SINE TRI SAW SQR S&H NOISE). With SYNC, S&H steps exactly once per note value (before, it could step twice on the beat). Saved sounds keep their wave.
- **Figure**: only on HOME, SEQ and ARP, at the bottom right in free space; no longer on the other pages. It now also moves when you only play keys (before, only with a sequence, arp, loop or PLAY: that is why it stood still while playing).
- **Less click at power-on** (the amplifier switches on only after about 0.3 s of silence; not yet checked on the device).

## New in 0.2.2-alpha

- Tap **PLAY** to start and stop the clock; if the selected part has a sequence that is off, PLAY switches it on too. The `PLAY` message is green. Hold **PLAY** = arp HOLD (the other way round before). During a live recording PLAY still drops the pass.
- The figure at the top punches in time as soon as a sequence, an arp or a loop plays, even without PLAY; stopped, it stays in guard. The PLAY light then blinks in time.
- **LFO SYNC**: with SYNC on, RATE shows a note value (16 BAR … 1/16T). The LFO runs in tempo and starts its cycle on the beat (counted from the start).
- **Figure**: this firmware has its own figure, the toy robot: large at power-on, small at the top of the settings pages in time.
- **Battery**: a small symbol below the header on the right shows the battery (3 bars like the original firmware). While charging it is green and the bars run, when it is empty it blinks red. GLO, SYSTEM shows the reading (BAT).
