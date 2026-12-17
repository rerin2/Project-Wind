#pragma once

// 이 파일은 무엇을 하나요?
// 상점 파일(content/shops/*.json)을 읽어요. (명세 11.3, 14.4, 18b)
// 모양과 범위를 확인해요: 되팔기 비율 0~100, 상품 1~32개, 같은 상품이 두 번 없음, 마술에는 값이 있음.
// 아이템 id와 마술 id가 진짜 있는지는 상점을 여는 게임 쪽(ShopCounter)과 콘텐츠 검사 도구가 봐요.

#include "wind/content/load_result.hpp"
#include "wind/shop/shop_data.hpp"

#include <nlohmann/json.hpp>

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <string>
#include <string_view>

namespace wind::content {

inline constexpr std::int64_t kShopSchemaVersion = 1;
inline constexpr std::size_t kMaxShopStock = 32;             // 상품 종류 상한
inline constexpr std::int64_t kMaxPrice = 1'000'000;         // 물건 하나의 값 상한 (아이템 도감도 같이 써요)

[[nodiscard]] LoadResult<shop::ShopData> parse_shop(const nlohmann::json& document, const std::string& file);
// content_root 안의 path 파일을 읽어요
[[nodiscard]] LoadResult<shop::ShopData> load_shop_file(const std::filesystem::path& content_root, std::string_view path);

}  // namespace wind::content
