#include "io.h"
#include "utf8_path.h"

#include<algorithm>
#include<climits>
#include<cstdio>
#include<fstream>
#include<iostream>
#include<sstream>
#include<random>
#include<stdexcept>
#include<string>
#include<unordered_set>
#include<utility>
#include<vector>

namespace IO{

    namespace{
        // 去掉 UTF-8 文本文件开头可能存在的 BOM（EF BB BF）。
        std::string StripUtf8Bom(const std::string& line){
            if(line.size() >= 3 &&
               static_cast<unsigned char>(line[0]) == 0xEF &&
               static_cast<unsigned char>(line[1]) == 0xBB &&
               static_cast<unsigned char>(line[2]) == 0xBF){
                return line.substr(3);
            }
            return line;
        }

        // 严格解析一整行：必须恰好是两个整数，不能有小数点、字母或多余内容。
        bool ParseTwoInts(const std::string& line,long long& first,long long& second){
            std::istringstream row(line);
            long long a = 0;
            long long b = 0;
            std::string extra;
            if(!(row >> a >> b))return false;
            if(row >> extra)return false;
            first = a;
            second = b;
            return true;
        }

        bool IsBlankLine(const std::string& line){
            return line.find_first_not_of(" \t\r\n\v\f") == std::string::npos;
        }

        // 控制台模式下，首行本身无效时 readGraph 无法确定后面还有多少条边。
        // declaredEdgeCount >= 0 表示首行里的 m 仍可确定，按声明消费 m 行；
        // -1 表示边数未知，此时约定用一个空行结束本次作废的图数据提交。
        void DiscardConsoleHeaderTail(std::istream& in,long long declaredEdgeCount){
            std::string ignored;
            if(declaredEdgeCount >= 0){
                for(long long i = 0;i < declaredEdgeCount;i++){
                    if(!std::getline(in,ignored))break;
                }
                return;
            }

            std::cout << "\n图数据首行有误，本次提交将整体作废。\n"
                         "请另起一个空行结束本次图数据输入并返回菜单（也可直接结束输入）。\n";
            while(std::getline(in,ignored)){
                if(IsBlankLine(ignored))break;
            }
        }

        /*
         * 读入图数据。
         * 第一行是 n m，随后严格按行读取 m 条边（每行恰好 u v）。
         * 如果某条边出错，会把声明的 m 行全部读完再统一报错，避免剩余行
         * 留在输入流里被菜单当成菜单编号。completeFile=true 时（文件读取）
         * 还会拒绝声明边数以外的非空行。
         */
        GraphInput readGraph(std::istream& in,bool completeFile){
            GraphInput g;

            std::string line;
            if(!std::getline(in,line)){
                throw std::runtime_error("输入为空 , 无法读取顶点和边");
            }
            line = StripUtf8Bom(line);

            long long n = 0;
            long long mLong = 0;
            if(!ParseTwoInts(line,n,mLong)){
                if(!completeFile)DiscardConsoleHeaderTail(in,-1);
                throw std::invalid_argument("第一行必须是两个整数 n m");
            }

            // 即使首行的数值不合法，只要 m 是非负 int，仍能按协议消费声明的边行，
            // 防止它们返回菜单后被当成菜单编号。无法确定 m 时改用空行结束本次提交。
            const bool declaredEdgeCountUsable = (mLong >= 0 && mLong <= INT_MAX);
            auto rejectHeader = [&](const std::string& reason){
                if(!completeFile){
                    DiscardConsoleHeaderTail(in,declaredEdgeCountUsable ? mLong : -1);
                }
                throw std::invalid_argument(reason);
            };
            if(n < 0){
                rejectHeader("顶点数不能为负数");
            }
            if(mLong < 0){
                rejectHeader("边数不能为负数");
            }
            if(n > INT_MAX || mLong > INT_MAX){
                rejectHeader("顶点数或边数过大");
            }

            g.n = static_cast<int>(n);
            const int m = static_cast<int>(mLong);
            // m 来自用户输入，只预留一小块初始空间：不能让一个超大的 m
            // 在真正读到边之前就申请巨量内存；合法的大图仍由 vector 自动扩容。
            constexpr std::size_t kInitialReserveLimit = 1u << 20;
            g.edges.reserve(std::min<std::size_t>(
                static_cast<std::size_t>(m), kInitialReserveLimit));

            std::string firstError;
            for(int i = 0;i < m;i++){
                const long long lineNo = static_cast<long long>(i) + 2;
                if(!std::getline(in,line)){
                    if(firstError.empty()){
                        firstError = "第 " + std::to_string(lineNo) + " 行：边的数据不足，还缺少 "
                                   + std::to_string(static_cast<long long>(m) - i) + " 条边";
                    }
                    break;
                }
                if(!firstError.empty()){
                    continue; // 已经记录错误，继续消耗本次声明的剩余边行
                }

                long long u = 0;
                long long v = 0;
                if(!ParseTwoInts(line,u,v)){
                    firstError = "第 " + std::to_string(lineNo) + " 行必须是两个整数 u v";
                    continue;
                }
                if(u < 0 || u >= n || v < 0 || v >= n){
                    firstError = "第 " + std::to_string(lineNo) + " 行顶点编号越界:"
                               + std::to_string(u) + " " + std::to_string(v);
                    continue;
                }
                g.edges.emplace_back(static_cast<int>(u),static_cast<int>(v));
            }

            if(!firstError.empty()){
                throw std::invalid_argument(firstError);
            }

            if(completeFile){
                long long lineNumber = static_cast<long long>(m) + 2;
                while(std::getline(in,line)){
                    if(!IsBlankLine(line)){
                        throw std::invalid_argument("第 " + std::to_string(lineNumber)
                            + " 行：发现声明边数以外的数据");
                    }
                    ++lineNumber;
                }
                if(in.bad()){
                    throw std::runtime_error("读取文件失败");
                }
            }
            return g;
        }
    }

