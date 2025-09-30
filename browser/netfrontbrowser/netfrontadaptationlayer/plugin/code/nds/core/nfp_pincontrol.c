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
*  File Name           :  nfp_pincontrol.c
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
#include "hditype.h"

/* NetFront Engine specific headers */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* XTV specific headers */
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "memcfg.h"
#include "pinman.h"

/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfplugin.h"

#include "netfrontdebug.h"

#ifdef ENABLE_PLUGIN_PIN_CONTROL

#define PIN_CONTROL_PLUGIN_VERSION              (0)
#define PIN_CONTROL_PLUGIN_MAX_API_NO           (5)
#define PIN_CONTROL_MIN_RETRIES                 (0)
#define PIN_CONTROL_MAX_RETRIES                 (3)
#define PIN_CONTROL_MIN_BLOCK_TIME              (0)
#define PIN_CONTROL_MAX_BLOCK_TIME              (10)

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif
                    
typedef enum nfp_pin_type
{
    NFP_PIN_TYPE_CARD  = 1,
    NFP_PIN_TYPE_ADULT = 2,
    NFP_PIN_TYPE_MAX = 3
} NFP_PIN_TYPE;


#ifdef NDS_SLIM_CONFIG_LOOM
static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static NPP f_NPPInstance = NULL;
static GENERIC_PIN_TYPE GetGenericPinType(NFP_PIN_TYPE pin_type);

