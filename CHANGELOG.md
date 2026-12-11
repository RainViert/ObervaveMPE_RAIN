# Changelog

OberVave for the M-VAVE FM-1 (and, as a beta, the M-Vave SMK-37). Newest first. Each release is on
[GitHub](https://github.com/zvenson/obervave/releases) and on [the Firmware Hub](https://thefirmwarehub.com/firmware/obervave/).

## 3.5-rain90 – 2026-12-11

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Multitrack recording: RECORD (SELECT held + REC), KNOB 4 TRACKS ONE / ALL. ALL: while REC records, every track
  records from its own MIDI channel at once: track A from the MPE channels, B-D from CH B-D (MPE + CHANNELS). The
  panel's keys and the master channel still record into the track chosen. MIDI IN shows OWN CH then.
  - REPLACE, the expression (bend, pressure, slide) and the knob lanes stay with the track chosen; the other tracks
    are recorded as OVERDUB, notes with their lengths. A track whose sound runs its arp is not recorded from MIDI.

## 3.5-rain89 – 2026-12-10

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SEND ALL: after the 99 sounds the sender waits 3 s, and a restore's first erase writes whatever waits to be saved
  (the sounds just received, the settings) before anything else. ALL stopped at 34 %: the slots' first erase came
  while the other one was about to save the sounds (and a restore saves nothing, so they would have been lost at its
  restart).

## 3.5-rain88 – 2026-12-10

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- RESTORE (from the backup page, or SEND from another FM-1) drops the MIDI that keeps coming in (clock, notes): it
  stayed in the ring, filled it, and the USB stopped taking packets, the restore's own too (SEND stopped part way,
  "NO ANSWER", the other one left on RESTORE).

## 3.5-rain87 – 2026-12-10

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SEND works through: the installer's handshake check dropped every SysEx frame it did not know, and an answer that
  came in between SEND's turn and the installer's was lost ("SEND STOPPED: NO ANSWER", the other one left on
  RESTORE). The installer now leaves the backup protocol's frames alone; the backup page's check drops late answers
  itself. A request with no answer is sent up to five times (was three).

## 3.5-rain86 – 2026-12-10

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SEND: one FM-1 hands its sounds and slots to another over USB-MIDI, through a computer or a USB-MIDI host box (two
  FM-1s are both USB devices; a cable between them alone does nothing). MEMORY, action SEND (after SOUND), KNOB 1:
  SLOT 1-8 (that slot as saved, into the other's same slot), SOUNDS (the 99 programs with their matrices), ALL (the
  programs and all eight slots). SAVE asks once, SAVE again sends; the screen counts the percent.
  - The other one needs nothing set: sounds land at once (tracks on that program, unedited, hear them); slots are
    written like a restore from the backup page and the other one starts again. Its own settings (MPE channels, sync,
    ENGINE) stay.
  - It asks first whether the other one is an OberVave with the same storage, and every request waits for its answer:
    MIDI must be routed both ways. No answer: the send stops and says so.
- The backup page's requests are checked for their exact length, so another FM-1's answers are never taken for
  requests.

## 3.5-rain85 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The load guard measures instead of guessing: core 0 times its voices (a voice's cost), its wait for core 1 (the
  effects' share) and the rest, and works out how many voices fit into 85 % of the block with the voices shared by
  the two cores. rain81-84 took a voice's cost from the whole block's time: with core 1's effects (~2100 us) running
  beside core 0's voices the first voices looked nearly free, so a second chord on top of a held one went to 8
  voices and distorted. At least 3 voices now (was 6, 4 with HQ: heavy sounds could not be held below the limit).

## 3.5-rain84 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The two cores share the voices by measure: core 0 notes how long it waits for core 1 each step and hands core 1
  fewer voices while it waits, more while it does not (was a third, fixed). The effects at the full rate (~2100 us
  a half with nothing playing) made core 1 the slow one; now core 0 takes more of the voices: room for about one
  more voice.
- GLO remembers its page: from another page, GLO opens the page of its round it was left on (GLOBAL, OUTPUT, MPE,
  MPE + CHANNELS, ENGINE); tapped there, it goes on as before.

## 3.5-rain83 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The glowing keys a little softer again: lit 3 scans in 7 (~0.45 of a lit LED), between rain80's ~0.39 and
  rain82's ~0.5.

## 3.5-rain82 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The load guard (rain81) fills 85 % of the block now (was 75 %): NORMAL had room for more than 6 voices. Over 92 %
  anyway: one voice fewer at once. Voices come back faster (two each ~0.1 s), and switching HQ guesses a voice's
  cost anew at once: HQ off, the voices come back right away; HQ on, they go down before it can distort.
- The glowing keys brighter again (lit every second scan: ~0.5 of a lit LED, was ~0.39).

## 3.5-rain81 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The load guard plans ahead: it learns what a block costs without a voice (the effects) and what each voice adds
  (the heaviest sound lately), and lets only as many sound as fit into 75 % of the block. Chords struck quickly one
  after the other take the voices still ringing out instead of piling up (rain75-80 waited until 80 % was passed:
  peaks over 5500 us with HQ). Over 85 % anyway: one voice fewer at once, as before. ENGINE's title shows the voices
  it allows.

## 3.5-rain80 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- ENGINE ANALOG (knob 2, OFF .. 100 %): each voice rounds off after its filter as an analog VCA and summing amp do:
  a tanh driven up to ~5x, a little off centre (even harmonics), made up again so a loud chord keeps its level
  (within ~1 dB) and quiet notes come up a little. Chords get denser and brighter. With HQ it runs at twice the
  rate too. OFF at first: the sounds as they were.
- ENGINE's LOAD (knob 4): the render time in us, the arc its share of the 5.8 ms an audio half has; the title line
  shows the voices the load guard allows now. GLOBAL's title only says SYNC and the cores now (the us ran into the
  page's name).

## 3.5-rain79 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Two more waves for OSC 1 and OSC 2: TRI, and MORPH as on the Neutron: the PW knob becomes SHAPE and sweeps
  SINE > TRI > SAW > SQUARE in one go (each step a crossfade of two neighbours, the saw's and the square's edges
  anti-aliased by their share). LFO > PW, the matrix's O1 PW / O2 PW and MPE then move the shape: a wave that
  breathes. Hard sync, X-MOD and the sub work with them as with the others.

