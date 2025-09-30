include(../../config.pri)

QT       += core dbus qml

TEMPLATE = lib
TARGET = SSApp

DESTDIR = $$PWD/QMLAPPTarget


INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf
DEFINES += USE_CMAF

HEADERS += src/RegisterMetaTypes.h \
           src/SSAction.h \
SOURCES += src/RegisterMetaTypes.cpp \
           src/SSAction.cpp \

target.path = $$PREFIX/usr/lib/cmaf

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin/QMLAPPTarget)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin/manifest.json $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin/QMLAPPTarget/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin/main.qml $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin/QMLAPPTarget/main.qml)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin/simplesetup_1_main.jpg $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin/QMLAPPTarget/simplesetup_1_main.jpg)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${ZIP_CMD} $$DESTDIR/testinstallPackageWithPlugin.zip $$DESTDIR/libSSApp.so.1 $$DESTDIR/main.qml $$DESTDIR/manifest.json $$DESTDIR/simplesetup_1_main.jpg)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/testinstallPackageWithPlugin.zip $$PROJ_DESTDIR/resources/)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${REMOVE_CMD} $$DESTDIR)$$SEPARATOR
}


