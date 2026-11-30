#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <algorithm>
#include <cmath>

namespace
{
    inline float polyBlep (float t, float dt)
    {
        if (t < dt)        { t /= dt;             return t + t - t * t - 1.0f; }
        if (t > 1.0f - dt) { t = (t - 1.0f) / dt; return t * t + t + t + 1.0f; }
        return 0.0f;
    }

    inline float readDelay (const std::vector<float>& buf, int writePos, float delaySamples)
    {
        const int size = (int) buf.size();
        float readPos = (float) writePos - delaySamples;
        while (readPos < 0.0f) readPos += (float) size;
        int i0 = (int) readPos;
        if (i0 >= size) i0 -= size;
        const int i1 = (i0 + 1) % size;
        const float fr = readPos - (float) i0;
        return buf[(size_t) i0] * (1.0f - fr) + buf[(size_t) i1] * fr;
    }

    // Presets de fábrica: lo que no se menciona vuelve al valor por defecto
    struct FactoryPreset
    {
        const char* name;
        std::vector<std::pair<const char*, float>> values;
    };

    const std::vector<FactoryPreset>& factoryPresets()
    {
        static const std::vector<FactoryPreset> presets =
        {
            { "Init", {} },

            { "Classic Acid",
              { { "wave", 0.0f }, { "cutoff", 350.0f }, { "reso", 0.80f }, { "envmod", 0.70f },
                { "decay", 0.25f }, { "accent", 0.70f }, { "slide", 80.0f }, { "dist", 0.35f },
                { "sub", 0.15f }, { "thick", 0.10f }, { "drift", 0.20f },
                { "dmix", 0.20f }, { "dtime", 2.0f }, { "dfb", 0.35f }, { "rmix", 0.10f } } },

            { "Squelch",
              { { "wave", 0.0f }, { "cutoff", 220.0f }, { "reso", 0.92f }, { "envmod", 0.85f },
                { "decay", 0.18f }, { "accent", 0.85f }, { "slide", 60.0f }, { "dist", 0.50f },
                { "sub", 0.20f }, { "thick", 0.20f }, { "drift", 0.25f },
                { "dmix", 0.25f }, { "dtime", 2.0f }, { "dfb", 0.40f }, { "rmix", 0.12f } } },

            { "Techno Rumble",
              { { "wave", 1.0f }, { "cutoff", 160.0f }, { "reso", 0.45f }, { "envmod", 0.35f },
                { "decay", 0.40f }, { "accent", 0.40f }, { "slide", 90.0f }, { "dist", 0.45f },
                { "sub", 0.70f }, { "thick", 0.40f }, { "drift", 0.15f },
                { "dmix", 0.15f }, { "dtime", 1.0f }, { "dfb", 0.30f },
                { "rsize", 0.70f }, { "rmix", 0.25f } } },

            { "Hard Stab",
              { { "wave", 1.0f }, { "cutoff", 900.0f }, { "reso", 0.60f }, { "envmod", 0.80f },
                { "decay", 0.15f }, { "accent", 0.90f }, { "slide", 40.0f }, { "dist", 0.60f },
                { "sub", 0.25f }, { "thick", 0.50f }, { "drift", 0.20f },
                { "dmix", 0.30f }, { "dtime", 1.0f }, { "dfb", 0.50f }, { "rmix", 0.20f } } },

            { "Deep Dub",
              { { "wave", 0.0f }, { "cutoff", 250.0f }, { "reso", 0.55f }, { "envmod", 0.40f },
                { "decay", 0.60f }, { "accent", 0.30f }, { "slide", 120.0f }, { "dist", 0.15f },
                { "sub", 0.50f }, { "thick", 0.30f }, { "drift", 0.35f },
                { "dmix", 0.40f }, { "dtime", 3.0f }, { "dfb", 0.55f },
                { "rsize", 0.80f }, { "rmix", 0.35f } } }
        };
        return presets;
    }
}

Acid303Processor::Acid303Processor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
    for (auto& s : scopeBuf)
        s.store (0.0f);
}

