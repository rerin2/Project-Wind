// 이 파일은 무엇을 하나요?
// 콘텐츠 검사의 공통 도우미와, 맵이 아닌 콘텐츠(소리·아이템·마술·공격·몬스터·주민·대화·상점·효과) 검사예요.
// 맵과 이름 바꿈 표 검사는 content_audit_maps.cpp에 있어요.

#include "content_audit.hpp"

#include "image_probe.hpp"

#include "engine/audio/sound_catalog_loader.hpp"
#include "engine/fx/particle_effect_loader.hpp"

#include "wind/content/attack_loader.hpp"
#include "wind/content/content_path.hpp"
#include "wind/content/dialogue_loader.hpp"
#include "wind/content/item_catalog_loader.hpp"
#include "wind/content/monster_loader.hpp"
#include "wind/content/npc_loader.hpp"
#include "wind/content/shop_loader.hpp"
#include "wind/content/spell_loader.hpp"
#include "wind/content/weapon_loader.hpp"

#include <algorithm>
#include <system_error>
#include <utility>

namespace wind::tools {
namespace {

namespace fs = std::filesystem;

constexpr const char* kSoundCatalog = "audio/sounds.json";
constexpr const char* kItemIcons = "items/item_icons.bmp";
constexpr const char* kSpellIcons = "ui/spell_icons.bmp";
constexpr std::int64_t kIcon = 16;      // 아이콘 한 칸 (픽셀)
constexpr std::int64_t kPortrait = 64;  // 대화창 얼굴 크기
constexpr int kMonsterFrames = 2;       // 보통, 공격 예고
constexpr int kNpcFrames = 3;           // 보통, 숨 쉬기, 깜빡임

}  // namespace

ContentAudit::ContentAudit(fs::path content_root) : root_(std::move(content_root)) {}

std::vector<content::ContentError> ContentAudit::run() {
    // 다른 파일이 가리키는 것(소리·아이템·효과)부터 읽어 둬요
    check_sounds();
    check_items();
    check_effects();
    check_spells();
    check_attacks();
    check_monsters();
    check_dialogues();
    check_npcs();
    check_shops();
    check_maps();
    check_quests();
    check_exits();
    check_aliases();
    return std::move(problems_);
}

// ---------------------------------------------------------------- 공통 도우미 ----

void ContentAudit::each_json(std::string_view folder, const std::function<void(const std::string&)>& check) {
    std::vector<std::string> files;
    std::error_code error;
    for (fs::directory_iterator it(root_ / folder, error), end; !error && it != end; it.increment(error)) {
        if (it->path().extension() == ".json") files.push_back(std::string(folder) + "/" + it->path().filename().string());
    }
    if (error) problem(std::string(folder), "", "cannot list folder");
    std::sort(files.begin(), files.end());  // 컴퓨터마다 같은 순서로 알려 주게
    for (const auto& file : files) {
        ++checked_;
        check(file);
    }
}

void ContentAudit::take(const std::vector<content::ContentError>& errors) {
    problems_.insert(problems_.end(), errors.begin(), errors.end());
}

void ContentAudit::problem(const std::string& file, std::string field, std::string message) {
    problems_.push_back({file, std::move(field), std::move(message)});
}

bool ContentAudit::exists(const std::string& path) const {
    const auto full = content::resolve_content_path(root_, path);
    std::error_code error;
    return full && fs::is_regular_file(*full, error);
}

void ContentAudit::need_image(const std::string& file, const std::string& field, const std::string& image,
                              std::int64_t width, std::int64_t height) {
    const auto full = content::resolve_content_path(root_, image);
    const auto size = full ? probe_bmp(*full) : std::nullopt;
    if (!size) {
        problem(file, field, "missing or broken BMP image: " + image);
    } else if (size->width < width || size->height < height) {
        problem(file, field, image + " is " + std::to_string(size->width) + "x" + std::to_string(size->height) +
                                 ", needs at least " + std::to_string(width) + "x" + std::to_string(height));
    }
}

void ContentAudit::need_strip(const std::string& file, const combat::SpriteStrip& strip, int frames) {
    need_image(file, "sprite", strip.image, std::int64_t{strip.frame_width} * frames, strip.frame_height);
}

void ContentAudit::need_sound(const std::string& file, const std::string& field, const std::string& id) {
    if (!id.empty() && !sounds_.find_sound(id)) problem(file, field, "unknown sound id: " + id);
}

void ContentAudit::need_effect(const std::string& file, const std::string& field, const std::string& effect) {
    if (!effect.empty() && !effects_.contains(effect)) problem(file, field, "missing or broken effect file: " + effect);
}

// ---------------------------------------------------------------- 종류마다 ----

// 소리 목록과 그 안의 WAV 파일
void ContentAudit::check_sounds() {
    ++checked_;
    auto loaded = engine::load_sound_catalog_file(root_, kSoundCatalog);
    take(loaded.errors);
    if (!loaded.ok()) return;
    sounds_ = std::move(*loaded.value);
    for (const auto& sound : sounds_.sounds) {
        if (!exists(sound.file)) problem(kSoundCatalog, "sounds." + sound.id, "missing file: " + sound.file);
    }
    for (const auto& music : sounds_.music) {
        if (!exists(music.file)) problem(kSoundCatalog, "music." + music.id, "missing file: " + music.file);
    }
}

// 아이템 도감: 아이콘 번호가 그림 판 안인지, 무기 아이템의 무기 파일이 있는지
void ContentAudit::check_items() {
    const std::string file(content::kItemCatalogPath);
    ++checked_;
    auto loaded = content::load_item_catalog(root_);
    take(loaded.errors);
    if (loaded.ok()) items_ = std::move(*loaded.value);
    for (const auto& id : items_.order()) {
        const auto& item = *items_.find(id);
        need_image(file, "items." + id + ".icon", kItemIcons, (std::int64_t{item.icon} + 1) * kIcon, kIcon);
        if (!item.weapon.empty() && !exists(item.weapon)) problem(file, "items." + id, "missing weapon: " + item.weapon);
    }
    each_json("weapons", [this](const std::string& path) { take(content::load_weapon_file(root_, path).errors); });
}

// 마술: 파일 이름 = 마술 id (게임이 id로 파일을 찾아요), 아이콘, 소리
void ContentAudit::check_spells() {
    each_json("spells", [this](const std::string& path) {
        const auto loaded = content::load_spell_file(root_, path);
        take(loaded.errors);
        if (!loaded.ok()) return;
        const auto& spell = *loaded.value;
        if (path != "spells/" + spell.id + ".json") problem(path, "id", "must match the file name, got " + spell.id);
        spells_.insert(spell.id);
        need_image(path, "icon", kSpellIcons, (std::int64_t{spell.icon} + 1) * kIcon, kIcon);
        need_sound(path, "sfx", spell.sfx.value_or(""));
        need_sound(path, "hit_sfx", spell.hit_sfx.value_or(""));
    });
}

void ContentAudit::check_attacks() {
    each_json("attacks", [this](const std::string& path) {
        const auto loaded = content::load_attack_file(root_, path);
        take(loaded.errors);
        if (!loaded.ok()) return;
        need_sound(path, "sfx", loaded.value->sfx.value_or(""));
        need_sound(path, "hit_sfx", loaded.value->hit_sfx.value_or(""));
        const auto& ring = loaded.value->ring;  // 수정 기둥 파티클 파일 (19d)
        if (ring && ring->burst_fx) need_effect(path, "ring.burst_fx", *ring->burst_fx);
    });
}

// 몬스터: 그림 두 칸, 사라지는 효과, 떨어뜨리는 아이템이 도감에 있는지, 보스가 가르치는 마술이 있는지 (19b)
void ContentAudit::check_monsters() {
    each_json("monsters", [this](const std::string& path) {
        const auto loaded = content::load_monster_file(root_, path);
        take(loaded.errors);
        if (!loaded.ok()) return;
        const auto& monster = *loaded.value;
        monsters_.insert(monster.id);
        need_strip(path, monster.sprite, kMonsterFrames);
        need_effect(path, "death_fx", monster.death_fx.value_or(""));
        for (const auto& drop : monster.drops) {
            if (items_.find(drop.item_id) == nullptr) problem(path, "drops", "unknown item: " + drop.item_id);
        }
        if (monster.boss && !monster.boss->teaches_spell.empty() && !spells_.contains(monster.boss->teaches_spell)) {
            problem(path, "boss.teaches_spell", "unknown spell: " + monster.boss->teaches_spell);
        }
        if (monster.boss) {  // 싸움 음악과 포효 소리가 목록에 있나 (19c)
            if (!monster.boss->music.empty() && !sounds_.find_music(monster.boss->music)) {
                problem(path, "boss.music", "unknown music id: " + monster.boss->music);
            }
            need_sound(path, "boss.roar_sfx", monster.boss->roar_sfx);
        }
    });
}

// 주민: 서 있는 그림 세 칸, 얼굴, 대화 파일. 상점과 "상점을 여는 말"은 둘 다 있거나 둘 다 없어야 해요 (18b)
void ContentAudit::check_npcs() {
    each_json("npcs", [this](const std::string& path) {
        const auto loaded = content::load_npc_file(root_, path);
        take(loaded.errors);
        if (!loaded.ok()) return;
        npcs_.insert(loaded.value->id);
        need_strip(path, loaded.value->sprite, kNpcFrames);
        need_image(path, "portrait", loaded.value->portrait, kPortrait, kPortrait);
        if (!exists(loaded.value->dialogue)) problem(path, "dialogue", "missing file: " + loaded.value->dialogue);
        const std::string& shop = loaded.value->shop;
        if (!shop.empty() && !exists(shop)) problem(path, "shop", "missing file: " + shop);
        if (shop.empty() == shop_talks_.contains(loaded.value->dialogue)) {
            problem(path, "shop", shop.empty() ? "the dialogue opens a shop but this npc has none"
                                               : "no dialogue node opens this shop");
        }
    });
}

void ContentAudit::check_dialogues() {
    each_json("dialogue", [this](const std::string& path) {
        const auto loaded = content::load_dialogue_file(root_, path);
        take(loaded.errors);
        if (!loaded.ok()) return;
        const auto& nodes = loaded.value->nodes;
        if (std::any_of(nodes.begin(), nodes.end(), [](const auto& node) { return node.opens_shop; })) {
            shop_talks_.insert(path);
        }
        // 퀘스트를 말하는 곳을 모두 적어 뒀다가 check_quests가 봐요 (18c)
        for (const auto& start : loaded.value->starts) quest_talks_.emplace(start.when.quest, path);
        for (const auto& node : nodes) {
            for (const auto& choice : node.choices) {
                if (choice.when) quest_talks_.emplace(choice.when->quest, path);
            }
            if (node.action == story::DialogueAction::None) continue;
            quest_talks_.emplace(node.quest, path);
            (node.action == story::DialogueAction::AcceptQuest ? accepted_ : claimed_).insert(node.quest);
        }
    });
}

// 상점: 파는 아이템이 도감에 있고 값이 있는지, 마술이 있는지 (18b)
void ContentAudit::check_shops() {
    each_json("shops", [this](const std::string& path) {
        const auto loaded = content::load_shop_file(root_, path);
        take(loaded.errors);
        if (!loaded.ok()) return;
        for (const auto& entry : loaded.value->stock) {
            if (entry.kind == shop::StockKind::Spell) {
                if (!spells_.contains(entry.id)) problem(path, "stock", "unknown spell: " + entry.id);
                continue;
            }
            const auto* item = items_.find(entry.id);
            if (item == nullptr) {
                problem(path, "stock", "unknown item: " + entry.id);
            } else if (item->price <= 0) {
                problem(path, "stock", "item has no price in the catalog: " + entry.id);
            }
        }
    });
}

void ContentAudit::check_effects() {
    each_json("fx", [this](const std::string& path) {
        const auto loaded = engine::load_particle_effect_file(root_, path);
        take(loaded.errors);
        if (loaded.ok()) effects_.insert(path);
    });
}

}  // namespace wind::tools
