#pragma once
// Knob, menu and switch controls bound to parameters, the torn strips ("Section") that hold a row of them,
// and the poster buttons: slabs, arrow triangles and the boxing glove.

#include <juce_audio_processors/juce_audio_processors.h>
#include "KickLookAndFeel.h"
#include "../DSP/KickParams.h"

namespace kgui
{

using APVTS = juce::AudioProcessorValueTreeState;

inline void styleControlLabel(juce::Label& l, const juce::String& text)
{
    l.setText(text, juce::dontSendNotification);
    l.setJustificationType(juce::Justification::centred);
    l.setFont(Fonts::anton(12.5f));
    l.setColour(juce::Label::textColourId, Colours::dim);
    l.setInterceptsMouseClicks(false, false);
}

// A rotary knob with its name above and its value below. Double-click resets it, drag with Shift for fine control.
class Knob : public juce::Component
{
public:
    Knob(APVTS& state, int param, juce::Colour colour = Colours::red, const juce::String& label = {})
    {
        const auto& s = kg::specs()[(size_t) param];
        styleControlLabel(name, label.isNotEmpty() ? label : juce::String(s.name).toUpperCase());
        addAndMakeVisible(name);

        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 16);
        slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
        slider.setColour(juce::Slider::textBoxTextColourId, Colours::bone);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        slider.setRotaryParameters(juce::degreesToRadians(225.0f), juce::degreesToRadians(495.0f), true);
        slider.setVelocityBasedMode(false);
        slider.setMouseDragSensitivity(220);
        addAndMakeVisible(slider);
        attachment = std::make_unique<APVTS::SliderAttachment>(state, s.id, slider);
        slider.setDoubleClickReturnValue(true, s.def);
        if (auto* p = state.getParameter(s.id)) slider.setTooltip(p->getName(64));
    }

    void resized() override
    {
        auto r = getLocalBounds();
        name.setBounds(r.removeFromTop(15));
        slider.setBounds(r);
    }

    juce::Slider slider;

private:
    juce::Label name;
    std::unique_ptr<APVTS::SliderAttachment> attachment;
};

class Choice : public juce::Component
{
public:
    Choice(APVTS& state, int param, const juce::String& label = {})
    {
        const auto& s = kg::specs()[(size_t) param];
        styleControlLabel(name, label.isNotEmpty() ? label : juce::String(s.name).toUpperCase());
        addAndMakeVisible(name);
        int id = 1;
        for (auto& c : s.choices) box.addItem(juce::String(c).toUpperCase(), id++);
        addAndMakeVisible(box);
        attachment = std::make_unique<APVTS::ComboBoxAttachment>(state, s.id, box);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        name.setBounds(r.removeFromTop(15));
        box.setBounds(r.withSizeKeepingCentre(r.getWidth() - 4, 30).translated(0, -6));
    }

    juce::ComboBox box;

private:
    juce::Label name;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

// a square switch with the parameter's name above and a short word below
class Switch : public juce::Component
{
public:
    Switch(APVTS& state, int param, const juce::String& label, const juce::String& word)
    {
        const auto& s = kg::specs()[(size_t) param];
        styleControlLabel(name, label);
        addAndMakeVisible(name);
        styleControlLabel(below, word);
        below.setColour(juce::Label::textColourId, Colours::bone);
        addAndMakeVisible(below);
        addAndMakeVisible(button);
        attachment = std::make_unique<APVTS::ButtonAttachment>(state, s.id, button);
        if (auto* p = state.getParameter(s.id)) button.setTooltip(p->getName(64));
    }
    void resized() override
    {
        auto r = getLocalBounds();
        name.setBounds(r.removeFromTop(15));
        auto mid = r.withSizeKeepingCentre(r.getWidth(), 50);
        button.setBounds(mid.removeFromTop(32));
        below.setBounds(mid.removeFromTop(16));
    }
    juce::ToggleButton button;

private:
    juce::Label name, below;
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// A torn black strip: its name runs up the left edge, a ghosted round number sits behind the controls.
class Section : public juce::Component
{
public:
    Section(const juce::String& t, const juce::String& num, juce::Colour c, float tiltDegrees, uint32_t tearSeed)
        : title(t), number(num), colour(c), tilt(tiltDegrees), seed(tearSeed) {}

    juce::Colour arcColour() const { return colour; }

