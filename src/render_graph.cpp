#include <algorithm>
#include <loom/render_graph.hpp>
#include <stdexcept>
#include <utility>

namespace loom {

ResourceHandle PassBuilder::CreateTexture(std::string name,
                                          const TextureDesc& desc) {
  return Write(_graph->AddResource(std::move(name), desc, false));
}

ResourceHandle PassBuilder::CreateBuffer(std::string name,
                                         const BufferDesc& desc) {
  return Write(_graph->AddResource(std::move(name), desc, false));
}

ResourceHandle PassBuilder::Read(ResourceHandle resource) {
  _graph->CheckResource(resource);
  _graph->_passes.at(_pass).reads.push_back(resource.index);
  return resource;
}

ResourceHandle PassBuilder::Write(ResourceHandle resource) {
  _graph->CheckResource(resource);
  _graph->_passes.at(_pass).writes.push_back(resource.index);
  return resource;
}

PassHandle RenderGraph::AddPass(std::string name, const SetupFn& setup,
                                ExecuteFn execute) {
  const auto index = static_cast<std::uint32_t>(_passes.size());
  _passes.push_back(Pass{
      .name = std::move(name),
      .execute = std::move(execute),
      .reads = {},
      .writes = {},
  });
  _compiled = false;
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
  _outputs.push_back(resource.index);
  _compiled = false;
}

void RenderGraph::Compile() {
  _order.clear();
  std::vector<bool> alive(_passes.size(), _outputs.empty());

  if (!_outputs.empty()) {
    // Reverse sweep: a pass is alive if it writes a resource still needed
    // downstream. A full overwrite satisfies the need; reads re-add it.
    std::vector<bool> needed(_resources.size(), false);
    for (auto const r : _outputs) {
      needed.at(r) = true;
    }

    for (std::size_t i = _passes.size(); i-- > 0;) {
      const Pass& pass = _passes.at(i);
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

  for (std::size_t i = 0; i < _passes.size(); ++i) {
    if (alive.at(i)) {
      _order.push_back(PassHandle{static_cast<std::uint32_t>(i)});
    }
  }
  _compiled = true;
}

void RenderGraph::Execute() const {
  if (!_compiled) {
    throw std::logic_error("loom::RenderGraph::Execute called before Compile");
  }
  for (PassHandle const handle : _order) {
    const Pass& pass = _passes.at(handle.index);
    if (pass.execute) {
      pass.execute();
    }
  }
}

void RenderGraph::Reset() {
  _passes.clear();
  _resources.clear();
  _outputs.clear();
  _order.clear();
  _compiled = false;
}

const ResourceInfo& RenderGraph::Resource(ResourceHandle handle) const {
  return _resources.at(handle.index);
}

const std::string& RenderGraph::PassName(PassHandle handle) const {
  return _passes.at(handle.index).name;
}

ResourceHandle RenderGraph::AddResource(std::string name, ResourceDesc desc,
                                        bool imported) {
  const auto index = static_cast<std::uint32_t>(_resources.size());
  _resources.push_back(ResourceInfo{
      .name = std::move(name),
      .desc = desc,
      .imported = imported,
  });
  _compiled = false;
  return ResourceHandle{index};
}

void RenderGraph::CheckResource(ResourceHandle handle) const {
  if (handle.index >= _resources.size()) {
    throw std::out_of_range("loom: invalid resource handle");
  }
}

}  // namespace loom
