#ifndef MESONFMT_TOOL_COMMON_HPP
#define MESONFMT_TOOL_COMMON_HPP

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#define STRINGIFY(x) #x
#define TO_STRING(x) STRINGIFY(x)
#define _(s) dgettext(TO_STRING(TEXT_DOMAIN), (s))

inline bool read_text_file(const std::string &path, std::string *out, std::string *error) {
    std::ifstream in(path);
    if (!in.good()) {
        *error = "unable to open file: " + path;
        return false;
    }
    std::ostringstream ss;
    ss << in.rdbuf();
    *out = ss.str();
    return true;
}

#endif
