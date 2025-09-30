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
*  Task/Module Name    :  Netfront Plugin
*  File Name           :  nfp_pinmanager.c
*  Author              :  saravananr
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
#include "netfrontconfig.h"


#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PINMANAGER_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define PIN_MANAGER_PLUGIN_VERSION              (0)

/* Pin Manager Verification return values to application */
#define PIN_MAN_VERIFY_RESULT_VALID         (1)
#define PIN_MAN_VERIFY_RESULT_WRONG         (0)
#define PIN_MAN_VERIFY_RESULT_LOCKED        (-1)
#define PIN_MAN_VERIFY_RESULT_WRONG_TYPE    (-2)
#define PIN_MAN_VERIFY_RESULT_ERROR         (-3)

#define PIN_MAN_GET_GENERAL_SUCCESS         (0)
#define PIN_MAN_GET_GENERAL_ERROR           (-1)

typedef enum _PIN_MAN_METHOD
{
    PIN_MAN_METHOD_VERIFY,
    PIN_MAN_METHOD_IS_LOCKED,
    PIN_MAN_METHOD_TRIES_LEFT,
    PIN_MAN_METHOD_TIME_LEFT,
    PIN_MAN_METHOD_SET_ENABLE,
    PIN_MAN_METHOD_GET_ENABLE,
    PIN_MAN_METHOD_MAX

} PIN_MAN_METHOD;



static slim_bool PinManager_InitializeClass(TNSPlugin *self,
    slim_pix in_class_pix, TNSPlugin_Class *in_class);
static void PinManager_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class);
static NPError PinManager_New(NPMIMEType pluginType, NPP instance, uint16 mode,
    int16 argc, char* argn[], char* argv[], NPSavedData* saved);
static NPError PinManager_Destroy(NPP instance, NPSavedData** save);
static NPError PinManager_SetWindow(NPP instance, NPWindow* window);
static int16 PinManager_HandleEvent(NPP instance, void* event);
static NPError PinManager_GetValue(NPP instance, NPPVariable variable, void *ret_value);
static slim_int PinManager_Verify(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);
static slim_int PinManager_IsLocked(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);
static slim_int PinManager_GetTriesLeft(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);
static slim_int PinManager_GetTimeLeft(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);
static slim_int PinManager_SetPinEnable(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);
static slim_int PinManager_GetPinEnable(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result);
static void ConvertPinStatus(STATUS status, TNDCValue *out_result);
static GENERIC_PIN_TYPE GetPinType(LONG project_pin_index);


static NPP f_npp_instance = slim_nil;
static GENERIC_PIN_TYPE *f_pin_type = NULL;
static USHORT f_pin_count = 0;

