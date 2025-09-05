QT += core gui widgets charts printsupport sql
CONFIG += c++17
TEMPLATE = app

SOURCES += \
    main.cpp \
    mainwindow.cpp \
    client.cpp \
    commande.cpp \
    livreur.cpp \
    database.cpp

HEADERS += \
    mainwindow.h \
    client.h \
    models/commande.h \
    models/livreur.h \
    database.h

FORMS += \
    mainwindow.ui
