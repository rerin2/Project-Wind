// 이 파일은 무엇을 하나요?
// 대화 파일 읽기: 1) 마디를 하나씩 읽고 2) 마디 이름을 번호로 바꿔 잇고 3) 길이 모두 통하는지 확인해요.

#include "wind/content/dialogue_loader.hpp"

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
    std::size_t node = 0;                          // 이 칸이 있는 마디 번호
    std::optional<std::size_t> choice = std::nullopt;  // 선택지의 next면 그 선택지 번호
};

// "next"가 있으면 읽어서 이음 목록에 적어요 (없으면 "대화 끝"이라 그냥 넘어가요)
void read_link(JsonReader& reader, std::size_t node, std::optional<std::size_t> choice, std::vector<Link>& links) {
    if (!reader.has("next")) return;
    if (auto target = reader.string("next", kMaxIdLength)) {
        links.push_back({reader.field_path("next"), std::move(*target), node, choice});
    }
}

// 마디 하나의 선택지들을 읽어요
void read_choices(JsonReader& reader, std::size_t node_index, story::DialogueNode& node, std::vector<Link>& links) {
    const auto* list = reader.array("choices", kMaxDialogueChoices);
    if (list == nullptr) return;
    if (list->size() < kMinDialogueChoices) {
        reader.error(reader.field_path("choices"), "needs at least 2 choices (use \"next\" for a single path)");
    }
    for (std::size_t i = 0; i < list->size(); ++i) {
        JsonReader item((*list)[i], reader.file(), reader.index_path("choices", i), reader.errors());
        if (!item.valid()) continue;
        auto text = item.string("text", kMaxDialogueChoiceBytes);
        read_link(item, node_index, i, links);
        node.choices.push_back({text ? std::move(*text) : std::string{}, std::nullopt});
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
        story::DialogueNode& node = dialogue.nodes[link.node];
        (link.choice ? node.choices[*link.choice].next : node.next) = found->second;
    }
}

// 이 마디에서 바로 갈 수 있는 곳들 (비어 있는 값 = 대화 끝)
std::vector<std::optional<std::size_t>> ways_out(const story::DialogueNode& node) {
    if (node.choices.empty()) return {node.next};
    std::vector<std::optional<std::size_t>> ways;
    for (const auto& choice : node.choices) ways.push_back(choice.next);
    return ways;
}

// 처음 마디에서 갈 수 있는 마디 표시 (길을 따라가며 색칠하기)
std::vector<bool> reachable_nodes(const story::Dialogue& dialogue) {
    std::vector<bool> seen(dialogue.nodes.size(), false);
    std::vector<std::size_t> todo{dialogue.start};
    seen[dialogue.start] = true;
    while (!todo.empty()) {
        const std::size_t at = todo.back();
        todo.pop_back();
        for (const auto& next : ways_out(dialogue.nodes[at])) {
            if (!next || seen[*next]) continue;
            seen[*next] = true;
            todo.push_back(*next);
        }
    }
    return seen;
}

// 대화를 끝낼 수 있는 마디 표시: 바로 끝나거나, 끝낼 수 있는 마디로 이어지면 돼요.
// 더 바뀌는 것이 없을 때까지 되풀이해요 (많아야 마디 수만큼).
std::vector<bool> finishing_nodes(const story::Dialogue& dialogue) {
    std::vector<bool> ends(dialogue.nodes.size(), false);
    for (bool changed = true; changed;) {
        changed = false;
        for (std::size_t i = 0; i < dialogue.nodes.size(); ++i) {
            if (ends[i]) continue;
            for (const auto& next : ways_out(dialogue.nodes[i])) {
                if (next && !ends[*next]) continue;
                ends[i] = true;
                changed = true;
                break;
            }
        }
    }
    return ends;
}

// 길 검사: 아무도 안 가는 마디, 끝낼 수 없는 마디를 찾아요
void check_flow(const story::Dialogue& dialogue, const std::string& file, ErrorList& errors) {
    const auto reachable = reachable_nodes(dialogue);
    const auto finishing = finishing_nodes(dialogue);
    for (std::size_t i = 0; i < dialogue.nodes.size(); ++i) {
        const std::string path = "nodes[" + std::to_string(i) + "]";
        if (!reachable[i]) errors.add(file, path, "no path leads to this node: " + dialogue.nodes[i].id);
        if (!finishing[i]) errors.add(file, path, "the dialogue can never end from this node: " + dialogue.nodes[i].id);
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
            read_link(item, i, std::nullopt, links);
            if (item.has("choices")) read_choices(item, i, node, links);
            read_opens(item, node);
        }
        dialogue.nodes.push_back(std::move(node));
    }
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
    check_flow(dialogue, file, errors);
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