    void add(juce::Component* c, int width)
    {
        items.push_back({ c, width });
        addAndMakeVisible(c);
    }

    int preferredWidth() const
    {
        int w = labelW + 14;
        for (auto& i : items) w += i.width;
        return w;
    }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat().reduced(3.0f);
        const auto c = r.getCentre();
        g.setColour(Colours::ink);
        g.fillPath(tornStrip(r, seed, 4.0f), juce::AffineTransform::rotation(juce::degreesToRadians(tilt), c.x, c.y));

        // ghosted round number, top right
        auto num = roughTextPath(number, Fonts::anton(84.0f), { r.getRight() - 110.0f, r.getY() + 12.0f, 104.0f, 96.0f },
                                 juce::Justification::topRight, 1.2f, seed);
        g.setColour(Colours::ghost);
        g.strokePath(num, juce::PathStrokeType(2.0f));

        // name, reading bottom to top
        juce::Graphics::ScopedSaveState s(g);
        g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi).translated(r.getX() + 6.0f, r.getBottom() - 6.0f));
        g.setColour(colour);
        g.setFont(Fonts::anton(16.0f).withExtraKerningFactor(0.08f));
        g.drawText(title, 0, 0, (int) r.getHeight() - 12, labelW, juce::Justification::centred);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(8, 6);
        r.removeFromLeft(labelW + 4);
        int total = 0;
        for (auto& i : items) total += i.width;
        const float scale = total > 0 ? (float) r.getWidth() / (float) total : 1.0f;
        float x = (float) r.getX();
        for (auto& i : items)
        {
            const float w = (float) i.width * scale;
            const int iw = juce::jmin(i.width + 10, juce::roundToInt(w));
            i.comp->setBounds(juce::roundToInt(x + (w - (float) iw) * 0.5f), r.getY(), iw, r.getHeight());
            x += w;
        }
    }

private:
    static constexpr int labelW = 22;
    struct Item { juce::Component* comp; int width; };
    std::vector<Item> items;
    juce::String title, number;
    juce::Colour colour;
    float tilt;
    uint32_t seed;
};

// A flat poster slab with a hard offset shadow, optionally tilted, optionally with a play triangle.
class SlabButton : public juce::Button
{
public:
    SlabButton(const juce::String& label, juce::Colour fillC, juce::Colour textC, float fontSize)
        : juce::Button(label), fill(fillC), textCol(textC), size(fontSize) {}

    juce::Colour fill, textCol, shadow { juce::Colours::transparentBlack }, border { juce::Colours::transparentBlack };
    float size, tilt = 0.0f, shadowOffset = 0.0f;
    bool playIcon = false;

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced(4.0f + shadowOffset * 0.5f);
        r = r.withTrimmedRight(shadowOffset * 0.5f).withTrimmedBottom(shadowOffset * 0.5f);
        if (down) r = r.translated(shadowOffset * 0.6f, shadowOffset * 0.6f);
        const auto c = r.getCentre();
        juce::Graphics::ScopedSaveState s(g);
        g.addTransform(juce::AffineTransform::rotation(juce::degreesToRadians(tilt), c.x, c.y));
        if (shadowOffset > 0.0f && ! down)
        {
            g.setColour(shadow);
            g.fillRect(r.translated(shadowOffset, shadowOffset));
        }
        g.setColour(fill);
        g.fillRect(r);
        if (! border.isTransparent())
        {
            g.setColour(over ? Colours::bone : border);
            g.drawRect(r, 2.0f);
        }
        auto tr = r;
        if (playIcon)
        {
            auto icon = tr.removeFromLeft(tr.getWidth() * 0.36f).withSizeKeepingCentre(size * 0.62f, size * 0.74f).translated(8.0f, 0.0f);
            juce::Path p;
            p.addTriangle(icon.getX(), icon.getY(), icon.getRight(), icon.getCentreY(), icon.getX(), icon.getBottom());
            g.setColour(Colours::red);
            g.fillPath(p);
            tr.removeFromRight(8.0f);
        }
        g.setColour(over && border.isTransparent() ? textCol.interpolatedWith(Colours::red, 0.35f) : textCol);
        g.setFont(Fonts::anton(size).withExtraKerningFactor(0.04f));
        g.drawText(getButtonText(), tr, juce::Justification::centred);
    }
};

