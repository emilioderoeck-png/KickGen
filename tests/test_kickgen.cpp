// Offline tests for the KickGen DSP, library and generator (no JUCE needed).
//   c++ -std=c++17 -O2 -ISource/DSP tests/test_kickgen.cpp -o /tmp/test_kickgen && /tmp/test_kickgen
#include "KickEngine.h"
#include "KickGenerator.h"
#include "KickAnalysis.h"

#include <cstdio>
#include <cmath>
#include <map>

using namespace kg;

static int failures = 0;
#define CHECK(cond, ...) do { if (! (cond)) { ++failures; std::printf("FAIL %s:%d  ", __FILE__, __LINE__); std::printf(__VA_ARGS__); std::printf("\n"); } } while (0)

static float peakOf(const std::vector<float>& x) { float p = 0; for (float v : x) p = std::max(p, std::fabs(v)); return p; }
static bool allFinite(const std::vector<float>& x) { for (float v : x) if (! std::isfinite(v)) return false; return true; }

// fundamental of x[from, to) from rising zero crossings (linear interpolated)
static double measureHz(const std::vector<float>& x, double fs, size_t from, size_t to)
{
    to = std::min(to, x.size());
    double first = -1, last = -1; int count = 0;
    for (size_t i = from + 1; i < to; ++i)
        if (x[i - 1] < 0.0f && x[i] >= 0.0f)
        {
            const double frac = x[i - 1] / (double) (x[i - 1] - x[i]);
            const double pos = (double) (i - 1) + frac;
            if (first < 0) first = pos; else ++count;
            last = pos;
        }
    if (count < 2) return 0.0;
    return fs * count / (last - first);
}

