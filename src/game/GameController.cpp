#include "game/GameController.h"

#include <algorithm>
#include <fstream>
#include <sstream>

namespace {

bool adjacent(Pos a, Pos b) {
    const int dr = a.row - b.row;
    const int dc = a.col - b.col;
    return dr * dr + dc * dc == 1;
}

// ResolutionEngine 返回的是 MatchGroup，信号需要展平成格子列表并去重。
std::vector<Pos> flattenCells(const std::vector<MatchGroup>& groups) {
    std::vector<Pos> cells;
    for (const MatchGroup& group : groups) {
        for (Pos p : group.cells) {
            if (std::find(cells.begin(), cells.end(), p) == cells.end())
                cells.push_back(p);
        }
    }
    return cells;
}

bool validGemType(int value) {
    return value >= 0 && value <= kGemTypeCount;  // 0 = Empty
}

bool validSpecial(int value) {
    return value >= 0 && value <= 3;
}

}  // namespace

GameController::GameController(QObject* parent) : QObject(parent) {
    newGame();
}

void GameController::newGame() {
    board_ = Board{};
    score_.reset();
    resolver_.reset();
    state_ = GameState::Idle;
    movesLeft_ = kInitialMoves;
    scoreOffset_ = 0;
    emit scoreChanged(score());
}

void GameController::requestSwap(Pos a, Pos b) {
    if (state_ != GameState::Idle) return;        // 动画中不接受输入
    if (!board_.inside(a) || !board_.inside(b)) return;
    if (!adjacent(a, b)) return;

    board_.swap(a, b);
    emit gemsSwapped(a, b);

    // 先判断交换后有没有形成匹配；没有就把这次交换弹回。
    if (MatchEngine::findAll(board_).empty()) {
        board_.swap(a, b);
        emit gemsSwapped(b, a);
        return;
    }

    // 有效交换：扣一步，进入级联处理。
    --movesLeft_;
    state_ = GameState::Resolving;
    resolver_.reset();

    ResolutionEngine::StepResult result;
    do {
        result = resolver_.step(board_, score_);

        const std::vector<Pos> cells = flattenCells(result.matched);
        if (!cells.empty()) {
            // ScoreManager::combo() 在 addMatch 后是 comboIndex + 1。
            const int comboIndex = score_.combo() - 1;
            emit gemsMatched(cells, comboIndex);
        }

        if (!result.falls.empty()) emit gemsFell(result.falls);
        if (result.gainedScore != 0) emit scoreChanged(score());
    } while (!result.finished);

    state_ = (movesLeft_ <= 0) ? GameState::GameOver : GameState::Idle;
    if (state_ == GameState::GameOver) emit gameOver();
}

bool GameController::saveToFile(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;

    out << "GEMCRUSH_SAVE 1\n";
    out << "score " << score() << '\n';
    out << "moves " << movesLeft_ << '\n';
    out << "state " << static_cast<int>(state_) << '\n';

    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            const Gem g = board_.at(Pos{r, c});
            out << static_cast<int>(g.type) << ' ' << g.special;
            if (r + 1 < Board::kRows || c + 1 < Board::kCols) out << ' ';
        }
        out << '\n';
    }

    return static_cast<bool>(out);
}

bool GameController::loadFromFile(const std::string& path) {
    std::ifstream in(path);
    if (!in) return false;

    std::string magic;
    int version = 0;
    if (!(in >> magic >> version) || magic != "GEMCRUSH_SAVE" || version != 1)
        return false;

    int savedScore = 0;
    int savedMoves = 0;
    int savedState = 0;
    if (!(in >> savedScore >> savedMoves >> savedState)) return false;
    if (savedScore < 0 || savedMoves < 0) return false;
    if (savedState < static_cast<int>(GameState::Idle) ||
        savedState > static_cast<int>(GameState::GameOver))
        return false;

    Board loaded;
    loaded.clear();
    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            int type = 0;
            int special = 0;
            if (!(in >> type >> special)) return false;
            if (!validGemType(type) || !validSpecial(special)) return false;
            loaded.set(Pos{r, c}, Gem{static_cast<GemType>(type), special});
        }
    }

    board_ = loaded;
    scoreOffset_ = savedScore;
    score_.reset();
    resolver_.reset();
    movesLeft_ = savedMoves;

    // 动画状态无法从存档恢复，统一回到 Idle；GameOver 保留。
    state_ = (savedState == static_cast<int>(GameState::GameOver))
                 ? GameState::GameOver
                 : GameState::Idle;

    emit scoreChanged(score());
    return true;
}
