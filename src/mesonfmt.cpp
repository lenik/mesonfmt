#include "config.h"
#include "tool_common.hpp"

#include "meson/formatter.hpp"
#include "meson/parser.hpp"

#include <cstdio>
#include <fstream>
#include <iostream>
#include <string>
#include <vector>

#include <bas/locale/i18n.h>
#include <bas/log/deflog.h>

#include <getopt.h>
#include <libintl.h>

define_logger();

enum {
    OPT_STDOUT = 256,
    OPT_PRESERVE,
    OPT_OUTPUT,
    OPT_VERSION,
};

static bool write_text_file(const std::string &path, const std::string &text, std::string *error) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out.good()) {
        *error = "unable to write file: " + path;
        return false;
    }
    out << text;
    if (!out.good()) {
        *error = "failed writing file: " + path;
        return false;
    }
    return true;
}

static void usage(FILE *out) {
    fputs(_("Usage: mesonfmt [OPTION]... <meson.build> [more files...]\n"), out);
    fputs(_("Format Meson script with normalized indentation by default.\n"), out);
    fputs("\n", out);
    fputs("  -C, --color        ", out);
    fputs(_("output with ANSI CSI highlighting\n"), out);
    fputs("  -c, --stdout       ", out);
    fputs(_("write formatted result to stdout\n"), out);
    fputs("  -o, --output FILE  ", out);
    fputs(_("write result to FILE (concat when multiple inputs)\n"), out);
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
    init_i18n(LOCALEDIR);

    bool color = false;
    bool to_stdout = false;
    bool preserve = false;
    std::string output_path;
    static const struct option long_opts[] = {
        {"color", no_argument, NULL, 'C'},
        {"stdout", no_argument, NULL, 'c'},
        {"output", required_argument, NULL, 'o'},
        {"verbose", no_argument, NULL, 'v'},
        {"quiet", no_argument, NULL, 'q'},
        {"help", no_argument, NULL, 'h'},
        {"preserve", no_argument, NULL, 'p'},
        {"version", no_argument, NULL, OPT_VERSION},
        {NULL, 0, NULL, 0},
    };

    for (;;) {
        int c = getopt_long(argc, argv, "Cco:vqhp", long_opts, NULL);
        if (c == -1) {
            break;
        }
        switch (c) {
        case 'C':
            color = true;
            break;
        case 'c':
            to_stdout = true;
            break;
        case 'o':
            output_path = optarg;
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

    if (to_stdout && !output_path.empty()) {
        std::cerr << "mesonfmt: -c/--stdout and -o/--output are mutually exclusive\n";
        return 1;
    }

    std::vector<std::string> paths;
    for (int i = 0; i < argc; i++) {
        paths.emplace_back(argv[i]);
    }

    meson::Parser parser;
    std::string collected;
    int rc = 0;
    for (const auto &path : paths) {
        std::string text;
        std::string error;
        if (!read_text_file(path, &text, &error)) {
            std::cerr << error << "\n";
            rc = 1;
            continue;
        }
        loginfo_fmt("mesonfmt: parsing %s", path.c_str());
        auto parsed = parser.parse(text);
        if (!parsed.ok()) {
            for (const auto &e : parsed.errors) {
                std::cerr << path << ":" << e.line << ":" << e.column << ": " << e.message << "\n";
            }
            rc = 1;
            continue;
        }
        const std::string formatted = preserve ? meson::format_preserve(text, *parsed.root, color)
                                               : meson::format_pretty(text, color);

        if (to_stdout || !output_path.empty()) {
            collected += formatted;
        } else {
            if (!write_text_file(path, formatted, &error)) {
                std::cerr << error << "\n";
                rc = 1;
            }
        }
    }

    if (to_stdout) {
        std::cout << collected;
    } else if (!output_path.empty()) {
        std::string error;
        if (!write_text_file(output_path, collected, &error)) {
            std::cerr << error << "\n";
            rc = 1;
        }
    }
    return rc;
}
