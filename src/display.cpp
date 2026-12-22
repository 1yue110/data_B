// 图和结果的显示 —— 基础薄弱成员 C 唯一负责的源文件。
// 只需实现下面两个函数，不需要修改其他文件。

#include "io.h"
#include <stdexcept>
#include <iostream>

namespace BTopo {

void printGraph(const CompressedGraph& graph) {
    (void)graph;
    // TODO(成员C)：按 io.h 中给出的输出样例打印图的 list、h 和各顶点邻接表。
    bool k=true;//关于抛错的代码暂时没有完成，暂设一个k用以隔开throw...
    int n=graph.vertexCount();
    int m=graph.edgeCount();
    std::vector<int> l =graph.list();
    std::vector<int> h =graph.h();
    if(k)
    {
    std::cout<<"n = "<<n<<", m = "<<m<<'\n';
    std::cout<<"list = [";
    for(int i=0;i<l.size()-1;i++)std::cout<<l[i]<<", ";std::cout<<l[l.size()-1]<<']'<<'\n';
    std::cout<<"h = [";for(int i=0;i<h.size()-1;i++)std::cout<<h[i]<<", ";std::cout<<h[h.size()-1]<<']'<<'\n';
    std::cout<<"顶点:";
    for(int i=0;i<n-1;i++)
    {
        std::cout<<i<<": ";
        for(int j=h[i];j<h[i+1]-1;j++)std::cout<<l[j]<<", ";
        std::cout<<l[h[i+1]-1]<<'\n'<<"   ";
    }
    std::cout<<n-1<<": ";
        for(int i=h[n-1];i<l.size();i++)std::cout<<l[i]<<", ";
        std::cout<<l[l.size()-1]<<'\n';
}
    else{throw std::runtime_error("TODO(成员C): printGraph 尚未实现");}
}

void printResult(const TopoResult& result) {
    (void)result;
    if(result.success==true)
    {
        for(int i=0;i<result.order.size();i++)std::cout<<result.order[i]<<' ';
        std::cout<<'\n';
    }
    // TODO(成员C)：成功时打印“拓扑序列: ...”，失败时打印“图中存在环，不存在拓扑序列”。
    else{throw std::runtime_error("TODO(成员C): printResult 尚未实现");}
}

} // namespace BTopo
