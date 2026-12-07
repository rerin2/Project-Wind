#pragma once

// 이 파일은 무엇을 하나요?
// 게임에서 할 수 있는 "동작" 목록이에요. 예: 위로 가기, 구르기, 끄기
// 게임 코드는 "W 키가 눌렸니?"가 아니라 "위로 가기가 눌렸니?"라고 물어봐요.
// 어떤 키가 어떤 동작인지는 InputBindings(키 연결표)가 정해요.

#include <array>
#include <cstddef>
#include <cstdint>

namespace wind::game {

enum class Action : std::uint8_t {
    MoveUp,           // 위로 가기
    MoveDown,         // 아래로 가기
    MoveLeft,         // 왼쪽으로 가기
    MoveRight,        // 오른쪽으로 가기
    Dodge,            // 구르기 (짧고 빠르게 피하기)
    Run,              // 달리기 (누르고 있는 동안, 스태미나를 써요)
    Attack,           // 무기 휘두르기 (J / Z)
    Cast,             // 마술 쓰기 (L / C)
    Interact,         // 살펴보기·쉬기 (E): 캣닢 쿠션에서 쉬고 일어나기 (13b)
    ToggleBag,        // 메뉴를 가방 탭으로 열기·닫기 (I, 14c, 15e부터 메뉴 안)
    SortBag,          // 인벤토리 정렬 (R, 14c)
    NextSpell,        // 다음 마술 칸 고르기 (Q, 15b)
    Confirm,          // UI에서 고른 버튼 누르기 (Enter)
    ToggleUiTest,     // UI 시험판 열기/닫기 (디버그 F7)
    ToggleDebug,      // 디버그 정보 표시 (개발자용 정보 화면 켜기/끄기)
    ToggleCollision,  // 충돌 표시 (못 지나가는 칸과 발 상자 보여 주기)
    Screenshot,       // 스크린샷 찍기 (지금 화면을 그림 파일로 저장)
    SkipTime,         // 시간 3시간 앞으로 (디버그)
    NextWeather,      // 다음 날씨로 (디버그)
    Back,             // UI에서 뒤로·닫기 (Esc). 15e 전에는 "게임 끄기"였어요
    Menu,             // 일시정지 메뉴 열기 (Esc / Tab, 15e)
    NextTab,          // 메뉴 안에서 다음 탭 (Tab, 15e)
    QuickSlot1,       // 단축 아이템 칸 1~4 (필드: 쓰기, 가방 탭: 등록, 15f)
    QuickSlot2,
    QuickSlot3,
    QuickSlot4,
    // 메뉴 안에서 고르기 (17b): 화살표 키는 언제나 되고, 이동 키(예: WASD)도 따라와요.
    // 이동 키를 바꿔도 화살표로 메뉴를 쓸 수 있어서 키 설정에 갇히지 않아요.
    UiUp,
    UiDown,
    UiLeft,
    UiRight,
    Count  // 개수 표시용 (진짜 동작은 아니고, 동작이 몇 개인지 세는 데 써요)
};

inline constexpr std::size_t kActionCount = static_cast<std::size_t>(Action::Count);

// 단축 칸 키 1~4 (15f): 순서 = 칸 번호. 필드(쓰기)와 메뉴 가방 탭(등록)이 같이 써요
inline constexpr std::array<Action, 4> kQuickSlotActions{Action::QuickSlot1, Action::QuickSlot2, Action::QuickSlot3,
                                                         Action::QuickSlot4};

}  // namespace wind::game
