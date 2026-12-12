# Project charter

Convergence is an extensible C++23 harness for a plethora numerical solvers.

## Project goal

Build an extensible C++23 library and user interface that implements many related and unrelated numerical methods, as well as verification of their correctness. Priorities are correctness, end user ergonomics and clarity of implementation. Non-priorities are state-of-the-art performance and competition with established libraries like Eigen. Later goals are GPU execution, Python bindings and Julia bindings.

## More details

"Harness" here means a combination of a library and a user interface that lets the library be directly usable. Beyond the algorithm themselves, the library also includes utilities to use them and to conduct experiments conveniently, such as solving the same ODE with multiple methods and/or with different step counts, and providing quantities such as error estimates, convergence order, runtime and more.

"Extensible" here means that the harness should abide by the open-closed principle. Adding a new solver should require modifying existing code as little as possible. Similarly, experiment and persistence tools should be generic over what functions and data they are working with. Examples:

- Adding RK4 without modifying other methods or experiment tools.
- Adding a JSON data output without touching the experiment tools.
- Adding method-of-lines PDE discretization by reusing existing ODE solvers.

## Toolchain

The project uses:

- Meson as the build system, test runner and package manager (with a CMake-compatible config).
- clang-format for style enforcement.
- clang-tidy for linting.
- doctest for testing.

Conan may be adopted in the future if binary dependencies (e.g., OpenBLAS) are adopted.
