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
*  Task/Module Name    :  iVG B-Mail: Javascript iVG object family
*  File Name           :  jsivgbm.c
*  Author              :  Simon King
*
*  Description         :  This module implements the Javascript iVG B-Mail class
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   kavithap  $$Date:   Dec 26 2005 14:34:44  $
*
******************************************************************************/

#include <string.h>

#include "brow_cfg.h"

#if defined(JSIVG_SUPPORTED) && !defined(DIRECTV)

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
#include "apiofs.h"


#include "device.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "apitype.h"
#include "appmgr.h"

#include "frame.h"
#include "browser.h"
#include "page.h"
#include "javascr.h"
#include "jsivg.h"

/* iVG interface header */
#include "n3t309.h"
#include "itv_ivg.h"

struct email_date_time
{
    USHORT year;
    USHORT month;
    USHORT day;
    USHORT hours;
    USHORT minutes;
    USHORT seconds;
};

typedef struct email_record
{
    UBYTE email_record_length;
    USHORT email_id;
    ULONG total_text_length;
    struct email_date_time deletion_date;
    UBYTE language;
    UBYTE character_code;
    UBYTE deletable_email;
    UBYTE email_read;
    UBYTE email_broadcast_type;
} BMAIL_RECORD;

#define ONSTATUSEV_PROP_NAME ("onStatusChange")

#define SIZE_EMAIL_RECORD_LEN       (1)
#define SIZE_EMAIL_ID               (2)
#define SIZE_TOTAL_TEXT_LENGTH      (4)
#define SIZE_DELETION_DATE_ELEMENT  (2)
#define SIZE_LANGUAGE               (1)
#define SIZE_CHARACTER_CODE         (1)
#define SIZE_DELETEABLE_EMAIL       (1)
#define SIZE_EMAIL_READ             (1)
#define SIZE_EMAIL_BROADCAST_TYPE   (1)

#define SIZE_TOTAL_OF_IVG_BMAIL_BUFFER  (SIZE_EMAIL_RECORD_LEN+SIZE_EMAIL_ID+SIZE_TOTAL_TEXT_LENGTH+ \
                                         (SIZE_DELETION_DATE_ELEMENT*6)+SIZE_LANGUAGE+SIZE_CHARACTER_CODE+ \
                                         SIZE_DELETEABLE_EMAIL+SIZE_EMAIL_READ+SIZE_EMAIL_BROADCAST_TYPE)


/* iVG Bmail object that has the active onStatusEvent handler defined */
static JSObject *f_onStatusEvObject = NULL;

/* Frame where the active onStatusEvent handler was setup */
static FRAME *f_onStatusEvFrame = NULL;

typedef struct tagJSiVGBMPrivate
{
	UBYTE *permission_string;
    ULONG  email_status_handle;
    USHORT unread_mail_count;
    USHORT total_mail_count;
    USHORT message_index;
    BMAIL_RECORD *p_bmail_record;
} JSIVGBM_PRIVATE_DATA;

enum jsivgbm_tinyid
{
	JSIVGBM_PROP_NUMTOTAL       = -1,
	JSIVGBM_PROP_NUMUNREAD      = -2,
	JSIVGBM_PROP_ISDELETABLE    = -3,
	JSIVGBM_PROP_ISREAD         = -4,
    JSIVGBM_PROP_LENGTH         = -5,
    JSIVGBM_PROP_SLOTNUM        = -6,
    JSIVGBM_PROP_BMAILID        = -7,
    JSIVGBM_PROP_ONSTATUSEVENT  = -8
};