// A solid ink triangle pointing left or right (previous / next kick).
class TriButton : public juce::Button
{
public:
    explicit TriButton(bool pointsRight) : juce::Button(pointsRight ? "next" : "prev"), right(pointsRight) {}
    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        auto r = getLocalBounds().toFloat().reduced(2.0f);
        if (down) r = r.translated(right ? 2.0f : -2.0f, 0.0f);
        juce::Path p;
        if (right) p.addTriangle(r.getX(), r.getY(), r.getRight(), r.getCentreY(), r.getX(), r.getBottom());
        else p.addTriangle(r.getRight(), r.getY(), r.getX(), r.getCentreY(), r.getRight(), r.getBottom());
        g.setColour(over ? Colours::bone : Colours::ink);
        g.fillPath(p);
    }
private:
    bool right;
};

// GENERATE: a big boxing glove punching in over the corner of the ring. Only the glove itself is clickable.
class GloveButton : public juce::Button
{
public:
    GloveButton() : juce::Button("GENERATE") {}

    void paintButton(juce::Graphics& g, bool over, bool down) override
    {
        juce::Graphics::ScopedSaveState s(g);
        g.addTransform(gloveTransform(down));
        const auto fist = fistPath(), cuff = cuffPath();
        g.setColour(Colours::ink);
        g.fillPath(fist, juce::AffineTransform::translation(9.0f, 9.0f));
        g.fillPath(cuff, juce::AffineTransform::translation(9.0f, 9.0f));

        g.setColour(Colours::bone);
        g.fillPath(cuff);
        g.setColour(Colours::ink);
        g.strokePath(cuff, juce::PathStrokeType(5.0f));
        for (int i = 0; i < 4; ++i)
            g.drawLine(158.0f, 40.0f + 24.0f * (float) i, 186.0f, 52.0f + 24.0f * (float) i, 4.0f);

        g.setColour(over ? Colours::bone.brighter(0.08f) : Colours::bone);
        g.fillPath(fist);
        g.setColour(Colours::ink);
        g.strokePath(fist, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path thumb;
        thumb.startNewSubPath(54.0f, 128.0f);
        thumb.cubicTo(58.0f, 106.0f, 88.0f, 98.0f, 114.0f, 108.0f);
        thumb.cubicTo(120.0f, 120.0f, 110.0f, 134.0f, 90.0f, 136.0f);
        g.setColour(Colours::bone);
        g.fillPath(thumb);
        g.setColour(Colours::ink);
        g.strokePath(thumb, juce::PathStrokeType(5.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        juce::Path shine;
        shine.startNewSubPath(36.0f, 40.0f);
        shine.cubicTo(58.0f, 26.0f, 96.0f, 24.0f, 126.0f, 34.0f);
        g.setColour(Colours::red);
        g.strokePath(shine, juce::PathStrokeType(7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        g.setColour(Colours::ink);
        g.setFont(Fonts::anton(34.0f).withExtraKerningFactor(0.03f));
        g.drawText("GENERATE", 14, 60, 140, 40, juce::Justification::centred);
    }

    bool hitTest(int x, int y) override
    {
        const auto inv = gloveTransform(false).inverted();
        float px = (float) x, py = (float) y;
        inv.transformPoint(px, py);
        return fistPath().contains(px, py) || cuffPath().contains(px, py);
    }

private:
    juce::AffineTransform gloveTransform(bool down) const
    {
        // glove is drawn in a 210 x 170 box, tilted up
        const float sx = (float) getWidth() / 210.0f, sy = (float) getHeight() / 170.0f;
        return juce::AffineTransform::rotation(juce::degreesToRadians(-12.0f), 105.0f, 85.0f)
            .translated(down ? -6.0f : 0.0f, down ? 2.0f : 0.0f)
            .scaled(sx, sy);
    }
    static juce::Path fistPath()
    {
        juce::Path p;
        p.startNewSubPath(150.0f, 30.0f);
        p.cubicTo(120.0f, 6.0f, 56.0f, 4.0f, 28.0f, 24.0f);
        p.cubicTo(4.0f, 40.0f, 2.0f, 100.0f, 24.0f, 124.0f);
        p.cubicTo(46.0f, 148.0f, 110.0f, 154.0f, 150.0f, 136.0f);
        p.closeSubPath();
        return p;
    }
    static juce::Path cuffPath()
    {
        juce::Path p;
        p.addRectangle(144.0f, 24.0f, 56.0f, 118.0f);
        return p;
    }
};

} // namespace kgui
