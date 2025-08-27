QT       += core widgets sql
TEMPLATE  = app
TARGET    = repassageCPP
CONFIG   += c++17

SOURCES += \
    main.cpp \
    database.cpp \
    mainwindow.cpp

HEADERS += \
    database.h \
    mainwindow.h

FORMS += \
    mainwindow.ui
