// 이 파일은 무엇을 하나요?
// "퀘스트" 탭: 목록과 고른 퀘스트의 설명을 그려요. 자리 값의 이유는 docs/VISUALS.md "Pause menu" 절.

#include "app/menu_quest_page.hpp"

#include "app/item_setup.hpp"
#include "app/menu_page.hpp"
#include "app/ui_text.hpp"
#include "engine/render/renderer.hpp"
#include "engine/ui/ui_painter.hpp"
#include "game/quests/quest_keeper.hpp"
#include "game/ui/quest_list.hpp"

#include <algorithm>
#include <format>
#include <string>

namespace wind::client {
namespace {

using quest::QuestState;

constexpr float kRow = 17.0f;              // 목록 한 줄 높이
constexpr std::size_t kVisibleRows = 4;    // 한 번에 보이는 줄 (더 많으면 고른 줄을 따라 움직여요)
constexpr float kStatusWidth = 56.0f;      // 줄 오른쪽 "보상 받기" 자리
constexpr float kBarWidth = 2.0f;          // 스크롤 막대
constexpr std::size_t kSummaryLines = 3;   // 할 일 설명 (로더가 받는 가장 긴 글도 들어가요)
constexpr std::size_t kRewardLines = 2;

// 목록 줄 오른쪽 글: 목표가 하나면 개수("3/10"), 여럿이면 이룬 목표 수("1/2")
std::string status_text(const game::QuestRow& row, const quest::QuestLog& log) {
    if (row.state == QuestState::Completed) return "보상 받기";
    if (row.state == QuestState::RewardClaimed) return "끝";
    const auto& targets = row.quest->targets;
    if (targets.size() == 1) return std::format("{}/{}", log.count(*row.quest, 0), targets[0].count);
    return std::format("{}/{}", game::targets_done(*row.quest, log), targets.size());
}

// "보상: 룬 200 · 마나 물약 ×2"
std::string reward_text(const quest::QuestReward& reward, const items::ItemCatalog& items) {
    std::string text = std::format("보상: 룬 {}", reward.runes);
    for (const auto& stack : reward.items) {
        const auto* item = items.find(stack.item_id);
        text += std::format(" · {} ×{}", item != nullptr ? item->name : stack.item_id, stack.count);
    }
    return text;
}

// 1) 목록
void draw_list(const MenuPage& page, const std::vector<game::QuestRow>& rows, const quest::QuestLog& log, std::size_t focused) {
    auto& renderer = page.painter.renderer();
    const auto& theme = page.painter.theme();
    const float line_h = page.painter.line_height(engine::FontStyle::Regular);
    const std::size_t top = game::list_top(focused, kVisibleRows, rows.size());
    const bool scrolls = rows.size() > kVisibleRows;
    const float width = page.box.w - (scrolls ? kBarWidth + 2.0f : 0.0f);
    float y = page.box.y;
    for (std::size_t i = top; i < std::min(rows.size(), top + kVisibleRows); ++i) {
        const auto& row = rows[i];
        if (i == focused) renderer.fill_rect({page.box.x, y, width, kRow}, engine::with_alpha(kMenuRowFocus, page.alpha));
        const float text_y = y + (kRow - line_h) * 0.5f;
        const bool finished = row.state == QuestState::RewardClaimed;
        ui_line(page.painter, {page.box.x + 3.0f, text_y, width - kStatusWidth - 6.0f, line_h}, row.quest->name,
                i == focused ? theme.text_focused : (finished ? theme.text_dim : theme.text), page.alpha);
        ui_line(page.painter, {page.box.x + width - kStatusWidth - 3.0f, text_y, kStatusWidth, line_h}, status_text(row, log),
                row.state == QuestState::Completed ? kMenuGood : theme.text_dim, page.alpha, engine::TextAlign::Right);
        y += kRow;
    }
    if (!scrolls) return;
    const float track = kRow * static_cast<float>(kVisibleRows);  // 스크롤 막대: 지금 보는 곳
    const float scale = track / static_cast<float>(rows.size());
    renderer.fill_rect({page.box.x + page.box.w - kBarWidth, page.box.y + scale * static_cast<float>(top), kBarWidth,
                        scale * static_cast<float>(kVisibleRows)},
                       engine::with_alpha(theme.text_dim, page.alpha));
}

// 여러 줄 글을 쓰고, 다음 글을 쓸 높이를 돌려줘요
float paragraph(const MenuPage& page, float y, const std::string& text, std::size_t max_lines, engine::Color color) {
    const float line_h = page.painter.line_height(engine::FontStyle::Regular);
    engine::TextStyle style;
    style.color = color;
    style.max_lines = max_lines;
    const auto layout = page.painter.text({page.box.x, y, page.box.w, line_h * static_cast<float>(max_lines)}, text, style, page.alpha);
    return y + line_h * static_cast<float>(layout.lines.size());
}

// 2) 고른 퀘스트: 할 일 → 목표 → 보상
void draw_details(const MenuPage& page, float y, const game::QuestRow& row, const quest::QuestLog& log) {
    const auto& theme = page.painter.theme();
    const float line_h = page.painter.line_height(engine::FontStyle::Regular);
    page.painter.renderer().fill_rect({page.box.x, y, page.box.w, 1.0f}, engine::with_alpha(kMenuCellBorder, page.alpha));
    y = paragraph(page, y + 5.0f, row.quest->summary, kSummaryLines, theme.text) + 3.0f;
    for (std::size_t i = 0; i < row.quest->targets.size(); ++i) {
        const auto& target = row.quest->targets[i];
        const std::int32_t count = log.count(*row.quest, i);
        const bool done = count >= target.count;
        const std::string value = done ? "완료" : std::format("{}/{}", count, target.count);
        const engine::RectF box{page.box.x, y, page.box.w, line_h};
        ui_line(page.painter, box, target.label, theme.text_dim, page.alpha);
        ui_line(page.painter, box, value, done ? kMenuGood : theme.text, page.alpha, engine::TextAlign::Right);
        y += line_h;
    }
    const bool finished = row.state == QuestState::RewardClaimed;
    paragraph(page, y + 3.0f, reward_text(row.quest->reward, page.items.catalog) + (finished ? " (받음)" : ""), kRewardLines,
              finished ? theme.text_dim : theme.text_focused);
}

}  // namespace

void draw_quest_page(const MenuPage& page, const game::QuestKeeper& quests, std::size_t focused_row) {
    const auto rows = game::quest_rows(quests.catalog(), quests.log());
    if (rows.empty()) {
        const auto& color = page.painter.theme().text_dim;
        const float y = paragraph(page, page.box.y, "아직 받은 퀘스트가 없어요.", 1, color);
        paragraph(page, y, "머리 위에 !가 뜬 마을 사람에게 말을 걸어 봐요.", 2, color);
        return;
    }
    const std::size_t focused = std::min(focused_row, rows.size() - 1);  // 줄이 줄었어도 안전하게
    draw_list(page, rows, quests.log(), focused);
    draw_details(page, page.box.y + kRow * static_cast<float>(kVisibleRows) + 4.0f, rows[focused], quests.log());
}

}  // namespace wind::client
