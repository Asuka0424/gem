# 宝石消消乐（C++ / Qt）

四人并行开发的工程骨架。**核心逻辑不依赖 Qt**，所以算法组和棋盘组今天就能编译、能跑测试；界面组装上 Qt 后直接出窗口。

---

## 一、目录结构

```
gem-crush/
├─ CMakeLists.txt          # D：构建
├─ build_core.ps1          # 没装 Qt/CMake 时，一行命令跑核心测试
├─ src/
│  ├─ core/                # 成员 B：数据层（纯 C++，无 Qt）
│  │  ├─ Pos.h             #   坐标
│  │  ├─ Gem.h             #   宝石
│  │  ├─ Board.h/.cpp      #   棋盘：二维数组封装
│  ├─ algo/                # 成员 A：算法层（纯 C++，无 Qt）
│  │  ├─ MatchEngine.h/.cpp      # 匹配检测
│  │  ├─ ScoreManager.h/.cpp     # 计分
│  │  └─ ResolutionEngine.h/.cpp # 级联状态机
│  ├─ game/                # 成员 D：总控（Qt）
│  │  ├─ GameController.h/.cpp   #   状态机 + 信号发射
│  │  └─ GameState.h             #   状态枚举
│  ├─ ui/                  # 成员 C：界面（Qt）
│  │  ├─ MainWindow.h/.cpp
│  │  └─ BoardView.h/.cpp
│  └─ main.cpp
└─ tests/
   └─ test_core.cpp        # 核心测试（不依赖 Qt）
```

---

## 二、四个人从哪下手（按文件认领）

### 成员 B — 棋盘与数据结构
认领 `src/core/`，按顺序做：

- [ ] `Board()` 构造函数：生成初始棋盘，**保证没有现成三连**
- [ ] `applyGravity()`：每列非空宝石沉到底，返回 `FallMove` 轨迹
- [ ] `refill()`：顶部空位补新宝石，返回新位置
- [ ] `hasValidMove()`：枚举所有相邻交换，判断是否还存在可消除的一步
- [ ] `shuffle()`：重排到"无三连且可解"

### 成员 A — 匹配与级联算法
认领 `src/algo/`，按顺序做：

- [x] `MatchEngine::findAll()`：逐行逐列扫长度 ≥ 3 的同色段，横纵交叉去重
- [x] `ScoreManager::addMatch()`：基础分 × 连击倍率
- [x] `ResolutionEngine::step()`：匹配 → 消除 → 下落 → 补充，单步推进
- [x] 特殊宝石：四连生成条纹、五连生成彩虹（规则自己定，写进头文件注释）

### 成员 C — 界面与动画
认领 `src/ui/`，按顺序做：

- [ ] 静态棋盘绘制（已给雏形，改美化）
- [ ] 接信号：`gemsSwapped` / `gemsMatched` / `gemsFell` → 播动画
- [ ] `AnimationController`：交换、消除、下落三类动画
- [ ] HUD：分数、步数、重开按钮
- [ ] 特效与音效

### 成员 D — 总控与工程
认领 `src/game/`、`CMakeLists.txt`、`tests/`：

- [ ] `GameController::requestSwap()`：补完"无匹配则弹回、有匹配则跑级联"的流程
- [ ] 步数、结束判定、`gameOver` 信号
- [ ] 存档 / 读档
- [ ] 维护 CMake，保证任何人提交后都能编过
- [ ] 周三、周五各集成一次

---

## 三、接口约定（改了要通知全员）

`GameController` 对界面只发这几个信号：

| 信号 | 什么时候发 |
|---|---|
| `gemsSwapped(Pos a, Pos b)` | 两格交换完成 |
| `gemsMatched(cells, comboIndex)` | 这一轮要消除哪些格 |
| `gemsFell(moves)` | 宝石下落轨迹 |
| `scoreChanged(int)` | 分数变化 |
| `gameOver()` | 步数用完 |

**规则：改头文件里的函数签名或信号，当天在群里说一声。** 不改就能一直各写各的。

---

## 四、怎么编译

### 情况 1：只有 g++（现在的机器）
```powershell
powershell -ExecutionPolicy Bypass -File build_core.ps1
```
编译并运行核心测试，输出 `OK: all core tests passed` 就说明骨架没问题。

### 情况 2：装了 Qt + CMake
```powershell
mkdir build; cd build
cmake .. -G "MinGW Makefiles" -DCMAKE_PREFIX_PATH="C:/Qt/6.x.x/mingw_64"
mingw32-make
.\gem-crush.exe
```

---

## 五、第一步先做到这个

**四个人各写一小块，第 3 天拼起来，让"点一下 → 三连 → 消失 → 落下"跑通。**

在那之前，不要急着加特殊宝石、音效、存档。
