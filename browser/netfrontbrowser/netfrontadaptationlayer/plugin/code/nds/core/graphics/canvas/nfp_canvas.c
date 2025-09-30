/*******************************************************************************
*  Copyright(c) 2000 : NDS Ltd.
*
*  P R O P R I E T A R Y    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd.
*  without whose prior written permission its contents must not be published,
*  adapted or reproduced in any form or disclosed or issued to any third party.
*
********************************************************************************
*
*  Project Name     : Netfront Browser
*  Task/Module Name : Plugin - Canvas factory
*  File Name        : nfp_canvas.c
*  Author           : sasikumard
*
*  Description      :
*
********************************************************************************
*
*  Last Modification (Ref. PVCS for Modification History)
*  ------------------------------------------------------
*
*
*******************************************************************************/

#include <string.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif

#include "apitype.h"
#include "apiinit.h"
#include "apigui.h"

#include "api_dvci.h"
#include "davinciapi.h"

#include "nfengine.h"

#include "netappdef.h"
#include "nfmem.h"
#include "nffile.h"
#include "netfrontpanel.h"
#include "nfwavepeer.h"
#include "nfplugin.h"
#include "nfutil.h"
#include "netfrontdebug.h"


#ifdef NF_DEBUG
    #define NF_DBG(_msg_)   NF_CANVAS_DBG(_msg_)
#else
    #define NF_DBG(_msg_)
#endif /* NF_DEBUG */

#define CANVAS_PLUGIN_VERSION               1
#define CANVAS_EVENT_ON_STATE_CHANGE        "onStateChange"
#define CANVAS_IMAGE_URL_MAX_LENGTH         256

#define CANVAS_UCS_CONVERSION_BUF_MAX_LEN   512


typedef enum _CANVAS_PLUGIN_METH
{
      /* 00 */ CANVAS_PLUGIN_METH_CREATE_CANVAS
    , /* 01 */ CANVAS_PLUGIN_METH_GET_NEXT_CB_CANVAS_NDC_OBJ
    , /* 02 */ CANVAS_PLUGIN_METH_ENABLE_EVENT_POST
    , /* 03 */ CANVAS_PLUGIN_METH_MAX

} CANVAS_PLUGIN_METH;


typedef enum _CANVAS_NDC_OBJ_METH
{
      /* 00 */ CANVAS_NDC_OBJ_METH_GET_CANVAS_NAT_REF
    , /* 01 */ CANVAS_NDC_OBJ_METH_GET_CANVAS_STATE
    , /* 02 */ CANVAS_NDC_OBJ_METH_BLIT
    , /* 03 */ CANVAS_NDC_OBJ_METH_SET_COLOR
    , /* 04 */ CANVAS_NDC_OBJ_METH_FILL_RECT
    , /* 05 */ CANVAS_NDC_OBJ_METH_CLEAR_RECT
    , /* 06 */ CANVAS_NDC_OBJ_METH_DRAW_LINE
    , /* 07 */ CANVAS_NDC_OBJ_METH_SET_FONT
    , /* 08 */ CANVAS_NDC_OBJ_METH_SET_FONT_BG_COLOR
    , /* 09 */ CANVAS_NDC_OBJ_METH_DRAW_TEXT
    , /* 10 */ CANVAS_NDC_OBJ_METH_DESTROY_CANVAS
    , /* 11 */ CANVAS_NDC_OBJ_METH_MAX

} CANVAS_NDC_OBJ_METH;


typedef enum _NFP_CANVAS_STATE
{
      /* 00 */ NFP_CANVAS_STATE_OK
    , /* 01 */ NFP_CANVAS_STATE_IMAGE_ACQUIRED
    , /* 02 */ NFP_CANVAS_STATE_IMAGE_NOT_ACQUIRED
    , /* 03 */ NFP_CANVAS_STATE_PROGRESS
    , /* 04 */ NFP_CANVAS_STATE_NO_MEMORY
    , /* 05 */ NFP_CANVAS_STATE_ERROR

} NFP_CANVAS_STATE;


typedef struct _CANVAS_PLUGIN_INFO
{
    struct _CANVAS_NAT_REF    *canvas_nat_ref_head;
    struct _CANVAS_NAT_CB_REF *canvas_nat_cb_ref_head;
    struct _CANVAS_NAT_CB_REF *canvas_nat_cb_ref_tail;

    NPP               plugin_instance;

    TNDCEventListener event_listener;
    BOOLEAN           is_event_post_enabled;

} CANVAS_PLUGIN_INFO;


typedef struct _CANVAS_NAT_REF
{
    struct _CANVAS_NAT_REF *prev;
    struct _CANVAS_NAT_REF *next;

    slim_opaque      canvas_ndc_obj;

    DavinciCanvas    *davinci_canvas;
    DavinciFont      *davinci_font;

    UBYTE            *image_data,
                     image_url[CANVAS_IMAGE_URL_MAX_LENGTH];

    NFP_CANVAS_STATE canvas_state;

    ULONG            image_data_length;
    slim_int         file_desc;

} CANVAS_NAT_REF;


typedef struct _CANVAS_NAT_CB_REF
{
    struct _CANVAS_NAT_CB_REF *next;
    CANVAS_NAT_REF            *canvas_nat_ref;

} CANVAS_NAT_CB_REF;


/*{{{ Plugin class functions */
static slim_bool CANVAS_InitializeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static void CANVAS_FinalizeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class);

static NPError CANVAS_New(_in_ NPMIMEType mime_type, _in_ NPP instance, _in_ uint16 mode,
    _in_ int16 argc, _in_ char *argn[], _in_ char *argv[], _in_ NPSavedData *saved_data);

static NPError CANVAS_Destroy(_in_ NPP instance, _in_ NPSavedData **saved_data);

static NPError CANVAS_GetValue(
    _in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value);

static NPError CANVAS_SetWindow(_in_ NPP instance, _in_ NPWindow *window);

static int16 CANVAS_HandleEvent(_in_ NPP instance, _in_ void *event);
/*}}}*/


