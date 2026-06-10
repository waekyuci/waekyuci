#include "TranscriptionWorker.h"
#include <whisper.h>
#include <cmath>
#include <algorithm>

TranscriptionWorker::TranscriptionWorker(RingBuffer& buf, const juce::String& path)
    : juce::Thread("TranscriptionWorker"), ringBuffer(buf), modelPath(path) {}

TranscriptionWorker::~TranscriptionWorker() {
    stopThread(5000);
}

void TranscriptionWorker::run() {
    postStatus("모델 로드 중...");

    whisper_context* ctx = whisper_init_from_file(modelPath.toRawUTF8());
    if (ctx == nullptr) {
        postStatus("오류: 모델 파일을 읽을 수 없습니다");
        return;
    }

    const int chunk = chunkSamples(sampleRate);
    std::vector<float> buf(chunk);
    double chunkStartSec = 0.0;
    int    chunkIdx      = 0;

    postStatus("캡처 중...");

    while (!threadShouldExit()) {
        if (ringBuffer.getNumReady() < chunk) {
            juce::Thread::sleep(50);
            continue;
        }

        int read = ringBuffer.read(buf.data(), chunk);
        if (read == 0) continue;

        postStatus("처리 중... 청크 " + juce::String(++chunkIdx));

        auto pcm16k = resampleTo16k(std::vector<float>(buf.begin(), buf.begin() + read));

        whisper_full_params params    = whisper_full_default_params(WHISPER_SAMPLING_GREEDY);
        params.language               = language.toRawUTF8();
        params.n_threads              = std::max(1, juce::SystemStats::getNumCpus() - 1);
        params.print_realtime         = false;
        params.print_progress         = false;
        params.single_segment         = false;
        params.no_context             = true;

        if (whisper_full(ctx, params, pcm16k.data(), (int)pcm16k.size()) != 0) {
            postStatus("오류: Whisper 추론 실패 (청크 " + juce::String(chunkIdx) + ")");
            chunkStartSec += (double)read / sampleRate;
            continue;
        }

        std::vector<TranscriptSegment> segments;
        int n = whisper_full_n_segments(ctx);
        for (int i = 0; i < n; ++i) {
            TranscriptSegment seg;
            seg.startSec = chunkStartSec + whisper_full_get_segment_t0(ctx, i) / 100.0;
            seg.endSec   = chunkStartSec + whisper_full_get_segment_t1(ctx, i) / 100.0;
            seg.text     = juce::String::fromUTF8(whisper_full_get_segment_text(ctx, i));
            if (seg.text.trim().isNotEmpty())
                segments.push_back(std::move(seg));
        }

        chunkStartSec += (double)read / sampleRate;

        if (!segments.empty() && resultCallback) {
            auto cb   = resultCallback;
            auto segs = segments;
            juce::MessageManager::callAsync([cb, segs] { cb(segs); });
        }
    }

    postStatus("완료");
    whisper_free(ctx);
}

std::vector<float> TranscriptionWorker::resampleTo16k(const std::vector<float>& in) const {
    const int targetRate = WHISPER_SAMPLE_RATE; // 16000
    const double ratio   = targetRate / sampleRate;
    const int outSize    = (int)((double)in.size() * ratio);
    std::vector<float> out(outSize);
    for (int i = 0; i < outSize; ++i) {
        double src = i / ratio;
        int    lo  = (int)src;
        int    hi  = std::min(lo + 1, (int)in.size() - 1);
        double t   = src - lo;
        out[i]     = (float)(in[lo] * (1.0 - t) + in[hi] * t);
    }
    return out;
}

void TranscriptionWorker::postStatus(const juce::String& msg) const {
    if (!statusCallback) return;
    auto cb = statusCallback;
    juce::MessageManager::callAsync([cb, msg] { cb(msg); });
}
