equals(PLATFORM_CONFIG,"IB") {
CONFIG += IB
}

include(../config.pri)
QT += core widgets dbus gui network

# Add Security compilation option (CSDL)
QMAKE_CFLAGS   += -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=1
QMAKE_CXXFLAGS += -U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=1


TEMPLATE = lib
TARGET = DownloadProgressApp

DBUS_INTERFACES += com.cisco.vss.SDLM_Service.xml

CONFIG   += console

DESTDIR = $$PROJ_DESTDIR

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/DownloadProgressApp.cpp \
    src/DownloadProgressView.cpp

HEADERS += \
    src/RegisterMetaTypes.h \
    src/DownloadProgressApp.h \
    src/DownloadProgressView.h \
    src/DownloadProgressDefines.h 

IB {
    INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH/..

    LIBS += -L$$DESTDIR -lcmaf
    LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf
}

DEPENDPATH += $$PWD/

BASE_INC_PATH = $$[QT_INSTALL_HEADERS]

INCLUDEPATH += $$PROJ_ROOT/src \

unix {
    COPY_CMD = cp
    MKDIR_CMD = mkdir -p
    SEPARATOR = ;

    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/DownloadProgressApp)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/DownloadProgressApp/manifest.json $$DESTDIR/packages/DownloadProgressApp/manifest.json)$$SEPARATOR
}

