# Architecture {#architecture}

loom is a render graph with **no graphics API dependency**.

1. **Setup** — `RenderGraph::AddPass` runs the pass's setup callback, which
   declares resource creation, reads and writes via `PassBuilder`.
2. **Compile** — `RenderGraph::Compile` culls passes that do not contribute to
   any resource passed to `MarkOutput`, and fixes the execution order
   (registration order; a read depends on the latest prior write).
3. **Execute** — `RenderGraph::Execute` invokes surviving passes' execute
   callbacks. Your backend captures its command recording context in them and
   maps `ResourceHandle`s to real API objects via `RenderGraph::Resource`.
