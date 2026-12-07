// 이 파일은 무엇을 하나요?
// 통역사(SdlPlatform)가 SDL로 창을 만들고, 키보드 소식을 받아 우리 말로 옮기는 곳이에요.

#include "engine/platform/sdl_platform.hpp"

#include "wind/log.hpp"

#include <SDL3/SDL.h>
#include <SDL3_ttf/SDL_ttf.h>

#include <algorithm>
#include <string>

namespace wind::engine {
namespace {

// SDL의 "스캔코드"를 우리 엔진의 Key로 바꿔요.
// 스캔코드 = 키보드 위 "자리" 번호예요. 글자가 아니라 위치라서,
// 한글/영어 자판을 바꿔도 W·A·S·D 자리는 그대로예요. 그래서 이동 키로 쓰기 좋아요.
Key translate(SDL_Scancode code) {
    // 글자 A~Z: SDL 번호도 우리 Key도 알파벳 순서로 붙어 있어서 차이만큼 더해요 (17b)
    if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_Z) {
        return static_cast<Key>(static_cast<int>(Key::A) + (code - SDL_SCANCODE_A));
    }
    // 숫자 1~9: SDL은 1,2,...,9,0 순서라 0은 따로 봐요
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9) {
        return static_cast<Key>(static_cast<int>(Key::Num1) + (code - SDL_SCANCODE_1));
    }
    switch (code) {
        case SDL_SCANCODE_0: return Key::Num0;
        case SDL_SCANCODE_UP: return Key::Up;
        case SDL_SCANCODE_DOWN: return Key::Down;
        case SDL_SCANCODE_LEFT: return Key::Left;
        case SDL_SCANCODE_RIGHT: return Key::Right;
        case SDL_SCANCODE_ESCAPE: return Key::Escape;
        case SDL_SCANCODE_RETURN: return Key::Enter;
        case SDL_SCANCODE_SPACE: return Key::Space;
        case SDL_SCANCODE_TAB: return Key::Tab;
        case SDL_SCANCODE_LSHIFT:
        case SDL_SCANCODE_RSHIFT: return Key::Shift;
        case SDL_SCANCODE_LCTRL:
        case SDL_SCANCODE_RCTRL: return Key::Ctrl;  // 17b
        case SDL_SCANCODE_LALT:
        case SDL_SCANCODE_RALT: return Key::Alt;    // 17b
        case SDL_SCANCODE_F3: return Key::F3;
        case SDL_SCANCODE_F4: return Key::F4;
        case SDL_SCANCODE_F5: return Key::F5;
        case SDL_SCANCODE_F6: return Key::F6;
        case SDL_SCANCODE_F7: return Key::F7;
        case SDL_SCANCODE_F12: return Key::F12;
        case SDL_SCANCODE_BACKSPACE: return Key::Backspace;  // 이름 입력 (17a)
        default: return Key::Unknown;  // 우리 게임이 안 쓰는 키
    }
}

}  // namespace

