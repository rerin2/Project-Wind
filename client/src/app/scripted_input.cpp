// 이 파일은 무엇을 하나요?
// 시험용 가짜 키 누르기(--auto-move, --press)를 키보드 상태에 적어 넣는 곳이에요.

#include "app/scripted_input.hpp"

#include "engine/input/key_names.hpp"

namespace wind::client {

// 방향 -> 화살표 키
engine::Key move_key(world::Direction dir) {
    switch (dir) {
        case world::Direction::Up: return engine::Key::Up;
        case world::Direction::Down: return engine::Key::Down;
        case world::Direction::Left: return engine::Key::Left;
        case world::Direction::Right: return engine::Key::Right;
    }
    return engine::Key::Down;
}

// 시험용 --press 키 이름을 엔진 키로 바꿔요. 이름은 설정 파일과 같은 키 이름표를 써요 (17b)
engine::Key scripted_key(std::string_view name) {
    return engine::key_from_id(name).value_or(engine::Key::Unknown);
}

// frame번째 장: 그 장에 누르기로 한 키는 누르고, 바로 전 장에 눌렀던 키는 떼요.
void apply_scripted_presses(const std::vector<ClientOptions::KeyPress>& presses, std::uint64_t frame,
                            engine::InputState& input) {
    for (const auto& press : presses) {
        if (press.frame == frame) {
            const engine::Key key = scripted_key(press.key);
            input.set_key(key, true);
            if (key == engine::Key::Backspace) input.add_backspace();  // 진짜 키처럼 지우기 한 번 (17a)
        } else if (press.frame + 1 == frame) {
            input.set_key(scripted_key(press.key), false);
        }
    }
}

// frame번째 장: 누르고 있는 구간(from~to) 안이면 누르고, 구간이 막 끝났으면 떼요.
void apply_scripted_holds(const std::vector<ClientOptions::KeyHold>& holds, std::uint64_t frame,
                          engine::InputState& input) {
    for (const auto& hold : holds) {
        if (frame >= hold.from && frame <= hold.to) {
            input.set_key(scripted_key(hold.key), true);
        } else if (frame == hold.to + 1) {
            input.set_key(scripted_key(hold.key), false);
        }
    }
}

// frame번째 장: 그 장의 글자를 "확정된 글자"로 넣어요 (입력기를 거친 것처럼)
void apply_scripted_text(const std::vector<ClientOptions::TypedText>& typed, std::uint64_t frame,
                         engine::InputState& input) {
    for (const auto& entry : typed) {
        if (entry.frame == frame) input.add_typed_text(entry.text);
    }
}

}  // namespace wind::client
