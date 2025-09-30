/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  iVG User Profile: Javascript iVG object family
*  File Name           :  jsivgup.c
*  Author              :  Simon King
*
*  Description         :  This module implements the Javascript iVG User Profile
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   amits  $$Date:   Jul 17 2007 20:13:48  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h>

#include "brow_cfg.h"

#ifdef JSIVG_SUPPORTED

/*jscript include:*/
#include "jsapi.h"
#include "jsstr.h"
#include "jsobj.h"
#include "jsfun.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apicagen.h"

/* iVG interface header */
#include "n3t309.h"
#include "itv_ivg.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"

#include "frame.h"
#include "browser.h"
#include "jsivg.h"
#include "javascr.h"

/* iVG.UserProfile: */
typedef struct tagJSiVGUPPrivate
{
	int personal_region_bytes_length;
	UBYTE *personal_region_bytes_array;
	UBYTE *permission_string;
} JSIVGUP_PRIVATE_DATA;

enum jsivgup_tinyid
{
	JSIVGUP_PROP_CARDID         = -1,
	JSIVGUP_PROP_SUBSCRIBERID   = -2,
	JSIVGUP_PROP_ZIPCODE        = -3,
	JSIVGUP_PROP_COUNTRYCODE    = -4,
	JSIVGUP_PROP_RATINGLEVEL    = -5,
	JSIVGUP_PROP_CHECKDIGIT     = -6,
    JSIVGUP_PROP_SPENDING_LIMIT = -7,
    JSIVGUP_PROP_STB_ID         = -8,
    JSIVGUP_PROP_LOCK_STATUS    = -9,
    JSIVGUP_PROP_CAS_ID         = -10,
	JSIVGUP_PROP_NO_OF_REGION_BITS = -11,
	JSIVGUP_PROP_SI_FILTER      = -12,
	JSIVGUP_PROP_XTV_SUBSCRIBER = -13,
	JSIVGUP_PROP_CARD_STATUS    = -14,
	JSIVGUP_PROP_VERIFIER_VERSION_STRING = -15
};

