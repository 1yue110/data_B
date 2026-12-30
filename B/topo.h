#pragma once

#include"graph.h"

#include<string>
#include<vector>

namespace Topo{
    struct TopoResult{
        bool success = false;
        std::vector<int> order;
    };

    // 唯一性检查结果：
    // success=true 表示图无环、存在拓扑序列；
    // unique=true 表示该图的拓扑序列只有一种（此时 order 就是唯一序列）；
    // success=false 表示图中有环，此时 unique 一定为 false。
    struct TopoUniqueResult{
        bool success = false;
        bool unique = false;
        std::vector<int> order;
    };

    // 查找有向环的结果：
    // hasCycle=true 时 cycle 是一条具体的有向环，首尾是同一个顶点，
    // 例如 {0,1,2,0} 表示 0->1->2->0；无环时 cycle 为空。
    struct TopoCycleResult{
        bool hasCycle = false;
        std::vector<int> cycle;
    };

    // “输出所有拓扑序列”的结果：
    // success=true 表示图无环（与是否输出序列无关）；orders 按字典序保存找到的拓扑序列；
    // truncated=true 表示序列还有更多，已达到 limit 条的输出上限。
    // limit<=0 时不输出任何序列，但无环图仍返回 success=true、truncated=true。
    struct TopoAllResult{
        bool success = false;
        bool truncated = false;
        std::vector<std::vector<int>> orders;
    };

    // 校验用户给定序列的结果：valid=true 表示是合法拓扑序列；
    // 否则 reason 中写明不合法原因（重复、越界、违反哪条边等）。
    struct TopoValidateResult{
        bool valid = false;
        std::string reason;
    };

    TopoResult TopoSort(const Graph::CondensationGraph& g);

    // 字典序最小的拓扑排序：每次从所有入度为 0 的顶点中选编号最小的。
    TopoResult TopoSortLexicographic(const Graph::CondensationGraph& g);

    // 判断拓扑排序是否唯一：Kahn 算法每一步若同时有多个入度为 0 的顶点，
    // 说明可以任选其中一个，因此就有多个合法的拓扑序列。
    TopoUniqueResult TopoSortUniqueCheck(const Graph::CondensationGraph& g);

    // 在图中查找并输出一个具体的环（DFS 三色标记 + 父节点回溯）。
    TopoCycleResult FindCycle(const Graph::CondensationGraph& g);

    // 回溯枚举所有拓扑序列（按字典序），最多返回 limit 条。
    // 无环时 success=true；有环时 success=false。limit<=0 时不枚举序列。
    TopoAllResult TopoSortAll(const Graph::CondensationGraph& g, int limit);

    // 校验给定序列是否是当前图的一个拓扑序列，并说明不合法的原因。
    TopoValidateResult ValidateTopologicalOrder(const Graph::CondensationGraph& g,
                                                const std::vector<int>& order);
}
