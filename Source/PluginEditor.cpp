#include "PluginEditor.h"
#include <map>

using namespace kgui;

namespace
{
    void styleHeaderLabel(juce::Label& l, float size, bool bold, juce::Colour c)
    {
        l.setFont(juce::Font(juce::FontOptions(size, bold ? juce::Font::bold : juce::Font::plain)));
        l.setColour(juce::Label::textColourId, c);
        l.setInterceptsMouseClicks(false, false);
    }

    // lays sections side by side, each as wide as it asks for, stretched to fill the row
    void layoutRow(juce::Rectangle<int> r, std::initializer_list<Section*> secs, int gap = 8)
    {
        int total = 0;
        for (auto* s : secs) total += s->preferredWidth();
        const int avail = r.getWidth() - gap * ((int) secs.size() - 1);
        int x = r.getX(), i = 0;
        for (auto* s : secs)
        {
            const bool last = ++i == (int) secs.size();
            const int w = last ? r.getRight() - x : avail * s->preferredWidth() / total;
            s->setBounds(x, r.getY(), w, r.getHeight());
            x += w + gap;
        }
    }
}

MainView::MainView(KickGenProcessor& p) : proc(p), library(p)
{
    // ---- header
    title.setText("KICKGEN", juce::dontSendNotification);
    styleHeaderLabel(title, 24.0f, true, Colours::text);
    addAndMakeVisible(title);
    styleHeaderLabel(kickName, 18.0f, true, Colours::text);
    kickName.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(kickName);
    styleHeaderLabel(kickGenre, 12.0f, false, Colours::textDim);
    kickGenre.setJustificationType(juce::Justification::centred);
    addAndMakeVisible(kickGenre);

    for (auto* b : { &prevBtn, &nextBtn, &playBtn, &saveBtn, &exportBtn }) addAndMakeVisible(b);
    prevBtn.setTooltip("Previous kick in the library");
    nextBtn.setTooltip("Next kick in the library");
    prevBtn.onClick = [this] { proc.stepEntry(-1); proc.audition(); library.refresh(); };
    nextBtn.onClick = [this] { proc.stepEntry(+1); proc.audition(); library.refresh(); };
    playBtn.setColour(juce::TextButton::buttonColourId, Colours::accent.withAlpha(0.85f));
    playBtn.setTooltip("Play the kick (or click the waveform)");
    playBtn.onClick = [this] { proc.audition(); };
    saveBtn.setTooltip("Save this kick to My Kicks");
    saveBtn.onClick = [this] { saveKick(); };
    exportBtn.setTooltip("Save the kick as a 24-bit WAV file (you can also drag the waveform into Logic)");
    exportBtn.onClick = [this] { exportKick(); };

    // ---- generator bar
    int id = 1;
    for (auto& g : kg::genreNames()) genreBox.addItem(g, id++);
    genreBox.setSelectedItemIndex(proc.genGenre(), juce::dontSendNotification);
    genreBox.onChange = [this] { proc.setGenGenre(genreBox.getSelectedItemIndex()); };
    genreBox.setTooltip("Genre the generator designs the kick for");
    addAndMakeVisible(genreBox);

    generateBtn.setColour(juce::TextButton::buttonColourId, Colours::accent);
    generateBtn.setTooltip("Design a new kick for the chosen genre");
    generateBtn.onClick = [this]
    {
        proc.generate(genreBox.getSelectedItemIndex());
        proc.audition();
        library.selectCurrentKick();
    };
    addAndMakeVisible(generateBtn);
    mutateBtn.setTooltip("Nudge the current kick a little in random directions (the note stays)");
    mutateBtn.onClick = [this] { proc.mutate(); proc.audition(); };
    addAndMakeVisible(mutateBtn);

    variation.setSliderStyle(juce::Slider::LinearHorizontal);
    variation.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    variation.setRange(0.0, 1.0, 0.01);
    variation.setValue(proc.variation(), juce::dontSendNotification);
    variation.setColour(juce::Slider::trackColourId, Colours::accent);
    variation.setTooltip("0 % = the genre's most typical kick, 100 % = anything the genre allows");
    variation.onValueChange = [this]
    {
        proc.setVariation((float) variation.getValue());
        variationLabel.setText("VARIATION " + juce::String(juce::roundToInt(variation.getValue() * 100)) + " %", juce::dontSendNotification);
    };
    variation.onValueChange();
    addAndMakeVisible(variation);
    styleHeaderLabel(variationLabel, 11.0f, true, Colours::textDim);
    addAndMakeVisible(variationLabel);

    lockLabel.setText("KEEP", juce::dontSendNotification);
    styleHeaderLabel(lockLabel, 11.0f, true, Colours::textDim);
    addAndMakeVisible(lockLabel);
    const auto locks = proc.locks();
    struct L { juce::ToggleButton* b; const char* key; bool on; const char* tip; };
    for (auto l : { L { &lockPitch, "Pitch", locks.pitch, "Generate and Mutate keep the note and tuning" },
                    L { &lockEnv, "Envelope", locks.envelope, "Generate and Mutate keep the amp envelope" },
                    L { &lockClick, "Click", locks.click, "Generate and Mutate keep the click layer" },
                    L { &lockSat, "Saturation", locks.saturation, "Generate and Mutate keep the saturation" } })
    {
        l.b->setToggleState(l.on, juce::dontSendNotification);
        l.b->setTooltip(l.tip);
        const juce::String key(l.key);
        auto* btn = l.b;
        l.b->onClick = [this, key, btn] { proc.setLock(key, btn->getToggleState()); };
        addAndMakeVisible(l.b);
    }

    // ---- waveform + library
    wave.onClick = [this] { proc.audition(); };
    wave.onDragOut = [this] { dragKickOut(); };
    addAndMakeVisible(wave);
    library.onKickLoaded = [this]
    {
        // point the generator at the genre of the kick that was just picked
        const int g = kg::genreIndex(proc.kickGenre().toStdString());
        if (g >= 0) { genreBox.setSelectedItemIndex(g, juce::dontSendNotification); proc.setGenGenre(g); }
        refreshKick(true);
    };
    addAndMakeVisible(library);

    // ---- parameter sections
    auto& st = proc.apvts;
    // short labels inside a section (the host still shows the full parameter names)
    const std::map<int, juce::String> labels {
        { kg::pPitchAmt, "AMOUNT" }, { kg::pPitchTime, "TIME" }, { kg::pPitchCurve, "CURVE" }, { kg::pPhase, "PHASE" },
        { kg::pDecayCurve, "CURVE" }, { kg::pClickType, "TYPE" }, { kg::pClickLevel, "LEVEL" }, { kg::pClickTone, "TONE" },
        { kg::pClickLength, "LENGTH" }, { kg::pSatType, "TYPE" }, { kg::pSatMix, "MIX" },
        { kg::pPunchDecay, "PUNCH LEN" }, { kg::pSubDecay, "SUB LEN" }
    };
    auto labelFor = [&](int param) { auto it = labels.find(param); return it != labels.end() ? it->second : juce::String(); };
    auto knob = [&](Section& s, int param, int w = 70, juce::Colour c = Colours::accent)
    {
        auto k = std::make_unique<Knob>(st, param, c, labelFor(param));
        s.add(k.get(), w);
        controls.push_back(std::move(k));
    };
    auto choice = [&](Section& s, int param, int w = 104)
    {
        auto c = std::make_unique<Choice>(st, param, labelFor(param));
        s.add(c.get(), w);
        controls.push_back(std::move(c));
    };
    auto toggle = [&](Section& s, int param, const juce::String& text, int w = 96)
    {
        auto c = std::make_unique<Switch>(st, param, text);
        s.add(c.get(), w);
        controls.push_back(std::move(c));
    };

    using namespace kg;
    knob(pitchSec, pNote, 76, Colours::accent2);
    knob(pitchSec, pFine, 70, Colours::accent2);
    knob(pitchSec, pPitchAmt, 70, Colours::accent2);
    knob(pitchSec, pPitchTime, 70, Colours::accent2);
    knob(pitchSec, pPitchCurve, 70, Colours::accent2);
    knob(pitchSec, pSnap, 70, Colours::accent2);
    toggle(pitchSec, pFollowMidi, "MIDI note", 112);

    choice(bodySec, pWave, 96);
    knob(bodySec, pPhase, 62);
    knob(bodySec, pPunch);
    knob(bodySec, pPunchDecay);
    knob(bodySec, pSubLevel);
    knob(bodySec, pSubDecay);

    knob(ampSec, pAttack);
    knob(ampSec, pHold);
    knob(ampSec, pDecay);
    knob(ampSec, pDecayCurve);
    knob(ampSec, pSustain);
    knob(ampSec, pRelease);
    choice(ampSec, pTrigMode, 100);

    choice(clickSec, pClickType);
    knob(clickSec, pClickLevel);
    knob(clickSec, pClickTone);
    knob(clickSec, pClickLength);

    choice(satSec, pSatType, 112);
    knob(satSec, pDrive);
    knob(satSec, pSatMix);

    knob(outSec, pLowpass);
    knob(outSec, pHighpass);
    knob(outSec, pVelSens);
    knob(outSec, pLevel);
    toggle(outSec, pOutClip, "Clipper", 92);

    for (auto* s : { &pitchSec, &bodySec, &ampSec, &clickSec, &satSec, &outSec }) addAndMakeVisible(s);

    setSize(designW, designH);
    refreshKick(true);
    startTimerHz(30);
}

