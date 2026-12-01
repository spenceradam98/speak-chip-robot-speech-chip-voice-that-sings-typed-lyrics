// Renders the editor to PNGs (one per theme) for the docs, smoke-tests the processor
// (state round trip with lyrics and user words, presets), renders a demo WAV, and, if paths
// to built VST3 bundles are given, loads each one like a host would.
#include "../Source/plugin/PluginEditor.h"
#include "Presets.h"

using namespace juce;

static void renderDemo (const File& out)
{
    // a little riff: each demo line sung in each voice mode
    const double fs = 44100;
    AudioBuffer<float> all (2, 0);
    struct Note { double t, len; int note; };
    const std::vector<Note> riff = { { 0.0, 0.22, 57 }, { 0.25, 0.22, 57 }, { 0.5, 0.22, 60 }, { 0.75, 0.45, 62 },
                                     { 1.25, 0.22, 64 }, { 1.5, 0.22, 62 }, { 1.75, 0.22, 60 }, { 2.0, 0.7, 57 },
                                     { 3.0, 0.22, 55 }, { 3.25, 0.22, 57 }, { 3.5, 0.22, 60 }, { 3.75, 0.45, 57 },
                                     { 4.25, 0.22, 64 }, { 4.5, 0.22, 62 }, { 4.75, 0.9, 57 } };
    const int presets[] = { 0, 1, 2, 5 };
    for (int pi : presets)
    {
        sc::SpeakChipProcessor p;
        p.loadFactoryPreset (pi);
        p.setLyrics (sc::demoLyrics()[0].text);
        p.setPlayConfigDetails (0, 2, fs, 512);
        p.prepareToPlay (fs, 512);
        const int total = (int) (6.2 * fs);
        AudioBuffer<float> buf (2, total);
        buf.clear();
        for (int pos = 0; pos < total; pos += 512)
        {
            const int n = jmin (512, total - pos);
            AudioBuffer<float> blk (2, n);
            MidiBuffer m;
            for (auto& nt : riff)
            {
                const int on = (int) (nt.t * fs) - pos, off = (int) ((nt.t + nt.len) * fs) - pos;
                if (on >= 0 && on < n) m.addEvent (MidiMessage::noteOn (1, nt.note, (uint8) 100), on);
                if (off >= 0 && off < n) m.addEvent (MidiMessage::noteOff (1, nt.note), off);
            }
            p.processBlock (blk, m);
            for (int c = 0; c < 2; ++c) buf.copyFrom (c, pos, blk, c, 0, n);
        }
        const int start = all.getNumSamples();
        all.setSize (2, start + total, true, true);
        for (int c = 0; c < 2; ++c) all.copyFrom (c, start, buf, c, 0, total);
    }
    out.deleteFile();
    WavAudioFormat wav;
    std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (out), fs, 2, 16, {}, 0));
    if (w) w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI init;
    const File outDir (argc > 1 ? String (argv[1]) : File::getCurrentWorkingDirectory().getFullPathName());
    outDir.createDirectory();
    int failures = 0;
    auto check = [&] (bool ok, const String& what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8()); if (! ok) ++failures; };

    sc::SpeakChipProcessor proc;
    proc.setPlayConfigDetails (0, 2, 48000.0, 512);
    proc.prepareToPlay (48000.0, 512);
    proc.setLyrics (sc::demoLyrics()[0].text);

    // sing two notes so the display has something on it
    AudioBuffer<float> buf (2, 512);
    double peak = 0;
    for (int b = 0; b < 60; ++b)
    {
        MidiBuffer midi;
        if (b == 0) midi.addEvent (MidiMessage::noteOn (1, 57, (uint8) 100), 0);
        if (b == 20) midi.addEvent (MidiMessage::noteOff (1, 57), 0);
        if (b == 24) midi.addEvent (MidiMessage::noteOn (1, 60, (uint8) 100), 0);
        if (b == 30) midi.addEvent (MidiMessage::noteOn (1, 62, (uint8) 100), 0);
        proc.processBlock (buf, midi);
        peak = jmax (peak, (double) buf.getMagnitude (0, 512));
    }
    check (peak > 0.05, "processor sings (peak " + String (peak, 3) + ")");

    for (int t = 0; t < (int) sc::themes().size(); ++t)
    {
        proc.themeIndex = t;
        std::unique_ptr<AudioProcessorEditor> ed (proc.createEditor());
        if (auto* e = dynamic_cast<sc::SpeakChipEditor*> (ed.get()))
        {
            e->getContent().selectWord (3);   // "robot" in the phoneme editor
            e->getContent().refreshNow();
        }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f);
        auto name = sc::themes()[(size_t) t].name.toLowerCase().replaceCharacter (' ', '-');
        FileOutputStream os (outDir.getChildFile ("theme-" + name + ".png"));
        os.setPosition (0); os.truncate();
        PNGImageFormat().writeImageToStream (img, os);
    }

    // state round trip keeps the lyrics, a user word and the parameters
    {
        proc.setLyrics ("zorbulon speaks\nhello");
        check (proc.lyric()->words[0].source == sc::Source::Rules, "unknown word uses the spelling rules");
        check (proc.setWordPhonemes ("zorbulon", "Z AO R B Y UW L AA N"), "phoneme editor accepts a word");
        check (! proc.setWordPhonemes ("zorbulon", "Z QQ"), "phoneme editor rejects an unknown phoneme");
        check (proc.lyric()->words[0].source == sc::Source::User, "edited word now comes from the user dictionary");
        proc.loadFactoryPreset (3);
        MemoryBlock state;
        proc.getStateInformation (state);
        sc::SpeakChipProcessor p2;
        p2.resetWord ("zorbulon");   // pretend another computer: the session must carry the word
        p2.setStateInformation (state.getData(), (int) state.getSize());
        check (p2.getLyrics() == proc.getLyrics(), "lyrics restored");
        check (p2.lyric()->words[0].source == sc::Source::User && sc::phonemesToString (p2.lyric()->words[0].phonemes) == "Z AO R B Y UW L AA N", "user word travels with the session");
        check (p2.getPresetName() == "Robo Choir", "preset name restored");
        check (p2.apvts.getRawParameterValue ("voices")->load() > 0.5f, "parameters restored");
        proc.resetWord ("zorbulon");
    }

    renderDemo (outDir.getChildFile ("demo.wav"));
    check (outDir.getChildFile ("demo.wav").getSize() > 100000, "demo render");

    VST3PluginFormat vst3;
    for (int i = 2; i < argc; ++i)
    {
        OwnedArray<PluginDescription> found;
        vst3.findAllTypesForFile (found, argv[i]);
        check (found.size() == 1, "found plugin in " + String (argv[i]));
        if (found.isEmpty()) continue;
        String err;
        auto inst = vst3.createInstanceFromDescription (*found[0], 48000.0, 512, err);
        check (inst != nullptr, "instantiated " + found[0]->name + " " + err);
        if (inst == nullptr) continue;
        std::printf ("      %s: instrument=%d outputs=%d midiIn=%d\n", found[0]->name.toRawUTF8(), (int) found[0]->isInstrument,
                     inst->getTotalNumOutputChannels(), (int) inst->acceptsMidi());
        inst->prepareToPlay (48000.0, 512);
        AudioBuffer<float> b (2, 512);
        MidiBuffer m;
        double pk = 0;
        for (int k = 0; k < 60; ++k)
        {
            m.clear();
            if (k == 0) m.addEvent (MidiMessage::noteOn (1, 57, (uint8) 100), 0);
            inst->processBlock (b, m);
            pk = jmax (pk, (double) b.getMagnitude (0, 512));
        }
        check (pk > 0.01, found[0]->name + " makes sound (peak " + String (pk, 3) + ")");
        std::unique_ptr<AudioProcessorEditor> ed (inst->createEditorIfNeeded());
        check (ed != nullptr, "editor opens");
        ed.reset();
        inst->releaseResources();
    }
    return failures == 0 ? 0 : 1;
}
