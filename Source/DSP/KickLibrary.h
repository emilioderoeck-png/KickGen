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
// How these kicks are designed (v1.1, after the first listening round):
//   * Fundamental F0..A#0 (44-58 Hz) for house and techno, up to C#1 for disco, garage and drum & bass, down to D0 only
//     for 808s. With Follow MIDI on, the key you play replaces the note anyway.
//   * Body = sine swept down 18-30 semitones (from about 150-300 Hz) over 30-70 ms with a soft curve (1.5-2.4), so the
//     sweep spends time around 90-150 Hz. PUNCH adds the body's 2nd harmonic (90-120 Hz for an F0..B0 kick, always in tune) on a 45-60 ms envelope that fades in
//     as the sweep lands: that is the "knock" you feel.
//   * Amp: instant attack, 10-30 ms hold, 140-300 ms exponential decay, no sustain, short release. Only 808s, dub and
//     hard techno rumbles ring longer.
//   * Click is seasoning: level 0.1-0.25, tone 2-4 kHz, 2-6 ms, low-passed (909 style), never a bright fizz.
//   * Saturation is used gently: 0-3 dB on most kicks, 4-6 dB for acid house, 7-15 dB only for acid and hard techno.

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
        "Trance", "Disco", "Tech House", "Techno", "Hard Techno", "Melodic Techno", "Afro House",
        "UK Garage", "Electro", "Hip-Hop / 808", "Drum & Bass"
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
        "Deep House|Velvet Floor|n=G0 pa=22 pt=65 pc=1.7 sn=0.08 pu=0.65 pdc=60 sub=0.15 sd=320 a=0.5 h=30 d=260 dc=2.4 s=0 r=40 ck=Beater cl=0.12 ct=2200 clen=6 sat=Tape dr=1.5 lp=9000 hp=28",
        "Deep House|Basement Warmth|n=F#0 pa=22 pt=65 pc=1.7 sn=0.08 w=Warm pu=0.65 pdc=60 sub=0.15 sd=320 a=0.5 h=30 d=260 dc=2.4 s=0 r=40 ck=Thump cl=0.15 ct=2600 clen=6 sat=Tube dr=2 lp=9000 hp=28",
        "Deep House|Late Night Round|n=F0 pa=22 pt=65 pc=1.7 sn=0.08 pu=0.7 pdc=60 sub=0.25 sd=320 a=0.5 h=30 d=300 dc=2.4 s=0 r=40 ck=Noise cl=0.08 ct=2500 clen=6 sat=Off dr=1.5 lp=9000 hp=28",
        "Deep House|Chicago Deep|n=A0 pa=24 pt=55 pc=1.7 sn=0.08 w=Triangle pu=0.65 pdc=60 sub=0.15 sd=320 a=0.5 h=25 d=230 dc=2.4 s=0 r=40 ck=Tick cl=0.15 ct=2500 clen=6 sat=Tape dr=2.5 lp=11000 hp=28",
        "Deep House|Soft Pillow|n=F#0 pa=20 pt=75 pc=1.7 sn=0.03 pu=0.65 pdc=60 sub=0.15 sd=320 a=1.5 h=30 d=280 dc=2.4 s=0 r=40 ck=Off cl=0.12 ct=2200 clen=6 sat=Off dr=1.5 lp=6000 hp=28",
        "Deep House|Sunday Groove|n=G#0 pa=22 pt=65 pc=1.7 sn=0.08 pu=0.7 pdc=55 sub=0.15 sd=320 a=0.5 h=30 d=240 dc=2.4 s=0 r=40 ck=Beater cl=0.15 ct=2200 clen=6 sat=Tube dr=2 lp=9000 hp=28",

        // ---------------- Progressive House
        "Progressive House|Arena Punch|n=A0 pa=26 pt=50 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0.12 sd=280 a=0 h=25 d=220 dc=2.6 s=0 r=30 ck=Tick cl=0.18 ct=3200 clen=4 sat=Soft dr=2 lp=14000 hp=30",
        "Progressive House|Big Room Lite|n=A#0 pa=28 pt=50 pc=2 sn=0.2 pu=0.75 pdc=55 sub=0.12 sd=280 a=0 h=25 d=220 dc=2.6 s=0 r=30 ck=Snap cl=0.15 ct=4500 clen=4 sat=Hard-Clip dr=1.5 lp=14000 hp=30",
        "Progressive House|Melodic Drive|n=G0 pa=24 pt=55 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0.2 sd=280 a=0 h=25 d=250 dc=2.6 s=0 r=30 ck=Tick cl=0.14 ct=3200 clen=4 sat=Soft dr=2 lp=14000 hp=30",
        "Progressive House|Sunrise Kick|n=G#0 pa=26 pt=45 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0.12 sd=280 a=0 h=25 d=220 dc=2.6 s=0 r=30 ck=Noise cl=0.15 ct=3500 clen=4 sat=Tube dr=2 lp=14000 hp=30",
        "Progressive House|Festival Tight|n=B0 pa=28 pt=40 pc=2.4 sn=0.2 pu=0.7 pdc=55 sub=0.12 sd=280 a=0 h=20 d=190 dc=2.6 s=0 r=30 ck=Beater cl=0.2 ct=3000 clen=4 sat=Soft dr=3 lp=14000 hp=30",
        "Progressive House|Deep Prog|n=F#0 pa=24 pt=60 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0.2 sd=320 a=0 h=25 d=250 dc=2.6 s=0 r=30 ck=Tick cl=0.12 ct=3200 clen=4 sat=Tape dr=2 lp=14000 hp=30",

        // ---------------- Acid House
        "Acid House|909 Classic|n=A0 pa=24 pt=45 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=240 dc=2.3 s=0 r=40 ck=Noise cl=0.2 ct=3000 clen=7 sat=Tube dr=4 lp=11000 hp=30",
        "Acid House|Warehouse 88|n=G#0 pa=24 pt=45 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=260 dc=2.3 s=0 r=40 ck=Noise cl=0.18 ct=3000 clen=7 sat=Overdrive dr=4 lp=9000 hp=30",
        "Acid House|Jack Kick|n=A#0 pa=26 pt=40 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=15 d=200 dc=2.3 s=0 r=40 ck=Snap cl=0.15 ct=4000 clen=7 sat=Tube dr=5 lp=11000 hp=30",
        "Acid House|Future Thump|n=G0 pa=24 pt=45 pc=1.9 sn=0.12 w=Warm pu=0.75 pdc=60 sub=0 sd=300 a=0 h=20 d=270 dc=2.3 s=0 r=40 ck=Thump cl=0.18 ct=2800 clen=7 sat=Tape dr=3 lp=8000 hp=30",
        "Acid House|Squelch Partner|n=A0 pa=24 pt=45 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=230 dc=2.3 s=0 r=40 ck=Noise cl=0.22 ct=3500 clen=7 sat=Soft dr=5 lp=11000 hp=30",
        "Acid House|Rave Tape|n=B0 pa=24 pt=45 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=220 dc=2.3 s=0 r=40 ck=Noise cl=0.2 ct=2500 clen=7 sat=Tape dr=6 lp=9000 hp=30",

        // ---------------- Acid Techno
        "Acid Techno|Stomp 303|n=G0 pa=26 pt=45 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=230 dc=2.4 s=0 r=40 ck=Noise cl=0.18 ct=3000 clen=6 sat=Overdrive dr=8 lp=10000 hp=32",
        "Acid Techno|Hard Floor|n=A0 pa=28 pt=40 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=230 dc=2.4 s=0 r=40 ck=Snap cl=0.15 ct=3000 clen=6 sat=Hard-Clip dr=7 lp=10000 hp=32",
        "Acid Techno|Rusty Pipe|n=F#0 pa=26 pt=45 pc=2 sn=0.15 w=Warm pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=260 dc=2.4 s=0 r=40 ck=Beater cl=0.12 ct=2500 clen=6 sat=Tube dr=7 lp=8000 hp=32",
        "Acid Techno|Squat Party|n=G#0 pa=26 pt=38 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=15 d=210 dc=2.4 s=0 r=40 ck=Noise cl=0.18 ct=3000 clen=6 sat=Tube dr=10 lp=10000 hp=32",
        "Acid Techno|Distort Daddy|n=F0 pa=26 pt=45 pc=2 sn=0.15 pu=0.75 pdc=55 sub=0 sd=300 a=0 h=20 d=280 dc=2.4 s=0 r=40 ck=Thump cl=0.18 ct=3000 clen=6 sat=Overdrive dr=11 lp=8000 hp=32",
        "Acid Techno|Crushed Acid|n=A#0 pa=26 pt=45 pc=2 sn=0.15 pu=0.7 pdc=55 sub=0 sd=300 a=0 h=20 d=230 dc=2.4 s=0 r=40 ck=Tick cl=0.15 ct=3000 clen=6 sat=Bitcrush dr=10 mx=0.35 lp=10000 hp=32",

        // ---------------- Minimal Techno
        "Minimal Techno|Micro Click|n=A0 pa=22 pt=35 pc=2.4 sn=0.15 pu=0.65 pdc=45 sub=0 sd=200 a=0 h=10 d=160 dc=2.8 s=0 r=25 ck=Tick cl=0.2 ct=3500 clen=3 sat=Off dr=0 lp=13000 hp=35",
        "Minimal Techno|Dry Pulse|n=G0 pa=22 pt=40 pc=2.4 sn=0.15 pu=0.65 pdc=45 sub=0 sd=200 a=0 h=10 d=180 dc=2.8 s=0 r=25 ck=Tick cl=0.15 ct=3000 clen=3 sat=Off dr=0 lp=13000 hp=35",
        "Minimal Techno|Plastic Kick|n=A#0 pa=22 pt=35 pc=2.4 sn=0.15 w=Triangle pu=0.65 pdc=45 sub=0 sd=200 a=0 h=8 d=140 dc=2.8 s=0 r=25 ck=Snap cl=0.15 ct=5000 clen=3 sat=Soft dr=1.5 lp=13000 hp=35",
        "Minimal Techno|Berlin Minimal|n=G#0 pa=22 pt=40 pc=2.4 sn=0.15 pu=0.65 pdc=45 sub=0 sd=200 a=0 h=12 d=190 dc=2.8 s=0 r=25 ck=Noise cl=0.12 ct=4000 clen=3 sat=Tape dr=1.5 lp=11000 hp=35",
        "Minimal Techno|Tick Tock|n=B0 pa=24 pt=30 pc=2.4 sn=0.2 pu=0.65 pdc=45 sub=0 sd=200 a=0 h=5 d=120 dc=2.8 s=0 r=25 ck=Tick cl=0.25 ct=4000 clen=2 sat=Off dr=0 lp=13000 hp=35",
        "Minimal Techno|Rubber Floor|n=F#0 pa=22 pt=35 pc=2.4 sn=0.15 w=Warm pu=0.7 pdc=60 sub=0 sd=200 a=0 h=12 d=190 dc=2.8 s=0 r=25 ck=Thump cl=0.15 ct=3000 clen=3 sat=Tube dr=2 lp=13000 hp=35",

        // ---------------- Dub Techno
        "Dub Techno|Deep Channel|n=F0 pa=20 pt=70 pc=1.6 sn=0.05 pu=0.65 pdc=60 sub=0.25 sd=500 a=1 h=30 d=340 dc=2.2 s=0 r=60 ck=Off cl=0.1 ct=1800 clen=6 sat=Tape dr=2 lp=4000 hp=26",
        "Dub Techno|Echo Chamber|n=E0 pa=20 pt=70 pc=1.6 sn=0.05 pu=0.65 pdc=60 sub=0.3 sd=600 a=1 h=30 d=380 dc=2.2 s=0 r=60 ck=Thump cl=0.12 ct=2200 clen=6 sat=Tape dr=2 lp=3000 hp=26",
        "Dub Techno|Fog Kick|n=F#0 pa=20 pt=70 pc=1.6 sn=0.05 w=Warm pu=0.65 pdc=60 sub=0.25 sd=500 a=1 h=30 d=320 dc=2.2 s=0 r=60 ck=Noise cl=0.08 ct=1500 clen=6 sat=Tube dr=2 lp=5000 hp=26",
        "Dub Techno|Chord Bed|n=F0 pa=18 pt=80 pc=1.6 sn=0.05 pu=0.65 pdc=60 sub=0.3 sd=650 a=1 h=30 d=400 dc=2.2 s=0 r=60 ck=Off cl=0.1 ct=1800 clen=6 sat=Soft dr=1.5 lp=3500 hp=24",
        "Dub Techno|Sub Station|n=E0 pa=18 pt=70 pc=1.6 sn=0.05 pu=0.65 pdc=60 sub=0.35 sd=700 a=1 h=30 d=360 dc=2.2 s=0 r=60 ck=Beater cl=0.1 ct=1500 clen=6 sat=Tape dr=3 lp=3000 hp=26",
        "Dub Techno|Hazy Pulse|n=G0 pa=22 pt=60 pc=1.6 sn=0.05 pu=0.65 pdc=60 sub=0.25 sd=500 a=1 h=30 d=300 dc=2.2 s=0 r=60 ck=Noise cl=0.1 ct=2000 clen=6 sat=Tape dr=2.5 lp=5500 hp=26",

        // ---------------- Trance
        "Trance|Uplifter|n=A0 pa=30 pt=40 pc=2.3 sn=0.2 pu=0.7 pdc=45 sub=0.1 sd=250 a=0 h=18 d=190 dc=2.8 s=0 r=25 ck=Beater cl=0.2 ct=3500 clen=5 sat=Soft dr=2.5 lp=15000 hp=34",
        "Trance|Euro Punch|n=A#0 pa=32 pt=40 pc=2.3 sn=0.25 pu=0.7 pdc=45 sub=0.1 sd=250 a=0 h=18 d=190 dc=2.8 s=0 r=25 ck=Snap cl=0.18 ct=5000 clen=5 sat=Hard-Clip dr=2 lp=15000 hp=34",
        "Trance|Psy Knock|n=B0 pa=28 pt=30 pc=2.6 sn=0.2 pu=0.7 pdc=45 sub=0.1 sd=250 a=0 h=10 d=150 dc=2.8 s=0 r=25 ck=Tick cl=0.22 ct=4000 clen=3 sat=Soft dr=3 lp=15000 hp=40",
        "Trance|Anthem Kick|n=G#0 pa=30 pt=45 pc=2.3 sn=0.2 pu=0.7 pdc=45 sub=0.2 sd=250 a=0 h=18 d=210 dc=2.8 s=0 r=25 ck=Beater cl=0.18 ct=3000 clen=5 sat=Tube dr=2.5 lp=15000 hp=34",
        "Trance|Goa Thump|n=C1 pa=26 pt=30 pc=2.3 sn=0.2 pu=0.7 pdc=45 sub=0.1 sd=250 a=0 h=10 d=140 dc=2.8 s=0 r=25 ck=Tick cl=0.22 ct=3500 clen=3 sat=Soft dr=3 lp=15000 hp=42",
        "Trance|Hard Trance|n=A0 pa=32 pt=40 pc=2.3 sn=0.2 pu=0.7 pdc=45 sub=0.1 sd=250 a=0 h=20 d=220 dc=2.8 s=0 r=25 ck=Snap cl=0.2 ct=3500 clen=5 sat=Overdrive dr=4 lp=15000 hp=34",

        // ---------------- Disco
        "Disco|Mirror Ball|n=C1 pa=12 pt=35 pc=1.6 sn=0.05 w=Triangle pu=0.7 pdc=45 sub=0 sd=200 a=0 h=8 d=170 dc=2.4 s=0 r=40 ck=Beater cl=0.25 ct=2200 clen=10 sat=Tape dr=2.5 lp=8000 hp=40",
        "Disco|Philly Beater|n=D1 pa=10 pt=35 pc=1.6 sn=0.05 w=Triangle pu=0.7 pdc=45 sub=0 sd=200 a=0 h=8 d=150 dc=2.4 s=0 r=40 ck=Beater cl=0.2 ct=2400 clen=10 sat=Tape dr=2.5 lp=7000 hp=40",
        "Disco|Nu Disco|n=A#0 pa=20 pt=45 pc=1.6 sn=0.05 w=Sine pu=0.7 pdc=45 sub=0 sd=200 a=0 h=15 d=200 dc=2.4 s=0 r=40 ck=Thump cl=0.2 ct=3000 clen=10 sat=Tube dr=3 lp=10000 hp=32",
        "Disco|Roller Rink|n=B0 pa=14 pt=35 pc=1.6 sn=0.05 w=Warm pu=0.7 pdc=45 sub=0 sd=200 a=0 h=8 d=180 dc=2.4 s=0 r=40 ck=Beater cl=0.22 ct=1800 clen=10 sat=Tape dr=3.5 lp=6500 hp=40",
        "Disco|Loft Kick|n=C#1 pa=12 pt=30 pc=1.6 sn=0.05 w=Triangle pu=0.7 pdc=45 sub=0 sd=200 a=0 h=8 d=160 dc=2.4 s=0 r=40 ck=Noise cl=0.18 ct=2200 clen=10 sat=Tape dr=2.5 lp=9000 hp=40",
        "Disco|French Touch|n=A0 pa=22 pt=45 pc=1.6 sn=0.05 w=Sine pu=0.7 pdc=45 sub=0 sd=200 a=0 h=15 d=220 dc=2.4 s=0 r=40 ck=Beater cl=0.2 ct=2800 clen=10 sat=Hard-Clip dr=4 lp=9000 hp=32",

        // ---------------- Tech House
        "Tech House|Groove Machine|n=G0 pa=24 pt=50 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0.25 sd=300 a=0 h=25 d=220 dc=2.4 s=0 r=35 ck=Tick cl=0.16 ct=3000 clen=4 sat=Soft dr=2.5 lp=13000 hp=30",
        "Tech House|Bouncy Low End|n=F#0 pa=24 pt=50 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0.3 sd=340 a=0 h=25 d=240 dc=2.4 s=0 r=35 ck=Thump cl=0.15 ct=3000 clen=4 sat=Tube dr=2 lp=13000 hp=30",
        "Tech House|Rolling Tech|n=A0 pa=26 pt=45 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0.15 sd=300 a=0 h=25 d=200 dc=2.4 s=0 r=35 ck=Noise cl=0.15 ct=3500 clen=4 sat=Hard-Clip dr=1.5 lp=13000 hp=30",
        "Tech House|Ibiza Peak|n=G#0 pa=26 pt=50 pc=1.9 sn=0.18 pu=0.75 pdc=55 sub=0.25 sd=300 a=0 h=25 d=210 dc=2.4 s=0 r=35 ck=Snap cl=0.15 ct=4000 clen=4 sat=Soft dr=2.5 lp=13000 hp=30",
        "Tech House|Fat Tech|n=F0 pa=24 pt=50 pc=1.9 sn=0.12 w=Warm pu=0.75 pdc=60 sub=0.3 sd=340 a=0 h=25 d=250 dc=2.4 s=0 r=35 ck=Tick cl=0.16 ct=3000 clen=4 sat=Tape dr=3 lp=13000 hp=30",
        "Tech House|Punchy Jack|n=A#0 pa=24 pt=40 pc=1.9 sn=0.12 pu=0.7 pdc=55 sub=0.25 sd=300 a=0 h=20 d=190 dc=2.4 s=0 r=35 ck=Beater cl=0.18 ct=3200 clen=4 sat=Tube dr=3 lp=13000 hp=32",

        // ---------------- Techno
        "Techno|Detroit Steel|n=G0 pa=26 pt=50 pc=2 sn=0.12 pu=0.8 pdc=60 sub=0.12 sd=320 a=0 h=25 d=250 dc=2.3 s=0 r=45 ck=Noise cl=0.15 ct=2800 clen=5 sat=Tube dr=3 lp=11000 hp=30",
        "Techno|Warehouse Rumble|n=F0 pa=26 pt=50 pc=2 sn=0.12 pu=0.8 pdc=60 sub=0.2 sd=380 a=0 h=25 d=270 dc=2.3 s=0.04 r=80 ck=Thump cl=0.15 ct=2600 clen=5 sat=Tape dr=4 lp=8000 hp=30",
        "Techno|Peak Time|n=G#0 pa=28 pt=50 pc=2 sn=0.18 pu=0.8 pdc=60 sub=0.12 sd=320 a=0 h=25 d=220 dc=2.3 s=0 r=45 ck=Snap cl=0.15 ct=4000 clen=5 sat=Hard-Clip dr=3 lp=11000 hp=30",
        "Techno|Industrial|n=F#0 pa=26 pt=50 pc=2 sn=0.12 w=Warm pu=0.8 pdc=60 sub=0.12 sd=320 a=0 h=25 d=240 dc=2.3 s=0 r=45 ck=Noise cl=0.18 ct=2500 clen=5 sat=Overdrive dr=4 lp=9000 hp=30",
        "Techno|Hypnotic|n=F0 pa=22 pt=60 pc=2 sn=0.12 pu=0.8 pdc=60 sub=0.12 sd=320 a=0 h=25 d=280 dc=2.3 s=0 r=45 ck=Tick cl=0.12 ct=2800 clen=5 sat=Soft dr=3 lp=9000 hp=30",
        "Techno|Concrete|n=A0 pa=26 pt=45 pc=2 sn=0.12 pu=0.8 pdc=60 sub=0.12 sd=320 a=0 h=20 d=210 dc=2.3 s=0 r=45 ck=Beater cl=0.16 ct=3000 clen=5 sat=Tube dr=4 lp=11000 hp=30",

        // ---------------- Hard Techno
        "Hard Techno|Rumble Tank|n=F0 pa=28 pt=45 pc=2.1 sn=0.2 pu=0.75 pdc=60 sub=0.15 sd=450 a=0 h=25 d=260 dc=2 s=0.12 r=200 ck=Snap cl=0.16 ct=3500 clen=4 sat=Hard-Clip dr=10 lp=9000 hp=32",
        "Hard Techno|Schranz|n=G0 pa=30 pt=38 pc=2.1 sn=0.2 pu=0.75 pdc=60 sub=0.15 sd=450 a=0 h=25 d=220 dc=2 s=0.1 r=160 ck=Noise cl=0.18 ct=3000 clen=4 sat=Overdrive dr=13 lp=9000 hp=32",
        "Hard Techno|Distorted Tail|n=E0 pa=28 pt=45 pc=2.1 sn=0.2 w=Warm pu=0.75 pdc=60 sub=0.15 sd=450 a=0 h=25 d=280 dc=2 s=0.18 r=280 ck=Beater cl=0.15 ct=2500 clen=4 sat=Fold dr=3 mx=0.6 lp=6500 hp=32",
        "Hard Techno|Gabber Lite|n=A0 pa=32 pt=35 pc=2.4 sn=0.2 pu=0.75 pdc=60 sub=0.15 sd=450 a=0 h=25 d=240 dc=2 s=0.2 r=220 ck=Snap cl=0.16 ct=3500 clen=4 sat=Hard-Clip dr=15 lp=8000 hp=36",
        "Hard Techno|Warehouse 140|n=F#0 pa=28 pt=45 pc=2.1 sn=0.2 pu=0.75 pdc=60 sub=0.15 sd=450 a=0 h=25 d=230 dc=2 s=0.1 r=180 ck=Tick cl=0.18 ct=3500 clen=4 sat=Tube dr=10 lp=9000 hp=32",
        "Hard Techno|Bunker Boom|n=E0 pa=26 pt=50 pc=2.1 sn=0.2 pu=0.75 pdc=60 sub=0.25 sd=550 a=0 h=25 d=300 dc=2 s=0.15 r=250 ck=Thump cl=0.16 ct=3500 clen=4 sat=Overdrive dr=9 lp=7000 hp=32",

        // ---------------- Melodic Techno
        "Melodic Techno|After Hours|n=F0 pa=22 pt=60 pc=1.7 sn=0.08 pu=0.7 pdc=60 sub=0.25 sd=380 a=0.3 h=25 d=270 dc=2.3 s=0 r=50 ck=Tick cl=0.12 ct=2800 clen=4 sat=Tape dr=2 lp=9000 hp=28",
        "Melodic Techno|Cinematic|n=E0 pa=22 pt=60 pc=1.7 sn=0.08 pu=0.7 pdc=60 sub=0.3 sd=450 a=0.3 h=25 d=300 dc=2.3 s=0 r=50 ck=Thump cl=0.12 ct=2500 clen=4 sat=Soft dr=2 lp=7000 hp=28",
        "Melodic Techno|Arp Floor|n=G0 pa=24 pt=50 pc=1.7 sn=0.08 pu=0.7 pdc=60 sub=0.15 sd=380 a=0.3 h=25 d=240 dc=2.3 s=0 r=50 ck=Noise cl=0.12 ct=3500 clen=4 sat=Tube dr=2.5 lp=9000 hp=28",
        "Melodic Techno|Dark Matter|n=F0 pa=20 pt=70 pc=1.7 sn=0.08 pu=0.8 pdc=60 sub=0.3 sd=420 a=0.3 h=25 d=280 dc=2.3 s=0 r=50 ck=Off cl=0.12 ct=2800 clen=4 sat=Tape dr=3 lp=5000 hp=28",
        "Melodic Techno|Lumen|n=F#0 pa=22 pt=60 pc=1.7 sn=0.08 pu=0.7 pdc=60 sub=0.25 sd=380 a=0.3 h=25 d=250 dc=2.3 s=0 r=50 ck=Tick cl=0.15 ct=3500 clen=4 sat=Soft dr=2 lp=9000 hp=28",
        "Melodic Techno|Pulse Wave|n=G#0 pa=24 pt=50 pc=1.7 sn=0.08 pu=0.7 pdc=60 sub=0.2 sd=380 a=0.3 h=25 d=230 dc=2.3 s=0 r=50 ck=Beater cl=0.15 ct=2800 clen=4 sat=Tube dr=2.5 lp=9000 hp=28",

        // ---------------- Afro House
        "Afro House|Djembe Floor|n=A0 pa=18 pt=55 pc=1.6 sn=0.05 w=Triangle pu=0.75 pdc=45 sub=0.1 sd=280 a=0.5 h=20 d=230 dc=2.3 s=0 r=40 ck=Thump cl=0.18 ct=3200 clen=6 sat=Tape dr=2 lp=8000 hp=30",
        "Afro House|Organic Kick|n=G0 pa=18 pt=55 pc=1.6 sn=0.05 w=Warm pu=0.75 pdc=45 sub=0.2 sd=280 a=0.5 h=20 d=250 dc=2.3 s=0 r=40 ck=Beater cl=0.16 ct=2200 clen=6 sat=Tape dr=2 lp=7000 hp=30",
        "Afro House|Tribal Pulse|n=A#0 pa=20 pt=45 pc=1.6 sn=0.05 w=Sine pu=0.75 pdc=45 sub=0.1 sd=280 a=0.5 h=20 d=210 dc=2.3 s=0 r=40 ck=Noise cl=0.15 ct=2500 clen=6 sat=Tube dr=2 lp=8000 hp=30",
        "Afro House|Savanna|n=F#0 pa=20 pt=60 pc=1.6 sn=0.05 w=Sine pu=0.75 pdc=45 sub=0.25 sd=330 a=0.5 h=20 d=260 dc=2.3 s=0 r=40 ck=Thump cl=0.14 ct=3200 clen=6 sat=Soft dr=1.5 lp=9000 hp=30",
        "Afro House|Log Drum Kick|n=B0 pa=16 pt=55 pc=1.6 sn=0.05 w=Triangle pu=0.75 pdc=45 sub=0.1 sd=280 a=0.5 h=20 d=200 dc=2.3 s=0 r=40 ck=Tick cl=0.15 ct=2200 clen=6 sat=Tape dr=2.5 lp=8000 hp=30",
        "Afro House|Sunset Shaker|n=G#0 pa=22 pt=50 pc=1.6 sn=0.05 w=Sine pu=0.75 pdc=45 sub=0.15 sd=280 a=0.5 h=20 d=230 dc=2.3 s=0 r=40 ck=Beater cl=0.15 ct=2600 clen=6 sat=Tube dr=2 lp=8000 hp=30",

        // ---------------- UK Garage
        "UK Garage|2-Step Knock|n=B0 pa=24 pt=40 pc=2.1 sn=0.15 pu=0.7 pdc=45 sub=0.15 sd=260 a=0 h=15 d=180 dc=2.6 s=0 r=30 ck=Tick cl=0.18 ct=3500 clen=3 sat=Soft dr=2 lp=13000 hp=34",
        "UK Garage|Speed Garage|n=A0 pa=24 pt=40 pc=2.1 sn=0.15 pu=0.7 pdc=45 sub=0.3 sd=320 a=0 h=15 d=210 dc=2.6 s=0 r=30 ck=Snap cl=0.15 ct=4000 clen=3 sat=Tube dr=3 lp=13000 hp=34",
        "UK Garage|Shuffle Kick|n=C1 pa=20 pt=40 pc=2.1 sn=0.15 w=Triangle pu=0.7 pdc=45 sub=0.15 sd=260 a=0 h=15 d=160 dc=2.6 s=0 r=30 ck=Beater cl=0.2 ct=2800 clen=3 sat=Tape dr=2 lp=13000 hp=34",
        "UK Garage|Bass Weight|n=G0 pa=24 pt=45 pc=2.1 sn=0.15 pu=0.7 pdc=45 sub=0.3 sd=350 a=0 h=15 d=220 dc=2.6 s=0 r=30 ck=Tick cl=0.14 ct=3500 clen=3 sat=Soft dr=2 lp=13000 hp=34",
        "UK Garage|Club Garage|n=A#0 pa=24 pt=40 pc=2.1 sn=0.15 pu=0.7 pdc=45 sub=0.15 sd=260 a=0 h=15 d=180 dc=2.6 s=0 r=30 ck=Tick cl=0.18 ct=3500 clen=3 sat=Soft dr=2 lp=13000 hp=34",
        "UK Garage|Skippy|n=C#1 pa=22 pt=30 pc=2.1 sn=0.15 pu=0.7 pdc=45 sub=0.15 sd=260 a=0 h=10 d=140 dc=2.6 s=0 r=30 ck=Tick cl=0.22 ct=4000 clen=2 sat=Off dr=2 lp=13000 hp=34",

        // ---------------- Electro
        "Electro|808 Electro|n=F#0 pa=14 pt=50 pc=1.5 sn=0.1 pu=0.65 pdc=60 sub=0 sd=300 a=0 h=30 d=420 dc=2 s=0 r=60 ck=Tick cl=0.14 ct=2800 clen=3 sat=Soft dr=2 lp=12000 hp=28",
        "Electro|Miami Boom|n=E0 pa=12 pt=60 pc=1.5 sn=0.1 pu=0.65 pdc=60 sub=0 sd=300 a=0 h=30 d=600 dc=2 s=0.1 r=200 ck=Off cl=0.14 ct=2800 clen=3 sat=Soft dr=2 lp=12000 hp=28",
        "Electro|Robot Kick|n=G0 pa=20 pt=40 pc=1.5 sn=0.1 w=Warm pu=0.65 pdc=60 sub=0 sd=300 a=0 h=30 d=300 dc=2 s=0 r=60 ck=Snap cl=0.12 ct=4000 clen=3 sat=Bitcrush dr=10 mx=0.3 lp=12000 hp=28",
        "Electro|Breakdance|n=A0 pa=16 pt=45 pc=1.5 sn=0.1 pu=0.65 pdc=60 sub=0 sd=300 a=0 h=30 d=320 dc=2 s=0 r=60 ck=Tick cl=0.16 ct=3200 clen=3 sat=Overdrive dr=3 lp=12000 hp=28",
        "Electro|Deep Sea|n=F0 pa=14 pt=50 pc=1.5 sn=0.1 pu=0.65 pdc=60 sub=0 sd=300 a=0 h=30 d=480 dc=2 s=0 r=60 ck=Thump cl=0.12 ct=2500 clen=3 sat=Tape dr=2 lp=7000 hp=28",
        "Electro|Electro Punch|n=G#0 pa=20 pt=40 pc=1.5 sn=0.1 pu=0.75 pdc=60 sub=0 sd=300 a=0 h=30 d=280 dc=2 s=0 r=60 ck=Beater cl=0.18 ct=3000 clen=3 sat=Hard-Clip dr=3 lp=12000 hp=28",

        // ---------------- Hip-Hop / 808
        "Hip-Hop / 808|Long 808|n=D0 pa=12 pt=60 pc=1.6 sn=0.05 pu=0.3 pdc=70 sub=0 sd=300 a=0 h=40 d=900 dc=1.8 s=0.35 r=300 tm=Gate ck=Off cl=0.12 ct=2500 clen=3 sat=Soft dr=3 lp=10000 hp=24",
        "Hip-Hop / 808|Trap Boom|n=C#0 pa=14 pt=50 pc=1.6 sn=0.05 pu=0.3 pdc=70 sub=0 sd=300 a=0 h=40 d=1100 dc=1.8 s=0.3 r=300 tm=Gate ck=Tick cl=0.12 ct=3000 clen=3 sat=Tube dr=4 lp=10000 hp=24",
        "Hip-Hop / 808|Boom Bap|n=A0 pa=16 pt=40 pc=1.6 sn=0.05 w=Triangle pu=0.55 pdc=55 sub=0 sd=300 a=0 h=15 d=230 dc=1.8 s=0 r=40 tm=One-shot ck=Beater cl=0.25 ct=2000 clen=10 sat=Tape dr=4 lp=7000 hp=34",
        "Hip-Hop / 808|Distorted 808|n=E0 pa=10 pt=60 pc=1.6 sn=0.05 pu=0.3 pdc=70 sub=0 sd=300 a=0 h=40 d=800 dc=1.8 s=0.35 r=300 tm=Gate ck=Off cl=0.12 ct=2500 clen=3 sat=Overdrive dr=7 lp=7000 hp=24",
        "Hip-Hop / 808|Lo-fi Kick|n=G0 pa=14 pt=45 pc=1.6 sn=0.05 w=Warm pu=0.3 pdc=70 sub=0 sd=300 a=0 h=15 d=220 dc=1.8 s=0 r=40 tm=One-shot ck=Noise cl=0.18 ct=1800 clen=8 sat=Bitcrush dr=12 mx=0.4 lp=5000 hp=32",
        "Hip-Hop / 808|Sliding Sub|n=D#0 pa=7 pt=120 pc=1.3 sn=0.05 pu=0.3 pdc=70 sub=0 sd=300 a=0 h=40 d=1000 dc=1.8 s=0.4 r=300 tm=Gate ck=Off cl=0.12 ct=2500 clen=3 sat=Soft dr=2 lp=10000 hp=24",

        // ---------------- Drum & Bass
        "Drum & Bass|Liquid Punch|n=C1 pa=26 pt=32 pc=2.4 sn=0.18 pu=0.7 pdc=45 sub=0 sd=220 a=0 h=10 d=150 dc=2.8 s=0 r=25 ck=Tick cl=0.22 ct=3800 clen=3 sat=Soft dr=3 lp=14000 hp=38",
        "Drum & Bass|Neuro Kick|n=A#0 pa=28 pt=28 pc=2.4 sn=0.22 pu=0.7 pdc=45 sub=0 sd=220 a=0 h=10 d=140 dc=2.8 s=0 r=25 ck=Snap cl=0.2 ct=5000 clen=3 sat=Hard-Clip dr=4 lp=14000 hp=40",
        "Drum & Bass|Jungle Boom|n=A0 pa=18 pt=45 pc=1.8 sn=0.18 w=Triangle pu=0.7 pdc=45 sub=0 sd=220 a=0 h=15 d=220 dc=2.8 s=0 r=25 ck=Beater cl=0.22 ct=2500 clen=3 sat=Tape dr=4 lp=8000 hp=38",
        "Drum & Bass|Roller|n=B0 pa=26 pt=32 pc=2.4 sn=0.18 pu=0.7 pdc=45 sub=0 sd=220 a=0 h=10 d=160 dc=2.8 s=0 r=25 ck=Tick cl=0.2 ct=3800 clen=3 sat=Tube dr=4 lp=14000 hp=38",
        "Drum & Bass|Halftime Weight|n=G0 pa=24 pt=40 pc=2 sn=0.18 pu=0.7 pdc=45 sub=0.3 sd=320 a=0 h=20 d=220 dc=2.8 s=0 r=25 ck=Snap cl=0.16 ct=3500 clen=3 sat=Soft dr=3 lp=14000 hp=38",
        "Drum & Bass|Break Kick|n=C#1 pa=16 pt=30 pc=2.4 sn=0.18 w=Triangle pu=0.7 pdc=45 sub=0 sd=220 a=0 h=10 d=150 dc=2.8 s=0 r=25 ck=Noise cl=0.2 ct=2200 clen=8 sat=Tape dr=3 lp=9000 hp=38",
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
