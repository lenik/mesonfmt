#include "meson/union.hpp"
#include "meson/parser.hpp"

#include <string>
#include <vector>

int main() {
    const std::string a =
        "project('a', 'c')\n"
        "subdir('src')\n"
        "dependency('zlib')\n";
    const std::string b =
        "project('b', 'cpp')\n"
        "dependency('zlib')\n"
        "subdir('tools')\n";

    meson::Parser parser;
    auto pa = parser.parse(a);
    auto pb = parser.parse(b);
    if (!pa.ok() || !pb.ok()) {
        return 1;
    }

    std::vector<const meson::Build *> inputs = {pa.root.get(), pb.root.get()};
    auto merged = meson::merge_builds(inputs);
    const std::string text = meson::render_build(*merged);

    const auto reparsed = parser.parse(text);
    if (!reparsed.ok()) {
        return 1;
    }
    int project_count = 0;
    int zlib_count = 0;
    for (const auto &s : reparsed.root->statements) {
        if (s->name == "project") {
            project_count++;
        }
        if (s->raw_text.find("dependency('zlib')") != std::string::npos) {
            zlib_count++;
        }
    }
    if (project_count != 1 || zlib_count != 1) {
        return 1;
    }

    const std::string c =
        "src = 'a.c'\n"
        "usesrc = src\n";
    const std::string d =
        "src = 'b.c'\n"
        "usesrc2 = src\n";
    auto pc = parser.parse(c);
    auto pd = parser.parse(d);
    if (!pc.ok() || !pd.ok()) {
        return 1;
    }
    inputs = {pc.root.get(), pd.root.get()};
    merged = meson::merge_builds(inputs);
    const std::string merged_renamed = meson::render_build(*merged);
    if (merged_renamed.find("src__u2 = 'b.c'") == std::string::npos) {
        return 1;
    }
    if (merged_renamed.find("usesrc2 = src__u2") == std::string::npos) {
        return 1;
    }

    return 0;
}
