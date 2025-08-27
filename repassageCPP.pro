QT       += core widgets sql
TEMPLATE  = app
TARGET    = repassageCPP
CONFIG   += c++17

SOURCES += \
    commande.cpp \
    livreur.cpp \
    main.cpp \
    database.cpp \
    mainwindow.cpp

HEADERS += \
    database.h \
    mainwindow.h \
    models/commande.h \
    models/livreur.h

FORMS += \
    mainwindow.ui
