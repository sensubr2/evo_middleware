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
*  Task/Module Name    :  Document Visibility Plugin - visibility state plugin
*  File Name           :  nfp_docvisibility.c
*  Author              :  supreet kaur
*
*  Description         :  To support visibility attribute and event for HTML Document object
*
*
******************************************************************************/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "type.h"
#include "xtv1_037.h"
#if API >= 40
#include "xtvtypes.h"
#endif /* API >= 40 */

/* Middleware specific headers */
#include "apitype.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apigui.h"
#include "appmgr.h"

/* Netfront headers */
#include "nfengine.h"
#include "netappdef.h"
#include "nfmem.h"
#include "nfplugin.h"
#include "nfpeerhandler.h"
#include "netfrontdebug.h"

#ifdef NF_DEBUG
#define NF_DBG(_msg_)    NF_DOCVISIBILITY_DBG(_msg_)
#else
#define NF_DBG(_msg_)    /* NOP */
#endif /* NF_DEBUG */


#define DOCVISIBILITY_PLUGIN_VERSION        (1)
#define DOCVISIBILITY_EVENT_VISIBILITYCHANGE   "visibilitychange_0"

/*Enumeration*/
typedef enum _DOCVISIBILITY_PLUGIN_API
{
    /*00*/ DOCVISIBILITY_PLUGIN_METH_GET_VISIBILITY_STATE,
    /*01*/ DOCVISIBILITY_PLUGIN_METH_MAX
}DOCVISIBILITY_PLUGIN_API;

/* NF Application States w.r.t Visibility */
typedef enum _DOCVISIBILITY_STATE
{
    DOCVISIBILITY_STATE_HIDDEN = 0,
    DOCVISIBILITY_STATE_VISIBLE= 1
}DOCVISIBILITY_STATE;

/* Declared doc visibility module specific global data variables*/
typedef struct _DOCVISIBILITY_DATA
{
    DOCVISIBILITY_STATE current_state;
}DOCVISIBILITY_DATA;

typedef struct _DOCVISIBILITY_PLUGIN_DATA
{
    TNDCEventListener   visibility_changed_event;
    NPP                 plugin_instance;
    DOCVISIBILITY_DATA  visibility_data;
}DOCVISIBILITY_PLUGIN_DATA;

/*{{{ Plugin class functions */
static slim_bool DOCVISIBILITY_InitializeClass(_in_ TNSPlugin *self,
                                        _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);
static void DOCVISIBILITY_FinalizeClass(_in_ TNSPlugin *self,
                                        _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);
static NPError DOCVISIBILITY_New(_in_ NPMIMEType pluginType, _in_ NPP instance, _in_ uint16 mode, _in_ int16 in_argc,
                             _in_ char* in_argn[], _in_ char* in_argv[], _in_ NPSavedData* saved);
static NPError DOCVISIBILITY_Destroy(_in_ NPP instance, _in_ NPSavedData** save);

static NPError DOCVISIBILITY_SetWindow(_in_ NPP instance, _in_ NPWindow* window);

static int16 DOCVISIBILITY_EventHandler(_in_ NPP instance, _in_ void* event);

static NPError DOCVISIBILITY_GetValue(_in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value);
/*}}}*/


/*{{{ DOCVISIBILITY  methods */
static slim_int DOCVISIBILITY_GetVisibilityState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
         _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Internal functions */
static void DispatchVisibilityEventToJs(void);
/*}}}*/

static DOCVISIBILITY_PLUGIN_DATA f_plugin_data;
static NF_PLUGIN_METH_FORMAT f_docvisibility_plugin_methods[] ={
    {(const BYTE*)"GetVisibilityState", DOCVISIBILITY_PLUGIN_METH_GET_VISIBILITY_STATE,  DOCVISIBILITY_GetVisibilityState,0}
};

