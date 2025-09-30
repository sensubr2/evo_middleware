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
*  Task/Module Name    :  Netfront Plugin - keyboard plugin
*  File Name           :  nfp_keyboard.c
*  Author              :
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

/* XTV specific headers */
#include "xtv1_037.h"

#include "device.h"

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"
#include "apiinit.h"

#include "apisvm.h"
#include "apisienq.h"

/* AppEngine specific headers */
#include "appmgr.h"
#include "appbase.h"
#include "memcfg.h"
#include "pinman.h"

/* NetFront Engine specific headers */
#include "nfengine.h"
/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfcfg.h"
#include "nfmem.h"
#include "nfplugin.h"

#include "nfp_keyboard.h"

#include "netfrontpanel.h"
#include "netfrontui.h"
#include "netfunctdec.h"
#include "netfrontdebug.h"


#ifdef NF_DEBUG
    #define NF_DBG(x) NF_PLUGIN_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define MSG_MAX_LENGTH                      (256)
#define IS_PASSWORD                         (6)
#define NO_OF_ARGUMENT                      (1)
#define KEYBOARD_PLUGIN_VERSION             (0)
#define KEYBOARD_PLUGIN_MAX_LANG_CHARS      (4)
#define KEYBOARD_CALL_BACK_ATTRIBUTE        ("onActive")

typedef enum _KEYBOARD_METHOD
{
    KEYBOARD_METHOD_GET_TEXT,
    KEYBOARD_METHOD_SET_TEXT,
    KEYBOARD_METHOD_CANCEL,
    KEYBOARD_METHOD_IS_HD,
    KEYBOARD_METHOD_IS_PWD,
    KEYBOARD_METHOD_GET_LANG,
    KEYBOARD_METHOD_MAX

} KEYBOARD_METHOD;

typedef struct _KEYBOARD_PLUGIN_DATA
{
    TNDCEventListener onActive;
    NPP     instance;
    slim_char* bufmsg;
    slim_int   textbox_type;
    void*      input_ptr;
}KEYBOARD_PLUGIN_DATA;

/*********************************static declarations******************************************/
static slim_bool Keyboard_InitializeClass(TNSPlugin *self, slim_pix class_pix,TNSPlugin_Class *class);

static void Keyboard_FinalizeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class);

static NPError Keyboard_GetValue( NPP instance,NPPVariable variable,void *ret_value);

static NPError Keyboard_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
               char* argv[], NPSavedData* saved);

static NPError Keyboard_Destroy(NPP instance, NPSavedData** save);

static NPError Keyboard_SetWindow(NPP instance, NPWindow* window);

static int16 Keyboard_HandleEvent(NPP instance, void* event);

