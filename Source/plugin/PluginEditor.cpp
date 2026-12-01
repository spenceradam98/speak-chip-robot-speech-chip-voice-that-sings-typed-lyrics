#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace sc
{
namespace
{
String sourceName (Source s)
{
    switch (s)
    {
        case Source::User: return "your dictionary";
        case Source::Dictionary: return "built-in dictionary";
        case Source::Explicit: return "typed phonemes";
        case Source::Rules: default: return "spelling rules (a guess)";
    }
}
String sylText (const Syllable& s)
{
    String t;
    for (auto p : s.onset) t << phInfo (p).name << " ";
    t << "[" << phInfo (s.nucleus).name << "]";
    for (auto p : s.coda) t << " " << phInfo (p).name;
    return s.melisma ? String ("+ ") + phInfo (s.nucleus).name : t;
}
} // namespace

// ---------------------------------------------------------------- display
void ChipDisplay::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.lcdBg);
    g.fillRoundedRectangle (r, t.corner);
    g.setColour (t.lcdDim);
    for (float y = r.getY() + 2; y < r.getBottom(); y += 3) g.fillRect (r.getX() + 4, y, r.getWidth() - 8, 0.6f);
    g.setColour (t.panelEdge);
    g.drawRoundedRectangle (r.reduced (0.5f), t.corner, 1.5f);

    auto lyr = proc.lyric();
    auto& e = proc.getEngine();
    const int sing = e.singing.load(), next = e.nextSyllable.load();
    r = r.reduced (14, 8);
    String big = "- - -", small, nextText;
    if (lyr && ! lyr->syllables.empty())
    {
        const int n = (int) lyr->syllables.size();
        if (isPositiveAndBelow (sing, n))
        {
            const auto& s = lyr->syllables[(size_t) sing];
            const auto& w = lyr->words[(size_t) s.word];
            big = String (w.text).toUpperCase();
            small = "syllable " + String (sing - w.firstSyllable + 1) + "/" + String (w.numSyllables) + "   " + sylText (s);
        }
        if (isPositiveAndBelow (next, n))
            nextText = "NEXT: " + String (lyr->words[(size_t) lyr->syllables[(size_t) next].word].text).toUpperCase()
                       + "  (line " + String (lyr->syllables[(size_t) next].line + 1) + ")";
    }
    else small = "type some lyrics";
    g.setColour (t.lcdText);
    g.setFont (FontOptions (Font::getDefaultMonospacedFontName(), 38.0f, Font::bold));
    g.drawFittedText (big, r.removeFromTop (46).toNearestInt(), Justification::centredLeft, 1);
    g.setFont (FontOptions (Font::getDefaultMonospacedFontName(), 14.0f, Font::plain));
    g.drawText (small, r.removeFromTop (20), Justification::centredLeft);
    g.setColour (t.lcdText.withAlpha (0.6f));
    g.drawText (nextText, r.removeFromTop (20), Justification::centredLeft);

    // level meter
    const float lvl = jlimit (0.0f, 1.0f, e.outLevel.load());
    auto m = getLocalBounds().toFloat().reduced (14, 10).removeFromRight (10);
    g.setColour (t.lcdDim);
    g.fillRect (m);
    g.setColour (t.lcdText);
    g.fillRect (m.removeFromBottom (m.getHeight() * std::sqrt (lvl)));
}

// ---------------------------------------------------------------- word strip
std::vector<WordStrip::Chip> WordStrip::layout (const Lyric& l) const
{
    std::vector<Chip> out;
    Font f (FontOptions (13.0f, Font::bold));
    float x = 6, y = 6;
    const float h = 22, gap = 5;
    int line = 0;
    for (int i = 0; i < (int) l.words.size(); ++i)
    {
        const auto& w = l.words[(size_t) i];
        if (w.line != line) { line = w.line; x = 6; y += h + gap + 4; }
        const float wd = GlyphArrangement::getStringWidth (f, String (w.text)) + 16;
        if (x + wd > (float) getWidth() - 6) { x = 6; y += h + gap; }
        out.push_back ({ { x, y, wd, h }, i });
        x += wd + gap;
    }
    return out;
}

