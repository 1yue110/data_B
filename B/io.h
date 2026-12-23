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

    GraphInput randomGraph(int n , int m , bool flag);

    void printGraph(const Graph::CondensationGraph& graph);

    void printResult(const Topo::TopoResult& result);

    bool writeDot(const Graph::CondensationGraph& graph , const std::string& path);
}