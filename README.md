# NCage

NCage ("neural cage") is an artificial-life sandbox: bots driven by small
neural networks live on a 2D cell grid alongside food, poison, rocks, seeds and
spawners, and evolve as they eat, reproduce and die. The world is rendered with
OpenGL/GLUT and has an in-game GUI (paint tools, property and graph windows,
neural-net viewer) plus a console whose start-up commands come from
`parameters.cfg`.

## Layout

- `src/main.cpp` compiles the whole game, pulling in the rest through
  `src/Include.h`; on macOS `src/platform/PlatformMac.mm` is built beside it.
- `src/core/`: delegates, events, debug and memory tracking.
- `src/platform/`: GL/GLUT helpers and the per-platform layer.
- `src/console/`: the in-game console, its variables, functions and scripts.
- `src/world/`: the cell world; `src/world/entities/` holds what lives in it.
- `src/nnet/`: the bots' neural networks.
- `src/gui/`: the in-game GUI toolkit (`base/`, `elements/`) and its windows.
- `resources/`: files the game opens at runtime.
- `art/`: Photoshop sources for the textures.
- `legacy/windows/`: the Dev-C++/MinGW build files (freeglut + GLEW). They are
  not maintained.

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

This produces `build/NCage.app` with `resources/` copied into
`Contents/Resources`.

CMake options:

- `-DNCAGE_BUNDLE=OFF` builds a plain `build/ncage` executable and copies the
  resources next to it instead.
- `-DNCAGE_O2=OFF` drops `-O2`.

## Running

```sh
open build/NCage.app
# or, to see console output:
build/NCage.app/Contents/MacOS/NCage
```

It can be launched from any working directory. On Retina displays it renders at
1x and macOS scales it up.
