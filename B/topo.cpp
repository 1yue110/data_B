#include "topo.h"

#include<functional>
#include<queue>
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

    TopoResult TopoSortLexicographic(const Graph::CondensationGraph& g){
        TopoResult res;
        const int n = g.vertexCount();
        const auto& list = g.list();
        const auto& h = g.h();

        // 统计每个顶点的入度。list 中每条边都计数，重复边也按原样处理。
        std::vector<int> in(n , 0);
        for(int v : list)in[v]++;

        // 小根堆：每次取当前所有入度为 0 的顶点中编号最小的。
        // 这样得到的拓扑序列在所有合法拓扑序列中字典序最小。
        std::priority_queue<int , std::vector<int> , std::greater<int>> q;
        for(int i = 0;i < n;i++){
            if(in[i] == 0)q.push(i);
        }

        res.order.reserve(n);
        while(!q.empty()){
            int u = q.top();
            q.pop();
            res.order.push_back(u);
            for(int k = h[u];k < h[u + 1];k++){
                int v = list[k];
                if(--in[v] == 0)q.push(v);
            }
        }

        // 和原来的栈版一样：最终输出不足 n 个顶点说明有环。
        res.success = (static_cast<int>(res.order.size()) == n);
        return res;
    }

    TopoUniqueResult TopoSortUniqueCheck(const Graph::CondensationGraph& g){
        TopoUniqueResult res;
        const int n = g.vertexCount();
        const auto& list = g.list();
        const auto& h = g.h();

        std::vector<int> in(n , 0);
        for(int v : list)in[v]++;

        // 普通队列即可，只需要记录当前同时有几个“入度为 0”的顶点。
        std::queue<int> q;
        for(int i = 0;i < n;i++){
            if(in[i] == 0)q.push(i);
        }

        bool onlyOneChoice = true;
        res.order.reserve(n);
        while(!q.empty()){
            // 这一步有多个顶点都可以排在最前面，它们会得到不同的拓扑序列。
            if(q.size() > 1)onlyOneChoice = false;

            int u = q.front();
            q.pop();
            res.order.push_back(u);
            for(int k = h[u];k < h[u + 1];k++){
                int v = list[k];
                if(--in[v] == 0)q.push(v);
            }
        }

        res.success = (static_cast<int>(res.order.size()) == n);
        res.unique = res.success && onlyOneChoice;
        return res;
    }
}
