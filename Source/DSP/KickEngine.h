#pragma once
// KickGen synthesis engine. Plain C++ so it can be rendered and tested without JUCE.
//
// Signal path of one hit:
//   body oscillator (pitch hold + exponential sweep + snap) -> punch (transient drive) x amp envelope
//   crossfaded into the sub (pure sine of the same phase), + click layer
//   -> saturation -> high-pass -> low-pass -> velocity -> level -> optional clipper
//
// The body and the sub share one phase accumulator, so they can never cancel each other out, and the pitch
// envelope always lands exactly on the set note: that is the whole point of the plugin. The loudest point of a
// kick is in its first cycles: nothing fades in late.

#include "KickParams.h"
#include "Saturation.h"

#include <cmath>
#include <cstdint>
#include <vector>
#include <algorithm>

namespace kg
{

constexpr double kTwoPi = 6.283185307179586;
constexpr double kHeadroom = 0.4;   // -8 dB after the filters: a dense, saturated kick still has room before the clipper

// Topology-preserving state-variable filter (Zavalishin), 12 dB/oct.
struct Svf
{
    double g = 0, k = 1.414, a1 = 0, a2 = 0, a3 = 0, ic1 = 0, ic2 = 0;
    void reset() { ic1 = ic2 = 0; }
    void set(double fc, double q, double fs)
    {
        fc = std::clamp(fc, 5.0, fs * 0.45);
        g = std::tan(3.141592653589793 * fc / fs);
        k = 1.0 / q;
        a1 = 1.0 / (1.0 + g * (g + k));
        a2 = g * a1;
        a3 = g * a2;
    }
    // returns low, band, high through references
    inline void tick(double x, double& lp, double& bp, double& hp)
    {
        const double v3 = x - ic2;
        const double v1 = a1 * ic1 + a2 * v3;
        const double v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0 * v1 - ic1;
        ic2 = 2.0 * v2 - ic2;
        lp = v2; bp = v1; hp = x - k * v1 - v2;
    }
};

struct Rng
{
    uint32_t s = 0x1234567u;
    inline uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    inline float bipolar() { return (float) ((double) next() / 4294967295.0 * 2.0 - 1.0); }
};

class KickVoice
{
public:
    bool active() const { return isActive; }

    void start(const KickSettings& k, double sampleRate, int midiNote, float velocity, uint32_t seed)
    {
        fs = sampleRate;
        isActive = true;
        t = 0.0;
        phase = 0.0;
        released = false;
        relStartT = 0.0;
        relStartLevel = 0.0;
        fadeOut = -1.0;
        vel = std::clamp(velocity, 0.0f, 1.0f);
        // Follow MIDI: the kick plays the key's note, in the octave where kicks live: E0..D#1 (41-78 Hz).
        // Keys inside that octave play exactly; keys above or below move by whole octaves into it.
        if (k.b(pFollowMidi))
        {
            int target = midiNote;
            if (target != k.i(pNote))   // the kick's own note (PLAY, previews) always plays as set
            {
                while (target > kFoldHigh) target -= 12;
                while (target < kFoldLow) target += 12;
            }
            semisOffset = (double) (target - k.i(pNote));
        }
        else semisOffset = 0.0;
        rng.s = seed | 1u;
        hp1.reset(); lp1.reset(); lp2.reset(); clickF.reset(); sat.reset();
        lastAmp = 0.0;
        updateBlock(k);
    }

    void noteOff()
    {
        if (! isActive || released) return;
        if (gateMode)
        {
            released = true;
            relStartT = t;
            relStartLevel = lastAmp;
        }
    }

    // quick 4 ms fade so a retrigger never clicks
    void kill() { if (isActive && fadeOut < 0.0) fadeOut = 1.0; }