static JSBool JSiVGUserProfile_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGUserProfile_getPRBit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGUserProfileConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSiVGUserProfileFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSiVGUserProfile_setCertificate(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGUserProfile_checkPIN(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGUserProfile_getSubscriberName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

static void LoadPRBitPrivateData(JSContext *cx, JSObject *obj, JSIVGUP_PRIVATE_DATA *private_data);
static STATUS GetSpendingLimit (CA_DATA *priceStr, JSIVGUP_PRIVATE_DATA *private_data);

static JSPropertySpec f_jsiVGUserProfileProperties[] = {
    {"CardID",	        JSIVGUP_PROP_CARDID,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"SubscriberID",	JSIVGUP_PROP_SUBSCRIBERID,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"ZipCode",	        JSIVGUP_PROP_ZIPCODE,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"CountryCode",	    JSIVGUP_PROP_COUNTRYCODE,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"RatingLevel",	    JSIVGUP_PROP_RATINGLEVEL,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"CardIDCheckDigit",JSIVGUP_PROP_CHECKDIGIT,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"SpendingLimit",	JSIVGUP_PROP_SPENDING_LIMIT,JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"StbID",			JSIVGUP_PROP_STB_ID,		JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"isLocked",	    JSIVGUP_PROP_LOCK_STATUS,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"CasID",	        JSIVGUP_PROP_CAS_ID,    	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {"noOfRegionBits",  JSIVGUP_PROP_NO_OF_REGION_BITS,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
	{"BouquetID",  JSIVGUP_PROP_SI_FILTER,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
	{"isXTV",  JSIVGUP_PROP_XTV_SUBSCRIBER,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
	{"CardStatus",  JSIVGUP_PROP_CARD_STATUS,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
	{"VerifierVersion",  JSIVGUP_PROP_VERIFIER_VERSION_STRING,	JSPROP_PERMANENT | JSPROP_READONLY, JSiVGUserProfile_getProperty,    NULL},
    {0}
};

static JSFunctionSpec f_jsiVGUserProfileMethods[] = {
    {"setCertificate",			JSiVGUserProfile_setCertificate,    1, 0, 0},
	{"getPRBit",				JSiVGUserProfile_getPRBit,			1, 0, 0},
    {"checkPIN",                JSiVGUserProfile_checkPIN,          1, 0, 0},
     {"getSubscriberName",                JSiVGUserProfile_getSubscriberName,          1, 0, 0},
    {0}
};

static JSClass f_jsivgup_class = {
    "UserProfile",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSiVGUserProfileFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

#define SIZEOF_CARDID			(4)
#define SIZEOF_CHECKDIGIT		(1)
#define SIZEOF_SUBSCRIBERID		(4)
#define SIZEOF_ZIPCODE			(9)
#define SIZEOF_COUNTRYCODE		(4)
#define SIZEOF_RATINGLEVEL		(4) /* Variable size up to this value */
#define SIZEOF_SPENDING_LIMIT	(4)
#define SIZEOF_STB_ID			(4)
#define SIZEOF_LOCK_STATUS		(1)
#define CASID_LEN               (2)
#define MAX_RATING_STRING_LEN   (10) /* Maximum length of rating level string */
#define SIZEOF_BOUQUETID		(2)
#define SIZEOF_ISXTV			(1)
#define SIZEOF_CARDSTATUS		(1)
#define SIZEOF_VERIFIERVERSION	(80)
#define SUBSCRIBER_NAME_URI		"INS://iVGNP/33120"

/*****************************************************************************
*
* Function Name :   JSiVGUserProfile_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the iVG.UserProfile object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSiVGUserProfile_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal=JS_TRUE;
	JSIVGUP_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);
    char appId[APP_ID_DESCRIPTOR_LEN];
	int status;
	UBYTE data[SIZEOF_VERIFIERVERSION + 1];
	int length = 0;

    *vp = JSVAL_NULL;

    APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSIVGUP_PROP_CARDID: /* 4 bytes - MSB encoded 32-bit number */
				{
					ULONG card_id;
					UBYTE api_card_id_str[12];

					length = SIZEOF_CARDID;
					memset(data, 0, SIZEOF_CARDID);

					status = IVG_GETUSERPROFILE(appId,
                                                private_data ? private_data->permission_string : NULL,
                                                IVG_PROPERTY_CARD_ID,
                                                &length,
                                                data);

#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_CARD_ID)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        DebugiVGErrorCodeString(status));
#endif
					if (status == IVG_STATUS_OK)
					{
                        card_id = data[0];
                        card_id <<= 8;
                        card_id += data[1];
                        card_id <<= 8;
                        card_id += data[2];
                        card_id <<= 8;
                        card_id += data[3];

						sprintf((char *)api_card_id_str, "%lu", card_id);

						*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)api_card_id_str));
					}
				}
                jsbRetVal = JS_TRUE;
                break;

			case JSIVGUP_PROP_CHECKDIGIT:
				length = SIZEOF_CHECKDIGIT;

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_CARD_ID_CHECK_DIGIT,
                                            &length,
                                            data);

#ifdef OUTPUT_DEBUG_INFO
				DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_CARD_ID_CHECK_DIGIT)=%s\n",
                    appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                    (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                    DebugiVGErrorCodeString(status));
#endif
				if (status == IVG_STATUS_OK)
				{
					*vp = INT_TO_JSVAL(data[0]);
				}
                jsbRetVal = JS_TRUE;
				break;

            case JSIVGUP_PROP_SUBSCRIBERID: /* 4 bytes - MSB encoded 32-bit number */
				{
					ULONG sub_id;
					UBYTE api_sub_id_str[12];

					length = SIZEOF_SUBSCRIBERID;
					memset(data, 0, SIZEOF_SUBSCRIBERID);

					status = IVG_GETUSERPROFILE(appId,
                                                private_data ? private_data->permission_string : NULL,
                                                IVG_PROPERTY_SUBSCRIBER_ID,
                                                &length,
                                                data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_SUBSCRIBER_ID)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        DebugiVGErrorCodeString(status));
#endif

					if (status == IVG_STATUS_OK)
					{
						sub_id = data[0];
                        sub_id <<= 8;
						sub_id += data[1];
                        sub_id <<= 8;
						sub_id += data[2];
                        sub_id <<= 8;
						sub_id += data[3];

						sprintf((char *)api_sub_id_str, "%lu", sub_id);

						*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)api_sub_id_str));
					}
				}
                jsbRetVal = JS_TRUE;
                break;
            case JSIVGUP_PROP_ZIPCODE: /* 8 bytes - ASCII encoded, not terminated */
				length = SIZEOF_ZIPCODE;
				memset(data, 0, SIZEOF_ZIPCODE);

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_ZIPCODE,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
				DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_ZIPCODE)=%s\n",
                    appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                    (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                    DebugiVGErrorCodeString(status));
