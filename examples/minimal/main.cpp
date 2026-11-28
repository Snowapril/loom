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
  auto backbuffer =
      graph.importResource("backbuffer", loom::TextureDesc{1280, 720});
  loom::ResourceHandle depth;

  graph.addPass(
      "depth_prepass",
      [&](loom::PassBuilder& b) {
        depth = b.createTexture("depth", {1280, 720});
      },
      [] { std::puts("  record depth prepass"); });

  graph.addPass(
      "unused_debug",
      [&](loom::PassBuilder& b) { b.createBuffer("debug_lines", {4096}); },
      [] { std::puts("  record debug (should be culled)"); });

  graph.addPass(
      "forward",
      [&](loom::PassBuilder& b) {
        b.read(depth);
        b.write(backbuffer);
      },
      [] { std::puts("  record forward"); });

  graph.markOutput(backbuffer);
  graph.compile();

  std::cout << "loom " << loom::kVersionMajor << '.' << loom::kVersionMinor
            << '.' << loom::kVersionPatch << ": " << graph.passCount()
            << " passes, " << graph.executionOrder().size() << " executed\n";
  graph.execute();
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
