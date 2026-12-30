pegtl_dep = dependency('pegtl', fallback: ['pegtl', 'pegtl_dep'])

expr_sources = files('ast.cpp', 'parser.cpp')
expr_include = include_directories('.')

libexpr = library(
    'expr',
    expr_sources,
    dependencies: pegtl_dep,
    include_directories: [expr_include, public_inc],
    install: false,
)

libexpr_dep = declare_dependency(
    link_with: libexpr,
    include_directories: [expr_include, public_inc],
)