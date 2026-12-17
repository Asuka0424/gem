#pragma once

#include <QWidget>

#include "core/Pos.h"

class GameController;

// 棋盘绘制与鼠标点击。只读 GameController 的数据、只接它的信号。
class BoardView : public QWidget {
    Q_OBJECT

public:
    explicit BoardView(GameController* controller, QWidget* parent = nullptr);

protected:
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;

private:
    QRect cellRect(Pos p) const;
    Pos   cellAt(const QPoint& pt) const;

    GameController* controller_;
    Pos  selected_{0, 0};
    bool hasSelection_ = false;
};