    // once per block: read the (possibly automated) settings
    void updateBlock(const KickSettings& k)
    {
        f0 = fundamentalHz(k, semisOffset);
        pitchAmt = k[pPitchAmt];
        pitchTime = k[pPitchTime] * 0.001;
        pitchHold = k[pPitchHold] * 0.001;
        snapSemis = k[pSnap] * 12.0;   // up to one extra octave for ~1 ms, like the 808's attack shift
        wave = k.i(pWave);
        phase0 = k[pPhase] / 360.0;
        subLevel = k[pSubLevel];
        subDecay = k[pSubDecay] * 0.001;
        attack = k[pAttack] * 0.001;
        hold = k[pHold] * 0.001;
        decay = k[pDecay] * 0.001;
        decayCurve = k[pDecayCurve];
        sustain = k[pSustain];
        release = k[pRelease] * 0.001;
        gateMode = k.i(pTrigMode) == 1;
        clickType = k.i(pClickType);
        clickLevel = k[pClickLevel];
        clickTone = k[pClickTone];
        clickLen = k[pClickLength] * 0.001;
        sat.prepare(k.i(pSatType), k[pDrive], k[pSatMix], (float) fs);
        hp1.set(k[pHighpass], 0.7071, fs);   // 2nd-order Butterworth: little phase smear on the attack
        lpOn = k[pLowpass] < 19990.0f;
        lp1.set(k[pLowpass], 0.5412, fs); lp2.set(k[pLowpass], 1.3066, fs);
        switch (clickType)
        {
            case 3: clickF.set(clickTone, 1.4, fs); break;     // beater: band-pass at tone
            default: clickF.set(clickTone, 0.7, fs); break;    // noise: low-pass at tone, snap: high-pass at tone
        }
        punch = k[pPunch];
        punchDecay = k[pPunchDecay] * 0.001;
        velGain = 1.0 - k[pVelSens] * (1.0 - vel);
        outGain = std::pow(10.0, k[pLevel] / 20.0);
        clip = k.b(pOutClip);
    }

    // amp envelope at time tt (before release handling)
    double ampAt(double tt) const
    {
        if (tt < attack) return attack > 0.0 ? tt / attack : 1.0;
        tt -= attack;
        if (tt < hold) return 1.0;
        tt -= hold;
        if (tt < decay)
        {
            const double x = tt / decay;
            return sustain + (1.0 - sustain) * std::pow(1.0 - x, decayCurve);
        }
        tt -= decay;
        if (gateMode) return sustain;
        // one-shot: the release starts by itself at the end of the decay
        if (tt < release) return sustain * std::pow(1.0 - tt / release, decayCurve);
        return 0.0;
    }

    // adds into out[0..n)
    void render(float* out, int n)
    {
        if (! isActive) return;
        const double dt = 1.0 / fs;
        const double nyq = fs * 0.45;
        const double fadeStep = 1.0 / (0.004 * fs);
        for (int i = 0; i < n; ++i)
        {
            // ---- amp
            double amp;
            if (released)
            {
                const double y = (t - relStartT) / release;
                amp = y < 1.0 ? relStartLevel * std::pow(1.0 - y, decayCurve) : 0.0;
            }
            else amp = ampAt(t);
            lastAmp = amp;

            // ---- pitch: held at the top for pitchHold, then an exponential fall onto the note
            double semis = t < pitchHold ? pitchAmt : pitchAmt * std::exp(-(t - pitchHold) / pitchTime);
            semis += snapSemis * std::exp(-t / 0.001);
            double f = f0 * std::pow(2.0, semis / 12.0);
            if (f > nyq) f = nyq;

            const double s = std::sin(kTwoPi * (phase + phase0));
            double body;
            switch (wave)
            {
                case 1:  body = 0.6366197723675814 * std::asin(s); break;              // triangle
                case 2:  body = std::tanh(2.5 * s) / 0.9866142981514303; break;        // warm (tanh(2.5))
                case 3:  body = std::tanh(9.0 * s) / 0.9999999695400409; break;        // hard
                default: body = s; break;
            }
            phase += f * dt;
            if (phase >= 1.0) phase -= std::floor(phase);

            // ---- punch: transient drive on the body. The first cycles come out fat, almost square, and it cleans
            // up again as the drive dies away. It only reshapes each cycle, so it never moves the pitch.
            if (punch > 0.0)
            {
                const double drive = 1.0 + punch * 6.0 * std::exp(-t / punchDecay);
                body = std::tanh(drive * body) / std::tanh(drive);
            }

            double x = body * amp;

            // ---- sub: the body crossfades into a clean sine on the same phase (never added on top, so the loudest
            // point stays at the attack). It has its own envelope: held with the amp, then decaying over SUB LEN.
            if (subLevel > 0.0)
            {
                const double mixAmt = subLevel * (1.0 - std::exp(-t / (pitchHold + 2.0 * pitchTime)));
                double env = 0.0;
                const double tail = t - attack - hold;
                if (tail < subDecay)
                {
                    env = tail <= 0.0 ? 1.0 : 1.0 - tail / subDecay;
                    env *= env;
                    if (t < attack) env *= t / attack;
                }
                if (released)
                {
                    const double y = (t - relStartT) / release;
                    env *= y < 1.0 ? std::pow(1.0 - y, decayCurve) : 0.0;
                }
                x = (1.0 - mixAmt) * x + mixAmt * env * s;
            }

            // ---- click
            double click = 0.0;
            if (clickType != 0 && clickLevel > 0.0 && t < clickLen * 4.0)
                click = clickLevel * clickSample();

            x += click;

            // ---- saturation, filters
            x = sat.process((float) x);
            double l, b, h;
            hp1.tick(x, l, b, h); x = h;
            if (lpOn) { lp1.tick(x, l, b, h); x = l; lp2.tick(x, l, b, h); x = l; }

            x *= kHeadroom * velGain * outGain;
            if (clip) x = softClip(x);

            if (fadeOut >= 0.0)
            {
                x *= fadeOut;
                fadeOut -= fadeStep;
                if (fadeOut <= 0.0) { isActive = false; out[i] += (float) x; return; }
            }
            out[i] += (float) x;
            t += dt;
        }
        if (finished()) isActive = false;
    }

