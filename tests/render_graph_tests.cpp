#include <doctest/doctest.h>

#include <loom/render_graph.hpp>
#include <stdexcept>
#include <string>
#include <vector>

using loom::PassBuilder;
using loom::RenderGraph;
using loom::ResourceHandle;

namespace {

std::vector<std::string> OrderNames(const RenderGraph& graph) {
  std::vector<std::string> names;
  for (auto const p : graph.ExecutionOrder()) {
    names.push_back(graph.PassName(p));
  }
  return names;
}

}  // namespace

TEST_CASE("passes not contributing to an output are culled") {
  RenderGraph graph;
  auto backbuffer = graph.ImportResource(
      "backbuffer", loom::TextureDesc{.width = 1920, .height = 1080});
  ResourceHandle gbuffer;
  ResourceHandle unused;

  graph.AddPass("gbuffer",
                [&](PassBuilder& b) {
                  gbuffer = b.CreateTexture("gbuffer",
                                            {.width = 1920, .height = 1080});
                },
                {});
  graph.AddPass("debug",
                [&](PassBuilder& b) {
                  unused =
                      b.CreateTexture("debug", {.width = 64, .height = 64});
                },
                {});
  graph.AddPass("lighting",
                [&](PassBuilder& b) {
                  b.Read(gbuffer);
                  b.Write(backbuffer);
                },
                {});
  graph.MarkOutput(backbuffer);
  graph.Compile();

  CHECK(OrderNames(graph) == std::vector<std::string>{"gbuffer", "lighting"});
}

TEST_CASE(
    "a full overwrite hides earlier writers; read-modify-write keeps them") {
  RenderGraph graph;
  auto target = graph.ImportResource("target", loom::TextureDesc{});

  graph.AddPass("first", [&](PassBuilder& b) { b.Write(target); }, {});
  graph.AddPass("overwrite", [&](PassBuilder& b) { b.Write(target); }, {});
  graph.AddPass("blend",
                [&](PassBuilder& b) {
                  b.Read(target);
                  b.Write(target);
                },
                {});
  graph.MarkOutput(target);
  graph.Compile();

  CHECK(OrderNames(graph) == std::vector<std::string>{"overwrite", "blend"});
}

TEST_CASE(
    "without outputs nothing is culled and execute follows registration "
    "order") {
  RenderGraph graph;
  std::vector<int> calls;
  graph.AddPass("a", {}, [&] { calls.push_back(0); });
  graph.AddPass("b", {}, [&] { calls.push_back(1); });
  graph.Compile();
  graph.Execute();

  CHECK(calls == std::vector<int>{0, 1});
}

TEST_CASE("execute before compile and invalid handles are rejected") {
  RenderGraph graph;
  graph.AddPass("a", {}, {});
  CHECK_THROWS_AS(graph.Execute(), std::logic_error);
  CHECK_THROWS_AS(graph.MarkOutput(ResourceHandle{}), std::out_of_range);

  graph.Compile();
  graph.AddPass("b", {}, {});
  CHECK_THROWS_AS(graph.Execute(), std::logic_error);
}
