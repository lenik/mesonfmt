#include "config.h"
#include "tool_common.hpp"

#include "meson/linter.hpp"
#include "meson/parser.hpp"

#include <cstdio>
#include <iostream>
#include <vector>

#include <bas/locale/i18n.h>
#include <bas/log/deflog.h>

#include <getopt.h>
#include <libintl.h>

define_logger();

enum { OPT_VERSION = 256 };

static void usage(FILE *out) {
    fputs(_("Usage: mesonlint [OPTION]... <meson.build> [more files...]\n"), out);
    fputs(_("Lint Meson script and print warnings/errors.\n"), out);
    fputs("\n", out);
    fputs("  -v, --verbose      ", out);
    fputs(_("repeat for more verbose loggings\n"), out);
    fputs("  -q, --quiet        ", out);
    fputs(_("show less logging messages\n"), out);
    fputs("  -h, --help         ", out);
    fputs(_("display this help and exit\n"), out);
    fputs("      --version      ", out);
    fputs(_("output version information and exit\n"), out);
    fputs("\n", out);
    fprintf(out, _("Report bugs to: <%s>\n"), PROJECT_EMAIL);
}

int main(int argc, char **argv) {
    init_i18n(LOCALEDIR);

    static const struct option long_opts[] = {
        {"verbose", no_argument, NULL, 'v'},
        {"quiet", no_argument, NULL, 'q'},
        {"help", no_argument, NULL, 'h'},
        {"version", no_argument, NULL, OPT_VERSION},
        {NULL, 0, NULL, 0},
    };
    for (;;) {
        int c = getopt_long(argc, argv, "vqh", long_opts, NULL);
        if (c == -1) {
            break;
        }
        switch (c) {
        case 'v':
            log_more();
            break;
        case 'q':
            log_less();
            break;
        case 'h':
            usage(stdout);
            return 0;
        case OPT_VERSION:
            std::cout << "mesonlint " << PROJECT_VERSION << "\n";
            return 0;
        default:
            usage(stderr);
            return 1;
        }
    }

    argc -= optind;
    argv += optind;

    std::vector<std::string> paths;
    for (int i = 0; i < argc; i++) {
        paths.emplace_back(argv[i]);
    }
    if (paths.empty()) {
        usage(stderr);
        return 1;
    }

    meson::Parser parser;
    int rc = 0;
    loginfo("mesonlint: verbose mode enabled");

    for (const auto &path : paths) {
        std::string text;
        std::string error;
        if (!read_text_file(path, &text, &error)) {
            std::cerr << error << "\n";
            rc = 1;
            continue;
        }

        auto parsed = parser.parse(text);
        if (!parsed.ok()) {
            for (const auto &e : parsed.errors) {
                std::cerr << path << ":" << e.line << ":" << e.column << ": " << e.message << "\n";
            }
            rc = 1;
            continue;
        }

        const auto issues = meson::lint_build(*parsed.root);
        for (const auto &issue : issues) {
            const char *sev = issue.severity == meson::Severity::Error ? "error" : "warning";
            std::cout << path << ":" << issue.line << ": " << sev << ": " << issue.message << "\n";
            if (issue.severity == meson::Severity::Error) {
                rc = 1;
            }
        }
    }

    return rc;
}
