#include "formatter.hpp"

#include <cctype>
#include <sstream>
#include <vector>

namespace meson {

namespace {
struct SourcePos {
    int line = 1;
    int column = 1;
};

struct CommentChunk {
    int line = 1;
    int column = 1;
    std::string text;
};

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

std::string normalize_spaces(std::string line) {
    std::string out;
    bool in_string = false;
    char quote = '\0';
    for (std::size_t i = 0; i < line.size(); i++) {
        const char c = line[i];
        if (in_string) {
            out.push_back(c);
            if (c == '\\' && i + 1 < line.size()) {
                out.push_back(line[++i]);
                continue;
            }
            if (c == quote) {
                in_string = false;
            }
            continue;
        }
        if (c == '\'' || c == '"') {
            in_string = true;
            quote = c;
            out.push_back(c);
            continue;
        }
        if (c == '#') {
            if (!out.empty() && out.back() != ' ') {
                out.push_back(' ');
            }
            out.append(line.substr(i));
            break;
        }
        if (c == ',' || c == ':') {
            while (!out.empty() && out.back() == ' ') {
                out.pop_back();
            }
            out.push_back(c);
            out.push_back(' ');
            continue;
        }
        if (c == '=' || c == '+' || c == '-' || c == '*' || c == '/' || c == '%') {
            if (i + 1 < line.size() && line[i + 1] == '=') {
                while (!out.empty() && out.back() == ' ') {
                    out.pop_back();
                }
                out.push_back(' ');
                out.push_back(c);
                out.push_back('=');
                out.push_back(' ');
                i++;
                continue;
            }
            while (!out.empty() && out.back() == ' ') {
                out.pop_back();
            }
            out.push_back(' ');
            out.push_back(c);
            out.push_back(' ');
            continue;
        }
        if (std::isspace(static_cast<unsigned char>(c)) != 0) {
            if (out.empty() || out.back() == ' ') {
                continue;
            }
            out.push_back(' ');
            continue;
        }
        out.push_back(c);
    }
    return trim(out);
}

std::string colorize(const std::string &src) {
    const char *kw = "\x1b[1;36m";
    const char *str = "\x1b[32m";
    const char *com = "\x1b[90m";
    const char *rst = "\x1b[0m";
    std::string out;
    std::string word;
    bool in_string = false;
    char quote = '\0';
    auto flush_word = [&]() {
        if (word.empty()) {
            return;
        }
        if (word == "if" || word == "elif" || word == "else" || word == "endif" ||
            word == "foreach" || word == "endforeach" || word == "and" || word == "or" ||
            word == "not" || word == "in" || word == "true" || word == "false") {
            out += kw;
            out += word;
            out += rst;
        } else {
            out += word;
        }
        word.clear();
    };

    for (std::size_t i = 0; i < src.size(); i++) {
        const char c = src[i];
        if (in_string) {
            out.push_back(c);
            if (c == '\\' && i + 1 < src.size()) {
                out.push_back(src[++i]);
                continue;
            }
            if (c == quote) {
                out += rst;
                in_string = false;
            }
            continue;
        }
        if (c == '\'' || c == '"') {
            flush_word();
            out += str;
            out.push_back(c);
            in_string = true;
            quote = c;
            continue;
        }
        if (c == '#') {
            flush_word();
            out += com;
            out.append(src.substr(i));
            out += rst;
            break;
        }
        if (std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_') {
            word.push_back(c);
            continue;
        }
        flush_word();
        out.push_back(c);
    }
    flush_word();
    return out;
}

int delimiter_delta(const std::string &line) {
    int delta = 0;
    bool in_string = false;
    char quote = '\0';
    for (std::size_t i = 0; i < line.size(); i++) {
        const char c = line[i];
        if (in_string) {
            if (c == '\\' && i + 1 < line.size()) {
                i++;
                continue;
            }
            if (c == quote) {
                in_string = false;
            }
            continue;
        }
        if (c == '\'' || c == '"') {
            in_string = true;
            quote = c;
            continue;
        }
        if (c == '#') {
            break;
        }
        if (c == '(' || c == '[' || c == '{') {
            delta++;
        } else if (c == ')' || c == ']' || c == '}') {
            delta--;
        }
    }
    return delta;
}

bool starts_with_closer(const std::string &trimmed) {
    return !trimmed.empty() && (trimmed[0] == ')' || trimmed[0] == ']' || trimmed[0] == '}');
}

std::vector<std::string> split_lines(const std::string &source) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= source.size(); i++) {
        if (i == source.size() || source[i] == '\n') {
            lines.push_back(source.substr(start, i - start));
            start = i + 1;
        }
    }
    return lines;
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

std::size_t source_index_from_pos(
    const std::string &source,
    const std::vector<std::size_t> &offsets,
    int line,
    int column
) {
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

std::string span_text(
    const std::string &source,
    const std::vector<std::size_t> &offsets,
    const SourcePos &begin,
    const SourcePos &end
) {
    const std::size_t b = source_index_from_pos(source, offsets, begin.line, begin.column);
    const std::size_t e = source_index_from_pos(source, offsets, end.line, end.column);
    if (e < b || b >= source.size()) {
        return "";
    }
    return source.substr(b, e - b + 1);
}

void ensure_canvas_col(std::vector<std::string> *canvas, int line, int column) {
    if (line < 0) {
        return;
    }
    if (line >= static_cast<int>(canvas->size())) {
        canvas->resize(static_cast<std::size_t>(line + 1));
    }
    if (column < 1) {
        return;
    }
    std::string &row = (*canvas)[static_cast<std::size_t>(line)];
    if (static_cast<int>(row.size()) < column) {
        row.append(static_cast<std::size_t>(column - static_cast<int>(row.size())), ' ');
    }
}

void write_at(std::vector<std::string> *canvas, int line, int column, const std::string &text) {
    int row = line < 0 ? 0 : line;
    int col = column < 1 ? 1 : column;
    for (char c : text) {
        if (c == '\n') {
            row++;
            col = 1;
            continue;
        }
        ensure_canvas_col(canvas, row, col);
        (*canvas)[static_cast<std::size_t>(row)][static_cast<std::size_t>(col - 1)] = c;
        col++;
    }
}

std::vector<CommentChunk> collect_comments(const std::vector<std::string> &lines) {
    std::vector<CommentChunk> out;
    for (std::size_t i = 0; i < lines.size(); i++) {
        const std::string &line = lines[i];
        bool in_string = false;
        char quote = '\0';
        for (std::size_t j = 0; j < line.size(); j++) {
            const char c = line[j];
            if (in_string) {
                if (c == '\\' && j + 1 < line.size()) {
                    j++;
                    continue;
                }
                if (c == quote) {
                    in_string = false;
                }
                continue;
            }
            if (c == '\'' || c == '"') {
                in_string = true;
                quote = c;
                continue;
            }
            if (c == '#') {
                out.push_back(CommentChunk{
                    .line = static_cast<int>(i + 1),
                    .column = static_cast<int>(j + 1),
                    .text = line.substr(j),
                });
                break;
            }
        }
    }
    return out;
}

} // namespace

std::string dump_ast(const meson::Build &root, int indent_size) {
    std::ostringstream out;
    out << "Build\n";
    const std::string indent(indent_size, ' ');

    for (const auto &stmt : root.statements) {
        out << indent << stmt->name << " (line " << stmt->line << ", col " << stmt->column << ")\n";
        for (const auto &arg : stmt->args) {
            out << indent << indent << "- " << arg << "\n";
        }
    }
    return out.str();
}

std::string format_build(const meson::Build &root, int indent_size) {
    std::ostringstream out;
    const std::string indent(indent_size, ' ');

    for (std::size_t i = 0; i < root.statements.size(); i++) {
        const auto &stmt = root.statements[i];
        if (stmt->args.empty()) {
            const std::string raw = stmt->raw_text;
            if (!raw.empty()) {
                out << raw;
            } else {
                out << stmt->name;
            }
        } else {
            out << stmt->name << "(\n";
            for (std::size_t j = 0; j < stmt->args.size(); j++) {
                out << indent << stmt->args[j];
                out << (j + 1 < stmt->args.size() ? ",\n" : "\n");
            }
            out << ")";
        }
        out << (i + 1 < root.statements.size() ? "\n\n" : "\n");
    }
    return out.str();
}

std::string format_preserve(const std::string &source, const meson::Build &root, bool color) {
    const std::vector<std::string> source_lines = split_lines(source);
    std::vector<std::string> canvas = source_lines;
    for (std::string &line : canvas) {
        line.assign(line.size(), ' ');
    }
    const std::vector<std::size_t> offsets = line_offsets(source);

    // 1) Place statements by AST span and raw_text, then fill uncovered cells with spaces.
    for (const auto &stmt : root.statements) {
        int begin_column = stmt->column;
        if (stmt->line > 0 && stmt->line <= static_cast<int>(source_lines.size())) {
            const std::string &line = source_lines[static_cast<std::size_t>(stmt->line - 1)];
            std::size_t first = 0;
            while (first < line.size() && std::isspace(static_cast<unsigned char>(line[first])) != 0) {
                first++;
            }
            if (first < line.size()) {
                const int first_col = static_cast<int>(first + 1);
                if (begin_column <= 0 || begin_column > first_col) {
                    begin_column = first_col;
                }
            }
        }
        const SourcePos begin{stmt->line, begin_column};
        const SourcePos end{stmt->end_line, stmt->end_column};
        std::string text = span_text(source, offsets, begin, end);
        if (text.empty()) {
            text = stmt->raw_text;
        }
        write_at(&canvas, begin.line - 1, begin.column, text);
    }

    // 2) Keep comments in a separate list and overlay them first.
    const std::vector<CommentChunk> comments = collect_comments(source_lines);
    for (const auto &comment : comments) {
        write_at(&canvas, comment.line - 1, comment.column, comment.text);
    }

    std::ostringstream out;
    for (std::size_t i = 0; i < canvas.size(); i++) {
        out << (color ? colorize(canvas[i]) : canvas[i]);
        if (i + 1 < canvas.size()) {
            out << "\n";
        }
    }
    return out.str();
}

std::string format_pretty(const std::string &source, bool color) {
    std::vector<std::string> lines;
    std::size_t start = 0;
    for (std::size_t i = 0; i <= source.size(); i++) {
        if (i == source.size() || source[i] == '\n') {
            lines.push_back(source.substr(start, i - start));
            start = i + 1;
        }
    }

    int indent = 0;
    int delimiter_depth = 0;
    std::ostringstream out;
    for (std::size_t i = 0; i < lines.size(); i++) {
        std::string t = trim(lines[i]);
        if (t.rfind("endif", 0) == 0 || t.rfind("endforeach", 0) == 0 || t.rfind("else", 0) == 0 ||
            t.rfind("elif", 0) == 0) {
            indent = indent > 0 ? indent - 1 : 0;
        }
        int effective_delimiter_depth = delimiter_depth;
        if (starts_with_closer(t) && effective_delimiter_depth > 0) {
            effective_delimiter_depth--;
        }
        std::string formatted =
            std::string((indent + effective_delimiter_depth) * 4, ' ') + normalize_spaces(t);
        out << (color ? colorize(formatted) : formatted);
        if (i + 1 < lines.size()) {
            out << "\n";
        }
        if (t.rfind("if ", 0) == 0 || t.rfind("foreach ", 0) == 0 || t.rfind("else", 0) == 0 ||
            t.rfind("elif ", 0) == 0) {
            indent++;
        }
        delimiter_depth += delimiter_delta(t);
        if (delimiter_depth < 0) {
            delimiter_depth = 0;
        }
    }
    return out.str();
}

} // namespace meson
