#include "game/GameController.h"

#include <algorithm>
#include <array>
#include <fstream>

namespace {

BoardImage toImage(const Board& board) {
    BoardImage image{};
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            image[row][col] = board.at(Pos{row, col});
        }
    }
    return image;
}

Board boardFromImage(const BoardImage& image) {
    Board board;
    board.clear();
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            board.set(Pos{row, col}, image[row][col]);
        }
    }
    return board;
}

bool adjacent(Pos a, Pos b) {
    const int dr = a.row - b.row;
    const int dc = a.col - b.col;
    return dr * dr + dc * dc == 1;
}

int targetForLevel(int level) {
    return 600 * level + 300;
}

bool validGemType(int value) {
    return value >= 0 && value <= kGemTypeCount;
}

bool validSpecial(int value) {
    return value >= 0 && value <= 4;
}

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

std::vector<GemMotion> fallMotions(const Board& erased, const Board& afterGravity,
                                   const Board& finalBoard,
                                   const ResolutionEngine::StepResult& result) {
    std::vector<GemMotion> motions;
    motions.reserve(result.falls.size() + result.refilled.size());

    // 已经存在的宝石下落
    for (const FallMove& move : result.falls) {
        motions.push_back(GemMotion{move.from, move.to, erased.at(move.from)});
    }

    // 顶部补充的新宝石从棋盘上方落入对应格
    std::array<int, boardSize> blankCount{};
    for (int row = 0; row < boardSize; ++row) {
        for (int col = 0; col < boardSize; ++col) {
            if (afterGravity.isBlank(Pos{row, col}))
                ++blankCount[col];
        }
    }

    for (Pos p : result.refilled) {
        if (!afterGravity.inside(p) || !afterGravity.isBlank(p))
            continue;

        const Pos from{p.row - blankCount[p.col], p.col};
        motions.push_back(GemMotion{from, p, finalBoard.at(p)});
    }

    return motions;
}

}  // namespace

GameController::GameController(QObject* parent) : GameFeed(parent) {
    newGame();
}

void GameController::newGame() {
    // 上一关达标后再开新局才进入下一关；失败或中途重开都停留在当前关
    if (finished_ && score_.total() >= targetScore_) {
        ++level_;
    }

    board_ = Board{};
    score_.reset();
    resolver_.reset();
    movesLeft_ = kInitialMoves;
    targetScore_ = targetForLevel(level_);
    targetAnnounced_ = false;
    finished_ = false;
    history_ = std::stack<GameSnapshot>{};
    emit reset(snapshot());
}

void GameController::nextLevel() {
    ++level_;
    board_ = Board{};
    score_.reset();
    resolver_.reset();
    movesLeft_ = kInitialMoves;
    targetScore_ = targetForLevel(level_);
    targetAnnounced_ = false;
    finished_ = false;
    history_ = std::stack<GameSnapshot>{};
    emit reset(snapshot());
}

void GameController::acknowledgeTarget() {
    targetAnnounced_ = true;
}

bool GameController::canUndo() const {
    return !history_.empty();
}

void GameController::undo() {
    if (history_.empty()) return;

    const GameSnapshot previous = history_.top();
    history_.pop();

    board_ = boardFromImage(previous.board);
    score_.reset();
    score_.setTotal(previous.score);
    resolver_.reset();
    movesLeft_ = previous.movesLeft;
    level_ = previous.level;
    targetScore_ = previous.targetScore;
    targetAnnounced_ = previous.targetAnnounced;
    finished_ = previous.finished;
    emit reset(snapshot());
}

