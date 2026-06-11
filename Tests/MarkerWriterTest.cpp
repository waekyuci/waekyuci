#include <JuceHeader.h>
#include "MarkerWriter.h"
#include "TranscriptSegment.h"
#include <vector>

class MarkerWriterTest : public juce::UnitTest {
public:
    MarkerWriterTest() : juce::UnitTest("MarkerWriter", "waekyuci") {}

    void runTest() override {
        beginTest("formatTime SRT uses comma millisecond separator");
        {
            // 1h 2m 3s 456ms
            double t = 3600.0 + 120.0 + 3.0 + 0.456;
            expectEquals(MarkerWriter::formatTime(t, false), juce::String("01:02:03,456"));
        }

        beginTest("formatTime VTT uses dot millisecond separator");
        {
            double t = 3600.0 + 120.0 + 3.0 + 0.456;
            expectEquals(MarkerWriter::formatTime(t, true), juce::String("01:02:03.456"));
        }

        beginTest("formatTime zero");
        {
            expectEquals(MarkerWriter::formatTime(0.0, false), juce::String("00:00:00,000"));
        }

        beginTest("formatTime sub-second only");
        {
            expectEquals(MarkerWriter::formatTime(1.2, false), juce::String("00:00:01,200"));
        }

        beginTest("writeSRT produces valid numbered blocks");
        {
            std::vector<TranscriptSegment> segs = {
                { 1.2, 4.8, "Hello world" },
                { 5.1, 9.3, "Second line" }
            };
            auto file = juce::File::createTempFile("srt");
            expect(MarkerWriter::writeSRT(segs, file));

            auto text = file.loadFileAsString();
            expect(text.contains("1\n00:00:01,200 --> 00:00:04,800\nHello world"));
            expect(text.contains("2\n00:00:05,100 --> 00:00:09,300\nSecond line"));
            file.deleteFile();
        }

        beginTest("writeVTT starts with WEBVTT header");
        {
            std::vector<TranscriptSegment> segs = {
                { 0.0, 2.0, "Intro" }
            };
            auto file = juce::File::createTempFile("vtt");
            expect(MarkerWriter::writeVTT(segs, file));

            auto text = file.loadFileAsString();
            expect(text.startsWith("WEBVTT"));
            expect(text.contains("00:00:00.000 --> 00:00:02.000"));
            file.deleteFile();
        }

        beginTest("empty segment list still writes a valid file");
        {
            std::vector<TranscriptSegment> empty;
            auto srtFile = juce::File::createTempFile("srt");
            expect(MarkerWriter::writeSRT(empty, srtFile));
            expect(srtFile.loadFileAsString().isEmpty());
            srtFile.deleteFile();

            auto vttFile = juce::File::createTempFile("vtt");
            expect(MarkerWriter::writeVTT(empty, vttFile));
            expect(vttFile.loadFileAsString().startsWith("WEBVTT"));
            vttFile.deleteFile();
        }

        beginTest("UTF-8 Korean text round-trips intact");
        {
            juce::String korean = juce::String::fromUTF8("\xEC\x95\x88\xEB\x85\x95\xED\x95\x98\xEC\x84\xB8\xEC\x9A\x94"); // 안녕하세요
            std::vector<TranscriptSegment> segs = { { 0.0, 1.0, korean } };
            auto file = juce::File::createTempFile("srt");
            expect(MarkerWriter::writeSRT(segs, file));

            auto text = file.loadFileAsString();
            expect(text.contains(korean), "Korean text must survive serialization");
            file.deleteFile();
        }

        beginTest("text is trimmed in output");
        {
            std::vector<TranscriptSegment> segs = { { 0.0, 1.0, "   spaced   " } };
            auto file = juce::File::createTempFile("srt");
            expect(MarkerWriter::writeSRT(segs, file));
            expect(file.loadFileAsString().contains("\nspaced\n"));
            file.deleteFile();
        }
    }
};

static MarkerWriterTest markerWriterTest;
