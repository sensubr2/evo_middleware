/*****************************************************************************
*  Copyright (c) 2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  SysUtil plugin
*  File Name           :  EvoSysUtil.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
extern "C" {
#include "type.h"
#include "device.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "hditype.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "hditype.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apirtc.h"

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicontext.h"
#include "appmgr.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "storage.h"
#include "dvbsim.h"
#include "stream.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "pinman.h"
#include "appams.h"
#include "wkstrutil.h"
#include "wkdebug.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoSysUtil.h"
#include "EvoPluginUtility.h"
#include "EvoUtils.h"

#define WK_DBG(x) WK_PLUGIN_SERVICE_SELECTION_DBG(x)

#define EVOSYSUTIL_AMS_DATA_MAX_LEN           (16)
#define EVOSYSUTIL_LOG_AMS_DATA_NUM_OF_ARG    (1)
#define EVOSYSUTIL_SET_VOLUME_NUMBER_OF_ARG   (1)


enum
{
    METHODID_SETMUTESTATUS,
    METHODID_GETMUTESTATUS,
    METHODID_SETVOLUMELEVEL,
    METHODID_GETVOLUMELEVEL,
    METHODID_LOGAMSDATA,
    METHODID_GETTICKCOUNT,
    NUM_METHOD_IDENTIFIERS
};


static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "setMute",
    "getMuteStatus",
    "setVolumeLevel",
    "getVolumeLevel",
    "logAMSData",
    "getTickCount"
};

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoSysUtil, _npclass);

NPObject* EvoSysUtil::Allocate(NPP, NPClass*)
{
    WK_ENTRY_DBG();
    EvoSysUtil &obj = *new EvoSysUtil();
    WK_EXIT_DBG();
    return &obj;
}


EvoSysUtil::EvoSysUtil()
{
    WK_ENTRY_DBG();

    static bool s_identifiersInitialized = false;

    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                            NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }
    WK_EXIT_DBG();
}

EvoSysUtil::~EvoSysUtil()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

bool EvoSysUtil::hasMethod(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_METHOD_IDENTIFIERS : [%d] ",NUM_METHOD_IDENTIFIERS));

    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]) {
            retValue = true;
            break;
        }
    }
    if (retValue == false)
        WK_ERROR_DBG(("No match Return false"));

    WK_EXIT_DBG();

    return retValue;
}

bool EvoSysUtil::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
                        NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_SETMUTESTATUS])
        retValue = setMuteStatus(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_GETMUTESTATUS])
        retValue = getMuteStatus(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_SETVOLUMELEVEL])
        retValue = setVolumeLevel(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_GETVOLUMELEVEL])
        retValue = getVolumeLevel(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_LOGAMSDATA])
        retValue = logAMSData(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_GETTICKCOUNT])
        retValue = getTickCount(args, argCount, result);
    else
        retValue = false;

    WK_EXIT_DBG();
    return retValue;
}

bool EvoSysUtil::setMuteStatus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    BOOLEAN muted = FALSE;
    BOOLEAN resetOnExit = FALSE;
    bool retValue = true;

    WK_ENTRY_DBG();

    if ((argCount == 1) && args != NULL && NPVARIANT_IS_BOOLEAN(args[0])) {
        if (args[0].value.boolValue == true) {
            muted = TRUE;
        } else {
            muted = FALSE;
        }
        status = OK;
    } else if ((argCount == 2) && args != NULL
                && NPVARIANT_IS_BOOLEAN(args[0])&& NPVARIANT_IS_BOOLEAN(args[1])) {

        if (args[0].value.boolValue == true) {
            muted = TRUE;
        } else {
            muted = FALSE;
        }

        if (args[1].value.boolValue == true) {
            resetOnExit= TRUE;
        } else {
            resetOnExit= FALSE;
        }
        status = OK;
    } else {
        WK_ERROR_DBG(("invalid number of argument[%d] expecting Boolean argument", argCount));
        retValue = false;
    }

    if (status == OK) {
        status = ENGAPISystemSetMuteState(muted, resetOnExit);
        WK_DBG(("ENGAPISystemSetMuteState status : [%d]", status));
    }


    if (OK == status) {
        BOOLEAN_TO_NPVARIANT(true, *result);
    } else {
        BOOLEAN_TO_NPVARIANT(false, *result);
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoSysUtil::getMuteStatus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status         = ERROR;
    BOOLEAN isMute       = FALSE;
    bool retValue = true;

    WK_ENTRY_DBG();

    status = ENGAPISystemGetMuteState(&isMute);

    WK_DBG(("ENGAPISystemGetMuteState isMute[%d] status[%d]",
                    isMute, status));

    if (OK == status) {
        BOOLEAN_TO_NPVARIANT(isMute, *result);
    } else {
        BOOLEAN_TO_NPVARIANT(false, *result);
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoSysUtil::setVolumeLevel(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS  status          = ERROR;
    USHORT  volValue       = 0;
    bool retValue = false;

    WK_ENTRY_DBG();

    if ((EVOSYSUTIL_SET_VOLUME_NUMBER_OF_ARG == argCount) && (NULL != args)) {
        volValue = NPVARIANT_TO_DOUBLE(args[0]);

        WK_DBG(("volValue[%d]", volValue));

        status = ENGAPIStorageSetAudioVolume(volValue, FALSE);

        WK_DBG(("ENGAPIStorageSetAudioVolume status[%d]", status));

        retValue = true;
        if (OK == status) {
            BOOLEAN_TO_NPVARIANT(true, *result);
        } else {
            BOOLEAN_TO_NPVARIANT(false, *result);
        }
    } else {
        WK_ERROR_DBG(("invalid number of arguments"));
        retValue = false;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoSysUtil::getVolumeLevel(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    USHORT  volumeLevel    = 0;
    STATUS  status          = ERROR;
    bool retValue = true;

    WK_ENTRY_DBG();

    status = ENGAPIStorageGetAudioVolume(&volumeLevel);

    WK_DBG(("ENGAPIStorageGetAudioVolume volumeLevel[%d] status[%d]",
            volumeLevel, status));

    if (OK == status) {
        INT32_TO_NPVARIANT((int) volumeLevel, *result);
    } else {
        INT32_TO_NPVARIANT(0, *result);
    }

    WK_EXIT_DBG();

    return retValue;
}


bool EvoSysUtil::logAMSData(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS  status = ERROR;
    USHORT  amsDataLength = 0;
    bool retValue = false;
    NPPString amsData = {0};

    WK_ENTRY_DBG();

    if ((EVOSYSUTIL_LOG_AMS_DATA_NUM_OF_ARG == argCount) && (NULL != args)) {
        if (NPVARIANT_IS_STRING(args[0])) {
            ConvertNPVariantToCString(&args[0], &amsData);
            retValue = true;
            amsDataLength = amsData.UTF8Length;

            if (((amsDataLength - 1) > 0) &&
                    (EVOSYSUTIL_AMS_DATA_MAX_LEN >= (amsDataLength - 1))) {

                status = APPAMS_SignalPrivateData(reinterpret_cast<UBYTE*>(amsData.UTF8Characters),
                    (amsDataLength - 1));
                if (OK == status) {
                    WK_DBG(("APPAMS_SignalPrivateData Sucsess"));
                    BOOLEAN_TO_NPVARIANT(true, *result);
                } else {
                    WK_ERROR_DBG(("APPAMS_SignalPrivateData Failure"));
                    BOOLEAN_TO_NPVARIANT(false, *result);
                }

            } else {
                WK_ERROR_DBG(("error in string length"));
                NULL_TO_NPVARIANT(*result);
            }
        } else {
            WK_ERROR_DBG(("Invalid argument expecting String"));
            NULL_TO_NPVARIANT(*result);
            retValue = false;
        }
    } else {
        WK_ERROR_DBG(("Invalid number of argument"));
        NULL_TO_NPVARIANT(*result);
        retValue = false;
    }
    if (amsData.UTF8Characters) {
        NPN_MemFree(amsData.UTF8Characters);
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoSysUtil::getTickCount(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    ULONG   currTicks = 0;
    bool retValue = false;

    WK_ENTRY_DBG();

    if (argCount == 0) {
        EvoUtils::getMonotonicTickCount(&currTicks);
        INT32_TO_NPVARIANT(currTicks, *result);
        retValue = true;
        WK_DBG(("currTicks[%ld]", currTicks));
    } else {
        INT32_TO_NPVARIANT(-1, *result);
        retValue = false;
        WK_ERROR_DBG(("Invalid argument"));
    }

    WK_EXIT_DBG();

    return retValue;
}

