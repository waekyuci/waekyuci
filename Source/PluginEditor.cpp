#include "PluginEditor.h"

WaekyuciEditor::WaekyuciEditor(WaekyuciProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setLookAndFeel(&lookAndFeel);
    setSize(480, 320);

    // ── Model row ──────────────────────────────────────────────────
    auto modelFile = juce::File(processor.getModelManager().getModelPath());
    modelPathLabel.setJustificationType(juce::Justification::centredLeft);
    modelPathLabel.setText(
        processor.getModelManager().isModelValid()
            ? modelFile.getFileName()
            : "모델을 선택하세요",
        juce::dontSendNotification);
    addAndMakeVisible(modelPathLabel);

    browseButton.onClick = [this] { onBrowse(); };
    addAndMakeVisible(browseButton);

    // ── Control row ────────────────────────────────────────────────
    languageCombo.addItem("자동 감지", 1);
    languageCombo.addItem("한국어",    2);
    languageCombo.addItem("English",   3);
    languageCombo.addItem(juce::String::fromUTF8("日本語"), 4);
    languageCombo.setSelectedId(2, juce::dontSendNotification);
    addAndMakeVisible(languageCombo);

    processButton.onClick = [this] { onProcess(); };
    processButton.setEnabled(processor.getModelManager().isModelValid());
    addAndMakeVisible(processButton);

    exportSrtButton.onClick = [this] { onExport(true);  };
    exportVttButton.onClick = [this] { onExport(false); };
    exportSrtButton.setEnabled(false);
    exportVttButton.setEnabled(false);
    addAndMakeVisible(exportSrtButton);
    addAndMakeVisible(exportVttButton);

    // ── Transcript panel ───────────────────────────────────────────
    transcriptEditor.setMultiLine(true);
    transcriptEditor.setReadOnly(true);
    transcriptEditor.setScrollbarsShown(true);
    transcriptEditor.setFont(juce::Font("Inter", 13.0f, juce::Font::plain));
    addAndMakeVisible(transcriptEditor);

    // ── Status bar ─────────────────────────────────────────────────
    addAndMakeVisible(statusLabel);
    progressBar.setVisible(false);
    addAndMakeVisible(progressBar);

    setStatus(processor.getModelManager().isModelValid()
        ? "준비 완료 — " + modelFile.getFileName()
        : "모델을 선택하세요");

    // ── Wire processor callbacks (safe-pointer pattern) ────────────
    auto a = alive;
    processor.setResultCallback([this, a](std::vector<TranscriptSegment> segs) {
        if (*a) appendSegments(segs);
    });
    processor.setStatusCallback([this, a](juce::String msg) {
        if (*a) setStatus(msg, msg.startsWith("\xEC\xB2\x98\xEB\xA6\xAC")); // "처리"
    });
}

WaekyuciEditor::~WaekyuciEditor() {
    *alive = false;
    processor.setResultCallback(nullptr);
    processor.setStatusCallback(nullptr);
    setLookAndFeel(nullptr);
}

void WaekyuciEditor::paint(juce::Graphics& g) {
    g.fillAll(juce::Colour(0xFF1A1A2E));
    g.setColour(juce::Colour(0xFF0F3460));
    g.drawHorizontalLine( 47,  8.0f, 472.0f);
    g.drawHorizontalLine( 91,  8.0f, 472.0f);
    g.drawHorizontalLine(287,  8.0f, 472.0f);
}

void WaekyuciEditor::resized() {
    modelPathLabel  .setBounds(  8,   8, 360, 32);
    browseButton    .setBounds(376,   8,  96, 32);
    languageCombo   .setBounds(  8,  48, 120, 36);
    processButton   .setBounds(136,  48, 160, 36);
    exportSrtButton .setBounds(304,  48,  80, 36);
    exportVttButton .setBounds(392,  48,  80, 36);
    transcriptEditor.setBounds(  8,  92, 464, 188);
    statusLabel     .setBounds(  8, 288, 400,  24);
    progressBar     .setBounds(416, 292,  56,  16);
}

void WaekyuciEditor::onBrowse() {
    auto chooser = std::make_shared<juce::FileChooser>(
        "Whisper 모델 파일 선택 (.bin)",
        juce::File::getSpecialLocation(juce::File::userHomeDirectory),
        "*.bin");

    chooser->launchAsync(
        juce::FileBrowserComponent::openMode |
        juce::FileBrowserComponent::canSelectFiles,
        [this, chooser](const juce::FileChooser& fc) {
            auto result = fc.getResult();
            if (!result.existsAsFile()) return;
            processor.getModelManager().setModelPath(result.getFullPathName());
            modelPathLabel.setText(result.getFileName(), juce::dontSendNotification);
            processButton.setEnabled(true);
            setStatus("준비 완료 — " + result.getFileName());
        });
}

void WaekyuciEditor::onProcess() {
    if (processor.isTranscribing()) {
        processor.stopTranscription();
        processButton.setButtonText(u8"▶  Process");
        setStatus("중지됨");
        return;
    }

    allSegments.clear();
    transcriptEditor.clear();
    exportSrtButton.setEnabled(false);
    exportVttButton.setEnabled(false);

    static const char* langCodes[] = { "auto", "ko", "en", "ja" };
    int idx = juce::jlimit(0, 3, languageCombo.getSelectedId() - 1);

    processor.startTranscription(langCodes[idx]);
    processButton.setButtonText(u8"■  Stop");
    setStatus("캡처 중...");
}

void WaekyuciEditor::onExport(bool srt) {
    juce::String ext = srt ? "srt" : "vtt";
    juce::FileChooser chooser(
        "내보내기 — " + ext.toUpperCase(),
        juce::File::getSpecialLocation(juce::File::userDesktopDirectory),
        "*." + ext);

    if (chooser.browseForFileToSave(true)) {
        auto file = chooser.getResult().withFileExtension(ext);
        bool ok   = srt ? MarkerWriter::writeSRT(allSegments, file)
                        : MarkerWriter::writeVTT(allSegments, file);
        setStatus(ok ? "저장 완료: " + file.getFileName()
                     : "오류: 파일을 저장할 수 없습니다");
    }
}

void WaekyuciEditor::appendSegments(const std::vector<TranscriptSegment>& segs) {
    for (const auto& seg : segs) {
        allSegments.push_back(seg);
        juce::String line =
            "[" + MarkerWriter::formatTime(seg.startSec)
            + " → " + MarkerWriter::formatTime(seg.endSec) + "]  "
            + seg.text.trim() + "\n";
        transcriptEditor.moveCaretToEnd();
        transcriptEditor.insertTextAtCaret(line);
    }
    bool hasData = !allSegments.empty();
    exportSrtButton.setEnabled(hasData);
    exportVttButton.setEnabled(hasData);
}

void WaekyuciEditor::setStatus(const juce::String& msg, bool showProgress) {
    statusLabel.setText(msg, juce::dontSendNotification);
    progressBar.setVisible(showProgress);
}
