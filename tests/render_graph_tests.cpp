#include <doctest/doctest.h>

#include <loom/render_graph.hpp>
#include <stdexcept>
#include <string>
#include <vector>

using loom::PassBuilder;
using loom::RenderGraph;
using loom::ResourceHandle;

namespace {

std::vector<std::string> orderNames(const RenderGraph& graph) {
  std::vector<std::string> names;
  for (auto const p : graph.executionOrder()) {
    names.push_back(graph.passName(p));
  }
  return names;
}

}  // namespace

TEST_CASE("passes not contributing to an output are culled") {
  RenderGraph graph;
  auto backbuffer =
      graph.importResource("backbuffer", loom::TextureDesc{1920, 1080});
  ResourceHandle gbuffer;
  ResourceHandle unused;

  graph.addPass("gbuffer",
                [&](PassBuilder& b) {
                  gbuffer = b.createTexture("gbuffer", {1920, 1080});
                },
                {});
  graph.addPass(
      "debug",
      [&](PassBuilder& b) { unused = b.createTexture("debug", {64, 64}); }, {});
  graph.addPass("lighting",
                [&](PassBuilder& b) {
                  b.read(gbuffer);
                  b.write(backbuffer);
                },
                {});
  graph.markOutput(backbuffer);
  graph.compile();

  CHECK(orderNames(graph) == std::vector<std::string>{"gbuffer", "lighting"});
}

TEST_CASE(
    "a full overwrite hides earlier writers; read-modify-write keeps them") {
  RenderGraph graph;
  auto target = graph.importResource("target", loom::TextureDesc{});

  graph.addPass("first", [&](PassBuilder& b) { b.write(target); }, {});
  graph.addPass("overwrite", [&](PassBuilder& b) { b.write(target); }, {});
  graph.addPass("blend",
                [&](PassBuilder& b) {
                  b.read(target);
                  b.write(target);
                },
                {});
  graph.markOutput(target);
  graph.compile();

  CHECK(orderNames(graph) == std::vector<std::string>{"overwrite", "blend"});
}

TEST_CASE(
    "without outputs nothing is culled and execute follows registration "
    "order") {
  RenderGraph graph;
  std::vector<int> calls;
  graph.addPass("a", {}, [&] { calls.push_back(0); });
  graph.addPass("b", {}, [&] { calls.push_back(1); });
  graph.compile();
  graph.execute();

  CHECK(calls == std::vector<int>{0, 1});
}

TEST_CASE("execute before compile and invalid handles are rejected") {
  RenderGraph graph;
  graph.addPass("a", {}, {});
  CHECK_THROWS_AS(graph.execute(), std::logic_error);
  CHECK_THROWS_AS(graph.markOutput(ResourceHandle{}), std::out_of_range);

  graph.compile();
  graph.addPass("b", {}, {});
  CHECK_THROWS_AS(graph.execute(), std::logic_error);
}
