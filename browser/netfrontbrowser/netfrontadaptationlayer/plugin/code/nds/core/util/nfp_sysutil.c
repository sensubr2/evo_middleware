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
*  Task/Module Name    :  Netfront Plugin - SystemUtil plugin
*  File Name           :  nfp_sysutil.c
*  Author              :  shivkumara
*
*  Description         : This Plugin exposes several system util related methods.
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
#include "device.h"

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
#include "hditype.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apirtc.h"

#include "hditype.h"
#include "apitype.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apicagen.h"
#include "api_cmm.h"
#include "device.h"
#include "apigui.h"
#include "apievent.h"
#include "apiplay.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidld.h"
#include "apicontext.h"
#include "appmgr.h"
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
#include "storage.h"
#include "dvbsim.h"
#include "stream.h"
#include "transportstream.h"
#include "networksearch.h"
#include "system.h"
#include "pinman.h"
#include "appams.h"

/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfplugin.h"
#include "netfrontconfig.h"
#include "netfunctdec.h"
#include "netfrontmemory.h"
#include "nfavcomp.h"

#include "netfrontdebug.h"

/**********************************Defines****************************************************/

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define SYS_UTIL_PLUGIN_VERSION             (0)
#define SYS_UTIL_AMS_DATA_MAX_LEN           (16)
#define SYS_UTIL_LOG_AMS_DATA_NUM_OF_ARG    (1)
#define SYS_UTIL_SET_VOLUME_NUMBER_OF_ARG   (1)

typedef enum _SYS_UTIL_METHOD
{
    SYS_UTIL_METHOD_SET_MUTE_STATUS,
    SYS_UTIL_METHOD_GET_MUTE_STATUS,
    SYS_UTIL_METHOD_SET_VOLUME_LEVEL,
    SYS_UTIL_METHOD_GET_VOLUME_LEVEL,
    SYS_UTIL_METHOD_LOG_AMS_DATA,
    SYS_UTIL_METHOD_GET_TICK_COUNT,
    SYS_UTIL_METHOD_ENABLE_FOCUS_RING,
    SYS_UTIL_METHOD_MAX

} SYS_UTIL_METHOD;

/*********************************static declarations******************************************/
static slim_bool SysUtil_InitializeClass(TNSPlugin *self, slim_pix class_pix,TNSPlugin_Class *class);

static void SysUtil_FinalizeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class);

static NPError SysUtil_GetValue( NPP instance,NPPVariable variable,void *ret_value);

static NPError SysUtil_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
               char* argv[], NPSavedData* saved);