MainView::~MainView() { stopTimer(); }

void MainView::paint(juce::Graphics& g)
{
    g.fillAll(Colours::bg);
    // header strip
    g.setColour(Colours::panel.darker(0.2f));
    g.fillRect(0, 0, getWidth(), 60);
    g.setColour(Colours::outline);
    g.drawHorizontalLine(60, 0.0f, (float) getWidth());
    // generator bar
    auto bar = juce::Rectangle<int>(348, 72, designW - 348 - 16, 72).toFloat();
    g.setColour(Colours::panel);
    g.fillRoundedRectangle(bar, 10.0f);
    // logo mark
    g.setColour(Colours::accent);
    g.fillEllipse(18.0f, 19.0f, 22.0f, 22.0f);
    g.setColour(Colours::bg);
    g.fillEllipse(24.0f, 25.0f, 10.0f, 10.0f);
}

void MainView::resized()
{
    // header
    title.setBounds(48, 14, 160, 32);
    const int nameW = 380;
    const int nameX = (designW - nameW) / 2 - 60;
    prevBtn.setBounds(nameX - 40, 15, 32, 30);
    kickName.setBounds(nameX, 6, nameW, 28);
    kickGenre.setBounds(nameX, 32, nameW, 18);
    nextBtn.setBounds(nameX + nameW + 8, 15, 32, 30);
    exportBtn.setBounds(designW - 16 - 120, 15, 120, 30);
    saveBtn.setBounds(exportBtn.getX() - 8 - 76, 15, 76, 30);
    playBtn.setBounds(saveBtn.getX() - 8 - 76, 15, 76, 30);

    // left: library
    library.setBounds(16, 72, 320, designH - 72 - 16);

    // generator bar
    auto bar = juce::Rectangle<int>(348, 72, designW - 348 - 16, 72).reduced(12, 10);
    genreBox.setBounds(bar.removeFromLeft(170).withSizeKeepingCentre(170, 34));
    bar.removeFromLeft(10);
    generateBtn.setBounds(bar.removeFromLeft(160).withSizeKeepingCentre(160, 40));
    bar.removeFromLeft(8);
    mutateBtn.setBounds(bar.removeFromLeft(80).withSizeKeepingCentre(80, 34));
    bar.removeFromLeft(14);
    auto v = bar.removeFromLeft(130);
    variationLabel.setBounds(v.removeFromTop(20));
    variation.setBounds(v.removeFromTop(26));
    bar.removeFromLeft(16);
    lockLabel.setBounds(bar.removeFromTop(16));
    auto row1 = bar.removeFromTop(20), row2 = bar.removeFromTop(20);
    const int lw = row1.getWidth() / 2;
    lockPitch.setBounds(row1.removeFromLeft(lw));
    lockEnv.setBounds(row1);
    lockClick.setBounds(row2.removeFromLeft(lw));
    lockSat.setBounds(row2);

    // waveform
    wave.setBounds(348, 152, designW - 348 - 16, 176);

    // sections: three rows
    const int top = 336, rowH = (designH - 16 - top - 16) / 3;
    const int x = 348, w = designW - 348 - 16;
    layoutRow({ x, top, w, rowH }, { &pitchSec, &bodySec });
    layoutRow({ x, top + rowH + 8, w, rowH }, { &ampSec, &clickSec });
    layoutRow({ x, top + 2 * (rowH + 8), w, rowH }, { &satSec, &outSec });
}

