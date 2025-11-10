# Copyright (c) Synamedia Limited 2019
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

include(../config.pri)

QT += dbus

MERGE_CMAF_SERVICES {
    DEFINES += MERGE_CMAF_SERVICES
    QT +=network
    INCLUDEPATH += $$(SERVICES_INC_PATH)
    INCLUDEPATH += $$(JSONC_INC_PATH)
    INCLUDEPATH += $$(NDS_BUILD_ROOT)/components/evo_middleware/cmaf/cmaf_ib/cmaf_ib/services/sdlm_service/
    INCLUDEPATH += $$(NDS_BUILD_ROOT)/components/evo_middleware/cmaf/cmaf_ib/cmaf_ib/services/logging_service/
    LIBS += -L$$PWD/../_output/ -lSDLM_Service
    LIBS += -L$$PWD/../_output/ -lLogging_Service
}

TARGET = AppFrameworkManager
DBUS_ADAPTORS += $$PROJ_ROOT/AppFrameworkManager/cisco.afm.xml
DBUS_INTERFACES +=$$(QT_NOTIFICATION_PATH)/com.cisco.notification.xml
TEMPLATE = lib

DESTDIR = $$PROJ_DESTDIR
INCLUDEPATH += $$CMAF_INC_DIR
INCLUDEPATH += $$CMAF_INC_DIR/../cmaf_private
INCLUDEPATH += $$(CDI_INC_PATH)
INCLUDEPATH += $$(FOS_INC_PATH)
INCLUDEPATH += $$(HDI_INC_PATH)
INCLUDEPATH += $$(XTV_INC_PATH)
INCLUDEPATH += $$(IPCUTILS_INC_PATH)
INCLUDEPATH += $$(DBUS_INC_PATH)
INCLUDEPATH += $$(IPC_FW_UTILS_INC_PATH)
INCLUDEPATH += $$(CMCF_INC_PATH)
INCLUDEPATH += $$(GRAPHICS_CLIENT_INC_PATH)
INCLUDEPATH += $$(UCOS_INC_PATH)
INCLUDEPATH += $$(API_4_0_INC_PATH)
INCLUDEPATH += $$(APPENG_INC_PATH)
INCLUDEPATH += $$(APPENG_RPC_INC_PATH)
INCLUDEPATH += $$(APPENG_RPC_CLIENT_INC_PATH)
INCLUDEPATH += $$(PROJECTS_INC_PATH)
INCLUDEPATH += $$(STORAGE_UTIL_INC_PATH)
INCLUDEPATH += $$(PSCLITE_INC_PATH)
INCLUDEPATH += $$(XTVSER_INC_PATH)
INCLUDEPATH += $$(INTERACTIVEHEADERS_INC_PATH)
INCLUDEPATH += $$(CISCOSAFEC_INC_PATH)
INCLUDEPATH += ./include

DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf
LIBS += -L$$(GRAPHICS_CLIENT_LIB_PATH) -lgraphics
LIBS += -L$$(APPENG_RPC_CLIENT_LIB_PATH) -lappengine
LIBS += -L$$(IPC_SHARED_LIB_PATH) -lipc_shared
LIBS += -L$$(CISCOSAFEC_PATH) -lciscosafec

equals (PRE_INTEGRATED_APPS_NATIVE_XAPP_HELPER_SUPPORT, "used") {
    message ("building with Native App Helper support..")
    LIBS += -L$$(DBUS_CPP_LIB_PATH) -ldbus-c++-1
    LIBS += -L$$(NATIVE_XAPP_HELPER_LIB_PATH) -lxapp_helper
    DEFINES += ENABLE_PRE_INTEGRATED_APPS_NATIVE_XAPP_HELPER_SUPPORT
}else {
    message("building with third party App Helper support..")
    LIBS += -L$$PROJ_DESKTOP_LIBPATH -lgam_client -lmdroid -lxapp_helper
}

AFM_APP_PERFORMANCE_SYS_LOGS {
    DEFINES += AFM_APP_PERFORMANCE_SYS_LOGS
}

FEATURE_EPGE_NVRAM_TLV_FORMAT {
    DEFINES += FEATURE_EPGE_NVRAM_TLV_FORMAT
}

FEATURE_PRE_INTEGRATED_OTT_APPS {
    DEFINES += FEATURE_PRE_INTEGRATED_OTT_APPS
}

FEATURE_ANALYTICS_LOGGER {
    DEFINES += FEATURE_ANALYTICS_LOGGER
}

NETFLIX_PRE_INTEGRATED_OTT_APP {
    message ("building with Netflix App support..")
    DEFINES += ENABLE_NETFLIX_PRE_INTEGRATED_OTT_APP
}

YOUTUBE_PRE_INTEGRATED_OTT_APP {
    message ("building with YouTube App support..")
    DEFINES += ENABLE_YOUTUBE_PRE_INTEGRATED_OTT_APP
    message ("Enabled YouTube App with launch parameters as per 2022 version..")
    DEFINES += YOUTUBE_OTT_APP_VER_2022
}

PRIMEVIDEO_PRE_INTEGRATED_OTT_APP {
    message ("building with Amazon Prime Video App support..")
    DEFINES += ENABLE_PRIMEVIDEO_PRE_INTEGRATED_OTT_APP
}

METRO_PRE_INTEGRATED_OTT_APP {
    message ("building with METRO App support..")
    DEFINES += ENABLE_METRO_PRE_INTEGRATED_OTT_APP
}

