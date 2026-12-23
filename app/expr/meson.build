pegtl_dep = dependency('pegtl', fallback: ['pegtl', 'pegtl_dep'])

expr_sources = files('ast.cpp', 'parser.cpp')
expr_include = include_directories('.')

libexpr = library(
    'libexpr',
    expr_sources,
    dependencies: pegtl_dep,
    include_directories: expr_include,
    install: false,
)

libexpr_dep = declare_dependency(link_with: libexpr, include_directories: expr_include)