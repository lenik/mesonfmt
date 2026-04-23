#ifndef MESON_UNION_HPP
#define MESON_UNION_HPP

#include <memory>
#include <vector>

#include "ast.hpp"

namespace meson {

std::unique_ptr<meson::Build> merge_builds(const std::vector<const meson::Build *> &inputs);
std::string render_build(const meson::Build &build);

} // namespace meson

#endif
