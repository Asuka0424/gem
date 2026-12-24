// 核心逻辑测试：不依赖 Qt，用 g++ 就能编。
// 运行：powershell -File build_core.ps1   或手动 g++ 编译。
#include <cstdio>
#include <cstdlib>

#include "algo/MatchEngine.h"
#include "algo/ResolutionEngine.h"
#include "algo/ScoreManager.h"
#include "core/Board.h"

static int g_failed = 0;

// 用可变参数，避免 Pos{1, 2} 里的逗号把宏参数拆开
#define CHECK(...)                                                           \
    do {                                                                     \
        if (!(__VA_ARGS__)) {                                                \
            std::printf("[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #__VA_ARGS__); \
            ++g_failed;                                                      \
        }                                                                    \
    } while (0)

static void testPos() {
    CHECK(Pos{1, 2} == Pos{1, 2});
    CHECK(Pos{1, 2} != Pos{2, 1});
}

static void testBoardSeed() {
    Board a(12345u);
    Board b(12345u);

    for (int r = 0; r < Board::kRows; ++r)
        for (int c = 0; c < Board::kCols; ++c)
            CHECK(a.at(Pos{r, c}).type == b.at(Pos{r, c}).type);
}

static void testBoardBasics() {
    Board b;
    b.clear();

    CHECK(b.inside(Pos{0, 0}));
    CHECK(b.inside(Pos{Board::kRows - 1, Board::kCols - 1}));
    CHECK(!b.inside(Pos{-1, 0}));
    CHECK(!b.inside(Pos{Board::kRows, 0}));

    CHECK(b.isBlank(Pos{3, 3}));

    b.set(Pos{3, 3}, Gem{GemType::Red, 0});
    CHECK(b.at(Pos{3, 3}).type == GemType::Red);
    CHECK(!b.isBlank(Pos{3, 3}));
}

static void testSwap() {
    Board b;
    b.clear();
    b.set(Pos{0, 0}, Gem{GemType::Red, 0});
    b.set(Pos{0, 1}, Gem{GemType::Blue, 0});

    b.swap(Pos{0, 0}, Pos{0, 1});
    CHECK(b.at(Pos{0, 0}).type == GemType::Blue);
    CHECK(b.at(Pos{0, 1}).type == GemType::Red);
}

static void testErase() {
    Board b;
    b.clear();
    b.set(Pos{2, 2}, Gem{GemType::Green, 0});
    b.set(Pos{2, 3}, Gem{GemType::Green, 0});
    b.set(Pos{2, 4}, Gem{GemType::Green, 0});

    b.erase({Pos{2, 2}, Pos{2, 3}, Pos{2, 4}});

    CHECK(b.isBlank(Pos{2, 2}));
    CHECK(b.isBlank(Pos{2, 3}));
    CHECK(b.isBlank(Pos{2, 4}));
}

static void testScoreReset() {
    ScoreManager s;
    s.reset();
    CHECK(s.total() == 0);
}

static void testScoreSetTotal() {
    ScoreManager s;
    s.setTotal(123);
    CHECK(s.total() == 123);
}

static void testFindMove() {
    Board b;
    Pos a;
    Pos c;
    CHECK(b.findValidMove(a, c));
}

int main() {
    testPos();
    testBoardSeed();
    testBoardBasics();
    testSwap();
    testErase();
    testScoreReset();
    testScoreSetTotal();
    testFindMove();

    if (g_failed == 0) {
        std::printf("OK: all core tests passed\n");
        return 0;
    }
    std::printf("FAILED: %d check(s)\n", g_failed);
    return 1;
}