#ifdef NDS_SLIM_CONFIG_LOOM
static SII_ROM jsbFNativeFunctionProc f_proc_array[] = {
    jsbFBindObject_DOMMethodCommon_PrepareFrameData,
    DOMUtil_ToStringProgressive0,
    DOMUtil_ToStringProgressive1,
    DOMUtil_ToStringProgressive2,
    jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static NF_PLUGIN_METH_FORMAT f_pin_man_meth[] =
{
    {(const BYTE *)"verify",         PIN_MAN_METHOD_VERIFY,            PinManager_Verify},
    {(const BYTE *)"isLocked",       PIN_MAN_METHOD_IS_LOCKED,         PinManager_IsLocked},
    {(const BYTE *)"getTriesLeft",   PIN_MAN_METHOD_TRIES_LEFT,        PinManager_GetTriesLeft},
    {(const BYTE *)"getTimeLeft",    PIN_MAN_METHOD_TIME_LEFT,         PinManager_GetTimeLeft},
    {(const BYTE *)"setPinEnable",   PIN_MAN_METHOD_SET_ENABLE,        PinManager_SetPinEnable},
    {(const BYTE *)"getPinEnable",   PIN_MAN_METHOD_GET_ENABLE,        PinManager_GetPinEnable}
};


/*******************************************************************************
*
*  Function Name 	: NDS_NF_RegisterPinManager
*  Description   	: Registers STB Info plugin with Netfront Engine.
*
*  Parameters    	: TNSPlugin *self
*
*  Returns       	: Bool.
*
******************************************************************************/
slim_bool NDS_NF_RegisterPinManager(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterPinManager : Enter"));

    NFCFG_GetPinList(&f_pin_type, &f_pin_count);

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("PinManager"));
        plugin_class.fDescription  = String_NewCS(SLIM_T("Gets, sets & validates the Pin Info"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-PinManager"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("PinManager"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("PinManager"));

        plugin_class.fClassInitProc    = PinManager_InitializeClass;
        plugin_class.fClassFinProc     = PinManager_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = PIN_MANAGER_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = PinManager_New;
        plugin_class.fNPPFuncs.destroy   = PinManager_Destroy;
        plugin_class.fNPPFuncs.setwindow = PinManager_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = PinManager_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = PinManager_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
             && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }

    NF_EXIT_DBG(("NDS_NF_RegisterPinManager"));
    return ret;
}


/******************************************************************************/
/*                        STATIC METHODS                                      */
/******************************************************************************/
static slim_bool PinManager_InitializeClass(TNSPlugin *self,
    slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("PinManager_InitializeClass"));
    NF_EXIT_DBG(("PinManager_InitializeClass"));
    return slim_true;
}

static void PinManager_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix,
    TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("PinManager_FinalizeClass"));
    NF_EXIT_DBG(("PinManager_FinalizeClass"));
}

static NPError PinManager_New(NPMIMEType pluginType, NPP instance, uint16 mode,
    int16 argc, char* argn[], char* argv[], NPSavedData* saved)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;

    NF_ENTRY_DBG(("PinManager_New"));

    if (f_npp_instance == slim_nil)
    {
        f_npp_instance = instance;
        ret = NPERR_NO_ERROR;
    }

    NF_EXIT_DBG(("PinManager_New"));
    return ret;
}

static NPError PinManager_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("PinManager_Destroy"));

    f_npp_instance = slim_nil;

    NF_EXIT_DBG(("PinManager_Destroy"));
    return ret;
}

static NPError PinManager_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;
    return ret;
}

static int16 PinManager_HandleEvent(NPP instance, void* event)
{
    return slim_true;
}

static GENERIC_PIN_TYPE GetPinType(LONG project_pin_index)
{
    GENERIC_PIN_TYPE pin_type = GENERIC_PIN_TYPE_MAX;

    /* Returns the pin type understood by the plug-in if the given pin
       type is supported as per project configuration, else returns MAX */

    if ((project_pin_index > 0) &&
        (project_pin_index <= f_pin_count) &&
        (f_pin_type != NULL))
    {
        /* Input is always array index + 1 */
        pin_type = f_pin_type[project_pin_index - 1];
    }

    return pin_type;
}

static slim_int PinManager_Verify(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS status = ERROR;
    UBYTE* pin = NULL;
    GENERIC_PIN_TYPE pin_type = 0;
    LONG project_pin_index = 0;
    USHORT pin_length    = 0;

    NF_ENTRY_DBG(("PinManager_Verify"));

    if (out_result != NULL)
    {
        if ((in_argc == 2) && (in_argv[0] != NULL) && (in_argv[1] != NULL))
        {
            pin = in_argv[0];
            project_pin_index = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]),
                slim_nil, slim_nil);
            APIStrLen(pin, &pin_length);
            pin_length--; /* Reduce the NULL character count */
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = PIN_MAN_VERIFY_RESULT_ERROR;

            pin_type = GetPinType(project_pin_index);

            if (pin_type < GENERIC_PIN_TYPE_MAX)
            {
                status = ENGAPIPinManVerify(pin_type, pin, pin_length, TRUE);
                ConvertPinStatus(status, out_result);
            }
            else
            {
                NF_ERROR_DBG(("PinManager_Verify: Pin Type [%d] not valid", pin_type));
                out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                out_result->uInt.fInt = PIN_MAN_VERIFY_RESULT_WRONG_TYPE;
            }
        }
        else
        {
            NF_ERROR_DBG(("PinManager_Verify: Invalid Parameters - in_argc[%d]", in_argc));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("PinManager_Verify: Invalid Parameter, out_result is NULL "));
    }
    NF_EXIT_DBG(("PinManager_Verify"));
    return SLIM_E_OK;
}

