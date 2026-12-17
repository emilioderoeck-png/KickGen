#pragma once
// Measurements of a rendered kick, shared by tests/analyse_kicks.cpp and tests/test_kickgen.cpp.
#include "KickEngine.h"
#include <cmath>
#include <vector>

namespace kg
{

struct KickStats
{
    double t20, t40, top, mid, peakDb, peakHz, punch, knock, atkTop, oomph;
    double rmsDb;                 // RMS of the first 150 ms, dBFS (how loud it hits)
    double band[5];               // share of energy (dB re total) below 60 Hz, 60-120, 120-300, 300-2k, above 2k
};

// magnitude spectrum (dB) of the first 400 ms at 20..300 Hz, Hann windowed
static std::vector<double> lowSpectrum(const std::vector<float>& x, double fs, std::vector<double>& freqs)
{
    const size_t n = std::min(x.size(), (size_t) (0.4 * fs));
    std::vector<double> out;
    freqs.clear();
    for (double f = 20.0; f <= 300.0; f += 2.0)
    {
        double re = 0, im = 0;
        for (size_t i = 0; i < n; ++i)
        {
            // half Hann: keeps the attack, fades the end
            const double w = 0.5 + 0.5 * std::cos(3.141592653589793 * (double) i / (double) n);
            const double ph = 6.283185307179586 * f * (double) i / fs;
            re += x[i] * w * std::cos(ph); im -= x[i] * w * std::sin(ph);
        }
        freqs.push_back(f);
        out.push_back(10.0 * std::log10(re * re + im * im + 1e-20));
    }
    return out;
}

static double bandEnergy(const std::vector<float>& x, double fs, double hpHz, double lpHz)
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

static KickStats analyseSamples(const std::vector<float>& x, double fs, double f0);

static KickStats analyse(const KickSettings& k, double fs)
{
    return analyseSamples(renderKick(k, fs, 4.0), fs, fundamentalHz(k));
}

// f0 <= 0: take the strongest low frequency as the note (for samples)
static KickStats analyseSamples(const std::vector<float>& x, double fs, double f0)
{
    KickStats s {};
    const int win = (int) (0.005 * fs);
    std::vector<double> env;
    for (size_t i = 0; i + (size_t) win <= x.size(); i += (size_t) win)
    {
        double e = 0;
        for (int j = 0; j < win; ++j) e += (double) x[i + (size_t) j] * x[i + (size_t) j];
        env.push_back(std::sqrt(e / win));
    }
    double mx = 1e-12; size_t at = 0;
    for (size_t i = 0; i < env.size(); ++i) if (env[i] > mx) { mx = env[i]; at = i; }
    s.t20 = s.t40 = (double) env.size() * 5.0;
    bool got20 = false;
    for (size_t i = at; i < env.size(); ++i)
    {
        const double db = 20.0 * std::log10(env[i] / mx + 1e-12);
        if (! got20 && db < -20.0) { s.t20 = (double) i * 5.0; got20 = true; }
        if (db < -40.0) { s.t40 = (double) i * 5.0; break; }
    }
    const double low = bandEnergy(x, fs, 0, 150);
    s.top = 10.0 * std::log10(bandEnergy(x, fs, 2000, 0) / low);
    s.mid = 10.0 * std::log10(bandEnergy(x, fs, 300, 2000) / low);
    std::vector<double> fr;
    const auto sp = lowSpectrum(x, fs, fr);
    size_t best = 0; for (size_t i = 0; i < sp.size(); ++i) if (sp[i] > sp[best]) best = i;
    s.peakHz = fr[best];
    double punch = 0; int cnt = 0;
    for (size_t i = 0; i < sp.size(); ++i) if (fr[i] >= 90 && fr[i] <= 120) { punch += std::pow(10.0, sp[i] / 10.0); ++cnt; }
    // strongest bin in the band (a tonal knock is a narrow peak, averaging would hide it)
    double bandMax = -1e9;
    for (size_t i = 0; i < sp.size(); ++i) if (fr[i] >= 90 && fr[i] <= 120) bandMax = std::max(bandMax, sp[i]);
    s.punch = bandMax - sp[best];
    // knock: strongest level around twice the note (the 2nd harmonic region, 90-120 Hz for an F#0..A#0 kick)
    if (f0 <= 0.0) f0 = s.peakHz;
    double knockMax = -1e9;
    for (size_t i = 0; i < sp.size(); ++i) if (fr[i] >= 1.8 * f0 && fr[i] <= 2.3 * f0) knockMax = std::max(knockMax, sp[i]);
    s.knock = knockMax - sp[best];
    // attack brightness: >2 kHz in the first 30 ms vs <150 Hz in the first 150 ms
    std::vector<float> a30(x.begin(), x.begin() + (long) std::min(x.size(), (size_t) (0.03 * fs)));
    std::vector<float> a150(x.begin(), x.begin() + (long) std::min(x.size(), (size_t) (0.15 * fs)));
    s.atkTop = 10.0 * std::log10(bandEnergy(a30, fs, 2000, 0) / bandEnergy(a150, fs, 0, 150));
    // oomph: energy at and below the note (up to 1.4x) against the knock band (1.6x..2.6x the note), whole kick
    s.oomph = 10.0 * std::log10(bandEnergy(x, fs, 0, 1.4 * f0) / bandEnergy(x, fs, 1.6 * f0, 2.6 * f0));
    {
        const size_t n150 = std::min(x.size(), (size_t) (0.15 * fs));
        double e = 0; for (size_t i = 0; i < n150; ++i) e += (double) x[i] * x[i];
        s.rmsDb = 10.0 * std::log10(e / (double) std::max<size_t>(n150, 1) + 1e-20);
        const double tot = bandEnergy(x, fs, 0, 0);
        const double edges[6] = { 0, 60, 120, 300, 2000, 0 };
        for (int b = 0; b < 5; ++b) s.band[b] = 10.0 * std::log10(bandEnergy(x, fs, edges[b], edges[b + 1]) / tot);
    }
    float pk = 0; for (float v : x) pk = std::max(pk, std::fabs(v));
    s.peakDb = 20.0 * std::log10(pk + 1e-9);
    return s;
}

} // namespace kg
