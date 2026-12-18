
examples = [
    'enroll',
    'identify',
    'img-capture',
    'manage-prints',
    'verify',
    'clear-storage',
]

foreach example: examples
    executable(example,
        [ example + '.c', 'storage.c', 'utilities.c' ],
        dependencies: [
            libfprint_dep,
            glib_dep,
        ],
    )
endforeach

executable('cpp-test',
    'cpp-test.cpp',
    dependencies: libfprint_dep,
)

if 'fpc_a921' in drivers
    executable('a921-check', 'a921-check.c', dependencies: libfprint_dep)
endif

if installed_tests
    install_subdir('prints',
        install_dir: installed_tests_testdir)
endif
