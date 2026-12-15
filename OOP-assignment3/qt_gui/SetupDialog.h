// SetupDialog.h : choose names and player types before a game starts.
#pragma once

#include <QDialog>

#include "GameSession.h"

class QComboBox;
class QLineEdit;

class SetupDialog : public QDialog {
    Q_OBJECT
public:
    SetupDialog(const gui::GameInfo& info, QWidget* parent = nullptr);

    gui::PlayerSetup player(int index) const;

private:
    QString defaultName(int index, gui::Kind kind) const;

    QLineEdit* name_[2] = {nullptr, nullptr};
    QComboBox* type_[2] = {nullptr, nullptr};
    bool edited_[2] = {false, false};
};