#endif

				if (status == IVG_STATUS_OK)
				{
					*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)data));
				}
                jsbRetVal = JS_TRUE;
                break;

            case JSIVGUP_PROP_COUNTRYCODE: /* 3 bytes - ASCII encoded, not terminated  */
				length = SIZEOF_COUNTRYCODE;

				memset(data, 0, SIZEOF_COUNTRYCODE);

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_COUNTRY_CODE,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
				DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_COUNTRY_CODE)=%s\n",
                    appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                    (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                    DebugiVGErrorCodeString(status));
#endif

				if (status == IVG_STATUS_OK)
				{
					*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)data));
				}
                jsbRetVal = JS_TRUE;
                break;

            case JSIVGUP_PROP_RATINGLEVEL: /* n bytes - MSB encoded (8n)-bit number (n<=4)*/
				{
					ULONG rating_level = 0;
					UBYTE api_ratinglevel_str[MAX_RATING_STRING_LEN + 1];
                    length = 0;

                    /* Because this is a variable size property we need to determine its size
                       so attempt to get the property value using a zero length buffer */
					status = IVG_GETUSERPROFILE(appId,
                                                private_data ? private_data->permission_string : NULL,
                                                IVG_PROPERTY_RATING_LEVEL,
                                                &length,
                                                data);

                    if (status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE)
                    {
                        if(length > SIZEOF_RATINGLEVEL)
                        {
                            length = SIZEOF_RATINGLEVEL;
                        }
					    memset(data, 0, length);

					    status = IVG_GETUSERPROFILE(appId,
                                                    private_data ? private_data->permission_string : NULL,
                                                    IVG_PROPERTY_RATING_LEVEL,
                                                    &length,
                                                    data);

#ifdef OUTPUT_DEBUG_INFO
					    DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_RATING_LEVEL)=%s\n",
                            appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                            (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                            DebugiVGErrorCodeString(status));
#endif
					    if (status == IVG_STATUS_OK)
					    {
                            int i;
                            for(i = 0; i < length; i++)
                            {
                                rating_level <<= 8;
                                rating_level |= data[i];
                            }
						    sprintf((char *)api_ratinglevel_str, "%lu", rating_level);

						    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)api_ratinglevel_str));
					    }
                    }
				}
                jsbRetVal = JS_TRUE;
                break;

			case JSIVGUP_PROP_SPENDING_LIMIT: /* 4 bytes - MSB encoded 32-bit number */
				{
					CA_DATA priceStr;
					priceStr.buffer = data;
					priceStr.buffer_length = sizeof(data);
					status = GetSpendingLimit(&priceStr, private_data);

					if (status == OK)
					{
						*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)priceStr.buffer));
					}
				}
                jsbRetVal = JS_TRUE;
                break;

			case JSIVGUP_PROP_STB_ID: /* 4 bytes - MSB encoded 32-bit number */
				{
					UBYTE stbIdStr[12];

					length = SIZEOF_STB_ID;
					memset(data, 0, length);

					status = IVG_GETUSERPROFILE(appId,
                                                private_data ? private_data->permission_string : NULL,
                                                IVG_PROPERTY_STB_ID,
                                                &length,
                                                data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_STB_ID, %02X%02X%02X%02X)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        data[0], data[1], data[2], data[3],
                        DebugiVGErrorCodeString(status));
#endif

					if (status == IVG_STATUS_OK)
					{
						sprintf((char *)stbIdStr, "%02X%02X%02X%02X", data[0], data[1], data[2], data[3]);

						*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)stbIdStr));
					}
				}
                jsbRetVal = JS_TRUE;
                break;

			case JSIVGUP_PROP_LOCK_STATUS: /* 1 byte: IVG_SYSTEM_LOCKED, IVG_SYSTEM_UNLOCKED */
				length = SIZEOF_LOCK_STATUS;

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_LOCK_STATUS,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_LOCK_STATUS, %d)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        data[0],
                        DebugiVGErrorCodeString(status));
#endif
				if (status == IVG_STATUS_OK)
				{
					*vp = (data[0] == IVG_SYSTEM_LOCKED) ? JSVAL_TRUE : JSVAL_FALSE;
				}
                jsbRetVal = JS_TRUE;
                break;

            case JSIVGUP_PROP_CAS_ID: /* 2 byte: NDS Specific 0X09,CA System Specific */

                length = CASID_LEN;

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_CAS_ID,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_CAS_ID, %d)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        data[0],
                        DebugiVGErrorCodeString(status));
