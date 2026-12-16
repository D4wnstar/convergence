pegtl_dep = dependency('pegtl', fallback: ['pegtl', 'pegtl_dep'])

cli_sources = files('expressions/parser.cpp', 'main.cpp')

executable(
    'convergence',
    cli_sources,
    dependencies: [convergence_dep, pegtl_dep],
    install: true,
)