#pragma once

#include "PluginProcessor.h"
#include "UI/KickLookAndFeel.h"
#include "UI/Controls.h"
#include "UI/WaveformView.h"
#include "UI/LibraryPanel.h"
#include "UI/BoxerView.h"

// Everything on screen, laid out at a fixed design size; the editor scales it to the window size.
class MainView : public juce::Component, private juce::Timer
{
public:
    static constexpr int designW = 1180, designH = 780;

    explicit MainView(KickGenProcessor&);
    ~MainView() override;

    void paint(juce::Graphics&) override;
    void paintOverChildren(juce::Graphics&) override;
    void resized() override;
    void setScale(float s) { scale = s; applyTransform(); }

private:
    void timerCallback() override;
    void refreshKick(bool force);
    void saveKick();
    void exportKick();
    void dragKickOut();
    void updateHeader();
    void punch();                 // play the kick from the UI: sound, the ring comes alive, the boxer jabs, a shake
    void applyTransform();
    void buildGrain();

    KickGenProcessor& proc;

    // title
    kgui::TriButton prevBtn { false }, nextBtn { true };
    kgui::SlabButton playBtn { "PLAY", kgui::Colours::ink, kgui::Colours::bone, 36.0f },
                     saveBtn { "SAVE", kgui::Colours::bone, kgui::Colours::ink, 16.0f },
                     exportBtn { "EXPORT WAV", kgui::Colours::bone, kgui::Colours::ink, 16.0f };
    juce::String nameText, divisionText;

    // generator strip
    juce::ComboBox genreBox;
    kgui::GloveButton generateBtn;
    kgui::SlabButton mutateBtn { "MUTATE", kgui::Colours::ink, kgui::Colours::red, 19.0f };
    juce::Slider variation;
    juce::TextButton lockPitch { "PITCH" }, lockEnv { "ENV" }, lockClick { "CLICK" }, lockSat { "SAT" };

    kgui::WaveformView wave;
    kgui::LibraryPanel library;
    kgui::BoxerView boxer;

    kgui::Section pitchSec { "PITCH", "01", kgui::Colours::bone, -0.7f, 3 },
                  bodySec { "BODY", "02", kgui::Colours::red, 0.6f, 5 },
                  ampSec { "ENVELOPE", "03", kgui::Colours::red, 0.6f, 8 },
                  clickSec { "CLICK", "04", kgui::Colours::bone, -0.7f, 13 },
                  satSec { "SATURATION", "05", kgui::Colours::bone, -0.7f, 21 },
                  outSec { "OUTPUT", "06", kgui::Colours::red, 0.6f, 34 };
    std::vector<std::unique_ptr<juce::Component>> controls;

    juce::Image grain;
    std::unique_ptr<juce::FileChooser> chooser;
    int seenVersion = -1, seenHits = 0, pendingFrames = 0, shakeFrames = 0, punchFrames = 0;
    float scale = 1.0f;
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