static slim_int PinManager_IsLocked(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS status = ERROR;
    LONG project_pin_index = 0;
    GENERIC_PIN_TYPE pin_type = 0;
    BOOLEAN is_locked = FALSE;

    NF_ENTRY_DBG(("PinManager_IsLocked"));

    /* If there is error then return the value as pin is not locked and allow
       the application to verify the pin to get the actual status */
    if (out_result != NULL)
    {
        if ((in_argc == 1) && (in_argv[0] != NULL))
        {
            project_pin_index = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]),
                slim_nil, slim_nil);

            pin_type = GetPinType(project_pin_index);
            if (pin_type < GENERIC_PIN_TYPE_MAX)
            {
                status = ENGAPIPinManIsLocked(pin_type, &is_locked);
            }
            if ((status == OK) && (is_locked == TRUE))
            {
                out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                out_result->uBool.fBool = slim_true;
            }
            else
            {
                out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                out_result->uBool.fBool = slim_false;
            }
        }
        else
        {
            NF_ERROR_DBG(("PinManager_IsLocked: Invalid Parameters - in_argc[%d]", in_argc));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("PinManager_IsLocked: Invalid Parameter, out_result is NULL "));
    }
    NF_EXIT_DBG(("PinManager_IsLocked"));
    return SLIM_E_OK;
}

static slim_int PinManager_GetTriesLeft(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS status = ERROR;
    LONG project_pin_index = 0;
    GENERIC_PIN_TYPE pin_type = 0;
    UBYTE tries = 0;

    NF_ENTRY_DBG(("PinManager_GetTriesLeft"));

    /* If there is error then return the value as pin is not locked and allow
       the application to verify the pin to get the actual status */
    if (out_result != NULL)
    {
        if ((in_argc == 1) && (in_argv[0] != NULL))
        {
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = PIN_MAN_GET_GENERAL_ERROR;

            project_pin_index = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]),
                slim_nil, slim_nil);

            pin_type = GetPinType(project_pin_index);

            if (pin_type < GENERIC_PIN_TYPE_MAX)
            {
                status = ENGAPIPinManGetTriesLeft(pin_type, &tries);
                if (status == OK)
                {
                    out_result->uInt.fInt = tries;
                }
                else
                {
                    NF_ERROR_DBG(("PinManager_GetTriesLeft: status[0x%x]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("PinManager_GetTriesLeft: Invalid Pin Type [%d] ", pin_type));
            }
        }
        else
        {
            NF_ERROR_DBG(("PinManager_GetTriesLeft: Invalid Parameters - in_argc[%d]", in_argc));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("PinManager_GetTriesLeft: Invalid Parameter, out_result is NULL "));
    }
    NF_EXIT_DBG(("PinManager_GetTriesLeft"));
    return SLIM_E_OK;
}

