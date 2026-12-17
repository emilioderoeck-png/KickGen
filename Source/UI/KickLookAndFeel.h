#pragma once
// "Brawl edition" look for KickGen: a two-colour fight poster. Hot red paper, black ink, bone highlights,
// Anton for headlines and labels, Special Elite (typewriter) for values. All colours and fonts live here.

#include <juce_gui_basics/juce_gui_basics.h>
#include "BinaryData.h"

namespace kgui
{

namespace Colours
{
    const juce::Colour red    { 0xffff3a1e };   // the paper
    const juce::Colour ink    { 0xff0b0908 };   // black ink
    const juce::Colour bone   { 0xffefe4c8 };   // highlights, values
    const juce::Colour dim    { 0xffb3a493 };   // control labels on ink
    const juce::Colour muted  { 0xff8c7d6c };   // hints on ink
    const juce::Colour track  { 0xff2b2420 };   // unfilled knob arc
    const juce::Colour ghost  { 0xff2a221d };   // ghosted round numbers
    const juce::Colour grid   { 0xff2f2721 };

    // older names, still used by a few call sites
    const juce::Colour accent = red;
    const juce::Colour text = bone;
    const juce::Colour textDim = dim;
}

namespace Fonts
{
    inline juce::Typeface::Ptr antonFace()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor(BinaryData::AntonRegular_ttf, BinaryData::AntonRegular_ttfSize);
        return t;
    }
    inline juce::Typeface::Ptr typeFace()
    {
        static auto t = juce::Typeface::createSystemTypefaceFor(BinaryData::SpecialEliteRegular_ttf, BinaryData::SpecialEliteRegular_ttfSize);
        return t;
    }
    // poster headline / label font
    inline juce::Font anton(float size) { return juce::Font(juce::FontOptions(antonFace()).withHeight(size)); }
    // typewriter font for values and small print
    inline juce::Font type(float size) { return juce::Font(juce::FontOptions(typeFace()).withHeight(size)); }
}

// Small deterministic noise, so grit looks the same every repaint.
struct Rng
{
    uint32_t s;
    explicit Rng(uint32_t seed) : s(seed * 2654435761u + 12345u) {}
    float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s & 0xffffff) / (float) 0xffffff; }
};

// Turns text into a path with a shaky, hand-printed outline.
inline juce::Path roughTextPath(const juce::String& text, const juce::Font& font, juce::Rectangle<float> area,
                                juce::Justification just, float wobble = 1.2f, uint32_t seed = 1)
{
    juce::GlyphArrangement ga;
    ga.addFittedText(font, text, area.getX(), area.getY(), area.getWidth(), area.getHeight(), just, 1, 1.0f);
    juce::Path p;
    ga.createPath(p);
    if (wobble <= 0.0f) return p;

    juce::Path out;
    Rng r(seed);
    // slow, smooth offsets so edges look chewed rather than noisy
    float ox = 0.0f, oy = 0.0f;
    for (juce::PathFlatteningIterator it(p, {}, 0.6f); it.next();)
    {
        ox = ox * 0.7f + (r.next() - 0.5f) * wobble;
        oy = oy * 0.7f + (r.next() - 0.5f) * wobble;
        const juce::Point<float> a(it.x1 + ox, it.y1 + oy), b(it.x2 + ox, it.y2 + oy);
        if (it.subPathIndex == 0) out.startNewSubPath(a);
        out.lineTo(b);
        if (it.closesSubPath) out.closeSubPath();
    }
    return out;
}

