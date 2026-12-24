#include "algo/MatchEngine.h"

#include <utility>

namespace {

bool sameColor(const Gem& a, const Gem& b) {
    return !isEmptyGem(a) && !isEmptyGem(b) && a.type == b.type;
}

}  // namespace

std::vector<MatchGroup> MatchEngine::findAll(const Board& b) {
    std::vector<MatchGroup> groups;
    std::vector<std::vector<bool>> seen(
        Board::kRows, std::vector<bool>(Board::kCols, false));

    auto scan = [&](bool horizontal) {
        const int lineCount = horizontal ? Board::kRows : Board::kCols;
        const int lineLength = horizontal ? Board::kCols : Board::kRows;

        for (int line = 0; line < lineCount; ++line) {
            int i = 0;
            while (i < lineLength) {
                Pos start = horizontal ? Pos{line, i} : Pos{i, line};
                Gem first = b.at(start);
                if (isEmptyGem(first)) {
                    ++i;
                    continue;
                }

                int j = i + 1;
                while (j < lineLength) {
                    Pos next = horizontal ? Pos{line, j} : Pos{j, line};
                    if (!sameColor(first, b.at(next))) break;
                    ++j;
                }

                const int runLength = j - i;
                if (runLength >= 3) {
                    MatchGroup group;
                    group.horizontal = horizontal;
                    group.originalLength = runLength;

                    for (int k = i; k < j; ++k) {
                        Pos p = horizontal ? Pos{line, k} : Pos{k, line};
                        group.runCells.push_back(p);
                        if (!seen[p.row][p.col]) {
                            seen[p.row][p.col] = true;
                            group.cells.push_back(p);
                        }
                    }

                    if (!group.cells.empty()) groups.push_back(std::move(group));
                }

                i = j;
            }
        }
    };

    scan(true);
    scan(false);
    return groups;
}
