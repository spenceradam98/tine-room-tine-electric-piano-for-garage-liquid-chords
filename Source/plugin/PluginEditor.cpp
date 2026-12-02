#include "PluginEditor.h"
#include "Presets.h"

using namespace juce;

namespace tr
{
// ---- PickupView ------------------------------------------------------------------------------

PickupView::PickupView (TineRoomProcessor& p, TineRoomContent& o) : proc (p), owner (o)
{
    setTooltip ("The pickup curve. Centred (Bell) it is symmetric and stays clean until hard notes fold it into "
                "bell overtones. Off-centre (Bark) it is lopsided, so hard notes growl. The two marks show the swing "
                "of a soft and a hard note with the current Bark setting.");
}

void PickupView::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.scopeBg);
    g.fillRoundedRectangle (r, t.corner * 0.6f);
    r = r.reduced (8);
    g.setColour (t.scope.withAlpha (0.15f));
    g.drawHorizontalLine ((int) r.getCentreY(), r.getX(), r.getRight());
    g.drawVerticalLine ((int) r.getCentreX(), r.getY(), r.getBottom());

    const float pickup = proc.apvts.getRawParameterValue ("pickup")->load();
    const float bark = proc.apvts.getRawParameterValue ("bark")->load();
    const float off = pickup * 1.1f;
    PickupCoil coil; coil.set (off);
    const float range = 4.0f;
    // scale so the curve fits: its largest output over the range
    float ymax = 0.2f;
    for (int i = 0; i <= 100; ++i) ymax = jmax (ymax, std::abs (coil.process (-range + 2 * range * i / 100.0f)));
    Path p;
    for (int i = 0; i <= 120; ++i)
    {
        const float u = -range + 2 * range * i / 120.0f;
        const float x = r.getX() + r.getWidth() * i / 120.0f;
        const float y = r.getCentreY() - coil.process (u) / ymax * r.getHeight() * 0.45f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (t.scope.withAlpha (0.25f));
    g.strokePath (p, PathStrokeType (4.0f));
    g.setColour (t.scope);
    g.strokePath (p, PathStrokeType (1.6f));

    // swing of a soft (vel 0.3) and a hard (vel 1) note
    auto mark = [&] (float vel, Colour c)
    {
        const float amp = (0.12f + 0.88f * std::pow (vel, 1.4f)) * (0.35f + 3.0f * bark * std::pow (vel, 1.5f));
        const float w = r.getWidth() * jmin (1.0f, amp / range) * 0.5f;
        g.setColour (c.withAlpha (0.18f));
        g.fillRect (Rectangle<float> (r.getCentreX() - w, r.getY(), 2 * w, r.getHeight()));
    };
    mark (1.0f, t.accent2);
    mark (0.3f, t.accent);
    g.setColour (t.textDim);
    g.setFont (Font (FontOptions (10.0f, Font::bold)));
    g.drawText (pickup < 0.5f ? "BELL" : "BARK", getLocalBounds().reduced (8, 4), Justification::topRight);
}

void PickupView::tick()
{
    const float pickup = proc.apvts.getRawParameterValue ("pickup")->load();
    const float bark = proc.apvts.getRawParameterValue ("bark")->load();
    if (pickup != shownPickup || bark != shownBark) { shownPickup = pickup; shownBark = bark; repaint(); }
}

// ---- TremoloLamps ----------------------------------------------------------------------------

TremoloLamps::TremoloLamps (TineRoomProcessor& p, TineRoomContent& o) : proc (p), owner (o)
{
    setTooltip ("The tremolo. In Stereo Pan the lamps swap sides; in Mono they pulse together. The mod wheel deepens it.");
}

