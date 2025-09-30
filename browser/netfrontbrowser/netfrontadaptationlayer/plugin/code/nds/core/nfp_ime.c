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
*  Task/Module Name    :  Netfront Plugin - IME plugin
*  File Name           :  nfp_ime.c
*  Author              :  shivkumara
*
*  Description         :  This plugin exposes the methods for Chinese IME
*                         text entry.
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

/* Middleware specific headers */
#include "apitype.h"
#include "apigui.h"

/* AppEngine specific headers */
#include "appbase.h"
#include "memcfg.h"
#include "pinman.h"
#ifdef FEATURE_CHINESE_INPUT_METHOD
#include "ChinesePinyinTypes.h"
#include "ChinesePinyinTrie.h"
#include "ChinesePinyinAPI.h"
#endif /* FEATURE_CHINESE_INPUT_METHOD */

/* NetFront Engine specific headers */
#include "nfengine.h"

/* NetFront Adaptation layer specific headers */
#include "netappdef.h"
#include "nfplugin.h"
#include "nfmem.h"
#include "netfrontdebug.h"

#ifdef FEATURE_CHINESE_INPUT_METHOD

#ifdef NF_DEBUG
    #define NF_DBG(x) NF_IME_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define NO_OF_ARGUMENT            (1)
#define IME_PLUGIN_VERSION        (0)

typedef enum _IME_METHOD
{
    IME_METHOD_GET_PIN_YIN,
    IME_METHOD_GET_CHINESE_CHAR,
    IME_METHOD_MAX
} IME_METHOD;

/*********************************static declarations******************************************/

