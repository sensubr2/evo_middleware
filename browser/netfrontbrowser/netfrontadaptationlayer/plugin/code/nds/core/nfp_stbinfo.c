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
*  Task/Module Name    :  Netfront Plugin - stb info plugin
*  File Name           :  stbinfo.c
*  Author              :  manmohand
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

#include "nfengine_intf.h"
#include "nfengine_inc.h"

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

#include "nfplugin.h"
#include "netappdef.h"
#include "nfwavepeer.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"


#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif


#define STB_INFO_PLUGIN_VERSION             (0)
#define STB_INFO_PLUGIN_MAX_LANG_CHARS      (4)

/* STB ID is the combination of  manufacture id (2), model id(2),hw id(2),
   version no (3),serial no(8), two '/' */
#define STB_INFO_MAX_STB_ID_LENGTH          (32)


typedef enum _STB_INFO_PLUGIN_API
{
    STB_INFO_PLUGIN_API_GET_RES,
    STB_INFO_PLUGIN_API_IS_HD,
    STB_INFO_PLUGIN_API_GET_STB_IDENTITY,
    STB_INFO_PLUGIN_API_GET_STB_LANG,
    STB_INFO_PLUGIN_API_MAX

} STB_INFO_PLUGIN_API;

typedef enum nfp_display_resolution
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
} NFP_DISPLAY_RESOLUTION;


#define DISPLAY_RESOLUTIONS_TEXT {(UBYTE *)"RES_PASS_THROUGH",\
                                    (UBYTE *)"RES_640X480P",\
                                    (UBYTE *)"RES_720X480I",\
                                    (UBYTE *)"RES_720X480P",\
                                    (UBYTE *)"RES_720X576I",\
                                    (UBYTE *)"RES_720X576P",\
                                    (UBYTE *)"RES_1280X720P",\
                                    (UBYTE *)"RES_1920X1080I",\
                                    (UBYTE *)"RES_UNKNOWN",}

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static UBYTE* f_display_resolution_text[MAX_DISPLAY_RES] = DISPLAY_RESOLUTIONS_TEXT;

static STATUS GetPersistentStoreResolution(NFP_DISPLAY_RESOLUTION* display_resolution);

static STATUS GetStbIdentity(UBYTE *StbIdentity);

static slim_bool
StbInfo_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("StbInfo_InitializeClass : Enter"));

	NF_EXIT_DBG(("StbInfo_InitializeClass : Exit"));
	return slim_true;
}

static void
StbInfo_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("StbInfo_FinalizeClass : Enter"));

	NF_EXIT_DBG(("StbInfo_FinalizeClass : Exit"));
}

static NPError
StbInfo_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
	char* argv[], NPSavedData* saved)
{

	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("StbInfo_New : Enter"));

	NF_EXIT_DBG(("StbInfo_New : ret:%d exit", ret));
	return ret;
}

static NPError
StbInfo_Destroy(NPP instance, NPSavedData** save)
{
	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("StbInfo_Destroy : Enter"));

	NF_EXIT_DBG(("StbInfo_Destroy : ret: %d Exit",ret));
	return ret;
}

static NPError
StbInfo_SetWindow(NPP instance, NPWindow* window)
{
	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("StbInfo_SetWindow : Enter"));


	NF_EXIT_DBG(("StbInfo_SetWindow : ret:%d Exit",ret));

	return ret;
}

static int16
StbInfo_HandleEvent(NPP instance, void* event)
{
	NF_ENTRY_DBG(("StbInfo_HandleEvent : Enter"));

	NF_EXIT_DBG(("StbInfo_HandleEvent : Exit"));
	return slim_true;
}

static slim_int
StbInfo_getActiveResolution(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	NFP_DISPLAY_RESOLUTION display_resolution = RES_720X576P;

    NF_ENTRY_DBG(("StbInfo_getActiveResolution: Enter"));
	status = GetPersistentStoreResolution(&display_resolution);

	if(status == OK)
	{
		out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
		out_result->uString.fString = String_NewCS(SLIM_T(f_display_resolution_text[display_resolution]));
		NF_DBG(("StbInfo_getActiveResolution :display_resolution: %s", f_display_resolution_text[display_resolution]));
	}
    else
    {
        out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
		out_result->uString.fString = String_NewCS(SLIM_T(f_display_resolution_text[RES_UNKNOWN]));
        NF_DBG(("StbInfo_getActiveResolution : GetPersistentStoreResolution returned status: %d", status));
    }
	NF_EXIT_DBG(("StbInfo_getActiveResolution ret:%d status: %d : Exit", ret, status));
	return ret;
}