/*{{{ Canvas specific methods */
slim_int CANVAS_CreateCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_GetNextCbCanvasNdcObj(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_EnableEventPost(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Canvas object specific methods */
static void CANVAS_NDCDeleteCallback(_in_ TNSPlugin *self, _in_ slim_pix object_pix);

slim_int CANVAS_GetCanvasNatRef(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_GetCanvasState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_Blit(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_SetColor(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_FillRect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_ClearRect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_DrawLine(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_SetFont(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_SetFontBgColor(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_DrawText(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);

slim_int CANVAS_DestroyCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result);
/*}}}*/


/*{{{ Internal functions */
static void FlushCanvasPluginInfo(void);

static BOOLEAN IsValidCanvasNatRef(_in_ CANVAS_NAT_REF *canvas_nat_ref);

static CANVAS_NAT_REF* CreateCanvasNatRef(void);

static BOOLEAN DestroyCanvasNatRef(_in_ CANVAS_NAT_REF *canvas_nat_ref, BOOLEAN is_force_destroy);

static void SendCanvasStateChangeEvent(void);

static BOOLEAN IsCanvasNatRefPresentInCbList(_in_ CANVAS_NAT_REF *canvas_nat_ref);

static CANVAS_NAT_CB_REF* AddToCanvasNatCallbackRef(_in_ CANVAS_NAT_REF *canvas_nat_ref);

static void RemoveCanvasNatCallbackRef(_in_ CANVAS_NAT_CB_REF *canvas_nat_cb_ref);

static slim_int CreateCanvas(_in_ NPP instance, _in_ slim_char *image_url,
    _in_ LONG width, _in_ LONG height, _out_ CANVAS_NAT_REF *canvas_nat_ref);

static STATUS OFSObjectStatusHandler(_in_ void *meta_data, _in_ BOOLEAN object_status);

static slim_int CreateCanvasBasedOnImageData(
    _in_out_ CANVAS_NAT_REF *canvas_nat_ref, _in_ BOOLEAN object_status);

static void DoFileCloseAndFreeImageData(_in_out_ CANVAS_NAT_REF *canvas_nat_ref);

static BOOLEAN ConvertStringToUniCode(_in_ UBYTE *utf8_str, _in_ USHORT utf8_str_length, _out_ UBYTE *unicode_str);
/*}}}*/


static CANVAS_PLUGIN_INFO f_canvas_plugin_info;

static NF_PLUGIN_METH_FORMAT f_canvas_plugin_methods[] =
{
      {(BYTE *)"createCanvas",          CANVAS_PLUGIN_METH_CREATE_CANVAS,              CANVAS_CreateCanvas,          3}
    , {(BYTE *)"getNextCbCanvasNdcObj", CANVAS_PLUGIN_METH_GET_NEXT_CB_CANVAS_NDC_OBJ, CANVAS_GetNextCbCanvasNdcObj, 0}
    , {(BYTE *)"enableEventPost",       CANVAS_PLUGIN_METH_ENABLE_EVENT_POST,          CANVAS_EnableEventPost,       0}
};

static NF_PLUGIN_METH_FORMAT f_canvas_ndc_obj_methods[] =
{
      {(BYTE *)"getCanvasNatRef", CANVAS_NDC_OBJ_METH_GET_CANVAS_NAT_REF, CANVAS_GetCanvasNatRef, 0}
    , {(BYTE *)"getCanvasState",  CANVAS_NDC_OBJ_METH_GET_CANVAS_STATE,   CANVAS_GetCanvasState,  0}
    , {(BYTE *)"blit",            CANVAS_NDC_OBJ_METH_BLIT,               CANVAS_Blit,            10}
    , {(BYTE *)"setColor",        CANVAS_NDC_OBJ_METH_SET_COLOR,          CANVAS_SetColor,        4}
    , {(BYTE *)"fillRect",        CANVAS_NDC_OBJ_METH_FILL_RECT,          CANVAS_FillRect,        4}
    , {(BYTE *)"clearRect",       CANVAS_NDC_OBJ_METH_CLEAR_RECT,         CANVAS_ClearRect,       4}
    , {(BYTE *)"drawLine",        CANVAS_NDC_OBJ_METH_DRAW_LINE,          CANVAS_DrawLine,        4}
    , {(BYTE *)"setFont",         CANVAS_NDC_OBJ_METH_SET_FONT,           CANVAS_SetFont,         2}
    , {(BYTE *)"setFontBgColor",  CANVAS_NDC_OBJ_METH_SET_FONT_BG_COLOR,  CANVAS_SetFontBgColor,  4}
    , {(BYTE *)"drawText",        CANVAS_NDC_OBJ_METH_DRAW_TEXT,          CANVAS_DrawText,        3}
    , {(BYTE *)"destroyCanvas",   CANVAS_NDC_OBJ_METH_DESTROY_CANVAS,     CANVAS_DestroyCanvas,   0}
};

static USHORT f_canvas_ucs_conversion_buf[CANVAS_UCS_CONVERSION_BUF_MAX_LEN + 1] = {0};


slim_bool NDS_NF_RegisterCanvas(_in_ TNSPlugin *self)
{
    TNSPlugin_Class plugin_class;
    slim_bool       nfp_status   = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterCanvas"));
    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));

    if (slim_nil != self)
    {
        plugin_class.fSize               = sizeof(TNSPlugin_Class);
        plugin_class.fName               = String_NewCS(SLIM_T(PLUGIN_NAME_CANVAS));
        plugin_class.fDescription        = String_NewCS(SLIM_T(PLUGIN_NAME_CANVAS));

        plugin_class.fMIMEType           = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_CANVAS));
        plugin_class.fSuffixes           = String_NewCS(SLIM_T(PLUGIN_SUFFIX_CANVAS));
        plugin_class.fFileOpenName       = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_CANVAS));

        plugin_class.fClassInitProc      = CANVAS_InitializeClass;
        plugin_class.fClassFinProc       = CANVAS_FinalizeClass;

        plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version   = CANVAS_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = CANVAS_New;
        plugin_class.fNPPFuncs.destroy   = CANVAS_Destroy;
        plugin_class.fNPPFuncs.getvalue  = CANVAS_GetValue;
        plugin_class.fNPPFuncs.setwindow = CANVAS_SetWindow;
        plugin_class.fNPPFuncs.event     = CANVAS_HandleEvent;

        if ((slim_nil != plugin_class.fName) && (slim_nil != plugin_class.fDescription)
            && (slim_nil != plugin_class.fMIMEType) && (slim_nil != plugin_class.fSuffixes)
            && (slim_nil != plugin_class.fFileOpenName))
        {
            nfp_status = TNSPlugin_RegisterClass(self, &plugin_class);
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterCanvas: plugin_class is having NULL string"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterCanvas: self is NULL"));
    }

    if (slim_true == nfp_status)
    {
        NF_DBG(("NDS_NF_RegisterCanvas: MIME type [%s] success", PLUGIN_MIMETYPE_CANVAS));
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterCanvas: MIME type [%s] failed", PLUGIN_MIMETYPE_CANVAS));
    }

    NF_DBG(("NDS_NF_RegisterCanvas: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterCanvas"));
    return nfp_status;
}


void* CANVAS_GetDavinciCanvasFromNatRef(_in_ void *native_ref)
{
    CANVAS_NAT_REF *canvas_nat_ref = (CANVAS_NAT_REF *)native_ref;
    void           *davinci_canvas = NULL;

    NF_ENTRY_DBG(("CANVAS_GetDavinciCanvasFromNatRef"));
    NF_PARAM_DBG(("CANVAS_GetDavinciCanvasFromNatRef: canvas_nat_ref[%p]", canvas_nat_ref));

    if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
    {
        davinci_canvas = canvas_nat_ref->davinci_canvas;
    }

    NF_DBG(("CANVAS_GetDavinciCanvasFromNatRef: davinci_canvas[%p]", davinci_canvas));
    NF_EXIT_DBG(("CANVAS_GetDavinciCanvasFromNatRef"));
    return davinci_canvas;
}


void CANVAS_SendStateChangeEvent(void)
{
    slim_int nfp_status = SLIM_E_GENERIC;

    NF_ENTRY_DBG(("CANVAS_SendStateChangeEvent"));

#ifdef SLIM_CONFIG_DOM
    if (slim_nil != f_canvas_plugin_info.plugin_instance)
    {
        nfp_status = APA_DispatchEvent(
            f_canvas_plugin_info.plugin_instance, &f_canvas_plugin_info.event_listener, slim_nil, 0);

        if (SLIM_E_OK != nfp_status)
        {
            NF_ERROR_DBG(("CANVAS_SendStateChangeEvent: APA_DispatchEvent failed, "
                "nfp_status[%d]", nfp_status));
        }
    }
#endif /* SLIM_CONFIG_DOM */

    NF_EXIT_DBG(("CANVAS_SendStateChangeEvent"));
}


/*******************************************************************************
                            Plugin class functions
*******************************************************************************/
static slim_bool CANVAS_InitializeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    slim_bool nfp_status = slim_true;

    NF_ENTRY_DBG(("CANVAS_InitializeClass"));

    NF_DBG(("CANVAS_InitializeClass: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_InitializeClass"));
    return nfp_status;
}


static void CANVAS_FinalizeClass(
    _in_ TNSPlugin *self, _in_ slim_pix class_pix, _in_ TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("CANVAS_FinalizeClass"));

    NF_EXIT_DBG(("CANVAS_FinalizeClass"));
}


