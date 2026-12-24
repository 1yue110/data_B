#include "io.h"

#include<algorithm>
#include<fstream>
#include<sstream>
#include<random>
#include<stdexcept>

namespace IO{

    namespace{
        GraphInput readGraph(std::istream& in){
            GraphInput g;

            std::string line;
            if(!std::getline(in , line)){
                throw std::runtime_error("输入为空 , 无法读取顶点和边");
            }
            std::istringstream first(line);
            int m = 0;
            if(!(first>>g.n>>m)){
                throw std::invalid_argument("第一行必须是两个整数");
            }

            if(g.n < 0){
                throw std::invalid_argument("顶点数不能为负数");
            }
            if(m < 0){
                throw std::invalid_argument("边数不能为负数");
            }

            g.edges.reserve(m);
            for(int i = 0;i < m;i++){
                int u = 0 , v = 0;
                if(!(in>>u>>v)){
                    throw std::invalid_argument("边的数据不足或不是整数");
                }
                if(u < 0 || u >= g.n || v < 0 || v >= g.n){
                    throw std::invalid_argument("顶点编号越界:" + std::to_string(u) + " " + std::to_string(v));
                }
                g.edges.emplace_back(u , v);
            }
            return g;
        }
    }

    GraphInput readfrompowershall(){
        std::cout<<"请输入图数据(第一行n m,随后 m 行u v): \n";
        return readGraph(std::cin);
    }

    GraphInput readfromfile(const std::string& path){
        std::ifstream in(path);
        if(!in){
            throw std::runtime_error("无法打开文件: " + path);
        }
        return readGraph(in);
    }

    GraphInput randomGraph(int n , int m , bool flag){
        if(n < 0)throw std::invalid_argument("顶点数 n 不能为负数");
        if(m < 0)throw std::invalid_argument("边数 m 不能为负数");
        if(m > n * (n - 1)){
            throw std::invalid_argument("边数 m 超过有向图最大边数 n*(n - 1)");
        }

        GraphInput g;
        g.n = n;
        g.edges.reserve(m);

        std::mt19937 rng(std::random_device{}());
        std::uniform_int_distribution<int> vertex(0 , n-1);

        if(flag){
            std::vector<int> perm(n);
            for(int i = 0;i < n;i++)perm[i] = i;
            std::shuffle(perm.begin() , perm.end() , rng);
            for(int i = 0;i < m;i++){
                int a = std::uniform_int_distribution<int>(0 , n -2)(rng);
                int b = std::uniform_int_distribution<int>(a + 1 , n - 1)(rng);
                g.edges.emplace_back(perm[a] , perm[b]);
            }
        }
        else{
            for(int i = 0;i < m;i++){
                g.edges.emplace_back(vertex(rng) , vertex(rng));
            }
        }

        return g;
    }
}
