QT += core network gui
CONFIG += console
CONFIG -= app_bundle

TEMPLATE = app

TARGET = server_logic

INCLUDEPATH += $$PWD/../common_files

SOURCES += \
    main.cpp

HEADERS += \
    thread_safe_queue.h \
    udp_logger.h
