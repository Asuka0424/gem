# 宝石消消乐（C++ / Qt）

![C++](https://img.shields.io/badge/C%2B%2B-17-00599C?logo=cplusplus&logoColor=white) ![Qt](https://img.shields.io/badge/Qt-5.15.2-41CD52?logo=qt&logoColor=white) ![CMake](https://img.shields.io/badge/CMake-064F8C?logo=cmake&logoColor=white) ![MinGW](https://img.shields.io/badge/MinGW-GCC-555555) ![Team](https://img.shields.io/badge/Team-4%20Members-64748B)

一个基于 C++17 和 Qt 5.15.2 的 8×8 三消游戏。核心逻辑不依赖 Qt，可独立编译和测试；界面层通过统一接口与游戏控制器解耦。

## 下载与运行

Windows 64 位免安装版在 [Releases](https://github.com/Asuka0424/gem/releases/latest) 中下载：

1. 下载 `GemCrush_Windows_x64.zip`。
2. 解压到任意目录。
3. 双击 `gem-crush.exe` 运行。

压缩包已包含 Qt 运行库和平台插件，不需要另外安装 Qt。若目录没有写权限，请把整个文件夹放到可写位置再运行；存档会生成在 `gem-crush.exe` 同目录。

## 成员与分工

| 成员 | 角色 | 负责内容 | 主要数据结构 |
| --- | --- | --- | --- |
| 张正鹏（组长） | 架构 / 算法 | 总体架构、匹配检测、级联状态机、连击计分、特殊宝石 | 二维数组、`vector`、`queue` |
| 周璐 | 数据结构负责人 | 棋盘初始化、下落、补充、无解检测、洗牌、撤销 | 二维数组、`stack` |
| 姚楚凡 | 界面与动画 | 主窗口、棋盘绘制、交换/消除/下落动画、HUD、音效 | `deque` 动画帧队列 |
| 周晓璐 | 流程与工程 | 流程状态机、步数与结束判定、存档、CMake、测试、集成、Demo | 状态机、`stack` |

## 功能

- 8×8 棋盘、6 种宝石、交换相邻宝石、三连及以上消除
- 重力下落、顶部补充、连续级联
- 特殊宝石：横向/纵向条纹、炸弹、彩虹
- 连击倍率计分，5 档连击音效
- 关卡目标、达标后继续玩或进入下一关
- 消除提示、撤销上一步
- 存档与读档
- 设置菜单：音效开关、消除提示开关
- 随机棋盘保证无初始三连且至少一步可解

## 架构

```text
core   纯 C++ 数据层：Board / Gem / Pos
algo   纯 C++ 算法层：MatchEngine / ScoreManager / ResolutionEngine
game   游戏控制层：GameController，实现 GameFeed 接口
ui     Qt 界面层：MainWindow / BoardView / AnimationController / SoundPlayer
```

依赖方向：`ui → GameFeed → GameController → algo/core`。`core` 和 `algo` 不依赖 Qt，可直接运行核心测试。

## 核心数据结构

| 结构 | 用途 |
| --- | --- |
| `Gem grid_[8][8]` | 固定棋盘，O(1) 定位 |
| `vector<Pos> cells / runCells` | 保存匹配段，保留交叉信息 |
| `vector<vector<bool>>` | 标记已处理格子，去重 |
| `queue<Pos>` | 特殊效果扩散 BFS |
| `std::stack<GameSnapshot>` | 撤销历史，LIFO |
| `deque<BoardFrame>` | 动画帧队列，队尾入队、队首消费 |
| `GameSnapshot / GameTurn` | 跨层快照和回合帧 |

匹配单轮复杂度为 O(R×C)，8×8 规模下更重视语义清晰、边界简单和可测试性。

## 构建

环境：Qt 5.15.2 MinGW 81、MinGW g++ 8.1、CMake。

```powershell
mkdir build
cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="D:/Qt/5.15.2/mingw81_64"
mingw32-make
.\gem-crush.exe
```

只运行核心测试：

```powershell
cmake --build . --target core_tests
.\core_tests.exe
```

也可以直接执行：

```powershell
powershell -ExecutionPolicy Bypass -File build_core.ps1
```

## 目录结构

```text
src/
├─ core/      Board、Gem、Pos
├─ algo/      MatchEngine、ScoreManager、ResolutionEngine
├─ game/      GameFeed、GameController
├─ ui/        MainWindow、BoardView、AnimationController、SoundPlayer
└─ main.cpp
assets/       图片、音效与 Qt 资源文件
tests/        核心测试
tools/        音效生成脚本
```

## 操作

- 鼠标点击或拖动相邻宝石交换
- 无效交换会退回，不扣步数
- 菜单中可切换音效/提示、撤销、保存/读取
- 达到关卡目标后，可选择继续玩或进入下一关
