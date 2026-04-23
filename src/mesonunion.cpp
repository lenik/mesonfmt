#include "config.h"
#include "tool_common.hpp"

#include "meson/parser.hpp"
#include "meson/union.hpp"

#include <cstdio>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include <bas/locale/i18n.h>
#include <bas/log/deflog.h>

#include <getopt.h>
#include <libintl.h>

define_logger();

enum { OPT_VERSION = 256 };

static void usage(FILE *out) {
    fputs(_("Usage: mesonunion [OPTION]... <meson.build> <meson.build> [...]\n"), out);
    fputs(_("Merge multiple Meson scripts with variable conflict renaming.\n"), out);
    fputs("\n", out);
    fputs("  -p, --preserve     ", out);
    fputs(_("try to preserve source comments/whitespace in merged output\n"), out);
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

    bool preserve = false;
    static const struct option long_opts[] = {
        {"preserve", no_argument, NULL, 'p'},        {"verbose", no_argument, NULL, 'v'},
        {"quiet", no_argument, NULL, 'q'},           {"help", no_argument, NULL, 'h'},
        {"version", no_argument, NULL, OPT_VERSION}, {NULL, 0, NULL, 0},
    };
    for (;;) {
        int c = getopt_long(argc, argv, "vqhp", long_opts, NULL);
        if (c == -1) {
            break;
        }
        switch (c) {
        case 'p':
            preserve = true;
            break;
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
    loginfo_fmt("mesonunion: merging %zu files", paths.size());
    std::vector<std::unique_ptr<meson::Build>> builds_owned;
    std::vector<meson::SourceBuildInput> builds;
    std::unordered_map<std::string, std::string> source_by_path;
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
        source_by_path.emplace(path, text);
        builds.push_back(meson::SourceBuildInput{
            .build = parsed.root.get(),
            .path = path,
        });
        builds_owned.push_back(std::move(parsed.root));
    }

    auto merged = meson::merge_builds(builds);
    if (preserve) {
        std::cout << meson::render_build_preserve(*merged, source_by_path, builds);
    } else {
        std::cout << meson::render_build(*merged);
    }
    return 0;
}
