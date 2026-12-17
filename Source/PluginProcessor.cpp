#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace kg;

// ---------------------------------------------------------------------------------------------------------------
// parameters

static juce::String formatValue(int p, float v)
{
    const auto& s = specs()[(size_t) p];
    const juce::String unit(s.unit);
    if (unit == "Hz")  return v >= 1000.0f ? juce::String(v / 1000.0f, 1) + " kHz" : juce::String(juce::roundToInt(v)) + " Hz";
    if (unit == "ms")  return v < 10.0f ? juce::String(v, 1) + " ms" : (v >= 1000.0f ? juce::String(v / 1000.0f, 2) + " s" : juce::String(juce::roundToInt(v)) + " ms");
    if (unit == "dB")  return (v > 0 ? "+" : "") + juce::String(v, 1) + " dB";
    if (unit == "st")  return juce::String(v, 1) + " st";
    if (unit == "ct")  return (v > 0 ? "+" : "") + juce::String(juce::roundToInt(v)) + " ct";
    if (unit == "deg") return juce::String(juce::roundToInt(v)) + juce::String::fromUTF8("\xc2\xb0");
    if (juce::approximatelyEqual(s.min, 0.0f) && juce::approximatelyEqual(s.max, 1.0f)) return juce::String(juce::roundToInt(v * 100.0f)) + " %";
    return juce::String(v, 2);
}

static juce::String noteLabel(int n)
{
    return juce::String(noteName(n)) + " " + juce::String(juce::roundToInt(midiToHz(n))) + " Hz";
}

juce::AudioProcessorValueTreeState::ParameterLayout KickGenProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    for (int p = 0; p < NumParams; ++p)
    {
        const auto& s = specs()[(size_t) p];
        const juce::ParameterID pid { s.id, 1 };
        switch (s.type)
        {
            case PType::Bool:
                layout.add(std::make_unique<juce::AudioParameterBool>(pid, s.name, s.def > 0.5f));
                break;
            case PType::Choice:
            {
                juce::StringArray items;
                for (auto& c : s.choices) items.add(c);
                layout.add(std::make_unique<juce::AudioParameterChoice>(pid, s.name, items, (int) s.def));
                break;
            }
            case PType::Int:
            {
                auto attrs = juce::AudioParameterIntAttributes()
                    .withStringFromValueFunction([](int v, int) { return noteLabel(v); })
                    .withValueFromStringFunction([](const juce::String& t)
                    {
                        const int n = parseNote(t.trim().upToFirstOccurrenceOf(" ", false, false).toStdString());
                        return n >= 0 ? n : t.getIntValue();
                    });
                layout.add(std::make_unique<juce::AudioParameterInt>(pid, s.name, (int) s.min, (int) s.max, (int) s.def, attrs));
                break;
            }
            case PType::Float:
            {
                juce::NormalisableRange<float> range(s.min, s.max);
                if (s.centre > 0.0f) range.setSkewForCentre(s.centre);
                auto attrs = juce::AudioParameterFloatAttributes()
                    .withLabel(s.unit)
                    .withStringFromValueFunction([p](float v, int) { return formatValue(p, v); })
                    .withValueFromStringFunction([](const juce::String& t) { return t.getFloatValue(); });
                layout.add(std::make_unique<juce::AudioParameterFloat>(pid, s.name, range, s.def, attrs));
                break;
            }
        }
    }
    return layout;
}

// ---------------------------------------------------------------------------------------------------------------

KickGenProcessor::KickGenProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "KickGen", createLayout())
{
    for (int p = 0; p < NumParams; ++p)
    {
        raw[(size_t) p] = apvts.getRawParameterValue(specs()[(size_t) p].id);
        apvts.addParameterListener(specs()[(size_t) p].id, this);
    }
    setProp("kickName", "Init");
    setProp("kickGenre", "");
    setProp("genGenre", 0);
    setProp("variation", 0.6f);
    rescanLibrary();
}