static void JSiVGBmailFinalizer(JSContext *cx, JSObject *obj);
static JSBool JSiVGBmailConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGBmail_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGBmail_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSiVGBmail_setCertificate(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGBmail_setIndex(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGBmail_setIndexBySlotNum(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGBmail_getText(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGBmail_deleteBmail(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool JSiVGBmail_markAsRead(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static STATUS LoadBmailPrivateData(JSContext *cx, JSObject *obj);
static STATUS LoadBmailProperties(JSContext *cx, JSObject *obj);
static STATUS extractiVGBmailProperties(UBYTE *pBuf, int nBufSize, JSIVGBM_PRIVATE_DATA *pd);
static ULONG getIntegerValue (UBYTE *pBuf, UBYTE *offset, UBYTE len);

static JSPropertySpec f_jsiVGBmailProperties[] = {
    {"numTotal",	    JSIVGBM_PROP_NUMTOTAL,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGBmail_getProperty,  NULL},
    {"numUnread",	    JSIVGBM_PROP_NUMUNREAD,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGBmail_getProperty,  NULL},
    {"isDeletable",	    JSIVGBM_PROP_ISDELETABLE,   JSPROP_PERMANENT | JSPROP_READONLY, JSiVGBmail_getProperty,  NULL},
    {"isRead",	        JSIVGBM_PROP_ISREAD,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGBmail_getProperty,  NULL},
    {"length",	        JSIVGBM_PROP_LENGTH,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGBmail_getProperty,  NULL},
    {"slotNum",	        JSIVGBM_PROP_SLOTNUM,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGBmail_getProperty,  NULL},
    {"bmailId",	        JSIVGBM_PROP_BMAILID,	    JSPROP_PERMANENT | JSPROP_READONLY, JSiVGBmail_getProperty,  NULL},
    {ONSTATUSEV_PROP_NAME, JSIVGBM_PROP_ONSTATUSEVENT, JSPROP_PERMANENT             ,   NULL,                   JSiVGBmail_setProperty},
    {0}
};

static JSFunctionSpec f_jsiVGBmailMethods[] = {
    {"setPermissions",      JSiVGBmail_setCertificate,      1, 0, 0},
	{"setIndex",		    JSiVGBmail_setIndex,		    1, 0, 0},
	{"setIndexBySlotNum",	JSiVGBmail_setIndexBySlotNum,	1, 0, 0},
	{"getText",			    JSiVGBmail_getText,		        1, 0, 0},
	{"deleteBmail",		    JSiVGBmail_deleteBmail,		    1, 0, 0},
	{"markAsRead",		    JSiVGBmail_markAsRead,		    1, 0, 0},
    {0}
};

static JSClass f_jsivgbm_class = {
    "Bmail",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   JSiVGBmailFinalizer,
	NULL, NULL, NULL, NULL, NULL, NULL, NULL, 0
};


/*****************************************************************************
*
* Function Name :   JSiVGBmail_getProperty
* Description   :   Called when the javascript interpreter gets a property
*					of the iVG.Bmail object for a specific mail index.
*
* Parameters    :
* Changes       :
* Returns       :   JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSiVGBmail_getProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    STATUS status = ERROR;
	JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    *vp = INT_TO_JSVAL(0); /* Default numeric values to 0 to ensure valid return */

    if (JSVAL_IS_INT(id))
    {
        jsint slot = JSVAL_TO_INT(id);

        if (private_data != NULL)
        {
            switch (slot)
            {
                case JSIVGBM_PROP_NUMTOTAL:
                                            /* Returns the total number of stored Bmails */
                    /* Always reload totals when requested which will in turn release any lock on the iVG database
                     * Database is locked every time a status event change occurs
                     */
                    status = LoadBmailPrivateData(cx, obj);
                    if (status == OK)
                    {
				        *vp = INT_TO_JSVAL(private_data->total_mail_count);
                    }
                    break;

                case JSIVGBM_PROP_NUMUNREAD:
                                            /* Returns the number of unread Bmails */
                    /* Always reload totals when requested which will in turn release any lock on the iVG database
                     * Database is locked every time a status event change occurs
                     */
                    status = LoadBmailPrivateData(cx, obj);
                    if (status == OK)
                    {
				        *vp = INT_TO_JSVAL(private_data->unread_mail_count);
                    }
                    break;

                case JSIVGBM_PROP_ISDELETABLE:
                                            /* Returns true if the currently selected Bmail
                                             * set by setIndex(message_index) can be deleted
                                             * by the subscriber
                                             */
                    if (private_data->p_bmail_record != NULL)
                    {
                        /* deletable_email==1 Mail is NOT Deletable!! */
                        *vp = INT_TO_JSVAL((private_data->p_bmail_record->deletable_email==1)?0:1);
                    }

                    break;

                case JSIVGBM_PROP_ISREAD:
                                            /* Returns true if the currently selected Bmail
                                             * set by setIndex(message_index) has already been
                                             * read by the subscriber.
                                             */
                    if (private_data->p_bmail_record != NULL)
                    {
                        /* deletable_email==1 Mail is NOT Deletable!! */
                        *vp = INT_TO_JSVAL((private_data->p_bmail_record->email_read==1)?1:0);
                    }
                    break;

                case JSIVGBM_PROP_LENGTH:
                    if (private_data->p_bmail_record != NULL)
                    {
                        /* deletable_email==1 Mail is NOT Deletable!! */
                        *vp = INT_TO_JSVAL(private_data->p_bmail_record->total_text_length);
                    }
                    break;

                case JSIVGBM_PROP_SLOTNUM:
                    if (private_data->p_bmail_record != NULL)
                    {
                        *vp = INT_TO_JSVAL(private_data->p_bmail_record->email_broadcast_type);
                    }
                    break;

                case JSIVGBM_PROP_BMAILID:
                    if (private_data->p_bmail_record != NULL)
                    {
                        *vp = INT_TO_JSVAL(private_data->p_bmail_record->email_id);
                    }
                    break;

                default:
                    break;
            }
        } /* (private_data != NULL) */
    }

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVG_setProperty
* Description   : Called when the javascript interpreter sets a property of
*                 the iVG object
*
* Parameters    :
* Changes       : f_onCaStatusEvHndl
*                 f_onCaStatusEvHndlFrame
* Returns       : JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
JSBool JSiVGBmail_setProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_FALSE;
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch(slot)
        {
            case JSIVGBM_PROP_ONSTATUSEVENT:

                /* If the value we are setting is a JS function */
                if (JSVAL_IS_FUNCTION(g_JavascriptContext, *vp))
                {
                    /* Store a reference to this object and the current frame */
                    f_onStatusEvObject = obj;
                    f_onStatusEvFrame = GetCurrentFrame();
                }
                /* Otherwise if this object matches the active handler object */
                else if (f_onStatusEvObject == obj)
                {
                    /* Reset all stored handler details */
                    f_onStatusEvObject = NULL;
                    f_onStatusEvFrame = NULL;
                }
                jsbRetVal = JS_TRUE;
                break;

            default:
                break;
        }
    }

    return jsbRetVal;
}

/*****************************************************************************
*
* Function Name : JSiVGBmail_setCertificate
* Description   : stores permissions certificate in private data
*                 via the provided ASCII string. The permission_string dictates which
*                 functionality of iVG Bmail the application is allowed to access.
*
* Parameters    : permissions string
* Changes       : private data
*                 rval - 0=OK, -1=unspecified error
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGBmail_setCertificate(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    *rval = INT_TO_JSVAL(-1);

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
                    *rval = INT_TO_JSVAL(0);
				}
				else
				{
#ifdef OUTPUT_DEBUG_INFO
					DEBUG_OutputDebugString("JSiVGBmail_setCertificate: Memory allocation failed storing permission string");
#endif
#ifdef REPORT_WARNINGS
            	    Browser_ReportWarning( "iVG.Bmail.setCertificate: Memory allocation failed storing permission string\n");
#endif
                }
			}
		}
	}

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGBmail_setIndex
* Description   : stores index of desired email in private data
*                 Stores the current Bmail message index (slot) in private data.
*                 Index is used to indicate which Bmail should be used for future
*                 queries (such as the getText() method and the isDeletable and
*                 isRead properties).
* Parameters    : index
* Changes       : private data
*                 rval - 0=OK, 1=index out of bounds, -1=unspecified error
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGBmail_setIndex(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status;
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    *rval = INT_TO_JSVAL(-1);

    if ((private_data != NULL) && (argc == 1))
    {
        if (JSVAL_IS_INT(argv[0]))
        {
            jsint message_index = JSVAL_TO_INT(argv[0]); 

            private_data->message_index = (USHORT)message_index; 
        
            if (message_index >= 0)
            {
                status = LoadBmailProperties(cx, obj);
                if (status == OK)
                {
                    *rval = INT_TO_JSVAL(0);
                }
                else if (status == IVG_INVALID_MAIL_MESSAGE_NUMBER)
                {
                    *rval = INT_TO_JSVAL(1);
                }
            }
        }
    }

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGBmail_setIndexBySlotNum
* Description   : Searches Bmail list for specified Slot Number & stores the
*                 Bmail message index in private data.
*                 Index is used to indicate which Bmail should be used for future
*                 queries (such as the getText() method and the isDeletable and
*                 isRead properties).
* Parameters    : slotnum
* Changes       : private data
*                 rval - 0=OK, 1=index out of bounds, -1=unspecified error
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGBmail_setIndexBySlotNum(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status;
    UBYTE slotnum;
    UBYTE i;
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    if ((private_data != NULL) && (argc == 1))
    {
        *rval = INT_TO_JSVAL(1); /* Default to IndexOutOfBounds in case no emails found */

        if (JSVAL_IS_INT(argv[0]))
        {
            slotnum = (UBYTE)JSVAL_TO_INT(argv[0]);

            for (i=0; i<private_data->total_mail_count;i++)
            {
                /* Need to set index in private data for use by LoadBmailProperties */
                private_data->message_index = i;

                status = LoadBmailProperties(cx, obj);
                if (status == OK)
                {
                    if (private_data->p_bmail_record->email_broadcast_type == slotnum)
                    {
                        /* Found matching slot number so exit */
                        *rval = INT_TO_JSVAL(0);
                        break;
                    }
                }
                else
                {   /* Unexpected error returned so drop out */
                    private_data->message_index = 0;
                    *rval = INT_TO_JSVAL(-1);
                    break;
                }
            }
        }
    }
    else
    {
        *rval = INT_TO_JSVAL(-1);
    }

    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : JSiVGBmail_getText
* Description   : Returns a string containing the text from the current Bmail message
*                 index (slot) as set by setIndex(message_index).
*
* Parameters    : text_offset, text_length
* Changes       : rval - 0=OK, 1=access denied, -1=unspecified error
* Returns       : ASCII Text
*
*****************************************************************************/
static JSBool JSiVGBmail_getText(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *vp)
{
    JSBool jsbRetVal = JS_TRUE;
    int ivg_status;
    char *email_text;
    jsint text_length, text_offset;
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    *vp = JSVAL_NULL;

    if ((argc==2) && (private_data != NULL) && (private_data->p_bmail_record != NULL))
    {
        if (JSVAL_IS_INT(argv[0]) && JSVAL_IS_INT(argv[1]))
        {
            /*jsint argv1 = (jsint)argv[0];
            jsint argv2 = (jsint)argv[1];*/
            text_offset = JSVAL_TO_INT(argv[0]); 
            text_length =JSVAL_TO_INT(argv[1]);

            /* Limit size of requested text string to control size of buffer used */
            if ( text_offset + text_length > (jsint)  private_data->p_bmail_record->total_text_length)
            {
                text_length = (jsint)(private_data->p_bmail_record->total_text_length - text_offset);
            }
            email_text = JS_malloc(cx, (size_t)text_length+2);
            if (email_text != NULL)
            {
                char appId[APP_ID_DESCRIPTOR_LEN];

                APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

                ivg_status = IVG_BMAIL_GETEMAILTEXT(appId,
                                                    private_data->permission_string,
                                                    &private_data->email_status_handle,
                                                    private_data->p_bmail_record->email_id,
                                                    text_offset,
                                                    text_length,
                                                    (void *)email_text);

#ifdef OUTPUT_DEBUG_INFO
		        DEBUG_OutputDebugString("JSiVGBmail_getText(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x,'%s',email_id=%d,offset=%d,len=%d, '%s')=%s\n",
                                        appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],                                        private_data->permission_string,
                                        private_data->p_bmail_record->email_id,
                                        text_offset,
                                        text_length,
                                        email_text,
                                        DebugiVGErrorCodeString(ivg_status));
#endif

                if (ivg_status == IVG_STATUS_OK)
                {
                    /* Force a terminator since we can't be sure what is coming back from iVG */
                    email_text[text_length] = '\0';
                    *vp = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, email_text));
                }

                JS_free(cx, email_text); /* lose the temp buffer */
            }
            else
            {
                jsbRetVal = JS_FALSE; /* If we couldn't get the memory then major problem */
#ifdef OUTPUT_DEBUG_INFO
                DEBUG_OutputDebugString("JSiVGBmail_getText: Memory allocation failed acquiring Bmail text");
#endif
#ifdef REPORT_WARNINGS
                Browser_ReportWarning( "iVG.Bmail: Memory allocation failed acquiring Bmail text\n");
#endif
            }
        } /* JSVAL_IS_INT() */
    }
    return(jsbRetVal);
}
/*****************************************************************************
*
* Function Name : JSiVGBmail_deleteBmail
* Description   : Delete the currently selected Bmail set by setIndex(message_index).
*
* Parameters    :
* Changes       : Bmail list - requires updated NumEmail data
*                 rval - 0=OK, 1=access denied, -1=unspecified error
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGBmail_deleteBmail(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    int ivg_status;
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    *rval = INT_TO_JSVAL(-1);

    if ((private_data != NULL) && (private_data->p_bmail_record != NULL))
    {
        char appId[APP_ID_DESCRIPTOR_LEN];

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

        ivg_status = IVG_BMAIL_DELETEEMAIL(appId,
                                           private_data->permission_string,
                                           private_data->p_bmail_record->email_id);

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_BMail_DeleteEmail(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x,'%s',email_id=%d)=%s\n",
                                appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],                                private_data->permission_string,
                                private_data->p_bmail_record->email_id,
                                DebugiVGErrorCodeString(ivg_status));
#endif
        switch(ivg_status)
        {
        case IVG_STATUS_OK:
            JS_free(cx, private_data->p_bmail_record);
            private_data->p_bmail_record = NULL;
            *rval = INT_TO_JSVAL(0);
            break;
        case IVG_INVALID_MAIL_MESSAGE_NUMBER:
            *rval = INT_TO_JSVAL(1);
            break;
        case IVG_STATUS_ACCESS_DENIED:
            *rval = INT_TO_JSVAL(2);
            break;
        case IVG_UNDELETABLE_EMAIL:
            *rval = INT_TO_JSVAL(3);
            break;
        default:
            *rval = INT_TO_JSVAL(-1);
            break;
        }
    }
    return(JS_TRUE);
}
/*****************************************************************************
*
* Function Name : JSiVGBmail_markAsRead
* Description   : Mark the currently selected given Bmail as read set by
*                 setIndex(message_index)
*
* Parameters    :
* Changes       : Bmail list - requires updated NumEmail data
*                 rval - 0=OK, 1=access denied, -1=unspecified error
* Returns       :
*
*****************************************************************************/
static JSBool JSiVGBmail_markAsRead(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    int ivg_status;
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    *rval = INT_TO_JSVAL(-1);

    if ((private_data != NULL) && (private_data->p_bmail_record != NULL))
    {
        char appId[APP_ID_DESCRIPTOR_LEN];

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

        ivg_status = IVG_BMAIL_MARKEMAILASREAD(appId,
                                               private_data->permission_string,
                                               private_data->p_bmail_record->email_id);
        switch(ivg_status)
        {
        case IVG_STATUS_OK:
            *rval = INT_TO_JSVAL(0);
            break;
        case IVG_INVALID_MAIL_MESSAGE_NUMBER:
            *rval = INT_TO_JSVAL(1);
            break;
        case IVG_STATUS_ACCESS_DENIED:
            *rval = INT_TO_JSVAL(2);
            break;
        default:
            *rval = INT_TO_JSVAL(-1);
            break;
        }

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_Bmail_MarkEmailAsRead(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x,'%s',email_id=%d)=%s\n",
                                appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],                                private_data->permission_string,
                                private_data->p_bmail_record->email_id,
                                DebugiVGErrorCodeString(ivg_status));
