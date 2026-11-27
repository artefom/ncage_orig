# NCage

NCage ("neural cage") is an artificial-life sandbox: bots driven by small
neural networks live on a 2D cell grid alongside food, poison, rocks, seeds and
spawners, and evolve as they eat, reproduce and die. The world is rendered with
OpenGL/GLUT and has an in-game GUI (paint tools, property and graph windows,
neural-net viewer) plus a console whose start-up commands come from
`parameters.cfg`.

## Layout

- `nob.c`: the build (see below); `nob.h` is its vendored library.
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
- `docs/`: project rules.
- `legacy/windows/`: the Dev-C++/MinGW build files (freeglut + GLEW). They are
  not maintained.

## Building on macOS (Apple Silicon or Intel)

Prerequisites:

```sh
xcode-select --install        # Apple clang + OpenGL/GLUT frameworks
brew install glew llvm        # llvm: clang-format, clang-tidy, sanitizer builds
```

The build is `nob.c`, a C program using [nob.h](https://github.com/tsoding/nob.h)
(vendored at the repository root). Bootstrap it once:

```sh
cc -o nob nob.c
```

After that `./nob` rebuilds itself whenever `nob.c` or `nob.h` changes.

```sh
./nob                 # build/NCage.app
./nob run             # build, then run it with console output in this terminal
./nob --debug         # build/debug/NCage.app: -g, no optimisation
./nob --asan          # build/asan/NCage.app: AddressSanitizer + UBSan
./nob clean           # delete build/
./nob help
```

`--werror` turns compiler and clang-tidy warnings into errors.

## Formatting and linting

```sh
./nob format          # rewrite src/ in place
./nob format-check    # fail if anything is unformatted
./nob lint            # clang-tidy
```

The style is `.clang-format` and the checks are `.clang-tidy`. To keep
`git blame` past the one-time reformat:

```sh
git config blame.ignoreRevsFile .git-blame-ignore-revs
```

Rules for memory safety, and the checks that enforce them, are in
`docs/memory-safety.md`.

## Running

```sh
open build/NCage.app
# or, to see console output:
./nob run
```

It can be launched from any working directory. On Retina displays it renders at
1x and macOS scales it up.