// Fills a path, then knocks small holes out of it in the colour underneath: worn, badly inked print.
inline void fillWorn(juce::Graphics& g, const juce::Path& p, juce::Colour ink, juce::Colour paper, float density = 0.012f, uint32_t seed = 7)
{
    g.setColour(ink);
    g.fillPath(p);
    if (density <= 0.0f) return;
    juce::Graphics::ScopedSaveState s(g);
    g.reduceClipRegion(p);
    const auto b = p.getBounds();
    Rng r(seed);
    const int n = (int) (b.getWidth() * b.getHeight() * density);
    g.setColour(paper);
    for (int i = 0; i < n; ++i)
    {
        const float x = b.getX() + r.next() * b.getWidth(), y = b.getY() + r.next() * b.getHeight();
        const float d = 0.6f + r.next() * r.next() * 3.2f;
        g.fillEllipse(x, y, d, d * (0.6f + r.next() * 0.8f));
    }
}

// A torn-paper strip: a rectangle with ragged top and bottom edges.
inline juce::Path tornStrip(juce::Rectangle<float> r, uint32_t seed, float tear = 3.0f)
{
    juce::Path p;
    Rng rng(seed);
    const int steps = juce::jmax(4, (int) (r.getWidth() / 26.0f));
    p.startNewSubPath(r.getX(), r.getY() + rng.next() * tear);
    for (int i = 1; i <= steps; ++i)
        p.lineTo(r.getX() + r.getWidth() * (float) i / (float) steps, r.getY() + rng.next() * tear);
    for (int i = steps; i >= 0; --i)
        p.lineTo(r.getX() + r.getWidth() * (float) i / (float) steps, r.getBottom() - rng.next() * tear);
    p.closeSubPath();
    return p;
}

class KickLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KickLookAndFeel()
    {
        using namespace Colours;
        setDefaultSansSerifTypeface(Fonts::typeFace());
        setColour(juce::ResizableWindow::backgroundColourId, ink);
        setColour(juce::Label::textColourId, bone);
        setColour(juce::Slider::textBoxTextColourId, bone);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxHighlightColourId, red.withAlpha(0.5f));
        setColour(juce::Slider::trackColourId, bone);
        setColour(juce::ComboBox::backgroundColourId, bone);
        setColour(juce::ComboBox::outlineColourId, ink);
        setColour(juce::ComboBox::textColourId, ink);
        setColour(juce::ComboBox::arrowColourId, red);
        setColour(juce::PopupMenu::backgroundColourId, ink);
        setColour(juce::PopupMenu::textColourId, bone);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, red);
        setColour(juce::PopupMenu::highlightedTextColourId, ink);
        setColour(juce::TextButton::buttonColourId, ink);
        setColour(juce::TextButton::buttonOnColourId, bone);
        setColour(juce::TextButton::textColourOffId, bone);
        setColour(juce::TextButton::textColourOnId, ink);
        setColour(juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        setColour(juce::ScrollBar::thumbColourId, ink);
        setColour(juce::TextEditor::backgroundColourId, bone);
        setColour(juce::TextEditor::outlineColourId, ink);
        setColour(juce::TextEditor::focusedOutlineColourId, red);
        setColour(juce::TextEditor::textColourId, ink);
        setColour(juce::TextEditor::highlightColourId, red.withAlpha(0.4f));
        setColour(juce::CaretComponent::caretColourId, red);
        setColour(juce::AlertWindow::backgroundColourId, ink);
        setColour(juce::AlertWindow::textColourId, bone);
        setColour(juce::AlertWindow::outlineColourId, red);
        setColour(juce::ToggleButton::textColourId, bone);
        setColour(juce::ToggleButton::tickColourId, red);
        setColour(juce::ToggleButton::tickDisabledColourId, dim);
        setColour(juce::TooltipWindow::backgroundColourId, bone);
        setColour(juce::TooltipWindow::textColourId, ink);
        setColour(juce::TooltipWindow::outlineColourId, ink);
    }

    juce::Font getLabelFont(juce::Label& l) override { return l.getFont(); }

    juce::Label* createSliderTextBox(juce::Slider& s) override
    {
        auto* l = LookAndFeel_V4::createSliderTextBox(s);
        l->setFont(Fonts::type(12.5f));
        return l;
    }

    // knob: thick arc, black disc with a bone ring, square pointer
    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s) override
    {
        const auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(2.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto c = bounds.getCentre();
        const float angle = start + pos * (end - start);
        const float lineW = radius * 0.25f;
        const float arcR = radius - lineW * 0.5f;
        const auto colour = s.findColour(juce::Slider::rotarySliderFillColourId);

        juce::Path track;
        track.addCentredArc(c.x, c.y, arcR, arcR, 0.0f, start, end, true);
        g.setColour(Colours::track);
        g.strokePath(track, juce::PathStrokeType(lineW, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));

        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float from = bipolar ? start + (float) s.valueToProportionOfLength(0.0) * (end - start) : start;
        juce::Path value;
        value.addCentredArc(c.x, c.y, arcR, arcR, 0.0f, juce::jmin(from, angle), juce::jmax(from, angle) + 0.001f, true);
        g.setColour(s.isEnabled() ? colour : Colours::dim);
        g.strokePath(value, juce::PathStrokeType(lineW, juce::PathStrokeType::mitered, juce::PathStrokeType::butt));

        const float knobR = radius * 0.54f;
        g.setColour(Colours::ink);
        g.fillEllipse(c.x - knobR, c.y - knobR, knobR * 2.0f, knobR * 2.0f);
        g.setColour(s.isMouseOverOrDragging() ? colour : Colours::bone);
        g.drawEllipse(c.x - knobR, c.y - knobR, knobR * 2.0f, knobR * 2.0f, radius * 0.09f);
        juce::Path pointer;
        const float pw = radius * 0.16f;
        pointer.addRectangle(-pw * 0.5f, -knobR + pw * 0.2f, pw, knobR);
        g.setColour(Colours::bone);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(c));
    }

    // variation slider: bone bar on ink, chunky square thumb
    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cy = (float) y + (float) h * 0.5f;
        g.setColour(Colours::track);
        g.fillRect((float) x, cy - 3.0f, (float) w, 6.0f);
        g.setColour(s.findColour(juce::Slider::trackColourId));
        g.fillRect((float) x, cy - 3.0f, pos - (float) x, 6.0f);
        g.setColour(Colours::red);
        g.fillRect(pos - 6.0f, cy - 9.0f, 12.0f, 18.0f);
        g.setColour(Colours::ink);
        g.drawRect(pos - 6.0f, cy - 9.0f, 12.0f, 18.0f, 2.0f);
    }

    // flat slabs: off = ink with a bone outline, on = bone
    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& bgColour, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat();
        if (down) r = r.translated(1.5f, 1.5f);
        const bool on = b.getToggleState();
        g.setColour(on ? b.findColour(juce::TextButton::buttonOnColourId) : bgColour);
        g.fillRect(r);
        if (! on)
        {
            g.setColour(over ? Colours::red : Colours::bone);
            g.drawRect(r, 2.0f);
        }
    }

    juce::Font getTextButtonFont(juce::TextButton&, int h) override { return Fonts::anton(juce::jmin(17.0f, (float) h * 0.55f)); }

    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRect(0, 0, w, h);
        juce::Path arrow;
        const float ax = (float) w - 13.0f, ay = (float) h * 0.5f;
        arrow.addTriangle(ax - 6.0f, ay - 4.0f, ax + 6.0f, ay - 4.0f, ax, ay + 5.0f);
        g.setColour(box.findColour(juce::ComboBox::arrowColourId));
        g.fillPath(arrow);
    }

    juce::Font getComboBoxFont(juce::ComboBox&) override { return Fonts::anton(15.0f); }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds(4, 1, box.getWidth() - 26, box.getHeight() - 2);
        label.setFont(Fonts::anton(juce::jmin(15.0f, (float) box.getHeight() * 0.5f)));
    }

    // two toggle looks: a square switch (default), or a filled checkbox when the button has the "checkbox" property
    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        auto r = b.getLocalBounds().toFloat();
        const bool on = b.getToggleState();
        if (b.getProperties()["checkbox"])
        {
            const auto ink = b.findColour(juce::ToggleButton::textColourId);
            auto box = juce::Rectangle<float>(r.getX() + 1.0f, r.getCentreY() - 10.0f, 20.0f, 20.0f);
            g.setColour(ink);
            if (on) g.fillRect(box); else g.drawRect(box, 2.5f);
            if (on)
            {
                juce::Path tick;
                tick.startNewSubPath(box.getX() + 4.0f, box.getCentreY());
                tick.lineTo(box.getX() + 8.5f, box.getBottom() - 4.5f);
                tick.lineTo(box.getRight() - 4.0f, box.getY() + 4.5f);
                g.setColour(Colours::red);
                g.strokePath(tick, juce::PathStrokeType(3.0f));
            }
            g.setColour(ink);
            g.setFont(Fonts::anton(15.0f));
            g.drawText(b.getButtonText(), r.withTrimmedLeft(30.0f), juce::Justification::centredLeft);
            return;
        }
        auto sw = juce::Rectangle<float>(46.0f, 26.0f).withCentre({ r.getCentreX(), r.getCentreY() });
        g.setColour(on ? b.findColour(juce::ToggleButton::tickColourId) : Colours::track);
        g.fillRect(sw);
        g.setColour(over ? Colours::red.brighter(0.3f) : Colours::bone);
        g.drawRect(sw, 2.0f);
        g.setColour(Colours::bone);
        g.fillRect(on ? sw.getRight() - 20.0f : sw.getX() + 4.0f, sw.getY() + 4.0f, 16.0f, sw.getHeight() - 8.0f);
    }

    void drawPopupMenuBackground(juce::Graphics& g, int w, int h) override
    {
        g.fillAll(Colours::ink);
        g.setColour(Colours::red);
        g.drawRect(0, 0, w, h, 2);
    }
    juce::Font getPopupMenuFont() override { return Fonts::anton(17.0f); }

    juce::Font getAlertWindowTitleFont() override { return Fonts::anton(26.0f); }
    juce::Font getAlertWindowMessageFont() override { return Fonts::type(15.0f); }
    juce::Font getAlertWindowFont() override { return Fonts::type(14.0f); }

    void fillTextEditorBackground(juce::Graphics& g, int w, int h, juce::TextEditor& e) override
    {
        g.setColour(e.findColour(juce::TextEditor::backgroundColourId));
        g.fillRect(0, 0, w, h);
    }
    void drawTextEditorOutline(juce::Graphics&, int, int, juce::TextEditor&) override {}

    void drawScrollbar(juce::Graphics& g, juce::ScrollBar&, int x, int y, int w, int h, bool vertical,
                       int thumbStart, int thumbSize, bool, bool) override
    {
        g.setColour(Colours::ink);
        if (vertical) g.fillRect(x + w / 2 - 2, thumbStart, 5, thumbSize);
        else g.fillRect(thumbStart, y + h / 2 - 2, thumbSize, 5);
    }

    juce::Rectangle<int> getTooltipBounds(const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent) override
    {
        const int w = juce::jmin(360, (int) juce::GlyphArrangement::getStringWidth(Fonts::type(14.0f), tip) + 20), h = 28;
        return juce::Rectangle<int>(pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 24,
                                    pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 6, w, h).constrainedWithin(parent);
    }
    void drawTooltip(juce::Graphics& g, const juce::String& text, int w, int h) override
    {
        g.fillAll(Colours::bone);
        g.setColour(Colours::ink);
        g.drawRect(0, 0, w, h, 2);
        g.setFont(Fonts::type(14.0f));
        g.drawFittedText(text, 8, 0, w - 16, h, juce::Justification::centredLeft, 1);
    }
};

} // namespace kgui
