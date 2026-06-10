#pragma once
#include <JuceHeader.h>
#include "RingBuffer.h"
#include "ModelManager.h"
#include "TranscriptionWorker.h"
#include "TranscriptSegment.h"
#include <vector>
#include <functional>
#include <mutex>

class WaekyuciProcessor : public juce::AudioProcessor {
public:
    using ResultCallback = std::function<void(std::vector<TranscriptSegment>)>;
    using StatusCallback = std::function<void(juce::String)>;

    WaekyuciProcessor();
    ~WaekyuciProcessor() override;

    //==============================================================================
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    //==============================================================================
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override        { return "waekyuci"; }
    bool   acceptsMidi()  const override               { return false; }
    bool   producesMidi() const override               { return false; }
    double getTailLengthSeconds() const override       { return 0.0; }

    int  getNumPrograms() override                     { return 1; }
    int  getCurrentProgram() override                  { return 0; }
    void setCurrentProgram(int) override               {}
    const juce::String getProgramName(int) override    { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    void getStateInformation(juce::MemoryBlock&) override  {}
    void setStateInformation(const void*, int) override    {}

    //==============================================================================
    void startTranscription(const juce::String& language);
    void stopTranscription();
    bool isTranscribing() const;

    ModelManager& getModelManager() { return modelManager; }

    void setResultCallback(ResultCallback cb) { resultCallback = std::move(cb); }
    void setStatusCallback(StatusCallback cb) { statusCallback = std::move(cb); }

    // Message-thread safe read of accumulated segments
    std::vector<TranscriptSegment> getSegmentsCopy() const;

private:
    // 3 minutes at 192 kHz — big enough for any DAW setting (~88 MB)
    static constexpr int kRingCapacity = 192000 * 60 * 3;

    ModelManager modelManager;
    RingBuffer   ringBuffer { kRingCapacity };

    // Pre-allocated mono downmix scratch (resized in prepareToPlay)
    juce::AudioBuffer<float> monoScratch;

    std::unique_ptr<TranscriptionWorker> worker;
    std::atomic<bool>                    capturing { false };
    double                               currentSampleRate = 44100.0;

    std::vector<TranscriptSegment> segments;
    mutable std::mutex             segmentsMutex;

    ResultCallback resultCallback;
    StatusCallback statusCallback;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaekyuciProcessor)
};
