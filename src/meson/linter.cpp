#include "linter.hpp"

namespace meson {

std::vector<LintIssue> lint_build(const meson::Build &root) {
    std::vector<LintIssue> issues;

    bool seen_project = false;
    for (std::size_t i = 0; i < root.statements.size(); i++) {
        const auto &stmt = root.statements[i];

        if (stmt->name == "project") {
            if (i != 0) {
                issues.push_back(LintIssue{
                    .severity = Severity::Warning,
                    .line = stmt->line,
                    .message = "project() should be the first top-level statement",
                });
            }
            if (seen_project) {
                issues.push_back(LintIssue{
                    .severity = Severity::Error,
                    .line = stmt->line,
                    .message = "duplicate project() declaration",
                });
            }
            seen_project = true;
        }

        if ((stmt->name == "executable" || stmt->name == "shared_library" ||
             stmt->name == "static_library") &&
            stmt->args.size() < 2) {
            issues.push_back(LintIssue{
                .severity = Severity::Warning,
                .line = stmt->line,
                .message = stmt->name + "() normally expects at least target name and source list",
            });
        }
    }

    if (!seen_project) {
        issues.push_back(LintIssue{
            .severity = Severity::Warning,
            .line = 1,
            .message = "missing project() declaration",
        });
    }

    return issues;
}

} // namespace meson
