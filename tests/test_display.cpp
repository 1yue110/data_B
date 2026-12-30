// 展示与 I/O 成员的自测程序
// 覆盖：io.cpp 的输入/随机图；display.cpp 的打印、普通 DOT、分析 DOT。
// 编译（在仓库根目录执行）：
//   g++ -std=c++17 -O2 tests/test_display.cpp B/graph.cpp B/topo.cpp B/io.cpp B/display.cpp -o test_display.exe

#include "../B/graph.h"
#include "../B/topo.h"
#include "../B/io.h"

#include <cstdio>
#include <fstream>
#include <initializer_list>
#include <iostream>
#include <set>
#include <sstream>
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
    std::cout << "[display/io] " << name << '\n';
}

Graph::CondensationGraph makeGraph(
    int n, std::initializer_list<std::pair<int, int>> edges) {
    const std::vector<std::pair<int, int>> list(edges);
    return Graph::CondensationGraph::FromEdge(n, list);
}

void writeText(const std::string& path, const std::string& text) {
    std::ofstream out(path.c_str(), std::ios::binary);
    out << text;
}

std::string readText(const std::string& path) {
    std::ifstream in(path.c_str(), std::ios::binary);
    std::ostringstream out;
    out << in.rdbuf();
    return out.str();
}

std::size_t countOccurrences(const std::string& text, const std::string& needle) {
    std::size_t count = 0;
    std::size_t pos = 0;
    while ((pos = text.find(needle, pos)) != std::string::npos) {
        ++count;
        pos += needle.size();
    }
    return count;
}

class CoutCapture {
public:
    CoutCapture() : old_(std::cout.rdbuf(buffer_.rdbuf())) {}
    ~CoutCapture() { std::cout.rdbuf(old_); }
    std::string str() const { return buffer_.str(); }
private:
    CoutCapture(const CoutCapture&);
    CoutCapture& operator=(const CoutCapture&);
    std::ostringstream buffer_;
    std::streambuf* old_;
};

class StreamsGuard {
public:
    StreamsGuard(std::istream& in, std::ostream& out)
        : oldIn_(std::cin.rdbuf(in.rdbuf())),
          oldOut_(std::cout.rdbuf(out.rdbuf())) {
        std::cin.clear();
    }
    ~StreamsGuard() {
        std::cin.rdbuf(oldIn_);
        std::cin.clear();
        std::cout.rdbuf(oldOut_);
    }
private:
    StreamsGuard(const StreamsGuard&);
    StreamsGuard& operator=(const StreamsGuard&);
    std::streambuf* oldIn_;
    std::streambuf* oldOut_;
};

const char* kInputFile = "tests/_tmp_display_input.txt";
const char* kBadInputFile = "tests/_tmp_display_bad_input.txt";
const char* kPlainDot = "tests/_tmp_display_plain.dot";
const char* kAnalysisDagDot = "tests/_tmp_display_analysis_dag.dot";
const char* kAnalysisCycleDot = "tests/_tmp_display_analysis_cycle.dot";
const char* kAnalysisOtherDot = "tests/_tmp_display_analysis_other.dot";
const char* kMissingDirDot = "tests/_tmp_no_such_directory_for_display_test/out.dot";

void cleanup() {
    const char* files[] = {
        kInputFile, kBadInputFile, kPlainDot, kAnalysisDagDot,
        kAnalysisCycleDot, kAnalysisOtherDot
    };
    for (const char* path : files) std::remove(path);
}

