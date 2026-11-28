#include <algorithm>
#include <loom/render_graph.hpp>
#include <stdexcept>
#include <utility>

namespace loom {

ResourceHandle PassBuilder::CreateTexture(std::string name,
                                          const TextureDesc& desc) {
  return Write(graph_->AddResource(std::move(name), desc, false));
}

ResourceHandle PassBuilder::CreateBuffer(std::string name,
                                         const BufferDesc& desc) {
  return Write(graph_->AddResource(std::move(name), desc, false));
}

ResourceHandle PassBuilder::Read(ResourceHandle resource) {
  graph_->CheckResource(resource);
  graph_->passes_.at(pass_).reads.push_back(resource.index);
  return resource;
}

ResourceHandle PassBuilder::Write(ResourceHandle resource) {
  graph_->CheckResource(resource);
  graph_->passes_.at(pass_).writes.push_back(resource.index);
  return resource;
}

PassHandle RenderGraph::AddPass(std::string name, const SetupFn& setup,
                                ExecuteFn execute) {
  const auto index = static_cast<std::uint32_t>(passes_.size());
  passes_.push_back(Pass{
      .name = std::move(name),
      .execute = std::move(execute),
      .reads = {},
      .writes = {},
  });
  compiled_ = false;
  if (setup) {
    PassBuilder builder(*this, index);
    setup(builder);
  }
  return PassHandle{index};
}

ResourceHandle RenderGraph::ImportResource(std::string name,
                                           ResourceDesc desc) {
  return AddResource(std::move(name), desc, true);
}

void RenderGraph::MarkOutput(ResourceHandle resource) {
  CheckResource(resource);
  outputs_.push_back(resource.index);
  compiled_ = false;
}

void RenderGraph::Compile() {
  order_.clear();
  std::vector<bool> alive(passes_.size(), outputs_.empty());

  if (!outputs_.empty()) {
    // Reverse sweep: a pass is alive if it writes a resource still needed
    // downstream. A full overwrite satisfies the need; reads re-add it.
    std::vector<bool> needed(resources_.size(), false);
    for (auto const r : outputs_) {
      needed.at(r) = true;
    }

    for (std::size_t i = passes_.size(); i-- > 0;) {
      const Pass& pass = passes_.at(i);
      const bool contributes = std::ranges::any_of(
          pass.writes, [&](std::uint32_t r) { return needed.at(r); });
      if (!contributes) {
        continue;
      }
      alive.at(i) = true;
      for (auto const r : pass.writes) {
        needed.at(r) = false;
      }
      for (auto const r : pass.reads) {
        needed.at(r) = true;
      }
    }
  }

  for (std::size_t i = 0; i < passes_.size(); ++i) {
    if (alive.at(i)) {
      order_.push_back(PassHandle{static_cast<std::uint32_t>(i)});
    }
  }
  compiled_ = true;
}

void RenderGraph::Execute() const {
  if (!compiled_) {
    throw std::logic_error("loom::RenderGraph::Execute called before Compile");
  }
  for (PassHandle const handle : order_) {
    const Pass& pass = passes_.at(handle.index);
    if (pass.execute) {
      pass.execute();
    }
  }
}

void RenderGraph::Reset() {
  passes_.clear();
  resources_.clear();
  outputs_.clear();
  order_.clear();
  compiled_ = false;
}

const ResourceInfo& RenderGraph::Resource(ResourceHandle handle) const {
  return resources_.at(handle.index);
}

const std::string& RenderGraph::PassName(PassHandle handle) const {
  return passes_.at(handle.index).name;
}

ResourceHandle RenderGraph::AddResource(std::string name, ResourceDesc desc,
                                        bool imported) {
  const auto index = static_cast<std::uint32_t>(resources_.size());
  resources_.push_back(ResourceInfo{
      .name = std::move(name),
      .desc = desc,
      .imported = imported,
  });
  compiled_ = false;
  return ResourceHandle{index};
}

void RenderGraph::CheckResource(ResourceHandle handle) const {
  if (handle.index >= resources_.size()) {
    throw std::out_of_range("loom: invalid resource handle");
  }
}

}  // namespace loom
