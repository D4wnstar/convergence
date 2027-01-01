convergence_sources = files(
    'io/persistence.cpp',
    'ir/table.cpp',
    'ode/euler.cpp',
    'ode/experiments/order.cpp',
    'ode/solver.cpp',
)

libconvergence = library(
    'convergence',
    convergence_sources,
    include_directories: public_inc,
    install: get_option('install_lib') and not meson.is_subproject(),
)

if get_option('install_lib') and not meson.is_subproject()
    pkgconfig = import('pkgconfig')
    pkgconfig.generate(
        libconvergence,
        name: 'convergence',
        description: 'An extensible C++ numerical solver harness',
        version: meson.project_version(),
    )
endif

convergence_dep = declare_dependency(
    link_with: libconvergence,
    include_directories: public_inc,
)

meson.override_dependency('convergence', convergence_dep)