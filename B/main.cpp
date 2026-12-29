#include "graph.h"
#include "io.h"
#include "topo.h"
#ifdef _WIN32
#include <windows.h>
#endif
#include <exception>
#include <iostream>
#include <limits>
#include <sstream>
#include <string>

namespace {
    std::string trim(std::string text) //去掉字符串首尾空白
    {
        const std::string::size_type first=text.find_first_not_of(" \t\r\n");   //第一个非空下标
        if (first==std::string::npos)
        {
            return"";
        }    
        const std::string::size_type last=text.find_last_not_of(" \t\r\n");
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
                 << "  6. 判断拓扑排序是否唯一\n"
                 << "  7. 字典序最小拓扑排序\n"
                 << "  8. 输出所有拓扑序列（最多100种）\n"
                 << "  9. 校验给定序列是否为拓扑序列\n"
                 << " 10. 查找并输出一个环\n"
                 << " 11. 展示图本身（导出dot文件）\n"
                 << " 12. 展示分析过后的图（导出dot文件）\n"
                 << "  0. 退出\n"
                 << "==============================================\n"
                 << "请输入菜单编号: ";
    }
}

int main() {
    #ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
    SetConsoleCP(CP_UTF8);
    #endif
    Graph::CondensationGraph graph;
    bool hasGraph=false;
    auto installGraph=[&](const IO::GraphInput& input)      //用匿名函数根据图参数建图
    {
        graph=Graph::CondensationGraph::FromEdge(input.n,input.edges); //写入外层graph
        hasGraph=true;                                                  //标记已建图
        std::cout<<"\n建图成功.可输入4查看紧缩邻接表。\n";
    };
    for(;;)
    {
        if(hasGraph){
            std::cout <<"\n当前图: n = "<<graph.vertexCount()   //有图就显示点数和边数
                      <<", m="<<graph.edgeCount()<<'\n';
        }else{
            std::cout <<"\n当前还没有载入图。\n";
        }
        showMenu();
        std::string line;
        if(!readLine(line))
        {
            std::cout<<"\n输入结束，程序退出。\n";
            break;
        }
        std::istringstream choiceStream(line);      //字符串输入流
        int choice=-1;
        char extra='\0';
        if(!(choiceStream >> choice)||(choiceStream >> extra)) //没读入数或读入其他字符，避免影响缓冲区
        {
            std::cout<<"无效的菜单编号，请输入一个整数。\n";
            continue;
        }
        try{
            switch (choice)
            {
                case 0:
                    std::cout << "程序已退出。\n";
                    return 0;
                case 1://控制台输入
                {
                    IO::GraphInput input;
                    try{
                        input=IO::readfrompowershall();
                    }catch(const std::exception& e) {//若出问题则捕获
                        std::cout<<"操作失败："<<e.what()<<'\n';
                        if (!std::cin){//若cin有问题
                            std::cin.clear();//清cin状态
                            std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');//清缓冲区
                        }
                        break;
                    }
                    // m>0 时 >> 读完最后一条边后会留下行尾换行，需要清理；
                    // m==0 时 readGraph 的 getline 已经读完第一行，不能再 ignore，
                    // 否则会把接下来输入的菜单编号吞掉。
                    if(!input.edges.empty()){
                        std::cin.ignore(std::numeric_limits<std::streamsize>::max(),'\n');
                    }
                    installGraph(input);
                    break;
                }
                case 2://文件读入
                {
                    std::cout<<"请输入图数据文件路径:";
                    std::string path;
                    if(!readLine(path)){
                        std::cout <<"\n输入结束，程序退出\n";
                        return 0;
                    }
                    path=trim(path);//去空格
                    if(path.empty()){
                        std::cout<<"已取消文件读取\n";//空路径视为取消
                        break;
                    }
                    const IO::GraphInput input=IO::readfromfile(path);
                    installGraph(input);
                    break;
                }
                case 3://随机生成图
                {
                    std::cout<< "请输入 n m flag(flag=1 生成无环图,flag=0 生成可含环图):";
                    std::string params;
                    if (!readLine(params)){
                        std::cout << "\n输入结束，程序退出。\n";
                        return 0;
                    }
                    std::istringstream p(params);
                    int n=0,m=0,flag=0;
                    char extraParam='\0';
                    if(!(p>>n>>m>>flag)||(p>>extraParam)||(flag!=0&&flag!=1))//用字符串输入流解析三个整数
                    {
                        std::cout<<"输入格式错误:请输入三个整数n m flag,且 flag 只能是 0 或 1。\n";
                        break;
                    }
                    IO::GraphInput input;
                    if(n==0)
                    {
                        if(m!=0){
                            std::cout<<"n=0时只能输入m=0。\n";
                            break;
                        }
                        input.n=0;
                    }else{
                        if(n>46340){
                            std::cout<<"n 过大，请输入不超过 46340 的顶点数。\n";//n*(n-1)的int溢出
                            break;
                        }
                        input=IO::randomGraph(n,m,flag!=0);
                    }
                    installGraph(input);
                    break;
                }
                case 4://显示紧缩邻接表
                    if(!hasGraph){
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    IO::printGraph(graph);
                    break;
                case 5://拓扑排序并输出结果
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    const Topo::TopoResult result=Topo::TopoSort(graph);
                    if(result.success)
                    {
                        IO::printResult(result);
                    }else{
                        std::cout<<"图中存在环，不存在拓扑序列。\n";
                    }
                    break;
                }
                case 6://判断拓扑排序是否唯一
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    const Topo::TopoUniqueResult result=Topo::TopoSortUniqueCheck(graph);
                    if(!result.success)
                    {
                        std::cout<<"图中存在环，不存在拓扑排序。\n";
                    }else if(result.unique)
                    {
                        std::cout<<"拓扑排序结果唯一。\n拓扑序列: ";
                        for(int i=0;i<static_cast<int>(result.order.size());i++)std::cout<<result.order[i]<<' ';
                        std::cout<<'\n';
                    }else
                    {
                        std::cout<<"拓扑排序结果不唯一，存在多个拓扑序列。\n其中一个拓扑序列: ";
                        for(int i=0;i<static_cast<int>(result.order.size());i++)std::cout<<result.order[i]<<' ';
                        std::cout<<'\n';
                    }
                    break;
                }
                case 7://字典序最小拓扑排序
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    const Topo::TopoResult result=Topo::TopoSortLexicographic(graph);
                    if(result.success)
                    {
                        std::cout<<"字典序最小";
                        IO::printResult(result);
                    }else{
                        std::cout<<"图中存在环，不存在拓扑序列。\n";
                    }
                    break;
                }
                case 8://输出所有拓扑序列
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    const int LIMIT = 100;
                    const Topo::TopoAllResult result = Topo::TopoSortAll(graph,LIMIT);
                    if(!result.success)
                    {
                        std::cout<<"图中存在环，不存在拓扑序列。\n";
                        break;
                    }
                    if(result.truncated)
                    {
                        std::cout<<"拓扑序列超过 "<<LIMIT<<" 种，下面只显示按字典序排列的前 "<<LIMIT<<" 种：\n";
                    }else{
                        std::cout<<"共有 "<<static_cast<int>(result.orders.size())<<" 种拓扑序列：\n";
                    }
                    for(int i = 0;i < static_cast<int>(result.orders.size());i++)
                    {
                        std::cout<<"["<<(i + 1)<<"] ";
                        if(result.orders[i].empty())std::cout<<"（空序列）";
                        for(int j = 0;j < static_cast<int>(result.orders[i].size());j++)
                        {
                            if(j > 0)std::cout<<' ';
                            std::cout<<result.orders[i][j];
                        }
                        std::cout<<'\n';
                    }
                    if(result.truncated)std::cout<<"（已达到显示上限，还有更多序列未显示）\n";
                    break;
                }
                case 9://校验给定序列是否为拓扑序列
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    std::cout<<"请输入要校验的顶点序列（用空格分隔，共 "
                             <<graph.vertexCount()<<" 个顶点）: ";
                    std::string seqLine;
                    if(!readLine(seqLine)){
                        std::cout<<"\n输入结束，程序退出。\n";
                        return 0;
                    }
                    std::istringstream seqStream(seqLine);
                    std::vector<int> order;
                    std::string token;
                    bool formatOK = true;
                    while(seqStream >> token)
                    {
                        std::istringstream one(token);
                        int value = 0;
                        char extra = '\0';
                        if(!(one >> value) || (one >> extra))
                        {
                            formatOK = false;
                            break;
                        }
                        order.push_back(value);
                    }
                    if(!formatOK)
                    {
                        std::cout<<"输入格式错误：序列只能包含用空格分隔的整数。\n";
                        break;
                    }
                    const Topo::TopoValidateResult check = Topo::ValidateTopologicalOrder(graph,order);
                    if(check.valid)
                    {
                        std::cout<<"该序列是拓扑序列。\n";
                    }else{
                        std::cout<<"该序列不是拓扑序列：\n"<<check.reason<<"\n";
                    }
                    break;
                }
                case 10://查找并输出一个环
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    const Topo::TopoCycleResult result=Topo::FindCycle(graph);
                    if(result.hasCycle)
                    {
                        std::cout<<"找到一个环: ";
                        for(int i=0;i<static_cast<int>(result.cycle.size());i++)
                        {
                            if(i>0)std::cout<<" -> ";
                            std::cout<<result.cycle[i];
                        }
                        std::cout<<'\n';
                    }else{
                        std::cout<<"图中无环，没有可以输出的环。\n";
                    }
                    break;
                }
                case 11://导出普通 DOT 文件
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    std::cout<<"请输入要保存的 DOT 文件路径（例如 graph.dot）: ";
                    std::string path;
                    if(!readLine(path)){
                        std::cout<<"\n输入结束，程序退出。\n";
                        return 0;
                    }
                    path=trim(path);//去掉路径首尾空白
                    if(path.empty()){
                        std::cout<<"已取消导出。\n";
                        break;
                    }
                    if(IO::writeDot(graph,path)){
                        std::cout<<"普通 DOT 文件已保存: "<<path<<'\n';
                        std::cout<<"在 VS Code 中打开该文件，右键选择 Graphviz 预览即可看图。\n";
                    }else{
                        std::cout<<"导出失败：无法写入文件 "<<path<<'\n';
                    }
                    break;
                }
                case 12://导出带分析结果的 DOT 文件
                {
                    if(!hasGraph)
                    {
                        std::cout<<"当前还没有图，请先选择 1、2 或 3 载入图。\n";
                        break;
                    }
                    std::cout<<"请输入要保存的分析 DOT 文件路径（例如 analysis.dot）: ";
                    std::string path;
                    if(!readLine(path)){
                        std::cout<<"\n输入结束，程序退出。\n";
                        return 0;
                    }
                    path=trim(path);//去掉路径首尾空白
                    if(path.empty()){
                        std::cout<<"已取消导出。\n";
                        break;
                    }
                    if(IO::writeAnalysisDot(graph,path)){
                        std::cout<<"带分析结果的 DOT 文件已保存: "<<path<<'\n';
                        std::cout<<"在 VS Code 中打开该文件，右键选择 Graphviz 预览即可看图。\n";
                    }else{
                        std::cout<<"导出失败：无法写入文件 "<<path<<'\n';
                    }
                    break;
                }
                default:
                    std::cout<<"没有这个菜单编号，请重新选择。\n";
                    break;
            }
        }catch(const std::exception& e)
        {
            std::cout<<"操作失败："<<e.what()<<'\n';
        }
    }

    return 0;
}