static slim_bool Ime_InitializeClass(TNSPlugin *in_self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

static void Ime_FinalizeClass(TNSPlugin *in_self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

static NPError Ime_GetValue( NPP in_instance, NPPVariable in_variable, void *out_ret_value);

static NPError Ime_Destroy(NPP in_instance, NPSavedData** in_save);

static NPError Ime_SetWindow(NPP in_instance, NPWindow* in_window);

static int16 Ime_HandleEvent(NPP in_instance, void* in_event);

static NPError Ime_New(NPMIMEType in_pluginType, NPP in_instance, uint16 in_mode, int16 in_argc, char* in_argn[],
    char* in_argv[], NPSavedData* in_saved);

slim_int Ime_GetPinYin(NPP in_instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

slim_int Ime_GetChineseChar(NPP in_instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

UBYTE* ComputePinyinArray(UBYTE **out_pinyin, ULONG pinyin_cnt_size);

static void ReleaseMemoryForPinyinInfo(UBYTE **out_pinyin);

static UBYTE** AllocateMemoryForPinyinInfo(void);

static BOOLEAN f_is_initialise_success = FALSE;

static PINYIN_IME_STAT_INFO f_pinyin_info;

static NF_PLUGIN_METH_FORMAT f_ime_method[] =
    {
     {(BYTE*)"getChinesePinyinStrings", IME_METHOD_GET_PIN_YIN, Ime_GetPinYin, NO_OF_ARGUMENT},
     {(BYTE*)"getChineseChars", IME_METHOD_GET_CHINESE_CHAR, Ime_GetChineseChar, NO_OF_ARGUMENT}
    };

slim_bool NDS_NF_RegisterIme(TNSPlugin *in_self)
{
    TNSPlugin_Class plugin_class;
    slim_bool   nfp_status = slim_false;

    NF_ENTRY_DBG(("NDS_NF_RegisterIME"));
    NF_PARAM_DBG(("NDS_NF_RegisterIME: in_self[%p]", in_self));


    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if (slim_nil != in_self)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;

        plugin_class.fName         = String_NewCS(SLIM_T(PLUGIN_NAME_IME));
        plugin_class.fDescription  = String_NewCS(SLIM_T(""));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T(PLUGIN_MIMETYPE_IME));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T(PLUGIN_SUFFIX_IME));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T(PLUGIN_FILEOPENNAME_IME));

        plugin_class.fClassInitProc      = Ime_InitializeClass;
        plugin_class.fClassFinProc       = Ime_FinalizeClass;

        plugin_class.fNPPFuncs.version   = IME_PLUGIN_VERSION;
        plugin_class.fNPPFuncs.size      = sizeof(NPPluginFuncs);

        plugin_class.fNPPFuncs.newp      = Ime_New;
        plugin_class.fNPPFuncs.destroy   = Ime_Destroy;

        plugin_class.fNPPFuncs.getvalue  = Ime_GetValue;
        plugin_class.fNPPFuncs.event     = Ime_HandleEvent;
        plugin_class.fNPPFuncs.setwindow = Ime_SetWindow;

        plugin_class.fNPPFuncs.newstream     = slim_nil;
        plugin_class.fNPPFuncs.destroystream = slim_nil;

        plugin_class.fNPPFuncs.asfile     = slim_nil;
        plugin_class.fNPPFuncs.write      = slim_nil;
        plugin_class.fNPPFuncs.writeready = slim_nil;

        if (plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if (TNSPlugin_RegisterClass(in_self, &plugin_class))
            {
                nfp_status = slim_true;
            }
            else
            {
                NF_ERROR_DBG(("NDS_NF_RegisterIME: TNSPlugin_RegisterClass failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("NDS_NF_RegisterIME: NULL value passed to plugin_class member(s)"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NDS_NF_RegisterIME: in_self is NULL"));
    }

    NF_DBG(("NDS_NF_RegisterIME: nfp_status: [%d]", nfp_status));
    NF_EXIT_DBG(("NDS_NF_RegisterIME"));
    return nfp_status;
}

/*************************************static definitions**********************************************************/

static slim_bool Ime_InitializeClass(TNSPlugin *in_self, slim_pix in_class_pix, TNSPlugin_Class *class)
{
    PINYIN_IME_STATUS status = PINYIN_IME_STATUS_OK;

    NF_ENTRY_DBG(("Ime_InitializeClass"));

    /* Initialising the Pinyin module */
    status = ENGAPIPinyinIMEInitPinyin();

    if (status == PINYIN_IME_STATUS_OK)
    {
        status = ENGAPIPinyinIMEGetInformation(&f_pinyin_info);
        if (status == PINYIN_IME_STATUS_OK)
        {
            f_is_initialise_success = TRUE;
            NF_DBG(("Ime_InitializeClass: ENGAPIPinyinIMEGetInformation success  max_pinyin_cnt_for_each_num_str: [%d]"
                "max_pinyin_str_len: [%d] max_chinese_chars_str_len: [%d] ",f_pinyin_info.max_pinyin_cnt_for_each_num_str,
                f_pinyin_info.max_pinyin_str_len, f_pinyin_info.max_chinese_chars_str_len));
        }
        else
        {
            NF_ERROR_DBG(("Ime_InitializeClass: ENGAPIPinyinIMEGetInformation error occured status: [%d]", status));
        }
    }
    else
    {
        NF_ERROR_DBG(("Ime_InitializeClass: ENGAPIPinyinIMEInitPinyin error occured status: [%d]", status));
    }

    NF_EXIT_DBG(("Ime_InitializeClass"));
    return slim_true;
}

static void Ime_FinalizeClass(TNSPlugin *in_self, slim_pix in_class_pix, TNSPlugin_Class *class)
{
    NF_ENTRY_DBG(("Ime_FinalizeClass"));

    /* Destroying the pinyin module and also handled in Engine/CORE */
    ENGAPIPinyinIMEDestroyPinyin();

    NF_EXIT_DBG(("Ime_FinalizeClass"));
}

static NPError Ime_New(NPMIMEType in_pluginType, NPP in_instance, uint16 in_mode, int16 in_argc, char* in_argn[],
    char* in_argv[], NPSavedData* in_saved)
{
    NPError ret = NPERR_NO_ERROR;;

    NF_ENTRY_DBG(("Ime_New"));
    /* Allowing multiple instances of this plugin */
    NF_EXIT_DBG(("Ime_New"));
    return ret;
}

static NPError Ime_Destroy(NPP in_instance, NPSavedData** in_save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("Ime_Destroy"));

    NF_EXIT_DBG(("Ime_Destroy"));

    return ret;
}

static NPError Ime_SetWindow(NPP in_instance, NPWindow* in_window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("Ime_SetWindow"));

    NF_EXIT_DBG(("Ime_SetWindow"));

    return ret;
}

