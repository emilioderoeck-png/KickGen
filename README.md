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
  (pitch, sweep, envelope, click, saturation, filters) and builds a new one inside it. Every new kick is rendered and
  checked against the sound targets below; one that misses them is drawn again.
  * `VARIATION` TEXTBOOK (0 %) = the genre's most typical kick, BRAWLER (100 %) = anything the genre allows.
  * `KEEP` Pitch / Envelope / Click / Saturation: generate new kicks without touching those parts (keep your key!).
  * `MUTATE` nudges the current kick a little, the note stays.
* **Pitch**: `MIDI note` switch (on by default): the key you play is the kick's pitch. Off: every key plays the `NOTE`
  knob's pitch. `NOTE` is also what PLAY, the waveform and exports use. `FINE` (cents), sweep `AMOUNT` (semitones),
  `HOLD` (how long the pitch stays at the top, 0-10 ms), `TIME` (how fast it then falls onto the note), `SNAP` (a very
  fast extra sweep of up to 1 octave in ~1 ms, like the 808's attack).
* **Body**: wave (Sine, Triangle, Warm, Hard), start `PHASE` (adds click at 90°), `PUNCH` + `PUNCH LEN`: drive on the
  body that dies away. The first cycles come out fat, almost square, and the tail is clean again. It only reshapes each
  cycle, so it never moves the pitch. `SUB` + `SUB LEN`: the body crossfades into a clean sine on the same phase (it is
  not added on top, so the loudest point stays at the attack). `SUB LEN` starts after the amp `HOLD`.
* **Amp envelope**: `ATTACK`, `HOLD`, `DECAY`, `CURVE`, `SUSTAIN`, `RELEASE`, trigger `One-shot` (note length does not
  matter, the release follows the decay) or `Gate` (holds while the key is down, releases on note-off; for long 808s).
* **Click**: Noise (low-passed, 909 style), Tick (one smooth pulse), Beater, Snap, Thump, with `LEVEL`, `TONE`, `LENGTH`.
* **Saturation**: Soft, Tube, Tape, Hard Clip, Fold, Overdrive, Bitcrush, with `DRIVE` and `MIX`. Drive makes the kick
  denser, not louder at the peak.
* **Tone & output**: low-pass, high-pass (12 dB/oct), velocity sensitivity, level, output clipper.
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

## How the library is designed (v1.5)

Listening rounds so far: v1.0 "too saturated, too long, too clicky, no 90-120 Hz"; v1.1 "removed everything below the
90-120 peak"; v1.2 "still barely any low end, very weak"; 1.3 and 1.4 "the kicks still don't hit like they should".

Up to 1.3 the kicks were tuned to the **average spectrum** of reference kicks. That ignores *when* the energy arrives,
and timing is what makes a kick hit. Measured over time against 14 clean reference kicks (909, club house, techno):

| | reference kicks | KickGen 1.3 | KickGen 1.5 |
|---|---|---|---|
| loudest sample | 1-16 ms | 27-47 ms (typical) | 2-7 ms |
| RMS of the first 10 ms (re peak) | -2.7 to -4.5 dB | -5 to -7 dB | -2.1 to -4.0 dB |
| pitch at the start (x the note) | 3.4-5.8 | 7-10 | 2.6-4.6 |

The kicks swelled instead of hitting: body, sub and punch layer only added up at 30-50 ms, and normalising that late
peak made the attack quieter. 1.5 changes the engine (pitch hold + exponential fall, punch as transient drive, sub as a
crossfade, 2nd-order high-pass) and refits all 84 kicks, each keeping its note, click type, saturation type and rough
length.

`Source/DSP/KickTargets.h` holds the targets that the tests apply to every library and generated kick:

* loudest sample within 15 ms; RMS of the first 10 ms at least -4.5 dB and of the first 100 ms -9 to -4.5 dB (re peak);
* final pitch within 2 % of the note; pitch ratio 2.5-6x at the start, 1.2-3.5x at 20 ms, at most 1.8x at 50 ms and
  1.3x at 80 ms;
* peak between 80 and 150 ms -12 to -4 dB, between 150 and 300 ms at most -10 dB (Dub Techno and Electro may ring
  longer, Minimal Techno may be shorter);
* energy above 2 kHz at most -25 dB of the total; low and mid bands near the reference balance (not for Dub Techno,
  Electro and Disco).

Notes sit at F#0..D1. Drive is 0-4 dB (6 for acid techno; Bitcrush uses its own scale). Every kick peaks at -1 dBFS.

A project saved with 1.4 keeps its knob values, but the pitch sweep and punch sound different, `CURVE` in the pitch
strip is now `HOLD` (it loads at its default), and values outside the narrower new ranges are clamped.

## Status

* The DSP, library and generator are tested offline (`tests/test_kickgen.cpp`, runs in CI before the build): all 84 kicks
  render cleanly at 44.1/48/96 kHz and meet the sound targets at 44.1/48 kHz, every kick's tail lands on its note within
  0.1 cents, every note C-1..B1 is checked, MIDI notes land on the key played (folded into E0..D#1), generated kicks
  meet the same targets, and locks and retrigger (no click) are checked.
* 1.5 was checked by measurement on Linux (VST3 + standalone build). It has not been listened to yet; the macOS AU
  build runs in CI.

## Layout

```
Source/DSP/KickParams.h      parameter table (ids, ranges, defaults), note helpers
Source/DSP/KickEngine.h      the synth: voice, envelopes, click, filters, retrigger, offline render
Source/DSP/Saturation.h      the saturation types
Source/DSP/KickLibrary.h     the 84 factory kicks as readable text lines, preset parser
Source/DSP/KickGenerator.h   genre profiles learnt from the library, Generate and Mutate
Source/DSP/KickTargets.h     time-domain measurements and the sound targets
Source/Plugin*.{h,cpp}       JUCE plugin shell and editor
Source/UI/                   look and feel, knobs, glove button, the ring (waveform), fight card (library)
Resources/Fonts/             Anton and Special Elite fonts with their licences
tests/test_kickgen.cpp       offline tests (no JUCE)
tests/analyse_kicks.cpp      prints attack timing, pitch fall, decay and target misses of every library kick
tests/analyse_wav.cpp        the same measurements for WAV files (reference kicks)
```

Build locally: `cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --config Release`.
