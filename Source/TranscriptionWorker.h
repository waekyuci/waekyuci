#pragma once
#include <JuceHeader.h>
#include "RingBuffer.h"
#include "TranscriptSegment.h"
#include <vector>
#include <functional>

class TranscriptionWorker : public juce::Thread {
public:
    using ResultCallback = std::function<void(std::vector<TranscriptSegment>)>;
    using StatusCallback = std::function<void(juce::String)>;

    TranscriptionWorker(RingBuffer& ringBuffer, const juce::String& modelPath);
    ~TranscriptionWorker() override;

    void setResultCallback(ResultCallback cb) { resultCallback = std::move(cb); }
    void setStatusCallback(StatusCallback cb) { statusCallback = std::move(cb); }
    void setSampleRate(double sr)             { sampleRate = sr; }
    void setLanguage(const juce::String& l)   { language = l; }

    void run() override;

private:
    RingBuffer&  ringBuffer;
    juce::String modelPath;
    double       sampleRate = 44100.0;
    juce::String language   = "ko";

    ResultCallback resultCallback;
    StatusCallback statusCallback;

    // 30 seconds of audio at plugin native rate
    static int chunkSamples(double sr) { return (int)(sr * 30.0); }

    std::vector<float> resampleTo16k(const std::vector<float>& input) const;
    void               postStatus(const juce::String& msg) const;
};
