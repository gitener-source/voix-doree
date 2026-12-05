#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_dsp/juce_dsp.h>
#include "Dsp.h"

class VocalChainProcessor : public juce::AudioProcessor
{
public:
    VocalChainProcessor();
    ~VocalChainProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout&) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Voix Doree 2"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram (int) override {}
    const juce::String getProgramName (int) override { return {}; }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock&) override;
    void setStateInformation (const void*, int) override;

    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();

    // ---- presets
    bool applyPreset (const juce::String& name);               // factory or user
    juce::String currentPreset() const { return apvts.state.getProperty ("preset").toString(); }
    juce::StringArray userPresetNames() const;
    bool isUserPreset (const juce::String& name) const;
    bool saveUserPreset (const juce::String& name);
    bool deleteUserPreset (const juce::String& name);
    juce::AudioProcessorValueTreeState apvts;

    // meters (read by the editor)
    std::atomic<float> inMeter { 0.f }, outMeter { 0.f }, grComp { 0.f }, grDeess { 0.f };

private:
    float computeShift (float freq, int key, int scale) const;

    double sr = 44100.0;
    float inG = 1.f, outG = 1.f;

    // pitch
    dsp2::PitchShifter pitch[2];
    dsp2::PitchDetector det;
    float tuneShift = 0, tuneTarget = 0, blend = 0;

    // filters
    dsp2::Biquad darkF[2], lowCutF[2], eqLow[2], eqMid[2], eqAir[2], dsHP[2],
                 phHP[2], phLP[2], rvHP[2], rvLP[2], dlHP[2], dlLP[2];

    // dynamics
    dsp2::Comp comp, par;
    float gateGr = 0, dsGr = 0;

    // fx
    dsp2::DelayLine chorus[2], flange[2], dbl[2], dly[2];
    float chPh = 0, flPh = 0, dbPh = 0;

    juce::Reverb reverb;
    std::vector<float> rvL, rvR;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (VocalChainProcessor)
};
