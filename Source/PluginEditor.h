#pragma once

#include "PluginProcessor.h"
#include "UI/KickLookAndFeel.h"
#include "UI/Controls.h"
#include "UI/WaveformView.h"
#include "UI/LibraryPanel.h"

// Everything on screen, laid out at a fixed design size; the editor scales it to the window size.
class MainView : public juce::Component, private juce::Timer
{
public:
    static constexpr int designW = 1180, designH = 780;

    explicit MainView(KickGenProcessor&);
    ~MainView() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void refreshKick(bool force);
    void saveKick();
    void exportKick();
    void dragKickOut();
    void updateHeader();

    KickGenProcessor& proc;

    // header
    juce::Label title, kickName, kickGenre;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, playBtn { "PLAY" }, saveBtn { "SAVE" }, exportBtn { "EXPORT WAV" };

    // generator
    juce::ComboBox genreBox;
    juce::TextButton generateBtn { "GENERATE KICK" }, mutateBtn { "MUTATE" };
    juce::Slider variation;
    juce::Label variationLabel;
    juce::ToggleButton lockPitch { "Pitch" }, lockEnv { "Envelope" }, lockClick { "Click" }, lockSat { "Saturation" };
    juce::Label lockLabel;

    kgui::WaveformView wave;
    kgui::LibraryPanel library;

    kgui::Section pitchSec { "PITCH", kgui::Colours::accent2 }, bodySec { "BODY" }, ampSec { "AMP ENVELOPE" },
                  clickSec { "CLICK" }, satSec { "SATURATION" }, outSec { "TONE & OUTPUT" };
    std::vector<std::unique_ptr<juce::Component>> controls;

    std::unique_ptr<juce::FileChooser> chooser;
    int seenVersion = -1, seenHits = 0, pendingFrames = 0;
    juce::String seenName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(MainView)
};

class KickGenEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer
{
public:
    explicit KickGenEditor(KickGenProcessor&);
    ~KickGenEditor() override;
    void paint(juce::Graphics&) override;
    void resized() override;

private:
    kgui::KickLookAndFeel lnf;
    std::unique_ptr<MainView> view;
    juce::TooltipWindow tooltips { this, 600 };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KickGenEditor)
};
