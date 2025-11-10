#
# Copyright Synamedia, All rights reserved

include(../config.pri)
include(../webdriver.pri)

QT += core dbus network
TARGET = appseqservice
TEMPLATE = lib


INCLUDEPATH += .
INCLUDEPATH += $$CMAF_INC_DIR
INCLUDEPATH += $$CMAF_INC_DIR/../cmaf_private
DESTDIR = $$PROJ_DESTDIR

INCLUDEPATH += 	$$PROJ_ROOT/../../../cmaf_core/src \
                $$PROJ_ROOT/../../../cmaf_core/src/userinterface \
                $$PROJ_ROOT/../../../cmaf_core/src/common \
                $$PROJ_ROOT/../../../cmaf_core/src/datasource \
                $$PROJ_ROOT/../../../cmaf_core/src/service \
                $$PROJ_ROOT/../../../cmaf_core/src/database \
                $$PROJ_ROOT/../../../cmaf_core/src/package \
                $$PROJ_ROOT/../../../cmaf_core/webengine \
                $$[QT_INSTALL_PREFIX]/../../../cmaf_core/src/3rdparty/zlib \
                $$PROJ_ROOT/../../../cmaf_core/src/remoteapp/ \
                $$PROJ_ROOT/appseqservice/

SOURCES +=  AppSeqService.cpp \
            RegisterMetaTypes.cpp

HEADERS += AppSeqService.h \
           RegisterMetaTypes.h \
           FIAInfo.h

EXPORTED_HEADERS += AppSeqService.h \
                    FIAInfo.h

OTHER_FILES += $$PROJ_ROOT/appseqservice/manifests/appseqservice.manifest

#LIBS += -L$$DESTDIR -lcmaf

win32:CONFIG(release, debug|release): LIBS += -L$$PROJ_ROOT/.../../../cmaf_core/_output/release/ -lcmaf
else:win32:CONFIG(debug, debug|release): LIBS += -L$$PROJ_ROOT/../../../cmaf_core/_output/debug/ -lcmaf
else:unix: LIBS += -L$$PROJ_ROOT/../../../cmaf_core/_output/ -lcmaf

IB {
	DEFINES += IB_PROFILE
}


STB {
    IB {
        APP_PREFIX = $$PREFIX/usr/local
    } else {
        APP_PREFIX=/usr
    }
    DEFINES += STB_PROFILE
    message("Define STB Profile on appseqservice")
    target.path = $$APP_PREFIX/lib/cmaf
    headers.path = $$APP_PREFIX/include/cmaf_private
    headers.files = $$EXPORTED_HEADERS
    INSTALLS += target headers
}
else {
    IB {
        APP_PREFIX = $$PREFIX/usr/local
    } else {
        APP_PREFIX=/usr/local
    }
    unix {
        target.path=$$APP_PREFIX/lib/cmaf
        headers.path=$$APP_PREFIX/include/cmaf_private
        headers.files=$$EXPORTED_HEADERS
        manifest.path = $$APP_PREFIX/cmaf
        manifest.files = $$OTHER_FILES
        INSTALLS += target headers manifest
    }
}

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/AppSeqService)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/appseqservice/manifests/appseqservice.manifest $$DESTDIR/packages/AppSeqService/manifest.json)$$SEPARATOR

    IB {
         QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$CMAF_INSTALL_PREFIX/tmp/cmaf/)$$SEPARATOR
         activate_itk {
             message(populating with appseqtemplate_itk.json ) 
             QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/appseqservice/appseqtemplate_itk.json $$CMAF_INSTALL_PREFIX/tmp/cmaf/appseqtemplate.json)
         } else {
             QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/appseqservice/appseqtemplate.json $$CMAF_INSTALL_PREFIX/tmp/cmaf/)
         }
    } else {
        QMAKE_POST_LINK += $$quote($${MKDIR_CMD} /tmp/cmaf)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/appseqservice/appseqtemplate.json /tmp/cmaf/)
    }
}


