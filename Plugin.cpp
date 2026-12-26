#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>
using namespace juce;

class Vokal : public AudioProcessor
{
    using Filter = dsp::ProcessorDuplicator<dsp::IIR::Filter<float>, dsp::IIR::Coefficients<float>>;
    using Coef = dsp::IIR::ArrayCoefficients<float>;
public:
    Vokal() : AudioProcessor(BusesProperties()
                  .withInput("Input", AudioChannelSet::stereo())
                  .withOutput("Output", AudioChannelSet::stereo())),
              state(*this, nullptr, "STATE", layout()) {}

    static AudioProcessorValueTreeState::ParameterLayout layout()
    {
        AudioProcessorValueTreeState::ParameterLayout p;
        auto add = [&p](const char* id, const char* name, float lo, float hi, float def) {
            p.add(std::make_unique<AudioParameterFloat>(ParameterID{id, 1}, name,
                  NormalisableRange<float>(lo, hi, 0.1f), def));
        };
        add("lowcut", "Low Cut (Hz)", 20, 250, 90);
        add("thresh", "Kompresor Esik (dB)", -48, 0, -18);
        add("ratio",  "Kompresor Oran", 1, 10, 3);
        add("presence", "Netlik 4k (dB)", -12, 12, 2);
        add("air",    "Hava 12k (dB)", -12, 12, 3);
        add("drive",  "Sicaklik (%)", 0, 100, 15);
        add("reverb", "Reverb (%)", 0, 100, 12);
        add("gain",   "Cikis (dB)", -18, 18, 0);
        return p;
    }

    void prepareToPlay(double sr, int block) override
    {
        dsp::ProcessSpec spec{sr, (uint32) block, (uint32) getTotalNumOutputChannels()};
        rate = sr;
        updateFilters();
        low.prepare(spec); presence.prepare(spec); air.prepare(spec);
        comp.prepare(spec); out.prepare(spec);
        comp.setAttack(8.0f); comp.setRelease(120.0f);
        out.setRampDurationSeconds(0.02);
        reverb.setSampleRate(sr);
        reverb.reset();
    }
    void releaseResources() override {}

    bool isBusesLayoutSupported(const BusesLayout& l) const override
    {
        auto o = l.getMainOutputChannelSet();
        return o == l.getMainInputChannelSet()
            && (o == AudioChannelSet::mono() || o == AudioChannelSet::stereo());
    }

    void processBlock(AudioBuffer<float>& buf, MidiBuffer&) override
    {
        ScopedNoDenormals noDenormals;
        updateFilters();
        dsp::AudioBlock<float> block(buf);
        dsp::ProcessContextReplacing<float> ctx(block);

        low.process(ctx);
        comp.setThreshold(get("thresh"));
        comp.setRatio(get("ratio"));
        comp.process(ctx);
        presence.process(ctx);
        air.process(ctx);

        const float mix = get("drive") / 100.0f;
        for (int c = 0; c < buf.getNumChannels(); ++c)
        {
            auto* d = buf.getWritePointer(c);
            for (int i = 0; i < buf.getNumSamples(); ++i)
                d[i] += mix * (std::tanh(2.0f * d[i]) * 0.5f - d[i]);
        }

        Reverb::Parameters r;
        const float wet = get("reverb") / 100.0f;
        r.roomSize = 0.5f; r.damping = 0.5f; r.width = 1.0f;
        r.wetLevel = wet * 0.35f;
        r.dryLevel = 0.5f; // juce::Reverb kuru sinyali 2 ile carpar
        reverb.setParameters(r);
        if (buf.getNumChannels() > 1)
            reverb.processStereo(buf.getWritePointer(0), buf.getWritePointer(1), buf.getNumSamples());
        else
            reverb.processMono(buf.getWritePointer(0), buf.getNumSamples());

        out.setGainDecibels(get("gain"));
        out.process(ctx);
    }

    AudioProcessorEditor* createEditor() override { return new GenericAudioProcessorEditor(*this); }
    bool hasEditor() const override { return true; }
    const String getName() const override { return "Vokal Zinciri"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 3.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const String getProgramName(int) override { return {}; }
    void changeProgramName(int, const String&) override {}
    void getStateInformation(MemoryBlock& d) override
    {
        if (auto xml = state.copyState().createXml()) copyXmlToBinary(*xml, d);
    }
    void setStateInformation(const void* d, int n) override
    {
        if (auto xml = getXmlFromBinary(d, n)) state.replaceState(ValueTree::fromXml(*xml));
    }

private:
    float get(const char* id) const { return state.getRawParameterValue(id)->load(); }
    void updateFilters()
    {
        *low.state = Coef::makeHighPass(rate, get("lowcut"));
        *presence.state = Coef::makePeakFilter(rate, 4000.0f, 0.8f, Decibels::decibelsToGain(get("presence")));
        *air.state = Coef::makeHighShelf(rate, 12000.0f, 0.7f, Decibels::decibelsToGain(get("air")));
    }
    AudioProcessorValueTreeState state;
    Filter low, presence, air;
    dsp::Compressor<float> comp;
    dsp::Gain<float> out;
    Reverb reverb;
    double rate = 44100.0;
};

AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Vokal(); }
