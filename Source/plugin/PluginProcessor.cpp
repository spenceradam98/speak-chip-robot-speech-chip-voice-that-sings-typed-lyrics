#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace sc
{
AudioProcessorValueTreeState::ParameterLayout SpeakChipProcessor::createLayout()
{
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
    {
        const auto& d = defs[i];
        const ParameterID pid { d.id, 1 };
        switch (d.kind)
        {
            case Kind::Bool:
                p.push_back (std::make_unique<AudioParameterBool> (pid, d.name, d.def > 0.5f));
                break;
            case Kind::Choice:
                p.push_back (std::make_unique<AudioParameterChoice> (pid, d.name, StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
                break;
            case Kind::Int:
                p.push_back (std::make_unique<AudioParameterInt> (pid, d.name, (int) d.min, (int) d.max, (int) d.def,
                                                                  AudioParameterIntAttributes().withLabel (d.unit)));
                break;
            case Kind::Float:
            default:
            {
                NormalisableRange<float> range (d.min, d.max);
                if (d.centre > d.min && d.centre < d.max) range.setSkewForCentre (d.centre);
                const String unit (d.unit);
                auto attrs = AudioParameterFloatAttributes().withLabel (unit)
                    .withStringFromValueFunction ([unit] (float v, int) {
                        if (unit == "ms" || unit == "ct") return String (roundToInt (v)) + " " + unit;
                        if (unit == "dB" || unit == "st") return (v > 0 ? "+" : "") + String (v, 1) + " " + unit;
                        if (unit == "x") return String (v, 2) + "x";
                        if (unit == "Hz") return String (v, 1) + " Hz";
                        return String (roundToInt (v * 100)) + "%";
                    });
                p.push_back (std::make_unique<AudioParameterFloat> (pid, d.name, range, d.def, attrs));
                break;
            }
        }
    }
    return { p.begin(), p.end() };
}

SpeakChipProcessor::SpeakChipProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SpeakChip", createLayout())
{
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i) raw[(size_t) i] = apvts.getRawParameterValue (defs[i].id);
    events.reserve (2048);
    loadSharedDictionary();
    lyricText = demoLyrics()[0].text;
    reparse();
    startTimerHz (30);
}

SpeakChipProcessor::~SpeakChipProcessor() { stopTimer(); }

bool SpeakChipProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == AudioChannelSet::stereo() || out == AudioChannelSet::mono();
}

void SpeakChipProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    if (parsed) engine.setLyric (parsed);
}

void SpeakChipProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midi)
{
    ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    for (int i = 0; i < NumParams; ++i) engine.setParam (i, raw[(size_t) i]->load());

    Transport tp;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition()) { tp.hasInfo = true; tp.playing = pos->getIsPlaying(); }

    events.clear();
    for (const auto m : midi)
    {
        if (events.size() >= events.capacity()) break;
        const auto& msg = m.getMessage();
        const auto* d = msg.getRawData();
        if (msg.getRawDataSize() < 1 || d[0] < 0x80 || d[0] >= 0xF0) continue;
        events.push_back ({ m.samplePosition, d[0], msg.getRawDataSize() > 1 ? d[1] : (uint8_t) 0, msg.getRawDataSize() > 2 ? d[2] : (uint8_t) 0 });
    }

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : L;
    if (R == L)
    {
        // mono out: render the right channel into scratch-free place by rendering twice into L
        engine.process (L, L, n, tp, events.data(), (int) events.size());
    }
    else engine.process (L, R, n, tp, events.data(), (int) events.size());
    for (int c = 2; c < buffer.getNumChannels(); ++c) buffer.clear (c, 0, n);
}

void SpeakChipProcessor::timerCallback() { engine.collectGarbage(); }

// ---------------------------------------------------------------- lyrics and the dictionary
void SpeakChipProcessor::reparse()
{
    parsed = parseLyric (lyricText.toStdString(), userDict);
    engine.setLyric (parsed);
    ++version;
}

void SpeakChipProcessor::setLyrics (const String& text)
{
    if (text == lyricText) return;
    lyricText = text;
    reparse();
}

File SpeakChipProcessor::userDictionaryFile()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Speak Chip").getChildFile ("user-dictionary.txt");
}

void SpeakChipProcessor::loadSharedDictionary()
{
    StringArray lines;
    userDictionaryFile().readLines (lines);
    for (auto& l : lines)
    {
        const auto t = l.trim();
        if (t.isEmpty() || t.startsWithChar ('#')) continue;
        const auto key = upperKey (t.upToFirstOccurrenceOf (" ", false, false).toStdString());
        bool ok = false;
        auto ph = parsePhonemes (t.fromFirstOccurrenceOf (" ", false, false).toStdString(), &ok);
        if (! key.empty() && ok) userDict[key] = ph;
    }
}

void SpeakChipProcessor::saveSharedDictionary() const
{
    String out = "# Speak Chip user dictionary: WORD PHONEMES (ARPAbet). Edited from the plugin's phoneme editor.\n";
    for (const auto& kv : userDict) out << kv.first << " " << phonemesToString (kv.second) << "\n";
    userDictionaryFile().getParentDirectory().createDirectory();
    userDictionaryFile().replaceWithText (out);
}

bool SpeakChipProcessor::setWordPhonemes (const String& word, const String& phonemes)
{
    const auto key = upperKey (word.toStdString());
    bool ok = false;
    auto ph = parsePhonemes (phonemes.toStdString(), &ok);
    if (key.empty() || ! ok) return false;
    userDict[key] = ph;
    saveSharedDictionary();
    reparse();
    return true;
}

