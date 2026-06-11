#include <JuceHeader.h>
#include "RingBuffer.h"
#include <vector>
#include <numeric>

class RingBufferTest : public juce::UnitTest {
public:
    RingBufferTest() : juce::UnitTest("RingBuffer", "waekyuci") {}

    void runTest() override {
        beginTest("empty buffer read returns 0");
        {
            RingBuffer rb(128);
            std::vector<float> dest(64, -1.0f);
            int got = rb.read(dest.data(), 64);
            expectEquals(got, 0);
            expectEquals(rb.getNumReady(), 0);
        }

        beginTest("write then read returns same data");
        {
            RingBuffer rb(128);
            std::vector<float> src(64);
            std::iota(src.begin(), src.end(), 1.0f); // 1..64

            int written = rb.write(src.data(), 64);
            expectEquals(written, 64);
            expectEquals(rb.getNumReady(), 64);

            std::vector<float> dest(64, 0.0f);
            int got = rb.read(dest.data(), 64);
            expectEquals(got, 64);
            for (int i = 0; i < 64; ++i)
                expectEquals(dest[i], src[i]);
            expectEquals(rb.getNumReady(), 0);
        }

        beginTest("over-capacity write is clamped");
        {
            // AbstractFifo of capacity N holds N-1 usable slots
            RingBuffer rb(128);
            std::vector<float> src(256, 5.0f);
            int written = rb.write(src.data(), 256);
            expect(written < 256, "write should be clamped to capacity");
            expect(written > 0,   "write should accept some samples");
            expectEquals(rb.getNumReady(), written);
        }

        beginTest("wrap-around: repeated write/read across boundary");
        {
            RingBuffer rb(128);
            std::vector<float> chunk(100);
            std::iota(chunk.begin(), chunk.end(), 0.0f);

            // Cycle several times so read/write indices wrap the storage
            for (int cycle = 0; cycle < 10; ++cycle) {
                int w = rb.write(chunk.data(), 100);
                expectEquals(w, 100);

                std::vector<float> dest(100, -999.0f);
                int r = rb.read(dest.data(), 100);
                expectEquals(r, 100);
                for (int i = 0; i < 100; ++i)
                    expectEquals(dest[i], chunk[i]);
            }
            expectEquals(rb.getNumReady(), 0);
        }

        beginTest("partial read when fewer samples requested");
        {
            RingBuffer rb(128);
            std::vector<float> src(64, 1.0f);
            rb.write(src.data(), 64);

            std::vector<float> dest(20, 0.0f);
            int got = rb.read(dest.data(), 20);
            expectEquals(got, 20);
            expectEquals(rb.getNumReady(), 44);
        }

        beginTest("read clamps when buffer has fewer samples than requested");
        {
            RingBuffer rb(128);
            std::vector<float> src(10, 1.0f);
            rb.write(src.data(), 10);

            std::vector<float> dest(50, 0.0f);
            int got = rb.read(dest.data(), 50);
            expectEquals(got, 10);
            expectEquals(rb.getNumReady(), 0);
        }

        beginTest("reset clears ready count");
        {
            RingBuffer rb(128);
            std::vector<float> src(64, 1.0f);
            rb.write(src.data(), 64);
            expectEquals(rb.getNumReady(), 64);

            rb.reset();
            expectEquals(rb.getNumReady(), 0);

            // usable again after reset
            int w = rb.write(src.data(), 32);
            expectEquals(w, 32);
            expectEquals(rb.getNumReady(), 32);
        }
    }
};

static RingBufferTest ringBufferTest;
