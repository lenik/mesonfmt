test_inc = include_directories('../src')
test_args = ['-DMESONFMT_SOURCE_ROOT="@0@"'.format(meson.project_source_root())]

test_targets = [
    ['parser_test', 'parser_test.cpp'],
    ['format_test', 'format_test.cpp'],
    ['lint_test', 'lint_test.cpp'],
    ['union_test', 'union_test.cpp'],
]

foreach t : test_targets
    test_exe = executable(
        t[0],
        t[1],
        include_directories: test_inc,
        cpp_args: test_args,
        link_with: lib_mesonfmt_static,
        install: false,
    )
    test(t[0], test_exe)
endforeach