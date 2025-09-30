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
*  Task/Module Name    :  Netfront Plugin - CableVOD plugin
*  File Name           :  nfp_cablevod.c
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

#include "type.h"
#include "apitype.h"
#include "apiplay.h"
#include "appvod.h"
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

/* AppEngine */
#include "appbase.h"

#ifdef FEATURE_OPTIMIZED_SERVICE_LIST
#include "memcfg.h"
#include "transportstream.h"
#include "storage.h"
#endif

#include "dvbsim.h"
#ifdef NFP_SERVICE_GROUP_ACQUISITION_ASYNC
#include "stream.h"
#endif

#include "xtv1_037.h"
#include "apirtc.h"
#include "apioig.h"
#include "apievent.h"
#include "apierror.h"

#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "netappdef.h"
#include "nfplugin.h"
#include "nfwavepeer.h"
#include "netfrontpanel.h"
#include "nfmem.h"
#include "netfrontdebug.h"

#ifdef ENABLE_PLUGIN_CABLE_VOD
#define CABLE_VOD_PLUGIN_VERSION 						(1)
#define CABLE_VOD_PLUGIN_MAX_API_NO 					(1)
#define CABLE_VOD_PLUGIN_PROPERTY_NO                    (1)
#define GROUP_ID_SOURCE_ACQ_VODBARKER_TS				(0)
#define ON_GROUP_ID_ACQUIRE                             ("onGroupIdAcquire")

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static NPP f_NPPInstance = NULL;
static TNDCEventListener f_onGroupIdAcquire = {0};

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

/*****************************************************************************
*
* Function Name :   CableVOD_InitializeClass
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
CableVOD_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("CableVOD_InitializeClass : Enter"));

	NF_EXIT_DBG(("CableVOD_InitializeClass : Exit"));
	return slim_true;
}

/*****************************************************************************
*
* Function Name :   CableVOD_FinalizeClass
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
CableVOD_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("CableVOD_FinalizeClass : Enter"));

	NF_EXIT_DBG(("CableVOD_FinalizeClass : Exit"));
}

/*****************************************************************************
*
* Function Name :   CableVOD_New
* Description   :   This method is called when html page creates the CableVOD plugin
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
CableVOD_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
            char* argv[], NPSavedData* saved)
{
	NPError ret = NPERR_NO_ERROR;
	USHORT  strLength = 0;
	STATUS status = 0;

	NF_ENTRY_DBG(("CableVOD_New : Enter"));

	f_NPPInstance = instance;

#ifdef SLIM_CONFIG_DOM
	status = APIStrLen((const UBYTE*)ON_GROUP_ID_ACQUIRE, &strLength);
	if(status == OK)
	{
		TNDCEventListener_Initialize(&f_onGroupIdAcquire, argc, argn, argv,
											SLIM_T(ON_GROUP_ID_ACQUIRE), strLength-1);
	}

#endif

	NF_EXIT_DBG(("CableVOD_New : ret: %d Exit",ret));

	return ret;
}

/*****************************************************************************
*
* Function Name :   CableVOD_Destroy
* Description   :   This method is called when CableVOD plugin removed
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
CableVOD_Destroy(NPP instance, NPSavedData** save)
{
	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("CableVOD_Destroy : Enter"));

    f_NPPInstance = NULL;
#ifdef SLIM_CONFIG_DOM
	TNDCEventListener_Finalize(&f_onGroupIdAcquire);
#endif
	NF_EXIT_DBG(("CableVOD_Destroy : ret: %d Exit",ret));

	return ret;
}

/*****************************************************************************
*
* Function Name :   CableVOD_SetWindow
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
CableVOD_SetWindow(NPP instance, NPWindow* window)
{
	NPError ret = NPERR_INVALID_INSTANCE_ERROR;

	NF_ENTRY_DBG(("CableVOD_SetWindow : Enter"));

	NF_EXIT_DBG(("CableVOD_SetWindow : ret: %d Exit",ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   CableVOD_HandleEvent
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
CableVOD_HandleEvent(NPP instance, void* event)
{
	slim_bool ret = slim_true;

	NF_ENTRY_DBG(("CableVOD_HandleEvent : Enter"));

	NF_EXIT_DBG(("CableVOD_HandleEvent : ret: %d Exit",ret));

	return ret;
}

/*****************************************************************************
*
* Function Name :   CableVOD_getServiceGroupID
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- url : IP address of host to be pinged
*                   		in- timeout:  time after which ping must be retried .
				in- max_retries:  tries after which ping must give up pinging .
				out handle: unique id for the ping query.
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if ping request is successfully posted and unique handle is received
*                       SLIM_E_GENERIC: if ping request failed
*
*****************************************************************************/
static slim_int CableVOD_getServiceGroupID(NPP instance, TNDCObjectInfo *in_obj,
	TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_GENERIC;
	GROUP_ID_REF *service_group_ref = NULL;
	ULONG group_id = 0;
	GROUP_ID_ACQ_SOURCE acq_source;
	BOOLEAN forced_acquire = FALSE;

	NF_ENTRY_DBG(("CableVOD_getServiceGroupID : Enter"));

    acq_source = atoi((char*)in_argv[0]);
	service_group_ref = (GROUP_ID_REF*)NetfrontMemory_Malloc(sizeof(GROUP_ID_REF));
	if(service_group_ref != NULL)
	{
        #ifdef NFP_SERVICE_GROUP_ACQUISITION_ASYNC
		    ENGAPIStreamStopDecoder();
        #endif

        status = APIStrCmp((const UBYTE*)"true", in_argv[1], &forced_acquire);

        NF_DBG(("CableVOD_getServiceGroupID : acq_source: %d forced_acquire: %d", acq_source, forced_acquire));

        if(status == OK)
        {
		status = ENGAPIGetVODGroupIDInfo(acq_source, forced_acquire, service_group_ref);

		if(status == OK)
		{
            NF_DBG(("CableVOD_getServiceGroupID: Group ID %d, Service ID %d TS ID %d Network ID %d",
                                    service_group_ref->group_id,
                                    service_group_ref->linkage_service.service_id,
                                    service_group_ref->linkage_service.transport_stream_id,
                                    service_group_ref->linkage_service.original_network_id));

			status = ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID(*service_group_ref, &group_id);
			if(status == OK)
			{
                NF_DBG(("CableVOD_getServiceGroupID : group_id: %d", group_id));
				out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
				out_result->uInt.fInt = group_id;
				ret = SLIM_E_OK;
			}
			else
			{
				NF_DBG(("CableVOD_getServiceGroupID : status of ENGAPIDvbSimGetVODServiceGroupIDFromVODBarkerTSID is 0x%x", status));
    				out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    				out_result->uInt.fInt = 0;
    				ret = SLIM_E_OK;
			}
		}
		else
		{
			NF_DBG(("CableVOD_getServiceGroupID : status of ENGAPIGetVODGroupIDInfo is 0x%x", status));
    			out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    			out_result->uInt.fInt = -1;
    			ret = SLIM_E_OK;
    		}
    	}
    	else
    	{
            NF_DBG(("CableVOD_getServiceGroupID : status of APIStrCmp is 0x%x", status));
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = 0;
            ret = SLIM_E_OK;
		}
		NetfrontMemory_Free(service_group_ref);
	}
	else
	{
        NF_DBG(("CableVOD_getServiceGroupID : NO MEM"));
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
		out_result->uInt.fInt = 0;
		ret = SLIM_E_NOMEM;
	}
	NF_EXIT_DBG(("CableVOD_getServiceGroupID : ret: %d Exit", ret));
	return ret;
}

