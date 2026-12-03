QT = core network

CONFIG += c++17

SOURCES += \
    main.cpp \
    packetdata.cpp \
    server.cpp

HEADERS += \
    packetdata.h \
    server.h

# Отключаем предупреждения о deprecated функциях
DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000