static NPError CANVAS_New(_in_ NPMIMEType mime_type, _in_ NPP instance, _in_ uint16 mode,
    _in_ int16 argc, _in_ char *argn[], _in_ char *argv[], _in_ NPSavedData *saved_data)
{
    NPError  nfp_error     = NPERR_NO_ERROR;
    slim_int nfp_status    = SLIM_E_GENERIC;
    STATUS   status        = ERROR;
    USHORT   string_length = 0;

    NF_ENTRY_DBG(("CANVAS_New"));
    NF_PARAM_DBG(("CANVAS_New: instance[%p]", instance));

    if (slim_nil != f_canvas_plugin_info.plugin_instance)
    {
        NF_DBG(("CANVAS_New: More than one instance is alive"));
    }

    FlushCanvasPluginInfo();
    f_canvas_plugin_info.plugin_instance = instance;

#ifdef SLIM_CONFIG_DOM
    status = APIStrLen((UBYTE *)CANVAS_EVENT_ON_STATE_CHANGE, &string_length);

    if ((OK == status) && (1 < string_length))
    {
        nfp_status = TNDCEventListener_Initialize(&f_canvas_plugin_info.event_listener,
            argc, argn, argv, SLIM_T(CANVAS_EVENT_ON_STATE_CHANGE), (string_length - 1));

        if (SLIM_E_OK != nfp_status)
        {
            NF_ERROR_DBG(("CANVAS_New: TNDCEventListener_Initialize failed, nfp_status[%d]", nfp_status));
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_New: event registration not done, status[%d] string_length[%d]",
            status, string_length));
    }