#endif
    }
    return(JS_TRUE);
}

/*****************************************************************************
*
* Function Name : InitJSiVGBmailClass
* Description   : Initialises the JS iVG.Bmail class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/
JSObject *InitJSiVGBmailClass(JSContext *cx, JSObject *obj)
{
	JSObject *rc;

    rc = JS_InitClass(cx,
                        obj, /* Object to create under within hierarchy */
						NULL,
						&f_jsivgbm_class,
						JSiVGBmailConstruct, /* Constructor */
						0,
						f_jsiVGBmailProperties, /* properties */
						f_jsiVGBmailMethods, /* methods */
						NULL,
						NULL);

	return(rc);
}

/*****************************************************************************
*
* Function Name : CreateJSiVGBmailClass
* Description   : Create a new instance of the JS iVG.Bmail class
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       : JS object prototype
*
*****************************************************************************/

JSObject *CreateJSiVGBmailClass(JSContext *cx, JSObject *obj)
{
    JSObject *rc = JS_ConstructObject(cx, &f_jsivgbm_class, NULL, obj);

    return(rc);
}

/*****************************************************************************
*
* Function Name : JSiVGBmailConstruct
* Description   : Constructor for the JS iVG.Bmail object
*
* Parameters    : JSContext *, JSObject *, uintN, jsval *, jsval *
* Changes       :
* Returns       : JS_TRUE if successful, JS_FALSE otherwise
*
*****************************************************************************/
static JSBool JSiVGBmailConstruct(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    JSBool jsbSuccess = JS_FALSE;

    /* If this object is a member of the JS iVG.Bmail class */
    if (JS_InstanceOf(cx, obj, &f_jsivgbm_class, argv))
    {
		JSIVGBM_PRIVATE_DATA *private_data = JS_malloc(cx, sizeof(JSIVGBM_PRIVATE_DATA));

		if (private_data != NULL)
		{
            memset(private_data, 0, sizeof(JSIVGBM_PRIVATE_DATA));

			/* Save a pointer to the current frame in the private data of the object */
			JS_SetPrivate(cx, obj, private_data);

			jsbSuccess = JS_TRUE;
		}
    }
    return jsbSuccess;
}

