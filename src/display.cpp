// 图和结果的显示 —— 基础薄弱成员 C 唯一负责的源文件。
// 只需实现下面两个函数，不需要修改其他文件。

#include "io.h"

#include <stdexcept>

namespace BTopo {

void printGraph(const CompressedGraph& graph) {
    (void)graph;
    // TODO(成员C)：按 io.h 中给出的输出样例打印图的 list、h 和各顶点邻接表。
    throw std::runtime_error("TODO(成员C): printGraph 尚未实现");
}

void printResult(const TopoResult& result) {
    (void)result;
    // TODO(成员C)：成功时打印“拓扑序列: ...”，失败时打印“图中存在环，不存在拓扑序列”。
    throw std::runtime_error("TODO(成员C): printResult 尚未实现");
}

} // namespace BTopo