void TremoloLamps::paint (Graphics& g)
{
    const auto& t = owner.theme();
    const float depth = proc.apvts.getRawParameterValue ("trem_depth")->load();
    const bool mono = proc.apvts.getRawParameterValue ("trem_mode")->load() > 0.5f;
    const float s = std::sin (MathConstants<float>::twoPi * proc.getEngine().tremoloPhase());
    const float d = depth * 0.5f;
    const float gl = 1.0f - d * (1.0f + s), gr = mono ? gl : 1.0f - d * (1.0f - s);
    auto r = getLocalBounds().toFloat();
    const float sz = jmin (r.getHeight() - 16, r.getWidth() * 0.3f);
    g.setFont (Font (FontOptions (10.0f, Font::bold)));
    int i = 0;
    for (float lvl : { gl, gr })
    {
        auto lamp = Rectangle<float> (sz, sz).withCentre ({ r.getX() + r.getWidth() * (i == 0 ? 0.28f : 0.72f), r.getY() + sz * 0.5f + 2 });
        g.setColour (t.accent2.withAlpha (0.35f * lvl));
        g.fillEllipse (lamp.expanded (5 * lvl));
        g.setColour (t.track.interpolatedWith (t.accent2, lvl));
        g.fillEllipse (lamp);
        g.setColour (t.panelEdge);
        g.drawEllipse (lamp, 1.0f);
        g.setColour (t.textDim);
        g.drawText (i == 0 ? "L" : "R", Rectangle<float> (lamp.getX(), lamp.getBottom() + 2, lamp.getWidth(), 12).toNearestInt(), Justification::centred);
        ++i;
    }
}

// ---- Scope -------------------------------------------------------------------------------------

void Scope::paint (Graphics& g)
{
    const auto& t = owner.theme();
    auto r = getLocalBounds().toFloat();
    g.setColour (t.scopeBg);
    g.fillRoundedRectangle (r, t.corner * 0.6f);
    proc.getEngine().copyScope (buf.data(), (int) buf.size());
    const int show = 1200;
    int start = (int) buf.size() - show - 1;
    for (int i = start; i > 1; --i)
        if (buf[(size_t) i - 1] < 0 && buf[(size_t) i] >= 0) { start = i; break; }
    float pk = 0.05f;
    for (int i = 0; i < show; ++i) pk = jmax (pk, std::abs (buf[(size_t) (start + i)]));
    Path p;
    for (int i = 0; i < show; ++i)
    {
        const float x = r.getX() + 4 + (r.getWidth() - 8) * i / (float) (show - 1);
        const float y = r.getCentreY() - buf[(size_t) (start + i)] / pk * r.getHeight() * 0.42f;
        if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
    }
    g.setColour (t.scope.withAlpha (0.25f));
    g.strokePath (p, PathStrokeType (4.0f));
    g.setColour (t.scope);
    g.strokePath (p, PathStrokeType (1.6f));
}

// ---- Content ---------------------------------------------------------------------------------

