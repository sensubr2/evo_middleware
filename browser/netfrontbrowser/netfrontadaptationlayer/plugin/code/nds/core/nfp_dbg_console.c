/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NetFront Browser
*  Task/Module Name    :  Debug condole plugin
*  File Name           :  Nfp_dbg_console.c
*  Author              :  Praveen KP
*  Originated          :  
*
*  Description         :  provides an interface to support Debug for  
*                         NetFront application
*
*
******************************************************************************/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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
#include "apirtc.h"
#include "apigui.h"
#include "api_dvci.h"
#include "davinciapi.h"
#include "apiofs.h"
#include "nfengine_intf.h"
#include "nfengine_inc.h"

#include "nfplugin.h"

#include "netappdef.h"
#include "netfunctdec.h"
#include "nfwavepeer.h"
#include "netfrontdebug.h"
#include "netfrontpanel.h"

#ifdef NF_DEBUG
   #define NF_DBG(x) NF_CONSOLE_DBG(x)
#else
   #define NF_DBG(x)
#endif

enum NF_ENABLE_LOG
{
    INVALID_LOG_LEVEL,
    ENABLE_FATAL_ERROR_LOG,
    ENABLE_ERROR_LOG,
    ENABLE_INFO_LOG,
    ENABLE_EXIT_LOG,
    ENABLE_ENTRY_LOG
};

#define DEBUG_ENABLE_MAX_METHODS (2)
#define DEBUG_CONSOLE_PLUGIN_VERSION (1)

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
	jsbFBindObject_DOMMethodCommon_PrepareFrameData,
	DOMUtil_ToStringProgressive0,
	DOMUtil_ToStringProgressive1,
	jsbFBindObject_DOMMethodCommon_Call,
};
#endif

static UBYTE f_log_level = ENABLE_ERROR_LOG;
static UBYTE f_nf_app_comp_id = 0;

/*****************************************************************************
*
* Function Name :   DebugConsole_InitializeClass
* Description   :   initialize the plugin
* Parameters    :   in - *self :
*                   in - in_class_pix :
*                   in - *in_class:
* 
* Returns       :   slim_bool
*                    slim_true 
*
*****************************************************************************/
static slim_bool
DebugConsole_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("DebugConsole_InitializeClass"));
    NF_EXIT_DBG(("DebugConsole_InitializeClass"));
    return slim_true;
}

/*****************************************************************************
*
* Function Name :   DebugConsole_FinalizeClass
* Description   :   finalize the plugin
* Parameters    :   in- *self :
*                   in- in_class_pix :
*                   in- *in_class:
*
*****************************************************************************/
static void
DebugConsole_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("DebugConsole_FinalizeClass"));
    NF_EXIT_DBG(("DebugConsole_FinalizeClass"));
}

/*****************************************************************************
*
* Function Name :   DebugConsole_New
* Description   :   This method is called when html page creates the Debug Console plugin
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
DebugConsole_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],char* argv[], NPSavedData* saved)
{
    NF_ENTRY_DBG(("DebugConsole_New"));      

    if(f_nf_app_comp_id == 0)
    {
        APPDebugRegisterCompXDebug("NFAP", &f_nf_app_comp_id);
    }
    NF_DBG(("DebugConsole_New : COMP_ID[%d]", f_nf_app_comp_id));

    NF_EXIT_DBG(("DebugConsole_New"));
    return NPERR_NO_ERROR;
}

/*****************************************************************************
*
* Function Name :   DebugConsole_Destroy
* Description   :   This method is called when Service Selection plugin removed
* Parameters    :   in- instance : instance of plugin
*                   in- **save:  saved data to plug-in, need to remove.
*
* Returns       :   NPError : Error value suggest failure in freeing the object
*                             while NPERR_NO_ERROR suggest object freed successfully
*
*
*****************************************************************************/
static NPError
DebugConsole_Destroy(NPP instance, NPSavedData** save)
{     
    NF_ENTRY_DBG(("DebugConsole_Destroy"));  
    NF_EXIT_DBG(("DebugConsole_Destroy"));
    return NPERR_NO_ERROR;
}

