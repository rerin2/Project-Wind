#pragma once

// 이 파일은 무엇을 하나요?
// 다 그린 도화지의 한 네모를 도화지 가득 키워 붙여요 (화면 줌, 19c).
// 도화지 자신을 읽으면서 같은 도화지에 그릴 수 없어서, 먼저 같은 크기의 빈 도화지(scratch)에 베끼고
// 거기서 네모를 잘라 다시 붙여요. 키울 때는 "가장 가까운 픽셀" 방식이라 도트가 또렷해요.
// Renderer만 써요. SDL 함수를 부르므로 SDL 층(engine/render)에만 있어요.

#include "engine/core/math.hpp"

struct SDL_Renderer;
struct SDL_Texture;

namespace wind::engine {

// frame: 지금 도화지 (그리는 대상), scratch: 같은 크기의 렌더 타깃 텍스처, window: 잘라 낼 네모 (zoom_window)
// 실패하면 기록을 남기고 false (도화지는 줌 없이 그대로이거나, 베끼기 전 모습이에요).
bool zoom_frame(SDL_Renderer* renderer, SDL_Texture* frame, SDL_Texture* scratch, RectF window);

}  // namespace wind::engine