static slim_int Keyboard_GetText(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int Keyboard_SetText(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int Keyboard_Cancel(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int Keyboard_IsHD(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int Keyboard_IsPwd(NPP instance, TNDCObjectInfo *in_obj,TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_value);

static slim_int Keyboard_GetSTBLang(NPP instance, TNDCObjectInfo *in_obj,
                TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static KEYBOARD_PLUGIN_DATA f_keyboard_plugin_data;

static NF_PLUGIN_METH_FORMAT f_keyboard_meth[] =
    {
     {(const BYTE *)"getText",    KEYBOARD_METHOD_GET_TEXT,      Keyboard_GetText},
     {(const BYTE *)"setText",    KEYBOARD_METHOD_SET_TEXT,      Keyboard_SetText},
     {(const BYTE *)"cancel",     KEYBOARD_METHOD_CANCEL,        Keyboard_Cancel},
     {(const BYTE *)"isHD",       KEYBOARD_METHOD_IS_HD,         Keyboard_IsHD},
     {(const BYTE *)"isPwd",      KEYBOARD_METHOD_IS_PWD,        Keyboard_IsPwd},
     {(const BYTE *)"getLang",    KEYBOARD_METHOD_GET_LANG,      Keyboard_GetSTBLang}
    };

/*****************************************************************************
* Function Name :   Keyboard_InitializeClass
* Description   :   initialize the plugin
* Parameters    :
* Changes       :
* Returns       :   slim_true : if init is succesful
*                   slim_false: if init fails
*****************************************************************************/
static slim_bool Keyboard_InitializeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class)
{
   NF_ENTRY_DBG(("Keyboard_InitializeClass"));

   memset(&f_keyboard_plugin_data, 0, sizeof(KEYBOARD_PLUGIN_DATA));

   NF_EXIT_DBG(("Keyboard_InitializeClass"));
   return slim_true;
}

/*****************************************************************************
* Function Name :   Keyboard_FinalizeClass
* Description   :   finalize the plugin
* Parameters    :   in- TNSPlugin :
*                   in- slim_pix :
*                   in- TNSPlugin_Class:
* Changes       :
* Returns       :
*****************************************************************************/
static void Keyboard_FinalizeClass(TNSPlugin *self, slim_pix class_pix, TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("Keyboard_FinalizeClass"));

    if(f_keyboard_plugin_data.bufmsg != NULL)
    {
        NetfrontMemory_Free(f_keyboard_plugin_data.bufmsg);
        f_keyboard_plugin_data.bufmsg = NULL;
    }
    memset(&f_keyboard_plugin_data, 0, sizeof(KEYBOARD_PLUGIN_DATA));

    NF_EXIT_DBG(("Keyboard_FinalizeClass"));
}

/*****************************************************************************
* Function Name :   Keyboard_New
* Description   :   This method is called when html page creates the keyboard plugin object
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
Keyboard_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
             char* argv[], NPSavedData* saved)
{
    NPError ret                   = NPERR_INVALID_INSTANCE_ERROR;
    STATUS  status                = ERROR;
    USHORT  str_length            = 0;

    NF_ENTRY_DBG(("Keyboard_New"));
    if((instance != slim_nil) && (f_keyboard_plugin_data.instance == slim_nil))
    {
        ret = NPERR_NO_ERROR;
        NF_DBG(("Keyboard_New: Keyboard Instance created successfully"));
#ifdef SLIM_CONFIG_DOM
        status = APIStrLen((const UBYTE *)KEYBOARD_CALL_BACK_ATTRIBUTE, &str_length);
        if(status == OK)
        {
             TNDCEventListener_Initialize(&(f_keyboard_plugin_data.onActive), argc, argn, argv,
                        SLIM_T(KEYBOARD_CALL_BACK_ATTRIBUTE), str_length-1);
        }
#endif
        f_keyboard_plugin_data.instance = instance;
    }
    NF_DBG(("Keyboard_New ret= %d", ret));
    NF_EXIT_DBG(("Keyboard_New"));
    return ret;
}

/*****************************************************************************
* Function Name :   Keyboard_Destroy
* Description   :   This method is called when keyboard plugin is removed
* Parameters    :   NPP         instance : instance of plugin
*                   NPSavedData **save   : saved data to plug-in, need to remove
* Changes       :
* Returns       :   NPError: Error value suggest failure in freeing the object
*                            while NPERR_NO_ERROR suggest object freed successfully
*****************************************************************************/
static NPError
Keyboard_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("Keyboard_Destroy"));

    if (instance == f_keyboard_plugin_data.instance)
    {
        TNDCEventListener_Finalize(&(f_keyboard_plugin_data.onActive));
        f_keyboard_plugin_data.instance = slim_nil;
        NF_DBG(("Keyboard_Destroy: keyboard instance destroyed"));
    }
    else
    {
        NF_ERROR_DBG(("Keyboard_Destroy:keyboard instance not destroyed"));
    }
    NF_EXIT_DBG(("Keyboard_Destroy"));

    return ret;
}

/*****************************************************************************
* Function Name :   Keyboard_SetWindow
* Description   :   This method set the location of plugin in html page,
                    currently it is not used
* Parameters    :   NPP      instance : instance of plugin
*                   NPWindow *window  : Window information
* Changes       :
* Returns       :   NPError: Error value suggest failure
*                            while NPERR_NO_ERROR suggest success
*****************************************************************************/
static NPError
Keyboard_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("Keyboard_SetWindow"));

    NF_EXIT_DBG(("Keyboard_SetWindow"));

    return ret;
}

/*****************************************************************************
* Function Name :   Keyboard_HandleEvent
* Description   :   Receive event that need to handle by adaption layer, currently
                    no events are handled.
* Parameters    :   NPP  instance : instance of plugin
*                   void *event   : event
* Changes       :
* Returns       :   slim_true : if succesfully handle the event
*                   slim_false: if unable to handle
*****************************************************************************/
static int16
Keyboard_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("Keyboard_HandleEvent"));

    NF_EXIT_DBG(("Keyboard_HandleEvent"));
    return slim_true;
}