/*****************************************************************************
*
* Function Name :   DebugConsole_SetWindow
* Description   :   This method set the location of plugin in html page
* Parameters    :   in- instance : instance of plugin
*                   in- *window:  Window information.
*
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*
*****************************************************************************/
static NPError
DebugConsole_SetWindow(NPP instance, NPWindow* window)
{
    NF_ENTRY_DBG(("DebugConsole_SetWindow"));
    NF_EXIT_DBG(("DebugConsole_SetWindow"));
    return slim_true;
}


/*****************************************************************************
*
* Function Name :   DebugConsole_HandleEvent
* Description   :   Recieve event that need to handle by adaption layer
* Parameters    :   in- instance : instance of plugin
*                   in- *event   :  event.
*
* Returns       :   init16 :
*                       slim_true : if succesfully handel the event
*                       slim_false: if unable to handel
*
*****************************************************************************/
static int16
DebugConsole_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("DebugConsole_HandleEvent"));
    NF_EXIT_DBG(("DebugConsole_HandleEvent"));
    return slim_true;
}

/*****************************************************************************
*
* Function Name :   DebugConsole_enableLevel
*
* Description   :   This function enables a level of severity of the log.
*
* Parameters    :   in- instance  : instance of plugin
*                   in- *in_obj   : object information.
*                   in- *in_info  : method information.
*                   in- in_argc   : number of argument.
*                   in- **in_argv : argument vector.
*                   out- *out_value : return value.
*
* Returns       :   slim_int :
*                       SLIM_E_OK : If the given parameter is proper. 
*                       SLIM_E_INVAL: Else.
*****************************************************************************/
static slim_int
DebugConsole_enableLevel(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    UBYTE level = INVALID_LOG_LEVEL;
    slim_char *ptr_level = NULL; 
    slim_int level_len = 0;
    
    NF_ENTRY_DBG(("DebugConsole_enableLevel"));
    out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
    out_value->uBool.fBool = slim_false;
    
    if ( (in_argc == 1) && (in_argv != NULL))
    {
        level = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]),&ptr_level, &level_len);
        NF_DBG(("DebugConsole_enableLevel : level of severity[%d]", level));

        if ((level <= ENABLE_ENTRY_LOG) && (f_nf_app_comp_id != 0))
        {
            f_log_level = level;
            out_value->uBool.fBool = slim_true;
        }
    }
    
    NF_EXIT_DBG(("DebugConsole_enableLevel"));
	return SLIM_E_OK;
}
/*****************************************************************************
*
* Function Name :   DebugConsole_log
*
* Description   :   This method gives the interface to the Application for logs.
*
* Parameters    :   in- instance  : instance of plugin
*                   in- *in_obj   : object information.
*                   in- *in_info  : method information.
*                   in- in_argc   : number of argument.
*                   in- **in_argv : argument vector.
*                   out- *out_value : return value.
*
* Returns       :   slim_int :
*                       SLIM_E_OK : If the given severity of the log is less 
*                                   than or equal to the registered severity.
*                       SLIM_E_INVAL: If greatet than that value.
*****************************************************************************/
static slim_int
DebugConsole_log(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    UBYTE level = INVALID_LOG_LEVEL;
    slim_char *ptr_level = NULL; 
    slim_int level_len = 0;
    
    NF_ENTRY_DBG(("DebugConsole_log"));
    out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
    out_value->uBool.fBool = slim_false;

    if ((in_argc == 2) && (in_argv != NULL))
    {
        level = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]),&ptr_level, &level_len);
        NF_DBG(("DebugConsole_log : level of severity[%d]", level));

        if ((level > INVALID_LOG_LEVEL) && (level <= f_log_level) && (f_nf_app_comp_id != 0))
        {
            out_value->uBool.fBool = slim_true;
            switch(level)
            {
                case ENABLE_ENTRY_LOG:
                    EngineDebugHeader(ELOG_SEVERITY_API,f_nf_app_comp_id,"","",0);
                    EngineDebug ((char *)in_argv[1]);
                    break;
                case ENABLE_EXIT_LOG:
                    EngineDebugHeader(ELOG_SEVERITY_API,f_nf_app_comp_id,"","",0);
                    EngineDebug ((char *)in_argv[1]);
                    break;
                case ENABLE_INFO_LOG:
                    EngineDebugHeader(ELOG_SEVERITY_NOTICE,f_nf_app_comp_id,"","",0);
                    EngineDebug ((char *)in_argv[1]);
                    break;
                case ENABLE_ERROR_LOG:
                    EngineDebugHeader(ELOG_SEVERITY_ERROR,f_nf_app_comp_id,"","",0);
                    EngineDebug ((char *)in_argv[1]);
                    break;
                case ENABLE_FATAL_ERROR_LOG:
                    EngineDebugHeader(ELOG_SEVERITY_FATAL,f_nf_app_comp_id,"","",0);
                    EngineDebug ((char *)in_argv[1]);
                    break;
                default:
                    break;
            }
        }
        
    }
    
    NF_EXIT_DBG(("DebugConsole_log"));

	return SLIM_E_OK;
}