    GraphInput readfrompowershall(){
        std::cout<<"请输入图数据(第一行n m,随后 m 行u v): \n";
        return readGraph(std::cin,false);
    }

    GraphInput readfromfile(const std::string& path){
#ifdef _WIN32
        const std::wstring widePath = Detail::Utf8ToWidePath(path);
        FILE* file = widePath.empty() ? nullptr : _wfopen(widePath.c_str(),L"rb");
        if(file == nullptr){
            throw std::runtime_error("无法打开文件: " + path);
        }
        std::string content;
        char buffer[4096];
        std::size_t got = 0;
        while((got = std::fread(buffer,1,sizeof(buffer),file)) > 0){
            content.append(buffer,got);
        }
        const bool failed = std::ferror(file) != 0;
        std::fclose(file);
        if(failed){
            throw std::runtime_error("读取文件失败: " + path);
        }
        std::istringstream input(content);
        return readGraph(input,true);
#else
        std::ifstream in(path,std::ios::binary);
        if(!in){
            throw std::runtime_error("无法打开文件: " + path);
        }
        return readGraph(in,true);
#endif
    }

    GraphInput randomGraph(int n , int m , bool flag){
        if(n < 0)throw std::invalid_argument("顶点数 n 不能为负数");
        if(m < 0)throw std::invalid_argument("边数 m 不能为负数");

        // 统一采用“简单有向图”的规则：没有自环，也没有重复边。
        // flag=true 时进一步保证无环（只生成排列中从前向后的边）。
        const long long maxEdges = flag
            ? 1LL * n * (n - 1) / 2
            : 1LL * n * (n - 1);
        if(static_cast<long long>(m) > maxEdges){
            throw std::invalid_argument(flag
                ? "无环简单有向图的边数 m 不能超过 n*(n-1)/2"
                : "简单有向图的边数 m 不能超过 n*(n-1)");
        }

        GraphInput g;
        g.n = n;
        if(m == 0)return g;
        g.edges.reserve(static_cast<std::size_t>(m));

        std::mt19937 rng(std::random_device{}());

        // Floyd 抽样：从编号 [0, maxEdges) 中等概率选出 m 个互不相同的编号，
        // 无放回抽样，所以不会生成重复边。
        std::unordered_set<long long> used;
        used.reserve(static_cast<std::size_t>(m) * 2 + 1);
        std::vector<long long> chosen;
        chosen.reserve(static_cast<std::size_t>(m));
        for(long long j = maxEdges - m;j < maxEdges;++j){
            std::uniform_int_distribution<long long> distribution(0,j);
            const long long picked = distribution(rng);
            if(used.insert(picked).second){
                chosen.push_back(picked);
            }else{
                used.insert(j);
                chosen.push_back(j);
            }
        }
        std::shuffle(chosen.begin(),chosen.end(),rng);

        if(flag){
            std::vector<int> perm(static_cast<std::size_t>(n));
            for(int i = 0;i < n;i++)perm[static_cast<std::size_t>(i)] = i;
            std::shuffle(perm.begin(),perm.end(),rng);

            // 把候选边编号 id 还原成排列下标对 (a,b)，其中 a < b。
            for(long long id : chosen){
                long long low = 0;
                long long high = n - 2;
                while(low < high){
                    const long long middle = (low + high + 1) / 2;
                    const long long rowStart = middle * (2LL * n - middle - 1) / 2;
                    if(rowStart <= id)low = middle;
                    else high = middle - 1;
                }
                const long long rowStart = low * (2LL * n - low - 1) / 2;
                const long long b = (low + 1) + (id - rowStart);
                g.edges.emplace_back(perm[static_cast<std::size_t>(low)],
                                     perm[static_cast<std::size_t>(b)]);
            }
        }else{
            // 把编号 id 还原成一对不同的有序顶点 (u,v)，跳过 u==v 的自环。
            for(long long id : chosen){
                const long long u = id / (n - 1);
                long long v = id % (n - 1);
                if(v >= u)v++;
                g.edges.emplace_back(static_cast<int>(u),static_cast<int>(v));
            }
        }

        return g;
    }
}
