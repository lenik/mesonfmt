#ifndef MESON_PARSER_INTERNAL_HPP
#define MESON_PARSER_INTERNAL_HPP

#include <memory>
#include <string>
#include <vector>

#include "ast.hpp"
#include "parser.hpp"

namespace meson {

struct ParseContext {
    ParseResult *result = nullptr;
    std::unique_ptr<meson::Build> build;
};

std::string join_tokens(const std::vector<std::string> &tokens);
std::unique_ptr<meson::Statement> make_statement_from_text(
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