## 3.5-rain78 – 2026-12-08

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- HQ: drive and filter at twice the rate (88.2 kHz) for the low-passes and the SEM (19-tap half-bands up and down,
  flat to 15 kHz): high resonance, self-oscillation, high notes and heavy drive ring less metallic (on a driven saw
  at C7 ~7 dB less between the harmonics). High-pass, band-pass and notch stay at the rate (a kit's hats keep their
  hiss). Costs voices: the load guard goes down to 4 with HQ.
- A new page ENGINE in GLO's round (after MPE + CHANNELS): QUALITY NORMAL / HQ (at once), CORES 1 / 2 (from the
  next power-on), the VOICES the load guard allows now. SELECT goes back to CHANNELS.
- Two cores and HQ from the start: on the first boot of rain78, and whenever no store or an older one is found
  (rain71-77 started on one core after an update until the settings were saved again). A failed start of the second
  core still switches it off, OCT+ held at power-on still starts on one.
- Delays and the plate: the feedback keeps 8 bits below the sample (the tone's one-pole, the tank's damping, the
  allpasses), the lines are written with error feedback: long dark repeats and tails fade smoothly instead of
  graining and ending in a hanging hum. No more memory.
- The output: MASTER's gain keeps the DAC's 7 extra bits (a quiet MASTER no longer costs resolution), a DC blocker
  (~1 Hz), USB audio dithered (triangular, one step).
- MPE on a part of the channels (MPE page, SELECT + two white keys): notes on the other channels are ignored (the
  master channel 1 and the tracks' own channels still play). Two FM-1s as one with twice the voices: A 2-9, B 10-16,
  the same MIDI to both.

## 3.5-rain77 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- rain76 again (drum note repeat while recording), now with packages: rain76's release build stopped because the
  SMK-37's RAM was 100 bytes too full; three buffers moved into the pool.

## 3.5-rain76 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Drum tracks (DRUM KIT, SOUND KIT) recording: a key held repeats on REC's quantise grid (QUANT on the TRACKS view;
  OFF: every step) and every hit is written, like a drum machine's note repeat; let go, it stops. A drum's note is
  never tied over steps any more, however long it is held.
- (The SMK-37 build's RAM was 100 bytes too full: the roll's notes, the spring's allpasses and the second core's bus
  are in the pool now.)

## 3.5-rain75 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- A load guard against the distortion from the 11th voice on (heavy patches with the full-rate reverb ran out of
  time): the render time is measured every block; over 80 % of it, one voice fewer may sound at once and the oldest
  (a released one first) fades out in a few ms; under 60 % for a while, one more again (up to 12, at least 6).

## 3.5-rain74 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Each oscillator tuned on its own page: OSC 1 = WAVE, PW, SEMI (-24..+24), FINE (-100..+100 cents, new); OSC 2 =
  WAVE, PW, SEMI, FINE (from OSC MOD). The levels on a new page OSC MIX after SUB OSC: OSC 1, OSC 2, NOISE. OSC MOD
  keeps SYNC, X-MOD, ENV>O2.

