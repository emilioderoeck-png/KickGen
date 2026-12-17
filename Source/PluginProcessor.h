#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_gui_extra/juce_gui_extra.h>
#include "DSP/KickEngine.h"
#include "DSP/KickGenerator.h"

// One entry of the browser: a factory kick or one of the user's saved kicks.
struct LibraryEntry
{
    juce::String genre, name;
    kg::KickSettings settings;
    bool user = false;
    juce::File file;   // user kicks only
};

class KickGenProcessor : public juce::AudioProcessor,
                         private juce::AudioProcessorValueTreeState::Listener
{
public:
    KickGenProcessor();
    ~KickGenProcessor() override;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "KickGen"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- used by the editor (message thread)
    juce::AudioProcessorValueTreeState apvts;

    kg::KickSettings currentSettings() const;
    void applySettings(const kg::KickSettings& k, const juce::String& name, const juce::String& genre);

    void generate(int genre);
    void mutate();
    void audition() { auditionRequests.fetch_add(1); }

    // library
    const std::vector<LibraryEntry>& library() const { return entries; }
    void rescanLibrary();
    void loadEntry(int index);
    void stepEntry(int delta);              // previous / next kick in the current genre
    int  currentEntry() const { return entryIndex; }
    bool saveUserKick(const juce::String& name, juce::String& error);
    bool deleteUserKick(int index);
    static juce::File userFolder();

    juce::String kickName() const  { return state().getProperty("kickName", "Init").toString(); }
    juce::String kickGenre() const { return state().getProperty("kickGenre", "").toString(); }

    // generator settings (stored with the project)
    int   genGenre() const;
    void  setGenGenre(int g);
    float variation() const;
    void  setVariation(float v);
    kg::GenLocks locks() const;
    void  setLock(const juce::String& which, bool on);

    // WAV export of the current kick
    bool exportWav(const juce::File& file, double sampleRate, juce::String& error) const;
    juce::File renderToTempFile() const;
    juce::String suggestedFileName() const;

    // bumps whenever any parameter changes, so the editor knows when to redraw the waveform
    std::atomic<int> paramVersion { 0 };
    std::atomic<int> hitCounter { 0 };       // bumps on every hit (audition and MIDI), for the play light
    std::atomic<int> lastHitDownbeat { -1 };  // 1 = the last MIDI hit fell on beat 1 of a bar, 0 = it didn't, -1 = no transport / UI audition
    std::atomic<float> hostBpm { 0.0f };      // host tempo while it plays, 0 when unknown

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void parameterChanged(const juce::String&, float) override { paramVersion.fetch_add(1); }
    juce::ValueTree state() const { return apvts.state; }
    void setProp(const juce::Identifier& id, const juce::var& v) { apvts.state.setProperty(id, v, nullptr); }

    kg::KickEngine engine;
    std::array<std::atomic<float>*, kg::NumParams> raw {};
    std::atomic<int> auditionRequests { 0 };
    int auditionOffCountdown = -1, auditionNote = 29;
    double sr = 48000.0;

    std::vector<LibraryEntry> entries;
    int entryIndex = -1;
    juce::Random random;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KickGenProcessor)
};
