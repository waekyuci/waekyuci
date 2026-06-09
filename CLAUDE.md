# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

**waekyuci** is a cross-DAW audio plugin that brings ReaSpeech-style speech-to-text automation to any DAW. It provides automatic transcription (Whisper-based STT), timeline marker/subtitle generation, and audio editing automation — distributed as VST3, AU, and AAX plugin formats.

## Tech Stack

- **Language**: C++17
- **Plugin Framework**: [JUCE](https://juce.com/) — handles VST3/AU/AAX/Standalone builds from a single codebase
- **STT Engine**: [whisper.cpp](https://github.com/ggerganov/whisper.cpp) — on-device Whisper inference in C++
- **Build System**: CMake (via `CMakeLists.txt`)
- **Target Formats**: VST3 (Windows/macOS/Linux), AU (macOS only), AAX (Pro Tools, requires PACE SDK)

## Build Commands

```bash
# Configure (first time or after CMakeLists changes)
cmake -B build -DCMAKE_BUILD_TYPE=Release

# Build all plugin formats
cmake --build build --config Release

# Build a specific target (e.g., VST3 only)
cmake --build build --target waekyuci_VST3 --config Release

# Debug build
cmake -B build-debug -DCMAKE_BUILD_TYPE=Debug
cmake --build build-debug

# Run tests
cd build && ctest --output-on-failure
```

## Architecture

### Plugin Entry Points
JUCE exposes two main classes that must be implemented:

- **`PluginProcessor`** (`Source/PluginProcessor.h/.cpp`) — `juce::AudioProcessor` subclass. Owns the audio buffer and calls the transcription engine. `processBlock()` captures audio and feeds it to a ring buffer; transcription runs on a background thread.
- **`PluginEditor`** (`Source/PluginEditor.h/.cpp`) — `juce::AudioProcessorEditor` subclass. Renders the UI (waveform view, transcript panel, marker list).

### Transcription Pipeline

```
DAW audio buffer
  → Ring buffer (lock-free, audio thread)
  → VAD (voice activity detection, background thread)
  → whisper.cpp inference (background thread)
  → TranscriptResult (timestamp + text segments)
  → DAW timeline markers / subtitle export
```

The audio thread must never block — all Whisper inference happens off the audio thread via a dedicated `TranscriptionWorker`.

### DAW Marker Integration
JUCE provides `juce::AudioPlayHead` for reading DAW transport position. Writing markers back to the DAW timeline uses:
- **Reaper**: `IReaperHostApplication` (via JUCE VST extension)
- **Other DAWs**: MIDI output of marker cues, or a sidecar file (`.txt`/`.srt`/`.vtt`)

### Key Files (once created)
| Path | Purpose |
|------|---------|
| `CMakeLists.txt` | Defines plugin targets, links JUCE modules and whisper.cpp |
| `Source/PluginProcessor.*` | Audio processing, transcription trigger logic |
| `Source/PluginEditor.*` | Plugin UI |
| `Source/TranscriptionWorker.*` | Background thread wrapping whisper.cpp |
| `Source/RingBuffer.h` | Lock-free audio capture buffer |
| `Source/MarkerWriter.*` | Writes results back to DAW timeline |
| `deps/whisper.cpp/` | whisper.cpp submodule |

## CMake / JUCE Setup Pattern

```cmake
cmake_minimum_required(VERSION 3.22)
project(waekyuci VERSION 0.1.0)

add_subdirectory(deps/JUCE)
add_subdirectory(deps/whisper.cpp)

juce_add_plugin(waekyuci
    PLUGIN_MANUFACTURER_CODE Wkci
    PLUGIN_CODE Wkci
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "waekyuci"
)

target_sources(waekyuci PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/TranscriptionWorker.cpp
    Source/MarkerWriter.cpp
)

target_link_libraries(waekyuci PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    whisper
)
```

## Threading Rules

JUCE audio plugins run on multiple threads simultaneously:

- **Audio thread** (`processBlock`): real-time, must never allocate memory or call blocking APIs. Only write to the ring buffer here.
- **Message thread** (UI): all JUCE UI components must be created/destroyed here.
- **Worker thread** (`TranscriptionWorker`): whisper.cpp inference runs here. Use `juce::AbstractFifo` or `std::atomic` flags to communicate results back to the message thread.

Violating these rules causes DAW crashes or audio dropouts.

## Whisper Model Management

- Models are loaded from a local file path (not bundled in the plugin binary due to size).
- On first launch, prompt the user to download a `.gguf` model from `huggingface.co/ggerganov/whisper.cpp`.
- Store the model path in `juce::PropertiesFile` (per-user persistent settings).
- Recommended default: `ggml-base.bin` (~140 MB) for latency/accuracy balance.

## Output Formats

Transcription results should be exportable as:
- **Reaper markers** (via `IReaperHostApplication` MIDI/OSC bridge)
- **SRT subtitle file** — standard `HH:MM:SS,mmm --> HH:MM:SS,mmm\ntext` format
- **WebVTT file** — for video workflows
- **Plain text with timestamps**

## Dependencies (as git submodules)

```bash
git submodule add https://github.com/juce-framework/JUCE deps/JUCE
git submodule add https://github.com/ggerganov/whisper.cpp deps/whisper.cpp
git submodule update --init --recursive
```

## Platform Notes

- **macOS**: AU format requires signing; use `codesign --force --deep --sign -` for local dev.
- **Windows**: VST3 install path is `C:\Program Files\Common Files\VST3\`.
- **AAX (Pro Tools)**: Requires PACE anti-piracy SDK (not open source). Implement last.
- **Linux**: VST3 only; AU and AAX not supported.
