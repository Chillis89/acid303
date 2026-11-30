#pragma once
#include "PluginProcessor.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

// Estilo "Retro": panel gris claro, perillas de hardware, pantalla LCD azul
class RetroLookAndFeel : public juce::LookAndFeel_V4
{
public:
    RetroLookAndFeel();

    void drawRotarySlider (juce::Graphics&, int x, int y, int width, int height,
                           float sliderPosProportional, float rotaryStartAngle,
                           float rotaryEndAngle, juce::Slider&) override;

    void drawComboBox (juce::Graphics&, int width, int height, bool isButtonDown,
                       int buttonX, int buttonY, int buttonW, int buttonH,
                       juce::ComboBox&) override;
};

class LcdComponent : public juce::Component
{
public:
    void setReadout (const juce::String& newName, const juce::String& newValue)
    {
        name = newName;
        value = newValue;
        repaint();
    }

    void paint (juce::Graphics&) override;

private:
    juce::String name { "READY" }, value;
};

class Acid303Editor : public juce::AudioProcessorEditor
{
public:
    explicit Acid303Editor (Acid303Processor&);
    ~Acid303Editor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAttachment   = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboBoxAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<SliderAttachment> attachment;
    };

    struct Panel
    {
        juce::String title;
        juce::Rectangle<int> bounds;
        int reserveRight = 0;
    };

    Knob* addKnob (const juce::String& paramId, const juce::String& labelText,
                   const juce::String& lcdName, std::function<juce::String (double)> fmt);
    void layoutKnobs (juce::Rectangle<int> area, std::initializer_list<Knob*> items, int cols);
    void drawPanel (juce::Graphics&, const Panel&);

    Acid303Processor& proc;
    RetroLookAndFeel laf;
    LcdComponent lcd;

    std::vector<std::unique_ptr<Knob>> knobs;
    Knob *cutoff = nullptr, *reso = nullptr, *envmod = nullptr, *decay = nullptr;
    Knob *accent = nullptr, *slide = nullptr, *dist = nullptr, *volume = nullptr;
    Knob *tune = nullptr, *sub = nullptr, *thick = nullptr, *drift = nullptr;
    Knob *dmix = nullptr, *dfb = nullptr, *rsize = nullptr, *rmix = nullptr;

    juce::ComboBox waveBox, delayTimeBox;
    std::unique_ptr<ComboBoxAttachment> waveAtt, delayTimeAtt;

    std::array<Panel, 5> panels;
    juce::Rectangle<int> logoRect, captionRect;
    juce::Image background;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Acid303Editor)
};
