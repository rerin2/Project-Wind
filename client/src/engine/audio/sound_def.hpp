#pragma once

// 이 파일은 무엇을 하나요?
// 소리 목록(content/audio/sounds.json)의 한 줄이에요. (명세 5.9, 17c)
// 효과음 하나, 음악 하나가 "이름(id) → 파일과 튜닝 값"으로 적혀 있어요.
// 게임 데이터(공격 파일 등)는 파일 경로 대신 이 id만 써요 (2026-12-12 개발자와 정함).

#include <string>

namespace wind::engine {

// 효과음 하나
struct SoundDef {
    std::string id;            // 예: "ui_move"
    std::string file;          // 콘텐츠 폴더 기준 WAV 위치 (예: "audio/sfx/ui_move.wav")
    float volume = 1.0f;       // 이 소리만의 크기 0~1 (볼륨 설정과 곱해요)
    int max_voices = 4;        // 같은 소리가 동시에 몇 개까지 날 수 있나
    float pitch_jitter = 0.0f; // 음높이 무작위 폭 (0.05 = 낼 때마다 ±5% 안에서 조금씩 다르게)
};

// 음악 하나 (끝나면 처음부터 다시, 끊김 없이 이어져요)
struct MusicDef {
    std::string id;       // 예: "title"
    std::string file;     // 콘텐츠 폴더 기준 WAV 위치
    float volume = 1.0f;  // 이 곡만의 크기 0~1
};

}  // namespace wind::engine