juce::AudioProcessorValueTreeState::ParameterLayout Acid303Processor::createLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;

    auto addF = [&p] (const char* id, const char* name, float lo, float hi, float step, float skew, float def)
    {
        p.push_back (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name,
                                                            NormalisableRange<float> (lo, hi, step, skew), def));
    };

    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "wave", 1 }, "Waveform",
                                                         StringArray { "Saw", "Square" }, 0));
    addF ("tune",   "Tune (cents)",    -100.0f, 100.0f, 0.1f, 1.0f, 0.0f);
    addF ("cutoff", "Cutoff",          40.0f, 8000.0f, 0.1f, 0.3f, 400.0f);
    addF ("reso",   "Resonance",       0.0f, 1.0f, 0.001f, 1.0f, 0.65f);
    addF ("envmod", "Env Mod",         0.0f, 1.0f, 0.001f, 1.0f, 0.6f);
    addF ("decay",  "Decay (s)",       0.05f, 2.0f, 0.001f, 0.5f, 0.3f);
    addF ("accent", "Accent",          0.0f, 1.0f, 0.001f, 1.0f, 0.6f);
    addF ("slide",  "Slide Time (ms)", 10.0f, 300.0f, 1.0f, 1.0f, 60.0f);
    addF ("dist",   "Drive",           0.0f, 1.0f, 0.001f, 1.0f, 0.3f);
    addF ("volume", "Volume",          0.0f, 1.0f, 0.001f, 1.0f, 0.7f);

    // Textura
    addF ("sub",    "Sub",             0.0f, 1.0f, 0.001f, 1.0f, 0.35f);
    addF ("thick",  "Thick",           0.0f, 1.0f, 0.001f, 1.0f, 0.3f);
    addF ("drift",  "Drift",           0.0f, 1.0f, 0.001f, 1.0f, 0.25f);

    // Delay
    p.push_back (std::make_unique<AudioParameterChoice> (ParameterID { "dtime", 1 }, "Delay Time",
                                                         StringArray { "Time 1/16", "Time 1/8", "Time 3/16", "Time 1/4" }, 2));
    addF ("dmix",   "Delay Mix",       0.0f, 1.0f, 0.001f, 1.0f, 0.25f);
    addF ("dfb",    "Delay Feedback",  0.0f, 0.9f, 0.001f, 1.0f, 0.4f);

    // Reverb
    addF ("rsize",  "Reverb Size",     0.0f, 1.0f, 0.001f, 1.0f, 0.5f);
    addF ("rmix",   "Reverb Mix",      0.0f, 1.0f, 0.001f, 1.0f, 0.15f);

    return { p.begin(), p.end() };
}