/*****************************************************************************
*
* Function Name : JSiVGBmailFinalizer
* Description   : Finalizer for the JS iVG.Bmail object
*
* Parameters    : JSContext *, JSObject *
* Changes       :
* Returns       :
*
*****************************************************************************/
static void JSiVGBmailFinalizer(JSContext *cx, JSObject *obj)
{
    /* Get the private data for this object */
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

	if (private_data != NULL)
	{
		if (private_data->permission_string != NULL)
		{
			JS_free(cx, private_data->permission_string);
		}
        if (private_data->p_bmail_record != NULL)
		{
			JS_free(cx, private_data->p_bmail_record);
		}
        JS_free(cx, private_data);
        private_data = NULL;
	    JS_SetPrivate(cx, obj, private_data); /* Clear stored pointer to private data */
	}


    /* Reset any event handler details if this object is the active handler object */
    if (obj == f_onStatusEvObject)
    {
        f_onStatusEvObject = NULL;
        f_onStatusEvFrame = NULL;
    }
}

/*****************************************************************************
*
* Function Name : JavaScriptHandleIvgBmailStatus
* Description   : Called by the application to handle a EV_IVG_CHANGE_IN_EMAIL_STATUS event
*                 This is the same event as handled by the EPG for BMAIL's so ensure it
*                 is cascaded in case the EPG needs to do some background processing.
* Parameters    : None
* Changes       :
* Returns       : OK                   - event handled successfully
*                 STATUS_DEFER_DEFAULT - event NOT handled
*
*****************************************************************************/
STATUS JavaScriptHandleIvgBmailStatus(void)
{
    STATUS status = STATUS_DEFER_DEFAULT;
    JSBool jsbSuccess;
    jsval handler;
    jsval argv[1];
    jsval retVal;

    /* If we have an iVG object with the onStatusEvent handler defined */
    if (f_onStatusEvObject != NULL)
    {
        /* Attempt to get its onStatusEvent property */
        jsbSuccess = JS_GetProperty(g_JavascriptContext, f_onStatusEvObject,
            ONSTATUSEV_PROP_NAME, &handler);

        if (jsbSuccess == JS_TRUE)
        {
            /* If this property is a JS function */
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
                /* Setup the request handle argument */
                argv[0] = 0;

                jsbSuccess = CallJSFunctionValue(f_onStatusEvFrame,
                                                 g_JavascriptContext,
                                                 f_onStatusEvObject,
                                                 handler, 0, argv, &retVal);

                /* If we had a valid handler then we don't cascade the event.
                 */
                if (jsbSuccess == JS_TRUE)
                {
                    status = OK;
                }
            }
        }
    }
    return status;
}