## 3.5-rain73 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SOUND KIT (76): the sound pages (EDIT, ENV, LFO) follow the key struck: strike D and they show and edit the snare's
  program, strike C the kick's; the header shows its name. The edits go into that program (kept like any program),
  so keys that share a program change together (each key's tuning and level stay its own). On PERFORM the knobs
  still move the whole kit.
- The buttons' labels lit a little when nothing lights them (a backlight, one scan in five, ~1/5 of a lit LED); a
  glowing button stays brighter, a lit one full.

## 3.5-rain72 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SELECT pressed goes back in HOME's round too: in the MIXER the row before (from LEVEL to PERFORM), from PERFORM to
  the MIXER's MASTER.

## 3.5-rain71 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- PERFORM: CUT +- and RES +-, the track's offsets on top of the sound's cutoff and resonance (-64 .. +64), then ENV
  AMT and RELEASE as before. The cutoff and resonance themselves are on EDIT, FILTER.
- EDIT pages: FILTER = CUTOFF, RESO, ENV AMT, KEY TRK; FILTER + = TYPE, MORPH, DRIVE, VEL>FLT; VOICE = MODE, VOICES,
  DETUNE, VEL>AMP; SUB OSC = WAVE, OCTAVE, LEVEL, GLIDE.
- LFO DELAY shown in ms (and s).

## 3.5-rain70 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Finer envelope times: AMP ENV and FILTER ENV attack, decay and release now move a half step a click, about 4 %
  (was two whole steps, about 16 %); the half steps live in the sound's last spare byte. AUX ENV the same.
- KEY TRK (FILTER) is bipolar: -100 .. +100 %. Saved sounds keep their positive amount until it is turned.
- SELECT pressed goes one page back in the round of EDIT, ENV, LFO and FX (on GLOBAL, OUTPUT and CHANNELS it keeps its
  own job).
- The buttons' dim glow brighter again, about twice rain63's, now without the processor waiting for it: every third
  scan a glowing LED is lit for the whole scan (~300 Hz) plus the short pulse.

## 3.5-rain69 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- MATRIX SOURCE order: OFF, VELO, KEY, PRESS, A-ENV, F-ENV, AUX ENV, LFO 1, LFO 2, SLIDE, WHEEL, CC 74 (new: the last
  CC 74 that came in, not an MPE member's), RAND.
- MATRIX DEST order: OFF, PITCH, O1 PITCH, O1 PW (new), O2 PITCH, O2 PW (new), CUTOFF, RESO, LEVEL, PAN, NOISE, REV
  SND, DLY1 SND, DLY TIME (new: DELAY 1's time, +-100 % = x0 .. x2), DLY2 SND, O1 LVL, O2 LVL, X-MOD, PW 1+2 (the old
  PW, both). Saved matrices keep their sources and destinations.
- The delays' time changes like a band echo: the head glides to the new time (~0.2 s), as fast as it has to, so the
  repeats already in the delay sing down when the time grows and up when it shrinks (was a small fixed bend). With
  LFO > DLY TIME in the matrix: tape warble.

## 3.5-rain68 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- MATRIX SOURCE in a new order: OFF, A-ENV, F-ENV, AUX ENV, LFO, LFO 2, VELO, KEY, PRESS, SLIDE, WHEEL, RAND. Saved
  matrices keep their sources.

## 3.5-rain67 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The MIXER's rows (HOME again) in the FX pages' order: LEVEL, PAN, SEND REVERB, SEND DELAY 1, SEND DELAY 2, SEND
  PHASER, SEND DRIVE, MASTER (was PHASER, DELAY, DELAY 2, REVERB, DRIVE).

## 3.5-rain66 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The delays' pages, the same for both (DELAY 1, DELAY 2):
  - DELAY 1 / DELAY 2: TIME in seconds (turned, it is free time; from SYNC it starts where SYNC was), FEEDBACK, TONE, MIX.
  - DELAY 1 + / DELAY 2 +: TIMING (TIME / SYNC), SYNC (1/32, 1/16T, 1/16, 1/8T, 1/8, 1/4T, 1/4, 1/2T, 1/2, 3/4, 1/1;
    turned, SYNC is on), MODE (MONO, PINGPONG, TAPE, REVERSE), RATE. Saved sounds with 1/8. or 1/4. keep them.
- Every MODE on both delays (was: ping-pong only on DELAY 1, reverse only on DELAY 2). TAPE: the read head wanders
  (wow ~0.6 Hz, flutter ~6 Hz) and the repeats saturate sooner.
- Fixed: a delay time turned across 0.74 s (DELAY 1's line is longer since rain56) could slew the long way round.

## 3.5-rain65 – 2026-12-07

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- A PHASER in place of the chorus (its send in the mixer, its RATE DEPTH MIX, CC 67-69; FX held + knob 4). PHASER +:
  TYPE 90 (four stages, two notches: the small orange pedal of the 70s, the "Stranglehold" bass) or MOOG 12 (twelve
  stages, six notches, lower and wider, FEEDBACK up to its resonance), FEEDBACK. Right sweeps a quarter turn behind
  left. It runs on the first core in its own block (no lag, or the notches would turn into a comb). Sounds that had
  chorus now phase: MIX to 0 if not wanted.
- FX pages in a new order: REVERB, REVERB +, DELAY, DELAY +, DELAY 2, DELAY 2 +, PHASER, PHASER +, DRIVE. FX held:
  knobs REVERB, DELAY 1, DELAY 2, PHASER (their mixes).
- ENV pages: AMP ENV first, then FILTER ENV, then the new AUX ENV: a third envelope per track (ATTACK DECAY SUSTAIN
  RELEASE, times as the others), a MATRIX source ("AUX"). Kept with the MEMORY slot like the matrix.

## 3.5-rain64 – 2026-12-06

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- An external MIDI clock is followed down to 1 BPM (the LinnStrument's lowest; was: below ~37 BPM the measurement
  was thrown away and the tempo stayed faster). Below ~37 BPM the tempo is taken from at least 3 clocks and half a
  second (4 quarters would take minutes), long clock gaps no longer count as a new start, and a clock counts as
  stopped only after three of its own gaps (at 1 BPM: 7.5 s). Above ~37 BPM nothing changes.
  At very slow tempos the first steps after a start still run at the old tempo until 3 clocks have come (2 BPM:
  3.75 s); if the clock runs before you press start, the tempo is right from the first step.

## 3.5-rain63 – 2026-12-06

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Reverse reverb, the third reverb type (FX, REVERB +, TYPE PLATE / SPRING / REVERSE): as hardware reverbs do it
  live, the hall swells up after the note and stops dead (the future cannot be had live). SIZE is the swell's length,
  0.1 .. 0.72 s; DAMP the tone, PRE-DLY and MIX as for the others. Four allpasses smear the send, 32 taps across the
  window rise in level, left and right apart. In the plate's memory, at the full rate, little time.
- The buttons' dim glow twice as bright (rain49: 8 us a frame, now 16 us), to read the labels better. It costs core 0
  a few percent.

## 3.5-rain62 – 2026-12-06

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SYNC MASTER: MIDI clock out on USB. GLOBAL, SELECT pressed now steps AUTO > INTERNAL > MASTER (the title shows MST).
  MASTER sends 24 clocks a quarter of the own tempo all the time, START with PLAY and STOP with the stop; an incoming
  clock is ignored as with INTERNAL. A second FM-1 (through a computer or a USB-MIDI host box) on SYNC AUTO follows
  the tempo and starts and stops with it. Only one of the two on MASTER.

## 3.5-rain61 – 2026-12-05

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Each kit key its own level: a kit key held + SELECT, -24 .. +6 dB in 1 dB steps (the screen says e.g. "D LEVEL -12
  dB"), kept with the MEMORY slot like the key's sound (+ PRESETS) and tuning (+ ALGORITHM). Older slots load with
  every key as it was.
- Fixed: the settings of some older stores did not convert (only the first nine sizes were tried).

## 3.5-rain60 – 2026-12-05

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The SOUND KIT (program 76) has a new key layout, in every octave: C and C# kick, D and E snare, D# rim, F F# G toms
  (rising with the key), G# and A closed hi-hat, A# open hi-hat, B cymbal. G# and A cut the open hat. Keys you set
  yourself (key held + PRESETS) keep your choice.

## 3.5-rain59 – 2026-12-05

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- 12 voices with two cores (2C on GLOBAL; 8 with one, as before). The second core now works every 16-sample step
  beside the first: its share of the effects and a third of the sounding voices; the first core prepares every voice
  first, renders the rest and adds the second's. With up to 8 voices the sound is bit for bit as with rain58 (the
  same sums, only shared out); the voice LEDs show the 12 on their 8. If the second core fails, the first takes its
  work over (and hands out 8 voices again).

## 3.5-rain58 – 2026-12-05

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- A spring reverb, the second reverb type: FX, the new page REVERB + after REVERB, knob 1 TYPE PLATE / SPRING (a
  setting, kept with each MEMORY slot like the delays' modes). Two springs (left, right) with the chirp of a real
  tank: each round trip through a cascade of 24 stretched allpasses, so the highs below 4.4 kHz come back later each
  time ("boing" on snares and plucks); a spring passes no bass and nothing above ~4.4 kHz. On the REVERB page SIZE is
  the decay (about 0.3 .. 3 s), DAMP the tone, PRE-DLY and MIX as for the plate. It runs at the full rate always, in
  the plate's memory (none extra), and costs less time than the plate. Knob 2 RATE shows the plate's rate (FULL with
  two cores, HALF with one).

## 3.5-rain57 – 2026-12-05

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The reverb at the full rate when the second core runs (2C on GLOBAL): a brighter, cleaner tail, no more 22 kHz
  half-rate images on bright pads (about +4 dB between 5 and 11 kHz, the decay as before). On one core it stays at the
  half rate (rain7's saving), bit for bit as before; if the cores change, it switches by itself.
- For its memory: DELAY 1 up to 1.05 s (rain56: 1.2; 1/2 .. 1/16: 2.1 .. 16.6 s, ping-pong 0.52 s a side), DELAY 2
  back to 0.74 s. Room is left for the spring reverb and the second core's voices.

## 3.5-rain56 – 2026-12-05

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Longer delays, from the memory rain54 freed: DELAY 1 up to 1.2 s at RATE FULL (was 0.74 s; 1/2 .. 1/16: 2.4 .. 19.2 s),
  its ping-pong 0.6 s a side (was 0.37), DELAY 2 up to 0.91 s (reverse 0.45 s). A time set shorter sounds as before.
  The RAM is 64 KB now (58 KB used), 32 KB went to the pool; the mirror's queue, the flash sector buffer and the
  programs moved into the unused low RAM (zeroed at boot like the pool).

## 3.5-rain55 – 2026-12-05

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The second core, found at last: the build left the second core's code (.c1_text: its entry and its waiting loop,
  224 bytes) out of the firmware image (tools/build.py copied .ram_text and .data, not .c1_text, as Clipper's does).
  At boot 224 bytes of 0xFF were copied to RAM for core 1 to run: rain17 crashed in that loop, rain22-54 never reached
  the entry (1C-2.0). The code and the start were right all along. 2 CORES is still switched on with SELECT on
  MPE + CHANNELS, from the next power-on; the safeguards stay (a failed start: one core, OCT+ at power-on: one core).

## 3.5-rain54 – 2026-11-30

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Room for what comes, nothing heard changed:
  - Out of the 96 KB of RAM into the (zeroed) pool: the screen mirror's queue (16 KB, now 8 KB), the flash sector buffer (4 KB),
    the programs (8 KB) and the slots' sounds (4.7 KB).
  - A sound's sub oscillator and LFO 2 packed: level, LFO 2's rate and one byte for the small values; three spare
    bytes left free. Sounds saved with rain51-53 still read as they were (written anew when edited).

## 3.5-rain53 – 2026-11-30

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- MPE's member channels can be set (2-16 at first): on the MPE or MPE + CHANNELS page, SELECT held and two white keys
  one after the other (the white keys are channels 1-16): the first is the lowest channel, the second the highest
  (9 then 16: channels 9-16, the same key twice: one channel). Kept with the settings; the MPE page's header shows it
  ("CH 9-16"). Channels outside the range are ordinary channels again (the main channel, a track's own).

## 3.5-rain52 – 2026-11-25

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- A second LFO per sound: the page LFO 2 in LFO's round (after LFO +): SHAPE (as LFO's), RATE, SYNC (FREE, or KEY:
  restarted by the first key of a chord). It is a source of the MATRIX ("LFO 2"), aimed and dosed there. Kept in the
  sound's spare bytes like the sub oscillator: every sound saved before loads as it was.

## 3.5-rain51 – 2026-11-25

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- OSC 1 and OSC 2: a fifth wave, SINE (no jump: no aliasing; a refined parabola, no table).
- A sub oscillator: the page SUB OSC in EDIT's round after OSC 2: WAVE (SQUARE, SAW, SINE), OCTAVE (-1, -2 below
  OSC 1, its pitch and glide, not its X-MOD or sync), LEVEL (OFF .. 127). It is kept in the sound's spare bytes after
  the name, so every sound and slot saved before loads as it was (sub off); SOUND and MEMORY keep it.

## 3.5-rain50 – 2026-11-25

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Recording, a tap on REC switches recording off again (the sequencer plays on), as before rain47. In OVERDUB, REC
  held over 1/4 s punches in REPLACE while it is held (from then on: a tap erases nothing).

## 3.5-rain49 – 2026-11-25

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The keys' and buttons' dim light (the glow) twice as bright: its pulse 8 µs a frame instead of 4 (~1/12 of a lit LED
  instead of ~1/24).

## 3.5-rain48 – 2026-11-25

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Undo per pass: recording, the pattern is kept before the first change of each pass of the track over its steps
  (notes, expression, knobs, REPLACE). EDIT + OCT- takes back the last pass that changed something, the take going on;
  EDIT + OCT+ brings it back.

## 3.5-rain47 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- OVERDUB, recording: REC held punches in REPLACE as long as it is held (the steps the playhead passes lose their notes
  and expression, what this take had played there too); let go: OVERDUB again.
- Recording, a tap on REC no longer ends the take: PLAY does. (Armed, not yet recording: a tap disarms as before.)
  REC held 1.2 s still clears the track in REPLACE and when stopped.

## 3.5-rain46 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The RECORD page opens with SELECT + REC (REC does nothing else then); it is no longer in GLO's round. Its knobs:
  REC, MPE, MIDI IN.

## 3.5-rain45 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The bars with SELECT held, one key after the other: the first white key is the first bar ("FROM BAR 6 TO ?"), the
  next one the last. The same key twice: that bar alone. A last bar before the first: the track plays its window
  backwards (6 then 3: bars 6, 5, 4, 3, each from its last step). One key and SELECT let go: bars 1 to it.
- The bars shown: the tracks' rows say where a track is in its real bars ("7/3-11"; backwards "<7/11-3"; bars 1-n as
  before "2/4"), not playing their window ("PLAY 3-11"); recording the same.

## 3.5-rain44 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SELECT held + two white keys held together: the chosen track plays from the one bar to the other (keys 3 and 11:
  bars 3-11). The steps outside the window stay as they are; one key alone: bars 1 to it, as rain43. The window is
  kept with the pattern (each track's start bar, in a byte that was unused), recording, lanes and an MPE pattern's
  expression follow it.

## 3.5-rain43 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- SELECT held + a white key: the chosen track's length in bars, the 16 white keys 1-16 bars (16 steps each), on any
  page (in the SEQ, EDIT, GLO layers the keys keep their own work). SELECT's own work on OUTPUT, MPE + CHANNELS and
  GLOBAL is done when it is let go, unless a key set a length with it.

## 3.5-rain42 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- A fifth note onto a step (four at most): the first one goes and the new one is kept (it was left out). The same for
  an MPE pattern's expression per note.

## 3.5-rain41 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- An MPE pattern shows no tracks C and D: the letters at the top go, their rows say MPE PATTERN, and ALGORITHM stops at
  B. Track A cleared (REC held 1.2 s) frees them again.

## 3.5-rain40 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- RECORD page, knob 3 MIDI IN: ALL CH (new, the default): while REC is armed or recording, a note on any MIDI channel
  plays and records on the track recording (track A with MPE: its member channels as before, with their expression).
  OWN CH: as before, each track its own channel.

## 3.5-rain39 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- REC held 1.2 s while recording empties the track (steps, lanes, an MPE pattern's expression) and goes on recording.
- Recording, the screens show the bar the track is in ("2/4") as PLAY does, in red, instead of REC.

## 3.5-rain38 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- A page RECORD under GLO (after MPE + CHANNELS), kept with the settings:
  - REC (knob 1): OVERDUB (as ever) or REPLACE: each step of the recording track the playhead comes to loses its
    notes and recorded expression; what this take plays in stays (the knobs' lanes stay).
  - MPE REC (knob 2): NOTES (rain37: an MPE pattern, each note its own expression) or TRACK (rain36: the expression
    in lanes for the whole track, C and D stay free). A pattern that is an MPE pattern already stays one.

## 3.5-rain37 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- MPE patterns: recording MPE on track A while tracks C and D are empty makes the pattern one ("MPE PATTERN"). Tracks
  C and D's steps then hold A's notes' own expression: bend, pressure and slide per note (up to four on a step), one
  value per step, held until the next. Playing back, each note bends and breathes on its own, as played. Track B stays
  a normal track (drums); the four sounds stay as they are, live and over MIDI.
- In an MPE pattern C and D play nothing and take no steps; choosing them says so. REC held 1.2 s on A, C or D ends
  the MPE pattern (C and D empty tracks again). With C or D in use, the expression goes into A's lanes for the whole
  track (rain36).
- A pattern stays the same size: slots keep their format.

## 3.5-rain36 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- REC records the expression too, into the track's lanes, one value per step (the track's step raster): pitch bend,
  pressure and slide (CC 74) of the MPE note played last (member channels, track A), and pitch bend and channel
  pressure of the main channel. Playing back, the track's notes take them as an MPE note would: the bend over the
  MPE range (MPE off: the sound's BEND range), PRESS > and SLIDE > to their destinations, the matrix's PRESS and SLIDE.
  A lane holds its value until the next one. The four lanes per track are shared with the recorded knobs.
- CC 1 and CC 74 on the main channel were recorded already (as the knobs they move).
- Without such lanes the sound is bit for bit as before.

## 3.5-rain35 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- REC keeps the velocity of a long note: a note held over more than a step and a half was written with velocity 100
  in all its steps, the first one too (the FM-1's keys have none; MIDI and MPE do). Now its ties keep the played one,
  as on the SMK.

## 3.5-rain34 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- REC records MIDI from MPE's member channels (2-16, track A) and from a track's own channel (B-D) too, when that
  track is the one recording: an LinnStrument in MPE mode records like the keys (pitch, velocity, length; the per-note
  slide and pressure are not stored in the steps).
- Includes rain32 (output leveller) and rain33 (kit tuning).

## 3.5-rain33 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- Kits (DRUM KIT 71, SOUND KIT 76): each key can be tuned. Hold the key and turn ALGORITHM: -24..+24 semitones
  ("C TUNE +5"). Per track, kept with the settings and the MEMORY slot (slots from rain31-32 load untuned).
- Includes rain32's output leveller.

## 3.5-rain32 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- A leveller in front of the output stage's tanh: a big chord held at full sustain drove it far into saturation (the
  sum of six voices at their peak, for seconds). Above 0.75 of full scale its gain comes down softly (attack ~0.2 ms,
  release ~190 ms); below, the sound is bit for bit as before.

## 3.5-rain31 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- **Every key of a kit can be set**, in the DRUM KIT (71) and the SOUND KIT (76): hold the key and turn PRESETS: one
  of the ten synthesized drums (KICK ... CYMBAL), any program 1-99 (not a kit), or OFF ("C: 01 DARK ARP", "F: OFF").
  The DRUM KIT starts from its ten synthesized drums, the SOUND KIT from its five programs.
- The kits' keys are the track's and are **kept with the MEMORY slot** (and with the settings), as the matrix; slots
  saved before load with the kits' defaults. (rain30 kept the SOUND KIT's five places in the program: gone, they were
  only five.)
- A program on a key plays at the key's note, a synthesized drum at its own pitch; F# and G# cut A# (the hats).

## 3.5-rain30 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- **SOUND KIT** (program 76, MODE SNDKIT): five places, each any program of 1-99, edited and saved like every sound:
  C (and B) kick, D (and E) snare, D# (and C#) clap, F# (and G#) closed hat, A# open hat, in every octave (General
  MIDI's keys). A drum plays at the key's note (tune it by the octave), as a one-shot; the closed hat cuts the open
  one. **Hold a drum's key and turn PRESETS** to put another program on that place ("SNARE: 74 RIM"); SAVE keeps the
  kit with its places. A program saved meanwhile is heard in the kit at once. The track's PERFORM knobs move all five,
  as on the DRUM KIT. Defaults: 65 KICK, 66 SNARE, 68 CLAP, 67 HIHAT, 72 OPEN HAT.
- New drum programs to build kits from: 72 OPEN HAT, 73 TOM, 74 RIM, 75 CYMBAL (77-99 stay INIT).
- The DRUM KIT (71) stays as it was: ten synthesized drums over the octave.
- Messages ("SNARE: 74 RIM", "2 CORES FROM THE NEXT POWER-ON" ...) show on every page, over the voice LEDs.

## 3.5-rain29 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- The DRUM KIT follows its track's knobs: CUTOFF, RESO, ENV AMT, RELEASE (the decay too: the drums are one-shots) and
  DRIVE move every drum by how far they are from their defaults, so each keeps its own character (CUTOFF up: a
  brighter kick, thinner hats; RELEASE down: a tighter kit). The PERFORM page and the FILTER / AMP ENV pages, the MIDI
  CCs (74, 71, 72) and the matrix's knob lanes work on it.

## 3.5-rain28 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release.

- **DRUM KIT** (program 71, a new MODE: KIT): every key plays its own drum, in every octave, in General MIDI's order
  where it fits: C kick, C# rim, D snare, D# clap, E snare, F low tom, F# closed hat, G mid tom, G# closed hat,
  A high tom, A# open hat, B cymbal. One-shots (a drum sounds out however short the key or the step), the velocity
  sets the level, a closed hat cuts the open one. All made by OberVave's own oscillators, noise and filters; a drum
  costs what a voice costs, and only the drums that sound are worked out. Plays from the keys, the sequencer and MIDI
  (a track's channel: a drum machine on one track).

## 3.5-rain27 – 2026-11-24

A personal variant (RainViert/ObervaveMPE_RAIN), not an official OberVave release. A diagnosis build.

- rain26: S15 (the start hung waiting for the second core's answer), then 1C-2.0 (no answer, it never ran): not
  the screen or the inputs. rain27 waits 3 s before the start (as Clipper, whose second core runs on that unit,
  after its splash) and shows the two supplies' codes on the CHANNELS page (U7F = VDC14 1.60 V, SYSVDD 1.38 V).

## 3.5-rain26 – 2026-11-24

A personal variant (RainViert/Obervave-MPE_RAIN), not an official OberVave release. A diagnosis build.

- rain25 on the unit in question: S1, R04 (the watchdog): the FM-1 froze as soon as the second core was started.
  rain26 starts it earlier (before the screen, the inputs and the ADC) and marks every step of the start (S11 entry
  word, S12 clock, S13 run bit, S14 release, S15 waiting, S16 answered or not, S17 done), so the page shows where it froze.

## 3.5-rain25 – 2026-11-24

A personal variant (RainViert/obervave), not an official OberVave release. A diagnosis build for the second core.

- The second core's start goes in steps, each kept through a reset: it answered, a job in RAM, the self-test in
  flash, the effects running (and how many blocks it did). The CHANNELS page shows the step it got to (S) and the
  blocks (J) after a failure.
- A reset while the second core runs (not a power-on) starts the next boot on one core and switches it off: no
  second crash in a row, so no rescue mode (rain24 crashed twice). A real power-on clears every old mark.
- 1C-5: a reset while it ran; 1C-6: a job in RAM came back wrong.

## 3.5-rain24 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- The CHANNELS page's diagnosis gets a second line: the last crash record (PC, vector, C1 when core 1 faulted), the
  chip's reset reason and the tries. rain23 reset silently (no crash screen) while starting the second core.

## 3.5-rain23 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- The mark "the second core's start went wrong" is read once and cleared, and a start that only got no answer
  leaves none: the RAM kept rain21's through the update and a short power-off, so rain22 said 1C-1 (crashed
  before) without trying.

## 3.5-rain22 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- The second core's first instructions run from RAM, not the flash (on the unit where it never answered, 1C-2.0,
  it did not even reach them; Clipper's second core runs on that unit).
- When the second core failed, the CHANNELS page shows why in its lower half: the reason, the bus guard's flags
  during the start and how far the core got, for the diagnosis.

## 3.5-rain21 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **The second core's start as Clipper's.** On the FM-1 where rain19 said 1C-2 (core 1 never answered), Clipper
  RAIN starts its second core fine: Clipper starts it seconds after the supplies are raised, OberVave did a few
  milliseconds after. Now the supplies get 300 ms to settle first, and the start is tried up to three times.
- 1C-2.N on the CHANNELS page: how far core 1 got (0 it never ran, 1 its entry, 2 its loop).

## 3.5-rain20 – 2026-11-23

The same as rain19 (released before rain21's change was in).

## 3.5-rain19 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- After the second core failed, SELECT on the CHANNELS page can switch it on again at once (rain18 turned it off
  again until the next power-on). The page says why it failed: 1C-1 its start crashed before, 1C-2 it never
  answered, 1C-3 its self-test came back wrong, 1C-4 it was late; the message at the start says it in words.

## 3.5-rain18 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

rain17 crashed while starting the second core on the FM-1 it was made for, and the crash screen then stayed for half
an hour instead of restarting. rain18 makes that impossible to get stuck in:

- **One core by default.** Everything plays as in rain16, bit for bit. The second core is a choice: on the MPE +
  CHANNELS page, SELECT switches 1C / 2C, from the next power-on (the page's title shows it).
- **A failed second core switches itself off for good.** If its start crashes, or it answers wrong or late, the next
  start is on one core and the setting is saved as off ("2 CORES OFF: CORE 2 FAILED").
- **OCT+ held at power-on**: one core this time, whatever the setting.
- **The crash screen always ends in a restart**, within seconds: its wait no longer trusts a timer the second core's
  start can stop, the second core is held first, and the reset has the watchdog behind it.
- The bus traps paused around the second core's start (17.1), built without the constant the build check refused.

## 3.5-rain17 – 2026-11-23 (withdrawn: crashed at power-on on two cores)

A personal variant (RainViert/obervave), not an official OberVave release.

- **The effects on the FM-1's second core.** Chorus, both delays and the reverb run on core 1, one block (5.8 ms)
  behind the voices on core 0, beside them instead of after them: core 0 keeps only the voices, the mixer, DRIVE
  and MASTER. The delays' times and the chorus' base are shortened by that block, so they sound as before; the
  reverb's pre-delay is 5.8 ms longer. GLOBAL's title says 2C (two cores) or 1C.
- The second core is the one Melodee (Kerem Kilic) found, through X0X (Charles Vestal), SLOOP (Andre Rezemini's
  dualcore branch, 2.8.3) and Clipper: hal/fm1_cpu1.h / .S, the supplies raised to M-VAVE's own levels at power-on,
  core 1 held around resets and faults. Started before the audio and proved with a self-test job; a unit whose
  core 1 does not answer, answers wrong or once runs late plays on one core until power-off, the effects back on
  core 0 exactly as in rain16 (bit for bit).

## 3.5-rain16 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- The mixer: a track's level and pan as one gain in 32 bits (two 64-bit products a sample and channel before, slow on
  the FM-1's 32-bit core); a track that sends into no effect skips the five send sums. The sound differs by 3 LSB at
  most.

## 3.5-rain15 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **RATE 1/16** for both delays (DELAY +, DELAY 2 +): the line at 2.76 kHz, up to 11.9 s (ping-pong and reverse:
  5.9 s), very dark, the bandwidth about 1.4 kHz, as a worn tape.

## 3.5-rain14 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **DELAY 2 reverse** (DELAY 2 +, knob 4 DIR: FWD / REVERSE): two heads read the last stretch of the delay time
  backwards, crossfaded as triangles (no clicks where a head jumps back); the feedback, tone and RATE work as before,
  the longest time is half (370 ms at FULL up to 2.97 s at 1/8). Kept with the slots (with DELAY 1's STEREO).
- **Less CPU time** (an overload with MPE chords, both delays and the reverb): every delay line's buffer is a power
  of two now, a read is a mask instead of a wrap test (the sound bit-exact as before); the saturation of a line
  written is one test; the chorus reads its two taps linearly (was 4-point Hermite). About 11 % less in all in a
  heavy scene (6 voices, both delays, chorus, reverb), ~17 % of the effects'.

## 3.5-rain12 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **Louder echoes and reverb**: the MIX of DELAY, DELAY 2 and REVERB goes up to twice the old top (1.4 of the dry
  sound at 127, was 0.7). Up to 64 nothing changes; above it the return rises faster (96: x 1.34, 112: x 1.66). The
  soft knee after the effects keeps a hot return from scratching.
- **The matrix on the sends**: three more destinations, DLY SND, DLY2 SND and REV SND, per voice: +100 % adds the whole
  send on top of the track's own (from the mixer), -100 % takes it away. VELO > DLY SND: loud notes echo, soft ones
  stay dry; PRESS > REV SND: pressing a note further sends it into the hall. A delay a slot sends into does not rest.

## 3.5-rain10 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **The matrix belongs to the sound**: MEMORY's SOUND keeps the track's matrix with the program, and a program loaded
  (PRESETS, MIDI program change) brings its matrix (the factory programs and those saved before: none). Changing the
  matrix marks the sound changed (`*`). The 99 matrices live in the settings sector (2376 B), the programs' own
  sectors are full.

## 3.5-rain9 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **The modulation matrix**, as on the Oberheim Matrix-6 / -12: LFO tapped a fourth time opens **MATRIX**, 8 slots per
  track. KNOB 1 the slot, 2 the SOURCE, 3 the DEST, 4 the AMOUNT (-100..+100 %); the eight slots are listed where the
  scope is (the chosen one in amber).
  - Sources: LFO, F-ENV, A-ENV, VELO, KEY (+-5 octaves around C4), PRESS (MPE pressure per note, else the track's
    aftertouch), SLIDE (MPE CC 74 per note), WHEEL, RAND (one value per note).
  - Destinations: PITCH (100 % = an octave), OSC 1, OSC 2, PW, CUTOFF (100 % = 4 octaves), RESO, LEVEL (up to x 2),
    PAN, O1 LVL, O2 LVL, NOISE, X-MOD.
  - Worked per voice every 16 samples; a track with no slot in use costs nothing (two slots: ~0.2 % CPU).
  - Kept with MEMORY's slots (SAVE, SAVE) and with the settings; slots saved before load with an empty matrix. A
    program saved as SOUND (1-99) does not carry it.
- Channel pressure (aftertouch) is now taken per track, for PRESS without MPE.

## 3.5-rain8 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- The screen says which one it is: **RAIN** under the logo, "OBERVAVE RAIN" on the crash and rescue screens.
- `fmhub.json` and screenshots (`docs/rain/`) for the Firmware Hub.

## 3.5-rain7 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **The plate reverb at half the rate** (REV_DIV 2, OberVave's own option): about 12 % less CPU time in all, room
  for the MPE voices and both delays together (with all of it at once the FM-1 ran out of time and crackled). The hall
  sounds the same, its top is a little darker.

## 3.5-rain6 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **The delays no longer scratch with much feedback**: their feedback saturates softly (a knee at -2.5 dB, tanh
  above, as a tape echo) instead of clipping hard, and so does the sum after the effects. The mono delays' return is
  3 dB lower (it is on both sides).

## 3.5-rain5 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **The delays' settings are saved with MEMORY's slot**, as the other effects: DELAY + (RATE, MODE, TIME, STEREO),
  DELAY 2, DELAY 2 + and the mixer's SEND DELAY 2. SAVE, SAVE keeps them, LOAD brings them back. Slots saved before
  still load (with the delays as they are).
- **Fixed: rain4 crashed right at power-on.** The sound starts before the effects' lines exist; DELAY 2 had a
  MIX from the start and read a line not made yet. No delay runs now before the effects are set up.
- A delay no track sends into rests (less CPU time).
- The crash screen shows three more numbers (the cause bits and the stack pointer), for finding a crash.

## 3.5-rain4 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **Two delays**: the ping-pong delay is now two mono delays, each with the full time (up to 5.94 s at RATE 1/8),
  their echoes in the middle. **DELAY** and **DELAY +** are DELAY 1 as before; FX steps on to **DELAY 2** (TIME as a
  note value, FEEDBK, TONE, MIX) and **DELAY 2 +** (RATE, MODE SYNC / TIME, TIME in ms). The mixer has a row
  **SEND DELAY 2** after SEND DELAY: each track's send into DELAY 2 (kept with the settings, not per pattern).
  rain3's settings stay; DELAY 2 starts on a dotted eighth with no sends.
- **DELAY 1 STEREO** (DELAY +, knob 4): MONO or PINGPONG (the old ping-pong, on the two halves of DELAY 1's line:
  half the longest time, 370 ms at FULL up to 2.97 s at 1/8).

## 3.5-rain3 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **Delay in milliseconds** (FX → **DELAY +**): MODE SYNC (as before, the note value of DELAY's TIME at the tempo) or
  TIME, then TIME sets the delay freely, 10 ms up to what the RATE holds (FULL 740 ms, 1/2 1.48 s, 1/4 2.97 s, 1/8
  5.94 s), about 2 % a click. Kept with the settings; 3.5-rain1's settings stay.

## 3.5-rain1 – 2026-11-23

A personal variant (RainViert/obervave), not an official OberVave release.

- **MPE on track A** (GLO → **MPE**): MPE OFF or the members' bend range (2, 12, 24, 48, 96 semitones). Channel 1 is the
  master (track A's bend, CCs, pedal as ever), channels 2–16 each carry one note with its own pitch bend, pressure and
  slide (CC 74), followed through a ~3 ms glide. PRESS> and SLIDE> send pressure and slide to LEVEL, CUTOFF, VIBRATO or
  PWM, each with its amount (PR AMT, SL AMT).
- **Own MIDI channels for tracks B, C, D** (GLO → **MPE + CHANNELS**: CH B, CH C, CH D; AUTO = as before).
- **Envelopes to 60 s**: the filter and amp envelopes' times as before up to 3.9 s, then on to 60 s.
- **Delay RATE** (FX → **DELAY +**): FULL (743 ms a side, as before), 1/2 (1.5 s), 1/4 (3 s), 1/8 (6 s) in the same
  memory, the repeats darker at each step; the delay TIME gets 1/2. and 1/1.

## 3.5.2 – 2026-11-13

- **Locked to an external MIDI clock:** with a master that sends START and clock (SYNC AUTO), the sequencer, the
  tracks and the arp now stay on the master's beat for good. Before, the clock only set the tempo and the beat slowly
  slid away (up to half a second in five minutes). Each quarter is now gently nudged back onto the master's (at most
  ~3 %, inaudible); a tempo change takes effect on the next beat, and the tempo is there after one quarter instead of
  four, so a master that starts its clock with PLAY leads from the second beat. Without a START (the clock running,
  OberVave started with its own PLAY) it follows the tempo as before. Written and tested on an FM-1 by adub671
  ([#25](https://github.com/zvenson/obervave/pull/25)), reported by dmochen and others
  ([#10](https://github.com/zvenson/obervave/issues/10), [#17](https://github.com/zvenson/obervave/issues/17)) –
  thank you!
- Identity `FM-1_9535` (as 3.5).

## 3.5.1 – 2026-11-13

- **MASTER works again:** VOLUME, DJ FILTER, DRIVE and COMP on the mixer's MASTER row now change the sound as you turn
  them – before, they only took effect with the next pattern change. Reported by dmochen
  ([#19](https://github.com/zvenson/obervave/issues/19)) – thank you!
- The browser simulator has the same fix.
- Identity `FM-1_9535` (as 3.5).

## 3.5 – 2026-11-12

- **Saving made simple: MEMORY.** SAVE opens one page with the 8 memory slots. A slot holds everything: the steps of
  all four tracks, their four sounds, the mixer, the effects and MASTER. KNOB 1 (or PRESETS) picks the slot, KNOB 2
  (or SELECT) the action, SAVE does it: **SAVE**, **LOAD**, **COPY**, **PASTE**, **INIT** and **SOUND** (the chosen
  track's sound into one of the 99 programs). SAVE, SAVE saves what you hear into its slot.
- **No auto-save any more.** What you play is a working copy of the slot loaded last; a `*` shows changes not saved
  yet. LOAD the same slot again and you are back to how it was saved. Anything that would throw changes away, or
  overwrite another slot, asks once more. Changing patterns with unsaved changes warns first. (Global settings such
  as tempo and MIDI channel still keep themselves.) Thanks to the player on the hub who asked for exactly this.
- Gone: SAVE held + keys 1-8 (go / copy), SAVE PATTERN?, the PATTERNS view, the program "save as". SAVE held + SELECT
  still dices a new sound.
- **Backup:** programs, patterns and settings to a file on your computer and back, from the browser:
  [thefirmwarehub.com/tools/obervave-backup](https://thefirmwarehub.com/tools/obervave-backup/). Asked for by
  dmochen ([#15](https://github.com/zvenson/obervave/issues/15)).
- **VIBE LINK:** the FM-1 as a controller for the VIBE FM from inside OberVave (OUTPUT page, SELECT pressed: OFF / ON /
  CONTROL). ON: OberVave plays on and its knobs, buttons and keys also go to the VIBE; CONTROL: only the controller
  (OCT- and OCT+ held: back).
- Identity `FM-1_9535`.

## 3.3.2 – 2026-11-02

- OberVave's screen, live and as big as you like, on a computer or phone with
  [FM-1 Mirror](https://github.com/pfkellogg/fm1-mirror) by Patrick F. Kellogg. Sent only while FM-1 Mirror asks for it.

## 3.3.1 – 2026-11-02

- Newer FM-1s carry another flash chip (UC25HQ80): OberVave saved to RAM only on them and refused updates. Fixed
  (thanks to Paul Nederhoed).

## 3.3 – 2026-10-31

- Fatter: **LP 24 is a real four-pole ladder** with the resonance around all four stages and a soft stage in the loop,
  so the resonance compresses instead of thinning and the bass stays.
- No hard clipping in a voice any more: the oscillator mix and the filter output go through soft stages; DRIVE goes from
  warm to fuzz. VINTAGE moves the cutoff too, each voice on its own.
- VOICE (mode, unison, detune, glide) is under EDIT after OSC 2; GLO is GLOBAL / OUTPUT.

## 3.0.1 – 2026-10-23

- Its own identity `FM-1_9530` (3.0 shared one with other firmwares, so the hub could not tell them apart).

## 3.0 – 2026-10-23

- **Four tracks** A-D on the eight voices, each its own sound, arpeggiator and sequence.
- A **mixer** (level, pan, sends to chorus, delay, reverb and drive, mute, solo, meters), **DRIVE** and a **MASTER**
  (DJ filter, drive, compressor, limiter).
- Tracks start and stop on the bar, like clips; every pattern keeps its own sounds and mix.
- Recording with a quantise per track, nudge, legato, arp takes and recorded knob moves; SYNC AUTO / INTERNAL.
- 1.5's programs, settings and patterns come over on the first start.

## 1.5.3 – 2026-10-19

- The update loader shows what it does, in the Firmware Hub's look (the idea from Skiff).

## 1.5.2 – 2026-10-19

- The FM-1's **TRS MIDI IN** jack works (through a TRS-to-DIN adapter, type A or B); the keys send on the set MIDI channel.

## 1.5.1 – 2026-10-18

- 1.5, built and signed by GitHub Actions.

## 1.5 – 2026-10-16

- 99 programs: 64 factory sounds (33-64 new), save a sound into any slot.

## 1.4.3 – 2026-10-16

- HOLD per sound: track A's and B's arpeggiators latch on their own.

## 1.4.2 – 2026-10-16

- Notes stay in time while the screen redraws (chords and CC streams no longer stumble).

## 1.4.1 – 2026-10-16

- Each sound its own arpeggiator.

## 1.4 – 2026-10-16

- Two sounds: track B can play its own program; the TRACKS view.

## 1.3.1 – 2026-10-15

- The sequencer coloured by track (A blue, B orange).

## 1.3 – 2026-10-15

- The sequencer on the full screen; patterns switched on the loop's end.

## 1.2.1 – 2026-10-13

- Held function buttons take the knobs on the GLOBAL page too.

## 1.2 – 2026-10-13

- The step sequencer (two tracks, 256 steps, chords, ratchets, chance), the click, USB-MIDI out fixed.

## 1.1 – 2026-10-13

- The first release: 8 voices, two oscillators with sync and cross-mod, 12 / 24 dB filter with the SEM-style morph,
  two envelopes, LFO, arpeggiator, chorus, delay, plate reverb, 32 programs. Do not install it: its USB-MIDI out is
  broken (1.2 fixed it).
