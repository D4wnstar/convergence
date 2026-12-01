# Build instructions

Convergence is built using [Meson]. To set up the build environment, run

```bash
meson setup [build-folder] [options]
```

where `[build-folder]` is the folder you want to put the compilation artifacts into (e.g., `build`) and `[options]` are Meson [built-in options].

By default, Meson will use the first C++ compiler it finds. Usually that's `g++`. If you want to use a different compiler, you can tell Meson during setup by setting the `CC` and `CXX` environment variables to the corresponding C/C++ compiler command. If you use Clang, for instance, setup using

```bash
CC=clang CXX=clang++ meson setup [build-folder] [options]
```

If you need to reset your setup, rerun your `meson setup` command with the `--reconfigure` option.

Once set up, you're done. Just run

```bash
meson compile -C [build-folder]
```

and Meson will compile everything.

## Build types

You can choose the build type at setup-time using the [built-in options]. You can use the following as a starting point.

```bash
# Debug builds
meson setup build

# Release builds
meson setup build-rel --buildtype release

# Address and UB sanitizer
meson setup build-san -Db_sanitize=address,undefined
# If using Clang, also add -Db_lundef=false
```

[Meson]: https://mesonbuild.com
[built-in options]: https://mesonbuild.com/Builtin-options.html#details-for-buildtype