static slim_int SysUtil_SetMuteStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);
static slim_int SysUtil_GetMuteStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);
static slim_int SysUtil_SetVolumeLevel(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);
static slim_int SysUtil_GetVolumeLevel(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int SysUtil_LogAMSData(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int SysUtil_GetTickCount(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int SysUtil_EnableFocusRing(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static NPError SysUtil_Destroy(NPP instance, NPSavedData** save);

static NPError SysUtil_SetWindow(NPP instance, NPWindow* window);

static int16 SysUtil_HandleEvent(NPP instance, void* event);

static NPP f_npp_instance = slim_nil;

static NF_PLUGIN_METH_FORMAT f_SysUtil_meth[] =
    {
     {(const BYTE *)"setMute",        SYS_UTIL_METHOD_SET_MUTE_STATUS,          SysUtil_SetMuteStatus},
     {(const BYTE *)"getMuteStatus",  SYS_UTIL_METHOD_GET_MUTE_STATUS,          SysUtil_GetMuteStatus},
     {(const BYTE *)"setVolumeLevel", SYS_UTIL_METHOD_SET_VOLUME_LEVEL,         SysUtil_SetVolumeLevel},
     {(const BYTE *)"getVolumeLevel", SYS_UTIL_METHOD_GET_VOLUME_LEVEL,         SysUtil_GetVolumeLevel},
     {(const BYTE *)"logAMSData",     SYS_UTIL_METHOD_LOG_AMS_DATA,             SysUtil_LogAMSData},     
     {(const BYTE *)"getTickCount",     SYS_UTIL_METHOD_GET_TICK_COUNT,             SysUtil_GetTickCount},
     {(const BYTE *)"enableFocusRing",     SYS_UTIL_METHOD_ENABLE_FOCUS_RING,             SysUtil_EnableFocusRing}
    };

/*****************************************************************************
* Function Name :   SysUtil_InitializeClass
* Description   :   initialize the plugin
* Parameters    :
* Changes       :
* Returns       :   slim_true : if init is succesful
*                   slim_false: if init fails
*****************************************************************************/
static slim_bool SysUtil_InitializeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class)
{
   NF_ENTRY_DBG(("SysUtil_InitializeClass"));

   NF_EXIT_DBG(("SysUtil_InitializeClass"));
   return slim_true;
}

/*****************************************************************************
* Function Name :   SysUtil_FinalizeClass
* Description   :   finalize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :
*****************************************************************************/
static void SysUtil_FinalizeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("SysUtil_FinalizeClass"));

    NF_EXIT_DBG(("SysUtil_FinalizeClass"));
}

/*****************************************************************************
* Function Name :   SysUtil_New
* Description   :   This method is called when html page creates the SysUtil plugin object
* Parameters    :   NPMIMEType  pluginType : mime type
*                   NPP         instance   : instance of plugin
*                   uint16      mode       : mode of plugin
*                   int16       argc       : number of attributes in object tag
*                   char        *argn[]    : attribute name
*                   char        *argv[]    : value of attributes
*                   NPSavedData *saved     : inforamtion needs to save
* Changes       :
* Returns       :   NPError: Error value suggest failure in creation of object
*                            while NPERR_NO_ERROR suggest object created successfully
*****************************************************************************/
static NPError
SysUtil_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
             char* argv[], NPSavedData* saved)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;

    NF_ENTRY_DBG(("SysUtil_New"));

    if (f_npp_instance == slim_nil)
    {
        f_npp_instance = instance;
        ret = NPERR_NO_ERROR;
        NF_DBG(("SysUtil_New :Instance created"));
    }
    else
    {
        NF_ERROR_DBG(("SysUtil_New :Instance not created"));
    }

    NF_EXIT_DBG(("SysUtil_New"));
    return ret;
}

/*****************************************************************************
* Function Name :   SysUtil_Destroy
* Description   :   This method is called when SysUtil plugin is removed
* Parameters    :   NPP         instance : instance of plugin
*                   NPSavedData **save   : saved data to plug-in, need to remove
* Changes       :
* Returns       :   NPError: Error value suggest failure in freeing the object
*                            while NPERR_NO_ERROR suggest object freed successfully
*****************************************************************************/
static NPError
SysUtil_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("SysUtil_Destroy"));

    f_npp_instance = slim_nil;
    NF_DBG(("SysUtil_Destroy: f_npp_instance is destroyed"));

    NF_EXIT_DBG(("SysUtil_Destroy"));
    return ret;
}

/*****************************************************************************
* Function Name :   SysUtil_SetWindow
* Description   :   This method set the location of plugin in html page,
                    currently it is not used
* Parameters    :   NPP      instance : instance of plugin
*                   NPWindow *window  : Window information
* Changes       :
* Returns       :   NPError: Error value suggest failure
*                            while NPERR_NO_ERROR suggest success
*****************************************************************************/
static NPError
SysUtil_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("SysUtil_SetWindow"));

    NF_EXIT_DBG(("SysUtil_SetWindow"));

    return ret;
}

/*****************************************************************************
* Function Name :   SysUtil_HandleEvent
* Description   :   Receive event that need to handle by adaptation layer, currently
                    no events are handled.
* Parameters    :   NPP  instance : instance of plugin
*                   void *event   : event
* Changes       :
* Returns       :   slim_true : if succesfully handle the event
*                   slim_false: if unable to handle
*****************************************************************************/
static int16
SysUtil_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("SysUtil_HandleEvent"));

    NF_EXIT_DBG(("SysUtil_HandleEvent"));
    return slim_true;
}

