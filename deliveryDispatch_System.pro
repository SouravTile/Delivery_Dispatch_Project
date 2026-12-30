QT += core gui widgets network sql

CONFIG += c++11

TARGET = deliveryDispatch_System
TEMPLATE = app

DEFINES += QT_DEPRECATED_WARNINGS

SOURCES += \
    AnalyticsWidget.cpp \
    databasemanager.cpp \
    dispatcher.cpp \
    driver.cpp \
    main.cpp \
    mainwindow.cpp \
    dispatchmapwidget.cpp \
    networkclient.cpp \
    networkserver.cpp \
    order.cpp \
    pathfinder.cpp \
    rolemanager.cpp \
    routeplanner.cpp \
    simulationengine.cpp \
    towngenerator.cpp

HEADERS += \
    analyticswidget.h \
    databasemanager.h \
    dispatcher.h \
    driver.h \
    mainwindow.h \
    dispatchmapwidget.h \
    networkclient.h \
    networkserver.h \
    order.h \
    pathfinder.h \
    rolemanager.h \
    routeplanner.h \
    simulationengine.h \
    town.h \
    towngenerator.h

FORMS += \
    mainwindow.ui
