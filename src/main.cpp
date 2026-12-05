#include "MainWindow.h"

int main(int argc, char *argv[]) {
    QApplication app(argc, argv);
    applyTheme(app, app.palette().color(QPalette::Window).lightness() < 128);
    MainWindow window(
        QStandardPaths::writableLocation(QStandardPaths::DocumentsLocation) +
        "/NoteMakerLibrary");
    window.show();
    window.offerRecovery();
    return app.exec();
}