void WordStrip::paint (Graphics& g)
{
    const auto& t = owner.theme();
    g.setColour (t.panel);
    g.fillRoundedRectangle (getLocalBounds().toFloat(), t.corner);
    g.setColour (t.panelEdge);
    g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), t.corner, 1.0f);
    auto lyr = proc.lyric();
    if (! lyr) return;
    const int sing = proc.getEngine().singing.load();
    const int singWord = isPositiveAndBelow (sing, (int) lyr->syllables.size()) ? lyr->syllables[(size_t) sing].word : -1;
    g.setFont (FontOptions (13.0f, Font::bold));
    for (const auto& c : layout (*lyr))
    {
        const auto& w = lyr->words[(size_t) c.word];
        if (c.r.getBottom() > (float) getHeight()) break;
        auto fill = w.source == Source::User || w.source == Source::Explicit ? t.srcUser : w.source == Source::Rules ? t.srcRules : t.srcDict;
        if (c.word == singWord) fill = t.accent;
        g.setColour (fill);
        g.fillRoundedRectangle (c.r, 5);
        g.setColour (c.word == owner.selectedWord() ? t.accent2 : t.panelEdge.withAlpha (0.6f));
        g.drawRoundedRectangle (c.r, 5, c.word == owner.selectedWord() ? 2.0f : 1.0f);
        // syllable ticks
        if (w.numSyllables > 1)
        {
            g.setColour ((c.word == singWord ? t.panel : t.text).withAlpha (0.5f));
            for (int k = 0; k < w.numSyllables; ++k)
                g.fillEllipse (c.r.getX() + 4 + (float) k * 5, c.r.getBottom() - 5, 3, 3);
        }
        g.setColour (c.word == singWord ? t.panel : t.text);
        g.drawText (String (w.text), c.r.withTrimmedBottom (2), Justification::centred);
    }
}

void WordStrip::mouseDown (const MouseEvent& e)
{
    auto lyr = proc.lyric();
    if (! lyr) return;
    for (const auto& c : layout (*lyr))
        if (c.r.contains (e.position)) { owner.selectWord (c.word); return; }
}

void WordStrip::mouseMove (const MouseEvent& e)
{
    auto lyr = proc.lyric();
    String tip;
    if (lyr)
        for (const auto& c : layout (*lyr))
            if (c.r.contains (e.position))
            {
                const auto& w = lyr->words[(size_t) c.word];
                tip = String (w.text) + ": " + String (phonemesToString (w.phonemes)) + " (" + sourceName (w.source) + "). Click to edit.";
            }
    setTooltip (tip);
}

