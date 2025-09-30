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
*  Task/Module Name    :  StbInfo plugin
*  File Name           :  EvoStbInfo.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#define WK_DBG_LEVEL 3
#include <string.h>
extern "C" {
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "xtv1_037.h"
#include "hditype.h"
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"
#include "apievent.h"
#include "apitype.h"
#include "apigfx.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apidlddg.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apigui.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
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
#include "transportstream.h"
#include "diagnostics.h"
#include "wkdebug.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoLegacyPluginScript.h"
#include "EvoStbInfo.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_SYS_UTILS_DBG(x)

//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_ISHDBOX,
    METHODID_GETACTIVERESOLUTION,
    METHODID_GETSTBIDENTITY,
    METHODID_GETSTBLANG,
    NUM_METHOD_IDENTIFIERS
};

static NPIdentifier  f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];
static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "isHdBox",
    "getActiveResolution",
    "getStbIdentity",
    "getStbLang"
};

//EvoStbInfo Specific Data
typedef enum _display_resolution
{
    /* ANY CHANGES MADE TO THIS ENUM MUST BE MAPPED THROUGH TO f_disp_res_def IN HDTV.C */
    RES_PASS_THROUGH  = 0,   /*!< Resolution is set to input video's resolution */
    RES_640X480P = 1,
    RES_720X480I = 2,
    RES_720X480P = 3,
    RES_720X576I = 4,
    RES_720X576P = 5,
    RES_1280X720P = 6,
    RES_1920X1080I = 7,
    RES_UNKNOWN = 8,
    MAX_DISPLAY_RES = 9
} STBINFO_DISPLAY_RESOLUTION;

/* STB ID is the combination of  manufacture id (2), model id(2),hw id(2),
   version no (3),serial no(8), two '/' */
#define EVOSTBINFO_MAX_STB_ID_LENGTH          (32)
#define EVOSTBINFO_PLUGIN_MAX_LANG_CHARS      (4)

#define DISPLAY_RESOLUTIONS_TEXT { (UBYTE *)"RES_PASS_THROUGH",\
                                   (UBYTE *)"RES_640X480P",\
                                   (UBYTE *)"RES_720X480I",\
                                   (UBYTE *)"RES_720X480P",\
                                   (UBYTE *)"RES_720X576I",\
                                   (UBYTE *)"RES_720X576P",\
                                   (UBYTE *)"RES_1280X720P",\
                                   (UBYTE *)"RES_1920X1080I",\
                                   (UBYTE *)"RES_UNKNOWN",}

UBYTE* f_displayResolutionText[MAX_DISPLAY_RES] = DISPLAY_RESOLUTIONS_TEXT;

static STATUS getPersistentStoreResolution(STBINFO_DISPLAY_RESOLUTION* displayResolution);
static STATUS getStbUniqueIdentity(UBYTE *stbIdentity);

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoStbInfo, _npclass);

NPObject* EvoStbInfo::Allocate(NPP npp, NPClass *aClass)
{
    WK_ENTRY_DBG();
    EvoStbInfo &obj = *new EvoStbInfo();
    WK_EXIT_DBG();
    return &obj;
}

EvoStbInfo::EvoStbInfo()
{
    static bool s_identifiersInitialized = false;

    WK_ENTRY_DBG();

    if (!s_identifiersInitialized) {
        s_identifiersInitialized = true;
        NPN_GetLegacyStringIdentifiers(f_apluginMethodIdentifierNames,
                        NUM_METHOD_IDENTIFIERS, f_pluginMethodIdentifiers);
    }

    WK_EXIT_DBG();
}

EvoStbInfo::~EvoStbInfo()
{
    WK_ENTRY_DBG();
    WK_EXIT_DBG();
}

