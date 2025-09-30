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
*  Task/Module Name    :  Netfront Plugin - IVG plugin
*  File Name           :  nfp_ivg.c
*  Author              :  pialy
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
#include "n3t309.h"

/* Netfront Engine header files */
#include "nfengine_intf.h"
#include "nfengine_inc.h"

/* iVG interface header */
#include "n3t309.h"
#include "itv_ivg.h"

/* Middleware specific header files */
#include "apitype.h"
#include "apigui.h"
#include "api_cmm.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"

/* appEngine related header files */
#include "appmgr.h"

/* Netfront Adaptation layer header files */
#include "netappdef.h"
#include "netfunctdec.h"
#include "nfplugin.h"
#include "netfrontdebug.h"
#include "netfrontmemory.h"


/*****************************************************************************
*                           MACROS
******************************************************************************/
#ifdef ENABLE_PLUGIN_IVG_SUPPORT
#ifdef NF_DEBUG
    #define NF_DBG(x) NF_IVG_DBG(x)
#else
    #define NF_DBG(x)
#endif

#define IVG_PLUGIN_VERSION		                (0)
#define IVG_PLUGIN_MAX_API_NO	                (1)

#define USER_PROFILE_PERSONAL_BITS_MAX_RANGE	(32)

#define NF_IVG_PIN_NUMBER_MAX_LENGTH            (4)
#define NF_IVG_SUBSCRIBER_NAME_URI              "INS://iVGNP/33120"
#define NF_IVG_INT_32_STR_LEN                   (12)
#define NF_IVG_SUBSCRIBER_NAME_URI_LEN          (300)
#define NF_IVG_ZIPCODE_LEN                      (8)
#define NF_IVG_COUNTRYCODE_LEN                  (3)
/* This should be {max string length in all string property + 1(added for null character)},
   Zip code is the maximum length string, so it's consider for calculating max length*/
#define NF_IVG_MAX_PROP_STRING_LEN              (NF_IVG_ZIPCODE_LEN  + 1)

/*****************************************************************************
*                           STRUCTURES
******************************************************************************/

#ifdef NDS_SLIM_CONFIG_LOOM
static SII_ROM jsbFNativeFunctionProc f_proc_array[] = {
    jsbFBindObject_DOMMethodCommon_PrepareFrameData,
    DOMUtil_ToStringProgressive0,
    DOMUtil_ToStringProgressive1,
    jsbFBindObject_DOMMethodCommon_Call,
};
#endif

typedef struct _PERSONAL_BITS_INFO
{
    slim_int        start_bit;
    slim_int        no_of_bits;
    slim_int        personal_bytes_length;
    UBYTE*          personal_data_block ;
}PERSONAL_BITS_INFO;

/*****************************************************************************
*                           ENUMS
******************************************************************************/

typedef enum _IVG_METHOD
{
    IVG_METHOD_USER_PROFILE
}IVG_METHOD;

typedef enum _USER_PROF_METHOD
{
    USER_PROF_METHOD_GET_PRBITS,
    USER_PROF_METHOD_CHECK_PIN,
    USER_PROF_METHOD_GET_SUBSCRIBER_NAME,
    USER_PROF_METHOD_SET_CERTIFICATE,
    USER_PROF_METHOD_MAX

}USER_PROF_METHOD;

typedef enum _USER_PROF_PROP
{
    USER_PROF_PROP_CARD_ID,
    USER_PROF_PROP_SUBSCRIBER_ID,
    USER_PROF_PROP_ZIP_CODE,
    USER_PROF_PROP_COUNTRY_CODE,
    USER_PROF_PROP_RATING_LEVEL,
    USER_PROF_PROP_CHECK_CARD_DIGIT,
    USER_PROF_PROP_SPENDING_LIMIT,
    USER_PROF_PROP_STB_ID,
    USER_PROF_PROP_IS_LOCKED,
    USER_PROF_PROP_MAX

}USER_PROF_PROP;

/*****************************************************************************
*                           STATIC FUNCTION/VARIABLE
******************************************************************************/

static slim_bool
IVG_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

static void
IVG_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class);

static NPError
IVG_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
    char* argv[], NPSavedData* saved);

static NPError
IVG_Destroy(NPP instance, NPSavedData** save);

static NPError
IVG_SetWindow(NPP instance, NPWindow* window);

static int16
IVG_HandleEvent(NPP instance, void* event);

static NPError
IVG_GetValue(NPP instance, NPPVariable variable, void *ret_value);

