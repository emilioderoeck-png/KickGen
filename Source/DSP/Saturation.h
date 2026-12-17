#pragma once
// Saturation types for KickGen. Each type is normalised so that a full-scale input (peak 1.0) comes out at about
// peak 1.0: more drive makes the kick denser and louder in RMS, not just louder at the peak.

#include <cmath>
#include <algorithm>

namespace kg
{

enum SatType { satOff = 0, satSoft, satTube, satTape, satHard, satFold, satOverdrive, satBitcrush };

struct Saturator
{
    int   type = satSoft;
    float gain = 1.0f;       // linear drive
    float norm = 1.0f;       // 1 / shape(gain)
    float mix  = 1.0f;
    float fs   = 48000.0f;

    // state
    float tapeLp = 0.0f, holdVal = 0.0f, holdCount = 0.0f;

    void reset() { tapeLp = holdVal = holdCount = 0.0f; }

    static float shape(int t, float x)
    {
        switch (t)
        {
            case satSoft:      return std::tanh(x);
            case satTube:
            {
                // asymmetric: positive half rounds earlier than the negative half (even harmonics); the bias offset is removed
                const float b = 0.25f;
                return std::tanh(x + b) - std::tanh(b);
            }
            case satTape:      return x / (1.0f + std::fabs(x));
            case satHard:      return std::clamp(x, -1.0f, 1.0f);
            case satFold:
            {
                // sine foldback: gentle at low drive, wavefolding once the drive pushes past full scale
                return std::sin(x * 1.5707963f);
            }
            case satOverdrive:
            {
                // diode-like, harder on the negative half
                return x >= 0.0f ? 1.0f - std::exp(-x) : -0.85f * (1.0f - std::exp(1.3f * x));
            }
            default:           return x;
        }
    }

    void prepare(int newType, float driveDb, float newMix, float sampleRate)
    {
        if (newType != type) reset();
        type = newType;
        fs = sampleRate;
        mix = std::clamp(newMix, 0.0f, 1.0f);
        gain = std::pow(10.0f, driveDb / 20.0f);
        if (type == satOff || type == satBitcrush) { norm = 1.0f; return; }
        float ref = std::fabs(shape(type, gain));
        if (type == satFold) ref = 1.0f;            // fold already lives in [-1, 1]
        if (type == satTube) ref = std::max(std::fabs(shape(type, gain)), std::fabs(shape(type, -gain)));
        norm = ref > 1.0e-4f ? 1.0f / ref : 1.0f;
        if (type == satFold || type == satHard) norm = std::min(norm, 1.0f / std::min(gain, 1.0f));
    }

    float process(float x)
    {
        if (type == satOff) return x;
        float wet;
        if (type == satBitcrush)
        {
            // drive 0..36 dB maps to 16..3 bits and 1x..12x sample-rate reduction
            const float amt = std::clamp((20.0f * std::log10(gain)) / 36.0f, 0.0f, 1.0f);
            const float bits = 16.0f - 13.0f * amt;
            const float steps = std::pow(2.0f, bits - 1.0f);
            const float hold = 1.0f + 11.0f * amt * amt * (fs / 48000.0f);
            if ((holdCount += 1.0f) >= hold) { holdCount -= hold; holdVal = std::round(x * steps) / steps; }
            wet = holdVal;
        }
        else
        {
            wet = shape(type, x * gain) * norm;
            if (type == satTape)
            {
                // tape loses top end as it is pushed
                const float amt = std::clamp((gain - 1.0f) / 30.0f, 0.0f, 1.0f);
                const float fc = 18000.0f - 12000.0f * amt;
                const float a = 1.0f - std::exp(-6.2831853f * fc / fs);
                tapeLp += a * (wet - tapeLp);
                wet = tapeLp;
            }
        }
        return x + mix * (wet - x);
    }
};

} // namespace kg
