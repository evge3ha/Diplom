QT = core network

CONFIG += c++17

win32 {
    CONFIG += console
    LIBS += -lws2_32
}

SOURCES += \
    directorymonitoring.cpp \
    main.cpp \
    network.cpp \
    packetdata.cpp \
    processfile.cpp

HEADERS += \
    directorymonitoring.h \
    network.h \
    packetdata.h \
    processfile.h

# Отключаем предупреждения о deprecated функциях
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000
