project(
    'mesonfmt',
    'cpp',
    version: run_command(
        'sh',
        '-c', 'v=$(git describe --tags --always --dirty 2>/dev/null || true); v=${v#v}; [ -n "$v" ] && printf "%s" "$v" || printf "0.0.0"',
        check: false,
    ).stdout().strip(),
    license: 'AGPL-3.0-or-later',
    default_options: [
        'cpp_std=c++20',
        'warning_level=2',
    ],
)
project_author = 'Lenik'
project_email = 'mesonfmt@bodz.net'
project_year = 2026

fs = import('fs')
cpp = meson.get_compiler('cpp')
bison = find_program('bison', required: true)
flex = find_program('flex', required: true)

prefix = get_option('prefix')
datadir = prefix / get_option('datadir')
libdir = prefix / get_option('libdir')
localedir = prefix / get_option('localedir')
mandir = prefix / get_option('mandir')
pkgdatadir = datadir / meson.project_name()
pkgdocdir = datadir / 'doc' / meson.project_name()

config_h = configuration_data()
config_h.set_quoted('PROJECT_VERSION', meson.project_version())
config_h.set_quoted('PROJECT_AUTHOR', project_author)
config_h.set_quoted('PROJECT_EMAIL', project_email)
config_h.set('PROJECT_YEAR', project_year)

config_h.set_quoted('PREFIX', prefix)
config_h.set_quoted('DATADIR', datadir)
config_h.set_quoted('MANDIR', mandir)
config_h.set_quoted('PKGDATADIR', pkgdatadir)
config_h.set_quoted('LIBDIR', libdir)
config_h.set_quoted('LOCALEDIR', localedir)

configure_file(
    output: 'config.h',
    configuration: config_h,
)

bas_c_dep = dependency('bas-c', required: true)
# bas_cpp_dep = dependency('bas-cpp', required: true)
intl_dep = dependency('intl', required: true)

# bas_c_static_dep = dependency('bas-c-static', required: true)
# bas_cpp_static_dep = dependency('bas-cpp-static', required: true)

objects = []

# Build assets.zip every time (no file dependency)
assets_dir = meson.current_source_dir() / 'assets'
assets_src = 'src/assets.s'
if fs.exists(assets_dir) and fs.exists(assets_src)
    build_dir = meson.current_build_dir()
    assets_zip = custom_target(
        'assets_zip',
        output: 'assets.zip',
        input: [],
        command: [
            'sh',
            '-c', 'dst=$(readlink -f "@1@"); cd "@0@" && zip -r "$dst" .'.format(assets_dir, '@OUTPUT@'),
        ],
        #build_always : true,
        build_by_default: true,
        install: false,
    )

    # Compile assembly file that embeds assets.zip using .incbin
    # Use configure_file to copy assets.s to build directory
    assets_s = configure_file(
        input: 'src/assets.s',
        output: 'assets.s',
        copy: true,
    )

    # Compile the assembly file (assets.zip will be in the same directory)
    as = find_program('as', required: true)
    assets_o = custom_target(
        'assets_o',
        output: 'assets.o',
        input: [assets_s, assets_zip],
        command: [as, '-o', '@OUTPUT@', '@INPUT0@'],
        depends: assets_zip,
    )

    objects += [assets_o]
endif

# Disable all warnings (wx 3.0 and deps are noisy)
nowarn = cpp.get_supported_arguments(['-w', '/w'])
bas_args = ['-DLOGGER_NAME=mesonfmt', '-DASSETS_NAME=mesonfmt']

cpp_pch = 'src/cpp_pch.h'
cpp_args = [nowarn, bas_args, '-DTEXT_DOMAIN=mesonfmt']

exe_inc = [
    include_directories('src'),
]

exe_deps = [
    bas_c_dep,
    intl_dep,
]

subdir('po')

parser_gen = custom_target(
    'meson_bison',
    input: 'src/meson/meson.y',
    output: ['meson.tab.cpp', 'meson.tab.h'],
    command: [bison, '-d', '-o', '@OUTPUT0@', '--defines=@OUTPUT1@', '@INPUT@'],
)

lexer_gen = custom_target(
    'meson_flex',
    input: 'src/meson/meson.lex',
    output: 'meson.yy.cpp',
    command: [flex, '-o', '@OUTPUT@', '@INPUT@'],
    depends: parser_gen,
)

sources = [
    'src/meson/ast.cpp',
    'src/meson/parser.cpp',
    'src/meson/formatter.cpp',
    'src/meson/linter.cpp',
    'src/meson/union.cpp',
]
sources += [parser_gen, lexer_gen]

lib_mesonfmt = shared_library(
    'mesonfmt',
    sources,
    objects,
    cpp_args: cpp_args,
    cpp_pch: cpp_pch,
    include_directories: exe_inc,
    dependencies: exe_deps,
    version: meson.project_version().split('-')[0],
    soversion: meson.project_version().split('.')[0],
    install: true,
    install_dir: libdir,
)

lib_mesonfmt_static = static_library(
    'mesonfmt',
    sources,
    objects,
    cpp_args: cpp_args,
    cpp_pch: cpp_pch,
    include_directories: exe_inc,
    dependencies: exe_deps,
)