// ---------------------------------------------------------------- content
SpeakChipContent::SpeakChipContent (SpeakChipProcessor& p)
    : proc (p), display (p, *this), strip (p, *this),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    setSize (W, H);

    // header
    for (auto* b : { &prevPreset, &nextPreset, &savePreset }) addAndMakeVisible (b);
    addAndMakeVisible (presetBox);
    presetBox.onChange = [this] {
        const int id = presetBox.getSelectedId();
        const int nf = (int) factoryPresets().size();
        if (id >= 1 && id <= nf) proc.loadFactoryPreset (id - 1);
        else if (id > nf) { auto u = proc.userPresets(); if (isPositiveAndBelow (id - nf - 1, u.size())) proc.loadUserPreset (u[id - nf - 1]); }
    };
    prevPreset.onClick = [this] { proc.stepPreset (-1); refreshPresetBox(); };
    nextPreset.onClick = [this] { proc.stepPreset (1); refreshPresetBox(); };
    savePreset.onClick = [this] {
        auto* w = new AlertWindow ("Save preset", "Name for this sound:", MessageBoxIconType::NoIcon, this);
        w->addTextEditor ("name", proc.getPresetName());
        w->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
        w->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
        w->enterModalState (true, ModalCallbackFunction::create ([this, w] (int r) {
            if (r == 1) proc.saveUserPreset (w->getTextEditorContents ("name"));
            refreshPresetBox();
        }), true);
    };
    savePreset.setTooltip ("Save the current sound as a preset (lyrics are not part of presets)");
    addAndMakeVisible (themeBox);
    for (int i = 0; i < (int) themes().size(); ++i) themeBox.addItem (themes()[(size_t) i].name, i + 1);
    themeBox.onChange = [this] { setTheme (themeBox.getSelectedId() - 1); };
    addAndMakeVisible (scaleBox);
    int sid = 1;
    for (float s : { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f }) scaleBox.addItem (String (roundToInt (s * 100)) + "%", sid++);
    scaleBox.onChange = [this] {
        const float s[] = { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f };
        const int i = scaleBox.getSelectedId() - 1;
        if (isPositiveAndBelow (i, 5) && onScale) onScale (s[i]);
    };

    // lyrics
    addAndMakeVisible (lyrics);
    lyrics.setMultiLine (true, true);
    lyrics.setReturnKeyStartsNewLine (true);
    lyrics.setScrollbarsShown (true);
    lyrics.setFont (FontOptions (Font::getDefaultMonospacedFontName(), 16.0f, Font::bold));
    lyrics.setText (proc.getLyrics(), false);
    lyrics.addListener (this);
    lyrics.setTooltip ("Type the words. Each note sings the next syllable. {HH EH . L OW} spells phonemes out, + holds the last vowel for another note.");
    addAndMakeVisible (demoBox);
    demoBox.setTextWhenNothingSelected ("Demo lyrics...");
    for (int i = 0; i < (int) demoLyrics().size(); ++i) demoBox.addItem (demoLyrics()[(size_t) i].name, i + 1);
    demoBox.onChange = [this] {
        const int i = demoBox.getSelectedId() - 1;
        if (! isPositiveAndBelow (i, (int) demoLyrics().size())) return;
        lyrics.setText (demoLyrics()[(size_t) i].text, false);
        proc.setLyrics (lyrics.getText());
        proc.getEngine().requestRestart();
        demoBox.setSelectedId (0, dontSendNotification);
    };
    for (auto* b : { &restartBtn, &backBtn, &lineBtn }) addAndMakeVisible (b);
    restartBtn.onClick = [this] { proc.getEngine().requestRestart(); };
    backBtn.onClick = [this] { proc.getEngine().requestStep (-1); };
    lineBtn.onClick = [this] { proc.getEngine().requestNextLine(); };
    restartBtn.setTooltip ("Back to the first word (or play C0, MIDI note 12)");
    backBtn.setTooltip ("Step back one syllable (or play D0, MIDI note 14)");
    lineBtn.setTooltip ("Jump to the next line (or play E0, MIDI note 16)");
    addAndMakeVisible (display);
    addAndMakeVisible (strip);

    // phoneme editor
    for (auto* l : { &wordLabel, &sourceLabel, &helpLabel }) addAndMakeVisible (l);
    wordLabel.setFont (FontOptions (16.0f, Font::bold));
    sourceLabel.setFont (FontOptions (12.0f));
    helpLabel.setFont (FontOptions (11.5f));
    helpLabel.setText ("Click a word above, then type or click phonemes. SET saves the word to your dictionary (every session); RESET goes back to the built-in one.", dontSendNotification);
    addAndMakeVisible (phonemes);
    phonemes.setFont (FontOptions (Font::getDefaultMonospacedFontName(), 15.0f, Font::bold));
    phonemes.addListener (this);
    for (auto* b : { &setBtn, &resetBtn }) addAndMakeVisible (b);
    setBtn.onClick = [this] { applyPhonemes(); };
    resetBtn.onClick = [this] { if (selKey.isNotEmpty()) { proc.resetWord (selKey); selectWord (selWord); } };
    for (int i = 0; i < NumPh; ++i)
    {
        auto* b = palette.add (new TextButton (phInfo ((Ph) i).name));
        b->setTooltip (String ("Add ") + phInfo ((Ph) i).name);
        b->onClick = [this, i] {
            auto txt = phonemes.getText().trimEnd();
            phonemes.setText ((txt.isEmpty() ? String() : txt + " ") + phInfo ((Ph) i).name, false);
        };
        addAndMakeVisible (b);
    }

    // parameters, in groups
    groups = {
        { "VOICE", { Mode, ChipClock, ChipPitch, Formant, Buzz, Breath } },
        { "PLAY", { Voices, Glide, GlideMode, BendRange, Consonants, FitNotes } },
        { "MOTION", { VibRate, VibDepth, VibDelay, Attack, Release, VelSens } },
        { "OUTPUT", { Tone, Output, LoopLyrics, RestartPlay } },
    };
    const auto* defs = paramDefs();
    for (auto& grp : groups)
        for (int pi : grp.second)
        {
            auto c = std::make_unique<Ctl>();
            c->param = pi;
            const auto& d = defs[pi];
            if (d.kind == Kind::Bool)
            {
                c->toggle = std::make_unique<ToggleButton> (d.name);
                addAndMakeVisible (*c->toggle);
                c->ba = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, d.id, *c->toggle);
            }
            else if (d.kind == Kind::Choice)
            {
                c->combo = std::make_unique<ComboBox>();
                c->combo->addItemList (StringArray::fromTokens (d.choices, "|", ""), 1);
                addAndMakeVisible (*c->combo);
                c->ca = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, d.id, *c->combo);
            }
            else
            {
                c->slider = std::make_unique<Slider> (Slider::RotaryHorizontalVerticalDrag, Slider::TextBoxBelow);
                c->slider->setTextBoxStyle (Slider::TextBoxBelow, false, 74, 15);
                c->slider->setPopupDisplayEnabled (false, false, nullptr);
                addAndMakeVisible (*c->slider);
                c->sa = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, d.id, *c->slider);
            }
            if (d.kind != Kind::Bool)
            {
                c->label = std::make_unique<Label> (String(), String (d.name).toUpperCase());
                c->label->setFont (FontOptions (11.0f, Font::bold));
                c->label->setJustificationType (Justification::centred);
                addAndMakeVisible (*c->label);
            }
            ctls.push_back (std::move (c));
        }

    addAndMakeVisible (keyboard);
    keyboard.setAvailableRange (12, 108);
    keyboard.setLowestVisibleKey (12);
    keyboard.setKeyWidth (16.0f);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setWantsKeyboardFocus (false);

    themeBox.setSelectedId (proc.themeIndex + 1, dontSendNotification);
    const float scales[] = { 0.75f, 0.9f, 1.0f, 1.25f, 1.5f };
    for (int i = 0; i < 5; ++i) if (std::abs (scales[i] - proc.uiScale) < 0.01f) scaleBox.setSelectedId (i + 1, dontSendNotification);
    setTheme (proc.themeIndex);
    refreshPresetBox();
    resized();
    startTimerHz (30);
}

