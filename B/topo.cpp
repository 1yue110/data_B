#include "topo.h"

#include<algorithm>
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

    TopoCycleResult FindCycle(const Graph::CondensationGraph& g){
        TopoCycleResult res;
        const int n = g.vertexCount();
        const auto& list = g.list();
        const auto& h = g.h();

        // 颜色：0=还没访问，1=正在当前 DFS 路径上（栈中），2=已经访问完。
        // 如果从 u 出发遇到一条边 u->v 且 v 还是 1，就找到了回边；
        // 此时沿 parent 指针从 u 往回走可以到 v，这段路径加回边就是一个环。
        std::vector<int> color(n , 0);
        std::vector<int> parent(n , -1);
        std::vector<int> nextEdge(n);
        for(int i = 0;i < n;i++)nextEdge[i] = h[i];

        // 用显式 vector 模拟递归 DFS 的栈，避免图很深时递归爆栈。
        std::vector<int> path;
        for(int start = 0;start < n;start++){
            if(color[start] != 0)continue;

            color[start] = 1;
            path.push_back(start);
            while(!path.empty()){
                int u = path.back();
                if(nextEdge[u] < h[u + 1]){
                    int v = list[nextEdge[u]++];
                    if(color[v] == 0){
                        parent[v] = u;
                        color[v] = 1;
                        path.push_back(v);
                    }else if(color[v] == 1){
                        // 正在路径上的 v 是 u 的祖先，u->v 是回边，构造环
                        std::vector<int> cyc;
                        int x = u;
                        while(x != v){
                            cyc.push_back(x);
                            x = parent[x];
                        }
                        cyc.push_back(v);
                        std::reverse(cyc.begin() , cyc.end());
                        cyc.push_back(v); // 首尾相同，表示闭合的环

                        res.hasCycle = true;
                        res.cycle = cyc;
                        return res;
                    }
                }else{
                    color[u] = 2;
                    path.pop_back();
                }
            }
        }

        return res;
    }

    namespace{
        // 回溯枚举：in[u]==0 表示 u 当前可以排在当前位置；in[u]==-1 表示已经用过。
        void enumerateTopoOrders(const std::vector<int>& list,
                                 const std::vector<int>& h,
                                 std::vector<int>& in,
                                 int n,
                                 int limit,
                                 std::vector<int>& current,
                                 std::vector<std::vector<int>>& orders,
                                 bool& truncated){
            if(truncated)return;

            if(static_cast<int>(current.size()) == n){
                if(static_cast<int>(orders.size()) < limit){
                    orders.push_back(current);
                }else{
                    truncated = true; // 已经放满 limit 条，但还存在下一条完整序列
                }
                return;
            }

            // u 从小到大尝试，保证所有序列按字典序输出。
            for(int u = 0;u < n;u++){
                if(in[u] != 0)continue;

                current.push_back(u);
                in[u] = -1; // 标记已选，防止同一顶点在这条序列中出现两次
                for(int k = h[u];k < h[u + 1];k++){
                    --in[list[k]];
                }

                enumerateTopoOrders(list,h,in,n,limit,current,orders,truncated);

                // 回溯：撤销选择 u 带来的所有变化，恢复递归前的入度状态。
                for(int k = h[u];k < h[u + 1];k++){
                    ++in[list[k]];
                }
                in[u] = 0;
                current.pop_back();

                if(truncated)return;
            }
        }
    }

    TopoAllResult TopoSortAll(const Graph::CondensationGraph& g,int limit){
        TopoAllResult res;
        if(limit <= 0)return res;

        // 先用唯一性检查里的 Kahn 算法判断是否有环；
        // 有环时直接返回，避免在带环图上做指数级回溯。
        const TopoUniqueResult check = TopoSortUniqueCheck(g);
        if(!check.success)return res;

        const int n = g.vertexCount();
        const auto& list = g.list();
        const auto& h = g.h();

        std::vector<int> in(n , 0);
        for(int v : list)in[v]++;

        std::vector<int> current;
        current.reserve(n);
        bool truncated = false;
        enumerateTopoOrders(list,h,in,n,limit,current,res.orders,truncated);

        res.success = true;
        res.truncated = truncated;
        return res;
    }

    TopoValidateResult ValidateTopologicalOrder(const Graph::CondensationGraph& g,
                                                const std::vector<int>& order){
        TopoValidateResult res;
        const int n = g.vertexCount();

        // 有环的图根本不存在拓扑序列。
        const TopoResult topo = TopoSort(g);
        if(!topo.success){
            res.reason = "图中存在环，不存在拓扑序列";
            return res;
        }

        if(static_cast<int>(order.size()) != n){
            res.reason = "序列长度应为 " + std::to_string(n) + "，但输入了 "
                       + std::to_string(order.size()) + " 个顶点";
            return res;
        }

        // position[v] 记录顶点 v 在用户序列中的下标。
        std::vector<int> position(n , -1);
        for(int i = 0;i < n;i++){
            const int v = order[i];
            if(v < 0 || v >= n){
                res.reason = "顶点编号 " + std::to_string(v) + " 越界（应在 0 到 "
                           + std::to_string(n - 1) + " 之间）";
                return res;
            }
            if(position[v] != -1){
                res.reason = "顶点 " + std::to_string(v) + " 重复出现";
                return res;
            }
            position[v] = i;
        }

        // 检查每条有向边 u->v 是否都满足 u 出现在 v 前面。
        const auto& list = g.list();
        const auto& h = g.h();
        for(int u = 0;u < n;u++){
            for(int k = h[u];k < h[u + 1];k++){
                const int v = list[k];
                if(position[u] >= position[v]){
                    res.reason = "边 " + std::to_string(u) + " -> " + std::to_string(v)
                               + " 不满足先后顺序：顶点 " + std::to_string(u)
                               + " 应排在顶点 " + std::to_string(v) + " 前面";
                    return res;
                }
            }
        }

        res.valid = true;
        return res;
    }
}