std::unique_ptr<SdlPlatform> SdlPlatform::create(const WindowConfig& config) {
    // 한글 입력기의 "조합 중인 글자"는 우리가 이름 칸에 직접 그려요 (17a). 창을 만들기 전에 알려 둬야 해요.
    // 실패해도 입력기가 자기 작은 창에 조합 글자를 보여 줄 뿐이라 계속해요.
    if (!SDL_SetHint(SDL_HINT_IME_IMPLEMENTED_UI, "composition")) {
        log::warn("IME composition hint not accepted: {}", SDL_GetError());
    }
    // SDL 시작하기 (영상 기능만). SDL3 함수는 성공하면 true를 돌려줘요.
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        log::critical("SDL_Init failed: {}", SDL_GetError());
        return nullptr;
    }

    // 여기부터는 중간에 실패해도, 이 상자가 사라질 때 이미 만든 것들을 알아서 정리해요.
    std::unique_ptr<SdlPlatform> platform(new SdlPlatform());

    // 창 만들기. RESIZABLE = 사용자가 창 크기를 바꿀 수 있어요.
    platform->window_ =
        SDL_CreateWindow(config.title.c_str(), static_cast<int>(config.width),
                         static_cast<int>(config.height), SDL_WINDOW_RESIZABLE);
    if (platform->window_ == nullptr) {
        log::critical("SDL_CreateWindow failed: {}", SDL_GetError());
        return nullptr;
    }

    // 붓 만들기. nullptr = "알아서 제일 좋은 걸로 골라 줘" (Windows에서는 보통 Direct3D 11)
    platform->sdl_renderer_ = SDL_CreateRenderer(platform->window_, nullptr);
    if (platform->sdl_renderer_ == nullptr) {
        log::critical("SDL_CreateRenderer failed: {}", SDL_GetError());
        return nullptr;
    }

    // VSync(수직 동기화): 모니터가 화면을 바꾸는 박자에 맞춰 그려요. 화면이 찢어져 보이지 않아요.
    // 안 돼도 게임은 할 수 있어서 경고만 남겨요.
    if (!SDL_SetRenderVSync(platform->sdl_renderer_, 1)) {
        log::warn("VSync unavailable: {}", SDL_GetError());
    }

    // 글꼴 도구(SDL_ttf) 시작. 실패하면 글자가 안 보일 뿐 게임은 계속돼요.
    platform->ttf_started_ = TTF_Init();
    if (!platform->ttf_started_) {
        log::error("TTF_Init failed: {}", SDL_GetError());
    }

    // 우리 엔진의 화가를 만들고, 게임 화면 크기(640x360 등)를 정해요.
    platform->renderer_ = std::make_unique<Renderer>(platform->sdl_renderer_);
    platform->text_ = std::make_unique<TextRenderer>(platform->sdl_renderer_);
    if (!platform->renderer_->set_logical_size(config.logical_width, config.logical_height)) {
        return nullptr;
    }
    platform->logical_width_ = config.logical_width;  // 창 배율 계산용 (17b)
    platform->logical_height_ = config.logical_height;

    // 준비 완료! 어떤 SDL 버전과 붓을 쓰는지 기록해요.
    const int version = SDL_GetVersion();
    log::info("SDL {}.{}.{} initialized, renderer '{}', logical size {}x{}",
              SDL_VERSIONNUM_MAJOR(version), SDL_VERSIONNUM_MINOR(version),
              SDL_VERSIONNUM_MICRO(version), SDL_GetRendererName(platform->sdl_renderer_),
              config.logical_width, config.logical_height);
    return platform;
}

SdlPlatform::~SdlPlatform() {
    // 엔진 화가가 가진 스티커 종이(텍스처)는 SDL 붓으로 만든 거예요.
    // 붓을 먼저 버리면 스티커 종이를 치울 방법이 없어지니까, 화가(와 스티커)를 먼저 정리해요.
    text_.reset();
    renderer_.reset();
    if (sdl_renderer_ != nullptr) {
        SDL_DestroyRenderer(sdl_renderer_);
    }
    if (window_ != nullptr) {
        SDL_DestroyWindow(window_);
    }
    if (ttf_started_) {
        TTF_Quit();
    }
    SDL_Quit();  // 마지막으로 SDL 끝내기
}

bool SdlPlatform::pump_events(InputState& input) {
    // 쌓인 소식(이벤트)을 매번 전부 꺼내 봐야 해요.
    // 안 그러면 Windows가 "응답 없음"이라고 생각해요.
    SDL_Event event;
    bool keep_running = true;
    while (SDL_PollEvent(&event)) {
        switch (event.type) {
            case SDL_EVENT_QUIT:
                keep_running = false;  // 창 닫기 버튼을 눌렀어요
                break;
            case SDL_EVENT_KEY_DOWN:
            case SDL_EVENT_KEY_UP:
                // 키를 꾹 누르고 있으면 컴퓨터가 "또 눌림"을 계속 보내요(자동 반복).
                // 우리는 "누르고 있음" 상태로 충분하니까 그 반복 소식은 무시해요.
                if (!event.key.repeat) {
                    input.set_key(translate(event.key.scancode), event.type == SDL_EVENT_KEY_DOWN);
                }
                // 글자 지우기는 꾹 누르면 계속 지워져야 해서 자동 반복도 세요 (17a)
                if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_BACKSPACE) {
                    input.add_backspace();
                }
                break;
            case SDL_EVENT_TEXT_INPUT:
                input.add_typed_text(event.text.text);  // 확정된 글자 (UTF-8)
                input.set_composition({});               // 확정되면 조합은 끝나요
                break;
            case SDL_EVENT_TEXT_EDITING:
                // 한글 입력기가 조합 중인 글자 (예: "ㄴ" → "나"). 우리가 이름 칸에 밑줄로 그려요
                input.set_composition(event.edit.text != nullptr ? event.edit.text : "");
                break;
            case SDL_EVENT_WINDOW_FOCUS_LOST:
                // 다른 창으로 옮겨 가면 키를 뗀 소식을 못 받을 수 있어서, 모든 키를 뗀 것으로 해요.
                input.release_all();
                break;
            default:
                break;  // 나머지 소식은 아직 쓰지 않아요
        }
    }
    return keep_running;
}

