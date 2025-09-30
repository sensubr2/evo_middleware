include(../../config.pri)

QT       += core dbus
TEMPLATE = lib

TARGET = generic

DESTDIR = $$PROJ_DESTDIR

DEPENDPATH += $$PWD/

INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

HEADERS += \
    libraryRegisterMetaTypes.h \
    genericservice.h \
    genericdatasource.h

SOURCES += \
    libraryRegisterMetaTypes.cpp \
    genericservice.cpp \
    genericdatasource.cpp


unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/Generic)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/testservices/generic/manifests/generic.manifest $$DESTDIR/packages/Generic/manifest.json)$$SEPARATOR
}

target.path = /usr/lib/cmaf
INSTALLS += target