KickGenProcessor::~KickGenProcessor()
{
    for (int p = 0; p < NumParams; ++p) apvts.removeParameterListener(specs()[(size_t) p].id, this);
}

bool KickGenProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void KickGenProcessor::prepareToPlay(double sampleRate, int)
{
    sr = sampleRate;
    engine.prepare(sampleRate);
    engine.setSettings(currentSettings());
    auditionOffCountdown = -1;
}

KickSettings KickGenProcessor::currentSettings() const
{
    KickSettings k;
    for (int p = 0; p < NumParams; ++p) k.set(p, raw[(size_t) p]->load());
    return k;
}

void KickGenProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    if (buffer.getNumChannels() == 0 || n == 0) return;

    engine.setSettings(currentSettings());
    float* out = buffer.getWritePointer(0);

    if (auditionRequests.exchange(0) > 0)
    {
        auditionNote = juce::roundToInt(raw[(size_t) pNote]->load());
        engine.noteOn(auditionNote, 0.9f);
        auditionOffCountdown = (int) (0.35 * sr);
        lastHitDownbeat.store(-1);
        hitCounter.fetch_add(1);
    }

    // where we are in the bar, so the UI can tell a hit on beat 1 from the rest
    double ppq = 0.0, barStart = 0.0, barLen = 4.0, bpm = 0.0;
    bool haveBar = false;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (pos->getIsPlaying() && pos->getPpqPosition() && pos->getBpm())
            {
                ppq = *pos->getPpqPosition();
                bpm = *pos->getBpm();
                if (auto sig = pos->getTimeSignature()) barLen = sig->numerator * 4.0 / juce::jmax(1, sig->denominator);
                if (auto b = pos->getPpqPositionOfLastBarStart()) { barStart = *b; haveBar = true; }
                else { barStart = std::floor(ppq / barLen) * barLen; haveBar = true; }
            }
    hostBpm.store((float) bpm);

    int pos = 0;
    for (const auto meta : midi)
    {
        const auto msg = meta.getMessage();
        const int at = juce::jlimit(0, n, meta.samplePosition);
        if (at > pos) { engine.render(out + pos, at - pos); pos = at; }
        if (msg.isNoteOn())
        {
            engine.noteOn(msg.getNoteNumber(), msg.getFloatVelocity());
            auditionOffCountdown = -1;
            int down = -1;
            if (haveBar && bpm > 0.0)
            {
                const double hitPpq = ppq + meta.samplePosition / sr * bpm / 60.0;
                const double inBar = std::fmod(std::fmod(hitPpq - barStart, barLen) + barLen, barLen);
                down = (inBar < 0.25 || inBar > barLen - 0.06) ? 1 : 0;
            }
            lastHitDownbeat.store(down);
            hitCounter.fetch_add(1);
        }
        else if (msg.isNoteOff()) engine.noteOff(msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allNotesOff();
    }
    if (pos < n) engine.render(out + pos, n - pos);

    if (auditionOffCountdown >= 0)
    {
        auditionOffCountdown -= n;
        if (auditionOffCountdown < 0) engine.noteOff(auditionNote);
    }

    for (int ch = 1; ch < buffer.getNumChannels(); ++ch) buffer.copyFrom(ch, 0, buffer, 0, 0, n);
}

// ---------------------------------------------------------------------------------------------------------------
// settings, generator

void KickGenProcessor::applySettings(const KickSettings& k, const juce::String& name, const juce::String& genre)
{
    for (int p = 0; p < NumParams; ++p)
    {
        if (auto* param = apvts.getParameter(specs()[(size_t) p].id))
        {
            const float norm = param->convertTo0to1(k[p]);
            if (std::abs(param->getValue() - norm) < 1.0e-6f) continue;
            param->beginChangeGesture();
            param->setValueNotifyingHost(norm);
            param->endChangeGesture();
        }
    }
    setProp("kickName", name);
    setProp("kickGenre", genre);
    paramVersion.fetch_add(1);
}

