#include "MainWindow.h"

#include <QFile>
#include <QMessageBox>
#include <QStackedWidget>

#include "GamePage.h"
#include "GameSession.h"
#include "MenuPage.h"
#include "SetupDialog.h"

MainWindow::MainWindow(QWidget* parent) : QMainWindow(parent) {
    setWindowTitle("Tic-Tac-Toe Arcade");
    setMinimumSize(1000, 680);
    resize(1180, 760);

    stack_ = new QStackedWidget;
    menu_ = new MenuPage;
    game_ = new GamePage;
    stack_->addWidget(menu_);
    stack_->addWidget(game_);
    setCentralWidget(stack_);

    connect(menu_, &MenuPage::gameChosen, this, &MainWindow::openGame);
    connect(game_, &GamePage::backToMenu, this, [this]() { stack_->setCurrentWidget(menu_); });
}

void MainWindow::openGame(const QString& id) {
    auto session = gui::createSession(id.toStdString());
    if (!session) return;
    const gui::GameInfo info = session->info();

    // Word Tic-Tac-Toe loads "dic.txt" from the working directory (main.cpp sets it)
    if (info.needsDictionary && !QFile::exists("dic.txt")) {
        QMessageBox::warning(this, "Dictionary not found",
                             "Word Tic-Tac-Toe needs dic.txt next to the program.\n"
                             "Copy dic.txt into the folder of the executable and try again.");
        return;
    }

    SetupDialog dialog(info, this);
    if (dialog.exec() != QDialog::Accepted) return;

    game_->begin(std::move(session), dialog.player(0), dialog.player(1));
    stack_->setCurrentWidget(game_);
}