/*****************************************************************************
*
* Function Name :   PinControl_InitializeClass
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
PinControl_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("PinControl_InitializeClass : Enter"));

	NF_EXIT_DBG(("PinControl_InitializeClass : Exit"));
	return slim_true;
}

/*****************************************************************************
*
* Function Name :   PinControl_FinalizeClass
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
PinControl_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
	NF_ENTRY_DBG(("PinControl_FinalizeClass : Enter"));

	NF_EXIT_DBG(("PinControl_FinalizeClass : Exit"));
}

/*****************************************************************************
*
* Function Name :   PinControl_New
* Description   :   This method is called when html page creates the PinControl plugin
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
PinControl_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
	char* argv[], NPSavedData* saved)
{

	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("PinControl_New : Enter"));

	f_NPPInstance = instance;

	NF_EXIT_DBG(("PinControl_New : ret:%d exit", ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_Destroy
* Description   :   This method is called when PinControl plugin removed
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
PinControl_Destroy(NPP instance, NPSavedData** save)
{
	NPError ret = NPERR_NO_ERROR;
	
	NF_ENTRY_DBG(("PinControl_Destroy : Enter"));

	f_NPPInstance = NULL;

	NF_EXIT_DBG(("PinControl_Destroy : ret: %d Exit",ret));
	return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_SetWindow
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
PinControl_SetWindow(NPP instance, NPWindow* window)
{
	NPError ret = NPERR_NO_ERROR;

	NF_ENTRY_DBG(("PinControl_SetWindow : Enter"));


	NF_EXIT_DBG(("PinControl_SetWindow : ret:%d Exit",ret));

	return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_HandleEvent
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
PinControl_HandleEvent(NPP instance, void* event)
{
	NF_ENTRY_DBG(("PinControl_HandleEvent : Enter"));

	NF_EXIT_DBG(("PinControl_HandleEvent : Exit"));
	return slim_true;
}


static void ConvertPinControlStatus(STATUS status, TNDCValue *out_result)
{
    out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;

    if (status == OK)
    {
        NF_DBG(("ConvertPinControlStatus: Valid Passoword"));
        out_result->uInt.fInt = 1;
    }
    else if (status == PINMAN_STATUS_WRONG_PIN)
    {
        NF_ERROR_DBG(("ConvertPinControlStatus: Wrong Pin"));
        out_result->uInt.fInt = 0;
    }
    else if (status == PINMAN_STATUS_PIN_LOCKED)
    {
        NF_ERROR_DBG(("ConvertPinControlStatus: Wrong Pin - Pin is locked"));
        out_result->uInt.fInt = -1;
    }
    else if (status == PINMAN_STATUS_INVALID_PIN_TYPE)
    {
        NF_ERROR_DBG(("ConvertPinControlStatus: Invalid Pin Type "));
        out_result->uInt.fInt = -1;
    }
    else
    {
        NF_ERROR_DBG(("ConvertPinControlStatus: Error Occured - Status [0x%x]",
            status));
        out_result->uInt.fInt = -1;
    }
}


static GENERIC_PIN_TYPE GetGenericPinType(NFP_PIN_TYPE pin_type)
{
    GENERIC_PIN_TYPE generic_pin_type = GENERIC_PIN_TYPE_CARD;

    switch (pin_type)
    {
        case NFP_PIN_TYPE_CARD:
            generic_pin_type = GENERIC_PIN_TYPE_CARD;
            break;
        case NFP_PIN_TYPE_ADULT:
            generic_pin_type = GENERIC_PIN_TYPE_AUTO;
            break;
        default:
            break;
    }

    return generic_pin_type;
}

/*****************************************************************************
*
* Function Name :   PinControl_enterPin
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- in_argv[0] : 4 digit user pin
*                   in- in_argv[1]:  pin type (Card or Adult).
*                   out- *out_result: 0: Wrong Pin
*                                     1: Correct Pin
*                                     -1: Entry locked due to 3 wrong entries
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : 
*
*****************************************************************************/
static slim_int
PinControl_enterPin(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, 
                        slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	UBYTE* pin = NULL;
	NFP_PIN_TYPE pin_type = 0;
	USHORT pin_length    = 0;
    GENERIC_PIN_TYPE generic_pin_type = GENERIC_PIN_TYPE_CARD;

    NF_ENTRY_DBG(("PinControl_enterPin"));
    
    if((in_argv[0]!= NULL) && (in_argv[1]!= NULL))
    {
        pin = in_argv[0];
        pin_type = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil);

        status = APIStrLen(pin, &pin_length);
        pin_length--;

        NF_DBG(("PinControl_enterPin : pin %s, pin_type %d, pin_length %d",
                                                pin, pin_type, pin_length));

        generic_pin_type = GetGenericPinType(pin_type);
        status = ENGAPIPinManVerify(generic_pin_type, pin, pin_length, TRUE);
        ConvertPinControlStatus(status, out_result);
    }
    else
    {
        NF_DBG(("PinControl_enterPin : ILLEGAL_PARAMETER"));
    }
	
    NF_EXIT_DBG(("PinControl_enterPin"));
	return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_getRetriesLeft
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- in_argv[0]:  pin type (Card or Adult).
*                   out- *out_result: No of retries left: 
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : 
*
*****************************************************************************/
static slim_int
PinControl_getRetriesLeft(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, 
                        slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	NFP_PIN_TYPE pin_type = 0;
    GENERIC_PIN_TYPE generic_pin_type = GENERIC_PIN_TYPE_CARD;
    UBYTE tries_left = 0;

    NF_ENTRY_DBG(("PinControl_getRetriesLeft"));

	if(in_argv[0]!= NULL)
	{
	    pin_type = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
	    NF_DBG(("PinControl_getRetriesLeft : pin_type %d", pin_type));

        generic_pin_type = GetGenericPinType(pin_type);
        status = ENGAPIPinManGetTriesLeft(generic_pin_type, &tries_left);
        if (status == OK)
        {
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = tries_left;
        }
        else
        {
            ConvertPinControlStatus(status, out_result);
        }
    }
    else
    {
        NF_DBG(("PinControl_getRetriesLeft : ILLEGAL_PARAMETER"));
    }

    NF_EXIT_DBG(("PinControl_getRetriesLeft"));
	return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_getTimeLeft
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- in_argv[0]:  pin type (Card or Adult).
*                   out- *out_result: Time left: 
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if succesfully handle the event
*
*****************************************************************************/
static slim_int
PinControl_getTimeLeft(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, 
                        slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
	STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
	NFP_PIN_TYPE pin_type = 0;
    GENERIC_PIN_TYPE generic_pin_type = GENERIC_PIN_TYPE_CARD;
    UBYTE time_left = 0;

    NF_ENTRY_DBG(("PinControl_getTimeLeft"));

	if(in_argv[0]!= NULL)
	{
	    pin_type = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
	    NF_DBG(("PinControl_getTimeLeft : pin_type %d", pin_type));

        generic_pin_type = GetGenericPinType(pin_type);
        status = ENGAPIPinManGetTimeLeft(generic_pin_type, &time_left);
        if (status == OK)
        {
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = time_left;
        }
        else
        {
            ConvertPinControlStatus(status, out_result);
        }
    }
    else
    {
        NF_DBG(("PinControl_getTimeLeft : ILLEGAL_PARAMETER"));
    }

    NF_EXIT_DBG(("PinControl_getTimeLeft"));
	return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_getShouldCheckPin
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   out- *out_result: True/False:
*                   
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if succesfully handle the event
*
*****************************************************************************/
static slim_int
PinControl_getShouldCheckPin(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, 
                        slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
    BOOLEAN state = FALSE;

    NF_ENTRY_DBG(("PinControl_getShouldCheckPin"));

    status = ENGAPIPinManIsPinEnabled(GENERIC_PIN_TYPE_CARD, &state);
    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
    NF_DBG(("PinControl_getShouldCheckPin: status[%d] state[%d]", status, state));
    if ((status == OK) && (state == TRUE))
    {
        out_result->uBool.fBool = slim_true;
    }
    else
    {
        out_result->uBool.fBool = slim_false;
    }

    NF_EXIT_DBG(("PinControl_getShouldCheckPin"));
    return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_setShouldCheckPin
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- in_argv[0]:  true/false
*                   
*
* Changes       :
* Returns       :   init16 :
*                       SLIM_E_OK : if succesfully handle the event
*
*****************************************************************************/
static slim_int
PinControl_setShouldCheckPin(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, 
                        slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
	slim_int ret  = SLIM_E_OK;
    BOOLEAN state = FALSE;

    NF_ENTRY_DBG(("PinControl_setShouldCheckPin"));

    if (in_argv[0] != NULL)
    {
        status = APIStrCmp((UBYTE*)"true", in_argv[0], &state);

        NF_DBG(("PinControl_setShouldCheckPin :  state %d in_argv[0] %s",
                                        state, (UBYTE*)in_argv[0]));
        if (status == OK)
        {
            ENGAPIPinManSetPinEnable(GENERIC_PIN_TYPE_CARD, state);
    	}	
	}
	else
	{
	    NF_DBG(("PinControl_setShouldCheckPin : in_argv[0] is NULL"));
	}

    NF_EXIT_DBG(("PinControl_setShouldCheckPin"));
	return ret;
}

/*****************************************************************************
*
* Function Name :   PinControl_GetValue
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
PinControl_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
	NPError err = NPERR_NO_ERROR;
	TNDCObjectInfo object;
	TNDCMethodInfo method[PIN_CONTROL_PLUGIN_MAX_API_NO];
    slim_pix ndc = slim_pix_nil;
    
	NF_ENTRY_DBG(("PinControl_GetValue : Enter"));

	if (variable == NPPVpluginNF3DirectConnect)
	{
		slim_memset(method, 0, sizeof(method));
		
		method[0].fMethodName = SLIM_T("enterPin");
		method[0].fMethodProc = PinControl_enterPin;
		method[0].fUserData   = (slim_opaque)SLIM_T("new enterPin");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[0].fCallProcArray = f_ProcArray;
		method[0].fConstructProcArray = slim_nil;
#endif

        method[1].fMethodName = SLIM_T("getRetriesLeft");
		method[1].fMethodProc = PinControl_getRetriesLeft;
		method[1].fUserData   = (slim_opaque)SLIM_T("new getRetriesLeft");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[1].fCallProcArray = f_ProcArray;
		method[1].fConstructProcArray = slim_nil;
#endif

		method[2].fMethodName = SLIM_T("getTimeLeft");
		method[2].fMethodProc = PinControl_getTimeLeft;
		method[2].fUserData   = (slim_opaque)SLIM_T("new getTimeLeft");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[2].fCallProcArray = f_ProcArray;
		method[2].fConstructProcArray = slim_nil;
#endif

        method[3].fMethodName = SLIM_T("getShouldCheckPin");
		method[3].fMethodProc = PinControl_getShouldCheckPin;
		method[3].fUserData   = (slim_opaque)SLIM_T("new getShouldCheckPin");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[3].fCallProcArray = f_ProcArray;
		method[3].fConstructProcArray = slim_nil;
#endif

        method[4].fMethodName = SLIM_T("setShouldCheckPin");
		method[4].fMethodProc = PinControl_setShouldCheckPin;
		method[4].fUserData   = (slim_opaque)SLIM_T("new setShouldCheckPin");
#ifdef NDS_SLIM_CONFIG_LOOM
		method[4].fCallProcArray = f_ProcArray;
		method[4].fConstructProcArray = slim_nil;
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
	NF_EXIT_DBG(("PinControl_GetValue : err:%d Exit", err));

	return err;
}

/*******************************************************************************
*
*  Function Name 	: NDS_NF_RegisterPinControl
*  Description   	: Registers STB Info plugin with Netfront Engine.
*
*  Parameters    	: TNSPlugin *self
*
*  Returns       	: Bool.
*
******************************************************************************/
slim_bool NDS_NF_RegisterPinControl(TNSPlugin *self)
{
	slim_bool ret = slim_false;
	TNSPlugin_Class plugin_class;


	NF_ENTRY_DBG(("NDS_NF_RegisterPinControl : Enter"));

	slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
	if(self != slim_nil)
	{
		plugin_class.fSize = sizeof(TNSPlugin_Class);
		plugin_class.fFlag = 0;
		plugin_class.fName = String_NewCS(SLIM_T("PinControl"));
		plugin_class.fDescription  = String_NewCS(SLIM_T("Gets, sets & validates the Pin Info"));
		plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-PinControl"));
		plugin_class.fSuffixes     = String_NewCS(SLIM_T("PinControl"));
		plugin_class.fFileOpenName = String_NewCS(SLIM_T("PinControl"));

		plugin_class.fClassInitProc    = PinControl_InitializeClass;
		plugin_class.fClassFinProc     = PinControl_FinalizeClass;
		plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
		plugin_class.fNPPFuncs.version = PIN_CONTROL_PLUGIN_VERSION;

		plugin_class.fNPPFuncs.newp      = PinControl_New;
		plugin_class.fNPPFuncs.destroy   = PinControl_Destroy;
		plugin_class.fNPPFuncs.setwindow = PinControl_SetWindow;
		plugin_class.fNPPFuncs.newstream = slim_nil;

		plugin_class.fNPPFuncs.destroystream = slim_nil;
		plugin_class.fNPPFuncs.asfile        = slim_nil;
		plugin_class.fNPPFuncs.writeready    = slim_nil;

		plugin_class.fNPPFuncs.write    = slim_nil;
		plugin_class.fNPPFuncs.event    = PinControl_HandleEvent;
		plugin_class.fNPPFuncs.getvalue = PinControl_GetValue;


		if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
			&& plugin_class.fSuffixes && plugin_class.fFileOpenName)
		{
			if (TNSPlugin_RegisterClass(self, &plugin_class))
			{
				ret = slim_true;
			}
		}
	}
	NF_EXIT_DBG(("NDS_NF_RegisterPinControl : ret: %d Exit", ret));
	return ret;
}

#endif /* ENABLE_PLUGIN_PIN_CONTROL */

