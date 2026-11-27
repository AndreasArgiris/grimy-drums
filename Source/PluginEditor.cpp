#include "PluginEditor.h"

using namespace grimy;

namespace
{
juce::Font uiFont (float h, bool bold = false)   // system font, safe for Greek text
{
    return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
}
}

// =============================================================================
//  ParamCell
// =============================================================================
ParamCell::ParamCell (GrimyDrumsProcessor& p, int idx, bool big)
    : def (paramDefs()[idx]), isBig (big)
{
    auto& apvts = p.apvts;
    if (def.type == PType::Float)
    {
        slider.getProperties().set ("small", ! big);
        slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.22f, juce::MathConstants<float>::pi * 2.78f, true);
        sAtt = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (apvts, def.id, slider);
        slider.setDoubleClickReturnValue (true, def.def);
        slider.setMouseDragSensitivity (big ? 260 : 200);
        slider.setTooltip (juce::String (def.name) + "  (double-click = default)");
        slider.onValueChange = [this] { repaint(); };
        addAndMakeVisible (slider);
    }
    else if (def.type == PType::Choice)
    {
        combo.getProperties().set ("small", true);
        combo.addItemList (juce::StringArray::fromTokens (def.choices, "|", ""), 1);
        cAtt = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (apvts, def.id, combo);
        addAndMakeVisible (combo);
    }
    else
    {
        if (juce::String (def.id) == "bypass") toggle.getProperties().set ("invert", true);
        bAtt = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (apvts, def.id, toggle);
        toggle.setTooltip (def.name);
        addAndMakeVisible (toggle);
    }
}

void ParamCell::resized()
{
    auto r = getLocalBounds();
    if (def.type == PType::Float)
    {
        const int top = isBig ? 26 : 16, bottom = isBig ? 30 : 18;
        slider.setBounds (r.withTrimmedTop (top).withTrimmedBottom (bottom));
    }
    else if (def.type == PType::Choice)
        combo.setBounds (r.withSizeKeepingCentre (juce::jmin (r.getWidth() - 10, 96), 26).translated (0, 4));
    else if (juce::String (def.id) == "swingOn" || juce::String (def.id) == "glueOn" || juce::String (def.id) == "bypass")
        toggle.setBounds (r);
    else
        toggle.setBounds (r.withSizeKeepingCentre (70, 30).translated (0, 4));
}

void ParamCell::paint (juce::Graphics& g)
{
    if (def.type != PType::Float)
    {
        const juce::String id (def.id);
        if (id == "swingOn" || id == "glueOn" || id == "bypass") return;
        g.setFont (grimyFont (13.5f));
        g.setColour (col::pink);
        g.drawFittedText (def.shortName, getLocalBounds().removeFromTop (18).translated (0, 8), juce::Justification::centred, 1);
        return;
    }

    auto r = getLocalBounds().toFloat();
    if (isBig)
    {
        drawGlowText (g, def.shortName, grimyFont (24.0f), r.removeFromTop (28.0f), col::pink, juce::Justification::centred, 6.0f);
        drawGlowText (g, slider.getTextFromValue (slider.getValue()), grimyFont (24.0f),
                      r.removeFromBottom (30.0f), col::cyan, juce::Justification::centred, 6.0f);
    }
    else
    {
        g.setFont (grimyFont (13.5f));
        g.setColour (col::pink);
        g.drawFittedText (def.shortName, r.removeFromTop (16.0f).toNearestInt(), juce::Justification::centred, 1);
        g.setColour (col::cyan);
        g.drawFittedText (slider.getTextFromValue (slider.getValue()), r.removeFromBottom (17.0f).toNearestInt(),
                          juce::Justification::centred, 1);
    }
}

