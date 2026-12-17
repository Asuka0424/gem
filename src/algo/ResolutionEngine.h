#pragma once

#include <vector>

#include "algo/MatchEngine.h"
#include "algo/ScoreManager.h"
#include "core/Board.h"

// 级联状态机：每调用一次 step() 走一轮（匹配 -> 消除 -> 下落 -> 补充）。
// 拆成单步是为了让界面能一轮一轮播动画，而不是等整个级联算完再一次性闪。
class ResolutionEngine {
public:
    struct StepResult {
        std::vector<MatchGroup> matched;
        std::vector<FallMove> falls;
        std::vector<Pos> refilled;
        int gainedScore = 0;
        bool finished = true;   // 本轮之后是否已经没有新的匹配
    };

    StepResult step(Board& b, ScoreManager& score);
    void reset();

private:
    int comboIndex_ = 0;
};
