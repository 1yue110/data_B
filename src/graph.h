#pragma once
// 紧缩图的邻接表 —— 成员 A 负责。
//
// 【约定】
//   - 顶点编号 0..n-1。
//   - list 依次存放各顶点的邻接顶点；h[i] 是顶点 i 的邻接表起点。
//   - 本方案规定 h 的长度为 n+1，h[n] = list.size()；
//     顶点 u 的邻接点范围是 list[h[u]] .. list[h[u+1]-1]。
//   - 本题要求使用 STL，本类使用 std::vector。

#include <utility>
#include <vector>

namespace BTopo {

class CompressedGraph {
public:
    CompressedGraph() = default;

    // 由有向边表构造紧缩邻接表。
    // edges[i] = {u, v} 表示有向边 u -> v。
    // n < 0 或顶点编号不在 [0, n) 时抛 std::invalid_argument。
    // 允许重边；自环照常保存。
    static CompressedGraph fromEdges(
        int n, const std::vector<std::pair<int, int>>& edges);

    int vertexCount() const { return n_; }
    int edgeCount() const { return static_cast<int>(list_.size()); }

    // 题目定义的紧缩邻接表两个向量。
    const std::vector<int>& list() const { return list_; }
    const std::vector<int>& h() const { return h_; }

private:
    int n_ = 0;
    std::vector<int> list_; // 各顶点的邻接顶点依次存放
    std::vector<int> h_;    // h_.size() == n_ + 1
};

} // namespace BTopo