/*****************************************************************************
* Function Name :   SysUtil_SetMuteStatus
* Description   :   Method for setting the Audio mute state(TRUE/FALSE) and
*                   restore flag.
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
SysUtil_SetMuteStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status         = ERROR;
    BOOLEAN muted         = FALSE;
    BOOLEAN reset_on_exit = FALSE;
    slim_int ret          = SLIM_E_OK;

    NF_ENTRY_DBG(("SysUtil_SetMuteStatus"));

    if((in_argc == 1) && (in_argv[0] != NULL))
    {
        APIStrCmp((UBYTE*)"true", in_argv[0], &muted);
        status = OK;
    }
    else if((in_argc == 2) && (in_argv[0] != NULL) && (in_argv[1] != NULL))
    {
        APIStrCmp((UBYTE*)"true", in_argv[0], &muted);
        APIStrCmp((UBYTE*)"true", in_argv[1], &reset_on_exit);
        status = OK;
    }
    else
    {
        NF_ERROR_DBG(("SysUtil_SetMuteStatus:invalid number of in_argc[%d]", in_argc));
    }
    if(status == OK)
    {
        status = ENGAPISystemSetMuteState(muted, reset_on_exit);
    }
    
    NF_EXIT_DBG(("SysUtil_SetMuteStatus"));
    return ret;
}

/*****************************************************************************
* Function Name :   SysUtil_GetMuteState
* Description   :   Method for getting the Audio mute state(TRUE/FALSE) and
*                   restore flag.
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
SysUtil_GetMuteStatus(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status         = ERROR;
    BOOLEAN is_mute       = FALSE;
    slim_int ret          = SLIM_E_OK;

    NF_ENTRY_DBG(("SysUtil_GetMuteStatus"));

    status = (slim_int)ENGAPISystemGetMuteState(&is_mute);

    NF_DBG(("SysUtil_GetMuteStatus: ENGAPISystemGetMuteState is_mute[%d] status[%d]", is_mute, status));

    if (OK == status)
    {
        out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_result->uBool.fBool = is_mute;
    }
    else
    {
        out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_result->uBool.fBool = slim_false;
    }

    NF_EXIT_DBG(("SysUtil_GetMuteStatus"));
    
    return ret;
}

/*****************************************************************************
* Function Name :   SysUtil_SetVolumeLevel
* Description   :   Method for setting the Audio volume level
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
SysUtil_SetVolumeLevel(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS  status          = ERROR;
    USHORT  vol_value       = 0;
    slim_int ret            = SLIM_E_OK;
   
    NF_ENTRY_DBG(("SysUtil_SetVolumeLevel"));
    
    if ((SYS_UTIL_SET_VOLUME_NUMBER_OF_ARG == in_argc) && (NULL != in_argv[0]))
    {
        vol_value = (USHORT) slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);

        NF_PARAM_DBG(("SysUtil_SetVolumeLevel: instance[%p] vol_value[%d]", instance, vol_value));

        status = ENGAPIStorageSetAudioVolume(vol_value, FALSE);

        NF_DBG(("SysUtil_SetVolumeLevel:ENGAPIStorageSetAudioVolume status[%d]", status));
    }
    
    NF_EXIT_DBG(("SysUtil_SetVolumeLevel"));
    
    return ret;
}

/*****************************************************************************
* Function Name :   SysUtil_GetVolumeLevel
* Description   :   Method for getting the Audio volume level
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
SysUtil_GetVolumeLevel(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    USHORT  volume_level    = 0;
    STATUS  status          = ERROR;
    slim_int ret            = SLIM_E_OK;

    NF_ENTRY_DBG(("SysUtil_GetVolumeLevel"));

    status = ENGAPIStorageGetAudioVolume(&volume_level);
    
    NF_DBG(("SysUtil_GetVolumeLevel: ENGAPIStorageGetAudioVolume volume_level[%d] status[%d]", volume_level, status));

    if (OK == status)
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = (slim_int) volume_level;
    }
    else
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt  = 0;
    }

    NF_EXIT_DBG(("SysUtil_GetVolumeLevel"));

    return ret;
}

/*****************************************************************************
* Function Name :   SysUtil_LogAMSData
* Description   :   Method for logging AMS Data
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
*                       slim_true  - success in logging AMS Data
*                       slim_false - failure in logging AMS Data
*                       undefined  - if ams data is more than 16 bytes or
*                                    invalid argument
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully log the AMS Data
*****************************************************************************/
static slim_int SysUtil_LogAMSData(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS      status          = ERROR;
    slim_int    ret_status      = SLIM_E_OK;
    USHORT      ams_data_length = 0;
    UBYTE       ams_data[SYS_UTIL_AMS_DATA_MAX_LEN + 1] = {0};

    NF_ENTRY_DBG(("SysUtil_LogAMSData"));

    if((SYS_UTIL_LOG_AMS_DATA_NUM_OF_ARG == in_argc) && (NULL != in_argv[0]))
    {
        /* APIStrLen return the length of the string includine null character */
        status = APIStrLen((const UBYTE*)in_argv[0], &ams_data_length);

        if((OK == status) && ((ams_data_length - 1) > 0) &&
           (SYS_UTIL_AMS_DATA_MAX_LEN >= (ams_data_length - 1)))
        {
            status = APIStrnCpy(ams_data, (const UBYTE*)in_argv[0], ams_data_length);

            if(OK == status)
            {
                NF_DBG (("SysUtil_LogAMSData: AMS Log entered = %s", ams_data));

                status = APPAMS_SignalPrivateData(ams_data, (ams_data_length - 1));

                if(OK == status)
                {
                    NF_DBG(("SysUtil_LogAMSData: APPAMS_SignalPrivateData Sucsess"));
                    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                    out_result->uBool.fBool = slim_true;
                }
                else
                {
                    NF_ERROR_DBG(("SysUtil_LogAMSData: APPAMS_SignalPrivateData Failure"));
                    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                    out_result->uBool.fBool = slim_false;
                }
            }
            else
            {
                NF_ERROR_DBG(("SysUtil_LogAMSData: APIStrnCpy() Failure"));
                out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                out_result->uBool.fBool = slim_false;
            }
        }
        else
        {
            NF_ERROR_DBG(("SysUtil_LogAMSData: error in string length"));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("SysUtil_LogAMSData: Invalid argument"));
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
    }

    NF_EXIT_DBG(("SysUtil_LogAMSData"));
    return ret_status;
}

