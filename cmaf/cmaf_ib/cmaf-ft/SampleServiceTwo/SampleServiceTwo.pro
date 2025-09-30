include(../../config.pri)

QT       += core dbus
TEMPLATE = lib

TARGET = SampleService

DESTDIR = $$PWD/SampleService

INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

HEADERS += \
    src/RegisterMetaTypes.h \
    src/SampleServiceTwo.h

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/SampleServiceTwo.cpp

target.path = $$PREFIX/usr/lib/cmaf

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$PROJ_ROOT/cmaf-ft/SampleServiceTwo/SampleService)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/cmaf-ft/SampleServiceTwo/manifest.json $$PROJ_ROOT/cmaf-ft/SampleServiceTwo/SampleService/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${ZIP_CMD} $$DESTDIR/testServiceUpgrade_2.zip $$DESTDIR/libSampleService.so.1 $$DESTDIR/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/testServiceUpgrade_2.zip $$PROJ_DESTDIR/resources/)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${REMOVE_CMD} $$DESTDIR)$$SEPARATOR
}

