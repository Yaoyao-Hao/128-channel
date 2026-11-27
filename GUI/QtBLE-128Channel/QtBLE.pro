QT       += core gui widgets multimedia
QT       += bluetooth
QT += printsupport
QT += opengl


greaterThan(QT_MAJOR_VERSION, 4): QT += widgets

CONFIG += c++17

QMAKE_CXXFLAGS += -std:c++17 -Zc:__cplusplus -permissive- option

DEFINES += QCUSTOMPLOT_USE_OPENGL

LIBS += -lopengl32 -lglu32

LIBS += "D:/Coding-soft/QT6/6.9.1/msvc2022_64/lib/freeglut.lib"

# SimpleBLE头文件路径
INCLUDEPATH += C:/SimpleBLE/include

# SimpleBLE库文件路径
LIBS += -LC:/SimpleBLE/lib -lsimpleble

# # 针对 MSVC 添加特殊选项
# win32-msvc {
#     QMAKE_CXXFLAGS += /Zc:__cplusplus -permissive- option
# }

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

SOURCES += \
    QtBluetooth/agent.cpp \
    QtBluetooth/blecontroller.cpp \
    QtBluetooth/circularbuffer.cpp \
    QtBluetooth/controller.cpp \
    QtBluetooth/dfumanager.cpp \
    QtBluetooth/service.cpp \
    QtBluetooth/shared_data.cpp \
    QtBluetooth/simpleblecontroller.cpp \
    apdetector.cpp \
    beepgenerator.cpp \
    config.cpp \
    fileprocessor.cpp \
    homegui.cpp \
    main.cpp \
    mainwindow.cpp \
    mylogger.cpp \
    qcustomplot.cpp \
    signalfilter.cpp \
    spikedetector.cpp \
    waitingdialog.cpp

HEADERS += \
    QtBluetooth/agent.h \
    QtBluetooth/blecontroller.h \
    QtBluetooth/circularbuffer.h \
    QtBluetooth/controller.h \
    QtBluetooth/dfumanager.h \
    QtBluetooth/service.h \
    QtBluetooth/shared_data.h \
    QtBluetooth/simpleblecontroller.h \
    apdetector.h \
    beepgenerator.h \
    config.h \
    fileprocessor.h \
    homegui.h \
    mainwindow.h \
    mylogger.h \
    qcustomplot.h \
    signalfilter.h \
    spikedetector.h \
    waitingdialog.h

FORMS += \
    config.ui \
    homegui.ui \
    mainwindow.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES +=

INCLUDEPATH += $$PWD/QsLog
include($$PWD/QsLog/QsLog.pri)
