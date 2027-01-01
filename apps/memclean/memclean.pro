QT += core gui qml quick quickcontrols2 dbus network concurrent

CONFIG += c++17 release
TARGET = memclean
TEMPLATE = app

HEADERS += \
    src/backend.h \
    src/sampler.h \
    src/theme.h \
    src/translator.h

SOURCES += \
    src/main.cpp \
    src/backend.cpp \
    src/sampler.cpp \
    src/theme.cpp \
    src/translator.cpp

RESOURCES += src/resources.qrc
