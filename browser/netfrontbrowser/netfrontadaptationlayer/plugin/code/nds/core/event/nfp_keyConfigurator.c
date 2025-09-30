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
*  File Name           :  nfp_keyConfigurator.c
*  Author              :  vinodm
*
*  Description         :
*
******************************************************************************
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


/* NetFront Engine specific headers */
#include "nfengine.h"
/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfcfg.h"
#include "netfunctdec.h"
#include "nfmem.h"
#include "nfplugin.h"
#include "nfp_keyconfigurator.h"
#include "netfrontdebug.h"




#define KEY_EVENT_CONFIGURATOR_PLUGIN_VERSION    (2)
#define KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_API_NO (2)
#define KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_PROP_NO (9)
#define MAX_KEY_LIST_SIZE                        (100)
#define SLIM_VK_KEY_MASK                         (0xffff)
#define KEY_DEFAULT                              (0)

#define IS_NUMERIC_KEYS(key)  (key >= 48 && key <= 58)? TRUE:FALSE
#define IS_ARROW_KEYS(key)    (key >= 37 && key <= 40)? TRUE:FALSE
#define IS_COLOR_KEYS(key)    (key >= 403 && key <= 406)? TRUE:FALSE
#define IS_PLAYBACK_KEYS(key) ((key >= 412 && key <= 417) && key != 414)? TRUE:FALSE

#ifdef NDS_SLIM_CONFIG_LOOM

static SII_ROM jsbFNativeFunctionProc f_ProcArray[] = {
    jsbFBindObject_DOMMethodCommon_PrepareFrameData,
    DOMUtil_ToStringProgressive0,
    jsbFBindObject_DOMMethodCommon_Call,
};
#endif

#ifdef NF_DEBUG
#define NF_DBG(x) NF_KEYCONFIGURATOR_DBG(x) 
#else
#define NF_DBG(x)
#endif

typedef enum
{
    KEY_STATE_DEFAULT =0,
    KEY_STATE_LIST,
    KEY_STATE_NULL
}KEY_CONFIG_STATE;

typedef enum
{
    KEY_GROUP_NONE = -1,
    KEY_GROUP_NUMERIC_KEYS = 5000,
    KEY_GROUP_COLOR_KEYS = 5001,
    KEY_GROUP_PLAYBACK_KEYS = 5002,
    KEY_GROUP_ARROW_KEYS = 5003
}KEY_GROUP;

typedef enum
{
    REGISTER_KEY_EVENT_LIST = 0,
    DEFAULT_KEY_HANDLING,

    KEY_EVENT_TV_RADIO,
    KEY_EVENT_EXIT,
    KEY_EVENT_ITV,
    KEY_EVENT_OPT,
    KEY_EVENT_EPG,
    KEY_EVENT_SEARCH,
    KEY_EVENT_ARCHIV,
    KEY_EVENT_TEXT,
    MAX_KEY_LIST
}USER_DATA_LIST;

static slim_int f_key_list[MAX_KEY_LIST_SIZE] = {0};
static USHORT f_key_list_size = 0;
static KEY_CONFIG_STATE f_key_state = KEY_STATE_DEFAULT;

