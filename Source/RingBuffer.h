#pragma once
#include <JuceHeader.h>
#include <vector>
#include <algorithm>

// Lock-free single-producer / single-consumer audio capture buffer.
// write() is called from the audio thread; read() from the worker thread.
class RingBuffer {
public:
    explicit RingBuffer(int capacity)
        : fifo(capacity), storage(capacity, 0.0f) {}

    // Audio thread only — no allocations, no locks.
    int write(const float* data, int numSamples) noexcept {
        int s1, n1, s2, n2;
        fifo.prepareToWrite(numSamples, s1, n1, s2, n2);
        if (n1 > 0) std::copy_n(data,      n1, storage.data() + s1);
        if (n2 > 0) std::copy_n(data + n1, n2, storage.data() + s2);
        fifo.finishedWrite(n1 + n2);
        return n1 + n2;
    }

    // Worker thread only.
    int read(float* dest, int numSamples) noexcept {
        int toRead = std::min(fifo.getNumReady(), numSamples);
        int s1, n1, s2, n2;
        fifo.prepareToRead(toRead, s1, n1, s2, n2);
        if (n1 > 0) std::copy_n(storage.data() + s1, n1, dest);
        if (n2 > 0) std::copy_n(storage.data() + s2, n2, dest + n1);
        fifo.finishedRead(n1 + n2);
        return n1 + n2;
    }

    int  getNumReady() const noexcept { return fifo.getNumReady(); }
    void reset()       noexcept       { fifo.reset(); }

private:
    juce::AbstractFifo fifo;
    std::vector<float> storage;
};
