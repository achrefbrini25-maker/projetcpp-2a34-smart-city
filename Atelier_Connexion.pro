QT += core gui widgets sql charts

CONFIG += c++17

TARGET = YourAppName
TEMPLATE = app

SOURCES += \
    equipement.cpp \
    main.cpp \
    mainwindow.cpp \
    connection.cpp

HEADERS += \
    equipement.h \
    mainwindow.h \
    connection.h

FORMS += \
    mainwindow.ui
