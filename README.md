# 宝石消消乐（C++ / Qt）

![C++](https://img.shields.io/badge/C%2B%2B-00599C?logo=cplusplus&logoColor=white) ![Qt](https://img.shields.io/badge/Qt-41CD52?logo=qt&logoColor=white) ![CMake](https://img.shields.io/badge/CMake-064F8C?logo=cmake&logoColor=white) ![MinGW](https://img.shields.io/badge/MinGW-GCC-555555) ![Team](https://img.shields.io/badge/Team-4%20Members-64748B)

本项目采用支持四人并行开发的工程结构。核心逻辑不依赖 Qt，算法模块与棋盘模块可独立编译并运行测试；界面模块配置 Qt 环境后即可构建并运行窗口程序。

## 1. 目录结构

```text
gem-crush/
├─ CMakeLists.txt                # 成员 D：构建配置
├─ build_core.ps1                # 无 Qt/CMake 环境下的核心测试脚本
├─ src/
│  ├─ core/                      # 成员 B：数据层（纯 C++，无 Qt 依赖）
│  │  ├─ Pos.h                   # 坐标
│  │  ├─ Gem.h                   # 宝石
│  │  ├─ Board.h/.cpp            # 棋盘及二维数组封装
│  ├─ algo/                      # 成员 A：算法层（纯 C++，无 Qt 依赖）
│  │  ├─ MatchEngine.h/.cpp      # 匹配检测
│  │  ├─ ScoreManager.h/.cpp     # 计分
│  │  └─ ResolutionEngine.h/.cpp # 级联状态机
│  ├─ game/                      # 成员 D：游戏控制层（Qt）
│  │  ├─ GameController.h/.cpp   # 状态机及信号发射
│  │  └─ GameState.h             # 状态枚举
│  ├─ ui/                        # 成员 C：界面层（Qt）
│  │  ├─ MainWindow.h/.cpp
│  │  └─ BoardView.h/.cpp
│  └─ main.cpp
└─ tests/
   └─ test_core.cpp              # 核心测试（无 Qt 依赖）
```

## 2. 开发分工

### 成员 B：棋盘与数据结构

负责目录：`src/core/`。按以下顺序开发：

- [ ] `Board()` 构造函数：初始化棋盘，确保不存在初始三连。
- [ ] `applyGravity()`：将每列非空宝石移动至底部，返回 `FallMove` 下落轨迹。
- [ ] `refill()`：在顶部空位补充新宝石，返回新增宝石的位置。
- [ ] `hasValidMove()`：枚举所有相邻宝石交换操作，判断是否存在能够产生消除的操作。
- [ ] `shuffle()`：重新排列棋盘，确保不存在三连且至少存在一步有效操作。

### 成员 A：匹配与级联算法

负责目录：`src/algo/`。按以下顺序开发：

- [x] `MatchEngine::findAll()`：逐行、逐列检测长度不小于 3 的同色连续区段，对横纵交叉匹配结果去重。
- [x] `ScoreManager::addMatch()`：按照基础分与连击倍率的乘积计算得分。
- [x] `ResolutionEngine::step()`：按匹配、消除、下落、补充的顺序逐步推进级联流程。
- [x] 特殊宝石：四连生成条纹宝石，五连生成彩虹宝石；具体规则由成员 A 制定，并在头文件注释中说明。

### 成员 C：界面与动画

负责目录：`src/ui/`。按以下顺序开发：

- [ ] 在现有静态棋盘绘制基础上完善视觉表现。
- [ ] 接入 `gemsSwapped`、`gemsMatched` 和 `gemsFell` 信号，触发对应动画。
- [ ] `AnimationController`：实现交换、消除和下落动画。
- [ ] HUD：显示分数、步数及重新开始按钮。
- [ ] 实现特效与音效。

### 成员 D：游戏控制与工程维护

负责目录及文件：`src/game/`、`CMakeLists.txt`、`tests/`。

- [ ] `GameController::requestSwap()`：完善交换处理流程，无匹配时回退交换，有匹配时执行级联。
- [ ] 实现步数管理、游戏结束判定及 `gameOver` 信号。
- [ ] 实现存档与读档。
- [ ] 维护 CMake 构建配置，确保各成员提交后项目均可正常编译。
- [ ] 每周三、周五分别进行一次集成。

## 3. 接口约定

`GameController` 仅向界面层发出以下信号：

| 信号 | 触发条件 |
| --- | --- |
| `gemsSwapped(Pos a, Pos b)` | 两格宝石交换完成 |
| `gemsMatched(cells, comboIndex)` | 确定本轮待消除的格子 |
| `gemsFell(moves)` | 提供宝石下落轨迹 |
| `scoreChanged(int)` | 分数发生变化 |
| `gameOver()` | 步数耗尽 |

修改头文件中的函数签名或信号定义时，须于当天通过团队群聊通知全体成员。各模块在接口保持一致的前提下独立开发。

## 4. 构建与运行

### 4.1 仅安装 g++

执行以下命令编译并运行核心测试：

```powershell
powershell -ExecutionPolicy Bypass -File build_core.ps1
```

核心测试通过时输出：

```text
OK: all core tests passed
```

### 4.2 已安装 Qt 和 CMake

```powershell
mkdir build; cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64"
mingw32-make
.\gem-crush.exe
```

## 5. 第一阶段开发目标

四名成员分别完成各自模块的初步开发，于第 3 天进行集成，实现从点击操作到三连匹配、消除及宝石下落的基本流程。

基本流程完成前，暂不开展特殊宝石、音效及存档功能的进一步开发。
