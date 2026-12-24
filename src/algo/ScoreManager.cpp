#include "algo/ScoreManager.h"

void ScoreManager::reset() {
    total_ = 0;
    combo_ = 0;
}

void ScoreManager::setTotal(int total) {
    total_ = total;
    combo_ = 0;
}

int ScoreManager::addMatch(int matchedCellsLen, int comboIndex) {
    if (matchedCellsLen <= 0 || comboIndex < 0) return 0;

    // 基础分：每格 10 分
    // 倍率：第 1 连 x1，第 2 连 x1.5，第 3 连 x2，以此类推
    const int base = 10 * matchedCellsLen;
    const int multiplierNumerator = 2 + comboIndex;  // 2/2, 3/2, 4/2 ...
    const int gained = base * multiplierNumerator / 2;

    total_ += gained;
    combo_ = comboIndex + 1;
    return gained;
}