TineRoomContent::TineRoomContent (TineRoomProcessor& p)
    : proc (p), pickupView (p, *this), lamps (p, *this), scope (p, *this),
      keyboard (p.keyboardState, MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);

    addKnob ("HARDNESS", "hardness", "Tine Hardness: the hammer tip. Soft is round with a slow attack; hard rings the bell overtone and attacks faster.");
    addKnob ("PICKUP", "pickup", "Pickup Position: centred is bell-like and clean, off-centre barks and growls when you dig in.");
    addKnob ("BARK", "bark", "Bark: how hard velocity drives the pickup. High settings make loud notes growl and soft notes stay round.");
    addKnob ("STRETCH", "stretch", "Tuning Stretch: high notes a little sharp and low notes a little flat, in cents per octave from middle C, like a tuned instrument.");
    addKnob ("DECAY", "decay", "Decay: how long the tine rings while held (at C3; higher keys ring shorter).");
    addKnob ("RELEASE", "release", "Release: how quickly the damper stops the note when you let go (or lift the pedal).");
    addKnob ("RATE", "trem_rate", "Tremolo rate.");
    addKnob ("DEPTH", "trem_depth", "Tremolo depth. The mod wheel adds more.");
    addKnob ("DRIVE", "amp_drive", "Amp Drive: a small valve-style amp after the pickup.");
    addKnob ("TONE", "tone", "Tone: a gentle high cut, so chords sit behind a vocal.");
    addKnob ("WIDTH", "width", "Stereo Width: spreads low keys left and high keys right. 0 is mono (the tremolo still pans).");
    addKnob ("BEND", "bend_range", "Pitch wheel range in semitones.");
    addKnob ("OUTPUT", "output", "Output level.").slider.getProperties().set ("bipolar", true);

    if (auto* c = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter ("trem_mode"))) tremModeBox.addItemList (c->choices, 1);
    tremModeBox.setTooltip ("Stereo Pan swings the sound between the speakers; Mono pulses the level.");
    addAndMakeVisible (tremModeBox);
    tremModeAtt = std::make_unique<AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, "trem_mode", tremModeBox);

    addAndMakeVisible (pickupView);
    addAndMakeVisible (lamps);
    addAndMakeVisible (scope);

    keyboard.setAvailableRange (28, 103);
    keyboard.setLowestVisibleKey (36);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setKeyWidth ((W - 32) / 36.0f);
    addAndMakeVisible (keyboard);

    addAndMakeVisible (presetButton);
    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.setTooltip ("Presets");
    for (auto* b : { &prevButton, &nextButton, &saveButton }) addAndMakeVisible (*b);
    prevButton.onClick = [this] { proc.stepPreset (-1); };
    nextButton.onClick = [this] { proc.stepPreset (1); };
    saveButton.onClick = [this] { savePresetDialog(); };

    for (size_t i = 0; i < themes().size(); ++i) themeBox.addItem (themes()[i].name, (int) i + 1);
    themeBox.onChange = [this] { applyTheme (themeBox.getSelectedItemIndex()); };
    addAndMakeVisible (themeBox);
    themeBox.setTooltip ("UI theme");
    const float scales[] = { 0.75f, 1.0f, 1.25f, 1.5f };
    for (int i = 0; i < 4; ++i) scaleBox.addItem (String (roundToInt (scales[i] * 100)) + "%", i + 1);
    scaleBox.setSelectedItemIndex (proc.uiScale < 0.9f ? 0 : proc.uiScale < 1.1f ? 1 : proc.uiScale < 1.4f ? 2 : 3, dontSendNotification);
    scaleBox.onChange = [this, scales]
    {
        proc.uiScale = scales[jlimit (0, 3, scaleBox.getSelectedItemIndex())];
        if (onScaleChange) onScaleChange (proc.uiScale);
    };
    addAndMakeVisible (scaleBox);
    scaleBox.setTooltip ("UI size");

    voicesLabel.setJustificationType (Justification::centred);
    addAndMakeVisible (voicesLabel);

    themeBox.setSelectedItemIndex (jlimit (0, (int) themes().size() - 1, proc.themeIndex), dontSendNotification);
    applyTheme (themeBox.getSelectedItemIndex());
    setSize (W, H);
    startTimerHz (30);
}

TineRoomContent::~TineRoomContent()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

TineRoomContent::Knob& TineRoomContent::addKnob (const String& label, const char* paramId, const String& tip)
{
    auto k = std::make_unique<Knob>();
    k->label = label;
    k->slider.setName (label);
    k->slider.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    k->slider.setTextBoxStyle (Slider::TextBoxBelow, false, 96, 16);
    k->slider.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    k->slider.setTooltip (tip);
    addAndMakeVisible (k->slider);
    k->attach = std::make_unique<AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, paramId, k->slider);
    if (auto* p = proc.apvts.getParameter (paramId))
        k->slider.setDoubleClickReturnValue (true, p->convertFrom0to1 (p->getDefaultValue()));
    knobs.push_back (std::move (k));
    return *knobs.back();
}

TineRoomContent::Knob* TineRoomContent::knob (const String& label)
{
    for (auto& k : knobs) if (k->slider.getName() == label) return k.get();
    jassertfalse;
    return nullptr;
}

