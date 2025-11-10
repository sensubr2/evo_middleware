include(../../../evo_middleware/cmaf/cmaf_ib/config.pri)

QT       += core dbus network
TEMPLATE = lib


MERGE_CMAF_SERVICES {
    DEFINES += MERGE_CMAF_SERVICES
}

TARGET = SDLM_Service

DBUS_INTERFACES += src/msc.xml
DBUS_INTERFACES += src/com.cisco.vss.SDLM_Service.xml
DBUS_ADAPTORS += src/com.cisco.vss.SDLM_Service.xml

DBUS_ADAPTORS += sdlmcontrol

!EXPORT_ENUMS {
sdlmcontrol.files = src/com.cisco.vss.SDLM_Control.xml
}

EXPORT_ENUMS {
sdlmcontrol.files = src/com.cisco.vss.SDLM_Control_enum.xml
sdlmcontrol.header_flags = -i src/SDLMServiceEnumurations.h
sdlmcontrol.source_flags = -i src/SDLMServiceEnumurations.h
DEFINES += EXPORT_ENUMS
}

DESTDIR = $$PROJ_DESTDIR

INCLUDEPATH += $$PROJ_ROOT/src
INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
INCLUDEPATH += $$PROJ_DESKTOP_LIBPATH

INCLUDEPATH += $$(JSONC_INC_PATH)
INCLUDEPATH += $$(CISCOSAFEC_INC_PATH)

LIBS += -L$$DESTDIR -lcmaf
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf
LIBS += -L$$(CISCOSAFEC_PATH) -lciscosafec
LIBS += -L$$(JSONC_PATH) -ljson-c

DEPENDPATH += $$PWD/

HEADERS += \
    src/RegisterMetaTypes.h \
    src/SDLM_Service.h \
    src/platformVersionParser.h \
    src/SDLMDiagnostics.h \
    src/SDLMServiceEnumurations.h \
    src/downloader.h \
    src/SWDL_Manager.h \
    src/sdlm_if.h \
    src/sdlm.h \
    src/sdlm_msg.h

SOURCES += \
    src/RegisterMetaTypes.cpp \
    src/SDLM_Service.cpp \
    src/dbusMessaging.cpp \
    src/platformVersionParser.cpp \
    src/SDLMDiagnostics.cpp \
    src/downloader.cpp \
    src/SWDL_Manager.cpp \
    src/sdlm.cpp \
    src/sdlm_msg.cpp

message("Building sdlm_service ")

CONFIG += copy_manifest
MERGE_CMAF_SERVICES {
    CONFIG -= copy_manifest
}

unix {
    COPY_CMD = cp
    MKDIR_CMD = mkdir -p
    SEPARATOR = ;

    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/03SDLM_Service)$$SEPARATOR
    if (CONFIG(copy_manifest)){
        QMAKE_POST_LINK += $$quote($${COPY_CMD} $$(SDLM_SERVICES_SRC_PATH)/manifest.json $$DESTDIR/packages/03SDLM_Service/manifest.json)$$SEPARATOR
    }
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$(SDLM_SERVICES_SRC_PATH)/config.json $$DESTDIR/packages/03SDLM_Service/config.json)$$SEPARATOR
    if (CONFIG(activate_webdriver)) {
        QMAKE_POST_LINK += $$quote($${COPY_CMD} $$(SDLM_SERVICES_SRC_PATH)/config_runtime_download.json $$DESTDIR/packages/03SDLM_Service/config_runtime_download.json)$$SEPARATOR
    }
}
