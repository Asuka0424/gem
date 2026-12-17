#include "ui/MainWindow.h"

#include "ui/BoardView.h"

MainWindow::MainWindow(GameController* controller, QWidget* parent)
    : QMainWindow(parent) {
    setWindowTitle(QStringLiteral("宝石消消乐"));
    setCentralWidget(new BoardView(controller, this));
    resize(640, 700);

    // TODO(C)：这里加分数栏、步数栏、重开按钮（HudWidget）
}