/*********************************************************************
*              Public Functions exposed to other modules
*********************************************************************/
slim_bool NDS_NF_RegisterDocVisibility(_in_ TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterDocVisibility"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (slim_nil != self)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName         = String_NewCS(SLIM_T(PLUGIN_NAME_DOCVISIBILITY));
        plugin_class.fDescription  = String_NewCS(SLIM_T(PLUGIN_NAME_DOCVISIBILITY));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_DOCVISIBILITY));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_DOCVISIBILITY));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_DOCVISIBILITY));


        plugin_class.fClassInitProc    = DOCVISIBILITY_InitializeClass;
        plugin_class.fClassFinProc     = DOCVISIBILITY_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = DOCVISIBILITY_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = DOCVISIBILITY_New;
        plugin_class.fNPPFuncs.destroy   = DOCVISIBILITY_Destroy;
        plugin_class.fNPPFuncs.setwindow = DOCVISIBILITY_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;


        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = DOCVISIBILITY_EventHandler;
        plugin_class.fNPPFuncs.getvalue = DOCVISIBILITY_GetValue;

        if ((slim_nil != plugin_class.fName) && (slim_nil != plugin_class.fDescription) && (slim_nil != plugin_class.fMIMEType)
            && (slim_nil != plugin_class.fSuffixes) && (slim_nil != plugin_class.fFileOpenName))
        {

            ret = TNSPlugin_RegisterClass(self, &plugin_class);
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterDocVisibility: plugin_class has NULL string"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterDocVisibility: self is NULL"));
    }

    if (slim_true == ret)
    {
        NF_DBG(("NDS_NF_RegisterDocVisibility: MIME[%s] success", PLUGIN_MIMETYPE_DOCVISIBILITY));
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterDocVisibility: MIME[%s] failed", PLUGIN_MIMETYPE_DOCVISIBILITY));
    }

    NF_DBG(("NDS_NF_RegisterDocVisibility: ret[%d]", ret));
    NF_EXIT_DBG(("NDS_NF_RegisterDocVisibility"));
    return ret;
}


void DOCVISIBILITY_ApplicationStateChange(_in_ ULONG prev_state,_in_ ULONG curr_state)
{
    NF_ENTRY_DBG(("DOCVISIBILITY_ApplicationStateChange"));
    NF_PARAM_DBG(("DOCVISIBILITY_ApplicationStateChange: prev_state[%d] curr_state[%d]", prev_state,curr_state));

    if (APPMGR_APP_STATE_ACTIVE_FOCUSSED == curr_state)
    {
        f_plugin_data.visibility_data.current_state = DOCVISIBILITY_STATE_VISIBLE;
        DispatchVisibilityEventToJs();
    }
    else if (APPMGR_APP_STATE_MINIMIZED == curr_state)
    {
        f_plugin_data.visibility_data.current_state = DOCVISIBILITY_STATE_HIDDEN;
        DispatchVisibilityEventToJs();
    }
    NF_EXIT_DBG(("DOCVISIBILITY_ApplicationStateChange"));
}

/******************************************************************************
*                        Plugin class functions
******************************************************************************/

static slim_bool DOCVISIBILITY_InitializeClass(_in_ TNSPlugin *self,
                                        _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    slim_bool ret   = slim_true;
    NF_ENTRY_DBG(("DOCVISIBILITY_InitializeClass"));

    NF_DBG(("DOCVISIBILITY_InitializeClass: nfp_status[%d]", ret));

    NF_EXIT_DBG(("DOCVISIBILITY_InitializeClass"));
    return ret;
}

static void DOCVISIBILITY_FinalizeClass(_in_ TNSPlugin *self,
                                        _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("DOCVISIBILITY_FinalizeClass"));

    NF_EXIT_DBG(("DOCVISIBILITY_FinalizeClass"));
}

static NPError DOCVISIBILITY_New(_in_ NPMIMEType pluginType, _in_ NPP instance, _in_ uint16 mode, _in_ int16 in_argc,
                             _in_ char* in_argn[], _in_ char* in_argv[], _in_ NPSavedData* saved)
{
    NPError ret  = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("DOCVISIBILITY_New"));
    NF_PARAM_DBG(("DOCVISIBILITY_New: instance[%p]", instance));

    if (slim_nil != f_plugin_data.plugin_instance)
    {
        NF_DBG(("DOCVISIBILITY_New: already one instance[%p] is active !!",
                f_plugin_data.plugin_instance));
        NFPLUGIN_RemoveEventListener(&f_plugin_data.visibility_changed_event);
    }
    /* Initialize the docvisibility global data */
    memset(&f_plugin_data, 0, sizeof(DOCVISIBILITY_PLUGIN_DATA));

    /* Store the instance in the global */
    f_plugin_data.plugin_instance = instance;
    f_plugin_data.visibility_data.current_state = DOCVISIBILITY_STATE_VISIBLE;

    NFPLUGIN_AddEventListener(&f_plugin_data.visibility_changed_event, in_argc, in_argn,
                               in_argv, DOCVISIBILITY_EVENT_VISIBILITYCHANGE);

    NF_DBG(("DOCVISIBILITY_New: ret[%d]",ret));
    NF_EXIT_DBG(("DOCVISIBILITY_New"));
    return ret;
}

