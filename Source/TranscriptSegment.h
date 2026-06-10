#pragma once
#include <JuceHeader.h>

struct TranscriptSegment {
    double       startSec = 0.0;
    double       endSec   = 0.0;
    juce::String text;
};
