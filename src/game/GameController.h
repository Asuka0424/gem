#pragma once

#include <stack>

#include "algo/ResolutionEngine.h"
#include "algo/ScoreManager.h"
#include "core/Board.h"
#include "game/GameFeed.h"

// 游戏总控：把棋盘、算法和界面接起来。
class GameController final : public GameFeed {
    Q_OBJECT

public:
    explicit GameController(QObject* parent = nullptr);

    static constexpr int kInitialMoves = 30;

    void newGame() override;
    void nextLevel() override;
    void acknowledgeTarget() override;
    bool canUndo() const override;
    void undo() override;
    void requestSwap(Pos a, Pos b) override;
    bool findHint(Pos& a, Pos& b) const override;
    bool saveToFile(const std::string& path) const override;
    bool loadFromFile(const std::string& path) override;

private:
    GameSnapshot snapshot() const;
    BoardImage imageOfBoard() const;

    Board board_;
    ScoreManager score_;
    ResolutionEngine resolver_;
    int movesLeft_ = kInitialMoves;
    int level_ = 1;
    int targetScore_ = 0;
    bool targetAnnounced_ = false;
    bool finished_ = false;
    std::stack<GameSnapshot> history_;
};