/*****************************************************************************
* Function Name :   Keyboard_GetText
* Description   :   Method for getting the text from the input box
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argument list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle request
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
Keyboard_GetText(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    slim_int ret      = SLIM_E_OK;

    NF_ENTRY_DBG(("Keyboard_GetText"));

    if(f_keyboard_plugin_data.bufmsg != NULL)
    {
        out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_value->uString.fString = String_NewCS(f_keyboard_plugin_data.bufmsg);
        NetfrontMemory_Free(f_keyboard_plugin_data.bufmsg);
        f_keyboard_plugin_data.bufmsg = NULL;
    }
    else
    {
        out_value->uString.fType   = SLIM_NDC_VALUE_TYPE_STRING;
        out_value->uString.fString = String_NewCS((slim_char *)"");
        NF_DBG(("Keyboard_GetText: bufmsg is NULL"));
    }
    NF_EXIT_DBG(("Keyboard_GetText"));
    return ret;
}

/*****************************************************************************
* Function Name :   Keyboard_SetText
* Description   :   Method for setting the text in to the input box
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
Keyboard_SetText(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                 slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    UBYTE *input_text = NULL;
    slim_int ret      = SLIM_E_GENERIC;
    slim_int len      = 0;

    NF_ENTRY_DBG(("Keyboard_SetText"));

    if (NO_OF_ARGUMENT == in_argc)
    {
        input_text = (slim_char*)in_argv[0];
        if(input_text != NULL)
        {
            APIStrLen(input_text, (USHORT *)&len);
            NetfrontPanel_HideKeyboard();
            NF_ENGINE_API_Front_textEditorSetText(nfc.engine_instance.appEzFront, (void *)KEYINPUT_GetTextEditorArg(), input_text, len);
            NF_ENGINE_API_Front_completeTextInput(nfc.engine_instance.appEzFront);
            NF_DBG(("Keyboard_SetText: input_text[%s]", input_text));
        }
        else
        {
            NF_ERROR_DBG(("Keyboard_SetText: input_text is NULL"));
        }
        ret = SLIM_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("Keyboard_SetInputText:invalid number of in_argc[%d]", in_argc));
    }

    NF_EXIT_DBG(("Keyboard_SetText"));
    return ret;

}

/*****************************************************************************
* Function Name :   Keyboard_Cancel
* Description   :   Method for hiding the userkeyboard
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
Keyboard_Cancel(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                      slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    NF_ENTRY_DBG(("Keyboard_Cancel"));

    NetfrontPanel_HideKeyboard();

    NF_EXIT_DBG(("Keyboard_Cancel"));
    return (SLIM_E_OK);
}

/*****************************************************************************
* Function Name :   Keyboard_IsHD
* Description   :   Method for getting the current resolution
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
Keyboard_IsHD(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
              slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)

{
    slim_int ret = SLIM_E_OK;

    NF_ENTRY_DBG(("Keyboard_IsHD"));

    if(NETFRONTENG_IsHDResolution() == TRUE)
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_true;
    }
    else
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_false;
    }

    NF_EXIT_DBG(("Keyboard_IsHD"));
    return ret;
}

/*****************************************************************************
* Function Name :   Keyboard_IsPwd
* Description   :   Method for getting whether input type is password or not
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int
Keyboard_IsPwd(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
               slim_int in_argc, slim_char **in_argv, TNDCValue *out_value)
{
    slim_int ret    = SLIM_E_OK;

    NF_ENTRY_DBG(("Keyboard_IsPwd"));

    if(f_keyboard_plugin_data.textbox_type == IS_PASSWORD)
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_true;
    }
    else
    {
        out_value->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
        out_value->uBool.fBool = slim_false;
    }

    NF_EXIT_DBG(("Keyboard_IsPwd"));
    return ret;
}

/*****************************************************************************
* Function Name :   Keyboard_GetSTBLang
* Description   :   Method for getting the current STB language
* Parameters    :   NPP            instance    : instance of plugin
*                   TNDCObjectInfo *obj_info    : object information
*                   TNDCMethodInfo *method_info : method information
*                   slim_int       argc        : number of argument
*                   slim_char      **argv      : argumnet list
*                   TNDCValue      *result     : return value of API
* Changes       :
* Returns       :   SLIM_E_OK      : if succesfully handle rerquest
*                   SLIM_E_GENERIC : otherwise
*****************************************************************************/
static slim_int Keyboard_GetSTBLang(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
                                    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int ret           = SLIM_E_OK;
    ISO639 iso639_language = {NF_ERROR_PAGE_DEFAULT_LANGUAGE};
    slim_char lang[KEYBOARD_PLUGIN_MAX_LANG_CHARS] = {0};

    NF_ENTRY_DBG(("Keyboard_GetSTBLang"));

    if (out_result != slim_nil)
    {
        APPMGRGetISO639Language(&iso639_language);
        sprintf((char *)lang, "%c%c%c", iso639_language.lang[0], iso639_language.lang[1],
                iso639_language.lang[2]);
        out_result->uString.fType   = SLIM_NDC_VALUE_TYPE_STRING;
        out_result->uString.fString = String_NewCS(SLIM_C(lang));
    }
    else
    {
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("Keyboard_GetSTBLang"));
    return ret;
}

