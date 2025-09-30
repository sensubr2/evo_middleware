/*****************************************************************************
*  Copyright (c) 2001  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  ServiceEvent() class implementation
*  File Name           :  JsSiEvnt.c
*  Author              :  Simon King
*  Originated          :  Steve Coul
*
*  Description         :  Provides a Javascript class which can be used to
*                      :  query service PF event information etc from the NDS Core.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.9  $$Author:   amits  $$Date:   Jun 05 2006 20:51:44  $
*
******************************************************************************/

#ifndef DIRECTV
#include "brow_cfg.h"

/* ************************************************************************ */

#include <string.h>
#include <time.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apidbm.h"
#include "apigui.h"
#include "apirtc.h"
#include "apiinit.h"
#include "device.h"
#include "appmgr.h"

#include "jsapi.h"
#include "jsobj.h"
#include "jsstr.h"
#include "jsdate.h"

#include "frame.h"
#include "browser.h"
#include "charset.h"

#include "jssienq.h"
#include "jssievnt.h"

/* ***************************************************************************

  I N T E R N A L S

*************************************************************************** */

/**
 * The private data for this class of object consists of the following structure,
 * which contains the NDS Core definition for the service reference and event id
 * this script class refers to.
 */
typedef struct tagServiceEventInternal
{
	SERVICE_REF	serviceReference;
	USHORT		eventId;
	USHORT		date;
	ULONG		time;
	ULONG		duration;
    ULONG       content;
    ULONG       rating;
    UBYTE       name[APPMGR_MAX_EVENT_NAME_LEN+1];
} SERVICE_EVENT_INTERNAL;

/**
 * Stored prototype pointer.
 */
static JSObject	*f_jsobjectServiceEventPrototype = NULL;

/**
 * Details of service event that will be booked via the EPG booking process
 */
static SERVICE_REF f_bookingServiceRef;
static USHORT f_bookingEventId;


