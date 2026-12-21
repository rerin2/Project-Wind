// 이 파일은 무엇을 하나요?
// 화면 줌: 도화지 베끼기 → 네모 잘라 키워 붙이기 (설명은 frame_zoom.hpp).

#include "engine/render/frame_zoom.hpp"

#include "wind/log.hpp"

#include <SDL3/SDL.h>

namespace wind::engine {

bool zoom_frame(SDL_Renderer* renderer, SDL_Texture* frame, SDL_Texture* scratch, RectF window) {
    // 1) 지금 도화지를 빈 도화지에 그대로 베껴요 (둘 다 섞기 없음이라 덮어써요)
    if (!SDL_SetRenderTarget(renderer, scratch)) {
        log::error("Cannot draw into the zoom texture: {}", SDL_GetError());
        SDL_SetRenderTarget(renderer, frame);  // 원래 도화지로 돌아가요
        return false;
    }
    SDL_RenderTexture(renderer, frame, nullptr, nullptr);
    // 2) 원래 도화지로 돌아와, 베낀 그림의 네모를 도화지 가득 키워 붙여요
    if (!SDL_SetRenderTarget(renderer, frame)) {
        log::error("Cannot return to the frame target after zoom: {}", SDL_GetError());
        return false;
    }
    const SDL_FRect source{window.x, window.y, window.w, window.h};
    SDL_RenderTexture(renderer, scratch, &source, nullptr);
    return true;
}

}  // namespace wind::engine
