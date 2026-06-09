# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project

**waekyuci** — 크로스 DAW 음성인식(STT) 플러그인. JUCE(C++) + whisper.cpp 기반 VST3/AU/AAX 포맷 배포.

## Skill Delegation Map

작업 전 반드시 해당 스킬을 먼저 호출할 것. 스킬이 해당 역할의 전체 컨텍스트를 제공한다.

| 작업 유형 | 호출 스킬 |
|-----------|-----------|
| 기능 기획 / 요구사항 정의 | `/plan` |
| 코드 구현 / 버그 수정 | `/dev` |
| UI 레이아웃 / JUCE 컴포넌트 | `/design` |
| 테스트 작성 / 품질 검증 | `/qa` |
| 빌드 / 코드사이닝 / 배포 | `/deploy` |

## Non-Negotiables (모든 스킬에 공통 적용)

- **오디오 스레드 (`processBlock`) 에서 메모리 할당 및 블로킹 API 호출 금지** — DAW 크래시 직결
- **Whisper 추론은 반드시 백그라운드 스레드에서만 실행**
- **UI 컴포넌트 생성/소멸은 메시지 스레드에서만**
- 모든 스레드 간 통신은 `juce::AbstractFifo` 또는 `std::atomic` 사용
