# loom

A graphics-API-agnostic render graph for C++20. loom handles pass/resource
declaration, culling and ordering; your renderer (Vulkan, D3D12, Metal, WebGPU,
OpenGL, ...) maps virtual resources to real objects and records commands.

The core library has **zero third-party dependencies**.

## Build

```sh
cmake --preset debug
cmake --build --preset debug
ctest --preset debug
./build/debug/examples/loom_example_minimal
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

Tests, examples and install rules are on only when loom is the top-level project.

See [Architecture](docs/pages/architecture.md) for the frame lifecycle.
