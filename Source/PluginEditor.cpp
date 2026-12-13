#include "PluginEditor.h"

using namespace juce;

namespace sourui
{
static Font boldFont (float size) { return Font (FontOptions (size, Font::bold)); }

// Comic-style panel: offset ink shadow, fill, thick ink outline.
static void comicPanel (Graphics& g, Rectangle<float> r, Colour fill, float radius = 14.0f)
{
    g.setColour (ink);
    g.fillRoundedRectangle (r.translated (5, 5), radius);
    g.setColour (fill);
    g.fillRoundedRectangle (r, radius);
    g.setColour (ink);
    g.drawRoundedRectangle (r, radius, 3.0f);
}

static Path starPath (Point<float> c, float r)
{
    Path p;
    p.addStar (c, 5, r * 0.45f, r, 0.3f);
    return p;
}

LookAndFeel::LookAndFeel()
{
    setColour (Slider::textBoxTextColourId, ink);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (Slider::textBoxBackgroundColourId, Colours::transparentBlack);
    setColour (Label::textColourId, ink);
    setColour (ComboBox::backgroundColourId, ink);
    setColour (ComboBox::textColourId, yellow);
    setColour (ComboBox::arrowColourId, pink);
    setColour (PopupMenu::backgroundColourId, ink);
    setColour (PopupMenu::textColourId, yellow);
    setColour (PopupMenu::headerTextColourId, pink);
    setColour (PopupMenu::highlightedBackgroundColourId, hotPink);
    setColour (PopupMenu::highlightedTextColourId, yellowLite);
    setColour (TextButton::buttonColourId, pink);
    setColour (TextButton::textColourOffId, ink);
    setColour (TextButton::textColourOnId, ink);
    setColour (ToggleButton::textColourId, ink);
}

void LookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider&)
{
    const auto bounds = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (6);
    const float radius = jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);

    // outer arc track
    const float arcR = radius - 4;
    Path track;
    track.addCentredArc (c.x, c.y, arcR, arcR, 0, start, end, true);
    g.setColour (deepPink.withAlpha (0.25f));
    g.strokePath (track, PathStrokeType (7, PathStrokeType::curved, PathStrokeType::rounded));
    Path val;
    val.addCentredArc (c.x, c.y, arcR, arcR, 0, start, angle, true);
    g.setColour (hotPink);
    g.strokePath (val, PathStrokeType (7, PathStrokeType::curved, PathStrokeType::rounded));

    // knob body
    const float bodyR = radius - 13;
    g.setColour (ink);
    g.fillEllipse (c.x - bodyR + 3, c.y - bodyR + 4, bodyR * 2, bodyR * 2);
    g.setGradientFill (ColourGradient (yellowLite, c.x - bodyR, c.y - bodyR, yellow, c.x + bodyR, c.y + bodyR, false));
    g.fillEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2);
    g.setColour (ink);
    g.drawEllipse (c.x - bodyR, c.y - bodyR, bodyR * 2, bodyR * 2, 3);

    // pink pointer dot
    const Point<float> tip = c.getPointOnCircumference (bodyR - 9, angle);
    g.setColour (ink);
    g.drawLine (Line<float> (c, c.getPointOnCircumference (bodyR - 4, angle)), 3.5f);
    g.setColour (hotPink);
    g.fillEllipse (tip.x - 5, tip.y - 5, 10, 10);
    g.setColour (ink);
    g.drawEllipse (tip.x - 5, tip.y - 5, 10, 10, 1.5f);
}

void LookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (2).withTrimmedRight (3).withTrimmedBottom (3);
    if (down) r = r.translated (2, 2);
    g.setColour (ink);
    if (! down) g.fillRoundedRectangle (r.translated (3, 3), 9);
    g.setColour (over ? hotPink : pink);
    g.fillRoundedRectangle (r, 9);
    g.setColour (ink);
    g.drawRoundedRectangle (r, 9, 2.5f);
}

void LookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool over, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (8, 18);
    const bool on = b.getToggleState();
    g.setColour (ink);
    g.fillRoundedRectangle (r.translated (4, 4), 16);
    g.setColour (on ? Colour (0xff7ff6ff) : (over ? hotPink : pink));
    g.fillRoundedRectangle (r, 16);
    g.setColour (ink);
    g.drawRoundedRectangle (r, 16, 3);
    // snowflake-ish asterisk
    const auto c = Point<float> (r.getCentreX(), r.getY() + r.getHeight() * 0.38f);
    for (int i = 0; i < 3; ++i)
    {
        const float a = MathConstants<float>::pi * (float) i / 3.0f;
        g.drawLine (Line<float> (c.getPointOnCircumference (14, a), c.getPointOnCircumference (14, a + MathConstants<float>::pi)), 3);
    }
    g.setFont (boldFont (17));
    g.drawText (on ? "FROZEN" : "FREEZE", r.removeFromBottom (r.getHeight() * 0.38f), Justification::centred);
}

void LookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (1.5f);
    g.setColour (ink);
    g.fillRoundedRectangle (r, 9);
    g.setColour (pink);
    g.drawRoundedRectangle (r, 9, 2.5f);
    Path tri;
    const float cx = (float) w - 20, cy = (float) h * 0.5f;
    tri.addTriangle (cx - 7, cy - 4, cx + 7, cy - 4, cx, cy + 6);
    g.fillPath (tri);
}

Font LookAndFeel::getComboBoxFont (ComboBox&) { return boldFont (17); }
Font LookAndFeel::getPopupMenuFont() { return boldFont (15); }
void LookAndFeel::positionComboBoxText (ComboBox& box, Label& label)
{
    label.setBounds (12, 1, box.getWidth() - 40, box.getHeight() - 2);
    label.setFont (getComboBoxFont (box));
}

//==============================================================================
Cosmos::Cosmos (SourstringsProcessor& p) : proc (p)
{
    for (int i = 0; i < 140; ++i)
        stars.push_back ({ rnd.nextFloat() * 2 - 1, rnd.nextFloat() * 2 - 1, rnd.nextFloat() });
    startTimerHz (40);
}

void Cosmos::timerCallback()
{
    level = level * 0.7f + proc.outputLevel.load() * 0.3f;
    const float speed = 0.006f + level * 0.05f + weirdness * 0.012f;
    for (auto& s : stars)
    {
        s.z -= speed;
        if (s.z <= 0.02f) s = { rnd.nextFloat() * 2 - 1, rnd.nextFloat() * 2 - 1, 1.0f };
    }
    phase += 0.03f + weirdness * 0.08f;
    repaint();
}

void Cosmos::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat().reduced (2);
    Path clip;
    clip.addRoundedRectangle (r, 14);
    g.saveState();
    g.reduceClipRegion (clip);
    g.setGradientFill (ColourGradient (Colour (0xff3a0a3a), r.getCentreX(), r.getCentreY(), ink, r.getX(), r.getY(), true));
    g.fillRect (r);

    const auto c = r.getCentre();
    const float span = r.getWidth() * 0.5f;
    for (auto& s : stars)
    {
        const float px = c.x + s.x / s.z * span * 0.35f, py = c.y + s.y / s.z * span * 0.35f;
        const float sz = (1.0f - s.z) * 4.0f + 0.5f;
        g.setColour ((((int) (s.x * 100)) & 1) ? yellow.withAlpha (1.0f - s.z * 0.7f) : pink.withAlpha (1.0f - s.z * 0.7f));
        g.fillEllipse (px - sz * 0.5f, py - sz * 0.5f, sz, sz);
    }

    // lasers at higher weirdness
    if (weirdness > 0.45f)
    {
        const int count = (int) ((weirdness - 0.4f) * 10);
        for (int i = 0; i < count; ++i)
        {
            const float a = phase * (0.7f + (float) i * 0.31f) + (float) i * 1.7f;
            g.setColour ((i & 1 ? hotPink : yellow).withAlpha (0.35f + level * 0.6f));
            g.drawLine (Line<float> (c, c.getPointOnCircumference (span * 1.5f, a)), 1.5f + level * 3);
        }
    }

    // wobbly sour planet
    const float pr = r.getHeight() * (0.17f + level * 0.12f);
    Path planet;
    for (int i = 0; i <= 64; ++i)
    {
        const float a = MathConstants<float>::twoPi * (float) i / 64.0f;
        const float wob = 1.0f + (0.03f + weirdness * 0.12f + level * 0.2f) * std::sin (a * (3.0f + std::floor (weirdness * 6)) + phase * 2);
        const auto pt = c.getPointOnCircumference (pr * wob, a);
        if (i == 0) planet.startNewSubPath (pt); else planet.lineTo (pt);
    }
    planet.closeSubPath();
    g.setGradientFill (ColourGradient (yellowLite, c.x - pr * 0.5f, c.y - pr * 0.5f, hotPink, c.x + pr, c.y + pr, true));
    g.fillPath (planet);
    g.setColour (ink);
    g.strokePath (planet, PathStrokeType (2.5f));

    // ring
    g.setColour (pink);
    const float tilt = 0.32f + 0.1f * std::sin (phase * 0.3f);
    g.drawEllipse (c.x - pr * 1.8f, c.y - pr * 1.8f * tilt, pr * 3.6f, pr * 3.6f * tilt, 3);
    g.restoreState();

    g.setColour (ink);
    g.drawRoundedRectangle (r, 14, 3);
}

