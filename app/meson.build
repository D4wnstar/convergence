cli11_dep = dependency('cli11', fallback: ['cli11', 'cli11_dep'])

cli_sources = files('args/ode.cpp', 'commands/ode.cpp', 'main.cpp')
cli_include = include_directories('.')

executable(
    'convergence',
    cli_sources,
    dependencies: [convergence_dep, libexpr_dep, cli11_dep],
    include_directories: cli_include,
    install: true,
)