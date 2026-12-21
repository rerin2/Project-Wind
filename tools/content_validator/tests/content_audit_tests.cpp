// 이 파일은 무엇을 하나요?
// 콘텐츠 전체 검사를 숙제 검사해요.
// - 저장소의 진짜 콘텐츠에는 틀린 곳이 없어야 해요 (콘텐츠를 더할 때마다 이 테스트가 오타를 잡아요)
// - 임시 폴더에 복사한 콘텐츠를 일부러 망가뜨리면, 그곳을 짚어 줘야 해요
#include "content_audit.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>

namespace {

namespace fs = std::filesystem;

// 문제들을 한 줄씩 (실패했을 때 무엇이 틀렸는지 보이게)
std::string lines(const std::vector<wind::content::ContentError>& problems) {
    std::string text;
    for (const auto& p : problems) text += wind::content::to_string(p) + "\n";
    return text;
}

// 콘텐츠 복사본 (커다란 WAV·글꼴은 빈 자리 파일로). 테스트가 끝나면 지워요
class ContentCopy {
public:
    explicit ContentCopy(const std::string& name) : root_(fs::temp_directory_path() / ("wind_audit_" + name)) {
        fs::remove_all(root_);
        const fs::path source{WIND_TEST_CONTENT_DIR};
        for (const auto& entry : fs::recursive_directory_iterator(source)) {
            if (!entry.is_regular_file()) continue;
            const auto target = root_ / fs::relative(entry.path(), source);
            fs::create_directories(target.parent_path());
            const auto kind = entry.path().extension();
            if (kind == ".wav" || kind == ".ttf") {
                std::ofstream(target) << "placeholder";
            } else {
                fs::copy_file(entry.path(), target);
            }
        }
    }
    ~ContentCopy() {
        std::error_code ignored;
        fs::remove_all(root_, ignored);
    }
    // 파일 속 글자 하나를 바꿔요
    void change(const std::string& file, const std::string& from, const std::string& to) {
        std::ifstream in(root_ / file, std::ios::binary);
        std::string text{std::istreambuf_iterator<char>(in), {}};
        in.close();
        const auto at = text.find(from);
        ASSERT_NE(at, std::string::npos) << from << " is not in " << file;
        text.replace(at, from.size(), to);
        std::ofstream(root_ / file, std::ios::binary) << text;
    }
    void remove(const std::string& file) { ASSERT_TRUE(fs::remove(root_ / file)) << file; }
    // 검사를 돌려 문제를 모아요 (다 망가뜨린 뒤 한 번)
    void audit() { problems_ = wind::tools::ContentAudit(root_).run(); }
    // 이 파일에서 이 글자가 든 문제를 찾았나요?
    [[nodiscard]] testing::AssertionResult found(const std::string& file, const std::string& message) const {
        const bool hit = std::any_of(problems_.begin(), problems_.end(), [&](const auto& p) {
            return p.file == file && p.message.find(message) != std::string::npos;
        });
        return (hit ? testing::AssertionSuccess() : testing::AssertionFailure()) << "\n" << lines(problems_);
    }
    [[nodiscard]] std::size_t count() const { return problems_.size(); }

private:
    fs::path root_;
    std::vector<wind::content::ContentError> problems_;
};

}  // namespace

TEST(ContentAudit, RepositoryContentHasNoProblems) {
    wind::tools::ContentAudit audit(WIND_TEST_CONTENT_DIR);
    const auto problems = audit.run();
    EXPECT_TRUE(problems.empty()) << lines(problems);
    EXPECT_GT(audit.checked_files(), 50u);
}

TEST(ContentAudit, WrongFolderIsAProblem) {
    EXPECT_FALSE(wind::tools::ContentAudit("no_such_content_folder").run().empty());
}

TEST(ContentAudit, FindsBrokenMapReferences) {
    ContentCopy copy("maps");
    copy.change("maps/test_meadow.json", "monsters/slime_green.json", "monsters/slime_gren.json");
    copy.change("maps/village.json", "\"to_spawn\": \"from_village\"", "\"to_spawn\": \"from_vilage\"");
    copy.change("maps/village.json", "fx/fireflies.json", "fx/firefly.json");
    copy.change("maps/village.json", "\"music\": \"village\"", "\"music\": \"vilage\"");
    copy.change("maps/village.json", "village_cushion", "meadow_cushion");
    copy.audit();
    EXPECT_TRUE(copy.found("maps/test_meadow.json", "missing monster file: monsters/slime_gren.json"));
    EXPECT_TRUE(copy.found("maps/village.json", "no spawn point from_vilage"));
    EXPECT_TRUE(copy.found("maps/village.json", "missing or broken effect file: fx/firefly.json"));
    EXPECT_TRUE(copy.found("maps/village.json", "unknown music id: vilage"));
    EXPECT_TRUE(copy.found("maps/village.json", "cushion id is already used"));
    EXPECT_EQ(copy.count(), 5u);  // 망가뜨린 다섯 곳만: 멀쩡한 곳을 틀렸다고 하지 않아요
}

