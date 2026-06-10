#include "PluginProcessor.h"
#include "PluginEditor.h"

WaekyuciProcessor::WaekyuciProcessor()
    : AudioProcessor(BusesProperties()
          .withInput ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)) {}

WaekyuciProcessor::~WaekyuciProcessor() {
    stopTranscription();
}

void WaekyuciProcessor::prepareToPlay(double sampleRate, int samplesPerBlock) {
    currentSampleRate = sampleRate;
    ringBuffer.reset();
    // Allocate once here so processBlock never touches the heap
    monoScratch.setSize(1, juce::jmax(samplesPerBlock, 4096),
                        /*keepExistingContent=*/false,
                        /*clearExtraSpace=*/false,
                        /*avoidReallocating=*/true);
}

void WaekyuciProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                      juce::MidiBuffer&) {
    if (!capturing.load(std::memory_order_relaxed)) return;

    const int ch  = buffer.getNumChannels();
    const int n   = buffer.getNumSamples();

    if (ch == 1) {
        ringBuffer.write(buffer.getReadPointer(0), n);
    } else {
        // Downmix to mono using pre-allocated scratch — no allocation here
        monoScratch.copyFrom(0, 0, buffer, 0, 0, n);
        for (int c = 1; c < ch; ++c)
            monoScratch.addFrom(0, 0, buffer, c, 0, n);
        monoScratch.applyGain(0, 0, n, 1.0f / ch);
        ringBuffer.write(monoScratch.getReadPointer(0), n);
    }
}

void WaekyuciProcessor::startTranscription(const juce::String& language) {
    if (isTranscribing() || !modelManager.isModelValid()) return;

    {
        std::lock_guard<std::mutex> lk(segmentsMutex);
        segments.clear();
    }
    ringBuffer.reset();

    worker = std::make_unique<TranscriptionWorker>(
        ringBuffer, modelManager.getModelPath());
    worker->setSampleRate(currentSampleRate);
    worker->setLanguage(language);

    worker->setResultCallback([this](std::vector<TranscriptSegment> newSegs) {
        {
            std::lock_guard<std::mutex> lk(segmentsMutex);
            segments.insert(segments.end(), newSegs.begin(), newSegs.end());
        }
        if (resultCallback) resultCallback(newSegs);
    });

    worker->setStatusCallback([this](juce::String msg) {
        if (statusCallback) statusCallback(std::move(msg));
    });

    capturing.store(true, std::memory_order_release);
    worker->startThread();
}

void WaekyuciProcessor::stopTranscription() {
    capturing.store(false, std::memory_order_release);
    if (worker) {
        worker->signalThreadShouldExit();
        worker->stopThread(5000);
        worker.reset();
    }
}

bool WaekyuciProcessor::isTranscribing() const {
    return worker && worker->isThreadRunning();
}

std::vector<TranscriptSegment> WaekyuciProcessor::getSegmentsCopy() const {
    std::lock_guard<std::mutex> lk(segmentsMutex);
    return segments;
}

juce::AudioProcessorEditor* WaekyuciProcessor::createEditor() {
    return new WaekyuciEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() {
    return new WaekyuciProcessor();
}
