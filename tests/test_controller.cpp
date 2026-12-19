// 控制器测试：需要 Qt，只有 CMake 找到 Qt 时才会编译。
#include <cstdio>

#include "game/GameController.h"

static int g_failed = 0;

#define CHECK(...)                                                           \
    do {                                                                     \
        if (!(__VA_ARGS__)) {                                                \
            std::printf("[FAIL] %s:%d  %s\n", __FILE__, __LINE__, #__VA_ARGS__); \
            ++g_failed;                                                      \
        }                                                                    \
    } while (0)

static void testInitialState() {
    GameController c;
    CHECK(c.state() == GameState::Idle);
    CHECK(c.score() == 0);
    CHECK(c.movesLeft() == GameController::kInitialMoves);
}

static void testSaveLoadRoundTrip() {
    const std::string path = "gem_controller_test.save";

    GameController source;
    CHECK(source.saveToFile(path));

    GameController loaded;
    CHECK(loaded.loadFromFile(path));
    CHECK(loaded.score() == source.score());
    CHECK(loaded.movesLeft() == source.movesLeft());
    CHECK(loaded.state() == source.state());

    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            const Pos p{r, c};
            CHECK(loaded.board().at(p).type == source.board().at(p).type);
            CHECK(loaded.board().at(p).special == source.board().at(p).special);
        }
    }

    CHECK(!loaded.loadFromFile("this_file_does_not_exist.save"));
    std::remove(path.c_str());
}

int main() {
    testInitialState();
    testSaveLoadRoundTrip();

    if (g_failed == 0) {
        std::printf("OK: all controller tests passed\n");
        return 0;
    }
    std::printf("FAILED: %d check(s)\n", g_failed);
    return 1;
}
