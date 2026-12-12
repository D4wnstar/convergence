doctest_dep = dependency('doctest', fallback: ['doctest', 'doctest_dep'])
doctest_impl = static_library('doctest-impl', 'doctest.cpp', dependencies: doctest_dep)
doctest_impl_dep = declare_dependency(link_with: doctest_impl, dependencies: doctest_dep)

euler_test = executable(
    'test-euler',
    'ode/euler.cpp',
    dependencies: [convergence_dep, doctest_impl_dep],
    install: false,
)

ode_experiments_test = executable(
    'test-ode-experiments',
    'ode/experiments.cpp',
    dependencies: [convergence_dep, doctest_impl_dep],
    install: false,
)

test('test Euler', euler_test, suite: 'ode')
test('test ODE experiments', ode_experiments_test, suite: 'ode')