void TineRoomContent::placeKnobs (const std::vector<Knob*>& list, Rectangle<int> area)
{
    const int n = (int) list.size();
    const int w = area.getWidth() / jmax (1, n);
    for (int i = 0; i < n; ++i)
        list[(size_t) i]->slider.setBounds (Rectangle<int> (area.getX() + i * w, area.getY() + 16, w, area.getHeight() - 16).reduced (4, 0));
}

void TineRoomContent::resized()
{
    panels.clear();
    auto panel = [this] (const String& title, int x, int y, int w, int h) { panels.push_back ({ title, { x, y, w, h } }); return Rectangle<int> (x + 10, y + 26, w - 20, h - 34); };

    presetButton.setBounds (350, 18, 250, 32);
    prevButton.setBounds (314, 18, 32, 32);
    nextButton.setBounds (604, 18, 32, 32);
    saveButton.setBounds (642, 18, 60, 32);
    themeBox.setBounds (W - 240, 22, 130, 26);
    scaleBox.setBounds (W - 100, 22, 80, 26);

    const int knobH = 108;
    auto tine = panel ("TINE & PICKUP", 16, 70, 600, 150);
    placeKnobs ({ knob ("HARDNESS"), knob ("PICKUP"), knob ("BARK"), knob ("STRETCH") }, tine.withWidth (400).withHeight (knobH));
    pickupView.setBounds (tine.getX() + 408, tine.getY() + 2, tine.getWidth() - 408, tine.getHeight() - 4);
    auto env = panel ("ENVELOPE", 628, 70, 316, 150);
    placeKnobs ({ knob ("DECAY"), knob ("RELEASE") }, env.withWidth (200).withHeight (knobH));
    voicesLabel.setBounds (env.getX() + 204, env.getY() + 10, env.getWidth() - 204, 80);

    auto trem = panel ("TREMOLO", 16, 232, 330, 150);
    placeKnobs ({ knob ("RATE"), knob ("DEPTH") }, trem.withWidth (200).withHeight (knobH));
    lamps.setBounds (trem.getX() + 204, trem.getY() + 4, trem.getWidth() - 204, 64);
    tremModeBox.setBounds (trem.getX() + 208, trem.getY() + 78, trem.getWidth() - 212, 24);
    auto amp = panel ("AMP & OUTPUT", 358, 232, 586, 150);
    placeKnobs ({ knob ("DRIVE"), knob ("TONE"), knob ("WIDTH"), knob ("BEND"), knob ("OUTPUT") }, amp.withWidth (400).withHeight (knobH));
    scope.setBounds (amp.getX() + 408, amp.getY() + 2, amp.getWidth() - 408, amp.getHeight() - 4);

    keyboard.setBounds (16, 396, W - 32, H - 396 - 14);
    background = {};
}

void TineRoomContent::paint (Graphics& g)
{
    const auto& t = theme();
    if (background.isNull())
    {
        background = Image (Image::ARGB, W, H, true);
        Graphics bg (background);
        lnf.paintBackdrop (bg, W, H);
    }
    g.drawImageAt (background, 0, 0);

    const bool darkBg = t.bgTop.getPerceivedBrightness() < 0.5f;
    g.setColour (darkBg ? t.accent : t.text);
    g.setFont (Font (FontOptions (32.0f, Font::bold)).withExtraKerningFactor (0.14f));
    g.drawText ("TINE ROOM", 18, 10, 290, 40, Justification::centredLeft);
    g.setColour (darkBg ? Colours::white.withAlpha (0.6f) : t.textDim);
    g.setFont (Font (FontOptions (11.0f, Font::bold)).withExtraKerningFactor (0.2f));
    g.drawText ("ELECTRIC PIANO", 20, 46, 290, 14, Justification::centredLeft);

    for (const auto& p : panels)
    {
        auto r = p.bounds.toFloat();
        g.setColour (Colours::black.withAlpha (0.2f));
        g.fillRoundedRectangle (r.translated (0, 3), t.corner);
        g.setColour (t.panel);
        g.fillRoundedRectangle (r, t.corner);
        g.setColour (t.panelEdge);
        g.drawRoundedRectangle (r.reduced (0.5f), t.corner, 1.2f);
        g.setColour (t.accent);
        g.setFont (Font (FontOptions (12.0f, Font::bold)).withExtraKerningFactor (0.12f));
        g.drawText (p.title, p.bounds.getX() + 12, p.bounds.getY() + 6, p.bounds.getWidth() - 24, 16, Justification::centredLeft);
    }

    g.setFont (Font (FontOptions (11.0f, Font::bold)).withExtraKerningFactor (0.08f));
    for (const auto& k : knobs)
    {
        auto b = k->slider.getBounds();
        g.setColour (t.textDim);
        g.drawText (k->label, b.getX() - 6, b.getY() - 16, b.getWidth() + 12, 14, Justification::centred);
    }
}