#endif
				if (status == IVG_STATUS_OK)
				{
                    ULONG returnNum = 0;
	                returnNum = data[0];
		            returnNum <<= 8;
		            returnNum |= data[1];
					*vp = INT_TO_JSVAL(returnNum);
				}
                jsbRetVal = JS_TRUE;
                break;

            case JSIVGUP_PROP_NO_OF_REGION_BITS:
                {
                    int temp_len = 0;
                    status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_REGION_BITS,
                                            &temp_len,
                                            NULL);
                    if(status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE)
                    {
                    	if(temp_len > 0)
                    	{
							temp_len = (temp_len - 1) / 2;
						}
					}
					else
					{
						/* Some problem.*/
						temp_len = 0;
					}
                    *vp = INT_TO_JSVAL((int)(temp_len*8));
                }
                break;
			case JSIVGUP_PROP_XTV_SUBSCRIBER:
				length = SIZEOF_ISXTV;

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_XTV_SUBSCRIBER,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_XTV_SUBSCRIBER, %d)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        data[0],
                        DebugiVGErrorCodeString(status));
#endif

				if (status == IVG_STATUS_OK)
				{
					*vp = (data[0] == IVG_XTV_SUBSCRIBER) ? JSVAL_TRUE : JSVAL_FALSE;
				}
                jsbRetVal = JS_TRUE;
                break;

            case JSIVGUP_PROP_SI_FILTER:

                length = SIZEOF_BOUQUETID;

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_SI_FILTER,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_SI_FILTER, %d)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        data[0],
                        DebugiVGErrorCodeString(status));
#endif

				if (status == IVG_STATUS_OK)
				{
                    ULONG returnNum = 0;
	                returnNum = data[0];
		            returnNum <<= 8;
		            returnNum |= data[1];
					*vp = INT_TO_JSVAL(returnNum);
				}
                jsbRetVal = JS_TRUE;
                break;

			case JSIVGUP_PROP_CARD_STATUS:
				length = SIZEOF_CARDSTATUS;

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_CARD_STATUS,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_CARD_STATUS, %d)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        data[0],
                        DebugiVGErrorCodeString(status));
#endif
				if (status == IVG_STATUS_OK)
				{
					*vp = INT_TO_JSVAL(data[0]);
				}
                jsbRetVal = JS_TRUE;
				break;

            case JSIVGUP_PROP_VERIFIER_VERSION_STRING:
				length = SIZEOF_VERIFIERVERSION;

				status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_VERIFIER_VERSION_STRING,
                                            &length,
                                            data);
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("iVG_GetUserProfile(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, %s, IVG_PROPERTY_VERIFIER_VERSION_STRING, %d)=%s\n",
                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                        (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                        data[0],
                        DebugiVGErrorCodeString(status));
#endif
					data[ length + 1] = '\0';
				if (status == IVG_STATUS_OK)
				{
					*vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)data));
				}
                jsbRetVal = JS_TRUE;
                break;

            default:
                break;
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }

    return(jsbRetVal);
}

/*****************************************************************************
*
* Function Name :   JSiVGUserProfile_getPRBit
* Description   :   Called when the javascript interpreter gets a property
*					of the iVG.UserProfile object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSiVGUserProfile_getPRBit(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGUP_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

	/* Obtain the private data containing the region byte array.
     * This is only done once per object to avoid continuously polling the smart card
     */
	if ((private_data != NULL) && (private_data->personal_region_bytes_array == NULL))
	{
        LoadPRBitPrivateData(cx, obj, private_data);
    }

    if ((private_data != NULL) && (private_data->personal_region_bytes_length > 0))
	{
		if ((argc>=1) && (JSVAL_IS_INT(argv[0])))
		{
			int bit = JSVAL_TO_INT(argv[0]);
			int bit_in_byte = (bit % 8);
			int byte_num = (bit / 8);
			/* CQ#160059 - Region bits are displayed properly in individualization application. */
			int num_bytes = (private_data->personal_region_bytes_length-1)/2;

			/* sanity check - bit should be between 0 and 8*num_bytes exclusive */
			if ((bit >= 0) && (bit < (num_bytes * 8)))
			{
				/* check PR bit access criteria first */
				if (private_data->personal_region_bytes_array[1 + byte_num] & (1 << bit_in_byte))
				{
					UBYTE val;

					val = private_data->personal_region_bytes_array[1 + num_bytes + byte_num] & (1 << bit_in_byte);
					val >>= bit_in_byte; /* result should be 0 or 1 */

					*rval = INT_TO_JSVAL(val);
				}
				/* else, default return value is "undefined" as defined by JavaScript language */
			}
			/* else, default return value is "undefined" as defined by JavaScript language */
		}
	}
    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name : JSiVGUserProfile_setCertificate
