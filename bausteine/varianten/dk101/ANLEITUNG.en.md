# DRUM-808 + MONO-101

On the display the areas are called `BEAT` and `BASS`.

This firmware turns the M-VAVE FM-1 into a small groovebox with two areas at the same tempo, played as in FM1-Electro:

- **BEAT** (button FX): the drum computer of DRUM-808 with **10 instruments**: bass drum, snare, rim shot, hand clap, cowbell, cymbal, open and closed hat, low and high tom.
- **BASS** (button LFO): the mono synth MONO-101 with a step sequencer as on the original, and an arpeggiator.

Plus distortion as a send (TUBE, OD, DIST, RAT), delay and reverb. Core 0 runs the mono synth with bass drum, snare and clap plus the punch-ins, core 1 the other drums and the effects. Version 0.1.7-alpha.

Plus five punch-in effects as in DRUM-808: STUTTER, REPEAT, DELAY, BITCRUSH and PHASER. **Only one punch-in sounds at a time**; REPEAT can run on top.

## Controls at a glance

| Control | BEAT | BASS |
|---|---|---|
| FX / LFO | BEAT / BASS; again: next knob page | |
| PLAY | start / stop (both areas) | |
| KNOB 1–4 | LEVEL and knobs of the instrument; FX steps: SENDS, DIST, DELAY, REVERB | the knobs of the page (LFO steps) |
| PRESETS | kit (TR-808, ELECTRO, MIAMI, KRAFT, INIT KIT) | sound (INIT, then 14 factory sounds) |
| SELECT | pattern slot A–D | the drums' pattern slot A–D |
| ALGORITHM | tempo; GLO + ALGORITHM length; EDIT + ALGORITHM swing | tempo |
| keys | black 1–10 instrument, white 1–16 steps | play the synth |
| REC | live recording into the pattern | step recording |
| SEQ | fill (held: every bar) | sequencer on/off |
| ARP | held: generator | arpeggiator on/off |
| OCT − / OCT + | step page / preview | octave |
| HOME | slots A–D, level and sends of the drums; black keys 5, 8–11: punch-ins | |
| SAVE | save everything | |

Turning left is less, right is more; a knob starts from the current value. What happens is shown briefly at the bottom of the display.

## BEAT

As DRUM-808 (described in full there), with these differences:

- The **black keys 1–10** are the ten instruments: BD, SD, RS, CP, CB, CY, OH, CH, LT, HT. The 11th black key is the accent row.
- No congas, laser gun, claves or maracas, because core 1 would be too full.

In short:
- **White keys 1–16:** set or clear steps of the selected instrument.
- **EDIT + white:** accent. **GLO + white:** 32nd roll.
- **EDIT + black:** clear the instrument. **GLO + black:** mute.
- **Tap GLO:** mute mode.
- **Hold a step:** PRESETS passes (1:1 … 4:4), ALGORITHM probability, KNOB 2 velocity.
- **SELECT:** slot A–D, at the end of the pattern. **HOME:** the slots shown big; hold one and press others: chain.
- **SEQ:** fill in the next bar. GLO + SEQ automatic every 8/16/32 bars, EDIT + SEQ edit the fill.
- **Hold ARP:** generator. KNOB 1 style, KNOB 2 amount, KNOB 3 keep kick. White key 1 twice: variation, 2 twice: new (a long pattern keeps its length, the new bar repeats), 16 twice: empty pattern (in HOME: empty start with INIT KIT).
- **REC:** live recording, played instruments land on the next sixteenth. EDIT + REC: clear the pattern.

## Punch-in effects

As in DRUM-808: in **HOME**, hold the black key. While it is held its effect sounds; letting go ends it. While one is held, **white keys 1–6** set its value.

**One punch-in at a time:** pressing a second one replaces the first (so both processor cores keep some headroom). REPEAT runs in the sequencer and can come on top of another one.

| Key | Effect | white keys |
|---|---|---|
| 5 | STUTTER: the mix chopped in the note value | 1–6: 1/4 1/8 1/8T 1/16 1/16T 1/32 |
| 8 | REPEAT: one step of the bar repeats every sixteenth | 1–16: the step (it starts with that) |
| 9 | DELAY: dub echo, rings out when let go | 1–6: 1/4 1/8 1/8T 1/16 1/16T 1/32 |
| 10 | BITCRUSH: fewer bits and rate | 1–6: 12 10 8 6 5 4 bit |
| 11 | PHASER: one sweep per length | 1–6: 1/4 1/2 1 2 4 8 bars |

