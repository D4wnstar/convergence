# CLI11 already ships with a meson.build, but it has several modes and Convergence
# really only needs the headers once to compile the CLI, so it's easier to do this
project('CLI11', 'cpp', version: '2.7.2')

cli11_dep = declare_dependency(
    include_directories: include_directories('include', is_system: true),
)

meson.override_dependency('CLI11', cli11_dep)