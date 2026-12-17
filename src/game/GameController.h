#pragma once

#include <QObject>
#include <vector>

#include "algo/MatchEngine.h"
#include "algo/ResolutionEngine.h"
#include "algo/ScoreManager.h"
#include "core/Board.h"
#include "game/GameState.h"

// 游戏总控：把棋盘、算法、界面接起来，对界面只发信号。
// 这是四个人唯一的"接头处"，信号表定死后不要随便改。
class GameController : public QObject {
    Q_OBJECT

public:
    explicit GameController(QObject* parent = nullptr);

    const Board& board() const { return board_; }
    int score() const { return score_.total(); }
    GameState state() const { return state_; }

    // 玩家请求交换相邻两格
    void requestSwap(Pos a, Pos b);
    void newGame();

signals:
    void gemsSwapped(Pos a, Pos b);
    void gemsMatched(std::vector<Pos> cells, int comboIndex);
    void gemsFell(std::vector<FallMove> moves);
    void scoreChanged(int score);
    void gameOver();

private:
    Board board_;
    ScoreManager score_;
    ResolutionEngine resolver_;
    GameState state_ = GameState::Idle;
};
