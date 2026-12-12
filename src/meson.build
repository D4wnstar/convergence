convergence_sources = files(
  'ode/euler.cpp',
  'ode/solver.cpp',
  'ode/experiments/order.cpp',
  'io/persistence.cpp',
  'ir/table.cpp'
)

libconvergence = library(
  'convergence',
  convergence_sources,
  include_directories: public_inc,
  install: true,
)

convergence_dep = declare_dependency(
  link_with: libconvergence,
  include_directories: public_inc,
)

pkgconfig = import('pkgconfig')
pkgconfig.generate(
  libconvergence,
  name: 'convergence',
  description: 'An extensible C++ numerical solver harness',
  version: meson.project_version(),
)