#include "Themes.h"

using namespace juce;

namespace tr
{
const std::vector<Theme>& themes()
{
    static const std::vector<Theme> list = []
    {
        std::vector<Theme> v;
        Theme t;

        // Lounge: walnut panelling, cream faceplates, amber lamps
        t = {};
        t.name = "Lounge";
        t.bgTop = Colour (0xff4a2c17); t.bgBottom = Colour (0xff24140a);
        t.panel = Colour (0xffeee3cc); t.panelEdge = Colour (0xff8a6236);
        t.text = Colour (0xff2b1d10); t.textDim = Colour (0xff7d6247);
        t.accent = Colour (0xffd9822b); t.accent2 = Colour (0xff8c2f2a);
        t.knobFace = Colour (0xff1d1712); t.knobRim = Colour (0xffcdb98d); t.track = Colour (0x33000000);
        t.scopeBg = Colour (0xff22170e); t.scope = Colour (0xfff0b65e); t.stepOff = Colour (0xffd9ccad); t.stepOn = Colour (0xffd9822b);
        t.knobStyle = 3; t.texture = 4; t.corner = 4.0f;
        v.push_back (t);

        // Night Bus: late-night city lights, navy glass, cyan and magenta
        t = {};
        t.name = "Night Bus";
        t.bgTop = Colour (0xff070b1f); t.bgBottom = Colour (0xff1a1440);
        t.panel = Colour (0xc8101634); t.panelEdge = Colour (0xff3fd0e0).withAlpha (0.45f);
        t.text = Colour (0xffe6f4ff); t.textDim = Colour (0xff8a9cc8);
        t.accent = Colour (0xff3fd0e0); t.accent2 = Colour (0xffff4fb8);
        t.knobFace = Colour (0xff6a7bb8); t.knobRim = Colour (0xff141a3a); t.track = Colour (0xff222a52);
        t.scopeBg = Colour (0xff04061a); t.scope = Colour (0xff3fd0e0); t.stepOff = Colour (0xff1c2248); t.stepOn = Colour (0xffff4fb8);
        t.knobStyle = 0; t.texture = 1; t.corner = 10.0f;
        v.push_back (t);

        // Liquid: deep teal water, soft rings rising, pearl caps
        t = {};
        t.name = "Liquid";
        t.bgTop = Colour (0xff0b4a52); t.bgBottom = Colour (0xff05232b);
        t.panel = Colour (0xd0f2fbf8); t.panelEdge = Colour (0xff59c3b5);
        t.text = Colour (0xff0d3238); t.textDim = Colour (0xff4f7f82);
        t.accent = Colour (0xff1f9e8f); t.accent2 = Colour (0xffe8a23a);
        t.knobFace = Colour (0xffdff4ef); t.knobRim = Colour (0xff0d3238); t.track = Colour (0x2a000000);
        t.scopeBg = Colour (0xff0d3238); t.scope = Colour (0xff8ff0de); t.stepOff = Colour (0xffcfe9e4); t.stepOn = Colour (0xff1f9e8f);
        t.knobStyle = 1; t.texture = 2; t.corner = 16.0f;
        v.push_back (t);

        // Tolex: black vinyl, silver trim, red jewel lamp
        t = {};
        t.name = "Tolex";
        t.bgTop = Colour (0xff2a2a2c); t.bgBottom = Colour (0xff111112);
        t.panel = Colour (0xf0b8bcc2); t.panelEdge = Colour (0xff5d6168);
        t.text = Colour (0xff141518); t.textDim = Colour (0xff4b4f56);
        t.accent = Colour (0xffd8322a); t.accent2 = Colour (0xff20242a);
        t.knobFace = Colour (0xff1e2024); t.knobRim = Colour (0xff3a3d42); t.track = Colour (0x40000000);
        t.scopeBg = Colour (0xff0c0d0f); t.scope = Colour (0xffff5a4f); t.stepOff = Colour (0xff9ea3aa); t.stepOn = Colour (0xffd8322a);
        t.knobStyle = 2; t.texture = 3; t.corner = 3.0f;
        v.push_back (t);
        return v;
    }();
    return list;
}

TineLookAndFeel::TineLookAndFeel() { setTheme (themes().front()); }

void TineLookAndFeel::setTheme (const Theme& th)
{
    t = th;
    const bool lightPanel = t.panel.getPerceivedBrightness() > 0.55f && t.panel.getFloatAlpha() > 0.8f;
    const auto popupBg = lightPanel ? t.panel.brighter (0.05f).withAlpha (1.0f) : t.bgTop.darker (0.4f).withAlpha (1.0f);
    const auto popupText = lightPanel ? t.text : Colour (0xfff2f2f2);
    setColour (ComboBox::backgroundColourId, Colours::transparentBlack);
    setColour (ComboBox::textColourId, t.text);
    setColour (ComboBox::outlineColourId, t.panelEdge);
    setColour (ComboBox::arrowColourId, t.textDim);
    setColour (PopupMenu::backgroundColourId, popupBg);
    setColour (PopupMenu::textColourId, popupText);
    setColour (PopupMenu::headerTextColourId, t.accent);
    setColour (PopupMenu::highlightedBackgroundColourId, t.accent.withAlpha (0.4f));
    setColour (PopupMenu::highlightedTextColourId, lightPanel ? Colours::black : Colours::white);
    setColour (TextButton::textColourOffId, t.text);
    setColour (TextButton::textColourOnId, t.text);
    setColour (TextButton::buttonColourId, Colours::transparentBlack);
    setColour (Label::textColourId, t.text);
    setColour (Slider::textBoxTextColourId, t.text);
    setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setColour (TextEditor::backgroundColourId, popupBg);
    setColour (TextEditor::textColourId, popupText);
    setColour (TextEditor::outlineColourId, t.panelEdge);
    setColour (TextEditor::highlightColourId, t.accent.withAlpha (0.4f));
    setColour (CaretComponent::caretColourId, t.accent);
    setColour (AlertWindow::backgroundColourId, popupBg);
    setColour (AlertWindow::textColourId, popupText);
    setColour (TooltipWindow::backgroundColourId, popupBg);
    setColour (TooltipWindow::textColourId, popupText);
    setColour (MidiKeyboardComponent::keyDownOverlayColourId, t.accent.withAlpha (0.7f));
    setColour (MidiKeyboardComponent::mouseOverKeyOverlayColourId, t.accent.withAlpha (0.25f));
    setColour (MidiKeyboardComponent::whiteNoteColourId, Colour (0xfff4f1ea));
    setColour (MidiKeyboardComponent::blackNoteColourId, Colour (0xff1a1a1a));
    setColour (MidiKeyboardComponent::keySeparatorLineColourId, Colour (0x55000000));
    setColour (MidiKeyboardComponent::shadowColourId, Colour (0x33000000));
    setColour (MidiKeyboardComponent::textLabelColourId, Colour (0xff777777));
}

void TineLookAndFeel::paintBackdrop (Graphics& g, int w, int h) const
{
    g.setGradientFill (ColourGradient (t.bgTop, 0, 0, t.bgBottom, 0, (float) h, false));
    g.fillAll();
    Random rnd (7);
    switch (t.texture)
    {
        case 1:   // city lights: soft bokeh discs low down, a few distant windows up top
            for (int i = 0; i < 70; ++i)
            {
                const float r = 6.0f + 26.0f * rnd.nextFloat() * rnd.nextFloat();
                const float x = rnd.nextFloat() * w, y = h * (0.45f + 0.55f * rnd.nextFloat());
                g.setColour ((rnd.nextBool() ? t.accent : t.accent2).withAlpha (0.05f + 0.08f * rnd.nextFloat()));
                g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
            }
            for (int i = 0; i < w * h / 2500; ++i)
            {
                g.setColour (Colour (0xffffe2a8).withAlpha (0.1f + 0.3f * rnd.nextFloat()));
                g.fillRect (rnd.nextFloat() * w, rnd.nextFloat() * h * 0.5f, 2.0f, 3.0f);
            }
            break;
        case 2:   // liquid: rising rings and caustic bands
        {
            for (int i = 0; i < 6; ++i)
            {
                Path p; const float y0 = h * (0.1f + 0.16f * i);
                p.startNewSubPath (0, y0);
                for (int x = 0; x <= w; x += 20) p.lineTo ((float) x, y0 + 10.0f * std::sin (x * 0.012f + i * 1.7f));
                g.setColour (Colours::white.withAlpha (0.035f));
                g.strokePath (p, PathStrokeType (10.0f));
            }
            for (int i = 0; i < 90; ++i)
            {
                const float r = 2.0f + 9.0f * rnd.nextFloat() * rnd.nextFloat();
                g.setColour (Colours::white.withAlpha (0.08f + 0.15f * rnd.nextFloat()));
                g.drawEllipse (rnd.nextFloat() * w, rnd.nextFloat() * h, 2 * r, 2 * r, 1.0f);
            }
            break;
        }
        case 3:   // tolex: fine vinyl grain with silver corner screws
            for (int y = 0; y < h; ++y)
            {
                g.setColour ((rnd.nextBool() ? Colours::white : Colours::black).withAlpha (0.02f + 0.05f * rnd.nextFloat()));
                g.drawHorizontalLine (y, 0, (float) w);
            }
            g.setColour (Colours::black.withAlpha (0.35f));
            for (auto p : { Point<float> (10, 10), Point<float> ((float) w - 20, 10), Point<float> (10, (float) h - 20), Point<float> ((float) w - 20, (float) h - 20) })
            { g.fillEllipse (p.x, p.y, 10, 10); g.setColour (Colours::white.withAlpha (0.4f)); g.drawLine (p.x + 2, p.y + 5, p.x + 8, p.y + 5, 1.5f); g.setColour (Colours::black.withAlpha (0.35f)); }
            break;
        case 4:   // wood panelling: vertical boards with grain
            for (int x = 0; x < w; x += 64)
            {
                g.setColour (Colours::black.withAlpha (0.35f)); g.fillRect (x, 0, 2, h);
                for (int i = 0; i < 9; ++i)
                {
                    const float gx = (float) x + 6 + rnd.nextFloat() * 52;
                    Path p; p.startNewSubPath (gx, 0);
                    const float amp = 1 + rnd.nextFloat() * 3, f = 0.006f + rnd.nextFloat() * 0.01f, ph = rnd.nextFloat() * 6;
                    for (int y = 0; y <= h; y += 14) p.lineTo (gx + amp * std::sin (y * f + ph), (float) y);
                    g.setColour ((rnd.nextBool() ? Colours::black : Colour (0xffffd9a0)).withAlpha (0.06f + 0.06f * rnd.nextFloat()));
                    g.strokePath (p, PathStrokeType (0.7f + rnd.nextFloat()));
                }
            }
            break;
        default: break;
    }
}

void TineLookAndFeel::drawRotarySlider (Graphics& g, int x, int y, int w, int h, float pos, float start, float end, Slider& s)
{
    auto b = Rectangle<float> ((float) x, (float) y, (float) w, (float) h).reduced (3.0f);
    const float d = jmin (b.getWidth(), b.getHeight());
    const auto c = b.getCentre();
    const float r = d * 0.5f;
    const float angle = start + pos * (end - start);
    const bool bipolar = s.getProperties()["bipolar"];
    const float from = bipolar ? (start + end) * 0.5f : start;
    const auto acc = s.isEnabled() ? t.accent : t.textDim;
    auto arc = [&] (float rad, float a0, float a1, Colour col, float thick)
    {
        Path p;
        p.addCentredArc (c.x, c.y, rad, rad, 0.0f, jmin (a0, a1), jmax (a0, a1), true);
        g.setColour (col);
        g.strokePath (p, PathStrokeType (thick, PathStrokeType::curved, PathStrokeType::rounded));
    };

    switch (t.knobStyle)
    {
        case 1:   // rink: flat pastel cap, thick candy arc
        {
            arc (r - 3, start, end, t.track, 5.0f);
            arc (r - 3, from, angle, acc, 5.0f);
            auto face = Rectangle<float> (d * 0.58f, d * 0.58f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.12f)); g.fillEllipse (face.translated (0, 2.5f));
            g.setColour (t.knobFace); g.fillEllipse (face);
            g.setColour (Colours::white); g.fillEllipse (Rectangle<float> (d * 0.12f, d * 0.12f).withCentre (c.getPointOnCircumference (d * 0.18f, angle)));
            break;
        }
        case 2:   // chrome knurled knob with a red line
        {
            arc (r - 2, start, end, t.track, 3.0f);
            arc (r - 2, from, angle, acc, 3.0f);
            auto face = Rectangle<float> (d * 0.7f, d * 0.7f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.45f)); g.fillEllipse (face.translated (1.0f, 2.0f));
            g.setGradientFill (ColourGradient (Colours::white, face.getX(), face.getY(), t.knobRim, face.getRight(), face.getBottom(), false));
            g.fillEllipse (face);
            g.setColour (Colours::black.withAlpha (0.25f));
            for (int i = 0; i < 24; ++i)
            {
                const float a = angle + i * MathConstants<float>::twoPi / 24.0f;
                g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.3f, a), c.getPointOnCircumference (d * 0.35f, a)), 1.0f);
            }
            g.setColour (t.knobFace.brighter (0.3f)); g.fillEllipse (face.reduced (d * 0.07f));
            g.setColour (t.accent);
            g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.06f, angle), c.getPointOnCircumference (d * 0.27f, angle)), 2.5f);
            break;
        }
        case 3:   // basement amp: chicken-head on a cream skirt with ticks
        {
            for (int i = 0; i <= 10; ++i)
            {
                const float a = start + (end - start) * i / 10.0f;
                g.setColour (t.text.withAlpha (i % 5 == 0 ? 0.75f : 0.4f));
                g.drawLine (Line<float> (c.getPointOnCircumference (r - 1, a), c.getPointOnCircumference (r - (i % 5 == 0 ? 6.0f : 4.0f), a)), 1.2f);
            }
            auto skirt = Rectangle<float> (d * 0.72f, d * 0.72f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.35f)); g.fillEllipse (skirt.translated (1.5f, 2.5f));
            g.setGradientFill (ColourGradient (t.knobRim.brighter (0.2f), skirt.getX(), skirt.getY(), t.knobRim.darker (0.3f), skirt.getRight(), skirt.getBottom(), false));
            g.fillEllipse (skirt);
            Path head;
            head.addRoundedRectangle (-d * 0.09f, -d * 0.40f, d * 0.18f, d * 0.62f, d * 0.08f);
            g.setColour (t.knobFace);
            g.fillPath (head, AffineTransform::rotation (angle).translated (c));
            g.setColour (acc);
            g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.18f, angle), c.getPointOnCircumference (d * 0.36f, angle)), 2.0f);
            break;
        }
        default:  // mothership: gold dome with a glowing pink arc
        {
            arc (r - 3, start, end, t.track, 4.0f);
            if (s.isEnabled()) arc (r - 3, from, angle, t.accent2.withAlpha (0.25f), 9.0f);
            arc (r - 3, from, angle, t.accent2, 3.0f);
            auto face = Rectangle<float> (d * 0.64f, d * 0.64f).withCentre (c);
            g.setColour (Colours::black.withAlpha (0.45f)); g.fillEllipse (face.translated (0, 2.5f));
            g.setGradientFill (ColourGradient (t.knobFace.brighter (0.6f), face.getX() + face.getWidth() * 0.3f, face.getY() + face.getHeight() * 0.25f,
                                               t.knobRim, face.getRight(), face.getBottom(), true));
            g.fillEllipse (face);
            g.setColour (t.bgTop);
            g.drawLine (Line<float> (c.getPointOnCircumference (d * 0.08f, angle), c.getPointOnCircumference (d * 0.29f, angle)), 2.6f);
            break;
        }
    }
}

