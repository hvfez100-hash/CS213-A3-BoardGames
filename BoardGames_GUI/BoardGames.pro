# Plain Win32 project: Qt Creator is only the editor, no Qt libraries are used
TEMPLATE = app
TARGET = BoardGames
CONFIG += c++17 windows
CONFIG -= qt app_bundle
LIBS += -luser32 -lgdi32
QMAKE_LFLAGS += -static
SOURCES += \
    5x5Game.cpp \
    Connect_Four.cpp \
    Diamond.cpp \
    FourByFour_Tic_Tac_Toe.cpp \
    GuiMain.cpp \
    infinity.cpp \
    MemoryXO.cpp \
    Misere.cpp \
    Numerical_Game.cpp \
    Pyramid.cpp \
    SUS.cpp \
    WordGame.cpp
HEADERS += \
    5x5Game.h \
    BoardGame_Framework.h \
    Connect_Four.h \
    Diamond.h \
    FourByFour_Tic_Tac_Toe.h \
    Games.h \
    IGame.h \
    infinity.h \
    MemoryXO.h \
    Misere.h \
    Numerical_Game.h \
    Pyramid.h \
    SUS.h \
    WordGame.h
