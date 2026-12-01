#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

namespace sc
{
class SpeakChipContent;

// The chip's display: the word being sung, its syllables, the phonemes, and what comes next.
class ChipDisplay : public juce::Component
{
public:
    ChipDisplay (SpeakChipProcessor& p, SpeakChipContent& c) : proc (p), owner (c) {}
    void paint (juce::Graphics&) override;

private:
    SpeakChipProcessor& proc;
    SpeakChipContent& owner;
};

// Every word of the lyric as a chip, coloured by where its pronunciation comes from;
// the syllable being sung lights up. Click a word to edit how it's said.
class WordStrip : public juce::Component, public juce::SettableTooltipClient
{
public:
    WordStrip (SpeakChipProcessor& p, SpeakChipContent& c) : proc (p), owner (c) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;

private:
    struct Chip { juce::Rectangle<float> r; int word; };
    std::vector<Chip> layout (const Lyric&) const;
    SpeakChipProcessor& proc;
    SpeakChipContent& owner;
};

class SpeakChipContent : public juce::Component, private juce::Timer, private juce::TextEditor::Listener
{
public:
    static constexpr int W = 1040, H = 700;

    explicit SpeakChipContent (SpeakChipProcessor&);
    ~SpeakChipContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    void refreshNow() { timerCallback(); }

    void selectWord (int wordIndex);
    int selectedWord() const { return selWord; }
    const Theme& theme() const { return lnf.theme(); }
    void setTheme (int index);
    std::function<void (float)> onScale;

private:
    void timerCallback() override;
    void textEditorTextChanged (juce::TextEditor&) override;
    void textEditorReturnKeyPressed (juce::TextEditor&) override;
    void refreshPresetBox();
    void applyPhonemes();
    void layoutKnobs (juce::Rectangle<int>);

    SpeakChipProcessor& proc;
    ChipLookAndFeel lnf;
    juce::Image backdrop;

    // header
    juce::ComboBox presetBox, themeBox, scaleBox;
    juce::TextButton prevPreset { "<" }, nextPreset { ">" }, savePreset { "SAVE" };

    // lyrics
    juce::TextEditor lyrics;
    juce::ComboBox demoBox;
    juce::TextButton restartBtn { "RESTART" }, backBtn { "AGAIN" }, lineBtn { "NEXT LINE" };
    ChipDisplay display;
    WordStrip strip;
    int lastLyricVersion = -1;
    bool lyricDirty = false;
    int typingTicks = 0;

    // phoneme editor
    juce::Label wordLabel, sourceLabel, helpLabel;
    juce::TextEditor phonemes;
    juce::TextButton setBtn { "SET" }, resetBtn { "RESET" };
    juce::OwnedArray<juce::TextButton> palette;
    int selWord = -1;
    juce::String selKey;

    // parameters
    struct Ctl
    {
        int param;
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::ComboBox> combo;
        std::unique_ptr<juce::ToggleButton> toggle;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> sa;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> ca;
        std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> ba;
    };
    std::vector<std::unique_ptr<Ctl>> ctls;
    std::vector<std::pair<juce::String, std::vector<int>>> groups;
    std::vector<juce::Rectangle<int>> groupBounds;

    juce::MidiKeyboardComponent keyboard;
    juce::TooltipWindow tips { this, 600 };
};

class SpeakChipEditor : public juce::AudioProcessorEditor
{
public:
    explicit SpeakChipEditor (SpeakChipProcessor&);
    void resized() override;
    SpeakChipContent& getContent() { return content; }

private:
    void applyScale (float);
    SpeakChipProcessor& proc;
    SpeakChipContent content;
};
} // namespace sc
