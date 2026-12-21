QT += core gui widgets sql multimedia multimediawidgets

CONFIG += c++17
msvc: QMAKE_CXXFLAGS += /utf-8

TARGET = SahaBeach
TEMPLATE = app

SOURCES += \
    main.cpp \
    connexion.cpp \
    client.cpp \
    cameradialog.cpp \
    mainwindow.cpp

HEADERS += \
    connexion.h \
    client.h \
    cameradialog.h \
    mainwindow.h

FORMS += \
    mainwindow.ui
