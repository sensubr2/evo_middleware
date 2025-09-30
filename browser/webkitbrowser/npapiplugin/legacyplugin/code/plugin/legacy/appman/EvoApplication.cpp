/*****************************************************************************
*  Copyright (c) 2013  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Webkit Browser
*  Task/Module Name    :  Appman plugin
*  File Name           :  EvoApplication.cpp
*  Author              :
*
*  Description         :
*
******************************************************************************/
#ifdef FEATURE_OVERLAY_APP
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
#include "apiinit.h"
#include "appmgr.h"
#include "apievent.h"
#include "apiscrmn.h"
#include "apidld.h"
#include "api_dvci.h"
#include "apicagen.h"
#include "appams.h"
#include "apigfx.h"
#include "api_ieng.h"
#include "davinciapi.h"
#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "stream.h"
#include "wkstrutil.h"
#include "wkengine.h"
#include "wkdebug.h"
}

#include "EvoPluginInstance.h"
#include "EvoLegacyPluginInstance.h"
#include "EvoNPObjBase.h"
#include "EvoLegacyPluginScript.h"
#include "EvoApplication.h"
#include "EvoPluginUtility.h"

#define WK_DBG(x) WK_PLUGIN_APP_MGR_DBG(x)

#define GET_APPLICATION_HANDLE(userData, appHandle)       {appHandle = (ULONG)userData;\
                                                                appHandle = (appHandle - 1) ;}

/* Number of arguments for application method show()*/
#define EVOAPPLICATION_NUMBER_OF_ARG_SHOW              (1)
/* Number of arguments for application method sendMessage()*/
#define EVOAPPLICATION_NUMBER_OF_ARG_SENDMESSAGE       (1)
#define EVOAPPLICATION_NO_OF_ARGUMENTS_FOR_SET_BOUNDS  (4)
#define EVOAPPLICATION_JSON_STR_LEN_FOR_BOUND_OBJ      (128)
#define EVOAPPLICATION_BOUND_OBJ_X_STR                 "x"
#define EVOAPPLICATION_BOUND_OBJ_Y_STR                 "y"
#define EVOAPPLICATION_BOUND_OBJ_WIDTH_STR             "width"
#define EVOAPPLICATION_BOUND_OBJ_HEIGHT_STR            "height"

typedef enum _BOUND_TYPE
{
    BOUND_TYPE_INPUT,
    BOUND_TYPE_OUTPUT,
    BOUND_TYPE_ACTIVE
} BOUND_TYPE;

//********************Scriptable methods of our scriptable object************************
// one identifier per method
enum
{
    METHODID_GETAPPSTATE,
    METHODID_SETFOCUS,
    METHODID_SHOW,
    METHODID_HIDEAPP,
    METHODID_TERMINATEAPP,
    METHODID_SENDMESSAGE,
    METHODID_SETACTIVEBOUNDS,
    METHODID_GETACTIVEBOUNDS,
    METHODID_GETINPUTBOUNDS,
    METHODID_GETOUTPUTBOUNDS,
    NUM_METHOD_IDENTIFIERS
};

static bool CreateJSONStringForBoundsType(ULONG appHandle, BOUND_TYPE boundType, NPVariant*  outResult);

static NPIdentifier f_pluginMethodIdentifiers[NUM_METHOD_IDENTIFIERS];

static const NPUTF8 *f_apluginMethodIdentifierNames[NUM_METHOD_IDENTIFIERS] = {
    "getAppState",
    "setFocus",
    "show",
    "hideApp",
    "terminateApp",
    "sendMessage",
    "setActiveBounds",
    "getActiveBounds",
    "getInputBounds",
    "getOutputBounds"
};

/*******************Scriptable object class**********************************/

EVO_INITIALIZE_NP_CLASS(EvoApplication, _npclass);

NPObject* EvoApplication::Allocate(NPP npp, NPClass *aClass)
{
    APPMGR_APPLICATION_HANDLE appHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    WK_ENTRY_DBG();

    APPMGROverlayApplicationHandle(&appHandle);

    appHandle++;

    WK_EXIT_DBG();

    return (new EvoApplication(appHandle));
}


EvoApplication::EvoApplication(ULONG appHandler)
    : m_appHandle(appHandler)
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

EvoApplication::~EvoApplication()
{
}

bool EvoApplication::hasMethod(NPIdentifier name)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    WK_DBG(("NUM_METHOD_IDENTIFIERS : %d ",NUM_METHOD_IDENTIFIERS));

    for (int idx = 0; idx < NUM_METHOD_IDENTIFIERS; idx++) {
        if (name == f_pluginMethodIdentifiers[idx]){
            retValue = true;
            break;
        }
    }

    if (retValue == false)
        WK_ERROR_DBG(("No match Return false "));

    WK_EXIT_DBG();
    return retValue;
}

