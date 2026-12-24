#include "graph.h"
#include "io.h"
#include "topo.h"

#include <exception>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {
    std::string trim(std::string text) //去掉字符串首尾空白
    {
        const std::string::size_type first=text.find_first_not_of("\t\r\n");   //第一个非空下标
        if (first==std::string::npos)
        {
            return"";
        }    
        const std::string::size_type last=text.find_last_not_of("\t\r\n");
        return text.substr(first,last-first+1);
    }
    bool readLine(std::string& line)  //读一行
    {
        if(!std::getline(std::cin,line))
        {
            return false;
        }
        if(!line.empty()&&line.back()=='\r') //去结尾\r
        {
            line.pop_back();
        }
        return true;
    }
    void showMenu()
    {
        std::cout<< "\n========== 基于紧缩邻接表的拓扑排序 ==========\n"
                 << "  1. 从控制台输入图\n"
                 << "  2. 从文件读取图\n"
                 << "  3. 随机生成图\n"
                 << "  4. 显示紧缩邻接表\n"
                 << "  5. 拓扑排序并输出结果\n"
                 << "  0. 退出\n"
                 << "==============================================\n"
                 << "请输入菜单编号: ";
    }
}

int main() {
    Graph::CondensationGraph graph;
    bool hasGraph=false;
    bool skipNextBlankMenuLine=false;
    auto installGraph=[&](const IO::GraphInput& input)
    {
        graph=Graph::CondensationGraph::FromEdge(input.n,input.edges);
        hasGraph=true;
        std::cout <<"\n建图成功。\n";
        IO::printGraph(graph);
    };

    for (;;) {
        if (hasGraph) {
            std::cout << "\n当前图: n = " << graph.vertexCount()
                      << ", m = " << graph.edgeCount() << '\n';
        } else {
            std::cout << "\n当前还没有载入图。\n";
        }
        showMenu();

        std::string line;
        if (!readLine(line)) {
            std::cout << "\n输入结束，程序退出。\n";
            break;
        }

        if (skipNextBlankMenuLine) {
            skipNextBlankMenuLine = false;
            if (trim(line).empty()) {
                continue;
            }
        }

        std::istringstream choiceStream(line);
        int choice = -1;
        char extra = '\0';
        if (!(choiceStream >> choice) || (choiceStream >> extra)) {
            std::cout << "无效的菜单编号，请输入一个整数。\n";
            continue;
        }

        try {
            switch (choice) {
                case 0:
                    std::cout << "程序已退出。\n";
                    return 0;

                case 1: {
                    IO::GraphInput input;
                    try {
                        input = IO::readfrompowershall();
                    } catch (const std::exception& e) {
                        std::cout << "操作失败：" << e.what() << '\n';
                        if (!std::cin) {
                            std::cin.clear();
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                        }
                        skipNextBlankMenuLine = true;
                        break;
                    }
                    // readfrompowershall 用 >> 读完最后一条边后会留下行尾，
                    // 这里把它清掉，下一次 getline 才能正确读取菜单编号。
                    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
                    installGraph(input);
                    break;
                }

                case 2: {
                    std::cout << "请输入图数据文件路径: ";
                    std::string path;
                    if (!readLine(path)) {
                        std::cout << "\n输入结束，程序退出。\n";
                        return 0;
                    }
                    path = trim(path);
                    if (path.empty()) {
                        std::cout << "已取消文件读取。\n";
                        break;
                    }
                    const IO::GraphInput input = IO::readfromfile(path);
                    installGraph(input);
                    break;
                }

                case 3: {
                    std::cout << "请输入 n m flag（flag=1 生成无环图，flag=0 生成可含环图）: ";
                    std::string params;
                    if (!readLine(params)) {
                        std::cout << "\n输入结束，程序退出。\n";
                        return 0;
                    }
                    std::istringstream p(params);
                    int n = 0;
                    int m = 0;
                    int flag = 0;
                    char extraParam = '\0';
                    if (!(p >> n >> m >> flag) || (p >> extraParam)
                        || (flag != 0 && flag != 1)) {
                        std::cout << "输入格式错误：请输入三个整数 n m flag，且 flag 只能是 0 或 1。\n";
                        break;
                    }
                    IO::GraphInput input;
                    if (n == 0) {
                        // 原来的 randomGraph 在 n=0 时会构造非法随机分布；
                        // main 这里直接处理空图，避免触发该问题。
                        if (m != 0) {
                            std::cout << "n = 0 时只能输入 m = 0。\n";
                            break;
                        }
                        input.n = 0;
                    } else {
                        if (n > 46340) {
                            std::cout << "n 过大，请输入不超过 46340 的顶点数。\n";
                            break;
                        }
                        input = IO::randomGraph(n, m, flag != 0);
                    }
                    installGraph(input);
                    break;
                }

                case 4:
                    if (!hasGraph) {
                        std::cout << "当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    IO::printGraph(graph);
                    break;

                case 5: {
                    if (!hasGraph) {
                        std::cout << "当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    const Topo::TopoResult result = Topo::TopoSort(graph);
                    if (result.success) {
                        IO::printResult(result);
                    } else {
                        std::cout << "图中存在环，不存在拓扑序列。\n";
                    }
                    break;
                }

                default:
                    std::cout << "没有这个菜单编号，请重新选择。\n";
                    break;
            }
        } catch (const std::exception& e) {
            std::cout << "操作失败：" << e.what() << '\n';
        }
    }

    return 0;
}