void Acid303Processor::prepareToPlay (double sampleRate, int)
{
    sr = sampleRate;
    filter.reset();
    held.clear();
    gate = false;
    ampEnv = filtEnv = 0.0f;
    phase = phase2 = subPhase = 0.0f;
    driftState = driftTarget = 0.0f;
    driftCounter = 0;

    const int delaySize = (int) (sr * 2.5) + 8;
    delayBufL.assign ((size_t) delaySize, 0.0f);
    delayBufR.assign ((size_t) delaySize, 0.0f);
    writePos = 0;
    delaySmooth = -1.0f;
    fbLpL = fbLpR = 0.0f;

    reverb.setSampleRate (sr);
    reverb.reset();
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

    if (delayBufL.empty())
        return;

    const int   wave    = (int) *apvts.getRawParameterValue ("wave");
    const float cutoff  = *apvts.getRawParameterValue ("cutoff");
    const float reso    = *apvts.getRawParameterValue ("reso");
    const float envMod  = *apvts.getRawParameterValue ("envmod");
    const float decay   = *apvts.getRawParameterValue ("decay");
    const float accentA = *apvts.getRawParameterValue ("accent");
    const float dist    = *apvts.getRawParameterValue ("dist");
    const float volume  = *apvts.getRawParameterValue ("volume");
    const float subAmt  = *apvts.getRawParameterValue ("sub");
    const float thick   = *apvts.getRawParameterValue ("thick");
    const float drift   = *apvts.getRawParameterValue ("drift");
    const int   dIdx    = (int) *apvts.getRawParameterValue ("dtime");
    const float dMix    = *apvts.getRawParameterValue ("dmix");
    const float dFb     = *apvts.getRawParameterValue ("dfb");
    const float rSize   = *apvts.getRawParameterValue ("rsize");
    const float rMix    = *apvts.getRawParameterValue ("rmix");

    // Tempo del host para el delay
    double bpm = 125.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm())
                bpm = *b;
    if (bpm < 40.0 || bpm > 400.0) bpm = 125.0;

    static const float beats[4] = { 0.25f, 0.5f, 0.75f, 1.0f };
    const int delaySize = (int) delayBufL.size();
    float delayTarget = beats[juce::jlimit (0, 3, dIdx)] * (float) (60.0 / bpm * sr);
    delayTarget = juce::jlimit (2.0f, (float) (delaySize - 4), delayTarget);
    if (delaySmooth < 0.0f) delaySmooth = delayTarget;

    const float k = juce::jmin (3.95f, 4.0f * reso);
    const float inGain = 1.0f + reso * 0.6f;

    const float ampAtk  = 1.0f - std::exp (-1.0f / (0.002f * (float) sr));
    const float ampRel  = std::exp (-1.0f / (0.012f * (float) sr));
    const float maxCut  = juce::jmin (14000.0f, 0.45f * 2.0f * (float) sr);
    const float driftCoef = 1.0f - std::exp (-1.0f / (0.4f * (float) sr));

    auto gen = [wave] (float& ph, float dt)
    {
        float v;
        if (wave == 0)
        {
            v = 2.0f * ph - 1.0f - polyBlep (ph, dt);
        }
        else
        {
            v = ph < 0.5f ? 1.0f : -1.0f;
            v += polyBlep (ph, dt);
            v -= polyBlep (std::fmod (ph + 0.5f, 1.0f), dt);
        }
        ph += dt;
        if (ph >= 1.0f) ph -= 1.0f;
        return v;
    };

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

        // Deriva analógica (afinación que flota lentamente)
        if (--driftCounter <= 0)
        {
            driftTarget = rng.nextFloat() * 2.0f - 1.0f;
            driftCounter = (int) (sr * 0.15);
        }
        driftState += (driftTarget - driftState) * driftCoef;
        const float pitchMul = 1.0f + drift * 0.006f * driftState;

        const float f  = curFreq * pitchMul;
        const float dt = juce::jlimit (0.0001f, 0.45f, f / (float) sr);

        // Osciladores: principal + segundo desafinado ("thick") + sub una octava abajo
        const float o1 = gen (phase, dt);
        const float o2 = gen (phase2, juce::jmin (0.45f, dt * (1.0f + thick * 0.012f)));

        subPhase += dt * 0.5f;
        if (subPhase >= 1.0f) subPhase -= 1.0f;
        const float sub = std::sin (juce::MathConstants<float>::twoPi * subPhase);

        const float osc = (o1 + thick * 0.7f * o2 + subAmt * 0.9f * sub)
                          / (1.0f + thick * 0.35f + subAmt * 0.3f);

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
        const float dry = y * ampEnv * accentGain * volume * 0.35f;

        // Delay ping-pong con feedback oscurecido
        delaySmooth += (delayTarget - delaySmooth) * 0.0005f;
        const float dl = readDelay (delayBufL, writePos, delaySmooth);
        const float dr = readDelay (delayBufR, writePos, delaySmooth);
        fbLpL += 0.4f * (dl - fbLpL);
        fbLpR += 0.4f * (dr - fbLpR);
        delayBufL[(size_t) writePos] = dry + dFb * fbLpR;
        delayBufR[(size_t) writePos] = dFb * fbLpL;
        if (++writePos >= delaySize) writePos = 0;

        const float outL = std::tanh (dry + dl * dMix);
        const float outR = std::tanh (dry + dr * dMix);

        L[i] = outL;
        if (R != nullptr) R[i] = outR;
    }

    // Reverb
    juce::Reverb::Parameters rp;
    rp.roomSize   = 0.3f + 0.65f * rSize;
    rp.damping    = 0.5f;
    rp.wetLevel   = rMix * 0.35f;
    rp.dryLevel   = 1.0f - rMix * 0.25f;
    rp.width      = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters (rp);

    if (R != nullptr) reverb.processStereo (L, R, numSamples);
    else              reverb.processMono (L, numSamples);

    // Alimentar el osciloscopio con la salida final
    int w = scopeWrite.load (std::memory_order_relaxed);
    for (int i = 0; i < numSamples; ++i)
    {
        const float s = R != nullptr ? 0.5f * (L[i] + R[i]) : L[i];
        scopeBuf[(size_t) ((w + i) & (scopeSize - 1))].store (s, std::memory_order_relaxed);
    }
    scopeWrite.store ((w + numSamples) & (scopeSize - 1), std::memory_order_release);
}

