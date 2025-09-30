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
*  File Name           :  nfp_sysEventConfigurator.c
*  Author              :  vinodm
*
*  Description         :
*
******************************************************************************
*
*
******************************************************************************/


#include <time.h>
#include <string.h>
#include <stdlib.h>

#include "type.h"
#include "device.h"

/* XTV includes */
#include "xtv1_037.h"
#include "n3t309.h"

/* Middleware specific includes */
#include "apitype.h"
#include "apigui.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiinit.h"
#include "apirtc.h"
#include "apiscrmn.h"
#include "apisvm.h"
#include "apigfx.h"
#include "api_cmm.h"
#include "apisienq.h"
#include "apiofs.h"
#include "appmgr.h"
#include "appmgrevent.h"
#include "api_eve.h"
#include "apihdtv.h"
#include "api_dvci.h"
#include "apidbm.h"
#include "api_ieng.h"
#include "apicdb.h"
#include "apixdbg.h"
#include "apidld.h"
#include "apidev.h"
#include "appevent.h"

/* NetFront Engine specific headers */
#include "nfengine.h"
/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfcfg.h"
#include "netfunctdec.h"
#include "nfmem.h"
#include "nfplugin.h"
#include "netfrontdebug.h"


#ifdef ENABLE_DYNAMIC_SYS_EVENT_CONFIG

#define SYS_EVENT_CONFIGURATOR_PLUGIN_VERSION     (1)
#define KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_API_NO  (1)
#define KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_PROP_NO (9)
#define MAX_LIST_SIZE						  (100)

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static slim_int f_sysEventList[MAX_LIST_SIZE] = {0};
static USHORT f_sysEventListSize = 0;




/*****************************************************************************
*
* Function Name :   SystemEventConfigurator_InitializeClass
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
SystemEventConfigurator_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("SystemEventConfigurator_InitializeClass : Enter"));

	NF_EXIT_DBG(("SystemEventConfigurator_InitializeClass : Exit"));
	return slim_true;
}

/*****************************************************************************
*
* Function Name :   SystemEventConfigurator_FinalizeClass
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
SystemEventConfigurator_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("SystemEventConfigurator_FinalizeClass : Enter"));
	memset(f_sysEventList, 0, MAX_LIST_SIZE);
    f_sysEventListSize = 0;
	NF_EXIT_DBG(("SystemEventConfigurator_FinalizeClass : Exit"));
}

/*****************************************************************************
*
* Function Name :   SystemEventConfigurator_New
* Description   :   This method is called when html page creates the SystemEventConfigurator plugin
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
SystemEventConfigurator_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
	char* argv[], NPSavedData* saved)
{

	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("SystemEventConfigurator_New : Enter"));

	NF_EXIT_DBG(("SystemEventConfigurator_New : ret:%d exit", ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   SystemEventConfigurator_Destroy
* Description   :   This method is called when SystemEventConfigurator plugin removed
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
SystemEventConfigurator_Destroy(NPP instance, NPSavedData** save)
{
	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("SystemEventConfigurator_Destroy : Enter"));
	memset(f_sysEventList, 0, MAX_LIST_SIZE);
    f_sysEventListSize = 0;
	NF_EXIT_DBG(("SystemEventConfigurator_Destroy : ret: %d Exit",ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   SystemEventConfigurator_SetWindow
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
SystemEventConfigurator_SetWindow(NPP instance, NPWindow* window)
{
	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("SystemEventConfigurator_SetWindow : Enter"));


	NF_EXIT_DBG(("SystemEventConfigurator_SetWindow : ret:%d Exit",ret));

	return ret;
}

/*****************************************************************************
*
* Function Name :   SystemEventConfigurator_HandleEvent
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- NPP : instance of plugin
*                   in- void*:  event .
*
* Changes       :
* Returns       :   init16 :
*                       slim_true : if succesfully handle the event
*                       slim_false: if unable to handle
*
*
*
*****************************************************************************/
static int16
SystemEventConfigurator_HandleEvent(NPP instance, void* event)
{
	NF_ENTRY_DBG(("SystemEventConfigurator_HandleEvent : Enter"));

	NF_EXIT_DBG(("SystemEventConfigurator_HandleEvent : Exit"));
	return slim_true;
}