#endif /* SLIM_CONFIG_DOM */

    NF_DBG(("CANVAS_New: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("CANVAS_New"));
    return nfp_error;
}


static NPError CANVAS_Destroy(_in_ NPP instance, _in_ NPSavedData **saved_data)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("CANVAS_Destroy"));
    NF_PARAM_DBG(("CANVAS_Destroy: instance[%p]", instance));

    FlushCanvasPluginInfo();

    NF_DBG(("CANVAS_Destroy: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("CANVAS_Destroy"));
    return nfp_error;
}


static NPError CANVAS_GetValue(
    _in_ NPP instance, _in_ NPPVariable variable, _out_ void *ret_value)
{
    NPError nfp_error = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("CANVAS_GetValue"));

    if (NPPVpluginNF3DirectConnect == variable)
    {
        nfp_error = NFPLUGIN_RegisterNdcObject(instance, NULL, 0,
            f_canvas_plugin_methods, CANVAS_PLUGIN_METH_MAX, (slim_opaque)SLIM_T("canvas userdata"),
            NFPLUGIN_NDCDeleteCallback);

        if (NPERR_NO_ERROR != nfp_error)
        {
            NF_ERROR_DBG(("CANVAS_GetValue: NFPLUGIN_RegisterNdcObject failed, "
                "nfp_error[%d]", nfp_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_GetValue: variable[%d] is invalid", variable));
    }

    NF_DBG(("CANVAS_GetValue: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("CANVAS_GetValue"));
    return nfp_error;
}


static NPError CANVAS_SetWindow(_in_ NPP instance, _in_ NPWindow *window)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("CANVAS_SetWindow"));

    NF_DBG(("CANVAS_SetWindow: nfp_error[%d]", nfp_error));
    NF_EXIT_DBG(("CANVAS_SetWindow"));
    return nfp_error;
}


static int16 CANVAS_HandleEvent(_in_ NPP instance, _in_ void *event)
{
    int16 nfp_status = slim_true;

    NF_ENTRY_DBG(("CANVAS_HandleEvent"));

    NF_DBG(("CANVAS_HandleEvent: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_HandleEvent"));
    return nfp_status;
}


/*******************************************************************************
                        Canvas specific methods
*******************************************************************************/
slim_int CANVAS_CreateCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF *canvas_nat_ref = NULL;
    slim_int       nfp_status      = SLIM_E_GENERIC;
    LONG           width           = 0,
                   height          = 0;
    NPError        nfp_error       = NPERR_GENERIC_ERROR;

    NF_ENTRY_DBG(("CANVAS_CreateCanvas"));

    if ((slim_nil != instance) && (slim_nil != result)
        && NFPLUGIN_IsValidJsParams(f_canvas_plugin_methods[CANVAS_PLUGIN_METH_CREATE_CANVAS].argc, argc, argv))
    {
        width  = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
        height = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);

        NF_PARAM_DBG(("CANVAS_CreateCanvas: image_url[%s] width[%ld] height[%ld]",
            argv[0], width, height));

        if ((0 != strcmp("null", (char *)argv[0])) || ((0 < width) && (0 < height)))
        {
            canvas_nat_ref = CreateCanvasNatRef();

            if (NULL != canvas_nat_ref)
            {
                nfp_error = NFPLUGIN_NewNdcObject(instance, NULL, 0,
                    f_canvas_ndc_obj_methods, CANVAS_NDC_OBJ_METH_MAX, (slim_opaque)canvas_nat_ref,
                    CANVAS_NDCDeleteCallback, result);

                if (NPERR_NO_ERROR == nfp_error)
                {
                    nfp_status = CreateCanvas(instance, argv[0], width, height, canvas_nat_ref);
                }
                else
                {
                    NF_ERROR_DBG(("CANVAS_CreateCanvas: NFPLUGIN_NewNdcObject failed, "
                        "nfp_error[%d]", nfp_error));
                }
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_CreateCanvas: canvas_nat_ref is NULL"));
            }
        }
        else
        {
            NF_ERROR_DBG(("CANVAS_CreateCanvas: Invalid arg(s)"));
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_CreateCanvas: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (SLIM_E_OK == nfp_status)
    {
        result->uObject.fType          = SLIM_NDC_VALUE_TYPE_OBJECT;
        canvas_nat_ref->canvas_ndc_obj = result->uObject.fObject;

        NF_DBG(("CANVAS_CreateCanvas: SLIM_NDC_VALUE_TYPE_OBJECT, canvas_ndc_obj[%p]",
            canvas_nat_ref->canvas_ndc_obj));
    }
    else
    {
        if (slim_nil != result)
        {
            result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
        else
        {
            NF_ERROR_DBG(("CANVAS_CreateCanvas: result is NULL"));
        }

        NF_DBG(("CANVAS_CreateCanvas: SLIM_NDC_VALUE_TYPE_UNDEFINED"));

        if (NULL != canvas_nat_ref)
        {
            DestroyCanvasNatRef(canvas_nat_ref, TRUE);
            canvas_nat_ref = NULL;
        }
    }

    nfp_status = SLIM_E_OK;

    NF_DBG(("CANVAS_CreateCanvas: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_CreateCanvas"));
    return nfp_status;
}


slim_int CANVAS_GetNextCbCanvasNdcObj(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_CB_REF *next_canvas_nat_cb_ref = NULL;
    slim_opaque       canvas_ndc_obj          = slim_nil;
    slim_int          nfp_status              = SLIM_E_GENERIC;
    BOOLEAN           is_valid_canvas_nat_ref = FALSE;

    NF_ENTRY_DBG(("CANVAS_GetNextCbCanvasNdcObj"));

    if ((slim_nil != instance) && (slim_nil != result)
        && NFPLUGIN_IsValidJsParams(f_canvas_plugin_methods[CANVAS_PLUGIN_METH_GET_NEXT_CB_CANVAS_NDC_OBJ].argc, argc, argv))
    {
        while (NULL != f_canvas_plugin_info.canvas_nat_cb_ref_head)
        {
            canvas_ndc_obj          = f_canvas_plugin_info.canvas_nat_cb_ref_head->canvas_nat_ref->canvas_ndc_obj;
            next_canvas_nat_cb_ref  = f_canvas_plugin_info.canvas_nat_cb_ref_head->next;
            is_valid_canvas_nat_ref = IsValidCanvasNatRef(
                f_canvas_plugin_info.canvas_nat_cb_ref_head->canvas_nat_ref);

            RemoveCanvasNatCallbackRef(f_canvas_plugin_info.canvas_nat_cb_ref_head);
            f_canvas_plugin_info.canvas_nat_cb_ref_head = next_canvas_nat_cb_ref;

            if (TRUE == is_valid_canvas_nat_ref)
            {
                nfp_status = SLIM_E_OK;

                result->uObject.fType   = SLIM_NDC_VALUE_TYPE_OBJECT;
                result->uObject.fObject = canvas_ndc_obj;

                NF_DBG(("CANVAS_GetNextCbCanvasNdcObj: SLIM_NDC_VALUE_TYPE_OBJECT, canvas_ndc_obj[%p]",
                    canvas_ndc_obj));
                break;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_GetNextCbCanvasNdcObj: Invalid arg(s), argc[%d]", argc));
    }

    if (SLIM_E_OK != nfp_status)
    {
        /* head node will be NULL, if there is no callback */
        if (NULL == f_canvas_plugin_info.canvas_nat_cb_ref_head)
        {
            f_canvas_plugin_info.canvas_nat_cb_ref_tail = NULL;
        }

        if (slim_nil != result)
        {
            result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
        else
        {
            NF_ERROR_DBG(("CANVAS_GetNextCbCanvasNdcObj: result is NULL"));
        }

        NF_DBG(("CANVAS_GetNextCbCanvasNdcObj: SLIM_NDC_VALUE_TYPE_UNDEFINED"));
    }

    nfp_status = SLIM_E_OK;

    NF_DBG(("CANVAS_GetNextCbCanvasNdcObj: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_GetNextCbCanvasNdcObj"));
    return nfp_status;
}


slim_int CANVAS_EnableEventPost(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;

    NF_ENTRY_DBG(("CANVAS_EnableEventPost"));

    if ((slim_nil != instance)
        && NFPLUGIN_IsValidJsParams(f_canvas_plugin_methods[CANVAS_PLUGIN_METH_ENABLE_EVENT_POST].argc, argc, argv))
    {
        f_canvas_plugin_info.is_event_post_enabled = TRUE;

        if (NULL != f_canvas_plugin_info.canvas_nat_cb_ref_head)
        {
            SendCanvasStateChangeEvent();
        }

        nfp_meth_status = NFP_METH_E_OK;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_EnableEventPost: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_EnableEventPost: result is NULL"));
    }

    NF_DBG(("CANVAS_EnableEventPost: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_EnableEventPost"));
    return nfp_status;
}


/*******************************************************************************
                        Canvas object specific methods
*******************************************************************************/
static void CANVAS_NDCDeleteCallback(_in_ TNSPlugin *self, _in_ slim_pix object_pix)
{
    TNSPlugin_NDCObject *ndc_object     = slim_nil;
    CANVAS_NAT_REF      *canvas_nat_ref = NULL;

    NF_ENTRY_DBG(("CANVAS_NDCDeleteCallback"));

    ndc_object = TNSPlugin_LocateItem(self, object_pix);

    canvas_nat_ref = (CANVAS_NAT_REF *)ndc_object->fUserData;

    if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
    {
        DestroyCanvasNatRef(canvas_nat_ref, TRUE);
    }

    TNSPlugin_UnlocateItem(self, object_pix);

    NF_EXIT_DBG(("CANVAS_NDCDeleteCallback"));
}


slim_int CANVAS_GetCanvasNatRef(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF *canvas_nat_ref = slim_nil;
    slim_int       native_ref      = 0,
                   nfp_status      = SLIM_E_OK;

    NF_ENTRY_DBG(("CANVAS_GetCanvasNatRef"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_GET_CANVAS_NAT_REF].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            native_ref = (slim_int)canvas_nat_ref;
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_GetCanvasNatRef: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = native_ref;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_GetCanvasNatRef: result is NULL"));
    }

    NF_DBG(("CANVAS_GetCanvasNatRef: native_ref[0x%x] nfp_status[%d]", native_ref, nfp_status));
    NF_EXIT_DBG(("CANVAS_GetCanvasNatRef"));
    return nfp_status;
}


slim_int CANVAS_GetCanvasState(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF   *canvas_nat_ref = slim_nil;
    NFP_CANVAS_STATE canvas_state    = NFP_CANVAS_STATE_ERROR;
    slim_int         nfp_status      = SLIM_E_OK;

    NF_ENTRY_DBG(("CANVAS_GetCanvasState"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_GET_CANVAS_STATE].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            canvas_state = canvas_nat_ref->canvas_state;
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_GetCanvasState: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = canvas_state;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_GetCanvasState: result is NULL"));
    }

    NF_DBG(("CANVAS_GetCanvasState: canvas_state[%d] nfp_status[%d]", canvas_state, nfp_status));
    NF_EXIT_DBG(("CANVAS_GetCanvasState"));
    return nfp_status;
}


slim_int CANVAS_Blit(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref     = slim_nil,
                    *src_canvas_nat_ref = NULL;
    RECT_AREA       input_rect          = {0},
                    output_rect         = {0};
    NFP_METH_STATUS nfp_meth_status     = NFP_METH_E_GENERIC;
    slim_int        nfp_status          = SLIM_E_OK;
    STATUS          status              = ERROR;
    UBYTE           alpha               = 255;

    NF_ENTRY_DBG(("CANVAS_Blit"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_BLIT].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            src_canvas_nat_ref = (CANVAS_NAT_REF *)slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);

            input_rect.xpos    = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            input_rect.ypos    = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
            input_rect.width   = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);
            input_rect.height  = slim_ss_atoi(argv[4], slim_strlen(argv[4]), slim_nil, slim_nil);

            output_rect.xpos   = slim_ss_atoi(argv[5], slim_strlen(argv[5]), slim_nil, slim_nil);
            output_rect.ypos   = slim_ss_atoi(argv[6], slim_strlen(argv[6]), slim_nil, slim_nil);
            output_rect.width  = slim_ss_atoi(argv[7], slim_strlen(argv[7]), slim_nil, slim_nil);
            output_rect.height = slim_ss_atoi(argv[8], slim_strlen(argv[8]), slim_nil, slim_nil);

            alpha              = slim_ss_atoi(argv[9], slim_strlen(argv[9]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_Blit: src_canvas_nat_ref[%p] input_rect[%ld %ld %ld %ld] "
                "output_rect[%ld %ld %ld %ld] alpha[%d]",
                src_canvas_nat_ref, input_rect.xpos, input_rect.ypos, input_rect.width, input_rect.height,
                output_rect.xpos, output_rect.ypos, output_rect.width, output_rect.height, alpha));

            if (TRUE == IsValidCanvasNatRef(src_canvas_nat_ref))
            {
                status = APIDavinci_Blit(canvas_nat_ref->davinci_canvas,
                    output_rect.xpos, output_rect.ypos, (output_rect.xpos + output_rect.width - 1),
                    (output_rect.ypos + output_rect.height - 1), src_canvas_nat_ref->davinci_canvas,
                    input_rect.xpos, input_rect.ypos, (input_rect.xpos + input_rect.width - 1),
                    (input_rect.ypos + input_rect.height - 1), alpha, BLITMODE_ADJUST_ALPHA);

                if (OK == status)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("CANVAS_Blit: APIDavinci_Blit failed, status[%d]", status));
                }
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_Blit: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_Blit: result is NULL"));
    }

    NF_DBG(("CANVAS_Blit: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_Blit"));
    return nfp_status;
}


slim_int CANVAS_SetColor(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    ULONG           argb            = 0;
    STATUS          status          = ERROR;

    NF_ENTRY_DBG(("CANVAS_SetColor"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_SET_COLOR].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            argb  = (slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil) << 24);
            argb |= (slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil) << 16);
            argb |= (slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil) << 8);
            argb |= slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_SetColor: argb[%x]", (unsigned int)argb));

            status = APIDavinci_SetGraphicColorRGBA(canvas_nat_ref->davinci_canvas, argb);

            if (OK == status)
            {
                status = APIDavinci_SetBrushColorRGBA(canvas_nat_ref->davinci_canvas, argb);

                if (OK == status)
                {
                    status = APIDavinci_SetTextColorRGBA(canvas_nat_ref->davinci_canvas, argb);

                    if (OK == status)
                    {
                        nfp_meth_status = NFP_METH_E_OK;
                    }
                    else
                    {
                        NF_ERROR_DBG(("CANVAS_SetColor: APIDavinci_SetTextColorRGBA failed, status[%d]", status));
                    }
                }
                else
                {
                    NF_ERROR_DBG(("CANVAS_SetColor: APIDavinci_SetBrushColorRGBA failed, status[%d]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_SetColor: APIDavinci_SetGraphicColorRGBA failed, status[%d]", status));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_SetColor: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_SetColor: result is NULL"));
    }

    NF_DBG(("CANVAS_SetColor: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_SetColor"));
    return nfp_status;
}


slim_int CANVAS_FillRect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    RECT_AREA       rect            = {0};
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    STATUS          status          = ERROR;

    NF_ENTRY_DBG(("CANVAS_FillRect"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_FILL_RECT].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            rect.xpos   = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);
            rect.ypos   = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            rect.width  = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
            rect.height = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_FillRect: rect[%ld %ld %ld %ld]",
                rect.xpos, rect.ypos, rect.width, rect.height));

            status = APIDavinci_FillRect(canvas_nat_ref->davinci_canvas,
                rect.xpos, rect.ypos, rect.width, rect.height);

            if (OK == status)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_FillRect: APIDavinci_FillRect failed, status[%d]", status));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_FillRect: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_FillRect: result is NULL"));
    }

    NF_DBG(("CANVAS_FillRect: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_FillRect"));
    return nfp_status;
}


