#include "PluginProcessor.h"
#include "PluginEditor.h"

DukeVSTAudioProcessor::DukeVSTAudioProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "PARAMETERS", createParameterLayout())
{
    formats.registerBasicFormats();
    for (auto& v : voices) v.adsr.setSampleRate(44100.0);
}

juce::AudioProcessorValueTreeState::ParameterLayout DukeVSTAudioProcessor::createParameterLayout()
{
    using APF = juce::AudioParameterFloat;
    using APB = juce::AudioParameterBool;
    using APC = juce::AudioParameterChoice;
    juce::AudioProcessorValueTreeState::ParameterLayout p;
    p.add(std::make_unique<APF>("gain", "Output", juce::NormalisableRange<float>(0.0f, 1.5f, 0.001f), 0.8f));
    p.add(std::make_unique<APF>("attack", "Attack", 0.001f, 2.0f, 0.005f));
    p.add(std::make_unique<APF>("decay", "Decay", 0.005f, 3.0f, 0.10f));
    p.add(std::make_unique<APF>("sustain", "Sustain", 0.0f, 1.0f, 0.8f));
    p.add(std::make_unique<APF>("release", "Release", 0.005f, 5.0f, 0.25f));
    p.add(std::make_unique<APF>("cutoff", "Filter Cutoff", juce::NormalisableRange<float>(20.0f, 20000.0f, 1.0f, 0.25f), 18000.0f));
    p.add(std::make_unique<APF>("resonance", "Filter Resonance", 0.1f, 1.0f, 0.707f));
    p.add(std::make_unique<APC>("filterType", "Filter Type", juce::StringArray{"Low-pass", "Band-pass", "High-pass"}, 0));
    p.add(std::make_unique<APF>("filterLfo", "Filter LFO", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<APF>("drive", "Drive", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<APF>("mix", "Drive Mix", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<APC>("distType", "Distortion Type",
        juce::StringArray{"Tape", "Tube", "Transistor", "Soft Clip", "Hard Clip", "Downsample", "Bitcrush", "Fuzz"}, 3));
    p.add(std::make_unique<APF>("width", "Stereo Width", 0.0f, 2.0f, 1.0f));
    p.add(std::make_unique<APF>("pan", "Stereo Pan", -1.0f, 1.0f, 0.0f));
    p.add(std::make_unique<APF>("lfoRate", "LFO Rate", 0.05f, 20.0f, 2.0f));
    p.add(std::make_unique<APF>("lfoDepth", "Tremolo", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<APB>("loop", "Loop Sample", false));
    p.add(std::make_unique<APB>("mono", "Mono Voice", false));
    p.add(std::make_unique<APF>("reverbMix", "Reverb Mix", 0.0f, 1.0f, 0.18f));
    p.add(std::make_unique<APF>("reverbSize", "Reverb Size", 0.0f, 1.0f, 0.55f));
    p.add(std::make_unique<APF>("reverbDamp", "Reverb Damping", 0.0f, 1.0f, 0.45f));
    p.add(std::make_unique<APF>("preDelay", "Pre Delay", 0.0f, 250.0f, 18.0f));
    p.add(std::make_unique<APF>("delayTime", "Delay Time", 1.0f, 1800.0f, 360.0f));
    p.add(std::make_unique<APF>("delayFeedback", "Delay Feedback", 0.0f, 0.95f, 0.28f));
    p.add(std::make_unique<APF>("delayMix", "Delay Mix", 0.0f, 1.0f, 0.0f));
    p.add(std::make_unique<APB>("pingPong", "Ping Pong", false));
    p.add(std::make_unique<APB>("reverbOn", "Reverb On", true));
    p.add(std::make_unique<APB>("delayOn", "Delay On", false));
    p.add(std::make_unique<APB>("arpOn", "Arp On", false));
    return p;
}

void DukeVSTAudioProcessor::prepareToPlay(double sr, int maximumBlock)
{
    currentSampleRate = sr;
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax(1, maximumBlock), (juce::uint32) getTotalNumOutputChannels() };
    for (int c = 0; c < 2; ++c) {
        filters[c].prepare(spec);
        filters[c].reset();
        delay[c].prepare(spec);
        delay[c].setMaximumDelayInSamples((int) juce::jmin(192000.0, sr * 4.0));
        delay[c].setDelay(juce::jlimit(1.0f, (float)(sr * 4.0), parameters.getRawParameterValue("delayTime")->load() * (float)sr / 1000.0f));
    }
    reverb.setSampleRate(sr);
    for (auto& v : voices) v.adsr.setSampleRate(sr);
}

void DukeVSTAudioProcessor::releaseResources() {}

bool DukeVSTAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

bool DukeVSTAudioProcessor::loadSample(const juce::File& file)
{
    std::unique_ptr<juce::AudioFormatReader> reader(formats.createReaderFor(file));
    if (reader == nullptr) return false;
    const auto length = (int) juce::jmin<juce::int64>(reader->lengthInSamples, 10000000);
    if (length <= 0 || reader->numChannels <= 0) return false;
    juce::AudioBuffer<float> loaded((int)reader->numChannels, length);
    if (!reader->read(&loaded, 0, length, 0, true, true)) return false;
    sample = std::move(loaded);
    sourceSampleRate = reader->sampleRate;
    sampleFile = file;
    sampleName = file.getFileName();
    return true;
}

juce::String DukeVSTAudioProcessor::getSampleName() const { return sampleName; }

void DukeVSTAudioProcessor::handleMidi(const juce::MidiBuffer& midi)
{
    for (const auto metadata : midi) {
        const auto m = metadata.getMessage();
        if (m.isNoteOn()) {
            if (parameters.getRawParameterValue("mono")->load() > 0.5f)
                for (auto& v : voices) { v.adsr.noteOff(); v.active = false; }
            auto it = std::find_if(voices.begin(), voices.end(), [](const Voice& v) { return !v.active; });
            if (it == voices.end()) it = voices.begin();
            it->active = true; it->note = m.getNoteNumber(); it->position = 0.0; it->velocity = m.getFloatVelocity();
            it->env.attack = parameters.getRawParameterValue("attack")->load();
            it->env.decay = parameters.getRawParameterValue("decay")->load();
            it->env.sustain = parameters.getRawParameterValue("sustain")->load();
            it->env.release = parameters.getRawParameterValue("release")->load();
            it->adsr.setParameters(it->env); it->adsr.noteOn();
        } else if (m.isNoteOff()) {
            for (auto& v : voices) if (v.active && v.note == m.getNoteNumber()) v.adsr.noteOff();
        } else if (m.isAllNotesOff() || m.isAllSoundOff()) {
            for (auto& v : voices) { v.adsr.reset(); v.active = false; }
        }
    }
}

void DukeVSTAudioProcessor::renderVoices(juce::AudioBuffer<float>& out)
{
    if (sample.getNumSamples() == 0) return;
    const int channels = out.getNumChannels(), n = out.getNumSamples();
    const bool looping = parameters.getRawParameterValue("loop")->load() > 0.5f;
    for (auto& v : voices) {
        if (!v.active) continue;
        const double ratio = std::pow(2.0, (v.note - 60) / 12.0) * sourceSampleRate / currentSampleRate;
        for (int i = 0; i < n; ++i) {
            int idx = (int)v.position;
            if (idx >= sample.getNumSamples()) {
                if (looping) { v.position = 0.0; idx = 0; }
                else { v.active = false; break; }
            }
            const int next = juce::jmin(idx + 1, sample.getNumSamples() - 1);
            const float frac = (float)(v.position - idx);
            const float env = v.adsr.getNextSample() * v.velocity;
            for (int c = 0; c < channels; ++c) {
                const int sc = sample.getNumChannels() > 1 ? juce::jmin(c, sample.getNumChannels() - 1) : 0;
                const float a = sample.getSample(sc, idx), b = sample.getSample(sc, next);
                out.addSample(c, i, (a + frac * (b - a)) * env);
            }
            v.position += ratio;
            if (!v.adsr.isActive()) v.active = false;
        }
    }
}

void DukeVSTAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    buffer.clear();
    handleMidi(midi);
    renderVoices(buffer);

    const float cutoff = parameters.getRawParameterValue("cutoff")->load();
    const float resonance = parameters.getRawParameterValue("resonance")->load();
    const float filterLfo = parameters.getRawParameterValue("filterLfo")->load();
    const int ft = (int)parameters.getRawParameterValue("filterType")->load();
    const auto type = ft == 1 ? juce::dsp::StateVariableTPTFilterType::bandpass
                    : ft == 2 ? juce::dsp::StateVariableTPTFilterType::highpass
                              : juce::dsp::StateVariableTPTFilterType::lowpass;
    const float drive = parameters.getRawParameterValue("drive")->load();
    const float driveMix = parameters.getRawParameterValue("mix")->load();
    const int distType = (int)parameters.getRawParameterValue("distType")->load();
    const float gain = parameters.getRawParameterValue("gain")->load();
    const float width = parameters.getRawParameterValue("width")->load();
    const float pan = parameters.getRawParameterValue("pan")->load();
    const float rate = parameters.getRawParameterValue("lfoRate")->load();
    const float depth = parameters.getRawParameterValue("lfoDepth")->load();
    const float delayMs = parameters.getRawParameterValue("delayTime")->load();
    const float delayFeedback = parameters.getRawParameterValue("delayFeedback")->load();
    const float delayMix = parameters.getRawParameterValue("delayMix")->load();
    const bool delayEnabled = parameters.getRawParameterValue("delayOn")->load() > 0.5f;
    const bool pingPong = parameters.getRawParameterValue("pingPong")->load() > 0.5f;
    const float delaySamples = juce::jlimit(1.0f, (float)(currentSampleRate * 4.0), delayMs * (float)currentSampleRate / 1000.0f);
    for (int c = 0; c < 2; ++c) delay[c].setDelay(delaySamples);

    juce::dsp::Reverb::Parameters rp;
    rp.roomSize = parameters.getRawParameterValue("reverbSize")->load();
    rp.damping = parameters.getRawParameterValue("reverbDamp")->load();
    rp.wetLevel = parameters.getRawParameterValue("reverbMix")->load();
    rp.dryLevel = 1.0f - rp.wetLevel;
    rp.width = 1.0f;
    rp.freezeMode = 0.0f;
    reverb.setParameters(rp);
    const bool reverbEnabled = parameters.getRawParameterValue("reverbOn")->load() > 0.5f;

    for (int i = 0; i < buffer.getNumSamples(); ++i) {
        const float lfo = std::sin(lfoPhase);
        const float trem = 1.0f - depth * (0.5f - 0.5f * lfo);
        lfoPhase += juce::MathConstants<float>::twoPi * rate / (float)currentSampleRate;
        if (lfoPhase >= juce::MathConstants<float>::twoPi) lfoPhase -= juce::MathConstants<float>::twoPi;

        float l = buffer.getSample(0, i);
        float r = buffer.getNumChannels() > 1 ? buffer.getSample(1, i) : l;
        const float modCutoff = juce::jlimit(20.0f, 20000.0f, cutoff * std::pow(2.0f, lfo * filterLfo * 3.0f));
        for (int c = 0; c < buffer.getNumChannels(); ++c) {
            filters[c].setType(type);
            filters[c].setCutoffFrequency(modCutoff);
            filters[c].setResonance(juce::jlimit(0.1f, 1.0f, resonance));
        }
        l = filters[0].processSample(0, l);
        if (buffer.getNumChannels() > 1) r = filters[1].processSample(1, r);

        auto saturate = [drive, distType](float x) {
            const float amount = 1.0f + drive * 12.0f;
            switch (distType) {
                case 0: return std::tanh(x * (1.0f + drive * 3.0f)) * (1.0f - drive * 0.08f);
                case 1: return std::tanh(x * amount + drive * 0.18f) - std::tanh(drive * 0.18f);
                case 2: return std::atan(x * amount) * (2.0f / juce::MathConstants<float>::pi);
                case 3: return std::tanh(x * amount);
                case 4: return juce::jlimit(-1.0f, 1.0f, x * amount);
                case 5: return x;
                case 6: { const float bits = 16.0f + (1.0f - drive) * 240.0f; return std::round(x * bits) / bits; }
                default: return std::tanh(x * amount * 2.5f);
            }
        };
        l = (l * (1.0f - driveMix) + saturate(l) * driveMix) * gain * trem;
        r = (r * (1.0f - driveMix) + saturate(r) * driveMix) * gain * trem;

        const float mid = (l + r) * 0.5f;
        const float side = (l - r) * 0.5f * width;
        l = mid + side; r = mid - side;
        const float leftGain = std::cos((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f);
        const float rightGain = std::sin((pan + 1.0f) * juce::MathConstants<float>::pi * 0.25f);
        l *= leftGain * 1.41421356f; r *= rightGain * 1.41421356f;

        if (delayEnabled && delayMix > 0.0f) {
            const float dl = delay[0].popSample(0);
            const float dr = delay[1].popSample(0);
            delay[0].pushSample(0, l + (pingPong ? dr : dl) * delayFeedback);
            delay[1].pushSample(0, r + (pingPong ? dl : dr) * delayFeedback);
            l = l * (1.0f - delayMix) + dl * delayMix;
            r = r * (1.0f - delayMix) + dr * delayMix;
        } else {
            delay[0].pushSample(0, l); delay[1].pushSample(0, r);
            delay[0].popSample(0); delay[1].popSample(0);
        }

        if (reverbEnabled && rp.wetLevel > 0.0f) {
            float wetL = l, wetR = r;
            reverb.processStereo(&wetL, &wetR, 1);
            l = wetL; r = wetR;
        }
        buffer.setSample(0, i, l);
        if (buffer.getNumChannels() > 1) buffer.setSample(1, i, r);
    }
}

void DukeVSTAudioProcessor::getStateInformation(juce::MemoryBlock& dest)
{
    auto state = parameters.copyState();
    if (sampleFile.existsAsFile()) state.setProperty("samplePath", sampleFile.getFullPathName(), nullptr);
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, dest);
}

void DukeVSTAudioProcessor::setStateInformation(const void* data, int size)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType())) {
        auto restored = juce::ValueTree::fromXml(*xml);
        const auto path = restored.getProperty("samplePath").toString();
        parameters.replaceState(restored);
        if (path.isNotEmpty()) loadSample(juce::File(path));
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
