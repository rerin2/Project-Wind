// 이 파일은 무엇을 하나요?
// 대화 파일 읽기: 1) 마디를 하나씩 읽고 2) 마디 이름을 번호로 바꿔 잇고 3) 길이 모두 통하는지 확인해요 (dialogue_flow).

#include "wind/content/dialogue_loader.hpp"

#include "dialogue_flow.hpp"

#include "wind/content/content_path.hpp"
#include "wind/content/json_file.hpp"
#include "wind/content/json_reader.hpp"

#include <map>
#include <optional>
#include <utility>
#include <vector>

namespace wind::content {
namespace {

constexpr std::size_t kMaxIdLength = 64;  // 이름표 글자 수 상한 (바이트)

// "next" 칸 하나: 어디에 적혀 있었고(오류 주소), 어느 마디로 가고 싶은지
struct Link {
    std::string field;                             // 오류 주소 (예: nodes[0].choices[1].next)
    std::string target;                            // 가고 싶은 마디 이름
    enum class From { Next, Choice, IfFull, Start } from = From::Next;  // 어떤 칸인지
    std::size_t index = 0;                         // 이 칸이 있는 마디 번호 (Start면 starts의 번호)
    std::size_t choice = 0;                        // 선택지의 next면 그 선택지 번호
};

// key 칸에 적힌 마디 이름을 이음 목록에 적어요
void read_target(JsonReader& reader, std::string_view key, Link link, std::vector<Link>& links) {
    if (auto target = reader.string(key, kMaxIdLength)) {
        link.field = reader.field_path(key);
        link.target = std::move(*target);
        links.push_back(std::move(link));
    }
}

// "next"가 있으면 읽어서 이음 목록에 적어요 (없으면 "대화 끝"이라 그냥 넘어가요)
void read_next(JsonReader& reader, Link link, std::vector<Link>& links) {
    if (reader.has("next")) read_target(reader, "next", std::move(link), links);
}

// 퀘스트 조건의 두 칸: "quest"와 "state" (18c)
std::optional<story::QuestCondition> read_condition(JsonReader& reader) {
    if (!reader.valid()) return std::nullopt;
    auto quest = reader.string("quest", kMaxIdLength);
    const auto key = reader.string("state", kMaxIdLength);
    const auto state = key ? quest::quest_state_from(*key) : std::nullopt;
    if (key && !state) reader.error(reader.field_path("state"), "unknown quest state: " + *key);
    if (!quest || !state) return std::nullopt;
    return story::QuestCondition{std::move(*quest), *state};
}

// "quest": { "accept": id } 또는 { "claim": id, "if_full": 마디 } (18c): 마디가 나올 때 할 일
void read_action(JsonReader& reader, std::size_t node_index, story::DialogueNode& node, std::vector<Link>& links) {
    if (!reader.has("quest")) return;
    const auto* object = reader.object("quest");
    if (object == nullptr) return;
    JsonReader action(*object, reader.file(), reader.field_path("quest"), reader.errors());
    const bool claim = action.has("claim");
    if (claim == action.has("accept")) {
        action.error(reader.field_path("quest"), "needs exactly one of \"accept\" or \"claim\"");
        return;
    }
    if (auto id = action.string(claim ? "claim" : "accept", kMaxIdLength)) node.quest = std::move(*id);
    node.action = claim ? story::DialogueAction::ClaimReward : story::DialogueAction::AcceptQuest;
    // 가방이 가득하면 할 말이 꼭 있어야 해요 (안 그러면 보상을 준 것처럼 말하고 안 줘요)
    if (claim) {
        read_target(action, "if_full", {.from = Link::From::IfFull, .index = node_index}, links);
    } else if (action.has("if_full")) {
        action.error(action.field_path("if_full"), "only \"claim\" can fail");
    }
}

// 마디 하나의 선택지들을 읽어요
void read_choices(JsonReader& reader, std::size_t node_index, story::DialogueNode& node, std::vector<Link>& links) {
    const auto* list = reader.array("choices", kMaxListedChoices);
    if (list == nullptr) return;
    if (list->size() < kMinDialogueChoices) {
        reader.error(reader.field_path("choices"), "needs at least 2 choices (use \"next\" for a single path)");
    }
    for (std::size_t i = 0; i < list->size(); ++i) {
        JsonReader item((*list)[i], reader.file(), reader.index_path("choices", i), reader.errors());
        if (!item.valid()) continue;
        auto text = item.string("text", kMaxDialogueChoiceBytes);
        read_next(item, {.from = Link::From::Choice, .index = node_index, .choice = i}, links);
        std::optional<story::QuestCondition> when;
        if (item.has("if")) {  // 퀘스트 상태에 따라 보이는 선택지 (18c)
            if (const auto* object = item.object("if")) {
                JsonReader condition(*object, reader.file(), item.field_path("if"), reader.errors());
                when = read_condition(condition);
            }
        }
        node.choices.push_back({text ? std::move(*text) : std::string{}, std::nullopt, std::move(when)});
    }
}

// 퀘스트 상태에 따른 시작 마디들 (선택, 18c). 조건과 "node" 한 칸
void read_starts(JsonReader& reader, story::Dialogue& dialogue, std::vector<Link>& links) {
    const auto* list = reader.has("starts") ? reader.array("starts", kMaxDialogueStarts) : nullptr;
    for (std::size_t i = 0; list != nullptr && i < list->size(); ++i) {
        JsonReader item((*list)[i], reader.file(), reader.index_path("starts", i), reader.errors());
        auto when = read_condition(item);
        if (!when) continue;  // 이유는 공책에 적혔고, 이 대화는 어차피 거절돼요
        read_target(item, "node", {.from = Link::From::Start, .index = i}, links);
        dialogue.starts.push_back({std::move(*when), 0});
    }
}

// "opens": "shop" (선택, 18b): 이 말을 끝으로 대화가 닫히고 상점이 열려요. 그래서 다음 갈 곳이 있으면 안 돼요.
void read_opens(JsonReader& reader, story::DialogueNode& node) {
    if (!reader.has("opens")) return;
    const auto target = reader.string("opens", kMaxIdLength);
    if (!target) return;
    if (*target != "shop") {
        reader.error(reader.field_path("opens"), "unknown window: " + *target);
    } else if (reader.has("next") || reader.has("choices")) {
        reader.error(reader.field_path("opens"), "only a node that ends the dialogue can open a shop");
    } else {
        node.opens_shop = true;
    }
}

// 마디 이름들을 번호로 바꿔 이어요. 없는 마디를 가리키면 오류예요.
void connect(story::Dialogue& dialogue, const std::vector<Link>& links,
             const std::map<std::string, std::size_t>& index_of, const std::string& file, ErrorList& errors) {
    for (const Link& link : links) {
        const auto found = index_of.find(link.target);
        if (found == index_of.end()) {
            errors.add(file, link.field, "unknown dialogue node: " + link.target);
            continue;
        }
        switch (link.from) {
            case Link::From::Next: dialogue.nodes[link.index].next = found->second; break;
            case Link::From::Choice: dialogue.nodes[link.index].choices[link.choice].next = found->second; break;
            case Link::From::IfFull: dialogue.nodes[link.index].if_full = found->second; break;
            case Link::From::Start: dialogue.starts[link.index].node = found->second; break;
        }
    }
}

}  // namespace

LoadResult<story::Dialogue> parse_dialogue(const nlohmann::json& document, const std::string& file) {
    ErrorList errors;
    JsonReader reader(document, file, "", errors);
    if (!reader.valid() || !reader.schema_version(kDialogueSchemaVersion)) {
        if (errors.empty()) errors.add(file, "", "expected a JSON object");
        return {std::nullopt, errors.take()};
    }
    story::Dialogue dialogue;
    if (auto id = reader.string("id", kMaxIdLength)) dialogue.id = std::move(*id);
    const auto start = reader.string("start", kMaxIdLength);
    const auto* nodes = reader.array("nodes", kMaxDialogueNodes);
    if (nodes != nullptr && nodes->empty()) reader.error("nodes", "a dialogue needs at least one node");

    // 1) 마디 읽기. 이음은 모아 뒀다가 다 읽은 뒤에 이어요 (뒤에 나오는 마디도 가리킬 수 있게)
    std::vector<Link> links;
    std::map<std::string, std::size_t> index_of;  // 마디 이름 -> 번호
    for (std::size_t i = 0; nodes != nullptr && i < nodes->size(); ++i) {
        JsonReader item((*nodes)[i], file, reader.index_path("nodes", i), errors);
        story::DialogueNode node;
        if (item.valid()) {
            if (auto id = item.string("id", kMaxIdLength)) node.id = std::move(*id);
            if (auto text = item.string("text", kMaxDialogueTextBytes)) node.text = std::move(*text);
            if (!node.id.empty() && !index_of.emplace(node.id, i).second) {
                item.error(item.field_path("id"), "duplicate dialogue node id: " + node.id);
            }
            if (item.has("next") && item.has("choices")) {
                item.error(item.field_path("next"), "use either \"next\" or \"choices\", not both");
            }
            read_next(item, {.index = i}, links);
            if (item.has("choices")) read_choices(item, i, node, links);
            read_opens(item, node);
            read_action(item, i, node, links);
        }
        dialogue.nodes.push_back(std::move(node));
    }
    read_starts(reader, dialogue, links);
    if (!errors.empty()) return {std::nullopt, errors.take()};  // 모양이 틀리면 이어 보지 않아요

    // 2) 이름을 번호로 잇기
    if (const auto found = index_of.find(*start); found != index_of.end()) {
        dialogue.start = found->second;
    } else {
        reader.error("start", "unknown dialogue node: " + *start);
    }
    connect(dialogue, links, index_of, file, errors);
    if (!errors.empty()) return {std::nullopt, errors.take()};  // 끊긴 연결

    // 3) 길 검사
    check_dialogue_flow(dialogue, file, errors);
    if (!errors.empty()) return {std::nullopt, errors.take()};
    return {std::move(dialogue), {}};
}

LoadResult<story::Dialogue> load_dialogue_file(const std::filesystem::path& content_root, std::string_view path) {
    ErrorList errors;
    const std::string name(path);
    const auto file = resolve_content_path(content_root, path);  // 콘텐츠 폴더 안인지 문지기 검사
    if (!file) {
        errors.add(name, "", "path must stay inside the content folder");
        return {std::nullopt, errors.take()};
    }
    const auto document = read_json_file(*file, name, errors);
    if (!document) return {std::nullopt, errors.take()};
    return parse_dialogue(*document, name);
}

}  // namespace wind::content
