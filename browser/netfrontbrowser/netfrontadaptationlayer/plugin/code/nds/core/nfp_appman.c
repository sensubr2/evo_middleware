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
*  Project Name        :  Netfront Browser
*  Task/Module Name    :  Netfront Plugin - Application plugin
*  File Name           :  nfp_appman.c
*  Author              :  Satisha
*
*  Description         :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"

#ifdef FEATURE_OVERLAY_APP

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
#include "apicontext.h"
#include "appams.h"
#include "apigfx.h"
#include "api_ieng.h"
#include "davinciapi.h"

#include "appbase.h"
#include "memcfg.h"
#include "dvbsim.h"
#include "stream.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "nfplugin.h"

#include "netappdef.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "netfrontmemory.h"
#include "nfp_appman.h"
#include "nfvideo.h"
#include "nfavcomp.h"
#include "netfrontdebug.h"
#include "netfunctdec.h"


#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define APPLICATION_MANAGER_PLUGIN_VERSION (0)

/* Max Number of methods for 'application manager' object */
#define APPLICATION_MANAGER_OBJECT_MAX_API_NUMBER   (6)

/* Max Number of properties/Fields for 'application manager' object */
#define APPLICATION_MANAGER_OBJECT_MAX_PROPERTIES   (4)

/* Max Number of methods for 'application' object */
#define APPLICATION_OBJECT_MAX_API_NUMBER   (10)

/* Number of arguments for application method show()*/
#define NUMBER_OF_ARG_SHOW  (1)

/* Number of arguments for application method sendMessage()*/
#define NUMBER_OF_ARG_SENDMESSAGE   (1)

#define GET_APPLICATION_HANDLE(user_data, app_handle)       {app_handle = (ULONG)user_data;\
                                                            app_handle = (app_handle - 1) ;}
#define NO_OF_ARGUMENTS_FOR_SET_BOUNDS (4)
#define JSON_STR_LEN_FOR_BOUND_OBJ     (128)
#define BOUND_OBJ_X_STR                "x"
#define BOUND_OBJ_Y_STR                "y"
#define BOUND_OBJ_WIDTH_STR            "width"
#define BOUND_OBJ_HEIGHT_STR           "height"

typedef enum _BOUND_TYPE
{
    BOUND_INPUT_TYPE,
    BOUND_OUTPUT_TYPE,
    BOUND_ACTIVE_TYPE
} BOUND_TYPE;

typedef struct ApplicationMessageInfo_
{
    TNDCEventListener on_app_mess_notify;
    APPMGR_APP_MESSAGE_DATA message_data;
}ApplicationMessageInfo;

/* Application manager plug-in instance */
static NPP f_NPPInstance = NULL;

#ifdef SLIM_CONFIG_DOM
/* Event listner for Application state notifcations to applications */
    TNDCEventListener f_on_app_state_change;
#endif

#ifdef SLIM_CONFIG_DOM
/* Event listner for Application message notifcations to applications */
    ApplicationMessageInfo f_app_message_info;
#endif

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_Call,
};
static SII_ROM jsbFNativeFunctionProc f_ProcArrayCreateApp[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

/* **** Static Functions Declarations ** */

/* Initalize of plugin class: called during the NFPLUGIN_Initialize() */
static slim_bool AppManager_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

/* Finalize of plugin class: called during the NF Engine terminate */
static void AppManager_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

/** A method which will be called on new instance creation of App manager
*/
static NPError AppManager_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc,
    char* argn[], char* argv[], NPSavedData* saved);

/** @brief The plugin instance is destroyed.
*/
static NPError AppManager_Destroy(NPP instance, NPSavedData** save);

static NPError ApplicationManager_SetWindow(NPP instance, NPWindow* window);

