#pragma once

#include <cstdint>
#include <vector>

#include "core/Gem.h"
#include "core/Pos.h"

// 一次宝石下落的轨迹，交给界面播动画
struct FallMove {
    Pos from;
    Pos to;
};

// 棋盘：8x8 二维数组的封装。
// 约定：本类只负责数据操作，不碰界面、不发信号、不依赖 Qt。
class Board {
public:
    static constexpr int kRows = 8;
    static constexpr int kCols = 8;

    Board();
    explicit Board(std::uint32_t seed);

    // ---------- 基础访问 ----------
    bool inside(Pos p) const;
    Gem  at(Pos p) const;
    void set(Pos p, Gem g);
    bool isBlank(Pos p) const;   // 该格是否是空格

    // ---------- 数据操作 ----------
    void swap(Pos a, Pos b);
    void erase(const std::vector<Pos>& cells);   // 删除后该格变为 Empty
    void clear();

    // ---------- 以下四个由成员 B 实现 ----------

    // 下落：每列的非空宝石沉到底部，返回下落轨迹
    std::vector<FallMove> applyGravity();

    // 补充：从棋盘顶部把空位填满，返回新宝石出现的位置
    std::vector<Pos> refill();

    // 是否还存在"交换一次就能消除"的走法；没有就需要洗牌
    bool hasValidMove() const;

    // 找出一个有效交换，返回 true 时填入 a、b
    bool findValidMove(Pos& a, Pos& b) const;

    // 洗牌：重新排列所有宝石，保证洗完后没有现成三连、且至少存在一步可解
    void shuffle();

private:
    Gem grid_[kRows][kCols];
};