int main()
{
    // ---------------------------------------------------------------- library
    const auto& lib = factoryPresets();
    std::printf("factory kicks: %zu in %zu genres\n", lib.size(), genreNames().size());
    {
        int n = 0;
        const char* const* lines = factoryLines(n);
        for (int i = 0; i < n; ++i)
        {
            std::string line = lines[i];
            const auto b = line.find('|', line.find('|') + 1);
            KickSettings k;
            const int bad = parseSettings(line.substr(b + 1), k);
            CHECK(bad == 0, "line %d has %d unknown keys: %s", i, bad, lines[i]);
        }
        std::map<std::string, int> perGenre;
        std::map<std::string, int> names;
        for (auto& p : lib)
        {
            perGenre[p.genre]++;
            names[p.genre + "/" + p.name]++;
            CHECK(genreIndex(p.genre) >= 0, "unknown genre %s", p.genre.c_str());
        }
        for (auto& g : genreNames()) CHECK(perGenre[g] >= 6, "genre %s has only %d kicks", g.c_str(), perGenre[g]);
        for (auto& kv : names) CHECK(kv.second == 1, "duplicate kick %s", kv.first.c_str());
    }

    // ---------------------------------------------------------------- render every kick
    for (double fs : { 44100.0, 48000.0, 96000.0 })
    {
        float minPeak = 10, maxPeak = 0;
        for (auto& p : lib)
        {
            auto x = renderKick(p.settings, fs, 5.0);
            const float pk = peakOf(x);
            minPeak = std::min(minPeak, pk); maxPeak = std::max(maxPeak, pk);
            CHECK(allFinite(x), "%s not finite", p.name.c_str());
            CHECK(pk > 0.3f && pk <= 1.001f, "%s peak %.3f at %.0f", p.name.c_str(), pk, fs);
            const double len = x.size() / fs;
            CHECK(len > 0.08 && len < 4.5, "%s length %.3f s", p.name.c_str(), len);
        }
        std::printf("fs %.0f: peaks %.3f .. %.3f\n", fs, minPeak, maxPeak);
    }

    // ---------------------------------------------------------------- pitch: the tail lands on the set note
    {
        const double fs = 48000.0;
        double worst = 0; std::string worstName;
        for (auto& p : lib)
        {
            KickSettings k = p.settings;
            k.set(pSatType, satOff); k.set(pClickType, 0); k.set(pSubLevel, 0); k.set(pPunch, 0);
            k.set(pHighpass, 10); k.set(pLowpass, 20000); k.set(pTrigMode, 1); k.set(pSustain, 0.5f);
            k.set(pDecay, std::max(k[pDecay], 200.0f));
            auto x = renderKick(k, fs, 2.0, 1.0f, 1.5);
            const double tStart = k[pAttack] * 0.001 + k[pPitchTime] * 0.001 + 0.03;
            const size_t from = (size_t) (tStart * fs);
            const double hz = measureHz(x, fs, from, from + (size_t) (0.4 * fs));
            const double want = fundamentalHz(k);
            const double cents = 1200.0 * std::log2(hz / want);
            if (std::fabs(cents) > worst) { worst = std::fabs(cents); worstName = p.name; }
            CHECK(std::fabs(cents) < 5.0, "%s tail %.2f Hz, want %.2f Hz (%.1f cents)", p.name.c_str(), hz, want, cents);
        }
        std::printf("pitch: worst tail error %.2f cents (%s)\n", worst, worstName.c_str());

        // every note of the range
        for (int n = kMinNote; n <= kMaxNote; ++n)
        {
            KickSettings k;
            k.set(pNote, (float) n); k.set(pSatType, satOff); k.set(pClickType, 0); k.set(pHighpass, 10);
            k.set(pTrigMode, 1); k.set(pSustain, 0.6f);
            auto x = renderKick(k, fs, 1.5, 1.0f, 1.4);
            const size_t from = (size_t) (0.2 * fs);
            const double hz = measureHz(x, fs, from, from + (size_t) (1.0 * fs));
            const double cents = 1200.0 * std::log2(hz / midiToHz(n));
            CHECK(std::fabs(cents) < 3.0, "note %s: %.3f Hz, want %.3f (%.1f ct)", noteName(n).c_str(), hz, midiToHz(n), cents);
        }

        // follow MIDI: the kick lands exactly on the key played, whatever note the kick is set to;
        // keys above B1 / below C-1 move by octaves into the kick range
        KickSettings k;
        k.set(pNote, 29); k.set(pFollowMidi, 1); k.set(pSatType, satOff); k.set(pClickType, 0); k.set(pPunch, 0); k.set(pHighpass, 10);
        k.set(pTrigMode, 1); k.set(pSustain, 0.6f);
        const size_t from = (size_t) (0.2 * fs);
        for (int played : { 12, 24, 31, 33, 36, 40, 45, 47, 48, 57, 60, 69, 84, 5 })
        {
            int want = played;
            while (want > kMaxNote) want -= 12;
            while (want < kMinNote) want += 12;
            auto x = renderKick(k, fs, 1.0, 1.0f, 0.9, played);
            const double hz = measureHz(x, fs, from, from + (size_t) (0.5 * fs));
            const double cents = 1200.0 * std::log2(hz / midiToHz(want));
            CHECK(std::fabs(cents) < 3.0, "follow MIDI: played %d (%s) gives %.2f Hz, want %.2f Hz", played, noteName(played).c_str(), hz, midiToHz(want));
        }
        // fixed mode ignores the key
        k.set(pFollowMidi, 0);
        auto fx = renderKick(k, fs, 1.0, 1.0f, 0.9, 40);
        const double hfx = measureHz(fx, fs, from, from + (size_t) (0.5 * fs));
        CHECK(std::fabs(1200.0 * std::log2(hfx / midiToHz(29))) < 3.0, "fixed mode %.2f Hz", hfx);
    }

    // ---------------------------------------------------------------- envelope behaviour
    {
        const double fs = 48000.0;
        KickSettings k;
        k.set(pTrigMode, 1); k.set(pSustain, 0.5f); k.set(pRelease, 100);
        auto shortGate = renderKick(k, fs, 3.0, 1.0f, 0.4);
        auto longGate = renderKick(k, fs, 3.0, 1.0f, 1.2);
        CHECK(longGate.size() > shortGate.size() + (size_t) (0.6 * fs), "gate length %zu vs %zu", shortGate.size(), longGate.size());
        CHECK(shortGate.size() < (size_t) (0.6 * fs), "gate release too long: %zu", shortGate.size());

        // one-shot ignores note-off: the same length whatever the gate
        KickSettings o; o.set(pTrigMode, 0);
        auto o1 = renderKick(o, fs, 3.0, 1.0f, 0.01);
        auto o2 = renderKick(o, fs, 3.0, 1.0f, 2.0);
        CHECK(std::abs((long) o1.size() - (long) o2.size()) < 64, "one-shot lengths %zu vs %zu", o1.size(), o2.size());

        // decay changes the length
        KickSettings d1, d2; d1.set(pSustain, 0); d2.set(pSustain, 0);
        d1.set(pDecay, 150); d2.set(pDecay, 900);
        CHECK(renderKick(d2, fs).size() > renderKick(d1, fs).size() + (size_t) (0.5 * fs), "decay has no effect");

        // velocity
        KickSettings v; v.set(pVelSens, 1.0f); v.set(pOutClip, 0);
        const float loud = peakOf(renderKick(v, fs, 2.0, 1.0f));
        const float soft = peakOf(renderKick(v, fs, 2.0, 0.5f));
        CHECK(std::fabs(soft / loud - 0.5f) < 0.05f, "velocity %.3f / %.3f", soft, loud);
    }

    // ---------------------------------------------------------------- retrigger does not click
    {
        const double fs = 48000.0;
        KickEngine e; e.prepare(fs);
        KickSettings k; k.set(pDecay, 800); k.set(pSustain, 0.3f); k.set(pClickType, 0);
        e.setSettings(k);
        std::vector<float> out((size_t) (fs * 0.6), 0.0f);
        e.noteOn(60, 1.0f);
        const int split = (int) (0.11 * fs);
        e.render(out.data(), split);
        e.noteOn(60, 1.0f);
        e.render(out.data() + split, (int) out.size() - split);
        float jump = 0;
        for (int i = split - 4; i < split + 400; ++i) jump = std::max(jump, std::fabs(out[(size_t) i] - out[(size_t) i - 1]));
        // compare to the largest step inside a normal first hit
        float normal = 0;
        for (int i = 1; i < 2000; ++i) normal = std::max(normal, std::fabs(out[(size_t) i] - out[(size_t) i - 1]));
        CHECK(jump <= normal * 1.6f + 0.02f, "retrigger step %.3f vs normal %.3f", jump, normal);
    }

    // ---------------------------------------------------------------- saturation types
    {
        const double fs = 48000.0;
        for (int t = 0; t < (int) satNames().size(); ++t)
            for (float drv : { 0.0f, 12.0f, 36.0f })
            {
                KickSettings k; k.set(pSatType, (float) t); k.set(pDrive, drv); k.set(pOutClip, 0);
                auto x = renderKick(k, fs);
                const float pk = peakOf(x);
                CHECK(allFinite(x) && pk > 0.2f && pk < 2.0f, "sat %s drive %.0f peak %.3f", satNames()[(size_t) t].c_str(), drv, pk);
            }
        for (int c = 0; c < (int) clickNames().size(); ++c)
        {
            KickSettings k; k.set(pClickType, (float) c); k.set(pClickLevel, 1.0f); k.set(pOutClip, 0);
            auto x = renderKick(k, fs);
            CHECK(allFinite(x) && peakOf(x) < 2.5f, "click %s peak %.3f", clickNames()[(size_t) c].c_str(), peakOf(x));
        }
        for (int w = 0; w < (int) waveNames().size(); ++w)
        {
            KickSettings k; k.set(pWave, (float) w);
            auto x = renderKick(k, fs);
            CHECK(allFinite(x) && peakOf(x) > 0.3f, "wave %s", waveNames()[(size_t) w].c_str());
        }
    }

    // ---------------------------------------------------------------- generator
    {
        const double fs = 44100.0;
        int rendered = 0;
        for (int g = 0; g < (int) genreNames().size(); ++g)
        {
            const auto& prof = profileFor(g);
            double sumHz = 0; int n = 0;
            for (int i = 0; i < 60; ++i)
            {
                GenLocks locks;
                KickSettings cur;
                KickSettings k = generateKick(g, (float) (i % 5) / 4.0f, locks, cur, (uint64_t) (g * 1000 + i));
                CHECK(k[pFine] == 0.0f, "generated fine %.2f", k[pFine]);
                CHECK(k.i(pNote) >= (int) std::floor(prof.r[pNote].lo) && k.i(pNote) <= (int) std::ceil(prof.r[pNote].hi),
                      "%s note %d outside %f..%f", genreNames()[(size_t) g].c_str(), k.i(pNote), prof.r[pNote].lo, prof.r[pNote].hi);
                for (int p = 0; p < NumParams; ++p)
                    CHECK(k[p] >= specs()[(size_t) p].min && k[p] <= specs()[(size_t) p].max, "param %s out of range", specs()[(size_t) p].id);
                sumHz += fundamentalHz(k); ++n;
                if (i % 6 == 0)
                {
                    auto x = renderKick(k, fs, 5.0);
                    ++rendered;
                    CHECK(allFinite(x) && peakOf(x) > 0.2f && peakOf(x) <= 1.001f, "%s generated #%d peak %.3f",
                          genreNames()[(size_t) g].c_str(), i, peakOf(x));
                    // generated kicks follow the same sound targets as the library (with a little slack)
                    const std::string gn = genreNames()[(size_t) g];
                    const bool longKick = gn == "Dub Techno" || gn == "Electro";
                    const auto st = analyse(k, fs);
                    CHECK(longKick || st.t20 <= 320.0, "%s generated #%d too long: %.0f ms", gn.c_str(), i, st.t20);
                    CHECK(st.atkTop <= -22.0, "%s generated #%d too clicky: %.1f dB", gn.c_str(), i, st.atkTop);
                    CHECK(longKick || st.knock >= -16.0, "%s generated #%d no knock: %.1f dB", gn.c_str(), i, st.knock);
                    CHECK(st.oomph >= 2.5, "%s generated #%d no oomph: %.1f dB", gn.c_str(), i, st.oomph);
                }
            }
            std::printf("  %-18s avg tail %.1f Hz, decay %.0f..%.0f ms, drive %.0f..%.0f dB\n", genreNames()[(size_t) g].c_str(),
                        sumHz / n, prof.r[pDecay].lo, prof.r[pDecay].hi, prof.r[pDrive].lo, prof.r[pDrive].hi);
        }
        std::printf("generator: rendered %d generated kicks\n", rendered);

        // determinism and locks
        KickSettings cur; cur.set(pNote, 33); cur.set(pDecay, 1234); cur.set(pSatType, satFold); cur.set(pDrive, 21);
        GenLocks locks; locks.pitch = true; locks.envelope = true; locks.saturation = true;
        auto a = generateKick(3, 1.0f, locks, cur, 77);
        auto b = generateKick(3, 1.0f, locks, cur, 77);
        bool same = true; for (int p = 0; p < NumParams; ++p) same = same && a[p] == b[p];
        CHECK(same, "generator not deterministic");
        CHECK(a.i(pNote) == 33 && a[pDecay] == 1234.0f && a.i(pSatType) == satFold && a[pDrive] == 21.0f, "locks ignored");
        auto m = mutateKick(cur, 0.3f, GenLocks(), 5);
        CHECK(m.i(pNote) == 33, "mutate moved the note");

        // variation 0 gives the genre's typical kick
        auto t1 = generateKick(0, 0.0f, GenLocks(), KickSettings(), 1);
        auto t2 = generateKick(0, 0.0f, GenLocks(), KickSettings(), 999);
        bool same0 = true; for (int p = 0; p < NumParams; ++p) same0 = same0 && std::fabs(t1[p] - t2[p]) < 1e-3f;
        CHECK(same0, "variation 0 is not stable");
    }

    // ---------------------------------------------------------------- sound targets (first listening round:
    // "too saturated, too long, too clicky, no 90-120 Hz", then "needs the oomph back")
    {
        const double fs = 48000.0;
        for (auto& p : lib)
        {
            const auto st = analyse(p.settings, fs);
            const bool heavy = p.genre == "Acid Techno";
            const bool longKick = p.genre == "Dub Techno" || p.genre == "Electro";
            const bool deep = longKick;
            const float drive = p.settings.i(pSatType) == satOff ? 0.0f : p.settings[pDrive];
            CHECK(drive <= (p.settings.i(pSatType) == satBitcrush ? 12.0f : (heavy ? 6.0f : 4.0f)),
                  "%s drive %.1f dB", p.name.c_str(), drive);
            CHECK(longKick || st.t20 <= 300.0, "%s too long: falls 20 dB after %.0f ms", p.name.c_str(), st.t20);
            CHECK(longKick || st.t40 <= 400.0, "%s too long: falls 40 dB after %.0f ms", p.name.c_str(), st.t40);
            CHECK(st.atkTop <= -25.0, "%s too clicky: attack top %.1f dB", p.name.c_str(), st.atkTop);
            CHECK(deep || st.knock >= -14.5, "%s no knock: 2x note %.1f dB below the peak", p.name.c_str(), -st.knock);
            // second listening round: "removed everything below the 90-120 peak, it still needs that oomph"
            CHECK(st.knock <= -7.0, "%s knock too loud: 2x note only %.1f dB below the peak", p.name.c_str(), -st.knock);
            CHECK(st.oomph >= 4.0, "%s no oomph: note only %.1f dB above the knock band", p.name.c_str(), st.oomph);
            CHECK(st.peakHz >= 0.85 * fundamentalHz(p.settings), "%s peaks at %.0f Hz, below its note", p.name.c_str(), st.peakHz);
        }
    }

    // ---------------------------------------------------------------- serialise round trip
    {
        KickSettings k = factoryPresets()[17].settings;
        KickSettings r;
        CHECK(parseSettings(serialise(k), r) == 0, "serialise keys");
        bool same = true; for (int p = 0; p < NumParams; ++p) same = same && std::fabs(k[p] - r[p]) < 1e-3f;
        CHECK(same, "serialise round trip");
        CHECK(parseNote("F0") == 29 && parseNote("A#0") == 34 && parseNote("Bb0") == 34 && parseNote("C-1") == 12 && parseNote("C3") == 60, "note parse");
        CHECK(noteName(60) == "C3" && noteName(29) == "F0" && noteName(12) == "C-1", "note names (Logic octaves)");
    }

    if (failures == 0) std::printf("ALL TESTS PASSED\n");
    else std::printf("%d FAILURES\n", failures);
    return failures == 0 ? 0 : 1;
}
