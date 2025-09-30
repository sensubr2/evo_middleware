PROJ_ROOT = $$PWD
PROJ_DESTDIR = $$PROJ_ROOT/_output

OBJECTS_DIR = build/.obj
MOC_DIR = build/.moc
RCC_DIR = build/.rcc
UI_DIR = build/.ui

DESTDIR = $$PROJ_DESTDIR

PROJ_DESKTOP_INCLUDEPATH = $$CMAF_INSTALL_PREFIX/usr/local/include/cmaf
PROJ_DESKTOP_LIBPATH = $$CMAF_INSTALL_PREFIX/usr/local/lib/cmaf

CONFIG(no_dbus_support) {
    message(Dbus feature is deactivated)
    DEFINES += NO_DBUS_SUPPORT
}

CONFIG(COBALT) {
    message(COBALT feature is activated in cmaf_ib)
    DEFINES += COBALT
}

CONFIG(ENABLE_BACKTRACE) {
    message(BACKTRACE feature is activated in cmaf_ib)
    DEFINES        += ENABLE_BACKTRACE
    QMAKE_CFLAGS   += -funwind-tables
    QMAKE_CXXFLAGS += -funwind-tables
}

CONFIG(ENABLE_HDD_FS_EXTx) {
    message (HDD in ext mode)
    DEFINES += ENABLE_HDD_FS_EXTx
}

ACTIVATE_ITK=$$(ACTIVATE_ITK)

!isEmpty(ACTIVATE_ITK) {
    message(activating ITK in cmaf_ib)
    CONFIG += activate_itk
}

REF_API=$$(REF_API)

!isEmpty(REF_API) {
    message(activating REF_API in cmaf_ib)
    CONFIG += ref_api
}

WEBENGINE = $$(WEB_ENGINE)

!isEmpty(WEBENGINE) {
    DEFINES += WEBENGINE_ENABLED
    CONFIG  += WEBENGINE
}

equals(WEBENGINE,"qtwk54") {
   DEFINES += QTWEBKIT_54
}
equals(WEBENGINE,"qtwk48") {
   DEFINES += QTWEBKIT_48
}

!win32 {
   COPY_CMD = cp
} else {
   COPY_CMD = cmd /c copy /y
}

unix {
    MKDIR_CMD = mkdir -p
    ZIP_CMD = zip -j
    REMOVE_CMD = rm -rf
    SEPARATOR = ;
}

equals (PLATFORM_CONFIG, "IB") {
    message ("building for IB platfrom..")
    CONFIG += IB
    # Avoid multiple versioned so files to be created
    CONFIG += unversioned_libname unversioned_soname
}

PTEST = $$(PTEST_BUILD)
!isEmpty(PTEST) {
    DEFINES += PTEST_BUILD
    CONFIG += ptest_build
    message("built CMAF image is ptest.")
    CONFIG += ptest_build
}

CMAF_INC_DIR = $$CMAF_INSTALL_PREFIX/usr/local/include/cmaf
cmaf_LIB_DIR = $$CMAF_INSTALL_PREFIX/usr/local/lib/cmaf