static slim_int ApplicationMethod_getState(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_setFocus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_show(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_hide(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_terminate(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_sendMessage(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_SetActiveBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_GetActiveBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_GetInputBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int ApplicationMethod_GetOutputBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int CreateJSONStringForBoundsType(TNDCObjectInfo *in_obj, BOUND_TYPE bound_type, TNDCValue *out_result);

/** @brief Method to define the methods for Application object
*/
static void CreateApplication(TNDCMethodInfo *app_method);

static slim_int AppManagerMethod_getApplication(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int AppManagerMethod_getMasterApplication(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

/* Private sync method to read the message data on Trigger 'onReceiveMessage' */
static slim_int AppManagerMethod_readApplicationMessageData(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int APPMGRMETHOD_SendOfflineMessage(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int APPMGRMETHOD_ReadOfflineMessage(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int APPMGRMETHOD_DeleteOfflineMessage(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int AppManagerMethod_getAppStateproperty(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info,
    TNDCValue *out_value);

static NPError AppManager_GetValue(NPP instance, NPPVariable variable, void *ret_value);


/* **** External Functions Definitions **** */

/* CB function to register for the app manager plugin */
slim_bool NDS_NF_RegisterApplicationManager(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_PLUGIN_DBG(("nfp_appman.c : NDS_NF_RegisterApplicationManager : Enter"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("ApplicationManager"));

        plugin_class.fDescription  = String_NewCS(SLIM_T("it manages the application"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("Application/NDS-JS-Ext-AppManager"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("ApplicationManager"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("ApplicationManager"));

        plugin_class.fClassInitProc    = AppManager_InitializeClass;
        plugin_class.fClassFinProc     = AppManager_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = APPLICATION_MANAGER_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = AppManager_New;
        plugin_class.fNPPFuncs.destroy   = AppManager_Destroy;
        plugin_class.fNPPFuncs.setwindow = ApplicationManager_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;
        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = slim_nil; /* TBD: Is this required */
        plugin_class.fNPPFuncs.getvalue = AppManager_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
                NF_PLUGIN_DBG(("TNSPlugin_RegisterClass ok"));
            }
            else
            {
                NF_PLUGIN_DBG(("TNSPlugin_RegisterClass failed"));
            }
        }
    }

    NF_PLUGIN_DBG(("nfp_appman.c : NDS_NF_RegisterApplicationManager : ret: %d Exit",ret));

    return ret;
}

void ApplicationManager_ApplicationStateChange(APPMGR_APPLICATION_HANDLE app_handle,
                                               APPMGR_APP_STATE state)
{
    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationManager_ApplicationStateChange : Enter"));

#ifdef FEATURE_OVERLAY_APP
    if(state == APPMGR_APP_STATE_ACTIVE_FOCUSSED)
    {
        NFVIDEO_RetainState();

#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
        /* Restriction, EPG should not take the focus and allow the user
           to go to the menu setting and change subtitle state */
        NFAVCOMP_RetainAppState();
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */

#ifdef STB_PATCHES_WINSTATE_DOCLOAD
        /* if the NF App page is in loading state, show animated Loading icon */
        NETFRONTENG_ShowLoadingIcon(LOADING_ICON_EVENT_FOCUS);
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
    }
    else if(state == APPMGR_APP_STATE_MINIMIZED)
    {
#ifdef STB_PATCHES_WINSTATE_DOCLOAD
        /* if the animated Loading icon is active, hide it */
        NETFRONTENG_HideLoadingIcon(LOADING_ICON_EVENT_MINIMIZE);
#endif /* STB_PATCHES_WINSTATE_DOCLOAD */
    }
#endif /* FEATURE_OVERLAY_APP */

    if (f_NPPInstance != slim_nil)
    {
        #ifdef SLIM_CONFIG_DOM
            APA_DispatchEvent(f_NPPInstance, &f_on_app_state_change, slim_nil, 0);
        #endif
    }
    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationManager_ApplicationStateChange : Exit"));

    return;
}

void ApplicationManager_ApplicationNotifyMessage(APPMGR_APP_MESSAGE_DATA *message_data)
{
    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationManager_ApplicationNotifyMessage : Enter"));

    if (f_NPPInstance != slim_nil)
    {
        #ifdef SLIM_CONFIG_DOM
            /* Cache the message info */
            f_app_message_info.message_data.message_payload = message_data->message_payload;
            f_app_message_info.message_data.message_size = message_data->message_size;
            f_app_message_info.message_data.message_id = message_data->message_id;
        #endif
        #ifdef SLIM_CONFIG_DOM
            APA_DispatchEvent(f_NPPInstance, &f_app_message_info.on_app_mess_notify, slim_nil, 0);
        #endif
    }
    else if (APPMGR_ILLEGAL_MESSAGE_ID != message_data->message_id)
    {
        APPMGRApplicationDestroyMessage(message_data->message_id);
        NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationManager_ApplicationNotifyMessage() Application Manager instance is nil"));
    }

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationManager_ApplicationNotifyMessage : Exit"));

    return;
}

/* **** Static Functions Definitions ** */

/* Initalize of plugin class: called during the NFPLUGIN_Initialize() */
static slim_bool AppManager_InitializeClass(TNSPlugin *self,
                                            slim_pix in_class_pix,
                                            TNSPlugin_Class *in_class)
{
    return slim_true;
}

/* Finalize of plugin class: called during the NF Engine terminate */
static void AppManager_FinalizeClass(TNSPlugin *self,
                                     slim_pix in_class_pix,
                                     TNSPlugin_Class *in_class)
{

    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_FinalizeClass : Enter"));

    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_FinalizeClass : Exit"));
}

/** A method which will be called on new instance creation of App manager
*/
static NPError AppManager_New(NPMIMEType pluginType,
                              NPP instance,
                              uint16 mode,
                              int16 argc,
                              char* argn[],
                              char* argv[],
                              NPSavedData* saved)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;

    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_New : Enter"));

    if (f_NPPInstance == slim_nil)
    {
        /* ApplicationManager Plugin instance is created */
        f_NPPInstance = instance;

    #ifdef SLIM_CONFIG_DOM
        TNDCEventListener_Initialize(&f_on_app_state_change, argc, argn, argv, SLIM_T("onApplicationStateChange"), 24);
    #endif

    #ifdef SLIM_CONFIG_DOM
        TNDCEventListener_Initialize(&f_app_message_info.on_app_mess_notify, argc, argn, argv, SLIM_T("onReceiveMessage"), 16);
    #endif
        if (instance != slim_nil)
        {
            NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
            ret = NPERR_NO_ERROR;
        }
    } /* End if(f_NPPInstance == NULL)*/
    else
    {
        /* The Plugin instance is already created */
        ret = NPERR_INVALID_INSTANCE_ERROR;
    }
    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_New : ret:%d exit",ret));

    return ret;
}

/** @brief The plugin instance is destroyed.
*/
static NPError AppManager_Destroy(NPP instance,
                                  NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_Destroy : Enter"));

#ifdef SLIM_CONFIG_DOM
    TNDCEventListener_Finalize(&f_on_app_state_change);
#endif

#ifdef SLIM_CONFIG_DOM
    TNDCEventListener_Finalize(&f_app_message_info.on_app_mess_notify);
#endif

    f_NPPInstance = slim_nil;

    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_Destroy : ret: %d Exit",ret));

    return ret;
}

static NPError ApplicationManager_SetWindow(NPP instance,
                                            NPWindow* window)
{
    return NPERR_NO_ERROR;
}

static slim_int ApplicationMethod_getState(NPP instance,
                                           TNDCObjectInfo *in_obj,
                                           TNDCMethodInfo *in_info,
                                           slim_int in_argc,
                                           slim_char **in_argv,
                                           TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    APPMGR_APP_STATE app_state = APPMGR_APP_STATE_UNDEF;
    APPMGR_APPLICATION_INFO application_info = {{0}, 0};
	APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_getState : Enter"));

    if ((in_argc != 0) && (in_obj->fUserData <= (slim_opaque)0))
    {
        ret = SLIM_E_EXCEPTION;
        NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationMethod_getState() invalid params"));
    }
    else
    {
		GET_APPLICATION_HANDLE(in_obj->fUserData, app_handle);

        status = APPMGRGetApplicationInfo(app_handle, &application_info);
		if (status == OK)
		{
			app_state = application_info.current_state;
			out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
			out_result->uInt.fInt = app_state;
		}
		else
		{
			ret = SLIM_E_EXCEPTION;
		}
    }

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_getState : ret:%d Exit",ret));

    return ret;
}

static slim_int ApplicationMethod_setFocus(NPP instance,
                                           TNDCObjectInfo *in_obj,
                                           TNDCMethodInfo *in_info,
                                           slim_int in_argc,
                                           slim_char **in_argv,
                                           TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    BOOLEAN ret_value = 0;
    APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_setFocus : Enter"));

    if ((in_argc == 0) && (in_obj->fUserData > (slim_opaque)0))
    {
		GET_APPLICATION_HANDLE(in_obj->fUserData, app_handle);
        /* Set the focus to the given application */
        status = APPMGRApplicationSetFocus(app_handle, TRUE);

        ret_value = (status == OK)? TRUE:FALSE;
        out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_result->uBool.fBool = ret_value;
    }
    else
    {
        ret = SLIM_E_EXCEPTION;
        NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationMethod_setFocus() invalid params"));
    }

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_setFocus : Exit"));

    return ret;
}

static slim_int ApplicationMethod_show(NPP instance,
                                       TNDCObjectInfo *in_obj,
                                       TNDCMethodInfo *in_info,
                                       slim_int in_argc,
                                       slim_char **in_argv,
                                       TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_EXCEPTION;
    BOOLEAN ret_value = 0;
    BOOLEAN is_same = FALSE;
    BOOLEAN set_focus = FALSE;
    APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_show : Enter"));

    /* Check for the number of arguments passed */
    if ( (in_argc == NUMBER_OF_ARG_SHOW) && (in_obj->fUserData > (slim_opaque)0))
    {
		GET_APPLICATION_HANDLE(in_obj->fUserData, app_handle);
        if(app_handle != APPMGR_ILLEGAL_APPLICATION_HANDLE)
        {
            /* Read the in first params */
            APIStrCmp(in_argv[0],(const UBYTE *)"true", &is_same);
            if (is_same == TRUE)
            {
                set_focus = TRUE;
                ret = SLIM_E_OK;
            }
            else
            {
                APIStrCmp(in_argv[0],(const UBYTE *)"false", &is_same);
                if(is_same == TRUE)
                {
                    set_focus = FALSE;
                    ret = SLIM_E_OK;
                }
            }
        }

        if(ret == SLIM_E_OK)
        {
            status = APPMGRRestoreApplication(app_handle,set_focus);
            ret_value = (status == OK)? TRUE:FALSE;
            out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            out_result->uBool.fBool = ret_value;
        }
    }
    else
    {
        NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationMethod_show() invalid params"));
    }

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_show : ret:%d Exit",ret));

    return ret;
}

static slim_int ApplicationMethod_hide(NPP instance,
                                       TNDCObjectInfo *in_obj,
                                       TNDCMethodInfo *in_info,
                                       slim_int in_argc,
                                       slim_char **in_argv,
                                       TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    BOOLEAN ret_value = 0;
    APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_hide : Enter"));

    if ((in_argc != 0) && (in_obj->fUserData <= (slim_opaque)0))
    {
        ret = SLIM_E_EXCEPTION;
        NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationMethod_hide() invalid params"));
    }
    else
    {
        GET_APPLICATION_HANDLE(in_obj->fUserData, app_handle);
        if(app_handle != APPMGR_ILLEGAL_APPLICATION_HANDLE)
        {
            status = APPMGRMinimizeApplication(app_handle);
            ret_value = (status == OK)? TRUE:FALSE;
            out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            out_result->uBool.fBool = ret_value;
            ret = SLIM_E_OK;
        }
    }

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_hide : Exit ret:%d ",ret));

    return ret;
}

static slim_int ApplicationMethod_terminate(NPP instance,
                                           TNDCObjectInfo *in_obj,
                                           TNDCMethodInfo *in_info,
                                           slim_int in_argc,
                                           slim_char **in_argv,
                                           TNDCValue *out_result)
{
    slim_int ret  = SLIM_E_OK;
	APPMGR_APPLICATION_HANDLE overlay_application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_terminate : Enter"));

    if (in_argc != 0)
    {
        ret = SLIM_E_EXCEPTION;
        NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationMethod_terminate() invalid params"));
    }
    else
    {
		APPMGROverlayApplicationHandle(&overlay_application_handle);
        if ((ULONG)in_obj->fUserData == (overlay_application_handle + 1))
        {
			APISetMarkerEvent(MARKER_NETFRONT_TERMINATE_APPLICATION);

            out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            out_result->uBool.fBool = TRUE;
        }
        else
        {
            /* Master Application cannot be terminated */
            ret = SLIM_E_EXCEPTION;
        }
    }
    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_terminate :Exit ret:%d ",ret));

    return ret;
}

static slim_int ApplicationMethod_sendMessage(NPP instance,
                                              TNDCObjectInfo *in_obj,
                                              TNDCMethodInfo *in_info,
                                              slim_int in_argc,
                                              slim_char **in_argv,
                                              TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    BOOLEAN ret_value = FALSE;
    ULONG message_len = 0;
    APPMGR_APPLICATION_HANDLE overlay_application_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;

    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_sendMessage : Enter"));

    if (in_argc == NUMBER_OF_ARG_SENDMESSAGE)
    {
		/* Send message to the default application. This method is valid on the master application
		object only */
        if ( (in_obj->fUserData > (slim_opaque)0) && ((ULONG)in_obj->fUserData == (ULONG)(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE + 1)))
        {
            /* Get the message length from the first param 'application message' */
            message_len = strlen((const char *)in_argv[0]) + 1;
            APPMGROverlayApplicationHandle(&overlay_application_handle);
            /* Send data to Master application */
            status = APPMGRApplicationSendMessage(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE,
                                                    overlay_application_handle , in_argv[0], message_len);

            ret_value = (status == OK)? TRUE:FALSE;
            out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            out_result->uBool.fBool = ret_value;
        }
		else
        {
            /* Self posting is not allowed */
            ret = SLIM_E_EXCEPTION;
            NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationMethod_sendMessage() invalid application object"));
        }
    }
    else
    {
        ret = SLIM_E_EXCEPTION;
        NF_PLUGIN_DBG(("nfp_appman.c : ERROR: ApplicationMethod_sendMessage() invalid params"));
    }
    NF_PLUGIN_DBG(("nfp_appman.c : ApplicationMethod_sendMessage :Exit ret:%d ",ret));

    return ret;
}

static slim_int ApplicationMethod_SetActiveBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status                        = ERROR;
    ULONG converted_value                = 0;
    slim_int ret_status                  = SLIM_E_OK;
    APPMGR_RECTANGLE bound_rect          = {0};
    APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;


    if ((NO_OF_ARGUMENTS_FOR_SET_BOUNDS == in_argc) && (in_argv[0] != NULL) && (in_argv[1] != NULL)
                      && (in_argv[2] != NULL) && (in_argv[3] != NULL))
    {
        ENGAPIAppbaseAtoi((UBYTE*)in_argv[0], (ULONG*)&converted_value);
        bound_rect.x = (USHORT)(converted_value & 0xffff);
        ENGAPIAppbaseAtoi((UBYTE*)in_argv[1], (ULONG*)&converted_value);
        bound_rect.y = (USHORT)(converted_value & 0xffff);
        ENGAPIAppbaseAtoi((UBYTE*)in_argv[2], (ULONG*)&converted_value);
        bound_rect.width = (USHORT)(converted_value & 0xffff);
        ENGAPIAppbaseAtoi((UBYTE*)in_argv[3], (ULONG*)&converted_value);
        bound_rect.height = (USHORT)(converted_value & 0xffff);


        if ((in_obj->fUserData > (slim_opaque)0))
        {
            GET_APPLICATION_HANDLE(in_obj->fUserData, app_handle);
            if(app_handle != APPMGR_ILLEGAL_APPLICATION_HANDLE)
            {
                /* Setting the application Bounds */
                status = APPMGRSetApplicationBounds(app_handle, &bound_rect);
                if (OK == status)
                {
                    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                    out_result->uBool.fBool = slim_true;
                }
                else
                {
                    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                    out_result->uBool.fBool = slim_false;
                    NF_ERROR_DBG(("ApplicationMethod_SetActiveBounds: APPMGRSetApplicationBounds status failed, status[%d]", status));
                }
            }
            else
            {
                out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                out_result->uBool.fBool = slim_false;
                NF_ERROR_DBG(("ApplicationMethod_SetActiveBounds: Invalid Application Handle"));
            }
        }
        else
        {
            ret_status = SLIM_E_EXCEPTION;
            NF_ERROR_DBG(("ApplicationMethod_SetActiveBounds: invalid params"));
        }
    }
    else
    {
        NF_ERROR_DBG(("ApplicationMethod_SetActiveBounds: Invalid argc[%d]", in_argc));
    }
    NF_DBG(("ApplicationMethod_SetActiveBounds: ret_status[%d]", ret_status));
    return(ret_status);
}

static slim_int ApplicationMethod_GetActiveBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret_status = SLIM_E_OK;

    ret_status = CreateJSONStringForBoundsType(in_obj, BOUND_ACTIVE_TYPE, out_result);
    NF_DBG(("ApplicationMethod_GetActiveBounds: ret_status[%d]", ret_status));
    return (ret_status);
}

static slim_int ApplicationMethod_GetInputBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret_status = SLIM_E_OK;

    ret_status = CreateJSONStringForBoundsType(in_obj, BOUND_INPUT_TYPE, out_result);
    NF_DBG(("ApplicationMethod_GetInputBounds: ret_status[%d]", ret_status));
    return (ret_status);
}

static slim_int ApplicationMethod_GetOutputBounds(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret_status = SLIM_E_OK;

    ret_status = CreateJSONStringForBoundsType(in_obj, BOUND_OUTPUT_TYPE, out_result);
    NF_DBG(("ApplicationMethod_GetOutputBounds: ret_status[%d]", ret_status));
    return (ret_status);
}

static slim_int CreateJSONStringForBoundsType(TNDCObjectInfo *in_obj, BOUND_TYPE bound_type, TNDCValue *out_result)
{
    STATUS status                                   = ERROR;
    slim_int ret_status                             = SLIM_E_OK;
    UBYTE *buffer                                   = NULL;
    APPMGR_APPLICATION_INFO sender_application_info = {{0}, 0};
    APPMGR_APPLICATION_HANDLE app_handle            = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    APPMGR_RECTANGLE *bound_rect                    = NULL;

    if ((in_obj->fUserData > (slim_opaque)0))
    {
        GET_APPLICATION_HANDLE(in_obj->fUserData, app_handle);
        if(app_handle != APPMGR_ILLEGAL_APPLICATION_HANDLE)
        {
            status = APPMGRGetApplicationInfo(app_handle, &sender_application_info);
        }
        else
        {
            NF_ERROR_DBG(("CreateJSONStringForBoundsType: Invalid Application Handle"));
        }
        if (OK == status)
        {
            buffer = NetfrontMemory_Malloc((slim_int)(JSON_STR_LEN_FOR_BOUND_OBJ));
            if (NULL != buffer)
            {
                if(bound_type == BOUND_ACTIVE_TYPE)
                {
                    bound_rect = &sender_application_info.overlay_rect;
                }
                else if(bound_type == BOUND_INPUT_TYPE)
                {
                    bound_rect = &sender_application_info.overlay_input_rect;
                }
                else if(bound_type == BOUND_OUTPUT_TYPE)
                {
                    bound_rect = &sender_application_info.overlay_output_rect;
                }
                else
                {
                    NF_ERROR_DBG(("CreateJSONStringForBoundsType: invalid Bound Type"));
                }
                if(NULL != bound_rect)
                {
                    status = APISprintf(0, buffer, (const UBYTE*)"({\"%s\":%d, \"%s\":%d, \"%s\":%d, \"%s\":%d})",
                                 BOUND_OBJ_X_STR, bound_rect->x, BOUND_OBJ_Y_STR, bound_rect->y,
                                 BOUND_OBJ_WIDTH_STR, bound_rect->width, BOUND_OBJ_HEIGHT_STR, bound_rect->height);
                    NF_DBG(("CreateJSONStringforBoundsType: JSON String created for bound object is: %s", buffer));
                }
                else
                {
                    NF_ERROR_DBG(("CreateJSONStringForBoundsType: bound_rect is null"));
                }
                if (OK == status)
                {
                    out_result->uEval.fType = SLIM_NDC_VALUE_TYPE_EVAL;
                    out_result->uEval.fEval = String_NewCS(SLIM_T(buffer));
                }
                else
                {
                    NF_ERROR_DBG(("CreateJSONStringForBoundsType: Error in creating JSON String status[%d]", status));
                    out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
                }
                NetfrontMemory_Free(buffer);
                buffer = NULL;
            }
            else
            {
                 NF_ERROR_DBG (("CreateJSONStringForBoundsType: data Buffer is null, error in malloc"));
                 ret_status = SLIM_E_NOMEM;
            }
        }
        else
        {
            NF_ERROR_DBG(("CreateJSONStringForBoundsType: APPMGRGetApplicationInfo status failed status[%d]", status));
        }
    }
    else
    {
        ret_status = SLIM_E_EXCEPTION;
        NF_ERROR_DBG(("CreateJSONStringForBoundsType:invalid params"));
    }
    NF_DBG(("CreateJSONStringForBoundsType: ret_status[%d]", ret_status));
    return (ret_status);
}


/** @brief Method to define the methods for Application object
*/
static void CreateApplication(TNDCMethodInfo *app_method)
{
    app_method[0].fMethodName = SLIM_T("getState");
    app_method[0].fMethodProc = ApplicationMethod_getState;
    app_method[0].fUserData   = (slim_opaque)SLIM_T("method getState");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[0].fCallProcArray = f_ProcArrayCreateApp;
    app_method[0].fConstructProcArray = slim_nil;
#endif

    app_method[1].fMethodName = SLIM_T("setFocus");
    app_method[1].fMethodProc = ApplicationMethod_setFocus;
    app_method[1].fUserData   = (slim_opaque)SLIM_T("method setFocus");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[1].fCallProcArray = f_ProcArrayCreateApp;
    app_method[1].fConstructProcArray = slim_nil;
#endif

    app_method[2].fMethodName = SLIM_T("show");
    app_method[2].fMethodProc = ApplicationMethod_show;
    app_method[2].fUserData   = (slim_opaque)SLIM_T("method show");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[2].fCallProcArray = f_ProcArrayCreateApp;
    app_method[2].fConstructProcArray = slim_nil;
#endif

    app_method[3].fMethodName = SLIM_T("hide");
    app_method[3].fMethodProc = ApplicationMethod_hide;
    app_method[3].fUserData   = (slim_opaque)SLIM_T("method hide");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[3].fCallProcArray = f_ProcArrayCreateApp;
    app_method[3].fConstructProcArray = slim_nil;
#endif

    app_method[4].fMethodName = SLIM_T("terminate");
    app_method[4].fMethodProc = ApplicationMethod_terminate;
    app_method[4].fUserData   = (slim_opaque)SLIM_T("method terminate");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[4].fCallProcArray = f_ProcArrayCreateApp;
    app_method[4].fConstructProcArray = slim_nil;
#endif

    app_method[5].fMethodName = SLIM_T("sendMessage");
    app_method[5].fMethodProc = ApplicationMethod_sendMessage;
    app_method[5].fUserData   = (slim_opaque)SLIM_T("method sendMessage");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[5].fCallProcArray = f_ProcArrayCreateApp;
    app_method[5].fConstructProcArray = slim_nil;
#endif

    app_method[6].fMethodName = SLIM_T("setActiveBounds");
    app_method[6].fMethodProc = ApplicationMethod_SetActiveBounds;
    app_method[6].fUserData   = (slim_opaque)SLIM_T("method setBounds");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[6].fCallProcArray = f_ProcArrayCreateApp;
    app_method[6].fConstructProcArray = slim_nil;
#endif

    app_method[7].fMethodName = SLIM_T("getActiveBounds");
    app_method[7].fMethodProc = ApplicationMethod_GetActiveBounds;
    app_method[7].fUserData   = (slim_opaque)SLIM_T("method getBounds");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[7].fCallProcArray = f_ProcArrayCreateApp;
    app_method[7].fConstructProcArray = slim_nil;
#endif

    app_method[8].fMethodName = SLIM_T("getInputBounds");
    app_method[8].fMethodProc = ApplicationMethod_GetInputBounds;
    app_method[8].fUserData   = (slim_opaque)SLIM_T("method setBounds");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[8].fCallProcArray = f_ProcArrayCreateApp;
    app_method[8].fConstructProcArray = slim_nil;
#endif

    app_method[9].fMethodName = SLIM_T("getOutputBounds");
    app_method[9].fMethodProc = ApplicationMethod_GetOutputBounds;
    app_method[9].fUserData   = (slim_opaque)SLIM_T("method getBounds");
#ifdef NDS_SLIM_CONFIG_LOOM
    app_method[9].fCallProcArray = f_ProcArrayCreateApp;
    app_method[9].fConstructProcArray = slim_nil;
#endif

}

static slim_int AppManagerMethod_getApplication(NPP instance,
                                                TNDCObjectInfo *in_obj,
                                                TNDCMethodInfo *in_info,
                                                slim_int in_argc,
                                                slim_char **in_argv,
                                                TNDCValue *out_result)
{
    slim_int ret = SLIM_E_OK;
    TNDCObjectInfo object;
    TNDCMethodInfo app_method[APPLICATION_OBJECT_MAX_API_NUMBER];
    APPMGR_APPLICATION_HANDLE app_handle = APPMGR_ILLEGAL_APPLICATION_HANDLE;
    TNDCValue object_value;                     /* NF object reference */
    slim_pix ndc = slim_pix_nil;

    NF_PLUGIN_DBG(("nfp_appman.c : AppManagerMethod_getApplication : Enter"));

    slim_memset(&object_value,0,sizeof(object_value));
    slim_memset(app_method, 0, sizeof(app_method));

    CreateApplication(&app_method[0]);

    slim_memset(&object, 0, sizeof(object));

	APPMGROverlayApplicationHandle(&app_handle);

    /* Storing the (app handle + 1) in user object as identification.
    Incrementing by 1 as app handle has 0 as the valid value */
    object.fUserData = (slim_opaque)(app_handle + 1);

    object.fMethods    = SLIM_ARRAYSIZE(app_method);
    object.fMethodList = app_method;

    ret = NFWRAP_APA_NewNDCObject(instance, &object, &object_value, &ndc, NFPLUGIN_NDCDeleteCallback);

    if(ret == SLIM_E_OK)
    {
        out_result->uObject.fType   = object_value.uObject.fType;
        out_result->uObject.fObject = object_value.uObject.fObject;

    }
    NF_PLUGIN_DBG(("nfp_appman.c : AppManagerMethod_getApplication : ret:%d Exit",ret));

    return ret;
}

static slim_int AppManagerMethod_getMasterApplication(NPP instance,
                                                      TNDCObjectInfo *in_obj,
                                                      TNDCMethodInfo *in_info,
                                                      slim_int in_argc,
                                                      slim_char **in_argv,
                                                      TNDCValue *out_result)
{
    slim_int ret = SLIM_E_OK;
    TNDCObjectInfo object;
    TNDCMethodInfo app_method[APPLICATION_OBJECT_MAX_API_NUMBER];
    TNDCValue object_value;                     /* NF object reference */
    slim_pix ndc = slim_pix_nil;

    NF_PLUGIN_DBG(("nfp_appman.c : AppManagerMethod_getMasterApplication : Enter"));
    slim_memset(&object_value,0,sizeof(object_value));
    slim_memset(app_method, 0, sizeof(app_method));

    CreateApplication(&app_method[0]);

    slim_memset(&object, 0, sizeof(object));

    /* Storing the (default app handle + 1) in user object as identification.
    Incrementing by 1 as app handle has 0 as the valid value */
    object.fUserData = (slim_opaque)(APPMGR_DEFAULT_EPG_APPLICATION_HANDLE + 1);

    object.fMethods    = SLIM_ARRAYSIZE(app_method);
    object.fMethodList = app_method;

    ret = NFWRAP_APA_NewNDCObject(instance, &object, &object_value, &ndc, NFPLUGIN_NDCDeleteCallback);

    if (ret == SLIM_E_OK)
    {
        out_result->uObject.fType   = object_value.uObject.fType;
        out_result->uObject.fObject = object_value.uObject.fObject;
    }

    NF_PLUGIN_DBG(("nfp_appman.c : AppManagerMethod_getMasterApplication : ret:%d Exit",ret));

    return ret;
}

/* Private sync method to read the message data on Trigger 'onReceiveMessage' */
static slim_int AppManagerMethod_readApplicationMessageData(NPP instance,
                                                            TNDCObjectInfo *in_obj,
                                                            TNDCMethodInfo *in_info,
                                                            slim_int in_argc,
                                                            slim_char **in_argv,
                                                            TNDCValue *out_result)
{
    slim_int ret = SLIM_E_EXCEPTION;

    NF_PLUGIN_DBG(("nfp_appman.c : AppManagerMethod_readApplicationMessageData : Enter"));
#ifdef SLIM_CONFIG_DOM
    if(f_app_message_info.message_data.message_id != APPMGR_ILLEGAL_MESSAGE_ID &&
        f_app_message_info.message_data.message_payload != NULL)
    {
        NF_PLUGIN_DBG(("nfp_appman.c : AppManagerMethod_readApplicationMessageData "));

        out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_result->uString.fString = String_NewCS(SLIM_T(f_app_message_info.message_data.message_payload));

        /* Clear the message */
        APPMGRApplicationDestroyMessage(f_app_message_info.message_data.message_id);
        f_app_message_info.message_data.message_id = APPMGR_ILLEGAL_MESSAGE_ID;
        f_app_message_info.message_data.message_payload = NULL;

        ret = SLIM_E_OK;
    }
#endif
    NF_PLUGIN_DBG(("nfp_appman.c : AppManagerMethod_readApplicationMessageData : ret:%d Exit",ret));

    return ret;
}

static slim_int APPMGRMETHOD_SendOfflineMessage(NPP instance,
                                                            TNDCObjectInfo *in_obj,
                                                            TNDCMethodInfo *in_info,
                                                            slim_int in_argc,
                                                            slim_char **in_argv,
                                                            TNDCValue *out_result)
{
    STATUS      status          = ERROR;
    slim_int ret = SLIM_E_OK;
    OFFLINE_MSG_HEADER offline_message_header = {0};
    USHORT      message_id_length = 0;
    USHORT      receiver_provider_id_length = 0;
    USHORT      receiver_app_id_length = 0;
    USHORT      message_length = 0;
    UBYTE *payload = NULL;
    USHORT msg_ids[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
    USHORT num_msgs = 0;

    NF_ENTRY_DBG(("APPMGRMETHOD_SendOfflineMessage"));
    
    if ((in_argc == 4) && (in_argv != NULL) && (in_argv[0] != NULL) && (in_argv[1] != NULL) && (in_argv[2] != NULL) && (in_argv[3] != NULL))
    {
        status = APIStrLen((const UBYTE*)in_argv[2], &message_id_length);

        if ((OK == status) && ((message_id_length - 1) > 0) 
           && (MAX_NAME_STR_LEN >= message_id_length))
        {
            status = APIStrLen((const UBYTE*)in_argv[0], &receiver_provider_id_length);
        }
        else
        {
            NF_ERROR_DBG(("APPMGRMETHOD_SendOfflineMessage: Invalid argument 1"));
            status = ERROR;
        }
        if ((OK == status) && ((receiver_provider_id_length - 1) > 0))
        {
            status = APIStrLen((const UBYTE*)in_argv[1], &receiver_app_id_length);
        }
        else
        {
            NF_ERROR_DBG(("APPMGRMETHOD_SendOfflineMessage: Invalid argument 2"));
            status = ERROR;
        }
        if ((OK == status) && ((receiver_app_id_length - 1) > 0) 
            && (MAX_NAME_STR_LEN >= (receiver_provider_id_length + receiver_app_id_length))) 
        {
            status = APIStrLen((const UBYTE*)in_argv[3], &message_length);
        }
        else
        {
            NF_ERROR_DBG(("APPMGRMETHOD_SendOfflineMessage: Invalid argument 3"));
            status = ERROR;
        }
        if ((OK == status) && ((message_length - 1) > 0))
        {
            status = APIStrnCpy(offline_message_header.msg_name, (const UBYTE*)in_argv[2], message_id_length);
        }
        else
        {
            NF_ERROR_DBG(("APPMGRMETHOD_SendOfflineMessage: Invalid argument 4"));
            status = ERROR;
        }
        if (OK == status)
        {
            status = APIStrnCpy(offline_message_header.receiver_app_name, (const UBYTE*)in_argv[0], receiver_provider_id_length);
        }
        if (OK == status)
        {
            status = APIStrCat(offline_message_header.receiver_app_name, (const UBYTE*)"_");
        }
        if (OK == status)
        {
            status = APIStrCat(offline_message_header.receiver_app_name, (const UBYTE*)in_argv[1]);
        }
        if (OK == status)
        {
            offline_message_header.msg_priority = MSG_PRIORITY_LOW;
            offline_message_header.msg_size = message_length;
            payload = NFMEM_Malloc((slim_int)(message_length));
            if(payload != NULL)
            {
                status = APIStrnCpy(payload, (const UBYTE*)in_argv[3], message_length);
                if (OK == status)
                {
                    status = APIReadOfflineMessagesWithNames(MESSAGE_NAME, offline_message_header.msg_name, &(msg_ids[0]), &num_msgs);
                    if (num_msgs > 0)
                    {
                        NF_DBG(("APPMGRMETHOD_SendOfflineMessage : replace the message"));
                        status = APIResetHeader(msg_ids[0], &offline_message_header);
                        if (OK == status)
                        {
                            status = APIResetPayload(msg_ids[0], payload, message_length);
                        }
                    }
                    else
                    {
                        NF_DBG(("APPMGRMETHOD_SendOfflineMessage : send the new message"));
                        status = APISendOfflineMessage(&offline_message_header, payload);
                    }
                }
                NFMEM_Free(payload);
            }
            else
            {
                status = ERROR;
                NF_ERROR_DBG(("APPMGRMETHOD_SendOfflineMessage: Failed to allocate memory for payload"));
            }
        }
        else
        {
            NF_ERROR_DBG(("APPMGRMETHOD_SendOfflineMessage: Invalid argument 5"));
        }
    }
    else
    {
        NF_ERROR_DBG(("APPMGRMETHOD_SendOfflineMessage: Invalid argument 6"));
    }

    if (out_result != NULL)
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        if (OK == status)
        {
            out_result->uInt.fInt = 0;
        }
        else
        {
            out_result->uInt.fInt = -1;
        }
    }
    NF_DBG(("APPMGRMETHOD_SendOfflineMessage : status:%d",status));
    NF_EXIT_DBG(("APPMGRMETHOD_SendOfflineMessage"));
    
    return ret;
}

static slim_int APPMGRMETHOD_ReadOfflineMessage(NPP instance,
                                                            TNDCObjectInfo *in_obj,
                                                            TNDCMethodInfo *in_info,
                                                            slim_int in_argc,
                                                            slim_char **in_argv,
                                                            TNDCValue *out_result)
{
    STATUS      status          = ERROR;
    slim_int ret = SLIM_E_OK;
    USHORT msg_ids[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
    UBYTE msg_name[MAX_NAME_STR_LEN];
    USHORT message_id_length = 0;
    USHORT num_msgs = 0;
    UBYTE *payload = NULL;
    ULONG payload_size = 0;
    ULONG sender_data_size = 0;
    OFFLINE_MSG_HEADER offline_message_header = {0};

    NF_ENTRY_DBG(("APPMGRMETHOD_ReadOfflineMessage"));
    
    if ((in_argc == 1) && (in_argv != NULL) && (in_argv[0] != NULL))
    {
        status = APIStrLen((const UBYTE*)in_argv[0], &message_id_length);

        if ((OK == status) && ((message_id_length - 1) > 0) 
           && (MAX_NAME_STR_LEN >= message_id_length))
        {
            status = APIStrnCpy(msg_name, (const UBYTE*)in_argv[0], message_id_length);
        }
        else
        {
            status = ERROR;
        }
        if (OK == status)
        {
            status = APIReadOfflineMessagesWithNames(MESSAGE_NAME, msg_name, &(msg_ids[0]), &num_msgs);
            if ((OK == status) && (num_msgs > 0))
            {
                APIGetMsgPayloadSize(msg_ids[0], &payload_size);
                if (payload_size > 0)
                {
                    payload = NFMEM_Malloc((slim_int)(payload_size));
                    if (payload == NULL)
                    {
                        status = ERROR;
                        NF_ERROR_DBG(("APPMGRMETHOD_ReadOfflineMessage: Failed to allocate memory for payload"));
                    }
                }
                else
                {
                    status = ERROR;
                    NF_ERROR_DBG(("APPMGRMETHOD_ReadOfflineMessage: payload_size is 0"));
                }
                APIGetClientAdditionalHeaderData(msg_ids[0], &sender_data_size);
                if (sender_data_size > 0)
                {
                    offline_message_header.sender_data = NFMEM_Malloc((slim_int)(sender_data_size));
                    if (offline_message_header.sender_data == NULL)
                    {
                        status = ERROR;
                        NF_ERROR_DBG(("APPMGRMETHOD_ReadOfflineMessage: Failed to allocate memory for sender data"));
                    }
                }
                if (OK == status)
                {
                    status = APIReadOfflineMessage(msg_ids[0], payload, &offline_message_header);
                    if ((OK == status) && (out_result != NULL))
                    {
                        NF_DBG (("APPMGRMETHOD_ReadOfflineMessage: payload = %s", payload));

                        payload[payload_size - 1] = '\0';
                        out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                        out_result->uString.fString = String_NewCS(SLIM_T(payload));
                    }
                }
                if (payload != NULL) 
                {
                    NFMEM_Free(payload);
                }
                if (offline_message_header.sender_data != NULL)
                {
                    NFMEM_Free(offline_message_header.sender_data);
                }
            }
            else
            {
                NF_ERROR_DBG(("APPMGRMETHOD_ReadOfflineMessage: The message doesn't exist"));
                status = ERROR;
            }
        }
        else
        {
            NF_ERROR_DBG(("APPMGRMETHOD_ReadOfflineMessage: Invalid argument 1"));
        }    
    }
    else
    {
        NF_ERROR_DBG(("APPMGRMETHOD_ReadOfflineMessage: Invalid argument 2"));
    }
    
    if ((OK != status) && (out_result != NULL))
    {
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }
    NF_DBG(("APPMGRMETHOD_ReadOfflineMessage : status:%d",status));
    NF_EXIT_DBG(("APPMGRMETHOD_ReadOfflineMessage"));
    
    return ret;
}

static slim_int APPMGRMETHOD_DeleteOfflineMessage(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS      status          = ERROR;
    slim_int ret = SLIM_E_OK;
    USHORT msg_ids[MAX_NUMBER_OFFLINE_MESSAGES] = {0};
    UBYTE msg_name[MAX_NAME_STR_LEN];
    USHORT      message_id_length = 0;
    USHORT num_msgs = 0;

    NF_ENTRY_DBG(("APPMGRMETHOD_DeleteOfflineMessage"));
    
    if ((in_argc == 1) && (in_argv != NULL) && (in_argv[0] != NULL))
    {
        status = APIStrLen((const UBYTE*)in_argv[0], &message_id_length);

        if ((OK == status) && ((message_id_length - 1) > 0) 
           && (MAX_NAME_STR_LEN >= message_id_length))
        {
            status = APIStrnCpy(msg_name, (const UBYTE*)in_argv[0], message_id_length);
        }
        else
        {
            status = ERROR;
        }
        if (OK == status)
        {
            status = APIReadOfflineMessagesWithNames(MESSAGE_NAME, msg_name, &(msg_ids[0]), &num_msgs);
            if ((OK == status) && (num_msgs > 0))
            {
                NF_DBG (("APPMGRMETHOD_DeleteOfflineMessage: delete the message with msg_id[%d]", msg_ids[0]));
                    
                status = APIDeleteOfflineMessage(msg_ids[0]);
            }
            else
            {
                NF_ERROR_DBG (("APPMGRMETHOD_DeleteOfflineMessage: the message doesn't exist"));
                
                status = ERROR;
            }
        }
        else
        {
            NF_ERROR_DBG(("APPMGRMETHOD_DeleteOfflineMessage: Invalid argument 1"));
        }    
    }
    else
    {
        NF_ERROR_DBG(("APPMGRMETHOD_DeleteOfflineMessage: Invalid argument 2"));
    }
    
    if (out_result != NULL)
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        if (OK == status)
        {
            out_result->uInt.fInt = 0;
        }
        else
        {
            out_result->uInt.fInt = -1;
        }
    }
    NF_DBG(("APPMGRMETHOD_DeleteOfflineMessage : status:%d",status));
    NF_EXIT_DBG(("APPMGRMETHOD_DeleteOfflineMessage"));
    
    return ret;
}

static slim_int AppManagerMethod_getAppStateproperty(NPP instance,
                                                     TNDCObjectInfo *in_obj,
                                                     TNDCPropInfo *in_info,
                                                     TNDCValue *out_value)
{
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    if (in_info->fUserData == (slim_opaque)SLIM_T("STATE_ACTIVE_FOCUSSED"))
    {
        out_value->uInt.fInt  = APPMGR_APP_STATE_ACTIVE_FOCUSSED;
    }
    else if (in_info->fUserData == (slim_opaque)SLIM_T("STATE_ACTIVE_UNFOCUSSED"))
    {
        out_value->uInt.fInt  = APPMGR_APP_STATE_ACTIVE_UNFOCUSSED;
    }
    else if (in_info->fUserData == (slim_opaque)SLIM_T("STATE_HIDDEN"))
    {
        out_value->uInt.fInt  = APPMGR_APP_STATE_MINIMIZED;
    }
    else if (in_info->fUserData == (slim_opaque)SLIM_T("STATE_STOPPED"))
    {
        out_value->uInt.fInt  = APPMGR_APP_STATE_DESTROYED;
    }
    return SLIM_E_OK;
}

static NPError AppManager_GetValue(NPP instance,
                                    NPPVariable variable,
                                    void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
    TNDCObjectInfo object;
    TNDCMethodInfo method[APPLICATION_MANAGER_OBJECT_MAX_API_NUMBER];
    TNDCPropInfo properties[APPLICATION_MANAGER_OBJECT_MAX_PROPERTIES];
    slim_pix ndc = slim_pix_nil;

    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_GetValue : Enter"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));

        method[0].fMethodName = SLIM_T("getMasterApplication");
        method[0].fMethodProc = AppManagerMethod_getMasterApplication;
        method[0].fUserData   = (slim_opaque)SLIM_T("new getMasterApplication ");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[0].fCallProcArray = f_ProcArray;
        method[0].fConstructProcArray = slim_nil;
#endif

        method[1].fMethodName = SLIM_T("getApplication");
        method[1].fMethodProc = AppManagerMethod_getApplication;
        method[1].fUserData   = (slim_opaque)SLIM_T("new getApplication ");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[1].fCallProcArray = f_ProcArray;
        method[1].fConstructProcArray = slim_nil;
#endif

        method[2].fMethodName = SLIM_T("readApplicationMessageData");
        method[2].fMethodProc = AppManagerMethod_readApplicationMessageData;
        method[2].fUserData   = (slim_opaque)SLIM_T("new readApplicationMessageData");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[2].fCallProcArray = f_ProcArray;
        method[2].fConstructProcArray = slim_nil;
#endif

        method[3].fMethodName = SLIM_T("sendOfflineMessage");
        method[3].fMethodProc = APPMGRMETHOD_SendOfflineMessage;
        method[3].fUserData   = (slim_opaque)SLIM_T("new sendOfflineMessage");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[3].fCallProcArray = f_ProcArray;
        method[3].fConstructProcArray = slim_nil;
#endif

        method[4].fMethodName = SLIM_T("readOfflineMessage");
        method[4].fMethodProc = APPMGRMETHOD_ReadOfflineMessage;
        method[4].fUserData   = (slim_opaque)SLIM_T("new readOfflineMessage");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[4].fCallProcArray = f_ProcArray;
        method[4].fConstructProcArray = slim_nil;
#endif

        method[5].fMethodName = SLIM_T("deleteOfflineMessage");
        method[5].fMethodProc = APPMGRMETHOD_DeleteOfflineMessage;
        method[5].fUserData   = (slim_opaque)SLIM_T("new deleteOfflineMessage");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[5].fCallProcArray = f_ProcArray;
        method[5].fConstructProcArray = slim_nil;
#endif

        slim_memset(properties, 0, sizeof(properties));
        properties[0].fPropName = SLIM_T("APPLICATION_STATE_ACTIVE_FOCUSSED");
        properties[0].fGetterProc = AppManagerMethod_getAppStateproperty;
        properties[0].fSetterProc = NFPLUGIN_DummySetterProperty;
        properties[0].fUserData = (slim_opaque)SLIM_T("STATE_ACTIVE_FOCUSSED");

        properties[1].fPropName = SLIM_T("APPLICATION_STATE_ACTIVE_UNFOCUSSED");
        properties[1].fGetterProc = AppManagerMethod_getAppStateproperty;
        properties[1].fSetterProc = NFPLUGIN_DummySetterProperty;
        properties[1].fUserData = (slim_opaque)SLIM_T("STATE_ACTIVE_UNFOCUSSED");

        properties[2].fPropName = SLIM_T("APPLICATION_STATE_HIDDEN");
        properties[2].fGetterProc = AppManagerMethod_getAppStateproperty;
        properties[2].fSetterProc = NFPLUGIN_DummySetterProperty;
        properties[2].fUserData = (slim_opaque)SLIM_T("STATE_HIDDEN");

        properties[3].fPropName = SLIM_T("APPLICATION_STATE_STOPPED");
        properties[3].fGetterProc = AppManagerMethod_getAppStateproperty;
        properties[3].fSetterProc = NFPLUGIN_DummySetterProperty;
        properties[3].fUserData = (slim_opaque)SLIM_T("STATE_STOPPED");

        slim_memset(&object, 0, sizeof(object));

        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fUserData   = (slim_opaque)SLIM_T("object userdata");
        object.fPropList = properties;
        object.fProps = SLIM_ARRAYSIZE(properties);

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        err = NPERR_GENERIC_ERROR;
    }

    NF_PLUGIN_DBG(("nfp_appman.c : AppManager_GetValue : err:%d Exit",err));

    return err;
}

#endif /* FEATURE_OVERLAY_APP */

