#include "PluginEditor.h"

DukeVSTAudioProcessorEditor::DukeVSTAudioProcessorEditor(DukeVSTAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1100, 720);
    addAndMakeVisible(loadButton);
    addAndMakeVisible(sampleLabel);
    sampleLabel.setText(processor.getSampleName(), juce::dontSendNotification);
    sampleLabel.setColour(juce::Label::textColourId, juce::Colour(0xffd8e5dc));
    sampleLabel.setColour(juce::Label::backgroundColourId, juce::Colour(0xff101817));
    loadButton.onClick = [this] {
        fileChooser = std::make_unique<juce::FileChooser>("Load audio sample", juce::File{}, "*.wav;*.aif;*.aiff;*.flac;*.mp3");
        juce::Component::SafePointer<DukeVSTAudioProcessorEditor> safeThis(this);
        fileChooser->launchAsync(juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safeThis](const juce::FileChooser& chooser) {
                if (safeThis == nullptr) return;
                const auto file = chooser.getResult();
                if (file.existsAsFile() && safeThis->processor.loadSample(file))
                    safeThis->sampleLabel.setText(safeThis->processor.getSampleName(), juce::dontSendNotification);
            });
    };

    addKnob("reverbMix","WET",0,1,0.01,34,126);
    addKnob("reverbSize","SIZE",0,1,0.01,112,126);
    addKnob("reverbDamp","DAMP",0,1,0.01,190,126);
    addKnob("preDelay","PRE DELAY",0,250,1,268,126);
    addKnob("delayTime","TIME",1,1800,1,596,126);
    addKnob("delayFeedback","FEEDBACK",0,0.95,0.01,674,126);
    addKnob("delayMix","MIX",0,1,0.01,752,126);
    addKnob("lfoRate","RATE",0.05,20,0.01,250,390);
    addKnob("lfoDepth","DEPTH",0,1,0.01,326,390);
    addKnob("filterLfo","FILTER MOD",0,1,0.01,402,390);
    addKnob("attack","ATTACK",0.001,2,0.001,500,390);
    addKnob("decay","DECAY",0.005,3,0.001,576,390);
    addKnob("sustain","SUSTAIN",0,1,0.01,652,390);
    addKnob("release","RELEASE",0.005,5,0.001,728,390);
    addKnob("cutoff","CUTOFF",20,20000,1,34,492);
    addKnob("resonance","RESONANCE",0.1,1,0.01,112,492);
    addKnob("drive","DRIVE",0,1,0.01,866,492);
    addKnob("mix","DRIVE MIX",0,1,0.01,948,492);
    addKnob("width","WIDTH",0,2,0.01,866,594);
    addKnob("pan","PAN",-1,1,0.01,948,594);

    addAndMakeVisible(filterType);
    filterType.addItem("LOW PASS",1); filterType.addItem("BAND PASS",2); filterType.addItem("HIGH PASS",3);
    filterAttachment = std::make_unique<ComboAttachment>(processor.parameters,"filterType",filterType);
    addAndMakeVisible(distortionType);
    distortionType.addItem("TAPE",1); distortionType.addItem("TUBE",2);
    distortionType.addItem("TRANSISTOR",3); distortionType.addItem("SOFT CLIP",4);
    distortionType.addItem("HARD CLIP",5); distortionType.addItem("DOWNSAMPLE",6);
    distortionType.addItem("BITCRUSH",7); distortionType.addItem("FUZZ",8);
    distortionAttachment = std::make_unique<ComboAttachment>(processor.parameters,"distType",distortionType);
    addAndMakeVisible(reverbOn); addAndMakeVisible(delayOn); addAndMakeVisible(pingPong); addAndMakeVisible(arpOn);
    attachButton(reverbOn,"reverbOn"); attachButton(delayOn,"delayOn");
    attachButton(pingPong,"pingPong"); attachButton(arpOn,"arpOn");
    addAndMakeVisible(bypassButton);
    bypassButton.setEnabled(false);
}

