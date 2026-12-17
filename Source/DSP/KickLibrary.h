#pragma once
// The factory library: hand-designed kicks grouped by genre, written as readable text lines.
//
//   "Genre|Name|key=value key=value ..."
//
// Keys (short forms of the parameter ids):
//   n note (note name like F1, or a MIDI number)   fi fine     fm followMidi
//   pa pitchAmt  pt pitchTime  pc pitchCurve  sn snap
//   w wave (Sine Triangle Warm Hard)  ph phase  pu punch  pdc punchDecay  sub subLevel  sd subDecay
//   a attack  h hold  d decay  dc decayCurve  s sustain  r release  tm trigMode (One-shot Gate)
//   ck clickType (Off Noise Tick Beater Snap Thump)  cl clickLevel  ct clickTone  clen clickLength
//   sat satType (Off Soft Tube Tape Hard-Clip Fold Overdrive Bitcrush)  dr drive  mx satMix
//   lp lowpass  hp highpass  vel velSens  lv level
// Any key left out keeps the parameter's default. Names with spaces use '-' in place of the space (Hard-Clip).
// Notes use Logic's octave numbers (middle C = C3): F0 = 43.65 Hz, A0 = 55 Hz, C1 = 65.4 Hz.
//
// How these kicks are designed (v1.3, after three listening rounds):
//   The kicks are fitted to real reference kicks. 26 commercial-style kick samples (909s, club house kicks, distorted
//   techno kicks, a Linn kick) were measured with tests/analyse_wav.cpp: on average their energy sits
//   <60 Hz -6.5 dB, 60-120 Hz -4.4 dB, 120-300 Hz -5.6 dB, 300 Hz-2 kHz -14.6 dB, >2 kHz -28.7 dB (share of the total),
//   they fall 20 dB in ~200 ms and peak at 0 dBFS. Every kick below started from its hand design and was then fitted
//   (pitch sweep, punch, sub, hold, decay, click, drive, low-pass, note) to that balance (house/techno), a slightly
//   shorter one (minimal, trance, garage, drum & bass), a brighter one (disco) or a darker, longer one (dub, electro).
//   Notes sit at G0..C#1 (49-69 Hz). LEVEL makes every kick peak at -1 dBFS.
//   Click stays a little darker than the references (less fizz), drive stays at 0-4 dB (6 for acid techno).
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
        "Deep House|Velvet Floor|n=A#0 a=0.5 ck=Beater cl=0.22 clen=6 ct=4500 d=235 dc=2 dr=3.75 fi=0 h=42.1 hp=28 lp=13458 lv=3.79 mx=1 pa=28.5 pc=1.58 pdc=60 ph=0 pt=98.8 pu=0.406 r=40 s=0 sat=Tape sd=325 sn=0.174 sub=0.238 tm=One-shot w=Sine",
        "Deep House|Basement Warmth|n=A0 a=0.5 ck=Thump cl=0.136 clen=6 ct=2600 d=235 dc=2.1 dr=3.88 fi=0 h=25.8 hp=28 lp=9000 lv=4.07 mx=1 pa=30.1 pc=1.72 pdc=60 ph=0 pt=98.8 pu=0.5 r=40 s=0 sat=Tube sd=325 sn=0.118 sub=0.5 tm=One-shot w=Warm",
        "Deep House|Late Night Round|n=G#0 a=0.5 ck=Noise cl=0.22 clen=6 ct=4500 d=271 dc=2.7 dr=1.5 fi=0 h=5 hp=28 lp=13458 lv=6.36 mx=1 pa=25.2 pc=1.34 pdc=60 ph=0 pt=65 pu=0.174 r=40 s=0 sat=Off sd=375 sn=0.268 sub=0 tm=One-shot w=Sine",
        "Deep House|Chicago Deep|n=B0 a=0.5 ck=Tick cl=0.206 clen=6 ct=2500 d=240 dc=2.1 dr=4 fi=0 h=38 hp=28 lp=11000 lv=3.22 mx=1 pa=36 pc=2.88 pdc=60 ph=0 pt=96.1 pu=0.63 r=40 s=0 sat=Tape sd=320 sn=0.174 sub=0.5 tm=One-shot w=Triangle",
        "Deep House|Soft Pillow|n=A0 a=1.5 ck=Beater cl=0.215 clen=6 ct=3923 d=280 dc=1.7 dr=1.5 fi=0 h=5 hp=28 lp=9922 lv=5.07 mx=1 pa=26.5 pc=3.16 pdc=60 ph=0 pt=131 pu=0.312 r=40 s=0 sat=Off sd=350 sn=0.143 sub=0.05 tm=One-shot w=Sine",
        "Deep House|Sunday Groove|n=A0 a=0.5 ck=Beater cl=0.22 clen=6 ct=4500 d=240 dc=1.9 dr=0.5 fi=0 h=21.8 hp=28 lp=13458 lv=6.02 mx=1 pa=28.5 pc=2.59 pdc=60 ph=0 pt=114 pu=0 r=40 s=0 sat=Tube sd=320 sn=0.249 sub=0 tm=One-shot w=Sine",

        // ---------------- Progressive House
        "Progressive House|Arena Punch|n=B0 a=0 ck=Tick cl=0.22 clen=4 ct=3200 d=160 dc=2.3 dr=3.88 fi=0 h=5 hp=30 lp=15482 lv=2.3 mx=1 pa=36 pc=2.59 pdc=60 ph=0 pt=32.9 pu=0.7 r=30 s=0 sat=Soft sd=300 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Progressive House|Big Room Lite|n=B0 a=0 ck=Snap cl=0.178 clen=4 ct=4500 d=217 dc=2.2 dr=3.75 fi=0 h=5 hp=30 lp=15482 lv=2.32 mx=1 pa=36 pc=2.73 pdc=60 ph=0 pt=50 pu=0.5 r=30 s=0 sat=Hard-Clip sd=300 sn=0.3 sub=0.331 tm=One-shot w=Sine",
        "Progressive House|Melodic Drive|n=C1 a=0 ck=Tick cl=0.181 clen=4 ct=3200 d=204 dc=2.4 dr=3.88 fi=0 h=5 hp=30 lp=14000 lv=2.67 mx=1 pa=36 pc=2.16 pdc=60 ph=0 pt=36.2 pu=0.5 r=30 s=0 sat=Soft sd=312 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Progressive House|Sunrise Kick|n=B0 a=0 ck=Noise cl=0.123 clen=4 ct=3662 d=240 dc=2.1 dr=3.88 fi=0 h=29.9 hp=30 lp=14000 lv=4.48 mx=1 pa=36 pc=2.59 pdc=60 ph=0 pt=78.7 pu=0.5 r=30 s=0 sat=Tube sd=300 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Progressive House|Festival Tight|n=B0 a=0 ck=Beater cl=0.22 clen=4 ct=4500 d=240 dc=1.9 dr=3.75 fi=0 h=13.6 hp=30 lp=17120 lv=2.84 mx=1 pa=32.8 pc=2.69 pdc=60 ph=0 pt=34.8 pu=0.7 r=30 s=0 sat=Soft sd=300 sn=0.256 sub=0.0188 tm=One-shot w=Sine",
        "Progressive House|Deep Prog|n=A0 a=0 ck=Tick cl=0.22 clen=4 ct=2988 d=250 dc=2.2 dr=3.88 fi=0 h=21.8 hp=30 lp=15482 lv=3.36 mx=1 pa=30.5 pc=1.72 pdc=60 ph=0 pt=105 pu=0.5 r=30 s=0 sat=Tape sd=320 sn=0.131 sub=0.5 tm=One-shot w=Sine",

        // ---------------- Acid House
        "Acid House|909 Classic|n=C1 a=0 ck=Noise cl=0.165 clen=7 ct=2280 d=240 dc=2.5 dr=3.88 fi=0 h=9.56 hp=30 lp=11000 lv=4.25 mx=1 pa=36 pc=1.87 pdc=60 ph=0 pt=39.1 pu=0.5 r=40 s=0 sat=Tube sd=300 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Acid House|Warehouse 88|n=B0 a=0 ck=Noise cl=0.22 clen=7 ct=4500 d=260 dc=2.1 dr=4 fi=0 h=21.8 hp=30 lp=11006 lv=3.43 mx=1 pa=30.5 pc=1.72 pdc=60 ph=0 pt=78.7 pu=0.5 r=40 s=0 sat=Overdrive sd=325 sn=0.289 sub=0.5 tm=One-shot w=Sine",
        "Acid House|Jack Kick|n=B0 a=0 ck=Snap cl=0.15 clen=7 ct=4201 d=217 dc=2.1 dr=4 fi=0 h=29.9 hp=30 lp=12164 lv=4.46 mx=1 pa=36 pc=2.3 pdc=60 ph=0 pt=69.9 pu=0.5 r=40 s=0 sat=Tube sd=300 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Acid House|Future Thump|n=A#0 a=0 ck=Thump cl=0.166 clen=7 ct=2800 d=270 dc=2.4 dr=3.88 fi=0 h=17.7 hp=30 lp=8847 lv=1.8 mx=1 pa=28.9 pc=2.16 pdc=60 ph=0 pt=90.4 pu=0.7 r=40 s=0 sat=Tape sd=338 sn=0.075 sub=0.425 tm=One-shot w=Warm",
        "Acid House|Squelch Partner|n=B0 a=0 ck=Noise cl=0.22 clen=7 ct=4500 d=240 dc=2.4 dr=4 fi=0 h=17.7 hp=30 lp=12164 lv=2.83 mx=1 pa=36 pc=3.16 pdc=60 ph=0 pt=78.7 pu=0.5 r=40 s=0 sat=Soft sd=300 sn=0.251 sub=0.5 tm=One-shot w=Sine",
        "Acid House|Rave Tape|n=B0 a=0 ck=Noise cl=0.22 clen=7 ct=3524 d=240 dc=2.2 dr=3.75 fi=0 h=25.8 hp=30 lp=9952 lv=2.66 mx=1 pa=36 pc=2.73 pdc=60 ph=0 pt=78.7 pu=0.53 r=40 s=0 sat=Tape sd=300 sn=0.232 sub=0.5 tm=One-shot w=Sine",

        // ---------------- Acid Techno
        "Acid Techno|Stomp 303|n=A#0 a=0 ck=Noise cl=0.206 clen=6 ct=3948 d=196 dc=2.2 dr=6 fi=0 h=29.9 hp=32 lp=11058 lv=3.17 mx=1 pa=32.5 pc=1.87 pdc=60 ph=0 pt=78.7 pu=0.5 r=40 s=0 sat=Overdrive sd=300 sn=0.225 sub=0.5 tm=One-shot w=Sine",
        "Acid Techno|Hard Floor|n=B0 a=0 ck=Snap cl=0.205 clen=6 ct=3442 d=240 dc=2.5 dr=6 fi=0 h=17.7 hp=32 lp=14953 lv=1.61 mx=1 pa=29.6 pc=1.73 pdc=60 ph=0 pt=69.9 pu=0.5 r=40 s=0 sat=Hard-Clip sd=300 sn=0.075 sub=0.5 tm=One-shot w=Sine",
        "Acid Techno|Rusty Pipe|n=A0 a=0 ck=Beater cl=0.189 clen=6 ct=2678 d=260 dc=2.6 dr=5.5 fi=0 h=13.6 hp=32 lp=8000 lv=3.76 mx=1 pa=30.9 pc=2.16 pdc=60 ph=0 pt=78.7 pu=0.56 r=40 s=0 sat=Tube sd=325 sn=0.0938 sub=0.175 tm=One-shot w=Warm",
        "Acid Techno|Squat Party|n=B0 a=0 ck=Noise cl=0.22 clen=6 ct=3213 d=240 dc=2.2 dr=6 fi=0 h=21.8 hp=32 lp=10000 lv=4.38 mx=1 pa=32.5 pc=1.72 pdc=60 ph=0 pt=66.4 pu=0.52 r=40 s=0 sat=Tube sd=300 sn=0.131 sub=0.5 tm=One-shot w=Sine",
        "Acid Techno|Distort Daddy|n=A#0 a=0 ck=Thump cl=0.18 clen=6 ct=3000 d=187 dc=2.5 dr=6 fi=0 h=21.8 hp=32 lp=8847 lv=2.77 mx=1 pa=32.5 pc=2.59 pdc=60 ph=0 pt=78.7 pu=0.7 r=40 s=0 sat=Overdrive sd=350 sn=0.263 sub=0.5 tm=One-shot w=Sine",
        "Acid Techno|Crushed Acid|n=C1 a=0 ck=Tick cl=0.22 clen=6 ct=1855 d=240 dc=2.3 dr=6 fi=0 h=5 hp=32 lp=20000 lv=4.25 mx=0.35 pa=36 pc=3.02 pdc=60 ph=0 pt=19.5 pu=0.469 r=40 s=0 sat=Bitcrush sd=300 sn=0.3 sub=0.05 tm=One-shot w=Sine",

        // ---------------- Minimal Techno
        "Minimal Techno|Micro Click|n=B0 a=0 ck=Tick cl=0.22 clen=3 ct=2021 d=147 dc=3 dr=0 fi=0 h=5 hp=35 lp=16355 lv=6.39 mx=1 pa=28.5 pc=2.11 pdc=60 ph=0 pt=26.5 pu=0 r=25 s=0 sat=Off sd=216 sn=0.3 sub=0 tm=One-shot w=Sine",
        "Minimal Techno|Dry Pulse|n=A0 a=0 ck=Tick cl=0.22 clen=3 ct=1987 d=181 dc=3 dr=0 fi=0 h=5 hp=35 lp=16355 lv=6.33 mx=1 pa=28.5 pc=3.12 pdc=60 ph=0 pt=69.9 pu=0.0312 r=25 s=0 sat=Off sd=240 sn=0.3 sub=0 tm=One-shot w=Sine",
        "Minimal Techno|Plastic Kick|n=B0 a=0 ck=Snap cl=0.22 clen=3 ct=2695 d=118 dc=3 dr=3.75 fi=0 h=5 hp=35 lp=20000 lv=6.57 mx=1 pa=28.5 pc=1.97 pdc=60 ph=0 pt=26.5 pu=0 r=25 s=0 sat=Soft sd=200 sn=0.0938 sub=0 tm=One-shot w=Triangle",
        "Minimal Techno|Berlin Minimal|n=B0 a=0 ck=Noise cl=0.134 clen=3 ct=4500 d=155 dc=2.9 dr=3.75 fi=0 h=9.06 hp=35 lp=12164 lv=2.89 mx=1 pa=35 pc=1.83 pdc=60 ph=0 pt=40 pu=0.5 r=25 s=0 sat=Tape sd=252 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Minimal Techno|Tick Tock|n=C1 a=0 ck=Tick cl=0.25 clen=2 ct=2013 d=100 dc=3 dr=0 fi=0 h=5 hp=35 lp=14376 lv=6.73 mx=1 pa=36 pc=3.26 pdc=60 ph=0 pt=15 pu=0.28 r=25 s=0 sat=Off sd=200 sn=0.3 sub=0 tm=One-shot w=Sine",
        "Minimal Techno|Rubber Floor|n=A#0 a=0 ck=Thump cl=0.15 clen=3 ct=3923 d=210 dc=3 dr=3.88 fi=0 h=5 hp=35 lp=13000 lv=4.68 mx=1 pa=30.1 pc=1.83 pdc=60 ph=0 pt=61.2 pu=0.125 r=25 s=0 sat=Tube sd=252 sn=0.262 sub=0.407 tm=One-shot w=Warm",

        // ---------------- Dub Techno
        "Dub Techno|Deep Channel|n=G0 a=1 ck=Beater cl=0.188 clen=6 ct=2718 d=340 dc=2.1 dr=2.75 fi=0 h=33.9 hp=26 lp=5981 lv=3.66 mx=1 pa=20 pc=1.2 pdc=60 ph=0 pt=122 pu=0.285 r=60 s=0 sat=Tape sd=500 sn=0.0375 sub=0.375 tm=One-shot w=Sine",
        "Dub Techno|Echo Chamber|n=G0 a=1 ck=Thump cl=0.147 clen=6 ct=2895 d=311 dc=2.3 dr=2.75 fi=0 h=46.1 hp=26 lp=5409 lv=3.04 mx=1 pa=26.5 pc=1.72 pdc=60 ph=0 pt=122 pu=0.5 r=60 s=0 sat=Tape sd=600 sn=0 sub=0.425 tm=One-shot w=Sine",
        "Dub Techno|Fog Kick|n=G#0 a=1 ck=Noise cl=0.108 clen=6 ct=1721 d=320 dc=2.1 dr=2.75 fi=0 h=46.1 hp=26 lp=5529 lv=3.06 mx=1 pa=26.5 pc=1.44 pdc=60 ph=0 pt=70 pu=0.438 r=60 s=0 sat=Tube sd=500 sn=0 sub=0.456 tm=One-shot w=Warm",
        "Dub Techno|Chord Bed|n=G0 a=1 ck=Beater cl=0.201 clen=6 ct=2212 d=400 dc=2.5 dr=2.25 fi=0 h=21.8 hp=24 lp=5981 lv=4.56 mx=1 pa=24.5 pc=2.88 pdc=60 ph=0 pt=140 pu=0.265 r=60 s=0 sat=Soft sd=650 sn=0.181 sub=0.113 tm=One-shot w=Sine",
        "Dub Techno|Sub Station|n=F#0 a=1 ck=Beater cl=0.22 clen=6 ct=2114 d=241 dc=2.1 dr=3 fi=0 h=33.9 hp=26 lp=4423 lv=3.11 mx=1 pa=21.2 pc=1.44 pdc=60 ph=0 pt=122 pu=0.5 r=60 s=0 sat=Tape sd=700 sn=0 sub=0.35 tm=One-shot w=Sine",
        "Dub Techno|Hazy Pulse|n=A0 a=1 ck=Noise cl=0.22 clen=6 ct=4500 d=271 dc=2.1 dr=2.88 fi=0 h=33.9 hp=26 lp=10057 lv=3.47 mx=1 pa=28.5 pc=3.31 pdc=60 ph=0 pt=91.2 pu=0.291 r=60 s=0 sat=Tape sd=500 sn=0.162 sub=0.238 tm=One-shot w=Sine",

        // ---------------- Trance
        "Trance|Uplifter|n=B0 a=0 ck=Beater cl=0.22 clen=5 ct=4500 d=210 dc=2.8 dr=0.25 fi=0 h=9.88 hp=34 lp=18086 lv=4.79 mx=1 pa=29.5 pc=2.01 pdc=60 ph=0 pt=40 pu=0.344 r=25 s=0 sat=Soft sd=252 sn=0.162 sub=0 tm=One-shot w=Sine",
        "Trance|Euro Punch|n=C1 a=0 ck=Snap cl=0.22 clen=5 ct=5000 d=190 dc=3 dr=3.88 fi=0 h=5 hp=34 lp=20000 lv=2.17 mx=1 pa=36 pc=2.73 pdc=60 ph=0 pt=34.8 pu=0.5 r=25 s=0 sat=Hard-Clip sd=252 sn=0.3 sub=0.439 tm=One-shot w=Sine",
        "Trance|Psy Knock|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3487 d=114 dc=2.9 dr=3.75 fi=0 h=5 hp=40 lp=16587 lv=3.04 mx=1 pa=36 pc=2.17 pdc=60 ph=0 pt=22.7 pu=0.5 r=25 s=0 sat=Soft sd=250 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Trance|Anthem Kick|n=B0 a=0 ck=Beater cl=0.22 clen=5 ct=4500 d=230 dc=3 dr=3.62 fi=0 h=18 hp=34 lp=20000 lv=6.26 mx=1 pa=29.5 pc=1.72 pdc=60 ph=0 pt=45 pu=0.257 r=25 s=0 sat=Tube sd=276 sn=0.3 sub=0 tm=One-shot w=Sine",
        "Trance|Goa Thump|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=131 dc=3 dr=3.75 fi=0 h=5 hp=42 lp=16355 lv=3.01 mx=1 pa=36 pc=2.44 pdc=60 ph=0 pt=26.1 pu=0.5 r=25 s=0 sat=Soft sd=250 sn=0.294 sub=0.5 tm=One-shot w=Sine",
        "Trance|Hard Trance|n=B0 a=0 ck=Snap cl=0.22 clen=5 ct=4201 d=196 dc=3 dr=4 fi=0 h=11.9 hp=34 lp=20000 lv=3.24 mx=1 pa=36 pc=3.02 pdc=60 ph=0 pt=69.9 pu=0.5 r=25 s=0 sat=Overdrive sd=288 sn=0.3 sub=0.5 tm=One-shot w=Sine",

        // ---------------- Disco
        "Disco|Mirror Ball|n=C#1 a=0 ck=Beater cl=0.14 clen=10 ct=4500 d=240 dc=2.5 dr=2.88 fi=0 h=46.1 hp=40 lp=11963 lv=3.93 mx=1 pa=25 pc=1.72 pdc=60 ph=0 pt=61.2 pu=0.5 r=40 s=0 sat=Tape sd=300 sn=0.075 sub=0.05 tm=One-shot w=Triangle",
        "Disco|Philly Beater|n=C1 a=0 ck=Beater cl=0.22 clen=10 ct=4500 d=240 dc=2.5 dr=2.5 fi=0 h=38 hp=40 lp=11575 lv=4.14 mx=1 pa=24.6 pc=1.72 pdc=60 ph=0 pt=61.2 pu=0.5 r=40 s=0 sat=Tape sd=300 sn=0 sub=0 tm=One-shot w=Triangle",
        "Disco|Nu Disco|n=C#1 a=0 ck=Thump cl=0.179 clen=10 ct=3000 d=240 dc=2.4 dr=3.75 fi=0 h=25.8 hp=32 lp=10000 lv=4.46 mx=1 pa=36 pc=1.72 pdc=60 ph=0 pt=59.5 pu=0.66 r=40 s=0 sat=Tube sd=300 sn=0.256 sub=0.5 tm=One-shot w=Sine",
        "Disco|Roller Rink|n=C#1 a=0 ck=Beater cl=0.22 clen=10 ct=2537 d=240 dc=2.4 dr=3.88 fi=0 h=25.8 hp=40 lp=9720 lv=1.85 mx=1 pa=27 pc=1.58 pdc=60 ph=0 pt=61.2 pu=0.5 r=40 s=0 sat=Tape sd=300 sn=0.05 sub=0.05 tm=One-shot w=Warm",
        "Disco|Loft Kick|n=D1 a=0 ck=Noise cl=0.22 clen=10 ct=4500 d=160 dc=1.5 dr=4 fi=0 h=25.8 hp=40 lp=11006 lv=3.1 mx=1 pa=34.8 pc=1.34 pdc=60 ph=0 pt=45.6 pu=0.5 r=40 s=0 sat=Tape sd=300 sn=0.125 sub=0.456 tm=One-shot w=Triangle",
        "Disco|French Touch|n=C1 a=0 ck=Beater cl=0.22 clen=10 ct=4500 d=240 dc=2.5 dr=4 fi=0 h=21.8 hp=32 lp=14882 lv=2.84 mx=1 pa=28.5 pc=2.59 pdc=60 ph=0 pt=78.7 pu=0.446 r=40 s=0 sat=Hard-Clip sd=300 sn=0.113 sub=0 tm=One-shot w=Sine",

        // ---------------- Tech House
        "Tech House|Groove Machine|n=A#0 a=0 ck=Tick cl=0.201 clen=4 ct=3000 d=240 dc=2.4 dr=4 fi=0 h=25.8 hp=30 lp=13000 lv=2.95 mx=1 pa=36 pc=2.59 pdc=60 ph=0 pt=87.4 pu=0.469 r=35 s=0 sat=Soft sd=300 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Tech House|Bouncy Low End|n=B0 a=0 ck=Thump cl=0.164 clen=4 ct=3213 d=100 dc=2.3 dr=3.88 fi=0 h=9.06 hp=30 lp=13000 lv=5.63 mx=1 pa=36 pc=1.77 pdc=60 ph=0 pt=32.9 pu=0.243 r=35 s=0 sat=Tube sd=340 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Tech House|Rolling Tech|n=B0 a=0 ck=Noise cl=0.164 clen=4 ct=3749 d=240 dc=2.2 dr=3.75 fi=0 h=33.9 hp=30 lp=14376 lv=2.16 mx=1 pa=31.1 pc=1.87 pdc=60 ph=0 pt=78.7 pu=0.5 r=35 s=0 sat=Hard-Clip sd=300 sn=0.225 sub=0.5 tm=One-shot w=Sine",
        "Tech House|Ibiza Peak|n=B0 a=0 ck=Snap cl=0.22 clen=4 ct=4500 d=196 dc=2.4 dr=4 fi=0 h=5 hp=30 lp=20000 lv=2.65 mx=1 pa=36 pc=2.3 pdc=60 ph=0 pt=43.5 pu=0.59 r=35 s=0 sat=Soft sd=300 sn=0.293 sub=0.5 tm=One-shot w=Sine",
        "Tech House|Fat Tech|n=G#0 a=0 ck=Tick cl=0.188 clen=4 ct=3000 d=250 dc=2.3 dr=3.75 fi=0 h=21.8 hp=30 lp=14376 lv=2.25 mx=1 pa=30.5 pc=1.72 pdc=60 ph=0 pt=87.4 pu=0.5 r=35 s=0 sat=Tape sd=340 sn=0.12 sub=0.238 tm=One-shot w=Warm",
        "Tech House|Punchy Jack|n=A#0 a=0 ck=Beater cl=0.22 clen=4 ct=4500 d=240 dc=1.9 dr=1.5 fi=0 h=9.56 hp=32 lp=20000 lv=6.61 mx=1 pa=28.9 pc=2.01 pdc=60 ph=0 pt=69.9 pu=0.155 r=35 s=0 sat=Tube sd=300 sn=0.262 sub=0 tm=One-shot w=Sine",

        // ---------------- Techno
        "Techno|Detroit Steel|n=A#0 a=0 ck=Noise cl=0.191 clen=5 ct=4227 d=250 dc=2.5 dr=3.75 fi=0 h=29.9 hp=30 lp=12164 lv=4.58 mx=1 pa=36 pc=2.59 pdc=60 ph=0 pt=87.4 pu=0.5 r=45 s=0 sat=Tube sd=320 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Techno|Warehouse Rumble|n=A0 a=0 ck=Thump cl=0.15 clen=5 ct=2600 d=148 dc=2.1 dr=4 fi=0 h=29.9 hp=30 lp=9783 lv=3.02 mx=1 pa=30.9 pc=1.58 pdc=60 ph=0 pt=87.4 pu=0.56 r=80 s=0.04 sat=Tape sd=380 sn=0.0825 sub=0.5 tm=One-shot w=Sine",
        "Techno|Peak Time|n=B0 a=0 ck=Snap cl=0.205 clen=5 ct=4500 d=240 dc=2.3 dr=3.75 fi=0 h=13.6 hp=30 lp=14875 lv=2.23 mx=1 pa=31.2 pc=2.88 pdc=60 ph=0 pt=87.4 pu=0.51 r=45 s=0 sat=Hard-Clip sd=320 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Techno|Industrial|n=A0 a=0 ck=Noise cl=0.18 clen=5 ct=2500 d=240 dc=2.5 dr=4 fi=0 h=46.1 hp=30 lp=9952 lv=2.08 mx=1 pa=29.2 pc=2.01 pdc=60 ph=0 pt=116 pu=0.51 r=45 s=0 sat=Overdrive sd=320 sn=0.0563 sub=0.5 tm=One-shot w=Warm",
        "Techno|Hypnotic|n=A#0 a=0 ck=Tick cl=0.179 clen=5 ct=2800 d=187 dc=2.9 dr=3.75 fi=0 h=13.1 hp=30 lp=9952 lv=3.06 mx=1 pa=36 pc=1.72 pdc=60 ph=0 pt=45.4 pu=0.5 r=45 s=0 sat=Soft sd=350 sn=0.27 sub=0.5 tm=One-shot w=Sine",
        "Techno|Concrete|n=B0 a=0 ck=Beater cl=0.22 clen=5 ct=4500 d=240 dc=2.2 dr=3.62 fi=0 h=9.56 hp=30 lp=14875 lv=5.2 mx=1 pa=32.5 pc=3.16 pdc=60 ph=0 pt=51.7 pu=0.5 r=45 s=0 sat=Tube sd=320 sn=0.232 sub=0.05 tm=One-shot w=Sine",

        // ---------------- Melodic Techno
        "Melodic Techno|After Hours|n=A0 a=0.3 ck=Tick cl=0 clen=4 ct=2800 d=134 dc=2 dr=3.88 fi=0 h=29.9 hp=28 lp=9952 lv=3.18 mx=1 pa=31.8 pc=1.58 pdc=60 ph=0 pt=79.3 pu=0.5 r=50 s=0 sat=Tape sd=380 sn=0.192 sub=0.5 tm=One-shot w=Sine",
        "Melodic Techno|Cinematic|n=A#0 a=0.3 ck=Thump cl=0.12 clen=4 ct=2500 d=164 dc=2.9 dr=3.5 fi=0 h=21.8 hp=28 lp=7000 lv=2.83 mx=1 pa=36 pc=1.49 pdc=60 ph=0 pt=45.4 pu=0.59 r=50 s=0 sat=Soft sd=450 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Melodic Techno|Arp Floor|n=B0 a=0.3 ck=Noise cl=0.147 clen=4 ct=4500 d=196 dc=2.3 dr=4 fi=0 h=13.6 hp=28 lp=9000 lv=4.63 mx=1 pa=36 pc=1.77 pdc=60 ph=0 pt=50 pu=0.5 r=50 s=0 sat=Tube sd=380 sn=0.268 sub=0.5 tm=One-shot w=Sine",
        "Melodic Techno|Dark Matter|n=G#0 a=0.3 ck=Beater cl=0.22 clen=4 ct=4500 d=280 dc=2.4 dr=3.75 fi=0 h=29.9 hp=28 lp=13672 lv=4.29 mx=1 pa=26.5 pc=1.72 pdc=60 ph=0 pt=122 pu=0.469 r=50 s=0 sat=Tape sd=420 sn=0.0612 sub=0 tm=One-shot w=Sine",
        "Melodic Techno|Lumen|n=B0 a=0.3 ck=Tick cl=0.123 clen=4 ct=2598 d=167 dc=2.3 dr=3.88 fi=0 h=17.7 hp=28 lp=9000 lv=2.95 mx=1 pa=36 pc=1.58 pdc=60 ph=0 pt=45.4 pu=0.5 r=50 s=0 sat=Soft sd=380 sn=0.249 sub=0.5 tm=One-shot w=Sine",
        "Melodic Techno|Pulse Wave|n=A#0 a=0.3 ck=Beater cl=0.22 clen=4 ct=4500 d=240 dc=1.8 dr=2.5 fi=0 h=5 hp=28 lp=14790 lv=6.44 mx=1 pa=28.9 pc=2.3 pdc=60 ph=0 pt=66.1 pu=0.375 r=50 s=0 sat=Tube sd=380 sn=0.211 sub=0 tm=One-shot w=Sine",

        // ---------------- UK Garage
        "UK Garage|2-Step Knock|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=134 dc=2.8 dr=3.88 fi=0 h=5 hp=34 lp=14376 lv=2.89 mx=1 pa=36 pc=2.44 pdc=60 ph=0 pt=30.3 pu=0.5 r=30 s=0 sat=Soft sd=260 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "UK Garage|Speed Garage|n=B0 a=0 ck=Snap cl=0.136 clen=3 ct=4500 d=208 dc=2.7 dr=3.75 fi=0 h=13.1 hp=34 lp=14376 lv=4.65 mx=1 pa=36 pc=2.44 pdc=60 ph=0 pt=69.9 pu=0.5 r=30 s=0 sat=Tube sd=320 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "UK Garage|Shuffle Kick|n=C1 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=180 dc=2.2 dr=1.25 fi=0 h=5 hp=34 lp=17579 lv=6.36 mx=1 pa=26.5 pc=1.58 pdc=60 ph=0 pt=40 pu=0.127 r=30 s=0 sat=Tape sd=260 sn=0.263 sub=0 tm=One-shot w=Triangle",
        "UK Garage|Bass Weight|n=B0 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=100 dc=2.8 dr=3.88 fi=0 h=5 hp=34 lp=14376 lv=3.16 mx=1 pa=36 pc=2.01 pdc=60 ph=0 pt=29.6 pu=0.5 r=30 s=0 sat=Soft sd=350 sn=0.3 sub=0.469 tm=One-shot w=Sine",
        "UK Garage|Club Garage|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3268 d=121 dc=2.5 dr=3.88 fi=0 h=5 hp=34 lp=14376 lv=3.05 mx=1 pa=36 pc=2.59 pdc=60 ph=0 pt=34.8 pu=0.464 r=30 s=0 sat=Soft sd=260 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "UK Garage|Skippy|n=C1 a=0 ck=Tick cl=0.22 clen=2 ct=1879 d=118 dc=3 dr=2 fi=0 h=5 hp=34 lp=14790 lv=6.6 mx=1 pa=36 pc=3.02 pdc=60 ph=0 pt=17.2 pu=0.192 r=30 s=0 sat=Off sd=260 sn=0.3 sub=0 tm=One-shot w=Sine",

        // ---------------- Electro
        "Electro|808 Electro|n=A#0 a=0 ck=Tick cl=0.192 clen=3 ct=2800 d=311 dc=2.2 dr=3.88 fi=0 h=13.6 hp=28 lp=13270 lv=2.41 mx=1 pa=36 pc=1.63 pdc=60 ph=0 pt=50 pu=0.7 r=60 s=0 sat=Soft sd=525 sn=0.231 sub=0.488 tm=One-shot w=Sine",
        "Electro|Miami Boom|n=F#0 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=401 dc=2.4 dr=0.75 fi=0 h=13.6 hp=28 lp=20000 lv=3.55 mx=1 pa=21.8 pc=1.72 pdc=60 ph=0 pt=140 pu=0.7 r=200 s=0.1 sat=Soft sd=750 sn=0.0375 sub=0 tm=One-shot w=Sine",
        "Electro|Robot Kick|n=A#0 a=0 ck=Snap cl=0.137 clen=3 ct=4500 d=300 dc=2 dr=3.75 fi=0 h=38 hp=28 lp=13375 lv=2.92 mx=0.3 pa=36 pc=1.92 pdc=60 ph=0 pt=40 pu=0.18 r=60 s=0 sat=Bitcrush sd=375 sn=0.287 sub=0 tm=One-shot w=Warm",
        "Electro|Breakdance|n=B0 a=0 ck=Tick cl=0.22 clen=3 ct=2988 d=320 dc=2.4 dr=3.75 fi=0 h=21.8 hp=28 lp=13270 lv=2.83 mx=1 pa=35.5 pc=1.73 pdc=60 ph=0 pt=45 pu=0.5 r=60 s=0 sat=Overdrive sd=400 sn=0.25 sub=0.5 tm=One-shot w=Sine",
        "Electro|Deep Sea|n=A#0 a=0 ck=Thump cl=0.12 clen=3 ct=2500 d=321 dc=2.2 dr=3.88 fi=0 h=33.9 hp=28 lp=8560 lv=2.57 mx=1 pa=30.2 pc=1.2 pdc=60 ph=0 pt=66.1 pu=0.7 r=60 s=0 sat=Tape sd=600 sn=0.175 sub=0.425 tm=One-shot w=Sine",
        "Electro|Electro Punch|n=A#0 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=280 dc=2.2 dr=3.75 fi=0 h=21.8 hp=28 lp=16355 lv=2.17 mx=1 pa=29.8 pc=1.2 pdc=60 ph=0 pt=52.9 pu=0.5 r=60 s=0 sat=Hard-Clip sd=350 sn=0.0625 sub=0.5 tm=One-shot w=Sine",

        // ---------------- Drum & Bass
        "Drum & Bass|Liquid Punch|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3312 d=103 dc=3 dr=3.75 fi=0 h=5 hp=38 lp=15482 lv=3.07 mx=1 pa=36 pc=2.11 pdc=60 ph=0 pt=18.3 pu=0.5 r=25 s=0 sat=Soft sd=220 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Drum & Bass|Neuro Kick|n=C1 a=0 ck=Snap cl=0.22 clen=3 ct=5000 d=131 dc=2.9 dr=4 fi=0 h=5 hp=40 lp=20000 lv=2.75 mx=1 pa=36 pc=2.26 pdc=60 ph=0 pt=18.4 pu=0.5 r=25 s=0 sat=Hard-Clip sd=220 sn=0.3 sub=0.314 tm=One-shot w=Sine",
        "Drum & Bass|Jungle Boom|n=B0 a=0 ck=Beater cl=0.22 clen=3 ct=4500 d=196 dc=2.5 dr=4 fi=0 h=9.06 hp=38 lp=14629 lv=4.98 mx=1 pa=27.8 pc=1.72 pdc=60 ph=0 pt=34 pu=0.38 r=25 s=0 sat=Tape sd=288 sn=0.3 sub=0 tm=One-shot w=Triangle",
        "Drum & Bass|Roller|n=C1 a=0 ck=Tick cl=0.22 clen=3 ct=3548 d=147 dc=2.9 dr=4 fi=0 h=5 hp=38 lp=14790 lv=4.38 mx=1 pa=36 pc=2.26 pdc=60 ph=0 pt=27.8 pu=0.5 r=25 s=0 sat=Tube sd=220 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Drum & Bass|Halftime Weight|n=C1 a=0 ck=Snap cl=0.22 clen=3 ct=4500 d=160 dc=3 dr=3.75 fi=0 h=5 hp=38 lp=20000 lv=2.85 mx=1 pa=36 pc=2.16 pdc=60 ph=0 pt=34.8 pu=0.5 r=25 s=0 sat=Soft sd=320 sn=0.3 sub=0.5 tm=One-shot w=Sine",
        "Drum & Bass|Break Kick|n=C#1 a=0 ck=Noise cl=0.22 clen=8 ct=4500 d=170 dc=3 dr=3.75 fi=0 h=5 hp=38 lp=13458 lv=4.19 mx=1 pa=29 pc=1.2 pdc=60 ph=0 pt=26.1 pu=0.282 r=25 s=0 sat=Tape sd=220 sn=0.293 sub=0.5 tm=One-shot w=Triangle",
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
        { "pc", pPitchCurve }, { "sn", pSnap }, { "w", pWave }, { "ph", pPhase }, { "sub", pSubLevel },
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
