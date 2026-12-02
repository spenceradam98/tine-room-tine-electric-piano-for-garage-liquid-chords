#pragma once

#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "Themes.h"

namespace tr
{
class TineRoomContent;

// Draws the pickup's transfer curve for the current Pickup Position and Bark, with the swing
// of a soft and a hard note marked: you can see the bell (symmetric) turn into the bark.
class PickupView : public juce::Component, public juce::SettableTooltipClient
{
public:
    PickupView (TineRoomProcessor&, TineRoomContent&);
    void paint (juce::Graphics&) override;
    void tick();
private:
    TineRoomProcessor& proc;
    TineRoomContent& owner;
    float shownPickup = -1, shownBark = -1;
};

// Two lamps that follow the tremolo: they swap in Stereo Pan mode and pulse together in Mono.
class TremoloLamps : public juce::Component, public juce::SettableTooltipClient
{
public:
    TremoloLamps (TineRoomProcessor& p, TineRoomContent& o);
    void paint (juce::Graphics&) override;
private:
    TineRoomProcessor& proc;
    TineRoomContent& owner;
};

class Scope : public juce::Component
{
public:
    Scope (TineRoomProcessor& p, TineRoomContent& o) : proc (p), owner (o) {}
    void paint (juce::Graphics&) override;
private:
    TineRoomProcessor& proc;
    TineRoomContent& owner;
    std::array<float, 2048> buf {};
};

class TineRoomContent : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 960, H = 600;

    explicit TineRoomContent (TineRoomProcessor&);
    ~TineRoomContent() override;

    void paint (juce::Graphics&) override;
    void resized() override;
    const Theme& theme() const { return lnf.theme(); }
    void refreshNow() { timerCallback(); }
    std::function<void (float)> onScaleChange;

private:
    struct Knob
    {
        juce::String label;
        juce::Slider slider;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attach;
    };
    struct Panel { juce::String title; juce::Rectangle<int> bounds; };

    Knob& addKnob (const juce::String& label, const char* paramId, const juce::String& tip);
    void placeKnobs (const std::vector<Knob*>&, juce::Rectangle<int> area);
    void applyTheme (int index);
    void showPresetMenu();
    void savePresetDialog();
    void timerCallback() override;
    Knob* knob (const juce::String& label);

    TineRoomProcessor& proc;
    TineLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Panel> panels;
    PickupView pickupView;
    TremoloLamps lamps;
    Scope scope;
    juce::MidiKeyboardComponent keyboard;

    juce::ComboBox tremModeBox, themeBox, scaleBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> tremModeAtt;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };
    juce::Label voicesLabel;

    juce::Image background;
    juce::String shownPreset;
    std::unique_ptr<juce::AlertWindow> saveWindow;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TineRoomContent)
};

class TineRoomEditor : public juce::AudioProcessorEditor
{
public:
    explicit TineRoomEditor (TineRoomProcessor&);
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    TineRoomContent& getContent() { return content; }
    void setScale (float s);

private:
    TineRoomProcessor& proc;
    TineRoomContent content;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TineRoomEditor)
};
} // namespace tr