// =============================================================================
//  Gear
// =============================================================================
void GearButton::paintButton (juce::Graphics& g, bool over, bool down)
{
    auto r = getLocalBounds().toFloat().reduced (4.0f);
    const auto c = r.getCentre();
    const float ro = r.getWidth() * 0.5f, ri = ro * 0.74f;
    juce::Path gearPath;
    const int teeth = 8;
    for (int i = 0; i < teeth * 2; ++i)
    {
        const float a0 = juce::MathConstants<float>::twoPi * (float) i / (teeth * 2);
        const float a1 = juce::MathConstants<float>::twoPi * (float) (i + 1) / (teeth * 2);
        const float rr = (i % 2 == 0) ? ro : ri;
        const juce::Point<float> p0 (c.x + rr * std::sin (a0), c.y - rr * std::cos (a0));
        const juce::Point<float> p1 (c.x + rr * std::sin (a1), c.y - rr * std::cos (a1));
        if (i == 0) gearPath.startNewSubPath (p0); else gearPath.lineTo (p0);
        gearPath.lineTo (p1);
    }
    gearPath.closeSubPath();
    gearPath.addEllipse (juce::Rectangle<float> (ri * 0.8f, ri * 0.8f).withCentre (c));
    gearPath.setUsingNonZeroWinding (false);
    const auto colr = down ? col::pink.darker (0.3f) : (over ? col::pink.brighter (0.3f) : col::pink);
    juce::DropShadow (colr, 8, {}).drawForPath (g, gearPath);
    g.setColour (colr);
    g.fillPath (gearPath);
}

// =============================================================================
//  Content
// =============================================================================
static const char* tabNames[] = { "NOTES", "CHARACTER", "FILTER / EQ", "GLUE / LIMIT", "SPACE / OUT" };

GrimyContent::GrimyContent (GrimyDrumsProcessor& p) : proc (p)
{
    setSize (W, H);

    // presets
    const auto& ps = factoryPresets();
    int lastSection = -1;
    for (int i = 0; i < (int) ps.size(); ++i)
    {
        if (ps[(size_t) i].section != lastSection)
        {
            lastSection = ps[(size_t) i].section;
            if (i > 0) presetBox.addSeparator();
            presetBox.addSectionHeading (lastSection == 0 ? "A  //  CLASSIC DRUM MACHINES & SAMPLERS"
                                                          : "B  //  GENRE & PRODUCER PRESETS");
        }
        presetBox.addItem (juce::String::fromUTF8 (ps[(size_t) i].name).toUpperCase(), i + 1);
    }
    presetBox.onChange = [this] { presetChosen(); };
    addAndMakeVisible (presetBox);

    descLabel.setFont (uiFont (19.0f));
    descLabel.setColour (juce::Label::textColourId, col::text);
    addAndMakeVisible (descLabel);

    notes.setMultiLine (true);
    notes.setReadOnly (true);
    notes.setScrollbarsShown (true);
    notes.setCaretVisible (false);
    notes.setFont (uiFont (15.5f));
    notes.setColour (juce::TextEditor::textColourId, col::text.withAlpha (0.92f));
    addAndMakeVisible (notes);

    for (int t = 0; t < 5; ++t)
    {
        auto* b = tabs.add (new juce::TextButton (tabNames[t]));
        b->setClickingTogglesState (false);
        b->onClick = [this, t] { showTab (t); };
        addAndMakeVisible (b);
    }

    const std::vector<std::vector<int>> pageParams = {
        { P::inDrive, P::pitch, P::wow, P::bits, P::rate, P::satType,
          P::satDrive, P::satMix, P::tAttack, P::tSustain, P::crackle, P::hiss },
        { P::hpf, P::lpf, P::lpfRes, P::lpfSlope, P::envCut, P::lsFreq,
          P::lsGain, P::p1Freq, P::p1Gain, P::p1Q, P::p2Freq, P::p2Gain,
          P::p2Q, P::p3Freq, P::p3Gain, P::p3Q, P::hsFreq, P::hsGain },
        { P::compThr, P::compRatio, P::compAtk, P::compRel, P::compAuto, P::compMakeup,
          P::compMix, P::compKey, P::limOn, P::limDrive },
        { P::verbType, P::verbDecay, P::verbPre, P::verbHpf, P::verbLpf, P::verbMix,
          P::mono, P::swingRes, P::output },
    };
    for (int pg = 0; pg < 4; ++pg)
        for (int idx : pageParams[(size_t) pg])
            addChildComponent (pages[(size_t) pg].add (new ParamCell (proc, idx)));

    swingKnob = std::make_unique<ParamCell> (proc, P::swing, true);
    glueKnob  = std::make_unique<ParamCell> (proc, P::glue, true);
    mixKnob   = std::make_unique<ParamCell> (proc, P::mix, true);
    swingOn   = std::make_unique<ParamCell> (proc, P::swingOn);
    glueOn    = std::make_unique<ParamCell> (proc, P::glueOn);
    bypass    = std::make_unique<ParamCell> (proc, P::bypass);
    for (auto* c : { swingKnob.get(), glueKnob.get(), mixKnob.get(), swingOn.get(), glueOn.get(), bypass.get() })
        addAndMakeVisible (c);
    swingKnob->slider.setTooltip (juce::String::fromUTF8 (u8"Swing συγχρονισμένο στο tempo του FL (παίζει όταν τρέχει το transport)"));
    glueKnob->slider.setTooltip (juce::String::fromUTF8 (u8"Πόσο «κολλάει» ο compressor: 50% = όπως το preset, ±12 dB threshold"));

    gear.setTooltip ("Menu");
    gear.onClick = [this]
    {
        juce::PopupMenu m;
        m.addSectionHeader ("GRIMY DRUMS  v1.0");
        m.addItem (1, "Reload current preset");
        m.addItem (2, "Init (neutral bus)");
        m.addSeparator();
        m.addItem (3, "Next preset");
        m.addItem (4, "Previous preset");
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&gear), [this] (int r)
        {
            const int n = (int) factoryPresets().size();
            const int cur = proc.currentPreset.load();
            if (r == 1) proc.applyPreset (cur);
            if (r == 2) proc.resetToInit();
            if (r == 3) proc.applyPreset ((cur + 1) % n);
            if (r == 4) proc.applyPreset ((cur + n - 1) % n);
        });
    };
    addAndMakeVisible (gear);

    buildBackground();
    showTab (0);
    refreshPresetText();
    startTimerHz (20);
}

