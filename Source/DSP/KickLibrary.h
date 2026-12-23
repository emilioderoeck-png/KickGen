#pragma once
// The factory library: hand-designed kicks grouped by genre, written as readable text lines.
//
//   "Genre|Name|key=value key=value ..."
//
// Keys (short forms of the parameter ids):
//   n note (note name like F1, or a MIDI number)   fi fine     fm followMidi
//   pa pitchAmt  pt pitchTime  phold pitchHold  sn snap
//   w wave (Sine Triangle Warm Hard)  ph phase  pu punch  pdc punchDecay  sub subLevel  sd subDecay
//   a attack  h hold  d decay  dc decayCurve  s sustain  r release  tm trigMode (One-shot Gate)
//   ck clickType (Off Noise Tick Beater Snap Thump)  cl clickLevel  ct clickTone  clen clickLength
//   sat satType (Off Soft Tube Tape Hard-Clip Fold Overdrive Bitcrush)  dr drive  mx satMix
//   lp lowpass  hp highpass  vel velSens  lv level
// Any key left out keeps the parameter's default. Names with spaces use '-' in place of the space (Hard-Clip).
// Notes use Logic's octave numbers (middle C = C3): F0 = 43.65 Hz, A0 = 55 Hz, C1 = 65.4 Hz.
//
// How these kicks are designed (v1.5):
//   Up to 1.3 the kicks were fitted to the average spectrum of reference kicks. That ignores when the energy arrives,
//   and timing is what makes a kick hit: the kicks swelled and were loudest after 30-50 ms. 1.5 fits them over time, to
//   what 14 clean reference kicks (909, club house, techno) do: loudest point within 15 ms, a fat first 10 ms, pitch
//   falling from 2.5-6x the note to the note within ~80 ms, a clean sine tail. The targets are in KickTargets.h, the
//   spectrum is still checked (loosely). Each kick kept its note, click type, saturation type and rough length.
//   LEVEL makes every kick peak at -1 dBFS.
// tests/analyse_kicks.cpp measures all of this; tests/test_kickgen.cpp fails the build when a kick drifts away.

#include "KickParams.h"

#include <cctype>
#include <cstdlib>
#include <map>
#include <sstream>
#include <string>
#include <vector>

