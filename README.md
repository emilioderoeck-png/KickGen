# KickGen

A kick drum generator for Logic Pro (Audio Unit, plus VST3 and a standalone app), built with JUCE.

The point: **every kick is in tune**. You pick the note the kick lands on (F1, G1, A1...), the plugin shows the exact
frequency, and the pitch sweep always ends on that note. No more samples in the wrong key.

## What's in it

* **Library**: 102 designed kicks in 17 genres: Deep House, Progressive House, Acid House, Acid Techno, Minimal Techno,
  Dub Techno, Trance, Disco, Tech House, Techno, Hard Techno, Melodic Techno, Afro House, UK Garage, Electro,
  Hip-Hop / 808, Drum & Bass. Plus **My Kicks** for your own (SAVE button). Each kick shows its note in the list.
* **Generate kick**: pick a genre, press GENERATE KICK. The generator learnt each genre's range from the library kicks
  (pitch, sweep, envelope, click, saturation, filters) and builds a new one inside it.
  * `VARIATION` 0 % = the genre's most typical kick, 100 % = anything the genre allows.
  * `KEEP` Pitch / Envelope / Click / Saturation: generate new kicks without touching those parts (keep your key!).
  * `MUTATE` nudges the current kick a little, the note stays.
* **Pitch**: `NOTE` (C0-B2 with Hz), `FINE` (cents), sweep `AMOUNT` (semitones), `TIME`, `CURVE`, `SNAP` (very fast extra
  transient sweep). `Follow MIDI`: off = every key plays the kick at its set note; on = middle C (C3 in Logic) plays the
  set note and other keys transpose it.
* **Body**: wave (Sine, Triangle, Warm, Hard), start `PHASE` (adds click at 90°), `SUB` layer with its own `SUB DECAY`.
  The sub uses the same oscillator phase as the body, so it can never cancel it out.
* **Amp envelope**: `ATTACK`, `HOLD`, `DECAY`, `CURVE`, `SUSTAIN`, `RELEASE`, trigger `One-shot` (note length does not
  matter, the release follows the decay) or `Gate` (holds while the key is down, releases on note-off; for long 808s).
* **Click**: Noise, Tick, Beater, Snap, Thump, with `LEVEL`, `TONE`, `LENGTH`.
* **Saturation**: Soft, Tube, Tape, Hard Clip, Fold, Overdrive, Bitcrush, with `DRIVE` and `MIX`. Drive makes the kick
  denser, not louder at the peak.
* **Tone & output**: low-pass, high-pass (24 dB/oct), velocity sensitivity, level, output clipper.
* **Waveform view**: shows the kick and its pitch sweep, note, Hz, length and peak. Click it to play; **drag it into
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

## Status

* The DSP, library and generator are tested offline (`tests/test_kickgen.cpp`, runs in CI before the build): all 102 kicks
  render cleanly at 44.1/48/96 kHz, every kick's tail lands on its note within 0.2 cents, every note C0-B2 is checked,
  1,000 generated kicks per run stay in range, locks and retrigger (no click) are checked.
* The plugin compiles without warnings (checked on Linux as VST3 + standalone; the macOS AU build runs in CI and is
  checked with `auval`). The interface was clicked through in the standalone app.
* Nobody has listened to it yet: expect a round of "this kick sounds off" tuning of the library.

## Layout

```
Source/DSP/KickParams.h      parameter table (ids, ranges, defaults), note helpers
Source/DSP/KickEngine.h      the synth: voice, envelopes, click, filters, retrigger, offline render
Source/DSP/Saturation.h      the saturation types
Source/DSP/KickLibrary.h     the 102 factory kicks as readable text lines, preset parser
Source/DSP/KickGenerator.h   genre profiles learnt from the library, Generate and Mutate
Source/Plugin*.{h,cpp}       JUCE plugin shell and editor
Source/UI/                   look and feel, knobs, waveform view, library browser
tests/test_kickgen.cpp       offline tests (no JUCE)
```

Build locally: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.
