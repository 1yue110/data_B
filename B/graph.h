#pragma once

#include<utility>
#include<vector>

namespace Graph{
    class CondensationGraph{
        public:
            // 默认构造也满足表示不变式：空图的 h 长度为 n+1，即 {0}。
            CondensationGraph() : h_(1, 0) {}

            static CondensationGraph FromEdge
                (int n , const std::vector<std::pair<int , int>>& edges);
            
            int vertexCount() const {return n_;}
            int edgeCount() const{return static_cast<int>(list_.size());}

            const std::vector<int>& list() const{return list_;}
            const std::vector<int>& h() const {return h_;}
        
            private:
                int n_ = 0;
                std::vector<int> list_;
                std::vector<int> h_;
    };
    
}