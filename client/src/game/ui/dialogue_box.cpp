// 이 파일은 무엇을 하나요?
// 대화 진행: 글자 한 자씩, 다음 마디, 선택지, 건너뛰기.

#include "game/ui/dialogue_box.hpp"

#include "engine/text/utf8.hpp"

#include <utility>

namespace wind::game {
namespace {

// 이 글자 뒤에 더 쉬는 시간
float pause_after(std::string_view letter) {
    if (letter == ",") return kDialogueCommaPause;
    if (letter == "." || letter == "!" || letter == "?") return kDialogueStopPause;
    return 0.0f;
}

}  // namespace

void DialogueBox::open(story::Dialogue dialogue, DialogueRules* rules) {
    if (dialogue.nodes.empty() || dialogue.start >= dialogue.nodes.size()) return;  // 로더가 미리 걸러요
    dialogue_ = std::move(dialogue);
    ended_at_shop_ = false;
    rules_ = rules;
    // 시작할 말: 위에서부터 조건이 처음 맞는 것, 없으면 보통 시작 (18c)
    for (const auto& start : dialogue_->starts) {
        if (holds(start.when)) return enter(start.node);
    }
    enter(dialogue_->start);
}

void DialogueBox::enter(std::size_t node_index) {
    node_ = node_index;
    // 이 말과 함께 일어나는 일 (퀘스트 받기·보상 받기). 보상을 못 받으면 그 얘기를 하는 마디로 바꿔요.
    // 바뀐 마디에는 일이 없어서(로더가 확인) 한 번만 바뀌어요.
    if (node().action != story::DialogueAction::None && rules_ != nullptr && !rules_->run(node()) && node().if_full) {
        node_ = *node().if_full;
    }
    // 일을 한 뒤의 상태로 보이는 선택지를 골라요
    choices_.clear();
    for (const auto& choice : node().choices) {
        if (!choice.when || holds(*choice.when)) choices_.push_back(choice);
    }
    shown_ = 0;
    shown_bytes_ = 0;
    total_ = engine::utf8_count(node().text);
    wait_ = kDialogueSecondsPerChar;
    choice_seconds_ = 0.0f;
    focus_ = engine::FocusList(choices_.size());
}

std::size_t DialogueBox::update(float dt_seconds) {
    if (!is_open()) return 0;
    if (choosing()) choice_seconds_ += dt_seconds;
    std::size_t added = 0;
    wait_ -= dt_seconds;
    while (!fully_shown() && wait_ <= 0.0f) {  // 화면이 느려도 빠뜨리지 않게, 밀린 글자를 한 번에
        const std::string_view text = node().text;
        const std::size_t bytes = engine::utf8_char_length(text, shown_bytes_);
        wait_ += kDialogueSecondsPerChar + pause_after(text.substr(shown_bytes_, bytes));
        shown_bytes_ += bytes;
        ++shown_;
        ++added;
    }
    return added;
}

void DialogueBox::reveal_all() {
    shown_ = total_;
    shown_bytes_ = node().text.size();
}

DialogueResult DialogueBox::finish() {
    ended_at_shop_ = node().opens_shop;  // 대본을 지우기 전에 적어 둬요
    close();
    return DialogueResult::Closed;
}

DialogueResult DialogueBox::go(std::optional<std::size_t> next, DialogueResult moved) {
    if (!next) return finish();
    enter(*next);
    return moved;
}

DialogueResult DialogueBox::skip() {
    if (choosing()) {  // 이미 선택지 앞: 대답하지 않고 자리를 떠요
        return finish();
    }
    // 선택지가 나올 때까지 넘겨요. 로더가 "끝낼 수 없는 대화"를 걸러서 꼭 멈추지만, 마디 수만큼만 돌아요.
    for (std::size_t i = 0; i < dialogue_->nodes.size() && choices_.empty(); ++i) {
        if (!node().next) return finish();
        enter(*node().next);
    }
    reveal_all();
    return DialogueResult::Advanced;
}

DialogueResult DialogueBox::handle(DialogueInput input) {
    if (!is_open()) return DialogueResult::None;
    if (input == DialogueInput::Skip) return skip();
    if (input == DialogueInput::Up || input == DialogueInput::Down) {
        if (!choosing()) return DialogueResult::None;
        focus_.move(input == DialogueInput::Up ? -1 : 1);
        return DialogueResult::Moved;
    }
    if (!fully_shown()) {  // 글자가 나오는 중: 한 번에 다 보여 줘요
        reveal_all();
        return DialogueResult::Revealed;
    }
    if (choosing()) {
        if (choice_seconds_ < kDialogueChoiceGuard) return DialogueResult::None;  // 연타 막기
        return go(choices_[focus_.current()].next, DialogueResult::Picked);
    }
    return go(node().next, DialogueResult::Advanced);
}

}  // namespace wind::game
