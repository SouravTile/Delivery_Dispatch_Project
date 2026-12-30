QT += core gui widgets network

CONFIG += c++11

TARGET = deliveryDispatch_Client
TEMPLATE = app

SOURCES += \
    livemapwidget.cpp \
    main.cpp \
    mainwindow.cpp \
    networkclient.cpp \
    networkclient.cpp \
    rolemanager.cpp

HEADERS += \
    livemapwidget.h \
    mainwindow.h \
    networkclient.h \
    networkclient.h \
    rolemanager.h

FORMS += \
    mainwindow.ui
