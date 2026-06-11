# BUG-001: formatTime 밀리초 절단 오차  ✅ RESOLVED

## 재현 조건
`MarkerWriter::formatTime(double seconds, bool vtt)` 호출 시 소수부가
부동소수점으로 정확히 표현되지 않는 값(예: 4.8, 5.1).

```cpp
int ms = (int)(std::fmod(seconds, 1.0) * 1000.0);
```

| 입력 | fmod * 1000 (실제) | (int) 결과 | 기대값 |
|------|--------------------|-----------|--------|
| 4.8  | 799.99999…         | 799       | 800    |
| 5.1  | 99.99999…          | 99        | 100    |
| 9.3  | 300.00000…         | 300       | 300 ✓  |

## 기대 동작
`4.8` → `00:00:04,800`, `5.1` → `00:00:05,100`

## 실제 동작
`4.8` → `00:00:04,799`, `5.1` → `00:00:05,099` (1ms씩 밀림)

## 영향
SRT/VTT 자막의 타임스탬프가 간헐적으로 1ms 어긋남. 누적되지는 않으나
프레임 정확도가 중요한 영상 워크플로우에서 싱크 오차 가능.

## 근본 원인
`(int)` 캐스트는 내림(truncation). 부동소수점 표현 오차로 실제 값이
정수 경계 바로 아래(x.99999)에 위치하면 1 작은 값으로 잘림.

## 권장 수정
초 단위 분해 자체를 반올림된 총 밀리초에서 시작:

```cpp
juce::String MarkerWriter::formatTime(double seconds, bool vtt) {
    auto totalMs = (juce::int64) std::llround(seconds * 1000.0);
    int ms = (int)(totalMs % 1000); totalMs /= 1000;
    int s  = (int)(totalMs % 60);   totalMs /= 60;
    int m  = (int)(totalMs % 60);   totalMs /= 60;
    int h  = (int) totalMs;
    return juce::String::formatted(vtt ? "%02d:%02d:%02d.%03d"
                                       : "%02d:%02d:%02d,%03d",
                                   h, m, s, ms);
}
```

## 스레드
메시지 (UI/내보내기 경로) — 오디오 스레드 무관

## 심각도
Minor (기능 동작하나 정확도 결함)

## 발견
QA 단계 `MarkerWriterTest` 작성 중 코드 인스펙션으로 발견.
해당 테스트는 올바른 기대값(4.8→800)을 인코딩하므로 수정 전까지 실패함.
