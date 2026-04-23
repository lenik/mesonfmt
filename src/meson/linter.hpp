#ifndef MESON_LINTER_HPP
#define MESON_LINTER_HPP

#include "ast.hpp"

#include <string>
#include <vector>

namespace meson {

enum class Severity {
    Warning,
    Error,
};

struct LintIssue {
    Severity severity = Severity::Warning;
    int line = 1;
    std::string message;
};

std::vector<LintIssue> lint_build(const meson::Build &root);

} // namespace meson

#endif
