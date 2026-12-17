// 이 파일은 무엇을 하나요?
// BMP 머리말 읽기: 처음 두 글자가 "BM", 18번째 바이트부터 가로, 22번째 바이트부터 세로예요.

#include "image_probe.hpp"

#include <array>
#include <cstddef>
#include <fstream>

namespace wind::tools {
namespace {

constexpr std::size_t kHeaderBytes = 26;
constexpr std::size_t kWidthAt = 18;
constexpr std::size_t kHeightAt = 22;

// 네 바이트를 작은 자리부터 모아 정수 하나로 (음수도 될 수 있어요)
std::int64_t read_int32(const std::array<char, kHeaderBytes>& bytes, std::size_t at) {
    std::uint32_t value = 0;
    for (std::size_t i = 0; i < 4; ++i) {
        value |= static_cast<std::uint32_t>(static_cast<unsigned char>(bytes[at + i])) << (8 * i);
    }
    return static_cast<std::int32_t>(value);
}

}  // namespace

std::optional<ImageSize> probe_bmp(const std::filesystem::path& path) {
    std::ifstream file(path, std::ios::binary);
    std::array<char, kHeaderBytes> bytes{};
    if (!file.read(bytes.data(), static_cast<std::streamsize>(bytes.size())) || bytes[0] != 'B' || bytes[1] != 'M') {
        return std::nullopt;
    }
    ImageSize size{read_int32(bytes, kWidthAt), read_int32(bytes, kHeightAt)};
    if (size.height < 0) size.height = -size.height;  // 세로가 음수면 "위에서부터 적은 그림"이라는 뜻
    if (size.width <= 0 || size.height == 0) return std::nullopt;
    return size;
}

}  // namespace wind::tools
