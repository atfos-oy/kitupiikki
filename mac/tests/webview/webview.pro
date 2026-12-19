!macx: error("This test requires macOS")
QT += widgets network
CONFIG += c++17
TARGET = WebViewTest
INCLUDEPATH += ../../../kitsas
SOURCES += main.cpp
OBJECTIVE_SOURCES += ../../../kitsas/nativewebview.mm
LIBS += -framework WebKit
RESOURCES += test.qrc
