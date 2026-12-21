#include "graph.h"

#include <stdexcept>

namespace BTopo {

CompressedGraph CompressedGraph::fromEdges(
    int n, const std::vector<std::pair<int, int>>& edges) {
    (void)n;
    (void)edges;
    throw std::runtime_error("TODO(成员A): CompressedGraph::fromEdges 尚未实现");
}

} // namespace BTopo
