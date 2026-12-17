// 이 파일은 무엇을 하나요?
// BMP 크기 알아내기를 숙제 검사해요: 진짜 그림, 그림이 아닌 파일, 없는 파일.
#include "image_probe.hpp"

#include <gtest/gtest.h>

namespace {

const std::filesystem::path kContent{WIND_TEST_CONTENT_DIR};

TEST(ImageProbe, ReadsTheSize) {
    const auto size = wind::tools::probe_bmp(kContent / "npcs/talk_bubble.bmp");
    ASSERT_TRUE(size.has_value());
    EXPECT_EQ(size->width, 16);
    EXPECT_EQ(size->height, 16);
}

TEST(ImageProbe, RejectsOtherFiles) {
    EXPECT_FALSE(wind::tools::probe_bmp(kContent / "items/catalog.json").has_value());
    EXPECT_FALSE(wind::tools::probe_bmp(kContent / "no_such_file.bmp").has_value());
}

}  // namespace