void TineLookAndFeel::drawToggleButton (Graphics& g, ToggleButton& b, bool highlighted, bool)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    const float h = jmin (r.getHeight(), 18.0f);
    auto led = Rectangle<float> (h - 4, h - 4).withPosition (r.getX() + 2, r.getCentreY() - (h - 4) * 0.5f);
    if (on) { g.setColour (t.accent.withAlpha (0.3f)); g.fillEllipse (led.expanded (3)); }
    g.setColour (on ? t.accent : t.track);
    g.fillEllipse (led);
    g.setColour (t.panelEdge.withAlpha (highlighted ? 1.0f : 0.7f));
    g.drawEllipse (led, 1.0f);
    g.setColour (t.text);
    g.setFont (Font (FontOptions (12.0f, Font::bold)));
    g.drawText (b.getButtonText(), r.withTrimmedLeft (h + 4).toNearestInt(), Justification::centredLeft);
}

void TineLookAndFeel::drawButtonBackground (Graphics& g, Button& b, const Colour&, bool highlighted, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    auto fill = on ? t.accent.withAlpha (0.55f) : t.panel.withAlpha (jmax (0.6f, t.panel.getFloatAlpha()));
    if (down) fill = fill.darker (0.15f); else if (highlighted) fill = fill.brighter (0.08f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f));
    g.setColour (highlighted || on ? t.accent : t.panelEdge);
    g.drawRoundedRectangle (r, jmin (t.corner, r.getHeight() * 0.5f), 1.2f);
}

