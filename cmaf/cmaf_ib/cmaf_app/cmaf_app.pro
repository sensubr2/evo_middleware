include(../config.pri)
include(../webdriver.pri)

QT += core network xml quick

activate_webdriver {
    QT += widgets
}

equals(WEBENGINE,"qtwk54") | equals(WEBENGINE,"qtwk48") {
    QT += webkitwidgets
}

TEMPLATE = app
TARGET = cmaf_app

INCLUDEPATH += $$CMAF_INC_DIR
INCLUDEPATH += $$CMAF_INC_DIR/../cmaf_private
INCLUDEPATH +=  $$PROJ_ROOT/appseqservice


SYSTEMD {
    DEFINES += SYSTEMD_ENABLED
    INCLUDEPATH += $$(SYSTEMD_INC_PATH)
    LIBS += -L$$(SYSTEMD_LIB_PATH) $(SYSTEMD_LFLAGS)
}

STB {
    DEFINES += STB_PROFILE
}

ENABLE_CRASH_REPORTING {
  DEFINES += ENABLE_CRASH_REPORTING
  SOURCES +=  $$(CRASHLOGGER_PATH)/crashlogger.c
  INCLUDEPATH += $$(CRASHLOGGER_PATH)
  LIBS += -L$$(CISCOSAFEC_PATH) -lciscosafec
}

DEPENDPATH += $$PROJ_DESKTOP_LIBPATH
LIBS += -lcmaf -L$$PROJ_ROOT/_output -L$$QUAZIP_INSTALL_PREFIX/usr/local/lib -lquazip

IB {
    LIBS += -L$$(ZLIB_PATH) -lz
    DEFINES += IB_PROFILE
}

!isEmpty(WEBENGINE) {
    LIBS += -L$$PROJ_DESKTOP_LIBPATH -lwebengine
}

QMAKE_LFLAGS += -L$$PROJ_DESKTOP_LIBPATH

DESTDIR = $$PROJ_DESTDIR

SOURCES +=  mainwindow.cpp \
            UnixSignalHandler.cpp \
    ibappproxyfactory.cpp \
    ibdataclusterserverfactory.cpp \
    ibdataprovider.cpp \
    ibservice.cpp \
    ibserviceproxyfactory.cpp

equals(WEBENGINE,"qtwk54") | equals(WEBENGINE,"qtwk48") {
    SOURCES += myinjectableobject.cpp
}


HEADERS +=  \
            UnixSignalHandler.h \
    ibappproxyfactory.h \
    ibdataclusterserverfactory.h \
    ibdataprovider.h \
    ibservice.h \
    ibserviceproxyfactory.h

equals(WEBENGINE,"qtwk54") | equals(WEBENGINE,"qtwk48") {
    HEADERS += myinjectableobject.h
}

QMAKE_POST_LINK += $$quote(mkdir -p $${DESTDIR}$$escape_expand(\\n\\t))

# Compile these files only if DBus is supported
if (!qtHaveModule(dbus) || CONFIG(no_dbus_support)) {
    message(Dbus feature is deactivated)
    DEFINES += NO_DBUS_SUPPORT

} else {
    message(Building Dbus related applications)
    QT += dbus
}

unix{
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/tools/cmaf_launch.sh $$DESTDIR)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/*.json $$DESTDIR)$$SEPARATOR

    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/epgapp)$$SEPARATOR
    if (CONFIG(EPGAPP_IN_OTA)) {
    if (CONFIG(SQUASH_EPGAPP)) {
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/epgapp.manifest $$DESTDIR/packages/epgapp/manifest.json)$$SEPARATOR
        } else {
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/epgapp_ota.manifest $$DESTDIR/packages/epgapp/manifest.json)$$SEPARATOR
        }
        QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/factoryapp)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/factoryapp.manifest $$DESTDIR/packages/factoryapp/manifest.json)$$SEPARATOR
    } else {
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/epgapp.manifest $$DESTDIR/packages/epgapp/manifest.json)$$SEPARATOR
    }
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/com.cisco.vss.packageManager)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/packageManagerService.manifest $$DESTDIR/packages/com.cisco.vss.packageManager/manifest.json)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/qmlintenttest)$$SEPARATOR
    QMAKE_POST_LINK += $$quote($${COPY_CMD} $$PROJ_ROOT/cmaf_app/manifests/qmlintenttest.manifest $$DESTDIR/packages/qmlintenttest/manifest.json)$$SEPARATOR
    if (CONFIG(demoapp)) {
       QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/demoapp)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/demoapp.manifest $$DESTDIR/packages/demoapp/manifest.json)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/demoapp.png $$DESTDIR/packages/demoapp/demoapp.png)$$SEPARATOR
    }
    if (CONFIG(YouTube)) {
       QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/youtube)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/youtube.manifest $$DESTDIR/packages/youtube/manifest.json)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/YouTube.jpg $$DESTDIR/packages/youtube/YouTube.jpg)$$SEPARATOR
    }
    if (CONFIG(EuroNews)) {
       QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/euronews)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/euronews.manifest $$DESTDIR/packages/euronews/manifest.json)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/EuroNews.jpg $$DESTDIR/packages/euronews/EuroNews.jpg)$$SEPARATOR
    }
    if (CONFIG(AccedoTV)) {
       QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/accedotv)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/accedotv.manifest $$DESTDIR/packages/accedotv/manifest.json)$$SEPARATOR
       QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/AccedoTV.jpg $$DESTDIR/packages/accedotv/AccedoTV.jpg)$$SEPARATOR
    }
    if (CONFIG(COBALT)) {
        QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/cobaltapp)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/cobaltapp.manifest $$DESTDIR/packages/cobaltapp/manifest.json)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/youtube-cobalt.png $$DESTDIR/packages/cobaltapp/youtube-cobalt.png)$$SEPARATOR
    }
    if (CONFIG(ptest_build)) {
        message("CMAF-FT qml app is enabled")
        QMAKE_POST_LINK += $$quote($${MKDIR_CMD} $$DESTDIR/packages/cmaftestapp)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf_app/manifests/cmaftestapp.manifest $$DESTDIR/packages/cmaftestapp/manifest.json)$$SEPARATOR
        QMAKE_POST_LINK += $$quote($${COPY_CMD}  $$PROJ_ROOT/cmaf-ft/sampleApp.qml $$DESTDIR)$$SEPARATOR
    }
}

QMAKE_POST_LINK += $$quote($${COPY_CMD} $$CMAF_INSTALL_PREFIX/usr/local/bin/launcher $$DESTDIR)$$SEPARATOR

equals(WEBENGINE,"qtwk54") | equals(WEBENGINE,"qtwk48") {
   include(../webdriver.pri)
}