/*****************************************************************************
*
* Function Name : LoadBmailPrivateData
* Description   : Get the generic bmail properties.
*                 The handle returned is required for all other iVG enquiries.
*                 If there is a subsequent change in the bmail state in the verifier
*                 eg. new mail arrives or existing mail is marked as read, then the handle
*                 is invalid and needs to be rerequested via this function.
*
* Parameters    : JSContext *, JSObject *
* Changes       : private data
* Returns       : OK, ERROR
*
*****************************************************************************/
static STATUS LoadBmailPrivateData(JSContext *cx, JSObject *obj)
{
    int ivg_status;
    STATUS status = ERROR;
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);
    int unread;
    int total;

	if (private_data != NULL)
	{
        char appId[APP_ID_DESCRIPTOR_LEN];

        APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

        ivg_status = IVG_BMAIL_GETNUMEMAILMSG(appId,
                                              private_data->permission_string,
                                              &unread,
                                              &total,
                                              &(private_data->email_status_handle));

        if (ivg_status == IVG_STATUS_OK)
        {
            status = OK;
            private_data->unread_mail_count = unread;
            private_data->total_mail_count = total;
        }
        else
        {
            /* Don't know these got set to so set to default values */
            private_data->unread_mail_count = 0;
            private_data->total_mail_count = 0;
            private_data->email_status_handle = 0;
        }

#ifdef OUTPUT_DEBUG_INFO
		DEBUG_OutputDebugString("iVG_Bmail_GetNumEmailMsg(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x,'%s',unread=%d, total=%d, handle=%ld)=%s\n",
                                appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                                private_data->permission_string,
                                private_data->unread_mail_count,
                                private_data->total_mail_count,
                                private_data->email_status_handle,
                                DebugiVGErrorCodeString(ivg_status));
#endif

    }
    return status;
}

