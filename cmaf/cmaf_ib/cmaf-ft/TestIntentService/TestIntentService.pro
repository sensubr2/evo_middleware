include(../../config.pri)

QT       += core dbus
TEMPLATE = lib

TARGET = TestIntentService

DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

DESTDIR = $$PROJ_DESTDIR
INCLUDEPATH += $$CMAF_INC_DIR
INCLUDEPATH += $$CMAF_INC_DIR/../cmaf_private

HEADERS += \
    src/RegisterMetaTypes.h \
    src/TestIntentServiceAdaptor.h \
    src/TestIntentServiceView.h\
    src/TestIntentServiceUI.h

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/TestIntentServiceAdaptor.cpp \
    src/TestIntentServiceUI.cpp \
    src/TestIntentServiceView.cpp


target.path = $$PREFIX/usr/lib/cmaf

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/TestIntentService)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf-ft/TestIntentService/manifest.json $$DESTDIR/packages/TestIntentService/manifest.json)$$SEPARATOR
}
OTHER_FILES += \
    manifest.json