static JSBool StoreStructurePointer(JSContext *cx, JSObject *obj, SERVICE_EVENT_INTERNAL *p);
static SERVICE_EVENT_INTERNAL *GetStructurePointer(JSContext *cx, JSObject *obj);
static JSBool NewBlankStructure( JSContext *cx, JSObject *obj );
static void KillStructure( JSContext *cx, JSObject *obj );
static JSBool serviceeventGetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool startEPGBookingProcess(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool ServiceEvent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static void Finalize(JSContext *cx, JSObject *obj);
static JSBool acceptBookingReminder(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);

/* ***************************************************************************

  S T A T I C   P r o p e r t i e s

*************************************************************************** */

/* ***************************************************************************

  S T A T I C   M e t h o d s

*************************************************************************** */

/* ***************************************************************************

  I N S T A N C E   P r o p e r t i e s

*************************************************************************** */

enum IPROP
{
	IPROP_NAME			=	-1,
	IPROP_DESCRIPTION	=	-2,
	IPROP_RATING		=	-3,
	IPROP_CONTENT		=	-4,
	IPROP_DATE			=	-5,
	IPROP_DURATION		=	-6,
	IPROP_EVENTID		=	-7,
	IPROP_SERVICEREF	=	-8
};

static JSPropertySpec serviceevent_instance_properties[] =
{
	{ "name",				IPROP_NAME,			JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
	{ "description",		IPROP_DESCRIPTION,	JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
	{ "rating",				IPROP_RATING,		JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
	{ "content",			IPROP_CONTENT,		JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
    { "date",				IPROP_DATE,			JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
	{ "duration",			IPROP_DURATION,		JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
	{ "eventID",			IPROP_EVENTID,		JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
	{ SERVICE_REF_NAME,		IPROP_SERVICEREF,	JSPROP_PERMANENT | JSPROP_READONLY,	serviceeventGetInstanceProperty,	NULL,	},
    {0}
};

/* ***************************************************************************

  I N S T A N C E   M e t h o d s

*************************************************************************** */
static JSFunctionSpec serviceevent_instance_methods[] =
{
	{"startEPGBookingProcess",		    startEPGBookingProcess,     0, 0, 0 },
	{"acceptBookingReminder",			acceptBookingReminder,		1, 0, 0 },
    {0}
};

/* ***************************************************************************

  Javascript class description structure.

*************************************************************************** */

static JSClass serviceevent_class = {
    "ServiceEvent",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   Finalize,
    JSCLASS_NO_OPTIONAL_MEMBERS
};


/*************************************************************************** */



/**
 * Store a given private data pointer into a javascript object.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data pointer is to be set.
 * @param	p		New private data pointer.
 *
 * @return	JS_TRUE
 */
static
JSBool StoreStructurePointer( JSContext *cx, JSObject *obj, SERVICE_EVENT_INTERNAL *p )
{
	JS_SetPrivate(cx, obj, (void *)p );
	return JS_TRUE;
}

/**
 * Get the private data pointer associated with a javascript object.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object.
 *
 * @return	Private data pointer or NULL
 */
static
SERVICE_EVENT_INTERNAL *GetStructurePointer( JSContext *cx, JSObject *obj )
{
	return ( (SERVICE_EVENT_INTERNAL *)JS_GetPrivate(cx,obj) );
}

/**
 * Create a new private data structure and associate it with the given script object.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data pointer is to be set.
 *
 * @return	JS_TRUE on success, otherwise JS_FALSE.
 */
static
JSBool NewBlankStructure( JSContext *cx, JSObject *obj )
{
	JSBool rc = JS_FALSE;

	SERVICE_EVENT_INTERNAL	*p = BROWSER_malloc( sizeof(SERVICE_EVENT_INTERNAL) );
	if ( p!=NULL )
	{
		rc = StoreStructurePointer( cx, obj, p );
		if ( rc == JS_FALSE )
		{
			BROWSER_free( (void*)p );
		}
	}

	return rc;
}

/**
 * Destroy any private data structure associated with the given script object.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object.
 *
 * @return	Nothing.
 */
static
void KillStructure( JSContext *cx, JSObject *obj )
{
	SERVICE_EVENT_INTERNAL *p = GetStructurePointer( cx, obj );
	if ( p!=NULL )
    {
        BROWSER_free( (void*)p );
    }
	StoreStructurePointer( cx, obj, NULL );
}


static
JSBool serviceeventGetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
	JSBool rc = JS_FALSE;
	STATUS status;
    NDS_TIME nds_date_time;

	SERVICE_EVENT_INTERNAL *p = GetStructurePointer( cx, obj );

    if ((p!=NULL) && JSVAL_IS_INT(id))
    {
		jsint slot = JSVAL_TO_INT( id );

        switch( slot )
		{
		case IPROP_NAME:
            *vp = allocateJavaScriptString(cx, (UBYTE *)p->name);
            rc = JS_TRUE;
            break;
		case IPROP_DESCRIPTION:
            {
                UBYTE temp_sienq_buffer_size = MAX_SIENQ_TEXT_LEN;

                nds_date_time.mjd = p->date;
                nds_date_time.mutc = p->time;

                status = APPMGREnquirySchEventDescription(&p->serviceReference,
                                                          p->eventId,
                                                          &nds_date_time,
                                                          g_temp_sienq_buffer,
                                                          &temp_sienq_buffer_size,
                                                          TRUE);
			    if (status != OK)
			    {
				    strcpy( (char*)g_temp_sienq_buffer," ");
			    }

                *vp = allocateJavaScriptString(cx, g_temp_sienq_buffer);
            }
			rc = JS_TRUE;
			break;
		case IPROP_RATING:
			*vp = INT_TO_JSVAL( (int)p->rating );
			rc = JS_TRUE;
			break;
		case IPROP_CONTENT:
			*vp = INT_TO_JSVAL( (int)p->content );
			rc = JS_TRUE;
			break;
		case IPROP_DATE:
            {
                struct tm ansi_time;
                JSObject *new_date_obj ;

                /* Convert the time we have got back into ANSI format */

                nds_date_time.mjd = p->date;
                nds_date_time.mutc = p->time;
                status = APIConvertNdsTimeToAnsiTime(&nds_date_time, &ansi_time);

                /* Note in code below that while ANSI is relative to 1900,  */
                /* JavaScript uses the absolute year.                       */
                new_date_obj = js_NewDateObject( cx,
                                                 ansi_time.tm_year + 1900,
                                                 ansi_time.tm_mon,
                                                 ansi_time.tm_mday,
                                                 ansi_time.tm_hour,
                                                 ansi_time.tm_min,
                                                 ansi_time.tm_sec);
                if (new_date_obj!=NULL)
                {
                    *vp = OBJECT_TO_JSVAL( new_date_obj );
        			rc = JS_TRUE;
                }
            }
			break;
		case IPROP_DURATION:
			*vp = INT_TO_JSVAL( (int)p->duration );
			rc = JS_TRUE;
			break;

		case IPROP_EVENTID:
			*vp = INT_TO_JSVAL( (int)p->eventId);
			rc = JS_TRUE;
			break;

		case IPROP_SERVICEREF:
			*vp = (jsval)&p->serviceReference;
			rc = JS_TRUE;
			break;
		}

	}

	return rc;
}


static JSBool startEPGBookingProcess(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    STATUS status;
	SERVICE_EVENT_INTERNAL *p =GetStructurePointer(cx, obj);

    *rval = BOOLEAN_TO_JSVAL(FALSE);

    if (p != NULL)
    {
        memcpy(&f_bookingServiceRef, &(p->serviceReference), sizeof(SERVICE_REF));
        f_bookingEventId = p->eventId;

        status = APISetMarkerEvent(MARKER_START_EPG_BOOKING_PROCESS);

        if (status == OK)
        {
            *rval = BOOLEAN_TO_JSVAL(TRUE);
        }
    }
	return JS_TRUE;
}

/*****************************************************************************
*
* Function Name : acceptBookingReminder
* Description   : Accept or reject the reminder related to this event
*
* Parameters    : Normal native JS method parameters. Var args must contain one
*                 integer parameter action - The action to take. Either: reject,
*                 accept and auto tune or accept but don't auto tune
* Changes       :
* Returns       : TRUE if successful, FALSE otherwise
*
*****************************************************************************/
static JSBool acceptBookingReminder(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	APPMGR_CB_BOOK_ACCEPTREMINDER_DATA data;
	SERVICE_EVENT_INTERNAL *p = GetStructurePointer(cx, obj);

    if (p != NULL && argc == 1 && JSVAL_IS_INT(argv[0]))
    {
        data.action = (UBYTE)JSVAL_TO_INT(argv[0]);
		data.service_ref = p->serviceReference;
		data.event_id = p->eventId;

		if (APPMGRInvokeOperation(APPMGR_CB_BOOK_ACCEPTREMINDER, &data) == OK)
		{
			return JS_TRUE;
		}
	}
	return JS_FALSE;
}

/*****************************************************************************
*
* Function Name : GetJSServiceEventToBook
* Description   : Gets details of the service event to book using the EPG
*                 booking process
*
* Parameters    : OUT : service_ref - Pointer to a service reference for the
*                                     event to book
*                 OUT : event_id    - ID of event to book
* Changes       :
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS GetJSServiceEventToBook(SERVICE_REF **service_ref, USHORT *event_id)
{
    STATUS status = ERROR;

    if ((service_ref != NULL) && (event_id != NULL))
    {
        *service_ref = &f_bookingServiceRef;
        *event_id = f_bookingEventId;

        status = OK;
    }

    return status;
}

/* ***************************************************************************

  C o n s t r u c t o r   /   F i n a l i z e r

*************************************************************************** */

static
JSBool ServiceEvent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSBool rc = JS_FALSE;
	if ( argc == 0 )
	{
		rc = NewBlankStructure( cx, obj );
		if ( rc == JS_TRUE )
		{
			JS_DefineProperties( cx, obj, serviceevent_instance_properties );
		}
	}
	return rc;
}

/**
 * Object instance finalizer. Cleans up the private data pointer and releases it's
 * native memory.
 *
 * @param	cx		Javascript context.
 * @param	obj		Javascript object instance to clean.
 *
 * @return	Nothing.
 */
static
void Finalize(JSContext *cx, JSObject *obj)
{
	KillStructure( cx, obj );
}

/* ***************************************************************************

  C l a s s   I n s t a t i a t i o n

*************************************************************************** */

/**
 * Create an object prototype to bind to the Javascript engine.
 *
 * @param	cx		JavaScript Context
 * @param	obj		Window owner object pointer
 *
 * @return	Object prototype for this class.
 */

JSObject *InitJSServiceEventClass( JSContext *cx, JSObject *obj )
{
	f_jsobjectServiceEventPrototype =	JS_InitClass(	cx,
													obj,
													NULL,
													&serviceevent_class,
													ServiceEvent,						/* Constructor */
													0,									/* MAXARGS */
													serviceevent_instance_properties,	/* Properties */
													serviceevent_instance_methods,		/* Methods */
													NULL,								/* Static Properies */
													NULL								/* Static Methods */ );

    /* Reset any details of the event to book */
    memset(&f_bookingServiceRef, 0, sizeof(SERVICE_REF));
    f_bookingEventId = 0;

	return f_jsobjectServiceEventPrototype;
}

/**
 * Create and configure a new instance of the event class.
 *
 * Parameters   IN cx	    JavaScript Context
 * @param	    IN ref      Service reference relating to this event
 *              IN grid_event Grid event to get the event information from
 *
 * @return	    Configured Service Event Object
 */
JSObject *CreateJSServiceEventObject( JSContext *cx, SERVICE_REF ref, GENRE_SCH_GRID_EVENT *grid_event)
{
	JSObject *rc = JS_ConstructObject(cx, &serviceevent_class, f_jsobjectServiceEventPrototype, NULL );

	if ( rc != NULL )
	{
		SERVICE_EVENT_INTERNAL *p = GetStructurePointer( cx, rc );

        if (p != NULL)
        {
            p->serviceReference = ref;
            p->eventId  = grid_event->event_id;
		    p->date	    = grid_event->event_start_day;
		    p->time     = grid_event->event_start_time;
		    p->duration = grid_event->event_duration;
            p->content  = grid_event->event_content;
            p->rating   = grid_event->event_rating;
            APIStrnCpy( p->name, grid_event->event_name, APPMGR_MAX_EVENT_NAME_LEN );
        }
	}

#ifdef OUTPUT_DEBUG_INFO
    DEBUG_OutputDebugString( "CreateJSServiceEventObject() rc=%s EventId=%d\n",rc!=NULL?"OK":"ERROR",grid_event->event_id);
#endif

	return rc;
}

#else /*DIRECTV*/
static int dummy; /* Let broken compiler think it's got something to do */
#endif /*DIRECTV*/
/* ************************************************************************

  E N D   O F   S O U R C E

*************************************************************************** */