void DukeVSTAudioProcessorEditor::addKnob(const juce::String& id, const juce::String& caption,
                                           double min, double max, double step, int x, int y, int w, int h)
{
    Knob k;
    k.slider = std::make_unique<juce::Slider>();
    k.label = std::make_unique<juce::Label>();
    addAndMakeVisible(*k.slider);
    addAndMakeVisible(*k.label);
    k.slider->setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider->setTextBoxStyle(juce::Slider::TextBoxBelow,false,54,16);
    k.slider->setRange(min,max,step);
    k.slider->setColour(juce::Slider::rotarySliderFillColourId,juce::Colour(0xff21e89a));
    k.slider->setColour(juce::Slider::rotarySliderOutlineColourId,juce::Colour(0xff263d3a));
    k.slider->setColour(juce::Slider::thumbColourId,juce::Colour(0xffd9fff0));
    k.slider->setColour(juce::Slider::textBoxTextColourId,juce::Colours::white);
    k.label->setText(caption,juce::dontSendNotification);
    k.label->setJustificationType(juce::Justification::centred);
    k.label->setColour(juce::Label::textColourId,juce::Colour(0xffc6d8d1));
    k.slider->setBounds(x,y,w,h-18);
    k.label->setBounds(x-4,y+h-20,w+8,16);
    k.attachment = std::make_unique<SliderAttachment>(processor.parameters,id,*k.slider);
    knobs.push_back(std::move(k));
}

void DukeVSTAudioProcessorEditor::attachButton(juce::ToggleButton& b, const juce::String& id)
{
    b.setColour(juce::ToggleButton::textColourId,juce::Colour(0xffd5e8df));
    b.setColour(juce::ToggleButton::tickColourId,juce::Colour(0xff21e89a));
    buttonAttachments.push_back(std::make_unique<ButtonAttachment>(processor.parameters,id,b));
}

void DukeVSTAudioProcessorEditor::paint(juce::Graphics& g)
{
    const auto bg = juce::Colour(0xff0a1112);
    const auto panel = juce::Colour(0xff111b1d);
    const auto edge = juce::Colour(0xff263b3d);
    const auto neon = juce::Colour(0xff20e6a0);
    g.fillAll(bg);
    g.setColour(panel); g.fillRoundedRectangle(12,10,1076,58,10.0f);
    g.setColour(neon); g.setFont(juce::Font(23.0f,juce::Font::bold));
    g.drawText("DUKE VST",28,16,220,30,juce::Justification::left);
    g.setColour(juce::Colour(0xffa6bdb6)); g.setFont(juce::Font(9.5f));
    g.drawText("PROFESSIONAL SAMPLE SYNTHESIS  /  SOUND DESIGN WORKSTATION",30,46,480,14,juce::Justification::left);
    g.setColour(neon); g.drawText("VST3  •  DUKE ENTERTAINMENT",790,30,270,18,juce::Justification::right);
    auto panelBox = [&](int x,int y,int w,int h,const juce::String& title) {
        g.setColour(panel); g.fillRoundedRectangle((float)x,(float)y,(float)w,(float)h,7.0f);
        g.setColour(edge); g.drawRoundedRectangle((float)x,(float)y,(float)w,(float)h,7.0f,1.0f);
        g.setColour(neon); g.setFont(juce::Font(10.5f,juce::Font::bold));
        g.drawText(title,x+10,y+5,w-20,15,juce::Justification::left);
    };
    panelBox(12,80,520,250,"HYDRO SPACE  /  REVERB ENGINE");
    panelBox(542,80,546,250,"ECHOFLUX  /  STEREO DELAY");
    panelBox(12,344,220,350,"DUAL FILTER  /  TONE");
    panelBox(242,344,600,350,"FLUXFORM  /  AMP ENVELOPE");
    panelBox(852,344,236,350,"BITMORPH  /  STEREO");
    g.setColour(juce::Colour(0xff1c3535));
    g.drawLine(24,334,1076,334,1.0f);
    g.setColour(juce::Colour(0xff819992)); g.setFont(juce::Font(9.0f));
    g.drawText("ARPA-X4 MATRIX     •     NEUROFIELD MAPPER     •     DRIFTCORE     •     MODCURVE / GATE LOOP",24,335,1052,18,juce::Justification::centred);
    g.setColour(neon);
    g.fillEllipse(520,340,7,7); g.fillEllipse(1060,340,7,7);
}

void DukeVSTAudioProcessorEditor::resized()
{
    loadButton.setBounds(28,88,116,28);
    sampleLabel.setBounds(152,88,330,28);
    reverbOn.setBounds(28,292,62,24);
    delayOn.setBounds(558,292,62,24);
    pingPong.setBounds(628,292,94,24);
    arpOn.setBounds(494,88,76,28);
    filterType.setBounds(28,388,184,28);
    distortionType.setBounds(866,388,204,28);
    bypassButton.setBounds(972,24,96,28);
}
