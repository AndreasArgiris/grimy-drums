#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace grimy;

namespace
{
juce::String formatValue (const ParamDef& d, float v)
{
    const juce::String unit (d.unit);
    const juce::String id (d.id);

    if (id == "bits")    return v >= 23.5f ? "OFF" : juce::String (v, v == std::round (v) ? 0 : 1) + "-bit";
    if (id == "rate")    return v >= 47900.0f ? "OFF" : juce::String (v / 1000.0f, 2) + " kHz";
    if (id == "lpf" || id == "compKey") if (v >= 19900.0f) return "OFF";
    if (id == "hpf")     if (v <= 20.5f) return "OFF";
    if (id == "pitch")   return (v > 0 ? "+" : "") + juce::String (v, 1) + " st";

    if (unit == "Hz")  return v >= 1000.0f ? juce::String (v / 1000.0f, v >= 10000.0f ? 1 : 2) + " kHz"
                                           : juce::String (juce::roundToInt (v)) + " Hz";
    if (unit == "dB")  return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB";
    if (unit == "%")   return juce::String (v, (d.max <= 3.0f) ? 1 : 0) + "%";
    if (unit == "ms")  return juce::String (v, v < 10.0f ? 1 : 0) + " ms";
    if (unit == "s")   return juce::String (v, 2) + " s";
    if (unit == ":1")  return juce::String (v, 1) + ":1";
    return juce::String (v, 2);
}

float parseValue (const juce::String& text)
{
    auto t = text.trim().toLowerCase();
    if (t == "off") return std::numeric_limits<float>::quiet_NaN();
    float v = t.getFloatValue();
    if (t.contains ("k")) v *= 1000.0f;
    return v;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout GrimyDrumsProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;
    const auto* defs = paramDefs();

    for (int i = 0; i < NumParams; ++i)
    {
        const auto& d = defs[i];
        const juce::ParameterID pid { d.id, 1 };

        if (d.type == PType::Bool)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (pid, d.name, d.def > 0.5f));
        }
        else if (d.type == PType::Choice)
        {
            layout.add (std::make_unique<juce::AudioParameterChoice> (pid, d.name,
                            juce::StringArray::fromTokens (d.choices, "|", ""), (int) d.def));
        }
        else
        {
            juce::NormalisableRange<float> range (d.min, d.max);
            if (d.centre > 0.0f && d.centre > d.min && d.centre < d.max) range.setSkewForCentre (d.centre);
            const ParamDef* dp = &d;
            auto attrs = juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([dp] (float v, int) { return formatValue (*dp, v); })
                .withValueFromStringFunction ([dp] (const juce::String& s)
                {
                    const float v = parseValue (s);
                    if (std::isnan (v)) return juce::String (dp->id) == "hpf" ? dp->min : dp->max;
                    return juce::jlimit (dp->min, dp->max, v);
                })
                .withLabel (d.unit);
            layout.add (std::make_unique<juce::AudioParameterFloat> (pid, d.name, range, d.def, attrs));
        }
    }
    return layout;
}

GrimyDrumsProcessor::GrimyDrumsProcessor()
    : AudioProcessor (BusesProperties()
                        .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                        .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GRIMY", createLayout())
{
    for (int i = 0; i < NumParams; ++i)
        raw[(size_t) i] = apvts.getRawParameterValue (paramDefs()[i].id);

    applyPreset (0);
}

bool GrimyDrumsProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo()) return false;
    return layouts.getMainInputChannelSet() == out;
}

void GrimyDrumsProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
}

void GrimyDrumsProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    for (int c = getTotalNumInputChannels(); c < getTotalNumOutputChannels(); ++c)
        buffer.clear (c, 0, buffer.getNumSamples());

    const bool bypassed = raw[P::bypass]->load() > 0.5f;
    if (bypassed)
    {
        wasBypassed = true;
        grDb.store (0.0f);
        return;
    }
    if (wasBypassed) { engine.reset(); wasBypassed = false; }

    float v[NumParams];
    for (int i = 0; i < NumParams; ++i) v[i] = raw[(size_t) i]->load();
    EngineParams ep;
    valuesToEngine (v, ep);

    Transport tr;
    if (auto* ph = getPlayHead())
    {
        if (auto pos = ph->getPosition())
        {
            tr.playing = pos->getIsPlaying();
            if (auto bpm = pos->getBpm())         tr.bpm = *bpm;
            if (auto ppq = pos->getPpqPosition()) tr.ppq = *ppq;
            else tr.playing = false;
        }
    }

    engine.process (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), buffer.getNumSamples(), ep, tr);
    grDb.store (engine.getGainReductionDb());
}

juce::AudioProcessorParameter* GrimyDrumsProcessor::getBypassParameter() const
{
    return apvts.getParameter ("bypass");
}

int GrimyDrumsProcessor::getNumPrograms() { return (int) factoryPresets().size(); }

const juce::String GrimyDrumsProcessor::getProgramName (int index)
{
    const auto& ps = factoryPresets();
    return juce::isPositiveAndBelow (index, (int) ps.size()) ? juce::String::fromUTF8 (ps[(size_t) index].name) : juce::String();
}

void GrimyDrumsProcessor::setCurrentProgram (int index)
{
    if (juce::isPositiveAndBelow (index, getNumPrograms()))
        applyPreset (index);
}

void GrimyDrumsProcessor::setParamsFromValues (const float* values)
{
    // keep the bypass state the user chose
    for (int i = 0; i < NumParams; ++i)
    {
        if (i == P::bypass) continue;
        if (auto* p = apvts.getParameter (paramDefs()[i].id))
        {
            const float norm = p->convertTo0to1 (values[i]);
            p->beginChangeGesture();
            p->setValueNotifyingHost (norm);
            p->endChangeGesture();
        }
    }
}

void GrimyDrumsProcessor::applyPreset (int index)
{
    float vals[NumParams];
    presetValues (index, vals);
    setParamsFromValues (vals);
    currentPreset.store (index);
}

void GrimyDrumsProcessor::resetToInit()
{
    float vals[NumParams];
    presetValues (-1, vals);   // defaults only
    setParamsFromValues (vals);
}

void GrimyDrumsProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("preset", currentPreset.load(), nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void GrimyDrumsProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset.store ((int) tree.getProperty ("preset", 0));
            apvts.replaceState (tree);
        }
}

juce::AudioProcessorEditor* GrimyDrumsProcessor::createEditor() { return new GrimyDrumsEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GrimyDrumsProcessor(); }