void MainView::updateHeader()
{
    kickName.setText(proc.kickName(), juce::dontSendNotification);
    const auto g = proc.kickGenre();
    kickGenre.setText(g.isEmpty() ? juce::String("click GENERATE KICK or pick one from the library") : g.toUpperCase(),
                      juce::dontSendNotification);
}

void MainView::refreshKick(bool force)
{
    const int v = proc.paramVersion.load();
    if (! force && v == seenVersion) return;
    seenVersion = v;
    const auto k = proc.currentSettings();
    const double fs = 44100.0;
    wave.setKick(k, kg::renderKick(k, fs, 3.0, 1.0f, 0.5), fs);
    updateHeader();
}

void MainView::timerCallback()
{
    // redraw the waveform at most every 3 frames while knobs move
    if (proc.paramVersion.load() != seenVersion)
    {
        if (++pendingFrames >= 3) { pendingFrames = 0; refreshKick(false); }
    }
    else pendingFrames = 0;

    if (proc.kickName() != seenName)
    {
        seenName = proc.kickName();
        updateHeader();
        library.selectCurrentKick();
    }
    const int hits = proc.hitCounter.load();
    if (hits != seenHits) { seenHits = hits; wave.flash(); }
    wave.tickFlash();
}

void MainView::saveKick()
{
    auto* w = new juce::AlertWindow("Save kick", "It goes into My Kicks in the library.", juce::MessageBoxIconType::NoIcon, this);
    w->addTextEditor("name", proc.kickName().trimCharactersAtEnd(" *"), "Name");
    w->addButton("Save", 1, juce::KeyPress(juce::KeyPress::returnKey));
    w->addButton("Cancel", 0, juce::KeyPress(juce::KeyPress::escapeKey));
    juce::Component::SafePointer<MainView> safe(this);
    w->enterModalState(true, juce::ModalCallbackFunction::create([safe, w](int result)
    {
        if (result != 1 || safe == nullptr) return;
        juce::String err;
        if (! safe->proc.saveUserKick(w->getTextEditorContents("name"), err))
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Could not save", err);
        safe->library.refresh();
        safe->updateHeader();
    }), true);
}

