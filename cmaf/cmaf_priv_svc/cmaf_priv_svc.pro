#-------------------------------------------------
#
# Project created by QtCreator 2018-04-16T14:14:00
#
#-------------------------------------------------

include(../cmaf_ib/config.pri)

QT       += core dbus

QT       -= gui

TARGET = cmaf_priv_svc
CONFIG   += console
CONFIG   -= app_bundle

TEMPLATE = app

DBUS_ADAPTORS += com.cisco.privSvc.xml

SOURCES += main.cpp \
    SudoAdaptorImpl.cpp

INCLUDEPATH += $$(SYSTEMD_INC_PATH)
LIBS += -lz -L$$(SYSTEMD_LIB_PATH) $(SYSTEMD_LFLAGS)

# HEADERS += \

HEADERS += \
    SudoAdaptorImpl.h \
    privsvc.h

DISTFILES += \
    README.txt
