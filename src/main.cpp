#include <QApplication>

#include "game/GameController.h"
#include "ui/MainWindow.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    GameController controller;
    MainWindow window(&controller);
    window.show();

    return app.exec();
}
