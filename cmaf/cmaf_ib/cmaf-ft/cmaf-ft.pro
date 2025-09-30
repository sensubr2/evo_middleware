#-------------------------------------------------
#
# Project created by QtCreator 2016-05-23T01:52:14
#
#-------------------------------------------------
include(../config.pri)
QT       += core dbus testlib xml

QT       -= gui

TARGET = cmaf-ft
CONFIG   += console
CONFIG   -= app_bundle

DBUS_INTERFACES += ../services/sdlm_service/src/msc.xml
DBUS_INTERFACES += ../services/sdlm_service/src/com.cisco.vss.SDLM_Service.xml

evojvmcontainer {
    DEFINES += EVO_JVM_TEST_ENABLED
    HEADERS +=  testevojvmapp.h
    SOURCES +=  testevojvmapp.cpp
}

SYSTEMD {
    DEFINES += SYSTEMD_ENABLED
}

TEMPLATE = app
DESTDIR = $$PROJ_DESTDIR
SOURCES += main.cpp \
    testqmlapp.cpp \
    cmaf_interface.cpp \
    cmaftest_sdlmservice.cpp \
    testpackagemanager.cpp \
    cmafevent.cpp \
    cmaflistener.cpp \
    cmafserviceadaptor.cpp \
    util.cpp \
    testcmafservice.cpp \
    cmafinstallresponse.cpp \
    cmafpackageinforesponse.cpp \
    testservice.cpp \
    cmafpackagelistresponse.cpp \
    testhtml5app.cpp \
    cmafpackageversionresponse.cpp \
    cmaf_intent.cpp \
    platformVersionParser.cpp \
    testevojvmcontainer.cpp

HEADERS += \
    testqmlapp.h \
    cmaf_interface.h \
    testpackagemanager.h \
    cmafevent.h \
    cmaflistener.h \
    cmaftest_sdlmservice.h \
    cmafserviceadaptor.h \
    util.h \
    testcmafservice.h \
    cmafinstallresponse.h \
    cmafpackageinforesponse.h \
    testservice.h \
    cmafpackagelistresponse.h \
    testhtml5app.h \
    cmafpackageversionresponse.h \
    cmaf_intent.h \
    platformVersionParser.h \
    testevojvmcontainer.h

LIBS += -L$$(ZLIB_PATH) -lz

QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$PROJ_DESTDIR/resources)$$SEPARATOR
QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/testservices/resources/*.zip $$DESTDIR/resources)$$SEPARATOR

evojvmcontainer {
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/TestFDR)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf-ft/MoveGraphic.fdr $$DESTDIR/packages/TestFDR/MoveGraphic.fdr)$$SEPARATOR
}