bool EvoApplication::invoke(NPIdentifier name, const NPVariant* args, uint32_t argCount,
                NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    if (name == f_pluginMethodIdentifiers[METHODID_GETAPPSTATE])
        retValue = getAppState(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_SETFOCUS])
        retValue = setFocus(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_SHOW])
        retValue = show(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_HIDEAPP])
        retValue = hideApp(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_TERMINATEAPP])
        retValue = terminateApp(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_SENDMESSAGE])
        retValue = sendMessage(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_SETACTIVEBOUNDS])
        retValue = setActiveBounds(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_GETACTIVEBOUNDS])
        retValue = getActiveBounds(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_GETINPUTBOUNDS])
        retValue = getInputBounds(args, argCount, result);
    else if (name == f_pluginMethodIdentifiers[METHODID_GETOUTPUTBOUNDS])
        retValue = getOutputBounds(args, argCount, result);
    else
        retValue = false;
    WK_EXIT_DBG();
    return retValue;
}

bool EvoApplication::getAppState(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    APPMGR_APP_STATE appState = APPMGR_APP_STATE_UNDEF;
    APPMGR_APPLICATION_INFO applicationInfo = {{0}, 0};
    APPMGR_APPLICATION_HANDLE appHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    if ((argCount != 0) && (m_appHandle <= 0)) {
        retValue = false;
        WK_ERROR_DBG(("invalid params"));
    } else {
        GET_APPLICATION_HANDLE(m_appHandle, appHandle);
        status = APPMGRGetApplicationInfo(appHandle, &applicationInfo);
        WK_DBG(("APPMGRGetApplicationInfo : status [%d]", status));
        retValue = true;
        if (status == OK) {
            appState = applicationInfo.current_state;
            INT32_TO_NPVARIANT(appState, *result);
        } else {
            WK_ERROR_DBG(("APPMGRGetApplicationInfo failed"));
        }
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::setFocus(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    bool value = false;
    APPMGR_APPLICATION_HANDLE appHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    if ((argCount == 0) && (m_appHandle > 0)){
        GET_APPLICATION_HANDLE(m_appHandle, appHandle);
        /* Set the focus to the given application */
        status = APPMGRApplicationSetFocus(appHandle, TRUE);
        value = (status == OK)? true:false;
        BOOLEAN_TO_NPVARIANT(value, *result);
        retValue = true;
    } else {
        retValue = false;
        WK_ERROR_DBG(("invalid params"));
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::show(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    NPPString message = {0};
    bool value = false;
    BOOLEAN isSame = FALSE;
    BOOLEAN isSetFocus = FALSE;
    APPMGR_APPLICATION_HANDLE appHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    /* Check for the number of arguments passed */
    if ((argCount == EVOAPPLICATION_NUMBER_OF_ARG_SHOW) && (m_appHandle > 0)) {
        GET_APPLICATION_HANDLE(m_appHandle, appHandle);

        if(appHandle != APPMGR_ILLEGAL_APPLICATION_HANDLE) {
            retValue = true;
            if (NPVARIANT_IS_STRING(args[0])) {
                ConvertNPVariantToCString(&args[0], &message);
                /* Read the in first params */
                WKSTRUTIL_APIStrCmp(reinterpret_cast<const UBYTE*>(message.UTF8Characters),
                    reinterpret_cast<const UBYTE *>("true"), &isSame);
                if (isSame == TRUE) {
                    isSetFocus = TRUE;
                } else {
                    WKSTRUTIL_APIStrCmp(reinterpret_cast<const UBYTE*>(message.UTF8Characters),
                        reinterpret_cast<const UBYTE *>("false"), &isSame);
                    if (isSame == TRUE) {
                        isSetFocus = FALSE;
                    }
                }
            } else if (NPVARIANT_IS_BOOLEAN(args[0])) {
                if (args[0].value.boolValue == true) {
                    isSetFocus = TRUE;
            } else {
                    isSetFocus = FALSE;
                }
            } else {
                WK_ERROR_DBG(("Invalid argument expecting String/Boolean format"));
                retValue = false;
            }
        }

        if (retValue == true) {
            status = APPMGRRestoreApplication(appHandle, isSetFocus);
            value = (status == OK)? true:false;
            BOOLEAN_TO_NPVARIANT(value, *result);
        }
    } else {
        WK_ERROR_DBG(("invalid number of params"));
        retValue = false;
    }

    if (message.UTF8Characters)
        NPN_MemFree(message.UTF8Characters);

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::hideApp(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    bool value = false;
    APPMGR_APPLICATION_HANDLE appHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    if ((argCount != 0) && (m_appHandle <= 0)){
        retValue = false;
        WK_ERROR_DBG(("invalid params"));
    } else {
        GET_APPLICATION_HANDLE(m_appHandle, appHandle);
        if(appHandle != APPMGR_ILLEGAL_APPLICATION_HANDLE) {
            status = APPMGRMinimizeApplication(appHandle);
            WK_DBG(("APPMGRMinimizeApplication : status [%d]", status));
            value = (status == OK)? true:false;
            BOOLEAN_TO_NPVARIANT(value, *result);
            retValue = true;
        } else {
            WK_ERROR_DBG(("Illeagal application handle"));
            retValue = false;
        }
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::terminateApp(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    APPMGR_APPLICATION_HANDLE overlayApplicationHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    if (argCount != 0) {
        retValue = false;
        WK_ERROR_DBG(("invalid params"));
    } else {
        status = APPMGROverlayApplicationHandle(&overlayApplicationHandle);
        WK_DBG(("APPMGROverlayApplicationHandle : status [%d]", status));
        retValue = true;
        if (m_appHandle == (overlayApplicationHandle + 1)){
#ifdef ENABLE_MULTI_PROCESS
            status = APPMGRExitOverlayApplication();
            WK_DBG(("APPMGRExitOverlayApplication : status [%d]", status));
#else
            status = APISetMarkerEvent(MARKER_WEBKIT_EXIT_CURRENT);
            WK_DBG(("APISetMarkerEvent : status [%d]", status));
#endif
            BOOLEAN_TO_NPVARIANT(true, *result);
        } else {
            /* Master Application cannot be terminated */
            BOOLEAN_TO_NPVARIANT(false, *result);
        }
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::sendMessage(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    NPPString message = {0};
    bool value = false;
    ULONG messageLen = 0;
    APPMGR_APPLICATION_HANDLE overlayApplicationHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    WK_ENTRY_DBG();

    if (argCount == EVOAPPLICATION_NUMBER_OF_ARG_SENDMESSAGE) {
        /* Send message to the default application. This method is valid on the master application
        object only */
        if ((m_appHandle > 0) && (m_appHandle == static_cast<ULONG>(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE + 1))){  // TODO userData
            /* Get the message length from the first param 'application message' */
            APPMGROverlayApplicationHandle(&overlayApplicationHandle);

            if (NPVARIANT_IS_STRING(args[0])) {
                messageLen = args[0].value.stringValue.UTF8Length + 1;
                ConvertNPVariantToCString(&args[0], &message);
                /* Send data to Master application */
                status = APPMGRApplicationSendMessage(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE,
                             overlayApplicationHandle , reinterpret_cast<UBYTE*>(message.UTF8Characters), messageLen);

                value = (status == OK)? true:false;
                BOOLEAN_TO_NPVARIANT(value, *result);
                retValue = true;
            } else {
                WK_ERROR_DBG(("Invalid argument expecting String"));
                retValue = false;
            }
        } else {
            /* Self posting is not allowed */
            retValue = true;
            WK_DBG(("invalid application object"));
        }
    } else {
        retValue = false;
        WK_DBG(("invalid params"));
    }

    if (message.UTF8Characters)
        NPN_MemFree(message.UTF8Characters);

    WK_EXIT_DBG();

    return retValue;
}


bool EvoApplication::setActiveBounds(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    STATUS status = ERROR;
    APPMGR_RECTANGLE boundRect = {0};
    APPMGR_APPLICATION_HANDLE appHandle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    bool retValue = false;

    if ((EVOAPPLICATION_NO_OF_ARGUMENTS_FOR_SET_BOUNDS == argCount) && args != NULL) {

        if (NPVARIANT_IS_DOUBLE(args[0]) && NPVARIANT_IS_DOUBLE(args[1])
            && NPVARIANT_IS_DOUBLE(args[2]) && NPVARIANT_IS_DOUBLE(args[3])) {

            boundRect.x = static_cast<USHORT>(NPVARIANT_TO_INT32(args[0]));
            boundRect.y = static_cast<USHORT>(NPVARIANT_TO_INT32(args[1]));
            boundRect.width = static_cast<USHORT>(NPVARIANT_TO_INT32(args[2]));
            boundRect.height = static_cast<USHORT>(NPVARIANT_TO_INT32(args[3]));

            if (m_appHandle > 0){
                GET_APPLICATION_HANDLE(m_appHandle, appHandle);

                if(appHandle != APPMGR_ILLEGAL_APPLICATION_HANDLE) {
                /* Setting the application Bounds */
                    status = APPMGRSetApplicationBounds(appHandle, &boundRect);
                    retValue = true;
                    if (OK == status) {
                        BOOLEAN_TO_NPVARIANT(true, *result);
                    } else {
                        BOOLEAN_TO_NPVARIANT(false, *result);
                        WK_ERROR_DBG(("APPMGRSetApplicationBounds status[%d]", status));
                    }
                } else  {
                    BOOLEAN_TO_NPVARIANT(false, *result);
                    retValue = true;
                    WK_ERROR_DBG(("Invalid Application Handle"));
                }
            } else {
                retValue = true;
                WK_ERROR_DBG(("invalid appHandle "));
            }
        } else {
            WK_ERROR_DBG(("Invalid Parameter Expecting argument in Number format"));
            retValue = false;
        }
    } else {
        WK_ERROR_DBG(("Invalid number of argument"));
        retValue = false;
    }

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::getActiveBounds(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    retValue = CreateJSONStringForBoundsType(m_appHandle, BOUND_TYPE_ACTIVE, result);

    WK_DBG(("retValue [%d]", retValue));

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::getInputBounds(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    retValue = CreateJSONStringForBoundsType(m_appHandle, BOUND_TYPE_INPUT, result);

    WK_DBG(("retValue[%d]", retValue));

    WK_EXIT_DBG();

    return retValue;
}

bool EvoApplication::getOutputBounds(const NPVariant* args, uint32_t argCount, NPVariant* result)
{
    bool retValue = false;

    WK_ENTRY_DBG();

    retValue = CreateJSONStringForBoundsType(m_appHandle, BOUND_TYPE_OUTPUT, result);

    WK_DBG(("retValue [%d]", retValue));

    WK_EXIT_DBG();

    return retValue;
}

static bool CreateJSONStringForBoundsType(ULONG applicationHandle, BOUND_TYPE boundType, NPVariant*  outResult)
{
    STATUS status                                   = ERROR;
    UBYTE *buffer                                   = NULL;
    APPMGR_APPLICATION_INFO senderApplicationInfo = {{0}, 0};
    APPMGR_APPLICATION_HANDLE appHandle            = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    APPMGR_RECTANGLE *boundRect                    = NULL;
    bool retValue = false;

    if (applicationHandle > 0) {
        GET_APPLICATION_HANDLE(applicationHandle, appHandle);

        if(appHandle != APPMGR_ILLEGAL_APPLICATION_HANDLE) {
            status = APPMGRGetApplicationInfo(appHandle, &senderApplicationInfo);
        } else {
            WK_ERROR_DBG(("Invalid Application Handle"));
        }

        if (OK == status) {
            WK_DBG(("Allocating Memory of size : [%d]", EVOAPPLICATION_JSON_STR_LEN_FOR_BOUND_OBJ));
            buffer = static_cast<UBYTE *>(NPN_MemAlloc(EVOAPPLICATION_JSON_STR_LEN_FOR_BOUND_OBJ));

            if (NULL != buffer) {
                if(boundType == BOUND_TYPE_ACTIVE) {
                    boundRect = &senderApplicationInfo.overlay_rect;
                } else if(boundType == BOUND_TYPE_INPUT) {
                    boundRect = &senderApplicationInfo.overlay_input_rect;
                } else if(boundType == BOUND_TYPE_OUTPUT) {
                    boundRect = &senderApplicationInfo.overlay_output_rect;
                } else {
                    WK_ERROR_DBG(("invalid Bound Type"));
                }

                if(NULL != boundRect) {
                    status = WKSTRUTIL_APISprintf(0, reinterpret_cast<UBYTE *>(buffer), reinterpret_cast<const UBYTE*>("({\"%s\":%d, \"%s\":%d, \"%s\":%d, \"%s\":%d})"),
                        EVOAPPLICATION_BOUND_OBJ_X_STR, boundRect->x, EVOAPPLICATION_BOUND_OBJ_Y_STR, boundRect->y,
                        EVOAPPLICATION_BOUND_OBJ_WIDTH_STR, boundRect->width, EVOAPPLICATION_BOUND_OBJ_HEIGHT_STR, boundRect->height);

                    WK_DBG(("JSON String created for bound object is: %s", buffer));
                } else {
                    WK_ERROR_DBG(("boundRect is null"));
                }

                if (OK == status) {
                    bool evalStatus = evaluateJson(reinterpret_cast<const char *>(buffer), outResult);
                    WK_DBG(("evaluateJson status : [%d]", evalStatus));
                    if (evalStatus == false)
                        NULL_TO_NPVARIANT(*outResult);
                } else {
                    WK_ERROR_DBG(("Error in creating JSON String status[%d]", status));
                    NULL_TO_NPVARIANT(*outResult);
                }

                NPN_MemFree(buffer);
                buffer = NULL;
                retValue = true;
            } else {
                WK_ERROR_DBG (("data Buffer is null, error in malloc"));
                retValue = true;
            }
        } else {
            WK_ERROR_DBG(("APPMGRGetApplicationInfo status failed status[%d]", status));
        }
    } else {
        retValue = false;
        WK_ERROR_DBG(("invalid params"));
    }

    WK_EXIT_DBG(("ret[%d]", ret));
    return retValue;
}

#endif


