#include "Themes.h"

using namespace juce;

namespace sc
{
const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = []
    {
        std::vector<Theme> v;
        Theme t;

        // Toy Orange: moulded orange plastic, a yellow-green LCD, chunky caps
        t = {};
        t.name = "Toy Orange";
        t.bgTop = Colour (0xffe8721c); t.bgBottom = Colour (0xffc85a10);
        t.panel = Colour (0xfff3e6c8); t.panelEdge = Colour (0xff9a4a12);
        t.text = Colour (0xff2b1a0c); t.textDim = Colour (0xff7a5634);
        t.accent = Colour (0xff1f5fbf); t.accent2 = Colour (0xffd8341e);
        t.knobFace = Colour (0xfff5f0e2); t.knobRim = Colour (0xff3a2a1c); t.track = Colour (0x33000000);
        t.lcdBg = Colour (0xffb7c27a); t.lcdText = Colour (0xff1c2412); t.lcdDim = Colour (0x401c2412);
        t.srcDict = Colour (0xffe9dcbc); t.srcRules = Colour (0xfff6c56a); t.srcUser = Colour (0xff9fd18a);
        t.knobStyle = 0; t.texture = 0; t.corner = 10.0f;
        v.push_back (t);

        // Green Screen: phosphor terminal, black glass, scanlines
        t = {};
        t.name = "Green Screen";
        t.bgTop = Colour (0xff07110a); t.bgBottom = Colour (0xff030805);
        t.panel = Colour (0xe00a1a0f); t.panelEdge = Colour (0xff2f8f4a);
        t.text = Colour (0xff7dff9b); t.textDim = Colour (0xff3a9a55);
        t.accent = Colour (0xff7dff9b); t.accent2 = Colour (0xffffd34a);
        t.knobFace = Colour (0xff0b1f12); t.knobRim = Colour (0xff1d4a2a); t.track = Colour (0xff17351f);
        t.lcdBg = Colour (0xff020603); t.lcdText = Colour (0xff9dffb2); t.lcdDim = Colour (0x2a9dffb2);
        t.srcDict = Colour (0xff12301c); t.srcRules = Colour (0xff3b3510); t.srcUser = Colour (0xff1d4f2e);
        t.knobStyle = 1; t.texture = 1; t.corner = 2.0f;
        v.push_back (t);

        // Chrome Funk: brushed silver, purple and magenta, chrome domes
        t = {};
        t.name = "Chrome Funk";
        t.bgTop = Colour (0xff2a1740); t.bgBottom = Colour (0xff12081f);
        t.panel = Colour (0xffcfd3dc); t.panelEdge = Colour (0xff6b5a8a);
        t.text = Colour (0xff1c1428); t.textDim = Colour (0xff5d5470);
        t.accent = Colour (0xffe03ca8); t.accent2 = Colour (0xff3cc8e0);
        t.knobFace = Colour (0xffe8eaf0); t.knobRim = Colour (0xff5a5a6a); t.track = Colour (0x40000000);
        t.lcdBg = Colour (0xff160c24); t.lcdText = Colour (0xffff6fd0); t.lcdDim = Colour (0x30ff6fd0);
        t.srcDict = Colour (0xffe6e8ee); t.srcRules = Colour (0xfff3d48a); t.srcUser = Colour (0xffa8e6f0);
        t.knobStyle = 2; t.texture = 2; t.corner = 6.0f;
        v.push_back (t);

        // Pocket LCD: grey handheld, dark reflective display, flat segment knobs
        t = {};
        t.name = "Pocket LCD";
        t.bgTop = Colour (0xffb9b8b0); t.bgBottom = Colour (0xff9e9d95);
        t.panel = Colour (0xffd8d7cf); t.panelEdge = Colour (0xff5a5952);
        t.text = Colour (0xff22221e); t.textDim = Colour (0xff5f5e57);
        t.accent = Colour (0xff8a1c4a); t.accent2 = Colour (0xff2a4a8a);
        t.knobFace = Colour (0xff3a3a36); t.knobRim = Colour (0xff22221e); t.track = Colour (0x30000000);
        t.lcdBg = Colour (0xff8f9a86); t.lcdText = Colour (0xff15190f); t.lcdDim = Colour (0x3015190f);
        t.srcDict = Colour (0xffc9c8c0); t.srcRules = Colour (0xffe2cf8e); t.srcUser = Colour (0xffa9c7a0);
        t.knobStyle = 3; t.texture = 3; t.corner = 3.0f;
        v.push_back (t);
        return v;
    }();
    return list;
}