slim_int CANVAS_ClearRect(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    RECT_AREA       rect            = {0};
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    STATUS          status          = ERROR;

    NF_ENTRY_DBG(("CANVAS_ClearRect"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_CLEAR_RECT].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            rect.xpos   = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);
            rect.ypos   = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            rect.width  = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
            rect.height = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_ClearRect: rect[%ld %ld %ld %ld]",
                rect.xpos, rect.ypos, rect.width, rect.height));

            status = APIDavinci_ClearRect(canvas_nat_ref->davinci_canvas,
                rect.xpos, rect.ypos, rect.width, rect.height);

            if (OK == status)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_ClearRect: APIDavinci_ClearRect failed, status[%d]", status));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_ClearRect: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_ClearRect: result is NULL"));
    }

    NF_DBG(("CANVAS_ClearRect: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_ClearRect"));
    return nfp_status;
}


slim_int CANVAS_DrawLine(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    LONG            line_x1         = 0,
                    line_y1         = 0,
                    line_x2         = 0,
                    line_y2         = 0;
    STATUS          status          = ERROR;

    NF_ENTRY_DBG(("CANVAS_DrawLine"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_DRAW_LINE].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            line_x1 = slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil);
            line_y1 = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            line_x2 = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);
            line_y2 = slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_DrawLine: start_pos[%ld, %ld] end_pos[%ld, %ld]",
                line_x1, line_y1, line_x2, line_y2));

            status = APIDavinci_DrawLine(canvas_nat_ref->davinci_canvas, line_x1, line_y1, line_x2, line_y2);

            if (OK == status)
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_DrawLine: APIDavinci_DrawLine failed, status[%d]", status));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_DrawLine: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_DrawLine: result is NULL"));
    }

    NF_DBG(("CANVAS_DrawLine: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_DrawLine"));
    return nfp_status;
}


slim_int CANVAS_SetFont(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    LONG            font_size       = 0;
    STATUS          status          = ERROR;

    NF_ENTRY_DBG(("CANVAS_SetFont"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_SET_FONT].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            if (NULL != canvas_nat_ref->davinci_font)
            {
                APIDavinci_DestroyFont(&canvas_nat_ref->davinci_font);
                canvas_nat_ref->davinci_font = NULL;
            }

            font_size = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_SetFont: font_name[%s] font_size[%ld]",
                argv[0], font_size));

            font_size = ((0 >= font_size) ? NETFRONT_DEFAULT_SYSTEM_FONT_SIZE : font_size);

            NF_PARAM_DBG(("CANVAS_SetFont: calculated font_size[%ld]", font_size));

            status = APIDavinci_CreateFont(argv[0], font_size, &canvas_nat_ref->davinci_font);

            if (OK == status)
            {
                status = APIDavinci_SetFont(canvas_nat_ref->davinci_canvas, canvas_nat_ref->davinci_font);

                if (OK == status)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("CANVAS_SetFont: APIDavinci_SetFont failed, status[%d]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_SetFont: APIDavinci_CreateFont failed, status[%d]", status));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_SetFont: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_SetFont: result is NULL"));
    }

    NF_DBG(("CANVAS_SetFont: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_SetFont"));
    return nfp_status;
}


slim_int CANVAS_SetFontBgColor(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    ULONG           argb            = 0;
    STATUS          status          = ERROR;

    NF_ENTRY_DBG(("CANVAS_SetFontBgColor"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_SET_FONT_BG_COLOR].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            argb  = (slim_ss_atoi(argv[0], slim_strlen(argv[0]), slim_nil, slim_nil) << 24);
            argb |= (slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil) << 16);
            argb |= (slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil) << 8);
            argb |= slim_ss_atoi(argv[3], slim_strlen(argv[3]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_SetFontBgColor: argb[%x]", (unsigned int)argb));

            status = APIDavinci_SetTextMode(canvas_nat_ref->davinci_canvas, TEXTMODE_OPAQUE);

            if (OK == status)
            {
                status = APIDavinci_SetTextBackColorRGBA(canvas_nat_ref->davinci_canvas, argb);

                if (OK == status)
                {
                    nfp_meth_status = NFP_METH_E_OK;
                }
                else
                {
                    NF_ERROR_DBG(("CANVAS_SetFontBgColor: APIDavinci_SetTextBackColorRGBA failed, status[%d]", status));
                }
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_SetFontBgColor: APIDavinci_SetTextMode failed, status[%d]", status));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_SetFontBgColor: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_SetFontBgColor: result is NULL"));
    }

    NF_DBG(("CANVAS_SetFontBgColor: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_SetFontBgColor"));
    return nfp_status;
}


slim_int CANVAS_DrawText(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;
    LONG            x               = 0,
                    y               = 0;
    STATUS          status          = ERROR;
    USHORT          utf8_str_length = 0,
                    max_str_length  = 0;
    UBYTE           *unicode_str    = NULL;

    NF_ENTRY_DBG(("CANVAS_DrawText"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_DRAW_TEXT].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            x = slim_ss_atoi(argv[1], slim_strlen(argv[1]), slim_nil, slim_nil);
            y = slim_ss_atoi(argv[2], slim_strlen(argv[2]), slim_nil, slim_nil);

            NF_PARAM_DBG(("CANVAS_DrawText: text[%s] x[%ld] y[%ld]", argv[0], x, y));

            APIStrLen(argv[0], &utf8_str_length);

            if (0 < utf8_str_length)
            {
                /* Assumed that the charset as UTF_8 and adding buffer for prefix
                   and NULL character in unicode format */
                max_str_length = (utf8_str_length + 1 + 1) * 2;
                unicode_str    = NFMEM_Malloc(max_str_length);

                if (NULL != unicode_str)
                {
                    memset(unicode_str, 0, max_str_length);

                    if (TRUE == ConvertStringToUniCode(argv[0], utf8_str_length, unicode_str))
                    {
                        status = APIDavinci_DrawText(canvas_nat_ref->davinci_canvas, unicode_str, x, y);

                        if (OK == status)
                        {
                            nfp_meth_status = NFP_METH_E_OK;
                        }
                        else
                        {
                            NF_ERROR_DBG(("CANVAS_DrawText: APIDavinci_DrawText failed, status[%d]", status));
                        }
                    }

                    NFMEM_Free(unicode_str);
                    unicode_str = NULL;
                }
                else
                {
                    NF_ERROR_DBG(("CANVAS_DrawText: NFMEM_Malloc failed, size[%d]", max_str_length));
                }
            }
            else
            {
                NF_ERROR_DBG(("CANVAS_DrawText: Action not taken, utf8_str_length[%d]", utf8_str_length));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_DrawText: Invalid arg(s), argv[%p] argc[%d]", argv, argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_DrawText: result is NULL"));
    }

    NF_DBG(("CANVAS_DrawText: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_DrawText"));
    return nfp_status;
}


