#pragma once

#include "graph.h"
#include "topo.h"

#include<iostream>
#include<string>
#include<utility>
#include<vector>

namespace IO{
    struct GraphInput {
        int  n = 0;
        std::vector<std::pair<int , int>> edges;
    };

    GraphInput readfrompowershall();

    GraphInput readfromfile(const std::string& path);

    // 生成简单有向图：无自环、无重复边。
    // flag=true 额外保证无环，最多 n*(n-1)/2 条边；
    // flag=false 可以有环，最多 n*(n-1) 条边。
    GraphInput randomGraph(int n , int m , bool flag);

    void printGraph(const Graph::CondensationGraph& graph);

    void printResult(const Topo::TopoResult& result);

    bool writeDot(const Graph::CondensationGraph& graph , const std::string& path);

    // 导出带拓扑分析样式的 DOT 文件（分层着色、拓扑序号、环高亮）。
    bool writeAnalysisDot(const Graph::CondensationGraph& graph , const std::string& path);
}
