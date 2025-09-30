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
*  Task/Module Name    :  Javascript iVG Controlled Data object
*  File Name           :  jsivgcd.c
*  Author              :  Steve Taylor
*
*  Description         :  This module implements the Javascript iVG ControlledData object
*                      :  (Sometimes known as Store And Forward or S&F)
*                      :  See STA-5657 for interface definition (and some implementation notes)
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.8  $$Author:   kavithap  $$Date:   Dec 26 2005 15:20:30  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#if defined(JSIVG_SUPPORTED) && defined(JSIVGCD_SUPPORTED)

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "apigui.h"

#include "apiofs.h"

#include "brow_lib.h"

/*jscript include:*/
#include "jsapi.h"
#include "jsstr.h"

/* iVG S&F (ControlledData) interface header */
#include "ssfapi.h"
#include "ssftypes.h"
#include "itv_ivg.h"

#include "frame.h"
#include "browser.h"
#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apitype.h"
#include "appmgr.h"
#include "javascr.h"
#include "appams.h"
/* Maximum length of AMS data that can be logged */
#define MAX_AMS_DATA_LENGTH     (16)

/* iVG Controlled Data */

typedef struct tagJSiVGCDPrivate
{
	int file_handle;
	int last_error;
	BOOLEAN bFileOpen;
} JSIVGCD_PRIVATE_DATA;

enum jsivgcd_tinyid
{
	JSIVGCD_PROP_FILESIZE = -1,
	JSIVGCD_PROP_FREESPACE = -2,
	JSIVGCD_PROP_LASTERROR = -3
};

enum jsivgcd_static_prop_ids
{
    /* Open modes */
    JSIVGCD_SPROP_MODE_OPEN_EXISTING         = -1,
    JSIVGCD_SPROP_MODE_OPEN_ALWAYS           = -2,
    JSIVGCD_SPROP_MODE_CREATE_NEW            = -3,
    JSIVGCD_SPROP_MODE_CREATE_ALWAYS         = -4,

    /* Media types */
    JSIVGCD_SPROP_MEDIA_TYPE_DEFAULT         = -5,
    JSIVGCD_SPROP_MEDIA_TYPE_RAM             = -6,
    JSIVGCD_SPROP_MEDIA_TYPE_NVRAM           = -7,
    JSIVGCD_SPROP_MEDIA_TYPE_FLASH           = -8,
    JSIVGCD_SPROP_MEDIA_TYPE_VSMART_CARD     = -9,
    JSIVGCD_SPROP_MEDIA_TYPE_ISMART_CARD     = -10,
    JSIVGCD_SPROP_MEDIA_TYPE_HARD_DISK       = -11,

    /* Seek origins */
    JSIVGCD_SPROP_ORIGIN_SEEK_SET            = -12,
    JSIVGCD_SPROP_ORIGIN_SEEK_CURRENT        = -13,
    JSIVGCD_SPROP_ORIGIN_SEEK_END            = -14,

    /* Close modes */
    JSIVGCD_SPROP_MODE_CLOSE                 = -15,
    JSIVGCD_SPROP_MODE_CLOSE_AND_DELETE      = -16,

    /* Forward modes */
    JSIVGCD_SPROP_MODE_UNCHANGED             = -17,
    JSIVGCD_SPROP_MODE_DO_FWD                = -18,
    JSIVGCD_SPROP_MODE_DO_NOT_FWD            = -19,

    /* Forward flags */
    JSIVGCD_SPROP_FLAG_UNCHANGED             = -20,
    JSIVGCD_SPROP_FLAG_DELETE_FILE_AFTER_FWD = -21,
    JSIVGCD_SPROP_FLAG_DELETE_DATA_AFTER_FWD = -22,

    /* Status codes */
    JSIVGCD_SPROP_STATUS_OK                  = -23,
    JSIVGCD_SPROP_STATUS_MEDIA_NOT_SUPPORTED = -24,
    JSIVGCD_SPROP_STATUS_OUT_OF_RESOURCES    = -25,
    JSIVGCD_SPROP_STATUS_BAD_CERTIFICATE     = -26,
    JSIVGCD_SPROP_STATUS_INVALID_ENCRYPT_KEY = -27,
    JSIVGCD_SPROP_STATUS_INSUFFICIENT_RIGHTS = -28,
    JSIVGCD_SPROP_STATUS_FILE_ALREADY_EXISTS = -29,
    JSIVGCD_SPROP_STATUS_FILE_ALREADY_OPEN   = -30,
    JSIVGCD_SPROP_STATUS_FILE_NOT_FOUND      = -31,
    JSIVGCD_SPROP_STATUS_BAD_ARGUMENT        = -32,
    JSIVGCD_SPROP_STATUS_ERROR               = -33
};

