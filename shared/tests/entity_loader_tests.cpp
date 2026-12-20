// 이 파일은 무엇을 하나요?
// 맵 물건(entities) 읽기를 숙제 검사(테스트)해요.
// - 올바른 허수아비 한 개를 읽어요
// - 모르는 종류, 맵 밖, id 중복, 같은 칸, 폴더 밖 파일, 등장 자리·출구 위는 거절해요
// - 19b: 안개 문은 같은 맵의 몬스터를 지켜야 해요
#include "wind/content/entity_loader.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <string_view>

namespace {

using nlohmann::json;
using wind::content::ErrorList;
using wind::content::parse_entities;

bool has_error_at(const ErrorList& errors, std::string_view field) {
    return std::ranges::any_of(errors.items(), [field](const auto& e) { return e.field == field; });
}

// 10x8 맵, 등장 자리 (1,1), 출구 (0,4)
wind::world::MapData make_map() {
    wind::world::MapData map;
    map.width = 10;
    map.height = 8;
    map.spawn_points.push_back({"default", {1, 1}});
    wind::world::MapExit exit;
    exit.area_min = {0, 4};
    exit.area_max = {0, 4};
    map.exits.push_back(exit);
    return map;
}

json dummy(std::string id, int x, int y) {
    return json{{"type", "training_dummy"}, {"id", id}, {"x", x}, {"y", y},
                {"data", "props\\training_dummy.json"}};
}

TEST(EntityLoader, ParsesTrainingDummy) {
    auto map = make_map();
    ErrorList errors;
    parse_entities(json::array({dummy("d1", 5, 3)}), "meadow.json", map, errors);
    ASSERT_TRUE(errors.empty()) << wind::content::to_string(errors.items().front());
    ASSERT_EQ(map.entities.size(), 1u);
    EXPECT_EQ(map.entities[0].type, wind::world::EntityType::TrainingDummy);
    EXPECT_EQ(map.entities[0].id, "d1");
    EXPECT_EQ(map.entities[0].tile, (wind::world::TileCoord{5, 3}));
    EXPECT_EQ(map.entities[0].data, "props/training_dummy.json");  // "\"는 "/"로 정리돼요
}

TEST(EntityLoader, ParsesMonster) {
    auto map = make_map();
    auto slime = dummy("s1", 4, 2);
    slime["type"] = "monster";                   // 몬스터 (11a)
    slime["data"] = "monsters/slime_green.json";
    ErrorList errors;
    parse_entities(json::array({slime}), "meadow.json", map, errors);
    ASSERT_TRUE(errors.empty()) << wind::content::to_string(errors.items().front());
    ASSERT_EQ(map.entities.size(), 1u);
    EXPECT_EQ(map.entities[0].type, wind::world::EntityType::Monster);
    EXPECT_FALSE(wind::world::blocks_movement(map.entities[0].type));  // 몬스터는 칸을 막지 않아요
}

TEST(EntityLoader, RejectsBadEntities) {
    auto map = make_map();
    auto unknown = dummy("u", 2, 2);
    unknown["type"] = "dragon";             // 모르는 종류
    auto outside = dummy("o", 10, 2);       // 가로 10칸 맵에서 x = 10은 밖
    auto escape = dummy("e", 3, 3);
    escape["data"] = "../secret.json";      // 콘텐츠 폴더 밖
    ErrorList errors;
    parse_entities(json::array({unknown, outside, escape}), "m.json", map, errors);
    EXPECT_TRUE(has_error_at(errors, "entities[0].type"));
    EXPECT_TRUE(has_error_at(errors, "entities[1].x"));
    EXPECT_TRUE(has_error_at(errors, "entities[2].data"));
    EXPECT_TRUE(map.entities.empty());
}

TEST(EntityLoader, RejectsOverlaps) {
    auto map = make_map();
    ErrorList errors;
    parse_entities(json::array({dummy("a", 5, 3), dummy("a", 6, 3),   // id 중복
                                dummy("b", 5, 3),                       // 같은 칸
                                dummy("c", 1, 1),                       // 등장 자리 위
                                dummy("d", 0, 4)}),                     // 출구 위
                   "m.json", map, errors);
    EXPECT_TRUE(has_error_at(errors, "entities[1].id"));
    EXPECT_TRUE(has_error_at(errors, "entities[2]"));
    EXPECT_TRUE(has_error_at(errors, "entities[3]"));
    EXPECT_TRUE(has_error_at(errors, "entities[4]"));
    ASSERT_EQ(map.entities.size(), 1u);  // 처음 것만 남아요
}

TEST(EntityLoader, RejectsNonArray) {
    auto map = make_map();
    ErrorList errors;
    parse_entities(json::object(), "m.json", map, errors);
    EXPECT_TRUE(has_error_at(errors, "entities"));
}

}  // namespace

// ---------------------------------------------------------------- 13b: 캣닢 쿠션 ----

