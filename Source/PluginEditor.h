#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DukeVSTAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DukeVSTAudioProcessorEditor (DukeVSTAudioProcessor&);
    ~DukeVSTAudioProcessorEditor() override = default;
    void paint (juce::Graphics&) override;
    void resized() override;

private:
    DukeVSTAudioProcessor& processor;
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::TextButton loadButton { "LOAD SAMPLE" };
    juce::Label sampleLabel;
    juce::Slider attack, decay, sustain, release, cutoff, resonance, drive, mix, width, lfoRate, lfoDepth, output;
    juce::ComboBox filterType, distortionType;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> distortionAttachment;
    juce::ToggleButton loop { "LOOP" }, mono { "MONO" };
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>> attachments;
    std::vector<std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment>> buttonAttachments;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> filterAttachment;
    void setupSlider(juce::Slider&, const juce::String&, const juce::String&);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DukeVSTAudioProcessorEditor)
};
