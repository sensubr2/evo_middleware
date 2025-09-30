/*****************************************************************************
*  Copyright (c) Cisco Systems Inc. 2014
*
*  P R O P R I E T A R Y  & C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  Cisco Systems and may not be used except in accordance with the terms
*  of the license that you have entered into with Cisco Systems Inc..
*  Use of this material without an express license from Cisco Systems Inc.
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Web Intent Plugin - intent events notification
*  File Name           :  nfp_webintent.c
*  Author              :  Prabahar karnamaharajan
*
*  Description         :  To support web intent events for HTML apps
*
*
******************************************************************************/
#include <string.h>
#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

#include "apitype.h"
#include "apiinit.h"
#include "appmgrintent.h"

#include "systemitc_api.h"
#include "systemutil_common.h"
#include "systemutil_dlist.h"
#include "systemutil_json.h"


#ifdef FEATURE_NOTIFICATION_SERVICES_SUPPORT
#include "tms_msg_target_ids.h"
#include "ns.h"
#endif /* FEATURE_NOTIFICATION_SERVICES_SUPPORT */

#include "nfengine.h"
#include "netappdef.h"
#include "nfmem.h"
#include "nfplugin.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
#define NF_DBG(_msg_)    NF_WEBINTENT_DBG(_msg_)
#else
#define NF_DBG(_msg_)    /* NOP */
#endif /* NF_DEBUG */

#define WEBINTENT_PLUGIN_VERSION                       (1)
#define WEBINTENT_EVENT_ONINTENT                       "onIntent_0"
#define WEBINTENT_MAX_PENDING_INTENTS                  (50)

#define WEBINTENT_SERVICE_EVENT_TYPE_PREFIX   "{\"eventType\" : \"service\", \"eventData\" : "
#define WEBINTENT_SERVICE_EVENT_TYPE_SUFFIX   " }"

typedef enum _WEBINTENT_PLUGIN_METH
{
      /* 00 */ WEBINTENT_PLUGIN_METH_GET_ONINTENT_DATA
    , /* 01 */ WEBINTENT_PLUGIN_METH_ENABLE_EVENT_POST
    , /* 02 */ WEBINTENT_PLUGIN_METH_MAX

} WEBINTENT_PLUGIN_METH;

typedef struct _WEBINTENT_PLUGIN_INFO
{
    NPP                     plugin_instance;

    TNDCEventListener       on_intent;
    BOOLEAN                 is_event_post_enabled;

    BOOLEAN                 is_intent_list_valid;
    SYSTEMUTIL_CTX_Context  webintent_ctx;
    SYSTEMUTIL_DLIST_List_t pending_intents;

#ifdef FEATURE_NOTIFICATION_SERVICES_SUPPORT
    NS_MSG_EVENT_LISTENER_H ns_on_intent_listener;
#endif /* FEATURE_NOTIFICATION_SERVICES_SUPPORT */

} WEBINTENT_PLUGIN_INFO;

/*{{{ Plugin class functions */
static slim_bool WEBINTENT_InitializeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static void WEBINTENT_FinalizeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static NPError WEBINTENT_New(_in_ NPMIMEType mime_type, _in_ NPP instance,
    _in_ uint16 mode, _in_ int16 argc, _in_ char *argn[], _in_ char *argv[],
    _in_ NPSavedData *saved_data);

static NPError WEBINTENT_Destroy(_in_ NPP instance, _in_ NPSavedData **saved_data);

static NPError WEBINTENT_SetWindow(_in_ NPP instance, _in_ NPWindow *window);

static NPError WEBINTENT_GetValue(_in_ NPP instance, _in_ NPPVariable variable,
    _out_ void *ret_value);

static int16 WEBINTENT_EventHandler(_in_ NPP instance, _in_ void *event);
/*}}}*/


