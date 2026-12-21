#include "io.h"

#include <stdexcept>

namespace BTopo {

GraphInput readConsoleGraph() {
    throw std::runtime_error("TODO(成员A): readConsoleGraph 尚未实现");
}

GraphInput readFileGraph(const std::string& path) {
    (void)path;
    throw std::runtime_error("TODO(成员A): readFileGraph 尚未实现");
}

GraphInput randomGraph(int n, int m, bool acyclic) {
    (void)n;
    (void)m;
    (void)acyclic;
    throw std::runtime_error("TODO(成员A): randomGraph 尚未实现");
}

bool writeDot(const CompressedGraph& graph, const std::string& path) {
    (void)graph;
    (void)path;
    throw std::runtime_error("TODO(成员A，选做): writeDot 尚未实现");
}

} // namespace BTopo
