#pragma once

#include <vector>

#include "core/Board.h"

// 一组要被消除的格子
struct MatchGroup {
    std::vector<Pos> cells;
    std::vector<Pos> runCells; // 本组完整连续段（含横纵交叉格）
    bool horizontal = true;   // 横向三连还是纵向三连
    int originalLength = 0;   // 原始连续长度（横向与纵向交叉去重前）
};

// 匹配检测：纯计算，不修改棋盘
class MatchEngine {
public:
    // 扫描所有行和列，找出长度 >= 3 的连续同色段
    static std::vector<MatchGroup> findAll(const Board& b);
};
