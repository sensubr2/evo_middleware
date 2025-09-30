include(../config.pri)

QT       += core dbus
TEMPLATE = lib

TARGET = IweInit

DESTDIR = $$PROJ_DESTDIR

INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH/..
DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

HEADERS += \
    src/RegisterMetaTypes.h \
    src/IweInit.h

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/IweInit.cpp

target.path = $$PREFIX/usr/lib/cmaf
INSTALLS += target

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/browser)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/IweInit/manifest.json $$DESTDIR/packages/browser/manifest.json)$$SEPARATOR
}

