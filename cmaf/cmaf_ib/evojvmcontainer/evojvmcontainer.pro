#
# Copyright Synamedia, All rights reserved

include(../config.pri)

QT += network dbus

TARGET = evojvmcontainer
DBUS_INTERFACES += evojvmcontainer.xml
TEMPLATE = lib

DESTDIR = $$PROJ_DESTDIR
INCLUDEPATH += $$CMAF_INC_DIR
INCLUDEPATH += $$CMAF_INC_DIR/../cmaf_private

DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf

ptest_build {
    DEFINES += EVO_JVM_TEST_ENABLED
}

SOURCES +=  \
    EvoJvmUserInterface.cpp \
    EvoJvmView.cpp\
    registermetatypes.cpp

HEADERS  += \
    EvoJvmUserInterface.h \
    EvoJvmView.h\
    registermetatypes.h

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/evojvmcontainer)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/evojvmcontainer/manifests/evojvmcontainer.manifest $$DESTDIR/packages/evojvmcontainer/manifest.json)$$SEPARATOR
}

OTHER_FILES += \
    manifests/evojvmcontainer.manifest


