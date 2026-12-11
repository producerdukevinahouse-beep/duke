#include "PluginProcessor.h"
#include "PluginEditor.h"

DukeVSTAudioProcessor::DukeVSTAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      parameters (*this, nullptr, "PARAMETERS", createParameterLayout())
{
    formats.registerBasicFormats();
    for (auto& v : voices) v.adsr.setSampleRate (44100.0);
}

juce::AudioProcessorValueTreeState::ParameterLayout DukeVSTAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using APB = juce::AudioParameterBool;
    using APC = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add (std::make_unique<APF>("gain", "Output", juce::NormalisableRange<float>(0.0f, 1.5f, 0.001f), 0.8f));
    p.add (std::make_unique<APF>("attack", "Attack", juce::NormalisableRange<float>(0.001f, 2.0f, 0.001f, 0.35f), 0.005f));
    p.add (std::make_unique<APF>("decay", "Decay", juce::NormalisableRange<float>(0.005f, 3.0f, 0.001f, 0.4f), 0.10f));
    p.add (std::make_unique<APF>("sustain", "Sustain", 0.0f, 1.0f, 0.8f));
    p.add (std::make_unique<APF>("release", "Release", juce::NormalisableRange<float>(0.005f, 5.0f, 0.001f, 0.4f), 0.25f));
    p.add (std::make_unique<APF>("cutoff", "Cutoff", juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f), 18000.0f));
    p.add (std::make_unique<APF>("resonance", "Resonance", 0.1f, 1.0f, 0.707f));
    p.add (std::make_unique<APC>("filterType", "Filter", juce::StringArray{"Low-pass", "Band-pass", "High-pass"}, 0));
    p.add (std::make_unique<APF>("drive", "Drive", 0.0f, 1.0f, 0.0f));
    p.add (std::make_unique<APF>("mix", "Dist Mix", 0.0f, 1.0f, 0.0f));
    p.add (std::make_unique<APC>("distType", "Distortion Type",
        juce::StringArray{"Tape", "Tube", "Transistor", "Soft Clip", "Hard Clip", "Downsample", "Bitcrush", "Fuzz"}, 3));
    p.add (std::make_unique<APF>("width", "Stereo Width", 0.0f, 2.0f, 1.0f));
    p.add (std::make_unique<APF>("lfoRate", "LFO Rate", 0.1f, 20.0f, 4.0f));
    p.add (std::make_unique<APF>("lfoDepth", "Tremolo", 0.0f, 1.0f, 0.0f));
    p.add (std::make_unique<APB>("loop", "Loop", false));
    p.add (std::make_unique<APB>("mono", "Mono", false));
    return p;
}

void DukeVSTAudioProcessor::prepareToPlay (double sr, int)
{
    currentSampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, 512, (juce::uint32) getTotalNumOutputChannels() };
    for (int c = 0; c < 2; ++c)
    {
        filters[c].prepare (spec);
        filters[c].reset();
    }
    for (auto& v : voices) v.adsr.setSampleRate (sr);
}

void DukeVSTAudioProcessor::releaseResources() {}

bool DukeVSTAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

bool DukeVSTAudioProcessor::loadSample (const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader (formats.createReaderFor (file));
    if (reader == nullptr) return false;
    const auto length = (int) juce::jmin<juce::int64> (reader->lengthInSamples, 10000000);
    juce::AudioBuffer<float> loaded ((int) reader->numChannels, length);
    reader->read (&loaded, 0, length, 0, true, true);
    sample = std::move (loaded);
    sourceSampleRate = reader->sampleRate;
    sampleFile = file;
    sampleName = file.getFileName();
    return length > 0;
}

juce::String DukeVSTAudioProcessor::getSampleName() const { return sampleName; }

void DukeVSTAudioProcessor::handleMidi (const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi)
    {
        auto m = metadata.getMessage();
        if (m.isNoteOn())
        {
            if (parameters.getRawParameterValue("mono")->load() > 0.5f)
                for (auto& v : voices) { v.adsr.noteOff(); v.active = false; }

            auto it = std::find_if (voices.begin(), voices.end(), [](const Voice& v) { return ! v.active; });
            if (it == voices.end()) it = voices.begin();
            it->active = true;
            it->note = m.getNoteNumber();
            it->position = 0.0;
            it->velocity = m.getFloatVelocity();
            it->env.attack = parameters.getRawParameterValue("attack")->load();
            it->env.decay = parameters.getRawParameterValue("decay")->load();
            it->env.sustain = parameters.getRawParameterValue("sustain")->load();
            it->env.release = parameters.getRawParameterValue("release")->load();
            it->adsr.setParameters(it->env);
            it->adsr.noteOn();
        }
        else if (m.isNoteOff())
            for (auto& v : voices) if (v.active && v.note == m.getNoteNumber()) v.adsr.noteOff();
    }
}

