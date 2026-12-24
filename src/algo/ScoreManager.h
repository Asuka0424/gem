#pragma once

// 计分：基础分 x 连击倍率
class ScoreManager {
public:
    void reset();

    // 读档时恢复历史总分
    void setTotal(int total);

    // matchedCellsLen：本组消除的格子数
    // comboIndex：这是第几连（从 0 开始）
    int addMatch(int matchedCellsLen, int comboIndex);

    int total() const { return total_; }
    int combo() const { return combo_; }

private:
    int total_ = 0;
    int combo_ = 0;
};
