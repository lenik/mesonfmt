#include "meson/formatter.hpp"
#include "meson/parser.hpp"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>

namespace {

std::string read_file(const std::string &path) {
    std::ifstream in(path);
    std::ostringstream ss;
    ss << in.rdbuf();
    return ss.str();
}

} // namespace

int main() {
    const std::vector<std::string> files = {
        "example/meson-1.build",
        "example/meson-2.build",
        "example/meson-3.build",
        "example/meson-4.build",
        "example/meson-5.build",
        "example/meson-6.build",
    };

    meson::Parser parser;

    for (const auto &rel : files) {
        const std::string path = std::string(MESONFMT_SOURCE_ROOT) + "/" + rel;
        const std::string source = read_file(path);
        const auto parsed = parser.parse(source);
        if (!parsed.ok()) {
            return 1;
        }

        const std::string pretty = meson::format_pretty(source);
        if (pretty.empty()) {
            return 1;
        }
        const std::string preserve = meson::format_preserve(source, *parsed.root, false);
        if (preserve != source) {
            return 1;
        }
    }

    const std::string comment_case =
        "project('x')  # keep this comment\n"
        "a = '# not comment'\n"
        "b = 1         # and this one\n";
    const auto comment_parsed = parser.parse(comment_case);
    if (!comment_parsed.ok()) {
        return 1;
    }
    if (meson::format_preserve(comment_case, *comment_parsed.root, false) != comment_case) {
        return 1;
    }

    const std::string call_indent_case =
        "foo = files(\n"
        "'a.c',\n"
        "'b.c',\n"
        ")\n"
        "bar = dep.get_variable(\n"
        "'libdir',\n"
        ")\n";
    const std::string pretty_calls = meson::format_pretty(call_indent_case);
    if (pretty_calls.find("    'a.c',") == std::string::npos) {
        return 1;
    }
    if (pretty_calls.find("    'libdir',") == std::string::npos) {
        return 1;
    }

    const std::string nested_call_case =
        "if true\n"
        "dep.get_variable(\n"
        "'libdir',\n"
        ")\n"
        "endif\n";
    const std::string pretty_nested = meson::format_pretty(nested_call_case);
    if (pretty_nested.find("    dep.get_variable(") == std::string::npos) {
        return 1;
    }
    if (pretty_nested.find("        'libdir',") == std::string::npos) {
        return 1;
    }

    const std::string container_case =
        "arr = [\n"
        "'a',\n"
        "'b',\n"
        "]\n"
        "map = {\n"
        "'k': 'v',\n"
        "}\n";
    const std::string pretty_container = meson::format_pretty(container_case);
    if (pretty_container.find("    'a',") == std::string::npos) {
        return 1;
    }
    if (pretty_container.find("    'k': 'v',") == std::string::npos) {
        return 1;
    }

    return 0;
}
