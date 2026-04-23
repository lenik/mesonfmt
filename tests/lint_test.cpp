#include "meson/linter.hpp"
#include "meson/parser.hpp"

#include <string>

int main() {
    const std::string text =
        "executable('app', 'main.c')\n"
        "project('demo', 'c')\n"
        "project('demo2', 'cpp')\n";

    meson::Parser parser;
    const auto parsed = parser.parse(text);
    if (!parsed.ok()) {
        return 1;
    }

    const auto issues = meson::lint_build(*parsed.root);
    bool saw_warning = false;
    bool saw_error = false;
    for (const auto &issue : issues) {
        if (issue.severity == meson::Severity::Warning) {
            saw_warning = true;
        }
        if (issue.severity == meson::Severity::Error) {
            saw_error = true;
        }
    }

    return (saw_warning && saw_error) ? 0 : 1;
}
