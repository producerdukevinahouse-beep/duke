#pragma once
#include <JuceHeader.h>
#include <algorithm>
#include <array>
#include <cmath>
#include <vector>

class DukeVSTAudioProcessor final : public juce::AudioProcessor
{
public:
    DukeVSTAudioProcessor();
    ~DukeVSTAudioProcessor() override = default;
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Duke VST"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return "Default"; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;
    bool loadSample(const juce::File& file);
    juce::String getSampleName() const;
    juce::AudioProcessorValueTreeState parameters;

private:
    struct Voice {
        bool active = false;
        int note = 60;
        double position = 0.0;
        float velocity = 0.0f;
        juce::ADSR adsr;
        juce::ADSR::Parameters env;
    };
    using Delay = juce::dsp::DelayLine<float, juce::dsp::DelayLineInterpolationTypes::Linear>;
    juce::AudioFormatManager formats;
    juce::AudioBuffer<float> sample;
    juce::String sampleName = "No sample loaded";
    juce::File sampleFile;
    double sourceSampleRate = 44100.0, currentSampleRate = 44100.0;
    std::array<Voice, 32> voices;
    juce::dsp::StateVariableTPTFilter<float> filters[2];
    juce::dsp::Reverb reverb;
    Delay delay[2] { Delay(192000), Delay(192000) };
    float lfoPhase = 0.0f;
    int downsampleCounter = 0;
    float downsampleHoldL = 0.0f, downsampleHoldR = 0.0f;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    void handleMidi(const juce::MidiBuffer& midi);
    void renderVoices(juce::AudioBuffer<float>& output);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DukeVSTAudioProcessor)
};