//==============================================================================
Knob::Knob (AudioProcessorValueTreeState& state, const String& id, const String& text)
{
    slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (Slider::TextBoxBelow, false, 80, 18);
    slider.setRotaryParameters (MathConstants<float>::pi * 1.2f, MathConstants<float>::pi * 2.8f, true);
    addAndMakeVisible (slider);
    label.setText (text, dontSendNotification);
    label.setJustificationType (Justification::centred);
    label.setFont (boldFont (16));
    addAndMakeVisible (label);
    att = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (state, id, slider);
}

void Knob::resized()
{
    auto r = getLocalBounds();
    label.setBounds (r.removeFromTop (20));
    slider.setBounds (r);
}
} // namespace sourui

//==============================================================================
SourstringsEditor::SourstringsEditor (SourstringsProcessor& p)
    : AudioProcessorEditor (&p), proc (p), cosmos (p)
{
    setLookAndFeel (&lnf);

    for (int i = 0; i < sour::kNumEffects; ++i)
    {
        if (i % sour::kNumArchetypes == 0)
            effectBox.addSectionHeading (String ("--- ") + sour::tierName (i / sour::kNumArchetypes) + " ---");
        effectBox.addItem (SourstringsProcessor::effectDisplayName (i), i + 1);
    }
    addAndMakeVisible (effectBox);
    effectAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "effect", effectBox);

    for (auto* b : { &prevBtn, &nextBtn, &randBtn })
        addAndMakeVisible (b);
    prevBtn.onClick = [this] { stepEffect (-1); };
    nextBtn.onClick = [this] { stepEffect (1); };
    randBtn.onClick = [this] { setEffect (rnd.nextInt (sour::kNumEffects)); };

    addAndMakeVisible (freezeBtn);
    freezeAtt = std::make_unique<AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "freeze", freezeBtn);

    const std::pair<const char*, const char*> defs[] = {
        { "weird", "WEIRD" }, { "rate", "RATE" }, { "depth", "DEPTH" }, { "space", "SPACE" }, { "feedback", "FEEDBACK" }, { "drive", "DRIVE" },
        { "pitch", "PITCH" }, { "chaos", "CHAOS" }, { "tone", "TONE" }, { "mix", "MIX" }, { "output", "OUTPUT" } };
    for (auto& d : defs)
        addAndMakeVisible (knobs.add (new sourui::Knob (proc.apvts, d.first, d.second)));

    addAndMakeVisible (cosmos);
    setSize (960, 640);
    startTimerHz (20);
}

SourstringsEditor::~SourstringsEditor() { setLookAndFeel (nullptr); }

int SourstringsEditor::currentEffect() const
{
    return jlimit (0, sour::kNumEffects - 1, (int) proc.apvts.getRawParameterValue ("effect")->load());
}

void SourstringsEditor::setEffect (int index)
{
    auto* param = proc.apvts.getParameter ("effect");
    param->beginChangeGesture();
    param->setValueNotifyingHost (param->convertTo0to1 ((float) ((index + sour::kNumEffects) % sour::kNumEffects)));
    param->endChangeGesture();
}

void SourstringsEditor::stepEffect (int delta) { setEffect (currentEffect() + delta); }

void SourstringsEditor::timerCallback()
{
    const int e = currentEffect();
    if (e != shownEffect)
    {
        shownEffect = e;
        cosmos.setWeirdness ((float) e / (float) (sour::kNumEffects - 1));
        repaint (displayArea.expanded (10));
    }
}