/*****************************************************************************
*
* Function Name : LoadBmailProperties
* Description   : Get the properties record for a specific bmail.
*
* Parameters    : JSContext *, JSObject *, *email_record size, EMAIL_RECORD *
* Changes       : *email_record size, EMAIL_RECORD *,
*                 Provides malloc'd buffer for EMAIL_RECORD if successful
*
* Returns       : OK if a valid record found.
*
*****************************************************************************/
static STATUS LoadBmailProperties(JSContext *cx, JSObject *obj)
{
	STATUS status = ERROR;
    UBYTE *p_iVGBmailRecord = NULL;
    int email_record_size;
    int ivg_status;
    JSIVGBM_PRIVATE_DATA *private_data = JS_GetPrivate(cx, obj);

    /* Clear any exiting properties record */
    if ((private_data != NULL) && (private_data->p_bmail_record != NULL))
    {
        JS_free(cx, private_data->p_bmail_record);
        private_data->p_bmail_record = NULL;
    }

    /* setup default buffer for getting iVG email record properties */
    email_record_size = SIZE_TOTAL_OF_IVG_BMAIL_BUFFER;
    p_iVGBmailRecord = JS_malloc(cx, email_record_size);

    if (p_iVGBmailRecord != NULL)
    {
        if (private_data != NULL)
        {
            char appId[APP_ID_DESCRIPTOR_LEN];

            APPMGRGetAppId((UBYTE *)appId, GetCurrentJSURL());

            ivg_status = IVG_BMAIL_GETMAILPROPERTIES(appId,
                                                      private_data->permission_string,                                                      &private_data->email_status_handle,
                                                      private_data->message_index,
                                                      &email_record_size,
                                                      (char *)p_iVGBmailRecord);

#ifdef OUTPUT_DEBUG_INFO
		    DEBUG_OutputDebugString("iVG_Bmail_GetEmailProperties(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x,'%s',handle=%d, index=%d, size=%ld)=%s\n",
                                    appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],                                    private_data->permission_string,
                                    private_data->email_status_handle,
                                    private_data->message_index,
                                    email_record_size,
                                    DebugiVGErrorCodeString(ivg_status));
#endif

            if (ivg_status == IVG_INSUFFICIENT_BUFFER)
            {
                /* If the buffer allocated is too small, no data will be copied
                 * into it. However, the size of the actual email_record is returned.
                 * Therefore extend the buffer and attempt to re-acquire the data.
                 */
        	    p_iVGBmailRecord = JS_realloc(cx, p_iVGBmailRecord, email_record_size);

                if (p_iVGBmailRecord != NULL)
                {
                    ivg_status = IVG_BMAIL_GETMAILPROPERTIES(appId,
                                                              private_data->permission_string,
                                                              &private_data->email_status_handle,
                                                              private_data->message_index,
                                                              (int *)&email_record_size,
                                                              (char *)p_iVGBmailRecord );
#ifdef OUTPUT_DEBUG_INFO
		            DEBUG_OutputDebugString("iVG_Bmail_GetEmailProperties(0x%02x%02x%02x%02x%02x%02x%02x%02x%02x%02x,'%s',handle=%d, index=%d, size=%ld)=%s\n",
                                            appId[0], appId[1], appId[2], appId[3], appId[4], appId[5], appId[6], appId[7], appId[8], appId[9],
                                            private_data->permission_string,
                                            private_data->email_status_handle,
                                            private_data->message_index,
                                            email_record_size,
                                            DebugiVGErrorCodeString(ivg_status));
#endif
                }
                else
                {
#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString("LoadBmailProperties: Memory allocation failed acquiring Bmail record");
#endif
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning( "iVG.Bmail: Memory allocation failed acquiring Bmail properties record\n");
#endif
                }
            }

            if (ivg_status == IVG_INVALID_MAIL_MESSAGE_NUMBER)
            {
                status = IVG_INVALID_MAIL_MESSAGE_NUMBER;
            }

            if (ivg_status == IVG_STATUS_OK)
            {
                /* record was free'd at beginning of this function so */
                private_data->p_bmail_record = JS_malloc(cx, sizeof(BMAIL_RECORD));
                if (private_data->p_bmail_record != NULL)
                {
                    status = extractiVGBmailProperties(p_iVGBmailRecord, email_record_size, private_data);
                }
                else
                {
#ifdef OUTPUT_DEBUG_INFO
                    DEBUG_OutputDebugString("LoadBmailProperties: Memory allocation failed creating Bmail properties record");
#endif
#ifdef REPORT_WARNINGS
                    Browser_ReportWarning( "iVG.Bmail: Memory allocation failed creating Bmail properties record\n");
#endif
                }
            }

        } /* private_data != NULL */
        else
        {
#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString("LoadBmailProperties: ERROR - Null parameters");
#endif
        }
    }
    else /* (p_iVGBmailRecord != NULL) */
    {
#ifdef OUTPUT_DEBUG_INFO
        DEBUG_OutputDebugString("LoadBmailProperties: Memory allocation failed acquiring Bmail record");
#endif
#ifdef REPORT_WARNINGS
        Browser_ReportWarning( "iVG.Bmail: Memory allocation failed acquiring Bmail record\n");
#endif
    }

    /* Ensure we clear down any temporary memory */
    if (p_iVGBmailRecord != NULL)
    {
        JS_free(cx, p_iVGBmailRecord);
    }

    return(status);
}