GrimyContent::~GrimyContent() { stopTimer(); }

void GrimyContent::presetChosen()
{
    const int idx = presetBox.getSelectedId() - 1;
    if (idx >= 0 && idx != proc.currentPreset.load())
        proc.applyPreset (idx);
    refreshPresetText();
}

void GrimyContent::refreshPresetText()
{
    const int idx = proc.currentPreset.load();
    shownPreset = idx;
    presetBox.setSelectedId (idx + 1, juce::dontSendNotification);
    const auto& ps = factoryPresets();
    if (juce::isPositiveAndBelow (idx, (int) ps.size()))
    {
        descLabel.setText (juce::String::fromUTF8 (ps[(size_t) idx].description), juce::dontSendNotification);
        notes.setText (juce::String::fromUTF8 (ps[(size_t) idx].notes), false);
        notes.moveCaretToTop (false);
    }
}

void GrimyContent::showTab (int t)
{
    currentTab = t;
    for (int i = 0; i < tabs.size(); ++i) tabs[i]->setToggleState (i == t, juce::dontSendNotification);
    notes.setVisible (t == 0);
    for (int pg = 0; pg < 4; ++pg)
        for (auto* c : pages[(size_t) pg]) c->setVisible (pg == t - 1);
    resized();
}

void GrimyContent::timerCallback()
{
    if (proc.currentPreset.load() != shownPreset) refreshPresetText();
    const float gr = std::round (proc.getGainReductionDb() * 10.0f) / 10.0f;
    if (gr != shownGr) { shownGr = gr; repaint (leftPanel.getRight() - 170, leftPanel.getY() + 74, 160, 30); }
}

void GrimyContent::resized()
{
    leftPanel  = { 26, 94, 684, 482 };
    rightPanel = { 722, 94, 212, 482 };
    if (tabs.isEmpty() || swingKnob == nullptr) return;   // still constructing

    presetBox.setBounds (leftPanel.getX() + 16, leftPanel.getY() + 16, leftPanel.getWidth() - 32, 58);
    descLabel.setBounds (leftPanel.getX() + 18, leftPanel.getY() + 76, leftPanel.getWidth() - 200, 28);

    auto tabRow = juce::Rectangle<int> (leftPanel.getX() + 16, leftPanel.getY() + 112, leftPanel.getWidth() - 32, 30);
    const int tw = tabRow.getWidth() / tabs.size();
    for (auto* b : tabs) b->setBounds (tabRow.removeFromLeft (tw).reduced (2, 0));

    contentArea = juce::Rectangle<int> (leftPanel.getX() + 16, leftPanel.getY() + 150, leftPanel.getWidth() - 32, leftPanel.getHeight() - 164);
    notes.setBounds (contentArea.reduced (2, 4));

    for (int pg = 0; pg < 4; ++pg)
    {
        auto& cells = pages[(size_t) pg];
        const int cols = 6, rows = 3;
        const int cw = contentArea.getWidth() / cols, ch = contentArea.getHeight() / rows;
        for (int i = 0; i < cells.size(); ++i)
            cells[i]->setBounds (contentArea.getX() + (i % cols) * cw, contentArea.getY() + (i / cols) * ch, cw, ch);
    }

    // right column
    const int kx = rightPanel.getX() + 2, kw = 132, kh = 140;
    swingKnob->setBounds (kx, rightPanel.getY() + 4, kw, kh);
    glueKnob ->setBounds (kx, rightPanel.getY() + 4 + kh + 2, kw, kh);
    mixKnob  ->setBounds (kx, rightPanel.getY() + 4 + 2 * (kh + 2), kw, kh);
    swingOn->setBounds (kx + kw - 6, swingKnob->getY() + 52, 84, 40);
    glueOn ->setBounds (kx + kw - 6, glueKnob->getY() + 52, 84, 40);
    bypass ->setBounds (rightPanel.getX() + 112, rightPanel.getBottom() - 46, 84, 40);

    gear.setBounds (W - 66, 30, 36, 36);
}