namespace kg
{

inline const std::vector<std::string>& genreNames()
{
    static const std::vector<std::string> g {
        "Deep House", "Progressive House", "Acid House", "Acid Techno", "Minimal Techno", "Dub Techno",
        "Trance", "Disco", "Tech House", "Techno", "Melodic Techno", "UK Garage", "Electro", "Drum & Bass"
    };
    return g;
}

inline int genreIndex(const std::string& name)
{
    const auto& g = genreNames();
    for (size_t i = 0; i < g.size(); ++i) if (g[i] == name) return (int) i;
    return -1;
}

inline const char* const* factoryLines(int& count)
{
    static const char* const lines[] = {
        // ---------------- Deep House
        "Deep House|Velvet Floor|n=A#0 a=0.5 ck=Beater cl=0.22 clen=6 ct=4500 d=183 dc=2.43 dr=2.73 fi=0 h=13.77 hp=20 lp=13854 lv=4.88 mx=1 pa=21.5 pt=13.29 phold=3 pdc=19.02 ph=0 pu=0.39 r=40 s=0 sat=Tape sd=258 sn=0.16 sub=0.31 tm=One-shot w=Sine",
        "Deep House|Basement Warmth|n=A0 a=0.5 ck=Thump cl=0.15 clen=6 ct=2600 d=206 dc=2.34 dr=2.52 fi=0 h=9.98 hp=20 lp=9086 lv=5.78 mx=1 pa=21.69 pt=13.9 phold=3.56 pdc=20.09 ph=0 pu=0.45 r=40 s=0 sat=Tube sd=268 sn=0.23 sub=0.47 tm=One-shot w=Warm",
        "Deep House|Late Night Round|n=G#0 a=0.5 ck=Noise cl=0.23 clen=6 ct=4500 d=275 dc=2.69 dr=1.5 fi=0 h=6.91 hp=20 lp=13389 lv=5.7 mx=1 pa=18.93 pt=13.26 phold=2.71 pdc=20.76 ph=0 pu=0.2 r=40 s=0 sat=Off sd=292 sn=0.33 sub=0.26 tm=One-shot w=Sine",
        "Deep House|Chicago Deep|n=B0 a=0.5 ck=Tick cl=0.21 clen=6 ct=2500 d=201 dc=2.44 dr=2.7 fi=0 h=12.25 hp=20 lp=11000 lv=5.51 mx=1 pa=22 pt=12.45 phold=2.87 pdc=17.71 ph=0 pu=0.59 r=40 s=0 sat=Tape sd=217 sn=0.16 sub=0.4 tm=One-shot w=Triangle",
        "Deep House|Soft Pillow|n=A0 a=1.5 ck=Beater cl=0.17 clen=6 ct=3923 d=249 dc=1.93 dr=1.5 fi=0 h=6.01 hp=20 lp=9880 lv=5.5 mx=1 pa=19.09 pt=14.49 phold=2 pdc=21.65 ph=0 pu=0.3 r=40 s=0 sat=Off sd=304 sn=0.25 sub=0.26 tm=One-shot w=Sine",
        "Deep House|Sunday Groove|n=A0 a=0.5 ck=Beater cl=0.19 clen=6 ct=4500 d=232 dc=2.04 dr=0.45 fi=0 h=10.18 hp=20 lp=8334 lv=5.8 mx=1 pa=19.11 pt=14.55 phold=1.92 pdc=22.37 ph=0 pu=0.39 r=40 s=0 sat=Tube sd=246 sn=0.25 sub=0.25 tm=One-shot w=Sine",

        // ---------------- Progressive House
        "Progressive House|Arena Punch|n=B0 a=0 ck=Tick cl=0.22 clen=4 ct=3200 d=153 dc=2.39 dr=2.89 fi=0 h=4.11 hp=20 lp=15542 lv=5.35 mx=1 pa=24.43 pt=10.67 phold=2.62 pdc=22.81 ph=0 pu=0.67 r=30 s=0 sat=Soft sd=325 sn=0.29 sub=0.42 tm=One-shot w=Sine",
        "Progressive House|Big Room Lite|n=B0 a=0 ck=Snap cl=0.18 clen=4 ct=4500 d=204 dc=2.36 dr=2.43 fi=0 h=4 hp=20 lp=15476 lv=4.95 mx=1 pa=24.28 pt=11.16 phold=2.33 pdc=22.15 ph=0 pu=0.59 r=30 s=0 sat=Hard-Clip sd=319 sn=0.29 sub=0.36 tm=One-shot w=Sine",
        "Progressive House|Melodic Drive|n=C1 a=0 ck=Tick cl=0.18 clen=4 ct=3200 d=180 dc=2.61 dr=2.7 fi=0 h=4 hp=20 lp=13944 lv=5.44 mx=1 pa=24.57 pt=11.49 phold=3.21 pdc=21.93 ph=0 pu=0.67 r=30 s=0 sat=Soft sd=313 sn=0.28 sub=0.39 tm=One-shot w=Sine",
        "Progressive House|Sunrise Kick|n=B0 a=0 ck=Noise cl=0.12 clen=4 ct=3662 d=217 dc=2.3 dr=2.71 fi=0 h=11.52 hp=20 lp=14157 lv=6.17 mx=1 pa=25.14 pt=13.02 phold=2.89 pdc=23.65 ph=0 pu=0.69 r=30 s=0 sat=Tube sd=258 sn=0.37 sub=0.38 tm=One-shot w=Sine",
        "Progressive House|Festival Tight|n=B0 a=0 ck=Beater cl=0.22 clen=4 ct=4500 d=216 dc=2.2 dr=2.6 fi=0 h=5.32 hp=20 lp=17918 lv=5.1 mx=1 pa=23.52 pt=10.5 phold=2.95 pdc=20.92 ph=0 pu=0.75 r=30 s=0 sat=Soft sd=257 sn=0.25 sub=0.21 tm=One-shot w=Sine",
        "Progressive House|Deep Prog|n=A0 a=0 ck=Tick cl=0.22 clen=4 ct=2988 d=203 dc=2.55 dr=2.75 fi=0 h=7.59 hp=20 lp=15551 lv=5.01 mx=1 pa=23.06 pt=13.7 phold=3.13 pdc=22.29 ph=0 pu=0.6 r=30 s=0 sat=Tape sd=252 sn=0.13 sub=0.36 tm=One-shot w=Sine",

        // ---------------- Acid House
        "Acid House|909 Classic|n=C1 a=0 ck=Noise cl=0.16 clen=7 ct=2280 d=225 dc=2.61 dr=2.88 fi=0 h=6.78 hp=20 lp=10975 lv=6.39 mx=1 pa=24.85 pt=9.22 phold=1.39 pdc=21.77 ph=0 pu=0.53 r=40 s=0 sat=Tube sd=291 sn=0.4 sub=0.35 tm=One-shot w=Sine",
        "Acid House|Warehouse 88|n=B0 a=0 ck=Noise cl=0.22 clen=7 ct=4500 d=208 dc=2.49 dr=2.55 fi=0 h=6.73 hp=20 lp=11263 lv=5.53 mx=1 pa=22.11 pt=12.16 phold=2.9 pdc=20.14 ph=0 pu=0.51 r=40 s=0 sat=Overdrive sd=256 sn=0.25 sub=0.33 tm=One-shot w=Sine",
        "Acid House|Jack Kick|n=B0 a=0 ck=Snap cl=0.15 clen=7 ct=4201 d=203 dc=2.25 dr=2.74 fi=0 h=12.11 hp=20 lp=12370 lv=6.16 mx=1 pa=23.89 pt=11.35 phold=2.05 pdc=21.64 ph=0 pu=0.51 r=40 s=0 sat=Tube sd=279 sn=0.33 sub=0.35 tm=One-shot w=Sine",
        "Acid House|Future Thump|n=A#0 a=0 ck=Thump cl=0.17 clen=7 ct=2800 d=204 dc=2.8 dr=2.75 fi=0 h=5.95 hp=20 lp=7317 lv=4.59 mx=1 pa=22.48 pt=13.74 phold=3.15 pdc=21.45 ph=0 pu=0.61 r=40 s=0 sat=Tape sd=302 sn=0.08 sub=0.31 tm=One-shot w=Warm",
        "Acid House|Squelch Partner|n=B0 a=0 ck=Noise cl=0.22 clen=7 ct=4500 d=208 dc=2.66 dr=2.64 fi=0 h=6.49 hp=20 lp=12120 lv=5.3 mx=1 pa=24.29 pt=11.47 phold=2.13 pdc=20.48 ph=0 pu=0.52 r=40 s=0 sat=Soft sd=286 sn=0.26 sub=0.34 tm=One-shot w=Sine",
        "Acid House|Rave Tape|n=B0 a=0 ck=Noise cl=0.22 clen=7 ct=3524 d=191 dc=2.59 dr=2.71 fi=0 h=8.03 hp=20 lp=9952 lv=5.29 mx=1 pa=23.61 pt=11.39 phold=2.39 pdc=20.23 ph=0 pu=0.52 r=40 s=0 sat=Tape sd=256 sn=0.2 sub=0.32 tm=One-shot w=Sine",

        // ---------------- Acid Techno
        "Acid Techno|Stomp 303|n=A#0 a=0 ck=Noise cl=0.21 clen=6 ct=3948 d=160 dc=2.54 dr=4.11 fi=0 h=9.59 hp=20 lp=11129 lv=5.66 mx=1 pa=25.11 pt=12.43 phold=2.54 pdc=23.58 ph=0 pu=0.67 r=40 s=0 sat=Overdrive sd=280 sn=0.21 sub=0.37 tm=One-shot w=Sine",
        "Acid Techno|Hard Floor|n=B0 a=0 ck=Snap cl=0.2 clen=6 ct=3442 d=211 dc=2.72 dr=3.23 fi=0 h=6.67 hp=20 lp=14830 lv=4.73 mx=1 pa=24.05 pt=11.36 phold=2.59 pdc=23.34 ph=0 pu=0.66 r=40 s=0 sat=Hard-Clip sd=290 sn=0.06 sub=0.4 tm=One-shot w=Sine",
        "Acid Techno|Rusty Pipe|n=A0 a=0 ck=Beater cl=0.19 clen=6 ct=2678 d=225 dc=2.83 dr=4.1 fi=0 h=7.29 hp=20 lp=8815 lv=5.74 mx=1 pa=24.84 pt=12.24 phold=2.55 pdc=25.37 ph=0 pu=0.69 r=40 s=0 sat=Tube sd=319 sn=0.17 sub=0.29 tm=One-shot w=Warm",
        "Acid Techno|Squat Party|n=B0 a=0 ck=Noise cl=0.22 clen=6 ct=3213 d=213 dc=2.43 dr=4.36 fi=0 h=8.73 hp=20 lp=10043 lv=6.14 mx=1 pa=25.97 pt=12.39 phold=2.79 pdc=25.44 ph=0 pu=0.69 r=40 s=0 sat=Tube sd=257 sn=0.21 sub=0.38 tm=One-shot w=Sine",
        "Acid Techno|Distort Daddy|n=A#0 a=0 ck=Thump cl=0.18 clen=6 ct=3000 d=157 dc=2.75 dr=4.45 fi=0 h=7.27 hp=20 lp=8847 lv=5.66 mx=1 pa=24.76 pt=12.24 phold=2.47 pdc=24.49 ph=0 pu=0.75 r=40 s=0 sat=Overdrive sd=319 sn=0.24 sub=0.34 tm=One-shot w=Sine",
        "Acid Techno|Crushed Acid|n=C1 a=0 ck=Tick cl=0.22 clen=6 ct=1855 d=249 dc=2.27 dr=5.9 fi=0 h=4 hp=20 lp=19800 lv=5.7 mx=0.35 pa=27.44 pt=9.83 phold=2.63 pdc=24.64 ph=0 pu=0.73 r=40 s=0 sat=Bitcrush sd=317 sn=0.3 sub=0.25 tm=One-shot w=Sine",

        // ---------------- Minimal Techno
        "Minimal Techno|Micro Click|n=B0 a=0 ck=Tick cl=0.22 clen=3 ct=2021 d=171 dc=2.95 dr=0 fi=0 h=6.37 hp=20 lp=16545 lv=5.64 mx=1 pa=21.91 pt=8.61 phold=1.84 pdc=14.46 ph=0 pu=0.44 r=25 s=0 sat=Off sd=260 sn=0.4 sub=0.23 tm=One-shot w=Sine",
        "Minimal Techno|Dry Pulse|n=A0 a=0 ck=Tick cl=0.22 clen=3 ct=1987 d=182 dc=3 dr=0 fi=0 h=5.9 hp=20 lp=16414 lv=5.51 mx=1 pa=23.29 pt=11.89 phold=2.95 pdc=13.99 ph=0 pu=0.44 r=25 s=0 sat=Off sd=272 sn=0.35 sub=0.19 tm=One-shot w=Sine",
        "Minimal Techno|Plastic Kick|n=B0 a=0 ck=Snap cl=0.22 clen=3 ct=2695 d=123 dc=3 dr=3.03 fi=0 h=5.12 hp=20 lp=20000 lv=5.65 mx=1 pa=23.08 pt=9.77 phold=3.09 pdc=13.59 ph=0 pu=0.42 r=25 s=0 sat=Soft sd=230 sn=0.13 sub=0.24 tm=One-shot w=Triangle",
        "Minimal Techno|Berlin Minimal|n=B0 a=0 ck=Noise cl=0.13 clen=3 ct=4500 d=114 dc=3 dr=2.82 fi=0 h=4 hp=20 lp=12164 lv=5.37 mx=1 pa=24 pt=9.78 phold=2.45 pdc=12.81 ph=0 pu=0.62 r=25 s=0 sat=Tape sd=226 sn=0.3 sub=0.22 tm=One-shot w=Sine",
        "Minimal Techno|Tick Tock|n=C1 a=0 ck=Tick cl=0.25 clen=2 ct=2013 d=134 dc=2.82 dr=0 fi=0 h=7.14 hp=20 lp=14352 lv=5.74 mx=1 pa=24.7 pt=8.72 phold=2.32 pdc=13.84 ph=0 pu=0.53 r=25 s=0 sat=Off sd=235 sn=0.33 sub=0.32 tm=One-shot w=Sine",
        "Minimal Techno|Rubber Floor|n=A#0 a=0 ck=Thump cl=0.15 clen=3 ct=3923 d=150 dc=3 dr=2.69 fi=0 h=5.39 hp=20 lp=13753 lv=5.73 mx=1 pa=23.66 pt=11.09 phold=2.45 pdc=13.84 ph=0 pu=0.47 r=25 s=0 sat=Tube sd=260 sn=0.34 sub=0.23 tm=One-shot w=Warm",

        // ---------------- Dub Techno
        "Dub Techno|Deep Channel|n=G0 a=1 ck=Beater cl=0.19 clen=6 ct=2718 d=269 dc=2.39 dr=2.51 fi=0 h=11.94 hp=20 lp=6470 lv=4.95 mx=1 pa=17.95 pt=15.03 phold=2.46 pdc=21.6 ph=0 pu=0.28 r=60 s=0 sat=Tape sd=290 sn=0.11 sub=0.46 tm=One-shot w=Sine",
        "Dub Techno|Echo Chamber|n=G0 a=1 ck=Thump cl=0.15 clen=6 ct=2895 d=240 dc=2.59 dr=2.49 fi=0 h=16.07 hp=20 lp=5504 lv=4.78 mx=1 pa=20.09 pt=15.55 phold=2.85 pdc=21.01 ph=0 pu=0.37 r=60 s=0 sat=Tape sd=400 sn=0.04 sub=0.43 tm=One-shot w=Sine",
        "Dub Techno|Fog Kick|n=G#0 a=1 ck=Noise cl=0.1 clen=6 ct=1721 d=282 dc=2.29 dr=2.21 fi=0 h=17.12 hp=20 lp=5924 lv=5.7 mx=1 pa=20.02 pt=13.15 phold=2.37 pdc=21.73 ph=0 pu=0.31 r=60 s=0 sat=Tube sd=338 sn=0.07 sub=0.56 tm=One-shot w=Warm",
        "Dub Techno|Chord Bed|n=G0 a=1 ck=Beater cl=0.2 clen=6 ct=2212 d=300 dc=2.79 dr=1.91 fi=0 h=8.09 hp=20 lp=6361 lv=5.14 mx=1 pa=18.76 pt=13.96 phold=2.1 pdc=21.49 ph=0 pu=0.29 r=60 s=0 sat=Soft sd=519 sn=0.2 sub=0.3 tm=One-shot w=Sine",
        "Dub Techno|Sub Station|n=F#0 a=1 ck=Beater cl=0.22 clen=6 ct=2114 d=190 dc=2.39 dr=2.79 fi=0 h=12.19 hp=20 lp=4917 lv=4.82 mx=1 pa=18.56 pt=15.49 phold=2.62 pdc=21.62 ph=0 pu=0.34 r=60 s=0 sat=Tape sd=560 sn=0.07 sub=0.37 tm=One-shot w=Sine",
        "Dub Techno|Hazy Pulse|n=A0 a=1 ck=Noise cl=0.23 clen=6 ct=4500 d=202 dc=2.46 dr=2.64 fi=0 h=11.02 hp=20 lp=10143 lv=5.39 mx=1 pa=19.65 pt=13.99 phold=1.78 pdc=21.1 ph=0 pu=0.29 r=60 s=0 sat=Tape sd=390 sn=0.18 sub=0.36 tm=One-shot w=Sine",

        // ---------------- Trance
        "Trance|Uplifter|n=B0 a=0 ck=Beater cl=0.22 clen=5 ct=4500 d=222 dc=2.75 dr=0.29 fi=0 h=7.18 hp=20 lp=20000 lv=5.13 mx=1 pa=23.92 pt=10.56 phold=2.66 pdc=17.74 ph=0 pu=0.67 r=25 s=0 sat=Soft sd=269 sn=0.2 sub=0.2 tm=One-shot w=Sine",
        "Trance|Euro Punch|n=C1 a=0 ck=Snap cl=0.22 clen=5 ct=5000 d=184 dc=3 dr=2.83 fi=0 h=4 hp=20 lp=19662 lv=5.12 mx=1 pa=25.73 pt=10.49 phold=3.26 pdc=17.21 ph=0 pu=0.72 r=25 s=0 sat=Hard-Clip sd=289 sn=0.31 sub=0.38 tm=One-shot w=Sine",
        "Trance|Psy Knock|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3487 d=149 dc=2.91 dr=3 fi=0 h=4.78 hp=20 lp=16587 lv=5.47 mx=1 pa=24.95 pt=8.26 phold=2.5 pdc=17.58 ph=0 pu=0.73 r=25 s=0 sat=Soft sd=278 sn=0.31 sub=0.4 tm=One-shot w=Sine",
        "Trance|Anthem Kick|n=B0 a=0 ck=Beater cl=0.2 clen=5 ct=4500 d=240 dc=2.97 dr=3 fi=0 h=9.8 hp=20 lp=20000 lv=5.92 mx=1 pa=23.53 pt=10.82 phold=2.55 pdc=18.92 ph=0 pu=0.65 r=25 s=0 sat=Tube sd=266 sn=0.33 sub=0.17 tm=One-shot w=Sine",
        "Trance|Goa Thump|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=151 dc=3 dr=2.99 fi=0 h=4 hp=20 lp=16247 lv=5.51 mx=1 pa=25.78 pt=9.97 phold=3.55 pdc=17.47 ph=0 pu=0.73 r=25 s=0 sat=Soft sd=277 sn=0.28 sub=0.41 tm=One-shot w=Sine",
        "Trance|Hard Trance|n=B0 a=0 ck=Snap cl=0.22 clen=5 ct=4201 d=171 dc=3 dr=2.8 fi=0 h=4.66 hp=20 lp=19476 lv=5.75 mx=1 pa=24.93 pt=11.32 phold=2.01 pdc=17.18 ph=0 pu=0.73 r=25 s=0 sat=Overdrive sd=278 sn=0.29 sub=0.34 tm=One-shot w=Sine",

        // ---------------- Disco
        "Disco|Mirror Ball|n=C#1 a=0 ck=Beater cl=0.12 clen=10 ct=4500 d=205 dc=2.76 dr=2.78 fi=0 h=16.64 hp=20 lp=12483 lv=5.14 mx=1 pa=19.98 pt=12.03 phold=3.13 pdc=17.99 ph=0 pu=0.38 r=40 s=0 sat=Tape sd=264 sn=0.1 sub=0.16 tm=One-shot w=Triangle",
        "Disco|Philly Beater|n=C1 a=0 ck=Beater cl=0.18 clen=10 ct=4500 d=212 dc=2.73 dr=2.39 fi=0 h=14.33 hp=20 lp=12316 lv=5.14 mx=1 pa=20.14 pt=12.64 phold=3.56 pdc=18.13 ph=0 pu=0.36 r=40 s=0 sat=Tape sd=254 sn=0.02 sub=0.16 tm=One-shot w=Triangle",
        "Disco|Nu Disco|n=C#1 a=0 ck=Thump cl=0.19 clen=10 ct=3000 d=214 dc=2.59 dr=2.59 fi=0 h=10.12 hp=20 lp=10075 lv=6.46 mx=1 pa=22.53 pt=10.73 phold=1.81 pdc=18.32 ph=0 pu=0.43 r=40 s=0 sat=Tube sd=259 sn=0.28 sub=0.38 tm=One-shot w=Sine",
        "Disco|Roller Rink|n=C#1 a=0 ck=Beater cl=0.22 clen=10 ct=2537 d=184 dc=2.81 dr=2.77 fi=0 h=8.49 hp=20 lp=9887 lv=4.73 mx=1 pa=20.35 pt=11.74 phold=3.03 pdc=17.6 ph=0 pu=0.35 r=40 s=0 sat=Tape sd=295 sn=0.06 sub=0.24 tm=One-shot w=Warm",
        "Disco|Loft Kick|n=D1 a=0 ck=Noise cl=0.22 clen=10 ct=4500 d=129 dc=1.89 dr=2.8 fi=0 h=9.07 hp=20 lp=11246 lv=5.78 mx=1 pa=22.68 pt=11.48 phold=2.82 pdc=17.31 ph=0 pu=0.37 r=40 s=0 sat=Tape sd=273 sn=0.13 sub=0.32 tm=One-shot w=Triangle",
        "Disco|French Touch|n=C1 a=0 ck=Beater cl=0.22 clen=10 ct=4500 d=223 dc=2.7 dr=2.53 fi=0 h=8.58 hp=20 lp=16211 lv=4.89 mx=1 pa=21.07 pt=12.49 phold=2.9 pdc=17.54 ph=0 pu=0.34 r=40 s=0 sat=Hard-Clip sd=286 sn=0.14 sub=0.22 tm=One-shot w=Sine",

        // ---------------- Tech House
        "Tech House|Groove Machine|n=A#0 a=0 ck=Tick cl=0.2 clen=4 ct=3000 d=206 dc=2.67 dr=2.6 fi=0 h=8.87 hp=20 lp=13075 lv=5.3 mx=1 pa=24.1 pt=12.86 phold=2.53 pdc=18.37 ph=0 pu=0.58 r=35 s=0 sat=Soft sd=273 sn=0.3 sub=0.38 tm=One-shot w=Sine",
        "Tech House|Bouncy Low End|n=B0 a=0 ck=Thump cl=0.18 clen=4 ct=3213 d=150 dc=2.3 dr=2.87 fi=0 h=7.96 hp=20 lp=13063 lv=6.35 mx=1 pa=24.79 pt=9.96 phold=1.87 pdc=20.55 ph=0 pu=0.5 r=35 s=0 sat=Tube sd=343 sn=0.35 sub=0.4 tm=One-shot w=Sine",
        "Tech House|Rolling Tech|n=B0 a=0 ck=Noise cl=0.16 clen=4 ct=3749 d=213 dc=2.43 dr=2.18 fi=0 h=12.25 hp=20 lp=14437 lv=4.85 mx=1 pa=23.04 pt=11.93 phold=2.65 pdc=18.32 ph=0 pu=0.59 r=35 s=0 sat=Hard-Clip sd=257 sn=0.23 sub=0.4 tm=One-shot w=Sine",
        "Tech House|Ibiza Peak|n=B0 a=0 ck=Snap cl=0.22 clen=4 ct=4500 d=180 dc=2.57 dr=2.77 fi=0 h=4 hp=20 lp=19915 lv=5.38 mx=1 pa=24.25 pt=10.49 phold=2.4 pdc=18.96 ph=0 pu=0.62 r=35 s=0 sat=Soft sd=298 sn=0.29 sub=0.39 tm=One-shot w=Sine",
        "Tech House|Fat Tech|n=G#0 a=0 ck=Tick cl=0.19 clen=4 ct=3000 d=185 dc=2.75 dr=2.73 fi=0 h=7.3 hp=20 lp=14577 lv=4.64 mx=1 pa=23.64 pt=12.38 phold=2.51 pdc=19.71 ph=0 pu=0.59 r=35 s=0 sat=Tape sd=300 sn=0.16 sub=0.26 tm=One-shot w=Warm",
        "Tech House|Punchy Jack|n=A#0 a=0 ck=Beater cl=0.2 clen=4 ct=4500 d=224 dc=2.07 dr=1.48 fi=0 h=7.63 hp=20 lp=20000 lv=5.95 mx=1 pa=23.74 pt=11.82 phold=2.43 pdc=20.88 ph=0 pu=0.49 r=35 s=0 sat=Tube sd=252 sn=0.4 sub=0.19 tm=One-shot w=Sine",

        // ---------------- Techno
        "Techno|Detroit Steel|n=A#0 a=0 ck=Noise cl=0.19 clen=5 ct=4227 d=229 dc=2.66 dr=2.82 fi=0 h=11.69 hp=20 lp=12222 lv=6.19 mx=1 pa=26.54 pt=13.24 phold=3.07 pdc=23.61 ph=0 pu=0.67 r=45 s=0 sat=Tube sd=283 sn=0.37 sub=0.39 tm=One-shot w=Sine",
        "Techno|Warehouse Rumble|n=A0 a=0 ck=Thump cl=0.15 clen=5 ct=2600 d=129 dc=2.32 dr=2.84 fi=0 h=10.7 hp=20 lp=9755 lv=5.11 mx=1 pa=24.49 pt=12.74 phold=3.05 pdc=22.47 ph=0 pu=0.67 r=80 s=0.04 sat=Tape sd=304 sn=0.06 sub=0.33 tm=One-shot w=Sine",
        "Techno|Peak Time|n=B0 a=0 ck=Snap cl=0.21 clen=5 ct=4500 d=218 dc=2.5 dr=2.29 fi=0 h=5.82 hp=20 lp=14875 lv=4.92 mx=1 pa=24.28 pt=11.38 phold=2.28 pdc=22.08 ph=0 pu=0.65 r=45 s=0 sat=Hard-Clip sd=302 sn=0.28 sub=0.41 tm=One-shot w=Sine",
        "Techno|Industrial|n=A0 a=0 ck=Noise cl=0.18 clen=5 ct=2500 d=190 dc=2.86 dr=2.7 fi=0 h=14.93 hp=20 lp=8169 lv=4.83 mx=1 pa=24.08 pt=13.36 phold=2.98 pdc=23.39 ph=0 pu=0.67 r=45 s=0 sat=Overdrive sd=271 sn=0.05 sub=0.41 tm=One-shot w=Warm",
        "Techno|Hypnotic|n=A#0 a=0 ck=Tick cl=0.18 clen=5 ct=2800 d=172 dc=3 dr=2.82 fi=0 h=5.9 hp=20 lp=9910 lv=5.37 mx=1 pa=25.9 pt=10.7 phold=2.42 pdc=22.96 ph=0 pu=0.65 r=45 s=0 sat=Soft sd=338 sn=0.25 sub=0.39 tm=One-shot w=Sine",
        "Techno|Concrete|n=B0 a=0 ck=Beater cl=0.2 clen=5 ct=4500 d=231 dc=2.27 dr=2.86 fi=0 h=7.42 hp=20 lp=13585 lv=5.9 mx=1 pa=24.39 pt=10.85 phold=2.21 pdc=23.65 ph=0 pu=0.64 r=45 s=0 sat=Tube sd=309 sn=0.19 sub=0.22 tm=One-shot w=Sine",

        // ---------------- Melodic Techno
        "Melodic Techno|After Hours|n=A0 a=0.3 ck=Tick cl=0 clen=4 ct=2800 d=129 dc=2.25 dr=2.84 fi=0 h=10.6 hp=20 lp=9949 lv=5.19 mx=1 pa=23.33 pt=13.87 phold=2.91 pdc=20.81 ph=0 pu=0.56 r=50 s=0 sat=Tape sd=315 sn=0.19 sub=0.39 tm=One-shot w=Sine",
        "Melodic Techno|Cinematic|n=A#0 a=0.3 ck=Thump cl=0.12 clen=4 ct=2500 d=149 dc=3 dr=2.8 fi=0 h=8.35 hp=20 lp=6946 lv=5.47 mx=1 pa=24.36 pt=11.91 phold=2.69 pdc=20.75 ph=0 pu=0.59 r=50 s=0 sat=Soft sd=380 sn=0.28 sub=0.41 tm=One-shot w=Sine",
        "Melodic Techno|Arp Floor|n=B0 a=0.3 ck=Noise cl=0.15 clen=4 ct=4500 d=188 dc=2.36 dr=2.79 fi=0 h=8.15 hp=20 lp=9323 lv=6.19 mx=1 pa=24.21 pt=11.25 phold=1.97 pdc=22.27 ph=0 pu=0.55 r=50 s=0 sat=Tube sd=349 sn=0.26 sub=0.45 tm=One-shot w=Sine",
        "Melodic Techno|Dark Matter|n=G#0 a=0.3 ck=Beater cl=0.22 clen=4 ct=4500 d=228 dc=2.75 dr=2.77 fi=0 h=10.06 hp=20 lp=13485 lv=4.85 mx=1 pa=23.08 pt=15.36 phold=3.25 pdc=20.54 ph=0 pu=0.55 r=50 s=0 sat=Tape sd=276 sn=0.06 sub=0.23 tm=One-shot w=Sine",
        "Melodic Techno|Lumen|n=B0 a=0.3 ck=Tick cl=0.12 clen=4 ct=2598 d=148 dc=2.49 dr=2.73 fi=0 h=6.85 hp=20 lp=9028 lv=5.46 mx=1 pa=24.25 pt=11.44 phold=2.46 pdc=20.86 ph=0 pu=0.55 r=50 s=0 sat=Soft sd=353 sn=0.23 sub=0.43 tm=One-shot w=Sine",
        "Melodic Techno|Pulse Wave|n=A#0 a=0.3 ck=Beater cl=0.2 clen=4 ct=4500 d=229 dc=1.98 dr=2.44 fi=0 h=5.78 hp=20 lp=13303 lv=5.99 mx=1 pa=23.5 pt=12.31 phold=2.49 pdc=22.65 ph=0 pu=0.53 r=50 s=0 sat=Tube sd=244 sn=0.34 sub=0.26 tm=One-shot w=Sine",

        // ---------------- UK Garage
        "UK Garage|2-Step Knock|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=147 dc=2.84 dr=2.95 fi=0 h=4.62 hp=20 lp=14339 lv=5.54 mx=1 pa=25.25 pt=9.24 phold=1.84 pdc=16.7 ph=0 pu=0.65 r=30 s=0 sat=Soft sd=275 sn=0.32 sub=0.41 tm=One-shot w=Sine",
        "UK Garage|Speed Garage|n=B0 a=0 ck=Snap cl=0.14 clen=3 ct=4500 d=201 dc=2.74 dr=2.84 fi=0 h=8.45 hp=20 lp=14385 lv=6.15 mx=1 pa=24.72 pt=11.13 phold=1.64 pdc=17.68 ph=0 pu=0.65 r=30 s=0 sat=Tube sd=289 sn=0.34 sub=0.37 tm=One-shot w=Sine",
        "UK Garage|Shuffle Kick|n=C1 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=180 dc=2.32 dr=1.22 fi=0 h=5.1 hp=20 lp=17226 lv=5.56 mx=1 pa=22.48 pt=10.55 phold=2.8 pdc=17 ph=0 pu=0.51 r=30 s=0 sat=Tape sd=252 sn=0.29 sub=0.22 tm=One-shot w=Triangle",
        "UK Garage|Bass Weight|n=B0 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=151 dc=2.8 dr=2.94 fi=0 h=4.88 hp=20 lp=14376 lv=5.42 mx=1 pa=25 pt=9.82 phold=2.36 pdc=16.61 ph=0 pu=0.65 r=30 s=0 sat=Soft sd=315 sn=0.3 sub=0.37 tm=One-shot w=Sine",
        "UK Garage|Club Garage|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=144 dc=2.57 dr=2.91 fi=0 h=4.19 hp=20 lp=14326 lv=5.52 mx=1 pa=24.99 pt=10.09 phold=1.56 pdc=16.49 ph=0 pu=0.64 r=30 s=0 sat=Soft sd=278 sn=0.31 sub=0.39 tm=One-shot w=Sine",
        "UK Garage|Skippy|n=C1 a=0 ck=Tick cl=0.22 clen=2 ct=1879 d=233 dc=2.42 dr=2.29 fi=0 h=7.75 hp=20 lp=14782 lv=5.74 mx=1 pa=25.48 pt=10 phold=1.89 pdc=17.32 ph=0 pu=0.53 r=30 s=0 sat=Off sd=136 sn=0.34 sub=0.1 tm=One-shot w=Sine",

        // ---------------- Electro
        "Electro|808 Electro|n=A#0 a=0 ck=Tick cl=0.19 clen=3 ct=2800 d=248 dc=2.47 dr=2.53 fi=0 h=4.76 hp=20 lp=13218 lv=5.3 mx=1 pa=24.58 pt=12.38 phold=2.58 pdc=21.54 ph=0 pu=0.57 r=60 s=0 sat=Soft sd=405 sn=0.2 sub=0.46 tm=One-shot w=Sine",
        "Electro|Miami Boom|n=F#0 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=335 dc=2.59 dr=0.51 fi=0 h=6.9 hp=20 lp=19941 lv=4.7 mx=1 pa=21.91 pt=15.65 phold=2.68 pdc=22.32 ph=0 pu=0.57 r=200 s=0.1 sat=Soft sd=357 sn=0.1 sub=0.3 tm=One-shot w=Sine",
        "Electro|Robot Kick|n=A#0 a=0 ck=Snap cl=0.14 clen=3 ct=4500 d=279 dc=2.14 dr=3.75 fi=0 h=13.54 hp=20 lp=13551 lv=5.3 mx=0.3 pa=24.4 pt=11.37 phold=2.49 pdc=22.95 ph=0 pu=0.36 r=60 s=0 sat=Bitcrush sd=312 sn=0.25 sub=0.35 tm=One-shot w=Warm",
        "Electro|Breakdance|n=B0 a=0 ck=Tick cl=0.22 clen=3 ct=2988 d=263 dc=2.64 dr=2.55 fi=0 h=6.99 hp=20 lp=13326 lv=5.76 mx=1 pa=24.1 pt=11.24 phold=2.41 pdc=21.45 ph=0 pu=0.49 r=60 s=0 sat=Overdrive sd=283 sn=0.2 sub=0.5 tm=One-shot w=Sine",
        "Electro|Deep Sea|n=A#0 a=0 ck=Thump cl=0.12 clen=3 ct=2500 d=235 dc=2.56 dr=2.69 fi=0 h=11.06 hp=20 lp=8485 lv=5.14 mx=1 pa=22.94 pt=13.82 phold=2.94 pdc=21.22 ph=0 pu=0.58 r=60 s=0 sat=Tape sd=412 sn=0.14 sub=0.4 tm=One-shot w=Sine",
        "Electro|Electro Punch|n=A#0 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=254 dc=2.36 dr=2.17 fi=0 h=8.64 hp=20 lp=16537 lv=4.84 mx=1 pa=23.29 pt=12.62 phold=2.8 pdc=21.95 ph=0 pu=0.48 r=60 s=0 sat=Hard-Clip sd=339 sn=0.07 sub=0.51 tm=One-shot w=Sine",

        // ---------------- Drum & Bass
        "Drum & Bass|Liquid Punch|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3312 d=150 dc=3 dr=3.01 fi=0 h=5.02 hp=20 lp=15482 lv=5.52 mx=1 pa=24.99 pt=8.2 phold=2.5 pdc=15.74 ph=0 pu=0.64 r=25 s=0 sat=Soft sd=269 sn=0.32 sub=0.41 tm=One-shot w=Sine",
        "Drum & Bass|Neuro Kick|n=C1 a=0 ck=Snap cl=0.22 clen=3 ct=5000 d=157 dc=2.86 dr=3.06 fi=0 h=5.1 hp=20 lp=19976 lv=5.12 mx=1 pa=25.24 pt=9.93 phold=3.64 pdc=15.39 ph=0 pu=0.64 r=25 s=0 sat=Hard-Clip sd=293 sn=0.31 sub=0.38 tm=One-shot w=Sine",
        "Drum & Bass|Jungle Boom|n=B0 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=194 dc=2.61 dr=2.93 fi=0 h=5.76 hp=20 lp=14629 lv=5.45 mx=1 pa=22.9 pt=10.71 phold=3.13 pdc=15.43 ph=0 pu=0.6 r=25 s=0 sat=Tape sd=247 sn=0.32 sub=0.18 tm=One-shot w=Triangle",
        "Drum & Bass|Roller|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3548 d=162 dc=2.8 dr=3.1 fi=0 h=7.69 hp=20 lp=14811 lv=6.2 mx=1 pa=25.25 pt=10.69 phold=3.28 pdc=17.55 ph=0 pu=0.65 r=25 s=0 sat=Tube sd=276 sn=0.34 sub=0.42 tm=One-shot w=Sine",
        "Drum & Bass|Halftime Weight|n=C1 a=0 ck=Snap cl=0.22 clen=3 ct=4500 d=159 dc=3 dr=2.93 fi=0 h=4 hp=20 lp=19887 lv=5.5 mx=1 pa=24.93 pt=11.08 phold=3.19 pdc=15.5 ph=0 pu=0.64 r=25 s=0 sat=Soft sd=306 sn=0.29 sub=0.36 tm=One-shot w=Sine",
        "Drum & Bass|Break Kick|n=C#1 a=0 ck=Noise cl=0.22 clen=8 ct=4500 d=165 dc=3 dr=2.98 fi=0 h=5.22 hp=20 lp=13458 lv=5.64 mx=1 pa=22.71 pt=9.1 phold=2.5 pdc=16 ph=0 pu=0.55 r=25 s=0 sat=Tape sd=243 sn=0.27 sub=0.37 tm=One-shot w=Triangle",
    };
    count = (int) (sizeof(lines) / sizeof(lines[0]));
    return lines;
}

struct KickPreset
{
    std::string genre;
    std::string name;
    KickSettings settings;
    bool user = false;
};

// note name as Logic writes it ("F0" = 43.65 Hz, "F#0", "Bb0", "C-1") or a plain MIDI number
inline int parseNote(const std::string& s)
{
    if (s.empty()) return -1;
    if (std::isdigit((unsigned char) s[0])) return std::atoi(s.c_str());
    static const int base[] = { 9, 11, 0, 2, 4, 5, 7 };   // A B C D E F G
    const char c = (char) std::toupper((unsigned char) s[0]);
    if (c < 'A' || c > 'G') return -1;
    int pc = base[c - 'A'];
    size_t i = 1;
    if (i < s.size() && s[i] == '#') { ++pc; ++i; }
    else if (i < s.size() && s[i] == 'b') { --pc; ++i; }
    if (i >= s.size()) return -1;
    const int oct = std::atoi(s.c_str() + i);
    return (oct + 2) * 12 + pc;   // Logic octave numbers: C3 = 60
}

inline const std::map<std::string, int>& keyAliases()
{
    static const std::map<std::string, int> m {
        { "n", pNote }, { "fi", pFine }, { "fm", pFollowMidi }, { "pa", pPitchAmt }, { "pt", pPitchTime },
        { "phold", pPitchHold }, { "sn", pSnap }, { "w", pWave }, { "ph", pPhase }, { "sub", pSubLevel },
        { "sd", pSubDecay }, { "pu", pPunch }, { "pdc", pPunchDecay }, { "a", pAttack }, { "h", pHold }, { "d", pDecay }, { "dc", pDecayCurve },
        { "s", pSustain }, { "r", pRelease }, { "tm", pTrigMode }, { "ck", pClickType }, { "cl", pClickLevel },
        { "ct", pClickTone }, { "clen", pClickLength }, { "sat", pSatType }, { "dr", pDrive }, { "mx", pSatMix },
        { "lp", pLowpass }, { "hp", pHighpass }, { "vel", pVelSens }, { "lv", pLevel }
    };
    return m;
}

// Parses "key=value ..." onto `k`. Returns the number of keys it did not understand (0 when the line is clean).
inline int parseSettings(const std::string& text, KickSettings& k)
{
    int bad = 0;
    std::istringstream ss(text);
    std::string tok;
    while (ss >> tok)
    {
        const auto eq = tok.find('=');
        if (eq == std::string::npos) { ++bad; continue; }
        const std::string key = tok.substr(0, eq);
        std::string val = tok.substr(eq + 1);
        int p = -1;
        auto it = keyAliases().find(key);
        if (it != keyAliases().end()) p = it->second; else p = findParam(key);
        if (p < 0) { ++bad; continue; }
        const auto& spec = specs()[(size_t) p];
        if (p == pNote)
        {
            const int n = parseNote(val);
            if (n < 0) { ++bad; continue; }
            k.set(p, (float) n);
        }
        else if (spec.type == PType::Choice)
        {
            int idx = -1;
            for (size_t c = 0; c < spec.choices.size(); ++c) if (spec.choices[c] == val) idx = (int) c;
            if (idx < 0)
            {
                std::string spaced = val;   // "Hard-Clip" -> "Hard Clip"
                for (auto& ch : spaced) if (ch == '-') ch = ' ';
                for (size_t c = 0; c < spec.choices.size(); ++c) if (spec.choices[c] == spaced) idx = (int) c;
            }
            if (idx < 0 && ! val.empty() && std::isdigit((unsigned char) val[0])) idx = std::atoi(val.c_str());
            if (idx < 0) { ++bad; continue; }
            k.set(p, (float) idx);
        }
        else k.set(p, (float) std::atof(val.c_str()));
    }
    return bad;
}

// Writes every parameter as "id=value" (full ids, for user presets on disk).
inline std::string serialise(const KickSettings& k)
{
    std::ostringstream ss;
    for (int p = 0; p < NumParams; ++p)
    {
        if (p) ss << ' ';
        ss << specs()[(size_t) p].id << '=' << k[p];
    }
    return ss.str();
}

inline const std::vector<KickPreset>& factoryPresets()
{
    static const std::vector<KickPreset> presets = []
    {
        std::vector<KickPreset> out;
        int n = 0;
        const char* const* lines = factoryLines(n);
        for (int i = 0; i < n; ++i)
        {
            const std::string line = lines[i];
            const auto a = line.find('|');
            const auto b = line.find('|', a + 1);
            KickPreset pr;
            pr.genre = line.substr(0, a);
            pr.name = line.substr(a + 1, b - a - 1);
            parseSettings(line.substr(b + 1), pr.settings);
            out.push_back(pr);
        }
        return out;
    }();
    return presets;
}

} // namespace kg
