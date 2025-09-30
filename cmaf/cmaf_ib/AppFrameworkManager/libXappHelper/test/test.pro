# Copyright (c) Synamedia Limited 2021
#
# P R O P R I E T A R Y & C O N F I D E N T I A L
#
# The copyright of this code and related documentation together with
# any other associated intellectual property rights are vested in
# Synamedia Limited and may not be used except in accordance with the terms
# of the licence that you have entered into with Synamedia Limited
# Use of this material without an express license from Synamedia Limited
# shall be an infringement of copyright and any other intellectual
# property rights that may be incorporated with this material.

include(../../../config.pri)

QT -= core gui

TARGET = xAppHelperTestFramework
TEMPLATE = app

DESTDIR = $$PROJ_DESTDIR
INCLUDEPATH += $$(CDI_INC_PATH)
INCLUDEPATH += $$(FOS_INC_PATH)
INCLUDEPATH += $$(FOS_INC_PATH)/nds
INCLUDEPATH += ./include

DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$(CISCOSAFEC_PATH) -lciscosafec
LIBS += -L$$(DBUS_CPP_LIB_PATH) -ldbus-c++-1 -ldbus-1 -lexpat
LIBS += -L$$(NATIVE_XAPP_HELPER_LIB_PATH) -lxapp_helper

NETFLIX_PRE_INTEGRATED_OTT_APP {
    message ("building with Netflix App support..")
    DEFINES += ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
    SOURCES += source/NetflixStubCallback.cpp
    HEADERS += include/NetflixStubCallback.h
}

YOUTUBE_PRE_INTEGRATED_OTT_APP {
    message ("building with YouTube App support..")
    DEFINES += ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
    SOURCES += source/YouTubeStubCallback.cpp
    HEADERS += include/YouTubeStubCallback.h
}

PRIMEVIDEO_PRE_INTEGRATED_OTT_APP {
    message ("building with Amazon Prime Video App is not supported..")
    DEFINES += ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
}

METRO_PRE_INTEGRATED_OTT_APP {
    message ("building with METRO App support..")
    DEFINES += ENABLE_METRO_PRE_INTEGRATED_OTT_APP
    SOURCES += source/MetroStubCallback.cpp
    HEADERS += include/MetroStubCallback.h
}

SYSTEMUI_PRE_INTEGRATED_SYS_APP {
    message ("building with System UI App is not supported..")
    DEFINES += ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
}

!DISABLE_CMAF_LOGS {
    message ("building with Debug Mode enabled..")
    DEFINES += ENABLE_XAPPTEST_DEBUG
}

SOURCES +=  \
    source/xAppTestFrameworkMain.cpp

HEADERS  += \
    include/xAppTestFrameworkDefs.h

unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$(NDS_BUILD_ROOT)/$$NDS_PLATFORM/fs/NDS/bin)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$DESTDIR/$$TARGET $$(NDS_BUILD_ROOT)/$$NDS_PLATFORM/fs/NDS/bin)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/AppFrameworkManager/libXappHelper/test/scripts/NDS_SCRIPT.sh $$(NDS_BUILD_ROOT)/$$NDS_PLATFORM/fs/NDS/bin)$$SEPARATOR
}