static slim_int
StbInfo_isHdBox(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	NFP_DISPLAY_RESOLUTION display_resolution = RES_720X576P;

	NF_ENTRY_DBG(("StbInfo_isHdBox : Enter"));

	status = GetPersistentStoreResolution(&display_resolution);

	if(status == OK)
	{
		out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;

		if((display_resolution == RES_1280X720P)||(display_resolution == RES_1920X1080I))
		{
		    out_result->uInt.fInt = 1;
		}
		else
		{
		    out_result->uInt.fInt = 0;
		}
		NF_DBG(("StbInfo_isHdBox :display_resolution : %d", display_resolution));
	}
	else
	{
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt = -1;
	    NF_DBG(("StbInfo_isHdBox : GetPersistentStoreResolution returned status: %d", status));
	}
	NF_EXIT_DBG(("StbInfo_isHdBox ret:%d status: %d : Exit", ret, status));
	return ret;
}


static slim_int
StbInfo_getStbIdentity(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	UBYTE stb_identity[STB_INFO_MAX_STB_ID_LENGTH]= {'\0'};

	NF_ENTRY_DBG(("StbInfo_getStbIdentity : Enter"));

	status = GetStbIdentity(stb_identity);
	if (OK == status)
	{
	    out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_result->uString.fString = String_NewCS(SLIM_C(stb_identity));
		NF_DBG(("StbInfo_getStbIdentity :Stb_identity: %s", stb_identity));
	}
	else
	{
	    out_result->uNull.fType = SLIM_NDC_VALUE_TYPE_NULL;
        NF_ERROR_DBG(("StbInfo_getStbIdentity :status: %x", status));
	}

	NF_EXIT_DBG (("StbInfo_getStbIdentity : Exit"));
	return ret;
}


static slim_int StbInfo_GetSTBLang(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret_status  = SLIM_E_OK;
    ISO639 iso639_language = {NF_ERROR_PAGE_DEFAULT_LANGUAGE};
    slim_char lang[STB_INFO_PLUGIN_MAX_LANG_CHARS] = {0};

    NF_ENTRY_DBG(("StbInfo_GetSTBLang"));

    if (out_result != slim_nil)
    {
        APPMGRGetISO639Language(&iso639_language);
        sprintf((char *)lang, "%c%c%c", iso639_language.lang[0], iso639_language.lang[1],
            iso639_language.lang[2]);

        out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_result->uString.fString = String_NewCS(SLIM_C(lang));
    }
    else
    {
        ret_status = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("StbInfo_GetSTBLang"));
    return ret_status;
}

static NPError
StbInfo_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError err = NPERR_NO_ERROR;
	TNDCObjectInfo object;
	TNDCMethodInfo method[STB_INFO_PLUGIN_API_MAX];
    slim_pix ndc = slim_pix_nil;

	NF_ENTRY_DBG(("StbInfo_GetValue : Enter"));

	if (variable == NPPVpluginNF3DirectConnect)
	{
		slim_memset(method, 0, sizeof(method));

		method[0].fMethodName = SLIM_T("getActiveResolution");
		method[0].fMethodProc = StbInfo_getActiveResolution;
		method[0].fUserData   = (slim_opaque)STB_INFO_PLUGIN_API_GET_RES;
#ifdef NDS_SLIM_CONFIG_LOOM
		method[0].fCallProcArray = f_ProcArray;
		method[0].fConstructProcArray = slim_nil;
#endif

		method[1].fMethodName = SLIM_T("isHdBox");
		method[1].fMethodProc = StbInfo_isHdBox;
		method[1].fUserData   = (slim_opaque)STB_INFO_PLUGIN_API_IS_HD;
#ifdef NDS_SLIM_CONFIG_LOOM
		method[1].fCallProcArray = f_ProcArray;
		method[1].fConstructProcArray = slim_nil;
#endif

		method[2].fMethodName = SLIM_T("getStbIdentity");
		method[2].fMethodProc = StbInfo_getStbIdentity;
		method[2].fUserData   = (slim_opaque)STB_INFO_PLUGIN_API_GET_STB_IDENTITY;
#ifdef NDS_SLIM_CONFIG_LOOM
		method[2].fCallProcArray = f_ProcArray;
		method[2].fConstructProcArray = slim_nil;
#endif

        method[3].fMethodName = SLIM_T("getStbLang");
        method[3].fMethodProc = StbInfo_GetSTBLang;
        method[3].fUserData   = (slim_opaque)STB_INFO_PLUGIN_API_GET_STB_LANG;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[3].fCallProcArray = f_ProcArray;
        method[3].fConstructProcArray = slim_nil;
#endif

		slim_memset(&object, 0, sizeof(object));

		object.fMethods    = SLIM_ARRAYSIZE(method);
		object.fMethodList = method;
		object.fUserData   = (slim_opaque)SLIM_T("object userdata");

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
	}
	else
	{
		err = NPERR_GENERIC_ERROR;
	}
	NF_EXIT_DBG(("StbInfo_GetValue : err:%d Exit",err));

	return err;
}

