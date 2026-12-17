// 이 파일은 무엇을 하나요?
// 대화의 길 검사: 갈 수 있는 마디 색칠하기, 끝낼 수 있는 마디 찾기, 보이는 선택지 수 세기.

#include "dialogue_flow.hpp"

#include "wind/content/dialogue_loader.hpp"

#include <algorithm>
#include <cstddef>
#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace wind::content {
namespace {

using Way = std::optional<std::size_t>;  // 갈 마디 번호 (비어 있으면 대화 끝)

// 이 마디에서 바로 갈 수 있는 곳들. always_only면 조건 없이 늘 갈 수 있는 길만
std::vector<Way> ways_out(const story::DialogueNode& node, bool always_only) {
    if (node.choices.empty()) return {node.next};
    std::vector<Way> ways;
    for (const auto& choice : node.choices) {
        if (!always_only || !choice.when) ways.push_back(choice.next);
    }
    return ways;
}

// 시작 마디들에서 갈 수 있는 마디 표시 (길을 따라가며 색칠하기)
std::vector<bool> reachable_nodes(const story::Dialogue& dialogue) {
    std::vector<bool> seen(dialogue.nodes.size(), false);
    std::vector<std::size_t> todo;
    const auto visit = [&](const Way& to) {
        if (!to || seen[*to]) return;
        seen[*to] = true;
        todo.push_back(*to);
    };
    visit(dialogue.start);
    for (const auto& start : dialogue.starts) visit(start.node);
    while (!todo.empty()) {
        const auto& node = dialogue.nodes[todo.back()];
        todo.pop_back();
        for (const auto& next : ways_out(node, false)) visit(next);
        visit(node.if_full);
    }
    return seen;
}

// 언제나 대화를 끝낼 수 있는 마디 표시: 늘 열린 길 하나가 끝이거나 끝낼 수 있는 마디로 이어지면 돼요.
// 보상을 못 받아 가는 마디(if_full)는 고르는 길이 아니라서, 그쪽도 끝낼 수 있어야 해요.
// 더 바뀌는 것이 없을 때까지 되풀이해요 (많아야 마디 수만큼).
std::vector<bool> finishing_nodes(const story::Dialogue& dialogue) {
    std::vector<bool> ends(dialogue.nodes.size(), false);
    const auto finishes = [&](const Way& to) { return !to || ends[*to]; };
    for (bool changed = true; changed;) {
        changed = false;
        for (std::size_t i = 0; i < dialogue.nodes.size(); ++i) {
            if (ends[i] || !finishes(dialogue.nodes[i].if_full)) continue;
            const auto ways = ways_out(dialogue.nodes[i], true);
            if (std::none_of(ways.begin(), ways.end(), finishes)) continue;
            ends[i] = true;
            changed = true;
        }
    }
    return ends;
}

// 한 번에 보일 수 있는 가장 많은 선택지 수. 한 퀘스트는 한 번에 한 상태라서, 퀘스트마다 가장 많은 상태만 세요
std::size_t most_visible(const story::DialogueNode& node) {
    std::size_t always = 0;
    std::map<std::string, std::map<quest::QuestState, std::size_t>> by_quest;
    for (const auto& choice : node.choices) {
        if (choice.when) ++by_quest[choice.when->quest][choice.when->state];
        else ++always;
    }
    for (const auto& [quest, states] : by_quest) {
        std::size_t most = 0;
        for (const auto& [state, count] : states) most = std::max(most, count);
        always += most;
    }
    return always;
}

}  // namespace

void check_dialogue_flow(const story::Dialogue& dialogue, const std::string& file, ErrorList& errors) {
    const auto reachable = reachable_nodes(dialogue);
    const auto finishing = finishing_nodes(dialogue);
    for (std::size_t i = 0; i < dialogue.nodes.size(); ++i) {
        const auto& node = dialogue.nodes[i];
        const std::string path = "nodes[" + std::to_string(i) + "]";
        if (!reachable[i]) errors.add(file, path, "no path leads to this node: " + node.id);
        if (!finishing[i]) errors.add(file, path, "the dialogue can never end from this node: " + node.id);
        if (most_visible(node) > kMaxDialogueChoices) {
            errors.add(file, path + ".choices", "more than 4 choices can be visible at once");
        }
        const bool has_always = std::any_of(node.choices.begin(), node.choices.end(), [](const auto& c) { return !c.when; });
        if (!node.choices.empty() && !has_always) {
            errors.add(file, path + ".choices", "needs a choice without \"if\" so the list is never empty");
        }
        if (node.if_full && dialogue.nodes[*node.if_full].action != story::DialogueAction::None) {
            errors.add(file, path + ".quest.if_full", "must lead to a node without its own \"quest\"");
        }
    }
}

}  // namespace wind::content
