#include <stdexcept>
#include <iostream>
#include <cstdio>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <utility>
#include <vector>
#include"io.h"
#include"fstream"

#ifdef _WIN32
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include<windows.h>
#endif

namespace IO {

namespace {

#ifdef _WIN32
    std::wstring Utf8ToWidePath(const std::string& path){
        if(path.empty())return std::wstring();
        const int size = MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
            path.data(),static_cast<int>(path.size()),nullptr,0);
        if(size <= 0)return std::wstring();
        std::wstring result(static_cast<std::size_t>(size),L'\0');
        MultiByteToWideChar(CP_UTF8,MB_ERR_INVALID_CHARS,
            path.data(),static_cast<int>(path.size()),&result[0],size);
        return result;
    }
#endif

    // 路径按 UTF-8 字符串传入；Windows 下转成宽字符用 _wfopen，避免中文路径乱码。
    bool WriteTextFile(const std::string& path,const std::string& content){
#ifdef _WIN32
        const std::wstring widePath = Utf8ToWidePath(path);
        FILE* file = widePath.empty() ? nullptr : _wfopen(widePath.c_str(),L"wb");
        if(file == nullptr)return false;
        bool ok = std::fwrite(content.data(),1,content.size(),file) == content.size();
        if(std::fclose(file) != 0)ok = false;
        return ok;
#else
        std::ofstream out(path.c_str(),std::ios::binary);
        if(!out)return false;
        out.write(content.data(),static_cast<std::streamsize>(content.size()));
        out.flush();
        return static_cast<bool>(out);
#endif
    }

}

void printGraph(const Graph::CondensationGraph& graph) {
    const int n = graph.vertexCount();
    const int m = graph.edgeCount();
    // 只读访问，避免大图打印前再复制一份 list / h。
    const std::vector<int>& l = graph.list();
    const std::vector<int>& h = graph.h();

    std::cout << "n = " << n << ", m = " << m << '\n';

    std::cout << "list = [";
    for(std::size_t i = 0; i < l.size(); ++i){
        if(i != 0)std::cout << ", ";
        std::cout << l[i];
    }
    std::cout << "]\n";

    std::cout << "h = [";
    for(std::size_t i = 0; i < h.size(); ++i){
        if(i != 0)std::cout << ", ";
        std::cout << h[i];
    }
    std::cout << "]\n";

    // m==0 时每个顶点的邻接区间都是 [0,0)，循环自然只打印空行；
    // 空图 n==0 时上面的 list/h 已经是 [] 和 [0]，这里也不会再输出顶点行。
    for(int i = 0; i < n; ++i){
        std::cout << "顶点 " << i << ": ";
        for(int j = h[i]; j < h[i + 1]; ++j){
            std::cout << l[j] << ' ';
        }
        std::cout << '\n';
    }
}

