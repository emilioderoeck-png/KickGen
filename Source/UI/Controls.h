#pragma once
// Knob, menu and switch controls bound to parameters, and the panel ("Section") that holds a row of them.

#include <juce_audio_processors/juce_audio_processors.h>
#include "KickLookAndFeel.h"
#include "../DSP/KickParams.h"

namespace kgui
{

using APVTS = juce::AudioProcessorValueTreeState;

// A rotary knob with its name above and its value below. Double-click resets it, drag with Shift for fine control.
class Knob : public juce::Component
{
public:
    Knob(APVTS& state, int param, juce::Colour colour = Colours::accent, const juce::String& label = {})
    {
        const auto& s = kg::specs()[(size_t) param];
        name.setText(label.isNotEmpty() ? label : juce::String(s.name).toUpperCase(), juce::dontSendNotification);
        name.setJustificationType(juce::Justification::centred);
        name.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        name.setColour(juce::Label::textColourId, Colours::textDim);
        name.setInterceptsMouseClicks(false, false);
        addAndMakeVisible(name);

        slider.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
        slider.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 80, 16);
        slider.setColour(juce::Slider::rotarySliderFillColourId, colour);
        slider.setColour(juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        slider.setColour(juce::Slider::textBoxTextColourId, Colours::text);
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
        name.setBounds(r.removeFromTop(14));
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
        name.setText(label.isNotEmpty() ? label : juce::String(s.name).toUpperCase(), juce::dontSendNotification);
        name.setJustificationType(juce::Justification::centred);
        name.setFont(juce::Font(juce::FontOptions(11.0f, juce::Font::bold)));
        name.setColour(juce::Label::textColourId, Colours::textDim);
        addAndMakeVisible(name);
        int id = 1;
        for (auto& c : s.choices) box.addItem(c, id++);
        addAndMakeVisible(box);
        attachment = std::make_unique<APVTS::ComboBoxAttachment>(state, s.id, box);
    }

    void resized() override
    {
        auto r = getLocalBounds();
        name.setBounds(r.removeFromTop(14));
        r.removeFromTop(8);
        box.setBounds(r.removeFromTop(26).reduced(2, 0));
    }

    juce::ComboBox box;

private:
    juce::Label name;
    std::unique_ptr<APVTS::ComboBoxAttachment> attachment;
};

class Switch : public juce::Component
{
public:
    Switch(APVTS& state, int param, const juce::String& text)
    {
        const auto& s = kg::specs()[(size_t) param];
        button.setButtonText(text);
        addAndMakeVisible(button);
        attachment = std::make_unique<APVTS::ButtonAttachment>(state, s.id, button);
    }
    void resized() override
    {
        auto r = getLocalBounds();
        r.removeFromTop(22);
        button.setBounds(r.removeFromTop(24));
    }
    juce::ToggleButton button;

private:
    std::unique_ptr<APVTS::ButtonAttachment> attachment;
};

// A titled panel that lays out its controls left to right with given widths.
class Section : public juce::Component
{
public:
    explicit Section(const juce::String& t, juce::Colour c = Colours::accent) : title(t), colour(c) {}

    void add(juce::Component* c, int width)
    {
        items.push_back({ c, width });
        addAndMakeVisible(c);
    }

    int preferredWidth() const
    {
        int w = 24;
        for (auto& i : items) w += i.width;
        return w;
    }

    void paint(juce::Graphics& g) override
    {
        auto r = getLocalBounds().toFloat();
        g.setColour(Colours::panel);
        g.fillRoundedRectangle(r, 10.0f);
        g.setColour(colour);
        g.fillRoundedRectangle(12.0f, 12.0f, 3.0f, 12.0f, 1.5f);
        g.setColour(Colours::text);
        g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
        g.drawText(title, 22, 8, getWidth() - 30, 20, juce::Justification::centredLeft);
    }

    void resized() override
    {
        auto r = getLocalBounds().reduced(12, 8);
        r.removeFromTop(24);
        int total = 0;
        for (auto& i : items) total += i.width;
        const float scale = total > 0 ? (float) r.getWidth() / (float) total : 1.0f;
        float x = (float) r.getX();
        for (auto& i : items)
        {
            const float w = (float) i.width * scale;
            i.comp->setBounds(juce::roundToInt(x), r.getY(), juce::roundToInt(w), r.getHeight());
            x += w;
        }
    }

private:
    struct Item { juce::Component* comp; int width; };
    std::vector<Item> items;
    juce::String title;
    juce::Colour colour;
};

} // namespace kgui