static slim_int SysUtil_GetTickCount(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret_status      = SLIM_E_OK;
    ULONG      curr_ticks = 0;

    NF_ENTRY_DBG(("SysUtil_GetTickCount"));

    out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    if (in_argc == 0)
    {
        APIGetOSTime(&curr_ticks);
        out_result->uInt.fInt = curr_ticks; 
        NF_DBG(("SysUtil_GetTickCount: curr_ticks[%ld]", curr_ticks));
    }
    else
    {
        out_result->uInt.fInt = -1; 
        NF_ERROR_DBG(("SysUtil_GetTickCount: Invalid argument"));
    }
        
    NF_EXIT_DBG(("SysUtil_GetTickCount"));
    return ret_status;
}

static slim_int SysUtil_EnableFocusRing(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret_status      = SLIM_E_OK;
    BOOLEAN is_same = FALSE;
    
    NF_ENTRY_DBG(("SysUtil_EnableFocusRing"));

    if ((in_argc == 1) && (in_argv[0] != NULL))
    {
        APIStrCmp((UBYTE*)"true", in_argv[0], &is_same);
        if (is_same == TRUE)
        {
            NETFRONTCONFIG_EnableOutlineFocus(TRUE);
            NF_DBG(("SysUtil_EnableFocusRing: enable the focus ring"));
        }
        else
        {
            APIStrCmp((UBYTE*)"false", in_argv[0], &is_same);
            if (is_same == TRUE)
            {
                NETFRONTCONFIG_EnableOutlineFocus(FALSE);
                NF_DBG(("SysUtil_EnableFocusRing: disable the focus ring"));
            }
            else
            {
                NF_ERROR_DBG(("SysUtil_EnableFocusRing: Invalid argument"));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("SysUtil_EnableFocusRing: Invalid argument"));
    }

    NF_EXIT_DBG(("SysUtil_EnableFocusRing"));
    return ret_status;
}

/*****************************************************************************
* Function Name :   SysUtil_GetValue
* Description   :   This method used to register Audio plugin-object with netfront
* Parameters    :   NPP         instance   : instance of plugin
*                   NPPVariable variable   : plugin variable
*                   void        *ret_value : return value
* Changes       :
* Returns       :   NPError: Error value suggest failure
*                            while NPERR_NO_ERROR suggest success
*****************************************************************************/
static NPError SysUtil_GetValue( NPP instance, NPPVariable variable, void *ret_value)
{
    TNDCMethodInfo method[SYS_UTIL_METHOD_MAX];
    TNDCObjectInfo object;
    NPError        nfp_error = NPERR_NO_ERROR;
    slim_int       meth_index = 0;
    slim_int       meth_size = 0;
    slim_pix ndc = slim_pix_nil;

    NF_ENTRY_DBG(("SysUtil_GetValue"));
    NF_PARAM_DBG(("SysUtil_GetValue: instance[%p] variable[%d] ret_value[%p]",
                   instance, variable, ret_value));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        slim_memset(method, 0, sizeof(method));
        slim_memset(&object, 0, sizeof(object));

        meth_size = sizeof(f_SysUtil_meth)/sizeof(NF_PLUGIN_METH_FORMAT);

        for (meth_index = 0; (meth_index < meth_size) && (meth_index < SYS_UTIL_METHOD_MAX); meth_index++)
        {
            method[meth_index].fMethodName = SLIM_T(f_SysUtil_meth[meth_index].meth_name);
            method[meth_index].fMethodProc = f_SysUtil_meth[meth_index].fptr;
            method[meth_index].fUserData   = (slim_opaque)f_SysUtil_meth[meth_index].meth_id;
        }

        object.fMethodList = method;
        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fUserData   = (slim_opaque)SLIM_T("0");

        nfp_error = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        nfp_error = NPERR_GENERIC_ERROR;
    }

    NF_DBG(("SysUtil_GetValue : err:%d Exit", nfp_error));
    NF_EXIT_DBG(("SysUtil_GetValue"));
    return nfp_error;
}

