# KickGen

A kick drum generator for Logic Pro (Audio Unit, plus VST3 and a standalone app), built with JUCE.

The point: **every kick is in tune**. By default the kick plays exactly the MIDI note you press (draw an F0 in the piano
roll, get a 43.65 Hz kick). The pitch sweep always ends on that note. No more samples in the wrong key.

Note names follow Logic (middle C = C3): F0 = 43.65 Hz, A0 = 55 Hz, C1 = 65.4 Hz. Kick range is C-1 to B1
(16-123 Hz); keys above or below move by octaves into that range.

## What's in it

* **Library**: 84 designed kicks in 14 genres: Deep House, Progressive House, Acid House, Acid Techno, Minimal Techno,
  Dub Techno, Trance, Disco, Tech House, Techno, Melodic Techno, UK Garage, Electro, Drum & Bass. Plus **My Kicks** for your own (SAVE button). Each kick shows its note in the list.
* **Generate kick**: pick a genre, press GENERATE KICK. The generator learnt each genre's range from the library kicks
  (pitch, sweep, envelope, click, saturation, filters) and builds a new one inside it.
  * `VARIATION` 0 % = the genre's most typical kick, 100 % = anything the genre allows.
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

## How the library is designed (v1.2)

Two listening rounds so far: v1.0 was "too saturated, too long, too clicky, no 90-120 Hz"; v1.1 fixed that but "removed
everything below the 90-120 peak, it still needs that oomph". v1.2 keeps the snappy, clean v1.1 sound and puts the weight
back on the fundamental, with the knock as a bump on top. Checked with `tests/analyse_kicks.cpp`:

| average over the library | v1.0 | v1.1 | v1.2 |
|---|---|---|---|
| time to fall 20 dB | 452 ms | 199 ms | 208 ms |
| saturation drive | 9.2 dB | 3.5 dB | 2.7 dB |
| top end in the attack (>2 kHz vs <150 Hz) | -31 dB | -43 dB | -45 dB |
| knock (around 2x the note) vs the low peak | -18 dB | -5 dB | -10.5 dB |
| oomph (note and below vs the knock band) | +10 dB | +2 dB | +7 dB |

* Fundamental F0..A#0 (44-58 Hz) for house and techno, up to C#1 for disco, garage and drum & bass.
* 38+ ms hold, 240-300 ms decay and a sub layer on house/techno kicks; a sweep that lands quickly keeps the energy on the note.
* PUNCH tuned per kick so the knock sits ~10 dB under the fundamental. Turn PUNCH up for more 90-120 Hz, down for more weight.
* Click level 0.1-0.25, 2-4 kHz, 2-6 ms. Drive 0-3 dB on most kicks, up to 5 dB for acid techno.

`tests/test_kickgen.cpp` fails the build if a kick breaks these targets (too long, too clicky, too much drive, knock
missing or too loud, oomph missing).

## Status

* The DSP, library and generator are tested offline (`tests/test_kickgen.cpp`, runs in CI before the build): all 84 kicks
  render cleanly at 44.1/48/96 kHz, every kick's tail lands on its note within 0.2 cents, every note C-1..B1 is checked,
  MIDI notes land exactly on the key played,
  1,000 generated kicks per run stay in range, locks and retrigger (no click) are checked.
* The plugin compiles without warnings (checked on Linux as VST3 + standalone; the macOS AU build runs in CI and is
  checked with `auval`). The interface was clicked through in the standalone app.
* v1.0 and v1.1 were listened to (feedback above); v1.2 has not been listened to yet.

## Layout

```
Source/DSP/KickParams.h      parameter table (ids, ranges, defaults), note helpers
Source/DSP/KickEngine.h      the synth: voice, envelopes, click, filters, retrigger, offline render
Source/DSP/Saturation.h      the saturation types
Source/DSP/KickLibrary.h     the 84 factory kicks as readable text lines, preset parser
Source/DSP/KickGenerator.h   genre profiles learnt from the library, Generate and Mutate
Source/Plugin*.{h,cpp}       JUCE plugin shell and editor
Source/UI/                   look and feel, knobs, waveform view, library browser
tests/test_kickgen.cpp       offline tests (no JUCE)
tests/analyse_kicks.cpp      prints length, click, knock, oomph and drive of every library kick
```

Build locally: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.
