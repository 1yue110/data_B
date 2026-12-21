#pragma once
// 输入输出、随机图与可视化辅助：
//   - 读取/随机/DOT 由成员 A 在 io.cpp 实现；
//   - printGraph/printResult 由基础薄弱成员 C 在 display.cpp 实现。
//
// 文本输入格式：
//   第一行 n m
//   接下来 m 行 u v（u -> v，顶点编号 0..n-1）

#include "graph.h"
#include "topo.h"

#include <string>
#include <utility>
#include <vector>

namespace BTopo {

struct GraphInput {
    int n = 0;
    std::vector<std::pair<int, int>> edges;
};

// 从控制台读取 n m 以及 m 条边。
GraphInput readConsoleGraph();

// 从文件读取图；文件打不开或格式非法抛 std::runtime_error。
GraphInput readFileGraph(const std::string& path);

// 生成随机图。
// acyclic == true 时必须保证生成的图无环；
// acyclic == false 时允许出现环。
GraphInput randomGraph(int n, int m, bool acyclic);

// 打印图的 list、h 和各顶点邻接表。
// 输出样例（由成员 A 在第 0 天补充确认）：
//   n = ..., m = ...
//   list = [1, 2, ...]
//   h = [0, 2, ...]
//   顶点 0: ...
void printGraph(const CompressedGraph& graph);

// 打印拓扑排序结果；有环时打印“图中存在环，不存在拓扑序列”。
// 成功时输出拓扑序列，例如：拓扑序列: 0 1 2 3
void printResult(const TopoResult& result);

// 可选扩展：把图导出为 Graphviz DOT 文件，成功返回 true。
bool writeDot(const CompressedGraph& graph, const std::string& path);

} // namespace BTopo