static slim_int
IVG_GetUserProfile(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int
UserProfile_GetPRBits(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int
UserProfile_CheckPIN(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int
UserProfile_GetSubscriberName(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int
UserProfile_SetCertificate(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result);

static slim_int
UserProfile_GetCardID(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_GetSubscriberID(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_GetZipCode(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_GetCountryCode(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_GetRatingLevel(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_GetCardIDCheckDigit(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_GetSpendingLimit(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_GetStbID(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static slim_int
UserProfile_IsLocked(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value);

static void
LoadPersonalBits(PERSONAL_BITS_INFO *per_info, TNDCValue *out_result);

static slim_int
GetPersonalBits (PERSONAL_BITS_INFO  *personal_data_info, TNDCValue *out_result);

static slim_int
NfGetInt32StringProperty(slim_int property, TNDCValue *out_value);

static slim_int
NfGetInt8Property(slim_int property, TNDCValue *out_value);

static slim_int
NfGetBoolProperty(slim_int property, TNDCValue *out_value);

static slim_int
NfGetStringProperty(slim_int property, TNDCValue *out_value, slim_int num_chars);

static NF_PLUGIN_METH_FORMAT f_ivg_meth[]=
{
    {(const BYTE*)"getUserProfile",  IVG_METHOD_USER_PROFILE,    IVG_GetUserProfile}
};

static NF_PLUGIN_METH_FORMAT f_user_prof_meth[] =
{
    {(const BYTE*)"getPRBits",           USER_PROF_METHOD_GET_PRBITS,            UserProfile_GetPRBits},
    {(const BYTE*)"checkPIN",            USER_PROF_METHOD_CHECK_PIN,             UserProfile_CheckPIN},
    {(const BYTE*)"getSubscriberName",   USER_PROF_METHOD_GET_SUBSCRIBER_NAME,   UserProfile_GetSubscriberName},
    {(const BYTE*)"setCertificate",      USER_PROF_METHOD_SET_CERTIFICATE,       UserProfile_SetCertificate}
};

static NF_PLUGIN_PROP_FORMAT f_user_prof_prop[] =
{
    {(const BYTE*)"cardId",             USER_PROF_PROP_CARD_ID,             UserProfile_GetCardID,          NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"subscriberId",       USER_PROF_PROP_SUBSCRIBER_ID,       UserProfile_GetSubscriberID,    NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"zipCode",            USER_PROF_PROP_ZIP_CODE,            UserProfile_GetZipCode,         NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"countryCode",        USER_PROF_PROP_COUNTRY_CODE,        UserProfile_GetCountryCode,     NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"ratingLevel",        USER_PROF_PROP_RATING_LEVEL,        UserProfile_GetRatingLevel,     NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"cardIDCheckDigit",   USER_PROF_PROP_CHECK_CARD_DIGIT,    UserProfile_GetCardIDCheckDigit,NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"spendingLimit",      USER_PROF_PROP_SPENDING_LIMIT,      UserProfile_GetSpendingLimit,   NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"stbId",              USER_PROF_PROP_STB_ID,              UserProfile_GetStbID,           NFPLUGIN_DummySetterProperty},
    {(const BYTE*)"isLocked",           USER_PROF_PROP_IS_LOCKED,           UserProfile_IsLocked,           NFPLUGIN_DummySetterProperty}

};


/* This is the permission string ,where application will send some authorization
   string */
static UBYTE            *f_permission_string = NULL;

/*******************************************************************************
*
*  Function Name 	: NDS_NF_RegisterIVG
*  Description   	: Registers IVG plugin with Netfront Engine.
*
*  Parameters    	: TNSPlugin *self
*
*  Returns       	: Bool.
*
******************************************************************************/
slim_bool NDS_NF_RegisterIVG(TNSPlugin *self)
{
    slim_bool ret = slim_false;
    TNSPlugin_Class plugin_class;

    NF_ENTRY_DBG(("NDS_NF_RegisterIVG"));

    slim_memset(&plugin_class, 0, sizeof(TNSPlugin_Class));
    if(self != slim_nil)
    {
        plugin_class.fSize = sizeof(TNSPlugin_Class);
        plugin_class.fFlag = 0;
        plugin_class.fName = String_NewCS(SLIM_T("IVG"));
        plugin_class.fDescription  = String_NewCS(SLIM_T("Get the IVG Info"));
        plugin_class.fMIMEType     = String_NewCS(SLIM_T("application/NDS-JS-EXT-IVG"));
        plugin_class.fSuffixes     = String_NewCS(SLIM_T("IVG"));
        plugin_class.fFileOpenName = String_NewCS(SLIM_T("IVG"));

        plugin_class.fClassInitProc    = IVG_InitializeClass;
        plugin_class.fClassFinProc     = IVG_FinalizeClass;
        plugin_class.fNPPFuncs.size    = sizeof(NPPluginFuncs);
        plugin_class.fNPPFuncs.version = IVG_PLUGIN_VERSION;

        plugin_class.fNPPFuncs.newp      = IVG_New;
        plugin_class.fNPPFuncs.destroy   = IVG_Destroy;
        plugin_class.fNPPFuncs.setwindow = IVG_SetWindow;
        plugin_class.fNPPFuncs.newstream = slim_nil;

        plugin_class.fNPPFuncs.destroystream = slim_nil;
        plugin_class.fNPPFuncs.asfile        = slim_nil;
        plugin_class.fNPPFuncs.writeready    = slim_nil;

        plugin_class.fNPPFuncs.write    = slim_nil;
        plugin_class.fNPPFuncs.event    = IVG_HandleEvent;
        plugin_class.fNPPFuncs.getvalue = IVG_GetValue;


        if(plugin_class.fName && plugin_class.fDescription && plugin_class.fMIMEType
            && plugin_class.fSuffixes && plugin_class.fFileOpenName)
        {
            if(TNSPlugin_RegisterClass(self, &plugin_class))
            {
                NF_DBG(("NDS_NF_RegisterIVG: Registration Successful"));
                ret = slim_true;
            }
        }
    }
    NF_EXIT_DBG(("NDS_NF_RegisterIVG"));
    return ret;
}

/*****************************************************************************
*                           STATIC FUNCTIONS
******************************************************************************/


static slim_bool
IVG_InitializeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("IVG_InitializeClass"));

    NF_EXIT_DBG(("IVG_InitializeClass"));
    return slim_true;
}

static void
IVG_FinalizeClass(TNSPlugin *self, slim_pix in_class_pix, TNSPlugin_Class *in_class)
{
    NF_ENTRY_DBG(("IVG_FinalizeClass"));

    f_permission_string = NULL;

    NF_EXIT_DBG(("IVG_FinalizeClass"));
}

static NPError
IVG_New(NPMIMEType pluginType, NPP instance, uint16 mode, int16 argc, char* argn[],
    char* argv[], NPSavedData* saved)
{

    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("IVG_New"));

    NF_EXIT_DBG(("IVG_New"));
    return ret;
}

static NPError
IVG_Destroy(NPP instance, NPSavedData** save)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("IVG_Destroy"));


    if (NULL != f_permission_string)
    {
        NetfrontMemory_Free(f_permission_string);
        f_permission_string = NULL;
    }

    NF_EXIT_DBG(("IVG_Destroy"));
    return ret;
}

static NPError
IVG_SetWindow(NPP instance, NPWindow* window)
{
    NPError ret = NPERR_NO_ERROR;

    NF_ENTRY_DBG(("IVG_SetWindow"));


    NF_EXIT_DBG(("IVG_SetWindow"));

    return ret;
}

static int16
IVG_HandleEvent(NPP instance, void* event)
{
    NF_ENTRY_DBG(("IVG_HandleEvent"));

    NF_EXIT_DBG(("IVG_HandleEvent"));
    return slim_true;
}

static slim_int
UserProfile_GetPRBits(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int            ret                             =   SLIM_E_OK;
    PERSONAL_BITS_INFO  personal_data_info              =   {0};

    NF_ENTRY_DBG(("UserProfile_GetPRBits"));

    if(NULL != out_result)
    {

        if((2 == in_argc) && (NULL != in_argv[0]) && (NULL != in_argv[1]))
        {

            personal_data_info.start_bit = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);
            personal_data_info.no_of_bits = slim_ss_atoi(in_argv[1], slim_strlen(in_argv[1]), slim_nil, slim_nil);

            NF_DBG(("UserProfile_GetPRBits start_bit = %d and number_of_bits =%d",
                    personal_data_info.start_bit,personal_data_info.no_of_bits));

            if((USER_PROFILE_PERSONAL_BITS_MAX_RANGE >= personal_data_info.no_of_bits)
               && (0 < personal_data_info.no_of_bits)
               && (0 <= personal_data_info.start_bit))
            {
                ret = GetPersonalBits(&personal_data_info, out_result);
            }
            else
            {
                out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                NF_ERROR_DBG(("UserProfile_GetPRBits: Invalid Input parameter"));
            }
        }
        else
        {
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            NF_ERROR_DBG(("UserProfile_GetPRBits: Invalid parameter argc[%d]",in_argc));
        }
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetPRBits: out_result is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetPRBits"));
    return ret;
}



static slim_int
UserProfile_CheckPIN(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    UBYTE       pin_data[NF_IVG_PIN_NUMBER_MAX_LENGTH]      =   {0};
    USHORT      pin_length                              =   0;
    STATUS      status                                  =   ERROR;
    slim_int    ret                                     =   SLIM_E_OK;
    slim_int    pin_number                              =   0;
    slim_int    ivg_status                              =   0;

    NF_ENTRY_DBG(("UserProfile_CheckPIN"));
    if(NULL != out_result)
    {

        if((1 == in_argc) && (NULL != in_argv[0]))
        {

            /* APIStrlen() return string length including '\0' */
            status = APIStrLen((const UBYTE*)in_argv[0], &pin_length);

            if((NF_IVG_PIN_NUMBER_MAX_LENGTH  == (pin_length - 1)) && (OK == status))
            {
                pin_number = slim_ss_atoi(in_argv[0], slim_strlen(in_argv[0]), slim_nil, slim_nil);

                NF_DBG (("UserProfile_CheckPIN : Pin number entered = %d", pin_number));

                pin_data[0] = (UBYTE)((pin_number & 0xFF000000) >> 24);
                pin_data[1] = (UBYTE)((pin_number & 0x00FF0000) >> 16);
                pin_data[2] = (UBYTE)((pin_number & 0x0000FF00) >> 8);
                pin_data[3] = (UBYTE)(pin_number & 0x000000FF);

                ivg_status = iVG_CheckPIN(0, pin_data, 0);

                if(IVG_STATUS_OK == ivg_status)
                {
                    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                    out_result->uBool.fBool = slim_true;
                    NF_DBG(("UserProfile_CheckPIN : Pin checked result = true"));
                }
                else
                {
                    out_result->uBool.fType = SLIM_NDC_VALUE_TYPE_BOOL;
                    out_result->uBool.fBool = slim_false;
                    NF_DBG(("UserProfile_CheckPIN : Pin checked result = false"));
                }
            }
            else
            {
                out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                NF_ERROR_DBG(("UserProfile_CheckPIN : Pin number entered should be 4 digit lengthy"));
            }
        }
        else
        {
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            NF_ERROR_DBG(("UserProfile_CheckPIN: Invalid Parameter in_argc[%d]",in_argc));
        }
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_CheckPIN: out_result is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_CheckPIN"));
    return ret;
}

static slim_int
UserProfile_GetSubscriberName(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    UBYTE       app_id[APP_ID_DESCRIPTOR_LEN]   =   {0};
    UBYTE*      extended_data                   =   NULL;
    UBYTE*      sz_uri                          =   (UBYTE*)NF_IVG_SUBSCRIBER_NAME_URI;
    UBYTE*      url                             =   NULL;
    STATUS      status                          =   ERROR;
    slim_int    ret                             =   SLIM_E_OK;
    slim_int    length                          =   NF_IVG_SUBSCRIBER_NAME_URI_LEN;
    UBYTE       subs_data[NF_IVG_SUBSCRIBER_NAME_URI_LEN + 1]   =   {0};


    NF_ENTRY_DBG(("UserProfile_GetSubscriberName"));

    if(NULL != out_result)
    {
        url = NetFrontEng_GetHomePageURL();
        if(NULL != url)
        {
            APPMGRGetAppId(app_id, url);

            /* Attempt to get the data using temporary URI buffer first */
            status = IVG_GETUSERPROFILEURI((char *) app_id,
                                            f_permission_string,
                                            sz_uri,
                                            &length,
                                            subs_data);

            /* Our original buffer was big enough to hold the value */
            if(IVG_STATUS_OK == status)
            {
                subs_data[length] = '\0';
                out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                out_result->uString.fString = String_NewCS(SLIM_C(subs_data));
                NF_DBG(("UserProfile_GetSubscriberName: Subscriber Name =%s",subs_data));

            }
            /* Need to allocate memory for a bigger buffer to store the value */
            else if(IVG_STATUS_INSUFFICIENT_BUFFER_SIZE == status)
            {
                /*  buffer size need to increase by one to get complete data appending with '\0' */
                length++;
                extended_data = NetfrontMemory_Malloc(length);

                if(NULL != extended_data)
                {
                    /* Get the data */
                    status = IVG_GETUSERPROFILEURI((char *)app_id, f_permission_string, sz_uri, &length, extended_data);

                    if(IVG_STATUS_OK == status)
                    {
                        extended_data[length] = '\0';
                        out_result->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                        out_result->uString.fString = String_NewCS(SLIM_C(extended_data));
                        NF_DBG(("UserProfile_GetSubscriberName: Subscriber Name =%s", extended_data));
                    }
                    NetfrontMemory_Free(extended_data);
                }
                else
                {
                    NF_ERROR_DBG(("UserProfile_GetSubscriberName: Memory allocation failed"));
                    ret= SLIM_E_NOMEM;
                }
            }
            else
            {
                out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                NF_ERROR_DBG(("UserProfile_GetSubscriberName: Subscribername = Undefined"));
            }
        }
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetSubscriberName: out_result is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetSubscriberName"));
    return ret;
}

static slim_int
UserProfile_SetCertificate(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret         =   SLIM_E_OK;
    USHORT      per_str_len =   0;
    STATUS      status      =   ERROR;
    NF_ENTRY_DBG(("UserProfile_SetCertificate"));

    if(NULL != out_result)
    {
        if((1 == in_argc) && (NULL != in_argv[0]))
        {
            status = APIStrLen((const UBYTE*)in_argv[0], &per_str_len);

            if(OK == status)
            {
                if(NULL != f_permission_string)
                {
                    NetfrontMemory_Free(f_permission_string);
                    f_permission_string = NULL;
                }

                f_permission_string = NetfrontMemory_Malloc((slim_int)per_str_len);
                if(NULL != f_permission_string)
                {
                    APIStrnCpy(f_permission_string, (const UBYTE*)in_argv[0], per_str_len);
                    out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
                    out_result->uInt.fInt = 0;
                }
                else
                {
                    NF_ERROR_DBG(("UserProfile_SetCertificate: Malloc failed"));
                    out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                }
            }
            else
            {
                NF_ERROR_DBG(("UserProfile_SetCertificate: APIStrLen() failed"));
                out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            }
        }
        else
        {
            NF_ERROR_DBG(("UserProfile_SetCertificate: Invalid Parameter in_argc[%d]",in_argc));
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
        }
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_SetCertificate: out_result is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_SetCertificate"));
    return ret;
}

static slim_int
UserProfile_GetCardID(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret     =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetCardID"));

    if(NULL != out_value)
    {
        ret = NfGetInt32StringProperty(IVG_PROPERTY_CARD_ID, out_value);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetCardID: out_value is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetCardID"));
    return ret;
}

static slim_int
UserProfile_GetSubscriberID(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret     =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetSubscriberID"));
    if(NULL != out_value)
    {
        ret = NfGetInt32StringProperty(IVG_PROPERTY_SUBSCRIBER_ID, out_value);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetSubscriberID: out_value is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetSubscriberID"));
    return ret;
}

static slim_int
UserProfile_GetZipCode(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{

    slim_int    ret     =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetZipCode"));
    if(NULL != out_value)
    {
        ret = NfGetStringProperty(IVG_PROPERTY_ZIPCODE, out_value, NF_IVG_ZIPCODE_LEN);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetZipCode: out_value is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetZipCode"));
    return ret;
}

static slim_int
UserProfile_GetCountryCode(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{

    slim_int    ret     =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetCountryCode"));
    if(NULL != out_value)
    {
        ret = NfGetStringProperty(IVG_PROPERTY_COUNTRY_CODE, out_value, NF_IVG_COUNTRYCODE_LEN);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetCountryCode: out_value is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetCountryCode"));
    return ret;
}

static slim_int
UserProfile_GetRatingLevel(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret     =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetRatingLevel"));

    if(NULL != out_value)
    {
        ret = NfGetInt32StringProperty(IVG_PROPERTY_RATING_LEVEL, out_value);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetRatingLevel: out_value is null"));
        ret = SLIM_E_GENERIC;
    }
    NF_EXIT_DBG(("UserProfile_GetRatingLevel"));
    return ret;
}


static slim_int
UserProfile_GetCardIDCheckDigit(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret  =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetCardIDCheckDigit"));

    if(NULL != out_value)
    {
        ret = NfGetInt8Property(IVG_PROPERTY_CARD_ID_CHECK_DIGIT, out_value);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetCardIDCheckDigit: out_value is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetCardIDCheckDigit"));
    return ret;
}

static slim_int
UserProfile_GetSpendingLimit(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret     =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetSpendingLimit"));

    if(NULL != out_value)
    {
        ret = NfGetInt32StringProperty(IVG_PROPERTY_SPENDING_LIMIT, out_value);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetSpendingLimit: out_value is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_GetSpendingLimit"));
    return ret;
}

static slim_int
UserProfile_GetStbID(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret     =   SLIM_E_OK;

    NF_ENTRY_DBG(("UserProfile_GetStbID"));

    if(NULL != out_value)
    {
        ret = NfGetInt32StringProperty(IVG_PROPERTY_STB_ID, out_value);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_GetStbID: out_value is null"));
        ret = SLIM_E_GENERIC;
    }
    NF_EXIT_DBG(("UserProfile_GetStbID"));
    return ret;
}

static slim_int
UserProfile_IsLocked(NPP instance, TNDCObjectInfo *in_obj, TNDCPropInfo *in_info, TNDCValue *out_value)
{
    slim_int    ret     =   SLIM_E_OK;
    NF_ENTRY_DBG(("UserProfile_IsLocked"));

    if(NULL != out_value)
    {
        ret = NfGetBoolProperty(IVG_PROPERTY_LOCK_STATUS, out_value);
    }
    else
    {
        NF_ERROR_DBG(("UserProfile_IsLocked: out_value is null"));
        ret = SLIM_E_GENERIC;
    }

    NF_EXIT_DBG(("UserProfile_IsLocked"));

    return ret;
}

static slim_int
IVG_GetUserProfile(NPP instance, TNDCObjectInfo *in_obj, TNDCMethodInfo *in_info, slim_int in_argc, slim_char **in_argv, TNDCValue *out_result)
{
    slim_int    ret            =   SLIM_E_INVAL;
    slim_int    meth_index     =   0;
    slim_int    prop_index     =   0;
    TNDCObjectInfo  object;
    TNDCMethodInfo method[USER_PROF_METHOD_MAX];
    TNDCPropInfo prop[USER_PROF_PROP_MAX];
    slim_pix ndc = slim_pix_nil;
    NF_ENTRY_DBG(("IVG_GetUserProfile"));


    slim_memset(method, 0, sizeof(method));
    for(meth_index = 0; meth_index < USER_PROF_METHOD_MAX; meth_index++)
    {
        method[meth_index].fMethodName = SLIM_T(f_user_prof_meth[meth_index].meth_name);
        method[meth_index].fMethodProc = f_user_prof_meth[meth_index].fptr;
        method[meth_index].fUserData   = (slim_opaque)f_user_prof_meth[meth_index].meth_id;
#ifdef NDS_SLIM_CONFIG_LOOM
        method[meth_index].fCallProcArray      = f_proc_array;
        method[meth_index].fConstructProcArray = slim_nil;
#endif
    }

    slim_memset(prop, 0, sizeof(prop));

    for(prop_index = 0; prop_index < USER_PROF_PROP_MAX; prop_index++)
    {
        prop[prop_index].fPropName   = SLIM_T(f_user_prof_prop[prop_index].prop_name);
        prop[prop_index].fGetterProc = f_user_prof_prop[prop_index].fgetter;
        prop[prop_index].fSetterProc = f_user_prof_prop[prop_index].fsetter;
        prop[prop_index].fUserData   = (slim_opaque)f_user_prof_prop[prop_index].prop_id;
    }

    slim_memset(&object, 0, sizeof(object));

    object.fMethods    = SLIM_ARRAYSIZE(method);
    object.fMethodList = method;
    object.fUserData   = 0;

    object.fProps      = SLIM_ARRAYSIZE(prop);
    object.fPropList   = prop;

    ret = NFWRAP_APA_NewNDCObject(instance, &object, out_result, &ndc, NFPLUGIN_NDCDeleteCallback);

    NF_EXIT_DBG(("IVG_GetUserProfile"));

    return ret;
}

static NPError
IVG_GetValue(NPP instance, NPPVariable variable, void *ret_value)
{
    NPError         err         =   NPERR_NO_ERROR;
    slim_int        loop_index  =   0;
    TNDCObjectInfo  object;
    TNDCMethodInfo  method[IVG_PLUGIN_MAX_API_NO];
    slim_pix ndc = slim_pix_nil;

    NF_ENTRY_DBG(("IVG_GetValue"));

    if(variable == NPPVpluginNF3DirectConnect)
    {
        slim_memset(method, 0, sizeof(method));

        for(loop_index = 0; loop_index < IVG_PLUGIN_MAX_API_NO; loop_index++)
        {
            method[loop_index].fMethodName = SLIM_T(f_ivg_meth[loop_index].meth_name);
            method[loop_index].fMethodProc = f_ivg_meth[loop_index].fptr;
            method[loop_index].fUserData   = (slim_opaque)SLIM_T(f_ivg_meth[loop_index].meth_id);
#ifdef NDS_SLIM_CONFIG_LOOM
            method[loop_index].fCallProcArray      = f_proc_array;
            method[loop_index].fConstructProcArray = slim_nil;
#endif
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
    NF_EXIT_DBG(("IVG_GetValue"));

    return err;
}


static void LoadPersonalBits(PERSONAL_BITS_INFO *per_info, TNDCValue *out_result)
{
    UBYTE       bit_value                       =   0;
    UBYTE       bit_pos_in_byte                 =   0;
    slim_int    bit_ori_pos                     =   0;
    slim_int    num_bytes                       =   0;
    slim_int    byte_num                        =   0;
    ULONG       ret_num                         =   0;

    bit_ori_pos = per_info->start_bit;

    /* Personal bytes length will be (num of personal byte*2 +1),
        Because In perosonal data block first n number of byte will
        be personal bit access criteria value and then personal data
        value will be stored from n+1 position,here n = total
        number of region bytes */

    num_bytes = (per_info->personal_bytes_length - 1) / 2;

    while(bit_ori_pos < (per_info->start_bit + per_info->no_of_bits))
    {
        byte_num = bit_ori_pos / 8;
        bit_pos_in_byte = bit_ori_pos % 8;

        /* bit should be between 0 and 8*num_bytes exclusive */
        if(bit_ori_pos < (num_bytes * 8))
        {
            /* check PR bit access criteria first, if any bit is not
               accessable then, "Undefined" should be returned*/
            if(per_info->personal_data_block[1 + byte_num] & (1 << bit_pos_in_byte))
            {

                bit_value = per_info->personal_data_block[1 + num_bytes + byte_num] & (1 << bit_pos_in_byte);
                /* result should be 0 or 1 */
                bit_value >>= bit_pos_in_byte;
                ret_num <<= 1;
                ret_num |= bit_value;
                bit_ori_pos++;

            }
            else
            {
                out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                NF_ERROR_DBG(("LoadPersonalBits : Bit = %d is not accessable",bit_ori_pos));
                break;

            }
        }
        else
        {
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            NF_ERROR_DBG(("LoadPersonalBits: Bit position = %d is out of bound",bit_ori_pos));
            break;
        }
    }
    if(bit_ori_pos == (per_info->start_bit + per_info->no_of_bits))
    {
        out_result->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
        out_result->uInt.fInt= ret_num;
        NF_DBG(("LoadPersonalBits:  personal_bits =%lu",ret_num));
    }

}


static slim_int GetPersonalBits (PERSONAL_BITS_INFO  *personal_data_info, TNDCValue *out_result)
{
    UBYTE               app_id[APP_ID_DESCRIPTOR_LEN]   =   {0};
    STATUS              status                          =   ERROR;
    slim_int            ret                             =   SLIM_E_OK;
    UBYTE               *url                            =   NULL;

    url = NetFrontEng_GetHomePageURL();
    if(NULL != url)
    {
        APPMGRGetAppId(app_id, url);
        /* Pass in zero as the buffer length so that we can find out how much space the buffer needs */
        status = IVG_GETUSERPROFILE((char*)app_id,
                                    f_permission_string,
                                    IVG_PROPERTY_REGION_BITS,
                                    &personal_data_info->personal_bytes_length,
                                    personal_data_info->personal_data_block);


        if((IVG_STATUS_INSUFFICIENT_BUFFER_SIZE == status)
            &&(personal_data_info->personal_bytes_length > 0))
        {
            personal_data_info->personal_data_block = NetfrontMemory_Malloc(personal_data_info->personal_bytes_length);
            if(NULL != personal_data_info->personal_data_block)
            {
                memset(personal_data_info->personal_data_block, 0, personal_data_info->personal_bytes_length);

                /* get the data */
                status = IVG_GETUSERPROFILE((char*)app_id,
                                            f_permission_string,
                                            IVG_PROPERTY_REGION_BITS,
                                            (int*)&personal_data_info->personal_bytes_length,
                                            personal_data_info->personal_data_block);
                if(IVG_STATUS_OK == status)
                {
                    LoadPersonalBits(personal_data_info, out_result);
                }
                else
                {
                    out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                    NF_ERROR_DBG(("GetPersonalBits: Personal bit is not defined"));
                }
                NetfrontMemory_Free(personal_data_info->personal_data_block);
            }
            else
            {
                NF_ERROR_DBG(("GetPersonalBits: Memory allocation failed"));
                ret = SLIM_E_NOMEM;
            }
        }
        else
        {
            out_result->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            NF_ERROR_DBG(("UserProfile_GetPRBits: Personal bit is not defined"));
        }
    }

    return ret;
}


static slim_int NfGetInt32StringProperty(slim_int property, TNDCValue *out_value)
{
    UBYTE       buffer[4]                       =   {0};
    UBYTE       app_id[APP_ID_DESCRIPTOR_LEN]   =   {0};
    UBYTE       loop_index                      =   0;
    UBYTE       ret_str[NF_IVG_INT_32_STR_LEN]  =   {0};
    UBYTE*      url                             =   NULL;
    ULONG       ret_num                         =   0;
    STATUS      status                          =   ERROR;
    slim_int    buf_len                         =   4;
    slim_int    ret                             =   SLIM_E_OK;

    url = NetFrontEng_GetHomePageURL();
    if(NULL != url)
    {
        APPMGRGetAppId(app_id, url);

        status = IVG_GETUSERPROFILE((char*)app_id,
                           f_permission_string,
                           property,
                           &buf_len,
                           buffer);
        if(IVG_STATUS_OK == status)
        {
            for(loop_index= 0; loop_index < buf_len; loop_index++)
            {
                ret_num <<= 8;
                ret_num |= buffer[loop_index];
            }
            APISprintf(0, ret_str, (const UBYTE*)"%d", ret_num);
            out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
            out_value->uString.fString = String_NewCS(SLIM_C(ret_str));
            NF_DBG(("NfGetInt32Property: Property = %d Value = %s",property,ret_str));
        }
        else
        {
            out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            NF_ERROR_DBG(("NfGetInt32Property: value is UNDEFINED"));
        }
    }
    return ret;
}

static slim_int NfGetInt8Property(slim_int property, TNDCValue *out_value)
{
    UBYTE       buffer[1]                       =   {0};
    UBYTE       app_id[APP_ID_DESCRIPTOR_LEN]   =   {0};
    UBYTE*      url                             =   NULL;
    STATUS      status                          =   ERROR;
    slim_int    buf_len                         =   1;
    slim_int    ret                             =   SLIM_E_OK;

    url = NetFrontEng_GetHomePageURL();
    if(NULL != url)
    {
        APPMGRGetAppId(app_id, url);

        status = IVG_GETUSERPROFILE((char*)app_id,
                           f_permission_string,
                           property,
                           &buf_len,
                           buffer);
        if(IVG_STATUS_OK == status)
        {
            out_value->uInt.fType = SLIM_NDC_VALUE_TYPE_INT;
            out_value->uInt.fInt = buffer[0];
            NF_DBG(("NfGetInt8Property: Property = %d Value = %d",property,buffer[0]));
        }
        else
        {
            out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            NF_ERROR_DBG(("NfGetInt8Property: value is UNDEFINED"));
        }
    }
    return ret;
}

static slim_int NfGetBoolProperty(slim_int property, TNDCValue *out_value)
{
    UBYTE       buffer[1]                       =   {0};
    UBYTE       app_id[APP_ID_DESCRIPTOR_LEN]   =   {0};
    UBYTE*      url                             =   NULL;
    STATUS      status                          =   ERROR;
    slim_int    buf_len                         =   1;
    slim_int    ret                             =   SLIM_E_OK;
    USHORT      lock_status                     =   IVG_SYSTEM_UNLOCKED;
    BOOLEAN     is_locked                       =   FALSE;

    url = NetFrontEng_GetHomePageURL();

    if(NULL != url)
    {
        APPMGRGetAppId(app_id, url);

        status = IVG_GETUSERPROFILE((char*)app_id,
                           f_permission_string,
                           property,
                           &buf_len,
                           buffer);

        lock_status = buffer[0];

        NF_DBG(("NfGetBoolProperty: IVG_GETUSERPROFILE - status[%d] Lock Status[%d]",
            status, lock_status));

        if((IVG_STATUS_OK == status) &&
           ((IVG_SYSTEM_LOCKED == lock_status) || (IVG_SYSTEM_UNLOCKED == lock_status)))
        {
            if(IVG_SYSTEM_LOCKED == lock_status)
            {
                is_locked = TRUE;
            }

            out_value->uBool.fType  = SLIM_NDC_VALUE_TYPE_BOOL;
            out_value->uBool.fBool  = is_locked;

            NF_DBG(("NfGetBoolProperty: Property = %d Value = %d", property, is_locked));
        }
        else
        {
            out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
            NF_ERROR_DBG(("NfGetBoolProperty: value is UNDEFINED"));
        }
    }
    else
    {
        NF_ERROR_DBG(("NfGetBoolProperty: url is NULL"));
    }

    return ret;
}

static slim_int NfGetStringProperty(slim_int property, TNDCValue *out_value, slim_int num_chars)
{
    UBYTE       buffer[NF_IVG_MAX_PROP_STRING_LEN]  =   {0};
    UBYTE       app_id[APP_ID_DESCRIPTOR_LEN]       =   {0};
    UBYTE*      url                                 =   NULL;
    STATUS      status                              =   ERROR;
    slim_int    buf_len                             =   num_chars;
    slim_int    ret                                 =   SLIM_E_OK;

    url = NetFrontEng_GetHomePageURL();
    if(NULL != url)
    {
        APPMGRGetAppId(app_id, url);

        if(NF_IVG_MAX_PROP_STRING_LEN > num_chars)
        {

            status = IVG_GETUSERPROFILE((char*)app_id,
                           f_permission_string,
                           property,
                           &buf_len,
                           buffer);
            if(IVG_STATUS_OK == status)
            {
                out_value->uString.fType = SLIM_NDC_VALUE_TYPE_STRING;
                out_value->uString.fString = String_NewCS(SLIM_C(buffer));
                NF_DBG(("NfGetStringProperty: Property = %d Value = %s",property,buffer));
            }
            else
            {
                out_value->uUndefined.fType = SLIM_NDC_VALUE_TYPE_UNDEFINED;
                NF_ERROR_DBG(("NfGetStringProperty: value is UNDEFINED"));
            }
        }
    }
    return ret;
}


#endif /* ENABLE_PLUGIN_IVG_SUPPORT */

