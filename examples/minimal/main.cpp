// Minimal loom usage. A real backend would capture its command list/encoder in
// the execute lambdas and map ResourceHandles to API objects via
// graph.resource().
#include <cstdio>
#include <cstdlib>
#include <exception>
#include <iostream>
#include <loom/loom.hpp>

namespace {

void Run() {
  loom::RenderGraph graph;
  auto backbuffer = graph.ImportResource(
      "backbuffer", loom::TextureDesc{.width = 1280, .height = 720});
  loom::ResourceHandle depth;

  graph.AddPass(
      "depth_prepass",
      [&](loom::PassBuilder& b) {
        depth = b.CreateTexture("depth", {.width = 1280, .height = 720});
      },
      [] { std::puts("  record depth prepass"); });

  graph.AddPass(
      "unused_debug",
      [&](loom::PassBuilder& b) { b.CreateBuffer("debug_lines", {4096}); },
      [] { std::puts("  record debug (should be culled)"); });

  graph.AddPass(
      "forward",
      [&](loom::PassBuilder& b) {
        b.Read(depth);
        b.Write(backbuffer);
      },
      [] { std::puts("  record forward"); });

  graph.MarkOutput(backbuffer);
  graph.Compile();

  std::cout << "loom " << loom::kVersionMajor << '.' << loom::kVersionMinor
            << '.' << loom::kVersionPatch << ": " << graph.PassCount()
            << " passes, " << graph.ExecutionOrder().size() << " executed\n";
  graph.Execute();
}

}  // namespace

int main() {
  try {
    Run();
  } catch (const std::exception& e) {
    std::fputs(e.what(), stderr);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
