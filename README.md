# Eulerian-Trail-Problem
COT5405-Algol-project

## Build

C++23, built with Meson + Ninja (`meson.build` at the root; `cpp_std=c++23`, `warning_level=3`).

```sh
pip install meson           # once
meson setup build           # once; configures build/ (gitignored)
ninja -C build              # build
./build/eulerian-trail      # prints usage
```

New source files must be added to the `executable()` sources list in `meson.build`.

Meson's default build type is `debug` (no optimization). For timing runs configure with optimization, e.g. `meson setup build -Doptimization=2` (or `meson configure build -Doptimization=2` on an existing build directory).

## Code layout

| File | Contents |
|---|---|
| `src/graph.hpp`, `src/graph.cpp` | Shared `Graph` (adjacency lists of `Edge`s, multigraph), validity checks, `getStartVertex()`, and `verifyTrail()` |
| `src/fleury.cpp` | Fleury's algorithm, DFS reachability bridge test on a copy of the graph that edges are deleted from, O(E^2) |
| `src/hierholzer.cpp` | Hierholzer's algorithm, O(E) |
| `src/generator.cpp` | Random connected (semi-)Eulerian multigraphs from the random-walk method in the proposal, plus the ring + triangle test graphs |
| `src/main.cpp` | Timing harness and the experiments |

Both algorithms take the same `Graph` and start vertex and return the trail as a list of vertices.

## Experiments

```sh
./build/eulerian-trail test-runs    # the 20 ring + triangle test graphs, both algorithms
./build/eulerian-trail edges        # runtime vs. E -> results/edges.csv (about 5 minutes)
./build/eulerian-trail density      # runtime vs. candidate count at E = 16384 -> results/density.csv (about 2 minutes)
```

`edges` and `density` take an optional CSV path in place of the default. Each data point uses 5 random graphs, and both algorithms run on the same graphs. `edges` uses ceil(E / 1.4) candidate vertices and goes from E = 64 to 2^22, stopping Fleury at 2^16. `density` goes from 1 to 4E candidate vertices. Only the algorithm itself is timed: building the graph, finding the start vertex and checking the answer are not. Runs shorter than 50 ms are repeated and averaged. Every trail is checked with `verifyTrail()`, and the program exits with status 1 if any check fails. The settings are constants at the top of `src/main.cpp`.

## Report

The report source is `report/report.md` (Markdown with inline LaTeX), with LaTeX preamble additions in `report/header.tex`. Building it requires `pandoc` and a LaTeX engine (`pdflatex` by default).

```sh
meson compile -C build report   # -> build/report.pdf
```

The `report` target is only defined if Meson finds `pandoc` at setup time, and it is not built by a plain `meson compile`. To build it without Meson:

```sh
cd report && pandoc report.md -H header.tex -o report.pdf
```

The local toolchain is GCC 13 / Clang 18 with libstdc++ 13, which does not provide `<print>` (`std::print`/`std::println`). Use `<iostream>` or `<format>` instead.
