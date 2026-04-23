#include "union.hpp"

#include <algorithm>
#include <cctype>
#include <limits>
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

std::vector<std::size_t> line_offsets(const std::string &source) {
    std::vector<std::size_t> offsets;
    offsets.push_back(0);
    for (std::size_t i = 0; i < source.size(); i++) {
        if (source[i] == '\n') {
            offsets.push_back(i + 1);
        }
    }
    return offsets;
}

std::size_t source_index_from_pos(const std::string &source,
                                  const std::vector<std::size_t> &offsets, int line, int column) {
    if (offsets.empty()) {
        return 0;
    }
    const int clamped_line = line < 1 ? 1 : line;
    std::size_t line_idx = static_cast<std::size_t>(clamped_line - 1);
    if (line_idx >= offsets.size()) {
        return source.size();
    }
    const std::size_t line_start = offsets[line_idx];
    std::size_t line_end = source.size();
    if (line_idx + 1 < offsets.size()) {
        line_end = offsets[line_idx + 1] - 1;
    }
    const std::size_t line_len = line_end >= line_start ? line_end - line_start : 0;
    const int clamped_col = column < 1 ? 1 : column;
    std::size_t col0 = static_cast<std::size_t>(clamped_col - 1);
    if (col0 > line_len) {
        col0 = line_len;
    }
    return line_start + col0;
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
    out->positional_args = src.positional_args;
    out->keyword_args = src.keyword_args;
    out->raw_text = src.raw_text;
    out->line = src.line;
    out->column = src.column;
    out->end_line = src.end_line;
    out->end_column = src.end_column;
    out->source_path = src.source_path;
    out->rewritten = src.rewritten;
    out->original_raw_text = src.original_raw_text;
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

std::vector<std::string> collect_identifiers(const std::string &raw) {
    std::vector<std::string> ids;
    bool in_string = false;
    char quote = '\0';
    bool in_comment = false;
    for (std::size_t i = 0; i < raw.size();) {
        const char c = raw[i];
        if (in_comment) {
            i++;
            continue;
        }
        if (in_string) {
            if (c == '\\' && i + 1 < raw.size()) {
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
            i++;
            continue;
        }
        if (c == '\'' || c == '"') {
            in_string = true;
            quote = c;
            i++;
            continue;
        }
        if (is_ident_start(c)) {
            std::size_t s = i++;
            while (i < raw.size() && is_ident_char(raw[i])) {
                i++;
            }
            ids.push_back(raw.substr(s, i - s));
            continue;
        }
        i++;
    }
    return ids;
}

std::unordered_map<std::string, std::string> infer_rename_map(const std::string &original_raw,
                                                              const std::string &rewritten_raw) {
    std::unordered_map<std::string, std::string> out;
    const std::vector<std::string> before = collect_identifiers(original_raw);
    const std::vector<std::string> after = collect_identifiers(rewritten_raw);
    const std::size_t n = std::min(before.size(), after.size());
    for (std::size_t i = 0; i < n; i++) {
        if (before[i] != after[i]) {
            out[before[i]] = after[i];
        }
    }
    return out;
}

std::string keep_edge_comment_blank_lines(const std::string &text) {
    struct Line {
        std::string content;
        bool has_newline = false;
        bool is_trivia = false;
    };
    std::vector<Line> lines;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= text.size(); i++) {
        if (i == text.size() || text[i] == '\n') {
            Line line;
            line.content = text.substr(start, i - start);
            line.has_newline = (i < text.size());
            std::size_t j = 0;
            while (j < line.content.size() &&
                   std::isspace(static_cast<unsigned char>(line.content[j])) != 0) {
                j++;
            }
            line.is_trivia =
                (j == line.content.size() || (j < line.content.size() && line.content[j] == '#'));
            lines.push_back(std::move(line));
            start = i + 1;
        }
    }
    if (lines.empty()) {
        return "";
    }

    int first_code = -1;
    int last_code = -1;
    for (std::size_t i = 0; i < lines.size(); i++) {
        if (!lines[i].is_trivia) {
            if (first_code < 0) {
                first_code = static_cast<int>(i);
            }
            last_code = static_cast<int>(i);
        }
    }

    std::ostringstream out;
    if (first_code < 0) {
        for (const auto &line : lines) {
            out << line.content;
            if (line.has_newline) {
                out << '\n';
            }
        }
        return out.str();
    }

    for (int i = 0; i < first_code; i++) {
        if (!lines[static_cast<std::size_t>(i)].is_trivia) {
            continue;
        }
        out << lines[static_cast<std::size_t>(i)].content;
        if (lines[static_cast<std::size_t>(i)].has_newline) {
            out << '\n';
        }
    }
    for (int i = last_code + 1; i < static_cast<int>(lines.size()); i++) {
        if (!lines[static_cast<std::size_t>(i)].is_trivia) {
            continue;
        }
        out << lines[static_cast<std::size_t>(i)].content;
        if (lines[static_cast<std::size_t>(i)].has_newline) {
            out << '\n';
        }
    }
    return out.str();
}

std::string next_name(const std::string &base, std::unordered_set<std::string> *global_vars,
                      int *counter) {
    std::string candidate;
    do {
        candidate = base + "__u" + std::to_string((*counter)++);
    } while (global_vars->count(candidate) != 0);
    return candidate;
}

void merge_project_statement(meson::Statement *existing, const meson::Statement &incoming) {
    if (existing == nullptr) {
        return;
    }
    std::vector<std::string> pos = existing->positional_args;
    std::unordered_map<std::string, std::size_t> key_index;
    std::vector<meson::KeywordArg> kws;
    for (const auto &kw : existing->keyword_args) {
        key_index[kw.key] = kws.size();
        kws.push_back(kw);
    }
    std::size_t pos_idx = 0;
    for (const auto &arg : incoming.positional_args) {
        if (pos_idx < pos.size()) {
            pos[pos_idx] = arg;
        } else {
            pos.push_back(arg);
        }
        pos_idx++;
    }
    for (const auto &kw : incoming.keyword_args) {
        const auto it = key_index.find(kw.key);
            if (it == key_index.end()) {
            key_index[kw.key] = kws.size();
            kws.push_back(kw);
            } else {
            kws[it->second] = kw;
        }
    }
    existing->args.clear();
    existing->positional_args.clear();
    existing->keyword_args.clear();
    for (const auto &ptext : pos) {
        existing->positional_args.push_back(ptext);
        existing->args.push_back(ptext);
    }
    for (const auto &kw : kws) {
        existing->keyword_args.push_back(kw);
        existing->args.push_back(kw.key + ": " + kw.value);
    }

    std::ostringstream out;
    out << "project(";
    for (std::size_t i = 0; i < existing->args.size(); i++) {
        if (i > 0) {
            out << ", ";
        }
        out << existing->args[i];
    }
    out << ")";
    existing->raw_text = out.str();
}

} // namespace