/*****************************************************************************
* Function Name :   Keyboard_GetValue
* Description   :   This method used to register plugin-object with netfront
* Parameters    :   NPP         instance   : instance of plugin
*                   NPPVariable variable   : plugin variable
*                   void        *ret_value : return value
* Changes       :
* Returns       :   NPError: Error value suggest failure
*                            while NPERR_NO_ERROR suggest success
*****************************************************************************/
static NPError Keyboard_GetValue( NPP instance, NPPVariable variable, void *ret_value)
{
    TNDCMethodInfo method[KEYBOARD_METHOD_MAX];
    TNDCObjectInfo object;
    NPError        nfp_error = NPERR_NO_ERROR;
    slim_int       meth_index = 0;
    slim_int       meth_size = 0;
    slim_pix ndc = slim_pix_nil;

    NF_ENTRY_DBG(("Keyboard_GetValue"));
    NF_PARAM_DBG(("Keyboard_GetValue: instance[%p] variable[%d] ret_value[%p]",
                   instance, variable, ret_value));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        slim_memset(method, 0, sizeof(method));
        slim_memset(&object, 0, sizeof(object));

        meth_size = sizeof(f_keyboard_meth)/sizeof(NF_PLUGIN_METH_FORMAT);

        for (meth_index = 0; (meth_index < meth_size) && (meth_index < KEYBOARD_METHOD_MAX); meth_index++)
        {
            method[meth_index].fMethodName = SLIM_T(f_keyboard_meth[meth_index].meth_name);
            method[meth_index].fMethodProc = f_keyboard_meth[meth_index].fptr;
            method[meth_index].fUserData   = (slim_opaque)f_keyboard_meth[meth_index].meth_id;
        }

        object.fMethodList = method;
        object.fMethods    = SLIM_ARRAYSIZE(method);
        object.fUserData   = (slim_opaque)SLIM_T("object userdata");

        nfp_error = NFWRAP_APA_RegisterNDCObject(instance, &object, &ndc, NFPLUGIN_NDCDeleteCallback);
    }
    else
    {
        nfp_error = NPERR_GENERIC_ERROR;
    }

    NF_DBG(("Keyboard_GetValue : err:%d Exit", nfp_error));
    NF_EXIT_DBG(("Keyboard_GetValue"));
    return nfp_error;
}

