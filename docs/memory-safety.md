# Memory safety

## Rules for new and changed code

1. **Ownership.** A heap object has exactly one owner: a container, a
   `std::unique_ptr`, or (in legacy code) the world or UI tree that deletes it.
   New code does not call `new`/`delete` directly.
2. **Things that can die.** Entities and UI elements are deleted mid-game (a bot
   starves, a window closes). Anything that outlives the current call refers to
   them by a stable ID and looks them up each time, as `TNNetwork::Find` and
   `TBot::Find` do. Never keep a raw pointer to one across frames.
3. **Buffers.** Text is `std::string`; sequences are `std::vector` or
   `std::array`. No variable-length arrays, no fixed `char` buffers for input.
   A raw pointer into a vector is `v.data()` / `v.data() + v.size()`, never
   `&v[0]` or `&v[v.size()]`.
4. **Polymorphism.** A class with virtual functions has a virtual destructor.
5. **Bits and formats.** No reading one type's memory as another
   (`reinterpret_cast<int&>(float)`); use `std::memcpy`. `printf`/`scanf`
   format specifiers match the argument types; `sprintf` is `snprintf`.

## What enforces them

- Every build uses hardened libc++: out-of-bounds container access stops the
  program at the faulting line instead of corrupting memory.
- `-Wall -Wextra` and `cmake --build build --target lint` (rule 4 is a lint
  check).
- The sanitizer build (AddressSanitizer + UndefinedBehaviorSanitizer). Apple
  clang's runtime hangs at startup, so it uses Homebrew LLVM:

  ```sh
  LLVM=/opt/homebrew/opt/llvm/bin
  cmake -S . -B build-asan -DNCAGE_SANITIZE=ON -DCMAKE_BUILD_TYPE=Debug \
    -DCMAKE_CXX_COMPILER=$LLVM/clang++ -DCMAKE_OBJCXX_COMPILER=$LLVM/clang++
  cmake --build build-asan
  ```

- Random input: `NCAGE_MONKEY=<seed>` makes the app click, type and scroll at
  random; `NCAGE_MONKEY_STEPS=<n>` quits after `n` events. The same seed
  replays the same input.
