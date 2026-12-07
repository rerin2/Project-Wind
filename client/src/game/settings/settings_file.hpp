#pragma once

// 이 파일은 무엇을 하나요?
// 설정 묶음(GameSettings) ⇄ settings.json 읽기·쓰기예요. (명세 12.1, 13.3, 17b)
// 형식은 docs/SAVE_FORMAT.md 7절에 있어요.
// - 설정 파일은 밖에서 온 믿을 수 없는 입력이에요. 크기(최대 64KB)·모양·범위를 확인해요.
// - 저장 파일과 달리 "틀린 칸만 기본값"으로 되돌려요. 설정 하나가 틀렸다고 다른 설정까지 잃으면 불편하니까요.
//   키 설정은 한 칸이라도 틀리거나 겹치면 키 설정 전체를 기본으로 되돌려요(반쯤 섞이면 겹칠 수 있어서).
// - 쓰기는 원자적으로 해요(.tmp에 쓰고 이름 바꾸기). 실패해도 이전 파일이 남아요.

#include "game/settings/game_settings.hpp"

#include <nlohmann/json.hpp>

#include <cstdint>
#include <filesystem>
#include <string>
#include <vector>

namespace wind::game {

// 설정 파일 형식 번호
inline constexpr int kSettingsVersion = 1;
// 설정 파일 최대 크기 (보통 2KB쯤)
inline constexpr std::uintmax_t kMaxSettingsBytes = 64u * 1024u;

// 읽은 결과
struct SettingsLoad {
    enum class Status : std::uint8_t {
        Missing,     // 파일이 없어요 → 기본값 (처음 켬)
        Ok,          // 모두 맞게 읽었어요
        Repaired,    // 읽었지만 틀린 칸은 기본값으로 바꿨어요 (problems에 이유)
        Unreadable,  // JSON이 아니거나, 너무 크거나, 모르는 형식 번호 → 전부 기본값 (problems에 이유)
    };
    GameSettings settings;
    Status status = Status::Missing;
    std::vector<std::string> problems;  // 로그에 남길 이유 (사람이 읽는 영어)
};

// 설정 → JSON
[[nodiscard]] nlohmann::json settings_to_json(const GameSettings& settings);
// JSON → 설정. 틀린 칸은 기본값으로 두고 이유를 problems에 더해요 (형식 번호는 보지 않아요)
[[nodiscard]] GameSettings settings_from_json(const nlohmann::json& json, std::vector<std::string>& problems);
// 파일 읽기 (어떤 파일이어도 멈추지 않아요)
[[nodiscard]] SettingsLoad load_settings(const std::filesystem::path& file);
// 파일 쓰기 (폴더가 없으면 만들어요). 실패하면 false와 이유
bool save_settings(const std::filesystem::path& file, const GameSettings& settings, std::string& error);

}  // namespace wind::game
