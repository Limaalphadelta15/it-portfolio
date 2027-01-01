QT += core gui quick quickcontrols2 testlib dbus network concurrent
CONFIG += c++17 testcase
TARGET = memclean_tests
TEMPLATE = app

INCLUDEPATH += ../src

HEADERS += ../src/backend.h ../src/sampler.h ../src/theme.h ../src/translator.h
SOURCES += memclean_tests.cpp ../src/backend.cpp ../src/sampler.cpp ../src/theme.cpp ../src/translator.cpp
