# KickGen

A kick drum generator for Logic Pro (Audio Unit, plus VST3 and a standalone app), built with JUCE.

The point: **every kick is in tune**. By default the kick plays exactly the MIDI note you press (draw an F0 in the piano
roll, get a 43.65 Hz kick). The pitch sweep always ends on that note. No more samples in the wrong key.

Note names follow Logic (middle C = C3): F0 = 43.65 Hz, A0 = 55 Hz, C1 = 65.4 Hz. Keys from E0 to D#1 (41-78 Hz,
where commercial kicks put their fundamental) play exactly; any other key plays the same note moved by octaves into
that range, so C3, C2 and C1 all give a 65 Hz kick.

## What's in it

* **Library**: 84 designed kicks in 14 genres: Deep House, Progressive House, Acid House, Acid Techno, Minimal Techno,
  Dub Techno, Trance, Disco, Tech House, Techno, Melodic Techno, UK Garage, Electro, Drum & Bass. Plus **My Kicks** for your own (SAVE button). Each kick shows its note in the list.
* **Look (v1.4, "Brawl edition")**: a two-colour fight poster in hot red and black ink. The library is the
  **Fight Card** (genres are divisions, kicks are fighters), **GENERATE is the boxing glove** punching into the ring,
  and the waveform sits in a **ring** that comes alive on every hit: the wave jumps, a playhead runs through it and the
  ropes shake (the window shakes too when you hit play from the UI). A hooded **fighter** at the bottom of the spine
  hits a heavy bag on every kick, swapping hands. When a glove lands, time nearly stops for a moment (hit-stop): the panel
  cuts to an anime-style impact frame and the bag folds in around the glove. The kick on beat 1 of each bar (read from
  Logic's transport) is a power shot with a red impact frame and a camera knock, and a COMBO counter tracks the run. Fonts: Anton (SIL OFL) and Special Elite (Apache 2.0), embedded from `Resources/Fonts`.
* **Generate kick**: pick a genre, punch the GENERATE glove. The generator learnt each genre's range from the library kicks
  (pitch, sweep, envelope, click, saturation, filters) and builds a new one inside it.
  * `VARIATION` TEXTBOOK (0 %) = the genre's most typical kick, BRAWLER (100 %) = anything the genre allows.
  * `KEEP` Pitch / Envelope / Click / Saturation: generate new kicks without touching those parts (keep your key!).
  * `MUTATE` nudges the current kick a little, the note stays.
* **Pitch**: `MIDI note` switch (on by default): the key you play is the kick's pitch. Off: every key plays the `NOTE`
  knob's pitch. `NOTE` is also what PLAY, the waveform and exports use. `FINE` (cents), sweep `AMOUNT` (semitones),
  `TIME`, `CURVE`, `SNAP` (a very fast extra sweep of up to 2 octaves in ~2 ms, like the 808's attack).
* **Body**: wave (Sine, Triangle, Warm, Hard), start `PHASE` (adds click at 90°), `PUNCH` + `PUNCH LEN`: the body's own
  2nd harmonic on a short envelope that fades in as the sweep lands. That is the 90-120 Hz knock (for an F#0..A#0
  kick), and it is always in tune because it is locked to the body's phase. `SUB` + `SUB LEN`: a pure sine on the same
  phase, so it never cancels the body.
* **Amp envelope**: `ATTACK`, `HOLD`, `DECAY`, `CURVE`, `SUSTAIN`, `RELEASE`, trigger `One-shot` (note length does not
  matter, the release follows the decay) or `Gate` (holds while the key is down, releases on note-off; for long 808s).
* **Click**: Noise (low-passed, 909 style), Tick (one smooth pulse), Beater, Snap, Thump, with `LEVEL`, `TONE`, `LENGTH`.
* **Saturation**: Soft, Tube, Tape, Hard Clip, Fold, Overdrive, Bitcrush, with `DRIVE` and `MIX`. Drive makes the kick
  denser, not louder at the peak.
* **Tone & output**: low-pass, high-pass (24 dB/oct), velocity sensitivity, level, output clipper.
* **The ring (waveform view)**: shows the kick and its pitch sweep, note, Hz, length and peak. Click it to play; **drag it into
  Logic** (or Finder) to drop the kick as a 24-bit WAV. `EXPORT WAV` saves one to a place you choose.
* The window can be resized (drag the corner).

## Install (GitHub Actions build, same as the other plugins)

1. Every push to `main` builds the plugin in the **Actions** tab (about 10 minutes). Open the latest run and download
   the **KickGen-macOS** artifact, unzip it (it is zipped twice). You get `KickGen.component` (AU), `KickGen.vst3` and `KickGen.app`.
2. In Terminal, with your own folder path instead of `<folder>`:

   ```bash
   xattr -cr <folder>/KickGen.component
   cp -R <folder>/KickGen.component ~/Library/Audio/Plug-Ins/Components/
   killall -9 AudioComponentRegistrar
   ```
3. In Logic: create a Software Instrument track, *AU Instruments > AcidLab > KickGen*. If it does not appear, use
   *Plug-in Manager > Reset & Rescan Selection*.

Any MIDI note triggers the kick (velocity-sensitive). Your own kicks are stored in
`~/Library/Application Support/KickGen/User Kicks` as small text files.

## How the library is designed (v1.3)

Listening rounds so far: v1.0 "too saturated, too long, too clicky, no 90-120 Hz"; v1.1 "removed everything below the
90-120 peak"; v1.2 "still barely any low end, very weak". v1.2's problem turned out to be two things: MIDI keys between
C1 and B1 played the kick at 65-123 Hz instead of folding it down, and the kicks peaked about 4 dB below a normal sample.

For v1.3 the kicks were fitted to real reference kicks. 26 kick samples (909s, club house kicks, distorted techno kicks, a
Linn kick) were measured with `tests/analyse_wav.cpp`, then every library kick was fitted to their energy balance while
keeping its own character, and normalised to peak at -1 dBFS:

| energy share (dB of the total) | < 60 Hz | 60-120 Hz | 120-300 Hz | 300 Hz-2 kHz | > 2 kHz | RMS, first 150 ms |
|---|---|---|---|---|---|---|
| reference kicks | -6.5 | -4.4 | -5.6 | -14.6 | -28.7 | about -9 dBFS |
| KickGen v1.2 | -3.4 | -4.4 | -9.9 | -21.2 | -45.8 | -11.9 dBFS |
| KickGen v1.3 | -6.6 | -3.5 | -6.0 | -12.1 | -33.1 | -8.9 dBFS |

v1.2 had too much below 60 Hz (sub you feel more than hear), too little 120-300 Hz body, and was quieter. v1.3 puts the
weight at 60-120 Hz like the references, with a little less top end than them (less click, as asked).

* Notes G0..C#1 (49-69 Hz), the references average 65 Hz. Length ~200 ms (house/techno), ~150 ms (minimal, trance, garage, DnB).
* Drive 0-4 dB (6 for acid techno). Generated kicks are normalised to -1 dBFS too.
* `tests/test_kickgen.cpp` fails the build if a library kick leaves the reference balance (within 2-3 dB on the low bands),
  is quieter than -12.5 dBFS RMS, too long, too clicky or too driven.

## Status

* The DSP, library and generator are tested offline (`tests/test_kickgen.cpp`, runs in CI before the build): all 84 kicks
  render cleanly at 44.1/48/96 kHz, every kick's tail lands on its note within 0.2 cents, every note C-1..B1 is checked,
  MIDI notes land on the key played (folded into E0..D#1),
  1,000 generated kicks per run stay in range, locks and retrigger (no click) are checked.
* The plugin compiles without warnings (checked on Linux as VST3 + standalone; the macOS AU build runs in CI and is
  checked with `auval`). The interface was clicked through in the standalone app.
* v1.0-v1.2 were listened to (feedback above); v1.3 has not been listened to yet.

## Layout

```
Source/DSP/KickParams.h      parameter table (ids, ranges, defaults), note helpers
Source/DSP/KickEngine.h      the synth: voice, envelopes, click, filters, retrigger, offline render
Source/DSP/Saturation.h      the saturation types
Source/DSP/KickLibrary.h     the 84 factory kicks as readable text lines, preset parser
Source/DSP/KickGenerator.h   genre profiles learnt from the library, Generate and Mutate
Source/Plugin*.{h,cpp}       JUCE plugin shell and editor
Source/UI/                   look and feel, knobs, glove button, the ring (waveform), fight card (library)
Resources/Fonts/             Anton and Special Elite fonts with their licences
tests/test_kickgen.cpp       offline tests (no JUCE)
tests/analyse_kicks.cpp      prints length, click, knock, oomph and drive of every library kick
tests/analyse_wav.cpp        the same measurements for WAV files (reference kicks)
```

Build locally: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.
