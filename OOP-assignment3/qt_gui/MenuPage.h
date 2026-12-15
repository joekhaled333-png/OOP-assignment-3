// MenuPage.h : the home screen with one card per game.
#pragma once

#include <QWidget>

class MenuPage : public QWidget {
    Q_OBJECT
public:
    explicit MenuPage(QWidget* parent = nullptr);

signals:
    void gameChosen(const QString& id);
};
