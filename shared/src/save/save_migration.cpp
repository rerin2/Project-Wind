// 이 파일은 무엇을 하나요?
// 저장 파일 버전 변환의 실제 동작과 진짜 변환 단계 표예요 (save_migration.hpp 설명 참고).
// 새 버전을 만들 때: 아래 표 끝에 "옛 버전 → 새 버전" 함수를 하나 더하고, save_data.hpp의
// kSaveSchemaVersion을 1 올리고, docs/SAVE_FORMAT.md와 단계 테스트를 함께 고쳐요.

#include "wind/save/save_migration.hpp"

#include "wind/progression/hero_name.hpp"
#include "wind/save/save_data.hpp"

#include <array>

namespace wind::save {
namespace {

// 1 → 2 (17a): 주인공 이름 칸이 생겼어요. 옛 저장에는 이름이 없어서 기본 이름 "나비"를 넣어요.
// "hero"가 묶음이 아니면 고치지 않고 그대로 둬요(읽기 검사가 손상으로 알려 줘요).
bool add_hero_name(nlohmann::json& doc, content::ErrorList&, const std::string&) {
    auto hero = doc.find("hero");
    if (hero != doc.end() && hero->is_object() && !hero->contains("name")) {
        (*hero)["name"] = std::string(progression::kDefaultHeroName);
    }
    return true;
}

// 2 → 3 (18c): 퀘스트 칸이 생겼어요. 옛 저장은 아직 아무 퀘스트도 안 받은 것이에요.
bool add_quests(nlohmann::json& doc, content::ErrorList&, const std::string&) {
    if (!doc.contains("quests")) doc["quests"] = nlohmann::json::array();
    return true;
}

// 진짜 단계 표: [0] = 1 → 2, [1] = 2 → 3
const std::array<MigrationStep, 2> kSteps{add_hero_name, add_quests};

// 지금 버전 = 1 + 단계 수 (표와 상수가 어긋나면 빌드가 멈춰요)
static_assert(kSaveSchemaVersion == 1 + static_cast<std::int64_t>(std::tuple_size_v<decltype(kSteps)>),
              "kSaveSchemaVersion must equal 1 + number of migration steps");

}  // namespace

std::span<const MigrationStep> save_migration_steps() {
    return kSteps;
}

MigrateResult migrate_save(nlohmann::json& doc, const std::string& file, content::ErrorList& errors,
                           std::span<const MigrationStep> steps) {
    const auto target = 1 + static_cast<std::int64_t>(steps.size());
    // 1) 버전 칸 확인: 정수여야 하고 1 이상
    const auto* version = doc.is_object() && doc.contains("schema_version") ? &doc["schema_version"] : nullptr;
    if (version == nullptr || !version->is_number_integer()) {
        errors.add(file, "schema_version", "missing or not an integer");
        return MigrateResult::Invalid;
    }
    auto current = version->get<std::int64_t>();
    if (current < 1) {
        errors.add(file, "schema_version", "version " + std::to_string(current) + " is below 1");
        return MigrateResult::Invalid;
    }
    // 2) 미래 버전은 칸 뜻을 모르니 손대지 않아요
    if (current > target) {
        errors.add(file, "schema_version",
                   "version " + std::to_string(current) + " is newer than " + std::to_string(target));
        return MigrateResult::TooNew;
    }
    // 3) 한 단계씩 올려요. 단계마다 버전 칸을 고쳐 써서, 중간에 실패해도 어디까지 왔는지 남아요
    while (current < target) {
        const auto& step = steps[static_cast<std::size_t>(current - 1)];
        if (!step || !step(doc, errors, file)) {
            errors.add(file, "schema_version",
                       "cannot upgrade from version " + std::to_string(current) + " to " + std::to_string(current + 1));
            return MigrateResult::Invalid;
        }
        ++current;
        doc["schema_version"] = current;
    }
    return MigrateResult::Ok;
}

}  // namespace wind::save