/*****************************************************************************
*
* Function Name :   KeyEventConfigurator_InitializeClass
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
KeyEventConfigurator_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_InitializeClass : Enter"));
    NF_EXIT_DBG(("KeyEventConfigurator_InitializeClass : Exit"));
    return slim_true;
}

/*****************************************************************************
*
* Function Name :   KeyEventConfigurator_FinalizeClass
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
KeyEventConfigurator_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_FinalizeClass : Enter"));
    NF_EXIT_DBG(("KeyEventConfigurator_FinalizeClass : Exit"));
}

/*****************************************************************************
*
* Function Name :   KeyEventConfigurator_New
* Description   :   This method is called when html page creates the KeyEventConfigurator plugin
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
KeyEventConfigurator_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
    char* argv[], NPSavedData* saved)
{

    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("KeyEventConfigurator_New : Enter"));
    NF_EXIT_DBG(("KeyEventConfigurator_New : ret:%d exit", ret));
    return ret;
}

/*****************************************************************************
*
* Function Name :   KeyEventConfigurator_Destroy
* Description   :   This method is called when KeyEventConfigurator plugin removed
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
KeyEventConfigurator_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("KeyEventConfigurator_Destroy : Enter"));
    NF_EXIT_DBG(("KeyEventConfigurator_Destroy : ret: %d Exit",ret));
    return ret;
}

/*****************************************************************************
*
* Function Name :   KeyEventConfigurator_SetWindow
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
KeyEventConfigurator_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("KeyEventConfigurator_SetWindow : Enter"));


    NF_EXIT_DBG(("KeyEventConfigurator_SetWindow : ret:%d Exit",ret));

    return ret;
}

/*****************************************************************************
*
* Function Name :   KeyEventConfigurator_HandleEvent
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
KeyEventConfigurator_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_HandleEvent : Enter"));

    NF_EXIT_DBG(("KeyEventConfigurator_HandleEvent : Exit"));
    return slim_true;
}


static slim_int
KeyEventConfigurator_RegisterKeyEventList(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                                         slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    STATUS status = ERROR;
    slim_int ret  = SLIM_E_OK;
    slim_bool result = slim_false;
    slim_char *str = NULL;
    slim_char *strtmp = NULL;
    USHORT str_len = 0;
    USHORT i =0;
    BOOLEAN cmp_value = FALSE;

    NF_ENTRY_DBG(("KeyEventConfigurator_RegisterKeyEventList: Enter"));
    if(in_argc > 0)
    {
        APIStrCmp((UBYTE *)"null", in_argv[0],&cmp_value);
        if(cmp_value == TRUE)
        {
           result = slim_true;
           memset(f_key_list, 0, MAX_KEY_LIST_SIZE);
           f_key_list_size = 0;
           f_key_state = KEY_STATE_NULL;
        }
        else
        {
           APIStrCmp((UBYTE *)"", in_argv[0],&cmp_value);
           if(cmp_value == TRUE)
           {
               result = slim_true;
               memset(f_key_list, 0, MAX_KEY_LIST_SIZE);
               f_key_list_size = 0;
               f_key_state = KEY_STATE_NULL;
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
                        memset(f_key_list, 0, MAX_KEY_LIST_SIZE);
                        strtmp = (slim_char *)strtok((char *)str, ",");
                        while(strtmp != NULL && i < MAX_KEY_LIST_SIZE)
                        {
                            f_key_list[i] = atoi((char *)strtmp);
                            i++;
                            strtmp = (slim_char *)strtok(NULL, ",");
                        }
                        f_key_list_size = i;
                        NetfrontMemory_Free(str);
                        f_key_state = KEY_STATE_LIST;
                    }
                }

            }
        }
    }
    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
    out_result->uBool.fBool = result;
    NF_EXIT_DBG(("KeyEventConfigurator_RegisterKeyEventList: exit : ret : %d status :%d",ret,status));
    return ret;
}

static slim_int
KeyEventConfigurator_DefaultKeyHandling(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                                         slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_DefaultKeyHandling: Enter"));
    f_key_state = KEY_STATE_DEFAULT;
    memset(f_key_list, 0, MAX_KEY_LIST_SIZE);
    f_key_list_size = 0;

    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
    out_result->uBool.fBool = slim_true;
    NF_EXIT_DBG(("KeyEventConfigurator_DefaultKeyHandling: exit : "));
    return SLIM_E_OK;
}

static slim_int
KeyEventConfigurator_keyTvRadio(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_TV_RADIO & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}


static slim_int
KeyEventConfigurator_keyExit(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_EXIT & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}

static slim_int
KeyEventConfigurator_keyItv(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_ITV & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}

static slim_int
KeyEventConfigurator_keyOpt(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_OPT & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}


static slim_int
KeyEventConfigurator_keyEpg(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_EPG & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}

static slim_int
KeyEventConfigurator_keySearch(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_SEARCH & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}


static slim_int
KeyEventConfigurator_keyArchiv(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_ARCHIV & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}

static slim_int
KeyEventConfigurator_keyText(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = SLIM_VK_CUSTOM_TEXT & SLIM_VK_KEY_MASK;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}

static slim_int
KeyEventConfigurator_maxKeyList(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    NF_ENTRY_DBG(("KeyEventConfigurator_maxKeyList"));
    out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
    out_value->uInt.fInt  = MAX_KEY_LIST_SIZE;
    NF_EXIT_DBG(("KeyEventConfigurator_maxKeyList"));
    return SLIM_E_OK;
}

/*****************************************************************************
*
* Function Name :   KeyEventConfigurator_GetValue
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
KeyEventConfigurator_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError err = NPERR_NO_ERROR;
    TNDCObjectInfo object;
    TNDCMethodInfo method[KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_API_NO];
    TNDCPropInfo   prop[KEY_EVENT_CONFIGURATOR_PLUGIN_MAX_PROP_NO];
    slim_pix ndc = slim_pix_nil;

    NF_ENTRY_DBG(("KeyEventConfigurator_GetValue : Enter"));

    if (variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));

        method[0].fMethodName = SLIM_T("registerKeyEventList");
        method[0].fMethodProc = KeyEventConfigurator_RegisterKeyEventList;
        method[0].fUserData   = (slim_opaque)REGISTER_KEY_EVENT_LIST;

        method[1].fMethodName = SLIM_T("defaultKeyHandling");
        method[1].fMethodProc = KeyEventConfigurator_DefaultKeyHandling;
        method[1].fUserData   = (slim_opaque)DEFAULT_KEY_HANDLING;


#ifdef NDS_SLIM_CONFIG_LOOM
        method[0].fCallProcArray = f_ProcArray;
        method[0].fConstructProcArray = slim_nil;
#endif

        slim_memset(prop, 0, sizeof(prop));

        prop[0].fPropName   = SLIM_T("KEY_EVENT_TV_RADIO");
        prop[0].fGetterProc = KeyEventConfigurator_keyTvRadio;
        prop[0].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[0].fUserData   = (slim_opaque)KEY_EVENT_TV_RADIO;

        prop[1].fPropName   = SLIM_T("KEY_EVENT_EXIT");
        prop[1].fGetterProc = KeyEventConfigurator_keyExit;
        prop[1].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[1].fUserData   = (slim_opaque)KEY_EVENT_EXIT;

        prop[2].fPropName   = SLIM_T("KEY_EVENT_ITV");
        prop[2].fGetterProc = KeyEventConfigurator_keyItv;
        prop[2].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[2].fUserData   = (slim_opaque)KEY_EVENT_ITV;

        prop[3].fPropName   = SLIM_T("KEY_EVENT_OPT");
        prop[3].fGetterProc = KeyEventConfigurator_keyOpt;
        prop[3].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[3].fUserData   = (slim_opaque)KEY_EVENT_OPT;

        prop[4].fPropName   = SLIM_T("KEY_EVENT_EPG");
        prop[4].fGetterProc = KeyEventConfigurator_keyEpg;
        prop[4].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[4].fUserData   = (slim_opaque)KEY_EVENT_EPG;

        prop[5].fPropName   = SLIM_T("KEY_EVENT_SEARCH");
        prop[5].fGetterProc = KeyEventConfigurator_keySearch;
        prop[5].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[5].fUserData   = (slim_opaque)KEY_EVENT_SEARCH;

        prop[6].fPropName   = SLIM_T("KEY_EVENT_ARCHIV");
        prop[6].fGetterProc = KeyEventConfigurator_keyArchiv;
        prop[6].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[6].fUserData   = (slim_opaque)KEY_EVENT_ARCHIV;

        prop[7].fPropName   = SLIM_T("KEY_EVENT_TEXT");
        prop[7].fGetterProc = KeyEventConfigurator_keyText;
        prop[7].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[7].fUserData   = (slim_opaque)KEY_EVENT_TEXT;

        prop[8].fPropName   = SLIM_T("MAX_KEY_LIST_SIZE");
        prop[8].fGetterProc = KeyEventConfigurator_maxKeyList;
        prop[8].fSetterProc = NFPLUGIN_DummySetterProperty;
        prop[8].fUserData   = (slim_opaque)MAX_KEY_LIST;

        slim_memset(&object, 0, sizeof(object));

        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fMethodList = method;
        object.fProps      = SLIM_ARRAYSIZE(prop);
        object.fPropList   = prop;
        object.fUserData   = (slim_opaque)SLIM_T("object userdata");

        err = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        err = NPERR_GENERIC_ERROR;
    }
    NF_EXIT_DBG(("KeyEventConfigurator_GetValue : err:%d Exit", err));

    return err;
}

/*******************************************************************************
*
*  Function Name    : NDS_NF_RegisterKeyEventConfigurator
*  Description      : Registers key list that application intended to listen.
*
*  Parameters       : TNSPlugin *self
*
*  Returns          : Bool.
*
******************************************************************************/

