#include "PluginEditor.h"
#include <map>

using namespace kgui;

namespace
{
    // lays sections side by side, each as wide as it asks for, stretched to fill the row
    void layoutRow(juce::Rectangle<int> r, std::initializer_list<Section*> secs, int gap = 12)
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

    // where things sit, in design pixels
    const juce::Rectangle<int> spineArea { 0, 0, 104, 780 };
    const juce::Rectangle<int> libraryArea { 122, 14, 208, 752 };
    const juce::Rectangle<int> nameArea { 398, 16, 440, 100 };
    const juce::Rectangle<int> ringArea { 346, 128, 818, 236 };
    const juce::Rectangle<int> stripArea { 346, 376, 690, 48 };
    const juce::Rectangle<int> sectionsArea { 346, 438, 818, 326 };

    // halftone dots that grow toward a corner
    void halftone(juce::Graphics& g, juce::Rectangle<float> area, juce::Point<float> corner, float reach, float spacing, float maxR)
    {
        g.setColour(Colours::ink.withAlpha(0.6f));
        for (float y = area.getY(); y < area.getBottom(); y += spacing)
            for (float x = area.getX() + (std::fmod(y, spacing * 2.0f) < spacing ? 0.0f : spacing * 0.5f); x < area.getRight(); x += spacing)
            {
                const float k = 1.0f - corner.getDistanceFrom({ x, y }) / reach;
                if (k <= 0.0f) continue;
                const float rr = maxR * std::pow(k, 0.8f);
                g.fillEllipse(x - rr, y - rr, rr * 2.0f, rr * 2.0f);
            }
    }
}

