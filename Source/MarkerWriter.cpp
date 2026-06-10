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
    int h  = (int)(seconds / 3600);
    int m  = (int)(seconds / 60) % 60;
    int s  = (int)seconds % 60;
    int ms = (int)(std::fmod(seconds, 1.0) * 1000.0);
    // SRT uses comma, VTT uses dot
    return juce::String::formatted(vtt ? "%02d:%02d:%02d.%03d"
                                       : "%02d:%02d:%02d,%03d",
                                   h, m, s, ms);
}
