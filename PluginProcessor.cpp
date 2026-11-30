#include "PluginProcessor.h"
#include <cmath>

namespace
{
    inline float polyBlep (float t, float dt)
    {
        if (t < dt)        { t /= dt;           return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }
}

Acid303Processor::Acid303Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout Acid303Processor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Waveform",
                                                         StringArray { "Saw", "Square" }, 0));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "tune", 1 }, "Tune (cents)",
                                                        NormalisableRange<float> (-100.0f, 100.0f, 0.1f), 0.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Cutoff",
                                                        NormalisableRange<float> (40.0f, 8000.0f, 0.1f, 0.3f), 400.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "reso", 1 }, "Resonance",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.65f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "envmod", 1 }, "Env Mod",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Decay (s)",
                                                        NormalisableRange<float> (0.05f, 2.0f, 0.001f, 0.5f), 0.3f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "accent", 1 }, "Accent",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.6f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "slide", 1 }, "Slide Time (ms)",
                                                        NormalisableRange<float> (10.0f, 300.0f, 1.0f), 60.0f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "dist", 1 }, "Distortion",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.2f));
    p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume",
                                                        NormalisableRange<float> (0.0f, 1.0f, 0.001f), 0.7f));

    return { p.begin(), p.end() };
}

void Acid303Processor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    filter.reset();
    held.clear();
    gate = false;
    ampEnv = filtEnv = 0.0f;
    phase = 0.0f;
}

bool Acid303Processor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void Acid303Processor::noteOn (int note, int velocity)
{
    const bool legato = ! held.empty();   // nota nueva con otra todavía pulsada = slide
    held.push_back ({ note, velocity });

    const float tuneCents = *apvts.getRawParameterValue ("tune");
    targetFreq = 440.0f * std::pow (2.0f, ((float) note - 69.0f + tuneCents / 100.0f) / 12.0f);
    accented = velocity >= 100;

    if (legato && gate)
    {
        const float slideMs = *apvts.getRawParameterValue ("slide");
        glideCoef = 1.0f - std::exp (-1.0f / (slideMs * 0.001f * (float) sr));
        // sin retrigger de envolventes
    }
    else
    {
        curFreq = targetFreq;
        glideCoef = 1.0f;
        filtEnv = 1.0f;
    }
    gate = true;
}

void Acid303Processor::noteOff (int note)
{
    for (auto it = held.begin(); it != held.end(); ++it)
        if (it->first == note) { held.erase (it); break; }

    if (held.empty())
    {
        gate = false;
    }
    else
    {
        // volver a la última nota pulsada, sin retrigger
        const int n = held.back().first;
        const float tuneCents = *apvts.getRawParameterValue ("tune");
        targetFreq = 440.0f * std::pow (2.0f, ((float) n - 69.0f + tuneCents / 100.0f) / 12.0f);
    }
}

void Acid303Processor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    buffer.clear();

    const int   wave    = (int) *apvts.getRawParameterValue ("wave");
    const float cutoff  = *apvts.getRawParameterValue ("cutoff");
    const float reso    = *apvts.getRawParameterValue ("reso");
    const float envMod  = *apvts.getRawParameterValue ("envmod");
    const float decay   = *apvts.getRawParameterValue ("decay");
    const float accentA = *apvts.getRawParameterValue ("accent");
    const float dist    = *apvts.getRawParameterValue ("dist");
    const float volume  = *apvts.getRawParameterValue ("volume");

    const float k = juce::jmin (3.95f, 4.0f * reso);
    const float inGain = 1.0f + reso * 0.6f;

    const float ampAtk  = 1.0f - std::exp (-1.0f / (0.002f * (float) sr));
    const float ampRel  = std::exp (-1.0f / (0.012f * (float) sr));
    const float maxCut  = juce::jmin (14000.0f, 0.45f * 2.0f * (float) sr);

    auto it = midi.begin();

    auto* L = buffer.getWritePointer (0);
    auto* R = numCh > 1 ? buffer.getWritePointer (1) : nullptr;

    for (int i = 0; i < numSamples; ++i)
    {
        while (it != midi.end() && (*it).samplePosition <= i)
        {
            const auto m = (*it).getMessage();
            if (m.isNoteOn())            noteOn (m.getNoteNumber(), m.getVelocity());
            else if (m.isNoteOff())      noteOff (m.getNoteNumber());
            else if (m.isAllNotesOff() || m.isAllSoundOff()) { held.clear(); gate = false; }
            ++it;
        }

        // Glide
        curFreq += (targetFreq - curFreq) * glideCoef;

        // Oscilador (PolyBLEP)
        const float dt = juce::jlimit (0.0001f, 0.45f, curFreq / (float) sr);
        float osc;
        if (wave == 0)
        {
            osc = 2.0f * phase - 1.0f - polyBlep (phase, dt);
        }
        else
        {
            osc = phase < 0.5f ? 1.0f : -1.0f;
            osc += polyBlep (phase, dt);
            osc -= polyBlep (std::fmod (phase + 0.5f, 1.0f), dt);
        }
        phase += dt;
        if (phase >= 1.0f) phase -= 1.0f;

        // Envolventes
        if (gate) ampEnv += (1.0f - ampEnv) * ampAtk;
        else      ampEnv *= ampRel;

        const float tau = (accented ? decay * 0.4f : decay) / 3.0f;
        filtEnv *= std::exp (-1.0f / (juce::jmax (0.005f, tau) * (float) sr));

        // Filtro
        const float envAmt = envMod * (accented ? 1.0f + accentA * 0.8f : 1.0f);
        float fc = cutoff * std::exp2 (envAmt * filtEnv * 5.0f);
        fc = juce::jlimit (20.0f, maxCut, fc);
        const float g = 1.0f - std::exp (-2.0f * juce::MathConstants<float>::pi * fc / (2.0f * (float) sr));

        float y = filter.tick (osc * inGain, g, k);

        // Distorsión
        const float drive = 1.0f + dist * 8.0f;
        y = std::tanh (y * drive) / std::tanh (drive * 0.7f + 0.3f);

        const float accentGain = accented ? 1.0f + accentA * 0.6f : 1.0f;
        const float out = y * ampEnv * accentGain * volume * 0.6f;

        L[i] = out;
        if (R != nullptr) R[i] = out;
    }
}

juce::AudioProcessorEditor* Acid303Processor::createEditor()
{
    return new juce::GenericAudioProcessorEditor (*this);
}

void Acid303Processor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void Acid303Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Acid303Processor();
}
