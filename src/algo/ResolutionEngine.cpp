#include "algo/ResolutionEngine.h"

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

int runLength(const Board& b, Pos p, int dr, int dc) {
    const GemType t = b.at(p).type;
    if (t == GemType::Empty) return 0;

    int n = 1;
    for (int k = 1;; ++k) {
        const Pos q{p.row + dr * k, p.col + dc * k};
        if (!b.inside(q) || b.at(q).type != t) break;
        ++n;
    }
    for (int k = 1;; ++k) {
        const Pos q{p.row - dr * k, p.col - dc * k};
        if (!b.inside(q) || b.at(q).type != t) break;
        ++n;
    }
    return n;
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

    // 特殊宝石规则：
    //   五连及以上 -> 彩虹宝石（special=3）
    //   T/L 横纵交叉 -> 炸弹（special=2）
    //   四连 -> 条纹（横向 special=1，纵向 special=4）
    std::vector<std::vector<bool>> crossMask(
        Board::kRows, std::vector<bool>(Board::kCols, false));
    for (const MatchGroup& group : matches) {
        for (Pos p : group.runCells) {
            if (runLength(b, p, 0, 1) >= 3 && runLength(b, p, 1, 0) >= 3)
                crossMask[p.row][p.col] = true;
        }
    }

    std::vector<SpecialPlan> plans;
    auto addPlan = [&](Pos pos, GemType type, int special) {
        for (const SpecialPlan& plan : plans) {
            if (plan.pos == pos) return;
        }
        plans.push_back({pos, type, special});
    };

    // 五连及以上优先生成彩虹
    for (const MatchGroup& group : matches) {
        if (group.originalLength >= 5 && !group.cells.empty()) {
            const Pos pos = group.cells.front();
            const Gem source = b.at(pos);
            if (!isEmptyGem(source)) addPlan(pos, source.type, 3);
        }
    }

    // 每个 T/L 交叉连通块生成一颗炸弹
    std::vector<std::vector<bool>> visited(
        Board::kRows, std::vector<bool>(Board::kCols, false));
    for (int row = 0; row < Board::kRows; ++row) {
        for (int col = 0; col < Board::kCols; ++col) {
            if (!crossMask[row][col] || visited[row][col]) continue;

            const Pos first{row, col};
            const Gem source = b.at(first);
            std::queue<Pos> flood;
            flood.push(first);
            visited[row][col] = true;

            while (!flood.empty()) {
                const Pos p = flood.front();
                flood.pop();

                const Pos next[4] = {
                    Pos{p.row + 1, p.col}, Pos{p.row - 1, p.col},
                    Pos{p.row, p.col + 1}, Pos{p.row, p.col - 1},
                };
                for (Pos q : next) {
                    if (!b.inside(q) || visited[q.row][q.col] || !crossMask[q.row][q.col])
                        continue;
                    visited[q.row][q.col] = true;
                    flood.push(q);
                }
            }

            if (!isEmptyGem(source)) addPlan(first, source.type, 2);
        }
    }

    // 四连生成条纹，横纵交叉的四连让位给炸弹
    for (const MatchGroup& group : matches) {
        if (group.originalLength != 4 || group.cells.empty()) continue;

        const Pos pos = group.cells.front();
        const Gem source = b.at(pos);
        if (isEmptyGem(source)) continue;

        bool partOfCross = false;
        for (Pos p : group.runCells) {
            if (crossMask[p.row][p.col]) {
                partOfCross = true;
                break;
            }
        }
        if (partOfCross) continue;

        addPlan(pos, source.type, group.horizontal ? 1 : 4);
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
        } else if (gem.special == 4) {
            for (int r = 0; r < Board::kRows; ++r) addCell(Pos{r, p.col});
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

    // 特殊宝石先放回消除后的格子，再随重力一起下落，避免覆盖补充的新宝石。
    for (const SpecialPlan& plan : plans) {
        b.set(plan.pos, Gem{plan.type, plan.special});
    }

    result.falls = b.applyGravity();
    result.refilled = b.refill();

    result.finished = MatchEngine::findAll(b).empty();
    comboIndex_ = result.finished ? 0 : comboIndex_ + 1;
    return result;
}

void ResolutionEngine::reset() {
    comboIndex_ = 0;
}
