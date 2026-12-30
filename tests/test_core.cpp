// 核心算法成员的自测程序
// 覆盖：graph.cpp 的紧缩邻接表构造；topo.cpp 的全部拓扑相关算法。
// 编译（在仓库根目录执行）：
//   g++ -std=c++17 -O2 tests/test_core.cpp B/graph.cpp B/topo.cpp -o test_core.exe

#include "../B/graph.h"
#include "../B/topo.h"

#include <algorithm>
#include <initializer_list>
#include <iostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace {

int g_checks = 0;
int g_failed = 0;

void check(bool condition, const std::string& name) {
    ++g_checks;
    if (!condition) {
        ++g_failed;
        std::cerr << "[FAIL] " << name << '\n';
    }
}

void section(const std::string& name) {
    std::cout << "[core] " << name << '\n';
}

Graph::CondensationGraph makeGraph(
    int n, std::initializer_list<std::pair<int, int>> edges) {
    const std::vector<std::pair<int, int>> list(edges);
    return Graph::CondensationGraph::FromEdge(n, list);
}

bool hasEdge(const Graph::CondensationGraph& g, int u, int v) {
    const auto& list = g.list();
    const auto& h = g.h();
    for (int k = h[u]; k < h[u + 1]; ++k) {
        if (list[k] == v) return true;
    }
    return false;
}

bool validOrder(const Graph::CondensationGraph& g, const std::vector<int>& order) {
    const int n = g.vertexCount();
    if (static_cast<int>(order.size()) != n) return false;

    std::vector<int> position(static_cast<std::size_t>(n), -1);
    for (int i = 0; i < n; ++i) {
        const int v = order[static_cast<std::size_t>(i)];
        if (v < 0 || v >= n || position[static_cast<std::size_t>(v)] != -1) {
            return false;
        }
        position[static_cast<std::size_t>(v)] = i;
    }

    const auto& list = g.list();
    const auto& h = g.h();
    for (int u = 0; u < n; ++u) {
        for (int k = h[u]; k < h[u + 1]; ++k) {
            const int v = list[static_cast<std::size_t>(k)];
            if (position[static_cast<std::size_t>(u)] >=
                position[static_cast<std::size_t>(v)]) {
                return false;
            }
        }
    }
    return true;
}

bool validCycle(const Graph::CondensationGraph& g, const std::vector<int>& cycle) {
    if (cycle.size() < 2 || cycle.front() != cycle.back()) return false;
    const int n = g.vertexCount();
    const int length = static_cast<int>(cycle.size()) - 1;
    std::vector<bool> seen(static_cast<std::size_t>(n), false);

    for (int i = 0; i < length; ++i) {
        const int u = cycle[static_cast<std::size_t>(i)];
        const int v = cycle[static_cast<std::size_t>(i + 1)];
        if (u < 0 || u >= n || v < 0 || v >= n) return false;
        if (seen[static_cast<std::size_t>(u)]) return false; // 环上顶点应互不相同
        seen[static_cast<std::size_t>(u)] = true;
        if (!hasEdge(g, u, v)) return false;
    }
    return true;
}

