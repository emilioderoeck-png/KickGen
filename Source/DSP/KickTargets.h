#pragma once
// What makes a kick hit, measured over time (v1.5). The numbers come from clean reference kicks (909, club house and
// techno samples): the loudest point is right at the start, the first cycles are fat, the pitch falls from 2.5-6x the
// note to the note within ~80 ms, and the tail is a clean sine.
//
// The library fitter, the tests and "Generate kick" all judge a kick with these same checks.

#include "KickEngine.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace kg
{

// energy of x between hpHz and lpHz (0 = open), 4th-order filters
inline double bandEnergy(const std::vector<float>& x, double fs, double hpHz, double lpHz)
{
    Svf a, b, c, d;
    if (hpHz > 0) { a.set(hpHz, 0.5412, fs); b.set(hpHz, 1.3066, fs); }
    if (lpHz > 0) { c.set(lpHz, 0.5412, fs); d.set(lpHz, 1.3066, fs); }
    double e = 0, l, bp, h;
    for (float s : x)
    {
        double y = s;
        if (hpHz > 0) { a.tick(y, l, bp, h); y = h; b.tick(y, l, bp, h); y = h; }
        if (lpHz > 0) { c.tick(y, l, bp, h); y = l; d.tick(y, l, bp, h); y = l; }
        e += y * y;
    }
    return e + 1e-20;
}

struct TimeStats
{
    double peak = 0;                 // largest sample, linear
    double peakMs = 0;               // when it happens
    double rms10 = -99, rms50 = -99, rms100 = -99, rms200 = -99;   // dB re peak
    double env[8] = {};              // window peaks, dB re peak: 0-2, 2-5, 5-10, 10-20, 20-40, 40-80, 80-150, 150-300 ms
    double finalHz = 0;              // where the pitch ends up (150-250 ms, or the last clear cycles of a short kick)
    double ratio3 = 0, ratio20 = 0, ratio50 = 0, ratio80 = 0;     // pitch at 3/20/50/80 ms, as a multiple of finalHz
    double band[5] = { -99, -99, -99, -99, -99 };   // share of energy (dB re total): <60 Hz, 60-120, 120-300, 300-2k, >2k
};

inline TimeStats measureTime(const std::vector<float>& x, double fs)
{
    TimeStats s;
    const size_t n = x.size();
    auto at = [&](double ms) { return std::min(n, (size_t) (ms * 0.001 * fs)); };
    for (size_t i = 0; i < n; ++i)
        if (std::fabs(x[i]) > s.peak) { s.peak = std::fabs(x[i]); s.peakMs = (double) i / fs * 1000.0; }
    if (s.peak < 1e-6) return s;

    auto rms = [&](double ms)
    {
        const size_t m = (size_t) (ms * 0.001 * fs);
        double e = 0;
        for (size_t i = 0; i < std::min(m, n); ++i) e += (double) x[i] * x[i];
        return 10.0 * std::log10(e / (double) m + 1e-20) - 20.0 * std::log10(s.peak);
    };
    s.rms10 = rms(10); s.rms50 = rms(50); s.rms100 = rms(100); s.rms200 = rms(200);

    const double win[9] = { 0, 2, 5, 10, 20, 40, 80, 150, 300 };
    for (int w = 0; w < 8; ++w)
    {
        double m = 0;
        for (size_t i = at(win[w]); i < at(win[w + 1]); ++i) m = std::max(m, (double) std::fabs(x[i]));
        s.env[w] = 20.0 * std::log10(m / s.peak + 1e-9);
    }

    // pitch from zero crossings, after a short moving average so click noise does not add crossings
    const size_t k = std::max<size_t>(1, (size_t) (fs / 3000.0));
    std::vector<double> zc;            // crossing times, seconds
    std::vector<double> loud;          // largest |sample| before each crossing
    double acc = 0, prev = 0, most = 0;
    for (size_t i = 0; i < n + k / 2; ++i)
    {
        if (i < n) acc += x[i];
        if (i >= k && i - k < n) acc -= x[i - k];
        if (i < k / 2) continue;
        const size_t c = i - k / 2;    // centre of the average
        const double v = acc / (double) k;
        if (c < n) most = std::max(most, (double) std::fabs(x[c]));
        if (c > 0 && (v < 0) != (prev < 0))
        {
            zc.push_back(((double) (c - 1) + prev / (prev - v)) / fs);
            loud.push_back(most);
            most = 0;
        }
        prev = v;
    }
    std::vector<double> tm, hz, amp, full;
    for (size_t i = 1; i < zc.size(); ++i)
    {
        tm.push_back(0.5 * (zc[i] + zc[i - 1]));
        hz.push_back(0.5 / std::max(zc[i] - zc[i - 1], 1.0 / fs));
        amp.push_back(loud[i]);
        // whole periods for the final pitch, so a lopsided (tube) wave does not bias it
        full.push_back(i >= 2 ? 1.0 / std::max(zc[i] - zc[i - 2], 1.0 / fs) : 0.0);
    }
    if (hz.empty()) return s;
    std::vector<double> late;
    for (size_t i = 1; i < full.size(); ++i)
        if (tm[i] > 0.15 && tm[i] < 0.25 && amp[i] > s.peak * 0.01) late.push_back(full[i]);
    if (late.size() < 6)
    {
        late.clear();
        for (size_t i = full.size(); i-- > 1 && late.size() < 4;)
            if (amp[i] > s.peak * 0.01) late.push_back(full[i]);
    }
    if (late.empty()) return s;
    std::sort(late.begin(), late.end());
    s.finalHz = 0.5 * (late[(late.size() - 1) / 2] + late[late.size() / 2]);

    auto ratioAt = [&](double t)
    {
        size_t best = 0;
        for (size_t i = 1; i < tm.size(); ++i) if (std::fabs(tm[i] - t) < std::fabs(tm[best] - t)) best = i;
        return hz[best] / s.finalHz;
    };
    s.ratio3 = ratioAt(0.003); s.ratio20 = ratioAt(0.020); s.ratio50 = ratioAt(0.050); s.ratio80 = ratioAt(0.080);
    const double total = bandEnergy(x, fs, 0, 0);
    const double edge[6] = { 0, 60, 120, 300, 2000, 0 };
    for (int b = 0; b < 5; ++b) s.band[b] = 10.0 * std::log10(bandEnergy(x, fs, edge[b], edge[b + 1]) / total);
    return s;
}

// One target: `value` must lie in [lo, hi]; `step` is how much of a miss counts as 1 penalty point.
struct TargetCheck
{
    const char* name;
    double value, lo, hi, step;
    double miss(double margin = 0.0) const
    {
        return std::max(0.0, lo + margin * step - value) / step + std::max(0.0, value - (hi - margin * step)) / step;
    }
};

// Dub Techno and Electro may ring longer, Minimal Techno may be shorter. Dub, Electro and Disco are meant to be
// darker or brighter than the references, so the balance of the low and mid bands is not held against them.
inline std::vector<TargetCheck> targetChecks(const TimeStats& s, const std::string& genre, double noteHz)
{
    const bool longKick = genre == "Dub Techno" || genre == "Electro";
    const bool shortKick = genre == "Minimal Techno";
    std::vector<TargetCheck> c {
        { "loudest sample (ms)",      s.peakMs,  0.0,  15.0, 2.0 },
        { "RMS first 10 ms (dB)",     s.rms10,  -4.5,   0.0, 0.5 },
        { "RMS first 100 ms (dB)",    s.rms100, shortKick ? -10.5 : -9.0, -4.5, 0.5 },
        { "final pitch (% off note)", s.finalHz > 0 ? 100.0 * (s.finalHz / noteHz - 1.0) : -100.0, -2.0, 2.0, 0.5 },
        { "pitch ratio at 1-5 ms",    s.ratio3,  2.5,   6.0, 0.2 },
        { "pitch ratio at 20 ms",     s.ratio20, 1.2,   3.5, 0.1 },
        { "pitch ratio at 50 ms",     s.ratio50, 0.0,   1.8, 0.1 },
        { "pitch ratio at 80 ms",     s.ratio80, 0.0,   1.3, 0.05 },
        { "peak 80-150 ms (dB)",      s.env[6], shortKick ? -24.0 : -12.0, longKick ? -1.5 : -4.0, 1.0 },
        { "peak 150-300 ms (dB)",     s.env[7], -200.0, longKick ? -5.0 : -10.0, 1.0 },
        { "energy above 2 kHz (dB)",  s.band[4], -200.0, -25.0, 1.0 },
    };
    if (! longKick && genre != "Disco")
    {
        // the energy balance of the reference kicks (share of the total), loosely
        c.push_back({ "energy below 60 Hz (dB)", s.band[0], -10.5, -2.5, 1.0 });
        c.push_back({ "energy 60-120 Hz (dB)",   s.band[1],  -8.4, -0.4, 1.0 });
        c.push_back({ "energy 120-300 Hz (dB)",  s.band[2],  -9.6, -1.6, 1.0 });
        c.push_back({ "energy 300-2k Hz (dB)",   s.band[3], -21.6, -7.6, 1.0 });
    }
    return c;
}

inline double targetPenalty(const TimeStats& s, const std::string& genre, double noteHz, double margin = 0.0)
{
    double p = 0;
    for (auto& c : targetChecks(s, genre, noteHz)) p += c.miss(margin);
    return p;
}

} // namespace kg