static STATUS extractiVGBmailProperties(UBYTE *pBuf, int nBufSize, JSIVGBM_PRIVATE_DATA *pd)
{
    STATUS status = ERROR;
    UBYTE offset = 0;

    if (nBufSize >= SIZE_TOTAL_OF_IVG_BMAIL_BUFFER)
    {
        offset += SIZE_EMAIL_RECORD_LEN;

        pd->p_bmail_record->email_id              = (USHORT)getIntegerValue (pBuf, &offset, SIZE_EMAIL_ID);
        pd->p_bmail_record->total_text_length     = getIntegerValue (pBuf, &offset, SIZE_TOTAL_TEXT_LENGTH);
        pd->p_bmail_record->deletion_date.year    = (USHORT)getIntegerValue (pBuf, &offset, SIZE_DELETION_DATE_ELEMENT);
        pd->p_bmail_record->deletion_date.month   = (USHORT)getIntegerValue (pBuf, &offset, SIZE_DELETION_DATE_ELEMENT);
        pd->p_bmail_record->deletion_date.day     = (USHORT)getIntegerValue (pBuf, &offset, SIZE_DELETION_DATE_ELEMENT);
        pd->p_bmail_record->deletion_date.hours   = (USHORT)getIntegerValue (pBuf, &offset, SIZE_DELETION_DATE_ELEMENT);
        pd->p_bmail_record->deletion_date.minutes = (USHORT)getIntegerValue (pBuf, &offset, SIZE_DELETION_DATE_ELEMENT);
        pd->p_bmail_record->deletion_date.seconds = (USHORT)getIntegerValue (pBuf, &offset, SIZE_DELETION_DATE_ELEMENT);
        pd->p_bmail_record->language              = (UBYTE)getIntegerValue (pBuf, &offset, SIZE_LANGUAGE);
        pd->p_bmail_record->character_code        = (UBYTE)getIntegerValue (pBuf, &offset, SIZE_CHARACTER_CODE);
        pd->p_bmail_record->deletable_email       = (UBYTE)getIntegerValue (pBuf, &offset, SIZE_DELETEABLE_EMAIL);
        pd->p_bmail_record->email_read            = (UBYTE)getIntegerValue (pBuf, &offset, SIZE_EMAIL_READ);
        pd->p_bmail_record->email_broadcast_type  = (UBYTE)getIntegerValue (pBuf, &offset, SIZE_EMAIL_BROADCAST_TYPE);
        status = OK;
    }

    return(status);
}

/*****************************************************************************
*
* Function Name : getIntegerValue
* Description   : Extract specified number of byte ordered value to create an int
*
* Parameters    : pBuf = Pointer to start of buffer
*                 *offset = pointer to offset from start of buffer
*                 len = number of bytes to convert into int.
* Changes       : offset - gets updated with number of bytes processed
* Returns       : USHORT value of field processed - defaults to 0;
*
*****************************************************************************/

static ULONG getIntegerValue (UBYTE *pBuf, UBYTE *offset, UBYTE len)
{
    UBYTE i;
    ULONG rVal = 0;

    /* set initial byte value before checking whether we need to do a shift */
    if (len > 0)
    {
        rVal = pBuf[*offset];
        (*offset)++;
    }
    /* shift & add subsequent values */
    for (i=1;i<len;i++)
    {
        rVal <<= 8;
        rVal += pBuf[*offset];
        (*offset)++;
    }

    return(rVal);
}

#else /* JSIVG_SUPPORTED && !DIRECTV */

/* Keep the st20 complier happy */
static int jsivg_dummy;

#endif /* JSIVG_SUPPORTED && !DIRECTV */