slim_bool NDS_NF_RegisterKeyEventConfigurator(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;


    NF_ENTRY_DBG(("NDS_NF_RegisterKeyEventConfigurator : Enter"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("KeyEventConfigurator"));
        plugin_class.fDescription  = String_NewCS(SLIM_T("sets the key list"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-KeyEventConfigurator"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("KeyEventConfigurator"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("KeyEventConfigurator"));

        plugin_class.fClassInitProc    = KeyEventConfigurator_InitializeClass;
        plugin_class.fClassFinProc     = KeyEventConfigurator_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = KEY_EVENT_CONFIGURATOR_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = KeyEventConfigurator_New;
        plugin_class.fNPPFuncs.destroy   = KeyEventConfigurator_Destroy;
        plugin_class.fNPPFuncs.setwindow = KeyEventConfigurator_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = KeyEventConfigurator_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = KeyEventConfigurator_GetValue;


        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(self, &plugin_class))
            {
                ret = slim_true;
            }
        }
    }
    NF_EXIT_DBG(("NDS_NF_RegisterKeyEventConfigurator : ret: %d Exit", ret));
    return ret;
}
BOOLEAN KeyConfigurator_SearchKeyFromList(slim_int keycode, BOOLEAN is_non_default_key)
{
   slim_int i = 0;
   BOOLEAN is_key_found  = FALSE;
   slim_int key_group = KEY_GROUP_NONE;
   slim_int key = keycode & SLIM_VK_KEY_MASK;

  if(f_key_state == KEY_STATE_DEFAULT && is_non_default_key == FALSE)
  {
    is_key_found = TRUE;
  }
  else if(f_key_state == KEY_STATE_NULL && is_non_default_key == FALSE)
  {
    is_key_found = FALSE;
  }
  else
  {
    if(IS_NUMERIC_KEYS(key))
    {
        key_group = KEY_GROUP_NUMERIC_KEYS;
    }
    else if(IS_ARROW_KEYS(key))
    {
        key_group = KEY_GROUP_ARROW_KEYS;
    }
    else if(IS_COLOR_KEYS(key))
    {
        key_group = KEY_GROUP_COLOR_KEYS;
    }
    else if(IS_PLAYBACK_KEYS(key))
    {
        key_group = KEY_GROUP_PLAYBACK_KEYS;
    }
    for(i = 0; i< f_key_list_size; i++ )
    {
        if( key == f_key_list[i] || key_group == f_key_list[i])
        {
                is_key_found = TRUE;
            break;
        }
    }
  }
   NF_DBG(("KeyConfigurator_SearchKeyFromList:is_non_default_key:%d  is_key_found: %d ", is_non_default_key,  is_key_found)); 
   return is_key_found;
}