static int16 Ime_HandleEvent(NPP in_instance, void* in_event)
{
    NF_ENTRY_DBG(("Ime_HandleEvent"));

    NF_EXIT_DBG(("Ime_HandleEvent"));

    return slim_true;
}

static NPError Ime_GetValue( NPP in_instance, NPPVariable in_variable, void *out_ret_value)
{
    NPError nfp_error = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("Ime_GetValue"));
    NF_PARAM_DBG(("Ime_GetValue: in_instance: [%p] in_variable: [%d]", in_instance, in_variable));

    if (NPPVpluginNF3DirectConnect == in_variable)
    {
        nfp_error = NFPLUGIN_RegisterNdcObject(in_instance, NULL, 0,
            f_ime_method, IME_METHOD_MAX, (slim_opaque)SLIM_T(""),
            NFPLUGIN_NDCDeleteCallback);

        if (NPERR_NO_ERROR != nfp_error)
        {
            NF_ERROR_DBG(("Ime_GetValue: NFPLUGIN_RegisterNdcObject failed, "
                "nfp_error: [%d]", nfp_error));
        }
    }
    else
    {
        NF_ERROR_DBG(("Ime_GetValue: in_variable: [%d] is invalid", in_variable));
    }

    NF_DBG(("IME_GetValue: nfp_error: [%d] Exit", nfp_error));
    NF_EXIT_DBG(("Ime_GetValue"));
    return nfp_error;
}

slim_int Ime_GetPinYin(NPP in_instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    PINYIN_IME_STATUS pinyin_ret_status = PINYIN_IME_STATUS_OK;
    BOOLEAN           is_free           = FALSE;
    slim_int          ret               = SLIM_E_OK;
    ULONG  pinyin_cnt_size              = 0;
    USHORT input_text_len               = 0;
    UBYTE *input_text                   = NULL,
          **out_pinyin_str              = NULL,
          *out_str                      = NULL;

    NF_ENTRY_DBG(("Ime_GetPinYin"));

    if ((slim_nil != in_instance) && (slim_nil != in_obj)
        && NFPLUGIN_IsValidJsParams(f_ime_method[IME_METHOD_GET_PIN_YIN].argc, in_argc, in_argv))
    {
        input_text = (UBYTE*)in_argv[0];
        NF_PARAM_DBG(("Ime_GetPinYin: input_text: [%s]", input_text));
        APIStrLen(input_text, &input_text_len);

        if (f_is_initialise_success)
        {
            out_pinyin_str = AllocateMemoryForPinyinInfo();
            if ((NULL != out_pinyin_str) && (NULL != *out_pinyin_str))
            {
                pinyin_cnt_size = ((f_pinyin_info.max_pinyin_str_len + 1) * f_pinyin_info.max_pinyin_cnt_for_each_num_str);
                NF_DBG(("Ime_GetPinYin: max_pinyin_cnt_size for pinyin strings: [%d]", pinyin_cnt_size));

                pinyin_ret_status = ENGAPIPinyinIMEInputNumber(input_text, (input_text_len - 1), out_pinyin_str, &pinyin_cnt_size);
                NF_DBG(("Ime_GetPinYin: ENGAPIPinyinIMEInputNumber pinyin_cnt_size returned: [%d]", pinyin_cnt_size));

                if (pinyin_ret_status == PINYIN_IME_STATUS_OK)
                {
                    out_str = ComputePinyinArray(out_pinyin_str, pinyin_cnt_size);
                    is_free = TRUE;
                }
                else if (pinyin_ret_status == PINYIN_IME_STATUS_NO_CANDIDATES)
                {
                    out_str = (UBYTE*)"";
                    NF_DBG(("Ime_GetPinYin: ENGAPIPinyinIMEInputNumber No candidates available, pinyin_ret_status: [%d]", pinyin_ret_status));
                }
                else
                {
                    NF_ERROR_DBG(("Ime_GetPinYin: ENGAPIPinyinIMEInputNumber error occured, pinyin_ret_status: [%d]", pinyin_ret_status));
                }
            }
            else
            {
               NF_ERROR_DBG(("Ime_GetPinYin: AllocateMemoryforPinyinInfo memory allocation failed"));
            }
        }
        else
        {
            NF_ERROR_DBG(("Ime_GetPinYin: ENGAPIPinyinIMEGetInformation error occured in initilaize, f_is_initialise_success: [%d]", f_is_initialise_success));
        }
    }
    else
    {
        NF_ERROR_DBG(("Ime_GetPinYin: Invalid number of in_argc[%d]", in_argc));
    }

    if (NULL != out_str)
    {
        out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_result->uString.fString = String_NewCS(out_str);
        if (is_free)
        {
            NFMEM_Free(out_str);
            out_str = NULL;
        }
    }
    else
    {
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        NF_ERROR_DBG(("Ime_GetPinYin: SLIM_NDC_VALUE_TYPE_UNDEFINED  error occurred"));
    }

    if (NULL != out_pinyin_str)
    {
        ReleaseMemoryForPinyinInfo(out_pinyin_str);
        out_pinyin_str = NULL;
    }

    NF_EXIT_DBG(("Ime_GetPinYin"));
    return ret;
}