/*****************************************************************************
* Function Name :   NDS_NF_RegisterKeyboard
* Description   :   Register the Keyboard plugin to netfront engine
* Parameters    :   TNSPlugin *self
* Changes       :
* Returns       :   slim_true : plug-in registeration is succesful
*                   slim_false: unable to register plug-in
*****************************************************************************/
slim_bool NDS_NF_RegisterKeyboard(TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;
    slim_bool       nfp_status   = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterKeyboard"));
    NF_PARAM_DBG(("NDS_NF_RegisterKeyboard: self[%p]", self));


    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (slim_nil != self)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;

        plugin_class.fName         = String_NewCS(SLIM_T("Keyboard"));
        plugin_class.fDescription  = String_NewCS(SLIM_T("it shows virtual keyboard"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("Application/NDS-JS-EXT-Keyboard"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("Keyboard"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("Keyboard"));

        plugin_class.fClassInitProc      = Keyboard_InitializeClass;
        plugin_class.fClassFinProc       = Keyboard_FinalizeClass;

        plugin_class.fNPPFuncs.version   = KEYBOARD_PLUGIN_VERSION;
        plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);

        plugin_class.fNPPFuncs.newp      = Keyboard_New;
        plugin_class.fNPPFuncs.destroy   = Keyboard_Destroy;

        plugin_class.fNPPFuncs.getvalue  = Keyboard_GetValue;
        plugin_class.fNPPFuncs.event     = Keyboard_HandleEvent;
        plugin_class.fNPPFuncs.setwindow = Keyboard_SetWindow;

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
                NF_ERROR_DBG(("NDS_NF_RegisterKeyboard: TNSPlugin_RegisterClass failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterKeyboard: NULL value passed to plugin_class member(s)"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterKeyboard: self is NULL"));
    }

    NF_DBG(("NDS_NF_RegisterKeyboard: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterKeyboard"));
    return(nfp_status);
}

/*****************************************************************************
*
* Function Name :   KEYBOARD_Handler
* Description   :   call-back function to handle keyboard trigger event.
* Parameters    :
* Changes       :
* Returns       :   STATUS
*                    OK : if event is consumed by application call-back function
*                    ERROR: otherwise.
*
*****************************************************************************/
void KEYBOARD_Handler(void)
{
    NF_ENTRY_DBG(("KEYBOARD_Handler"));

    if(f_keyboard_plugin_data.instance)
    {
        APA_DispatchEvent(f_keyboard_plugin_data.instance, &(f_keyboard_plugin_data.onActive), NULL, 0);
        NF_DBG(("KEYBOARD_Handler: APA_DispatchEvent is successful"));
    }
    else
    {
        NF_ERROR_DBG(("KEYBOARD_Handler:instance is null"));
    }

    NF_EXIT_DBG(("KEYBOARD_Handler"));
}

slim_bool KEYBOARD_Activate(NF_ENGINE_DATA_TYPE_EPanel self, void* arg, NF_ENGINE_DATA_TYPE_EFepParam *in_param)
{
    slim_char bufmsg[MSG_MAX_LENGTH];
    slim_int  buf_len               = MSG_MAX_LENGTH;
    TPLPlate* focused_target        = slim_nil;
    TPWSContext * tPwscontext       = slim_nil;
    TBrowserWindow* browser_window  = slim_nil;

    NF_ENTRY_DBG(("Keyboard_GetText"));
    browser_window = NF_ENGINE_API_Panel_getBrowserWindow(f_hezpanel);
    if (browser_window != NULL)
    {
        tPwscontext = browser_window->fPlateWindowContext;
        if(tPwscontext != NULL)
        {
            focused_target = TPL_GetFocusedTarget((TPL *)tPwscontext->fImplementation);
            KEYINPUT_SetTextEditorArg(focused_target);
        }
    }
    memset(bufmsg, 0, buf_len);
    NF_ENGINE_API_Front_textEditorGetText(self, (void*)KEYINPUT_GetTextEditorArg(), bufmsg, &buf_len);
    if(bufmsg[0] == '\0')
    buf_len = 0;
    if (buf_len > 0)
    {
        f_keyboard_plugin_data.bufmsg  = (slim_char *)NetfrontMemory_Malloc(sizeof(slim_char) * buf_len);
    }
    else
    {
        f_keyboard_plugin_data.bufmsg = NULL;
    }
    if(f_keyboard_plugin_data.bufmsg != NULL)
    {
        APIStrCpy(f_keyboard_plugin_data.bufmsg, bufmsg);
    }
    if(in_param != slim_nil)
    {
        if(in_param->fTemplate != slim_nil)
        {
            f_keyboard_plugin_data.textbox_type   = in_param->fTextBoxCompoType;
            f_keyboard_plugin_data.input_ptr      = in_param->fFormInputCtrl;
            NetfrontPanel_ShowKeyboard();
            APISetMarkerEvent(MARKER_EV_KEYBOARD_TRIGGER);
        }
        else
        {
            NF_DBG(("KEYBOARD_Activate: in_param->fTemplate is NULL"));
        }
    }
    else
    {
        NF_DBG(("KEYBOARD_Activate: in_param is NULL"));
    }
    NF_EXIT_DBG(("KEYBOARD_Activate"));
    return (slim_false);
}


