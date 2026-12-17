#pragma once

// 이 파일은 무엇을 하나요?
// 대화창의 "생각" 부분이에요. (명세 6.9, 11.1, 18a) 그리기는 app의 DialogueView가 해요.
// - 글자가 한 자씩 나와요. 쉼표·마침표에서는 잠깐 쉬어서 말하는 것처럼 느껴져요.
// - 확인: 글자가 나오는 중이면 한 번에 다 보여 주고, 다 나왔으면 다음 마디로 (선택지가 있으면 고른 쪽으로)
// - 건너뛰기(Esc): 다음 선택지까지 넘겨요. 선택지가 더 없거나 이미 선택지 앞이면 대화를 닫아요.
// - 선택지가 막 나온 순간에는 잠깐(0.2초) 확인을 안 받아요. 연타하다 엉뚱한 대답을 고르지 않게요.
// - 퀘스트 상태에 따라 시작하는 말과 보이는 선택지가 달라지고, 어떤 말은 퀘스트를 주거나 보상을 줘요 (18c).
//   그 답은 DialogueRules(QuestKeeper)가 해요. 규칙이 없으면 조건은 모두 "아니요"이고 일은 하지 않아요.
// SDL을 몰라서 창 없이 테스트할 수 있어요.

#include "engine/ui/focus_list.hpp"
#include "game/ui/dialogue_rules.hpp"

#include "wind/story/dialogue.hpp"

#include <cstddef>
#include <cstdint>
#include <optional>
#include <string_view>
#include <vector>

namespace wind::game {

inline constexpr float kDialogueSecondsPerChar = 1.0f / 32.0f;  // 1초에 32자
inline constexpr float kDialogueCommaPause = 0.10f;             // 쉼표 뒤에 더 쉬는 시간
inline constexpr float kDialogueStopPause = 0.22f;              // 마침표·물음표·느낌표 뒤
inline constexpr float kDialogueChoiceGuard = 0.2f;             // 선택지가 나온 뒤 확인을 안 받는 시간

enum class DialogueInput : std::uint8_t { Up, Down, Confirm, Skip };
// 키 하나의 결과 (앱이 보고 소리를 내고, Closed면 대화를 끝내요)
enum class DialogueResult : std::uint8_t { None, Moved, Revealed, Advanced, Picked, Closed };

class DialogueBox {
public:
    // 대화를 시작해요. 대본은 복사해 둬요 (맵이 바뀌어도 안전하게)
    // rules: 퀘스트 질문에 답할 곳 (없어도 돼요. 있으면 대화가 끝날 때까지 살아 있어야 해요)
    void open(story::Dialogue dialogue, DialogueRules* rules = nullptr);
    void close() { dialogue_.reset(); }
    [[nodiscard]] bool is_open() const { return dialogue_.has_value(); }
    // 방금 끝난 대화가 "상점 열기" 마디에서 끝났나요? (18b, 다음에 open할 때까지 남아요)
    [[nodiscard]] bool ended_at_shop() const { return ended_at_shop_; }

    // 화면 한 장마다: 글자를 더 보여 줘요. 이번에 새로 나온 글자 수를 돌려줘요 (글자 소리용)
    std::size_t update(float dt_seconds);
    DialogueResult handle(DialogueInput input);

    // 아래는 열려 있을 때만 불러요
    [[nodiscard]] const story::DialogueNode& node() const { return dialogue_->nodes[node_]; }
    [[nodiscard]] std::size_t shown_chars() const { return shown_; }  // 보이는 글자 수
    [[nodiscard]] bool fully_shown() const { return shown_ >= total_; }
    // 선택지를 보여 줄 때인가요? (글이 다 나온 뒤)
    [[nodiscard]] bool choosing() const { return fully_shown() && !choices_.empty(); }
    // 지금 보이는 선택지들 (조건이 안 맞는 것은 빠져 있어요, 18c)
    [[nodiscard]] const std::vector<story::DialogueChoice>& choices() const { return choices_; }
    [[nodiscard]] std::size_t focus() const { return focus_.current(); }
    // 선택지가 나온 뒤 흐른 시간 (나타나는 연출용)
    [[nodiscard]] float choice_seconds() const { return choice_seconds_; }

private:
    void enter(std::size_t node);                                 // 이 마디의 일을 하고, 처음부터 보여 줘요
    [[nodiscard]] bool holds(const story::QuestCondition& when) const { return rules_ != nullptr && rules_->holds(when); }
    DialogueResult go(std::optional<std::size_t> next, DialogueResult moved);  // 다음 마디로, 없으면 닫기
    DialogueResult skip();
    DialogueResult finish();  // 지금 마디에서 대화를 끝내요
    void reveal_all();

    std::optional<story::Dialogue> dialogue_;
    DialogueRules* rules_ = nullptr;
    std::vector<story::DialogueChoice> choices_;  // 지금 마디에서 보이는 선택지
    bool ended_at_shop_ = false;
    std::size_t node_ = 0;
    std::size_t shown_ = 0;         // 보이는 글자 수
    std::size_t shown_bytes_ = 0;   // 보이는 글자의 바이트 길이 (한글은 한 글자가 3바이트)
    std::size_t total_ = 0;         // 이 마디의 글자 수
    float wait_ = 0.0f;             // 다음 글자까지 남은 시간
    float choice_seconds_ = 0.0f;
    engine::FocusList focus_{0};    // 고른 선택지
};

}  // namespace wind::game
