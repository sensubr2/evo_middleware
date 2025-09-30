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
*  Task/Module Name    :  Netfront Plugin - Service selection
*  File Name           :  nfp_service.c
*  Author              :  vinodm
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
#if API >= 40
#include "xtvtypes.h"
#endif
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
#include "apiinit.h"
#include "apicontext.h"
#include "davinciapi.h"
#include "apiofs.h"

#include "xtv1_037.h"
#include "apirtc.h"
#include "apicagen.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "apidld.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* AppEngine */
#include "cfg.h"
#include "memcfg.h"
#include "appbase.h"
#include "dvbsim.h"
#include "appevent.h"
#include "stream.h"
#include "transportstream.h"
#include "storage.h"
#include "onsim.h"
#include "context.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "nfplugin.h"
#include "netappdef.h"
#include "netfunctdec.h"
#include "nfwavepeer.h"
#include "netfrontmemory.h"
#include "netfrontpanel.h"
#include "nfavcomp.h"
#include "nfp_utility.h"
#include "netfrontdebug.h"

#ifdef ENABLE_PLUGIN_SERVICE_SELECTION

#define SERVICE_SELECTION_PLUGIN_VERSION	        (2)
#define SERVICE_SELECTION_CALL_BACK_ATTRIBUTE       ("onServiceSelection")
#define SERVICE_SELECTION_START_URL_NULL            ("null")

#define SERVICE_SELECTION_MAX_ARG_IN_TUNE           (2)
#define SERVICE_SELECTION_MINMUM_EVENT_LEN          (36)
#define SERVICE_SELECTION_NO_OF_ARGS_IN_LISTERNER   (1)
#define NO_OF_ARGUMENTS_FOR_EVENT_CONSUMED          (1)
#define NUMBER_OF_ARG_FOR_CABLE 					(7)

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

typedef struct
{
	TNDCEventListener onServiceSelection;
	NPP     instance;
	ULONG   start_page_delay;
	ULONG   wait_for_start_page;
	USHORT  service_status;
	UBYTE   *dvb_url;
	BOOLEAN is_event_consumed;
	BOOLEAN is_notify_application;
    BOOLEAN is_status_listener_enabled;
}SERVICE_PLUGIN_DATA;

typedef enum
{
	NO_SERVICE = 0,
	NO_DSMCC,
	WITH_DSMCC,
	DSMCC_TIMEOUT,
	NO_SIGNAL,
	SERVICE_RUNNING
}SERVICE_EVENT;

typedef enum _NF_DELIVERY_TYPE
{
    NF_DELIVERY_TYPE_CABLE = 1
}NF_DELIVERY_TYPE;

typedef enum _SERVICE_SEL_METH
{
	SERVICE_SEL_METH_TUNE,
	SERVICE_SEL_METH_EVENT_CONSUMED,
	SERVICE_SEL_METH_IS_SIGNAL_LOCKED,
	SERVICE_SEL_METH_CALLBACK_HANDLER,
	SERVICE_SEL_METH_TUNE_BY_DELIVRY,
	SERVICE_SEL_METH_GET_COMPONENTS,
	SERVICE_SEL_METH_GET_CURRENT_ACTIVE_COMPONENTS,
	SERVICE_SEL_METH_SELECT_COMPONENT,
	SERVICE_SEL_METH_UNSELECT_COMPONENT,
	SERVICE_SEL_METH_MAX
}SERVICE_SEL_METH;