void Acid303Processor::copyScope (float* dest, int numToCopy) const
{
    numToCopy = juce::jlimit (1, scopeSize, numToCopy);
    const int w = scopeWrite.load (std::memory_order_acquire);
    for (int k = 0; k < numToCopy; ++k)
        dest[k] = scopeBuf[(size_t) ((w - numToCopy + k) & (scopeSize - 1))].load (std::memory_order_relaxed);
}

//==============================================================================
// Presets

juce::StringArray Acid303Processor::getFactoryPresetNames()
{
    juce::StringArray names;
    for (const auto& p : factoryPresets())
        names.add (p.name);
    return names;
}

void Acid303Processor::loadFactoryPreset (int index)
{
    const auto& list = factoryPresets();
    if (index < 0 || index >= (int) list.size())
        return;

    // Primero todo a valores por defecto
    for (auto* prm : getParameters())
        if (auto* rp = dynamic_cast<juce::RangedAudioParameter*> (prm))
            rp->setValueNotifyingHost (rp->getDefaultValue());

    for (const auto& v : list[(size_t) index].values)
        if (auto* rp = apvts.getParameter (v.first))
            rp->setValueNotifyingHost (rp->convertTo0to1 (v.second));

    currentPresetName = list[(size_t) index].name;
}

juce::File Acid303Processor::getUserPresetDir() const
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
               .getChildFile ("MAZVA")
               .getChildFile ("Presets");
}

juce::Array<juce::File> Acid303Processor::getUserPresetFiles() const
{
    auto dir = getUserPresetDir();
    juce::Array<juce::File> files;
    if (dir.isDirectory())
        files = dir.findChildFiles (juce::File::findFiles, false, "*.mazvapreset");

    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
    {
        return a.getFileName().compareIgnoreCase (b.getFileName()) < 0;
    });
    return files;
}

bool Acid303Processor::saveUserPreset (const juce::String& name)
{
    auto dir = getUserPresetDir();
    if (! dir.createDirectory().wasOk())
        return false;

    const auto legal = juce::File::createLegalFileName (name.trim());
    if (legal.isEmpty())
        return false;

    auto file = dir.getChildFile (legal + ".mazvapreset");

    apvts.state.setProperty ("presetName", legal, nullptr);
    if (auto xml = apvts.copyState().createXml())
    {
        if (xml->writeTo (file))
        {
            currentPresetName = legal;
            return true;
        }
    }
    return false;
}

bool Acid303Processor::loadUserPreset (const juce::File& file)
{
    if (auto xml = juce::XmlDocument::parse (file))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPresetName = file.getFileNameWithoutExtension();
            return true;
        }
    }
    return false;
}

//==============================================================================
juce::AudioProcessorEditor* Acid303Processor::createEditor()
{
    return new Acid303Editor (*this);
}

void Acid303Processor::getStateInformation (juce::MemoryBlock& destData)
{
    apvts.state.setProperty ("presetName", currentPresetName, nullptr);
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void Acid303Processor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (xml->hasTagName (apvts.state.getType()))
        {
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
            currentPresetName = apvts.state.getProperty ("presetName", "Init").toString();
        }
    }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new Acid303Processor();
}