TEST(ContentAudit, FindsMissingFilesAndSmallPictures) {
    ContentCopy copy("files");
    copy.remove("dialogue/sol.json");
    copy.remove("audio/sfx/ui_talk.wav");
    copy.remove("monsters/bat.bmp");
    copy.change("items/catalog.json", "\"icon\": 8", "\"icon\": 80");
    copy.change("npcs/moka.json", "[32, 48]", "[64, 48]");  // 세 칸이면 192픽셀이 필요해요
    copy.audit();
    EXPECT_TRUE(copy.found("npcs/sol.json", "missing file: dialogue/sol.json"));
    EXPECT_TRUE(copy.found("audio/sounds.json", "missing file: audio/sfx/ui_talk.wav"));
    EXPECT_TRUE(copy.found("monsters/bat.json", "missing or broken BMP image: monsters/bat.bmp"));
    EXPECT_TRUE(copy.found("items/catalog.json", "needs at least 1296x16"));
    EXPECT_TRUE(copy.found("npcs/moka.json", "needs at least 192x48"));
    // 솔의 대화가 없으면 솔의 퀘스트도 받거나 끝낼 수 없어요 (18c)
    EXPECT_TRUE(copy.found("quests/catalog.json", "no dialogue gives this quest"));
    EXPECT_TRUE(copy.found("quests/catalog.json", "no dialogue pays the reward of this quest"));
    EXPECT_EQ(copy.count(), 7u);
}

TEST(ContentAudit, FindsUnknownIds) {
    ContentCopy copy("ids");
    copy.change("monsters/slime_green.json", "\"slime_jelly\"", "\"slime_jely\"");
    copy.change("spells/star_shard.json", "\"spell_star\"", "\"spell_sta\"");
    copy.change("save_aliases.json", "\"items\": {}", "\"items\": { \"dagger\": \"longsword\", \"old\": \"nothing\" }");
    copy.audit();
    EXPECT_TRUE(copy.found("monsters/slime_green.json", "unknown item: slime_jely"));
    EXPECT_TRUE(copy.found("spells/star_shard.json", "unknown sound id: spell_sta"));
    EXPECT_TRUE(copy.found("save_aliases.json", "old name is still in use"));
    EXPECT_TRUE(copy.found("save_aliases.json", "unknown new name: nothing"));
    EXPECT_EQ(copy.count(), 4u);
}

TEST(ContentAudit, FindsBrokenShops) {
    ContentCopy copy("shops");
    copy.change("shops/moka.json", "\"hp_potion\"", "\"hp_poton\"");
    copy.change("shops/moka.json", "\"moon_blade\"", "\"moon_blad\"");
    copy.change("items/catalog.json", "\"price\": 1000", "\"price\": 0");
    copy.change("npcs/sol.json", "\"schema_version\": 1,", "\"schema_version\": 1, \"shop\": \"shops/moka.json\",");
    copy.audit();
    EXPECT_TRUE(copy.found("shops/moka.json", "unknown item: hp_poton"));
    EXPECT_TRUE(copy.found("shops/moka.json", "unknown spell: moon_blad"));
    EXPECT_TRUE(copy.found("shops/moka.json", "no price in the catalog: greatsword"));
    EXPECT_TRUE(copy.found("npcs/sol.json", "no dialogue node opens this shop"));
    EXPECT_EQ(copy.count(), 4u);
}

TEST(ContentAudit, FindsBrokenQuests) {
    ContentCopy copy("quests");
    copy.change("quests/catalog.json", "\"slime_green\"", "\"slime_gren\"");
    copy.change("quests/catalog.json", "maps/test_forest.json", "maps/test_forrest.json");
    copy.change("dialogue/sol.json", "\"accept\": \"sol_forest\"", "\"accept\": \"sol_forrest\"");
    copy.audit();
    EXPECT_TRUE(copy.found("quests/catalog.json", "unknown target: slime_gren"));
    EXPECT_TRUE(copy.found("quests/catalog.json", "unknown target: maps/test_forrest.json"));
    EXPECT_TRUE(copy.found("quests/catalog.json", "no dialogue gives this quest"));
    EXPECT_TRUE(copy.found("dialogue/sol.json", "unknown quest: sol_forrest"));
    EXPECT_EQ(copy.count(), 4u);
}

// 19d: 걸어서 못 가는 곳에 놓인 몬스터를 찾아요. (10, 1)은 벽에 둘러싸인 작은 바닥 한 칸이에요.
// 등장 자리 두 곳에서 각각 못 닿으니 두 번 알려요.
TEST(ContentAudit, FindsThingsThatCannotBeReached) {
    ContentCopy copy("reach");
    copy.change("maps/cave.json", "\"id\": \"cave_bat_1\", \"x\": 14, \"y\": 10",
                "\"id\": \"cave_bat_1\", \"x\": 10, \"y\": 1");
    copy.audit();
    EXPECT_TRUE(copy.found("maps/cave.json", "entity cannot be reached from spawn point default"));
    EXPECT_TRUE(copy.found("maps/cave.json", "entity cannot be reached from spawn point from_forest"));
    EXPECT_EQ(copy.count(), 2u);
}

// 19b: 보스가 가르치는 마술은 있어야 하고, 안개 문은 보스를 지켜야 해요
TEST(ContentAudit, FindsBrokenBossReferences) {
    ContentCopy copy("boss");
    copy.change("monsters/crystal_queen.json", "\"comet_beam\"", "\"comet_bam\"");
    copy.change("monsters/crystal_queen.json", "\"music\": \"boss\"", "\"music\": \"bos\"");      // 19c
    copy.change("monsters/crystal_queen.json", "\"roar_sfx\": \"boss_roar\"", "\"roar_sfx\": \"roar\"");  // 19c
    copy.change("maps/cave.json", "\"guards\": \"cave_queen\"", "\"guards\": \"cave_beetle_1\"");
    copy.audit();
    EXPECT_TRUE(copy.found("monsters/crystal_queen.json", "unknown spell: comet_bam"));
    EXPECT_TRUE(copy.found("maps/cave.json", "guarded monster is not a boss"));
    EXPECT_TRUE(copy.found("monsters/crystal_queen.json", "unknown music id: bos"));
    EXPECT_TRUE(copy.found("monsters/crystal_queen.json", "unknown sound id: roar"));
    EXPECT_EQ(copy.count(), 4u);
}