* Description   : stores permissions certificate in private data
*
* Parameters    : permissions string
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGUserProfile_setCertificate(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSIVGUP_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    *rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	if (private_data != NULL)
	{
		if ((argc==1) && JSVAL_IS_STRING(argv[0]))
	    {
			JSString *str = JS_ValueToString(cx, argv[0]);
			if (str != NULL)
			{
				private_data->permission_string = JS_malloc(cx, JS_GetStringLength(str) + 1);
				if (private_data->permission_string)
				{
					strcpy((char *)private_data->permission_string, JS_GetStringBytes(str));

                    /* Save a pointer to the current frame in the private data of the object */
			        JS_SetPrivate(cx, obj, private_data);
				}
				else
				{
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("JSiVGUserProfile_setCertificate: Memory allocation failed storing permission string");
#endif
#ifdef REPORT_WARNINGS
            	    Browser_ReportWarning( "iVG.UserProfile.setCertificate: Memory allocation failed storing permission string\n");
#endif
                }
			}
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGUserProfile_setCertificate
* Description   : Determines whether a given user PIN is valid
*
* Parameters    : PIN string
* Changes       :
* Returns       : JS_TRUE if successfully invoked, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGUserProfile_checkPIN(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;
    unsigned int pin_number;
    unsigned char data[4];
    char *sz_pin_code;
    BOOLEAN b_valid = FALSE;
    int ivg_status;

    /* Expect a single string argument containing the PIN number */
    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        sz_pin_code = JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

        /* PIN must be exactly 4 digits */
        if (strlen(sz_pin_code) == 4)
        {
            /* Convert the PIN string to an unsigned integer */
            pin_number = (unsigned int)atoi(sz_pin_code);

            data[0] = (unsigned char)((pin_number & 0xFF000000) >> 24);
            data[1] = (unsigned char)((pin_number & 0x00FF0000) >> 16);
            data[2] = (unsigned char)((pin_number & 0x0000FF00) >> 8);
            data[3] = (unsigned char)(pin_number & 0x000000FF);

            ivg_status = iVG_CheckPIN(0, data, 0);

#ifdef OUTPUT_DEBUG_INFO
		    DEBUG_OutputDebugString("iVG_CheckPIN(0, %02x%02x%02x%02x, 0) => %s\n",
                                    data[0],
                                    data[1],
                                    data[2],
                                    data[3],
                                    DebugiVGErrorCodeString(ivg_status));
#endif

            if (ivg_status == IVG_STATUS_OK)
            {
                b_valid = TRUE;

                /* Notify the EPG that a correct PIN has been validated */
                APPMGRPinValidated((UBYTE *)data);
            }
        }
        *rval = BOOLEAN_TO_JSVAL(b_valid);
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSiVGUserProfile_getSubscriberName
* Description   : Implementation of the iVGUserProfile.GetSubscriberName() method.
*                 Gets the Subscriber name from verifier.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript iVGUserProfile object
*                 IN:  argc - Number of arguments (Zero in this case)
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value (Subscriber name)
* Modifies      : g_browserHrefBuffer
* Returns       : JS_TRUE
*
*****************************************************************************/
static JSBool JSiVGUserProfile_getSubscriberName(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	unsigned char appId[APP_ID_DESCRIPTOR_LEN];
	unsigned char *szUri = (unsigned char*)SUBSCRIBER_NAME_URI;
	int length = MAX_HREF;
	int status;

		*rval = JSVAL_VOID;

		APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

		/* Attempt to get the data using temporary URI buffer first */
		status = IVG_GETUSERPROFILEURI((char *) appId, NULL, szUri, &length, (unsigned char *)g_browserHrefBuffer);

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_GetUserProfileURI(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, NULL, \"%s\", &%d, 0x%08x) => %s\n",
			appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
			szUri, length, g_browserHrefBuffer, DebugiVGErrorCodeString(status));
#endif

		/* Our original buffer was big enough to hold the value */
		if (status == IVG_STATUS_OK)
		{
			g_browserHrefBuffer[length] = '\0';
			*rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)g_browserHrefBuffer));
		}

		/* Need to allocate memory for a bigger buffer to store the value */
		else if (status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE)
		{
			unsigned char *data = BROWSER_malloc(length + 1);

			if (data != NULL)
			{
				/* Get the data */
				status = IVG_GETUSERPROFILEURI((char *) appId, NULL, szUri, &length, data);

#ifdef OUTPUT_DEBUG_INFO
				DEBUG_OutputDebugString("iVG_GetUserProfileURI(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, NULL, \"%s\", &%d, 0x%08x) => %s\n",
					appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
					szUri, length, data, DebugiVGErrorCodeString(status));
#endif

				if (status == IVG_STATUS_OK)
				{
					data[length] = '\0';
					*rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)data));
				}
				BROWSER_free(data);
			}
		}

	return JS_TRUE;

}