FEATURE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT {
    METRO_PRE_INTEGRATED_OTT_APP {
        message ("Enabling DIAL support for Amazon Prime Video Web App based on METRO Browser..")
        DEFINES += ENABLE_WPE_BASED_PRIMEVIDEO_DIAL_SUPPORT
        isEmpty(DIAL_CONFIG_WPE_PRIMEVIDEO_APP_ID) {
            error ("!!!App Name ID used for METRO Based PrimeVideo Web App is not Defined")
        }
        else {
            message (App Name ID used for METRO Based PrimeVideo Web App is $${DIAL_CONFIG_WPE_PRIMEVIDEO_APP_ID})
            DEFINES += AFM_APP_NAME_ID_PRIMEVIDEO_WEB_APP=$${DIAL_CONFIG_WPE_PRIMEVIDEO_APP_ID}
        }
    }
    else {
        error ("!!!Cannot Enable WPE based Amazon Prime Video support as METRO App is disabled..")
    }
}

SYSTEMUI_PRE_INTEGRATED_SYS_APP {
    message ("building with System UI App support..")
    DEFINES += ENABLE_SYSTEMUI_PRE_INTEGRATED_SYS_APP
}

isEmpty (CMAF_AFM_CONTENT_IDENTIFIER_MAX_LEN) {
    message ("MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN not defined. Default Size of 256 will be used.")
}
else {
    message (CMAF_AFM_CONTENT_IDENTIFIER_MAX_LEN set as $$CMAF_AFM_CONTENT_IDENTIFIER_MAX_LEN)
    DEFINES += AFM_CONTENT_IDENTIFIER_MAX_LEN=$$CMAF_AFM_CONTENT_IDENTIFIER_MAX_LEN
}

equals (API, "40") {
    message ("building with platfrom API 40 support..")
    DEFINES += API=40
}

isEmpty (PRE_INTEGRATED_OTT_APPS_MAX_URL_SIZE_IN_BYTES) {
    message ("Max OTT App URL Size not defined. Default Size of 4608 will be used.")
}
else {
    message (Max OTT App URL Size set as $$PRE_INTEGRATED_OTT_APPS_MAX_URL_SIZE_IN_BYTES)
    DEFINES += AFM_MAX_APP_LAUNCH_PARAM_SIZE=$$PRE_INTEGRATED_OTT_APPS_MAX_URL_SIZE_IN_BYTES
}

ENABLE_AVS {
    message ("building with ENABLE_AVS defined. Alexa voice support enabled..")
    DEFINES += ENABLE_AVS
}

SOURCES +=  \
    source/AFMUserInterface.cpp \
    source/AFMView.cpp \
    source/AFM.cpp \
    source/Configuration.cpp \
    source/AFMConfiguration.cpp \
    source/AFMOsUtils.cpp \
    source/AFMUtils.cpp \
    source/AFMTask.cpp \
    source/AFMKeyInterface.cpp \
    source/AFMRPCClient.cpp \
    source/DiagnosticsInterface.cpp \
    source/IntentResponse.cpp \
    source/LaunchParameter.cpp \
    source/PreIntAppConfig.cpp \
    source/PreIntOttAppConfig.cpp \
    source/PreIntSysAppConfig.cpp \
    source/Application.cpp \
    source/PreIntApplication.cpp \
    source/PreIntOttAppln.cpp \
    source/PreIntSysAppln.cpp \
    source/xAppHelperInterface.cpp \
    source/AppResetInterface.cpp \
    source/registermetatypes.cpp\
    source/SettingsAndSystemStatusUtils.cpp \
    source/SettingsAndSystemStatusInterface.cpp \
    source/SettingsAndSystemStatusParser.cpp \
    source/AFMDBusServer.cpp

HEADERS  += \
    include/AFMUserInterface.h \
    include/AFMView.h \
    include/AFMDefs.h \
    include/AFMConfigDefs.h \
    include/Configuration.h \
    include/AFMConfiguration.h \
    include/AFMOsUtils.h \
    include/AFMUtils.h \
    include/AFMKeyDefs.h \
    include/AFMKeyInterface.h \
    include/AFMRPCClient.h \
    include/DiagnosticsInterface.h \
    include/IntentResponse.h \
    include/LaunchParameter.h \
    include/PreIntAppConfig.h \
    include/PreIntOttAppConfig.h \
    include/PreIntSysAppConfig.h \
    include/Application.h \
    include/PreIntApplication.h \
    include/PreIntOttAppln.h \
    include/PreIntSysAppln.h \
    include/xAppHelperInterface.h \
    include/AppResetInterface.h \
    include/registermetatypes.h \
    include/SettingsAndSystemStatusUtils.h \
    include/SettingsAndSystemStatusInterface.h \
    include/SettingsAndSystemStatusParser.h \
    include/SettingsAndSystemStatusJSONFields.h \
    include/AFMDBusServer.h

if (CONFIG(ENABLE_AVS)) {
    DBUS_INTERFACES +=$$(CORE_4_0_SRC_PATH)/voicecontroller/inc/VC.xml
    HEADERS += \
    include/AFMVCDBusClient.h\
    include/AFMVCDefs.h

    SOURCES += \
    source/AFMVCDBusClient.cpp
}
unix {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/AppFrameworkManager)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/AppFrameworkManager/manifests/AppFrameworkManager.manifest $$DESTDIR/packages/AppFrameworkManager/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/AppFrameworkManager/config/AFMConfig.json $$DESTDIR/packages/AppFrameworkManager/AFMConfig.json)$$SEPARATOR
}

OTHER_FILES += \
    manifests/AppFrameworkManager.manifest