void testGraphConstruction() {
    section("CondensationGraph::FromEdge");
    const auto g = makeGraph(4, {{0, 1}, {0, 2}, {2, 1}, {3, 0}});
    check(g.vertexCount() == 4, "vertexCount");
    check(g.edgeCount() == 4, "edgeCount");
    check(g.list() == std::vector<int>({1, 2, 1, 0}), "list layout");
    check(g.h() == std::vector<int>({0, 2, 2, 3, 4}), "h prefix sums");

    const auto empty = makeGraph(0, {});
    check(empty.vertexCount() == 0, "empty vertexCount");
    check(empty.edgeCount() == 0, "empty edgeCount");
    check(empty.h() == std::vector<int>({0}), "empty h == [0]");
    check(empty.list().empty(), "empty list");

    const auto duplicates = makeGraph(2, {{0, 1}, {0, 1}, {0, 1}});
    check(duplicates.edgeCount() == 3, "duplicate edges are kept in list");
    check(duplicates.list() == std::vector<int>({1, 1, 1}), "duplicate edge layout");
    check(duplicates.h() == std::vector<int>({0, 3, 3}), "duplicate edge h");

    bool threw = false;
    try {
        (void)makeGraph(-1, {});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "negative vertex count rejected by FromEdge");

    threw = false;
    try {
        (void)makeGraph(3, {{3, 0}});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "FromEdge rejects out-of-range source vertex");

    threw = false;
    try {
        (void)makeGraph(3, {{0, 3}});
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    check(threw, "FromEdge rejects out-of-range target vertex");
}

void testBasicTopoSort() {
    section("TopoSort - stack Kahn");
    const auto g = makeGraph(4, {{0, 1}, {0, 2}, {2, 1}, {1, 3}});
    const Topo::TopoResult r = Topo::TopoSort(g);
    check(r.success, "DAG success");
    check(validOrder(g, r.order), "DAG order respects every edge");
    check(r.order == std::vector<int>({0, 2, 1, 3}), "stack order expected");

    const auto cycle = makeGraph(3, {{0, 1}, {1, 2}, {2, 0}});
    check(!Topo::TopoSort(cycle).success, "directed cycle reported");

    const auto selfLoop = makeGraph(1, {{0, 0}});
    check(!Topo::TopoSort(selfLoop).success, "self-loop reported as cycle");

    const auto duplicate = makeGraph(3, {{0, 1}, {0, 1}, {1, 2}});
    const Topo::TopoResult dr = Topo::TopoSort(duplicate);
    check(dr.success && validOrder(duplicate, dr.order), "duplicate edges still acyclic");

    const auto empty = makeGraph(0, {});
    const Topo::TopoResult er = Topo::TopoSort(empty);
    check(er.success && er.order.empty(), "empty graph has empty order");
}

void testLexicographicTopoSort() {
    section("TopoSortLexicographic");
    const auto g = makeGraph(6, {{0, 1}, {0, 2}, {1, 3}, {2, 3}, {3, 4}, {4, 5}});
    const Topo::TopoResult r = Topo::TopoSortLexicographic(g);
    check(r.success, "DAG success");
    check(r.order == std::vector<int>({0, 1, 2, 3, 4, 5}), "lexicographically smallest order");
    check(validOrder(g, r.order), "lexicographic order valid");

    const auto edgeless = makeGraph(3, {});
    const Topo::TopoResult e = Topo::TopoSortLexicographic(edgeless);
    check(e.success && e.order == std::vector<int>({0, 1, 2}), "edgeless chooses 0,1,2");

    const auto cycle = makeGraph(3, {{0, 1}, {1, 2}, {2, 0}});
    check(!Topo::TopoSortLexicographic(cycle).success, "cycle rejected");

    const auto duplicate = makeGraph(4, {{0, 1}, {0, 1}, {1, 3}, {2, 3}});
    const Topo::TopoResult d = Topo::TopoSortLexicographic(duplicate);
    check(d.success && d.order == std::vector<int>({0, 1, 2, 3}), "duplicates do not break lex order");
}

void testUniqueCheck() {
    section("TopoSortUniqueCheck");
    const auto chain = makeGraph(3, {{0, 1}, {1, 2}});
    const Topo::TopoUniqueResult c = Topo::TopoSortUniqueCheck(chain);
    check(c.success && c.unique, "chain is unique");
    check(c.order == std::vector<int>({0, 1, 2}), "chain order");

    const auto diamond = makeGraph(4, {{0, 1}, {0, 2}, {1, 3}, {2, 3}});
    const Topo::TopoUniqueResult d = Topo::TopoSortUniqueCheck(diamond);
    check(d.success && !d.unique, "diamond is not unique");
    check(validOrder(diamond, d.order), "diamond still has a valid order");

    const auto edgeless = makeGraph(3, {});
    const Topo::TopoUniqueResult e = Topo::TopoSortUniqueCheck(edgeless);
    check(e.success && !e.unique, "3 isolated vertices are not unique");

    const auto cycle = makeGraph(3, {{0, 1}, {1, 2}, {2, 0}});
    const Topo::TopoUniqueResult cy = Topo::TopoSortUniqueCheck(cycle);
    check(!cy.success && !cy.unique, "cycle is neither valid nor unique");

    const auto empty = makeGraph(0, {});
    const Topo::TopoUniqueResult em = Topo::TopoSortUniqueCheck(empty);
    check(em.success && em.unique, "empty graph has one empty topological order");
}

void testFindCycle() {
    section("FindCycle");
    const auto triangle = makeGraph(3, {{0, 1}, {1, 2}, {2, 0}});
    const Topo::TopoCycleResult t = Topo::FindCycle(triangle);
    check(t.hasCycle && validCycle(triangle, t.cycle), "triangle yields a real cycle");

    const auto selfLoop = makeGraph(1, {{0, 0}});
    const Topo::TopoCycleResult s = Topo::FindCycle(selfLoop);
    check(s.hasCycle && validCycle(selfLoop, s.cycle), "self-loop yields {0,0}");
    check(s.cycle == std::vector<int>({0, 0}), "self-loop exact cycle");

    const auto dag = makeGraph(4, {{0, 1}, {0, 2}, {2, 1}, {1, 3}});
    const Topo::TopoCycleResult d = Topo::FindCycle(dag);
    check(!d.hasCycle && d.cycle.empty(), "DAG has no cycle result");

    // 有尾巴通向环：输出必须只包含真正的环，不能把尾巴 3、0 当成环的一部分。
    const auto tail = makeGraph(4, {{0, 1}, {1, 2}, {2, 1}, {3, 0}});
    const Topo::TopoCycleResult tr = Topo::FindCycle(tail);
    check(tr.hasCycle && validCycle(tail, tr.cycle), "tail+cycle yields valid cycle");
    check(std::find(tr.cycle.begin(), tr.cycle.end(), 3) == tr.cycle.end(),
          "tail vertex 3 is not part of the found cycle");

    const auto empty = makeGraph(0, {});
    check(!Topo::FindCycle(empty).hasCycle, "empty graph has no cycle");
}

void testAllTopologicalOrders() {
    section("TopoSortAll");
    const auto edgeless = makeGraph(3, {});
    const Topo::TopoAllResult a = Topo::TopoSortAll(edgeless, 100);
    check(a.success && !a.truncated, "3 isolated vertices are acyclic");
    check(a.orders.size() == 6, "3 isolated vertices have 6 orders");
    bool allValid = true;
    for (const auto& order : a.orders) allValid = allValid && validOrder(edgeless, order);
    check(allValid, "every enumerated order is valid");
    check(std::is_sorted(a.orders.begin(), a.orders.end()), "orders are in dictionary order");

    const auto graph = makeGraph(7, {{0, 2}, {0, 4}, {1, 0}, {3, 2}, {4, 3}, {6, 4}});
    const Topo::TopoAllResult gr = Topo::TopoSortAll(graph, 100);
    check(gr.success && !gr.truncated, "7-vertex example is acyclic");
    check(gr.orders.size() == 21, "7-vertex example has 21 topological orders");
    check(gr.orders.front() == std::vector<int>({1, 0, 5, 6, 4, 3, 2}),
          "first enumerated order is lexicographically smallest");
    bool gv = true;
    for (const auto& order : gr.orders) gv = gv && validOrder(graph, order);
    check(gv, "all 21 enumerated orders are valid");

    const auto chain = makeGraph(3, {{0, 1}, {1, 2}});
    const Topo::TopoAllResult ch = Topo::TopoSortAll(chain, 100);
    check(ch.success && ch.orders.size() == 1, "chain has exactly one order");

    const auto duplicates = makeGraph(3, {{0, 1}, {0, 1}});
    check(Topo::TopoSortAll(duplicates, 100).orders.size() == 3,
          "duplicates do not create extra orders");

    const auto cycle = makeGraph(3, {{0, 1}, {1, 2}, {2, 0}});
    const Topo::TopoAllResult cy = Topo::TopoSortAll(cycle, 100);
    check(!cy.success && cy.orders.empty(), "cycle has no topological order");

    const auto empty = makeGraph(0, {});
    const Topo::TopoAllResult em = Topo::TopoSortAll(empty, 100);
    check(em.success && em.orders.size() == 1 && em.orders[0].empty() && !em.truncated,
          "empty graph has exactly one empty order");

    const auto six = makeGraph(6, {});
    const Topo::TopoAllResult all6 = Topo::TopoSortAll(six, 100);
    check(all6.success && all6.truncated, "6 isolated vertices exceed the 100-order limit");
    check(all6.orders.size() == 100, "limit keeps exactly 100 orders");
    bool sixValid = true;
    for (const auto& order : all6.orders) sixValid = sixValid && validOrder(six, order);
    check(sixValid, "truncated orders are still valid");

    const Topo::TopoAllResult exact = Topo::TopoSortAll(edgeless, 6);
    check(exact.success && !exact.truncated && exact.orders.size() == 6,
          "limit == number of orders is not marked truncated");
    const Topo::TopoAllResult one = Topo::TopoSortAll(edgeless, 1);
    check(one.success && one.truncated && one.orders.size() == 1,
          "limit 1 marks truncated when more orders exist");

    // 回归：46340 个无边顶点时，原递归回溯会把调用栈耗尽；迭代版应正常返回前 100 种。
    const auto deep = makeGraph(46340, {});
    const Topo::TopoAllResult deepResult = Topo::TopoSortAll(deep, 100);
    check(deepResult.success && deepResult.truncated && deepResult.orders.size() == 100,
          "46340-vertex edgeless graph does not overflow the stack");
    check(deepResult.orders.size() == 100 &&
          deepResult.orders[0].size() == 46340 &&
          validOrder(deep, deepResult.orders[0]),
          "deep graph first enumerated order is valid");
}

void testValidateOrder() {
    section("ValidateTopologicalOrder");
    const auto chain = makeGraph(3, {{0, 1}, {1, 2}});
    const Topo::TopoValidateResult ok = Topo::ValidateTopologicalOrder(chain, {0, 1, 2});
    check(ok.valid && ok.reason.empty(), "valid order accepted");

    const Topo::TopoValidateResult wrong = Topo::ValidateTopologicalOrder(chain, {0, 2, 1});
    check(!wrong.valid, "order violating an edge is rejected");
    check(wrong.reason.find("1 -> 2") != std::string::npos,
          "reason names the violated edge 1 -> 2");

    check(!Topo::ValidateTopologicalOrder(chain, {0, 1}).valid, "short sequence rejected");
    check(!Topo::ValidateTopologicalOrder(chain, {0, 1, 2, 0}).valid, "long sequence rejected");
    check(!Topo::ValidateTopologicalOrder(chain, {0, 1, 1}).valid, "duplicate vertex rejected");
    check(!Topo::ValidateTopologicalOrder(chain, {0, 1, 3}).valid, "out-of-range vertex rejected");
    check(!Topo::ValidateTopologicalOrder(chain, {0, 1, -1}).valid, "negative vertex rejected");
    check(Topo::ValidateTopologicalOrder(chain, {1, 0, 2}).valid == false, "reverse order rejected");

    const auto cycle = makeGraph(3, {{0, 1}, {1, 2}, {2, 0}});
    const Topo::TopoValidateResult cr = Topo::ValidateTopologicalOrder(cycle, {0, 1, 2});
    check(!cr.valid && !cr.reason.empty(), "cyclic graph rejects every sequence");

    const auto empty = makeGraph(0, {});
    check(Topo::ValidateTopologicalOrder(empty, {}).valid, "empty order valid for empty graph");
    const auto duplicate = makeGraph(3, {{0, 1}, {0, 1}, {1, 2}});
    check(Topo::ValidateTopologicalOrder(duplicate, {0, 1, 2}).valid,
          "duplicate edges do not invalidate order");
}

} // namespace

int main() {
    testGraphConstruction();
    testBasicTopoSort();
    testLexicographicTopoSort();
    testUniqueCheck();
    testFindCycle();
    testAllTopologicalOrders();
    testValidateOrder();

    std::cout << "\ncore checks: " << g_checks << ", failed: " << g_failed << '\n';
    if (g_failed != 0) {
        std::cerr << "CORE TESTS FAILED\n";
        return 1;
    }
    std::cout << "CORE TESTS PASSED\n";
    return 0;
}
