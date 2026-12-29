#pragma once

#include"graph.h"

#include<vector>

namespace Topo{
    struct TopoResult{
        bool success = false;
        std::vector<int> order;
    };

    TopoResult TopoSort(const Graph::CondensationGraph& g);

    // 字典序最小的拓扑排序：每次从所有入度为 0 的顶点中选编号最小的。
    TopoResult TopoSortLexicographic(const Graph::CondensationGraph& g);
}
