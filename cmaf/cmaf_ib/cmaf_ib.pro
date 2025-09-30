#-------------------------------------------------
#
# Project created by QtCreator 2013-07-09T13:24:56
#
#-------------------------------------------------
TEMPLATE = subdirs

CONFIG += ordered

include (config.pri)

unix{
    message("unix build")

    STB {
        message("cmaf_core - STB config enabled")
    }
    SYSTEMD {
        message("cmaf_core - SYSTEMD config enabled")
    }
    evojvmcontainer{
        message("evojvmcontainer config enabled")
    }

    message("cmaf_ib - WEBENGINE is: $$WEBENGINE")

    SUBDIRS += $$PROJ_ROOT/appseqservice
    SUBDIRS += $$PROJ_ROOT/cmaf_app

    Agent-CMAF-Bridge :                 SUBDIRS += $$PROJ_ROOT/services/Agent-CMAF-Bridge
    Agent-System-Monitoring :           SUBDIRS += $$PROJ_ROOT/services/Agent-System-Monitoring
    Package-Launcher :                  SUBDIRS += $$PROJ_ROOT/services/Package-Launcher

    evo_notification_service :          SUBDIRS += $$PROJ_ROOT/services/evo_notification_service
    sdlm_service :                      SUBDIRS += $$(SDLM_SERVICES_SRC_PATH)
    IweInit:                            SUBDIRS += $$PROJ_ROOT/IweInit
    webappcontainer:                    SUBDIRS += $$PROJ_ROOT/webappcontainer
    Logging_Service:                    SUBDIRS += $$PROJ_ROOT/services/logging_service
    cmaf_priv_svc:                      SUBDIRS += $$PROJ_ROOT/services/cmaf_priv_svc

    AvsService {
        SUBDIRS += $$PROJ_ROOT/services/AvsService
    }

    dialserverservice {
         SUBDIRS += $$PROJ_ROOT/services/dial-reference
         SUBDIRS += $$PROJ_ROOT/services/dialserverservice
    }

    ptest_build {
         SUBDIRS += $$PROJ_ROOT/cmaf-ft
         SUBDIRS += $$PROJ_ROOT/testservices/SampleLib
         SUBDIRS += $$PROJ_ROOT/testservices/TestAppSeqInstalledService
         SUBDIRS += $$PROJ_ROOT/testservices/TestASServiceNoStartNoStop
         SUBDIRS += $$PROJ_ROOT/testservices/TestServiceOnStopStuck
         SUBDIRS += $$PROJ_ROOT/cmaf-ft/SampleServiceOne
         SUBDIRS += $$PROJ_ROOT/cmaf-ft/SampleServiceTwo
         SUBDIRS += $$PROJ_ROOT/cmaf-ft/TestIntentService
         SUBDIRS += $$PROJ_ROOT/cmaf-ft/QMLAppWithPlugin
    }
    evojvmcontainer :                   SUBDIRS += $$PROJ_ROOT/evojvmcontainer
    libXappHelper :                     SUBDIRS += $$PROJ_ROOT/AppFrameworkManager/libXappHelper
    xAppHelperTestFramework :           SUBDIRS += $$PROJ_ROOT/AppFrameworkManager/libXappHelper/test
    AppFrameworkManager :               SUBDIRS += $$PROJ_ROOT/AppFrameworkManager
}
