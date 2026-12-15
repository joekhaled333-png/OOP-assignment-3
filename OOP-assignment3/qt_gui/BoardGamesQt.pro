# qmake project: opens directly in Qt Creator, no CMake needed.
QT += widgets
CONFIG += c++17
TEMPLATE = app
TARGET = BoardGamesQt

# the games live in the parent folder (repository root), unchanged
GAMES = $$PWD/..
INCLUDEPATH += $$GAMES $$PWD

SOURCES += \
    main.cpp \
    MainWindow.cpp \
    MenuPage.cpp \
    GamePage.cpp \
    SetupDialog.cpp \
    BoardWidget.cpp \
    GameSession.cpp \
    $$GAMES/5x5_Tic_Tac_Toe.cpp \
    $$GAMES/Diamond.cpp \
    $$GAMES/Four-in-a-row.cpp \
    $$GAMES/FourByFour_Game.cpp \
    $$GAMES/Memory_Game.cpp \
    $$GAMES/Numerical.cpp \
    $$GAMES/Pyramid_Game.cpp \
    $$GAMES/SUS.cpp \
    $$GAMES/Ultimate_Game.cpp \
    $$GAMES/WordTicTacToe.cpp \
    $$files($$GAMES/Mis*re.cpp)   # Misere.cpp (wildcard avoids typing the accented letter)

HEADERS += \
    MainWindow.h \
    MenuPage.h \
    GamePage.h \
    SetupDialog.h \
    BoardWidget.h \
    GameSession.h \
    Theme.h

# Word Tic-Tac-Toe needs dic.txt next to the executable
win32 {
    DIC = $$shell_path($$GAMES/dic.txt)
    DEST = $$shell_path($$OUT_PWD)
    QMAKE_POST_LINK += $$QMAKE_COPY $$DIC $$DEST $$escape_expand(\n\t)
    QMAKE_POST_LINK += $$QMAKE_COPY $$DIC $$shell_path($$OUT_PWD/release) $$escape_expand(\n\t)
    QMAKE_POST_LINK += $$QMAKE_COPY $$DIC $$shell_path($$OUT_PWD/debug)
}
