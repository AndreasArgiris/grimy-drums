#pragma once
#include <JuceHeader.h>

namespace grimy
{
namespace col
{
    const juce::Colour cyan      { 0xff19e3ff };
    const juce::Colour cyanDim   { 0xff0b6f80 };
    const juce::Colour pink      { 0xffff5fd2 };
    const juce::Colour pinkDim   { 0xff8a2f74 };
    const juce::Colour bg        { 0xff050b0e };
    const juce::Colour panel     { 0xff071116 };
    const juce::Colour text      { 0xffd8f6ff };
    const juce::Colour tick      { 0xff9fb4ba };
}

inline juce::Font grimyFont (float height, bool bold = true)
{
   #if JUCE_WINDOWS
    juce::Font f (juce::FontOptions ("Bahnschrift", height, bold ? juce::Font::bold : juce::Font::plain));
    f.setHorizontalScale (0.86f);
   #elif JUCE_MAC
    juce::Font f (juce::FontOptions ("DIN Condensed", height * 1.08f, juce::Font::plain));
   #else
    juce::Font f (juce::FontOptions (height, bold ? juce::Font::bold : juce::Font::plain));
    f.setHorizontalScale (0.82f);
   #endif
    return f;
}

// Draws text with a neon glow
inline void drawGlowText (juce::Graphics& g, const juce::String& text, juce::Font font,
                          juce::Rectangle<float> area, juce::Colour colour,
                          juce::Justification just, float glowRadius = 10.0f)
{
    juce::GlyphArrangement ga;
    ga.addFittedText (font, text, area.getX(), area.getY(), area.getWidth(), area.getHeight(), just, 1);
    juce::Path p;
    ga.createPath (p);
    juce::DropShadow (colour.withAlpha (0.85f), (int) glowRadius, {}).drawForPath (g, p);
    juce::DropShadow (colour.withAlpha (0.5f), (int) (glowRadius * 2.2f), {}).drawForPath (g, p);
    g.setColour (colour.brighter (0.15f));
    g.fillPath (p);
}

class GrimyLookAndFeel : public juce::LookAndFeel_V4
{
public:
    GrimyLookAndFeel()
    {
        setColour (juce::ComboBox::textColourId, col::cyan);
        setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xf0061014));
        setColour (juce::PopupMenu::textColourId, col::text);
        setColour (juce::PopupMenu::headerTextColourId, col::pink);
        setColour (juce::PopupMenu::highlightedBackgroundColourId, col::cyanDim.withAlpha (0.6f));
        setColour (juce::PopupMenu::highlightedTextColourId, juce::Colours::white);
        setColour (juce::TextEditor::backgroundColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::outlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack);
        setColour (juce::TextEditor::textColourId, col::text);
        setColour (juce::ScrollBar::thumbColourId, col::cyanDim);
        setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xf0061014));
        setColour (juce::TooltipWindow::textColourId, col::text);
        setColour (juce::TooltipWindow::outlineColourId, col::cyanDim);

        // pre-render brushed/grimy knob cap texture
        knobTex = juce::Image (juce::Image::ARGB, 128, 128, true);
        juce::Random r (7);
        juce::Image::BitmapData bd (knobTex, juce::Image::BitmapData::writeOnly);
        for (int y = 0; y < 128; ++y)
            for (int x = 0; x < 128; ++x)
            {
                const float n = r.nextFloat();
                const auto v = (juce::uint8) juce::jlimit (0, 255, (int) (18 + n * 30 + (std::sin ((x + y) * 0.35f) * 4)));
                bd.setPixelColour (x, y, juce::Colour (v, (juce::uint8) (v + 6), (juce::uint8) (v + 8)));
            }
    }

    juce::Font getComboBoxFont (juce::ComboBox&) override        { return grimyFont (30.0f); }
    juce::Font getPopupMenuFont() override                         { return grimyFont (17.0f, false); }
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return grimyFont (15.0f); }

    void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                           float startA, float endA, juce::Slider& s) override
    {
        const bool small = (bool) s.getProperties().getWithDefault ("small", false);
        const auto b = juce::Rectangle<int> (x, y, w, h).toFloat();
        const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f - (small ? 3.0f : 6.0f);
        const auto c = b.getCentre();
        const float ang = startA + pos * (endA - startA);
        const bool enabled = s.isEnabled();
        const auto cy = enabled ? col::cyan : col::cyanDim.withSaturation (0.2f);
        const auto pk = enabled ? col::pink : col::pinkDim.withSaturation (0.2f);

        // outer ticks
        const int nTicks = small ? 11 : 21;
        for (int i = 0; i < nTicks; ++i)
        {
            const float t = (float) i / (float) (nTicks - 1);
            const float a = startA + t * (endA - startA);
            const bool major = small || (i % 2 == 0);
            const float r1 = r * (small ? 1.0f : 1.04f), r2 = r1 + (major ? r * 0.12f : r * 0.07f);
            g.setColour ((t <= pos ? cy : col::tick).withAlpha (t <= pos ? 0.95f : 0.55f));
            g.drawLine (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a),
                        c.x + r2 * std::sin (a), c.y - r2 * std::cos (a), major ? 1.6f : 1.0f);
        }

        // value arc with glow
        const float arcR = r * 0.86f, arcW = small ? 3.0f : 5.0f;
        juce::Path bgArc; bgArc.addCentredArc (c.x, c.y, arcR, arcR, 0, startA, endA, true);
        g.setColour (juce::Colour (0xff1a2a30));
        g.strokePath (bgArc, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

        if (pos > 0.001f)
        {
            juce::Path arc; arc.addCentredArc (c.x, c.y, arcR, arcR, 0, startA, ang, true);
            for (int i = 3; i >= 1; --i)
            {
                g.setColour (cy.withAlpha (0.10f * (float) i));
                g.strokePath (arc, juce::PathStrokeType (arcW + (float) i * (small ? 3.0f : 5.0f),
                                                         juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }
            g.setColour (cy);
            g.strokePath (arc, juce::PathStrokeType (arcW, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        // knob body
        const float kr = r * 0.70f;
        auto kb = juce::Rectangle<float> (kr * 2, kr * 2).withCentre (c);
        juce::DropShadow (juce::Colours::black.withAlpha (0.9f), (int) (kr * 0.35f), { 0, 3 }).drawForRectangle (g, kb.toNearestInt());
        {
            juce::Graphics::ScopedSaveState ss (g);
            juce::Path clip; clip.addEllipse (kb);
            g.reduceClipRegion (clip);
            g.drawImage (knobTex, kb, juce::RectanglePlacement::fillDestination);
            g.setGradientFill (juce::ColourGradient (juce::Colours::white.withAlpha (0.10f), kb.getX(), kb.getY(),
                                                     juce::Colours::black.withAlpha (0.55f), kb.getRight(), kb.getBottom(), false));
            g.fillEllipse (kb);
        }
        g.setColour (juce::Colour (0xff6d8086).withAlpha (0.8f));
        g.drawEllipse (kb, small ? 1.2f : 2.0f);
        g.setColour (juce::Colours::black.withAlpha (0.8f));
        g.drawEllipse (kb.reduced (small ? 2.0f : 3.0f), 1.0f);

        // pointer
        const juce::Point<float> p1 (c.x + kr * 0.35f * std::sin (ang), c.y - kr * 0.35f * std::cos (ang));
        const juce::Point<float> p2 (c.x + r * 0.98f * std::sin (ang),  c.y - r * 0.98f * std::cos (ang));
        juce::Path ptr; ptr.startNewSubPath (p1); ptr.lineTo (p2);
        g.setColour (pk.withAlpha (0.35f));
        g.strokePath (ptr, juce::PathStrokeType (small ? 5.0f : 8.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (pk);
        g.strokePath (ptr, juce::PathStrokeType (small ? 2.0f : 3.2f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    void drawToggleButton (juce::Graphics& g, juce::ToggleButton& b, bool over, bool) override
    {
        const bool on = b.getToggleState();
        const bool invert = (bool) b.getProperties().getWithDefault ("invert", false); // bypass: ON is alarming
        const auto c = (on != invert) ? col::cyan : col::pink;
        auto r = b.getLocalBounds().toFloat().reduced (3.0f);
        r = r.withSizeKeepingCentre (juce::jmin (r.getWidth(), r.getHeight() * 2.4f), r.getHeight());
        const float rad = r.getHeight() * 0.5f;

        juce::Path pill; pill.addRoundedRectangle (r, rad);
        juce::DropShadow (c.withAlpha (over ? 0.7f : 0.45f), 8, {}).drawForPath (g, pill);
        g.setColour (juce::Colour (0xff03080a));
        g.fillPath (pill);
        g.setColour (c);
        g.strokePath (pill, juce::PathStrokeType (1.8f));

        const float d = r.getHeight() - 6.0f;
        auto knob = juce::Rectangle<float> (d, d).withCentre ({ r.getRight() - rad, r.getCentreY() });
        if (on)
        {
            juce::Path kp; kp.addEllipse (knob);
            juce::DropShadow (c, 8, {}).drawForPath (g, kp);
            g.setColour (c);
            g.fillEllipse (knob);
        }
        else
        {
            g.setColour (c);
            g.drawEllipse (knob, 1.8f);
        }

        auto tr = r.withRight (knob.getX() - 2.0f).withTrimmedLeft (rad * 0.55f);
        g.setFont (grimyFont (r.getHeight() * 0.55f));
        g.setColour (c);
        g.drawFittedText (on ? "ON" : "OFF", tr.toNearestInt(), juce::Justification::centred, 1);
    }

    void drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box) override
    {
        auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (2.0f);
        const bool small = (bool) box.getProperties().getWithDefault ("small", false);
        juce::Path p; p.addRectangle (r);
        juce::DropShadow (col::cyan.withAlpha (box.isMouseOver (true) ? 0.55f : 0.35f), small ? 5 : 10, {}).drawForPath (g, p);
        g.setColour (juce::Colour (0xff041015));
        g.fillRect (r);
        g.setColour (col::cyan.withAlpha (0.9f));
        g.drawRect (r, small ? 1.2f : 2.0f);

        const float s = small ? 5.0f : 9.0f;
        const float cx = r.getRight() - (small ? 12.0f : 46.0f), cyy = r.getCentreY();
        juce::Path chev;
        chev.startNewSubPath (cx - s, cyy - s * 0.45f);
        chev.lineTo (cx, cyy + s * 0.55f);
        chev.lineTo (cx + s, cyy - s * 0.45f);
        g.setColour (col::cyan);
        g.strokePath (chev, juce::PathStrokeType (small ? 1.6f : 3.0f, juce::PathStrokeType::mitered, juce::PathStrokeType::rounded));
    }

    void positionComboBoxText (juce::ComboBox& box, juce::Label& label) override
    {
        const bool small = (bool) box.getProperties().getWithDefault ("small", false);
        label.setBounds (small ? 4 : 18, 1, box.getWidth() - (small ? 22 : 90), box.getHeight() - 2);
        label.setFont (small ? grimyFont (14.0f) : grimyFont (34.0f));
        label.setJustificationType (small ? juce::Justification::centred : juce::Justification::centredLeft);
    }

    void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
    {
        const bool active = b.getToggleState();
        auto r = b.getLocalBounds().toFloat().reduced (1.0f);
        if (active || over)
        {
            g.setColour ((active ? col::cyan : col::cyanDim).withAlpha (down ? 0.35f : 0.18f));
            g.fillRect (r);
        }
        g.setColour (active ? col::cyan : col::cyanDim);
        g.fillRect (r.removeFromBottom (active ? 2.5f : 1.0f));
    }

    void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
    {
        g.setFont (grimyFont (16.0f));
        g.setColour (b.getToggleState() ? col::cyan : col::text.withAlpha (0.7f));
        g.drawFittedText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred, 1);
    }

    juce::Image knobTex;
};
} // namespace grimy
