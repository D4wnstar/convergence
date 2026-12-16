project('pegtl', 'cpp', version: '4.0.2')

pegtl_dep = declare_dependency(include_directories: include_directories('include', is_system: true))

if meson.version().version_compare('>=0.54.0')
    meson.override_dependency('pegtl', pegtl_dep)
endif