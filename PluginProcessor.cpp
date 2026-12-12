#include "PluginProcessor.h"
#include "PluginEditor.h"

//==============================================================================
SynthFrameworkAudioProcessor::SynthFrameworkAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    for (int i = 0; i < numVoices; ++i)
        mySynth.addVoice (new SynthVoice (state));

    mySynth.addSound (new SynthSound());
}

SynthFrameworkAudioProcessor::~SynthFrameworkAudioProcessor() = default;

//==============================================================================
AudioProcessorValueTreeState::ParameterLayout SynthFrameworkAudioProcessor::createParameterLayout()
{
    AudioProcessorValueTreeState::ParameterLayout layout;

    const StringArray waveNames   { "Sine", "Saw", "Square", "Sine&Square", "Sine&Saw", "Saw&Square" };
    const StringArray filterNames { "Low Pass", "High Pass", "Band Pass" };

    auto msRange = [] (float lo, float hi)
    {
        NormalisableRange<float> r (lo, hi);
        r.setSkewForCentre (lo + (hi - lo) * 0.1f);
        return r;
    };

    // Envelope (shared by both synths), times in ms
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack",  1 }, "Attack",  msRange (0.1f, 5000.0f), 10.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "decay",   1 }, "Decay",   msRange (1.0f, 2000.0f), 300.0f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "sustain", 1 }, "Sustain", NormalisableRange<float> (0.0f, 1.0f), 0.8f));
    layout.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", msRange (0.1f, 5000.0f), 300.0f));

    NormalisableRange<float> cutoffRange (20.0f, 20000.0f);
    cutoffRange.setSkewForCentre (1000.0f);

    // One block per stacked synth: "" for synth 1, "2" for synth 2
    for (auto [suffix, defaultVolume] : { std::pair { "", 0.7f }, std::pair { "2", 0.0f } })
    {
        const String s (suffix);
        const String n (s.isEmpty() ? "1" : s);

        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "wavetype" + s, 1 },     "Wave Type " + n,     waveNames, 0));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { "volume" + s, 1 },       "Volume " + n,        NormalisableRange<float> (0.0f, 1.0f), defaultVolume));
        layout.add (std::make_unique<AudioParameterChoice> (ParameterID { "filterType" + s, 1 },   "Filter Type " + n,   filterNames, 0));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterCutoff" + s, 1 }, "Filter Cutoff " + n, cutoffRange, 8000.0f));
        layout.add (std::make_unique<AudioParameterFloat>  (ParameterID { "filterRes" + s, 1 },    "Filter Res " + n,    NormalisableRange<float> (0.5f, 5.0f), 0.707f));
    }

    return layout;
}

//==============================================================================
const String SynthFrameworkAudioProcessor::getName() const   { return JucePlugin_Name; }
bool SynthFrameworkAudioProcessor::acceptsMidi() const       { return true; }
bool SynthFrameworkAudioProcessor::producesMidi() const      { return false; }
bool SynthFrameworkAudioProcessor::isMidiEffect() const      { return false; }
double SynthFrameworkAudioProcessor::getTailLengthSeconds() const { return 0.0; }

int SynthFrameworkAudioProcessor::getNumPrograms()           { return 1; }
int SynthFrameworkAudioProcessor::getCurrentProgram()        { return 0; }
void SynthFrameworkAudioProcessor::setCurrentProgram (int)   {}
const String SynthFrameworkAudioProcessor::getProgramName (int) { return {}; }
void SynthFrameworkAudioProcessor::changeProgramName (int, const String&) {}

//==============================================================================
void SynthFrameworkAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    // Maximilian oscillators read their sample rate from this global.
    maxiSettings::setup ((int) sampleRate, getTotalNumOutputChannels(), samplesPerBlock);

    mySynth.setCurrentPlaybackSampleRate (sampleRate);

    for (int i = 0; i < mySynth.getNumVoices(); ++i)
        if (auto* voice = dynamic_cast<SynthVoice*> (mySynth.getVoice (i)))
            voice->prepare (sampleRate, samplesPerBlock);
}

void SynthFrameworkAudioProcessor::releaseResources() {}

bool SynthFrameworkAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == AudioChannelSet::mono() || out == AudioChannelSet::stereo();
}

void SynthFrameworkAudioProcessor::processBlock (AudioBuffer<float>& buffer, MidiBuffer& midiMessages)
{
    ScopedNoDenormals noDenormals;

    buffer.clear();
    keyboardState.processNextMidiBuffer (midiMessages, 0, buffer.getNumSamples(), true);
    mySynth.renderNextBlock (buffer, midiMessages, 0, buffer.getNumSamples());

    // Soft clip so big chords with both synths up saturate instead of hard-clipping the host.
    for (int ch = 0; ch < buffer.getNumChannels(); ++ch)
    {
        auto* data = buffer.getWritePointer (ch);

        for (int i = 0; i < buffer.getNumSamples(); ++i)
            data[i] = std::tanh (data[i]);
    }
}

//==============================================================================
bool SynthFrameworkAudioProcessor::hasEditor() const { return true; }

AudioProcessorEditor* SynthFrameworkAudioProcessor::createEditor()
{
    return new SynthFrameworkAudioProcessorEditor (*this);
}

//==============================================================================
void SynthFrameworkAudioProcessor::getStateInformation (MemoryBlock& destData)
{
    if (auto xml = state.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void SynthFrameworkAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
            state.replaceState (ValueTree::fromXml (*xml));
}

//==============================================================================
AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SynthFrameworkAudioProcessor();
}
