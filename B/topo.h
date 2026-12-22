#pragma once

#include"graph.h"

#include<vector>

namespace Topo{
    struct TopoResult{
        bool success = false;
        std::vector<int> order;
    };

    TopoResult TopoSort(const Graph::CondensationGraph& g);
}