int KickGenProcessor::genGenre() const
{
    return juce::jlimit(0, (int) genreNames().size() - 1, (int) state().getProperty("genGenre", 0));
}
void KickGenProcessor::setGenGenre(int g) { setProp("genGenre", g); }

float KickGenProcessor::variation() const { return (float) state().getProperty("variation", 0.6f); }
void KickGenProcessor::setVariation(float v) { setProp("variation", juce::jlimit(0.0f, 1.0f, v)); }

GenLocks KickGenProcessor::locks() const
{
    GenLocks l;
    l.pitch = state().getProperty("lockPitch", false);
    l.envelope = state().getProperty("lockEnvelope", false);
    l.click = state().getProperty("lockClick", false);
    l.saturation = state().getProperty("lockSaturation", false);
    return l;
}

void KickGenProcessor::setLock(const juce::String& which, bool on) { setProp(juce::Identifier("lock" + which), on); }

void KickGenProcessor::generate(int genre)
{
    setGenGenre(genre);
    const auto seed = (uint64_t) random.nextInt64();
    const auto k = generateKick(genre, variation(), locks(), currentSettings(), seed);
    const juce::String g(genreNames()[(size_t) genre]);
    const juce::String tag = juce::String::toHexString((juce::int64) (seed & 0xFFFF)).toUpperCase().paddedLeft('0', 4);
    applySettings(k, "Generated " + g + " " + tag, g);
    entryIndex = -1;
}

void KickGenProcessor::mutate()
{
    const auto k = mutateKick(currentSettings(), 0.15f, locks(), (uint64_t) random.nextInt64());
    juce::String name = kickName();
    if (! name.endsWith("*")) name += " *";
    applySettings(k, name, kickGenre());
}

// ---------------------------------------------------------------------------------------------------------------
// library

juce::File KickGenProcessor::userFolder()
{
   #if JUCE_MAC
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("Application Support/KickGen/User Kicks");
   #else
    auto dir = juce::File::getSpecialLocation(juce::File::userApplicationDataDirectory).getChildFile("KickGen/User Kicks");
   #endif
    return dir;
}

void KickGenProcessor::rescanLibrary()
{
    const juce::String curName = kickName(), curGenre = kickGenre();
    entries.clear();
    for (auto& pr : factoryPresets())
    {
        LibraryEntry e;
        e.genre = pr.genre;
        e.name = pr.name;
        e.settings = pr.settings;
        entries.push_back(e);
    }
    const auto dir = userFolder();
    if (dir.isDirectory())
    {
        auto files = dir.findChildFiles(juce::File::findFiles, false, "*.kick");
        files.sort();
        for (auto& f : files)
        {
            LibraryEntry e;
            e.genre = "My Kicks";
            e.name = f.getFileNameWithoutExtension();
            e.user = true;
            e.file = f;
            parseSettings(f.loadFileAsString().trim().toStdString(), e.settings);
            entries.push_back(e);
        }
    }
    entryIndex = -1;
    for (size_t i = 0; i < entries.size(); ++i)
        if (entries[i].name == curName && entries[i].genre == curGenre) entryIndex = (int) i;
}

void KickGenProcessor::loadEntry(int index)
{
    if (index < 0 || index >= (int) entries.size()) return;
    const auto& e = entries[(size_t) index];
    auto k = e.settings;
    // a factory kick should not change how the plugin is played or its output settings
    const auto cur = currentSettings();
    if (! e.user)
    {
        k.set(pFollowMidi, cur[pFollowMidi]);
        k.set(pVelSens, cur[pVelSens]);
        k.set(pOutClip, cur[pOutClip]);
    }
    applySettings(k, e.name, e.genre);
    entryIndex = index;
}

