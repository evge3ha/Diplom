QT = core network

CONFIG += c++17 console
CONFIG -= app_bundle

SOURCES += \
    main.cpp \
    monitor.cpp \
    processclient.cpp \
    server.cpp

HEADERS += \
    monitor.h \
    processclient.h \
    server.h

TARGET = network_monitor

DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000

CONFIG += debug
QMAKE_CXXFLAGS += -g -O0