void MainView::exportKick()
{
    const auto start = juce::File::getSpecialLocation(juce::File::userDesktopDirectory).getChildFile(proc.suggestedFileName());
    chooser = std::make_unique<juce::FileChooser>("Export kick as WAV", start, "*.wav");
    juce::Component::SafePointer<MainView> safe(this);
    chooser->launchAsync(juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles
                             | juce::FileBrowserComponent::warnAboutOverwriting,
                         [safe](const juce::FileChooser& fc)
    {
        if (safe == nullptr) return;
        auto f = fc.getResult();
        if (f == juce::File()) return;
        if (! f.hasFileExtension("wav")) f = f.withFileExtension("wav");
        juce::String err;
        if (! safe->proc.exportWav(f, 48000.0, err))
            juce::AlertWindow::showMessageBoxAsync(juce::MessageBoxIconType::WarningIcon, "Export failed", err);
    });
}

void MainView::dragKickOut()
{
    const auto f = proc.renderToTempFile();
    if (f.existsAsFile())
        juce::DragAndDropContainer::performExternalDragDropOfFiles({ f.getFullPathName() }, false, this);
}

// ---------------------------------------------------------------------------------------------------------------

KickGenEditor::KickGenEditor(KickGenProcessor& p) : AudioProcessorEditor(&p)
{
    setLookAndFeel(&lnf);
    view = std::make_unique<MainView>(p);
    addAndMakeVisible(*view);
    setResizable(true, true);
    setResizeLimits(MainView::designW * 6 / 10, MainView::designH * 6 / 10, MainView::designW * 2, MainView::designH * 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio((double) MainView::designW / MainView::designH);
    setSize(MainView::designW * 9 / 10, MainView::designH * 9 / 10);
}

KickGenEditor::~KickGenEditor()
{
    view = nullptr;
    setLookAndFeel(nullptr);
}

void KickGenEditor::paint(juce::Graphics& g) { g.fillAll(Colours::bg); }

void KickGenEditor::resized()
{
    const float scale = (float) getWidth() / (float) MainView::designW;
    view->setTransform(juce::AffineTransform::scale(scale));
    view->setBounds(0, 0, MainView::designW, MainView::designH);
}
