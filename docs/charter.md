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

Conan may be adopted in the future if binary dependencies (e.g., OpenBLAS) are adopted.

==TODO: Refresh on CTest and choose a testing framework==

## Architecture

Convergence follows a layered architecture. From top to bottom:

1. The CLI layer handles terminal-based user input.
2. The experiment layer implements experiment tools.
3. The method layers implements solvers.
4. The numerics layer handles fundamental numerical types and operations.

Dependencies flow down, in the sense that layers may only use objects from lower layers. They may use objects from any lower layer, not the next one in line. For instance, the user may want to use methods directly without going through an experiment harness.

The CLI (and any other future frontend) is a separate subsystem. The other layers are provided as a library that can be used headlessly in other code, without involving any frontend.

==TODO: Move this a dedicated docs/architecture.md==
