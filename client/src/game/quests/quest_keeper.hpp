#pragma once

// 이 파일은 무엇을 하나요?
// 퀘스트 담당이에요. (명세 11.2, 18c) 퀘스트 목록과 주인공의 퀘스트 공책을 가지고, 게임에서 일어난 일을 공책에 이어요.
// - 처치: 이번 박자에 쓰러뜨린 몬스터 / 방문: 지금 있는 맵 / 수집: 가방 속 개수 / 대화: 말을 건 사람
// - 대화창의 질문에 답해요 (DialogueRules): 퀘스트 상태 확인, 퀘스트 받기, 보상 받기
// - 마을 사람 머리 위 표시를 정해요 (18d): 그 사람의 대화에 "지금 받을 수 있는 퀘스트"나 "지금 줄 보상"이 있나
// 필드 밖에 하나만 있어서 맵을 옮겨도 남고, 저장에 들어가요. SDL을 몰라요.

#include "game/quests/quest_mark.hpp"
#include "game/ui/dialogue_rules.hpp"
#include "game/world/npc.hpp"

#include "wind/quest/quest_catalog.hpp"
#include "wind/quest/quest_log.hpp"

#include <filesystem>
#include <optional>
#include <string_view>
#include <utility>
#include <vector>

namespace wind::items {
class Inventory;
class ItemCatalog;
}  // namespace wind::items

namespace wind::game {

class FieldCombat;
class HeroProgress;

class QuestKeeper : public DialogueRules {
public:
    // 퀘스트 목록 파일을 읽어요. 틀렸으면 이유를 기록하고 nullopt
    [[nodiscard]] static std::optional<quest::QuestCatalog> load_catalog(const std::filesystem::path& content_root);
    // bag·items·progress: 수집 개수와 보상을 넣을 곳 (앱이 가지고 있고 이보다 오래 살아요)
    QuestKeeper(quest::QuestCatalog catalog, items::Inventory& bag, const items::ItemCatalog& items, HeroProgress& progress)
        : catalog_(std::move(catalog)), bag_(bag), items_(items), progress_(progress) {}

    // 정해진 박자마다 (필드 계산 뒤): 쓰러뜨린 몬스터, 지금 맵, 가방을 공책과 맞춰요
    void step(const FieldCombat& combat, std::string_view map);
    void defeated(std::string_view monster_id);
    void visited(std::string_view map);
    // 이 사람에게 말을 걸었어요 (대화창을 열기 바로 전에)
    void talked_to(std::string_view npc_id);

    [[nodiscard]] bool holds(const story::QuestCondition& condition) const override;
    bool run(const story::DialogueNode& node) override;

    // 이 대화를 하는 사람의 머리 위 표시. 보상("?")이 새 퀘스트("!")보다 먼저예요
    [[nodiscard]] QuestMark mark_for(const story::Dialogue& dialogue) const;
    // 사람마다 하나씩, npcs와 같은 순서로
    [[nodiscard]] std::vector<QuestMark> marks_for(const std::vector<Npc>& npcs) const;

    [[nodiscard]] const quest::QuestCatalog& catalog() const { return catalog_; }
    [[nodiscard]] quest::QuestLog& log() { return log_; }  // 저장과 불러오기가 써요
    [[nodiscard]] const quest::QuestLog& log() const { return log_; }
    // 지난번 뒤로 일어난 일 (화면 알림용)
    [[nodiscard]] std::vector<quest::QuestEvent> take_events() { return log_.take_events(); }

private:
    quest::QuestCatalog catalog_;
    quest::QuestLog log_;
    items::Inventory& bag_;
    const items::ItemCatalog& items_;
    HeroProgress& progress_;
};

}  // namespace wind::game
