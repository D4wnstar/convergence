project(
    'convergence',
    'cpp',
    version: '0.1.0',
    meson_version: '>=1.1.0',
    default_options: [
        'cpp_std=c++23',
        'warning_level=3',
        'default_library=static',
    ],
)

compiler = meson.get_compiler('cpp')
if compiler.get_id() == 'gcc' and compiler.version().version_compare('<13')
    error('Convergence requires at least GCC 13')
endif
if compiler.get_id() == 'clang' and compiler.version().version_compare('<19')
    error('Convergence requires at least Clang 19')
endif

public_inc = include_directories('include')

subdir('src') # libconvergence

if get_option('cli') and not meson.is_subproject()
    subdir('app/expr') # libexpr
    subdir('app') # convergence CLI
endif

if get_option('tests') and not meson.is_subproject()
    subdir('tests')
endif

if get_option('install_lib') and not meson.is_subproject()
    install_subdir('include/convergence', install_dir: get_option('includedir'))
endif