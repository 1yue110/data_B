#pragma once
// 拓扑排序 —— 技术主力成员 A 负责。
//
// 本题要求基于紧缩邻接表，使用 STL 的栈完成拓扑排序。

#include "graph.h"

#include <vector>

namespace BTopo {

struct TopoResult {
    bool success = false;       // 图无环时为 true
    std::vector<int> order;     // 成功时包含全部 n 个顶点
};

// 使用 std::stack<int> 保存当前入度为 0 的顶点。
// 成功：success = true，order 为合法拓扑序列（可含多种合法顺序）。
// 有向图存在环：success = false。
TopoResult topologicalSort(const CompressedGraph& graph);

} // namespace BTopo