/*******************************************************************************
*
*  Function Name 	: NDS_NF_RegisterStbInfo
*  Description   	: Registers STB Info plugin with Netfront Engine.
*
*  Parameters    	: TNSPlugin *self
*
*  Returns       	: Bool.
*
******************************************************************************/
slim_bool NDS_NF_RegisterStbInfo(TNSPlugin *self)
{
	slim_bool ret = slim_false;
	TNSPlugin_Class plugin_class;


	NF_ENTRY_DBG(("NDS_NF_RegisterStbInfo : Enter"));

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	if(self != slim_nil)
	{
		plugin_class.fSize = sizeof(TNSPlugin_Class);
		plugin_class.fFlag = 0;
		plugin_class.fName = String_NewCS(SLIM_T(PLUGIN_NAME_STBINFO));
		plugin_class.fDescription  = String_NewCS(SLIM_T("Gets the STB Info"));
		plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_STBINFO));
		plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_STBINFO));
		plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_STBINFO));

		plugin_class.fClassInitProc    = StbInfo_InitializeClass;
		plugin_class.fClassFinProc     = StbInfo_FinalizeClass;
		plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
		plugin_class.fNPPFuncs.version = STB_INFO_PLUGIN_VERSION;

		plugin_class.fNPPFuncs.newp      = StbInfo_New;
		plugin_class.fNPPFuncs.destroy   = StbInfo_Destroy;
		plugin_class.fNPPFuncs.setwindow = StbInfo_SetWindow;
		plugin_class.fNPPFuncs.newstream = slim_nil;

		plugin_class.fNPPFuncs.destroystream = slim_nil;
		plugin_class.fNPPFuncs.asfile        = slim_nil;
		plugin_class.fNPPFuncs.writeready    = slim_nil;

		plugin_class.fNPPFuncs.write    = slim_nil;
		plugin_class.fNPPFuncs.event    = StbInfo_HandleEvent;
		plugin_class.fNPPFuncs.getvalue = StbInfo_GetValue;


		if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
			&& plugin_class.fSuffixes && plugin_class.fFileOpenName)
		{
			if (TNSPlugin_RegisterClass(self, &plugin_class))
			{
				ret = slim_true;
			}
		}
	}
	NF_EXIT_DBG(("NDS_NF_RegisterStbInfo : ret: %d Exit", ret));
	return ret;
}

static STATUS GetPersistentStoreResolution(NFP_DISPLAY_RESOLUTION* display_resolution)
{
    STATUS status   = ERROR;
    USHORT disp_res = 0;

    NF_ENTRY_DBG(("GetPersistentStoreResolution : Enter"));

    if(display_resolution != NULL)
    {
        status = APIDavinci_GetInputResolution(&disp_res);

        if(status == OK)
        {
            if(disp_res != RES_PASS_THROUGH)
            {
                *display_resolution = (NFP_DISPLAY_RESOLUTION)disp_res;
            }
            else
            {
                *display_resolution = RES_720X576P;
            }
        }
        else
        {
            *display_resolution = RES_UNKNOWN;
            NF_DBG(("GetPersistentStoreResolution :ENGAPIPersistentStoreGetEpgBuffer returned status: %d", status));
        }
    }
    else
    {
        status = ILLEGAL_PARAMETER;
    }
    NF_EXIT_DBG(("GetPersistentStoreResolution: status: %d : Exit", status));
    return status;
}

static STATUS GetStbIdentity(UBYTE *stb_identity)
{
    STATUS status = ERROR;
    DIAGNOSTICS_HARDWARE hardware_diagnostics = {0};
    ULONG version_id = 0;

    if (NULL != stb_identity)
    {
        status = ENGAPIDiagnosticsGetHardwareDiagnostics(&hardware_diagnostics);
        if (OK == status)
        {
            status = ENGAPIDiagnosticsGetOriginalReleaseNumber
                     (&version_id);
            if (OK == status)
            {
                APISprintf(0,stb_identity,(const UBYTE*)"%02X%02X%02X/%03X/%08X",
                        hardware_diagnostics.manufacturerID,
                        hardware_diagnostics.STBModel,
                        hardware_diagnostics.hardwareID,
                        version_id, hardware_diagnostics.serialNumber);
                NF_DBG(("GetStbIdentity:STB Identification No = %s",
                        stb_identity));
            }
            else
            {
                NF_ERROR_DBG(("GetStbIdentity:Error in getting version_id"));
            }
        }
        else
        {
            NF_ERROR_DBG(("GetStbIdentity:"
                            "ENGAPIDiagnosticsGetHardwareDiagnostics fail "));
        }
    }
    else
    {
        NF_ERROR_DBG(("GetStbIdentity:stb_identity is null"));
    }

    return status;
}

