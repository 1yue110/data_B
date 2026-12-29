# 题目 B 三人自测文件

这些测试文件只用于自测，不计入 `B/` 主程序源码量，也不要和主程序一起编译。

## 文件

| 文件 | 对应成员 | 测试内容 |
|---|---|---|
| `test_core.cpp` | 核心算法（`graph.*`、`topo.*`） | 邻接表构造、栈 Kahn、字典序最小、唯一性、找环、全拓扑序列、序列校验 |
| `test_display.cpp` | 展示与 I/O（`display.*`、`io.*`） | 控制台/文件读入、随机图、打印函数、普通 DOT、分析 DOT |
| `test_main.ps1` | main.cpp 负责人 | 菜单顺序、输入流程、各菜单功能的集成输出、错误恢复 |
| `run_all_tests.ps1` | 全部 | 一次编译并运行三个成员的全部自测 |

## 一键运行

在仓库根目录（`B` 文件夹的上一级）执行：

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File tests/run_all_tests.ps1
```

脚本会把 C++ 测试的临时 exe 编译到系统临时目录，并自动调用 `B/btopo.exe` 做 main 的交互测试。运行前请确保 `B/btopo.exe` 已经是最新版本。

## 单独运行

```powershell
# 核心算法
g++ -std=c++17 -O2 tests/test_core.cpp B/graph.cpp B/topo.cpp -o test_core.exe
.\test_core.exe

# 展示 / IO
g++ -std=c++17 -O2 tests/test_display.cpp B/graph.cpp B/topo.cpp B/io.cpp B/display.cpp -o test_display.exe
.\test_display.exe

# main 菜单交互
powershell -NoProfile -ExecutionPolicy Bypass -File tests/test_main.ps1
```

## 当前测试结果

- `test_core.cpp`：67 项检查，全部通过；
- `test_display.cpp`：56 项检查，全部通过；
- `test_main.ps1`：45 项检查，全部通过。

`test_display.cpp` 和 `test_main.ps1` 会在运行过程中自动创建并清理 `tests/` 下的 `_tmp_*` 临时文件。
