// main.cpp : Qt entry point. The games themselves are the unchanged console games.
#include <QApplication>
#include <QCoreApplication>
#include <QDir>
#include <QFile>

#include "MainWindow.h"
#include "Theme.h"

// Word Tic-Tac-Toe reads "dic.txt" from the working directory. Look for it next to the
// executable first, then in a few parent folders (handy when running from an IDE build folder).
static void useDictionaryFolderAsWorkingDirectory() {
    QDir dir(QCoreApplication::applicationDirPath());
    for (int i = 0; i < 4; ++i) {
        if (QFile::exists(dir.filePath("dic.txt"))) {
            QDir::setCurrent(dir.absolutePath());
            return;
        }
        if (!dir.cdUp()) break;
    }
    QDir::setCurrent(QCoreApplication::applicationDirPath());
}

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);
    app.setStyle("Fusion");
    app.setStyleSheet(theme::styleSheet());

    useDictionaryFolderAsWorkingDirectory();

    MainWindow window;
    window.show();
    return app.exec();
}