/*****************************************************************************
* Function Name :   NDS_NF_RegisterSysUtil
* Description   :   Register the SysUtil plugin to netfront engine
* Parameters    :   TNSPlugin *self
* Changes       :
* Returns       :   slim_true : plug-in registeration is succesful
*                   slim_false: unable to register plug-in
*****************************************************************************/
slim_bool NDS_NF_RegisterSysUtil(TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;
    slim_bool       nfp_status   = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterSysUtil"));
    NF_PARAM_DBG(("NDS_NF_RegisterSysUtil: self[%p]", self));


    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (slim_nil != self)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;

        plugin_class.fName         = String_NewCS(SLIM_T("SysUtil"));
        plugin_class.fDescription  = String_NewCS(SLIM_T("handles system util related methods"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("Application/NDS-JS-EXT-SysUtil"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("SysUtil"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("SysUtil"));

        plugin_class.fClassInitProc      = SysUtil_InitializeClass;
        plugin_class.fClassFinProc       = SysUtil_FinalizeClass;

        plugin_class.fNPPFuncs.version   = SYS_UTIL_PLUGIN_VERSION;
        plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);

        plugin_class.fNPPFuncs.newp      = SysUtil_New;
        plugin_class.fNPPFuncs.destroy   = SysUtil_Destroy;

        plugin_class.fNPPFuncs.getvalue  = SysUtil_GetValue;
        plugin_class.fNPPFuncs.event     = SysUtil_HandleEvent;
        plugin_class.fNPPFuncs.setwindow = SysUtil_SetWindow;

        plugin_class.fNPPFuncs.newstream     = slim_nil;
        plugin_class.fNPPFuncs.destroystream = slim_nil;

        plugin_class.fNPPFuncs.asfile     = slim_nil;
        plugin_class.fNPPFuncs.write      = slim_nil;
        plugin_class.fNPPFuncs.writeready = slim_nil;

        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                nfp_status = slim_true;
            }
            else
            {
                NF_ERROR_DBG(("NDS_NF_RegisterSysUtil: TNSPlugin_RegisterClass failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterSysUtil: NULL value passed to plugin_class member(s)"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterSysUtil: self is NULL"));
    }

    NF_DBG(("NDS_NF_RegisterSysUtil: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterSysUtil"));
    return(nfp_status);
}

