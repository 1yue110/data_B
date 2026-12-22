#include "topo.h"

#include<stack>
#include<stdexcept>

namespace Topo{
    TopoResult TopoSort(const Graph::CondensationGraph& g){
        TopoResult res;
        const int n = g.vertexCount();
        const auto& list = g.list();
        const auto& h = g.h();

        std::vector<int> in(n , 0);
        for(int v : list)in[v]++;

        std::stack<int> s;
        for(int i = 0;i < n;i++){
            if(in[i] == 0)s.push(i);
        }

        res.order.reserve(n);
        while(!s.empty()){
            int u = s.top();
            s.pop();
            res.order.push_back(u);
            for(int k = h[u];k < h[u + 1];k++){
                int v = list[k];
                if(--in[v] == 0)s.push(v);
            }
        }

        res.success = (static_cast<int>(res.order.size()) == n);
        return res;
    }
}