#include "ui/BoardView.h"

#include <QMouseEvent>
#include <QPainter>

#include "core/Board.h"
#include "game/GameController.h"

namespace {

QColor colorOf(GemType t) {
    switch (t) {
        case GemType::Red:    return QColor(230, 70, 70);
        case GemType::Orange: return QColor(240, 150, 50);
        case GemType::Yellow: return QColor(235, 210, 70);
        case GemType::Green:  return QColor(80, 190, 100);
        case GemType::Blue:   return QColor(70, 140, 230);
        case GemType::Purple: return QColor(150, 100, 210);
        case GemType::Empty:  break;
    }
    return QColor(60, 60, 70);
}

}  // namespace

BoardView::BoardView(GameController* controller, QWidget* parent)
    : QWidget(parent), controller_(controller) {
    setMinimumSize(480, 480);

    // TODO(C)：接信号做动画（先只重绘，后面再加 QPropertyAnimation）
    // connect(controller_, &GameController::gemsSwapped, this, [this](Pos, Pos){ update(); });
    // connect(controller_, &GameController::gemsMatched, ...);
    // connect(controller_, &GameController::gemsFell, ...);
}

QRect BoardView::cellRect(Pos p) const {
    const int n = Board::kRows;
    const int side = qMin(width(), height()) - 2 * 12;
    const int cell = side / n;
    const int x0 = (width() - cell * n) / 2;
    const int y0 = (height() - cell * n) / 2;
    return QRect(x0 + p.col * cell, y0 + p.row * cell, cell, cell);
}

Pos BoardView::cellAt(const QPoint& pt) const {
    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            if (cellRect(Pos{r, c}).contains(pt)) return Pos{r, c};
        }
    }
    return Pos{-1, -1};
}

void BoardView::paintEvent(QPaintEvent*) {
    QPainter painter(this);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.fillRect(rect(), QColor(30, 32, 40));

    const Board& b = controller_->board();
    for (int r = 0; r < Board::kRows; ++r) {
        for (int c = 0; c < Board::kCols; ++c) {
            const Pos p{r, c};
            QRect cell = cellRect(p).adjusted(2, 2, -2, -2);

            painter.setBrush(colorOf(b.at(p).type));
            painter.setPen(Qt::NoPen);
            painter.drawRoundedRect(cell, cell.width() * 0.22, cell.height() * 0.22);

            if (hasSelection_ && p == selected_) {
                painter.setBrush(Qt::NoBrush);
                painter.setPen(QPen(Qt::white, 3));
                painter.drawRoundedRect(cell, cell.width() * 0.22, cell.height() * 0.22);
            }
        }
    }
}

void BoardView::mousePressEvent(QMouseEvent* event) {
    const Pos hit = cellAt(event->pos());
    if (hit.row < 0) return;

    if (!hasSelection_) {
        selected_ = hit;
        hasSelection_ = true;
        update();
        return;
    }

    if (hit == selected_) {
        hasSelection_ = false;
        update();
        return;
    }

    controller_->requestSwap(selected_, hit);
    hasSelection_ = false;
    update();
}
