#include <stdexcept>
#include <iostream>
#include <set>
#include <string>
#include <utility>
#include <vector>
#include"io.h"
#include"fstream"

namespace IO {

void printGraph(const Graph::CondensationGraph& graph) {
    (void)graph;
    bool k=true;//关于抛错的代码暂时没有完成，暂设一个k用以隔开throw...
    int n=graph.vertexCount();
    int m=graph.edgeCount();
    std::vector<int> l =graph.list();
    std::vector<int> h =graph.h();
    if(k)
    {
    std::cout<<"n = "<<n<<", m = "<<m<<'\n';
    if(n==0){
        std::cout<<"list = []\nh = [0]\n";
    }
    else{
    if(m!=0)
    {std::cout<<"list = [";
    for(int i=0;i<l.size()-1;i++)std::cout<<l[i]<<", ";std::cout<<l[l.size()-1]<<']'<<'\n';
    std::cout<<"h = [";for(int i=0;i<h.size()-1;i++)std::cout<<h[i]<<", ";std::cout<<h[h.size()-1]<<']'<<'\n';
    for(int i=0;i<n;i++)
    {
        std::cout<<"顶点 "<<i<<": ";
        if(h[i+1]-h[i]>0)
        {for(int j=h[i];j<h[i+1];j++)std::cout<<l[j]<<" ";std::cout<<'\n';}
        else std::cout<<'\n';
    }
    }
    else
    {
        std::cout<<"list = []"<<'\n'<<"h = [";
            for(int i=0;i<n;i++)std::cout<<"0, ";
            std::cout<<"0]\n";
        for(int i=0;i<n;i++)std::cout<<"顶点 "<<i<<": "<<'\n';
    }
    }
}
    else{throw std::runtime_error("未输入？");}
}

void printResult(const Topo::TopoResult& result) {
    (void)result;
    if(result.success==true)
    {
        std::cout<<"拓扑序列: ";
        for(int i=0;i<result.order.size();i++)std::cout<<result.order[i]<<' ';
        std::cout<<'\n';
    }
    else{throw std::runtime_error("图中存在环，不存在拓扑序列");}
}

    bool writeDot(const Graph::CondensationGraph& graph , const std::string& path){
        std::ofstream out(path);
        if(!out)return false;
        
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
            return static_cast<bool>(out);
    }

    // 带分析结果的 DOT：
    //   - 无环图：按拓扑层从左到右排列，节点颜色区分层次，
    //             节点第二行显示字典序最小序列中的序号（#1 表示第一个）；
    //   - 有环图：用红色粗线/红色节点高亮菜单 8 找到的那个环，其余边淡化；
    //   - 图标题同时写明拓扑是否唯一、字典序最小序列或具体的环。
    bool writeAnalysisDot(const Graph::CondensationGraph& graph , const std::string& path){
        std::ofstream out(path);
        if(!out)return false;

        const int n = graph.vertexCount();
        const auto& list = graph.list();
        const auto& h = graph.h();

        const Topo::TopoUniqueResult uniqueResult = Topo::TopoSortUniqueCheck(graph);
        const Topo::TopoCycleResult cycleResult = Topo::FindCycle(graph);
        const bool isDag = uniqueResult.success;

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
                    if(!drawn.insert(std::make_pair(u , v)).second)continue;
                    out<<"    "<<u<<" -> "<<v<<" [color=\"#64748b\", penwidth=1.4];\n";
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
                    if(!drawn.insert(std::make_pair(u , v)).second)continue;
                    if(cycleEdges.count(std::make_pair(u , v))){
                        out<<"    "<<u<<" -> "<<v<<" [color=\"#dc2626\", penwidth=3.0];\n";
                    }else{
                        out<<"    "<<u<<" -> "<<v<<" [color=\"#cbd5e1\", penwidth=1.0];\n";
                    }
                }
            }
        }

        out<<"}\n";
        out.flush();
        return static_cast<bool>(out);
    }

} // namespace BTopo