static slim_int
SystemEventConfigurator_sysEventHDCP(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventHDCP"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = EV_HDCP_STATUS;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventHDCP"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventCA(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventCA"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = EV_CA_EVENT;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventCA"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventParentalRating(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventParentalRating"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = AP_EV_EPG_RESTRICTION_PARENTAL_RATING;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventParentalRating"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventBlockedChanel(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventBlockedChanel"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = AP_EV_EPG_RESTRICTION_BLOCKED_CHANNEL;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventBlockedChanel"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventHDMIHotPlug(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventHDMIHotPlug"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = EV_HDMI_DVI_HOTPLUG;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventHDMIHotPlug"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventSoftwareDownloadConfirm(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventSoftwareDownloadConfirm"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = EV_USER_CONFIRM_DOWNLOAD;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventSoftwareDownloadConfirm"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventStreamState(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventImdDownload"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SYS_EVENT_STREAM_STATE;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventImdDownload"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventRecord(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventXcatlouge"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = AP_EV_XCATALOG_NOTIFY_RECORD;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventXcatlouge"));
    return SLIM_E_OK;
}
static slim_int
SystemEventConfigurator_sysEventServices(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("SystemEventConfigurator_sysEventServices"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = EV_SERVICE_STATUS;
	NF_EXIT_DBG(("SystemEventConfigurator_sysEventServices"));
    return SLIM_E_OK;
}

static slim_int
SystemEventConfigurator_registerSystemEventList(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                                         slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	slim_bool result = slim_false;
	slim_char *str = NULL;
	slim_char *strtmp = NULL;
	USHORT str_len = 0;
	USHORT i =0;

	NF_ENTRY_DBG(("SystemEventConfigurator_registerSystemEventList: Enter"));
	if(in_argc > 0)
	{
	    BOOLEAN cmp_value = FALSE;
		APIStrCmp((const UBYTE*)"null", in_argv[0],&cmp_value);
		if(cmp_value == TRUE)
		{
		   result = slim_true;
		   memset(f_sysEventList, 0, MAX_LIST_SIZE);
		   f_sysEventListSize = 0;
		}
		else
		{
           APIStrCmp((const UBYTE*)"", in_argv[0],&cmp_value);
		   if(cmp_value == TRUE)
		   {
			   result = slim_true;
			   memset(f_sysEventList, 0, MAX_LIST_SIZE);
			   f_sysEventListSize = 0;
		   }
		   else
		   {
				status = APIStrLen(in_argv[0], &str_len);
				if(status == OK)
				{
					str = (slim_char *)NetfrontMemory_Malloc(sizeof(slim_char)* (str_len +1));
					if(str != NULL)
					{
						APIStrCpy(str, in_argv[0]);
						result = slim_true;
					}
				}
				if(result == slim_true)
				{
					memset(f_sysEventList, 0, MAX_LIST_SIZE);
					strtmp = (slim_char*)strtok((char*)str, (const char*)",");
					while ((strtmp != NULL) && (i < MAX_LIST_SIZE))
					{
						f_sysEventList[i] = atoi((char*)strtmp);
						i++;
						strtmp = (slim_char*)strtok(NULL, (const char*)",");
					}
					f_sysEventListSize = i;
					NetfrontMemory_Free(str);
				}
			}
		}
	}
	out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
    out_result->uBool.fBool = result;
	NF_ENTRY_DBG(("SystemEventConfigurator_registerSystemEventList: exit : ret : %d status :%d",ret,status));
	return ret;
}



/*****************************************************************************
*
* Function Name :   SystemEventConfigurator_GetValue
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
SystemEventConfigurator_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError err = NPERR_NO_ERROR;
	TNDCObjectInfo object;
	TNDCMethodInfo method[KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_API_NO];
	TNDCPropInfo   prop[KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_PROP_NO];
	slim_pix ndc = slim_pix_nil;

	NF_ENTRY_DBG(("SystemEventConfigurator_GetValue : Enter"));

	if (variable == NPPVpluginNF3DirectConnect)
	{
		slim_memset(method, 0, sizeof(method));

		method[0].fMethodName = SLIM_T("registerSystemEventList");
		method[0].fMethodProc = SystemEventConfigurator_registerSystemEventList;
		method[0].fUserData   = (slim_opaque)SLIM_T("registerSystemEventList");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[0].fCallProcArray = f_ProcArray;
		method[0].fConstructProcArray = slim_nil;
#endif

		slim_memset(prop, 0, sizeof(prop));

		prop[0].fPropName   = SLIM_T("SYS_EVENT_HDCP");
        prop[0].fGetterProc = SystemEventConfigurator_sysEventHDCP;
        prop[0].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[0].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_HDCP");

		prop[1].fPropName   = SLIM_T("SYS_EVENT_CA");
        prop[1].fGetterProc = SystemEventConfigurator_sysEventCA;
        prop[1].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[1].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_CA");

		prop[2].fPropName   = SLIM_T("SYS_EVENT_PARENTAL_RATING");
        prop[2].fGetterProc = SystemEventConfigurator_sysEventParentalRating;
        prop[2].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[2].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_PARENTAL_RATING");

		prop[3].fPropName   = SLIM_T("SYS_EVENT_BLOCKED_CHANNEL");
        prop[3].fGetterProc = SystemEventConfigurator_sysEventBlockedChanel;
        prop[3].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[3].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_BLOCKED_CHANNEL");

		prop[4].fPropName   = SLIM_T("SYS_EVENT_HDMI");
        prop[4].fGetterProc = SystemEventConfigurator_sysEventHDMIHotPlug;
        prop[4].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[4].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_HDMI_DVI_HOTPLUG");

		prop[5].fPropName   = SLIM_T("SYS_EVENT_SW_DOWNLOAD");
        prop[5].fGetterProc = SystemEventConfigurator_sysEventSoftwareDownloadConfirm;
        prop[5].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[5].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_USER_CONFIRM_DOWNLOAD");

		prop[6].fPropName   = SLIM_T("SYS_EVENT_STREAM_STATE");
        prop[6].fGetterProc = SystemEventConfigurator_sysEventStreamState;
        prop[6].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[6].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_STREAM_STATE");

		prop[7].fPropName   = SLIM_T("SYS_EVENT_RECORD");
        prop[7].fGetterProc = SystemEventConfigurator_sysEventRecord;
        prop[7].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[7].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_RECORD");

		prop[8].fPropName   = SLIM_T("SYS_EVENT_SERVICE_STATUS");
        prop[8].fGetterProc = SystemEventConfigurator_sysEventServices;
        prop[8].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[8].fUserData   = (slim_opaque)SLIM_T("SYS_EVENT_SERVICE_STATUS");

       	slim_memset(&object, 0, sizeof(object));

		object.fMethods    = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fProps	   = SLIM_ARRAYSIZE(prop);
        object.fPropList   = prop;
		object.fUserData   = (slim_opaque)SLIM_T("object userdata");
        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
	}
	else
	{
		err = NPERR_GENERIC_ERROR;
	}
	NF_EXIT_DBG(("SystemEventConfigurator_GetValue : err:%d Exit", err));

	return err;
}

/*******************************************************************************
*
*  Function Name 	: NDS_NF_RegisterSystemEventConfigurator
*  Description   	: Registers key list that application intended to listen.
*
*  Parameters    	: TNSPlugin *self
*
*  Returns       	: Bool.
*
******************************************************************************/

slim_bool NDS_NF_RegisterSystemEventConfigurator(TNSPlugin *self)
{
	slim_bool ret = slim_false;
	TNSPlugin_Class plugin_class;


	NF_ENTRY_DBG(("NDS_NF_RegisterSystemEventConfigurator : Enter"));

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	if(self != slim_nil)
	{
		plugin_class.fSize = sizeof(TNSPlugin_Class);
		plugin_class.fFlag = 0;
		plugin_class.fName = String_NewCS(SLIM_T("SystemEventConfigurator"));
		plugin_class.fDescription  = String_NewCS(SLIM_T("sets the event list"));
		plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-SystemEventConfigurator"));
		plugin_class.fSuffixes     = String_NewCS(SLIM_T("SystemEventConfigurator"));
		plugin_class.fFileOpenName = String_NewCS(SLIM_T("SystemEventConfigurator"));

		plugin_class.fClassInitProc    = SystemEventConfigurator_InitializeClass;
		plugin_class.fClassFinProc     = SystemEventConfigurator_FinalizeClass;
		plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
		plugin_class.fNPPFuncs.version = SYS_EVENT_CONFIGURATOR_PLUGIN_VERSION;

		plugin_class.fNPPFuncs.newp      = SystemEventConfigurator_New;
		plugin_class.fNPPFuncs.destroy   = SystemEventConfigurator_Destroy;
		plugin_class.fNPPFuncs.setwindow = SystemEventConfigurator_SetWindow;
		plugin_class.fNPPFuncs.newstream = slim_nil;

		plugin_class.fNPPFuncs.destroystream = slim_nil;
		plugin_class.fNPPFuncs.asfile        = slim_nil;
		plugin_class.fNPPFuncs.writeready    = slim_nil;

		plugin_class.fNPPFuncs.write    = slim_nil;
		plugin_class.fNPPFuncs.event    = SystemEventConfigurator_HandleEvent;
		plugin_class.fNPPFuncs.getvalue = SystemEventConfigurator_GetValue;


		if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
			&& plugin_class.fSuffixes && plugin_class.fFileOpenName)
		{
			if (TNSPlugin_RegisterClass(self, &plugin_class))
			{
				ret = slim_true;
			}
		}
	}
	NF_EXIT_DBG(("NDS_NF_RegisterSystemEventConfigurator : ret: %d Exit", ret));
	return ret;
}


STATUS SYSEVENT_SearchEventFromList(ULONG event)
{
   slim_int i = 0;
   STATUS ret  = STATUS_DEFER_DEFAULT;



   for(i = 0; i< f_sysEventListSize; i++ )
   {
		if( event == f_sysEventList[i])
		{
			ret = OK;
			break;
		}
   }

   return ret;
}


#endif /*ENABLE_DYNAMIC_SYS_EVENT_CONFIG*/
