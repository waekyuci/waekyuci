#include "MarkerWriter.h"
#include <cmath>

bool MarkerWriter::writeSRT(const std::vector<TranscriptSegment>& segments,
                            const juce::File& outputFile) {
    juce::String out;
    for (int i = 0; i < (int)segments.size(); ++i) {
        out << (i + 1) << "\n"
            << formatTime(segments[i].startSec) << " --> "
            << formatTime(segments[i].endSec)   << "\n"
            << segments[i].text.trim()          << "\n\n";
    }
    return outputFile.replaceWithText(out, false, false, "\n");
}

bool MarkerWriter::writeVTT(const std::vector<TranscriptSegment>& segments,
                            const juce::File& outputFile) {
    juce::String out = "WEBVTT\n\n";
    for (int i = 0; i < (int)segments.size(); ++i) {
        out << (i + 1) << "\n"
            << formatTime(segments[i].startSec, true) << " --> "
            << formatTime(segments[i].endSec,   true) << "\n"
            << segments[i].text.trim()                << "\n\n";
    }
    return outputFile.replaceWithText(out, false, false, "\n");
}

juce::String MarkerWriter::formatTime(double seconds, bool vtt) {
    // Decompose from rounded total milliseconds to avoid floating-point
    // truncation (e.g. 4.8s -> 799ms instead of 800ms). See BUG-001.
    auto totalMs = (juce::int64) std::llround(seconds * 1000.0);
    int ms = (int)(totalMs % 1000); totalMs /= 1000;
    int s  = (int)(totalMs % 60);   totalMs /= 60;
    int m  = (int)(totalMs % 60);   totalMs /= 60;
    int h  = (int) totalMs;
    // SRT uses comma, VTT uses dot
    return juce::String::formatted(vtt ? "%02d:%02d:%02d.%03d"
                                       : "%02d:%02d:%02d,%03d",
                                   h, m, s, ms);
}