void printResult(const Topo::TopoResult& result) {
    if(!result.success){
        throw std::runtime_error("图中存在环，不存在拓扑序列");
    }
    std::cout << "拓扑序列: ";
    for(int vertex : result.order)std::cout << vertex << ' ';
    std::cout << '\n';
}

    bool writeDot(const Graph::CondensationGraph& graph , const std::string& path){
        std::ostringstream out;
        
        const int c=graph.vertexCount();
        const auto& list =graph.list();
        const auto& h = graph.h();

            out<<"digraph G {\n";
            out<<"node [shape=point,width=0.1,height=0.1,color=purple];\n";
            out<<"edge [color=orange];\n";
            out<<"rankdir = LR;\n";

            for(int i=0;i<c;i++){out<<i<<" [xlabel=\""<<i<<"\"];\n";}

            for(int i=0;i<c;i++)
            {
                if(h[i]==h[i+1]){
                    out<<i<<";\n";
                    continue;
                }
                for(int j=h[i];j<h[i+1];j++)
                {
                    out<<i<<" -> "<<list[j]<<";\n";
                }
            }

            out<<"}\n";
            return WriteTextFile(path,out.str());
    }

    // 带分析结果的 DOT：
    //   - 无环图：按拓扑层从左到右排列，节点颜色区分层次，
    //             节点第二行显示字典序最小序列中的序号（#1 表示第一个）；
    //   - 有环图：用红色粗线/红色节点高亮 FindCycle 找到的那个环，其余边淡化；
    //   - 图标题同时写明拓扑是否唯一、字典序最小序列或具体的环。
    bool writeAnalysisDot(const Graph::CondensationGraph& graph , const std::string& path){
        std::ostringstream out;

        const int n = graph.vertexCount();
        const auto& list = graph.list();
        const auto& h = graph.h();

        const Topo::TopoUniqueResult uniqueResult = Topo::TopoSortUniqueCheck(graph);
        const Topo::TopoCycleResult cycleResult = Topo::FindCycle(graph);
        const bool isDag = uniqueResult.success;

        // 分析图把同一对顶点的平行边合并成一条，并标注重数：
        // 这样图面保持简洁，也不会像直接去重那样丢失图实际保存的边数。
        std::map<std::pair<int , int>, int> multiplicity;
        for(int u = 0;u < n;u++){
            for(int k = h[u];k < h[u + 1];k++){
                ++multiplicity[std::make_pair(u , list[k])];
            }
        }

        out<<"digraph G {\n";
        out<<"    graph [rankdir=LR, bgcolor=\"white\", fontname=\"Microsoft YaHei\", "
             "fontsize=13, labelloc=t, labeljust=c, pad=0.25];\n";
        out<<"    node [shape=circle, style=filled, fixedsize=true, width=0.72, "
             "height=0.72, fontname=\"Microsoft YaHei\", fontsize=12];\n";
        out<<"    edge [fontname=\"Microsoft YaHei\", fontsize=10, arrowsize=0.7];\n";

        if(isDag && n == 0){
            out<<"    label=\"拓扑排序分析：空图（0 个顶点）\";\n";
        }else if(isDag){
            const Topo::TopoResult lexResult = Topo::TopoSortLexicographic(graph);
            std::vector<int> position(n , 0);
            for(int i = 0;i < n;i++)position[lexResult.order[i]] = i;

            // 计算拓扑层次：level[v] = 起点到 v 经过的最多边数。
            std::vector<int> level(n , 0);
            for(int u : lexResult.order){
                for(int k = h[u];k < h[u + 1];k++){
                    int v = list[k];
                    if(level[v] < level[u] + 1)level[v] = level[u] + 1;
                }
            }
            int maxLevel = 0;
            for(int v = 0;v < n;v++){
                if(level[v] > maxLevel)maxLevel = level[v];
            }
            std::vector<std::vector<int>> layers(static_cast<std::size_t>(maxLevel + 1));
            for(int v = 0;v < n;v++)layers[static_cast<std::size_t>(level[v])].push_back(v);

            // rank=same 让同一层的顶点在图中排成一列（rankdir=LR）。
            for(int l = 0;l <= maxLevel;l++){
                out<<"    { rank=same;";
                for(int v : layers[static_cast<std::size_t>(l)])out<<" "<<v<<";";
                out<<" }\n";
            }

            out<<"    label=\"拓扑排序分析：无环图，拓扑序列";
            if(uniqueResult.unique)out<<"唯一";
            else out<<"不唯一";
            out<<"\\n字典序最小拓扑序列: ";
            for(int i = 0;i < n;i++){
                if(i > 0)out<<" ";
                out<<lexResult.order[i];
            }
            out<<"\";\n";

            static const char* fills[] = {
                "#dbeafe","#dcfce7","#fef9c3","#fee2e2","#ede9fe"
            };
            static const char* borders[] = {
                "#3b82f6","#22c55e","#eab308","#ef4444","#8b5cf6"
            };
            for(int v = 0;v < n;v++){
                int color = level[v] % 5;
                out<<"    "<<v<<" [label=\""<<v<<"\\n#"<<(position[v] + 1)
                   <<"\", fillcolor=\""<<fills[color]<<"\", color=\""
                   <<borders[color]<<"\", penwidth=1.8];\n";
            }

            std::set<std::pair<int , int>> drawn;
            for(int u = 0;u < n;u++){
                for(int k = h[u];k < h[u + 1];k++){
                    int v = list[k];
                    const std::pair<int , int> edge = std::make_pair(u , v);
                    if(!drawn.insert(edge).second)continue;
                    out<<"    "<<u<<" -> "<<v<<" [color=\"#64748b\", penwidth=1.4";
                    if(multiplicity[edge] > 1){
                        out<<", label=\"×"<<multiplicity[edge]<<"\"";
                    }
                    out<<"];\n";
                }
            }
        }else{
            std::vector<bool> inCycle(static_cast<std::size_t>(n) , false);
            std::set<std::pair<int , int>> cycleEdges;
            for(int v : cycleResult.cycle){
                if(0 <= v && v < n)inCycle[static_cast<std::size_t>(v)] = true;
            }
            for(std::size_t i = 0;i + 1 < cycleResult.cycle.size();i++){
                cycleEdges.insert(std::make_pair(cycleResult.cycle[i],cycleResult.cycle[i + 1]));
            }

            out<<"    label=\"拓扑排序分析：图中存在有向环\\n红色高亮环: ";
            for(std::size_t i = 0;i < cycleResult.cycle.size();i++){
                if(i > 0)out<<" -> ";
                out<<cycleResult.cycle[i];
            }
            out<<"\";\n";

            for(int v = 0;v < n;v++){
                if(inCycle[static_cast<std::size_t>(v)]){
                    out<<"    "<<v<<" [label=\""<<v<<"\", fillcolor=\"#fee2e2\", "
                         "color=\"#dc2626\", fontcolor=\"#7f1d1d\", penwidth=2.6];\n";
                }else{
                    out<<"    "<<v<<" [label=\""<<v<<"\", fillcolor=\"#f1f5f9\", "
                         "color=\"#94a3b8\", fontcolor=\"#475569\", penwidth=1.2];\n";
                }
            }

            std::set<std::pair<int , int>> drawn;
            for(int u = 0;u < n;u++){
                for(int k = h[u];k < h[u + 1];k++){
                    int v = list[k];
                    const std::pair<int , int> edge = std::make_pair(u , v);
                    if(!drawn.insert(edge).second)continue;
                    if(cycleEdges.count(edge)){
                        out<<"    "<<u<<" -> "<<v<<" [color=\"#dc2626\", penwidth=3.0";
                    }else{
                        out<<"    "<<u<<" -> "<<v<<" [color=\"#cbd5e1\", penwidth=1.0";
                    }
                    if(multiplicity[edge] > 1){
                        out<<", label=\"×"<<multiplicity[edge]<<"\"";
                    }
                    out<<"];\n";
                }
            }
        }

        out<<"}\n";
        return WriteTextFile(path,out.str());
    }

} // namespace IO