ChipLookAndFeel::ChipLookAndFeel() { setTheme (themes()[0]); }

void ChipLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    setColour (Label::textColourId, t.text);
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.panel);
    setColour (TextButton::buttonColourId, t.panel);
    setColour (TextButton::buttonOnColourId, t.accent);
    setColour (ToggleButton::textColourId, t.text);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::backgroundColourId, t.panel);
    setColour (ComboBox::arrowColourId, t.textDim);
    setColour (ComboBox::outlineColourId, t.panelEdge);
    setColour (PopupMenu::backgroundColourId, t.panel.withAlpha (1.0f));
    setColour (PopupMenu::textColourId, t.text);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent);
    setColour (PopupMenu::highlightedTextColourId, t.panel.withAlpha (1.0f));
    setColour (TextEditor::backgroundColourId, t.lcdBg);
    setColour (TextEditor::textColourId, t.lcdText);
    setColour (TextEditor::highlightColourId, t.accent.withAlpha (0.35f));
    setColour (TextEditor::highlightedTextColourId, t.lcdText);
    setColour (TextEditor::outlineColourId, t.panelEdge);
    setColour (TextEditor::focusedOutlineColourId, t.accent);
    setColour (CaretComponent::caretColourId, t.lcdText);
    setColour (TooltipWindow::backgroundColourId, t.panel.withAlpha (1.0f));
    setColour (TooltipWindow::textColourId, t.text);
    setColour (MidiKeyboardComponent::keyDownOverlayColourId, t.accent.withAlpha (0.6f));
    setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.25f));
}

void ChipLookAndFeel::paintBackdrop (Graphics& g, int w, int h) const
{
    g.setGradientFill (ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, (float) h, false));
    g.fillAll();
    Random rng (7);
    switch (t.texture)
    {
        case 0:   // plastic grain: fine speckle
            for (int i = 0; i < w * h / 60; ++i)
            {
                g.setColour ((rng.nextBool() ? Colours::white : Colours::black).withAlpha (0.035f));
                g.fillRect ((float) rng.nextInt (w), (float) rng.nextInt (h), 1.5f, 1.5f);
            }
            break;
        case 1:   // scanlines
            g.setColour (Colours::black.withAlpha (0.35f));
            for (int y = 0; y < h; y += 3) g.fillRect (0, y, w, 1);
            g.setGradientFill (ColourGradient (t.accent.withAlpha (0.08f), w * 0.5f, h * 0.45f, Colours::transparentBlack, 0, 0, true));
            g.fillAll();
            break;
        case 2:   // chrome bands
            for (int y = 0; y < h; y += 2)
            {
                const float a = 0.03f + 0.03f * std::sin ((float) y * 0.05f);
                g.setColour (Colours::white.withAlpha (a));
                g.fillRect (0, y, w, 1);
            }
            break;
        case 3:   // pixel grid
        default:
            g.setColour (Colours::black.withAlpha (0.05f));
            for (int x = 0; x < w; x += 4) g.fillRect (x, 0, 1, h);
            for (int y = 0; y < h; y += 4) g.fillRect (0, y, w, 1);
            break;
    }
}

void ChipLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3);
    const float r = jmin (b.getWidth(), b.getHeight()) * 0.5f;
    const auto c = b.getCentre();
    const float ang = start + pos * (end - start);

    // value arc
    Path track, val;
    track.addCentredArc (c.x, c.y, r - 1, r - 1, 0, start, end, true);
    val.addCentredArc (c.x, c.y, r - 1, r - 1, 0, start, ang, true);
    g.setColour (t.track);
    g.strokePath (track, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));
    g.setColour (t.accent);
    g.strokePath (val, PathStrokeType (3.0f, PathStrokeType::curved, PathStrokeType::rounded));

    const float kr = r * 0.72f;
    const auto knob = Rectangle<float> (kr * 2, kr * 2).withCentre (c);
    const Point<float> tip (c.x + std::sin (ang) * kr * 0.8f, c.y - std::cos (ang) * kr * 0.8f);
    switch (t.knobStyle)
    {
        case 0:   // plastic cap with a dimple
            g.setColour (Colours::black.withAlpha (0.25f));
            g.fillEllipse (knob.translated (0, 2));
            g.setGradientFill (ColourGradient (t.knobFace.brighter (0.1f), knob.getX(), knob.getY(), t.knobFace.darker (0.15f), knob.getRight(), knob.getBottom(), false));
            g.fillEllipse (knob);
            g.setColour (t.knobRim);
            g.drawEllipse (knob, 1.5f);
            g.setColour (t.accent2);
            g.fillEllipse (Rectangle<float> (kr * 0.34f, kr * 0.34f).withCentre (tip));
            break;
        case 1:   // phosphor ring
            g.setColour (t.knobFace);
            g.fillEllipse (knob);
            g.setColour (t.accent.withAlpha (0.25f));
            g.drawEllipse (knob.reduced (1), 3.0f);
            g.setColour (t.accent);
            g.drawLine (Line<float> (c, tip), 2.0f);
            break;
        case 2:   // chrome dome
            g.setGradientFill (ColourGradient (Colours::white, knob.getX() + kr * 0.4f, knob.getY() + kr * 0.3f, t.knobRim, knob.getRight(), knob.getBottom(), true));
            g.fillEllipse (knob);
            g.setColour (t.knobRim.darker());
            g.drawEllipse (knob, 1.0f);
            g.setColour (t.accent);
            g.drawLine (Line<float> (c + (tip - c) * 0.35f, tip), 3.0f);
            break;
        case 3:   // flat segment
        default:
            g.setColour (t.knobFace);
            g.fillRoundedRectangle (knob.reduced (kr * 0.1f), 3.0f);
            g.setColour (t.lcdBg);
            g.drawLine (Line<float> (c, tip), 3.0f);
            break;
    }
}

void ChipLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    const auto r = b.getLocalBounds().toFloat();
    const auto box = Rectangle<float> (14, 14).withCentre ({ r.getX() + 9, r.getCentreY() });
    g.setColour (t.track);
    g.fillRoundedRectangle (box, 3);
    if (b.getToggleState()) { g.setColour (t.accent); g.fillRoundedRectangle (box.reduced (2.5f), 2); }
    g.setColour (highlighted ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (box, 3, 1);
    g.setColour (t.text);
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (21), Justification::centredLeft);
}

void ChipLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (0.5f);
    const bool on = b.getToggleState();
    auto fill = on ? t.accent : t.panel;
    if (down) fill = fill.darker (0.15f);
    else if (highlighted) fill = fill.brighter (0.08f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f));
    g.setColour (highlighted ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f), 1.0f);
}

void ChipLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    const auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.panel);
    g.fillRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f));
    g.setColour (box.hasKeyboardFocus (false) ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f), 1.0f);
    Path arrow;
    const float ax = (float) w - 14, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.textDim);
    g.fillPath (arrow);
}

Font ChipLookAndFeel::getComboBoxFont (ComboBox&) { return FontOptions (13.0f, Font::bold); }
Font ChipLookAndFeel::getTextButtonFont (TextButton&, int h) { return FontOptions (jmin (13.0f, (float) h * 0.55f), Font::bold); }
Font ChipLookAndFeel::getPopupMenuFont() { return FontOptions (14.0f); }
Font ChipLookAndFeel::getLabelFont (Label& l) { return l.getFont(); }
} // namespace sc
