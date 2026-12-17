#pragma once
// Dark, flat look for KickGen. All colours live here so the design can be redone in one place.

#include <juce_gui_basics/juce_gui_basics.h>

namespace kgui
{

namespace Colours
{
    const juce::Colour bg        { 0xff0f1115 };
    const juce::Colour panel     { 0xff181b21 };
    const juce::Colour panelHi   { 0xff20242c };
    const juce::Colour outline   { 0xff2a2f38 };
    const juce::Colour text      { 0xffe8eaee };
    const juce::Colour textDim   { 0xff8a919e };
    const juce::Colour accent    { 0xffff5a36 };   // kick orange
    const juce::Colour accent2   { 0xff36c5ff };   // pitch blue
    const juce::Colour track     { 0xff2b3039 };
}

class KickLookAndFeel : public juce::LookAndFeel_V4
{
public:
    KickLookAndFeel()
    {
        using namespace Colours;
        setColour(juce::ResizableWindow::backgroundColourId, bg);
        setColour(juce::Label::textColourId, text);
        setColour(juce::Slider::textBoxTextColourId, text);
        setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        setColour(juce::Slider::textBoxHighlightColourId, accent.withAlpha(0.4f));
        setColour(juce::ComboBox::backgroundColourId, panelHi);
        setColour(juce::ComboBox::outlineColourId, outline);
        setColour(juce::ComboBox::textColourId, text);
        setColour(juce::ComboBox::arrowColourId, textDim);
        setColour(juce::PopupMenu::backgroundColourId, panel);
        setColour(juce::PopupMenu::textColourId, text);
        setColour(juce::PopupMenu::highlightedBackgroundColourId, accent);
        setColour(juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour(juce::TextButton::buttonColourId, panelHi);
        setColour(juce::TextButton::buttonOnColourId, accent);
        setColour(juce::TextButton::textColourOffId, text);
        setColour(juce::TextButton::textColourOnId, juce::Colours::white);
        setColour(juce::ListBox::backgroundColourId, panel);
        setColour(juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
        setColour(juce::ScrollBar::thumbColourId, outline);
        setColour(juce::TextEditor::backgroundColourId, panelHi);
        setColour(juce::TextEditor::outlineColourId, outline);
        setColour(juce::TextEditor::focusedOutlineColourId, accent);
        setColour(juce::TextEditor::textColourId, text);
        setColour(juce::CaretComponent::caretColourId, accent);
        setColour(juce::AlertWindow::backgroundColourId, panel);
        setColour(juce::AlertWindow::textColourId, text);
        setColour(juce::AlertWindow::outlineColourId, outline);
        setColour(juce::ToggleButton::textColourId, text);
        setColour(juce::ToggleButton::tickColourId, accent);
        setColour(juce::ToggleButton::tickDisabledColourId, textDim);
    }

    juce::Font getLabelFont(juce::Label& l) override { return juce::Font(juce::FontOptions(l.getFont().getHeight())); }

    void drawRotarySlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float start, float end, juce::Slider& s) override
    {
        const auto bounds = juce::Rectangle<float>((float) x, (float) y, (float) w, (float) h).reduced(4.0f);
        const float radius = juce::jmin(bounds.getWidth(), bounds.getHeight()) * 0.5f;
        const auto centre = bounds.getCentre();
        const float angle = start + pos * (end - start);
        const float lineW = juce::jmax(2.5f, radius * 0.14f);
        const float arcR = radius - lineW * 0.5f;
        const auto colour = s.findColour(juce::Slider::rotarySliderFillColourId);

        juce::Path track;
        track.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, start, end, true);
        g.setColour(Colours::track);
        g.strokePath(track, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        // bipolar parameters fill from the middle
        const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
        const float from = bipolar ? start + (float) s.valueToProportionOfLength(0.0) * (end - start) : start;
        juce::Path value;
        value.addCentredArc(centre.x, centre.y, arcR, arcR, 0.0f, juce::jmin(from, angle), juce::jmax(from, angle), true);
        g.setColour(s.isEnabled() ? colour : Colours::textDim);
        g.strokePath(value, juce::PathStrokeType(lineW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        const float knobR = arcR - lineW * 1.3f;
        g.setColour(s.isMouseOverOrDragging() ? Colours::panelHi.brighter(0.15f) : Colours::panelHi);
        g.fillEllipse(centre.x - knobR, centre.y - knobR, knobR * 2.0f, knobR * 2.0f);
        juce::Path pointer;
        pointer.addRoundedRectangle(-1.5f, -knobR + 3.0f, 3.0f, knobR * 0.45f, 1.5f);
        g.setColour(Colours::text);
        g.fillPath(pointer, juce::AffineTransform::rotation(angle).translated(centre));
    }

    void drawLinearSlider(juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                          juce::Slider::SliderStyle, juce::Slider& s) override
    {
        const float cy = (float) y + (float) h * 0.5f;
        const auto track = juce::Rectangle<float>((float) x, cy - 2.0f, (float) w, 4.0f);
        g.setColour(Colours::track);
        g.fillRoundedRectangle(track, 2.0f);
        g.setColour(s.findColour(juce::Slider::trackColourId));
        g.fillRoundedRectangle(track.withRight(pos), 2.0f);
        g.setColour(Colours::text);
        g.fillEllipse(pos - 7.0f, cy - 7.0f, 14.0f, 14.0f);
    }

    void drawButtonBackground(juce::Graphics& g, juce::Button& b, const juce::Colour& bgColour, bool over, bool down) override
    {
        auto r = b.getLocalBounds().toFloat().reduced(0.5f);
        auto c = b.getToggleState() ? b.findColour(juce::TextButton::buttonOnColourId) : bgColour;
        if (down) c = c.darker(0.2f); else if (over) c = c.brighter(0.08f);
        g.setColour(c);
        g.fillRoundedRectangle(r, 6.0f);
        if (! b.getToggleState())
        {
            g.setColour(Colours::outline);
            g.drawRoundedRectangle(r, 6.0f, 1.0f);
        }
    }

    juce::Font getTextButtonFont(juce::TextButton&, int h) override
    {
        return juce::Font(juce::FontOptions(juce::jmin(15.0f, (float) h * 0.5f), juce::Font::bold));
    }

    void drawComboBox(juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float>(0, 0, (float) w, (float) h).reduced(0.5f);
        g.setColour(box.findColour(juce::ComboBox::backgroundColourId));
        g.fillRoundedRectangle(r, 6.0f);
        g.setColour(box.hasKeyboardFocus(false) ? Colours::accent : Colours::outline);
        g.drawRoundedRectangle(r, 6.0f, 1.0f);
        juce::Path arrow;
        const float ax = (float) w - 14.0f, ay = (float) h * 0.5f;
        arrow.startNewSubPath(ax - 4.0f, ay - 2.0f);
        arrow.lineTo(ax, ay + 2.0f);
        arrow.lineTo(ax + 4.0f, ay - 2.0f);
        g.setColour(Colours::textDim);
        g.strokePath(arrow, juce::PathStrokeType(1.5f));
    }

    void positionComboBoxText(juce::ComboBox& box, juce::Label& label) override
    {
        label.setBounds(4, 1, box.getWidth() - 24, box.getHeight() - 2);
        label.setFont(juce::Font(juce::FontOptions(14.0f)));
    }

    void drawToggleButton(juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        // pill switch + label
        auto r = b.getLocalBounds().toFloat();
        const float pillW = 28.0f, pillH = 16.0f;
        auto pill = juce::Rectangle<float>(r.getX() + 2.0f, r.getCentreY() - pillH * 0.5f, pillW, pillH);
        const bool on = b.getToggleState();
        g.setColour(on ? b.findColour(juce::ToggleButton::tickColourId) : Colours::track.brighter(over ? 0.1f : 0.0f));
        g.fillRoundedRectangle(pill, pillH * 0.5f);
        const float d = pillH - 4.0f;
        g.setColour(Colours::text);
        g.fillEllipse(on ? pill.getRight() - d - 2.0f : pill.getX() + 2.0f, pill.getY() + 2.0f, d, d);
        g.setColour(b.findColour(juce::ToggleButton::textColourId));
        g.setFont(juce::Font(juce::FontOptions(13.0f)));
        g.drawText(b.getButtonText(), r.withTrimmedLeft(pillW + 8.0f), juce::Justification::centredLeft);
    }

    void drawPopupMenuBackground(juce::Graphics& g, int w, int h) override
    {
        g.fillAll(Colours::panel);
        g.setColour(Colours::outline);
        g.drawRect(0, 0, w, h);
    }

    void fillTextEditorBackground(juce::Graphics& g, int w, int h, juce::TextEditor& e) override
    {
        g.setColour(e.findColour(juce::TextEditor::backgroundColourId));
        g.fillRoundedRectangle(0, 0, (float) w, (float) h, 4.0f);
    }
    void drawTextEditorOutline(juce::Graphics&, int, int, juce::TextEditor&) override {}
};

} // namespace kgui
