#pragma once
#include <JuceHeader.h>
#include "SynthSound.h"
#include "maximilian.h"

/*  One polyphonic voice.

    Each voice runs the two stacked synths in parallel:
        osc 1 -> filter 1 -> volume 1 --+
                                        +--> ADSR -> velocity -> out
        osc 2 -> filter 2 -> volume 2 --+

    Oscillators come from Maximilian, the envelope and filters from JUCE.
*/
class SynthVoice : public SynthesiserVoice
{
public:
    explicit SynthVoice (AudioProcessorValueTreeState& state)
    {
        attack  = state.getRawParameterValue ("attack");
        decay   = state.getRawParameterValue ("decay");
        sustain = state.getRawParameterValue ("sustain");
        release = state.getRawParameterValue ("release");

        const char* suffix[] = { "", "2" };

        for (int i = 0; i < numOscs; ++i)
        {
            const String s (suffix[i]);
            auto& o = oscs[(size_t) i];
            o.waveType   = state.getRawParameterValue ("wavetype" + s);
            o.volume     = state.getRawParameterValue ("volume" + s);
            o.filterType = state.getRawParameterValue ("filterType" + s);
            o.cutoff     = state.getRawParameterValue ("filterCutoff" + s);
            o.resonance  = state.getRawParameterValue ("filterRes" + s);
        }
    }

    void prepare (double newSampleRate, int maxBlockSize)
    {
        sampleRate = newSampleRate;
        adsr.setSampleRate (sampleRate);

        dsp::ProcessSpec spec { sampleRate, (uint32) maxBlockSize, 1 };

        for (auto& o : oscs)
        {
            o.filter.prepare (spec);
            o.filter.reset();
        }
    }

    bool canPlaySound (SynthesiserSound* sound) override
    {
        return dynamic_cast<SynthSound*> (sound) != nullptr;
    }

    void startNote (int midiNoteNumber, float velocity, SynthesiserSound*, int currentPitchWheelPosition) override
    {
        noteNumber = midiNoteNumber;
        level = velocity;
        pitchWheelMoved (currentPitchWheelPosition);

        for (auto& o : oscs)
        {
            o.a.phaseReset (0.0);
            o.b.phaseReset (0.0);
            o.filter.reset();
        }

        updateEnvelope();
        adsr.noteOn();
    }

    void stopNote (float /*velocity*/, bool allowTailOff) override
    {
        if (allowTailOff)
        {
            adsr.noteOff();
        }
        else
        {
            adsr.reset();
            clearCurrentNote();
        }
    }

    void pitchWheelMoved (int newPitchWheelValue) override
    {
        // +/- 2 semitones
        const double bendSemitones = 2.0 * (newPitchWheelValue - 8192) / 8192.0;
        frequency = 440.0 * std::pow (2.0, (noteNumber + bendSemitones - 69.0) / 12.0);
    }

    void controllerMoved (int, int) override {}

    void renderNextBlock (AudioBuffer<float>& outputBuffer, int startSample, int numSamples) override
    {
        if (! isVoiceActive())
            return;

        updateEnvelope();
        updateFilters();

        const auto numChannels = outputBuffer.getNumChannels();

        for (int i = 0; i < numSamples; ++i)
        {
            float mix = 0.0f;

            for (auto& o : oscs)
            {
                const auto raw = (float) nextOscSample (o);
                mix += o.filter.processSample (0, raw) * o.volume->load();
            }

            const float sample = mix * adsr.getNextSample() * level * voiceGain;

            for (int ch = 0; ch < numChannels; ++ch)
                outputBuffer.addSample (ch, startSample + i, sample);

            if (! adsr.isActive())
            {
                clearCurrentNote();
                break;
            }
        }
    }

private:
    static constexpr int numOscs = 2;
    static constexpr float voiceGain = 0.25f;   // headroom for several voices x two oscillators

    struct OscSlot
    {
        maxiOsc a, b;   // two oscillators so the combo waves keep independent phase
        dsp::StateVariableTPTFilter<float> filter;

        std::atomic<float>* waveType   = nullptr;
        std::atomic<float>* volume     = nullptr;
        std::atomic<float>* filterType = nullptr;
        std::atomic<float>* cutoff     = nullptr;
        std::atomic<float>* resonance  = nullptr;
    };

    double nextOscSample (OscSlot& o)
    {
        switch ((int) o.waveType->load())
        {
            case 1:  return o.a.saw (frequency);
            case 2:  return o.a.square (frequency);
            case 3:  return 0.5 * (o.a.sinewave (frequency) + o.b.square (frequency));
            case 4:  return 0.5 * (o.a.sinewave (frequency) + o.b.saw (frequency));
            case 5:  return 0.5 * (o.a.saw (frequency) + o.b.square (frequency));
            case 0:
            default: return o.a.sinewave (frequency);
        }
    }

    void updateEnvelope()
    {
        ADSR::Parameters p;
        p.attack  = attack->load()  / 1000.0f;   // parameters are in ms
        p.decay   = decay->load()   / 1000.0f;
        p.sustain = sustain->load();
        p.release = release->load() / 1000.0f;
        adsr.setParameters (p);
    }

    void updateFilters()
    {
        using Type = dsp::StateVariableTPTFilterType;
        const auto maxCutoff = (float) (sampleRate * 0.45);

        for (auto& o : oscs)
        {
            switch ((int) o.filterType->load())
            {
                case 1:  o.filter.setType (Type::highpass); break;
                case 2:  o.filter.setType (Type::bandpass); break;
                default: o.filter.setType (Type::lowpass);  break;
            }

            o.filter.setCutoffFrequency (jlimit (20.0f, maxCutoff, o.cutoff->load()));
            o.filter.setResonance (o.resonance->load());
        }
    }

    std::array<OscSlot, numOscs> oscs;
    ADSR adsr;

    std::atomic<float>* attack  = nullptr;
    std::atomic<float>* decay   = nullptr;
    std::atomic<float>* sustain = nullptr;
    std::atomic<float>* release = nullptr;

    double sampleRate = 44100.0;
    double frequency  = 440.0;
    int noteNumber    = 69;
    float level       = 0.0f;
};
