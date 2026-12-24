#include "core/Board.h"

#include <algorithm>
#include <chrono>
#include <cstdint>
#include <random>
#include <vector>

namespace {

// 全局随机数发生器：默认用时间加随机设备播种，每局棋盘自然不同
std::mt19937& rng() {
    static std::mt19937 gen{[] {
        const auto now = std::chrono::high_resolution_clock::now().time_since_epoch().count();
        std::random_device device;
        return static_cast<std::uint32_t>(now) ^ device();
    }()};
    return gen;
}

Gem randomGem() {
    std::uniform_int_distribution<int> dist(1, kGemTypeCount);
    return Gem{static_cast<GemType>(dist(rng())), 0};
}

// 从 p 出发沿 (dr, dc) 向正负两个方向数同色连续段总长度（含 p 自己）
int runLength(const Board& b, Pos p, int dr, int dc) {
    const GemType t = b.at(p).type;
    if (t == GemType::Empty) return 0;      // 空格不参与匹配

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

// p 这一格是否处在一个三连及以上里（横向或纵向）
bool inMatch(const Board& b, Pos p) {
    return runLength(b, p, 0, 1) >= 3 || runLength(b, p, 1, 0) >= 3;
}

bool hasAnyMatch(const Board& b) {
    for (int r = 0; r < Board::kRows; ++r)
        for (int c = 0; c < Board::kCols; ++c)
            if (inMatch(b, Pos{r, c})) return true;
    return false;
}

// 给 (r, c) 挑一颗不会立刻凑成三连的颜色。
// 行优先填充时只需回看左二与上二：右下方尚未生成，
// 任何过当前格、长度 >= 3 的同色段必然向左或向上延伸出两格。
GemType pickWithoutMatch(const Board& b, Pos p) {
    const GemType left1 = (p.col >= 1) ? b.at(Pos{p.row, p.col - 1}).type : GemType::Empty;
    const GemType left2 = (p.col >= 2) ? b.at(Pos{p.row, p.col - 2}).type : GemType::Empty;
    const GemType up1   = (p.row >= 1) ? b.at(Pos{p.row - 1, p.col}).type : GemType::Empty;
    const GemType up2   = (p.row >= 2) ? b.at(Pos{p.row - 2, p.col}).type : GemType::Empty;

    std::uniform_int_distribution<int> dist(1, kGemTypeCount);
    for (int tries = 0; tries < 32; ++tries) {
        const GemType t = static_cast<GemType>(dist(rng()));
        if (t == left1 && t == left2) continue;     // 会和左边两颗连成横三
        if (t == up1 && t == up2) continue;         // 会和上边两颗连成竖三
        return t;
    }

    // 32 次随机都没撞上合法色，逐个枚举兜底（6 种颜色最多被禁 2 种，必有一个可用）
    for (int i = 1; i <= kGemTypeCount; ++i) {
        const GemType t = static_cast<GemType>(i);
        if (t == left1 && t == left2) continue;
        if (t == up1 && t == up2) continue;
        return t;
    }
    return GemType::Red;
}

// 行优先重铺：逐格避让，铺完必然没有任何三连
void fillWithoutMatch(Board& b) {
    b.clear();
    for (int r = 0; r < Board::kRows; ++r)
        for (int c = 0; c < Board::kCols; ++c)
            b.set(Pos{r, c}, Gem{pickWithoutMatch(b, Pos{r, c}), 0});
}

void fillInitial(Board& b) {
    // 生成时保证初始无三连，且至少存在一步可解：不满足就整盘重铺。
    // 8x8 六色盘面重铺失败概率极低，500 次是纯防御上限。
    for (int attempt = 0; attempt < 500; ++attempt) {
        fillWithoutMatch(b);
        if (b.hasValidMove()) return;
    }
    b.shuffle();      // 正常走不到这里，留作最后兜底
}

}  // namespace

Board::Board() {
    fillInitial(*this);
}

Board::Board(std::uint32_t seed) {
    rng().seed(seed);
    fillInitial(*this);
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
    std::vector<FallMove> moves;

    // 每列一次遍历：write 指向下一颗宝石该落到的行，r 自底向上扫描。
    // 两者不相等才说明这颗真的动了，才记一条轨迹。
    for (int c = 0; c < kCols; ++c) {
        int write = kRows - 1;
        for (int r = kRows - 1; r >= 0; --r) {
            const Pos from{r, c};
            if (isBlank(from)) continue;        // 空格直接跳过，不占落点

            const Pos to{write, c};
            if (write != r) {
                // 与落点交换：宝石上去、Empty 下来，避免"先清原位"把值弄丢
                Gem tmp = grid_[write][c];
                grid_[write][c] = grid_[r][c];
                grid_[r][c] = tmp;
                moves.push_back(FallMove{from, to});
            }
            --write;
        }
    }
    return moves;
}

std::vector<Pos> Board::refill() {
    std::vector<Pos> spawned;

    // 收拢之后空位必然是每列顶部连续的一段，自底向上补满即可
    for (int c = 0; c < kCols; ++c) {
        for (int r = kRows - 1; r >= 0; --r) {
            const Pos p{r, c};
            if (!isBlank(p)) continue;

            grid_[r][c] = randomGem();
            spawned.push_back(p);
        }
    }
    return spawned;
}

bool Board::findValidMove(Pos& a, Pos& b) const {
    // 在副本上试探，保证 const 且不留下副作用。
    // 只枚举右邻与下邻，每对相邻格恰好覆盖一次；
    // 稳定盘面上一次交换只动两格，新三连必过其中之一，故只查这两格就够。
    Board tmp = *this;

    for (int r = 0; r < kRows; ++r) {
        for (int c = 0; c < kCols; ++c) {
            const Pos first{r, c};

            if (c + 1 < kCols) {
                const Pos second{r, c + 1};
                tmp.swap(first, second);
                const bool ok = inMatch(tmp, first) || inMatch(tmp, second);
                tmp.swap(first, second);
                if (ok) {
                    a = first;
                    b = second;
                    return true;
                }
            }
            if (r + 1 < kRows) {
                const Pos second{r + 1, c};
                tmp.swap(first, second);
                const bool ok = inMatch(tmp, first) || inMatch(tmp, second);
                tmp.swap(first, second);
                if (ok) {
                    a = first;
                    b = second;
                    return true;
                }
            }
        }
    }
    return false;
}

bool Board::hasValidMove() const {
    Pos a;
    Pos b;
    return findValidMove(a, b);
}

void Board::shuffle() {
    // 先试纯置换：保留原有颜色分布，视觉上就是"同样的宝石重排一遍"
    std::vector<Gem> pool;
    pool.reserve(kRows * kCols);
    for (int r = 0; r < kRows; ++r)
        for (int c = 0; c < kCols; ++c) pool.push_back(grid_[r][c]);

    for (int attempt = 0; attempt < 300; ++attempt) {
        std::shuffle(pool.begin(), pool.end(), rng());

        int k = 0;
        for (int r = 0; r < kRows; ++r)
            for (int c = 0; c < kCols; ++c) grid_[r][c] = pool[k++];

        if (!hasAnyMatch(*this) && hasValidMove()) return;
    }

    // 置换空间里找不到合规排列（例如颜色分布极不均匀），退化为整盘重铺，保证收敛
    for (int attempt = 0; attempt < 500; ++attempt) {
        fillWithoutMatch(*this);
        if (hasValidMove()) return;
    }
}