mesonfmt_dep = declare_dependency(
    link_with: lib_mesonfmt,
    include_directories: exe_inc,
)
mesonfmt_static_dep = declare_dependency(
    link_with: lib_mesonfmt_static,
    include_directories: exe_inc,
)

meson.override_dependency('mesonfmt', mesonfmt_dep)
meson.override_dependency('mesonfmt-static', mesonfmt_static_dep)

# ---- pkg-config ----
pkgconfig = import('pkgconfig')
pkgconfig.generate(
    lib_mesonfmt,
    name: 'mesonfmt',
    description: 'Meson parser/formatter/linter library',
    version: meson.project_version(),
    subdirs: 'mesonfmt',
    requires: ['bas-c'],
)

pkgconfig.generate(
    lib_mesonfmt_static,
    name: 'mesonfmt-static',
    description: 'Meson parser/formatter/linter static library',
    version: meson.project_version(),
    subdirs: 'mesonfmt',
    requires: ['bas-c'],
)

# ---- Headers for mesonfmt package (includedir/meson) ----
find_other_cmd = run_command(
    'find',
    'src/meson',
    '-name', '*.h',
    '-o',
    '-name', '*.hpp',
    '-o',
    '-type', 'd',
    '-o',
    '-print',
    check: true,
)
other_files = find_other_cmd.stdout().strip().split('\n')

other_list = []
foreach f : other_files
    other_list += f.substring(10)
endforeach

install_subdir(
    'src/meson',
    install_dir: get_option('includedir'),
    exclude_files: other_list,
    strip_directory: false,
)

app_sources = [
    'src/mesondump.cpp',
    'src/mesonfmt.cpp',
    'src/mesonpretty.cpp',
    'src/mesonlint.cpp',
    'src/mesonunion.cpp',
]
foreach app_src : app_sources
    split = app_src.split('/')
    base = split[-1]
    stem = base.replace('.cpp', '')
    executable(
        stem,
        app_src,
        cpp_args: cpp_args,
        cpp_pch: cpp_pch,
        include_directories: exe_inc,
        dependencies: exe_deps,
        link_with: lib_mesonfmt_static,
        install: true,
    )
endforeach

bash_files = [
    'mesondump.bash',
    'mesonfmt.bash',
    'mesonpretty.bash',
    'mesonlint.bash',
    'mesonunion.bash',
]

foreach bash_file : bash_files
    install_data(
        bash_file,
        install_dir: datadir / 'bash-completion' / 'completions',
        rename: bash_file.replace('.bash', ''),
    )
endforeach

install_data(
    [
        'LICENSE',
        'README.md',
        'README-zh.md',
    ],
    install_dir: pkgdocdir,
)

config_man = configuration_data()
config_man.set('PROJECT_VERSION', meson.project_version())
config_man.set('PROJECT_AUTHOR', project_author)
config_man.set('PROJECT_EMAIL', project_email)
config_man.set('PROJECT_YEAR', project_year)

man_inputs = [
    'mesondump.1.in',
    'mesonfmt.1.in',
    'mesonpretty.1.in',
    'mesonlint.1.in',
    'mesonunion.1.in',
]
foreach man_input : man_inputs
    configure_file(
        input: man_input,
        output: man_input.replace('.in', ''),
        configuration: config_man,
        install: true,
        install_dir: mandir / 'man1',
    )
endforeach

# look task: list what installed files looks like
# ninja install <tmpdir> && tree <tmpdir> && rm -fr <tmpdir>
run_target(
    'look',
    command: [
        'bash',
        '-euc', '''
            tmpdir=$(mktemp -d)
            DESTDIR=$tmpdir meson install -C "@BUILD_ROOT@"
            tree "$tmpdir"
            rm -fr "$tmpdir"
        ''',
    ],
)

# Fast local debugging against the active installation prefix:
# symlink installed paths to project/build outputs.
run_target(
    'install-symlinks',
    command: [
        'bash',
        '-euc', '''
            prefix="@0@"
            bindir="$prefix/bin"
            compdir="@1@/bash-completion/completions"
            man1dir="@2@/man1"

            mkdir -p "$bindir" "$compdir" "$man1dir"

            sudo ln -sfn "@BUILD_ROOT@/mesondump" "$bindir/mesondump"
            sudo ln -sfn "@BUILD_ROOT@/mesondump.1" "$man1dir/mesondump.1"
            sudo ln -sfn "@SOURCE_ROOT@/mesondump.bash" "$compdir/mesondump"

            printf "Symlinks installed under %s\n" "$prefix"
        '''.format(get_option('prefix'), datadir, mandir),
    ],
)

run_target(
    'uninstall-symlinks',
    command: [
        'bash',
        '-euc', '''
            prefix="@0@"
            bindir="$prefix/bin"
            compdir="@1@/bash-completion/completions"
            man1dir="@2@/man1"

            for p in \
                "$bindir/mesondump" \
                "$man1dir/mesondump.1" \
                "$compdir/mesondump"
            do
                if [ -L "$p" ]; then
                    sudo rm -f "$p"
                    printf "Removed %s\n" "$p"
                else
                    printf "Skipped (not a symlink): %s\n" "$p"
                fi
            done
        '''.format(get_option('prefix'), datadir, mandir),
    ],
)

subdir('tests')