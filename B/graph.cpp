#include"graph.h"

#include<stdexcept>

namespace Graph{
    CondensationGraph CondensationGraph::FromEdge
        (int n , const std::vector<std::pair<int , int>>& edge){
            CondensationGraph g;
            g.n_ = n;

            std::vector<int> cnt(n , 0);
            for(auto[u , v] : edge)cnt[u]++;

            g.h_.assign(n + 1 , 0);
            for(int i = 0;i < n;i++)g.h_[i + 1] = g.h_[i] + cnt[i];

            g.list_.assign(edge.size() , 0);
            std::vector<int> current = g.h_;
            for(auto[u , v] : edge)g.list_[current[u]++] = v;

            return g;
        }
}