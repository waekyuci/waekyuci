#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"
#include "WaekyuciLookAndFeel.h"
#include "MarkerWriter.h"
#include "TranscriptSegment.h"
#include <vector>

class WaekyuciEditor : public juce::AudioProcessorEditor {
public:
    explicit WaekyuciEditor(WaekyuciProcessor&);
    ~WaekyuciEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;

private:
    WaekyuciProcessor&   processor;
    WaekyuciLookAndFeel  lookAndFeel;

    // Row 1 — model (y=8, h=32)
    juce::Label      modelPathLabel;
    juce::TextButton browseButton    { "Browse" };

    // Row 2 — controls (y=48, h=36)
    juce::ComboBox   languageCombo;
    juce::TextButton processButton   { u8"▶  Process" };
    juce::TextButton exportSrtButton { "SRT" };
    juce::TextButton exportVttButton { "VTT" };

    // Row 3 — transcript (y=92, h=188)
    juce::TextEditor transcriptEditor;

    // Row 4 — status (y=288, h=24)
    juce::Label      statusLabel;
    double           progressValue = -1.0;
    juce::ProgressBar progressBar  { progressValue };

    std::vector<TranscriptSegment> allSegments;

    // Keeps callbacks valid until the editor is fully destroyed
    std::shared_ptr<bool> alive = std::make_shared<bool>(true);

    void onBrowse();
    void onProcess();
    void onExport(bool srt);
    void appendSegments(const std::vector<TranscriptSegment>& segs);
    void setStatus(const juce::String& msg, bool showProgress = false);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(WaekyuciEditor)
};
