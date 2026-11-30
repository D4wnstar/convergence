# Build instructions

Convergence is built using [Meson]. The build profiles are under the `meson/profiles` folder. To set up the build environment, run

```bash
meson setup [build-folder] --native-file=[profile-file]
```

where `[build-folder]` is the folder you want to put the compilation artifacts into (e.g., `build`) and `[profile-file]` is the path to the profile you want to use (e.g., `meson/profiles/debug.ini`). For example, `meson setup build --native-file=meson/profiles/debug.ini`.

By default, Meson will use the first C++ compiler it finds. Usually that's `g++`. If you want to use a different compiler, you can tell Meson during setup by setting the `CC` and `CXX` environment variables to the corresponding C/C++ compiler command. If you use Clang, for instance, setup using

```bash
CC=clang CXX=clang++ meson setup [build-folder] --native-file=[profile-file]
```

If you need to reset your setup, either delete the build folder manually or rerun your `meson setup` command with the `--wipe` option.

Once set up, you're done. Just run

```bash
meson compile -C [build-folder]
```

and Meson will compile everything.

Each build folder is its own independent environment. You can have a different build folder for every profile, like `build-debug`, `build-release` and `build-sanitizers`.

## Profiles

The provided profiles are Meson [native files]. They are currently used to have access to debug and release build types, as well as builds with sanitizers (address + UB):

- `debug.ini` is for debug builds. Meant for development.
- `release.ini` is -O3 optimized and strips assertions. Meant for production.
- `asan-ubsan.ini` adds address and UB sanitizers. Basically a debug build with `-fsanitize=address,undefined`.

You can always override any Meson setting by passing `-D[option]` to `meson compile`, such as `-Db_sanitize=address` to activate ASan only.

[Meson]: https://mesonbuild.com
[native files]: https://mesonbuild.com/Machine-files.html