slim_int CANVAS_DestroyCanvas(_in_ NPP instance, _in_ TNDCObjectInfo *obj_info,
    _in_ TNDCMethodInfo *method_info, _in_ slim_int argc, _in_ slim_char **argv, _out_ TNDCValue *result)
{
    CANVAS_NAT_REF  *canvas_nat_ref = slim_nil;
    NFP_METH_STATUS nfp_meth_status = NFP_METH_E_GENERIC;
    slim_int        nfp_status      = SLIM_E_OK;

    NF_ENTRY_DBG(("CANVAS_DestroyCanvas"));

    if ((slim_nil != instance) && (slim_nil != obj_info)
        && NFPLUGIN_IsValidJsParams(f_canvas_ndc_obj_methods[CANVAS_NDC_OBJ_METH_DESTROY_CANVAS].argc, argc, argv))
    {
        canvas_nat_ref = (CANVAS_NAT_REF *)obj_info->fUserData;

        if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
        {
            if (FALSE == DestroyCanvasNatRef(canvas_nat_ref, FALSE))
            {
                nfp_meth_status = NFP_METH_E_OBJ_BUSY;
            }
            else
            {
                nfp_meth_status = NFP_METH_E_OK;
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_DestroyCanvas: Invalid arg(s), argc[%d]", argc));
    }

    if (slim_nil != result)
    {
        result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        result->uInt.fInt  = nfp_meth_status;
    }
    else
    {
        NF_ERROR_DBG(("CANVAS_DestroyCanvas: result is NULL"));
    }

    NF_DBG(("CANVAS_DestroyCanvas: nfp_status[%d]", nfp_status));
    NF_EXIT_DBG(("CANVAS_DestroyCanvas"));
    return nfp_status;
}


/*******************************************************************************
                            Internal functions
*******************************************************************************/
static void FlushCanvasPluginInfo(void)
{
    CANVAS_NAT_REF    *next_canvas_nat_ref    = NULL;
    CANVAS_NAT_CB_REF *next_canvas_nat_cb_ref = NULL;

    if (slim_nil != f_canvas_plugin_info.plugin_instance)
    {
        /*{{{ remove all canvas native reference */
        NF_DBG(("FlushCanvasPluginInfo: removing all canvas native reference"));
        while (NULL != f_canvas_plugin_info.canvas_nat_ref_head)
        {
            next_canvas_nat_ref = f_canvas_plugin_info.canvas_nat_ref_head->next;

            DestroyCanvasNatRef(f_canvas_plugin_info.canvas_nat_ref_head, TRUE);
            f_canvas_plugin_info.canvas_nat_ref_head = next_canvas_nat_ref;
        }
        /*}}}*/

        /*{{{ remove all canvas native callback reference */
        NF_DBG(("FlushCanvasPluginInfo: removing all canvas native callback reference"));
        while (NULL != f_canvas_plugin_info.canvas_nat_cb_ref_head)
        {
            next_canvas_nat_cb_ref = f_canvas_plugin_info.canvas_nat_cb_ref_head->next;

            RemoveCanvasNatCallbackRef(f_canvas_plugin_info.canvas_nat_cb_ref_head);
            f_canvas_plugin_info.canvas_nat_cb_ref_head = next_canvas_nat_cb_ref;
        }

        f_canvas_plugin_info.canvas_nat_cb_ref_tail = NULL;
        /*}}}*/

#ifdef SLIM_CONFIG_DOM
        TNDCEventListener_Finalize(&f_canvas_plugin_info.event_listener);
#endif /* SLIM_CONFIG_DOM */
    }

    memset(&f_canvas_plugin_info, 0, sizeof(CANVAS_PLUGIN_INFO));
    f_canvas_plugin_info.is_event_post_enabled = TRUE;

    NF_DBG(("FlushCanvasPluginInfo: done"));
}


static BOOLEAN IsValidCanvasNatRef(_in_ CANVAS_NAT_REF *native_ref)
{
    CANVAS_NAT_REF *canvas_nat_ref         = f_canvas_plugin_info.canvas_nat_ref_head;
    BOOLEAN        is_valid_canvas_nat_ref = FALSE;

    while (NULL != canvas_nat_ref)
    {
        if (native_ref == canvas_nat_ref)
        {
            is_valid_canvas_nat_ref = TRUE;
            break;
        }

        canvas_nat_ref = canvas_nat_ref->next;
    }

    NF_DBG(("IsValidCanvasNatRef: native_ref[%p] is_valid_canvas_nat_ref[%d]",
        native_ref, is_valid_canvas_nat_ref));

    return is_valid_canvas_nat_ref;
}


static CANVAS_NAT_REF* CreateCanvasNatRef(void)
{
    CANVAS_NAT_REF *canvas_nat_ref = NULL;
    slim_int       size            = sizeof(CANVAS_NAT_REF);

    canvas_nat_ref = (CANVAS_NAT_REF *)NFMEM_Malloc(size);

    if (NULL != canvas_nat_ref)
    {
        memset(canvas_nat_ref, 0, size);

        canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_ERROR;
        canvas_nat_ref->file_desc    = FILE_OPEN_ERROR;

        canvas_nat_ref->prev         = NULL;
        canvas_nat_ref->next         = f_canvas_plugin_info.canvas_nat_ref_head;

        if (NULL != f_canvas_plugin_info.canvas_nat_ref_head)
        {
            f_canvas_plugin_info.canvas_nat_ref_head->prev = canvas_nat_ref;
        }

        f_canvas_plugin_info.canvas_nat_ref_head = canvas_nat_ref;
    }
    else
    {
        NF_ERROR_DBG(("CreateCanvasNatRef: NFMEM_Malloc failed, size[%d]", size));
    }

    NF_DBG(("CreateCanvasNatRef: canvas_nat_ref[%p]", canvas_nat_ref));
    return canvas_nat_ref;
}


static BOOLEAN DestroyCanvasNatRef(_in_ CANVAS_NAT_REF *canvas_nat_ref, BOOLEAN is_force_destroy)
{
    BOOLEAN is_canvas_nat_ref_ideal = TRUE;

    if (NULL != canvas_nat_ref)
    {
#ifdef FEATURE_ANIMAGIK_V3
        is_canvas_nat_ref_ideal = ANIMAGIK_CanvasDestroyHandler(canvas_nat_ref, is_force_destroy);
#endif /* FEATURE_ANIMAGIK_V3 */

        if ((TRUE == is_force_destroy) || (TRUE == is_canvas_nat_ref_ideal))
        {
            if (NULL != canvas_nat_ref->prev)
            {
                canvas_nat_ref->prev->next = canvas_nat_ref->next;
            }
            else
            {
                f_canvas_plugin_info.canvas_nat_ref_head = canvas_nat_ref->next;
            }

            if (NULL != canvas_nat_ref->next)
            {
                canvas_nat_ref->next->prev = canvas_nat_ref->prev;
            }

            DoFileCloseAndFreeImageData(canvas_nat_ref);

            if (NULL != canvas_nat_ref->davinci_font)
            {
                APIDavinci_DestroyFont(&canvas_nat_ref->davinci_font);
            }

            if (NULL != canvas_nat_ref->davinci_canvas)
            {
                APIDavinci_DestroyCanvas(&canvas_nat_ref->davinci_canvas);
            }

            memset(canvas_nat_ref, 0, sizeof(CANVAS_NAT_REF));

            NF_DBG(("DestroyCanvasNatRef: removing canvas_nat_ref[%p] from list", canvas_nat_ref));

            NFMEM_Free(canvas_nat_ref);
            canvas_nat_ref = NULL;
        }
        else
        {
            NF_ERROR_DBG(("DestroyCanvasNatRef: Action not taken, canvas is busy; "
                "is_force_destroy[%d]", is_force_destroy));
        }
    }
    else
    {
        NF_ERROR_DBG(("DestroyCanvasNatRef: canvas_nat_ref is NULL"));
    }

    NF_DBG(("DestroyCanvasNatRef: is_canvas_nat_ref_ideal[%d]", is_canvas_nat_ref_ideal));
    return is_canvas_nat_ref_ideal;
}


static void SendCanvasStateChangeEvent(void)
{
    if (TRUE == f_canvas_plugin_info.is_event_post_enabled)
    {
        APISetMarkerEvent(MARKER_NETFRONT_CANVAS_STATE_CHANGE);
        NF_DBG(("SendCanvasStateChangeEvent: MARKER_NETFRONT_CANVAS_STATE_CHANGE done"));

        f_canvas_plugin_info.is_event_post_enabled = FALSE;
    }
    else
    {
        NF_DBG(("SendCanvasStateChangeEvent: Action not taken, is_event_post_enabled[%d]",
            f_canvas_plugin_info.is_event_post_enabled));
    }
}


static BOOLEAN IsCanvasNatRefPresentInCbList(_in_ CANVAS_NAT_REF *canvas_nat_ref)
{
    CANVAS_NAT_CB_REF *canvas_nat_cb_ref            = f_canvas_plugin_info.canvas_nat_cb_ref_head;
    BOOLEAN           is_nat_ref_present_in_cb_list = FALSE;

    while (NULL != canvas_nat_cb_ref)
    {
        if (canvas_nat_ref == canvas_nat_cb_ref->canvas_nat_ref)
        {
            is_nat_ref_present_in_cb_list = TRUE;
            break;
        }

        canvas_nat_cb_ref = canvas_nat_cb_ref->next;
    }

    NF_DBG(("IsCanvasNatRefPresentInCbList: is_nat_ref_present_in_cb_list[%d]",
        is_nat_ref_present_in_cb_list));

    return is_nat_ref_present_in_cb_list;
}


static CANVAS_NAT_CB_REF* AddToCanvasNatCallbackRef(_in_ CANVAS_NAT_REF *canvas_nat_ref)
{
    CANVAS_NAT_CB_REF *canvas_nat_cb_ref = NULL;
    slim_int          size               = sizeof(CANVAS_NAT_CB_REF);

    if (FALSE == IsCanvasNatRefPresentInCbList(canvas_nat_ref))
    {
        canvas_nat_cb_ref = (CANVAS_NAT_CB_REF *)NFMEM_Malloc(size);

        if (NULL != canvas_nat_cb_ref)
        {
            memset(canvas_nat_cb_ref, 0, size);

            canvas_nat_cb_ref->canvas_nat_ref = canvas_nat_ref;

            if (NULL != f_canvas_plugin_info.canvas_nat_cb_ref_tail)
            {
                f_canvas_plugin_info.canvas_nat_cb_ref_tail->next = canvas_nat_cb_ref;
                f_canvas_plugin_info.canvas_nat_cb_ref_tail       = canvas_nat_cb_ref;
            }
            else
            {
                f_canvas_plugin_info.canvas_nat_cb_ref_head = canvas_nat_cb_ref;
                f_canvas_plugin_info.canvas_nat_cb_ref_tail = canvas_nat_cb_ref;
            }

            SendCanvasStateChangeEvent();
        }
        else
        {
            NF_ERROR_DBG(("AddToCanvasNatCallbackRef: NFMEM_Malloc failed, size[%d]", size));
        }
    }

    NF_DBG(("AddToCanvasNatCallbackRef: canvas_nat_cb_ref[%p]", canvas_nat_cb_ref));
    return canvas_nat_cb_ref;
}


/* Only head node deletion is applicable */
static void RemoveCanvasNatCallbackRef(_in_ CANVAS_NAT_CB_REF *canvas_nat_cb_ref)
{
    if (NULL != canvas_nat_cb_ref)
    {
        memset(canvas_nat_cb_ref, 0, sizeof(CANVAS_NAT_CB_REF));

        NF_DBG(("RemoveCanvasNatCallbackRef: removing canvas_nat_cb_ref[%p] from list",
            canvas_nat_cb_ref));

        NFMEM_Free(canvas_nat_cb_ref);
        canvas_nat_cb_ref = NULL;
    }
    else
    {
        NF_ERROR_DBG(("RemoveCanvasNatCallbackRef: canvas_nat_cb_ref is NULL"));
    }
}


static slim_int CreateCanvas(_in_ NPP instance, _in_ slim_char *image_url,
    _in_ LONG width, _in_ LONG height, _out_ CANVAS_NAT_REF *canvas_nat_ref)
{
    TURLString       url_str          = slim_nil;
    UBYTE            *pane_url        = NULL,
                     *file_data       = NULL;
    FILE_DATA_STATUS file_data_status = FILE_DATA_STATUS_ERROR;
    ULONG            file_size        = 0;
    BOOLEAN          is_absolute_url  = FALSE;
    slim_int         nfp_status       = SLIM_E_OK;
    STATUS           status           = ERROR;
    USHORT           url_length       = 0;

    if (0 != strcmp("null", (char *)image_url))
    {
        NF_DBG(("CreateCanvas: start preparing davinci_canvas based on image size"));

        is_absolute_url = NFFILE_IsAbsoluteSrcURL(image_url);
        NF_DBG(("CreateCanvas: is_absolute_url[%d]", is_absolute_url));

        if (FALSE == is_absolute_url)
        {
            /* Geting the URL of pane to know the refernce of requeting page */
#ifdef STB_PATCHES_CLEAN_URL
            url_str = APA_SafePaneURL(instance);
#else
            url_str  = APA_PaneURL(instance);
#endif /* STB_PATCHES_CLEAN_URL */

            pane_url = (UBYTE *)TURLString_Lock(url_str);

            if (NULL != pane_url)
            {
                NFFILE_CreateAbsoluteSrcURL(canvas_nat_ref->image_url,
                    CANVAS_IMAGE_URL_MAX_LENGTH, image_url, pane_url);

                NF_DBG(("CreateCanvas: absolute_url[%s]", canvas_nat_ref->image_url));
                TURLString_Unlock(url_str);

                is_absolute_url = TRUE;
            }
            else
            {
                NF_ERROR_DBG(("CreateCanvas: TURLString_Lock failed, pane_url is NULL"));
            }
        }

        if (NULL == pane_url)
        {
            APIStrLen(image_url, &url_length);

            if (CANVAS_IMAGE_URL_MAX_LENGTH >= url_length)
            {
                APIStrCpy(canvas_nat_ref->image_url, image_url);

                NF_DBG(("CreateCanvas: taken url[%s] as it is", canvas_nat_ref->image_url));
            }
            else
            {
                APIStrnCpy(canvas_nat_ref->image_url,
                    image_url, (CANVAS_IMAGE_URL_MAX_LENGTH - 1));

                NF_DBG(("CreateCanvas: given url size is more, taken url[%s]",
                    canvas_nat_ref->image_url));
            }
        }

        canvas_nat_ref->file_desc = NFFILE_Open(canvas_nat_ref->image_url,
            SLIM_STREAM_READ, OFSObjectStatusHandler, canvas_nat_ref);
        if (canvas_nat_ref->file_desc == FILE_OPEN_ERROR_NOT_FOUND)
        {
            canvas_nat_ref->file_desc = FILE_OPEN_ERROR;
        }

        NF_DBG(("CreateCanvas: NFFILE_Open done, file_desc[%d]", canvas_nat_ref->file_desc));

        if (FILE_OPEN_ERROR != canvas_nat_ref->file_desc)
        {
            /* Check if data is immediately available, as a sync call of file open */
            file_data_status = NFFILE_GetDataRef(
                canvas_nat_ref->file_desc, &file_data, &file_size);

            NF_DBG(("CreateCanvas: NFFILE_GetDataRef done, file_data_status[%d]", file_data_status));

            switch (file_data_status)
            {
                case FILE_DATA_STATUS_OK:
                case FILE_DATA_STATUS_READ:
                case FILE_DATA_STATUS_ACQUIRED:
                {
                    CreateCanvasBasedOnImageData(canvas_nat_ref, TRUE);
                }
                break;

                case FILE_DATA_STATUS_NOT_ACQUIRED:
                {
                    canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_IMAGE_NOT_ACQUIRED;

                    DoFileCloseAndFreeImageData(canvas_nat_ref);
                }
                break;

                case FILE_DATA_STATUS_ACQUIRING:
                {
                    canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_PROGRESS;
                }
                break;

                default:
                {
                    canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_ERROR;

                    DoFileCloseAndFreeImageData(canvas_nat_ref);
                }
                break;
            }
        }
        else
        {
            canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_ERROR;
        }
    }
    else if ((0 < width) && (0 < height))
    {
        NF_DBG(("CreateCanvas: start preparing davinci_canvas based on width & height"));

        status = APIDavinci_CreateCanvas((UBYTE *)"DYNAMIC_MEMORY", 0, 0, width, height, &canvas_nat_ref->davinci_canvas);
        NF_DBG(("CreateCanvas: APIDavinci_CreateCanvas done, status[%d]", status));

        if (OK == status)
        {
            canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_OK;
        }
        else if (ERR_DAVINCI_NOMEM == status)
        {
            canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_NO_MEMORY;
        }
        else
        {
            canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_ERROR;
        }
    }

    AddToCanvasNatCallbackRef(canvas_nat_ref);

    NF_DBG(("CreateCanvas: nfp_status[%d] canvas_state[%d]", nfp_status, canvas_nat_ref->canvas_state));
    return nfp_status;
}


static STATUS OFSObjectStatusHandler(_in_ void *meta_data, _in_ BOOLEAN object_status)
{
    CANVAS_NAT_REF *canvas_nat_ref = (CANVAS_NAT_REF *)meta_data;
    STATUS         status          = OK;

    NF_DBG(("OFSObjectStatusHandler: object_status[%d]", object_status));

    if (TRUE == IsValidCanvasNatRef(canvas_nat_ref))
    {
        CreateCanvasBasedOnImageData(canvas_nat_ref, object_status);

        AddToCanvasNatCallbackRef(canvas_nat_ref);
    }

    NF_DBG(("OFSObjectStatusHandler: status[%d] canvas_state[%d]", status, canvas_nat_ref->canvas_state));
    return status;
}


static slim_int CreateCanvasBasedOnImageData(
    _in_out_ CANVAS_NAT_REF *canvas_nat_ref, _in_ BOOLEAN object_status)
{
    ULONG    file_size  = 0;
    slim_int nfp_status = SLIM_E_OK;
    STATUS   status     = ERROR;

    NF_DBG(("CreateCanvasBasedOnImageData: object_status[%d]", object_status));

    if (TRUE == object_status)
    {
        file_size = NFFILE_GetSize(canvas_nat_ref->file_desc);

        NF_DBG(("CreateCanvasBasedOnImageData: NFFILE_GetSize done, file_size[%ld]", file_size));

        if (0 < file_size)
        {
            canvas_nat_ref->image_data = (UBYTE *)NFMEM_Malloc(file_size);

            if (NULL != canvas_nat_ref->image_data)
            {
                NFFILE_Seek(canvas_nat_ref->file_desc, 0, 0);

                canvas_nat_ref->image_data_length = NFFILE_Read(
                    canvas_nat_ref->file_desc, canvas_nat_ref->image_data, file_size);

                NF_DBG(("CreateCanvasBasedOnImageData: NFFILE_Read done, image_data_length[%ld]",
                    canvas_nat_ref->image_data_length));

                status = APIDavinci_CreateCanvasFromImageData((UBYTE *)"DYNAMIC_MEMORY",
                    canvas_nat_ref->image_data, canvas_nat_ref->image_data_length,
                    &canvas_nat_ref->davinci_canvas);

                NF_DBG(("CreateCanvasBasedOnImageData: APIDavinci_CreateCanvasFromImageData done, "
                    "status[%d]", status));

                if (OK == status)
                {
                    canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_IMAGE_ACQUIRED;
                }
                else if (ERR_DAVINCI_NOMEM == status)
                {
                    canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_NO_MEMORY;
                }
                else
                {
                    canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_ERROR;
                }
            }
            else
            {
                NF_ERROR_DBG(("CreateCanvasBasedOnImageData: NFMEM_Malloc failed, size[%ld]", file_size));

                canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_NO_MEMORY;
            }
        }
        else
        {
            canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_ERROR;
        }
    }
    else
    {
        canvas_nat_ref->canvas_state = NFP_CANVAS_STATE_IMAGE_NOT_ACQUIRED;
    }

    DoFileCloseAndFreeImageData(canvas_nat_ref);

    NF_DBG(("CreateCanvasBasedOnImageData: nfp_status[%d]", nfp_status));
    return nfp_status;
}


static void DoFileCloseAndFreeImageData(_in_out_ CANVAS_NAT_REF *canvas_nat_ref)
{
    if (FILE_OPEN_ERROR != canvas_nat_ref->file_desc)
    {
        NFFILE_Close(canvas_nat_ref->file_desc);
        canvas_nat_ref->file_desc = FILE_OPEN_ERROR;
    }

    if (NULL != canvas_nat_ref->image_data)
    {
        NFMEM_Free(canvas_nat_ref->image_data);
        canvas_nat_ref->image_data = NULL;
    }
}

static BOOLEAN ConvertStringToUniCode(_in_ UBYTE *utf8_str, _in_ USHORT utf8_str_length, _out_ UBYTE *unicode_str)
{
    USHORT  *ucs_conversion_buf       = NULL;
    USHORT  ucs_conversion_buf_size   = 0,
            ucs_conversion_index      = 0,
            unicode_str_index         = 0;
    BOOLEAN is_ucs_conversion_success = FALSE;

    if (CANVAS_UCS_CONVERSION_BUF_MAX_LEN > utf8_str_length)
    {
        ucs_conversion_buf = f_canvas_ucs_conversion_buf;
    }
    else
    {
        ucs_conversion_buf = NFMEM_Malloc((utf8_str_length + 1) * sizeof(USHORT));

        if (NULL == ucs_conversion_buf)
        {
            NF_ERROR_DBG(("ConvertStringToUniCode: NFMEM_Malloc failed, size[%ld]",
                ((utf8_str_length + 1) * sizeof(USHORT))));
        }
    }

    if (NULL != ucs_conversion_buf)
    {
        unicode_str[unicode_str_index++] = CHARSET_UNICODE;

        is_ucs_conversion_success = NFUTIL_ConvertUTF8toUnicode(
            utf8_str, utf8_str_length, ucs_conversion_buf, &ucs_conversion_buf_size);

        if (TRUE == is_ucs_conversion_success)
        {
            for (ucs_conversion_index = 0; ucs_conversion_index < ucs_conversion_buf_size; ++ucs_conversion_index)
            {
                unicode_str[unicode_str_index++] = (ucs_conversion_buf[ucs_conversion_index] & 0xff00) >> 8;
                unicode_str[unicode_str_index++] = ucs_conversion_buf[ucs_conversion_index] & 0x00ff;
            }
        }
    }

    if ((NULL != ucs_conversion_buf) && (f_canvas_ucs_conversion_buf != ucs_conversion_buf))
    {
        NFMEM_Free(ucs_conversion_buf);
        ucs_conversion_buf = NULL;
    }

    NF_DBG(("ConvertStringToUniCode: is_ucs_conversion_success[%d]", is_ucs_conversion_success));
    return(is_ucs_conversion_success);
}

