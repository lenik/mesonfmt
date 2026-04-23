#include "union.hpp"

#include <cctype>
#include <sstream>
#include <string>
#include <unordered_map>
#include <unordered_set>

namespace {

std::string trim(const std::string &s) {
    std::size_t b = 0;
    while (b < s.size() && std::isspace(static_cast<unsigned char>(s[b])) != 0) {
        b++;
    }
    std::size_t e = s.size();
    while (e > b && std::isspace(static_cast<unsigned char>(s[e - 1])) != 0) {
        e--;
    }
    return s.substr(b, e - b);
}

std::unique_ptr<meson::Statement> clone_stmt(const meson::Statement &src) {
    std::unique_ptr<meson::Statement> out;
    if (const auto *exe = dynamic_cast<const meson::Executable *>(&src)) {
        (void)exe;
        out = std::make_unique<meson::Executable>();
    } else if (const auto *lib = dynamic_cast<const meson::Library *>(&src)) {
        out = std::make_unique<meson::Library>(lib->kind);
    } else {
        out = std::make_unique<meson::Statement>(src.name);
    }
    out->name = src.name;
    out->args = src.args;
    out->raw_text = src.raw_text;
    out->line = src.line;
    out->column = src.column;
    out->end_line = src.end_line;
    out->end_column = src.end_column;
    return out;
}

std::string stmt_key(const meson::Statement &stmt) {
    const std::string raw = trim(stmt.raw_text);
    if (!raw.empty()) {
        return raw;
    }
    std::ostringstream os;
    os << stmt.name;
    for (const auto &a : stmt.args) {
        os << "|" << a;
    }
    return os.str();
}

bool is_ident_start(char c) { return std::isalpha(static_cast<unsigned char>(c)) != 0 || c == '_'; }

bool is_ident_char(char c) { return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_'; }

bool parse_assigned_var(const std::string &raw, std::string *name) {
    std::size_t i = 0;
    while (i < raw.size() && std::isspace(static_cast<unsigned char>(raw[i])) != 0) {
        i++;
    }
    if (i >= raw.size() || !is_ident_start(raw[i])) {
        return false;
    }
    std::size_t s = i++;
    while (i < raw.size() && is_ident_char(raw[i])) {
        i++;
    }
    std::size_t after_name = i;
    while (i < raw.size() && std::isspace(static_cast<unsigned char>(raw[i])) != 0) {
        i++;
    }
    if (i >= raw.size()) {
        return false;
    }
    if (raw[i] == '=') {
        *name = raw.substr(s, after_name - s);
        return true;
    }
    if (raw[i] == '+' && i + 1 < raw.size() && raw[i + 1] == '=') {
        *name = raw.substr(s, after_name - s);
        return true;
    }
    return false;
}

std::string apply_renames(const std::string &raw,
                          const std::unordered_map<std::string, std::string> &rename_map) {
    if (rename_map.empty()) {
        return raw;
    }
    std::string out;
    bool in_string = false;
    char quote = '\0';
    bool in_comment = false;
    for (std::size_t i = 0; i < raw.size();) {
        const char c = raw[i];
        if (in_comment) {
            out.push_back(c);
            i++;
            continue;
        }
        if (in_string) {
            out.push_back(c);
            if (c == '\\' && i + 1 < raw.size()) {
                out.push_back(raw[i + 1]);
                i += 2;
                continue;
            }
            if (c == quote) {
                in_string = false;
            }
            i++;
            continue;
        }
        if (c == '#') {
            in_comment = true;
            out.push_back(c);
            i++;
            continue;
        }
        if (c == '\'' || c == '"') {
            in_string = true;
            quote = c;
            out.push_back(c);
            i++;
            continue;
        }
        if (is_ident_start(c)) {
            std::size_t s = i++;
            while (i < raw.size() && is_ident_char(raw[i])) {
                i++;
            }
            const std::string id = raw.substr(s, i - s);
            const auto it = rename_map.find(id);
            out += (it == rename_map.end() ? id : it->second);
            continue;
        }
        out.push_back(c);
        i++;
    }
    return out;
}

std::string next_name(const std::string &base, std::unordered_set<std::string> *global_vars,
                      int *counter) {
    std::string candidate;
    do {
        candidate = base + "__u" + std::to_string((*counter)++);
    } while (global_vars->count(candidate) != 0);
    return candidate;
}

} // namespace

namespace meson {

std::unique_ptr<meson::Build> merge_builds(const std::vector<const meson::Build *> &inputs) {
    auto out = std::make_unique<meson::Build>();
    std::unordered_set<std::string> seen;
    std::unordered_set<std::string> global_vars;
    bool has_project = false;
    int rename_counter = 2;

    for (const auto *build : inputs) {
        if (build == nullptr) {
            continue;
        }
        std::unordered_map<std::string, std::string> rename_map;
        for (const auto &stmt : build->statements) {
            if (stmt == nullptr) {
                continue;
            }
            if (stmt->name == "project") {
                if (has_project) {
                    continue;
                }
                has_project = true;
            }
            auto clone = clone_stmt(*stmt);
            clone->raw_text = apply_renames(clone->raw_text, rename_map);

            std::string assigned;
            if (parse_assigned_var(clone->raw_text, &assigned)) {
                if (global_vars.count(assigned) != 0) {
                    const std::string renamed = next_name(assigned, &global_vars, &rename_counter);
                    rename_map[assigned] = renamed;
                    clone->raw_text = apply_renames(stmt->raw_text, rename_map);
                    assigned = renamed;
                }
                global_vars.insert(assigned);
            }

            const std::string key = stmt_key(*clone);
            if (!seen.insert(key).second) {
                continue;
            }
            out->statements.push_back(std::move(clone));
        }
    }

    return out;
}

std::string render_build(const meson::Build &build) {
    std::ostringstream os;
    for (std::size_t i = 0; i < build.statements.size(); i++) {
        const auto &stmt = build.statements[i];
        os << (stmt->raw_text.empty() ? stmt->name : stmt->raw_text);
        if (i + 1 < build.statements.size()) {
            os << "\n\n";
        } else {
            os << "\n";
        }
    }
    return os.str();
}

} // namespace meson
