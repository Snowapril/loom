#ifndef LOOM_RENDER_GRAPH_HPP_
#define LOOM_RENDER_GRAPH_HPP_

/// @file render_graph.hpp
/// @brief Backend-agnostic render graph: passes declare resource reads/writes,
///        the graph culls unused passes and produces an execution order.
///
/// loom never touches a graphics API. Resources are virtual handles plus a
/// description; your renderer maps them to real API objects, and pass execute
/// callbacks capture whatever command-recording context your backend uses.

#include <cstdint>
#include <functional>
#include <span>
#include <string>
#include <variant>
#include <vector>

namespace loom {

/// Opaque handle to a virtual resource owned by a RenderGraph.
struct ResourceHandle {
  static constexpr std::uint32_t kInvalid = ~0U;
  std::uint32_t index = kInvalid;

  [[nodiscard]] constexpr bool Valid() const noexcept {
    return index != kInvalid;
  }
  friend constexpr bool operator==(ResourceHandle,
                                   ResourceHandle) noexcept = default;
};

/// Opaque handle to a pass registered in a RenderGraph.
struct PassHandle {
  static constexpr std::uint32_t kInvalid = ~0U;
  std::uint32_t index = kInvalid;

  [[nodiscard]] constexpr bool Valid() const noexcept {
    return index != kInvalid;
  }
  friend constexpr bool operator==(PassHandle, PassHandle) noexcept = default;
};

/// Texture description. `format` is backend-defined (e.g. a VkFormat /
/// DXGI_FORMAT value).
struct TextureDesc {
  std::uint32_t width = 1;
  std::uint32_t height = 1;
  std::uint32_t depth = 1;
  std::uint32_t mip_levels = 1;
  std::uint32_t array_layers = 1;
  std::uint32_t format = 0;
};

/// Buffer description.
struct BufferDesc {
  std::uint64_t size = 0;
};

/// Either a texture or a buffer description.
using ResourceDesc = std::variant<TextureDesc, BufferDesc>;

/// Resource metadata visible to backends.
struct ResourceInfo {
  std::string name;
  ResourceDesc desc;
  bool imported = false;  ///< Owned outside the graph (e.g. swapchain image).
};

class RenderGraph;

/// Passed to a pass's setup callback to declare its resource usage.
class PassBuilder {
 public:
  /// Creates a transient texture written by this pass.
  ResourceHandle CreateTexture(std::string name, const TextureDesc& desc);
  /// Creates a transient buffer written by this pass.
  ResourceHandle CreateBuffer(std::string name, const BufferDesc& desc);
  /// Declares that this pass reads @p resource.
  ResourceHandle Read(ResourceHandle resource);
  /// Declares that this pass writes @p resource.
  ResourceHandle Write(ResourceHandle resource);

 private:
  friend class RenderGraph;
  PassBuilder(RenderGraph& graph, std::uint32_t pass) noexcept
      : _graph(&graph), _pass(pass) {}

  RenderGraph* _graph;
  std::uint32_t _pass;
};

/// A frame's render graph. Build, Compile(), Execute(), then Reset() or
/// discard.
class RenderGraph {
 public:
  using SetupFn = std::function<void(PassBuilder&)>;
  using ExecuteFn = std::function<void()>;

  /// Registers a pass. @p setup runs immediately; @p execute runs in Execute().
  /// Passes are ordered by registration: a read depends on the latest prior
  /// write. This cannot invert dependencies: setup runs immediately and
  /// transient handles only come from a producer's CreateTexture/CreateBuffer,
  /// so every consumer is necessarily registered after its producer.
  PassHandle AddPass(std::string name, const SetupFn& setup, ExecuteFn execute);

  /// Registers an externally owned resource (e.g. swapchain backbuffer).
  ResourceHandle ImportResource(std::string name, ResourceDesc desc);

  /// Marks a resource as a graph output; passes not contributing to any
  /// output are culled. If no output is marked, nothing is culled.
  void MarkOutput(ResourceHandle resource);

  /// Culls unused passes and computes the execution order.
  void Compile();

  /// Runs execute callbacks of surviving passes in order. Requires Compile().
  void Execute() const;

  /// Clears all passes and resources for reuse next frame.
  void Reset();

  [[nodiscard]] std::span<const PassHandle> ExecutionOrder() const noexcept {
    return _order;
  }
  [[nodiscard]] const ResourceInfo& Resource(ResourceHandle handle) const;
  [[nodiscard]] const std::string& PassName(PassHandle handle) const;
  [[nodiscard]] std::size_t PassCount() const noexcept {
    return _passes.size();
  }
  [[nodiscard]] std::size_t ResourceCount() const noexcept {
    return _resources.size();
  }

 private:
  friend class PassBuilder;

  struct Pass {
    std::string name;
    ExecuteFn execute;
    std::vector<std::uint32_t> reads;
    std::vector<std::uint32_t> writes;
  };

  ResourceHandle AddResource(std::string name, ResourceDesc desc,
                             bool imported);
  void CheckResource(ResourceHandle handle) const;

  std::vector<Pass> _passes;
  std::vector<ResourceInfo> _resources;
  std::vector<std::uint32_t> _outputs;
  std::vector<PassHandle> _order;
  bool _compiled = false;
};

}  // namespace loom

#endif  // LOOM_RENDER_GRAPH_HPP_
