#
# Copyright Synamedia, All rights reserved

include(../config.pri)


!isEmpty(WEBENGINE) {

    QT += core dbus
    equals(WEBENGINE,"qtwk54") | equals(WEBENGINE,"qtwk48") {
        QT += webkitwidgets
    }

    TARGET = webappcontainer
    TEMPLATE = lib

    DESTDIR = $$PROJ_DESTDIR

    INCLUDEPATH += $$CMAF_INC_DIR
    INCLUDEPATH += $$CMAF_INC_DIR/../cmaf_private

    DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
    LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf
    LIBS += -L$$PROJ_DESKTOP_LIBPATH -lwebengine

SOURCES +=  \
            libraryregistermetatypes.cpp \
            WebAppContainer.cpp

HEADERS += \
            libraryregistermetatypes.h \
            WebAppContainer.h


    unix {
        QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/webappcontainer)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/webappcontainer/manifests/webappcontainer.manifest $$DESTDIR/packages/webappcontainer/manifest.json)$$SEPARATOR
    }

    OTHER_FILES += \
        manifests/webappcontainer.manifest

} # WEBENGINE
else {
	message("webappcontainer not built in this profile.")
}


