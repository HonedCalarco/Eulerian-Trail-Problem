# Eulerian-Trail-Problem
COT5405-Algol-project

## Build

C++23, built with Meson + Ninja (`meson.build` at the root; `cpp_std=c++23`, `warning_level=3`).

```sh
meson setup build          # once; configures build/ (gitignored)
meson compile -C build     # build
./build/eulerian-trail     # run
```

New source files must be added to the `executable()` sources list in `meson.build`.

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
