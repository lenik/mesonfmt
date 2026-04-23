#include "meson/union.hpp"
#include "meson/parser.hpp"
#include "tool_common.hpp"
#include "config.h"

#include <getopt.h>
#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

enum { OPT_VERSION = 256 };

static void usage(FILE *out) {
    fputs(_("Usage: mesonunion [OPTION]... <meson.build> <meson.build> [...]\n"), out);
    fputs(_("Merge multiple Meson scripts with variable conflict renaming.\n"), out);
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
            cli_log_more();
            break;
        case 'q':
            cli_log_less();
            break;
        case 'h':
            usage(stdout);
            return 0;
        case OPT_VERSION:
            std::cout << "mesonunion " << PROJECT_VERSION << "\n";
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
    if (paths.size() < 2) {
        std::cerr << "mesonunion: need at least two input files\n";
        usage(stderr);
        return 1;
    }

    meson::Parser parser;
    cli_loginfo("mesonunion: merging %zu files", paths.size());
    std::vector<std::unique_ptr<meson::Build>> builds_owned;
    std::vector<const meson::Build *> builds;
    for (const auto &path : paths) {
        std::string text;
        std::string error;
        if (!read_text_file(path, &text, &error)) {
            std::cerr << error << "\n";
            return 1;
        }
        auto parsed = parser.parse(text);
        if (!parsed.ok()) {
            for (const auto &e : parsed.errors) {
                std::cerr << path << ":" << e.line << ":" << e.column << ": " << e.message << "\n";
            }
            return 1;
        }
        builds.push_back(parsed.root.get());
        builds_owned.push_back(std::move(parsed.root));
    }

    auto merged = meson::merge_builds(builds);
    std::cout << meson::render_build(*merged);
    return 0;
}
