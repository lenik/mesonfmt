#ifndef MESONFMT_PARSER_PARSER_HPP
#define MESONFMT_PARSER_PARSER_HPP

#include "ast.hpp"

#include <memory>
#include <string>
#include <vector>

namespace meson {

struct ParseError {
    int line = 1;
    int column = 1;
    std::string message;
};

struct ParseResult {
    std::unique_ptr<meson::Build> root;
    std::vector<ParseError> errors;

    bool ok() const { return errors.empty(); }
};

class Parser {
public:
    ParseResult parse(const std::string &text) const;
};

} // namespace meson

#endif
