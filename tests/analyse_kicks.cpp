// Measures every factory kick: how fast it dies away, how its top end compares to its low end, and how hard it is driven.
//   c++ -std=c++17 -O2 -ISource/DSP tests/analyse_kicks.cpp -o /tmp/analyse_kicks && /tmp/analyse_kicks
//
// Columns
//   t-20 / t-40   time (ms) until the 5 ms RMS envelope falls 20 / 40 dB below its maximum (snappiness)
//   atk-top       energy above 2 kHz in the first 30 ms relative to energy below 150 Hz in the first 150 ms (clickiness)
//   low-peak      strongest frequency between 20 and 300 Hz in the first 400 ms
//   90-120        strongest level between 90 and 120 Hz relative to that peak (punch)
//   2xnote        strongest level around twice the kick's note relative to that peak (knock)
//   mid           energy 300 Hz .. 2 kHz relative to energy below 150 Hz, in dB (knock / boxiness)
//   drive         saturation type and drive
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
    double sum20 = 0, sum40 = 0, sumTop = 0, sumDrive = 0, maxTop = -99, max40 = 0, sumPunch = 0, sumPeakHz = 0, sumKnock = 0;
    int n = 0;
    for (auto& p : factoryPresets())
    {
        const auto s = analyse(p.settings, fs);
        const int sat = p.settings.i(pSatType);
        if (! summary)
        {
            if (p.genre != lastGenre) { std::printf("\n%s\n", p.genre.c_str()); lastGenre = p.genre; }
            std::printf("  %-18s %-4s t-20 %4.0f  t-40 %4.0f  atk-top %6.1f  mid %6.1f  low-peak %3.0f Hz  90-120 %5.1f  2xnote %5.1f  oomph %5.1f dB  peak %5.1f  %s %.0f dB\n", p.name.c_str(),
                        noteName(p.settings.i(pNote)).c_str(), s.t20, s.t40, s.atkTop, s.mid, s.peakHz, s.punch, s.knock, s.oomph, s.peakDb,
                        satNames()[(size_t) sat].c_str(), sat ? p.settings[pDrive] : 0.0f);
        }
        sum20 += s.t20; sum40 += s.t40; sumTop += s.atkTop; sumPunch += s.punch; sumKnock += s.knock; sumPeakHz += s.peakHz; sumDrive += sat ? p.settings[pDrive] : 0.0f;
        maxTop = std::max(maxTop, s.atkTop); max40 = std::max(max40, s.t40); ++n;
    }
    std::printf("\naverage: t-20 %.0f ms, t-40 %.0f ms (longest %.0f), attack top %.1f dB, low peak %.0f Hz, 90-120 Hz %.1f dB below peak, 2x note %.1f dB below peak, drive %.1f dB\n",
                sum20 / n, sum40 / n, max40, sumTop / n, sumPeakHz / n, -sumPunch / n, -sumKnock / n, sumDrive / n);
    return 0;
}
