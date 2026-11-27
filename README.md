# NCage

NCage ("neural cage") is an artificial-life sandbox: bots driven by small
neural networks live on a 2D cell grid alongside food, poison, rocks, seeds and
spawners, and evolve as they eat, reproduce and die. The world is rendered with
OpenGL/GLUT and has an in-game GUI (paint tools, property and graph windows,
neural-net viewer) plus a console whose start-up commands come from
`parameters.cfg`.

The source is in `old/`; the whole program is a single translation unit
(`old/main.cpp`).

## Building on macOS (Apple Silicon or Intel)

Prerequisites:

```sh
xcode-select --install        # Apple clang + OpenGL/GLUT frameworks
brew install cmake glew
```

Build:

```sh
cmake -S . -B build
cmake --build build
```

This produces `build/NCage.app` with `shader.txt`, `parameters.cfg` and
`Textures/*.bmp` in `Contents/Resources`.

CMake options:

- `-DNCAGE_BUNDLE=OFF` builds a plain `build/ncage` executable and copies the
  resources next to it instead.
- `-DNCAGE_O2=OFF` drops the `-O2` the original build used.

## Running

```sh
open build/NCage.app
# or, to see console output:
build/NCage.app/Contents/MacOS/NCage
```

At start-up the program changes directory to its resources (the bundle's
`Contents/Resources`, else the executable's directory, else the current
directory, else the source tree's `old/`), so it can be launched from anywhere.

The app runs at 1x resolution on Retina displays (`NSHighResolutionCapable` is
false) because the renderer mixes window-point and framebuffer-pixel
coordinates.

## Windows (legacy)

`old/Makefile.win` and `old/NCage.dev` are the original Dev-C++/MinGW build
files (freeglut + GLEW). They are kept for reference and are not maintained.
