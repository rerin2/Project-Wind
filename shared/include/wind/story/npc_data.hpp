#pragma once

// 이 파일은 무엇을 하나요?
// 마을 사람(NPC) 한 명의 설명이에요. (명세 11.1, 18a)
// 어디에 서 있는지는 맵 파일(entities의 "npc")이 정하고, 여기에는 누구인지와 어떻게 생겼는지만 있어요.
// 상점 주인 표시(상호작용 종류)는 상점을 만드는 18b에서 더해요.

#include "wind/combat/sprite_strip.hpp"

#include <string>

namespace wind::story {

struct NpcData {
    std::string id;
    std::string name;            // 대화창에 보여 줄 이름
    combat::SpriteStrip sprite;  // 서 있는 그림 띠: 0 = 보통, 1 = 숨 쉬기(몸이 1픽셀 내려감), 2 = 눈 깜빡임
    std::string portrait;        // 대화창 얼굴 그림 (64x64, 콘텐츠 폴더 기준)
    std::string dialogue;        // 대화 파일 (콘텐츠 폴더 기준)
};

}  // namespace wind::story
