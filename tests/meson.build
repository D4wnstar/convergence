doctest_dep = dependency('doctest', fallback: ['doctest', 'doctest_dep'])
doctest_impl = static_library('doctest-impl', 'doctest.cpp', dependencies: doctest_dep)
doctest_impl_dep = declare_dependency(link_with: doctest_impl, dependencies: doctest_dep)

# libconvergence tests
deps = [convergence_dep, doctest_impl_dep]

euler_test = executable('test-euler', 'ode/euler.cpp', dependencies: deps)
solver_test = executable('test-solver', 'ode/solver.cpp', dependencies: deps)
ode_experiments_test = executable('test-ode-experiments', 'ode/experiments.cpp', dependencies: deps)
table_test = executable('test-table', 'ir/table.cpp', dependencies: deps)

test('test Euler', euler_test, suite: 'ode')
test('test Solver', solver_test, suite: 'ode')
test('test ODE experiments', ode_experiments_test, suite: 'ode')
test('test Table', table_test, suite: 'ir')

# CLI and libexpr tests
if get_option('cli')
    cli_deps = [convergence_dep, doctest_impl_dep, libexpr_dep, cli11_dep]
    app_include = include_directories('../app')

    parser_test = executable(
        'test-parser',
        'cli/parser.cpp',
        dependencies: cli_deps,
        include_directories: app_include,
    )

    test('test parser', parser_test, suite: 'cli')
endif