/*{{{ WEBINTENT methods */
static slim_int WEBINTENT_GetOnIntentData(_in_ NPP instance,
    _in_ TNDCObjectInfo *obj_info, _in_ TNDCMethodInfo *method_info,
    _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

static slim_int WEBINTENT_EnableEventPost(_in_ NPP instance,
    _in_ TNDCObjectInfo *obj_info, _in_ TNDCMethodInfo *method_info,
    _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Internal functions */

#ifdef FEATURE_NOTIFICATION_SERVICES_SUPPORT
static void RegisterOnIntentEvent(_in_ uint32_t user_data);

static void UnRegisterOnIntentEvent(void);

static void NotificationServiceEventHandler(_in_ void *event_msg,
    _in_ uint32_t  msg_size, _in_ uint32_t  user_data);
#endif /* FEATURE_NOTIFICATION_SERVICES_SUPPORT */

static STATUS ParseOnIntentMsg(_in_ UBYTE *json_msg, _out_ ULONG *intent_handle,
    _out_ uint32_t *intent_size);

static void PrepareOnIntentEvent(_in_ UBYTE *json_msg, _in_ ULONG length,
    _in_ uint32_t user_data);

static void SendOnIntentEvent(void);

static void InitIntentsList(void);

static STATUS AppendToIntentsList(_in_ char *str);

static void RemoveFromHeadOfIntentsList(_out_ char **str);

static void GetNumberOfItemsInIntentsList(_out_ int *count);

static void DeleteIntentsList(void);

static void* ContextMalloc(_in_ uint32_t size);

static SYSTEM_STATUS ContextFree(_in_ void *ptr);

static int ContextPrintMsg(_in_ char *msg);

static int ContextPrintError(_in_ char *msg);
/*}}}*/


static WEBINTENT_PLUGIN_INFO f_webintent_plugin_info;

static NF_PLUGIN_METH_FORMAT f_webintent_plugin_methods[] = {
      {(const BYTE*)"getOnIntentData", WEBINTENT_PLUGIN_METH_GET_ONINTENT_DATA, WEBINTENT_GetOnIntentData, 0}
    , {(const BYTE*)"enableEventPost", WEBINTENT_PLUGIN_METH_ENABLE_EVENT_POST, WEBINTENT_EnableEventPost, 0}
};

/*********************************************************************
*              Public Functions exposed to other modules
*********************************************************************/
slim_bool NDS_NF_RegisterWebIntent(_in_ TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;
    slim_bool       nfp_status    = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterWebIntent"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    if (self != slim_nil)
    {
        plugin_class.fSize         = sizeof(TNSPlugin_Class);
        plugin_class.fFlag         = 0;
        plugin_class.fName         = String_NewCS(SLIM_T(PLUGIN_NAME_WEB_INTENT));
        plugin_class.fDescription  = String_NewCS(SLIM_T(PLUGIN_NAME_WEB_INTENT));

        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_WEB_INTENT));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_WEB_INTENT));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_WEB_INTENT));

        plugin_class.fClassInitProc    = WEBINTENT_InitializeClass;
        plugin_class.fClassFinProc     = WEBINTENT_FinalizeClass;

        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = WEBINTENT_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = WEBINTENT_New;
        plugin_class.fNPPFuncs.destroy   = WEBINTENT_Destroy;
        plugin_class.fNPPFuncs.setwindow = WEBINTENT_SetWindow;
        plugin_class.fNPPFuncs.event     = WEBINTENT_EventHandler;
        plugin_class.fNPPFuncs.getvalue  = WEBINTENT_GetValue;

        if ((slim_nil != plugin_class.fName) && (slim_nil != plugin_class.fDescription)
            && (slim_nil != plugin_class.fMIMEType) && (slim_nil != plugin_class.fSuffixes)
            && (slim_nil != plugin_class.fFileOpenName))
        {
            nfp_status = TNSPlugin_RegisterClass(self, &plugin_class);
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterVWS: plugin_class is having NULL string"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterWebIntent: self is NULL"));
    }

    if (slim_true == nfp_status)
    {
        NF_DBG(("NDS_NF_RegisterWebIntent: MIME[%s] success", PLUGIN_MIMETYPE_WEB_INTENT));
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterWebIntent: MIME[%s] failed", PLUGIN_MIMETYPE_WEB_INTENT));
    }

    NF_DBG(("NDS_NF_RegisterWebIntent: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterWebIntent"));
    return nfp_status;
}

void WEBINTENT_OnIntentEvent(void)
{
    slim_int nfp_status = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("WEBINTENT_OnIntentEvent"));