namespace meson {

std::unique_ptr<meson::Build> merge_builds(const std::vector<const meson::Build *> &inputs) {
    std::vector<SourceBuildInput> src_inputs;
    src_inputs.reserve(inputs.size());
    for (const auto *build : inputs) {
        src_inputs.push_back(SourceBuildInput{.build = build});
    }
    return merge_builds(src_inputs);
}

std::unique_ptr<meson::Build> merge_builds(const std::vector<SourceBuildInput> &inputs) {
    auto out = std::make_unique<meson::Build>();
    std::unordered_set<std::string> seen;
    std::unordered_set<std::string> global_vars;
    bool has_project = false;
    std::size_t project_index = static_cast<std::size_t>(-1);
    int rename_counter = 2;

    for (const auto &input : inputs) {
        const auto *build = input.build;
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
                    auto incoming = clone_stmt(*stmt);
                    incoming->source_path = input.path;
                    incoming->original_raw_text = stmt->raw_text;
                    incoming->raw_text = apply_renames(incoming->raw_text, rename_map);
                    incoming->rewritten = (incoming->raw_text != stmt->raw_text);
                    auto &existing = out->statements[project_index];
                    const std::string old_key = stmt_key(*existing);
                    merge_project_statement(existing.get(), *incoming);
                    existing->rewritten = true;
                    existing->source_path = incoming->source_path;
                    seen.erase(old_key);
                    seen.insert(stmt_key(*existing));
                    continue;
                }
                has_project = true;
            }
            auto clone = clone_stmt(*stmt);
            clone->source_path = input.path;
            clone->original_raw_text = stmt->raw_text;
            clone->raw_text = apply_renames(clone->raw_text, rename_map);
            clone->rewritten = (clone->raw_text != stmt->raw_text);

            std::string assigned;
            if (parse_assigned_var(clone->raw_text, &assigned)) {
                if (global_vars.count(assigned) != 0) {
                    const std::string renamed = next_name(assigned, &global_vars, &rename_counter);
                    rename_map[assigned] = renamed;
                    clone->raw_text = apply_renames(stmt->raw_text, rename_map);
                    clone->rewritten = (clone->raw_text != stmt->raw_text);
                    assigned = renamed;
                }
                global_vars.insert(assigned);
            }

