tests = [
    'test_errors.cpp',
    'test_lexer.cpp',
    'test_vm.cpp',
    'test_parser_and_fold.cpp',
    'test_basic.cpp',
    'test_jit.cpp'
]

foreach src : tests
    name = src.underscorify().split('.')[0]
    exe = executable(
        name,
        sources: [src],
        link_with: lib,
        include_directories: [inc, include_directories('../thirdparty')],
        cpp_args: ['-DDOCTEST_CONFIG_IMPLEMENT_WITH_MAIN'],
    )
    test(src, exe, is_parallel: true)
endforeach