void KeyConfigurator_ResetState(void)
{
    f_key_state = KEY_STATE_DEFAULT;
    memset(f_key_list, 0, MAX_KEY_LIST_SIZE);
    f_key_list_size = 0;
}

#ifdef FEATURE_CMAF

STATUS KeyEvent_ConfigureKeysHandler( _in_ APPMGR_CONFIGURE_KEYS_PARAMS *configure_keys)
{
    STATUS ret = ERROR;
    UBYTE key_index;

    NF_ENTRY_DBG(("KeyEvent_ConfigureKeysHandler: "));

    if(configure_keys)
    {
        ret = OK;
        /* NOTE: The package_id and application_id fields are not used */
        NF_PARAM_DBG(("KeyEvent_ConfigureKeysHandler:: pkgId:%p appId:%p keys_count:%d keys_list:%p",
                configure_keys->package_id, configure_keys->application_id,
                configure_keys->keys_count, configure_keys->keys_list));

        if (configure_keys->keys_count == 0)
        {
            /* KEY_STATE_NULL state allows no keys posted to app including
               standard numeric and arrows */
            NF_DBG(("KeyEvent_ConfigureKeysHandler: set state:KEY_STATE_NULL"));
            memset(f_key_list, 0, MAX_KEY_LIST_SIZE);
            f_key_list_size = 0;
            f_key_state = KEY_STATE_NULL;
        }
        else if (configure_keys->keys_count == 1 &&
                configure_keys->keys_list[0] == KEY_DEFAULT)
                /* Refer CMAF APIs document for KEY_DEFAULT key mapping */
        {
            /* Reset to default state i.e, statically configured keys will posted to html app */
            NF_DBG(("KeyEvent_ConfigureKeysHandler: set state:KEY_EVENT_DEFAULT"));
            KeyConfigurator_ResetState();
        }
        else
        {
            /* Dynamically configured keys only posted to app and overrides the static configure keys list*/
            memset(f_key_list, 0, MAX_KEY_LIST_SIZE);
            for (key_index = 0;
                (key_index < configure_keys->keys_count) && (key_index< MAX_KEY_LIST_SIZE); key_index++)
            {
                f_key_list[key_index] = configure_keys->keys_list[key_index];
                NF_DBG(("KeyEvent_ConfigureKeysHandler: keys[%d]:%d",
                        key_index,f_key_list[key_index]));
            }
            NF_DBG(("KeyEvent_ConfigureKeysHandler: set state:KEY_STATE_LIST"));
            f_key_list_size = key_index;
            f_key_state = KEY_STATE_LIST;
        }
    }
    else
    {
        NF_ERROR_DBG(("KeyEvent_ConfigureKeysHandler: configure_keys is null"));
    }

    NF_DBG(("KeyEvent_ConfigureKeysHandler: ret:%d", ret));

    NF_EXIT_DBG(("KeyEvent_ConfigureKeysHandler:"));
    return ret;
}

#endif /* FEATURE_CMAF */
