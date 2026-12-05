# loom

A graphics-API-agnostic render graph for C++20. loom plans a frame and hands
the plan back to your renderer (Vulkan, D3D12, Metal, WebGPU, OpenGL, ...),
which records commands and owns every API object.

Planned features (design phase; nothing is implemented yet):

- **Pass management**: passes are a name, a resource access list, and an execute callback, executed in plan
  order.
- **Dependency analysis** from each pass's resource reads and writes.
- **Dead pass elimination** of passes that don't contribute to the outputs.
- **Pass reordering** for performance or memory footprint, guided by hints.
- **Pass merging**: loom decides which hinted passes merge; the host realizes it.
- **TBDR awareness** so hosts can use memoryless targets and tile shaders.
- **Transient lifetimes**: loom reports each resource's lifetime; the host
  decides aliasing and allocates memory.
- **Async compute**: graphics/compute queue assignment plus cross-queue sync
  points.

Every optimization can be toggled on its own, and the compiled plan is a plain
data structure you can inspect and test without a GPU.

The core library has **zero third-party dependencies**.

## Build

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
```

Third-party dependencies (tests/docs only) are fetched by
[CPM.cmake](https://github.com/cpm-cmake/CPM.cmake) at configure time and cached
in `.cpm-cache/` by the presets. To use preinstalled packages instead, configure
with `-DCPM_USE_LOCAL_PACKAGES=ON`.

## Format & lint

Style is [Google C++](https://google.github.io/styleguide/cppguide.html) via
`.clang-format`; lint rules live in `.clang-tidy`. Tool versions are pinned in
`tools/requirements-lint.txt` because clang-format output changes between releases.

```sh
uv tool install clang-format==23.1.5 && uv tool install clang-tidy==23.1.4   # or: pip install -r tools/requirements-lint.txt

cmake --preset lint
cmake --build --preset lint --target loom_format        # rewrite sources
cmake --build --preset lint --target loom_format_check  # CI check, no changes
cmake --build --preset lint                             # compile with clang-tidy (warnings are errors)
```

`.github/workflows/lint.yml` runs the check and clang-tidy on every push/PR.

## API docs

Requires Doxygen (optionally Graphviz):

```sh
cmake --preset docs
cmake --build --preset docs   # -> build/docs/docs/html/index.html
```

Pushes to `main` publish docs to GitHub Pages via `.github/workflows/docs.yml`.

## Integrating

```cmake
# As a subdirectory / CPM / FetchContent
add_subdirectory(loom)          # or: CPMAddPackage("gh:<you>/loom@0.1.0")
target_link_libraries(my_renderer PRIVATE loom::loom)

# Or after `cmake --install`
find_package(loom 0.1 REQUIRED)
target_link_libraries(my_renderer PRIVATE loom::loom)
```

Tests and install rules are on only when loom is the top-level project.
