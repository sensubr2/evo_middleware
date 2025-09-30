include(../../config.pri)

QT       += core
TEMPLATE = lib

TARGET = TestAppSeqInstalledService

DESTDIR = $$PROJ_DESTDIR/$$TARGET

INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

HEADERS += \
    src/RegisterMetaTypes.h \
    src/TestAppSeqInstalledService.h

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/TestAppSeqInstalledService.cpp

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/lib1)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/lib2)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$PROJ_DESTDIR/resources)$$SEPARATOR

    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/testservices/TestAppSeqInstalledService/manifest_v1.json $$DESTDIR/lib1/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/testservices/TestAppSeqInstalledService/manifest_v2.json $$DESTDIR/lib2/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/libTestAppSeqInstalledService.so.1.0.0 $$DESTDIR/lib1/libTestAppSeqInstalledService.so.1)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/libTestAppSeqInstalledService.so.1.0.0 $$DESTDIR/lib2/libTestAppSeqInstalledService.so.1)$$SEPARATOR

    QMAKE_POST_LINK += $$quote($${ZIP_CMD} $$DESTDIR/testAppSeqInstalledService.zip $$DESTDIR/lib1/libTestAppSeqInstalledService.so.1 $$DESTDIR/lib1/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${ZIP_CMD} $$DESTDIR/testAppSeqInstalledService2.zip $$DESTDIR/lib2/libTestAppSeqInstalledService.so.1 $$DESTDIR/lib2/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/testAppSeqInstalledService.zip $$PROJ_DESTDIR/resources/)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$DESTDIR/testAppSeqInstalledService2.zip $$PROJ_DESTDIR/resources/)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${REMOVE_CMD} $$DESTDIR)$$SEPARATOR
}


