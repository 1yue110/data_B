#include <stdexcept>
#include <iostream>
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
        std::ofstream out("data_B.B.dotfile");
        
        const int& c=graph.vertexCount();
        const auto& list =graph.list();
        const auto& h = graph.h();

        if(!out)return false;

            out<<"diagram G {\n";
            out<<"node [shape=circle];\n";
            out<<"edge [color=orange];\n";
            out<<"rankdir = LB;\n";
            for(int i=0;i<c;i++)
            {
                if(i==c-1)
                {
                    for(int j=h[i];j<=h[i+1];j++)
                {
                    out<<i<<" -> "<<list[j]<<";\n";
                }
                }
                else{
                for(int j=h[i];j<h[i+1];j++)
                {
                    out<<i<<" -> "<<list[j]<<";\n";
                }
            }

            out<<"}\n";
            return static_cast<bool>(out);
        }
    }

} // namespace BTopo
