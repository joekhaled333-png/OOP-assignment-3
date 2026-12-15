#include "SetupDialog.h"

#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

#include "Theme.h"

SetupDialog::SetupDialog(const gui::GameInfo& info, QWidget* parent) : QDialog(parent) {
    setWindowTitle("New game");
    setModal(true);
    setMinimumWidth(520);

    auto* root = new QVBoxLayout(this);
    root->setContentsMargins(26, 22, 26, 22);
    root->setSpacing(14);

    auto* title = new QLabel(QString::fromStdString(info.title));
    title->setStyleSheet(QString("font-size:24px;font-weight:800;color:%1;")
                             .arg(QString::fromStdString(info.accent)));
    root->addWidget(title);

    auto* rules = new QLabel(QString::fromStdString(info.rules));
    rules->setWordWrap(true);
    rules->setStyleSheet("color:#8da2c0;");
    root->addWidget(rules);

    auto* grid = new QGridLayout;
    grid->setHorizontalSpacing(12);
    grid->setVerticalSpacing(12);
    grid->setColumnStretch(1, 1);

    for (int i = 0; i < 2; ++i) {
        const QColor c = i == 0 ? theme::player1() : theme::player2();
        auto* label = new QLabel(QString("<span style='color:%1'>&#9679;</span> Player %2 &middot; %3")
                                     .arg(c.name())
                                     .arg(i + 1)
                                     .arg(QString::fromStdString(info.symbolLabel[i])));
        label->setTextFormat(Qt::RichText);

        name_[i] = new QLineEdit;
        type_[i] = new QComboBox;
        type_[i]->addItem("Human", static_cast<int>(gui::Kind::Human));
        type_[i]->addItem("Computer - Random", static_cast<int>(gui::Kind::Random));
        type_[i]->addItem("Computer - Smart AI", static_cast<int>(gui::Kind::Smart));
        type_[i]->setCurrentIndex(i == 0 ? 0 : 2);  // Human vs Smart AI by default
        name_[i]->setText(defaultName(i, player(i).kind));

        connect(name_[i], &QLineEdit::textEdited, this, [this, i]() { edited_[i] = true; });
        connect(type_[i], QOverload<int>::of(&QComboBox::currentIndexChanged), this, [this, i](int) {
            if (!edited_[i]) name_[i]->setText(defaultName(i, player(i).kind));
        });

        grid->addWidget(label, i, 0);
        grid->addWidget(name_[i], i, 1);
        grid->addWidget(type_[i], i, 2);
    }
    root->addLayout(grid);

    auto* buttons = new QHBoxLayout;
    buttons->addStretch(1);
    auto* cancel = new QPushButton("Cancel");
    auto* start = new QPushButton("Start game");
    start->setObjectName("primary");
    start->setDefault(true);
    buttons->addWidget(cancel);
    buttons->addWidget(start);
    root->addLayout(buttons);

    connect(cancel, &QPushButton::clicked, this, &QDialog::reject);
    connect(start, &QPushButton::clicked, this, &QDialog::accept);
}

QString SetupDialog::defaultName(int index, gui::Kind kind) const {
    if (kind == gui::Kind::Human) return QString("Player %1").arg(index + 1);
    return QString("Computer %1").arg(index + 1);
}

gui::PlayerSetup SetupDialog::player(int index) const {
    gui::PlayerSetup s;
    s.kind = static_cast<gui::Kind>(type_[index]->currentData().toInt());
    const QString typed = name_[index]->text().trimmed();
    s.name = (typed.isEmpty() ? defaultName(index, s.kind) : typed).toStdString();
    return s;
}