Keys 6 and 7 (REVERB THROW, TAPE STOP in DRUM-808) are free here.

## BASS

**LFO** selects BASS; LFO again steps through the pages:

| Page | KNOB 1 | KNOB 2 | KNOB 3 | KNOB 4 |
|---|---|---|---|---|
| FILTER | CUTOFF | RESO | ENV | KYBD |
| ENVELOPE | ATTACK | DECAY | SUSTAIN | RELEASE |
| OSC | PULSE | SAW | SUB | NOISE |
| MOD | RATE | MOD | VCF MOD | WAVE |
| MOD 2 | SYNC | INVERT | KEY TRIG | SNAP |
| PERFORM | DRIVE | GLIDE | VCA (GATE/ENV) | VOLUME |
| FX | DLY SEND | REV SEND | DST SEND | LEVEL |
| ARP | ARP | MODE | RATE | OCT |

**LFO SYNC** (page MOD 2): with SYNC on, RATE shows note values from 1/16T to 16 bars, and the LFO runs at the tempo, in phase with the bar. WAVE: TRI, SQR, S&H (sample & hold), NOISE; with SYNC, S&H steps exactly once per note value.

- **Keys** play the synth (one voice), **OCT − / OCT +** the octave (−3 to +3).
- **PRESETS:** INIT, then the factory sounds SAW BASS, SUB BASS, ACID, PULSE BASS, SQUELCH, LEAD, PWM LEAD, WHISTLE, PLUCK, BLIP, AUTO TRIG, NOISE HAT, SIREN, RANDOM.
- **Step recording as on the original:** REC, then every key is a step. A key pressed while the one before is still held is tied. The last key of the keyboard is a rest. GLO + key makes the note before one step longer. REC ends the recording and the sequence plays. REC and REC again without playing a key keeps the old sequence; **EDIT + REC** clears it.
- **SEQ:** sequencer on/off. While it runs, the keys transpose the sequence.
- **ARP:** arpeggiator on/off; settings on the page ARP.

## Effects

- **Distortion as a send:** DST SEND per area (BEAT: page SENDS, BASS: page FX). MODE, DRIVE, TONE and LEVEL on BEAT's page DIST.
- **Delay and reverb:** the sends per area; TIME, FEEDBACK and so on on BEAT's pages DELAY and REVERB. Both are closed from the factory. Delay at most 0.6 s.

## Saving

- **Storage per firmware:** this firmware has its own storage area. Switching between firmwares with the web installer keeps everything: coming back, you find your sounds, sequences, loops and last state again. On the first start of this version the data of the previous version is taken over.
- **MEMORY FULL** at power-on: all storage areas are taken. **OCT −/+** picks another firmware whose data may go, **SAVE** twice releases it (it then starts empty). **HOME** starts without saving.
- **SAVE:** save everything: the pattern slots with all step values, fills, kit, synth sound, the synth's sequence, tempo and effects.
- It also saves by itself 2 s after a change, while stopped.

## MIDI

Channel 1 plays the drums (notes 36 BD, 37 RS, 38 SD, 39 CP, 41 LT, 42 CH, 43 HT, 46 OH, 49 CY, 56 CB), channel 2 the synth. Incoming MIDI clock sets tempo and start/stop.

## Tips

- **Battery:** the small battery in the top line between the tempo and PLAY shows the charge in 3 bars; while charging it is green and runs, when empty it blinks red. HOME shows the raw value at the bottom right ("BAT …") for setting the limits on the unit.
- **Animation:** at power-on the cyclist rides once in large size (any key skips it); then, small, only below the grid (BEAT), in HOME and on BASS's page ARP, each time in a free spot (he covers nothing). He pedals in time while something plays (transport, arp, sequence or held keys); otherwise he stands still. **EDIT + OCT+** (in BEAT or HOME) turns the animation on/off (saved).
- This firmware shares the identity FM-1_91 with DRUM-808. Each recognises its saved data by its own storage identity.
- Here the synth runs its filter at 2× instead of 4× oversampling, so both areas fit. The sound differs slightly from MONO-101 solo, most with high resonance.
- Rescue: holding **OCT −** at power-on starts only the update mode (no sound), to install a firmware again.