SpeakChipContent::~SpeakChipContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void SpeakChipContent::setTheme (int index)
{
    index = jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (themes()[(size_t) index]);
    const auto& t = lnf.theme();
    for (auto* l : { &wordLabel, &sourceLabel, &helpLabel }) l->setColour (Label::textColourId, t.text);
    sourceLabel.setColour (Label::textColourId, t.textDim);
    helpLabel.setColour (Label::textColourId, t.textDim);
    keyboard.setColour (MidiKeyboardComponent::whiteNoteColourId, t.panel.withAlpha (1.0f));
    keyboard.setColour (MidiKeyboardComponent::blackNoteColourId, t.knobRim);
    keyboard.setColour (MidiKeyboardComponent::keySeparatorLineColourId, t.panelEdge);
    keyboard.setColour (MidiKeyboardComponent::textLabelColourId, t.textDim);
    for (auto* b : palette) b->setColour (TextButton::textColourOffId, t.text);
    backdrop = {};
    sendLookAndFeelChange();
    lyrics.applyColourToAllText (t.lcdText);
    phonemes.applyColourToAllText (t.lcdText);
    repaint();
}

void SpeakChipContent::refreshPresetBox()
{
    presetBox.clear (dontSendNotification);
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i) presetBox.addItem (f[(size_t) i].name, i + 1);
    const auto users = proc.userPresets();
    if (! users.isEmpty())
    {
        presetBox.addSeparator();
        for (int i = 0; i < users.size(); ++i) presetBox.addItem (users[i].getFileNameWithoutExtension(), (int) f.size() + i + 1);
    }
    presetBox.setText (proc.getPresetName(), dontSendNotification);
}

