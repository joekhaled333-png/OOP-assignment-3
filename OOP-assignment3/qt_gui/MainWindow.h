// MainWindow.h : holds the menu page and the game page in a stacked widget.
#pragma once

#include <QMainWindow>

class GamePage;
class MenuPage;
class QStackedWidget;

class MainWindow : public QMainWindow {
    Q_OBJECT
public:
    explicit MainWindow(QWidget* parent = nullptr);

private:
    void openGame(const QString& id);

    QStackedWidget* stack_ = nullptr;
    MenuPage* menu_ = nullptr;
    GamePage* game_ = nullptr;
};