static slim_int PinManager_GetTimeLeft(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS status = ERROR;
    LONG project_pin_index = 0;
    GENERIC_PIN_TYPE pin_type = 0;
    UBYTE time_in_mins = 0;

    NF_ENTRY_DBG(("PinManager_GetTimeLeft"));

    /* If there is error then return the value as pin is not locked and allow
       the application to verify the pin to get the actual status */
    if (out_result != NULL)
    {
        if ((in_argc == 1) && (in_argv[0] != NULL))
        {
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = PIN_MAN_GET_GENERAL_ERROR;

            project_pin_index = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]),
                slim_nil, slim_nil);
            pin_type = GetPinType(project_pin_index);
            if (pin_type < GENERIC_PIN_TYPE_MAX)
            {
                status = ENGAPIPinManGetTimeLeft(pin_type, &time_in_mins);
                if (status == OK)
                {
                    out_result->uInt.fInt = time_in_mins;
                }
                else
                {
                    NF_ERROR_DBG(("PinManager_GetTimeLeft: status[0x%x]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("PinManager_GetTimeLeft: Invalid Pin Type [%d] ", pin_type));
            }
        }
        else
        {
            NF_ERROR_DBG(("PinManager_GetTimeLeft: Invalid Parameters - in_argc[%d]", in_argc));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("PinManager_GetTimeLeft: Invalid Parameter, out_result is NULL "));
    }
    NF_EXIT_DBG(("PinManager_GetTimeLeft"));
    return SLIM_E_OK;
}

static slim_int PinManager_SetPinEnable(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS status = ERROR;
    UBYTE* pin = NULL;
    GENERIC_PIN_TYPE pin_type = 0;
    LONG project_pin_index = 0;
    USHORT pin_length    = 0;
    BOOLEAN password_status = FALSE;

    NF_ENTRY_DBG(("PinManager_SetPinEnable"));
    if (out_result != NULL)
    {
        if ((in_argc == 3) && (in_argv[0]!= NULL) && (in_argv[1]!= NULL) &&
            (in_argv[2]!= NULL))
        {
            out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_result->uInt.fInt = PIN_MAN_GET_GENERAL_ERROR;
            pin = in_argv[0];
            project_pin_index = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]),
                slim_nil, slim_nil);
            APIStrLen(pin, &pin_length);
            pin_length--;
            pin_type = GetPinType(project_pin_index);
            NF_DBG(("PinManager_SetPinEnable : pin[%s] pin_type[%d] pin_length[%d]",
                pin, pin_type, pin_length));

            if (pin_type < GENERIC_PIN_TYPE_MAX)
            {
                status = ENGAPIPinManVerify(pin_type, pin, pin_length, FALSE);
                if(status == OK)
                {
                    APIStrCmp((UBYTE*)"true", in_argv[2], &password_status);
                    status = ENGAPIPinManSetPinEnable(pin_type, password_status);
                    if (status == OK)
                    {
                        out_result->uInt.fInt = PIN_MAN_GET_GENERAL_SUCCESS;
                    }
                    else
                    {
                        NF_ERROR_DBG(("PinManager_SetPinEnable: status[0x%x]", status));
                    }
                }
                else
                {
                    NF_ERROR_DBG(("PinManager_SetPinEnable: status[0x%x]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("PinManager_SetPinEnable: Invalid Pin Type [%d] ", pin_type));
            }
        }
        else
        {
            NF_ERROR_DBG(("PinManager_SetPinEnable: Invalid Parameters - in_argc[%d]", in_argc));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("PinManager_SetPinEnable: Invalid Parameter, out_result is NULL "));
    }
    NF_EXIT_DBG(("PinManager_SetPinEnable"));
    return SLIM_E_OK;
}