typedef enum _SERVICE_SEL_PROP
{
	SERVICE_SEL_PROP_SERVICE_NOT_SELECTED,
	SERVICE_SEL_PROP_SERVICE_SELECTED,
	SERVICE_SEL_PROP_SERVICE_SELECTED_WITH_URL,
	SERVICE_SEL_PROP_SERVICE_SELECTED_URL_TIMEOUT,
	SERVICE_SEL_PROP_NO_SIGNAL,
	SERVICE_SEL_PROP_SERVICE_RUNNING,
	SERVICE_SEL_PROP_MAX
}SERVICE_SEL_PROP;

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_proc_array[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif
static slim_int
ServiceSelection_tune(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value);
static slim_int
ServiceSelection_eventConsumed(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value);
static slim_int
ServiceSelection_isSignalLocked(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value);
static slim_int
ServiceSelection_registerServiceStatusHandler(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value);
static slim_int
ServiceSelection_tuneByDeliveryDescriptor(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value);



static slim_int
ServiceSelection_ServiceNotSelected(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int
ServiceSelection_ServiceSelected(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int
ServiceSelection_ServiceSelectedWithURL(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int
ServiceSelection_ServiceSelectedURLTimeout(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int
ServiceSelection_NoSignal(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);
static slim_int
ServiceSelection_ServiceRunning(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);


static NF_PLUGIN_PROP_FORMAT f_service_sel_obj_prop[] =
{
    {(BYTE*)"SERVICE_NOT_SELECTED",         SERVICE_SEL_PROP_SERVICE_NOT_SELECTED,          ServiceSelection_ServiceNotSelected,        NFPLUGIN_DummySetterProperty},
    {(BYTE*)"SERVICE_SELECTED",             SERVICE_SEL_PROP_SERVICE_SELECTED,              ServiceSelection_ServiceSelected,           NFPLUGIN_DummySetterProperty},
	{(BYTE*)"SERVICE_SELECTED_WITH_URL",    SERVICE_SEL_PROP_SERVICE_SELECTED_WITH_URL,     ServiceSelection_ServiceSelectedWithURL,    NFPLUGIN_DummySetterProperty},
    {(BYTE*)"SERVICE_SELECTED_URL_TIMEOUT", SERVICE_SEL_PROP_SERVICE_SELECTED_URL_TIMEOUT,  ServiceSelection_ServiceSelectedURLTimeout, NFPLUGIN_DummySetterProperty},
	{(BYTE*)"NO_SIGNAL",                    SERVICE_SEL_PROP_NO_SIGNAL,                     ServiceSelection_NoSignal,                  NFPLUGIN_DummySetterProperty},
    {(BYTE*)"SERVICE_RUNNING",              SERVICE_SEL_PROP_SERVICE_RUNNING,               ServiceSelection_ServiceRunning,            NFPLUGIN_DummySetterProperty}
};


static NF_PLUGIN_METH_FORMAT f_service_sel_obj_meth[] =
    {
     {(BYTE*)"tune",                           SERVICE_SEL_METH_TUNE,                          ServiceSelection_tune },
     {(BYTE*)"eventConsumed",                  SERVICE_SEL_METH_EVENT_CONSUMED,                ServiceSelection_eventConsumed},
     {(BYTE*)"isSignalLocked",                 SERVICE_SEL_METH_IS_SIGNAL_LOCKED,              ServiceSelection_isSignalLocked},
     {(BYTE*)"registerServiceStatusHandler",   SERVICE_SEL_METH_CALLBACK_HANDLER,              ServiceSelection_registerServiceStatusHandler},
     {(BYTE*)"tuneByDelivery",                 SERVICE_SEL_METH_TUNE_BY_DELIVRY,               ServiceSelection_tuneByDeliveryDescriptor},
     {(BYTE*)"getComponents",                  SERVICE_SEL_METH_GET_COMPONENTS,                NFUtility_GetComponents},
     {(BYTE*)"getCurrentActiveComponents",     SERVICE_SEL_METH_GET_CURRENT_ACTIVE_COMPONENTS, NFUtility_GetCurrentActiveComponents},
     {(BYTE*)"selectComponent",                SERVICE_SEL_METH_SELECT_COMPONENT,              NFUtility_SelectComponent},
     {(BYTE*)"unselectComponent",              SERVICE_SEL_METH_UNSELECT_COMPONENT,            NFUtility_UnselectComponent}
    };



static SERVICE_PLUGIN_DATA f_service_plugin_data = {{0}};

void SERVICES_LaunchTriggerURL(void)
{
    APPMGR_SHOW_DATA appmgr_show_data = {0};
    STATUS status = OK;

    if(f_service_plugin_data.dvb_url != NULL)
    {
        appmgr_show_data.url        = f_service_plugin_data.dvb_url;
        appmgr_show_data.engineType = APPMGR_ENGINE_TYPE_LEGACY;
        appmgr_show_data.appType    = APPMGR_CONTENT_TYPE_UNKNOWN;
        appmgr_show_data.appName    = NULL;

        status = APPMGRShowApplication(appmgr_show_data);
        if (status != OK)
        {
            APPMGRApplicationFinished(FALSE);
        }
        NF_DBG(("SERVICES_LaunchTriggerURL: status[%d]", status));
    }
    else
    {
        NF_ERROR_DBG(("SERVICES_LaunchTriggerURL: dvb_url is NULL"));
    }
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_InitializeClass
* Description   :   initialize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :   slim_bool
*                    slim_true : if init is succesful
*                    slim_false: if init fails
*
*****************************************************************************/
static slim_bool
ServiceSelection_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	slim_bool ret = slim_true;
	NF_ENTRY_DBG(("ServiceSelection_InitializeClass"));
	memset(&f_service_plugin_data,0,sizeof(SERVICE_PLUGIN_DATA));
	f_service_plugin_data.is_notify_application = TRUE; /* fix for CQ ULive01719041*/

	NF_EXIT_DBG(("ServiceSelection_InitializeClass ret: %d",ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_FinalizeClass
* Description   :   finalize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :   slim_bool
*                    slim_true : if finalization is succesful
*                    slim_false: if finalization fails
*
*****************************************************************************/
static void
ServiceSelection_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("ServiceSelection_FinalizeClass"));
	if(f_service_plugin_data.dvb_url != NULL)
	{
	   NetfrontMemory_Free(f_service_plugin_data.dvb_url);
	   f_service_plugin_data.dvb_url = NULL;
	}
	memset(&f_service_plugin_data,0,sizeof(SERVICE_PLUGIN_DATA));
	NF_EXIT_DBG(("ServiceSelection_FinalizeClass"));
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_New
* Description   :   This method is called when html page creates the Service Selection plugin
* Parameters    :   in- NPMIMEType : mime type
*                   in- NPP : instance of plugin
*                   in- uint16 mode: mode of plugin
*                   in- int16 argc: number of attributes in object tag
*                   in- char* argn[]: attribute name.
*                   in- char* argv[]: value of attributes.
*                   in- NPSavedData* : inforamtion needs to save
* Changes       :
* Returns       :   NPError : Error value suggest failure in creation of object
*                             while NPERR_NO_ERROR suggest object created successfully
*
*
*****************************************************************************/
static NPError
ServiceSelection_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
	NPError ret       = NPERR_INVALID_INSTANCE_ERROR;
	STATUS  status    = OK;
	USHORT  strLength = 0;
	SERVICE_PLUGIN_DATA *servicePluginData = NULL;


	NF_ENTRY_DBG(("ServiceSelection_New"));
	f_service_plugin_data.is_status_listener_enabled = slim_false;
	if(instance != slim_nil)
	{

		instance->pdata  = NPN_MemAlloc(sizeof(SERVICE_PLUGIN_DATA));
		if(instance->pdata == NULL)
		{
			ret = NPERR_OUT_OF_MEMORY_ERROR;
		}
		else
		{
			ret = NPERR_NO_ERROR;
			servicePluginData				  = instance->pdata;
			servicePluginData->start_page_delay = 0;
#ifdef SLIM_CONFIG_DOM
			status = APIStrLen((UBYTE *)SERVICE_SELECTION_CALL_BACK_ATTRIBUTE, &strLength);
			if(status == OK)
			{
				TNDCEventListener_Initialize(&(f_service_plugin_data.onServiceSelection), argc, argn, argv,
					SLIM_T(SERVICE_SELECTION_CALL_BACK_ATTRIBUTE), strLength-1);
			}
#endif
			f_service_plugin_data.instance = instance;
			f_service_plugin_data.is_status_listener_enabled = slim_false;
			NPN_SetValue(instance, NPPVNF3WindowBool, (void*)TRUE);
		}
	}

	NF_EXIT_DBG(("ServiceSelection_New ret= %d",ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_Destroy
* Description   :   This method is called when Service Selection plugin removed
* Parameters    :   in- NPP : instance of plugin
*                   in- NPSavedData**:  saved data to plug-in, need to remove.
*
* Changes       :
* Returns       :   NPError : Error value suggest failure in freeing the object
*                             while NPERR_NO_ERROR suggest object freed successfully
*
*
*****************************************************************************/
static NPError
ServiceSelection_Destroy(NPP instance, NPSavedData** save)
{
	NPError ret = NPERR_INVALID_INSTANCE_ERROR;
	SERVICE_PLUGIN_DATA *servicePluginData = NULL;

	NF_ENTRY_DBG(("ServiceSelection_Destroy"));

	if(f_service_plugin_data.dvb_url != NULL)
	{
	   NetfrontMemory_Free(f_service_plugin_data.dvb_url);
	   f_service_plugin_data.dvb_url = NULL;
	}
	TNDCEventListener_Finalize(&(f_service_plugin_data.onServiceSelection));
	servicePluginData = instance->pdata;
	if(servicePluginData != NULL)
	{
		NPN_MemFree(servicePluginData);
		instance->pdata = slim_nil;
	}
	memset(&f_service_plugin_data,0,sizeof(SERVICE_PLUGIN_DATA));
	f_service_plugin_data.instance = slim_nil;

	NF_EXIT_DBG(("ServiceSelection_Destroy ret= %d",ret));

	return ret;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_SetWindow
* Description   :   This method set the location of plugin in html page
* Parameters    :   in- NPP : instance of plugin
*                   in- NPWindow*:  Window information.
*
* Changes       :
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*
*****************************************************************************/
static NPError
ServiceSelection_SetWindow(NPP instance, NPWindow* window)
{
	NPError ret = NPERR_INVALID_INSTANCE_ERROR;
	NF_ENTRY_DBG(("ServiceSelection_SetWindow"));
	NF_EXIT_DBG(("ServiceSelection_SetWindow ret= %d",ret));
	return ret;

}
/*****************************************************************************
*
* Function Name :   ServiceSelection_HandleEvent
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- NPP : instance of plugin
*                   in- void*:  event .
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/

static int16
ServiceSelection_HandleEvent(NPP instance, void* event)
{
	NF_ENTRY_DBG(("ServiceSelection_HandleEvent"));
	NF_EXIT_DBG(("ServiceSelection_HandleEvent"));
	return slim_true;
}


/*****************************************************************************
*
* Function Name :   ServiceSelection_tune
* Description   :   Method for issueing a DVB service tune request.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCMethodInfo*:  method information.
*					in- slim_int in_argc: number of argument.
*					in- slim_char **in_argv: argumnet list.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_tune(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
	slim_int ret      = SLIM_E_OK;
	USHORT   strLen   = 0;
	STATUS   status   = OK;
	UBYTE    *urlStr  = NULL;
	slim_int timeLine = 0;

	NF_ENTRY_DBG(("ServiceSelection_tune"));

	if(in_argc == SERVICE_SELECTION_MAX_ARG_IN_TUNE)
	{

		status = APIStrLen(in_argv[0],&strLen);
		if(status == OK)
		{
		    urlStr = (UBYTE *)NetfrontMemory_Malloc(strLen * sizeof(UBYTE));
			if(urlStr  != NULL)
			{
		        APIStrCpy(urlStr,in_argv[0]);
				timeLine = atoi((char *)in_argv[1]);
				if(timeLine <= 0)
				{
				    f_service_plugin_data.start_page_delay = 1;
				}
				else
				{
				    f_service_plugin_data.start_page_delay = timeLine;
				}
				if (APPMGRHandleDVBURL(urlStr) != APPMGR_ERROR_NONE)
				{
				    ret = SLIM_E_GENERIC;
				}
#if defined(FEATURE_IP_HTTP_TS_PLAYBACK) || defined(FEATURE_NONTS_PLAYBACK)
				else
				{
				    /* On Successful tune, reset the component state with MW
				       If subtitle is enabled while streaming, it should not
				       enabled for LIVE also if user setting is disabled.
				       Player destroy will come later on some times (comes during
				       GC operation), so every new start (LIVE or PLAYBACK),
				       restore subtitle state */
				    NFAVCOMP_RestoreUserState();
				}
#endif /* FEATURE_IP_HTTP_TS_PLAYBACK || FEATURE_NONTS_PLAYBACK */
				NetfrontMemory_Free(urlStr);
				urlStr = NULL;
			}
			else
			{
			    ret = SLIM_E_GENERIC;
			}
		}
	}
	else
	{
		ret = SLIM_E_GENERIC;
	}
	if(ret != SLIM_E_OK)
	{
		out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
		out_value->uBool.fBool = slim_false;
		ret = SLIM_E_OK;
	}
	else
	{
		f_service_plugin_data.service_status = NO_SERVICE;
		out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
		out_value->uBool.fBool = slim_true;
		ret = SLIM_E_OK;
	}

	NF_EXIT_DBG(("ServiceSelection_tune ret= %d",ret));

	return ret;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_eventConsumed
* Description   :   Method to know that application has consumed the event or not.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCMethodInfo*:  method information.
*					in- slim_int in_argc: number of argument.
*					in- slim_char **in_argv: argumnet list.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_eventConsumed(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    STATUS status         = ERROR;
    BOOLEAN is_consumed   = FALSE;
    BOOLEAN is_undefined  = FALSE;

    NF_ENTRY_DBG(("ServiceSelection_eventConsumed"));
    if((in_argc == NO_OF_ARGUMENTS_FOR_EVENT_CONSUMED) && (in_argv[0] != NULL))
    {
        status = APIStrCmp((UBYTE *)"true", in_argv[0], &is_consumed);
        status = APIStrCmp((UBYTE *)"undefined", in_argv[0], &is_undefined);
    }
    else
    {
        NF_ERROR_DBG(("ServiceSelection_eventConsumed: Invalid Arguments"));
    }
    if(is_undefined == TRUE)
    {
        /* By default it is TRUE if application is not sending any status */
        f_service_plugin_data.is_event_consumed = TRUE;
    }
    else
    {
        f_service_plugin_data.is_event_consumed = is_consumed;
    }
    if((f_service_plugin_data.service_status == WITH_DSMCC) && (f_service_plugin_data.is_event_consumed == TRUE))
    {
/* Existing Application in the field does not consume the trigger, in the latest implementation, if the trigger is not consumed,
  it is assumed to launch the new application. This will affect all the applications in the field.
  There has been already a plan to migrate to new set of applications for SystemEventConfigurator, with that, this also will be handled */
#ifndef NF_IGNORE_NEW_REGISTRATION_METHOD
        APISetMarkerEvent(MARKER_NETFRONT_URL_LAUNCH_TRIGGER);
#endif
    }
    NF_EXIT_DBG(("ServiceSelection_eventConsumed"));
    return SLIM_E_OK;
}


static slim_int
ServiceSelection_isSignalLocked(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    TUNING_STATUS   tuning_status         = TUNING_STATUS_NOT_AVAILABLE;

    NF_ENTRY_DBG(("ServiceSelection_isSignalLocked"));
    ENGAPITransportStreamGetCurrentTuningStatus(TUNER_0, &tuning_status);
    if (tuning_status != TUNING_STATUS_NOT_LOCKED)
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_true;
    }
    else
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_false;
    }
    NF_EXIT_DBG(("ServiceSelection_isSignalLocked"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_registerServiceStatusHandler
* Description   :   registers status listerner
* Parameters    :   in- instance :
*                   in- in_obj :
*                   in- in_info:
*                   in- in_argc:
*                   in- in_argv:
*                   in- out_result:
* Changes       :
* Returns       :   slim_int
*                    SLIM_E_OK : if it is succesful
*
*****************************************************************************/
static slim_int
ServiceSelection_registerServiceStatusHandler(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret  = SLIM_E_OK;

    NF_ENTRY_DBG(("ServiceSelection_registerServiceStatusHandler"));

    if(in_argc == SERVICE_SELECTION_NO_OF_ARGS_IN_LISTERNER)
    {
        if(strcmp((char *)in_argv[0], "true") == 0 )
        {
            NF_DBG(("ServiceSelection_registerServiceStatusHandler: Status handler is registered"));
            f_service_plugin_data.is_status_listener_enabled = slim_true;
        }
        else
        {
            NF_DBG(("ServiceSelection_registerServiceStatusHandler: Status handler is deregistered"));
            f_service_plugin_data.is_status_listener_enabled = slim_false;
        }

        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = 0;
    }
    else
    {
        NF_DBG(("ServiceSelection_registerServiceStatusHandler: in_argc argument is wrong"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }

    NF_EXIT_DBG(("ServiceSelection_registerServiceStatusHandler"));
    return ret;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_ServiceNotSelected
* Description   :   Method to provide the get property of of static constant SERVICE_NOT_SELECTED.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCPropInfo*:  property information.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_ServiceNotSelected(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	NF_ENTRY_DBG(("ServiceSelection_ServiceNotSelected"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = NO_SERVICE;
	NF_EXIT_DBG(("ServiceSelection_ServiceNotSelected"));
    return SLIM_E_OK;
}


/*****************************************************************************
*
* Function Name :   ServiceSelection_ServiceSelected
* Description   :   Method to provide the get property of of static constant SERVICE_SELECTED.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCPropInfo*:  property information.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_ServiceSelected(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	NF_ENTRY_DBG(("ServiceSelection_ServiceSelected"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = NO_DSMCC;
	NF_EXIT_DBG(("ServiceSelection_ServiceSelected"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_ServiceSelectedWithURL
* Description   :   Method to provide the get property of static constant SERVICE_SELECTED_WITH_URL.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCPropInfo*:  property information.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_ServiceSelectedWithURL(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	NF_ENTRY_DBG(("ServiceSelection_ServiceSelectedWithURL"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = WITH_DSMCC;
	NF_EXIT_DBG(("ServiceSelection_ServiceSelectedWithURL"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_ServiceSelectedURLTimeout
* Description   :   Method to provide the get property of static constant SERVICE_SELECTED_URL_TIMEOUT.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCPropInfo*:  property information.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_ServiceSelectedURLTimeout(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	NF_ENTRY_DBG(("ServiceSelection_ServiceSelectedURLTimeout"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = DSMCC_TIMEOUT;
    NF_EXIT_DBG(("ServiceSelection_ServiceSelectedURLTimeout"));
	return SLIM_E_OK;
}


/*****************************************************************************
*
* Function Name :   ServiceSelection_NoSignal
* Description   :   Method to provide the get property of static constant NO_SIGNAL.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCPropInfo*:  property information.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_NoSignal(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	NF_ENTRY_DBG(("ServiceSelection_NoSignal"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = NO_SIGNAL;
	NF_EXIT_DBG(("ServiceSelection_NoSignal"));
    return SLIM_E_OK;
}


/*****************************************************************************
*
* Function Name :   ServiceSelection_ServiceRunning
* Description   :   Method to provide the get property of static constant SERVICE_RUNNING.
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information .
*					in- TNDCPropInfo*:  property information.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*
*
*****************************************************************************/
static slim_int
ServiceSelection_ServiceRunning(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
	NF_ENTRY_DBG(("ServiceSelection_ServiceRunning"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SERVICE_RUNNING;
	NF_EXIT_DBG(("ServiceSelection_ServiceRunning"));
    return SLIM_E_OK;
}




/*****************************************************************************
*
* Function Name :   ServiceSelection_GetValue
* Description   :   This method used to register plugin-object with netfront
* Parameters    :   in- NPP : instance of plugin
*                   in- NPPVariable:  plugin variable.
*                   out-void *ret_value:  return value
*
* Changes       :
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*
*****************************************************************************/

static NPError
ServiceSelection_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError ret = NPERR_INVALID_INSTANCE_ERROR;
	TNDCObjectInfo object;
	TNDCMethodInfo method[SERVICE_SEL_METH_MAX];
	TNDCPropInfo prop[SERVICE_SEL_PROP_MAX];
    slim_pix ndc = slim_pix_nil;
	slim_int meth_index = 0;
    slim_int meth_size = 0;
	USHORT prop_index = 0;

	NF_ENTRY_DBG(("ServiceSelection_GetValue"));

	if (variable == NPPVpluginNF3DirectConnect)
	{
		slim_memset(method, 0, sizeof(method));
		meth_size = sizeof(f_service_sel_obj_meth)/sizeof(NF_PLUGIN_METH_FORMAT);

		for (meth_index = 0; (meth_index < meth_size) && (meth_index < SERVICE_SEL_METH_MAX); meth_index++)
		{
			method[meth_index].fMethodName = SLIM_T(f_service_sel_obj_meth[meth_index].meth_name);
			method[meth_index].fMethodProc = f_service_sel_obj_meth[meth_index].fptr;
			method[meth_index].fUserData   = (slim_opaque)f_service_sel_obj_meth[meth_index].meth_id;
		#ifdef NDS_SLIM_CONFIG_LOOM
			method[meth_index].fCallProcArray = f_proc_array;
			method[meth_index].fConstructProcArray = slim_nil;
		#endif /* NDS_SLIM_CONFIG_LOOM */
		}

		slim_memset(prop, 0, sizeof(prop));


		for(prop_index = 0; prop_index < SERVICE_SEL_PROP_MAX; prop_index++)
		{
			prop[prop_index].fPropName   = SLIM_T(f_service_sel_obj_prop[prop_index].prop_name);
			prop[prop_index].fGetterProc = f_service_sel_obj_prop[prop_index].fgetter;
			prop[prop_index].fSetterProc = f_service_sel_obj_prop[prop_index].fsetter;
			prop[prop_index].fUserData   = (slim_opaque)f_service_sel_obj_prop[prop_index].prop_id;
		}


		object.fMethods    = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fProps	   = SLIM_ARRAYSIZE(prop);
        object.fPropList   = prop;
		object.fUserData   = (slim_opaque)(NF_PLUGIN_SERVICE_SELECTION);

        ret = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
	}
	NF_EXIT_DBG(("ServiceSelection_GetValue ret= %d",ret));
	return ret;

}
/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterServiceSelection
* Description   :   Register the Service Selection plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/

slim_bool NDS_NF_RegisterServiceSelection(TNSPlugin *self)
{

    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;


    NF_ENTRY_DBG(("NDS_NF_RegisterServiceSelection"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("videoWindow"));

        plugin_class.fDescription  = String_NewCS(SLIM_T("tune to dvb"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-ServiceSelection"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("serviceSelection"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("serviceSelection"));

        plugin_class.fClassInitProc    = ServiceSelection_InitializeClass;
        plugin_class.fClassFinProc     = ServiceSelection_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = SERVICE_SELECTION_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = ServiceSelection_New;
        plugin_class.fNPPFuncs.destroy   = ServiceSelection_Destroy;
        plugin_class.fNPPFuncs.setwindow = ServiceSelection_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = ServiceSelection_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = ServiceSelection_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }


    NF_EXIT_DBG(("NDS_NF_RegisterVideoWindow : ret: %d",ret));

    return ret;
}


/*****************************************************************************
*
* Function Name :   DispatchEvent
* Description   :   notify the call-back to java script layer
* Parameters    :   in- USHORT :  event
* Changes       :
* Returns       :   BOOLEAN
*                    TRUE : if event is consumed by apllication call-back function
*                    FALSE: otherwise.
*
*****************************************************************************/

static BOOLEAN DispatchEvent(USHORT eventType,UBYTE *startURL)
{
	BOOLEAN is_consumed = FALSE;
	slim_int status     = SLIM_E_GENERIC;
    slim_char *buf      = NULL,*s_buf = NULL;
    slim_int length     = 0;

	f_service_plugin_data.service_status = eventType;
#ifdef SLIM_CONFIG_DOM
#ifndef NF_IGNORE_NEW_REGISTRATION_METHOD
    if (f_service_plugin_data.is_status_listener_enabled)
#endif
    {
        if(f_service_plugin_data.instance)
        {
            is_consumed = TRUE;
            if(startURL != NULL)
            {
                APIStrLen(startURL, (USHORT *)&length);
            }
            else
        	{
        		APIStrLen((UBYTE *)SERVICE_SELECTION_START_URL_NULL, (USHORT *)&length);
        	}
            buf = NetfrontMemory_Malloc((length+SERVICE_SELECTION_MINMUM_EVENT_LEN )* sizeof(slim_char));
            if(buf)
            {
                s_buf  = buf;
        		memset(buf,0,length + SERVICE_SELECTION_MINMUM_EVENT_LEN);
                s_buf += slim_format_ss(s_buf, SLIM_T("{eventType:"), 11);
                s_buf += slim_format_int(s_buf, eventType);
                s_buf += slim_format_ss(s_buf, SLIM_T(",startURL:'"), 11);
                if(startURL != NULL)
                {
                    s_buf += slim_format_ss(s_buf, SLIM_T(startURL), length -1);
                }
                else
                {
                    s_buf += slim_format_ss(s_buf, SLIM_T(SERVICE_SELECTION_START_URL_NULL), 4);
                }
                s_buf += slim_format_ss(s_buf, SLIM_T("'}"), 2);
        		status = APA_DispatchEvent(f_service_plugin_data.instance, &(f_service_plugin_data.onServiceSelection), buf, s_buf - buf);
        		if(status == SLIM_E_OK)
                {
                    /* enable bellow code if syncronous call-back support is present in NF3.5
                    ret = (f_service_plugin_data.is_event_consumed == TRUE)? TRUE : FALSE ;
                    */
                }
                NetfrontMemory_Free(buf);
             }
        }
        else
        {
            NF_ERROR_DBG(("DispatchEvent:f_service_plugin_data.instance not created"));
        }
    }
#endif
    return is_consumed;
}


/*****************************************************************************
*
* Function Name :   NetfrontStartTriggerHandler
* Description   :   call-back function to handel start triger event from lower layer.
* Parameters    :   in- ULONG :  event
*					in- void *payload:
* Changes       :
* Returns       :   STATUS
*                    OK : if event is consumed by apllication call-back function
*                    STATUS_DEFER_DEFAULT: otherwise.
*
*****************************************************************************/
STATUS NetfrontStartTriggerHandler(ULONG event, void *payload)
{
	STATUS status = STATUS_DEFER_DEFAULT;
	PL_OFS_START_URL_TRIGGER *pl = ( PL_OFS_START_URL_TRIGGER * )payload;
	BOOLEAN nullURL = FALSE;

	NF_ENTRY_DBG(("NetfrontStartTriggerHandler"));
#ifdef FEATURE_OVERLAY_APP
	if ((Netfront_IsOverlayApp() == TRUE) &&
		(APPMGRGetOverlayAppState() != APPMGR_APP_STATE_ACTIVE_FOCUSSED))
	{
		status = STATUS_DEFER_DEFAULT;
	}
	else
#endif /* FEATURE_OVERLAY_APP */
	{
        if(f_service_plugin_data.dvb_url != NULL)
	    {
	        NetfrontMemory_Free(f_service_plugin_data.dvb_url);
	        f_service_plugin_data.dvb_url = NULL;
	    }
        if ( pl != NULL )
	    {
		    nullURL  = FALSE;
		    f_service_plugin_data.dvb_url = (UBYTE *)NetfrontMemory_Malloc(pl->payload_len);
		    if ( f_service_plugin_data.dvb_url != NULL )
		    {
			    if (APIOfsReadStartUrlTriggerPayload(pl->tag, f_service_plugin_data.dvb_url, pl->payload_len) != OK)
			    {
			        nullURL = TRUE;
				    NetfrontMemory_Free(f_service_plugin_data.dvb_url);
				    f_service_plugin_data.dvb_url = NULL;
			    }
		    }
	    }
	    f_service_plugin_data.wait_for_start_page = 0;
	    if(nullURL == FALSE)
	    {
		    if (DispatchEvent(WITH_DSMCC, f_service_plugin_data.dvb_url) == TRUE )
		    {
			    status = OK;
		    }
	    }
	}

	NF_EXIT_DBG(("NetfrontStartTriggerHandler : status: %d",status));
	return status;
}
/*****************************************************************************
*
* Function Name :   NetfrontSecondTicker
* Description   :   handler of time.
* Parameters    :   in- ULONG :  event
*					in- void *payload:
* Changes       :
* Returns       :   STATUS
*                    STATUS_DEFER_DEFAULT : event need to handel by some other handler.
*
*
*****************************************************************************/
STATUS NetfrontSecondTicker( ULONG event, void *payload )
{
	NF_ENTRY_DBG(("NetfrontSecondTicker"));
	if(f_service_plugin_data.wait_for_start_page != 0)
	{
		f_service_plugin_data.wait_for_start_page--;
		if(f_service_plugin_data.wait_for_start_page == 0)
		{
			DispatchEvent(DSMCC_TIMEOUT,NULL);
		}
	}
	NF_EXIT_DBG(("NetfrontSecondTicker"));
	return STATUS_DEFER_DEFAULT;
}


/*****************************************************************************
*
* Function Name :   SERVICES_HandleServiceStatus
* Description   :   handler of service event.
* Parameters    :   in- ULONG :  event
*					in- void *payload:
* Changes       :
* Returns       :   STATUS
*					 OK: if event is consumed.
*                    STATUS_DEFER_DEFAULT : event need to handel by some other handler.
*
*
*****************************************************************************/
STATUS SERVICES_HandleServiceStatus(ULONG event, void *payload)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    TAG    tempConn = NULL;
    COMPONENT_STATUS component_status ;
    APPMGR_SERVICE_STATUS *pl = (APPMGR_SERVICE_STATUS *)payload;

    NF_ENTRY_DBG(("SERVICES_HandleServiceStatus"));

    if (f_service_plugin_data.instance != slim_nil)
    {
	   status = OK;
	   NF_DBG(("SERVICES_HandleServiceStatus : pl->status: %d",pl->status));
        switch( pl->status )
        {
        case SS_SERVICE_UNAVAILABLE:

            if(DispatchEvent(NO_SERVICE, NULL) == TRUE )
            {
                status = OK;
            }
            break;
        case SS_SERVICE_RUNNING:

            if(f_service_plugin_data.is_notify_application == TRUE)
            {
                f_service_plugin_data.is_notify_application = FALSE;
                if(DispatchEvent(SERVICE_RUNNING, NULL) == TRUE)
                {
                    status = OK;
                }
            }
            APPMGRGetCurrentXConnection (&tempConn);
            if ( APPMGRServiceCurrentComponentStatus(&(pl->serviceRef),
                CT_DSMCC,&component_status,	tempConn) == OK )
            {
                switch( component_status )
                {
                case CS_AWAITING_CW_VALID:
                case CS_WAITING_RUNNING:
                case CS_RUNNING_TIMEOUT:
                case CS_RUNNING:

                    f_service_plugin_data.wait_for_start_page = f_service_plugin_data.start_page_delay;
                    break;
                case CS_NOT_RUNNING:
                default:

                    if(DispatchEvent(NO_DSMCC, NULL) == TRUE)
                    {
                        status = OK;
                    }
                    break;
                }
            }
            else
            {

                if (DispatchEvent(NO_DSMCC, NULL) == TRUE)
                {
                    status = OK;
                }
            }
            break;
        case SS_NO_SIGNAL_LOCK:

            f_service_plugin_data.is_notify_application = TRUE;
            if(DispatchEvent(NO_SIGNAL, NULL) == TRUE)
            {
                status = OK;
            }
            break;
        case SS_STARTUP:
        case SS_AWAITING_SIGNAL_LOCK:
        case SS_NO_SERVICE_SELECTED:
        case SS_AWAITING_SERVICE_INFORMATION:
        default:

            break;
        }
	}

    NF_EXIT_DBG(("SERVICES_HandleServiceStatus : status: %d",status));
    return status;
}

/*****************************************************************************
*
* Function Name :   ServiceSelection_tuneByDeliveryDescriptor
* Description   :   Method for issueing a DVB service tune request
*                   with Cable descriptor parameters
* Parameters    :   in- NPP : instance of plugin
*                   in- TNDCObjectInfo*:  object information.
*					in- TNDCMethodInfo*:  method information.
*					in- slim_int in_argc: number of argument.
*					in- slim_char **in_argv: argumnet list.
*					out- TNDCValue *: return value of API.
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handle the event
*                       slim_false: if unable to handle
*
*****************************************************************************/
static slim_int
ServiceSelection_tuneByDeliveryDescriptor(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_value)
{
	slim_int ret                            = SLIM_E_OK;
	slim_int type                           = -1;
	STATUS status                           = ERROR;
    TUNE_STATE tune_state                   = 0;
    XULONG conflict_handle                  = 0;
    XSTATUS xstatus                         = XSTATUS_ERROR;
    LOCATOR locator                         = {0};
    SERVICE_REF local_serv_ref              = {0};
    DELIVERY_INFO delivery_informations[1]  = {{0}};
    DELIVERY_INFO_PARAM deliver_info_param  = {0};
	CONTEXT_ID	context_id					= CONTEXT_ID_INVALID;

    NF_ENTRY_DBG(("ServiceSelection_tuneByDeliveryDescriptor"));

    deliver_info_param.delivery_info_count = 1;
    deliver_info_param.delivery_info = delivery_informations;

    if((NUMBER_OF_ARG_FOR_CABLE == in_argc) && (NULL != in_argv[0]))
	{
		type = atoi((char*)in_argv[0]);
		if(type == NF_DELIVERY_TYPE_CABLE)
		{
		    delivery_informations[0].network_id = 0xFF;
            delivery_informations[0].ts_id = 0xFF;

            delivery_informations[0].delivery_desc.tag                          = CABLE_DELIVERY_TAG;
            delivery_informations[0].delivery_desc.network.cable.frequency      = (ULONG)slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil);
            delivery_informations[0].delivery_desc.network.cable.symbol_rate    = (ULONG)slim_ss_atoi(in_argv[2], slim_strlen(in_argv[2]), slim_nil, slim_nil);
            delivery_informations[0].delivery_desc.network.cable.modulation     = (UBYTE)slim_ss_atoi(in_argv[3], slim_strlen(in_argv[3]), slim_nil, slim_nil);
            delivery_informations[0].delivery_desc.network.cable.FEC_inner      = (UBYTE)slim_ss_atoi(in_argv[4], slim_strlen(in_argv[4]), slim_nil, slim_nil);
            delivery_informations[0].delivery_desc.network.cable.FEC_outer      = (UBYTE)slim_ss_atoi(in_argv[5], slim_strlen(in_argv[5]), slim_nil, slim_nil);

            local_serv_ref.service_id           = (UBYTE)slim_ss_atoi(in_argv[6], slim_strlen(in_argv[6]), slim_nil, slim_nil);
            local_serv_ref.transport_stream_id  = 0xFF;
            local_serv_ref.original_network_id  = 0xFF;

            /* Registering the Cable desc params */
            status = ENGAPIOnSimRegisterOtherNetworkNIT(&deliver_info_param);

            if(OK == status)
            {
                locator.loc_type = LOCATOR_TYPE_DVB_SERVICE;
                memcpy(&locator.loc.srv_ref, &local_serv_ref, sizeof(SERVICE_REF));
				if (OK == ENGAPIContextGetPrimaryContextID(&context_id))
				{
                	xstatus = ENGAPIStreamStateLiveTune(&locator, &conflict_handle, TRUE, &tune_state, FALSE, context_id);
				}
                if (XSTATUS_OK != xstatus)
                {
                    status = ERROR;
                    NF_ERROR_DBG(("ServiceSelection_tuneByDeliveryDescriptor:Tuning Failed"));
                }
            }
		}
		else
		{
		    NF_ERROR_DBG(("ServiceSelection_tuneByDeliveryDescriptor:Invalid delivery type"));
		}
	}
	else
	{
	    ret = SLIM_E_GENERIC;
	    NF_ERROR_DBG(("ServiceSelection_tuneByDeliveryDescriptor:Invalid arguments"));
	}

    if (OK == status)
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_true;
    }
    else
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_false;
    }

	NF_EXIT_DBG(("ServiceSelection_tuneByDeliveryDescriptor"));
	return ret;
}

#endif /* ENABLE_PLUGIN_SERVICE_SELECTION */