void GrimyContent::paint (juce::Graphics& g)
{
    g.drawImage (background, getLocalBounds().toFloat());

    // header
    drawGlowText (g, "GRIMY DRUMS", grimyFont (64.0f), { 40, 18, 330, 64 }, col::cyan, juce::Justification::centredLeft, 12.0f);
    g.setFont (grimyFont (21.0f));
    g.setColour (col::pink);
    const int tw = juce::GlyphArrangement::getStringWidthInt (g.getCurrentFont(), "DRUM BUS PROCESSOR");
    g.drawText ("DRUM BUS PROCESSOR", 386, 40, tw + 4, 30, juce::Justification::centredLeft);
    const float sx = 386.0f + (float) tw + 10.0f;
    g.setColour (col::cyan);
    g.drawLine (sx, 63, sx + 7, 45, 2.0f);
    g.drawLine (sx + 8, 63, sx + 15, 45, 2.0f);
}

void GrimyContent::paintOverChildren (juce::Graphics& g)
{
    // GR readout
    const float gr = proc.getGainReductionDb();
    g.setFont (grimyFont (16.0f));
    g.setColour (gr > 0.05f ? col::pink : col::pinkDim);
    g.drawText ("GR  -" + juce::String (gr, 1) + " dB", leftPanel.getRight() - 170, leftPanel.getY() + 74, 152, 30,
                juce::Justification::centredRight);

    // BYPASS label + separator
    g.setColour (col::cyanDim.withAlpha (0.7f));
    g.drawLine ((float) rightPanel.getX() + 14, (float) rightPanel.getBottom() - 56,
                (float) rightPanel.getRight() - 14, (float) rightPanel.getBottom() - 56, 1.0f);
    drawGlowText (g, "BYPASS", grimyFont (24.0f), juce::Rectangle<float> ((float) rightPanel.getX() + 14, (float) rightPanel.getBottom() - 46, 100, 40),
                  col::pink, juce::Justification::centredLeft, 6.0f);
}