void SdlPlatform::set_text_input(bool on) {
    if (on == text_input_ || window_ == nullptr) return;
    // 켜면 운영체제가 글자 입력(한글 입력기 포함) 소식을 보내 줘요. 끄면 조합 중이던 글자도 버려요
    const bool ok = on ? SDL_StartTextInput(window_) : SDL_StopTextInput(window_);
    if (!ok) {
        log::error("Cannot {} text input: {}", on ? "start" : "stop", SDL_GetError());
        return;
    }
    text_input_ = on;
}

bool SdlPlatform::set_display(bool fullscreen, int scale) {
    if (window_ == nullptr) return false;
    if (fullscreen) {
        // 모드 nullptr = "바탕화면 그대로" 전체 화면 (해상도·주사율을 바꾸지 않아서 화면이 깜빡이지 않아요)
        if (!SDL_SetWindowFullscreenMode(window_, nullptr) || !SDL_SetWindowFullscreen(window_, true)) {
            log::error("Cannot enter fullscreen: {}", SDL_GetError());
            return false;
        }
    } else {
        const int clamped = std::clamp(scale, 1, max_window_scale());  // 모니터보다 큰 창은 만들지 않아요
        if (!SDL_SetWindowFullscreen(window_, false) ||
            !SDL_SetWindowSize(window_, logical_width_ * clamped, logical_height_ * clamped) ||
            !SDL_SetWindowPosition(window_, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED)) {
            log::error("Cannot resize the window: {}", SDL_GetError());
            return false;
        }
    }
    // 창 바꾸기는 운영체제가 조금 뒤에 해요. 끝날 때까지 기다려야 다음 장이 새 크기로 그려져요
    if (!SDL_SyncWindow(window_)) {
        log::warn("Window change still pending: {}", SDL_GetError());
    }
    log::info("Display: {}", fullscreen ? std::string("fullscreen") : "window x" + std::to_string(scale));
    return true;
}

int SdlPlatform::max_window_scale() const {
    const SDL_DisplayID display = window_ != nullptr ? SDL_GetDisplayForWindow(window_) : SDL_GetPrimaryDisplay();
    SDL_Rect usable{};
    if (display == 0 || !SDL_GetDisplayUsableBounds(display, &usable) || logical_width_ <= 0 || logical_height_ <= 0) {
        return 1;  // 모니터를 모르면 가장 작은 배율만
    }
    // 창 테두리·제목 줄 몫으로 조금 남겨요 (딱 맞으면 제목 줄이 화면 밖으로 나가요)
    constexpr int kDecorationMargin = 40;
    const int by_width = usable.w / logical_width_;
    const int by_height = (usable.h - kDecorationMargin) / logical_height_;
    return std::max(1, std::min(by_width, by_height));
}

bool SdlPlatform::set_vsync(bool on) {
    if (!SDL_SetRenderVSync(sdl_renderer_, on ? 1 : SDL_RENDERER_VSYNC_DISABLED)) {
        log::warn("Cannot turn VSync {}: {}", on ? "on" : "off", SDL_GetError());
        return false;
    }
    return true;
}

std::filesystem::path SdlPlatform::user_data_dir() {
    // SDL이 운영체제에 맞는 "내 자료 폴더"를 알려 줘요. 회사 이름(org)을 비우면
    // Windows에서는 %APPDATA%\ProjectWIND\ 가 돼요.
    char* raw = SDL_GetPrefPath("", "ProjectWIND");
    if (raw == nullptr) {
        log::error("Cannot find the user data folder: {}", SDL_GetError());
        return {};
    }
    // SDL은 UTF-8 글자를 줘요. 한국어 사용자 이름이 있어도 깨지지 않게 UTF-8로 읽어요.
    const std::u8string utf8(reinterpret_cast<const char8_t*>(raw));
    SDL_free(raw);
    return std::filesystem::path(utf8);
}

}  // namespace wind::engine
