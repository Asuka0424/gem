#include "algo/ResolutionEngine.h"

#include <algorithm>
#include <queue>

namespace {

struct SpecialPlan {
    Pos pos;
    GemType type;
    int special;
};

bool isSameColor(const Gem& a, const Gem& b) {
    return !isEmptyGem(a) && !isEmptyGem(b) && a.type == b.type;
}

}  // namespace

ResolutionEngine::StepResult ResolutionEngine::step(Board& b, ScoreManager& score) {
    StepResult result;

    const std::vector<MatchGroup> matches = MatchEngine::findAll(b);
    if (matches.empty()) {
        comboIndex_ = 0;
        result.finished = true;
        return result;
    }
    result.matched = matches;

    // 四连生成条纹宝石（special=1）；五连及以上生成彩虹宝石（special=3）。
    // 条纹被消除时清除其所在整行；彩虹被消除时清除场上所有同色宝石；
    // special=2 炸弹（预留给后续扩展）被消除时清除周围 3x3。
    std::vector<SpecialPlan> plans;
    for (const MatchGroup& group : matches) {
        if (group.originalLength >= 4 && !group.cells.empty()) {
            Pos pos = group.cells.front();
            Gem source = b.at(pos);
            if (!isEmptyGem(source)) {
                plans.push_back({
                    pos,
                    source.type,
                    group.originalLength >= 5 ? 3 : 1,
                });
            }
        }
    }

    // 先收集所有匹配格，再按特殊宝石效果扩展。
    std::vector<std::vector<bool>> toClear(
        Board::kRows, std::vector<bool>(Board::kCols, false));
    std::vector<std::vector<bool>> matchedMask(
        Board::kRows, std::vector<bool>(Board::kCols, false));
    std::queue<Pos> q;

    auto addCell = [&](Pos p) {
        if (!b.inside(p) || toClear[p.row][p.col]) return;
        toClear[p.row][p.col] = true;
        q.push(p);
    };

    for (const MatchGroup& group : matches) {
        for (Pos p : group.cells) {
            if (!b.inside(p)) continue;
            matchedMask[p.row][p.col] = true;
            addCell(p);
        }
    }

    while (!q.empty()) {
        Pos p = q.front();
        q.pop();

        Gem gem = b.at(p);
        if (gem.special == 0) continue;

        if (gem.special == 1) {
            for (int c = 0; c < Board::kCols; ++c) addCell(Pos{p.row, c});
        } else if (gem.special == 2) {
            for (int dr = -1; dr <= 1; ++dr) {
                for (int dc = -1; dc <= 1; ++dc) {
                    addCell(Pos{p.row + dr, p.col + dc});
                }
            }
        } else if (gem.special == 3) {
            for (int r = 0; r < Board::kRows; ++r) {
                for (int c = 0; c < Board::kCols; ++c) {
                    Pos other{r, c};
                    if (isSameColor(gem, b.at(other))) addCell(other);
                }
            }
        }
    }

    std::vector<Pos> clearCells;
    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            if (toClear[r][c]) clearCells.push_back(Pos{r, c});
        }
    }

    // 把特殊效果额外炸掉的格子也交给界面播动画。
    MatchGroup extra;
    extra.horizontal = true;
    for (Pos p : clearCells) {
        if (!matchedMask[p.row][p.col]) extra.cells.push_back(p);
    }
    if (!extra.cells.empty()) result.matched.push_back(extra);

    result.gainedScore = score.addMatch(
        static_cast<int>(clearCells.size()), comboIndex_);

    b.erase(clearCells);
    result.falls = b.applyGravity();
    result.refilled = b.refill();

    // 四连/五连产生的特殊宝石放在本轮消除的位置上。
    for (const SpecialPlan& plan : plans) {
        b.set(plan.pos, Gem{plan.type, plan.special});
        if (std::find(result.refilled.begin(), result.refilled.end(), plan.pos)
            == result.refilled.end()) {
            result.refilled.push_back(plan.pos);
        }
    }

    result.finished = MatchEngine::findAll(b).empty();
    comboIndex_ = result.finished ? 0 : comboIndex_ + 1;
    return result;
}

void ResolutionEngine::reset() {
    comboIndex_ = 0;
}