void KickGenProcessor::stepEntry(int delta)
{
    if (entries.empty()) return;
    if (entryIndex < 0)
    {
        // start in the genre the generator is set to
        const juce::String g(genreNames()[(size_t) genGenre()]);
        for (size_t i = 0; i < entries.size(); ++i) if (entries[i].genre == g) { loadEntry((int) i); return; }
        loadEntry(0);
        return;
    }
    const int count = (int) entries.size();
    loadEntry(((entryIndex + delta) % count + count) % count);
}

bool KickGenProcessor::saveUserKick(const juce::String& name, juce::String& error)
{
    const auto clean = juce::File::createLegalFileName(name.trim());
    if (clean.isEmpty()) { error = "Give the kick a name."; return false; }
    const auto dir = userFolder();
    if (! dir.createDirectory()) { error = "Could not create " + dir.getFullPathName(); return false; }
    const auto file = dir.getChildFile(clean + ".kick");
    if (! file.replaceWithText(serialise(currentSettings()))) { error = "Could not write " + file.getFullPathName(); return false; }
    setProp("kickName", clean);
    setProp("kickGenre", "My Kicks");
    rescanLibrary();
    return true;
}

bool KickGenProcessor::deleteUserKick(int index)
{
    if (index < 0 || index >= (int) entries.size() || ! entries[(size_t) index].user) return false;
    const bool ok = entries[(size_t) index].file.moveToTrash() || entries[(size_t) index].file.deleteFile();
    rescanLibrary();
    return ok;
}

// ---------------------------------------------------------------------------------------------------------------
// export

juce::String KickGenProcessor::suggestedFileName() const
{
    const auto k = currentSettings();
    juce::String note = noteName(k.i(pNote));
    return juce::File::createLegalFileName("KickGen " + kickName().trimCharactersAtEnd(" *") + " (" + note + ")") + ".wav";
}

bool KickGenProcessor::exportWav(const juce::File& file, double sampleRate, juce::String& error) const
{
    const auto k = currentSettings();
    const auto data = renderKick(k, sampleRate, 6.0, 1.0f, 0.5);
    if (data.empty()) { error = "The kick is silent."; return false; }

    file.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = std::make_unique<juce::FileOutputStream>(file);
    if (! static_cast<juce::FileOutputStream*>(stream.get())->openedOk()) { error = "Could not write " + file.getFullPathName(); return false; }

    juce::WavAudioFormat wav;
    std::unique_ptr<juce::AudioFormatWriter> writer(wav.createWriterFor(stream.get(), sampleRate, 1, 24, {}, 0));
    if (writer == nullptr) { error = "Could not create the WAV writer."; return false; }
    stream.release();   // the writer owns the stream now

    // 2 ms fade at the very end so a trimmed tail never clicks
    std::vector<float> d = data;
    const int fade = juce::jmin((int) d.size(), (int) (0.002 * sampleRate));
    for (int i = 0; i < fade; ++i) d[d.size() - 1 - (size_t) i] *= (float) i / (float) fade;

    const float* chans[] = { d.data() };
    if (! writer->writeFromFloatArrays(chans, 1, (int) d.size())) { error = "Writing failed."; return false; }
    return true;
}

juce::File KickGenProcessor::renderToTempFile() const
{
    auto dir = juce::File::getSpecialLocation(juce::File::tempDirectory).getChildFile("KickGen");
    dir.createDirectory();
    auto f = dir.getChildFile(suggestedFileName());
    juce::String err;
    exportWav(f, juce::jmax(44100.0, sr), err);
    return f;
}

// ---------------------------------------------------------------------------------------------------------------
// state

void KickGenProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml()) copyXmlToBinary(*xml, destData);
}

void KickGenProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
        {
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
            rescanLibrary();
            paramVersion.fetch_add(1);
        }
}

juce::AudioProcessorEditor* KickGenProcessor::createEditor() { return new KickGenEditor(*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new KickGenProcessor(); }
