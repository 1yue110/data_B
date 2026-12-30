#include"graph.h"

#include<limits>
#include<stdexcept>
#include<string>

namespace Graph{
    CondensationGraph CondensationGraph::FromEdge
        (int n , const std::vector<std::pair<int , int>>& edge){
            if(n < 0){
                throw std::invalid_argument("顶点数不能为负数");
            }
            // h 用 int 保存下标，边的总数不能超过 int 的表示范围。
            if(edge.size() > static_cast<std::size_t>(std::numeric_limits<int>::max())){
                throw std::invalid_argument("边数超出程序可表示的范围");
            }
            for(auto[u , v] : edge){
                if(u < 0 || u >= n || v < 0 || v >= n){
                    throw std::invalid_argument("顶点编号越界:" + std::to_string(u) + " " + std::to_string(v));
                }
            }

            CondensationGraph g;
            g.n_ = n;

            std::vector<int> cnt(n , 0);
            for(auto[u , v] : edge)cnt[u]++;

            g.h_.assign(static_cast<std::size_t>(n) + 1 , 0);
            for(int i = 0;i < n;i++)g.h_[i + 1] = g.h_[i] + cnt[i];

            g.list_.assign(edge.size() , 0);
            std::vector<int> current = g.h_;
            for(auto[u , v] : edge)g.list_[current[u]++] = v;

            return g;
        }
}