bool EvoStbInfo::hasMethod(NPIdentifier name)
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

    if (retValue == false) {
        WK_ERROR_DBG(("No match Return false"));
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoStbInfo::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
                        NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_ISHDBOX]) {
        retValue = isHdBox(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETACTIVERESOLUTION]) {
        retValue = getActiveResolution(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETSTBIDENTITY]) {
        retValue = getStbIdentity(args, argCount, result);
    } else if (name == f_pluginMethodIdentifiers[METHODID_GETSTBLANG]) {
        retValue = getSTBLang(args, argCount, result);
    }

    WK_EXIT_DBG();
    return retValue;
}

bool EvoStbInfo::isHdBox(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    STBINFO_DISPLAY_RESOLUTION displayResolution = RES_720X576P;

    WK_ENTRY_DBG();

    status = getPersistentStoreResolution(&displayResolution);

    WK_DBG(("getPersistentStoreResolution status: [%d] ", status));

    if (status == OK) {
        if ((displayResolution == RES_1280X720P)||(displayResolution == RES_1920X1080I)) {
            INT32_TO_NPVARIANT(1, *result);
        } else {
            INT32_TO_NPVARIANT(0, *result);
        }
        WK_DBG(("displayResolution : %d result : %d ", displayResolution, *result));
    } else {
        INT32_TO_NPVARIANT(-1, *result);
    }

    WK_EXIT_DBG();

    return true;
}

bool EvoStbInfo::getActiveResolution(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    STBINFO_DISPLAY_RESOLUTION displayResolution = RES_720X576P;

    WK_ENTRY_DBG();

    status = getPersistentStoreResolution(&displayResolution);

    WK_DBG(("getPersistentStoreResolution status :[%d]", status));

    if (status == OK) {
        ConvertStringNToNPVariant(f_displayResolutionText[displayResolution],
                strlen((const char *)f_displayResolutionText[displayResolution]),
                result);
        if ((*result).value.stringValue.UTF8Characters == NULL) {
            WK_ERROR_DBG(("ConvertStringNToNPVariant failed "));
        } else {
            WK_DBG(("After ConvertStringToNPVariant result: %s ",
                            (*result).value.stringValue.UTF8Characters));
        }

        WK_DBG(("displayResolution : %d ", displayResolution));
    } else {
        ConvertStringNToNPVariant(f_displayResolutionText[RES_UNKNOWN],
                strlen((const char *)f_displayResolutionText[RES_UNKNOWN]),
                result);

        if ((*result).value.stringValue.UTF8Characters == NULL) {
            WK_ERROR_DBG(("ConvertStringNToNPVariant failed"));
        } else {
            WK_DBG(("After ConvertStringToNPVariant result: %s ",
                        (*result).value.stringValue.UTF8Characters));
        }
    }

    WK_EXIT_DBG();

    return true;
}

bool EvoStbInfo::getStbIdentity(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    static UBYTE stbIdentity[EVOSTBINFO_MAX_STB_ID_LENGTH];

    WK_ENTRY_DBG();

    status = getStbUniqueIdentity(stbIdentity);

    WK_DBG(("getStbUniqueIdentity status:[%d] ", status));

    if (OK == status) {
        ConvertStringNToNPVariant(stbIdentity, EVOSTBINFO_MAX_STB_ID_LENGTH, result);
        if ((*result).value.stringValue.UTF8Characters == NULL) {
            WK_ERROR_DBG(("ConvertStringNToNPVariant failed "));
        } else {
            WK_DBG(("After ConvertStringToNPVariant result: %s ",
                                    (*result).value.stringValue.UTF8Characters));
        }
        WK_DBG(("EvoStbInfo::getStbIdentity : Stb_identity: %s", stbIdentity));
    } else {
        NULL_TO_NPVARIANT(*result);
    }

    WK_EXIT_DBG();

    return true;
}

