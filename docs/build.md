# Build instructions

Convergence is built using Meson. To set up Meson, run `meson setup build`. This will use the default C++ compiler that is installed system-wide, typically `g++` or `c++`. To use a different compiler, like Clang, set the following environment variables when setting up Meson: `CC=clang CXX=clang++ meson setup build` (change the env vars to whatever compilation commands you use). If you've already set up Meson, you can use `--wipe` to reset the build folder: `CC=clang CXX=clang++ meson setup --wipe build`.

Once Meson is set up, just run `meson compile -C build`. This will compile the project. The artifacts will be under `build`.
