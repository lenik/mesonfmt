#ifndef MESONFMT_TOOL_COMMON_HPP
#define MESONFMT_TOOL_COMMON_HPP

#include <fstream>
#include <cstdarg>
#include <cstdio>
#include <sstream>
#include <string>

#ifndef _
#define _(s) (s)
#endif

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

inline int &cli_log_level() {
    static int level = 0;
    return level;
}

inline void cli_log_more() { cli_log_level()++; }
inline void cli_log_less() { cli_log_level()--; }

inline void cli_loginfo(const char *fmt, ...) {
    if (cli_log_level() <= 0) {
        return;
    }
    va_list ap;
    va_start(ap, fmt);
    std::fputs("[info] ", stderr);
    std::vfprintf(stderr, fmt, ap);
    std::fputc('\n', stderr);
    va_end(ap);
}

#endif
