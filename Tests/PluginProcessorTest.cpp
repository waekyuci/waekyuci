#include <JuceHeader.h>
#include "PluginProcessor.h"
#include <vector>

// Exercises the audio-thread path without a real DAW or whisper model.
// We never start transcription here (that needs a model file); instead we
// verify prepareToPlay/processBlock survive extreme sample rates and block
// sizes, and that mono/stereo downmix paths don't crash.
class PluginProcessorTest : public juce::UnitTest {
public:
    PluginProcessorTest() : juce::UnitTest("PluginProcessor", "waekyuci") {}

    void runTest() override {
        const double sampleRates[] = { 44100.0, 48000.0, 96000.0 };
        const int    blockSizes[]  = { 32, 64, 512, 2048 };

        beginTest("prepareToPlay/processBlock across sample rates and block sizes");
        {
            for (double sr : sampleRates) {
                for (int bs : blockSizes) {
                    WaekyuciProcessor proc;
                    proc.prepareToPlay(sr, bs);

                    // Stereo block
                    juce::AudioBuffer<float> stereo(2, bs);
                    fillNoise(stereo);
                    juce::MidiBuffer midi;
                    proc.processBlock(stereo, midi); // capturing=false → no-op, must not crash

                    expectEquals(stereo.getNumChannels(), 2);
                    expectEquals(stereo.getNumSamples(), bs);
                }
            }
        }

        beginTest("mono input path does not crash");
        {
            WaekyuciProcessor proc;
            proc.prepareToPlay(48000.0, 512);
            juce::AudioBuffer<float> mono(1, 512);
            fillNoise(mono);
            juce::MidiBuffer midi;
            proc.processBlock(mono, midi);
            expect(true, "mono processBlock completed");
        }

        beginTest("sample-rate change re-prepares without crash");
        {
            WaekyuciProcessor proc;
            proc.prepareToPlay(44100.0, 256);
            proc.prepareToPlay(96000.0, 1024); // change mid-life
            juce::AudioBuffer<float> buf(2, 1024);
            fillNoise(buf);
            juce::MidiBuffer midi;
            proc.processBlock(buf, midi);
            expect(true, "re-prepare completed");
        }

        beginTest("not transcribing before a valid model is set");
        {
            WaekyuciProcessor proc;
            proc.prepareToPlay(48000.0, 512);
            // No model configured → startTranscription must be a no-op
            proc.startTranscription("ko");
            expect(!proc.isTranscribing(), "must not start without a valid model");
        }

        beginTest("getSegmentsCopy is empty before any transcription");
        {
            WaekyuciProcessor proc;
            expect(proc.getSegmentsCopy().empty());
        }
    }

private:
    static void fillNoise(juce::AudioBuffer<float>& buf) {
        juce::Random r;
        for (int c = 0; c < buf.getNumChannels(); ++c)
            for (int i = 0; i < buf.getNumSamples(); ++i)
                buf.setSample(c, i, r.nextFloat() * 2.0f - 1.0f);
    }
};

static PluginProcessorTest pluginProcessorTest;