void DukeVSTAudioProcessor::renderVoices (juce::AudioBuffer<float>& out)
{
    if (sample.getNumSamples() == 0) return;
    const int channels = out.getNumChannels(), n = out.getNumSamples();
    const bool looping = parameters.getRawParameterValue("loop")->load() > 0.5f;
    for (auto& v : voices)
    {
        if (! v.active) continue;
        const double ratio = std::pow(2.0, (v.note - 60) / 12.0) * sourceSampleRate / currentSampleRate;
        for (int i = 0; i < n; ++i)
        {
            auto idx = (int) v.position;
            if (idx >= sample.getNumSamples())
            {
                if (looping) { v.position = 0.0; idx = 0; }
                else { v.active = false; break; }
            }
            const int next = juce::jmin(idx + 1, sample.getNumSamples() - 1);
            const float frac = (float) (v.position - idx);
            const int sourceChannels = sample.getNumChannels();
            const float env = v.adsr.getNextSample() * v.velocity;
            for (int c = 0; c < channels; ++c)
            {
                const int sourceChannel = sourceChannels > 1 ? juce::jmin(c, sourceChannels - 1) : 0;
                const float a = sample.getSample(sourceChannel, idx);
                const float b = sample.getSample(sourceChannel, next);
                const float value = (a + frac * (b - a)) * env;
                out.addSample(c, i, value);
            }
            v.position += ratio;
            if (! v.adsr.isActive()) v.active = false;
        }
    }
}

void DukeVSTAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    handleMidi(midi);
    renderVoices(buffer);

    const float cutoff = parameters.getRawParameterValue("cutoff")->load();
    const float resonance = parameters.getRawParameterValue("resonance")->load();
    const int ft = (int) parameters.getRawParameterValue("filterType")->load();
    const auto type = ft == 1 ? juce::dsp::StateVariableTPTFilterType::bandpass
                    : ft == 2 ? juce::dsp::StateVariableTPTFilterType::highpass
                              : juce::dsp::StateVariableTPTFilterType::lowpass;
    for (int c = 0; c < buffer.getNumChannels(); ++c)
    {
        filters[c].setType(type);
        filters[c].setCutoffFrequency(juce::jlimit(20.0f, 20000.0f, cutoff));
        filters[c].setResonance(juce::jlimit(0.1f, 1.0f, resonance));
        juce::dsp::AudioBlock<float> block(buffer);
        juce::dsp::ProcessContextReplacing<float> context(block.getSingleChannelBlock((size_t)c));
        filters[c].process(context);
    }

    const float drive = parameters.getRawParameterValue("drive")->load();
    const float mix = parameters.getRawParameterValue("mix")->load();
    const int distType = (int) parameters.getRawParameterValue("distType")->load();
    const float gain = parameters.getRawParameterValue("gain")->load();
    const float width = parameters.getRawParameterValue("width")->load();
    const float rate = parameters.getRawParameterValue("lfoRate")->load();
    const float depth = parameters.getRawParameterValue("lfoDepth")->load();
    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float trem = 1.0f - depth * (0.5f - 0.5f * std::sin(lfoPhase));
        lfoPhase += juce::MathConstants<float>::twoPi * rate / (float) currentSampleRate;
        if (lfoPhase > juce::MathConstants<float>::twoPi) lfoPhase -= juce::MathConstants<float>::twoPi;
        float l = buffer.getSample(0, i), r = buffer.getNumChannels() > 1 ? buffer.getSample(1, i) : l;
        const float mid = (l + r) * 0.5f, side = (l - r) * 0.5f * width;
        l = mid + side; r = mid - side;
        if (distType == 5)
        {
            const int holdEvery = 1 + (int) (drive * 23.0f);
            if (downsampleCounter == 0) { downsampleHoldL = l; downsampleHoldR = r; }
            l = downsampleHoldL; r = downsampleHoldR;
            downsampleCounter = (downsampleCounter + 1) % holdEvery;
        }
        auto saturate = [drive, distType](float x)
        {
            const float amount = 1.0f + drive * 12.0f;
            switch (distType)
            {
                case 0: return std::tanh(x * (1.0f + drive * 3.0f)) * (1.0f - drive * 0.08f);
                case 1: return std::tanh(x * amount + drive * 0.18f) - std::tanh(drive * 0.18f);
                case 2: return std::atan(x * amount) * (2.0f / juce::MathConstants<float>::pi);
                case 3: return std::tanh(x * amount);
                case 4: return juce::jlimit(-1.0f, 1.0f, x * amount);
                case 5: return x;
                case 6: return std::round(x * (16.0f + (1.0f - drive) * 240.0f)) / (16.0f + (1.0f - drive) * 240.0f);
                default: return std::tanh(x * amount * 2.5f);
            }
        };
        l = (l * (1.0f - mix) + saturate(l) * mix) * gain * trem;
        r = (r * (1.0f - mix) + saturate(r) * mix) * gain * trem;
        buffer.setSample(0, i, l);
        if (buffer.getNumChannels() > 1) buffer.setSample(1, i, r);
    }
}

void DukeVSTAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    if (sampleFile.existsAsFile()) state.setProperty("samplePath", sampleFile.getFullPathName(), nullptr);
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary(*xml, dest);
}

void DukeVSTAudioProcessor::setStateInformation (const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
    {
        auto restored = juce::ValueTree::fromXml(*xml);
        const auto path = restored.getProperty("samplePath").toString();
        parameters.replaceState(restored);
        if (path.isNotEmpty())
            loadSample(juce::File(path));
    }
}

juce::AudioProcessorEditor* DukeVSTAudioProcessor::createEditor()
{
    return new DukeVSTAudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DukeVSTAudioProcessor();
}
