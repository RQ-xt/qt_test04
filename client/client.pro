QT += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = ChatClient
TEMPLATE = app
CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

INCLUDEPATH += $$PWD/../common

SOURCES += \
    main.cpp \
    clientwindow.cpp \
    ../common/logger.cpp

HEADERS += \
    clientwindow.h \
    ../common/logger.h
