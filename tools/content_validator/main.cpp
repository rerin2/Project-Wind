// 이 파일은 무엇을 하나요?
// 콘텐츠 검사 도구의 시작점이에요. 사용법: wind_content_validator [콘텐츠 폴더]
// 틀린 곳을 한 줄씩 보여 주고, 모두 맞으면 0, 틀린 곳이 있으면 1로 끝나요.

#include "content_audit.hpp"

#include <cstdio>
#include <filesystem>

int main(int argc, char** argv) {
    if (argc > 2) {
        std::fputs("usage: wind_content_validator [content folder]\n", stderr);
        return 2;
    }
    wind::tools::ContentAudit audit(std::filesystem::path(argc == 2 ? argv[1] : WIND_DEFAULT_CONTENT_DIR));
    const auto problems = audit.run();
    for (const auto& problem : problems) std::printf("%s\n", wind::content::to_string(problem).c_str());
    std::printf("%zu file(s) checked, %zu problem(s)\n", audit.checked_files(), problems.size());
    return problems.empty() ? 0 : 1;
}