void testReadFile() {
    section("readfromfile");
    writeText(kInputFile, "4 4\n0 1\n0 2\n2 1\n1 3\n");

    const IO::GraphInput g = IO::readfromfile(kInputFile);
    check(g.n == 4, "file n == 4");
    check(g.edges.size() == 4, "file edge count == 4");
    check(g.edges[0] == std::make_pair(0, 1) &&
          g.edges[3] == std::make_pair(1, 3), "file edges read correctly");

    writeText(kBadInputFile, "2 1\n0 2\n");
    bool threw = false;
    try {
        IO::readfromfile(kBadInputFile);
    } catch (const std::invalid_argument&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "out-of-range edge throws invalid_argument");

    // 声明 1 条边却多写一条非空边：文件模式必须拒绝。
    writeText(kBadInputFile, "2 1\n0 1\n0 1\n");
    threw = false;
    try {
        IO::readfromfile(kBadInputFile);
    } catch (const std::invalid_argument&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "file with extra non-empty edge line rejected");

    // 带 UTF-8 BOM 的合法文本应能读入。
    writeText(kInputFile, "\xEF\xBB\xBF" "3 2\n0 1\n1 2\n");
    const IO::GraphInput bomGraph = IO::readfromfile(kInputFile);
    check(bomGraph.n == 3 && bomGraph.edges.size() == 2,
          "UTF-8 BOM in front of first line is handled");

    threw = false;
    try {
        IO::readfromfile("tests/_tmp_display_no_such_file_987654.txt");
    } catch (const std::exception&) {
        threw = true;
    }
    check(threw, "missing file throws an exception");
}

void testReadConsole() {
    section("readfrompowershall");
    {
        std::istringstream input("3 2\n0 1\n1 2\n");
        std::ostringstream sink;
        StreamsGuard guard(input, sink);
        const IO::GraphInput g = IO::readfrompowershall();
        check(g.n == 3 && g.edges.size() == 2, "console graph read");
        check(g.edges[0] == std::make_pair(0, 1) &&
              g.edges[1] == std::make_pair(1, 2), "console edges read");
    }

    bool threw = false;
    try {
        std::istringstream input("3 1\n0 9\n");
        std::ostringstream sink;
        StreamsGuard guard(input, sink);
        IO::readfrompowershall();
    } catch (const std::invalid_argument&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "console invalid vertex throws invalid_argument");

    // 错误边行之后声明的其余边行也必须被吃掉，不能留给菜单。
    {
        std::istringstream input("2 2\n0 9\n0\n7\n");
        std::ostringstream sink;
        bool bad = false;
        try {
            StreamsGuard guard(input, sink);
            IO::readfrompowershall();
        } catch (const std::invalid_argument&) {
            bad = true;
        } catch (const std::exception&) {
        }
        std::string leftover;
        std::getline(input, leftover);
        check(bad, "out-of-range edge in console throws invalid_argument");
        check(leftover == "7", "remaining declared edge lines are consumed before returning to menu");
    }

    {
        std::istringstream input("3 1\n0 1.5\n");
        std::ostringstream sink;
        bool bad = false;
        try {
            StreamsGuard guard(input, sink);
            IO::readfrompowershall();
        } catch (const std::invalid_argument&) {
            bad = true;
        } catch (const std::exception&) {
        }
        check(bad, "decimal token 1.5 is rejected, not parsed as 1");
    }
}