void SpeakChipContent::selectWord (int wordIndex)
{
    auto lyr = proc.lyric();
    selWord = wordIndex;
    if (! lyr || ! isPositiveAndBelow (wordIndex, (int) lyr->words.size()))
    {
        selWord = -1; selKey = {};
        wordLabel.setText ("No word selected", dontSendNotification);
        sourceLabel.setText ({}, dontSendNotification);
        phonemes.setText ({}, false);
        strip.repaint();
        return;
    }
    const auto& w = lyr->words[(size_t) wordIndex];
    selKey = w.key;
    wordLabel.setText (String (w.text).toUpperCase(), dontSendNotification);
    sourceLabel.setText ("from the " + sourceName (w.source), dontSendNotification);
    phonemes.setText (phonemesToString (w.phonemes), false);
    const bool editable = w.source != Source::Explicit && selKey.isNotEmpty();
    setBtn.setEnabled (editable);
    resetBtn.setEnabled (editable && w.source == Source::User);
    strip.repaint();
}

void SpeakChipContent::applyPhonemes()
{
    if (selKey.isEmpty()) return;
    if (proc.setWordPhonemes (selKey, phonemes.getText()))
    {
        lastLyricVersion = -1;
        selectWord (selWord);
    }
    else sourceLabel.setText ("Unknown phoneme: use the buttons below", dontSendNotification);
}

void SpeakChipContent::textEditorTextChanged (TextEditor& ed)
{
    if (&ed == &lyrics) { lyricDirty = true; typingTicks = 0; }
}

void SpeakChipContent::textEditorReturnKeyPressed (TextEditor& ed)
{
    if (&ed == &phonemes) applyPhonemes();
}

void SpeakChipContent::timerCallback()
{
    // re-parse the lyric shortly after typing stops
    if (lyricDirty && ++typingTicks > 6)
    {
        lyricDirty = false;
        proc.setLyrics (lyrics.getText());
    }
    if (proc.lyricVersion() != lastLyricVersion)
    {
        lastLyricVersion = proc.lyricVersion();
        if (! lyrics.hasKeyboardFocus (true) && lyrics.getText() != proc.getLyrics()) lyrics.setText (proc.getLyrics(), false);
        if (selWord >= 0) selectWord (selWord);
        strip.repaint();
    }
    if (presetBox.getText() != proc.getPresetName()) presetBox.setText (proc.getPresetName(), dontSendNotification);
    display.repaint();
    strip.repaint();
}

void SpeakChipContent::paint (Graphics& g)
{
    if (backdrop.isNull())
    {
        backdrop = Image (Image::RGB, W, H, true);
        Graphics bg (backdrop);
        lnf.paintBackdrop (bg, W, H);
    }
    g.drawImageAt (backdrop, 0, 0);
    const auto& t = lnf.theme();

    // title: whichever theme colour stands out most from the background
    const float bgB = t.bgTop.getPerceivedBrightness();
    Colour titleColour = t.panel.withAlpha (1.0f);
    for (auto c : { t.text, t.accent, Colours::white })
        if (std::abs (c.getPerceivedBrightness() - bgB) > std::abs (titleColour.getPerceivedBrightness() - bgB) + 0.05f) titleColour = c;
    g.setColour (titleColour);
    g.setFont (FontOptions (Font::getDefaultMonospacedFontName(), 28.0f, Font::bold));
    g.drawText ("SPEAK CHIP", 18, 8, 240, 36, Justification::centredLeft);
    g.setColour (titleColour.withAlpha (0.75f));
    g.setFont (FontOptions (12.0f, Font::bold));
    g.drawText ("ROBOT VOICE SYNTH", 210, 8, 180, 36, Justification::centredLeft);

    // panels
    auto panel = [&] (Rectangle<int> r, const String& title) {
        g.setColour (t.panel);
        g.fillRoundedRectangle (r.toFloat(), t.corner);
        g.setColour (t.panelEdge);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), t.corner, 1.0f);
        if (title.isNotEmpty())
        {
            g.setColour (t.textDim);
            g.setFont (FontOptions (11.0f, Font::bold));
            g.drawText (title, r.reduced (10, 4).removeFromTop (14), Justification::centredLeft);
        }
    };
    panel ({ 12, 58, 512, 228 }, "LYRICS");
    panel ({ 12, 432, 512, 120 }, "PHONEME EDITOR");
    for (size_t i = 0; i < groupBounds.size(); ++i) panel (groupBounds[i], groups[i].first);
}

