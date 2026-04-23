#ifndef MESON_PARSER_INTERNAL_HPP
#define MESON_PARSER_INTERNAL_HPP

#include "ast.hpp"
#include "parser.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace meson {

struct CallArgs {
    std::vector<std::string> positional;
    std::vector<KeywordArg> keyword;
};

struct ParseContext {
    ParseResult *result = nullptr;
    std::unique_ptr<meson::Build> build;
    std::unordered_map<std::string, CallArgs> call_args_by_expr;
};

std::string join_tokens(const std::vector<std::string> &tokens);
std::string render_call_args(const CallArgs &args);
void remember_call_args(ParseContext *ctx, const std::string &expr_text, const CallArgs &args);
bool consume_call_args(ParseContext *ctx, const std::string &expr_text, CallArgs *out);
std::unique_ptr<meson::Statement> make_statement_from_text(
    ParseContext *ctx,
    const std::string &text,
    int line,
    int column = 1,
    int end_line = -1,
    int end_column = 1
);
void set_statement_span(meson::Statement *stmt, int line, int column, int end_line, int end_column);
void append_statement(ParseContext *ctx, std::unique_ptr<meson::Statement> stmt);
void add_error(ParseContext *ctx, int line, int column, const std::string &message);

} // namespace meson

#endif