void testRandomGraph() {
    section("randomGraph");
    const IO::GraphInput g = IO::randomGraph(5, 6, false);
    check(g.n == 5 && g.edges.size() == 6, "random graph n/m");
    bool inRange = true;
    for (const auto& e : g.edges) {
        inRange = inRange && e.first >= 0 && e.first < 5 && e.second >= 0 && e.second < 5;
    }
    check(inRange, "random graph vertices in range");
    bool noSelfLoop = true;
    for (const auto& e : g.edges) noSelfLoop = noSelfLoop && e.first != e.second;
    check(noSelfLoop, "random graph has no self-loops");
    const std::set<std::pair<int, int>> uniqueEdges(g.edges.begin(), g.edges.end());
    check(uniqueEdges.size() == g.edges.size(), "random graph has no duplicate edges");

    const IO::GraphInput acyclic = IO::randomGraph(6, 5, true);
    const Graph::CondensationGraph ag = Graph::CondensationGraph::FromEdge(acyclic.n, acyclic.edges);
    check(acyclic.n == 6 && acyclic.edges.size() == 5, "acyclic random graph sizes");
    check(Topo::TopoSort(ag).success, "flag=true random graph is acyclic");
    const std::set<std::pair<int, int>> uniqueAcyclic(acyclic.edges.begin(), acyclic.edges.end());
    check(uniqueAcyclic.size() == acyclic.edges.size(), "acyclic random graph has distinct edges");

    bool threw = false;
    try {
        IO::randomGraph(-1, 0, false);
    } catch (const std::invalid_argument&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "negative n rejected");

    threw = false;
    try {
        IO::randomGraph(3, 7, false);
    } catch (const std::invalid_argument&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "m greater than n*(n-1) rejected");

    threw = false;
    try {
        IO::randomGraph(1, 1, false);
    } catch (const std::invalid_argument&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "single vertex cannot request a self-loop under the simple-graph contract");

    threw = false;
    try {
        IO::randomGraph(3, 4, true);
    } catch (const std::invalid_argument&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "acyclic simple graph max is n*(n-1)/2");

    const IO::GraphInput zero = IO::randomGraph(1, 0, false);
    check(zero.n == 1 && zero.edges.empty(), "randomGraph n=1,m=0 works");
}

void testPrintFunctions() {
    section("printGraph / printResult");
    const auto g = makeGraph(4, {{0, 1}, {0, 2}, {2, 1}, {1, 3}});

    std::string graphText;
    {
        CoutCapture capture;
        IO::printGraph(g);
        graphText = capture.str();
    }
    check(graphText.find("n = 4, m = 4") != std::string::npos, "printGraph header");
    check(graphText.find("list = [1, 2, 3, 1]") != std::string::npos, "printGraph list");
    check(graphText.find("h = [0, 2, 3, 4, 4]") != std::string::npos, "printGraph h");
    check(graphText.find("顶点 2: 1") != std::string::npos, "printGraph adjacency");
    check(graphText.find("顶点 3:") != std::string::npos, "printGraph isolated/sink vertex");

    const Topo::TopoResult r = Topo::TopoSort(g);
    std::string resultText;
    {
        CoutCapture capture;
        IO::printResult(r);
        resultText = capture.str();
    }
    check(resultText.find("拓扑序列:") != std::string::npos, "printResult prefix");
    check(resultText.find("0 2 1 3") != std::string::npos, "printResult order");

    bool threw = false;
    try {
        Topo::TopoResult bad;
        CoutCapture capture;
        IO::printResult(bad);
    } catch (const std::runtime_error&) {
        threw = true;
    } catch (const std::exception&) {
    }
    check(threw, "printResult throws for failed result");
}

void testWritePlainDot() {
    section("writeDot");
    const auto g = makeGraph(4, {{0, 1}, {0,2}, {2, 1}, {1, 3}});
    check(IO::writeDot(g, kPlainDot), "writeDot returns true");
    const std::string text = readText(kPlainDot);
    check(text.find("digraph G") != std::string::npos, "plain DOT header");
    check(text.find("node [shape=point") != std::string::npos, "plain DOT point style");
    check(text.find("0 [xlabel=\"0\"]") != std::string::npos, "plain DOT node label");
    check(text.find("0 -> 1;") != std::string::npos, "plain DOT edge 0->1");
    check(text.find("2 -> 1;") != std::string::npos, "plain DOT edge 2->1");
    check(text.find("1 -> 3;") != std::string::npos, "plain DOT edge 1->3");

    const auto duplicates = makeGraph(2, {{0, 1}, {0, 1}});
    check(IO::writeDot(duplicates, kPlainDot), "writeDot duplicate returns true");
    const std::string dupText = readText(kPlainDot);
    check(countOccurrences(dupText, "0 -> 1;") == 2,
          "plain DOT repeats duplicate edges");
    check(!IO::writeDot(g, kMissingDirDot), "writeDot fails for missing directory");
}

