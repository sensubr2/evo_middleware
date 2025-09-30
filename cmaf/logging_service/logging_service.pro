include(../../config.pri)

QT += core
QT += network dbus
TEMPLATE = lib

MERGE_CMAF_SERVICES {
    DEFINES += MERGE_CMAF_SERVICES
}

TARGET = Logging_Service
DBUS_INTERFACES += src/logger.xml \
                   src/cisco.afm.xml

# Adaptor to receive method calls.
DBUS_ADAPTORS += src/loggingService.xml

QMAKE_CXXFLAGS += -std=c++11

CONVIVA {
  DEFINES += ENABLE_CONVIVA
  INCLUDEPATH += $$PWD/third_party/conviva/build/include/
  LIBS += -L$$PWD/third_party/conviva/build/lib/ -lccl
  HEADERS += src/ConvivaNetworkReplyHandler.h
  HEADERS += src/ConvivaPlatformIntegration.h
  HEADERS += src/ConvivaLoggingProxy.h
  SOURCES += src/ConvivaPlatformIntegration.cpp
  SOURCES += src/ConvivaLoggingProxy.cpp
}

ENABLE_CRASH_REPORTING {
  DEFINES += ENABLE_CRASH_REPORTING
  INCLUDEPATH += $$(CRASHLOGGER_PATH)
}

DISABLE_CMAF_LOGS {
    DEFINES += DISABLE_CMAF_LOGS
}

CLARISSA {
   DEFINES += ENABLE_CLARISSA
   INCLUDEPATH += $$PWD/third_party/ClarissaClient-Linux/ccl/include
   LIBS += -L$$PWD/third_party/ClarissaClient-Linux/build/lib/ -lclarissa_client
   HEADERS += src/TokenProvider.h
   HEADERS += src/DiscoveryParamsProvider.h
   HEADERS += src/ClarissaLoggingProxy.h
   HEADERS += src/STBPlayerEventReporter.h
   SOURCES += src/ClarissaLoggingProxy.cpp
}

INCLUDEPATH += $$PROJ_ROOT/src
INCLUDEPATH += $$PROJ_DESKTOP_INCLUDEPATH
INCLUDEPATH += $$PROJ_DESKTOP_LIBPATH
INCLUDEPATH += $$(CISCOSAFEC_INC_PATH)
INCLUDEPATH += $$QUAZIP_INSTALL_PREFIX/usr/local/include/quazip


#PREFIX=./
INCLUDEPATH += $$PROJ_ROOT/src

DEPENDPATH += $$PWD/

HEADERS += \
    src/LoggingService.h \
    src/IVPALoggingProxy.h \
    src/SensaraLoggingProxy.h \
    src/WynkLoggingProxy.h

!MERGE_CMAF_SERVICES {
    HEADERS += \
        src/RegisterMetaTypes.h \
}

SOURCES += \
    src/LoggingService.cpp \
    src/IVPALoggingProxy.cpp \
    src/SensaraLoggingProxy.cpp \
    src/WynkLoggingProxy.cpp

!MERGE_CMAF_SERVICES {
    SOURCES +=  \
        src/RegisterMetaTypes.cpp \
}

ENABLE_DAI_LOGGING {
    DEFINES += ENABLE_DAI_LOGGING

    HEADERS += \
        src/DAILoggingProxy.h \
        src/AWSLoggingClient.h \

    SOURCES += \
        src/DAILoggingProxy.cpp \
        src/AWSLoggingClient.cpp \

    message(Below libraries are used to integarte aws sdk.)

    INCLUDEPATH += $$VOB_ROOT/libraries/$$NDS_PLATFORM/aws/include/

    LIBS += -lz
    LIBS += -L$$VOB_ROOT/MHC_SSL/libs/$$SSL_VERSION/out/$$NDS_PLATFORM/ -lcrypto -lssl
    LIBS += -L$$VOB_ROOT/libraries/$$NDS_PLATFORM/curl/lib/ -lcurl

    LIBS += -L$$VOB_ROOT/libraries/$$NDS_PLATFORM/aws/lib/ -laws-cpp-sdk-firehose
    LIBS += -L$$VOB_ROOT/libraries/$$NDS_PLATFORM/aws/lib/ -laws-cpp-sdk-cognito-identity
    LIBS += -L$$VOB_ROOT/libraries/$$NDS_PLATFORM/aws/lib/ -laws-cpp-sdk-core

    LIBS += -latomic
}

LIBS += -L$$DESTDIR -lcmaf
LIBS += -L$$PROJ_DESKTOP_LIBPATH -lcmaf
LIBS += -L$$(CISCOSAFEC_PATH) -lciscosafec
LIBS +=  -L$$QUAZIP_INSTALL_PREFIX/usr/local/lib -lquazip

CONFIG += copy_manifest
MERGE_CMAF_SERVICES {
    CONFIG -= copy_manifest
}

unix {

    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/Logging_Service)$$SEPARATOR
    if (CONFIG(copy_manifest)){
        QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/services/logging_service/manifest.json $$DESTDIR/packages/Logging_Service/manifest.json)$$SEPARATOR
    }
}

{
    target.path = /usr/lib
    INSTALLS += target
}