/*****************************************************************************
*
* Function Name : InitJSiVGUserProfileClass
* Description   : Initialises the JS iVG.UserProfile class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSiVGUserProfileClass(JSContext *cx, JSObject *obj)
{
	JSObject *rc;

    rc = JS_InitClass(cx,
                        obj, /* Object to create under within hierarchy */
						NULL,
						&f_jsivgup_class,
						JSiVGUserProfileConstruct, /* Constructor */
						0,
						f_jsiVGUserProfileProperties, /* properties */
						f_jsiVGUserProfileMethods, /* methods */
						NULL,
						NULL);

	return(rc);
}

/*****************************************************************************
*
* Function Name : InitJSiVGUserProfileClass
* Description   : Create a new instance of the JS iVG.UserProfile class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/

JSObject *CreateJSiVGUserProfileClass(JSContext *cx, JSObject *obj)
{
    JSObject *rc = JS_ConstructObject(cx, &f_jsivgup_class, NULL, obj);

    return(rc);
}

/*****************************************************************************
*
* Function Name : JSiVGUserProfileConstruct
* Description   : Constructor for the JS iVG.UserProfile object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGUserProfileConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;

    /* If this object is a member of the JS iVG.UserProfile class */
    if (JS_InstanceOf(cx, obj, &f_jsivgup_class, argv))
    {
		JSIVGUP_PRIVATE_DATA *private_data = JS_malloc(cx, sizeof(JSIVGUP_PRIVATE_DATA));

		if (private_data != NULL)
		{
			private_data->personal_region_bytes_length = 0;
			private_data->permission_string = NULL;
            private_data->personal_region_bytes_array = NULL;

			/* Save a pointer to the current frame in the private data of the object */
			JS_SetPrivate(cx, obj, private_data);

			jsbSuccess = JS_TRUE;
		}
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSiVGUserProfileFinalizer
* Description   : Finalizer for the JS iVG.UserProfile object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSiVGUserProfileFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSIVGUP_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

	if (private_data != NULL)
	{
        if (private_data->personal_region_bytes_array != NULL)
		{
			JS_free(cx, private_data->personal_region_bytes_array);
		}
		if (private_data->permission_string != NULL)
		{
			JS_free(cx, private_data->permission_string);
		}
		JS_free(cx, private_data);
	}
}

/*****************************************************************************
*
* Function Name : LoadPRBitPrivateData
* Description   : Acquire PRBit info from verifier. Only needs to be done once
*                 in the life of the object so done when first bit requested.
*                 Cannot be done in constructor since we may need to have the permissions
*                 certificate set first.
*
* Parameters    : JSContext *, JSObject *, JSIVGUP_PRIVATE_DATA *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void LoadPRBitPrivateData(JSContext *cx, JSObject *obj, JSIVGUP_PRIVATE_DATA *private_data)
{
	int status;

    if (private_data != NULL)
    {
        char appId[APP_ID_DESCRIPTOR_LEN];

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

	    /* Pass in zero as the buffer length so that we can find out how much space the buffer needs */
	    status = IVG_GETUSERPROFILE(appId,
                                    private_data ? private_data->permission_string : NULL,
                                    IVG_PROPERTY_REGION_BITS,
                                    &private_data->personal_region_bytes_length,
                                    private_data->personal_region_bytes_array);