void SpeakChipContent::layoutKnobs (Rectangle<int> area)
{
    groupBounds.clear();
    const int rowH = (area.getHeight() - 3 * 6) / 4;
    size_t ci = 0;
    for (auto& grp : groups)
    {
        auto row = area.removeFromTop (rowH);
        area.removeFromTop (6);
        groupBounds.push_back (row);
        row = row.reduced (6, 4);
        row.removeFromTop (14);
        const int cw = row.getWidth() / 6;
        for (size_t k = 0; k < grp.second.size(); ++k, ++ci)
        {
            auto& c = *ctls[ci];
            auto cell = row.removeFromLeft (cw).reduced (2, 0);
            if (c.toggle) { c.toggle->setBounds (cell.withSizeKeepingCentre (cell.getWidth() + 40, 24).withX (cell.getX())); if (grp.first == "OUTPUT") row.removeFromLeft (cw / 2); continue; }
            c.label->setBounds (cell.removeFromTop (14));
            if (c.combo) c.combo->setBounds (cell.withSizeKeepingCentre (cell.getWidth() - 4, 24));
            else c.slider->setBounds (cell);
        }
    }
}

void SpeakChipContent::resized()
{
    // header
    presetBox.setBounds (430, 14, 200, 26);
    prevPreset.setBounds (400, 14, 26, 26);
    nextPreset.setBounds (634, 14, 26, 26);
    savePreset.setBounds (666, 14, 56, 26);
    themeBox.setBounds (836, 14, 120, 26);
    scaleBox.setBounds (962, 14, 66, 26);

    // lyrics panel
    lyrics.setBounds (22, 76, 300, 168);
    display.setBounds (332, 76, 182, 110);
    demoBox.setBounds (332, 192, 182, 24);
    restartBtn.setBounds (332, 220, 58, 24);
    backBtn.setBounds (394, 220, 52, 24);
    lineBtn.setBounds (450, 220, 64, 24);
    // the display wants to be wide: put it across the top right instead
    display.setBounds (536, 58, 492, 112);
    demoBox.setBounds (332, 76, 182, 26);
    restartBtn.setBounds (332, 108, 182, 26);
    backBtn.setBounds (332, 140, 182, 26);
    lineBtn.setBounds (332, 172, 182, 26);
    lyrics.setBounds (22, 76, 300, 200);
    strip.setBounds (12, 292, 512, 134);

    // phoneme editor
    wordLabel.setBounds (20, 450, 150, 22);
    sourceLabel.setBounds (20, 472, 150, 18);
    phonemes.setBounds (172, 450, 222, 28);
    setBtn.setBounds (398, 450, 56, 28);
    resetBtn.setBounds (458, 450, 58, 28);
    helpLabel.setBounds (332, 204, 186, 70);
    const int pw = 494 / 13;
    for (int i = 0; i < palette.size(); ++i)
        palette[i]->setBounds (20 + (i % 13) * pw, 488 + (i / 13) * 20, pw - 2, 18);

    layoutKnobs ({ 536, 176, 492, 376 });
    keyboard.setBounds (12, 562, W - 24, H - 562 - 12);
    keyboard.setKeyWidth ((float) (W - 24) / 57.0f);   // C0..C8: 8 octaves of white keys plus the top C
}

// ---------------------------------------------------------------- editor
SpeakChipEditor::SpeakChipEditor (SpeakChipProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    content.onScale = [this] (float s) { applyScale (s); };
    applyScale (proc.uiScale);
}

void SpeakChipEditor::applyScale (float s)
{
    proc.uiScale = s;
    content.setTransform (AffineTransform::scale (s));
    setSize (roundToInt (SpeakChipContent::W * s), roundToInt (SpeakChipContent::H * s));
}

void SpeakChipEditor::resized() { content.setBounds (0, 0, SpeakChipContent::W, SpeakChipContent::H); }
} // namespace sc
