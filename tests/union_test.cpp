#include "meson/union.hpp"
#include "meson/parser.hpp"

#include <unordered_map>
#include <string>
#include <vector>

int main() {
    const std::string a =
        "project('a', 'c', version: '1')\n"
        "subdir('src')\n"
        "dependency('zlib')\n";
    const std::string b =
        "project('b', 'cpp', version: '2', license: 'MIT')\n"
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
    if (text.find("project('b', 'cpp'") == std::string::npos) {
        return 1;
    }
    if (text.find("version: '2'") == std::string::npos) {
        return 1;
    }
    if (text.find("license: 'MIT'") == std::string::npos) {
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

    const std::string e =
        "project('x', 'c')\n"
        "# keep me\n"
        "if true\n"
        "    # indented keep\n"
        "    message('hello')\n"
        "endif\n"
        "src = 'x.c'\n"
        "target = src\n";
    const std::string f =
        "# extra block\n"
        "src = 'y.c'\n"
        "target2 = src\n";
    auto pe = parser.parse(e);
    auto pf = parser.parse(f);
    if (!pe.ok() || !pf.ok()) {
        return 1;
    }

    std::vector<meson::SourceBuildInput> preserve_inputs = {
        meson::SourceBuildInput{.build = pe.root.get(), .path = "e.build"},
        meson::SourceBuildInput{.build = pf.root.get(), .path = "f.build"},
    };
    auto merged_preserve = meson::merge_builds(preserve_inputs);
    std::unordered_map<std::string, std::string> sources = {
        {"e.build", e},
        {"f.build", f},
    };
    const std::string preserved = meson::render_build_preserve(*merged_preserve, sources, preserve_inputs);
    if (preserved.find("# keep me") == std::string::npos) {
        return 1;
    }
    if (preserved.find("    # indented keep") == std::string::npos) {
        return 1;
    }
    if (preserved.find("    message('hello')") == std::string::npos) {
        return 1;
    }
    if (preserved.find("# extra block") == std::string::npos) {
        return 1;
    }
    if (preserved.find("src__u2 = 'y.c'") == std::string::npos) {
        return 1;
    }
    if (preserved.find("target2 = src__u2") == std::string::npos) {
        return 1;
    }
    if (preserved.find("project('x', 'c')") == std::string::npos) {
        return 1;
    }
    if (preserved.find("project('y', 'c')") != std::string::npos) {
        return 1;
    }

    return 0;
}
