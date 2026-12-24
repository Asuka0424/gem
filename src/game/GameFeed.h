#pragma once

#include <QObject>
#include <array>
#include <string>
#include <vector>

#include "core/Gem.h"
#include "core/Pos.h"

// 棋盘边长（与 Board 的 8x8 保持一致）
inline constexpr int boardSize = 8;

// 一轮交换内的动画阶段
enum class Phase {
    Swap,      // 交换
    Return,    // 交换回退
    Match,     // 匹配消除
    Fall,      // 下落与补充
    Shuffle    // 棋盘重排
};

// 一颗宝石的移动轨迹
struct GemMotion {
    Pos from;
    Pos to;
    Gem gem;
};

// 界面使用的棋盘快照
using BoardImage = std::array<std::array<Gem, boardSize>, boardSize>;

// 界面播放的一帧动画
struct BoardFrame {
    Phase phase = Phase::Swap;
    int combo = 0;              // 当前连击轮次，从 1 开始
    std::vector<GemMotion> motions;
    std::vector<Pos> matched;   // 本轮需要消除的格子
    BoardImage after{};         // 本帧结束后的棋盘
    int score = 0;              // 本帧结束后的累计分数
};

// 一次交换结束后的稳定局面
struct GameSnapshot {
    BoardImage board{};
    int score = 0;
    int movesLeft = 0;
    int level = 1;
    int targetScore = 0;
    bool targetReached = false;
    bool targetAnnounced = false;
    bool finished = false;
    bool won = false;
};

// 一次交换产生的整轮动画及最终局面
struct GameTurn {
    std::vector<BoardFrame> frames;
    GameSnapshot settled;
};

// 界面和游戏逻辑之间的接口
class GameFeed : public QObject {
    Q_OBJECT

public:
    explicit GameFeed(QObject* parent = nullptr) : QObject(parent) {}
    virtual ~GameFeed() = default;

    virtual void newGame() = 0;
    virtual void nextLevel() = 0;
    virtual void acknowledgeTarget() = 0;
    virtual bool canUndo() const = 0;
    virtual void undo() = 0;
    virtual void requestSwap(Pos a, Pos b) = 0;
    virtual bool findHint(Pos& a, Pos& b) const = 0;
    virtual bool saveToFile(const std::string& path) const = 0;
    virtual bool loadFromFile(const std::string& path) = 0;

signals:
    void reset(const GameSnapshot& snapshot);
    void turnReady(const GameTurn& turn);
};
