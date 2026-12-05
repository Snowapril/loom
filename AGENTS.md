# AGENTS.md
 
`loom` is an API-agnostic render graph library (C++20, namespace `loom`).
It plans a frame (dependencies, ordering, culling, merging, lifetimes, queue assignment) and hands the plan back to the host renderer. The host records commands and owns every API object.
 
**Project status: design phase. Nothing is implemented yet.** Do not assume any module, type, or file below exists until it is in the tree. When a task touches an area not covered by "Decisions", propose a design and ask before building on it.
 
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
| Pass management | Declare passes as a name, an access list, and an execute callback; execute them in plan order. |
| Dependency analysis | Derive pass dependencies from the resources each pass reads and writes. |
| Dead pass elimination | Cull passes that do not contribute to an output resource and are not marked `sideEffect`. |
| Pass reordering | Reorder to improve performance or reduce memory footprint, guided by user hints. |
| Pass merging | Merge passes the user hints as mergeable. Decides *which* passes merge; the host realizes the merge. |
| TBDR awareness | Reordering and merging honor user TBDR hints, so the host can use memoryless render targets and tile shaders. |
| Lifetimes | Report each resource's lifetime (first/last use in plan order) so the host can decide aliasing. |
| Async compute | Assign passes to user-declared queues and emit cross-queue sync points. |
 
### Non-goals
- Recording commands, creating API objects, or wrapping backend types.
- Allocating, owning, or aliasing physical GPU memory. The library outputs lifetimes; the host decides aliasing and allocates.
- Shader, pipeline, or descriptor management
- Any resource creation calls, resource barrier instructions. 
- Any dependency on a specific graphics API, platform, driver, or GPU vendor.
## Architecture
 
### Principles
- **API agnostic.** Never assume a specific graphics API, platform, driver, or GPU architecture. Expose generic interfaces and options that adapt to any renderer.
- **Concise declaration.** A pass is a name, a span of resource accesses, and an execute callback. A resource is a name that maps to a stable handle; loom keeps no texture/buffer description. No mandatory per-pass classes, no long builder chains, no boilerplate.
- **Thin layer.** Graph bookkeeping only: dependencies, ordering, culling, merging, lifetimes, queue assignment. Backend work stays in user code.
### Output contract
The library's product is a **compiled plan** (execution order, merged pass groups, culled passes, per-resource lifetimes, queue assignments, cross-queue sync points, and per-pass resource accesses with the user's opaque usage bits). The host consumes the plan and translates it to its own API. Keep the plan a plain, inspectable data structure so it can be dumped and tested without a GPU.
 
### Invariants
- Reordering, merging, and culling must never change observable results. Honor all declared dependencies.
- Every optimization (reorder, merge, cull, async compute) must be individually toggleable. With all optimizations off, the plan must be the declaration order with only required dependencies enforced.
- Deterministic: the same declaration yields the same plan. No iteration over pointer-keyed or unordered containers where order affects the result.
- TBDR behavior is driven by user-supplied capabilities/hints. The default path must be correct on immediate-mode renderers.
- The public API depends only on the C++ standard library.
## Rules
 
### Code style
- Prefer RAII, `std::span`, and handles/indices over raw pointers. No owning raw `new`.
- Resources and passes are referenced by handle (index + generation), never by pointer. Resource handles are stable across frames for the same name.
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
include/loom/          public headers (the only API surface)
include/loom/detail/   implementation headers (not API)
tests/                 loom_tests
docs/                  design notes, one file per major topic
```
The library is header-only (`loom` stays an INTERFACE target). Create directories as needed; keep public and `detail/` headers separate.
 
## Decisions
Settled. Do not change or work around these without explicit user approval.
- **Pass declaration:** templated `addPass(name, accesses, execute, hints)`. `accesses` is a span of `{resource, read|write, opaque user usage bits}`; there is no setUp or endPass callback. `addPass` copies the name and the access span into loom-owned storage, so callers may pass temporaries. The execute callable is type-erased into storage drawn from the allocator hooks and owns its captures. Captures must be trivially destructible (enforced with `static_assert`), because arena reset does not run destructors. The execute callback receives a context exposing the whole compiled graph (all passes, resources, accesses, lifetimes), so the host can derive barriers and aliasing.
- **Execution:** both paths are supported. `execute()` invokes callbacks of surviving passes in plan order. Alternatively the host walks the public plan and calls `executePass(passHandle)` itself. Within a queue, passes must run in plan order; across queues, the host must honor the plan's sync points. Calling a culled pass, or one out of order, asserts. A merged group still runs each member's callback individually, in group order; the host realizes the merge around them (e.g. one render pass spanning the group).
- **Resources:** `createResource(name)` / `importResource(name)` return a handle. loom copies the name into persistent storage and looks it up by hash; re-declaring the same name in a later frame returns the same handle. A hash match with a different name is resolved by full-name comparison, never treated as the same resource. Imported resources are culling roots and persist until released. Releasing a resource bumps its slot's generation, so existing handles become stale and assert on use; re-creating the same name afterwards returns a handle with the new generation. No `TextureDesc`/`BufferDesc`; loom tracks whole resources only (no mip/layer/byte ranges). Users who need finer tracking split a resource into separate handles.
- **Usage bits:** opaque to loom. Dependencies come from read/write only; the bits are passed through to the plan for the host.
- **Culling roots:** output/imported resources plus passes flagged `sideEffect`.
- **Merging and TBDR:** happen only where the user hints them per pass. loom infers no attachment or compatibility semantics.
- **Queues:** N user-declared queues with capability bits (graphics/compute/transfer). Each pass declares its required capability.
- **Reorder hints:** hard edges (`after(pass)`), a soft per-pass priority int, and a global strategy (minimize memory / maximize overlap).
- **Threading:** one graph is single-threaded; separate graphs may be used concurrently. No internal threads.
- **Allocator hooks:** two `std::pmr::memory_resource*`. A persistent one for storage that lives across frames, and a per-frame one for scratch. The host resets the per-frame resource after the frame; loom never calls `release()` on either. Internal containers bind to them directly.
- **Assertions:** use a library macro `LOOM_ASSERT` that routes to a user-overridable handler, never bare `<cassert>`. Whether it is active in release builds is controlled by a build option.
- **Errors:** split by category. API misuse (invalid or stale handles, calling execute before compile) is a programmer error and asserts. Graph-level failures (cycles, unsatisfiable constraints) are returned as a status from compile.
- **Logging:** the library has no logging or console output. The host may wrap the allocator hooks to log allocations, and may wrap the assertion handler to log failures.
- **Resource barriers and aliasing:** loom only reports each resource's accesses and lifetime across the plan. The host builds barriers and decides aliasing between compile and execute.
- **Capabilities**: TBDR and async compute decisions are driven by user-supplied capabilities. The library does not query the GPU or driver for capabilities.
- **Graph model:** the graph is rebuilt every frame. A user-supplied pass key lets loom reuse cached analysis when the set of keys and their access signatures match the previous frame. Dependency analysis uses the resources each pass reads and writes. Users can add hard constraints and hints to guide reordering, merging, and async compute.