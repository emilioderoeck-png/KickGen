#pragma once
// Shows the current kick: waveform (orange), pitch sweep (blue), the note it lands on, its length and peak.
// Click it to hear the kick, drag it out to drop the kick as a WAV file into Logic or Finder.

#include <juce_gui_basics/juce_gui_basics.h>
#include "KickLookAndFeel.h"
#include "../DSP/KickEngine.h"

namespace kgui
{

class WaveformView : public juce::Component
{
public:
    std::function<void()> onClick;
    std::function<void()> onDragOut;

    void setKick(const kg::KickSettings& k, std::vector<float> samples, double sampleRate)
    {
        settings = k;
        data = std::move(samples);
        fs = sampleRate;
        peak = 0.0f;
        for (float v : data) peak = std::max(peak, std::fabs(v));
        buildPaths();
        repaint();
    }

    void flash() { flashAlpha = 1.0f; repaint(); }
    void tickFlash()
    {
        if (flashAlpha > 0.0f) { flashAlpha = std::max(0.0f, flashAlpha - 0.12f); repaint(); }
    }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(Colours::panel);
        g.fillRoundedRectangle(r, 10.0f);
        if (flashAlpha > 0.0f)
        {
            g.setColour(Colours::accent.withAlpha(0.10f * flashAlpha));
            g.fillRoundedRectangle(r, 10.0f);
        }

        const auto plot = plotArea();
        // grid: zero line and 100 ms marks
        g.setColour(Colours::outline);
        g.drawHorizontalLine(juce::roundToInt(plot.getCentreY()), plot.getX(), plot.getRight());
        if (duration > 0.0)
        {
            g.setFont(juce::Font(juce::FontOptions(10.0f)));
            const double step = duration > 1.5 ? 0.5 : (duration > 0.6 ? 0.2 : 0.1);
            for (double t = step; t < duration; t += step)
            {
                const float x = plot.getX() + (float) (t / duration) * plot.getWidth();
                g.setColour(Colours::outline.withAlpha(0.6f));
                g.drawVerticalLine(juce::roundToInt(x), plot.getY(), plot.getBottom());
                g.setColour(Colours::textDim.withAlpha(0.7f));
                g.drawText(juce::String(juce::roundToInt(t * 1000)) + " ms", juce::roundToInt(x) + 3, juce::roundToInt(plot.getBottom()) - 14, 60, 12,
                           juce::Justification::centredLeft);
            }
        }

        g.setColour(Colours::accent.withAlpha(0.25f));
        g.fillPath(fillPath);
        g.setColour(Colours::accent);
        g.strokePath(outlinePath, juce::PathStrokeType(1.2f));
        g.setColour(Colours::accent2.withAlpha(0.9f));
        g.strokePath(pitchPath, juce::PathStrokeType(1.6f));

        // readout
        const int note = settings.i(kg::pNote);
        const double hz = kg::fundamentalHz(settings);
        juce::String fine;
        if (std::abs(settings[kg::pFine]) >= 0.5f)
            fine = (settings[kg::pFine] > 0 ? " +" : " ") + juce::String(juce::roundToInt(settings[kg::pFine])) + " ct";
        g.setColour(Colours::text);
        g.setFont(juce::Font(juce::FontOptions(26.0f, juce::Font::bold)));
        g.drawText(juce::String(kg::noteName(note)) + fine, getLocalBounds().reduced(16, 10).removeFromTop(30), juce::Justification::topRight);
        g.setFont(juce::Font(juce::FontOptions(13.0f)));
        g.setColour(Colours::textDim);
        juce::String info = juce::String(hz, 2) + " Hz   " + juce::String(juce::roundToInt(duration * 1000.0)) + " ms   peak "
                          + juce::String(juce::Decibels::gainToDecibels(peak, -60.0f), 1) + " dB";
        if (settings.b(kg::pFollowMidi)) info += "   (preview note; MIDI plays the key you press)";
        g.drawText(info, getLocalBounds().reduced(16, 10).withTrimmedTop(32).removeFromTop(18), juce::Justification::topRight);

