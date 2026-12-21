// 主程序框架 —— 成员 B 负责框架菜单与联调入口（核心算法由成员 A 实现）。
//
// 控制台菜单：控制台输入 / 文件输入 / 随机生成 / 退出。
// 所有异常在 main 中统一捕获并打印。

#include "console.h"
#include "graph.h"
#include "io.h"
#include "topo.h"

#include <exception>
#include <iostream>
#include <string>

int main() {
    BTopo::setupConsole();

    for (;;) {
        std::cout << "\n=== 题目B：基于紧缩图的邻接表的拓扑排序 ===\n"
                  << "1. 控制台手动输入\n"
                  << "2. 文件输入\n"
                  << "3. 随机生成\n"
                  << "0. 退出\n"
                  << "请选择: ";

        std::string choiceLine;
        if (!std::getline(std::cin, choiceLine)) {
            break;
        }
        if (choiceLine == "0") {
            break;
        }

        try {
            BTopo::GraphInput input;

            if (choiceLine == "1") {
                input = BTopo::readConsoleGraph();
            } else if (choiceLine == "2") {
                std::cout << "请输入图数据文件路径: ";
                std::string path;
                if (!std::getline(std::cin, path)) {
                    break;
                }
                input = BTopo::readFileGraph(path);
            } else if (choiceLine == "3") {
                std::string line;
                std::cout << "顶点数 n: ";
                if (!std::getline(std::cin, line)) {
                    break;
                }
                const int n = std::stoi(line);

                std::cout << "边数 m: ";
                if (!std::getline(std::cin, line)) {
                    break;
                }
                const int m = std::stoi(line);

                std::cout << "保证生成的图无环？(y/n): ";
                if (!std::getline(std::cin, line)) {
                    break;
                }
                const bool acyclic = (line == "y" || line == "Y");
                input = BTopo::randomGraph(n, m, acyclic);
            } else {
                std::cout << "无效选择\n";
                continue;
            }

            BTopo::CompressedGraph graph =
                BTopo::CompressedGraph::fromEdges(input.n, input.edges);
            BTopo::printGraph(graph);

            BTopo::TopoResult result = BTopo::topologicalSort(graph);
            BTopo::printResult(result);
        } catch (const std::exception& e) {
            std::cout << "错误: " << e.what() << '\n';
        } catch (...) {
            std::cout << "未知错误\n";
        }
    }

    return 0;
}
