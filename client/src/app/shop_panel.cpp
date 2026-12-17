// 이 파일은 무엇을 하나요?
// 상점 창: 키 -> 상점 입력, 거래 -> 소리와 한 줄 글.

#include "app/shop_panel.hpp"

#include "app/hands_hud.hpp"
#include "app/item_setup.hpp"
#include "engine/audio/sdl_audio.hpp"
#include "engine/input/input_state.hpp"
#include "engine/resources/resource_manager.hpp"
#include "game/input/input_bindings.hpp"
#include "game/presentation/loot_view.hpp"
#include "game/progression/hero_progress.hpp"
#include "game/states/field_state.hpp"

#include "wind/log.hpp"

#include <array>
#include <format>
#include <string>
#include <string_view>
#include <utility>

namespace wind::client {
namespace {

constexpr std::string_view kMoveSound = "ui_move";
constexpr std::string_view kPickSound = "ui_confirm";
constexpr std::string_view kBackSound = "ui_back";    // 닫기, 거래 안 됨
constexpr std::string_view kTradeSound = "ui_trade";  // 짤랑

// 키 동작 -> 상점 입력 (대화창처럼 E와 공격 키도 "확인")
constexpr std::array<std::pair<game::Action, game::ShopInput>, 9> kKeys{{
    {game::Action::UiUp, game::ShopInput::Up},
    {game::Action::UiDown, game::ShopInput::Down},
    {game::Action::UiLeft, game::ShopInput::Left},
    {game::Action::UiRight, game::ShopInput::Right},
    {game::Action::Confirm, game::ShopInput::Confirm},
    {game::Action::Interact, game::ShopInput::Confirm},
    {game::Action::Attack, game::ShopInput::Confirm},
    {game::Action::NextTab, game::ShopInput::NextTab},
    {game::Action::Back, game::ShopInput::Back},
}};

// 거래가 안 된 이유
std::string_view reason(shop::TradeResult result) {
    switch (result) {
        case shop::TradeResult::NotEnoughRunes: return "룬이 모자라요";
        case shop::TradeResult::BagFull: return "가방에 자리가 없어요";
        case shop::TradeResult::WalletFull: return "룬을 더 들 수 없어요";
        case shop::TradeResult::AlreadyKnown: return "이미 배운 마술이에요";
        case shop::TradeResult::NotForSale:
        case shop::TradeResult::Done: break;
    }
    return "거래할 수 없어요";
}

}  // namespace

ShopPanel::ShopPanel(engine::ResourceManager& resources, engine::SdlAudio& audio, ItemSetup& items,
                     game::HeroProgress& progress)
    : audio_(audio),
      items_(items),
      progress_(progress),
      content_root_(resources.content_root()),
      view_(items, progress, resources.texture(game::kItemIconsTexture), resources.texture(kSpellIconsTexture)) {}

void ShopPanel::open(shop::ShopData data) {
    counter_.emplace(std::move(data), content_root_, items_.bag, items_.catalog, items_.spells, progress_);
    screen_.open();
    view_.show(counter_->title());
    refresh();
}

void ShopPanel::refresh() {
    rows_ = counter_->rows(screen_.tab());
    screen_.settle(rows_.size());
}

bool ShopPanel::handle_input(const engine::InputState& input, const game::InputBindings& bindings,
                             game::FieldState& field) {
    if (!screen_.is_open()) return false;
    for (const auto& [action, shop_input] : kKeys) {
        if (!screen_.is_open() || !bindings.pressed(action, input)) continue;  // 한 장에 여러 키도 차례로
        const std::int32_t most = screen_.row() < rows_.size() ? rows_[screen_.row()].max_count : 0;
        switch (screen_.handle(shop_input, rows_.size(), most)) {
            case game::ShopResult::Moved:
                view_.clear_message();
                refresh();
                audio_.play(kMoveSound);
                break;
            case game::ShopResult::Picked:
                view_.clear_message();
                audio_.play(kPickSound);
                break;
            case game::ShopResult::Back: audio_.play(kBackSound); break;
            case game::ShopResult::Closed:
                audio_.play(kBackSound);
                field.end_talk();  // 주인공이 다시 움직여요
                break;
            case game::ShopResult::Trade: trade(screen_.count(), field); break;
            case game::ShopResult::Denied: trade(1, field); break;  // 꼭 실패하는 거래라 이유만 알려 줘요
            case game::ShopResult::None: break;
        }
    }
    return bindings.pressed(game::Action::Back, input);
}

void ShopPanel::trade(std::int32_t count, game::FieldState& field) {
    const game::ShopRow row = rows_[screen_.row()];  // 거래하면 줄이 바뀌니 복사해 둬요
    const auto result = counter_->trade(screen_.tab(), row, count);
    if (result != shop::TradeResult::Done) {
        view_.announce(std::string(reason(result)), false);
        audio_.play(kBackSound);
        return;
    }
    const bool selling = screen_.tab() == game::ShopTab::Sell;
    log::info("Shop: {} {} x{} for {} runes (now {})", selling ? "sold" : "bought", row.id, count, row.price * count,
              progress_.runes());
    if (row.kind == shop::StockKind::Spell) {
        field.rearm_spells();  // 빈 마술 칸에 들어갔으면 바로 쓸 수 있게
        view_.announce(std::format("마술을 배웠어요: {}", row.name), true);
    } else {
        view_.announce(std::format("{} {}개를 {}", row.name, count, selling ? "팔았어요" : "샀어요"), true);
    }
    audio_.play(kTradeSound);
    refresh();
}

}  // namespace wind::client
