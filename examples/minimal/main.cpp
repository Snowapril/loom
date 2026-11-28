// Minimal loom usage. A real backend would capture its command list/encoder in
// the execute lambdas and map ResourceHandles to API objects via graph.resource().
#include <loom/loom.hpp>

#include <cstdio>

int main() {
    loom::RenderGraph graph;
    auto backbuffer = graph.importResource("backbuffer", loom::TextureDesc{1280, 720});
    loom::ResourceHandle depth;

    graph.addPass("depth_prepass",
        [&](loom::PassBuilder& b) { depth = b.createTexture("depth", {1280, 720}); },
        [] { std::puts("  record depth prepass"); });

    graph.addPass("unused_debug",
        [&](loom::PassBuilder& b) { b.createBuffer("debug_lines", {4096}); },
        [] { std::puts("  record debug (should be culled)"); });

    graph.addPass("forward",
        [&](loom::PassBuilder& b) { b.read(depth); b.write(backbuffer); },
        [] { std::puts("  record forward"); });

    graph.markOutput(backbuffer);
    graph.compile();

    std::printf("loom %d.%d.%d: %zu passes, %zu executed\n",
        loom::kVersionMajor, loom::kVersionMinor, loom::kVersionPatch,
        graph.passCount(), graph.executionOrder().size());
    graph.execute();
}