void TineRoomContent::applyTheme (int index)
{
    index = jlimit (0, (int) themes().size() - 1, index);
    proc.themeIndex = index;
    lnf.setTheme (themes()[(size_t) index]);
    const auto& t = theme();
    for (auto& k : knobs)
    {
        k->slider.setColour (Slider::textBoxTextColourId, t.text);
        k->slider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    }
    voicesLabel.setColour (Label::textColourId, t.text);
    voicesLabel.setFont (Font (FontOptions (14.0f, Font::bold)));
    background = {};
    sendLookAndFeelChange();
    repaint();
}

void TineRoomContent::showPresetMenu()
{
    PopupMenu m;
    m.addSectionHeader ("Factory");
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i) m.addItem (i + 1, f[(size_t) i].name, true, proc.getPresetName() == String (f[(size_t) i].name));
    const auto users = proc.userPresets();
    if (! users.isEmpty())
    {
        m.addSectionHeader ("User");
        for (int i = 0; i < users.size(); ++i) m.addItem (1000 + i, users[i].getFileNameWithoutExtension());
    }
    m.addSeparator();
    m.addItem (2000, "Reveal preset folder");
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton), [this, users] (int r)
    {
        if (r >= 1 && r < 1000) proc.loadFactoryPreset (r - 1);
        else if (r >= 1000 && r < 2000) proc.loadUserPreset (users[r - 1000]);
        else if (r == 2000) { auto d = TineRoomProcessor::userPresetFolder(); d.createDirectory(); d.revealToUser(); }
    });
}

void TineRoomContent::savePresetDialog()
{
    saveWindow = std::make_unique<AlertWindow> ("Save preset", "Name:", MessageBoxIconType::NoIcon, this);
    saveWindow->addTextEditor ("name", proc.getPresetName());
    saveWindow->addButton ("Save", 1, KeyPress (KeyPress::returnKey));
    saveWindow->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    saveWindow->enterModalState (true, ModalCallbackFunction::create ([this] (int r)
    {
        if (r == 1 && saveWindow != nullptr) proc.saveUserPreset (saveWindow->getTextEditorContents ("name"));
        saveWindow.reset();
    }), false);
}

void TineRoomContent::timerCallback()
{
    pickupView.tick();
    lamps.repaint();
    scope.repaint();
    const auto name = proc.getPresetName();
    if (name != shownPreset) { shownPreset = name; presetButton.setButtonText (name); }
    const auto& e = proc.getEngine();
    String txt = String (e.activeVoices()) + " voices";
    if (e.sustainDown()) txt << "\nPEDAL";
    voicesLabel.setText (txt, dontSendNotification);
}

// ---- Editor ----------------------------------------------------------------------------------

TineRoomEditor::TineRoomEditor (TineRoomProcessor& p) : AudioProcessorEditor (p), proc (p), content (p)
{
    addAndMakeVisible (content);
    content.onScaleChange = [this] (float s) { setScale (s); };
    setScale (proc.uiScale);
}

void TineRoomEditor::setScale (float s)
{
    content.setTransform (AffineTransform::scale (s));
    setSize (roundToInt (TineRoomContent::W * s), roundToInt (TineRoomContent::H * s));
}

void TineRoomEditor::resized() { content.setBounds (0, 0, TineRoomContent::W, TineRoomContent::H); }
} // namespace tr
