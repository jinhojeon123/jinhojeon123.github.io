# nla

C++20 companion code for the [Trefethen NLA in C++](../study/trefethen/index.md)
study series. Jekyll does not publish this folder.

| Path | Contents |
|---|---|
| `include/nla/`, `src/` | The library, one header/source pair per topic |
| `tests/` | Catch2 unit tests |
| `experiments/` | One program per lecture; prints CSV |
| `results/` | Raw output of experiment runs cited in the notes |

Needs CMake 3.25+, Ninja or Make, and a C++20 standard library with `<format>`
(tested with GCC 13.3 and Clang 18.1 on Linux). The first configure downloads
Eigen 5.0.1 and Catch2 3.16.1, checked by hash.

Run from this folder:

```bash
# Debug build with address and undefined-behavior sanitizers
cmake --preset dev && cmake --build --preset dev && ctest --preset dev

# Optimized build, then the Lecture 01 experiment
cmake --preset release && cmake --build --preset release && ctest --preset release
./build/release/experiments/l01_matvec
```

Presets treat warnings as errors. With a compiler that lacks the GCC/Clang
sanitizer flags, such as MSVC, use the `release` preset.