static JSBool JSiVGCD_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGCD_getStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGCDConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void JSiVGCDFinalizer(JSContext *cx, JSObject *obj);

/* methods */
static JSBool JSiVGCD_setCertificate(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_setEncryptionKey(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_seek(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_tell(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_write(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_read(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_cut(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_flush(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_close(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_setForwardMode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* private methods */
static JSBool JSiVGCD_overrideStoreParams(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_overrideForwardParams(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* static methods */
static JSBool JSiVGCD_delete(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_requestImmediateForward(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_getForwardStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGCD_writeAmsLog(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* Instance properties */
static JSPropertySpec f_jsiVGCDProperties[] = {
    {"fileSize",	        JSIVGCD_PROP_FILESIZE,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getProperty,    NULL},
    {"freeSpace",	        JSIVGCD_PROP_FREESPACE,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getProperty,    NULL},
    {"lastError",	        JSIVGCD_PROP_LASTERROR,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getProperty,    NULL},
    {0}
};

/* Static properties */
static JSPropertySpec f_jsiVGCDStaticProperties[] = {
    {"MODE_OPEN_EXISTING",         JSIVGCD_SPROP_MODE_OPEN_EXISTING,         JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_OPEN_ALWAYS",           JSIVGCD_SPROP_MODE_OPEN_ALWAYS,           JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_CREATE_NEW",            JSIVGCD_SPROP_MODE_CREATE_NEW,            JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_CREATE_ALWAYS",         JSIVGCD_SPROP_MODE_CREATE_ALWAYS,         JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MEDIA_TYPE_DEFAULT",         JSIVGCD_SPROP_MEDIA_TYPE_DEFAULT,         JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MEDIA_TYPE_RAM",             JSIVGCD_SPROP_MEDIA_TYPE_RAM,             JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MEDIA_TYPE_NVRAM",           JSIVGCD_SPROP_MEDIA_TYPE_NVRAM,           JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MEDIA_TYPE_FLASH",           JSIVGCD_SPROP_MEDIA_TYPE_FLASH,           JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MEDIA_TYPE_VSMART_CARD",     JSIVGCD_SPROP_MEDIA_TYPE_VSMART_CARD,     JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MEDIA_TYPE_ISMART_CARD",     JSIVGCD_SPROP_MEDIA_TYPE_ISMART_CARD,     JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MEDIA_TYPE_HARD_DISK",       JSIVGCD_SPROP_MEDIA_TYPE_HARD_DISK,       JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"ORIGIN_SEEK_SET",            JSIVGCD_SPROP_ORIGIN_SEEK_SET,            JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"ORIGIN_SEEK_CURRENT",        JSIVGCD_SPROP_ORIGIN_SEEK_CURRENT,        JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"ORIGIN_SEEK_END",            JSIVGCD_SPROP_ORIGIN_SEEK_END,            JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_CLOSE",                 JSIVGCD_SPROP_MODE_CLOSE,                 JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_CLOSE_AND_DELETE",      JSIVGCD_SPROP_MODE_CLOSE_AND_DELETE,      JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_UNCHANGED",             JSIVGCD_SPROP_MODE_UNCHANGED,             JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_DO_FWD",                JSIVGCD_SPROP_MODE_DO_FWD,                JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"MODE_DO_NOT_FWD",            JSIVGCD_SPROP_MODE_DO_NOT_FWD,            JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"FLAG_UNCHANGED",             JSIVGCD_SPROP_FLAG_UNCHANGED,             JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"FLAG_DELETE_FILE_AFTER_FWD", JSIVGCD_SPROP_FLAG_DELETE_FILE_AFTER_FWD, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"FLAG_DELETE_DATA_AFTER_FWD", JSIVGCD_SPROP_FLAG_DELETE_DATA_AFTER_FWD, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_OK",                  JSIVGCD_SPROP_STATUS_OK,                  JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_MEDIA_NOT_SUPPORTED", JSIVGCD_SPROP_STATUS_MEDIA_NOT_SUPPORTED, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_OUT_OF_RESOURCES",    JSIVGCD_SPROP_STATUS_OUT_OF_RESOURCES,    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_BAD_CERTIFICATE",     JSIVGCD_SPROP_STATUS_BAD_CERTIFICATE,     JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_INVALID_ENCRYPT_KEY", JSIVGCD_SPROP_STATUS_INVALID_ENCRYPT_KEY, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_INSUFFICIENT_RIGHTS", JSIVGCD_SPROP_STATUS_INSUFFICIENT_RIGHTS, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_FILE_ALREADY_EXISTS", JSIVGCD_SPROP_STATUS_FILE_ALREADY_EXISTS, JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_FILE_ALREADY_OPEN",   JSIVGCD_SPROP_STATUS_FILE_ALREADY_OPEN,   JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_FILE_NOT_FOUND",      JSIVGCD_SPROP_STATUS_FILE_NOT_FOUND,      JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_BAD_ARGUMENT",        JSIVGCD_SPROP_STATUS_BAD_ARGUMENT,        JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {"STATUS_ERROR",               JSIVGCD_SPROP_STATUS_ERROR,               JSPROP_PERMANENT | JSPROP_READONLY, JSiVGCD_getStaticProperty, NULL},
    {0}
};

static JSFunctionSpec f_jsiVGCDMethods[] = {
    {"setCertificate",			JSiVGCD_setCertificate, 1, 0, 0},
    {"setEncryptionKey",		JSiVGCD_setEncryptionKey, 1, 0, 0},
    {"seek",					JSiVGCD_seek, 2, 0, 0},
    {"tell",					JSiVGCD_tell, 0, 0, 0},
    {"write",					JSiVGCD_write, 1, 0, 0},
    {"read",					JSiVGCD_read, 1, 0, 0},
    {"cut",						JSiVGCD_cut, 1, 0, 0},
    {"flush",					JSiVGCD_flush, 1, 0, 0},
    {"close",					JSiVGCD_close, 1, 0, 0},
    {"setForwardMode",			JSiVGCD_setForwardMode, 2, 0, 0},
    {"overrideStoreParams",		JSiVGCD_overrideStoreParams, 1, 0, 0},
    {"overrideForwardParams",	JSiVGCD_overrideForwardParams, 1, 0, 0},
    {0}
};

static JSFunctionSpec f_jsiVGCDStaticMethods[] = {
    {"deleteFile",				JSiVGCD_delete, 3, 0, 0},
    {"requestImmediateForward",	JSiVGCD_requestImmediateForward, 4, 0, 0},
    {"getForwardStatus",		JSiVGCD_getForwardStatus, 3, 0, 0},
    {"writeAmsLog",             JSiVGCD_writeAmsLog, 1, 0, 0},
    {0}
};

static JSClass f_jsivgcd_class = {
    "iVGControlledData",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSiVGCDFinalizer,
    JSCLASS_NO_OPTIONAL_MEMBERS
};


/*****************************************************************************/
/* iVGControlledData:														 */
/*****************************************************************************/


/*****************************************************************************
*
* Function Name :   JSiVGCD_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the iVGControlledData object
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSiVGCD_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal=JS_TRUE;
    JSIVGCD_PRIVATE_DATA *private_data;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);
        switch (slot)
        {
            case JSIVGCD_PROP_FILESIZE:
                /* Get the private data for this object */
				private_data = JS_GetPrivate(cx, obj);
				if (private_data && private_data->bFileOpen)
				{
					int size;

					private_data->last_error = SsfApi_GetFileSize(private_data->file_handle, &size);

					*vp = INT_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? size : -1);

                    jsbRetVal = JS_TRUE;

#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString( "SsfApi_GetFileSize(handle=%d, dsize=%d)=%d\n", private_data->file_handle, size, private_data->last_error);
#endif
				}
                break;
            case JSIVGCD_PROP_FREESPACE:
                /* Get the private data for this object */
				private_data = JS_GetPrivate(cx, obj);
				if (private_data && private_data->bFileOpen)
				{
					int size;

					private_data->last_error = SsfApi_GetFreeSpace(private_data->file_handle, &size);

					*vp = INT_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? size : -1);

#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString( "SsfApi_GetFreeSpace(handle=%d, size=%d)=%d\n", private_data->file_handle, size, private_data->last_error);
#endif
				}
                jsbRetVal = JS_TRUE;
                break;
            case JSIVGCD_PROP_LASTERROR:
                /* Get the private data for this object */
				private_data = JS_GetPrivate(cx, obj);
				if (private_data)
				{
					*vp = INT_TO_JSVAL(private_data->last_error);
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
* Function Name : JSiVGCD_getStaticProperty
* Description   : Static property getter. Gets the value of a given static
*                 property.
*
* Arguments     : IN: Pointer to runtime context
*                 IN: Pointer to class prototype
*                 IN: Static property ID
*                 IN: Pointer to JS return value
* Modifies      :
* Returns       : JS_TRUE if successful or JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCD_getStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool rc = JS_TRUE;

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);

        switch(slot)
        {
            case JSIVGCD_SPROP_MODE_OPEN_EXISTING:
                *vp = INT_TO_JSVAL(SSF_OPEN_EXISTING);
                break;

            case JSIVGCD_SPROP_MODE_OPEN_ALWAYS:
                *vp = INT_TO_JSVAL(SSF_OPEN_ALWAYS);
                break;

            case JSIVGCD_SPROP_MODE_CREATE_NEW:
                *vp = INT_TO_JSVAL(SSF_CREATE_NEW);
                break;

            case JSIVGCD_SPROP_MODE_CREATE_ALWAYS:
                *vp = INT_TO_JSVAL(SSF_CREATE_ALWAYS);
                break;

            case JSIVGCD_SPROP_MEDIA_TYPE_DEFAULT:
                *vp = INT_TO_JSVAL(SSF_DEFAULT_MEDIA_TYPE);
                break;

            case JSIVGCD_SPROP_MEDIA_TYPE_RAM:
                *vp = INT_TO_JSVAL(SSF_RAM);
                break;

            case JSIVGCD_SPROP_MEDIA_TYPE_NVRAM:
                *vp = INT_TO_JSVAL(SSF_NVRAM);
                break;

            case JSIVGCD_SPROP_MEDIA_TYPE_FLASH:
                *vp = INT_TO_JSVAL(SSF_FLASH);
                break;

            case JSIVGCD_SPROP_MEDIA_TYPE_VSMART_CARD:
                *vp = INT_TO_JSVAL(SSF_vSMART_CARD);
                break;

            case JSIVGCD_SPROP_MEDIA_TYPE_ISMART_CARD:
                *vp = INT_TO_JSVAL(SSF_iSMART_CARD);
                break;

            case JSIVGCD_SPROP_MEDIA_TYPE_HARD_DISK:
                *vp = INT_TO_JSVAL(SSF_HDISK);
                break;

            case JSIVGCD_SPROP_ORIGIN_SEEK_SET:
                *vp = INT_TO_JSVAL(SSF_SEEK_SET);
                break;

            case JSIVGCD_SPROP_ORIGIN_SEEK_CURRENT:
                *vp = INT_TO_JSVAL(SSF_SEEK_CUR);
                break;

            case JSIVGCD_SPROP_ORIGIN_SEEK_END:
                *vp = INT_TO_JSVAL(SSF_SEEK_END);
                break;

            case JSIVGCD_SPROP_MODE_CLOSE:
                *vp = INT_TO_JSVAL(SSF_CLOSE);
                break;

            case JSIVGCD_SPROP_MODE_CLOSE_AND_DELETE:
                *vp = INT_TO_JSVAL(SSF_CLOSE_AND_DELETE);
                break;

            case JSIVGCD_SPROP_MODE_UNCHANGED:
                *vp = INT_TO_JSVAL(SSF_MODE_UNCHANGED);
                break;

            case JSIVGCD_SPROP_MODE_DO_FWD:
                *vp = INT_TO_JSVAL(SSF_DO_FORWARD);
                break;

            case JSIVGCD_SPROP_MODE_DO_NOT_FWD:
                *vp = INT_TO_JSVAL(SSF_DO_NOT_FORWARD);
                break;

            case JSIVGCD_SPROP_FLAG_UNCHANGED:
                *vp = INT_TO_JSVAL(SSF_FLAGS_UNCHANGED);
                break;

            case JSIVGCD_SPROP_FLAG_DELETE_FILE_AFTER_FWD:
                *vp = INT_TO_JSVAL(SSF_DELETE_FILE_AFTER_FORWARD);
                break;

            case JSIVGCD_SPROP_FLAG_DELETE_DATA_AFTER_FWD:
                *vp = INT_TO_JSVAL(SSF_DELETE_DATA_AFTER_FORWARD);
                break;

            case JSIVGCD_SPROP_STATUS_OK:
                *vp = INT_TO_JSVAL(SSFAPI_OK);
                break;

            case JSIVGCD_SPROP_STATUS_MEDIA_NOT_SUPPORTED:
                *vp = INT_TO_JSVAL(SSFAPI_MEDIA_IS_NOT_SUPPORTED);
                break;

            case JSIVGCD_SPROP_STATUS_OUT_OF_RESOURCES:
                *vp = INT_TO_JSVAL(SSFAPI_OUT_OF_RESOURCES);
                break;

            case JSIVGCD_SPROP_STATUS_BAD_CERTIFICATE:
                *vp = INT_TO_JSVAL(SSFAPI_BAD_CERTIFICATE);
                break;

            case JSIVGCD_SPROP_STATUS_INVALID_ENCRYPT_KEY:
                *vp = INT_TO_JSVAL(SSFAPI_INVALID_ENCRYPTION_KEY);
                break;

            case JSIVGCD_SPROP_STATUS_INSUFFICIENT_RIGHTS:
                *vp = INT_TO_JSVAL(SSFAPI_INSUFFICIENT_RIGHTS);
                break;

            case JSIVGCD_SPROP_STATUS_FILE_ALREADY_EXISTS:
                *vp = INT_TO_JSVAL(SSFAPI_FILE_ALREADY_EXISTS);
                break;

            case JSIVGCD_SPROP_STATUS_FILE_ALREADY_OPEN:
                *vp = INT_TO_JSVAL(SSFAPI_FILE_IS_ALREADY_OPENED);
                break;

            case JSIVGCD_SPROP_STATUS_FILE_NOT_FOUND:
                *vp = INT_TO_JSVAL(SSFAPI_FILE_NOT_FOUND);
                break;

            case JSIVGCD_SPROP_STATUS_BAD_ARGUMENT:
                *vp = INT_TO_JSVAL(SSFAPI_BAD_ARGUMENT);
                break;

            case JSIVGCD_SPROP_STATUS_ERROR:
                *vp = INT_TO_JSVAL(SSFAPI_ERROR);
                break;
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
* Function Name : JSiVGCD_setCertificate
* Description   : calls SsfApi_SetCertificate
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_setCertificate(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if (private_data->bFileOpen && (argc>=1) && (JSVAL_IS_STRING(argv[0])))
		{
	        UBYTE *szCertificate = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));

			private_data->last_error = SsfApi_SetCertificate(private_data->file_handle, (void *)szCertificate);

			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_SetCertificate(handle=%d, certificate=%s)=%d\n", private_data->file_handle, szCertificate, private_data->last_error);
#endif
        }
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_setEncryptionKey
* Description   : calls SsfApi_SetEncryptionKey
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_setEncryptionKey(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if (private_data->bFileOpen && (argc>=1) && (JSVAL_IS_STRING(argv[0])))
		{
	        char *szEncryptionKey = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
			int key_len = (int)strlen(szEncryptionKey);

			private_data->last_error = SsfApi_SetEncryptionKey(private_data->file_handle, (void *)szEncryptionKey, key_len);

			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_SetEncryptionKey(handle=%d, key=%.*s, key_length=%d)=%d\n",
                                        private_data->file_handle, key_len, (void *)szEncryptionKey, key_len, private_data->last_error);
#endif
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_seek
* Description   : calls SsfApi_Seek
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_seek(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if (private_data->bFileOpen && (argc>=2) && (JSVAL_IS_INT(argv[0])) && (JSVAL_IS_INT(argv[1])))
		{
			private_data->last_error = SsfApi_Seek(private_data->file_handle,
													JSVAL_TO_INT(argv[0]),
													JSVAL_TO_INT(argv[1]));

			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_Seek(handle=%d, offset=%d, origin=%d)=%d\n",
                                        private_data->file_handle, JSVAL_TO_INT(argv[0]), JSVAL_TO_INT(argv[1]), private_data->last_error);
#endif
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_tell
* Description   : calls SsfApi_Tell
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_tell(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if (private_data->bFileOpen)
		{
			int pos;

			private_data->last_error = SsfApi_Tell(private_data->file_handle, &pos);

			*rval = INT_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? pos : -1);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_Tell(handle=%d, offset=%d)=%d\n", private_data->file_handle, pos, private_data->last_error);
#endif
        }
		else
		{
			*rval = INT_TO_JSVAL(-1);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_write
* Description   : calls SsfApi_Write
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_write(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if ((private_data->bFileOpen) && (argc>=1))
		{
	        char *szData = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
			if (szData && *szData)
			{
				int len = (int)strlen(szData) + 1; /* add 1 to include the terminating NULL in the written data */

				private_data->last_error = SsfApi_Write(private_data->file_handle, szData, len);

				*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString( "SsfApi_Write(handle=%d, data=%.*s, len=%d)=%d\n", private_data->file_handle, len, szData, len, private_data->last_error);
#endif
            }
			else
			{
				*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
				private_data->last_error = SSFAPI_ERROR;
			}
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_read
* Description   : calls SsfApi_Read
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_read(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if ((private_data->bFileOpen) && (argc>=1))
		{
			int maxlen = JSVAL_TO_INT(argv[0]) + 1; /* add 1 to include the terminating NULL in the string */
			if (maxlen >= 1)
			{
				int requested_len = maxlen;
				char *szData = JS_malloc(cx, (size_t)maxlen);
				if (szData)
				{
					memset(szData, 0, (size_t)maxlen);

					private_data->last_error = SsfApi_Read(private_data->file_handle, szData, &maxlen);
/* case 1 - 'abc' (3 - no null) */
/* case 2 - 'ab0' (3 - inc null) */
/* case 3 - 'abc0de' (6 - null in middle) */
/* case 4 - 'ab' (2 - no null asked for 3) */

#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString( "SsfApi_Read(handle=%d)=%d\n",private_data->file_handle, private_data->last_error);
#endif
					if (private_data->last_error == SSFAPI_OK)
					{
						int extra_len;

						if (maxlen >= requested_len)
						{
							/* ensure that we have null terminated string at least */
							szData[maxlen-1]=0;
						}
						/* else if we read less than we asked for, null termination is already in the buffer from the memset above */
/* case 1 - 'ab0' (3 - inc null) */
/* case 2 - 'ab0' (3 - inc null) */
/* case 3 - 'abc0d0' (6 - inc null) */
/* case 4 - 'ab0' (3 - inc null) */

						/* STA-5657 states that all data stored in S&F via JavaScript is treated as NULL terminated strings */
						/* Therefore we need to find the end of the string here and seek the file back to the next char */
						/* (even though we are likely to have read more characters than that) */

						/* how many extra bytes did we read over what we actually used in the string? */
						extra_len = maxlen - (int)strlen(szData) - 1;
/* case 1 - extra_len = 3 - 2 (length of 'ab0') - 1 = 0 */
/* case 2 - extra_len = 3 - 2 (length of 'ab0') - 1 = 0 */
/* case 3 - extra_len = 6 - 3 (length of 'abc0d0') - 1 = 2 */
/* case 4 - extra_len = 3 - 2 (length of 'ab0') - 1 = 0*/
						if(extra_len>0)
						{
							/* now seek back in the file over the extra bytes that we read */
							SsfApi_Seek(private_data->file_handle, (-1 * extra_len), SSF_SEEK_CUR);
#ifdef OUTPUT_DEBUG_INFO
                            DEBUG_OutputDebugString( "SsfApi_Seek(handle=%d, len=%d, SSF_SEEK_CUR)\n", private_data->file_handle, (-1 * extra_len));
#endif
						}

						*rval = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, szData));
					}
					else
					{
						*rval = JSVAL_NULL;
						private_data->last_error = SSFAPI_ERROR;
					}
					JS_free(cx, szData);
				}
				else
				{
#ifdef REPORT_WARNINGS
					Browser_ReportWarning( "iVG.ControlledData: Memory allocation failed reading data\n");
#endif
					*rval = JSVAL_NULL;
					private_data->last_error = SSFAPI_ERROR;
				}
			}
		}
		else
		{
			*rval = JSVAL_NULL;
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_cut
* Description   : calls SsfApi_Cut
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_cut(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if ((private_data->bFileOpen) && (argc>=1) && JSVAL_IS_INT(argv[0]))
		{
			private_data->last_error = SsfApi_Cut(private_data->file_handle, JSVAL_TO_INT(argv[0]));

            *rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_Cut(handle=%d, len=%d)=%d\n", private_data->file_handle, JSVAL_TO_INT(argv[0]), private_data->last_error);
#endif
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_flush
* Description   : calls SsfApi_Flush
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_flush(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if (private_data->bFileOpen)
		{
			private_data->last_error = SsfApi_Flush(private_data->file_handle);

			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_Flush(handle=%d)=%d\n", private_data->file_handle, private_data->last_error);
#endif
        }
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_close
* Description   : calls SsfApi_Close
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_close(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if ((private_data->bFileOpen) && (argc>=1) && (JSVAL_IS_INT(argv[0])))
		{
			private_data->last_error = SsfApi_Close(private_data->file_handle, JSVAL_TO_INT(argv[0]));

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_Close(handle=%d, mode=%d)=%d\n", private_data->file_handle, JSVAL_TO_INT(argv[0]), private_data->last_error);
#endif

            if (private_data->last_error == SSFAPI_OK)
			{
				private_data->bFileOpen = FALSE;
			}

			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_setForwardMode
* Description   : calls SsfApi_SetForwardMode
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_setForwardMode(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if ((private_data->bFileOpen) && (argc>=2) && (JSVAL_IS_INT(argv[0])) && (JSVAL_IS_INT(argv[1])))
		{
			private_data->last_error = SsfApi_SetForwardMode(private_data->file_handle,
																JSVAL_TO_INT(argv[0]),
																JSVAL_TO_INT(argv[1]));
			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_SetForwardMode(handle=%d, mode=%d, flags=%d)=%d\n", private_data->file_handle, JSVAL_TO_INT(argv[0]), JSVAL_TO_INT(argv[1]), private_data->last_error);
#endif
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/************* private methods **************/

/*****************************************************************************
*
* Function Name : JSiVGCD_overrideStoreParams
* Description   : calls SsfApi_OverrideStoreParams
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_overrideStoreParams(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if ((private_data->bFileOpen) && (argc>=1) && (JSVAL_IS_STRING(argv[0])))
		{
	        char *szDescriptor = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));

			private_data->last_error = SsfApi_OverrideStoreParams(private_data->file_handle, szDescriptor);

			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_OverrideStoreParams(handle=%d, desc=%s)=%d\n", private_data->file_handle, szDescriptor, private_data->last_error);
#endif
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_overrideForwardParams
* Description   : calls SsfApi_OverrideForwardParams
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_overrideForwardParams(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSIVGCD_PRIVATE_DATA *private_data;

	*rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	private_data = JS_GetPrivate(cx, obj);
	if (private_data)
	{
		if ((private_data->bFileOpen) && (argc>=1) && (JSVAL_IS_STRING(argv[0])))
		{
	        char *szDescriptor = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));

			private_data->last_error = SsfApi_OverrideForwardParams(private_data->file_handle, szDescriptor);

			*rval = BOOLEAN_TO_JSVAL((private_data->last_error == SSFAPI_OK) ? JS_TRUE : JS_FALSE);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "SsfApi_OverrideForwardParams(handle=%d, desc=%s)=%d\n", private_data->file_handle, szDescriptor, private_data->last_error);
#endif
		}
		else
		{
			*rval = BOOLEAN_TO_JSVAL(JS_FALSE);
			private_data->last_error = SSFAPI_ERROR;
		}
	}

    return(JS_TRUE);
}

/******* static methods: ***********/

/*****************************************************************************
*
* Function Name : JSiVGCD_delete
* Description   : calls SsfApi_Delete
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_delete(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    if (((argc == 2) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1])) ||
        ((argc >= 3) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_STRING(argv[2])))
	{
	    char *szFilename = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
	    char *szCertificate = NULL;
        char appId[APP_ID_DESCRIPTOR_LEN];
        int ret;

        /* If available use the supplied certificate */
        if (argc >= 3)
        {
            szCertificate = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[2]));
        }

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

		ret = SSFAPI_DELETE(appId, szFilename, JSVAL_TO_INT(argv[1]), szCertificate);

   		*rval = INT_TO_JSVAL(ret);

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("SsfApi_Delete(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, filename=%s, media=%d, cert=%s)=%d\n",
                                appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                                szFilename,
                                JSVAL_TO_INT(argv[1]),
                                szCertificate,
                                ret);
#endif
	}
	else
	{
		*rval = INT_TO_JSVAL(SSFAPI_ERROR);
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_requestImmediateForward
* Description   : calls SsfApi_RequestImmediateForward
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_requestImmediateForward(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    if (((argc == 3) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2])) ||
        ((argc >= 4) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_STRING(argv[2]) && JSVAL_IS_INT(argv[3])))
	{
	    char *szFilename = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
	    char *szCertificate = NULL;
        char appId[APP_ID_DESCRIPTOR_LEN];
        int randDepth;
		int ret;

        /* If available use the supplied certificate */
        if (argc >= 4)
        {
            szCertificate = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[2]));
            randDepth = JSVAL_TO_INT(argv[3]);
        }
        else
        {
            randDepth = JSVAL_TO_INT(argv[2]);
        }

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

        ret = SSFAPI_REQUEST_IMMEDIATE_FORWARD(appId, szFilename, JSVAL_TO_INT(argv[1]), szCertificate, randDepth);
		*rval = INT_TO_JSVAL(ret);

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("SsfApi_RequestImmediateForward(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, filename=%s, media=%d, cert=%s, depth=%d)=%d\n",
                                appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                                szFilename,
                                JSVAL_TO_INT(argv[1]),
                                szCertificate,
                                randDepth,
                                ret);
#endif
    }
	else
	{
		*rval = INT_TO_JSVAL(SSFAPI_ERROR);
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_getForwardStatus
* Description   : calls SsfApi_GetForwardStatus
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGCD_getForwardStatus(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    if (((argc == 2) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1])) ||
        ((argc >= 3) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_STRING(argv[2])))
	{
		int status;
	    char *szFilename = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
	    char *szCertificate = NULL;
        char appId[APP_ID_DESCRIPTOR_LEN];
        int ret;

        /* If available use the supplied certificate */
        if (argc >= 3)
        {
            szCertificate = (char *)JS_GetStringBytes(JS_ValueToString(cx, argv[2]));
        }

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

		ret = SSFAPI_GETFORWARDSTATUS(appId, szFilename, JSVAL_TO_INT(argv[1]), szCertificate, &status);

#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("SsfApi_GetForwardStatus(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, filename=%s, media=%d, cert=%s, status=%d)=%d\n",
                                appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                                szFilename,
                                JSVAL_TO_INT(argv[1]),
                                szCertificate,
                                status,
                                ret);
#endif

        if (ret!=SSFAPI_OK)
		{
			*rval = INT_TO_JSVAL(ret);
		}
		else
		{
			/* status code is negative in the JS API to differentiate from standard errors */
            *rval = INT_TO_JSVAL((int)(-1 * status));
		}
	}
	else
	{
		*rval = INT_TO_JSVAL(SSFAPI_ERROR);
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGCD_writeAmsLog
* Description   : Logs up to 16 characters of ASCII AMS data that is specific
*                 to the interactive application.
*
* Arguments     : IN:  cx   - Pointer to JavaScript context
*                 IN:  obj  - Pointer to JavaScript iVG_CaStatus object
*                 IN:  argc - Number of arguments
*                 IN:  argv - Pointer to arguments array
*                 OUT: rval - Pointer to location to store return value
* Modifies      :
* Returns       : JS_TRUE if valid JavaScript parameters have been passed or
*                 JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCD_writeAmsLog(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool rc = JS_TRUE;

    if ((argc == 1) && (JSVAL_IS_STRING(argv[0])))
    {
        STATUS status = ERROR;

        /* Get the data to log */
        UBYTE *data = (UBYTE *)JS_GetStringBytes(JS_ValueToString(cx, argv[0]));
        USHORT dataLen = (USHORT)strlen((char *)data);

        /* Check the length of data */
        if ((dataLen > 0) && (dataLen <= MAX_AMS_DATA_LENGTH))
        {
            /* Log the private data */
            status = APPAMS_SignalPrivateData(data, dataLen);
        }
        *rval = BOOLEAN_TO_JSVAL((status == OK) ? JS_TRUE : JS_FALSE);
    }
    else
    {
        rc = JS_FALSE;
    }
    return rc;
}


/*****************************************************************************
*
* Function Name : InitJSiVGControlledDataClass
* Description   : Initialises the JS iVGControlledData class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSiVGControlledDataClass(JSContext *cx, JSObject *obj)
{
    return JS_InitClass(cx,
                        obj,                       /* Object to create under within hierarchy */
                        NULL,
                        &f_jsivgcd_class,
                        JSiVGCDConstruct,          /* Constructor */
                        3,                         /* MAXARGS */
                        f_jsiVGCDProperties,       /* properties */
                        f_jsiVGCDMethods,          /* methods */
                        f_jsiVGCDStaticProperties, /* static properties */
                        f_jsiVGCDStaticMethods);   /* static methods */
}

/*****************************************************************************
*
* Function Name : JSiVGCDConstruct
* Description   : Constructor for the JS iVGControlledData object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGCDConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;

/* TODO - check if iVGCD is supported by the verifier (function name to be confirmed...) */

    /* If this object is a member of the JS iVGControlledData class */
    if (JS_InstanceOf(cx, obj, &f_jsivgcd_class, argv))
    {
		if (argc==3)
		{
			JSIVGCD_PRIVATE_DATA *private_data = JS_malloc(cx, sizeof(JSIVGCD_PRIVATE_DATA));
			if (private_data)
			{
				memset(private_data, 0, sizeof(JSIVGCD_PRIVATE_DATA));

				if ((argc==3) && JSVAL_IS_STRING(argv[0]) && JSVAL_IS_INT(argv[1]) && JSVAL_IS_INT(argv[2]))
				{
                    char appId[APP_ID_DESCRIPTOR_LEN];

                    APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

					private_data->last_error = SSFAPI_OPEN(appId,
                                                           JS_GetStringBytes(JS_ValueToString(cx, argv[0])),
                                                           JSVAL_TO_INT(argv[1]),
                                                           JSVAL_TO_INT(argv[2]),
                                                           &private_data->file_handle);
					if (private_data->last_error == SSFAPI_OK)
					{
						private_data->bFileOpen = TRUE;
					}

#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString("SsfApi_Open(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x, file=%s, mode=%d, media=%d, handle=%d)=%d [&pd=%x]\n",
                                            appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                                            JS_GetStringBytes(JS_ValueToString(cx, argv[0])),
                                            JSVAL_TO_INT(argv[1]),
                                            JSVAL_TO_INT(argv[2]),
                                            private_data->file_handle,
                                            private_data->last_error,
                                            private_data);
#endif
				}
				/* Save a pointer to the current frame in the private data of the object */
				JS_SetPrivate(cx, obj, private_data);

				jsbSuccess = JS_TRUE;
			}
			else
			{
				JS_SetPrivate(cx, obj, NULL);
				jsbSuccess = JS_TRUE;
			}
		}
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSiVGCDFinalizer
* Description   : Finalizer for the JS iVGControlledData object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSiVGCDFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSIVGCD_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

	if (private_data)
	{
		if (private_data->bFileOpen)
		{
			if (SsfApi_Close(private_data->file_handle, SSF_CLOSE) != SSFAPI_OK)
			{
#ifdef REPORT_WARNINGS
				Browser_ReportWarning( "iVG.ControlledData: Failed to automatically close file on object finalisation\n");
#endif
			}
#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString("SsfApi_Close(handle=%d) [&pd=%x]\n",
									private_data->file_handle,
									private_data);
#endif
		}
		JS_free(cx, private_data);
		JS_SetPrivate(cx, obj, NULL); /* SK Ensure we can't reuse this */
	}
}

#else /* JSIVG_SUPPORTED && JSIVGCD_SUPPORTED*/

/* Keep the build machine happy */
static int jsivgcd_dummy = 0;

#endif /* JSIVG_SUPPORTED && JSIVGCD_SUPPORTED*/

/*TODO - update STA-5657 to reflect the fact that NULLs will be written after the string is written and this will increase the file pointer*/