void GrimyContent::buildBackground()
{
    const int sc = 2;
    background = juce::Image (juce::Image::RGB, W * sc, H * sc, true);
    juce::Random rnd (1987);

    {   // base noise + vignette
        juce::Image::BitmapData bd (background, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < H * sc; ++y)
            for (int x = 0; x < W * sc; ++x)
            {
                const float nx = (float) x / (W * sc) - 0.5f, ny = (float) y / (H * sc) - 0.5f;
                const float vig = 1.0f - 0.9f * (nx * nx + ny * ny);
                const float n = rnd.nextFloat();
                const int v = (int) ((3 + n * 7) * vig);
                bd.setPixelColour (x, y, juce::Colour ((juce::uint8) v, (juce::uint8) (v + 6), (juce::uint8) (v + 9)));
            }
    }

    juce::Graphics g (background);
    g.addTransform (juce::AffineTransform::scale ((float) sc));

    // metal frame (grimy, teal-grey)
    auto frame = [&] (juce::Rectangle<float> outer, float thick)
    {
        juce::Path p; p.addRectangle (outer); p.addRectangle (outer.reduced (thick)); p.setUsingNonZeroWinding (false);
        g.setColour (juce::Colour (0xff101b20)); g.fillPath (p);
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (p);
        for (int i = 0; i < 2600; ++i)
        {
            const float x = outer.getX() + rnd.nextFloat() * outer.getWidth();
            const float y = outer.getY() + rnd.nextFloat() * outer.getHeight();
            const float s = 0.6f + rnd.nextFloat() * 3.5f;
            g.setColour ((rnd.nextBool() ? juce::Colour (0xff4f6a72) : juce::Colour (0xff000000)).withAlpha (0.15f + rnd.nextFloat() * 0.35f));
            g.fillEllipse (x, y, s, s * (0.4f + rnd.nextFloat()));
        }
        for (int i = 0; i < 120; ++i)
        {
            const float x = outer.getX() + rnd.nextFloat() * outer.getWidth();
            const float y = outer.getY() + rnd.nextFloat() * outer.getHeight();
            g.setColour (juce::Colour (0xff8fb3bd).withAlpha (0.12f + rnd.nextFloat() * 0.2f));
            g.drawLine (x, y, x + (rnd.nextFloat() - 0.5f) * 40, y + (rnd.nextFloat() - 0.5f) * 6, 0.6f);
        }
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawRect (outer.reduced (thick), 1.5f);
        g.setColour (juce::Colour (0xff5e7e88).withAlpha (0.5f));
        g.drawRect (outer, 1.0f);
    };

    auto screw = [&] (float x, float y)
    {
        const auto r = juce::Rectangle<float> (10, 10).withCentre ({ x, y });
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xffb9c9cd), r.getX(), r.getY(), juce::Colour (0xff2b3a3f), r.getRight(), r.getBottom(), false));
        g.fillEllipse (r);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawEllipse (r, 0.8f);
        g.drawLine (x - 3.5f, y - 1.5f, x + 3.5f, y + 1.5f, 1.4f);
    };

    frame ({ 0, 0, (float) W, (float) H }, 12.0f);
    frame ({ 10, 80, (float) W - 20, (float) H - 90 }, 10.0f);
    g.setColour (juce::Colour (0xff15232a));
    g.fillRect (10.0f, 70.0f, (float) W - 20, 12.0f);

    for (auto pt : { juce::Point<float> (20, 20), { W - 20.0f, 20 }, { 20, 88 }, { W - 20.0f, 88 },
                     { 20, H - 18.0f }, { W - 20.0f, H - 18.0f } })
        screw (pt.x, pt.y);

    // inner panels with neon edge
    auto panel = [&] (juce::Rectangle<int> r)
    {
        g.setColour (juce::Colour (0xff02070a).withAlpha (0.82f));
        g.fillRect (r);
        juce::Path p; p.addRectangle (r.toFloat());
        juce::Path edge; juce::PathStrokeType (2.0f).createStrokedPath (edge, p);
        juce::DropShadow (col::cyan.withAlpha (0.35f), 7, {}).drawForPath (g, edge);
        g.setColour (col::cyan.withAlpha (0.45f));
        g.drawRect (r.toFloat(), 1.2f);
    };
    panel ({ 26, 94, 684, 482 });
    panel ({ 722, 94, 212, 482 });

    // grime blotches inside panels
    for (int i = 0; i < 60; ++i)
    {
        const float x = 30 + rnd.nextFloat() * (W - 60), y = 96 + rnd.nextFloat() * (H - 120);
        const float s = 20 + rnd.nextFloat() * 90;
        g.setGradientFill (juce::ColourGradient (juce::Colour (0xff20343b).withAlpha (0.06f), x, y,
                                                 juce::Colours::transparentBlack, x + s, y, true));
        g.fillEllipse (x - s, y - s, s * 2, s * 2);
    }
}

// =============================================================================
//  Editor (fixed aspect, scalable)
// =============================================================================
GrimyDrumsEditor::GrimyDrumsEditor (GrimyDrumsProcessor& p)
    : AudioProcessorEditor (&p), content (p)
{
    setLookAndFeel (&lnf);
    content.setLookAndFeel (&lnf);
    addAndMakeVisible (content);
    setResizable (true, true);
    setResizeLimits (GrimyContent::W * 6 / 10, GrimyContent::H * 6 / 10, GrimyContent::W * 2, GrimyContent::H * 2);
    getConstrainer()->setFixedAspectRatio ((double) GrimyContent::W / GrimyContent::H);
    setSize (GrimyContent::W, GrimyContent::H);
}

GrimyDrumsEditor::~GrimyDrumsEditor()
{
    content.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

void GrimyDrumsEditor::resized()
{
    const float s = (float) getWidth() / (float) GrimyContent::W;
    content.setTransform (juce::AffineTransform::scale (s));
    content.setBounds (0, 0, GrimyContent::W, GrimyContent::H);
}