slim_int Ime_GetChineseChar(NPP in_instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info,
    slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    PINYIN_IME_STATUS  status    = PINYIN_IME_STATUS_INTERNAL_ERR;
    slim_int ret_status          = SLIM_E_OK;
    USHORT input_pinyin_str_len  = 0;
    ULONG  chinese_char_size     = 0;
    UBYTE *chinese_str           = NULL,
          *input_pinyin_text     = NULL,
          *out_chinese_char      = NULL;

    NF_ENTRY_DBG(("Ime_GetChineseChar"));

    if ((slim_nil != in_instance) && (slim_nil != in_obj)
        && NFPLUGIN_IsValidJsParams(f_ime_method[IME_METHOD_GET_CHINESE_CHAR].argc, in_argc, in_argv))
    {
        input_pinyin_text = (UBYTE*)in_argv[0];
        NF_PARAM_DBG(("Ime_GetChineseChar: input_pinyin_text: [%s]", input_pinyin_text));
        APIStrLen((const UBYTE*)input_pinyin_text, &input_pinyin_str_len);
        
        /* Allocating  memory for max chinese candidate strings length */
        chinese_char_size = (f_pinyin_info.max_chinese_chars_str_len + 1) * sizeof(UBYTE); /* adding +1 for NULL */
        out_chinese_char  = (UBYTE*)NFMEM_Malloc(chinese_char_size);

        if (NULL != out_chinese_char)
        {
            memset(out_chinese_char, 0, chinese_char_size);
            status = ENGAPIPinyinIMEInputPinyin(input_pinyin_text, (input_pinyin_str_len - 1), out_chinese_char, &chinese_char_size);
            NF_DBG(("Ime_GetChineseChar: ENGAPIPinyinIMEInputPinyin, chinese_char_size returned: [%d]", chinese_char_size));
            if (status == PINYIN_IME_STATUS_OK)
            {
                chinese_str = out_chinese_char;
            }
            else if (status == PINYIN_IME_STATUS_NO_CANDIDATES)
            {
                chinese_str = (UBYTE*)"";
                NF_DBG(("Ime_GetChineseChar: ENGAPIPinyinIMEInputPinyin No candidates available, status: [%d]", status));
            }
            else
            {
                NF_ERROR_DBG(("Ime_GetChineseChar: ENGAPIPinyinIMEInputPinyin error occured, status: [%d]", status));
            }
        }
        else
        {
            NF_ERROR_DBG(("Ime_GetChineseChar: memory allocation failed for [%d] bytes", chinese_char_size));
        }
    }
    else
    {
        NF_ERROR_DBG(("Ime_GetChineseChar:invalid number of in_argc [%d]", in_argc));
    }

    if (NULL != chinese_str)
    {
        out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
        out_result->uString.fString = String_NewCS(chinese_str);
    }
    else
    {
        out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        NF_ERROR_DBG(("Ime_GetChineseChar: error occurred"));
    }

    if (NULL != out_chinese_char)
    {
        NFMEM_Free(out_chinese_char);
        out_chinese_char = NULL;
    }

    NF_EXIT_DBG(("Ime_GetChineseChar"));
    return ret_status;
}