static slim_int PinManager_GetPinEnable(NPP instance, TNDCObjectInfo *in_obj,
    TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv,
    TNDCValue *out_result)
{
    STATUS status = ERROR;
    UBYTE* pin = NULL;
    GENERIC_PIN_TYPE pin_type = 0;
    LONG project_pin_index = 0;
    USHORT pin_length    = 0;
    BOOLEAN password_status = FALSE;

    NF_ENTRY_DBG(("PinManager_GetPinEnable"));

    if (out_result != NULL)
    {
        if ((in_argc == 1) && (in_argv[0]!= NULL))
        {
            out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
            out_result->uBool.fBool = slim_true;

            pin = in_argv[0];
            project_pin_index = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]),
                slim_nil, slim_nil);
            APIStrLen(pin, &pin_length);
            pin_length--;

            pin_type = GetPinType(project_pin_index);

            if (pin_type < GENERIC_PIN_TYPE_MAX)
            {
                status = ENGAPIPinManIsPinEnabled(pin_type, &password_status);
                if (status == OK)
                {
                    if (password_status == FALSE)
                    {
                        out_result->uBool.fBool = slim_false;
                    }
                }
                else
                {
                    NF_ERROR_DBG(("PinManager_SetPinEnable: status[0x%x]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("PinManager_GetPinEnable: Invalid Pin Type [%d] ", pin_type));
            }
        }
        else
        {
            NF_ERROR_DBG(("PinManager_GetPinEnable: Invalid Parameters - in_argc[%d]", in_argc));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("PinManager_GetPinEnable: Invalid Parameter, out_result is NULL "));
    }
    NF_EXIT_DBG(("PinManager_GetPinEnable"));
    return SLIM_E_OK;
}


static NPError PinManager_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
    TNDCObjectInfo object;
    TNDCMethodInfo method[PIN_MAN_METHOD_MAX];
    slim_int meth_index = 0;
    slim_int meth_size = 0;
    slim_pix ndc = slim_pix_nil;

    NF_ENTRY_DBG(("PinManager_GetValue"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));

        meth_size = sizeof(f_pin_man_meth)/sizeof(NF_PLUGIN_METH_FORMAT);

        for (meth_index = 0; (meth_index < meth_size) && (meth_index < PIN_MAN_METHOD_MAX); meth_index++)
        {
            method[meth_index].fMethodName = SLIM_T(f_pin_man_meth[meth_index].meth_name);
            method[meth_index].fMethodProc = f_pin_man_meth[meth_index].fptr;
            method[meth_index].fUserData   = (slim_opaque)f_pin_man_meth[meth_index].meth_id;
#ifdef NDS_SLIM_CONFIG_LOOM
            method[meth_index].fCallProcArray = f_proc_array;
            method[meth_index].fConstructProcArray = slim_nil;
#endif /* NDS_SLIM_CONFIG_LOOM */
        }

        slim_memset(&object, 0, sizeof(object));

        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fUserData   = 0;

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        err = NPERR_GENERIC_ERROR;
    }
    NF_EXIT_DBG(("PinManager_GetValue"));

    return err;
}

static void ConvertPinStatus(STATUS status, TNDCValue *out_result)
{
    out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;

    switch (status)
    {
        case OK:
        {
            NF_DBG(("ConvertPinStatus: Valid Status"));
            out_result->uInt.fInt = PIN_MAN_VERIFY_RESULT_VALID;
            break;
        }

        case PINMAN_STATUS_WRONG_PIN:
        {
            NF_DBG(("ConvertPinStatus: Wrong Pin"));
            out_result->uInt.fInt = PIN_MAN_VERIFY_RESULT_WRONG;
            break;
        }

        case PINMAN_STATUS_PIN_LOCKED:
        {
            NF_DBG(("ConvertPinStatus: Wrong Pin - Pin is locked"));
            out_result->uInt.fInt = PIN_MAN_VERIFY_RESULT_LOCKED;
            break;
        }

        case PINMAN_STATUS_INVALID_PIN_TYPE:
        {
            NF_DBG(("ConvertPinStatus: Invalid Pin Type"));
            out_result->uInt.fInt = PIN_MAN_VERIFY_RESULT_WRONG_TYPE;
            break;
        }

        default:
        {
            NF_ERROR_DBG(("ConvertPinStatus: Error Occured - Status [0x%x]",
                status));
            out_result->uInt.fInt = PIN_MAN_VERIFY_RESULT_ERROR;
            break;
        }
    }
}