void SourstringsEditor::paint (Graphics& g)
{
    using namespace sourui;
    const auto bounds = getLocalBounds().toFloat();
    g.setGradientFill (ColourGradient (yellowLite, 0, 0, yellow, 0, bounds.getHeight(), false));
    g.fillAll();

    // halftone dots + scattered pink stars
    g.setColour (Colour (0x22ff3ea5));
    for (int y = 0; y < getHeight(); y += 18)
        for (int x = (y / 18) % 2 * 9; x < getWidth(); x += 18)
            g.fillEllipse ((float) x, (float) y, 4, 4);
    Random starRnd (1234);
    for (int i = 0; i < 26; ++i)
    {
        const Point<float> c (starRnd.nextFloat() * bounds.getWidth(), starRnd.nextFloat() * 90.0f + (i % 2) * 520.0f);
        g.setColour (i % 3 ? pink.withAlpha (0.55f) : hotPink);
        g.fillPath (starPath (c, 4.0f + starRnd.nextFloat() * 9.0f));
    }

    // logo
    auto header = Rectangle<float> (24, 14, 620, 80);
    g.setFont (boldFont (66));
    for (int i = 6; i >= 1; --i)
    {
        g.setColour (ink);
        g.drawText ("SOURSTRINGS", header.translated ((float) i, (float) i), Justification::centredLeft);
    }
    g.setColour (hotPink);
    g.drawText ("SOURSTRINGS", header, Justification::centredLeft);
    g.setFont (boldFont (15));
    g.setColour (deepPink);
    g.drawText ("COSMIC ACID GUITAR MANGLER  //  108 FX", Rectangle<float> (28, 86, 600, 20), Justification::centredLeft);

    // effect display
    comicPanel (g, displayArea.toFloat(), pink);
    auto lcd = displayArea.toFloat().reduced (14).withTrimmedBottom (52);
    g.setColour (ink);
    g.fillRoundedRectangle (lcd, 10);

    const int e = currentEffect();
    const int tier = e / sour::kNumArchetypes;
    auto inner = lcd.reduced (14, 10);
    auto top = inner.removeFromTop (26);
    g.setFont (boldFont (18));
    g.setColour (pink);
    g.drawText ("FX " + String (e + 1).paddedLeft ('0', 3) + " / " + String (sour::kNumEffects), top, Justification::centredLeft);

    const Colour tierCols[] = { Colour (0xff7ff6ff), Colour (0xffb98bff), Colour (0xff9dff3a), hotPink };
    auto badge = top.removeFromRight (120);
    g.setColour (tierCols[tier]);
    g.fillRoundedRectangle (badge, 8);
    g.setColour (ink);
    g.drawText (sour::tierName (tier), badge, Justification::centred);

    g.setFont (boldFont (40));
    g.setColour (yellow);
    g.drawFittedText (String (sour::effectBaseName (e)).toUpperCase(), inner.removeFromTop (54).toNearestInt(), Justification::centredLeft, 1);

    // weirdness meter: 108 segments, yellow -> pink
    auto meter = inner.removeFromBottom (24);
    g.setFont (boldFont (12));
    g.setColour (yellowLite.withAlpha (0.7f));
    g.drawText ("WEIRDNESS", meter.removeFromLeft (78), Justification::centredLeft);
    const float segW = meter.getWidth() / (float) sour::kNumEffects;
    for (int i = 0; i < sour::kNumEffects; ++i)
    {
        const auto seg = Rectangle<float> (meter.getX() + segW * (float) i, meter.getY() + 3, segW - 1, meter.getHeight() - 6);
        const Colour col = yellow.interpolatedWith (hotPink, (float) i / (float) (sour::kNumEffects - 1));
        g.setColour (i <= e ? col : col.withAlpha (0.15f));
        g.fillRect (seg);
    }

    // knob deck
    auto deck = Rectangle<float> (20, 330, (float) getWidth() - 45, (float) getHeight() - 355);
    sourui::comicPanel (g, deck, yellowLite, 18);
}

void SourstringsEditor::resized()
{
    displayArea = { 20, 112, 600, 200 };
    cosmos.setBounds (640, 18, 295, 294);

    auto row = displayArea.reduced (14).removeFromBottom (40);
    prevBtn.setBounds (row.removeFromLeft (48));
    row.removeFromLeft (6);
    nextBtn.setBounds (row.removeFromLeft (48));
    row.removeFromLeft (8);
    randBtn.setBounds (row.removeFromRight (100));
    row.removeFromRight (8);
    effectBox.setBounds (row.reduced (0, 2));

    auto deck = Rectangle<int> (30, 340, getWidth() - 65, getHeight() - 375);
    const int cols = 6, cellW = deck.getWidth() / cols, cellH = deck.getHeight() / 2;
    for (int i = 0; i < 12; ++i)
    {
        auto cell = Rectangle<int> (deck.getX() + (i % cols) * cellW, deck.getY() + (i / cols) * cellH, cellW, cellH).reduced (6, 2);
        if (i < knobs.size()) knobs[i]->setBounds (cell);
        else freezeBtn.setBounds (cell.reduced (4, 6));
    }
}
