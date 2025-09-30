include(../../config.pri)

QT       += core
TEMPLATE = lib

TARGET = TestOnStopStuck

DESTDIR = $$PROJ_DESTDIR/$$TARGET

INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

HEADERS += \
    src/RegisterMetaTypes.h \
    src/TestServiceOnStopStuck.h

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/TestServiceOnStopStuck.cpp

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/lib)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$PROJ_DESTDIR/resources)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/testservices/TestServiceOnStopStuck/manifest.json $$DESTDIR/lib/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/libTestOnStopStuck.so.1.0.0 $$DESTDIR/lib/libTestOnStopStuck.so.1)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${ZIP_CMD} $$DESTDIR/testServiceOnStopStuck.zip $$DESTDIR/lib/libTestOnStopStuck.so.1 $$DESTDIR/lib/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/testServiceOnStopStuck.zip $$PROJ_DESTDIR/resources/)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${REMOVE_CMD} $$DESTDIR)$$SEPARATOR
}



