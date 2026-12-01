// UI themes. Each one changes the textures, the knobs and the display, not only the colours.
#pragma once

#include <juce_audio_utils/juce_audio_utils.h>

namespace sc
{
struct Theme
{
    juce::String name;
    juce::Colour bgTop, bgBottom, panel, panelEdge, text, textDim, accent, accent2, knobFace, knobRim, track;
    juce::Colour lcdBg, lcdText, lcdDim;             // the syllable display
    juce::Colour srcDict, srcRules, srcUser;         // word chips by where the pronunciation came from
    int knobStyle = 0;   // 0 plastic cap, 1 phosphor ring, 2 chrome dome, 3 flat segment
    int texture = 0;     // 0 plastic grain, 1 scanlines, 2 chrome bands, 3 pixel grid
    float corner = 6.0f;
};

const std::vector<Theme>& themes();

class ChipLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ChipLookAndFeel();
    void setTheme (const Theme&);
    const Theme& theme() const { return t; }

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool highlighted, bool down) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool highlighted, bool down) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getLabelFont (juce::Label&) override;

    void paintBackdrop (juce::Graphics&, int w, int h) const;

private:
    Theme t;
};
} // namespace sc
