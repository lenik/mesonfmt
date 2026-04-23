#include "parser_internal.hpp"

#include <cctype>
#include <cstdlib>
#include <memory>
#include <sstream>
#include <string>
#include <vector>

typedef void *yyscan_t;
struct yy_buffer_state;
typedef yy_buffer_state *YY_BUFFER_STATE;

int meson_yyparse(yyscan_t scanner, meson::ParseContext *ctx);
extern int meson_yydebug;
int meson_yylex_init(yyscan_t *scanner);
int meson_yylex_destroy(yyscan_t scanner);
int meson_yyset_lineno(int line_number, yyscan_t scanner);
YY_BUFFER_STATE meson_yy_scan_bytes(const char *bytes, int len, yyscan_t scanner);
void meson_yy_delete_buffer(YY_BUFFER_STATE buf, yyscan_t scanner);

namespace {

std::string trim(const std::string &input) {
    std::size_t b = 0;
    while (b < input.size() && std::isspace(static_cast<unsigned char>(input[b])) != 0) {
        b++;
    }
    std::size_t e = input.size();
    while (e > b && std::isspace(static_cast<unsigned char>(input[e - 1])) != 0) {
        e--;
    }
    return input.substr(b, e - b);
}

bool is_ident_char(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) != 0 || c == '_';
}