void TineLookAndFeel::drawComboBox (Graphics& g, int w, int h, bool, int, int, int, int, ComboBox& box)
{
    auto r = Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    g.setColour (t.panel.withAlpha (1.0f).brighter (box.isMouseOver() ? 0.08f : 0.03f));
    g.fillRoundedRectangle (r, jmin (t.corner * 0.6f, r.getHeight() * 0.5f));
    g.setColour (t.panelEdge);
    g.drawRoundedRectangle (r, jmin (t.corner * 0.6f, r.getHeight() * 0.5f), 1.0f);
    Path arrow;
    const float ax = (float) w - 11.0f, ay = (float) h * 0.5f;
    arrow.addTriangle (ax - 4, ay - 2, ax + 4, ay - 2, ax, ay + 3);
    g.setColour (t.textDim);
    g.fillPath (arrow);
}

Font TineLookAndFeel::getComboBoxFont (ComboBox&) { return Font (FontOptions (12.5f)); }
Font TineLookAndFeel::getTextButtonFont (TextButton&, int h) { return Font (FontOptions (jmin (14.0f, (float) h * 0.55f), Font::bold)); }
Font TineLookAndFeel::getPopupMenuFont() { return Font (FontOptions (14.0f)); }
Font TineLookAndFeel::getLabelFont (Label& l) { return Font (FontOptions ((float) jmin (14, l.getHeight() - 4), Font::bold)); }
Font TineLookAndFeel::getSliderPopupFont (Slider&) { return Font (FontOptions (13.0f, Font::bold)); }

void TineLookAndFeel::drawBubble (Graphics& g, BubbleComponent&, const Point<float>&, const Rectangle<float>& body)
{
    g.setColour (findColour (TooltipWindow::backgroundColourId));
    g.fillRoundedRectangle (body, 4.0f);
    g.setColour (t.accent);
    g.drawRoundedRectangle (body, 4.0f, 1.0f);
}
} // namespace tr