MainView::MainView(KickGenProcessor& p) : proc(p), library(p)
{
    // ---- title
    for (auto* b : { (juce::Component*) &prevBtn, (juce::Component*) &nextBtn, (juce::Component*) &playBtn,
                     (juce::Component*) &saveBtn, (juce::Component*) &exportBtn }) addAndMakeVisible(b);
    prevBtn.setTooltip("Previous kick on the card");
    nextBtn.setTooltip("Next kick on the card");
    prevBtn.onClick = [this] { proc.stepEntry(-1); punch(); library.refresh(); };
    nextBtn.onClick = [this] { proc.stepEntry(+1); punch(); library.refresh(); };
    playBtn.tilt = -3.0f;
    playBtn.shadow = Colours::bone;
    playBtn.shadowOffset = 7.0f;
    playBtn.playIcon = true;
    playBtn.setTooltip("Play the kick (or click the ring)");
    playBtn.onClick = [this] { punch(); };
    saveBtn.setTooltip("Save this kick to your corner (My Kicks)");
    saveBtn.onClick = [this] { saveKick(); };
    exportBtn.setTooltip("Save the kick as a 24-bit WAV file (you can also drag the ring into Logic)");
    exportBtn.onClick = [this] { exportKick(); };

    // ---- generator strip
    int id = 1;
    for (auto& g : kg::genreNames()) genreBox.addItem(juce::String(g).toUpperCase(), id++);
    genreBox.setSelectedItemIndex(proc.genGenre(), juce::dontSendNotification);
    genreBox.onChange = [this] { proc.setGenGenre(genreBox.getSelectedItemIndex()); };
    genreBox.setTooltip("Division the glove designs the next kick for");
    addAndMakeVisible(genreBox);

    generateBtn.setTooltip("GENERATE: design a new kick for the chosen division");
    generateBtn.onClick = [this]
    {
        proc.generate(genreBox.getSelectedItemIndex());
        punch();
        library.selectCurrentKick();
    };

    mutateBtn.border = Colours::red;
    mutateBtn.setTooltip("Nudge the current kick a little in random directions (the note stays)");
    mutateBtn.onClick = [this] { proc.mutate(); punch(); };
    addAndMakeVisible(mutateBtn);

    variation.setSliderStyle(juce::Slider::LinearHorizontal);
    variation.setTextBoxStyle(juce::Slider::NoTextBox, false, 0, 0);
    variation.setRange(0.0, 1.0, 0.01);
    variation.setValue(proc.variation(), juce::dontSendNotification);
    variation.setTooltip("Textbook = the division's most typical kick, brawler = anything the division allows");
    variation.onValueChange = [this] { proc.setVariation((float) variation.getValue()); repaint(stripArea.expanded(4)); };
    addAndMakeVisible(variation);

    const auto locks = proc.locks();
    struct L { juce::TextButton* b; const char* key; bool on; const char* tip; };
    for (auto l : { L { &lockPitch, "Pitch", locks.pitch, "Keep the note and tuning when generating or mutating" },
                    L { &lockEnv, "Envelope", locks.envelope, "Keep the amp envelope when generating or mutating" },
                    L { &lockClick, "Click", locks.click, "Keep the click layer when generating or mutating" },
                    L { &lockSat, "Saturation", locks.saturation, "Keep the saturation when generating or mutating" } })
    {
        l.b->setClickingTogglesState(true);
        l.b->setToggleState(l.on, juce::dontSendNotification);
        l.b->setTooltip(l.tip);
        const juce::String key(l.key);
        auto* btn = l.b;
        l.b->onClick = [this, key, btn] { proc.setLock(key, btn->getToggleState()); };
        addAndMakeVisible(l.b);
    }

    // ---- ring + library
    wave.onClick = [this] { punch(); };
    wave.onDragOut = [this] { dragKickOut(); };
    addAndMakeVisible(wave);
    library.onAudition = [this] { punch(); };
    library.onKickLoaded = [this]
    {
        // point the generator at the division of the kick that was just picked
        const int g = kg::genreIndex(proc.kickGenre().toStdString());
        if (g >= 0) { genreBox.setSelectedItemIndex(g, juce::dontSendNotification); proc.setGenGenre(g); }
        refreshKick(true);
    };
    addAndMakeVisible(library);

    // ---- parameter strips
    auto& st = proc.apvts;
    // short labels inside a strip (the host still shows the full parameter names)
    const std::map<int, juce::String> labels {
        { kg::pPitchAmt, "AMOUNT" }, { kg::pPitchTime, "TIME" }, { kg::pPitchCurve, "CURVE" }, { kg::pPhase, "PHASE" },
        { kg::pDecayCurve, "CURVE" }, { kg::pClickType, "TYPE" }, { kg::pClickLevel, "LEVEL" }, { kg::pClickTone, "TONE" },
        { kg::pClickLength, "LENGTH" }, { kg::pSatType, "TYPE" }, { kg::pSatMix, "MIX" },
        { kg::pPunchDecay, "PUNCH LEN" }, { kg::pSubDecay, "SUB LEN" }
    };
    auto labelFor = [&](int param) { auto it = labels.find(param); return it != labels.end() ? it->second : juce::String(); };
    auto knob = [&](Section& s, int param, int w = 50)
    {
        auto k = std::make_unique<Knob>(st, param, s.arcColour(), labelFor(param));
        s.add(k.get(), w);
        controls.push_back(std::move(k));
    };
    auto choice = [&](Section& s, int param, int w = 78)
    {
        auto c = std::make_unique<Choice>(st, param, labelFor(param));
        s.add(c.get(), w);
        controls.push_back(std::move(c));
    };
    auto toggle = [&](Section& s, int param, const juce::String& label, const juce::String& word, int w = 58)
    {
        auto c = std::make_unique<Switch>(st, param, label, word);
        s.add(c.get(), w);
        controls.push_back(std::move(c));
    };

    using namespace kg;
    knob(pitchSec, pNote, 56);
    knob(pitchSec, pFine);
    knob(pitchSec, pPitchAmt);
    knob(pitchSec, pPitchTime);
    knob(pitchSec, pPitchCurve);
    knob(pitchSec, pSnap);
    toggle(pitchSec, pFollowMidi, "FOLLOW", "MIDI");

    choice(bodySec, pWave, 76);
    knob(bodySec, pPhase);
    knob(bodySec, pPunch);
    knob(bodySec, pPunchDecay, 56);
    knob(bodySec, pSubLevel);
    knob(bodySec, pSubDecay);

    knob(ampSec, pAttack);
    knob(ampSec, pHold);
    knob(ampSec, pDecay);
    knob(ampSec, pDecayCurve);
    knob(ampSec, pSustain);
    knob(ampSec, pRelease);
    choice(ampSec, pTrigMode, 86);

    choice(clickSec, pClickType, 82);
    knob(clickSec, pClickLevel);
    knob(clickSec, pClickTone);
    knob(clickSec, pClickLength);

    choice(satSec, pSatType, 96);
    knob(satSec, pDrive);
    knob(satSec, pSatMix);

    knob(outSec, pLowpass);
    knob(outSec, pHighpass);
    knob(outSec, pVelSens);
    knob(outSec, pLevel);
    toggle(outSec, pOutClip, "CLIPPER", "");

    for (auto* s : { &pitchSec, &bodySec, &ampSec, &clickSec, &satSec, &outSec }) addAndMakeVisible(s);
    addAndMakeVisible(generateBtn);   // last, so the glove sits on top of the ring's corner

    buildGrain();
    setSize(designW, designH);
    refreshKick(true);
    startTimerHz(30);
}