void testWriteAnalysisDot() {
    section("writeAnalysisDot");

    const auto chain = makeGraph(3, {{0, 1}, {1, 2}});
    check(IO::writeAnalysisDot(chain, kAnalysisDagDot), "analysis DOT DAG returns true");
    std::string text = readText(kAnalysisDagDot);
    check(text.find("拓扑排序分析") != std::string::npos, "analysis title");
    check(text.find("拓扑序列唯一") != std::string::npos, "unique DAG title");
    check(text.find("rank=same") != std::string::npos, "DAG emits rank=same");
    check(text.find("label=\"0\\n#1\"") != std::string::npos, "topological index embedded in label");
    check(text.find("fillcolor=\"#dbeafe\"") != std::string::npos, "layer fill color");
    check(text.find("0 -> 1") != std::string::npos, "analysis DAG edge");

    const auto nonUnique = makeGraph(4, {{0, 2}});
    check(IO::writeAnalysisDot(nonUnique, kAnalysisDagDot), "analysis non-unique DAG returns true");
    text = readText(kAnalysisDagDot);
    check(text.find("拓扑序列不唯一") != std::string::npos, "non-unique DAG title");

    const auto cycle = makeGraph(3, {{0, 1}, {1, 2}, {2, 0}});
    check(IO::writeAnalysisDot(cycle, kAnalysisCycleDot), "analysis cycle DOT returns true");
    text = readText(kAnalysisCycleDot);
    check(text.find("图中存在有向环") != std::string::npos, "cycle title");
    check(text.find("红色高亮环: 0 -> 1 -> 2 -> 0") != std::string::npos, "cycle highlighted in title");
    check(text.find("color=\"#dc2626\"") != std::string::npos, "cycle red edge/node color");
    check(text.find("rank=same") == std::string::npos, "cycle layout does not force ranks");

    const auto selfLoop = makeGraph(1, {{0, 0}});
    check(IO::writeAnalysisDot(selfLoop, kAnalysisOtherDot), "analysis self-loop DOT returns true");
    text = readText(kAnalysisOtherDot);
    check(text.find("红色高亮环: 0 -> 0") != std::string::npos, "self-loop highlighted");

    const auto empty = makeGraph(0, {});
    check(IO::writeAnalysisDot(empty, kAnalysisOtherDot), "analysis empty DOT returns true");
    text = readText(kAnalysisOtherDot);
    check(text.find("空图") != std::string::npos, "empty graph title");
    check(text.find("rank=same") == std::string::npos, "empty graph has no nodes");
    check(text.find("digraph G") != std::string::npos, "empty graph still has digraph");

    const auto duplicates = makeGraph(2, {{0, 1}, {0, 1}});
    check(IO::writeAnalysisDot(duplicates, kAnalysisOtherDot), "analysis duplicate DOT returns true");
    text = readText(kAnalysisOtherDot);
    check(countOccurrences(text, "0 -> 1") == 1,
          "analysis DOT visually merges duplicate edges");
    check(text.find("拓扑序列唯一") != std::string::npos,
          "duplicate edges do not change uniqueness");
    check(!IO::writeAnalysisDot(chain, kMissingDirDot), "analysis DOT fails for missing directory");
}

} // namespace

int main() {
    cleanup();
    try {
        testReadFile();
        testReadConsole();
        testRandomGraph();
        testPrintFunctions();
        testWritePlainDot();
        testWriteAnalysisDot();
    } catch (const std::exception& e) {
        std::cerr << "[FAIL] unexpected exception: " << e.what() << '\n';
        ++g_failed;
    }
    cleanup();

    std::cout << "\ndisplay/io checks: " << g_checks << ", failed: " << g_failed << '\n';
    if (g_failed != 0) {
        std::cerr << "DISPLAY/IO TESTS FAILED\n";
        return 1;
    }
    std::cout << "DISPLAY/IO TESTS PASSED\n";
    return 0;
}