static NPError DOCVISIBILITY_Destroy(_in_ NPP instance, _in_ NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("DOCVISIBILITY_Destroy"));
    NF_PARAM_DBG(("DOCVISIBILITY_Destroy: instance[%p]", instance));

    if (instance == f_plugin_data.plugin_instance)
    {
        NFPLUGIN_RemoveEventListener(&f_plugin_data.visibility_changed_event);
        NF_DBG(("DOCVISIBILITY_Destroy: Removed visibilityChange event listener"));
        /* Reset all the docvisibility global data */
        memset(&f_plugin_data, 0, sizeof(DOCVISIBILITY_PLUGIN_DATA));
    }

    NF_DBG(("DOCVISIBILITY_Destroy: nfp_error[%d]", ret));
    NF_EXIT_DBG(("DOCVISIBILITY_Destroy"));
    return ret;
}


static NPError DOCVISIBILITY_SetWindow(_in_ NPP instance, _in_ NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;
    NF_ENTRY_DBG(("DOCVISIBILITY_SetWindow"));

    NF_DBG(("DOCVISIBILITY_SetWindow: nfp_status[%d]", ret));

    NF_EXIT_DBG(("DOCVISIBILITY_SetWindow"));
    return ret;
}

static int16 DOCVISIBILITY_EventHandler(_in_ NPP instance, _in_ void* event)
{
    int16 nfp_status = slim_true;
    NF_ENTRY_DBG(("DOCVISIBILITY_EventHandler"));

    NF_DBG(("DOCVISIBILITY_EventHandler: nfp_status[%d]", nfp_status));

    NF_EXIT_DBG(("DOCVISIBILITY_EventHandler"));
    return nfp_status;
}

static NPError DOCVISIBILITY_GetValue(_in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value)
{
    NPError ret = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("DOCVISIBILITY_GetValue"));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        ret = NFPLUGIN_RegisterNdcObject(instance, NULL, 0, f_docvisibility_plugin_methods,
              DOCVISIBILITY_PLUGIN_METH_MAX, (slim_opaque)SLIM_T("DOCVISIBILITY"), NFPLUGIN_NDCDeleteCallback);

        if (NPERR_NO_ERROR != ret)
        {
            NF_ERROR_DBG(("DOCVISIBILITY_GetValue: NFPLUGIN_RegisterNdcObject failed, ret[%d]", ret));
        }
    }
    else
    {
        NF_ERROR_DBG(("DOCVISIBILITY_GetValue: variable[%d] is invalid", variable));
    }
    NF_DBG(("DOCVISIBILITY_GetValue: return[%d]", ret));
    NF_EXIT_DBG(("DOCVISIBILITY_GetValue"));
    return ret;
}

/*******************************************************************************
*                         Doc Visibility Plugin methods
*******************************************************************************/

static slim_int DOCVISIBILITY_GetVisibilityState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
         _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    slim_int nfp_status = SLIM_E_OK;

    NF_ENTRY_DBG(("DOCVISIBILITY_GetVisibilityState"));

    if ((slim_nil != instance) && (slim_nil != result)
        && NFPLUGIN_IsValidJsParams(f_docvisibility_plugin_methods[DOCVISIBILITY_PLUGIN_METH_GET_VISIBILITY_STATE].argc, argc, argv))
    {
        result->uInt.fType= SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt = f_plugin_data.visibility_data.current_state;
        NF_DBG(("DOCVISIBILITY_GetVisibilityState,current_state[%d]",f_plugin_data.visibility_data.current_state));
    }

   NF_DBG(("DOCVISIBILITY_GetVisibilityState: nfp_status[%d]", nfp_status));
   NF_EXIT_DBG(("DOCVISIBILITY_GetVisibilityState"));
   return nfp_status;
}

/***************************************************************************************
*                      Internal Function
***************************************************************************************/

static void DispatchVisibilityEventToJs(void)
{
    slim_int nfp_status = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("DispatchVisibilityEventToJs"));

#ifdef SLIM_CONFIG_DOM
    if (slim_nil != f_plugin_data.plugin_instance)
    {
        nfp_status = APA_DispatchEvent(f_plugin_data.plugin_instance, &(f_plugin_data.visibility_changed_event), slim_nil, 0);

        if (SLIM_E_OK != nfp_status)
        {
            NF_ERROR_DBG(("DispatchEventToJs: APA_DispatchEvent failed, nfp_status[%d]", nfp_status));
        }
    }
    else
    {
        NF_DBG(("DispatchEventToJs: f_doc_visibility_data plugin not alive instance[%p],n",f_plugin_data.plugin_instance));
    }
#endif /*SLIM_CONFIG_DOM*/

    NF_EXIT_DBG(("DispatchVisibilityEventToJs"));
}