void GameController::requestSwap(Pos a, Pos b) {
    if (finished_) return;
    if (!board_.inside(a) || !board_.inside(b)) return;
    if (!adjacent(a, b)) return;

    GameTurn turn;
    const GameSnapshot before = snapshot();
    const int scoreBefore = score_.total();

    // 交换帧：通知界面播放交换动画
    BoardFrame swapFrame;
    swapFrame.phase = Phase::Swap;
    swapFrame.combo = 0;
    swapFrame.score = scoreBefore;
    swapFrame.motions.push_back(GemMotion{a, b, board_.at(a)});
    swapFrame.motions.push_back(GemMotion{b, a, board_.at(b)});
    board_.swap(a, b);
    swapFrame.after = imageOfBoard();
    turn.frames.push_back(swapFrame);

    // 没有匹配：交换回退，不扣步数
    if (MatchEngine::findAll(board_).empty()) {
        BoardFrame returnFrame;
        returnFrame.phase = Phase::Return;
        returnFrame.combo = 0;
        returnFrame.score = scoreBefore;
        returnFrame.motions.push_back(GemMotion{b, a, board_.at(b)});
        returnFrame.motions.push_back(GemMotion{a, b, board_.at(a)});
        board_.swap(a, b);
        returnFrame.after = imageOfBoard();
        turn.frames.push_back(returnFrame);
        turn.settled = snapshot();
        emit turnReady(turn);
        return;
    }

    // 有效交换：先把上一局面压入撤销栈，再扣步并逐轮推进级联
    history_.push(before);
    --movesLeft_;
    resolver_.reset();

    int combo = 1;
    while (true) {
        const Board beforeStep = board_;
        const ResolutionEngine::StepResult result = resolver_.step(board_, score_);
        if (result.matched.empty()) break;

        const std::vector<Pos> cells = flattenCells(result.matched);

        // 先得到“只消除、尚未下落”的棋盘，供消除动画结束后的棋盘快照使用
        Board erased = beforeStep;
        erased.erase(cells);

        BoardFrame matchFrame;
        matchFrame.phase = Phase::Match;
        matchFrame.combo = combo;
        matchFrame.score = score_.total();
        matchFrame.matched = cells;
        matchFrame.after = toImage(erased);
        turn.frames.push_back(matchFrame);

        // 消除之后、补充之前，先算重力结果，用它判断哪些位置是新补的宝石
        Board afterGravity = erased;
        afterGravity.applyGravity();

        BoardFrame fallFrame;
        fallFrame.phase = Phase::Fall;
        fallFrame.combo = combo;
        fallFrame.score = score_.total();
        fallFrame.motions = fallMotions(erased, afterGravity, board_, result);
        fallFrame.after = imageOfBoard();
        turn.frames.push_back(fallFrame);

        if (result.finished) break;
        ++combo;
    }

    // 没有可用走法时重排棋盘
    if (movesLeft_ > 0 && !board_.hasValidMove()) {
        board_.shuffle();

        BoardFrame shuffleFrame;
        shuffleFrame.phase = Phase::Shuffle;
        shuffleFrame.combo = 0;
        shuffleFrame.score = score_.total();
        shuffleFrame.after = imageOfBoard();
        turn.frames.push_back(shuffleFrame);
    }

    finished_ = (movesLeft_ <= 0);
    turn.settled = snapshot();
    emit turnReady(turn);
}

bool GameController::findHint(Pos& a, Pos& b) const {
    return board_.findValidMove(a, b);
}

bool GameController::saveToFile(const std::string& path) const {
    std::ofstream out(path);
    if (!out) return false;

    out << "GEMCRUSH_SAVE 2\n";
    out << "score " << score_.total() << '\n';
    out << "moves " << movesLeft_ << '\n';
    out << "level " << level_ << '\n';
    out << "target " << targetScore_ << '\n';
    out << "finished " << (finished_ ? 1 : 0) << '\n';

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
    if (!(in >> magic >> version) || magic != "GEMCRUSH_SAVE" || version != 2)
        return false;

    int savedScore = 0;
    int savedMoves = 0;
    int savedLevel = 0;
    int savedTarget = 0;
    int savedFinished = 0;
    std::string field;
    if (!(in >> field >> savedScore) || field != "score") return false;
    if (!(in >> field >> savedMoves) || field != "moves") return false;
    if (!(in >> field >> savedLevel) || field != "level") return false;
    if (!(in >> field >> savedTarget) || field != "target") return false;
    if (!(in >> field >> savedFinished) || field != "finished") return false;
    if (savedScore < 0 || savedMoves < 0 || savedLevel < 1 || savedTarget < 0)
        return false;
    if (savedFinished != 0 && savedFinished != 1) return false;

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
    score_.reset();
    score_.setTotal(savedScore);
    resolver_.reset();
    movesLeft_ = savedMoves;
    level_ = savedLevel;
    targetScore_ = savedTarget;
    targetAnnounced_ = false;
    finished_ = (savedFinished != 0);
    history_ = std::stack<GameSnapshot>{};

    emit reset(snapshot());
    return true;
}

GameSnapshot GameController::snapshot() const {
    GameSnapshot snapshot;
    snapshot.board = imageOfBoard();
    snapshot.score = score_.total();
    snapshot.movesLeft = movesLeft_;
    snapshot.level = level_;
    snapshot.targetScore = targetScore_;
    snapshot.targetReached = score_.total() >= targetScore_;
    snapshot.targetAnnounced = targetAnnounced_;
    snapshot.finished = finished_;
    snapshot.won = finished_ && score_.total() >= targetScore_;
    return snapshot;
}

BoardImage GameController::imageOfBoard() const {
    return toImage(board_);
}