    static double softClip(double x)
    {
        // transparent below 0.8, rounds off smoothly to a ceiling of 1.0
        const double a = std::fabs(x);
        if (a <= 0.8) return x;
        const double over = (a - 0.8) / 0.2;
        const double y = 0.8 + 0.2 * std::tanh(over);
        return x < 0 ? -y : y;
    }

    double time() const { return t; }

private:
    double clickSample()
    {
        const double len = std::max(clickLen, 0.0005);
        double lp, bp, hp;
        switch (clickType)
        {
            case 1: // noise burst, low-passed at tone (the 909 way: dark noise, not fizz)
            {
                const double env = std::exp(-t / (len * 0.3));
                clickF.tick(rng.bipolar(), lp, bp, hp);
                return lp * env * 1.6;
            }
            case 2: // tick: one smooth pulse, as wide as half a cycle at tone, plus a tiny low-passed tail
            {
                const double w = 0.5 / clickTone;
                double v = t < w ? std::sin(3.141592653589793 * t / w) : 0.0;
                clickF.tick(v, lp, bp, hp);
                return 0.6 * v + 0.4 * lp * std::exp(-t / (len * 0.25));
            }
            case 3: // beater: band-passed noise, a bit longer
            {
                const double env = std::exp(-t / (len * 0.5));
                clickF.tick(rng.bipolar(), lp, bp, hp);
                return bp * env * 3.0;
            }
            case 4: // snap: very short sharp transient
            {
                const double env = std::exp(-t / (len * 0.1));
                clickF.tick(rng.bipolar() * 0.5 + (t < 1.5 / fs ? 1.0 : 0.0), lp, bp, hp);
                return hp * env * 1.2;
            }
            case 5: // thump: low-mid knock at tone / 16
            {
                if (t >= len * 2.0) return 0.0;
                const double fk = std::clamp(clickTone / 16.0, 80.0, 900.0);
                const double x = 1.0 - t / (len * 2.0);
                return std::sin(kTwoPi * fk * t) * x * x;
            }
            default: return 0.0;
        }
    }

    bool finished() const
    {
        if (fadeOut >= 0.0 && fadeOut <= 0.0) return true;
        const bool subDone = subLevel <= 0.0 || t >= attack + hold + subDecay;
        const bool clickDone = clickType == 0 || t >= clickLen * 4.0;
        bool ampDone;
        if (released) ampDone = t - relStartT >= release;
        else if (gateMode) ampDone = sustain <= 0.0 && t >= attack + hold + decay;
        else ampDone = t >= attack + hold + decay + (sustain > 0.0 ? release : 0.0);
        if (released && ! subDone) return ampDone;   // a gate release also ends the sub
        // let the filters ring out ~20 ms after everything is done
        return ampDone && subDone && clickDone && t >= endTime() + 0.02;
    }

