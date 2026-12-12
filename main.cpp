// =====================================================================
// FCAI Board Games - Qt GUI
// CS213 Object Oriented Programming - Assignment 3
// Cairo University, Faculty of Computers and Artificial Intelligence
// =====================================================================

#include "MainWindow.h"

#include <QApplication>
#include <QDir>
#include <QFile>
#include <QFont>
#include <QStyleFactory>

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QApplication::setFont(QFont("Segoe UI", 10));

    // The Word game reads "dic.txt" from the current folder.
    // The build copies it next to the program, so start from there.
    QString app_dir = QCoreApplication::applicationDirPath();
    if (QFile::exists(app_dir + "/dic.txt")) {
        QDir::setCurrent(app_dir);
    }

    MainWindow window;
    window.show();
    return app.exec();
}
