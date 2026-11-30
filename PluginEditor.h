#pragma once
#include "PluginProcessor.h"
#include <array>
#include <functional>
#include <memory>
#include <vector>

// Estilo oscuro: fondo negro, paneles grises, perillas de metal con LEDs verdes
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

    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour& backgroundColour,
                               bool shouldDrawButtonAsHighlighted, bool shouldDrawButtonAsDown) override;
};

// Pantalla: osciloscopio con el sonido de salida + lectura de la perilla que mueves
class LcdComponent : public juce::Component
{
public:
    void setScope (const std::vector<float>& newScope)
    {
        scope = newScope;
        repaint();
    }

    void flash (const juce::String& name, const juce::String& value)
    {
        flashName = name;
        flashValue = value;
        flashUntil = juce::Time::getMillisecondCounterHiRes() + 1800.0;
        repaint();
    }

    void setPresetName (const juce::String& newName)
    {
        presetName = newName;
        repaint();
    }

    void paint (juce::Graphics&) override;

private:
    std::vector<float> scope;
    juce::String flashName, flashValue, presetName { "Init" };
    double flashUntil = 0.0;
};

class Acid303Editor : public juce::AudioProcessorEditor,
                      private juce::Timer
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

    void timerCallback() override;

    Knob* addKnob (const juce::String& paramId, const juce::String& labelText,
                   const juce::String& lcdName, std::function<juce::String (double)> fmt);
    void layoutKnobs (juce::Rectangle<int> area, std::initializer_list<Knob*> items, int cols);
    void drawPanel (juce::Graphics&, const Panel&);

    void rebuildPresetList();
    void stepPreset (int direction);
    void askPresetNameAndSave();
    void saveCurrentPreset (juce::String name);

    Acid303Processor& proc;
    RetroLookAndFeel laf;
    LcdComponent lcd;

    std::vector<std::unique_ptr<Knob>> knobs;
    Knob *cutoff = nullptr, *reso = nullptr, *envmod = nullptr, *decay = nullptr;
    Knob *accent = nullptr, *slide = nullptr, *dist = nullptr, *volume = nullptr;
    Knob *tune = nullptr, *sub = nullptr, *thick = nullptr, *drift = nullptr;
    Knob *dmix = nullptr, *dfb = nullptr, *rsize = nullptr, *rmix = nullptr;

    juce::ComboBox waveBox, delayTimeBox, presetBox;
    juce::TextButton prevBtn { "<" }, nextBtn { ">" }, saveBtn { "SAVE" };
    std::unique_ptr<ComboBoxAttachment> waveAtt, delayTimeAtt;

    juce::Array<juce::File> userFiles;
    juce::Component::SafePointer<juce::AlertWindow> saveWindow;

    std::vector<float> scopeSnap, scopeWindow;

    std::array<Panel, 5> panels;
    juce::Rectangle<int> logoRect, captionRect;
    juce::Image background;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Acid303Editor)
};