#ifdef SLIM_CONFIG_DOM
    if (slim_nil != f_webintent_plugin_info.plugin_instance)
    {
        if (TRUE == f_webintent_plugin_info.is_event_post_enabled)
        {
            nfp_status = APA_DispatchEvent(f_webintent_plugin_info.plugin_instance,
                &(f_webintent_plugin_info.on_intent), NULL, 0);

            if (SLIM_E_OK == nfp_status)
            {
                f_webintent_plugin_info.is_event_post_enabled = FALSE;

                NF_DBG(("WEBINTENT_OnIntentEvent: sets is_event_post_enabled to FALSE"));
            }
            else
            {
                NF_ERROR_DBG(("WEBINTENT_OnIntentEvent: APA_DispatchEvent failed, nfp_status[%d]",
                    nfp_status));
            }
        }
        else
        {
            NF_DBG(("WEBINTENT_OnIntentEvent: Action not taken is_event_post_enabled[%d]",
                f_webintent_plugin_info.is_event_post_enabled));
        }
    }
    else
    {
        NF_DBG(("WEBINTENT_OnIntentEvent: plugin [%s] is not alive", PLUGIN_MIMETYPE_WEB_INTENT));
    }
#endif /* SLIM_CONFIG_DOM */

    NF_EXIT_DBG(("WEBINTENT_OnIntentEvent"));
}


/******************************************************************************
*                        Plugin class functions
******************************************************************************/
static slim_bool WEBINTENT_InitializeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    slim_bool nfp_status = slim_true;

    NF_ENTRY_DBG(("WEBINTENT_InitializeClass"));

    NF_DBG(("WEBINTENT_InitializeClass: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("WEBINTENT_InitializeClass"));
    return nfp_status;
}

static void WEBINTENT_FinalizeClass(_in_ TNSPlugin *self,
    _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("WEBINTENT_FinalizeClass"));

    NF_EXIT_DBG(("WEBINTENT_FinalizeClass"));
}

static NPError WEBINTENT_New(_in_ NPMIMEType mime_type, _in_ NPP instance,
    _in_ uint16 mode, _in_ int16 argc, _in_ char *argn[],
    _in_ char *argv[], _in_ NPSavedData *saved_data)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("WEBINTENT_New"));
    NF_PARAM_DBG(("WEBINTENT_New: instance[%p]", instance));

    if (slim_nil != f_webintent_plugin_info.plugin_instance)
    {
        NF_DBG(("WEBINTENT_New: Already one instance[%p] is active !!",
                f_webintent_plugin_info.plugin_instance));

#ifdef FEATURE_NOTIFICATION_SERVICES_SUPPORT
        UnRegisterOnIntentEvent();
#endif /* FEATURE_NOTIFICATION_SERVICES_SUPPORT */

        NFPLUGIN_RemoveEventListener(&f_webintent_plugin_info.on_intent);
        DeleteIntentsList();
    }

    memset(&f_webintent_plugin_info, 0, sizeof(WEBINTENT_PLUGIN_INFO));
    f_webintent_plugin_info.is_event_post_enabled = TRUE;
    f_webintent_plugin_info.plugin_instance = instance;

    InitIntentsList();
    NFPLUGIN_AddEventListener(&f_webintent_plugin_info.on_intent, argc, argn,
                               argv, WEBINTENT_EVENT_ONINTENT);

#ifdef FEATURE_NOTIFICATION_SERVICES_SUPPORT
    RegisterOnIntentEvent((uint32_t)instance);
#endif /* FEATURE_NOTIFICATION_SERVICES_SUPPORT */

    NF_DBG(("WEBINTENT_New: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("WEBINTENT_New"));
    return nfp_error;
}

static NPError WEBINTENT_Destroy(_in_ NPP instance, _in_ NPSavedData **saved_data)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("WEBINTENT_Destroy"));
    NF_PARAM_DBG(("WEBINTENT_Destroy: instance[%p]", instance));

    if (instance == f_webintent_plugin_info.plugin_instance)
    {

#ifdef FEATURE_NOTIFICATION_SERVICES_SUPPORT
        UnRegisterOnIntentEvent();
#endif /* FEATURE_NOTIFICATION_SERVICES_SUPPORT */

        NFPLUGIN_RemoveEventListener(&f_webintent_plugin_info.on_intent);
        DeleteIntentsList();
        memset(&f_webintent_plugin_info, 0, sizeof(WEBINTENT_PLUGIN_INFO));

        NF_DBG(("WEBINTENT_Destroy: plugin instance destroyed"));
    }

    NF_DBG(("WEBINTENT_Destroy: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("WEBINTENT_Destroy"));
    return nfp_error;
}


static NPError WEBINTENT_SetWindow(_in_ NPP instance, _in_ NPWindow *window)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("WEBINTENT_SetWindow"));

    NF_DBG(("WEBINTENT_SetWindow: nfp_status[%d]", nfp_error));
    NF_EXIT_DBG(("WEBINTENT_SetWindow"));
    return nfp_error;
}

