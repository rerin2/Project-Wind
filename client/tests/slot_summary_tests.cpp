// 이 파일은 무엇을 하나요?
// 타이틀 슬롯 요약(17a)을 숙제 검사(테스트)해요: 빈 슬롯, 본/자동 중 새것, 손상, 새 버전.
#include "game/save/slot_summary.hpp"

#include "wind/progression/stats.hpp"
#include "wind/save/save_data.hpp"
#include "wind/save/save_slots.hpp"
#include "wind/save/save_writer.hpp"

#include <gtest/gtest.h>

#include <filesystem>
#include <fstream>
#include <string>

namespace {

namespace fs = std::filesystem;
using wind::game::SlotSummary;
using wind::save::SaveKind;
using State = SlotSummary::State;

// 모양이 맞는 작은 저장 (이름·룬·때만 다르게)
wind::save::SaveData save_with(const std::string& name, std::int64_t saved_at, const std::string& map) {
    wind::save::SaveData d;
    d.game_version = "test";
    d.hero_name = name;
    d.saved_at = saved_at;
    d.play_time_seconds = 3725.0;
    d.position = {map, 208.0f, 408.0f};
    d.bag.resize(1);
    return d;
}

// 테스트마다 빈 저장 폴더 (끝나면 지워요)
struct TempSlots {
    fs::path folder;
    wind::save::SaveSlots slots;
    explicit TempSlots(const std::string& name)
        : folder(fs::temp_directory_path() / ("wind_summary_" + name)), slots(folder) {
        fs::remove_all(folder);
    }
    ~TempSlots() {
        std::error_code ignored;
        fs::remove_all(folder, ignored);
    }
    void write(int slot, SaveKind kind, const wind::save::SaveData& data) {
        std::string error;
        ASSERT_TRUE(slots.write(slot, kind, data, error)) << error;
    }
    void overwrite(int slot, SaveKind kind, const std::string& bytes) {
        std::ofstream(*slots.file_of(slot, kind), std::ios::binary | std::ios::trunc) << bytes;
    }
};

TEST(SlotSummary, EmptyFolderIsAllEmpty) {
    TempSlots t("empty");
    const auto all = wind::game::summarize_slots(t.slots);
    for (int i = 0; i < 3; ++i) {
        EXPECT_EQ(all[static_cast<std::size_t>(i)].slot, i + 1);
        EXPECT_EQ(all[static_cast<std::size_t>(i)].state, State::Empty);
        EXPECT_FALSE(all[static_cast<std::size_t>(i)].has_save());
    }
}

TEST(SlotSummary, ShowsTheNewerOfMainAndAuto) {
    TempSlots t("newer");
    t.write(2, SaveKind::Main, save_with("나비", 100, "maps/test_meadow.json"));
    t.write(2, SaveKind::Auto, save_with("나비", 200, "maps/test_cave.json"));  // 지역 전환이 더 나중
    const auto s = wind::game::summarize_slot(t.slots, 2);
    EXPECT_EQ(s.state, State::Ready);
    EXPECT_EQ(s.hero_name, "나비");
    EXPECT_EQ(s.map, "maps/test_cave.json");
    EXPECT_EQ(s.saved_at, 200);
    EXPECT_EQ(s.level, wind::progression::level_of(save_with("나비", 0, "").stats));  // 능력치에서 계산한 레벨
    EXPECT_DOUBLE_EQ(s.play_time_seconds, 3725.0);
}

TEST(SlotSummary, CorruptFileMakesTheSlotDamagedButKeepsTheReadableInfo) {
    TempSlots t("damaged");
    t.write(1, SaveKind::Auto, save_with("호랑", 100, "maps/test_meadow.json"));
    t.write(1, SaveKind::Main, save_with("호랑", 50, "maps/test_meadow.json"));
    t.overwrite(1, SaveKind::Main, "{broken");
    const auto s = wind::game::summarize_slot(t.slots, 1);
    EXPECT_EQ(s.state, State::Damaged);
    EXPECT_EQ(s.hero_name, "호랑");  // 자동 저장은 읽혀요
}

TEST(SlotSummary, FutureVersionIsTooNew) {
    TempSlots t("future");
    t.write(3, SaveKind::Main, save_with("나비", 100, "maps/test_meadow.json"));
    auto doc = wind::save::save_to_json(save_with("나비", 100, "maps/test_meadow.json"));
    doc["schema_version"] = wind::save::kSaveSchemaVersion + 1;
    t.overwrite(3, SaveKind::Main, doc.dump());
    EXPECT_EQ(wind::game::summarize_slot(t.slots, 3).state, State::TooNew);
}

}  // namespace
