#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

class DukeVSTAudioProcessorEditor final : public juce::AudioProcessorEditor
{
public:
    explicit DukeVSTAudioProcessorEditor(DukeVSTAudioProcessor&);
    ~DukeVSTAudioProcessorEditor() override = default;
    void paint(juce::Graphics&) override;
    void resized() override;
private:
    using SliderAttachment = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ButtonAttachment = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using ComboAttachment = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    struct Knob {
        std::unique_ptr<juce::Slider> slider;
        std::unique_ptr<juce::Label> label;
        std::unique_ptr<SliderAttachment> attachment;
    };
    DukeVSTAudioProcessor& processor;
    std::unique_ptr<juce::FileChooser> fileChooser;
    juce::TextButton loadButton { "LOAD SAMPLE" };
    juce::Label sampleLabel;
    std::vector<Knob> knobs;
    juce::ComboBox filterType, distortionType;
    std::unique_ptr<ComboAttachment> filterAttachment, distortionAttachment;
    juce::ToggleButton reverbOn { "ON" }, delayOn { "ON" }, pingPong { "P.PONG" }, arpOn { "ARP" };
    std::vector<std::unique_ptr<ButtonAttachment>> buttonAttachments;
    juce::TextButton bypassButton { "BYPASS" };
    void addKnob(const juce::String& id, const juce::String& caption, double min, double max, double step, int x, int y, int w=64, int h=82);
    void attachButton(juce::ToggleButton&, const juce::String& id);
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(DukeVSTAudioProcessorEditor)
};
