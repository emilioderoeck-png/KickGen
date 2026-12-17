#pragma once
// The factory library: hand-designed kicks grouped by genre, written as readable text lines.
//
//   "Genre|Name|key=value key=value ..."
//
// Keys (short forms of the parameter ids):
//   n note (note name like F1, or a MIDI number)   fi fine     fm followMidi
//   pa pitchAmt  pt pitchTime  pc pitchCurve  sn snap
//   w wave (Sine Triangle Warm Hard)  ph phase  sub subLevel  sd subDecay
//   a attack  h hold  d decay  dc decayCurve  s sustain  r release  tm trigMode (One-shot Gate)
//   ck clickType (Off Noise Tick Beater Snap Thump)  cl clickLevel  ct clickTone  clen clickLength
//   sat satType (Off Soft Tube Tape Hard-Clip Fold Overdrive Bitcrush)  dr drive  mx satMix
//   lp lowpass  hp highpass  vel velSens  lv level
// Any key left out keeps the parameter's default. Names with spaces use '-' in place of the space (Hard-Clip).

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
        // ---------------- Deep House: round, warm, softer transient, tape
        "Deep House|Velvet Floor|n=F1 pa=30 pt=70 pc=3 sn=0.15 sub=0.25 sd=500 h=30 d=380 s=0.12 r=220 ck=Beater cl=0.25 ct=2500 clen=10 sat=Tape dr=5 lp=9000 hp=25",
        "Deep House|Basement Warmth|n=G1 pa=26 pt=80 sn=0.1 w=Warm h=25 d=420 s=0.1 r=250 ck=Thump cl=0.3 ct=3000 sat=Tube dr=4 lp=7000",
        "Deep House|Late Night Round|n=E1 pa=28 pt=65 sn=0.1 sub=0.3 sd=650 d=450 s=0.15 r=300 ck=Noise cl=0.15 ct=5000 clen=6 sat=Soft dr=3 lp=8000",
        "Deep House|Chicago Deep|n=A1 pa=34 pt=55 sn=0.2 w=Triangle d=330 s=0.1 ck=Tick cl=0.3 ct=3000 sat=Tape dr=7 lp=10000",
        "Deep House|Soft Pillow|n=F#1 pa=22 pt=90 pc=2.5 sn=0.05 a=1 d=400 s=0.1 ck=Off sat=Tape dr=3 lp=6000",
        "Deep House|Sunday Groove|n=G#1 pa=30 pt=60 sn=0.15 sub=0.2 d=360 s=0.1 ck=Beater cl=0.3 ct=2200 sat=Tube dr=6 lp=9000",

        // ---------------- Progressive House: tight, clean, punchy
        "Progressive House|Arena Punch|n=A1 pa=40 pt=40 pc=3.5 sn=0.4 h=15 d=280 s=0.08 r=150 ck=Tick cl=0.4 ct=4500 sat=Soft dr=6 hp=30",
        "Progressive House|Big Room Lite|n=A#1 pa=44 pt=35 sn=0.5 sub=0.2 d=300 s=0.08 ck=Snap cl=0.35 ct=5000 sat=Hard-Clip dr=4 hp=30",
        "Progressive House|Melodic Drive|n=G1 pa=36 pt=50 sn=0.3 sub=0.25 sd=450 d=320 s=0.1 ck=Tick cl=0.3 ct=3500 sat=Soft dr=5 lp=14000",
        "Progressive House|Sunrise Kick|n=G#1 pa=38 pt=45 sn=0.35 d=290 s=0.08 ck=Noise cl=0.3 ct=6000 clen=5 sat=Tube dr=5 hp=28",
        "Progressive House|Festival Tight|n=B1 pa=42 pt=32 pc=4 sn=0.5 d=250 s=0.05 ck=Beater cl=0.45 ct=4000 sat=Hard-Clip dr=8 hp=35",
        "Progressive House|Deep Prog|n=F#1 pa=34 pt=55 sn=0.3 sub=0.3 sd=550 d=340 s=0.1 ck=Tick cl=0.25 sat=Tape dr=6",

        // ---------------- Acid House: 909-style, noisy attack, a bit of grit
        "Acid House|909 Classic|n=A1 pa=36 pt=40 sn=0.35 ph=20 d=420 s=0.1 r=200 ck=Noise cl=0.45 ct=3500 clen=12 sat=Tube dr=8 lp=12000",
        "Acid House|Warehouse 88|n=G#1 pa=32 pt=45 sn=0.3 d=450 s=0.1 ck=Noise cl=0.4 ct=3000 clen=15 sat=Overdrive dr=10 lp=10000",
        "Acid House|Jack Kick|n=A#1 pa=38 pt=35 sn=0.4 d=300 s=0.05 ck=Snap cl=0.4 ct=4000 sat=Tube dr=12",
        "Acid House|Future Thump|n=G1 pa=30 pt=55 sn=0.2 w=Warm d=480 s=0.15 ck=Thump cl=0.35 ct=3200 sat=Tape dr=10 lp=8000",
        "Acid House|Squelch Partner|n=A1 pa=34 pt=42 sn=0.3 d=380 s=0.1 ck=Noise cl=0.5 ct=4500 clen=10 sat=Soft dr=12",
        "Acid House|Rave Tape|n=B1 pa=36 pt=38 sn=0.35 d=350 s=0.1 ck=Noise cl=0.45 ct=2800 clen=14 sat=Tape dr=14 lp=9000",

        // ---------------- Acid Techno: distorted, driving
        "Acid Techno|Stomp 303|n=G1 pa=40 pt=40 sn=0.4 d=340 s=0.12 ck=Noise cl=0.4 ct=3500 sat=Overdrive dr=20 lp=12000 hp=30",
        "Acid Techno|Hard Floor|n=A1 pa=42 pt=35 sn=0.45 d=300 s=0.1 ck=Snap cl=0.45 sat=Hard-Clip dr=22 lp=11000 hp=30",
        "Acid Techno|Rusty Pipe|n=F#1 pa=36 pt=45 sn=0.3 w=Warm d=380 s=0.2 r=250 ck=Beater cl=0.4 ct=3000 sat=Fold dr=14 lp=9000",
        "Acid Techno|Squat Party|n=G#1 pa=44 pt=30 sn=0.5 d=280 s=0.1 ck=Noise cl=0.5 ct=5000 clen=8 sat=Tube dr=24",
        "Acid Techno|Distort Daddy|n=F1 pa=38 pt=50 sn=0.35 d=420 s=0.25 r=300 ck=Thump cl=0.4 sat=Overdrive dr=26 lp=8000",
        "Acid Techno|Crushed Acid|n=A#1 pa=40 pt=38 sn=0.4 d=320 s=0.1 ck=Tick cl=0.35 sat=Bitcrush dr=12 mx=0.6",

        // ---------------- Minimal Techno: short, dry, clicky
        "Minimal Techno|Micro Click|n=A1 pa=30 pt=25 pc=4 sn=0.5 h=10 d=180 s=0 r=60 ck=Tick cl=0.5 ct=6000 clen=3 sat=Soft dr=3 hp=35",
        "Minimal Techno|Dry Pulse|n=G1 pa=26 pt=30 sn=0.35 h=10 d=220 s=0 ck=Tick cl=0.35 ct=4000 clen=4 sat=Off",
        "Minimal Techno|Plastic Kick|n=A#1 pa=34 pt=22 sn=0.45 w=Triangle h=8 d=160 s=0 ck=Snap cl=0.4 ct=7000 sat=Soft dr=4",
        "Minimal Techno|Berlin Minimal|n=G#1 pa=28 pt=35 sn=0.3 h=12 d=250 s=0.05 r=80 ck=Noise cl=0.25 ct=8000 clen=3 sat=Tape dr=4 lp=12000",
        "Minimal Techno|Tick Tock|n=B1 pa=32 pt=20 pc=5 sn=0.6 h=5 d=140 s=0 ck=Tick cl=0.6 ct=5000 clen=2 sat=Off hp=40",
        "Minimal Techno|Rubber Floor|n=F#1 pa=24 pt=40 sn=0.25 w=Warm h=10 d=230 s=0 ck=Thump cl=0.3 ct=4000 sat=Tube dr=5",

        // ---------------- Dub Techno: deep, long, dark, soft attack
        "Dub Techno|Deep Channel|n=F1 pa=24 pt=70 pc=2.5 sn=0.1 sub=0.3 sd=900 d=600 s=0.25 r=500 ck=Off sat=Tape dr=6 lp=3500 hp=22",
        "Dub Techno|Echo Chamber|n=E1 pa=22 pt=80 sn=0.05 sub=0.25 sd=1000 d=700 s=0.3 r=600 ck=Thump cl=0.2 ct=2500 sat=Tape dr=5 lp=2500",
        "Dub Techno|Fog Kick|n=F#1 pa=26 pt=65 sn=0.1 w=Warm d=550 s=0.2 r=450 ck=Noise cl=0.1 ct=3000 clen=8 sat=Tube dr=4 lp=4000",
        "Dub Techno|Chord Bed|n=D#1 pa=20 pt=90 sn=0.05 sub=0.35 sd=1200 d=800 s=0.3 r=700 ck=Off sat=Soft dr=3 lp=3000 hp=18",
        "Dub Techno|Sub Station|n=E1 pa=18 pt=100 pc=2 sn=0.05 sub=0.4 sd=1100 d=650 s=0.2 r=500 ck=Beater cl=0.15 ct=1800 sat=Tape dr=8 lp=2800",
        "Dub Techno|Hazy Pulse|n=G1 pa=28 pt=60 sn=0.1 d=500 s=0.2 r=400 ck=Noise cl=0.15 ct=2000 sat=Tape dr=7 lp=5000",

        // ---------------- Trance: big pitch sweep, bright click, tight body
        "Trance|Uplifter|n=A1 pa=46 pt=30 pc=4 sn=0.6 h=15 d=240 s=0.05 r=120 ck=Beater cl=0.5 ct=4500 clen=10 sat=Soft dr=8 hp=32",
        "Trance|Euro Punch|n=A#1 pa=48 pt=28 sn=0.7 h=12 d=220 s=0.05 ck=Snap cl=0.5 ct=6000 sat=Hard-Clip dr=6 hp=35",
        "Trance|Psy Knock|n=B1 pa=40 pt=25 pc=5 sn=0.6 h=8 d=180 s=0 r=50 ck=Tick cl=0.55 ct=5000 clen=4 sat=Hard-Clip dr=10 hp=40",
        "Trance|Anthem Kick|n=G#1 pa=44 pt=35 sn=0.55 sub=0.2 d=280 s=0.08 ck=Beater cl=0.45 ct=4000 sat=Tube dr=7 hp=30",
        "Trance|Goa Thump|n=C2 pa=38 pt=22 pc=4 sn=0.5 h=8 d=170 s=0 ck=Tick cl=0.6 ct=4500 clen=3 sat=Soft dr=10 hp=45",
        "Trance|Hard Trance|n=A1 pa=50 pt=30 sn=0.6 d=300 s=0.15 r=180 ck=Snap cl=0.55 sat=Overdrive dr=16 hp=35",

        // ---------------- Disco: higher, shorter, acoustic-style beater, little pitch drop
        "Disco|Mirror Ball|n=C2 pa=12 pt=40 pc=2 sn=0.1 w=Triangle h=5 d=220 s=0 r=60 ck=Beater cl=0.5 ct=2500 clen=14 sat=Tape dr=6 lp=8000 hp=40",
        "Disco|Philly Beater|n=D2 pa=10 pt=35 sn=0.1 w=Triangle h=5 d=180 s=0 ck=Beater cl=0.55 ct=3000 clen=12 sat=Tape dr=5 lp=7000 hp=40",
        "Disco|Nu Disco|n=A#1 pa=24 pt=45 sn=0.2 d=280 s=0.05 ck=Thump cl=0.4 ct=3500 sat=Tube dr=7 lp=10000 hp=30",
        "Disco|Roller Rink|n=B1 pa=16 pt=40 sn=0.1 w=Warm h=5 d=240 s=0 ck=Beater cl=0.45 ct=2000 sat=Tape dr=8 lp=6500 hp=35",
        "Disco|Loft Kick|n=C#2 pa=14 pt=30 sn=0.1 w=Triangle h=5 d=200 s=0 ck=Noise cl=0.35 ct=2500 clen=10 sat=Tape dr=4 lp=9000 hp=40",
        "Disco|French Touch|n=A1 pa=28 pt=50 sn=0.25 d=300 s=0.08 ck=Beater cl=0.4 ct=3000 sat=Hard-Clip dr=10 lp=9000 hp=30",

        // ---------------- Tech House: punchy with a fat sub
        "Tech House|Groove Machine|n=G1 pa=36 pt=45 sn=0.3 sub=0.3 sd=420 d=300 s=0.1 r=150 ck=Tick cl=0.35 ct=4000 sat=Soft dr=7 hp=28",
        "Tech House|Bouncy Low End|n=F#1 pa=34 pt=50 sn=0.3 sub=0.35 sd=480 d=320 s=0.1 ck=Thump cl=0.3 ct=3500 sat=Tube dr=6",
        "Tech House|Rolling Tech|n=A1 pa=38 pt=40 sn=0.35 sub=0.15 d=260 s=0.05 ck=Noise cl=0.35 ct=6000 clen=5 sat=Hard-Clip dr=6",
        "Tech House|Ibiza Peak|n=G#1 pa=40 pt=38 sn=0.4 sub=0.25 d=290 s=0.1 ck=Snap cl=0.4 ct=5000 sat=Soft dr=9",
        "Tech House|Fat Tech|n=F1 pa=32 pt=55 sn=0.25 w=Warm sub=0.3 sd=500 d=350 s=0.12 ck=Tick cl=0.3 sat=Tape dr=8",
        "Tech House|Punchy Jack|n=A#1 pa=36 pt=35 sn=0.35 sub=0.2 d=240 s=0 ck=Beater cl=0.4 ct=4500 sat=Tube dr=8 hp=32",

        // ---------------- Techno
        "Techno|Detroit Steel|n=G1 pa=36 pt=45 sn=0.3 d=380 s=0.12 r=250 ck=Noise cl=0.35 ct=4000 sat=Tube dr=10 lp=12000",
        "Techno|Warehouse Rumble|n=F1 pa=34 pt=55 sn=0.3 sub=0.2 sd=700 d=450 s=0.25 r=400 ck=Thump cl=0.3 sat=Tape dr=12 lp=8000",
        "Techno|Peak Time|n=G#1 pa=40 pt=40 sn=0.4 d=330 s=0.1 ck=Snap cl=0.4 sat=Hard-Clip dr=10 hp=28",
        "Techno|Industrial|n=F#1 pa=38 pt=45 sn=0.35 w=Warm d=360 s=0.15 ck=Noise cl=0.45 ct=3000 sat=Overdrive dr=16 lp=10000",
        "Techno|Hypnotic|n=E1 pa=30 pt=60 sn=0.2 d=420 s=0.2 r=350 ck=Tick cl=0.25 sat=Soft dr=8 lp=9000",
        "Techno|Concrete|n=A1 pa=38 pt=38 sn=0.4 d=300 s=0.1 ck=Beater cl=0.4 sat=Tube dr=14",

        // ---------------- Hard Techno: heavy drive, rumbling tail
        "Hard Techno|Rumble Tank|n=F1 pa=40 pt=45 sn=0.5 sub=0.2 sd=900 d=320 s=0.4 r=600 ck=Snap cl=0.5 sat=Hard-Clip dr=26 lp=9000 hp=30",
        "Hard Techno|Schranz|n=G1 pa=44 pt=35 sn=0.5 d=260 s=0.3 r=400 ck=Noise cl=0.55 ct=4000 sat=Overdrive dr=30 lp=10000 hp=30",
        "Hard Techno|Distorted Tail|n=E1 pa=38 pt=50 sn=0.4 w=Warm d=350 s=0.45 r=700 ck=Beater cl=0.45 sat=Fold dr=18 lp=6000",
        "Hard Techno|Gabber Lite|n=A1 pa=48 pt=30 pc=4 sn=0.6 d=300 s=0.5 r=500 ck=Snap cl=0.5 sat=Hard-Clip dr=34 lp=8000 hp=35",
        "Hard Techno|Warehouse 140|n=F#1 pa=42 pt=40 sn=0.5 d=280 s=0.35 r=450 ck=Tick cl=0.5 sat=Tube dr=24 hp=30",
        "Hard Techno|Bunker Boom|n=D#1 pa=36 pt=55 sn=0.4 sub=0.3 sd=1000 d=400 s=0.4 r=650 ck=Thump cl=0.4 sat=Overdrive dr=22 lp=7000",

        // ---------------- Melodic Techno: deep, round, sub-heavy, gentle top
        "Melodic Techno|After Hours|n=F1 pa=30 pt=60 sn=0.2 sub=0.3 sd=600 d=400 s=0.15 r=300 ck=Tick cl=0.25 ct=3500 sat=Tape dr=6 lp=9000",
        "Melodic Techno|Cinematic|n=E1 pa=28 pt=70 sn=0.15 sub=0.35 sd=700 d=450 s=0.2 r=350 ck=Thump cl=0.25 sat=Soft dr=5 lp=7000",
        "Melodic Techno|Arp Floor|n=G1 pa=34 pt=50 sn=0.25 sub=0.15 d=360 s=0.1 ck=Noise cl=0.2 ct=6000 clen=5 sat=Tube dr=7",
        "Melodic Techno|Dark Matter|n=D#1 pa=26 pt=80 sn=0.1 sub=0.4 sd=800 d=500 s=0.2 r=400 ck=Off sat=Tape dr=8 lp=5000",
        "Melodic Techno|Lumen|n=F#1 pa=32 pt=55 sn=0.2 sub=0.2 d=380 s=0.12 ck=Tick cl=0.3 ct=5000 sat=Soft dr=6",
        "Melodic Techno|Pulse Wave|n=G#1 pa=36 pt=45 sn=0.3 sub=0.2 d=340 s=0.1 ck=Beater cl=0.3 sat=Tube dr=8",

        // ---------------- Afro House: organic, rounder, woody transient
        "Afro House|Djembe Floor|n=A1 pa=24 pt=55 sn=0.15 w=Triangle d=300 s=0.05 ck=Thump cl=0.4 ct=4000 sat=Tape dr=6 lp=8000",
        "Afro House|Organic Kick|n=G1 pa=22 pt=60 sn=0.1 w=Warm sub=0.2 d=340 s=0.08 ck=Beater cl=0.35 ct=2500 sat=Tape dr=5 lp=7000",
        "Afro House|Tribal Pulse|n=A#1 pa=28 pt=45 sn=0.2 d=280 s=0.05 ck=Noise cl=0.3 ct=3000 clen=10 sat=Tube dr=6",
        "Afro House|Savanna|n=F#1 pa=26 pt=65 sn=0.15 sub=0.3 sd=500 d=360 s=0.1 ck=Thump cl=0.3 sat=Soft dr=4 lp=9000",
        "Afro House|Log Drum Kick|n=B1 pa=20 pt=50 sn=0.1 w=Triangle d=260 s=0 ck=Tick cl=0.3 ct=2500 sat=Tape dr=7",
        "Afro House|Sunset Shaker|n=G#1 pa=30 pt=50 sn=0.2 sub=0.15 d=320 s=0.08 ck=Beater cl=0.35 sat=Tube dr=6",

        // ---------------- UK Garage: short, skippy, with weight
        "UK Garage|2-Step Knock|n=B1 pa=30 pt=35 sn=0.35 d=220 s=0 ck=Tick cl=0.4 ct=5000 sat=Soft dr=5 hp=35",
        "UK Garage|Speed Garage|n=A1 pa=34 pt=40 sn=0.35 sub=0.3 sd=500 d=280 s=0.05 ck=Snap cl=0.4 sat=Tube dr=8",
        "UK Garage|Shuffle Kick|n=C2 pa=28 pt=30 sn=0.3 w=Triangle d=200 s=0 ck=Beater cl=0.4 ct=3500 sat=Tape dr=6 hp=35",
        "UK Garage|Bass Weight|n=G1 pa=30 pt=45 sn=0.25 sub=0.35 sd=600 d=300 s=0.05 ck=Tick cl=0.3 sat=Soft dr=6",
        "UK Garage|Club Garage|n=A#1 pa=32 pt=38 sn=0.35 d=240 s=0.03 ck=Noise cl=0.35 ct=5000 clen=6 sat=Hard-Clip dr=6",
        "UK Garage|Skippy|n=C#2 pa=26 pt=28 sn=0.4 d=180 s=0 ck=Tick cl=0.45 ct=6000 clen=3 sat=Off hp=40",

        // ---------------- Electro: 808-flavoured, longer bodies
        "Electro|808 Electro|n=F#1 pa=14 pt=60 pc=2 sn=0.2 d=700 s=0.2 r=400 ck=Tick cl=0.3 ct=3000 clen=3 sat=Soft dr=4",
        "Electro|Miami Boom|n=E1 pa=12 pt=70 pc=2 sn=0.15 d=900 s=0.3 r=600 ck=Off sat=Tube dr=6",
        "Electro|Robot Kick|n=G1 pa=24 pt=40 sn=0.3 w=Warm d=450 s=0.1 ck=Snap cl=0.35 sat=Bitcrush dr=10 mx=0.5",
        "Electro|Breakdance|n=A1 pa=18 pt=50 sn=0.25 d=400 s=0.05 ck=Tick cl=0.35 ct=4000 sat=Overdrive dr=8",
        "Electro|Deep Sea|n=F1 pa=16 pt=60 pc=2 sn=0.15 d=600 s=0.2 r=400 ck=Thump cl=0.25 sat=Tape dr=6 lp=7000",
        "Electro|Electro Punch|n=G#1 pa=26 pt=38 sn=0.35 d=350 s=0.08 ck=Beater cl=0.4 sat=Hard-Clip dr=8",

        // ---------------- Hip-Hop / 808: long tuned booms and dusty kicks
        "Hip-Hop / 808|Long 808|n=D1 pa=12 pt=60 pc=2 sn=0.1 tm=Gate d=1500 s=0.6 r=800 ck=Off sat=Soft dr=8 hp=18",
        "Hip-Hop / 808|Trap Boom|n=C#1 pa=14 pt=50 pc=2 sn=0.15 d=1800 s=0.5 r=900 ck=Tick cl=0.2 ct=3000 clen=3 sat=Tube dr=12 hp=18",
        "Hip-Hop / 808|Boom Bap|n=A1 pa=18 pt=40 sn=0.2 w=Triangle d=280 s=0 ck=Beater cl=0.5 ct=2200 clen=15 sat=Tape dr=10 lp=7000 hp=35",
        "Hip-Hop / 808|Distorted 808|n=E1 pa=10 pt=70 pc=2 sn=0.1 d=1200 s=0.5 r=700 ck=Off sat=Overdrive dr=20 lp=8000 hp=20",
        "Hip-Hop / 808|Lo-fi Kick|n=G1 pa=16 pt=45 sn=0.15 w=Warm d=300 s=0 ck=Noise cl=0.3 ct=2000 clen=12 sat=Bitcrush dr=14 mx=0.7 lp=5000 hp=30",
        "Hip-Hop / 808|Sliding Sub|n=D#1 pa=7 pt=120 pc=1.5 sn=0.05 d=1400 s=0.55 r=800 ck=Off sat=Soft dr=6 hp=18",

        // ---------------- Drum & Bass: fast, punchy, clicky
        "Drum & Bass|Liquid Punch|n=C2 pa=36 pt=28 pc=4 sn=0.5 d=200 s=0 ck=Tick cl=0.5 ct=5000 clen=4 sat=Soft dr=8 hp=35",
        "Drum & Bass|Neuro Kick|n=A#1 pa=40 pt=25 pc=4 sn=0.6 d=180 s=0 ck=Snap cl=0.55 sat=Hard-Clip dr=14 hp=40",
        "Drum & Bass|Jungle Boom|n=A1 pa=24 pt=45 sn=0.25 w=Triangle d=300 s=0.05 ck=Beater cl=0.45 ct=3000 sat=Tape dr=10 lp=8000",
        "Drum & Bass|Roller|n=B1 pa=34 pt=30 sn=0.45 d=220 s=0 ck=Tick cl=0.45 sat=Tube dr=10 hp=35",
        "Drum & Bass|Halftime Weight|n=G1 pa=30 pt=40 sn=0.4 sub=0.35 sd=600 d=320 s=0.05 ck=Snap cl=0.4 sat=Soft dr=10",
        "Drum & Bass|Break Kick|n=C#2 pa=20 pt=35 sn=0.2 w=Triangle d=200 s=0 ck=Noise cl=0.4 ct=2500 clen=12 sat=Tape dr=8 lp=9000 hp=35",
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

// note name like "F1", "F#1", "Bb0" or a plain MIDI number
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
    return (oct + 1) * 12 + pc;
}

inline const std::map<std::string, int>& keyAliases()
{
    static const std::map<std::string, int> m {
        { "n", pNote }, { "fi", pFine }, { "fm", pFollowMidi }, { "pa", pPitchAmt }, { "pt", pPitchTime },
        { "pc", pPitchCurve }, { "sn", pSnap }, { "w", pWave }, { "ph", pPhase }, { "sub", pSubLevel },
        { "sd", pSubDecay }, { "a", pAttack }, { "h", pHold }, { "d", pDecay }, { "dc", pDecayCurve },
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
            for (auto& ch : val) if (ch == '-') ch = ' ';
            int idx = -1;
            for (size_t c = 0; c < spec.choices.size(); ++c) if (spec.choices[c] == val) idx = (int) c;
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