MainView::~MainView() { stopTimer(); }

void MainView::buildGrain()
{
    // fixed film grain over everything: sparse dark specks and a few light scratches
    grain = juce::Image(juce::Image::ARGB, designW, designH, true);
    juce::Image::BitmapData bd(grain, juce::Image::BitmapData::writeOnly);
    Rng r(99);
    for (int y = 0; y < designH; ++y)
        for (int x = 0; x < designW; ++x)
        {
            const float v = r.next();
            if (v < 0.07f) bd.setPixelColour(x, y, juce::Colour::fromRGBA(0, 0, 0, (uint8_t) (20 + 80 * (v / 0.07f))));
            else if (v > 0.994f) bd.setPixelColour(x, y, juce::Colour::fromRGBA(255, 245, 220, 40));
        }
}

void MainView::paint(juce::Graphics& g)
{
    g.fillAll(Colours::red);
    halftone(g, { 104.0f, 400.0f, 620.0f, 330.0f }, { 104.0f, 780.0f }, 430.0f, 11.0f, 5.2f);
    halftone(g, { 760.0f, 0.0f, 420.0f, 220.0f }, { 1180.0f, 0.0f }, 380.0f, 9.0f, 4.2f);

    // spine: KICKGEN running up a black edge
    g.setColour(Colours::ink);
    g.fillRect(spineArea);
    {
        juce::Graphics::ScopedSaveState s(g);
        g.addTransform(juce::AffineTransform::rotation(-juce::MathConstants<float>::halfPi).translated(0.0f, (float) designH));
        auto word = roughTextPath("KICKGEN", Fonts::anton(150.0f), { 250.0f, -6.0f, 520.0f, 120.0f }, juce::Justification::centredRight, 2.0f, 42);
        fillWorn(g, word, Colours::red, Colours::ink, 0.008f, 17);
        g.setColour(Colours::bone);
        g.setFont(Fonts::type(12.0f).withExtraKerningFactor(0.25f));
        g.drawText("HEAVYWEIGHT KICK MACHINE  /  V" JucePlugin_VersionString, 18, 72, 520, 20, juce::Justification::centredLeft);
    }

    // title: division line + the kick's name, misprinted in bone under black
    g.setColour(Colours::ink);
    g.setFont(Fonts::type(15.0f).withExtraKerningFactor(0.12f));
    g.drawText(divisionText, nameArea.getX(), nameArea.getY() + 6, nameArea.getWidth(), 18, juce::Justification::centredLeft);
    const auto nameBox = nameArea.toFloat().withTrimmedTop(24.0f);
    float size = 74.0f;
    while (size > 30.0f && juce::GlyphArrangement::getStringWidth(Fonts::anton(size), nameText) > nameBox.getWidth() - 16.0f) size -= 2.0f;
    auto name = roughTextPath(nameText, Fonts::anton(size), nameBox, juce::Justification::centredLeft, 1.4f, (uint32_t) nameText.hashCode());
    g.setColour(Colours::bone);
    g.fillPath(name, juce::AffineTransform::translation(5.0f, 4.0f));
    fillWorn(g, name, Colours::ink, Colours::red, 0.006f, (uint32_t) nameText.length());

    // generator strip: a torn ink band, then its labels
    {
        const auto r = stripArea.toFloat();
        g.setColour(Colours::ink);
        g.fillPath(tornStrip(r, 77, 3.0f), juce::AffineTransform::rotation(0.01f, r.getCentreX(), r.getCentreY()));
        g.setFont(Fonts::anton(13.0f).withExtraKerningFactor(0.06f));
        g.setColour(Colours::bone);
        const auto v = variation.getBounds();
        g.drawText("TEXTBOOK", v.getX(), stripArea.getY() + 5, 70, 14, juce::Justification::centredLeft);
        g.drawText("BRAWLER", v.getRight() - 70, stripArea.getY() + 5, 70, 14, juce::Justification::centredRight);
        g.setColour(Colours::red);
        g.drawText(juce::String(juce::roundToInt(variation.getValue() * 100)) + "%", v.getCentreX() - 25, stripArea.getY() + 5, 50, 14,
                   juce::Justification::centred);
        g.setColour(Colours::bone);
        g.setFont(Fonts::anton(15.0f).withExtraKerningFactor(0.06f));
        g.drawText("KEEP", lockPitch.getX() - 42, stripArea.getY(), 38, stripArea.getHeight(), juce::Justification::centredRight);
    }
}