            const std::string key = stmt_key(*clone);
            if (!seen.insert(key).second) {
                continue;
            }
            out->statements.push_back(std::move(clone));
            if (stmt->name == "project") {
                project_index = out->statements.size() - 1;
            }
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

std::string render_build_preserve(const meson::Build &build,
                                  const std::unordered_map<std::string, std::string> &sources,
                                  const std::vector<SourceBuildInput> &inputs) {
    struct Span {
        std::size_t begin = 0;
        std::size_t end = 0;
    };

    std::unordered_map<std::string, std::vector<std::size_t>> offsets_by_source;
    std::unordered_map<std::string, std::vector<Span>> all_stmt_spans;
    std::unordered_map<std::string, std::size_t> consumed_by_source;
    std::ostringstream os;

    auto get_offsets = [&](const std::string &path,
                           const std::string &source) -> const std::vector<std::size_t> & {
        auto it = offsets_by_source.find(path);
        if (it == offsets_by_source.end()) {
            it = offsets_by_source.emplace(path, line_offsets(source)).first;
        }
        return it->second;
    };

    auto build_span = [&](const std::string &path, const meson::Statement &stmt) -> Span {
        const auto src_it = sources.find(path);
        if (src_it == sources.end()) {
            return Span{};
        }
        const std::string &source = src_it->second;
        const auto &offsets = get_offsets(path, source);
        std::size_t begin = source_index_from_pos(source, offsets, stmt.line, stmt.column);
        std::size_t end = source_index_from_pos(source, offsets, stmt.end_line, stmt.end_column);
        if (begin > end || begin >= source.size()) {
            return Span{.begin = source.size(), .end = source.size()};
        }
        if (end >= source.size()) {
            end = source.size() - 1;
        }
        return Span{.begin = begin, .end = end};
    };

    for (const auto &input : inputs) {
        if (input.build == nullptr || input.path.empty()) {
            continue;
        }
        auto &spans = all_stmt_spans[input.path];
        for (const auto &stmt : input.build->statements) {
            if (stmt == nullptr) {
                continue;
            }
            const Span s = build_span(input.path, *stmt);
            if (s.begin <= s.end) {
                spans.push_back(s);
            }
        }
        std::sort(spans.begin(), spans.end(), [](const Span &a, const Span &b) {
            if (a.begin != b.begin) {
                return a.begin < b.begin;
            }
            return a.end < b.end;
        });
    }

    auto maybe_newline_between_chunks = [&]() {
        const std::string current = os.str();
        if (!current.empty() && current.back() != '\n') {
            os << "\n";
        }
    };

    auto append_non_statement_text = [&](const std::string &path, std::size_t from,
                                         std::size_t to_exclusive) {
        const auto src_it = sources.find(path);
        if (src_it == sources.end() || from >= to_exclusive || from >= src_it->second.size()) {
            return;
        }
        const std::string &source = src_it->second;
        const std::vector<Span> &spans = all_stmt_spans[path];
        std::size_t cursor = from;
        for (const auto &span : spans) {
            if (span.end < cursor) {
                continue;
            }
            if (span.begin >= to_exclusive) {
                break;
            }
            if (cursor < span.begin) {
                maybe_newline_between_chunks();
                os << keep_edge_comment_blank_lines(source.substr(cursor, span.begin - cursor));
            }
            if (span.end + 1 > cursor) {
                cursor = span.end + 1;
            }
            if (cursor >= to_exclusive) {
                return;
            }
        }
        if (cursor < to_exclusive) {
            maybe_newline_between_chunks();
            os << keep_edge_comment_blank_lines(source.substr(cursor, to_exclusive - cursor));
        }
    };

    for (const auto &stmt : build.statements) {
        if (stmt == nullptr) {
            continue;
        }
        const auto src_it = sources.find(stmt->source_path);
        if (src_it == sources.end() || stmt->source_path.empty()) {
            maybe_newline_between_chunks();
            os << (stmt->raw_text.empty() ? stmt->name : stmt->raw_text) << "\n";
            continue;
        }

        const std::string &source = src_it->second;
        const Span current_span = build_span(stmt->source_path, *stmt);
        std::size_t begin = current_span.begin;
        std::size_t end = current_span.end;
        if (begin > end || begin >= source.size()) {
            maybe_newline_between_chunks();
            os << (stmt->raw_text.empty() ? stmt->name : stmt->raw_text) << "\n";
            continue;
        }

        std::size_t consumed = 0;
        const auto consumed_it = consumed_by_source.find(stmt->source_path);
        if (consumed_it != consumed_by_source.end()) {
            consumed = consumed_it->second;
        }

        if (consumed < begin) {
            append_non_statement_text(stmt->source_path, consumed, begin);
        }

        std::string statement_text = source.substr(begin, end - begin + 1);
        if (stmt->rewritten && !stmt->raw_text.empty()) {
            const auto inferred = infer_rename_map(stmt->original_raw_text, stmt->raw_text);
            if (!inferred.empty() && statement_text.find('\n') != std::string::npos) {
                statement_text = apply_renames(statement_text, inferred);
            } else {
                statement_text = stmt->raw_text;
            }
        }
        maybe_newline_between_chunks();
        os << statement_text;
        consumed_by_source[stmt->source_path] =
            (end == std::numeric_limits<std::size_t>::max()) ? end : end + 1;
    }

    if (os.tellp() > 0) {
        const std::string rendered = os.str();
        if (rendered.back() != '\n') {
            return rendered + "\n";
        }
        return rendered;
    }
    return "";
}

} // namespace meson