#ifdef OUTPUT_DEBUG_INFO
	    DEBUG_OutputDebugString("%d:LoadPRBitPrivateData(%s, IVG_PROPERTY_REGION_BITS)=%s\n",__LINE__,
                (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                DebugiVGErrorCodeString(status));
#endif

	    if ((status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE)
		    && (private_data->personal_region_bytes_length > 0))
	    {
		    private_data->personal_region_bytes_array = JS_malloc(cx, (size_t)private_data->personal_region_bytes_length);
		    if (private_data->personal_region_bytes_array != NULL)
		    {
			    memset(private_data->personal_region_bytes_array, 0, (size_t)private_data->personal_region_bytes_length);

			    status = IVG_GETUSERPROFILE(appId,
                                            private_data ? private_data->permission_string : NULL,
                                            IVG_PROPERTY_REGION_BITS,
                                            &private_data->personal_region_bytes_length,
                                            private_data->personal_region_bytes_array);
#ifdef OUTPUT_DEBUG_INFO
		        DEBUG_OutputDebugString("%d:LoadPRBitPrivateData(%s,IVG_PROPERTY_REGION_BITS)=%s\n",__LINE__,
                            (private_data != NULL) ? (char *)(private_data->permission_string) : "",
                            DebugiVGErrorCodeString(status));
#endif

			    if (status != IVG_STATUS_OK)
			    {
				    private_data->personal_region_bytes_length = 0;
				    JS_free(cx, private_data->personal_region_bytes_array);
				    private_data->personal_region_bytes_array = NULL;

#ifdef OUTPUT_DEBUG_INFO
        			DEBUG_OutputDebugString("LoadPRBitPrivateData: Unable to read PR bits (0x%x)\n", status);
#endif
#ifdef REPORT_WARNINGS
	    		    Browser_ReportWarning( "iVG.UserProfile: Unable to read PR bits (0x%x)\n", status);
#endif
			    }
		    }
		    else
		    {
                private_data->personal_region_bytes_length = 0;
#ifdef OUTPUT_DEBUG_INFO
        		DEBUG_OutputDebugString("LoadPRBitPrivateData: Unable to allocate memory for PR bits\n");
#endif
#ifdef REPORT_WARNINGS
	        	Browser_ReportWarning( "iVG.UserProfile: Unable to allocate memory for PR bits\n", status);
#endif
		    }
	    }

	    /* Save a pointer to the current frame in the private data of the object */
	    JS_SetPrivate(cx, obj, private_data);

    } /* if private_data */
}

static STATUS GetSpendingLimit (CA_DATA *priceStr, JSIVGUP_PRIVATE_DATA *private_data)
{
	STATUS status = ERROR;
    GCA_STATUS gca_status;
    int ivg_status;
	UBYTE data[SIZEOF_SPENDING_LIMIT];
	int length = SIZEOF_SPENDING_LIMIT;
    ULONG tokenPrice;

	if ((priceStr != NULL) && (private_data != NULL))
	{
        char appId[APP_ID_DESCRIPTOR_LEN];

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());
		memset(data, 0, length);

		ivg_status = IVG_GETUSERPROFILE(appId, private_data ? private_data->permission_string : NULL,
										IVG_PROPERTY_SPENDING_LIMIT, &length, data);

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_GetUserProfile(IVG_PROPERTY_SPENDING_LIMIT, %X %X %X %X)=%s\n",
			data[0], data[1], data[2], data[3], DebugiVGErrorCodeString(ivg_status));
#endif

		if (ivg_status == IVG_STATUS_OK)
		{
			/* Get the price in tokens */
			tokenPrice = data[0];
			tokenPrice <<= 8;
			tokenPrice |= data[1];
			tokenPrice <<= 8;
			tokenPrice |= data[2];
			tokenPrice <<= 8;
			tokenPrice |= data[3];

			/* Ignore the currency ID returned. The Core does not support multiple
			   currencies.  Therefore we must assume the currency in use for this
			   option price is the currency whose currency table has been acquired
			   by the Core. */

			/* Convert the token price to a price string that is returned in priceStr */
			gca_status = APICaGetPriceString(tokenPrice, priceStr);

			if (gca_status == GCA_OK)
			{
				status = OK;
			}
		}
	} /* if ((priceStr != NULL) && (private_data != NULL)) */

	return status;
}

#else /* JSIVG_SUPPORTED */

/* Keep the build machine happy */
static int jsivg_dummy;

#endif /* JSIVG_SUPPORTED */

