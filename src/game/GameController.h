#pragma once

#include <QObject>
#include <string>
#include <vector>

#include "algo/MatchEngine.h"
#include "algo/ResolutionEngine.h"
#include "algo/ScoreManager.h"
#include "core/Board.h"
#include "game/GameState.h"

// 游戏总控：把棋盘、算法、界面接起来，对界面只发信号。
class GameController : public QObject {
    Q_OBJECT

public:
    explicit GameController(QObject* parent = nullptr);

    static constexpr int kInitialMoves = 30;

    const Board& board() const { return board_; }
    int score() const { return scoreOffset_ + score_.total(); }
    GameState state() const { return state_; }
    int movesLeft() const { return movesLeft_; }

    // 玩家请求交换相邻两格
    void requestSwap(Pos a, Pos b);
    void newGame();

    // 存档/读档：不依赖 UI，失败时返回 false。
    bool saveToFile(const std::string& path) const;
    bool loadFromFile(const std::string& path);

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
    int movesLeft_ = kInitialMoves;
    int scoreOffset_ = 0;  // 读档恢复的历史分数；后续新增分数仍由 ScoreManager 累计
};
