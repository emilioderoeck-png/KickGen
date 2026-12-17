#pragma once
// "Generate kick": builds a new kick for a chosen genre.
//
// Each genre's profile is learnt from the factory kicks of that genre: for every parameter the generator knows the
// range the genre's kicks use (widened a little so it can go beyond them) and its typical value; for the menus
// (wave, click, saturation, trigger) it knows how often each choice is used. VARIATION blends from the genre's typical
// kick (0) to anything inside the range (1). Locks keep parts of the current kick untouched.
//
// The note is always a whole semitone (fine = 0), so a generated kick is always in tune.

#include "KickLibrary.h"
#include "KickEngine.h"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

namespace kg
{

struct GenLocks
{
    bool pitch = false;       // note, fine, follow MIDI
    bool envelope = false;    // attack, hold, decay, curve, sustain, release, trigger
    bool click = false;       // click layer
    bool saturation = false;  // saturation type, drive, mix
};

struct ParamRange
{
    float lo = 0, hi = 0, typical = 0;
    bool log = false;
    std::vector<float> weights;   // choices only
};

struct GenreProfile
{
    std::string genre;
    std::array<ParamRange, NumParams> r;
};

inline bool isLogParam(int p)
{
    const auto& s = specs()[(size_t) p];
    return s.type == PType::Float && s.centre > 0.0f && s.min > 0.0f;
}

// parameters the generator never touches (performance and output settings)
inline bool isGenerated(int p)
{
    switch (p)
    {
        case pFine: case pFollowMidi: case pVelSens: case pLevel: case pOutClip: return false;
        default: return true;
    }
}

inline bool isLockedBy(int p, const GenLocks& l)
{
    switch (p)
    {
        case pNote: case pFine: case pFollowMidi: return l.pitch;
        case pAttack: case pHold: case pDecay: case pDecayCurve: case pSustain: case pRelease: case pTrigMode:
            return l.envelope;
        case pClickType: case pClickLevel: case pClickTone: case pClickLength: return l.click;
        case pSatType: case pDrive: case pSatMix: return l.saturation;
        default: return false;
    }
}

inline GenreProfile buildProfile(const std::string& genre)
{
    GenreProfile g;
    g.genre = genre;
    std::vector<const KickSettings*> ks;
    for (auto& pr : factoryPresets()) if (pr.genre == genre) ks.push_back(&pr.settings);
    KickSettings def;
    if (ks.empty()) ks.push_back(&def);

    for (int p = 0; p < NumParams; ++p)
    {
        const auto& s = specs()[(size_t) p];
        auto& r = g.r[(size_t) p];
        if (s.type == PType::Choice)
        {
            r.weights.assign(s.choices.size(), 0.0f);
            for (auto* k : ks) r.weights[(size_t) k->i(p)] += 1.0f;
            int best = 0;
            for (size_t c = 0; c < r.weights.size(); ++c) if (r.weights[c] > r.weights[(size_t) best]) best = (int) c;
            r.typical = (float) best;
            // a little chance for choices the genre never uses (not for the trigger mode)
            if (p != pTrigMode) for (auto& w : r.weights) w += 0.12f;
            r.lo = s.min; r.hi = s.max;
            continue;
        }
        r.log = isLogParam(p);
        auto fwd = [&](float x) { return r.log ? std::log(x) : x; };
        auto inv = [&](float x) { return r.log ? std::exp(x) : x; };
        float lo = 1e30f, hi = -1e30f, sum = 0;
        for (auto* k : ks) { const float x = fwd((*k)[p]); lo = std::min(lo, x); hi = std::max(hi, x); sum += x; }
        const float mean = sum / (float) ks.size();
        float pad;
        if (p == pNote) pad = 1.0f;
        else if (r.log) pad = std::max((hi - lo) * 0.2f, 0.08f);
        else pad = std::max((hi - lo) * 0.2f, (s.max - s.min) * 0.03f);
        r.lo = std::max(s.min, inv(lo - pad));
        r.hi = std::min(s.max, inv(hi + pad));
        r.typical = inv(mean);
    }
    return g;
}

inline const GenreProfile& profileFor(int genre)
{
    static const std::vector<GenreProfile> all = []
    {
        std::vector<GenreProfile> v;
        for (auto& g : genreNames()) v.push_back(buildProfile(g));
        return v;
    }();
    return all[(size_t) std::clamp(genre, 0, (int) all.size() - 1)];
}

struct GenRng
{
    uint64_t s;
    explicit GenRng(uint64_t seed) : s(seed * 0x9E3779B97F4A7C15ull + 0x632BE59BD9B4E019ull) {}
    uint64_t next() { s ^= s >> 12; s ^= s << 25; s ^= s >> 27; return s * 2685821657736338717ull; }
    float uni() { return (float) ((next() >> 11) * (1.0 / 9007199254740992.0)); }
};

inline int pickWeighted(const std::vector<float>& w, float u)
{
    float total = 0;
    for (float x : w) total += x;
    float acc = 0;
    for (size_t i = 0; i < w.size(); ++i) { acc += w[i]; if (u * total < acc) return (int) i; }
    return (int) w.size() - 1;
}

// Sets LEVEL so the kick peaks at -1 dBFS (through the clipper), like a finished kick sample.
inline void normaliseLevel(KickSettings& k, double peakDb = -1.0)
{
    const double want = std::pow(10.0, peakDb / 20.0);
    for (int it = 0; it < 3; ++it)
    {
        const auto x = renderKick(k, 44100.0, 2.0);
        float pk = 0; for (float v : x) pk = std::max(pk, std::fabs(v));
        if (pk < 1.0e-5f) return;
        k.set(pLevel, k[pLevel] + (float) (20.0 * std::log10(want / pk)));
    }
}

inline KickSettings generateKick(int genre, float variation, const GenLocks& locks, const KickSettings& current, uint64_t seed)
{
    const auto& g = profileFor(genre);
    GenRng rng(seed);
    variation = std::clamp(variation, 0.0f, 1.0f);
    KickSettings k = current;
    for (int p = 0; p < NumParams; ++p)
    {
        if (! isGenerated(p) || isLockedBy(p, locks)) continue;
        const auto& s = specs()[(size_t) p];
        const auto& r = g.r[(size_t) p];
        if (s.type == PType::Choice)
        {
            const float u = rng.uni();
            const int choice = rng.uni() < variation ? pickWeighted(r.weights, u) : (int) r.typical;
            k.set(p, (float) choice);
            continue;
        }
        float x;
        const float u = rng.uni();
        if (r.log)
        {
            const float a = std::log(r.lo), b = std::log(r.hi), t = std::log(std::max(r.typical, 1e-6f));
            x = std::exp(t + (a + (b - a) * u - t) * variation);
        }
        else
        {
            const float t = r.typical;
            x = t + (r.lo + (r.hi - r.lo) * u - t) * variation;
        }
        k.set(p, x);
    }
    if (! locks.pitch) k.set(pFine, 0.0f);
    // keep generated kicks musical: sustain only when the release can carry it, sub decay at least the body's decay
    if (! locks.envelope && k[pSustain] < 0.02f) k.set(pSustain, 0.0f);
    if (k[pSubLevel] < 0.04f) k.set(pSubLevel, 0.0f);
    else if (k[pSubDecay] < k[pDecay] * 0.8f) k.set(pSubDecay, k[pDecay] * (1.0f + 0.5f * rng.uni()));
    normaliseLevel(k);
    return k;
}

// Small random nudge around the current kick (amount 0..1 of each knob's travel; times and frequencies move in octaves).
inline KickSettings mutateKick(const KickSettings& current, float amount, const GenLocks& locks, uint64_t seed)
{
    GenRng rng(seed);
    KickSettings k = current;
    for (int p = 0; p < NumParams; ++p)
    {
        if (! isGenerated(p) || isLockedBy(p, locks) || p == pNote) continue;
        const auto& s = specs()[(size_t) p];
        if (s.type == PType::Choice)
        {
            if (p != pTrigMode && rng.uni() < amount * 0.35f) k.set(p, (float) (int) (rng.uni() * (float) s.choices.size()));
            continue;
        }
        const float d = (rng.uni() * 2.0f - 1.0f) * amount;
        if (isLogParam(p)) k.set(p, k[p] * std::pow(2.0f, d * 1.5f));
        else k.set(p, k[p] + d * (s.max - s.min) * 0.5f);
    }
    normaliseLevel(k);
    return k;
}

} // namespace kg
