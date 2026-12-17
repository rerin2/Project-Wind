#pragma once

// 이 파일은 무엇을 하나요?
// 그림 파일(BMP)의 맨 앞부분만 읽어 크기를 알아내요. 그림 전체를 읽지 않아서 빠르고, SDL 없이 돼요.
// "몬스터 그림에 칸이 두 개 있나?", "아이콘 번호가 그림 판을 넘지 않나?"를 검사할 때 써요.

#include <cstdint>
#include <filesystem>
#include <optional>

namespace wind::tools {

struct ImageSize {
    std::int64_t width = 0;
    std::int64_t height = 0;
};

// BMP가 아니거나 못 읽으면 없음
[[nodiscard]] std::optional<ImageSize> probe_bmp(const std::filesystem::path& path);

}  // namespace wind::tools
