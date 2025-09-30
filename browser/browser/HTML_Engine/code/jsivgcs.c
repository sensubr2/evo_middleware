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
*  Task/Module Name    :  Javascript iVG CA Status object
*  File Name           :  jsivgcs.c
*  Author              :  Will Gibson
*
*  Description         :  This module implements the Javascript iVG CA Status
*                         object
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.21  $$Author:   amits  $$Date:   Jul 17 2007 20:13:04  $
*
******************************************************************************/

#include <string.h>
#include <stdlib.h>

#include "brow_cfg.h"

#if defined(JSIVG_SUPPORTED) && defined(JSIVGCS_SUPPORTED)

/* JS includes */
#include "jsapi.h"
#include "jsobj.h"
#include "jsfun.h"

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"

/* Interface headers */
#include "n3t309.h"
#include "itv_ivg.h"

#include "apicagen.h"
#include "frame.h"
#include "browser.h"

#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "appmgr.h"
#include "api_ieng.h"

#include "jsivg.h"
#include "jsivgpo.h"
#include "javascr.h"
#include "jsarray.h"

/* Length of URI version parameter that will be appended to
   the end of URIs passed into the JS GetUriVersion() method.
   i.e. "?version" or "&version" */
#define JSIVG_URI_VERSION_PARAM_LENGTH  (8)

/* Maximum length of a DVB url i.e. dvb://xxxx.xxxx.xxxx */
#define DVB_URL_MAX_LENGTH              (20)

/* Maximum length of a iVG CA Status property */
#define IVG_CS_PROP_MAX_SIZE            (16)

/* Invalid property value */
#define JSIVG_VOID                      (0xFF)

/* streamType property values */
#define JSIVG_VIDEO_STREAM              (0)
#define JSIVG_AUDIO_STREAM              (1)
#define JSIVG_PRIVATE_STREAM            (2)
#define JSIVG_SUBTITLE_STREAM           (3)
#define JSIVG_DSMCC_STREAM              (4)

/* accessStatus property values */
#define JSIVG_ACCESS_ALLOWED            (0)
#define JSIVG_ACCESS_NOT_ALLOWED        (1)
#define JSIVG_ACCESS_NOT_AUTHORISED     (2)
#define JSIVG_ACCESS_NEGOTIABLE         (3)

/* Card status property values */
#define JSIVG_PROBLEM_NONE              (1)
#define JSIVG_PROBLEM_CARD_REMOVED      (2)
#define JSIVG_PROBLEM_CARD_INITIALISING (3)
#define JSIVG_PROBLEM_WRONG_CARD        (4)
#define JSIVG_PROBLEM_CARD_FAILED       (5)

/* Stream operation property values */
#define JSIVG_OP_PLAY_LIVE              (1)
#define JSIVG_OP_RECORD                 (2)
#define JSIVG_OP_PLAYBACK               (3)
#define JSIVG_OP_PREPARE_PLAY_LIVE      (4)

/* Non-iVG CA OSD numbers */
#define JSIVG_CA_OSD_RATING_EXCEEDED    (31)
#define JSIVG_CA_OSD_SERVICE_IS_BLOCKED (32)

/* CA Query Return Values */
#define JSIVG_STATUS_OK                 (0)
#define JSIVG_STATUS_AMBIGUOUS_URI      (-1)
#define JSIVG_STATUS_DATA_NOT_FOUND     (-2)
#define JSIVG_STATUS_TOO_MANY_QUERIES   (-3)

typedef struct tagJSiVGCAPrivate
{
    ULONG   request_handle;
    ULONG   stream_operation;
    ULONG   stream_type;
    BOOLEAN parental_rating_exceeded;
    UBYTE   dvb_url[DVB_URL_MAX_LENGTH + 1];
    UBYTE   card_problem;
    UBYTE   num_purchase_options;
    UBYTE   access_status;
    UBYTE   ca_osd_number;
} JSIVGCS_PRIVATE_DATA;

enum jsivgcs_instance_prop_ids
{
	JSIVGCS_PROP_DVBURL       = -1,
	JSIVGCS_PROP_STREAMTYPE   = -2,
    JSIVGCS_PROP_CARDPROBLEM  = -3,
    JSIVGCS_PROP_PARENTRATING = -4,
    JSIVGCS_PROP_NUMPURCHOPTS = -5,
    JSIVGCS_PROP_ACCESSSTATUS = -6,
    JSIVGCS_PROP_CAOSDNUMBER  = -7,
    JSIVGCS_PROP_STREAMOP     = -8
};

enum jsivgcs_static_prop_ids
{
    JSIVGCS_SPROP_STREAM_TYPE_VIDEO         = -1,
    JSIVGCS_SPROP_STREAM_TYPE_AUDIO         = -2,
    JSIVGCS_SPROP_STREAM_TYPE_PRIVATE       = -3,
    JSIVGCS_SPROP_STREAM_TYPE_SUBTITLE      = -4,
    JSIVGCS_SPROP_STREAM_TYPE_DSMCC         = -5,
    JSIVGCS_SPROP_PROBLEM_NONE              = -6,
    JSIVGCS_SPROP_PROBLEM_CARD_REMOVED      = -7,
    JSIVGCS_SPROP_PROBLEM_CARD_INITIALISING = -8,
    JSIVGCS_SPROP_PROBLEM_WRONG_CARD        = -9,
    JSIVGCS_SPROP_PROBLEM_CARD_FAILED       = -10,
    JSIVGCS_SPROP_ACCESS_ALLOWED            = -11,
    JSIVGCS_SPROP_ACCESS_NOT_ALLOWED        = -12,
    JSIVGCS_SPROP_ACCESS_NOT_AUTHORISED     = -13,
    JSIVGCS_SPROP_ACCESS_NEGOTIABLE         = -14,
    JSIVGCS_SPROP_OP_PLAY_LIVE              = -15,
    JSIVGCS_SPROP_OP_RECORD                 = -16,
    JSIVGCS_SPROP_OP_PLAY_BACK              = -17,
    JSIVGCS_SPROP_OP_PREPARE_PLAY_LIVE      = -18,
    JSIVGCS_SPROP_STATUS_AMBIGUOUS_URI      = -19,
    JSIVGCS_SPROP_STATUS_DATA_NOT_FOUND     = -20,
    JSIVGCS_SPROP_STATUS_TOO_MANY_QUERIES   = -21
};

