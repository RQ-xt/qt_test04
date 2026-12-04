QT += core gui network
greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

TARGET = ChatServer
TEMPLATE = app
CONFIG += c++11

DEFINES += QT_DEPRECATED_WARNINGS

QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

INCLUDEPATH += $$PWD/../common

SOURCES += \
    main.cpp \
    serverwindow.cpp \
    sessiontask.cpp \
    ../common/logger.cpp

HEADERS += \
    serverwindow.h \
    sessiontask.h \
    ../common/logger.h \
    ../common/functionjob.h