namespace {

json cushion(std::string id, int x, int y) {
    return json{{"type", "save_point"}, {"id", id}, {"x", x}, {"y", y}};
}

}  // namespace

TEST(EntityLoader, ParsesSavePointWithoutDataFile) {
    auto map = make_map();
    ErrorList errors;
    auto entry = cushion("c1", 5, 3);
    entry["display_name"] = "시작 쿠션";
    parse_entities(json::array({entry, cushion("c2", 6, 3)}), "meadow.json", map, errors);
    ASSERT_TRUE(errors.empty()) << wind::content::to_string(errors.items().front());
    ASSERT_EQ(map.entities.size(), 2u);
    EXPECT_EQ(map.entities[0].type, wind::world::EntityType::SavePoint);
    EXPECT_EQ(map.entities[0].display_name, "시작 쿠션");
    EXPECT_TRUE(map.entities[0].data.empty());         // 설명 파일이 없어요
    EXPECT_TRUE(map.entities[1].display_name.empty());  // 이름은 선택
    EXPECT_FALSE(wind::world::blocks_movement(wind::world::EntityType::SavePoint));  // 올라설 수 있어요
}

TEST(EntityLoader, RejectsSavePointNamedLikeSpawn) {
    auto map = make_map();
    ErrorList errors;
    parse_entities(json::array({cushion("default", 5, 3)}), "meadow.json", map, errors);  // 등장 자리 이름과 같음
    EXPECT_TRUE(has_error_at(errors, "entities[0].id"));
    EXPECT_TRUE(map.entities.empty());
}

TEST(EntityLoader, RejectsBadSavePointName) {
    auto map = make_map();
    ErrorList errors;
    auto entry = cushion("c1", 5, 3);
    entry["display_name"] = 7;  // 글자가 아니에요
    parse_entities(json::array({entry}), "meadow.json", map, errors);
    EXPECT_FALSE(errors.empty());
}

// ---------------------------------------------------------------- 18a: 마을 사람 ----

TEST(EntityLoader, NpcNeedsDataAndBlocksMovement) {
    const json npc{{"type", "npc"}, {"id", "n1"}, {"x", 5}, {"y", 3}, {"data", "npcs/moka.json"}};
    auto map = make_map();
    ErrorList errors;
    parse_entities(json::array({npc}), "village.json", map, errors);
    ASSERT_TRUE(errors.empty()) << wind::content::to_string(errors.items().front());
    ASSERT_EQ(map.entities.size(), 1u);
    EXPECT_EQ(map.entities[0].type, wind::world::EntityType::Npc);
    EXPECT_TRUE(wind::world::blocks_movement(map.entities[0].type));  // 사람을 뚫고 지나갈 수 없어요

    auto broken = npc;  // 누구인지 적은 파일이 없으면 오류
    broken.erase("data");
    auto other = make_map();
    ErrorList missing;
    parse_entities(json::array({broken}), "village.json", other, missing);
    EXPECT_FALSE(missing.empty());
}

// ---- 안개 문 (19b) ----

namespace {

// 안개 문 한 칸: 설명 파일 대신 지키는 몬스터 id를 적어요
json gate(std::string id, int x, int y, std::string guards) {
    return json{{"type", "boss_gate"}, {"id", id}, {"x", x}, {"y", y}, {"guards", guards}};
}

TEST(EntityLoader, ParsesBossGateGuardingAMonster) {
    auto map = make_map();
    auto boss = dummy("queen", 6, 3);
    boss["type"] = "monster";
    boss["data"] = "monsters/crystal_queen.json";
    ErrorList errors;
    parse_entities(json::array({boss, gate("g1", 4, 3, "queen"), gate("g2", 4, 2, "queen")}), "m.json", map, errors);
    ASSERT_TRUE(errors.empty()) << wind::content::to_string(errors.items().front());
    ASSERT_EQ(map.entities.size(), 3u);
    EXPECT_EQ(map.entities[1].type, wind::world::EntityType::BossGate);
    EXPECT_EQ(map.entities[1].guards, "queen");
    EXPECT_TRUE(map.entities[1].data.empty());                          // 설명 파일이 없어요
    EXPECT_FALSE(wind::world::blocks_movement(map.entities[1].type));  // 평소엔 지나갈 수 있어요
}

TEST(EntityLoader, RejectsBossGateWithoutItsMonster) {
    auto map = make_map();
    ErrorList errors;
    auto missing = gate("g1", 4, 3, "nobody");      // 맵에 없는 몬스터
    auto no_guard = gate("g2", 4, 2, "x");
    no_guard.erase("guards");                        // 지키는 몬스터를 안 적었어요
    parse_entities(json::array({missing, no_guard, dummy("nobody", 6, 6)}), "m.json", map, errors);
    EXPECT_TRUE(has_error_at(errors, "entities.g1.guards"));  // 허수아비는 몬스터가 아니에요
    EXPECT_TRUE(has_error_at(errors, "entities[1].guards"));
}

}  // namespace
