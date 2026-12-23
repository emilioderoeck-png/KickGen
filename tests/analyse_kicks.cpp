// Measures every factory kick: how fast it dies away, how its top end compares to its low end, and how hard it is driven.
//   c++ -std=c++17 -O2 -ISource/DSP tests/analyse_kicks.cpp -o /tmp/analyse_kicks && /tmp/analyse_kicks
//
// Columns
//   tpk           time of the loudest sample (ms)
//   rms10/100     RMS of the first 10 / 100 ms, dB re peak
//   ratio         pitch at 3 / 20 / 50 / 80 ms as a multiple of the final pitch
//   end           how far the final pitch is from the note (%)
//   80/150        peak between 80-150 and 150-300 ms, dB re peak
//   t-20          time (ms) until the 5 ms RMS envelope falls 20 dB below its maximum
//   top           share of the energy above 2 kHz (clickiness)
//   miss          how far the kick is outside the targets of Source/DSP/KickTargets.h (0 = all met)
#include "KickEngine.h"
#include "KickLibrary.h"
#include "KickAnalysis.h"

#include <cstdio>
#include <cstring>

using namespace kg;

int main(int argc, char** argv)
{
    const bool summary = argc > 1 && std::strcmp(argv[1], "--summary") == 0;
    const double fs = 48000.0;
    std::string lastGenre;
    double sum[5] = {}, miss = 0;
    int n = 0;
    for (auto& p : factoryPresets())
    {
        const auto x = renderKick(p.settings, fs, 4.0);
        const auto s = analyseSamples(x, fs);
        const auto h = measureTime(x, fs);
        const double f0 = fundamentalHz(p.settings), m = targetPenalty(h, p.genre, f0);
        const int sat = p.settings.i(pSatType);
        if (! summary)
        {
            if (p.genre != lastGenre) { std::printf("\n%s\n", p.genre.c_str()); lastGenre = p.genre; }
            std::printf("  %-18s %-4s tpk %4.1f  rms10/100 %5.1f %5.1f  ratio %3.1f %3.1f %3.1f %3.1f  end %+4.1f%%  80/150 %5.1f %5.1f  t-20 %4.0f  top %5.1f  miss %4.1f  %s %.0f dB\n",
                        p.name.c_str(), noteName(p.settings.i(pNote)).c_str(), h.peakMs, h.rms10, h.rms100, h.ratio3, h.ratio20, h.ratio50,
                        h.ratio80, 100.0 * (h.finalHz / f0 - 1.0), h.env[6], h.env[7], s.t20, h.band[4], m,
                        satNames()[(size_t) sat].c_str(), sat ? p.settings[pDrive] : 0.0f);
        }
        sum[0] += h.peakMs; sum[1] += h.rms10; sum[2] += h.rms100; sum[3] += h.ratio20; sum[4] += s.t20; miss += m; ++n;
    }
    std::printf("\naverage: peak at %.1f ms, RMS 10 ms %.1f dB, RMS 100 ms %.1f dB, pitch x%.2f at 20 ms, t-20 %.0f ms, total miss %.1f\n",
                sum[0] / n, sum[1] / n, sum[2] / n, sum[3] / n, sum[4] / n, miss);
    return 0;
}
