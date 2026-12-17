#include "game/GameController.h"

GameController::GameController(QObject* parent) : QObject(parent) {
    newGame();
}

void GameController::newGame() {
    board_ = Board{};
    score_.reset();
    resolver_.reset();
    state_ = GameState::Idle;
    emit scoreChanged(score_.total());
}

void GameController::requestSwap(Pos a, Pos b) {
    if (state_ != GameState::Idle) return;        // 动画中不接受输入
    if (!board_.inside(a) || !board_.inside(b)) return;

    // 只允许相邻（上下左右）
    int dr = a.row - b.row;
    int dc = a.col - b.col;
    if (dr * dr + dc * dc != 1) return;

    board_.swap(a, b);
    emit gemsSwapped(a, b);

    // TODO(D)：交换后先判断是否形成匹配。
    //   没有匹配 -> 交换弹回，emit gemsSwapped(b, a)
    //   有匹配   -> state_ = Resolving，循环调用 resolver_.step()
    //              每步 emit gemsMatched / gemsFell，最后回到 Idle
    //              步数 -1，为 0 时 state_ = GameOver 并 emit gameOver()
}
