#include "PluginEditor.h"

DukeVSTAudioProcessorEditor::DukeVSTAudioProcessorEditor (DukeVSTAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(760, 500);
    auto setup = [this](juce::Slider& s, const juce::String& id, const juce::String& name)
    { setupSlider(s, id, name); };
    setup(attack,"attack","ATTACK"); setup(decay,"decay","DECAY");
    setup(sustain,"sustain","SUSTAIN"); setup(release,"release","RELEASE");
    setup(cutoff,"cutoff","CUTOFF"); setup(resonance,"resonance","RESONANCE");
    setup(drive,"drive","DRIVE"); setup(mix,"mix","MIX");
    setup(width,"width","STEREO WIDTH"); setup(lfoRate,"lfoRate","LFO RATE");
    setup(lfoDepth,"lfoDepth","TREMOLO"); setup(output,"gain","OUTPUT");
    addAndMakeVisible(loadButton);
    loadButton.onClick = [this]
    {
        fileChooser = std::make_unique<juce::FileChooser>(
            "Select an audio sample", juce::File{},
            "*.wav;*.aif;*.aiff;*.flac;*.mp3");

        juce::Component::SafePointer<DukeVSTAudioProcessorEditor> safeThis(this);
        fileChooser->launchAsync(
            juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safeThis](const juce::FileChooser& chooser)
            {
                if (safeThis == nullptr)
                    return;

                const auto selectedFile = chooser.getResult();
                if (selectedFile.existsAsFile() && safeThis->processor.loadSample(selectedFile))
                    safeThis->sampleLabel.setText(safeThis->processor.getSampleName(),
                                                  juce::dontSendNotification);
            });
    };
    addAndMakeVisible(sampleLabel);
    sampleLabel.setText(processor.getSampleName(), juce::dontSendNotification);
    sampleLabel.setColour(juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible(filterType);
    filterType.addItem("LOW PASS",1); filterType.addItem("BAND PASS",2); filterType.addItem("HIGH PASS",3);
    filterAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"filterType",filterType);
    addAndMakeVisible(distortionType);
    distortionType.addItem("TAPE",1); distortionType.addItem("TUBE",2);
    distortionType.addItem("TRANSISTOR",3); distortionType.addItem("SOFT CLIP",4);
    distortionType.addItem("HARD CLIP",5); distortionType.addItem("DOWNSAMPLE",6);
    distortionType.addItem("BITCRUSH",7); distortionType.addItem("FUZZ",8);
    distortionAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment>(processor.parameters,"distType",distortionType);
    addAndMakeVisible(loop); addAndMakeVisible(mono);
    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"loop",loop));
    buttonAttachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment>(processor.parameters,"mono",mono));
}

void DukeVSTAudioProcessorEditor::setupSlider(juce::Slider& s, const juce::String& id, const juce::String& name)
{
    addAndMakeVisible(s);
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow,false,64,18);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xff8bea35));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colours::white);
    s.setName(name);
    attachments.push_back(std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(processor.parameters,id,s));
}

void DukeVSTAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff090d0b));
    g.setColour(juce::Colour(0xff8bea35));
    g.fillRoundedRectangle(18,16,724,58,12.0f);
    g.setColour(juce::Colour(0xff101810));
    g.setFont(juce::Font(29.0f,juce::Font::bold));
    g.drawText("DUKE VST",32,20,260,34,juce::Justification::left);
    g.setFont(juce::Font(12.0f));
    g.drawText("MODERN SAMPLE INSTRUMENT  /  SOUND DESIGN",34,52,430,15,juce::Justification::left);
    auto section = [&g](const juce::String& t, int x, int y, int w)
    {
        g.setColour(juce::Colour(0xff151d17)); g.fillRoundedRectangle((float)x,(float)y,(float)w,150.0f,8.0f);
        g.setColour(juce::Colour(0xff8bea35)); g.setFont(juce::Font(13.0f, juce::Font::bold)); g.drawText(t,x+10,y+7,w-20,20,juce::Justification::left);
    };
    section("ENVELOPE",18,90,350); section("FILTER",380,90,362);
    section("DRIVE / SATURATION",18,252,350); section("STEREO / LFO",380,252,362);
}

void DukeVSTAudioProcessorEditor::resized()
{
    loadButton.setBounds(28,116,120,28); sampleLabel.setBounds(158,116,195,28);
    attack.setBounds(28,150,78,82); decay.setBounds(108,150,78,82);
    sustain.setBounds(188,150,78,82); release.setBounds(268,150,78,82);
    filterType.setBounds(398,120,150,26);
    cutoff.setBounds(398,150,100,82); resonance.setBounds(520,150,100,82);
    loop.setBounds(630,155,90,24); mono.setBounds(630,185,90,24);
    drive.setBounds(28,310,90,82); mix.setBounds(125,310,90,82); output.setBounds(230,310,90,82);
    distortionType.setBounds(25,410,325,26);
    width.setBounds(398,310,100,82); lfoRate.setBounds(510,310,100,82); lfoDepth.setBounds(622,310,100,82);
}
