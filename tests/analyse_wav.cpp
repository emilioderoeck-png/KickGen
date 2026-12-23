// Measures kick samples (WAV files) with the same yardsticks as analyse_kicks, to compare KickGen with reference kicks.
//   c++ -std=c++17 -O2 -ISource/DSP tests/analyse_wav.cpp -o /tmp/analyse_wav && /tmp/analyse_wav kick1.wav kick2.wav ...
#include "KickAnalysis.h"
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <string>

using namespace kg;

// 16/24-bit PCM or 32-bit float WAV, mixed to mono
static bool readWav(const std::string& path, std::vector<float>& out, double& fs)
{
    std::ifstream f(path, std::ios::binary);
    if (! f) return false;
    std::vector<char> d((std::istreambuf_iterator<char>(f)), {});
    if (d.size() < 12 || std::string(d.data(), 4) != "RIFF") return false;
    auto u16 = [&](size_t p) { return (uint32_t) (uint8_t) d[p] | ((uint32_t) (uint8_t) d[p + 1] << 8); };
    auto u32 = [&](size_t p) { return u16(p) | (u16(p + 2) << 16); };
    size_t p = 12; int ch = 1, bits = 16, fmt = 1;
    while (p + 8 <= d.size())
    {
        const std::string id(d.data() + p, 4); const uint32_t len = u32(p + 4);
        if (id == "fmt ") { fmt = (int) u16(p + 8); ch = (int) u16(p + 10); fs = u32(p + 12); bits = (int) u16(p + 22); if (fmt == 0xFFFE) fmt = (int) u16(p + 32); }
        else if (id == "data")
        {
            const int bps = bits / 8; const size_t frames = std::min<size_t>(len, d.size() - p - 8) / (size_t) (bps * ch);
            out.assign(frames, 0.0f);
            for (size_t i = 0; i < frames; ++i)
                for (int c = 0; c < ch; ++c)
                {
                    const size_t q = p + 8 + (i * (size_t) ch + (size_t) c) * (size_t) bps;
                    float v = 0;
                    if (fmt == 3 && bits == 32) { uint32_t u = u32(q); std::memcpy(&v, &u, 4); }
                    else if (bits == 16) v = (float) (int16_t) u16(q) / 32768.0f;
                    else if (bits == 24) { int32_t s = (int32_t) ((u16(q) | ((uint32_t) (uint8_t) d[q + 2] << 16)) << 8) >> 8; v = (float) s / 8388608.0f; }
                    else if (bits == 8) v = ((float) (uint8_t) d[q] - 128.0f) / 128.0f;
                    out[i] += v / (float) ch;
                }
            return true;
        }
        p += 8 + len + (len & 1);
    }
    return false;
}

int main(int argc, char** argv)
{
    double sums[12] = {}; int n = 0;
    for (int a = 1; a < argc; ++a)
    {
        std::vector<float> x; double fs = 44100;
        if (! readWav(argv[a], x, fs) || x.size() < 1000) { std::printf("skip %s\n", argv[a]); continue; }
        // start at the hit
        size_t st = 0; float pk = 0; for (float v : x) pk = std::max(pk, std::fabs(v));
        while (st < x.size() && std::fabs(x[st]) < pk * 0.02f) ++st;
        x.erase(x.begin(), x.begin() + (long) st);
        const auto s = analyseSamples(x, fs);
        const auto h = measureTime(x, fs);
        std::string name = argv[a]; name = name.substr(name.find_last_of('/') + 1);
        std::printf("%-28s t-20 %4.0f t-40 %4.0f note %3.0f Hz tpk %5.1f ms rms10 %5.1f ratio@3/20 %4.1f %4.1f atk-top %6.1f peak %5.1f rms %5.1f | <60 %5.1f 60-120 %5.1f 120-300 %5.1f 300-2k %5.1f >2k %5.1f\n",
                    name.c_str(), s.t20, s.t40, s.peakHz, h.peakMs, h.rms10, h.ratio3, h.ratio20, s.atkTop, s.peakDb, s.rmsDb, s.band[0], s.band[1], s.band[2], s.band[3], s.band[4]);
        const double v[12] = { s.t20, s.t40, s.peakHz, h.peakMs, h.rms10, s.atkTop, s.rmsDb - s.peakDb, s.band[0], s.band[1], s.band[2], s.band[3], s.band[4] };
        for (int i = 0; i < 12; ++i) sums[i] += v[i];
        ++n;
    }
    if (n)
        std::printf("AVERAGE (%d) t-20 %.0f t-40 %.0f note %.0f Hz tpk %.1f ms rms10 %.1f atk-top %.1f rms-peak %.1f | <60 %.1f 60-120 %.1f 120-300 %.1f 300-2k %.1f >2k %.1f\n",
                    n, sums[0] / n, sums[1] / n, sums[2] / n, sums[3] / n, sums[4] / n, sums[5] / n, sums[6] / n, sums[7] / n, sums[8] / n, sums[9] / n, sums[10] / n, sums[11] / n);
    return 0;
}
