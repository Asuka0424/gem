#pragma once

#include <QMainWindow>

class GameController;

class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(GameController* controller, QWidget* parent = nullptr);
};