    double endTime() const
    {
        double e = attack + hold + decay + (! gateMode && sustain > 0.0 ? release : 0.0);
        if (subLevel > 0.0) e = std::max(e, attack + hold + subDecay);
        if (clickType != 0) e = std::max(e, clickLen * 4.0);
        if (released) e = std::max(e, relStartT + release);
        return e;
    }

    double fs = 48000.0, t = 0.0, phase = 0.0;
    bool isActive = false, released = false, gateMode = false, lpOn = false, clip = true;
    double relStartT = 0.0, relStartLevel = 0.0, lastAmp = 0.0, fadeOut = -1.0;
    float vel = 1.0f;
    double semisOffset = 0.0;

    double f0 = 43.65, pitchAmt = 22, pitchTime = 0.011, pitchHold = 0.002, snapSemis = 0;
    int wave = 0;
    double phase0 = 0, subLevel = 0, subDecay = 0.3, punch = 0, punchDecay = 0.022;
    double attack = 0, hold = 0, decay = 0.3, decayCurve = 2, sustain = 0, release = 0.2;
    int clickType = 0;
    double clickLevel = 0, clickTone = 4000, clickLen = 0.008;
    double velGain = 1, outGain = 1;

    Svf hp1, lp1, lp2, clickF;
    Saturator sat;
    Rng rng;
};

// Monophonic kick engine with a crossfaded retrigger (the old hit fades out over 4 ms while the new one starts).
class KickEngine
{
public:
    void prepare(double sampleRate) { fs = sampleRate; for (auto& v : voices) v = KickVoice(); }

    void setSettings(const KickSettings& k)
    {
        settings = k;
        for (auto& v : voices) if (v.active()) v.updateBlock(settings);
    }
    const KickSettings& getSettings() const { return settings; }

    void noteOn(int note, float velocity)
    {
        for (auto& v : voices) if (v.active()) v.kill();
        // pick a voice that is not busy (or the quietest-to-steal: the oldest)
        KickVoice* chosen = nullptr;
        for (auto& v : voices) if (! v.active()) { chosen = &v; break; }
        if (chosen == nullptr)
        {
            chosen = &voices[0];
            for (auto& v : voices) if (v.time() > chosen->time()) chosen = &v;
        }
        seed = seed * 1664525u + 1013904223u;
        chosen->start(settings, fs, note, velocity, seed);
        current = chosen;
        currentNote = note;
    }

    void noteOff(int note)
    {
        if (current != nullptr && note == currentNote) current->noteOff();
    }

    void allNotesOff() { for (auto& v : voices) v.kill(); }

    void render(float* out, int n)
    {
        for (auto& v : voices) v.render(out, n);
    }

    bool anyActive() const
    {
        for (auto& v : voices) if (v.active()) return true;
        return false;
    }

private:
    double fs = 48000.0;
    KickSettings settings;
    KickVoice voices[3];
    KickVoice* current = nullptr;
    int currentNote = -1;
    uint32_t seed = 22222u;
};

// Renders one hit offline (for the waveform view, WAV export and tests). Holds the note for gateSeconds in Gate mode.
inline std::vector<float> renderKick(const KickSettings& k, double fs, double maxSeconds = 4.0, float velocity = 1.0f,
                                     double gateSeconds = 0.5, int note = -1)
{
    if (note < 0) note = k.i(pNote);   // preview: play the kick's own note
    KickEngine e;
    e.prepare(fs);
    e.setSettings(k);
    e.noteOn(note, velocity);
    std::vector<float> out;
    const int block = 256;
    const int maxN = (int) (maxSeconds * fs);
    const int gateN = (int) (gateSeconds * fs);
    bool off = false;
    out.reserve((size_t) std::min(maxN, (int) (fs * 2)));
    while ((int) out.size() < maxN)
    {
        const size_t pos = out.size();
        out.resize(pos + block, 0.0f);
        e.render(out.data() + pos, block);
        if (! off && (int) out.size() >= gateN) { e.noteOff(note); off = true; }
        if (! e.anyActive()) break;
    }
    // trim trailing silence
    size_t end = out.size();
    while (end > 0 && std::fabs(out[end - 1]) < 1.0e-5f) --end;
    out.resize(end);
    return out;
}

} // namespace kg