/*****************************************************************************
*
* Function Name :   ServiceEnquiry_GetValue
* Description   :   This method used to register plugin-object with netfront
* Parameters    :   in- variable : instance of plugin
*                   in- NPPVariable:  plugin variable.
*                   out- *ret_value:  return value
*
*
* Returns       :   NPError : Error value suggest failure
*                             while NPERR_NO_ERROR suggest success
*
*****************************************************************************/
static NPError
DebugConsole_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError ret = NPERR_INVALID_INSTANCE_ERROR;
    TNDCObjectInfo object;
    TNDCMethodInfo method[DEBUG_ENABLE_MAX_METHODS];
    slim_pix ndc = slim_pix_nil;
    
    NF_ENTRY_DBG(("DebugConsole_GetValue"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));

        method[0].fMethodName = SLIM_T("enableLevel");
        method[0].fMethodProc = DebugConsole_enableLevel;
        method[0].fUserData   = (slim_opaque)SLIM_T("enableLevel");
#ifdef NDS_SLIM_CONFIG_LOOM
        method[0].fCallProcArray = f_ProcArray;
        method[0].fConstructProcArray = slim_nil;
#endif

        method[1].fMethodName = SLIM_T("log");
        method[1].fMethodProc = DebugConsole_log;
        method[1].fUserData   = (slim_opaque)SLIM_T("log"); 
#ifdef NDS_SLIM_CONFIG_LOOM
        method[1].fCallProcArray = f_ProcArray;
        method[1].fConstructProcArray = slim_nil;
#endif
        
        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fProps      = 0;
        object.fPropList   = slim_nil;
        object.fUserData   = (slim_opaque)SLIM_T("object userdata");
        
        ret = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }

    NF_EXIT_DBG(("DebugConsole_GetValue "));
    return ret;
}


/*****************************************************************************
*
* Function Name :   NDS_NF_RegisterServiceEnquiry
* Description   :   Register the Service Selection plugin to netfront engine
* Parameters    :   in- TNSPlugin
*
* Returns       :   slim_bool
*                    slim_true : plug-in registeration is succesful
*                    slim_false: unable to register plug-in
*
*****************************************************************************/
slim_bool NDS_NF_RegisterDebugConsole(TNSPlugin *self)
{

    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterDebugConsole"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("DebugConsole"));

        plugin_class.fDescription  = String_NewCS(SLIM_T("DebugConsole"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-DebugConsole"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("DebugConsole"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("DebugConsole"));

        plugin_class.fClassInitProc    = DebugConsole_InitializeClass;
        plugin_class.fClassFinProc     = DebugConsole_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = DEBUG_CONSOLE_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = DebugConsole_New;
        plugin_class.fNPPFuncs.destroy   = DebugConsole_Destroy;
        plugin_class.fNPPFuncs.setwindow = DebugConsole_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = DebugConsole_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = DebugConsole_GetValue;

        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }


    NF_EXIT_DBG(("NDS_NF_RegisterDebugConsole "));

    return ret;
}

