# waekyuci Plugin UI — v0.1 레이아웃 설계

## 캔버스

- **크기**: 480 × 320 px (고정, `setResizeLimits(480,320,480,320)`)
- **배경**: `#1A1A2E`
- **그리드**: 8px 단위, 외부 패딩 8px

---

## ASCII 레이아웃

```
┌────────────────────────────────────────────────────────────────┐ 0px
│  [모델 경로: ggml-base.bin ···················]  [ Browse ]    │ ←ModelRow (h=32)
├────────────────────────────────────────────────────────────────┤ 48px
│  [ 한국어 ▾ ]   [  ▶  Process  ]  [ Export SRT ][ Export VTT ]│ ←ControlRow (h=36)
├────────────────────────────────────────────────────────────────┤ 92px
│                                                                │
│  00:00:01 → 00:00:04  안녕하세요, 오늘 방송을 시작하겠습니다.  │
│  00:00:05 → 00:00:09  첫 번째 주제는 음향 장비 선택입니다.    │
│                                                                │ ←TranscriptPanel
│                                                    (scroll ▾) │ (h=188)
│                                                                │
├────────────────────────────────────────────────────────────────┤ 288px
│  ● 처리 중… 청크 2/5                                    [///] │ ←StatusBar (h=24)
└────────────────────────────────────────────────────────────────┘ 320px
  8px                                                       472px
```

---

## 컴포넌트 명세

### 1. ModelRow — y=8, h=32

| 컴포넌트 | 타입 | x | y | w | h | 비고 |
|----------|------|---|---|---|---|------|
| `modelPathLabel` | `juce::Label` | 8 | 8 | 360 | 32 | 텍스트: 모델 파일명, 없으면 "모델을 선택하세요", 색상: `TextMuted #888888`, `justification: left` |
| `browseButton` | `juce::TextButton` | 376 | 8 | 96 | 32 | 텍스트: "Browse", 배경: `Accent #0F3460`, hover: `Highlight #E94560` |

### 2. ControlRow — y=48, h=36

| 컴포넌트 | 타입 | x | y | w | h | 비고 |
|----------|------|---|---|---|---|------|
| `languageCombo` | `juce::ComboBox` | 8 | 48 | 120 | 36 | 항목: 자동감지 / 한국어 / English / 日本語, 기본: 한국어 |
| `processButton` | `juce::TextButton` | 136 | 48 | 160 | 36 | 텍스트: "▶  Process" (처리 중엔 "■  Stop"), 배경: `Highlight #E94560`, 비활성: `Surface #16213E` |
| `exportSrtButton` | `juce::TextButton` | 304 | 48 | 80 | 36 | 텍스트: "SRT", 배경: `Accent #0F3460`, 전사 결과 없으면 비활성 |
| `exportVttButton` | `juce::TextButton` | 392 | 48 | 80 | 36 | 텍스트: "VTT", 배경: `Accent #0F3460`, 전사 결과 없으면 비활성 |

### 3. TranscriptPanel — y=92, h=188

| 컴포넌트 | 타입 | x | y | w | h | 비고 |
|----------|------|---|---|---|---|------|
| `transcriptEditor` | `juce::TextEditor` | 8 | 92 | 464 | 188 | `setReadOnly(true)`, `setMultiLine(true)`, `setScrollbarsShown(true)`, 배경: `Surface #16213E`, 텍스트: `Text #EAEAEA`, 폰트: Inter 13pt, 전사 완료 시 자동 스크롤 |

**텍스트 포맷 (에디터 내부)**:
```
[00:00:01 → 00:00:04]  안녕하세요, 오늘 방송을 시작하겠습니다.
[00:00:05 → 00:00:09]  첫 번째 주제는 음향 장비 선택입니다.
```
타임스탬프 색상: `TextMuted #888888` (AttributedString 활용)

### 4. StatusBar — y=288, h=24

| 컴포넌트 | 타입 | x | y | w | h | 비고 |
|----------|------|---|---|---|---|------|
| `statusLabel` | `juce::Label` | 8 | 288 | 400 | 24 | 상태 텍스트, 색상: `TextMuted`, 폰트 11pt |
| `progressBar` | `juce::ProgressBar` | 416 | 292 | 56 | 16 | 처리 중에만 visible, `-1.0` 값 → indeterminate 애니메이션 |

**상태 텍스트 규칙**:
| 상태 | 텍스트 | progressBar |
|------|--------|-------------|
| 초기 | "모델을 선택하세요" | 숨김 |
| 준비 | "준비 완료 — base 모델 로드됨" | 숨김 |
| 캡처 중 | "캡처 중… (재생 위치: 00:01:23)" | 숨김 |
| 처리 중 | "처리 중… 청크 2/5" | 표시 |
| 완료 | "완료 — 37개 세그먼트 전사됨" | 숨김 |
| 오류 | "오류: 모델 파일을 읽을 수 없습니다" | 숨김 |

---

## LookAndFeel 적용 규칙 (`WaekyuciLookAndFeel`)

```cpp
// 버튼 색상 오버라이드
Colour findColour(int colourId) override {
    if (colourId == TextButton::buttonColourId)     return Colour(0xFF0F3460); // Accent
    if (colourId == TextButton::buttonOnColourId)   return Colour(0xFFE94560); // Highlight
    if (colourId == TextEditor::backgroundColourId) return Colour(0xFF16213E); // Surface
    if (colourId == TextEditor::textColourId)       return Colour(0xFFEAEAEA); // Text
    if (colourId == ComboBox::backgroundColourId)   return Colour(0xFF16213E); // Surface
    return LookAndFeel_V4::findColour(colourId);
}

// 공통 폰트
Font getTextButtonFont(TextButton&, int) override {
    return Font("Inter", 13.f, Font::plain);
}
```

---

## resized() 좌표 요약 (PluginEditor::resized() 구현용)

```cpp
void PluginEditor::resized() {
    modelPathLabel  .setBounds(8,   8,   360, 32);
    browseButton    .setBounds(376, 8,    96, 32);
    languageCombo   .setBounds(8,   48,  120, 36);
    processButton   .setBounds(136, 48,  160, 36);
    exportSrtButton .setBounds(304, 48,   80, 36);
    exportVttButton .setBounds(392, 48,   80, 36);
    transcriptEditor.setBounds(8,   92,  464, 188);
    statusLabel     .setBounds(8,   288, 400, 24);
    progressBar     .setBounds(416, 292,  56, 16);
}
```

---

## /dev 에 넘길 구현 목록

| 컴포넌트 / 파일 | 구현 요청 사항 |
|-----------------|---------------|
| `Source/WaekyuciLookAndFeel.h` | 위 `findColour` + `getTextButtonFont` 구현 |
| `Source/PluginEditor.h/.cpp` | 9개 컴포넌트 선언, `resized()` 좌표 적용, 버튼 콜백 연결 |
| `Source/PluginEditor.cpp` | `processButton` 클릭 → `PluginProcessor::startTranscription()` 호출, 완료 콜백 → `transcriptEditor` 업데이트, `exportSrtButton` → 파일 저장 다이얼로그 |
| `Source/TranscriptSegment.h` | `{ double startSec, endSec; juce::String text; }` 구조체 |
