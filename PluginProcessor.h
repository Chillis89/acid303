#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <array>
#include <atomic>
#include <vector>
#include <utility>

// Filtro ladder de 4 polos (24 dB/oct) con saturación tanh, 2x sobremuestreo interno
struct LadderFilter303
{
    float s[4] { 0, 0, 0, 0 };
    float t[4] { 0, 0, 0, 0 };

    void reset() { for (int i = 0; i < 4; ++i) s[i] = t[i] = 0.0f; }

    float tick (float in, float g, float k)
    {
        for (int os = 0; os < 2; ++os)
        {
            const float x = std::tanh (in - k * s[3]);
            s[0] += g * (x    - t[0]); t[0] = std::tanh (s[0]);
            s[1] += g * (t[0] - t[1]); t[1] = std::tanh (s[1]);
            s[2] += g * (t[1] - t[2]); t[2] = std::tanh (s[2]);
            s[3] += g * (t[2] - t[3]); t[3] = std::tanh (s[3]);
        }
        return s[3];
    }
};

class Acid303Processor : public juce::AudioProcessor
{
public:
    Acid303Processor();
    ~Acid303Processor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "MAZVA"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 2.0; }

    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return "Default"; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    // Presets
    static juce::StringArray getFactoryPresetNames();
    void loadFactoryPreset (int index);
    juce::File getUserPresetDir() const;
    juce::Array<juce::File> getUserPresetFiles() const;
    bool saveUserPreset (const juce::String& name);
    bool loadUserPreset (const juce::File& file);
    juce::String getCurrentPresetName() const { return currentPresetName; }

    // Osciloscopio de la pantalla: copia las últimas muestras de salida en orden cronológico
    void copyScope (float* dest, int numToCopy) const;

    juce::AudioProcessorValueTreeState apvts;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    void noteOn (int note, int velocity);
    void noteOff (int note);

    double sr = 44100.0;

    // Voz monofónica
    std::vector<std::pair<int, int>> held; // nota, velocidad
    bool gate = false;
    bool accented = false;
    float targetFreq = 110.0f, curFreq = 110.0f, glideCoef = 1.0f;
    float phase = 0.0f, phase2 = 0.0f, subPhase = 0.0f;
    float ampEnv = 0.0f, filtEnv = 0.0f;

    // Deriva analógica
    juce::Random rng;
    float driftTarget = 0.0f, driftState = 0.0f;
    int driftCounter = 0;

    LadderFilter303 filter;

    // Delay ping-pong
    std::vector<float> delayBufL, delayBufR;
    int writePos = 0;
    float delaySmooth = -1.0f;
    float fbLpL = 0.0f, fbLpR = 0.0f;

    // Reverb
    juce::Reverb reverb;

    // Presets
    juce::String currentPresetName { "Init" };

    // Buffer circular para el osciloscopio
    static constexpr int scopeSize = 4096;
    std::array<std::atomic<float>, scopeSize> scopeBuf;
    std::atomic<int> scopeWrite { 0 };
};