static JSBool JSiVGCaStatus_GetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGCaStatus_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGCaStatus_OverrideLimits(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCaStatus_GetPurchaseOption(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCaStatus_getActiveCaStatusEvents(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCaStatus_isParentalLockPinRequired(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCaStatus_queryCaStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCaStatus_getUriVersion(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCaStatus_getUriData(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCaStatusConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSiVGCaStatusFinalizer(JSContext *cx, JSObject *obj);
static UBYTE GetNumPurchaseOptions(ULONG requestHandle);

/* Instance properties */
static JSPropertySpec f_jsiVGCaStatusInstanceProperties[] = {
    {"dvbUrl",                 JSIVGCS_PROP_DVBURL,       JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {"streamType",             JSIVGCS_PROP_STREAMTYPE,   JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {"cardProblem",            JSIVGCS_PROP_CARDPROBLEM,  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {"parentalRatingExceeded", JSIVGCS_PROP_PARENTRATING, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {"numPurchaseOptions",     JSIVGCS_PROP_NUMPURCHOPTS, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {"accessStatus",           JSIVGCS_PROP_ACCESSSTATUS, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {"caOsdNumber",            JSIVGCS_PROP_CAOSDNUMBER,  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {"streamOperation",        JSIVGCS_PROP_STREAMOP,     JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetInstanceProperty, NULL},
    {0}
};

/* Static properties */
static JSPropertySpec f_jsiVGCaStatusStaticProperties[] = {
    {"VIDEO_STREAM",                  JSIVGCS_SPROP_STREAM_TYPE_VIDEO,         JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"AUDIO_STREAM",                  JSIVGCS_SPROP_STREAM_TYPE_AUDIO,         JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"PRIVATE_STREAM",                JSIVGCS_SPROP_STREAM_TYPE_PRIVATE,       JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"SUBTITLE_STREAM",               JSIVGCS_SPROP_STREAM_TYPE_SUBTITLE,      JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"DSMCC_STREAM",                  JSIVGCS_SPROP_STREAM_TYPE_DSMCC,         JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_PROBLEM_NONE",              JSIVGCS_SPROP_PROBLEM_NONE,              JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_PROBLEM_CARD_REMOVED",      JSIVGCS_SPROP_PROBLEM_CARD_REMOVED,      JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_PROBLEM_CARD_INITIALISING", JSIVGCS_SPROP_PROBLEM_CARD_INITIALISING, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_PROBLEM_WRONG_CARD",        JSIVGCS_SPROP_PROBLEM_WRONG_CARD,        JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_PROBLEM_CARD_FAILED",       JSIVGCS_SPROP_PROBLEM_CARD_FAILED,       JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_ACCESS_ALLOWED",            JSIVGCS_SPROP_ACCESS_ALLOWED,            JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_ACCESS_NOT_ALLOWED",        JSIVGCS_SPROP_ACCESS_NOT_ALLOWED,        JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_ACCESS_NOT_AUTHORISED",     JSIVGCS_SPROP_ACCESS_NOT_AUTHORISED,     JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_ACCESS_NEGOTIABLE",         JSIVGCS_SPROP_ACCESS_NEGOTIABLE,         JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_OP_PLAY_LIVE",              JSIVGCS_SPROP_OP_PLAY_LIVE,              JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_OP_RECORD",                 JSIVGCS_SPROP_OP_RECORD,                 JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_OP_PLAYBACK",               JSIVGCS_SPROP_OP_PLAY_BACK,              JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_OP_PREPARE_PLAY_LIVE",      JSIVGCS_SPROP_OP_PREPARE_PLAY_LIVE,      JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_STATUS_AMBIGUOUS_URI",      JSIVGCS_SPROP_STATUS_AMBIGUOUS_URI,      JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_STATUS_DATA_NOT_FOUND",     JSIVGCS_SPROP_STATUS_DATA_NOT_FOUND,     JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {"IVG_STATUS_TOO_MANY_QUERIES",   JSIVGCS_SPROP_STATUS_TOO_MANY_QUERIES,   JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCaStatus_GetStaticProperty, NULL},
    {0}
};

/* Instance methods */
static JSFunctionSpec f_jsiVGCaStatusInstanceMethods[] = {
    {"OverrideLimits",     JSiVGCaStatus_OverrideLimits,    2, 0, 0},
    {"GetPurchaseOption",  JSiVGCaStatus_GetPurchaseOption, 1, 0, 0},
    {0}
};

static JSFunctionSpec f_jsiVGCaStatusStaticMethods[] = {
    {"GetActiveCaStatusEvents",   JSiVGCaStatus_getActiveCaStatusEvents,   0, 0, 0},
    {"IsParentalLockPinRequired", JSiVGCaStatus_isParentalLockPinRequired, 0, 0, 0},
    {"QueryCaStatus",             JSiVGCaStatus_queryCaStatus,             1, 0, 0},
    {"GetUriVersion",             JSiVGCaStatus_getUriVersion,             1, 0, 0},
    {"GetUriData",                JSiVGCaStatus_getUriData,                1, 0, 0},
    {0}
};

static JSClass f_jsivgcs_class = {
    "iVG_CaStatus",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSiVGCaStatusFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};

/* Number of active CA status queries i.e. that we are waiting to receive a
   response from the iVerifier for */
static USHORT f_activeQueryCount = 0;


/*****************************************************************************
*
* Function Name : InitJSiVGCaStatusClass
* Description   : Initialises the JS iVG_CaStatus object class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : Initialised class prototype
*
*****************************************************************************/
JSObject *InitJSiVGCaStatusClass(JSContext *cx, JSObject *obj)
{
    JSObject *jsClass = NULL;
    int ivg_status;
    unsigned char is_supported[10];
    int length = 10;

    ivg_status = iVG_GetIvgCapabilities(IVG_CA_FOR_ITV_SUPPORT, &length, is_supported);

#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("iVG_GetIvgCapabilities(%s, &%d, %02x) => %s\n",
                            "IVG_CA_FOR_ITV_SUPPORT",
                            length,
                            is_supported,
                            DebugiVGErrorCodeString(ivg_status));
#endif

    if ((ivg_status == IVG_STATUS_OK) || (ivg_status == IVG_STATUS_INSUFFICIENT_BUFFER_SIZE))
    {
        /* Only initialise this class if CA for iTV is supported */
        if (is_supported[0] == IVG_SUPPORTED)
        {
            jsClass = JS_InitClass(cx,
                                   obj,
                                   NULL,
                                   &f_jsivgcs_class,
                                   JSiVGCaStatusConstruct,            /* Constructor */
                                   1,                                 /* 1 arg for constructor */
                                   f_jsiVGCaStatusInstanceProperties, /* Instance properties */
                                   f_jsiVGCaStatusInstanceMethods,    /* Instance methods */
                                   f_jsiVGCaStatusStaticProperties,   /* Static properties */
                                   f_jsiVGCaStatusStaticMethods);     /* Static methods */
        }
#ifdef REPORT_WARNINGS
        else
        {
            Browser_ReportWarning("JavaScript CA for iTV is not supported (iVG_CaStatus object unavailable)\n");
        }
#endif
    }
    return jsClass;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatusConstruct
* Description   : Constructor for the JS iVG_CaStatus object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
JSBool JSiVGCaStatusConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool                  jsbSuccess = JS_FALSE;
    JSIVGCS_PRIVATE_DATA    *pdata = NULL;
    UBYTE                   data[IVG_CS_PROP_MAX_SIZE];
    UBYTE                   ca_access;
    USHORT                  transport_stream_id;
    USHORT                  service_id;
    USHORT                  network_id;
    long                    stream_type;
    int                     length = sizeof(data);
    int                     status;
    BOOLEAN                 is_iECM = 0;

    if (JS_InstanceOf(cx, obj, &f_jsivgcs_class, argv))
    {
        /* Check for a single integer argument */
        if ((argc == 1) && JSVAL_IS_INT(argv[0]))
        {
            pdata = JS_malloc(cx, sizeof(JSIVGCS_PRIVATE_DATA));

            if (pdata != NULL)
            {
                jsint requestHandler =  JSVAL_TO_INT(argv[0]);
                memset(pdata, JSIVG_VOID, sizeof(JSIVGCS_PRIVATE_DATA)); 
                pdata->request_handle = (ULONG)requestHandler;
                
                is_iECM = APIFindCaQueryHandle(pdata->request_handle); 
                
                if(!is_iECM)
                {
                    
                    /* Get the service reference info */
                    status = iVG_GetCaProperties((unsigned long)(pdata->request_handle), IVG_SERVICE_REFERENCE, &length, (unsigned char *)&data[0]);
                    
#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x) => %s\n",
                        pdata->request_handle,
                        "IVG_SERVICE_REFERENCE",
                        length,
                        data[0],
                        data[1],
                        data[2],
                        data[3],
                        data[4],
                        data[5],
                        data[6],
                        data[7],
                        data[8],
                        data[9],
                        data[10],
                        data[11],
                        data[12],
                        data[13],
                        data[14],
                        data[15],
                        DebugiVGErrorCodeString(status));
#endif
                    
                    if (status == IVG_STATUS_OK)
                    {
                        /* Determine sevice ID, network ID and transport stream ID */
                        service_id = data[0];
                        service_id <<= 8;
                        service_id |= data[1];
                        
                        transport_stream_id = data[2];
                        transport_stream_id <<= 8;
                        transport_stream_id |= data[3];
                        
                        network_id = data[4];
                        network_id <<= 8;
                        network_id |= data[5];
                        
                        /* Format the DVB URL string */
                        sprintf((char *)pdata->dvb_url, "dvb://%X.%X.%X", network_id, transport_stream_id, service_id);
                    }
                    else
                    {
                        JS_SetPrivate(cx, obj, pdata);
                        return JS_TRUE;
                    }
                    /* get the stream type */
                    status = iVG_GetCaProperties((unsigned long)(pdata->request_handle), IVG_STREAM_REFERENCE, &length, (unsigned char *)&data[0]);
                    
#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x%02x%02x%02x%02x%02x%02x%02x) => %s\n",
                        pdata->request_handle,
                        "IVG_STREAM_REFERENCE",
                        length,
                        data[0],
                        data[1],
                        data[2],
                        data[3],
                        data[4],
                        data[5],
                        data[6],
                        data[7],
                        DebugiVGErrorCodeString(status));
#endif
                    
                    if (status == IVG_STATUS_OK)
                    {
                        stream_type = data[4];
                        stream_type <<= 8;
                        stream_type |= data[5];
                        stream_type <<= 8;
                        stream_type |= data[6];
                        stream_type <<= 8;
                        stream_type |= data[7];
                        
                        switch(stream_type)
                        {
                        case CA_STREAM_TYPE_VIDEO_MASK:
                            pdata->stream_type = JSIVG_VIDEO_STREAM;
                            break;
                            
                        case CA_STREAM_TYPE_AUDIO_MASK:
                            pdata->stream_type = JSIVG_AUDIO_STREAM;
                            break;
                            
                            /* Private data stream types */
                        case CA_STREAM_TYPE_LOWSPEED_MASK:
                        case CA_STREAM_TYPE_TELETXT_MASK:
                        case CA_STREAM_TYPE_TRIGGER_MASK:
                            pdata->stream_type = JSIVG_PRIVATE_STREAM;
                            break;
                            
                        case CA_STREAM_TYPE_SUBTITLES_MASK:
                            pdata->stream_type = JSIVG_SUBTITLE_STREAM;
                            break;
                            
                        case CA_STREAM_TYPE_DSMCC_MASK:
                            pdata->stream_type = JSIVG_DSMCC_STREAM;
                            break;
                            
                        default:
                            JS_SetPrivate(cx, obj, pdata);
                            return JS_TRUE;
                        }
                    }
                    else
                    {
                        JS_SetPrivate(cx, obj, pdata);
                        return JS_TRUE;
                    }
                }
                /* get the stream operation */
                status = iVG_GetCaProperties((unsigned long)pdata->request_handle, IVG_STREAM_OPERATION, &length, (unsigned char *)data);
                
#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x%02x%02x%02x) => %s\n",
                    pdata->request_handle,
                    "IVG_STREAM_OPERATION",
                    length,
                    data[0],
                    data[1],
                    data[2],
                    data[3],
                    DebugiVGErrorCodeString(status));
#endif
                if (status == IVG_STATUS_OK)
                {
                    pdata->stream_operation = data[0];
                    pdata->stream_operation <<= 8;
                    pdata->stream_operation |= data[1];
                    pdata->stream_operation <<= 8;
                    pdata->stream_operation |= data[2];
                    pdata->stream_operation <<= 8;
                    pdata->stream_operation |= data[3];
                }
                else
                {
                    JS_SetPrivate(cx, obj, pdata);
                    return JS_TRUE;
                }
                
                
                /* Check whether there is a card problem */
                status = iVG_GetCaProperties((unsigned long)(pdata->request_handle), IVG_IS_CARD_PROBLEM, &length, (unsigned char *)&data[0]);
                
#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x) => %s\n",
                    pdata->request_handle,
                    "IVG_IS_CARD_PROBLEM",
                    length,
                    data[0],
                    DebugiVGErrorCodeString(status));
#endif
                
                if (status == IVG_STATUS_OK)
                {
                    pdata->card_problem = data[0];
                }
                if ( (status != IVG_STATUS_OK) || (data[0] != IVG_CARD_OK) )
                {
                    JS_SetPrivate(cx, obj, pdata);
                    return JS_TRUE;
                }
                
                
                /* Check whether the rating limit has been exceeded */
                status = iVG_GetCaProperties((unsigned long)pdata->request_handle, IVG_IS_RATING_LIMIT_EXCEEDED, &length, (unsigned char *)&data[0]);
                
#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x) => %s\n",
                    pdata->request_handle,
                    "IVG_IS_RATING_LIMIT_EXCEEDED",
                    length,
                    data[0],
                    DebugiVGErrorCodeString(status));
#endif
                
                if (status == IVG_STATUS_OK)
                {
                    pdata->parental_rating_exceeded = (data[0] == IVG_RATING_LIMIT_EXCEEDED) ? TRUE : FALSE;
                }
                if ( (status != IVG_STATUS_OK) || (data[0] != IVG_NO_LIMIT_PROBLEM) )
                {
                    JS_SetPrivate(cx, obj, pdata);
                    return JS_TRUE;
                }
                
                
                /* get the number of purchase options */
#ifdef JSIVGPO_SUPPORTED
                pdata->num_purchase_options = GetNumPurchaseOptions(pdata->request_handle);
#else
                pdata->num_purchase_options = 0;
#endif /* JSIVGPO_SUPPORTED */

                /* Get the CA access status */
                status = iVG_GetCaProperties((unsigned long)(pdata->request_handle), IVG_CA_STATUS, &length, (unsigned char *)&data[0]);
                
#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x) => %s\n",
                    pdata->request_handle,
                    "IVG_CA_STATUS",
                    length,
                    data[0],
                    DebugiVGErrorCodeString(status));
#endif
                
                if (status == IVG_STATUS_OK)
                {
                    ca_access = data[0];
                    switch(ca_access)
                    {
                    case IVG_CA_ACCESS_ALLOWED:
                        pdata->access_status = JSIVG_ACCESS_ALLOWED;
                        break;
                        
                    case IVG_CA_ACCESS_NOT_ALLOWED:
                    case IVG_CA_NEGOTIABLE_ACCESS:    
                        status = iVG_GetCaProperties((unsigned long)(pdata->request_handle), IVG_IS_PURCHASE_INFO_AVAILABLE, &length, (unsigned char *)&data[0]);
                        if ( (status == IVG_STATUS_OK) && (data[0] == IVG_NO_PURCHASE_INFO) )
                        {
                            status = iVG_GetCaProperties((unsigned long)(pdata->request_handle), IVG_IS_SERVICE_AUTHORIZED, &length, (unsigned char *)&data[0]);
#ifdef OUTPUT_DEBUG_INFO
                            DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x) => %s\n",
                                pdata->request_handle,
                                "IVG_IS_SERVICE_AUTHORIZED",
                                length,
                                data[0],
                                DebugiVGErrorCodeString(status));
#endif
                            if ((status == IVG_STATUS_OK) && (data[0] == IVG_NOT_AUTHORIZED_SERVICE))
                            {
                                pdata->access_status = JSIVG_ACCESS_NOT_AUTHORISED;
                                JS_SetPrivate(cx, obj, pdata);
                                return JS_TRUE;
                            }
                        }              
                        if( status == IVG_STATUS_OK )
                        {
                            if (ca_access == IVG_CA_NEGOTIABLE_ACCESS)
                            {
                                pdata->access_status = JSIVG_ACCESS_NEGOTIABLE;
                            }
                            else if (ca_access == IVG_CA_ACCESS_NOT_ALLOWED)
                            {
                                pdata->access_status = JSIVG_ACCESS_NOT_ALLOWED;
                                JS_SetPrivate(cx, obj, pdata);
                                return JS_TRUE;
                            }
                        }
                        else
                        {
                            JS_SetPrivate(cx, obj, pdata);
                            return JS_TRUE;
                        }
                        break;
                    default:
                        JS_SetPrivate(cx, obj, pdata);
                        return JS_TRUE;
                    }
                }
                else
                {
                    JS_SetPrivate(cx, obj, pdata);
                    return JS_TRUE;
                }
                
                
                /*Code of an explanatory on-screen message that the application can display when
                property_id IVG_CA_STATUS returns JSIVG_ACCESS_NOT_ALLOWED or JSIVG_ACCESS_NEGOTIABLE*/
                
                if(pdata->access_status == JSIVG_ACCESS_NOT_ALLOWED || pdata->access_status == JSIVG_ACCESS_NEGOTIABLE)
                {
                    
                    status = iVG_GetCaProperties((unsigned long)pdata->request_handle, IVG_CA_OSD_NUMBER, &length, (unsigned char *)data);
                    
#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x) => %s\n",
                        pdata->request_handle,
                        "IVG_CA_OSD_NUMBER",
                        length,
                        data[0],
                        DebugiVGErrorCodeString(status));
#endif
                    if (status == IVG_STATUS_OK)
                    {
                        pdata->ca_osd_number = data[0];
                    }
                    else
                    {
                        JS_SetPrivate(cx, obj, pdata);
                        return JS_TRUE;
                    }
                    
                }
                /* Store all private data for this object */
                JS_SetPrivate(cx, obj, pdata);
                }
#ifdef REPORT_WARNINGS
                else
                {
                    Browser_ReportWarning("Memory allocation failed: JSiVGCaStatusConstruct - privateData\n");
                }
#endif
                jsbSuccess = JS_TRUE;
        }
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatusFinalizer
* Description   : Finalizer for the JS iVG_CaStatus object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSiVGCaStatusFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSIVGCS_PRIVATE_DATA *pdata = JS_GetPrivate(cx, obj);

    if (pdata != NULL)
    {
        JS_free(cx, pdata);
        pdata = NULL;
    }
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_GetInstanceProperty
* Description   : Gets an instance property of the JS iVG_CaStatus object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCaStatus_GetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    JSIVGCS_PRIVATE_DATA *pdata = NULL;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        /* Initialise the return value to undefined */
        *vp = JSVAL_VOID;

        pdata = JS_GetPrivate(cx, obj);

        /* If we have private data i.e. the request handle */
        if (pdata != NULL)
        {
            slot = JSVAL_TO_INT(id);

            switch (slot)
            {
                case JSIVGCS_PROP_DVBURL:
                    {
                        *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)pdata->dvb_url));
                    }
                    break;

                case JSIVGCS_PROP_STREAMTYPE:
                    {
                        *vp = INT_TO_JSVAL(pdata->stream_type);
                    }
                    break;

                case JSIVGCS_PROP_NUMPURCHOPTS:
                    {
                        *vp = INT_TO_JSVAL(pdata->num_purchase_options);
                    }
                    break;

                case JSIVGCS_PROP_ACCESSSTATUS:
                    {
                        *vp = INT_TO_JSVAL(pdata->access_status);
                    }
                    break;

                case JSIVGCS_PROP_CARDPROBLEM:
                    {
                        *vp = INT_TO_JSVAL(pdata->card_problem);
                    }
                    break;

                case JSIVGCS_PROP_PARENTRATING:
                    {
                        *vp = BOOLEAN_TO_JSVAL(pdata->parental_rating_exceeded);
                    }
                    break;

                case JSIVGCS_PROP_CAOSDNUMBER:
                    {
                        *vp = INT_TO_JSVAL(pdata->ca_osd_number);
                    }
                    break;

                case JSIVGCS_PROP_STREAMOP:
                    {
                        *vp = INT_TO_JSVAL(pdata->stream_operation);
                    }
                    break;

                default:
                    break;
            }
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
* Function Name : JSiVGCaStatus_GetStaticProperty
* Description   : Gets a static property of the JS iVG_CaStatus object
*
* Parameters    : JSContext *, JSObject *, jsval, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCaStatus_GetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch (slot)
        {
            case JSIVGCS_SPROP_STREAM_TYPE_VIDEO:
                *vp = INT_TO_JSVAL(JSIVG_VIDEO_STREAM);
                break;

            case JSIVGCS_SPROP_STREAM_TYPE_AUDIO:
                *vp = INT_TO_JSVAL(JSIVG_AUDIO_STREAM);
                break;

            case JSIVGCS_SPROP_STREAM_TYPE_PRIVATE:
                *vp = INT_TO_JSVAL(JSIVG_PRIVATE_STREAM);
                break;

            case JSIVGCS_SPROP_STREAM_TYPE_SUBTITLE:
                *vp = INT_TO_JSVAL(JSIVG_SUBTITLE_STREAM);
                break;

            case JSIVGCS_SPROP_STREAM_TYPE_DSMCC:
                *vp = INT_TO_JSVAL(JSIVG_DSMCC_STREAM);
                break;

            case JSIVGCS_SPROP_ACCESS_ALLOWED:
                *vp = INT_TO_JSVAL(JSIVG_ACCESS_ALLOWED);
                break;

            case JSIVGCS_SPROP_ACCESS_NOT_ALLOWED:
                *vp = INT_TO_JSVAL(JSIVG_ACCESS_NOT_ALLOWED);
                break;

            case JSIVGCS_SPROP_ACCESS_NOT_AUTHORISED:
                *vp = INT_TO_JSVAL(JSIVG_ACCESS_NOT_AUTHORISED);
                break;

            case JSIVGCS_SPROP_ACCESS_NEGOTIABLE:
                *vp = INT_TO_JSVAL(JSIVG_ACCESS_NEGOTIABLE);
                break;

            case JSIVGCS_SPROP_PROBLEM_NONE:
                *vp = INT_TO_JSVAL(IVG_CARD_OK);
                break;

            case JSIVGCS_SPROP_PROBLEM_CARD_REMOVED:
                *vp = INT_TO_JSVAL(IVG_CARD_REMOVED);
                break;

            case JSIVGCS_SPROP_PROBLEM_CARD_INITIALISING:
                *vp = INT_TO_JSVAL(IVG_CARD_INITIALIZING);
                break;

            case JSIVGCS_SPROP_PROBLEM_WRONG_CARD:
                *vp = INT_TO_JSVAL(IVG_WRONG_CARD);
                break;

            case JSIVGCS_SPROP_PROBLEM_CARD_FAILED:
                *vp = INT_TO_JSVAL(IVG_CARD_FAILED);
                break;

            case JSIVGCS_SPROP_OP_PLAY_LIVE:
                *vp = INT_TO_JSVAL(IVG_CA_OP_PLAY_LIVE);
                break;

            case JSIVGCS_SPROP_OP_RECORD:
                *vp = INT_TO_JSVAL(IVG_CA_OP_RECORD);
                break;

            case JSIVGCS_SPROP_OP_PLAY_BACK:
                *vp = INT_TO_JSVAL(IVG_CA_OP_PLAY_BACK);
                break;

            case JSIVGCS_SPROP_OP_PREPARE_PLAY_LIVE:
                *vp = INT_TO_JSVAL(IVG_CA_OP_PREPARE_PLAY_LIVE);
                break;

            case JSIVGCS_SPROP_STATUS_AMBIGUOUS_URI:
                *vp = INT_TO_JSVAL(JSIVG_STATUS_AMBIGUOUS_URI);
                break;

            case JSIVGCS_SPROP_STATUS_DATA_NOT_FOUND:
                *vp = INT_TO_JSVAL(JSIVG_STATUS_DATA_NOT_FOUND);
                break;

            case JSIVGCS_SPROP_STATUS_TOO_MANY_QUERIES:
                *vp = INT_TO_JSVAL(JSIVG_STATUS_TOO_MANY_QUERIES);
                break;

            default:
                *vp = JSVAL_VOID;
                break;
        }
    }
    else
    {
        jsbRetVal = JS_FALSE;
    }


    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_OverrideLimits
* Description   : OverrideLimits() method for the JS iVG_CaStatus object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCaStatus_OverrideLimits(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool jsbSuccess = JS_TRUE;
    BOOLEAN bUnlocked = FALSE;
    unsigned int pinNumber;
    unsigned char override;
    unsigned char data[4];
    char *szPinCode = NULL;
    int status;

    /* Check the arguments i.e. integer, boolean */
    if ((argc == 2) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_BOOLEAN(argv[1]))
    {
        szPinCode = JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

        /* Must have exactly 4 digits for the PIN */
        if (strlen(szPinCode) == 4)
        {
            /* Convert the PIN string to an unsigned integer */
            pinNumber = (unsigned int)atoi(szPinCode);

            data[0] = (unsigned char)((pinNumber & 0xFF000000) >> 24);
            data[1] = (unsigned char)((pinNumber & 0x00FF0000) >> 16);
            data[2] = (unsigned char)((pinNumber & 0x0000FF00) >> 8);
            data[3] = (unsigned char)(pinNumber & 0x000000FF);

            /* Set the override value */
            override = (JSVAL_TO_BOOLEAN(argv[1]) == TRUE) ? IVG_OVERRIDE : IVG_NOT_OVERRIDE;

            status = iVG_OverrideLimits(data, override);

#ifdef OUTPUT_DEBUG_INFO
		    DEBUG_OutputDebugString("iVG_OverrideLimits(%02x%02x%02x%02x, %02x) => %s\n",
                                    data[0],
                                    data[1],
                                    data[2],
                                    data[3],
                                    override,
                                    DebugiVGErrorCodeString(status));
#endif

            if (status == IVG_STATUS_OK)
            {
                if (override == IVG_OVERRIDE)
                {
                    /* CQ20618 WG : Notify the application that we have successfully
                       overriden the user limits */
                    APPMGRUserLimitsOverriden();

                    bUnlocked = TRUE;
                }
            }
        }
        *rval = BOOLEAN_TO_JSVAL(bUnlocked);
    }
    else
    {
        jsbSuccess = JS_FALSE;
    }

	return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_GetPurchaseOption
* Description   : GetPurchaseOption() method for the JS iVG_CaStatus object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if invoked correctly, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCaStatus_GetPurchaseOption(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;
    JSIVGCS_PRIVATE_DATA *pdata;
    JSObject *jsPurchOption;
    UBYTE option_index;
    UBYTE num_options;

    /* Check for a single option index argument */
    if ((argc == 1) && JSVAL_IS_INT(argv[0]))
    {
        /* Initialise return value to undefined */
        *rval = JSVAL_VOID;

#ifdef JSIVGPO_SUPPORTED
        option_index = (UBYTE)JSVAL_TO_INT(argv[0]);

        pdata = JS_GetPrivate(cx, obj);

        if (pdata != NULL)
        {
            /* Get the total number of options available */
            num_options = GetNumPurchaseOptions(pdata->request_handle);

            /* If the supplied option index is less than the number of options available */
            if (option_index < num_options)
            {
                jsPurchOption = CreateJSiVGPurchaseOption(cx, pdata->request_handle, option_index);

                if (jsPurchOption != NULL)
                {
                    *rval = OBJECT_TO_JSVAL(jsPurchOption);
                }
            }
        }
#endif /* JSIVGPO_SUPPORTED */

        jsbSuccess = JS_TRUE;
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_getActiveCaStatusEvents
* Description   : Requests that all active CA status events are re-sent by the
*                 Verifier.  The number of active CA status events will be
*                 returned to the JavaScript application.
*
* Parameters    : OUT: rval - Number of active CA status events
* Changes       :
* Returns       : JS_TRUE always
*
*****************************************************************************/
static JSBool JSiVGCaStatus_getActiveCaStatusEvents(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    int ivg_status;
    int num_ca_events;

    ivg_status = iVG_GetAllCaStatuses(&num_ca_events);

    if (ivg_status == IVG_STATUS_OK)
    {
        /* Return the number of active events */
        *rval = INT_TO_JSVAL(num_ca_events);
    }
    else
    {
        /* Return undefined */
        *rval = JSVAL_VOID;
    }
    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_isParentalLockPinRequired
* Description   : Determines whether a parental lock PIN is required to
*                 overcome a parental lock (rating) exception.  If a PIN is
*                 required then the interactive application will need to
*                 call the OverrideLimits() method to overcome the exception.
*
* Parameters    : OUT: rval - Flag indicating whether a parental lock PIN is
*                             required. Set to true if a PIN is required or
*                             false otherwise.
* Changes       :
* Returns       : JS_TRUE always
*
*****************************************************************************/
static JSBool JSiVGCaStatus_isParentalLockPinRequired(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status;
    BOOLEAN pinRequired;

    status = APPMGRIsParentalLockPinRequired(&pinRequired);

    if (status == OK)
    {
        *rval = BOOLEAN_TO_JSVAL(pinRequired);
    }
    /* By default always require a PIN. This catches the case when the EPG
       has not registered a PIN required callback with the application manager */
    else
    {
        *rval = BOOLEAN_TO_JSVAL(TRUE);
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_queryCaStatus
* Description   : Implementation of the iVG_CaStatus.QueryCaStatus() method.
*                 This queries the CA status of a particular CA Package. If
*                 successful the Verifier will respond to the query by sending
*                 a CA status event.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript document object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if valid JavaScript parameters have been passed or
*                 JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCaStatus_queryCaStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc >= 1) && JSVAL_IS_STRING(argv[0]))
    {
        if (f_activeQueryCount < MAX_IVG_QUERY)
        {
            int status;
            unsigned char appId[APP_ID_DESCRIPTOR_LEN];
            unsigned char *szUri;
            unsigned long requestHandle;

            APPMGRGetAppId(appId, GetCurrentJSURL());
            szUri = (unsigned char *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

            /* Issue the CA status query */
#ifdef IVG_LEGACY
			status = IVG_QUERYCACONDITION((char *) appId, szUri, NULL, &requestHandle, NULL);
#else
            status = IVG_QUERYCACONDITION((char *) appId, NULL, szUri, &requestHandle, NULL);
#endif /* IVG_LEGACY*/

            switch(status)
            {
                case IVG_STATUS_OK:
                    {
                        /* Increment the query count */
                        f_activeQueryCount++;
#ifdef OUTPUT_DEBUG_INFO
                        DEBUG_OutputDebugString("Incremented active CA query count (%d)\n", f_activeQueryCount);
#endif

                        /* Store a record of this request handle so that we can avoid
                           shutting down interactive if the CA status event for this
                           request handle is not handled later */
                        APIStoreCaQueryHandle((ULONG)requestHandle);

                        /* Return the request handle */
                        *rval = INT_TO_JSVAL(requestHandle);
                    }
                    break;

                case IVG_STATUS_AMBIGUOUS_URI:
                    {
                        /* Return -1 */
                        *rval = INT_TO_JSVAL(JSIVG_STATUS_AMBIGUOUS_URI);
                    }
                    break;

                case IVG_STATUS_DATA_NOT_FOUND:
                    {
                        /* Return -2 */
                        *rval = INT_TO_JSVAL(JSIVG_STATUS_DATA_NOT_FOUND);
                    }
                    break;

                default:
                    {
                        /* Return undefined */
                        *rval = JSVAL_VOID;
                    }
                    break;
            }
        }
        else
        {
            *rval = INT_TO_JSVAL(JSIVG_STATUS_TOO_MANY_QUERIES);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString("Exceeded maximum active CA query count (%d)\n", f_activeQueryCount);
#endif
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_getUriVersion
* Description   : Implementation of the iVG_CaStatus.GetUriVersion() method.
*                 Gets the version that is associated with a given CA package
*                 component in the current CA configuration.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript iVG_CaStatus object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      : g_browserHrefBuffer
* Returns       : JS_TRUE if valid JavaScript parameters have been passed or
*                 JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCaStatus_getUriVersion(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        UBYTE *szTemp = (UBYTE *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

        /* Determine length of URI with version parameter */
        int length = strlen((char *)szTemp) + JSIVG_URI_VERSION_PARAM_LENGTH;

        /* Initialise return value to undefined */
        *rval = JSVAL_VOID;

        /* If the URI can fit into our buffer */
        if (length < MAX_HREF)
        {
            int status;
            unsigned char appId[APP_ID_DESCRIPTOR_LEN];
            unsigned char version;

            /* Copy the supplied URI into the buffer */
            strcpy((char *)g_browserHrefBuffer, (char *)szTemp);

            /* Append the version parameter */
            szTemp = (UBYTE *)strchr((char *)g_browserHrefBuffer, '?');

            if (szTemp != NULL)
            {
                strcat((char *)g_browserHrefBuffer, "&version");
            }
            else
            {
                strcat((char *)g_browserHrefBuffer, "?version");
            }

            APPMGRGetAppId(appId, GetCurrentJSURL());

            length = 1;

            /* Get the URI version */
            status = IVG_GETUSERPROFILEURI((char *) appId, NULL, (unsigned char *)g_browserHrefBuffer, &length, (unsigned char *)&version);

#ifdef OUTPUT_DEBUG_INFO
		    DEBUG_OutputDebugString("iVG_GetUserProfileURI(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, NULL, \"%s\", &%d, &%d) => %s\n",
                appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                g_browserHrefBuffer, length, version, DebugiVGErrorCodeString(status));
#endif /* OUTPUT_DEBUG_INFO */

            if (status == IVG_STATUS_OK)
            {
                *rval = INT_TO_JSVAL(version);
            }
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

/*****************************************************************************
*
* Function Name : JSiVGCaStatus_getUriData
* Description   : Implementation of the iVG_CaStatus.GetUriData() method.
*                 Gets the application data that is associated with a given
*                 URI string.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript iVG_CaStatus object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      : g_browserHrefBuffer
* Returns       : JS_TRUE if valid JavaScript parameters have been passed or
*                 JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCaStatus_getUriData(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 1) && JSVAL_IS_STRING(argv[0]))
    {
        unsigned char appId[APP_ID_DESCRIPTOR_LEN];
        unsigned char *szUri;
        int length = MAX_HREF;
        int status;

        /* Initialise return value to undefined */
        *rval = JSVAL_VOID;

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());
        szUri = (unsigned char *)JS_GetStringBytes(JSVAL_TO_STRING(argv[0]));

        /* Attempt to get the data using our temporary URI buffer first */
        status = IVG_GETUSERPROFILEURI((char *) appId, NULL, szUri, &length, (unsigned char *)g_browserHrefBuffer);

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_GetUserProfileURI(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, NULL, \"%s\", &%d, 0x%08x) => %s\n",
            appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
            szUri, length, g_browserHrefBuffer, DebugiVGErrorCodeString(status));
#endif /* OUTPUT_DEBUG_INFO */

        /* Our original buffer was big enough to hold the value */
        if (status == IVG_STATUS_OK)
        {

            JSObject *arrObj;
            jsint i = 0;
            g_browserHrefBuffer[length] = '\0';
            arrObj = (JSObject*)js_NewArrayObject(cx, 0, NULL);

            JS_AddRoot(cx, &arrObj);

            for(i = 0; i < length; i++)
            {
                jsval vp = INT_TO_JSVAL((int)g_browserHrefBuffer[i]);
                JS_SetElement(cx, arrObj, i, &vp);
            }

            JS_RemoveRoot(cx, &arrObj);

            *rval = OBJECT_TO_JSVAL(arrObj);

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
#endif /* OUTPUT_DEBUG_INFO */

                if (status == IVG_STATUS_OK)
                {
                    data[length] = '\0';
                    *rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)data));
                }
                BROWSER_free(data);
            }
        }
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}

#ifdef JSIVGPO_SUPPORTED
/*****************************************************************************
*
* Function Name : GetNumPurchaseOptions
* Description   : Gets the number of purchase options associated with a
*                 particular CA status event
*
* Parameters    : requestHandle - Request handle for CA status event
* Changes       :
* Returns       : The number of associated purchase options
*
*****************************************************************************/
static UBYTE GetNumPurchaseOptions(ULONG requestHandle)
{
    unsigned char data;
    UBYTE num_options = 0;
    int length = 1;
    int status;

    /* Check whether any purchase info is available */
    status = iVG_GetCaProperties((unsigned long)requestHandle, IVG_IS_PURCHASE_INFO_AVAILABLE, &length, &data);

#ifdef OUTPUT_DEBUG_INFO
	DEBUG_OutputDebugString("iVG_GetCaProperties(%d, %s, &%d, %02x) => %s\n",
                            requestHandle,
                            "IVG_IS_PURCHASE_INFO_AVAILABLE",
                            length,
                            data,
                            DebugiVGErrorCodeString(status));
#endif

    if (status == IVG_STATUS_OK)
    {
        /* If purchase info is available */
        if (data == IVG_PURCHASE_INFO_AVAILABLE)
        {
            /* Get the number of purchase options */
            status = iVG_GetPurchaseInfo((unsigned long)requestHandle, 0, IVG_NUM_PURCHASE_OPTIONS, &length, &data);

#ifdef OUTPUT_DEBUG_INFO
	        DEBUG_OutputDebugString("iVG_GetPurchaseInfo(%d, %s, &%d, %02x) => %s\n",
                                    requestHandle,
                                    "IVG_NUM_PURCHASE_OPTIONS",
                                    length,
                                    data,
                                    DebugiVGErrorCodeString(status));
#endif

            if (status == IVG_STATUS_OK)
            {
                num_options = (UBYTE)data;
            }
        }
    }
    return num_options;
}
#endif /* JSIVGPO_SUPPORTED */

/*****************************************************************************
*
* Function Name : CloseJSiVGCaStatusClass
* Description   : Closes use of the JavaScript iVG_CaStatus object class
*
* Arguments     :
* Modifies      : f_activeQueryCount
* Returns       :
*
*****************************************************************************/
void CloseJSiVGCaStatusClass(void)
{
    /* Reset the active query count */
    f_activeQueryCount = 0;

    /* Clear all stored CA query handles */
    APIClearAllCaQueryHandles();
}

/*****************************************************************************
*
* Function Name : SignalJsCaStatusQueryResponse
* Description   : Signals that a response to a CA status query has been
*                 received from the iVerifier
*
* Arguments     :
* Modifies      : f_activeQueryCount
* Returns       :
*
*****************************************************************************/
void SignalJsCaStatusQueryResponse(void)
{
    if (f_activeQueryCount > 0)
    {
        --f_activeQueryCount;
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Decremented active CA query count (%d)\n", f_activeQueryCount);
#endif
    }
    else
    {
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("Decremented active CA query count failed \n");
#endif
    }

}

#else /* defined(JSIVG_SUPPORTED) && defined(JSIVGCS_SUPPORTED) */

/* Keep the build machine happy */
static int jsivg_dummy = 0;

#endif /* defined(JSIVG_SUPPORTED) && defined(JSIVGCS_SUPPORTED) */
