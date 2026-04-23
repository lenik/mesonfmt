#ifndef MESON_FORMATTER_HPP
#define MESON_FORMATTER_HPP

#include <string>

#include "ast.hpp"

namespace meson {

std::string dump_ast(const meson::Build &root, int indent_size = 2);
std::string format_build(const meson::Build &root, int indent_size = 2);
std::string format_preserve(const std::string &source, const meson::Build &root, bool color = false);
std::string format_pretty(const std::string &source, bool color = false);

} // namespace meson

#endif
