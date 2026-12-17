#pragma once

// 이 파일은 무엇을 하나요?
// 퀘스트에서 일어난 일을 화면 알림으로 바꿔요. (명세 11.2, 18c)
// - 큰 일(받음, 다 이룸, 보상): 위쪽 배너로 하나씩 차례로. 앞 배너가 사라진 뒤에 다음 것이 나와요.
// - 개수("초록 슬라임 3/10")와 보상 아이템: 왼쪽 아래 알림 줄
// 대화 중에는 HUD가 숨어 있어서, 대화가 끝날 때까지 모아 뒀다가 보여 줘요.

#include "wind/quest/quest_log.hpp"

#include <deque>
#include <string>

namespace wind::engine {
class SdlAudio;
}
namespace wind::game {
class QuestKeeper;
}

namespace wind::client {

class FieldUi;
class ItemHud;

class QuestAlerts {
public:
    QuestAlerts(game::QuestKeeper& quests, engine::SdlAudio& audio) : quests_(quests), audio_(audio) {}

    // 화면 한 장마다. hud_visible: 지금 HUD가 보이나요 (대화·상점 중이면 false)
    void update(bool hud_visible, FieldUi& ui, ItemHud& items);

private:
    void show(const quest::QuestEvent& event, ItemHud& items);

    game::QuestKeeper& quests_;
    engine::SdlAudio& audio_;
    std::deque<std::string> banners_;  // 차례를 기다리는 배너 글
};

}  // namespace wind::client
