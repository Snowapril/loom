#pragma once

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
    static constexpr std::uint32_t kInvalid = ~0u;
    std::uint32_t index = kInvalid;

    [[nodiscard]] constexpr bool valid() const noexcept { return index != kInvalid; }
    friend constexpr bool operator==(ResourceHandle, ResourceHandle) noexcept = default;
};

/// Opaque handle to a pass registered in a RenderGraph.
struct PassHandle {
    static constexpr std::uint32_t kInvalid = ~0u;
    std::uint32_t index = kInvalid;

    [[nodiscard]] constexpr bool valid() const noexcept { return index != kInvalid; }
    friend constexpr bool operator==(PassHandle, PassHandle) noexcept = default;
};

/// Texture description. `format` is backend-defined (e.g. a VkFormat / DXGI_FORMAT value).
struct TextureDesc {
    std::uint32_t width = 1;
    std::uint32_t height = 1;
    std::uint32_t depth = 1;
    std::uint32_t mipLevels = 1;
    std::uint32_t arrayLayers = 1;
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
    bool imported = false; ///< Owned outside the graph (e.g. swapchain image).
};

class RenderGraph;

/// Passed to a pass's setup callback to declare its resource usage.
class PassBuilder {
public:
    /// Creates a transient texture written by this pass.
    ResourceHandle createTexture(std::string name, const TextureDesc& desc);
    /// Creates a transient buffer written by this pass.
    ResourceHandle createBuffer(std::string name, const BufferDesc& desc);
    /// Declares that this pass reads @p resource.
    ResourceHandle read(ResourceHandle resource);
    /// Declares that this pass writes @p resource.
    ResourceHandle write(ResourceHandle resource);

private:
    friend class RenderGraph;
    PassBuilder(RenderGraph& graph, std::uint32_t pass) noexcept : graph_(graph), pass_(pass) {}

    RenderGraph& graph_;
    std::uint32_t pass_;
};

/// A frame's render graph. Build, compile, execute, then reset() or discard.
class RenderGraph {
public:
    using SetupFn = std::function<void(PassBuilder&)>;
    using ExecuteFn = std::function<void()>;

    /// Registers a pass. @p setup runs immediately; @p execute runs in execute().
    /// Passes are ordered by registration: a read depends on the latest prior write.
    /// This cannot invert dependencies: setup runs immediately and transient handles
    /// only come from a producer's createTexture/createBuffer, so every consumer is
    /// necessarily registered after its producer.
    PassHandle addPass(std::string name, const SetupFn& setup, ExecuteFn execute);

    /// Registers an externally owned resource (e.g. swapchain backbuffer).
    ResourceHandle importResource(std::string name, ResourceDesc desc);

    /// Marks a resource as a graph output; passes not contributing to any
    /// output are culled. If no output is marked, nothing is culled.
    void markOutput(ResourceHandle resource);

    /// Culls unused passes and computes the execution order.
    void compile();

    /// Runs execute callbacks of surviving passes in order. Requires compile().
    void execute() const;

    /// Clears all passes and resources for reuse next frame.
    void reset();

    [[nodiscard]] std::span<const PassHandle> executionOrder() const noexcept { return order_; }
    [[nodiscard]] const ResourceInfo& resource(ResourceHandle handle) const;
    [[nodiscard]] const std::string& passName(PassHandle handle) const;
    [[nodiscard]] std::size_t passCount() const noexcept { return passes_.size(); }
    [[nodiscard]] std::size_t resourceCount() const noexcept { return resources_.size(); }

private:
    friend class PassBuilder;

    struct Pass {
        std::string name;
        ExecuteFn execute;
        std::vector<std::uint32_t> reads;
        std::vector<std::uint32_t> writes;
    };

    ResourceHandle addResource(std::string name, ResourceDesc desc, bool imported);
    void checkResource(ResourceHandle handle) const;

    std::vector<Pass> passes_;
    std::vector<ResourceInfo> resources_;
    std::vector<std::uint32_t> outputs_;
    std::vector<PassHandle> order_;
    bool compiled_ = false;
};

} // namespace loom