static slim_int
CableVOD_GroupIdSourceBarkerTS(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{

    NF_ENTRY_DBG(("CableVOD_GroupIdSourceBarkerTS : Enter"));

    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = GROUP_ID_SOURCE_ACQ_VODBARKER_TS;

    NF_EXIT_DBG(("CableVOD_GroupIdSourceBarkerTS : Exit"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   CableVOD_GetValue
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
CableVOD_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError err = NPERR_NO_ERROR;
	TNDCObjectInfo object;
	TNDCMethodInfo method[CABLE_VOD_PLUGIN_MAX_API_NO];
	TNDCPropInfo prop[CABLE_VOD_PLUGIN_PROPERTY_NO];
    slim_pix ndc = slim_pix_nil;

	NF_ENTRY_DBG(("CableVOD_GetValue : Enter"));

	if (variable == NPPVpluginNF3DirectConnect)
	{
		slim_memset(method, 0, sizeof(method));

		method[0].fMethodName = SLIM_T("getServiceGroupID");
		method[0].fMethodProc = CableVOD_getServiceGroupID;
		method[0].fUserData   = (slim_opaque)SLIM_T("new getServiceGroupID");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[0].fCallProcArray = f_ProcArray;
		method[0].fConstructProcArray = slim_nil;
#endif

		slim_memset(prop, 0, sizeof(prop));

		prop[0].fPropName   = SLIM_T("GROUP_ID_SOURCE_ACQ_VODBARKER_TS");
		prop[0].fGetterProc = CableVOD_GroupIdSourceBarkerTS;
		prop[0].fSetterProc = NFPLUGIN_DummySetterProperty;
		prop[0].fUserData   = (slim_opaque)SLIM_T("prop GROUP_ID_SOURCE_ACQ_VODBARKER_TS");


		slim_memset(&object, 0, sizeof(object));

		object.fMethods    = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fUserData   = (slim_opaque)SLIM_T("object userdata");

		object.fProps      = SLIM_ARRAYSIZE(prop);
		object.fPropList   = prop;

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
	}
	else
	{
		err = NPERR_GENERIC_ERROR;
	}

	NF_EXIT_DBG(("CableVOD_GetValue : err: %d Exit",err));
	return err;
}

/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterCableVOD
* Description   :   Register the CableVOD plugin to netfront engine
* Parameters    :   in- TNSPlugin
* Changes       :
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterCableVOD(TNSPlugin *self)
{

	slim_bool ret = slim_false;
	TNSPlugin_Class plugin_class;

	NF_ENTRY_DBG(("NDS_NF_RegisterCableVOD : Enter"));

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	if(self != slim_nil)
	{
		plugin_class.fSize = sizeof(TNSPlugin_Class);
		plugin_class.fFlag = 0;
		plugin_class.fName = String_NewCS(SLIM_T("CableVOD"));

		plugin_class.fDescription  = String_NewCS(SLIM_T("it allows to set IP configuration"));
		plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-CableVOD"));
		plugin_class.fSuffixes     = String_NewCS(SLIM_T("CableVOD"));
		plugin_class.fFileOpenName = String_NewCS(SLIM_T("CableVOD"));

		plugin_class.fClassInitProc    = CableVOD_InitializeClass;
		plugin_class.fClassFinProc     = CableVOD_FinalizeClass;
		plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
		plugin_class.fNPPFuncs.version = CABLE_VOD_PLUGIN_VERSION;

		plugin_class.fNPPFuncs.newp      = CableVOD_New;
		plugin_class.fNPPFuncs.destroy   = CableVOD_Destroy;
		plugin_class.fNPPFuncs.setwindow = CableVOD_SetWindow;
		plugin_class.fNPPFuncs.newstream = slim_nil;

		plugin_class.fNPPFuncs.destroystream = slim_nil;
		plugin_class.fNPPFuncs.asfile        = slim_nil;
		plugin_class.fNPPFuncs.writeready    = slim_nil;

		plugin_class.fNPPFuncs.write    = slim_nil;
		plugin_class.fNPPFuncs.event    = CableVOD_HandleEvent;
		plugin_class.fNPPFuncs.getvalue = CableVOD_GetValue;


		if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
		&& plugin_class.fSuffixes && plugin_class.fFileOpenName)
		{
			if (TNSPlugin_RegisterClass(self, &plugin_class))
			{
				ret = slim_true;
			}
		}
	}

	NF_EXIT_DBG(("NDS_NF_RegisterCableVOD : ret: %d Exit",ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   CableVODEventHandler
* Description   :   Notifies the occurance of the event from Core
*                   to listener registered by java script application
* Parameters    :   event : EV_VOD_NODE_GROUP_ID_ACQ_STATUS
*                           EV_VOD_NODE_GROUP_ID_REF_ACQ_STATUS
*                   payload: Payload Data from Core
* Changes       :
* Returns       :   STATUS
*
*****************************************************************************/
#ifdef NFP_SERVICE_GROUP_ACQUISITION_ASYNC
STATUS CableVODEventHandler (_in_ ULONG event, _in_ void *payload)
{
	STATUS  status = STATUS_DEFER_DEFAULT;
	slim_bool ret = slim_true;

	NF_ENTRY_DBG(("CableVODEventHandler: Enter"));

	/*NF_DBG(("CableVODEventHandler: SrvID-- %d service_group_id = 0x%x ",payload->group_id_ref.linkage_service.service_id));
	NF_DBG(("CableVODEventHandler: transport_stream_id-- %d ",payload->group_id_ref.linkage_service.transport_stream_id));
	NF_DBG(("CableVODEventHandler: original_network_id-- %d ",payload->group_id_ref.linkage_service.original_network_id));*/

	if (f_NPPInstance!= NULL)
	{
		#ifdef SLIM_CONFIG_DOM
			ret = APA_DispatchEvent(f_NPPInstance, &f_onGroupIdAcquire, NULL, 0);
			NF_DBG(("CableVODEventHandler : ret: %d", ret));
			status = OK;
		#endif
	}

	NF_EXIT_DBG(("CableVODEventHandler status: %d: Exit", status));
    return status;
}
#endif

#endif /* ENABLE_PLUGIN_CABLE_VOD */