std::vector<std::string> split_args(const std::string &body) {
    std::vector<std::string> out;
    std::size_t start = 0;
    int paren = 0;
    int bracket = 0;
    int brace = 0;
    bool in_string = false;
    char quote = '\0';

    for (std::size_t i = 0; i < body.size(); i++) {
        const char c = body[i];
        if (in_string) {
            if (c == '\\' && i + 1 < body.size()) {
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
        if (c == '(') {
            paren++;
        } else if (c == ')') {
            paren--;
        } else if (c == '[') {
            bracket++;
        } else if (c == ']') {
            bracket--;
        } else if (c == '{') {
            brace++;
        } else if (c == '}') {
            brace--;
        } else if (c == ',' && paren == 0 && bracket == 0 && brace == 0) {
            out.push_back(trim(body.substr(start, i - start)));
            start = i + 1;
        }
    }
    const std::string last = trim(body.substr(start));
    if (!last.empty()) {
        out.push_back(last);
    }
    return out;
}

std::string statement_name_from_text(const std::string &text) {
    const std::string t = trim(text);
    std::size_t i = 0;
    while (i < t.size() && is_ident_char(t[i])) {
        i++;
    }
    if (i == 0) {
        return "statement";
    }
    std::string base = t.substr(0, i);
    std::size_t j = i;
    while (j < t.size() && std::isspace(static_cast<unsigned char>(t[j])) != 0) {
        j++;
    }
    if (j < t.size() && (t[j] == '=' || (t[j] == '+' && j + 1 < t.size() && t[j + 1] == '='))) {
        return "assign";
    }
    while (j < t.size() && t[j] == '.') {
        j++;
        std::size_t start = j;
        while (j < t.size() && is_ident_char(t[j])) {
            j++;
        }
        if (start != j) {
            base = t.substr(start, j - start);
        }
    }
    return base;
}

std::string outer_call_body(const std::string &text) {
    const std::string t = trim(text);
    const std::size_t p = t.find('(');
    if (p == std::string::npos || t.empty() || t.back() != ')') {
        return "";
    }
    return t.substr(p + 1, t.size() - p - 2);
}

} // namespace

namespace meson {

std::string join_tokens(const std::vector<std::string> &tokens) {
    std::string out;
    for (std::size_t i = 0; i < tokens.size(); i++) {
        if (!out.empty()) {
            out.push_back(' ');
        }
        out += tokens[i];
    }
    return trim(out);
}

std::string render_call_args(const CallArgs &args) {
    std::ostringstream out;
    bool first = true;
    for (const auto &p : args.positional) {
        if (!first) {
            out << ", ";
        }
        out << p;
        first = false;
    }
    for (const auto &k : args.keyword) {
        if (!first) {
            out << ", ";
        }
        out << k.key << ": " << k.value;
        first = false;
    }
    return out.str();
}

void remember_call_args(ParseContext *ctx, const std::string &expr_text, const CallArgs &args) {
    if (ctx == nullptr) {
        return;
    }
    ctx->call_args_by_expr[trim(expr_text)] = args;
}

bool consume_call_args(ParseContext *ctx, const std::string &expr_text, CallArgs *out) {
    if (ctx == nullptr || out == nullptr) {
        return false;
    }
    const std::string key = trim(expr_text);
    const auto it = ctx->call_args_by_expr.find(key);
    if (it == ctx->call_args_by_expr.end()) {
        return false;
    }
    *out = it->second;
    ctx->call_args_by_expr.erase(it);
    return true;
}

std::unique_ptr<meson::Statement> make_statement_from_text(
    ParseContext *ctx,
    const std::string &text,
    int line,
    int column,
    int end_line,
    int end_column
) {
    const std::string name = statement_name_from_text(text);
    std::unique_ptr<meson::Statement> stmt;
    if (name == "executable") {
        stmt = std::make_unique<meson::Executable>();
    } else if (name == "static_library") {
        stmt = std::make_unique<meson::Library>(meson::LibraryKind::StaticLibrary);
    } else if (name == "shared_library") {
        stmt = std::make_unique<meson::Library>(meson::LibraryKind::SharedLibrary);
    } else {
        stmt = std::make_unique<meson::Statement>(name);
    }
    stmt->line = line;
    stmt->column = column;
    stmt->end_line = end_line < 0 ? line : end_line;
    stmt->end_column = end_column;
    stmt->raw_text = trim(text);
    CallArgs parsed_args;
    if (consume_call_args(ctx, stmt->raw_text, &parsed_args)) {
        stmt->positional_args = parsed_args.positional;
        stmt->keyword_args = parsed_args.keyword;
        stmt->args = stmt->positional_args;
        for (const auto &k : stmt->keyword_args) {
            stmt->args.push_back(k.key + ": " + k.value);
        }
    } else {
        const std::string body = outer_call_body(stmt->raw_text);
        if (!body.empty()) {
            stmt->args = split_args(body);
        }
    }
    return stmt;
}

void set_statement_span(meson::Statement *stmt, int line, int column, int end_line, int end_column) {
    if (stmt == nullptr) {
        return;
    }
    stmt->line = line;
    stmt->column = column;
    stmt->end_line = end_line;
    stmt->end_column = end_column;
}

void append_statement(ParseContext *ctx, std::unique_ptr<meson::Statement> stmt) {
    if (ctx == nullptr || ctx->build == nullptr || stmt == nullptr) {
        return;
    }
    ctx->build->statements.push_back(std::move(stmt));
}

void add_error(ParseContext *ctx, int line, int column, const std::string &message) {
    if (ctx == nullptr || ctx->result == nullptr) {
        return;
    }
    ctx->result->errors.push_back(ParseError{
        .line = line,
        .column = column,
        .message = message,
    });
}

ParseResult Parser::parse(const std::string &text) const {
    ParseResult result;
    ParseContext ctx;
    ctx.result = &result;
    ctx.build = std::make_unique<meson::Build>();

    yyscan_t scanner = nullptr;
    if (meson_yylex_init(&scanner) != 0) {
        result.errors.push_back(ParseError{.line = 1, .column = 1, .message = "failed to initialize lexer"});
        result.root = std::move(ctx.build);
        return result;
    }
    YY_BUFFER_STATE buffer = meson_yy_scan_bytes(text.c_str(), static_cast<int>(text.size()), scanner);
    meson_yyset_lineno(1, scanner);
    meson_yydebug = std::getenv("MESONFMT_PARSE_DEBUG") ? 1 : 0;
    const int parse_rc = meson_yyparse(scanner, &ctx);
    meson_yy_delete_buffer(buffer, scanner);
    meson_yylex_destroy(scanner);

    if (parse_rc != 0 && result.errors.empty()) {
        result.errors.push_back(ParseError{.line = 1, .column = 1, .message = "parse failed"});
    }

    result.root = std::move(ctx.build);
    return result;
}

} // namespace meson
