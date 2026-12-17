#include "core/Board.h"

#include <random>

namespace {

// 全局随机数发生器：固定种子，方便复现问题
std::mt19937& rng() {
    static std::mt19937 gen{20260103u};
    return gen;
}

Gem randomGem() {
    std::uniform_int_distribution<int> dist(1, kGemTypeCount);
    return Gem{static_cast<GemType>(dist(rng())), 0};
}

}  // namespace

Board::Board() {
    // TODO(B)：这里的随机填充会产生初始三连。
    //           正式版要改成"生成时保证初始无三连，且至少存在一步可解"。
    for (int r = 0; r < kRows; ++r) {
        for (int c = 0; c < kCols; ++c) {
            grid_[r][c] = randomGem();
        }
    }
}

bool Board::inside(Pos p) const {
    return p.row >= 0 && p.row < kRows && p.col >= 0 && p.col < kCols;
}

Gem Board::at(Pos p) const {
    if (!inside(p)) return Gem{};
    return grid_[p.row][p.col];
}

void Board::set(Pos p, Gem g) {
    if (!inside(p)) return;
    grid_[p.row][p.col] = g;
}

bool Board::isBlank(Pos p) const {
    return isEmptyGem(at(p));
}

void Board::swap(Pos a, Pos b) {
    if (!inside(a) || !inside(b)) return;
    Gem tmp = grid_[a.row][a.col];
    grid_[a.row][a.col] = grid_[b.row][b.col];
    grid_[b.row][b.col] = tmp;
}

void Board::erase(const std::vector<Pos>& cells) {
    for (Pos p : cells) {
        if (inside(p)) grid_[p.row][p.col] = Gem{};
    }
}

void Board::clear() {
    for (int r = 0; r < kRows; ++r)
        for (int c = 0; c < kCols; ++c) grid_[r][c] = Gem{};
}

std::vector<FallMove> Board::applyGravity() {
    // TODO(B)：每列从下往上收拢非空宝石，记录 from -> to
    return {};
}

std::vector<Pos> Board::refill() {
    // TODO(B)：顶部空位填入随机宝石，返回新出现的位置
    return {};
}

bool Board::hasValidMove() const {
    // TODO(B)：枚举所有相邻交换，试一下看能否形成三连
    return true;   // 占位，否则游戏立刻判死
}

void Board::shuffle() {
    // TODO(B)：重排宝石，直到"无初始三连"且 hasValidMove() 为真
}