void MainView::paintOverChildren(juce::Graphics& g)
{
    g.setImageResamplingQuality(juce::Graphics::lowResamplingQuality);
    g.drawImageAt(grain, 0, 0);
}

void MainView::resized()
{
    // title
    prevBtn.setBounds(346, 40, 40, 60);
    nextBtn.setBounds(nameArea.getRight() + 8, 40, 40, 60);
    playBtn.setBounds(902, 20, 148, 92);
    saveBtn.setBounds(1046, 22, 122, 42);
    exportBtn.setBounds(1046, 64, 122, 42);

    library.setBounds(libraryArea);
    wave.setBounds(ringArea);

    // generator strip
    auto s = stripArea.reduced(12, 8);
    genreBox.setBounds(s.removeFromLeft(140));
    s.removeFromLeft(10);
    mutateBtn.setBounds(s.removeFromLeft(106).expanded(0, 4));
    s.removeFromLeft(12);
    variation.setBounds(s.removeFromLeft(146).withTrimmedTop(14));
    s.removeFromLeft(50);
    for (auto [b, w] : { std::pair<juce::TextButton*, int> { &lockPitch, 52 }, { &lockEnv, 42 }, { &lockClick, 52 }, { &lockSat, 42 } })
    {
        b->setBounds(s.removeFromLeft(w).withSizeKeepingCentre(w, 28));
        s.removeFromLeft(5);
    }
    generateBtn.setBounds(1016, 284, 210, 170);

    // strips: three rows
    const int rowH = (sectionsArea.getHeight() - 2 * 12) / 3;
    const int x = sectionsArea.getX(), w = sectionsArea.getWidth(), top = sectionsArea.getY();
    layoutRow({ x, top, w, rowH }, { &pitchSec, &bodySec });
    layoutRow({ x, top + rowH + 12, w, rowH }, { &ampSec, &clickSec });
    layoutRow({ x, top + 2 * (rowH + 12), w, rowH }, { &satSec, &outSec });
}

void MainView::applyTransform()
{
    float dx = 0.0f, dy = 0.0f;
    if (shakeFrames > 0)
    {
        static const float jx[] = { 0.0f, -2.0f, 3.0f, -4.0f, 5.0f, -7.0f, 8.0f, -6.0f, 4.0f };
        static const float jy[] = { 0.0f, 1.0f, -2.0f, 2.0f, -3.0f, 2.0f, -4.0f, 3.0f, -2.0f };
        dx = jx[juce::jlimit(0, 8, shakeFrames)];
        dy = jy[juce::jlimit(0, 8, shakeFrames)];
    }
    setTransform(juce::AffineTransform::translation(dx, dy).scaled(scale));
}

void MainView::punch()
{
    proc.audition();
    wave.flash();           // straight away, not when the audio thread gets to it
    punchFrames = 10;       // ...so the hit it reports back isn't slammed twice
    shakeFrames = 8;
}

void MainView::updateHeader()
{
    nameText = proc.kickName().toUpperCase();
    const auto g = proc.kickGenre();
    divisionText = g.isEmpty() ? juce::String("NO DIVISION YET  /  THROW THE GLOVE")
                               : g.toUpperCase() + " DIVISION";
    repaint(nameArea.expanded(10));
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
    // redraw the ring at most every 3 frames while knobs move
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
    if (hits != seenHits) { seenHits = hits; if (punchFrames == 0) wave.flash(); }
    if (punchFrames > 0) --punchFrames;
    wave.tickFlash();
    if (shakeFrames > 0) { --shakeFrames; applyTransform(); }
}

void MainView::saveKick()
{
    auto* w = new juce::AlertWindow("SAVE KICK", "It goes into your corner (My Kicks) on the fight card.", juce::MessageBoxIconType::NoIcon, this);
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

void KickGenEditor::paint(juce::Graphics& g) { g.fillAll(Colours::ink); }

void KickGenEditor::resized()
{
    view->setBounds(0, 0, MainView::designW, MainView::designH);
    view->setScale((float) getWidth() / (float) MainView::designW);
}
