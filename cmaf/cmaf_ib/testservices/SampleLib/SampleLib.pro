include(../../config.pri)

QT       += core dbus
TEMPLATE = lib

TARGET = SampleLib

DESTDIR = $$PROJ_DESTDIR

INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

HEADERS += \
    src/RegisterMetaTypes.h \
    src/SampleLib.h

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/SampleLib.cpp

target.path = $$PREFIX/usr/lib/cmaf
INSTALLS += target

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/SampleLibPid)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/testservices/SampleLib/manifest.json $$DESTDIR/packages/SampleLibPid/manifest.json)$$SEPARATOR
}

