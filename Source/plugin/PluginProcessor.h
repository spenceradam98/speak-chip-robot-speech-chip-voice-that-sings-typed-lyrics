#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_basics/juce_audio_basics.h>
#include "Engine.h"

namespace sc
{
// The message thread owns the lyric text and the user dictionary; every edit re-parses the
// lyric and hands the result to the engine.
class SpeakChipProcessor : public juce::AudioProcessor, private juce::Timer
{
public:
    SpeakChipProcessor();
    ~SpeakChipProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override;
    int getCurrentProgram() override { return juce::jmax (0, currentProgram); }
    void setCurrentProgram (int index) override { loadFactoryPreset (index); }
    const juce::String getProgramName (int index) override;
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // ---- lyrics (message thread)
    void setLyrics (const juce::String&);
    juce::String getLyrics() const { return lyricText; }
    std::shared_ptr<const Lyric> lyric() const { return parsed; }
    int lyricVersion() const { return version; }

    // ---- the phoneme editor: per-word pronunciations, saved with the session and in a
    // dictionary file shared by every session on this computer
    bool setWordPhonemes (const juce::String& word, const juce::String& phonemes);   // false if a phoneme is unknown
    void resetWord (const juce::String& word);
    const UserDictionary& userDictionary() const { return userDict; }
    static juce::File userDictionaryFile();

    // ---- presets
    void loadFactoryPreset (int index);
    bool loadUserPreset (const juce::File&);
    bool saveUserPreset (const juce::String& name);
    juce::Array<juce::File> userPresets() const;
    static juce::File userPresetFolder();
    juce::String getPresetName() const { return presetName; }
    void stepPreset (int delta);

    // ---- UI state saved with the session
    int themeIndex = 0;
    float uiScale = 1.0f;

    Engine& getEngine() { return engine; }
    juce::MidiKeyboardState keyboardState;
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

private:
    void timerCallback() override;
    void reparse();
    void loadSharedDictionary();
    void saveSharedDictionary() const;
    std::array<float, NumParams> currentValues() const;
    void applyValues (const std::array<float, NumParams>&);

    Engine engine;
    std::array<std::atomic<float>*, NumParams> raw {};
    std::vector<MidiEvent> events;
    juce::String lyricText;
    UserDictionary userDict;
    std::shared_ptr<const Lyric> parsed;
    int version = 0;
    int currentProgram = 0;
    juce::String presetName { "Chip Talk" };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpeakChipProcessor)
};
} // namespace sc
