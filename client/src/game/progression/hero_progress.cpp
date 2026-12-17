// 이 파일은 무엇을 하나요?
// 주인공 진행 상태: 파생값 계산 부르기, 레벨업 비용·확정(전부 아니면 없음), 룬 받기·잃기.

#include "game/progression/hero_progress.hpp"

#include "wind/content/progression_loader.hpp"
#include "wind/log.hpp"

#include <algorithm>
#include <utility>

namespace wind::game {

HeroProgress::HeroProgress(progression::ProgressionRules rules, progression::Stats stats, std::int64_t runes)
    : rules_(std::move(rules)), stats_(stats), wallet_(runes) {}

std::optional<HeroProgress> HeroProgress::load(const std::filesystem::path& content_root,
                                               const progression::Stats& start) {
    auto rules = content::load_progression_rules(content_root);
    if (!rules.ok()) {
        content::log_content_errors("progression rules", rules.errors);  // 어느 파일 어느 칸이 왜 틀렸는지
        log::critical("Cannot start without valid progression rules; see errors above");
        return std::nullopt;
    }
    if (!progression::stats_in_range(start)) {  // 시험용 --stat은 옵션에서 이미 막지만 한 번 더
        log::warn("Start stats out of range; starting with all 10");
        return HeroProgress(std::move(*rules.value));
    }
    if (start != progression::Stats{}) log::info("Start level {} (test stats)", progression::level_of(start));
    return HeroProgress(std::move(*rules.value), start);  // 보통 능력치 모두 10, 룬 0
}

progression::DerivedStats HeroProgress::derived(float equipped_weight) const {
    return progression::derive_stats(stats_, rules_.curves, equipped_weight);
}

progression::DerivedStats HeroProgress::preview(const progression::Stats& target) const {
    return progression::derive_stats(target, rules_.curves);
}

std::optional<std::int64_t> HeroProgress::cost_to(const progression::Stats& target) const {
    if (!progression::stats_in_range(target)) return std::nullopt;  // 1~60 밖
    for (const progression::StatId id : progression::kAllStats) {
        if (target[id] < stats_[id]) return std::nullopt;            // 내리기는 안 돼요
    }
    // 레벨 from → to를 한 칸씩 더해요 (명세 8.3: 레벨마다 비용이 달라요)
    return progression::cost_between(level(), progression::level_of(target), rules_.levels);
}

bool HeroProgress::try_raise(const progression::Stats& target) {
    const auto cost = cost_to(target);
    if (!cost) return false;                       // 이상한 목표
    if (!wallet_.try_spend(*cost)) return false;   // 룬이 모자라면 아무것도 안 바뀌어요
    const int from = level();
    stats_ = target;                               // 룬을 낸 뒤에만 능력치를 바꿔요
    log::info("Level up {} -> {} for {} runes ({} left)", from, level(), *cost, wallet_.amount());
    return true;
}

std::int64_t HeroProgress::earn(std::int64_t runes) {
    const std::int64_t added = wallet_.add(runes);
    if (added > 0) log::info("Runes +{} (now {})", added, wallet_.amount());
    return added;
}

bool HeroProgress::rest_at(std::string_view map, std::string_view cushion_id) {
    last_cushion_ = CushionRef{std::string(map), std::string(cushion_id)};  // 이제 여기서 부활해요
    const bool first = discovered_.emplace(cushion_id).second;              // 처음 넣었으면 처음 찾은 것
    log::info("Rested at cushion '{}' in '{}'{}", cushion_id, map, first ? " (first time)" : "");
    return first;
}

bool HeroProgress::discovered(std::string_view cushion_id) const {
    return discovered_.contains(cushion_id);
}

std::int64_t HeroProgress::fall(std::string_view map, engine::Vec2 at) {
    const std::int64_t lost = wallet_.lose_half();
    last_lost_ = lost;  // "쓰러졌다" 화면이 보여 줘요 (13c)
    // 14e: 되찾지 못한 이전 흔적은 영영 사라져요 (새 흔적에 더하지 않아요)
    last_vanished_ = trace_ ? trace_->amount : 0;
    trace_.reset();
    if (lost > 0) trace_ = RuneTrace{std::string(map), at, lost};  // 잃은 룬이 쓰러진 자리에 남아요
    log::info("Hero fell and lost {} runes (now {}); trace {} at ({:.0f}, {:.0f}) in '{}', {} unrecovered runes vanished",
              lost, wallet_.amount(), lost > 0 ? "left" : "not left", at.x, at.y, map, last_vanished_);
    return lost;
}

std::int64_t HeroProgress::recover_trace() {
    if (!trace_) return 0;  // 흔적이 없어요 (이미 되찾았거나 쓰러진 적 없음)
    const std::int64_t got = wallet_.add(trace_->amount);  // 전부 (상한에서 잘려요)
    log::info("Recovered {} runes from the trace in '{}' (now {})", got, trace_->map, wallet_.amount());
    trace_.reset();  // 한 번만
    return got;
}

bool HeroProgress::restore(const progression::Stats& stats, std::int64_t runes, std::optional<RuneTrace> trace,
                           std::optional<CushionRef> last_cushion, const std::vector<std::string>& discovered) {
    // 하나라도 틀리면 아무것도 안 바꿔요 (저장 읽기가 이미 검사했지만, 다른 길로 불려도 안전하게)
    if (!progression::stats_in_range(stats) || runes < 0 || runes > progression::RuneWallet::kMax) return false;
    if (trace && trace->amount <= 0) return false;
    if (last_cushion && std::find(discovered.begin(), discovered.end(), last_cushion->id) == discovered.end()) {
        return false;
    }
    stats_ = stats;
    wallet_ = progression::RuneWallet(runes);
    trace_ = std::move(trace);
    last_cushion_ = std::move(last_cushion);
    discovered_ = {discovered.begin(), discovered.end()};
    last_lost_ = 0;  // "쓰러졌다" 화면용 값은 이번 실행에서만 써요
    last_vanished_ = 0;
    return true;
}

progression::SpellBook::SlotResult HeroProgress::slot_new_spell(std::string_view id, int intelligence_required) {
    return spells_.put_in_free_slot(id, intelligence_required, stats_[progression::StatId::Intelligence],
                                    static_cast<std::size_t>(derived().spell_slots));
}

std::vector<std::string> HeroProgress::discovered_ids() const {
    return {discovered_.begin(), discovered_.end()};
}

}  // namespace wind::game
