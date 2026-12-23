#pragma once
// The ring: the current kick drawn in bone ink on a black canvas, with ropes and corner pads. The red dashed line is
// the pitch sweep. On every hit the kick comes alive: the wave jumps, a playhead runs through it in real time and the
// ropes shake. Click it to hear the kick, drag it out to drop the
// kick as a WAV file into Logic or Finder.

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

    // a hit: next round, start the wave moving
    void flash()
    {
        ++round;
        hitMs = juce::Time::getMillisecondCounterHiRes();
        animating = true;
        repaint();
    }
    void tickFlash()
    {
        if (! animating) return;
        if (sinceHit() > std::max(0.25, duration) + 0.12) animating = false;
        repaint();
    }

    void paint(juce::Graphics& g) override
    {
        const float e = animating ? (float) sinceHit() : 1.0e3f;
        const auto r = getLocalBounds().toFloat();
        const float w = r.getWidth(), h = r.getHeight();
        g.setColour(Colours::ink);
        g.fillRect(r);

        const auto plot = plotArea();
        // 100 ms marks
        if (duration > 0.0)
        {
            g.setFont(Fonts::type(12.0f));
            const double step = duration > 1.5 ? 0.5 : (duration > 0.6 ? 0.2 : 0.1);
            for (double t = step; t < duration; t += step)
            {
                const float x = plot.getX() + (float) (t / duration) * plot.getWidth();
                g.setColour(Colours::grid);
                g.fillRect(x, plot.getY() + 20.0f, 1.5f, plot.getHeight() - 20.0f);
                g.setColour(Colours::muted);
                g.drawText(juce::String(juce::roundToInt(t * 1000)) + " MS", juce::roundToInt(x) + 6, juce::roundToInt(plot.getBottom()) - 16, 70, 14,
                           juce::Justification::centredLeft);
            }
        }

        // the kick: red hatching inside, bone outline. While it plays, the wave jumps and shudders, and the part not
        // played yet waits in a dimmer ink until the playhead reaches it.
        const float pop = 1.0f + 0.38f * std::exp(-e / 0.07f);
        const float shudder = 4.0f * std::exp(-e / 0.05f) * std::sin(e * 95.0f);
        const auto waveT = juce::AffineTransform::scale(1.0f, pop, 0.0f, midY).translated(shudder, 0.0f);
        auto fillT = fillPath, lineT = outlinePath;
        fillT.applyTransform(waveT);
        lineT.applyTransform(waveT);
        const float playX = animating && duration > 0.0 ? plot.getX() + (float) (e / duration) * plot.getWidth() : r.getRight() + 10.0f;
        for (int part = 0; part < 2; ++part)
        {
            const bool played = part == 0;
            juce::Graphics::ScopedSaveState s(g);
            g.reduceClipRegion(played ? juce::Rectangle<int>(0, 0, (int) playX, (int) h) : juce::Rectangle<int>((int) playX, 0, (int) w, (int) h));
            {
                juce::Graphics::ScopedSaveState s2(g);
                g.reduceClipRegion(fillT);
                g.setColour(played ? Colours::red : Colours::red.withAlpha(0.35f));
                for (float x = plot.getX() - h; x < plot.getRight() + h; x += 7.0f)
                    g.drawLine(x, plot.getBottom(), x + plot.getHeight(), plot.getY(), 3.0f);
            }
            g.setColour(played ? Colours::bone : Colours::muted);
            g.strokePath(lineT, juce::PathStrokeType(played ? 3.0f : 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }
        if (playX < plot.getRight())
        {
            g.setColour(Colours::red);
            g.fillRect(playX - 2.0f, plot.getY() + 20.0f, 4.0f, plot.getHeight() - 20.0f);
            g.setColour(Colours::bone);
            g.fillRect(playX - 0.5f, plot.getY() + 20.0f, 1.0f, plot.getHeight() - 20.0f);
        }
        juce::Path dashed;
        const float dashes[] = { 10.0f, 6.0f };
        juce::PathStrokeType(2.5f).createDashedStroke(dashed, pitchPath, dashes, 2);
        g.setColour(Colours::red);
        g.fillPath(dashed);

        // ropes (with a twist pattern), posts and corner pads
        // the ropes shake on a hit (a sagging string, fixed at the posts)
        const float wob = 3.5f * std::exp(-e / 0.18f) * std::sin(e * 38.0f);
        for (auto [y, t] : { std::pair<float, float> { 12.0f, 7.0f }, { 28.0f, 5.0f }, { h - 12.0f, 7.0f } })
        {
            for (float x = 0.0f; x < w; x += 12.0f)
            {
                const float dy = wob * std::sin(juce::MathConstants<float>::pi * x / w) * (y > h * 0.5f ? -1.0f : 1.0f);
                g.setColour(Colours::bone);
                g.fillRect(x, y - t * 0.5f + dy, 12.0f, t);
                g.setColour(Colours::ink.withAlpha(0.55f));
                g.fillRect(x, y - t * 0.5f + dy, 3.0f, t);
            }
        }
        for (float x : { 0.0f, w - 18.0f })
        {
            g.setColour(Colours::bone);
            g.fillRect(x, 0.0f, 18.0f, h);
            g.setColour(Colours::red);
            g.fillRect(x, 4.0f, 18.0f, 32.0f);
            g.fillRect(x, h - 26.0f, 18.0f, 22.0f);
        }

        // round tag and hint
        auto tag = juce::Rectangle<float>(34.0f, 40.0f, 92.0f, 22.0f);
        g.setColour(Colours::red);
        g.fillRect(tag);
        g.setColour(Colours::ink);
        g.setFont(Fonts::anton(16.0f));
        g.drawText("ROUND " + juce::String(round), tag, juce::Justification::centred);
        g.setColour(Colours::muted);
        g.setFont(Fonts::type(12.5f));
        g.drawText("CLICK TO RING THE BELL  /  DRAG OUT TO DROP THE WAV IN LOGIC", juce::roundToInt(tag.getRight()) + 10, 40, 480, 22,
                   juce::Justification::centredLeft);

        // the note: huge outlined letters, then the stats
        const int note = settings.i(kg::pNote);
        juce::String fine;
        if (std::abs(settings[kg::pFine]) >= 0.5f)
            fine = (settings[kg::pFine] > 0 ? " +" : " ") + juce::String(juce::roundToInt(settings[kg::pFine]));
        const auto noteArea = juce::Rectangle<float>(w - 330.0f, 34.0f, 296.0f, 74.0f);
        auto notePath = roughTextPath(juce::String(kg::noteName(note)) + fine, Fonts::anton(82.0f), noteArea,
                                      juce::Justification::topRight, 0.8f, (uint32_t) note);
        g.setColour(Colours::bone);
        g.strokePath(notePath, juce::PathStrokeType(2.2f));
        const double hz = kg::fundamentalHz(settings);
        const juce::String dot(juce::CharPointer_UTF8("  \xc2\xb7  "));
        juce::String info = juce::String(hz, 1) + " HZ" + dot + juce::String(juce::roundToInt(duration * 1000.0)) + " MS" + dot + "PEAK "
                          + juce::String(juce::Decibels::gainToDecibels(peak, -60.0f), 1) + " DB";
        if (settings.b(kg::pFollowMidi)) info = "MIDI SETS THE NOTE" + dot + info;
        g.setFont(Fonts::type(13.0f));
        const float iw = juce::GlyphArrangement::getStringWidth(g.getCurrentFont(), info) + 16.0f;
        const auto infoBox = juce::Rectangle<float>(w - 34.0f - iw, 108.0f, iw, 20.0f);
        g.setColour(Colours::ink);
        g.fillRect(infoBox);
        g.setColour(Colours::bone);
        g.drawText(info, infoBox.reduced(8.0f, 0.0f), juce::Justification::centredRight);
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
    double sinceHit() const { return (juce::Time::getMillisecondCounterHiRes() - hitMs) * 0.001; }

    juce::Rectangle<float> plotArea() const { return getLocalBounds().toFloat().reduced(40.0f, 0.0f).withTrimmedTop(36.0f).withTrimmedBottom(20.0f); }

    void buildPaths()
    {
        fillPath.clear(); outlinePath.clear(); pitchPath.clear();
        const auto plot = plotArea();
        if (data.empty() || plot.getWidth() < 4.0f) { duration = 0.0; return; }
        duration = (double) data.size() / fs;
        const int cols = (int) plot.getWidth();
        const float mid = plot.getCentreY() + 8.0f, halfH = plot.getHeight() * 0.46f;
        midY = mid;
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
        const double pa = settings[kg::pPitchAmt], pt = settings[kg::pPitchTime] * 0.001, ph = settings[kg::pPitchHold] * 0.001;
        const double snap = settings[kg::pSnap] * 12.0;
        const double top = std::max(1.0, pa + snap);
        for (int c = 0; c < cols; c += 2)
        {
            const double t = (double) c / cols * duration;
            const double semis = (t < ph ? pa : pa * std::exp(-(t - ph) / pt)) + snap * std::exp(-t / 0.001);
            const float y = plot.getBottom() - 10.0f - (float) (semis / top) * (plot.getHeight() - 36.0f);
            if (c == 0) pitchPath.startNewSubPath(plot.getX(), y); else pitchPath.lineTo(plot.getX() + (float) c, y);
        }
    }

    kg::KickSettings settings;
    std::vector<float> data;
    double fs = 48000.0, duration = 0.0;
    float peak = 0.0f;
    int round = 1;
    double hitMs = 0.0;
    float midY = 120.0f;
    bool animating = false;
    bool dragStarted = false;
    juce::Path fillPath, outlinePath, pitchPath;
};

} // namespace kgui