bool EvoStbInfo::getSTBLang(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    bool retValue = false;
    ISO639 iso639Language;
    char lang[EVOSTBINFO_PLUGIN_MAX_LANG_CHARS] = {0};

    memset(&iso639Language, 0, sizeof(ISO639));

    WK_ENTRY_DBG();

    if (result != NULL) {
        status = APPMGRGetISO639Language(&iso639Language);
        WK_DBG(("APPMGRGetISO639Language status : [%d] ", status));
        sprintf((char *)lang, "%c%c%c", iso639Language.lang[0], iso639Language.lang[1],
            iso639Language.lang[2]);
        WK_DBG(("STB Language : %s ",(char *)lang));

        ConvertStringNToNPVariant(lang, EVOSTBINFO_PLUGIN_MAX_LANG_CHARS, result);
        if ((*result).value.stringValue.UTF8Characters == NULL) {
            WK_ERROR_DBG(("ConvertStringNToNPVariant failed"));
        } else {
            WK_DBG(("After ConvertStringToNPVariant result: %s ",
                                    (*result).value.stringValue.UTF8Characters));
        }
        retValue = true;
    } else {
        WK_ERROR_DBG(("Invaild argument for result"));
    }

    WK_EXIT_DBG();

    return retValue;
}

static STATUS getPersistentStoreResolution(STBINFO_DISPLAY_RESOLUTION* displayResolution)
{
    STATUS status   = ERROR;
    USHORT dispRes  = 0;

    WK_ENTRY_DBG();

    if (displayResolution) {

#ifdef ENABLE_MULTI_PROCESS
        status = APPMGR_GetInputResolution(&dispRes);
        WK_DBG(("APPMGR_GetInputResolution :status [%d] dispRes : [%d]",
            status, dispRes));
#else
        status = APIDavinci_GetInputResolution(&dispRes);
        WK_DBG(("APIDavinci_GetInputResolution :status [%d] dispRes : [%d]",
            status, dispRes));
#endif

        if (status == OK) {
            if (dispRes != RES_PASS_THROUGH) {
                *displayResolution = (STBINFO_DISPLAY_RESOLUTION)dispRes;
            } else {
                *displayResolution = RES_720X576P;
            }
        } else {
            *displayResolution = RES_UNKNOWN;
        }
    } else {
        status = ILLEGAL_PARAMETER;
    }

    WK_EXIT_DBG();

    return status;
}

static STATUS getStbUniqueIdentity(UBYTE *stbIdentity)
{
    STATUS status = ERROR;
    DIAGNOSTICS_HARDWARE hardwareDiagnostics = {0};
    ULONG versionId = 0;

    WK_ENTRY_DBG();

    status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hardwareDiagnostics);

    WK_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics status : [%d]", status));

    if (OK == status) {
        status = ENGAPIDiagnosticsGetOriginalReleaseNumber(&versionId);

        WK_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber status : [%d]", status));

        if (OK == status) {
            WK_DBG(("\n Identity details \n \t manufacturerID : %d"
                    "\n \t STBModel: %d \n \t hardwareID: %d"
                    "\n \t versionId : %ld \n\t serialNumber: %ld\n",
                    hardwareDiagnostics.manufacturerID,
                    hardwareDiagnostics.STBModel,
                    hardwareDiagnostics.hardwareID,versionId,
                    hardwareDiagnostics.serialNumber));

            snprintf ((char*)stbIdentity, EVOSTBINFO_MAX_STB_ID_LENGTH,
                    "%02X%02X%02X/%03lX/%08lX",
                    hardwareDiagnostics.manufacturerID,
                    hardwareDiagnostics.STBModel,
                    hardwareDiagnostics.hardwareID,
                    versionId, hardwareDiagnostics.serialNumber);

            WK_DBG(("STB Identification No = %s ",stbIdentity));
        } else {
            WK_ERROR_DBG(("ENGAPIDiagnosticsGetOriginalReleaseNumber status failed"));
        }
    } else {
        WK_ERROR_DBG(("ENGAPIDiagnosticsGetHardwareDiagnostics failed"));
    }

    WK_EXIT_DBG();

    return status;
}

