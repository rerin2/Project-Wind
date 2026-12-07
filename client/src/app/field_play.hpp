#pragma once

// 이 파일은 무엇을 하나요?
// 한 판의 게임(필드 화면)을 처음부터 끝까지 돌리는 곳이에요. (17a에서 ClientApp에서 떼어 냈어요)
// - 시작할 때 이 판의 상태(능력치·가방·장비·시계·이름·저장 담당)를 새로 만들어요.
//   그래서 타이틀로 돌아갔다가 다시 시작해도 지난 판의 상태가 남지 않아요.
// - 새 게임이면 첫 자리에서 바로 한 번 저장하고, 이어하기면 저장을 불러와요(손상이면 확인 창).
// - 게임 루프: 입력 → 고정 박자 계산 → 연출 → 그리기 (명세 5.1, 예전 ClientApp::run과 같아요)
// - 일시정지 메뉴 "게임 끄기"면 Quit, "타이틀로"면 화면이 어두워진 뒤 ToTitle로 끝나요.

#include <cstdint>
#include <string>

namespace wind::client {

struct AppContext;

// 어떻게 시작할지 (타이틀이나 실행 옵션이 정해요)
struct PlayRequest {
    bool new_game = false;   // true면 새 게임, false면 이어하기
    int slot = 1;            // 저장 슬롯 1~3
    std::string hero_name;   // 새 게임에서 지은 이름 (비면 기본 이름)
};

// 한 판이 어떻게 끝났나
enum class PlayEnd : std::uint8_t {
    Quit,     // 게임 끄기 (창 닫기·메뉴·--max-frames·미래 버전 저장)
    ToTitle,  // 타이틀로
    Failed,   // 시작할 수 없었어요 (규칙 파일·맵이 틀림, 이유는 로그에)
};

class FieldPlay {
public:
    explicit FieldPlay(AppContext& app) : app_(app) {}

    // 한 판을 끝날 때까지 돌려요
    [[nodiscard]] PlayEnd run(const PlayRequest& request);

private:
    AppContext& app_;
};

}  // namespace wind::client
