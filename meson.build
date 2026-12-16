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

public_inc = include_directories('include')

subdir('src') # libconvergence
subdir('app/expr') # libexpr
subdir('app') # convergence CLI

if get_option('tests')
    subdir('tests')
endif

install_subdir('include/convergence', install_dir: get_option('includedir'))