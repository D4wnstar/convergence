# Convergence

Convergence is a C++23 toolbox for numerical algorithms, as well as a frontend to easily access those algorithms. Convergence has three primary goals:

- **Extensibility.** There's an enormous amount of algorithms in scientific computing, so for a library to welcome as many of them as possible, it must be built from the ground up with extensibility in mind. Convergence is designed to support easy extension by anyone contributing to Convergence itself, but also by anyone using it as an external dependency in their own project.
- **Correctness.** A numerical algorithm is only as good as it is correct. Convergence tries to extensively test what it implements so that it presents accurate mathematical behavior with no suprises.
- **Ergonomics.** Scientific code has a tendency to produce somewhat arcane and unusual user interfaces that make them unapproachable. The persistent presence of legacy code in scientific spaces only makes matters worse. Convergence tries to distance itself from all of that by providing a comfortable developer experience, employing modern, safe code with intuitive interfaces and clear error messages, as well as a convenient frontend to access many algorithms without having to even touch a codebase.

Of course, Convergence doesn't try to be everything. By no means does it try to compete with existing, established libraries like Eigen, and it also does not try to achieve state-of-the-art performance, especially in highly parallel environments like HPC clusters. Visualization and data analysis are also out of scope.

The ultimate goal of Convergence is to be a library that "just works": you bring it in and you get what you need without wasting your time, because you've got better things to do than debug a segfault.

## Overview

Convergence is currently extremely early in development. What you see here is a vertical slice of the project: it contains the core of the library, as well as a CLI app that you can use right now. Currently, you can expect:

- Easily customized single-equation ODE solver with support for forward and backwards integration and arbitrary single-step methods (explicit Euler built in).
- Customizable empirical solver order discovery.
- Saving results to CSV.
- CLI tool to run all of the above with simple, readable commands.

## Minimum requirements

- GCC 13 _or_ Clang 19
- libstdc++13 _or_ libc++ 23 (\*)
- Meson 1.1

(\*) libc++ compilation fails due to a bug in PEGTL 4.0.2, which is one of Convergence's dependencies for the CLI. The bug seems to have been fixed, but the fix isn't part of a release yet, so if you want to compile with libc++, you'll have to exclude the CLI in the Meson setup with `-Dcli=false`.

The CI jobs test GCC 13 with libstdc++ 13, and Clang 19 with libstdc++ 14, on Ubuntu 24.04.

Other compilers and standard library implementations have not been tested. MSVC STL minimum _might_ be 19.37 and Apple Clang _might_ be 15.0.0, but take this with a grain of salt. This project is currently entirely developed on Linux, so Windows and MacOS support is unknown.

## Dependencies

The core library currently has no dependencies.

The CLI depends on [CLI11](https://github.com/CLIUtils/CLI11) and the [PEGTL](https://github.com/taocpp/PEGTL).

The tests are built with [doctest](https://github.com/doctest/doctest).

## Build

Convergence is not a header-only library and currently doesn't provide pre-built binaries, so you'll have to compile it yourself if you want to use it. Convergence uses the [Meson](https://mesonbuild.com/) build system, so install it if you don't have it already.

Clone this repo:

```bash
git clone https://github.com/D4wnstar/convergence
cd convergence
```

Then run the commands below based on what you want.

Meson will autodetect a compiler on your machine; on Linux, this is usually `g++`. If you want something else, set the `CC` and `CXX` environment variables before you run `meson setup`. For example, `CC=clang CXX=clang++ meson setup ...` if you want Clang.

### "I want to develop Convergence"

```bash
meson setup build # To setup build system
meson compile -C build # To compile
meson test -C build # To run tests
```

### "I just need the library as a system library"

```bash
meson setup build-lib-only -Dcli=false -Dtests=false -Dbuildtype=release
sudo meson install -C build-lib-only
```

### "I just want the CLI"

```bash
meson setup build-cli-only -Dinstall_lib=false -Dtests=false -Dbuildtype=release
sudo meson install -C build-cli-only
```

On Linux, this will install the CLI binary into `/usr/local/bin/convergence`. If want a different folder, you can pass `-Dprefix=/path/to/folder` (the default is `/usr/local`). Just make sure it's in PATH.

### "I want Convergence as a Meson subproject"

If you need to bring Convergence into your project as dependency, this is the easiest way. Convergence is already set up to work as a Meson subproject. There is no wrap on WrapDB, but you can easily make your own. A very minimal example:

```ini
[wrap-git]
directory = convergence
url = https://github.com/D4wnstar/convergence.git
revision = v0.1.0

[provide]
dependency_names = convergence
```

Save this is as `convergence.wrap` in `subprojects` (or whatever folder you use for Meson subprojects), then simply add

```meson
convergence_dep = dependency('convergence', fallback: 'convergence')
```

to one of your `meson.build` files. You can now use `convergence_dep` as a dependency object wherever you need it. Meson will pull and compile Convergence automatically the first time it needs it.

### Customizing the build

Meson ships a bunch of [built-in options](https://mesonbuild.com/Builtin-options.html) that you can use to customize the build. You can pass these options to `meson setup`, as you can see above. Common ones are `-Dbuildtype` for optimization presets and `-Db_sanitize` to turn on sanitizers. Another common one is `-Dprefix`: on Linux, `meson install` defaults to installing into `/usr/local` (and subfolders). You can change with `-Dprefix=/path/to/folder`.

Convergence provides some custom options to let you choose what you compile. These options are defined in the top-level `meson.options` in this repo.

You can change the options in a build folder you've already set up by calling `meson setup [build folder] --reconfigure [options]` on that.

### CMake

Convergence is designed to work with Meson, both standalone and as a dependency. If you want to introduce Convergence into an existing project that uses CMake and can't or don't want to switch to Meson, there may be a solution.

This repository ships a `CMakeLists.txt` and `cmake/ConvergenceConfig.cmake.in` containing a small build profile to provide limited compatibility with CMake projects. It allows the Convergence library (and only that, no tests or CLI) to be compiled and installed with CMake only, without needing to involve Meson. This allows Convergence to be used as a dependency in a CMake project through either `FetchContent` or `find_package`. For the former, you can add this to your `CMakeLists.txt`:

```cmake
include(FetchContent)

FetchContent_Declare(
    convergence
    GIT_REPOSITORY https://github.com/D4wnstar/convergence.git
    GIT_TAG v0.1.0
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(convergence)
```

For the latter, you have to manually clone the repo, compile and install it with CMake, then add this to your `CMakeLists.txt`:

```cmake
find_package(Convergence CONFIG REQUIRED)
```

In both cases, you then link it to your targets with

```cmake
target_link_libraries(your_project PRIVATE Convergence::convergence)
```

> [!WARNING]
> CMake support is best-effort. The CMake files are entirely AI-generated and largely untested besides checking that CMake can compile, install and detect the installed package. Expect bugs or configuration problems.
