#include "meson/ast.hpp"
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
        const auto parsed = parser.parse(read_file(path));
        if (!parsed.ok() || parsed.root->statements.empty()) {
            return 1;
        }
    }

    const std::string control_text =
        "if host_machine.system() == 'linux'\n"
        "  exe = executable('a', ['a.c'])\n"
        "else\n"
        "  lib = static_library('b', ['b.c'])\n"
        "endif\n"
        "foreach x : ['a', 'b']\n"
        "  y = x\n"
        "endforeach\n";
    const auto control_parsed = parser.parse(control_text);
    if (!control_parsed.ok()) {
        return 1;
    }

    const auto bad_parsed = parser.parse("project('x'\n");
    if (bad_parsed.ok()) {
        return 1;
    }

    return 0;
}
