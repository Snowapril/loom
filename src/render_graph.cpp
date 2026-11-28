#include <algorithm>
#include <loom/render_graph.hpp>
#include <stdexcept>
#include <utility>

namespace loom {

ResourceHandle PassBuilder::createTexture(std::string name,
                                          const TextureDesc& desc) {
  return write(graph_.addResource(std::move(name), desc, false));
}

ResourceHandle PassBuilder::createBuffer(std::string name,
                                         const BufferDesc& desc) {
  return write(graph_.addResource(std::move(name), desc, false));
}

ResourceHandle PassBuilder::read(ResourceHandle resource) {
  graph_.checkResource(resource);
  graph_.passes_[pass_].reads.push_back(resource.index);
  return resource;
}

ResourceHandle PassBuilder::write(ResourceHandle resource) {
  graph_.checkResource(resource);
  graph_.passes_[pass_].writes.push_back(resource.index);
  return resource;
}

PassHandle RenderGraph::addPass(std::string name, const SetupFn& setup,
                                ExecuteFn execute) {
  const auto index = static_cast<std::uint32_t>(passes_.size());
  passes_.push_back(Pass{std::move(name), std::move(execute), {}, {}});
  compiled_ = false;
  if (setup) {
    PassBuilder builder(*this, index);
    setup(builder);
  }
  return PassHandle{index};
}

ResourceHandle RenderGraph::importResource(std::string name,
                                           ResourceDesc desc) {
  return addResource(std::move(name), desc, true);
}

void RenderGraph::markOutput(ResourceHandle resource) {
  checkResource(resource);
  outputs_.push_back(resource.index);
  compiled_ = false;
}

void RenderGraph::compile() {
  order_.clear();
  std::vector<bool> alive(passes_.size(), outputs_.empty());

  if (!outputs_.empty()) {
    // Reverse sweep: a pass is alive if it writes a resource still needed
    // downstream. A full overwrite satisfies the need; reads re-add it.
    std::vector<bool> needed(resources_.size(), false);
    for (auto const r : outputs_) {
      needed[r] = true;
    }

    for (std::size_t i = passes_.size(); i-- > 0;) {
      const Pass& pass = passes_[i];
      const bool contributes = std::ranges::any_of(
          pass.writes, [&](std::uint32_t r) { return needed[r]; });
      if (!contributes) {
        continue;
      }
      alive[i] = true;
      for (auto const r : pass.writes) {
        needed[r] = false;
      }
      for (auto const r : pass.reads) {
        needed[r] = true;
      }
    }
  }

  for (std::size_t i = 0; i < passes_.size(); ++i) {
    if (alive[i]) {
      order_.push_back(PassHandle{static_cast<std::uint32_t>(i)});
    }
  }
  compiled_ = true;
}

void RenderGraph::execute() const {
  if (!compiled_) {
    throw std::logic_error("loom::RenderGraph::execute called before compile");
  }
  for (PassHandle const handle : order_) {
    const Pass& pass = passes_[handle.index];
    if (pass.execute) {
      pass.execute();
    }
  }
}

void RenderGraph::reset() {
  passes_.clear();
  resources_.clear();
  outputs_.clear();
  order_.clear();
  compiled_ = false;
}

const ResourceInfo& RenderGraph::resource(ResourceHandle handle) const {
  checkResource(handle);
  return resources_[handle.index];
}

const std::string& RenderGraph::passName(PassHandle handle) const {
  if (handle.index >= passes_.size()) {
    throw std::out_of_range("loom: invalid pass handle");
  }
  return passes_[handle.index].name;
}

ResourceHandle RenderGraph::addResource(std::string name, ResourceDesc desc,
                                        bool imported) {
  const auto index = static_cast<std::uint32_t>(resources_.size());
  resources_.push_back(ResourceInfo{std::move(name), desc, imported});
  compiled_ = false;
  return ResourceHandle{index};
}

void RenderGraph::checkResource(ResourceHandle handle) const {
  if (handle.index >= resources_.size()) {
    throw std::out_of_range("loom: invalid resource handle");
  }
}

}  // namespace loom