        g.setFont(juce::Font(juce::FontOptions(11.0f)));
        g.setColour(Colours::textDim.withAlpha(0.8f));
        g.drawText("click to play  |  drag out to drop the WAV into Logic", juce::roundToInt(plot.getX()) + 50, juce::roundToInt(plot.getY()) + 2, 400, 12,
                   juce::Justification::centredLeft);
        g.setColour(Colours::accent2);
        g.drawText("pitch", juce::roundToInt(plot.getX()) + 4, juce::roundToInt(plot.getY()) + 2, 40, 12, juce::Justification::centredLeft);
    }

    void resized() override { buildPaths(); }

    void mouseDown(const juce::MouseEvent&) override { dragStarted = false; }
    void mouseDrag(const juce::MouseEvent& e) override
    {
        if (! dragStarted && e.getDistanceFromDragStart() > 8)
        {
            dragStarted = true;
            if (onDragOut) onDragOut();
        }
    }
    void mouseUp(const juce::MouseEvent& e) override
    {
        if (! dragStarted && ! e.mouseWasDraggedSinceMouseDown() && onClick) onClick();
    }
    void mouseEnter(const juce::MouseEvent&) override { setMouseCursor(juce::MouseCursor::PointingHandCursor); }

private:
    juce::Rectangle<float> plotArea() const { return getLocalBounds().toFloat().reduced(14.0f, 12.0f); }

    void buildPaths()
    {
        fillPath.clear(); outlinePath.clear(); pitchPath.clear();
        const auto plot = plotArea();
        if (data.empty() || plot.getWidth() < 4.0f) { duration = 0.0; return; }
        duration = (double) data.size() / fs;
        const int cols = (int) plot.getWidth();
        const float mid = plot.getCentreY(), halfH = plot.getHeight() * 0.42f;
        const float scale = peak > 1.0e-4f ? 1.0f / std::max(peak, 0.5f) : 1.0f;
        std::vector<float> hi((size_t) cols), lo((size_t) cols);
        for (int c = 0; c < cols; ++c)
        {
            const size_t a = (size_t) ((double) c / cols * (double) data.size());
            const size_t b = std::max(a + 1, (size_t) ((double) (c + 1) / cols * (double) data.size()));
            float mx = -1.0f, mn = 1.0f;
            for (size_t i = a; i < b && i < data.size(); ++i) { mx = std::max(mx, data[i]); mn = std::min(mn, data[i]); }
            hi[(size_t) c] = mid - std::max(mx, 0.0f) * scale * halfH;
            lo[(size_t) c] = mid - std::min(mn, 0.0f) * scale * halfH;
        }
        fillPath.startNewSubPath(plot.getX(), hi[0]);
        outlinePath.startNewSubPath(plot.getX(), hi[0]);
        for (int c = 1; c < cols; ++c) { fillPath.lineTo(plot.getX() + (float) c, hi[(size_t) c]); outlinePath.lineTo(plot.getX() + (float) c, hi[(size_t) c]); }
        for (int c = cols - 1; c >= 0; --c) fillPath.lineTo(plot.getX() + (float) c, lo[(size_t) c]);
        fillPath.closeSubPath();
        outlinePath.startNewSubPath(plot.getX(), lo[0]);
        for (int c = 1; c < cols; ++c) outlinePath.lineTo(plot.getX() + (float) c, lo[(size_t) c]);

        // pitch sweep, log frequency, from the note (bottom of the plot) up to the start of the sweep
        const double pa = settings[kg::pPitchAmt], pt = settings[kg::pPitchTime] * 0.001, pc = settings[kg::pPitchCurve];
        const double snap = settings[kg::pSnap] * 24.0;
        const double top = std::max(1.0, pa + snap);
        for (int c = 0; c < cols; ++c)
        {
            const double t = (double) c / cols * duration;
            double semis = (t < pt ? pa * std::pow(1.0 - t / pt, pc) : 0.0) + snap * std::exp(-t / 0.002);
            const float y = plot.getBottom() - 6.0f - (float) (semis / top) * (plot.getHeight() - 18.0f);
            if (c == 0) pitchPath.startNewSubPath(plot.getX(), y); else pitchPath.lineTo(plot.getX() + (float) c, y);
        }
    }

    kg::KickSettings settings;
    std::vector<float> data;
    double fs = 48000.0, duration = 0.0;
    float peak = 0.0f, flashAlpha = 0.0f;
    bool dragStarted = false;
    juce::Path fillPath, outlinePath, pitchPath;
};

} // namespace kgui
