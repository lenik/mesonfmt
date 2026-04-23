#include "config.h"
#include "meson/formatter.hpp"
#include "meson/parser.hpp"
#include "tool_common.hpp"

#include <cstdio>
#include <getopt.h>
#include <iostream>
#include <string>

enum {
    OPT_COLOR = 256,
    OPT_PRESERVE,
    OPT_VERSION,
};

static void usage(FILE *out) {
    fputs(_("Usage: mesonfmt [OPTION]... <meson.build>\n"), out);
    fputs(_("Format Meson script with normalized indentation by default.\n"), out);
    fputs("\n", out);
    fputs("      --color        ", out);
    fputs(_("output with ANSI CSI highlighting\n"), out);
    fputs("  -v, --verbose      ", out);
    fputs(_("repeat for more verbose loggings\n"), out);
    fputs("  -q, --quiet        ", out);
    fputs(_("show less logging messages\n"), out);
    fputs("  -h, --help         ", out);
    fputs(_("display this help and exit\n"), out);
    fputs("  -p, --preserve     ", out);
    fputs(_("preserve original layout using source positions\n"), out);
    fputs("      --version      ", out);
    fputs(_("output version information and exit\n"), out);
    fputs("\n", out);
    fprintf(out, _("Report bugs to: <%s>\n"), PROJECT_EMAIL);
}

int main(int argc, char **argv) {
    bool color = false;
    bool preserve = false;
    static const struct option long_opts[] = {
        {"color", no_argument, NULL, OPT_COLOR},
        {"verbose", no_argument, NULL, 'v'},
        {"quiet", no_argument, NULL, 'q'},
        {"help", no_argument, NULL, 'h'},
        {"preserve", no_argument, NULL, 'p'},
        {"version", no_argument, NULL, OPT_VERSION},
        {NULL, 0, NULL, 0},
    };

    for (;;) {
        int c = getopt_long(argc, argv, "vqhp", long_opts, NULL);
        if (c == -1) {
            break;
        }
        switch (c) {
        case OPT_COLOR:
            color = true;
            break;
        case 'v':
            cli_log_more();
            break;
        case 'q':
            cli_log_less();
            break;
        case 'h':
            usage(stdout);
            return 0;
        case 'p':
            preserve = true;
            break;
        case OPT_VERSION:
            std::cout << "mesonfmt " << PROJECT_VERSION << "\n";
            return 0;
        default:
            usage(stderr);
            return 1;
        }
    }

    argc -= optind;
    argv += optind;
    if (argc <= 0) {
        usage(stderr);
        return 1;
    }
    const std::string path = argv[0];

    std::string text;
    std::string error;
    if (!read_text_file(path, &text, &error)) {
        std::cerr << error << "\n";
        return 1;
    }

    meson::Parser parser;
    cli_loginfo("mesonfmt: parsing %s", path.c_str());
    auto parsed = parser.parse(text);
    if (!parsed.ok()) {
        for (const auto &e : parsed.errors) {
            std::cerr << path << ":" << e.line << ":" << e.column << ": " << e.message << "\n";
        }
        return 1;
    }

    if (preserve) {
        std::cout << meson::format_preserve(text, *parsed.root, color);
    } else {
        std::cout << meson::format_pretty(text, color);
    }
    return 0;
}
