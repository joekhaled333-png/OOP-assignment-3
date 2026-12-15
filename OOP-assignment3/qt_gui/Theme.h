// Theme.h : colours and the global style sheet used by every window.
#pragma once

#include <QColor>
#include <QString>

namespace theme {

inline QColor bg()        { return QColor("#0b1220"); }
inline QColor panel()     { return QColor("#131c2e"); }
inline QColor tile()      { return QColor("#1b2740"); }
inline QColor tileHover() { return QColor("#2a3b60"); }
inline QColor text()      { return QColor("#e6edf7"); }
inline QColor muted()     { return QColor("#8da2c0"); }
inline QColor player1()   { return QColor("#ff6b6b"); }  // coral
inline QColor player2()   { return QColor("#ffd166"); }  // amber

inline QString styleSheet() {
    return QString::fromUtf8(R"(
        QWidget { background: #0b1220; color: #e6edf7; font-size: 14px; }
        QLabel { background: transparent; }
        QFrame#side { background: #131c2e; border-radius: 18px; }
        QFrame#playerCard { background: #1b2740; border-radius: 12px; border: 2px solid transparent; }
        QFrame#playerCard[active="true"] { border: 2px solid #4dabf7; }
        QPushButton { background: #22314f; border: none; border-radius: 10px; padding: 10px 16px; font-weight: 600; }
        QPushButton:hover { background: #2d4066; }
        QPushButton:pressed { background: #1a2540; }
        QPushButton:disabled { background: #151e33; color: #4a5b78; }
        QPushButton#primary { background: #4dabf7; color: #07101f; }
        QPushButton#primary:hover { background: #74c0fc; }
        QPushButton[pick="true"] { padding: 0px; border-radius: 8px; font-size: 15px; }
        QPushButton[pick="true"]:checked { background: #4dabf7; color: #07101f; }
        QLineEdit, QComboBox { background: #1b2740; border: 1px solid #2d4066; border-radius: 8px; padding: 8px; }
        QComboBox QAbstractItemView { background: #1b2740; selection-background-color: #4dabf7; selection-color: #07101f; }
        QDialog { background: #0b1220; }
        QMessageBox { background: #0b1220; }
        QScrollArea { border: none; }
        QScrollBar:vertical { background: #0b1220; width: 10px; }
        QScrollBar::handle:vertical { background: #2d4066; border-radius: 5px; min-height: 30px; }
        QScrollBar::add-line:vertical, QScrollBar::sub-line:vertical { height: 0px; }
    )");
}

}  // namespace theme