void SpeakChipProcessor::resetWord (const String& word)
{
    userDict.erase (upperKey (word.toStdString()));
    saveSharedDictionary();
    reparse();
}

// ---------------------------------------------------------------- presets
int SpeakChipProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const String SpeakChipProcessor::getProgramName (int index)
{
    const auto& f = factoryPresets();
    return isPositiveAndBelow (index, (int) f.size()) ? String (f[(size_t) index].name) : String();
}

std::array<float, NumParams> SpeakChipProcessor::currentValues() const
{
    std::array<float, NumParams> v {};
    for (int i = 0; i < NumParams; ++i) v[(size_t) i] = raw[(size_t) i]->load();
    return v;
}

void SpeakChipProcessor::applyValues (const std::array<float, NumParams>& v)
{
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
        if (auto* p = apvts.getParameter (defs[i].id))
            p->setValueNotifyingHost (p->convertTo0to1 (v[(size_t) i]));
}

void SpeakChipProcessor::loadFactoryPreset (int index)
{
    const auto& f = factoryPresets();
    if (! isPositiveAndBelow (index, (int) f.size())) return;
    auto v = presetValues (f[(size_t) index]);
    // keep the lyric-handling switches: they are about the song, not the sound
    v[LoopLyrics] = raw[LoopLyrics]->load();
    v[RestartPlay] = raw[RestartPlay]->load();
    applyValues (v);
    currentProgram = index;
    presetName = f[(size_t) index].name;
}

File SpeakChipProcessor::userPresetFolder()
{
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Speak Chip").getChildFile ("Presets");
}

Array<File> SpeakChipProcessor::userPresets() const
{
    auto files = userPresetFolder().findChildFiles (File::findFiles, false, "*.scpreset");
    files.sort();
    return files;
}

bool SpeakChipProcessor::saveUserPreset (const String& name)
{
    const auto clean = File::createLegalFileName (name.trim());
    if (clean.isEmpty()) return false;
    XmlElement xml ("SpeakChipPreset");
    xml.setAttribute ("name", name.trim());
    xml.setAttribute ("version", 1);
    const auto* defs = paramDefs();
    for (int i = 0; i < NumParams; ++i)
    {
        auto* e = xml.createNewChildElement ("param");
        e->setAttribute ("id", defs[i].id);
        e->setAttribute ("value", raw[(size_t) i]->load());
    }
    userPresetFolder().createDirectory();
    if (! xml.writeTo (userPresetFolder().getChildFile (clean + ".scpreset"))) return false;
    presetName = name.trim();
    currentProgram = -1;
    return true;
}

bool SpeakChipProcessor::loadUserPreset (const File& f)
{
    auto xml = XmlDocument::parse (f);
    if (xml == nullptr || ! xml->hasTagName ("SpeakChipPreset")) return false;
    auto v = currentValues();
    for (auto* e : xml->getChildWithTagNameIterator ("param"))
    {
        const int idx = paramIndex (e->getStringAttribute ("id").toRawUTF8());
        if (idx >= 0) v[(size_t) idx] = (float) e->getDoubleAttribute ("value", v[(size_t) idx]);
    }
    applyValues (v);
    presetName = xml->getStringAttribute ("name", f.getFileNameWithoutExtension());
    currentProgram = -1;
    return true;
}

void SpeakChipProcessor::stepPreset (int delta)
{
    const int nf = (int) factoryPresets().size();
    const auto users = userPresets();
    const int total = nf + users.size();
    int cur = currentProgram;
    if (cur < 0)
    {
        cur = nf;
        for (int i = 0; i < users.size(); ++i)
            if (users[i].getFileNameWithoutExtension() == File::createLegalFileName (presetName)) cur = nf + i;
    }
    const int next = ((cur + delta) % total + total) % total;
    if (next < nf) loadFactoryPreset (next);
    else loadUserPreset (users[next - nf]);
}

// ---------------------------------------------------------------- state
void SpeakChipProcessor::getStateInformation (MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("program", currentProgram, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    state.setProperty ("theme", themeIndex, nullptr);
    state.setProperty ("uiScale", uiScale, nullptr);
    state.setProperty ("lyrics", lyricText, nullptr);
    // the words this song needs from the user dictionary travel with the session
    String words;
    if (parsed)
        for (const auto& w : parsed->words)
            if (w.source == Source::User) words << String (w.key) << " " << String (phonemesToString (w.phonemes)) << "\n";
    state.setProperty ("words", words, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void SpeakChipProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    auto xml = getXmlFromBinary (data, sizeInBytes);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = ValueTree::fromXml (*xml);
    currentProgram = state.getProperty ("program", 0);
    presetName = state.getProperty ("presetName", "Chip Talk").toString();
    themeIndex = state.getProperty ("theme", 0);
    uiScale = (float) (double) state.getProperty ("uiScale", 1.0);
    StringArray lines;
    lines.addLines (state.getProperty ("words", "").toString());
    for (auto& l : lines)
    {
        const auto key = upperKey (l.upToFirstOccurrenceOf (" ", false, false).toStdString());
        bool ok = false;
        auto ph = parsePhonemes (l.fromFirstOccurrenceOf (" ", false, false).toStdString(), &ok);
        if (! key.empty() && ok && userDict.find (key) == userDict.end()) userDict[key] = ph;
    }
    lyricText = state.getProperty ("lyrics", lyricText).toString();
    apvts.replaceState (state);
    reparse();
}

AudioProcessorEditor* SpeakChipProcessor::createEditor() { return new SpeakChipEditor (*this); }
} // namespace sc

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new sc::SpeakChipProcessor(); }