static NPError WEBINTENT_GetValue(_in_ NPP instance, _in_ NPPVariable variable,
    _out_ void *ret_value)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("WEBINTENT_GetValue"));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        nfp_error = NFPLUGIN_RegisterNdcObject(instance, NULL, 0,
            f_webintent_plugin_methods, WEBINTENT_PLUGIN_METH_MAX,
            (slim_opaque)SLIM_T("WEBINTENT"), NFPLUGIN_NDCDeleteCallback);

        if (NPERR_NO_ERROR != nfp_error)
        {
            NF_ERROR_DBG(("WEBINTENTGetValue: NFPLUGIN_RegisterNdcObject failed, nfp_error[%d]",
                nfp_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("WEBINTENTGetValue: variable[%d] is invalid", variable));
    }

    NF_DBG(("WEBINTENTGetValue: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("WEBINTENTGetValue"));
    return nfp_error;
}

static int16 WEBINTENT_EventHandler(_in_ NPP instance, _in_ void *event)
{
    int16 nfp_status = slim_true;

    NF_ENTRY_DBG(("WEBINTENT_EventHandler"));

    NF_DBG(("WEBINTENT_EventHandler: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("WEBINTENT_EventHandler"));
    return nfp_status;
}

/*******************************************************************************
*                         WEBINTENT Plugin methods
*******************************************************************************/
static slim_int WEBINTENT_GetOnIntentData(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
         _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    char     *msg       = NULL;
    slim_int nfp_status = SLIM_E_OK;
    int      count      = 0;

    NF_ENTRY_DBG(("WEBINTENT_GetOnIntentData"));

    if ((slim_nil != instance) && (slim_nil != result)
       && NFPLUGIN_IsValidJsParams(f_webintent_plugin_methods[WEBINTENT_PLUGIN_METH_GET_ONINTENT_DATA].argc, argc, argv))
    {
        GetNumberOfItemsInIntentsList(&count);

        if (0 < count)
        {
            RemoveFromHeadOfIntentsList(&msg);
        }
        else
        {
            NF_DBG(("WEBINTENT_GetOnIntentData: intent list is empty"));
        }
    }

    if (NULL != msg)
    {
        result->uEval.fType = SLIM_NDC_VALUE_TYPE_EVAL;
        result->uEval.fEval = String_NewCS(SLIM_T((slim_char *)msg));

        NFMEM_Free(msg);
        msg = NULL;

        NF_DBG(("WEBINTENT_GetOnIntentData: success in reading intent data"));
    }
    else
    {
        result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;

        NF_DBG(("WEBINTENT_GetOnIntentData: not found any message in list"));
    }

   NF_DBG(("WEBINTENT_GetOnIntentData: nfp_status[%d]", nfp_status));
   NF_EXIT_DBG(("WEBINTENT_GetOnIntentData"));
   return nfp_status;
}

static slim_int WEBINTENT_EnableEventPost(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
         _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    int             count           = 0;

    NF_ENTRY_DBG(("WEBINTENT_EnableEventPost"));

    if ((slim_nil != instance)
        && NFPLUGIN_IsValidJsParams(f_webintent_plugin_methods[WEBINTENT_PLUGIN_METH_ENABLE_EVENT_POST].argc, argc, argv))
    {
        f_webintent_plugin_info.is_event_post_enabled = TRUE;

        GetNumberOfItemsInIntentsList(&count);

        if (0 < count)
        {
            SendOnIntentEvent();
        }
        else
        {
            NF_DBG(("WEBINTENT_EnableEventPost: intent list is empty"));
        }

        nfp_meth_status = NFP_METH_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("WEBINTENT_EnableEventPost: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("WEBINTENT_EnableEventPost: result is NULL"));
    }

    NF_DBG(("WEBINTENT_EnableEventPost: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("WEBINTENT_EnableEventPost"));
    return nfp_status;
}

/***************************************************************************************
*                      Internal Function
***************************************************************************************/
#ifdef FEATURE_NOTIFICATION_SERVICES_SUPPORT
static void RegisterOnIntentEvent(_in_ uint32_t user_data)
{
    NS_STATUS         ns_status   = NS_STATUS_FAILURE;
    STATUS            status      = ERROR;
    TMS_MSG_TARGET_ID function_id = TMS_MSG_TARGET_ID_CMAF_ONINTENT;

    NF_PARAM_DBG(("RegisterOnIntentEvent: with user_data[%d]", user_data));

    ns_status = APINSRegsiterEventListener(function_id,
                    NotificationServiceEventHandler, user_data,
                    &(f_webintent_plugin_info.ns_on_intent_listener));

    if (NS_STATUS_OK == ns_status)
    {
        status = APPMGREnableIntentNotification(TRUE);

        if (OK != status)
        {
            NF_ERROR_DBG(("RegisterOnIntentEvent: APPMGREnableIntentNotification failed, status[%d]",
                status));
        }
    }
    else
    {
        NF_ERROR_DBG(("RegisterOnIntentEvent:failed with - ns_status[%d]",
            ns_status));
    }
}

static void UnRegisterOnIntentEvent(void)
{
    NS_STATUS ns_status = NS_STATUS_FAILURE;
    STATUS    status    = ERROR;

    ns_status = APINSUnRegsiterEventListener(f_webintent_plugin_info.ns_on_intent_listener);

    if (NS_STATUS_OK == ns_status)
    {
        status = APPMGREnableIntentNotification(FALSE);

        if (OK != status)
        {
            NF_ERROR_DBG(("UnRegisterOnIntentEvent: APPMGREnableIntentNotification failed, status[%d]",
                status));
        }
    }
    else
    {
        NF_ERROR_DBG(("UnRegisterOnIntentEvent:failed with - ns_status[%d]",
            ns_status));
    }
}

static void NotificationServiceEventHandler(_in_ void *event_msg,
    _in_ uint32_t msg_size, _in_ uint32_t user_data)
{
    NS_EVENT_NOTIFY_PAYLOAD *ns_payload = NULL;

    NF_PARAM_DBG(("NotificationServiceEventHandler: with event_msg[%p] msg_size[%d] user_data[%d]",
        event_msg, msg_size, user_data));

    if (NULL != event_msg)
    {
        ns_payload = (NS_EVENT_NOTIFY_PAYLOAD*)event_msg;

        if (NULL != ns_payload->buffer)
        {
            NF_DBG((" NotificationServiceEventHandler: with msg[%p] size[%d]",
                ns_payload->buffer, ns_payload->buffer_size));

            PrepareOnIntentEvent(ns_payload->buffer, ns_payload->buffer_size, user_data);
        }
        else
        {
            NF_ERROR_DBG(("NotificationServiceEventHandler: failed, got null intent msg"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NotificationServiceEventHandler: got null msg"));
    }
}
#endif /* FEATURE_NOTIFICATION_SERVICES_SUPPORT */

static STATUS ParseOnIntentMsg(_in_ UBYTE *json_msg, _out_ ULONG *intent_handle,
    _out_ uint32_t *intent_size)
{
    STATUS                      status     = ERROR;
    SYSTEMUTIL_JSON_Item  rootJsonItem     = NULL;
    SYSTEMUTIL_JSON_Item  jsonItem         = NULL;
    SYSTEM_STATUS         sys_status       = SYSTEMUTIL_STATUS_FAILED;


    if(NULL != json_msg && NULL != intent_handle && NULL != intent_size)
    {
        if (TRUE == f_webintent_plugin_info.is_intent_list_valid)
        {
            rootJsonItem = SYSTEMUTIL_JSON_Parse((const char*)json_msg, f_webintent_plugin_info.webintent_ctx);
            if(NULL != rootJsonItem)
            {
                jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_WEBINTENT_HANDLE);
                if(jsonItem == NULL)
                {
                    NF_ERROR_DBG(("ParseOnIntentMsg: GetItem from JSON, webintent handle failed"));
                }
                else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)
                {
                    NF_ERROR_DBG(("ParseOnIntentMsg: Failed to find webintent handle"));
                }
                else
                {
                    *intent_handle = SYSTEMUTIL_JSON_Item_GetUInt32(jsonItem);

                     jsonItem = SYSTEMUTIL_JSON_Object_GetItem(rootJsonItem, JSON_FIELD_WEBINTENT_SIZE);
                     if(jsonItem == NULL)
                     {
                         NF_ERROR_DBG(("ParseOnIntentMsg: GetItem from JSON, webintent size failed"));
                     }
                     else if(SYSTEMUTIL_JSON_Item_GetType(jsonItem) != SYSTEMUTIL_JSON_ITEM_TYPE_NUMBER)
                     {
                         NF_ERROR_DBG(("ParseOnIntentMsg: Failed to find webintent size"));
                     }
                     else
                     {
                         *intent_size = SYSTEMUTIL_JSON_Item_GetUInt32(jsonItem);
                         status = OK;
                     }
                }
                if (SYSTEMUTIL_STATUS_OK != (sys_status = SYSTEMUTIL_JSON_Item_Delete(rootJsonItem)))
                {
                     NF_ERROR_DBG(("ParseOnIntentMsg: Failed to free JSON object, status[%d]", sys_status));
                     status = ERROR;
                }
            }
            else
            {
                NF_ERROR_DBG(("ParseOnIntentMsg: Failed to find root json item"));
            }
        }
        else
        {
            NF_ERROR_DBG(("ParseOnIntentMsg: failed, is_intent_list_valid [%d]",
            f_webintent_plugin_info.is_intent_list_valid));
        }
    }
    else
    {
        NF_ERROR_DBG(("ParseOnIntentMsg: null error json_msg[%p] intent_handle[%p] intent_size[%p]",
            json_msg, intent_handle, intent_size));
    }

    NF_DBG(("ParseOnIntentMsg: status[%d]", status));
    return status;
}

static void PrepareOnIntentEvent(_in_ UBYTE *json_msg, _in_ ULONG length,
    _in_ uint32_t user_data)
{
    char *msg = NULL;
    ULONG buffer_size = 0;
    UBYTE *intent_data = NULL;
    ULONG intent_handle = 0;
    uint32_t intent_size = 0;
    APPMGR_WI_STATUS status = APPMGR_WI_STATUS_ERROR;

    NF_PARAM_DBG(("PrepareOnIntentEvent: with json_msg[%p] length[%d] user_data[%d]",
        json_msg, length, user_data));

    if (user_data == (uint32_t)f_webintent_plugin_info.plugin_instance)
    {
        NF_DBG(("PrepareOnIntentEvent:Received msg as [%p] of len[%ld]",
            json_msg, length));

        status = ParseOnIntentMsg(json_msg, &intent_handle, &intent_size);

        if(OK == status)
        {

            NF_DBG(("PrepareOnIntentEvent: got intent_handle[%ld] intent_size[%d]", intent_handle, intent_size));
            intent_data = NFMEM_Malloc(intent_size + 1);

            if(NULL != intent_data)
            {
                memset(intent_data, 0, (intent_size + 1));
                /* Here intent details are retrieved using handle. clean
                   up of intent's internal memory will happen in appmgr after
                   receiving the intent response or on being timed out.
                 */
                status = APPMGRGetIntentDataUsingHandle(intent_handle, intent_data, (intent_size + 1));

                if(APPMGR_WI_STATUS_OK == status)
                {
                    buffer_size = strlen(WEBINTENT_SERVICE_EVENT_TYPE_PREFIX) +
                        strlen((const char *)intent_data) + strlen(WEBINTENT_SERVICE_EVENT_TYPE_SUFFIX);
                    msg = NFMEM_Malloc(buffer_size + 1);

                    if (NULL != msg)
                    {
                        memset(msg, 0, (buffer_size + 1));

                        sprintf(msg, "%s%s%s", WEBINTENT_SERVICE_EVENT_TYPE_PREFIX, intent_data,
                            WEBINTENT_SERVICE_EVENT_TYPE_SUFFIX);
                        msg[buffer_size] = '\0';

                        NF_DBG(("PrepareOnIntentEvent: buffer_size[%ld] msg[%p]", buffer_size, msg));

                        if (OK == AppendToIntentsList(msg))
                        {
                            SendOnIntentEvent();
                        }
                        else
                        {
                            NFMEM_Free(msg);
                            msg = NULL;

                            NF_ERROR_DBG(("PrepareOnIntentEvent: failed to append intent event"));
                        }
                    }
                    else
                    {
                        NF_ERROR_DBG(("PrepareOnIntentEvent: NFMEM_Malloc failed, size[%ld]", (buffer_size + 1)));
                    }
                }
                else
                {
                    NF_ERROR_DBG(("PrepareOnIntentEvent: failed in APPMGRGetIntentDataUsingHandle with status[%d]", status));
                }

                NFMEM_Free(intent_data);
                intent_data = NULL;
            }
            else
            {
                NF_ERROR_DBG(("PrepareOnIntentEvent: NFMEM_Malloc failed, size[%d]", (intent_size + 1)));
            }
        }
        else
        {
            NF_ERROR_DBG(("PrepareOnIntentEvent: failed in ParseOnIntentMsg, status[%d]", status));
        }
    }
    else
    {
       NF_DBG(("PrepareOnIntentEvent: plugin instance[%p] not active",
           f_webintent_plugin_info.plugin_instance));
    }
}

static void SendOnIntentEvent(void)
{
    APISetMarkerEvent(MARKER_NETFRONT_WEBINTENT_ON_INTENT);
    NF_DBG(("SendOnIntentEvent: MARKER_NETFRONT_WEBINTENT_ON_INTENT done"));
}

static void InitIntentsList(void)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    SYSTEMUTIL_DLIST_Init();
    sys_status = SYSTEMUTIL_CTX_ContextCreate(
        &f_webintent_plugin_info.webintent_ctx, ContextMalloc, ContextFree,
        ContextPrintMsg, ContextPrintError);

    if (SYSTEMUTIL_STATUS_OK == sys_status)
    {
        sys_status = SYSTEMUTIL_DLIST_Create(&f_webintent_plugin_info.pending_intents,
            f_webintent_plugin_info.webintent_ctx, WEBINTENT_MAX_PENDING_INTENTS);

        if (SYSTEMUTIL_STATUS_OK == sys_status)
        {
            f_webintent_plugin_info.is_intent_list_valid = TRUE;

            NF_DBG(("InitIntentsList: List creation success"));
        }
        else
        {
            NF_ERROR_DBG(("InitIntentsList: List creation failed sys_status[%x]",
                sys_status));

            SYSTEMUTIL_CTX_ContextDestroy(f_webintent_plugin_info.webintent_ctx);
            f_webintent_plugin_info.webintent_ctx   = NULL;
            f_webintent_plugin_info.pending_intents = NULL;
        }
    }
    else
    {
        NF_ERROR_DBG(("InitIntentsList: context creation failed sys_status[%x]",
            sys_status));
    }
}

static STATUS AppendToIntentsList(_in_ char *str)
{
    SYSTEMUTIL_DLIST_ListNode_t node       = NULL;
    SYSTEM_STATUS               sys_status = SYSTEMUTIL_STATUS_FAILED;
    STATUS                      status     = ERROR;

    if (TRUE == f_webintent_plugin_info.is_intent_list_valid)
    {
        sys_status = SYSTEMUTIL_DLIST_NodeCreate(&node,
            f_webintent_plugin_info.webintent_ctx, str);

        if (SYSTEMUTIL_STATUS_OK == sys_status)
        {
            sys_status = SYSTEMUTIL_DLIST_Append(
                f_webintent_plugin_info.pending_intents, node);

            if (SYSTEMUTIL_STATUS_OK == sys_status)
            {
                status = OK;

                NF_DBG(("AppendToIntentsList: Added node to list"));
            }
            else
            {
                NF_ERROR_DBG(("AppendToIntentsList: append failed sys_status[%x]",
                    sys_status));
                SYSTEMUTIL_DLIST_NodeDestroy(node);
                node = NULL;
            }
        }
        else
        {
            NF_ERROR_DBG(("AppendToIntentsList: Node creation failed sys_status[%x]",
                sys_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("AppendToIntentsList: failed, is_intent_list_valid [%d]",
            f_webintent_plugin_info.is_intent_list_valid));
    }

    NF_DBG(("AppendToIntentsList: status[%d]", status));
    return status;
}

static void RemoveFromHeadOfIntentsList(_out_ char **str)
{
    SYSTEMUTIL_DLIST_ListNode_t node       = NULL;
    SYSTEM_STATUS               sys_status = SYSTEMUTIL_STATUS_FAILED;

    if (TRUE == f_webintent_plugin_info.is_intent_list_valid)
    {
        if (NULL != str)
        {
            *str = NULL;
            sys_status = SYSTEMUTIL_DLIST_RemoveFirst(
                f_webintent_plugin_info.pending_intents, &node);

            if (SYSTEMUTIL_STATUS_OK == sys_status)
            {
                *str = SYSTEMUTIL_DLIST_NodeGet(node);
                sys_status = SYSTEMUTIL_DLIST_NodeDestroy(node);
                node = NULL;

                if (SYSTEMUTIL_STATUS_OK != sys_status)
                {
                    NF_ERROR_DBG(("RemoveFromHeadOfIntentsList: SYSTEMUTIL_DLIST_NodeDestroy failed, sys_status[%x]",
                        sys_status));
                }

                NF_DBG(("RemoveFromHeadOfIntentsList: Returning item = %p", *str));
            }
            else
            {
                NF_ERROR_DBG(("RemoveFromHeadOfIntentsList: failed to remove first sys_status[%x]",
                    sys_status));
            }
        }
        else
        {
            NF_ERROR_DBG(("RemoveFromHeadOfIntentsList: failed, got null out param"));
        }
    }
    else
    {
        NF_ERROR_DBG(("RemoveFromHeadOfIntentsList: failed, is_intent_list_valid [%d]",
            f_webintent_plugin_info.is_intent_list_valid));
    }
}

static void GetNumberOfItemsInIntentsList(_out_ int *count)
{
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;

    if (TRUE == f_webintent_plugin_info.is_intent_list_valid)
    {
        if (NULL != count)
        {
            sys_status = SYSTEMUTIL_DLIST_Count(f_webintent_plugin_info.pending_intents,
                (SYSTEMUTIL_DLIST_Count_t *)count);

            if (SYSTEMUTIL_STATUS_OK == sys_status)
            {
               NF_DBG(("GetNumberOfItemsInIntentsList: Number of items = %d", *count));
            }
            else
            {
                NF_ERROR_DBG(("GetNumberOfItemsInIntentsList: failed in dlist count sys_status[%x]",
                    sys_status));
            }
        }
        else
        {
            NF_ERROR_DBG(("GetNumberOfItemsInIntentsList: failed, got null out param"));
        }
    }
    else
    {
        NF_ERROR_DBG(("GetNumberOfItemsInIntentsList: failed, is_intent_list_valid [%d]",
            f_webintent_plugin_info.is_intent_list_valid));
    }
}

static void DeleteIntentsList(void)
{
    char          *msg       = NULL;
    SYSTEM_STATUS sys_status = SYSTEMUTIL_STATUS_FAILED;
    int           count      = 0;

    if (TRUE == f_webintent_plugin_info.is_intent_list_valid)
    {
        GetNumberOfItemsInIntentsList(&count);

        NF_DBG(("DeleteIntentsList: got noOfNodes[%d]", count));

        while (0 < count)
        {
            RemoveFromHeadOfIntentsList(&msg);

            if (NULL != msg)
            {
               NF_DBG(("DeleteIntentsList: free msg[%p]", msg));

               NFMEM_Free(msg);
               msg = NULL;
            }
            else
            {
                NF_ERROR_DBG(("DeleteIntentsList: failed got null data from list"));
            }

            --count;
        }

        sys_status = SYSTEMUTIL_DLIST_Destroy(f_webintent_plugin_info.pending_intents);
        if (SYSTEMUTIL_STATUS_OK != sys_status)
        {
            NF_ERROR_DBG(("DeleteIntentsList: SYSTEMUTIL_DLIST_Destroy failed, sys_status[%x]",
                sys_status));
        }
        f_webintent_plugin_info.pending_intents = NULL;

        sys_status = SYSTEMUTIL_CTX_ContextDestroy(f_webintent_plugin_info.webintent_ctx);
        if (SYSTEMUTIL_STATUS_OK != sys_status)
        {
            NF_ERROR_DBG(("DeleteIntentsList: SYSTEMUTIL_CTX_ContextDestroy failed, sys_status[%x]",
                sys_status));
        }
        f_webintent_plugin_info.webintent_ctx = NULL;
    }
    else
    {
        NF_ERROR_DBG(("DeleteIntentsList: failed, is_intent_list_valid [%d]",
            f_webintent_plugin_info.is_intent_list_valid));
    }

    f_webintent_plugin_info.is_intent_list_valid = FALSE;

    SYSTEMUTIL_DLIST_Term();
}

static void* ContextMalloc(_in_ uint32_t size)
{
    void *ptr = NULL;

    if (NULL != (ptr = NFMEM_Malloc(size)))
    {
        memset(ptr, 0, size);
    }
    else
    {
        NF_ERROR_DBG(("ContextMalloc: NFMEM_Malloc failed, size[%d]", size));
    }

    return ptr;
}

static SYSTEM_STATUS ContextFree(_in_ void *ptr)
{
    NFMEM_Free(ptr);
    ptr = NULL;

    return SYSTEMUTIL_STATUS_OK;
}

static int ContextPrintMsg(_in_ char *msg)
{
    NF_DBG(("ContextPrintMsg: msg[%s]", msg));

    return SYSTEMUTIL_STATUS_OK;
}

static int ContextPrintError(_in_ char *msg)
{
    NF_DBG(("ContextPrintError: msg[%s]", msg));

    return SYSTEMUTIL_STATUS_OK;
}

