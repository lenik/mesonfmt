#ifndef MESON_UNION_HPP
#define MESON_UNION_HPP

#include "ast.hpp"

#include <memory>
#include <string>
#include <unordered_map>
#include <vector>

namespace meson {

struct SourceBuildInput {
    const meson::Build *build = nullptr;
    std::string path;
};

std::unique_ptr<meson::Build> merge_builds(const std::vector<const meson::Build *> &inputs);
std::unique_ptr<meson::Build> merge_builds(const std::vector<SourceBuildInput> &inputs);
std::string render_build(const meson::Build &build);
std::string render_build_preserve(
    const meson::Build &build,
    const std::unordered_map<std::string, std::string> &sources,
    const std::vector<SourceBuildInput> &inputs
);

} // namespace meson

#endif