static UBYTE** AllocateMemoryForPinyinInfo(void)
{
    ULONG  pinyin_len     = 0,
           pinyin_str_len = 0;
    ULONG  pinyin_index   = 0;
    UBYTE **out_pinyin    = NULL;
    UBYTE  *pinyin_str    = NULL;

    /* Allocating the memory for rows and columns for 2D array
       out_pinyin[max_pinyin_cnt_for_each_num_str][max_pinyin_str_len + 1] */

    pinyin_len = (f_pinyin_info.max_pinyin_cnt_for_each_num_str * sizeof(UBYTE *));
    out_pinyin = (UBYTE**)NFMEM_Malloc(pinyin_len);

    if (NULL != out_pinyin)
    {
        memset(out_pinyin, 0, pinyin_len);
        /* Allocating memory for number of max pinyin strings */
        pinyin_str_len = (((f_pinyin_info.max_pinyin_str_len + 1) * sizeof(UBYTE)) * f_pinyin_info.max_pinyin_cnt_for_each_num_str);
        pinyin_str     = (UBYTE*)NFMEM_Malloc(pinyin_str_len);

        if (NULL != pinyin_str)
        {
            memset(pinyin_str, 0, pinyin_str_len);

            for (pinyin_index = 0; pinyin_index < f_pinyin_info.max_pinyin_cnt_for_each_num_str; pinyin_index++)
            {
                out_pinyin[pinyin_index] = pinyin_str + pinyin_index * ((f_pinyin_info.max_pinyin_str_len + 1) * sizeof(UBYTE));
            }
        }
        else
        {
            NF_ERROR_DBG(("AllocateMemoryForPinyinInfo: pinyin_str memory allocation failed for [%d] bytes", pinyin_str_len));
        }
    }
    else
    {
        NF_ERROR_DBG(("AllocateMemoryForPinyinInfo: out_pinyin memory allocation failed for [%d] bytes", pinyin_len));
    }

    return out_pinyin;
}


static void ReleaseMemoryForPinyinInfo(UBYTE** out_pinyin)
{
    if (NULL != *out_pinyin)
    {
        NFMEM_Free(*out_pinyin);
        *out_pinyin = NULL;
    }
    if (NULL != out_pinyin)
    {
        NFMEM_Free(out_pinyin);
        out_pinyin = NULL;
    }
}

UBYTE* ComputePinyinArray(UBYTE **out_pinyin, ULONG pinyin_cnt_size)
{
    USHORT pinyin_index = 0,
           length       = 0,
           pinyin_len   = 0;
    UBYTE *out_str      = NULL;

    /* Calculating the length of pinyin strings */
    for (pinyin_index = 0; pinyin_index < pinyin_cnt_size; pinyin_index++)
    {
        if (NULL != out_pinyin[pinyin_index])
        {
            APIStrLen((const UBYTE*)out_pinyin[pinyin_index], &pinyin_len);
            length += pinyin_len;
        }
    }
    /* Allocating buffer for pinyin strings and delimiter(,) to form array */
    out_str = NFMEM_Malloc(length);
    if (NULL != out_str)
    {
        memset(out_str, 0, length);
        /* Adding delimiters to form array */
        APIStrCpy(out_str, out_pinyin[0]);
        for (pinyin_index = 1; pinyin_index < pinyin_cnt_size; pinyin_index++)
        {
            strcat((char*)out_str, (const char*)",");
            strcat((char*)out_str, (char*)out_pinyin[pinyin_index]);
        }
    }
    else
    {
        NF_ERROR_DBG(("ComputePinyinArray: out_str memory allocation failed for [%d] bytes", length));
    }
    return out_str;
}
#endif /* FEATURE_CHINESE_INPUT_METHOD */

