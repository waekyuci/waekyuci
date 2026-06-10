#pragma once
#include <JuceHeader.h>
#include "TranscriptSegment.h"
#include <vector>

class MarkerWriter {
public:
    static bool writeSRT(const std::vector<TranscriptSegment>& segments,
                         const juce::File& outputFile);
    static bool writeVTT(const std::vector<TranscriptSegment>& segments,
                         const juce::File& outputFile);

    static juce::String formatTime(double seconds, bool vtt = false);
};
