# AGENTS.md
 
`loom` is an API-agnostic render graph library (C++20, namespace `loom`).
It plans a frame (dependencies, ordering, culling, merging, lifetimes, aliasing, queue assignment) and hands the plan back to the host renderer. The host records commands and owns every API object.
 
**Project status: design phase. Nothing is implemented yet.** Do not assume any module, type, or file below exists until it is in the tree. When a task touches an undecided area (see "Open decisions"), propose a design and ask before building on it.
 
## Commands
 
```bash
# Build
cmake --build --preset debug
 
# Test (doctest)
build/debug/tests/loom_tests
build/debug/tests/loom_tests -tc="<test case name filter>"   # single test
 
# Format (run before every commit; see Commit/PR)
cmake --build --preset lint --target loom_format
```
 
## Scope
 
Planned features (all `planned`, none implemented):
 
| Feature | What the library does |
|---|---|
| Pass management | Declare passes as a name plus user callbacks; execute them in plan order. |
| Dependency analysis | Derive pass dependencies from the resources each pass reads and writes. |
| Dead pass elimination | Cull passes that do not contribute to the final output. |
| Pass reordering | Reorder to improve performance or reduce memory footprint, guided by user hints. |
| Pass merging | Merge compatible passes to cut overhead. Decides *which* passes merge; the host realizes the merge. |
| TBDR awareness | Reordering and merging account for tile-based deferred renderers, so the host can use memoryless render targets and tile shaders. |
| Lifetime and aliasing | Track transient resource lifetimes and assign aliasing slots to cut memory footprint. |
| Async compute | Assign passes to graphics/compute queues and emit cross-queue sync points. |
 
### Non-goals
- Recording commands, creating API objects, or wrapping backend types.
- Allocating or owning physical GPU memory. The library outputs aliasing assignments; the host allocates.
- Shader, pipeline, or descriptor management.
- Any dependency on a specific graphics API, platform, driver, or GPU vendor.
## Architecture
 
### Principles
- **API agnostic.** Never assume a specific graphics API, platform, driver, or GPU architecture. Expose generic interfaces and options that adapt to any renderer.
- **Concise declaration.** A pass is a name plus user callbacks. A resource is a handle plus a small description (`TextureDesc` / `BufferDesc`). No mandatory per-pass classes, no long builder chains, no boilerplate.
- **Thin layer.** Graph bookkeeping only: dependencies, ordering, culling, merging, lifetimes, aliasing, queue assignment. Backend work stays in user code.
### Output contract
The library's product is a **compiled plan** (execution order, merged pass groups, culled passes, aliasing slot assignments, queue assignments, cross-queue sync points, and resource usage/transition info in API-neutral terms). The host consumes the plan and translates it to its own API. Keep the plan a plain, inspectable data structure so it can be dumped and tested without a GPU.
 
### Invariants
- Reordering, merging, culling, and aliasing must never change observable results. Honor all declared dependencies.
- Every optimization (reorder, merge, cull, alias, async compute) must be individually toggleable. With all optimizations off, the plan must be the declaration order with only required dependencies enforced.
- Deterministic: the same declaration yields the same plan. No iteration over pointer-keyed or unordered containers where order affects the result.
- TBDR behavior is driven by user-supplied capabilities/hints. The default path must be correct on immediate-mode renderers.
- The public API depends only on the C++ standard library.
## Rules
 
### Code style
- Prefer RAII, `std::span`, and handles/indices over raw pointers. No owning raw `new`.
- Resources and passes are referenced by handle (index + generation), never by pointer.
- Formatting is enforced by `loom_format`; do not hand-format against it.
### Performance and memory
The graph is compiled every frame, so treat compile as a hot path.
- **All memory goes through the user-supplied allocator hooks.** The library never calls `malloc`/`new` or uses the default `std::allocator` directly; every container and internal buffer must draw from a hook (see "Decisions").
- **Steady state** (after warm-up) means: zero calls to the persistent hook. The per-frame hook may be used freely, but its per-frame high-water mark must stabilize.
- No `std::function` for pass callbacks (see "Decisions").
- No exceptions or RTTI in library code. Error and failure handling follows "Decisions".
### Testing
- Tests must run headless with no graphics API. Test against the plan data structure, using a mock host where execution is needed.
- Every optimization needs a test that compares its plan against the unoptimized plan for equivalence of dependencies.
- Use counting allocator hooks in tests to verify that all allocations go through the hooks, that steady-state frames make no persistent-hook calls, and that the per-frame high-water mark is stable.
- Add a test with every behavior change.
### Commit/PR
Before committing, run:
```bash
cmake --build --preset lint --target loom_format
```
Then make sure the debug build and `loom_tests` pass.
 
## Repository layout (intended)
```
include/loom/   public headers (the only API surface)
src/            implementation; internal headers stay here
tests/          loom_tests
docs/           design notes, one file per major topic
```
Create directories as needed; keep public and internal headers separate.
 
## Decisions
Settled. Do not change or work around these without explicit user approval.
- **Pass callbacks:** templated `AddPass`; the callable is type-erased into storage drawn from the allocator hooks and owns its captures. Captures must be trivially destructible (enforced with `static_assert`), because arena reset does not run destructors.
- **Allocator hooks:** two separate hooks. A persistent one for storage that lives across frames, and a per-frame one for scratch that is reset every frame. The shape is `std::pmr`-compatible so internal containers can bind to them directly.
- **Assertions:** use a library macro `LOOM_ASSERT` that routes to a user-overridable handler, never bare `<cassert>`. Whether it is active in release builds is controlled by a build option.
- **Errors:** split by category. API misuse (invalid or stale handles, calling execute before compile) is a programmer error and asserts. Graph-level failures (cycles, unsatisfiable constraints) are returned as a status from compile.
## Open decisions
Do not silently pick an answer for these. Propose options and ask.
- **Graph model:** is the graph rebuilt every frame (immediate) or declared once and reused (retained)? This determines callback lifetime and which hook callable storage uses.
- **Threading model:** is compile single-threaded? Can execute callbacks run in parallel? Must the hooks be thread-safe?
- **Role of execute:** is the library's execute a convenience over the plan, with the host free to iterate the plan itself (e.g. for parallel recording), or the only way to run passes?
- **Barrier/state-transition scope:** does the plan expose transitions in an API-neutral form, or only dependencies and usage?
- **Public hook type:** `std::pmr::memory_resource*` directly, or a library-defined interface that wraps it? Consider console toolchains and engine STL policies.
- **Capabilities** the user passes in for TBDR and async compute decisions.
 