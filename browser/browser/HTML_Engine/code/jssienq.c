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
*  Task/Module Name    :  ServiceEnquiry() class implementation
*  File Name           :  JsSiEnq.c
*  Author              :  Simon King
*  Originated          :  Steve Coul
*
*  Description         :  Provides a Javascript class which can be used to
*                      :  query service information etc from the NDS Core.
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.18  $$Author:   jonesch  $$Date:   Dec 07 2005 10:04:22  $
*
******************************************************************************/

#include "brow_cfg.h"

/* ************************************************************************ */

#include <string.h>
#include <stdarg.h>

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "device.h"

#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apirtc.h"
#include "apigui.h"
#include "appmgr.h"
#include "apiofs.h"
#include "apiinit.h"

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
#include "xtv1_037.h"
#include "tv_core.h"
#include "appbase.h"
#include "dvbsim.h"
#include "streamstate.h"
#endif

#include "jsapi.h"
#include "jsobj.h"
#include "jsstr.h"
#include "jsdate.h"
#include "jsfun.h"

#include "frame.h"
#include "browser.h"
#include "page.h"
#include "javascr.h"
#include "charset.h"

#include "jssienq.h"
#include "jssievnt.h"

/* ***************************************************************************

  I N T E R N A L S

*************************************************************************** */
#define NEXT		(0)
#define PREV		(1)
#define ONCOMPSTATUS_PROP_NAME  ("onComponentStatus")
#define ON_BOOKING_REMINDER_NAME "onBookingReminder"

/* Temporary buffer used to query strings from the API */
UBYTE g_temp_sienq_buffer[MAX_SIENQ_TEXT_LEN+1];

#ifndef DIRECTV /* N.B. this is *not* ifdeffing out the whole file; allocateJavaScriptString() is still defined below */

/* serviceEnquiry object that has the active onComponentStatus event handler defined */
static JSObject *f_onCompStatusObject = NULL;

/* Frame where the active onComponentStatus handler was setup */
static FRAME *f_onCompStatusFrame = NULL;
static JSObject *f_jsobjectServiceEventPrototype = NULL;

/* ServiceEnquiry object that has the active onBookingReminder handler defined */
static JSObject *f_onBookingReminderObject = NULL;
/* Frame where the onBookingReminder handler was set up */
static FRAME *f_onBookingReminderFrame = NULL;

static STATUS ConvertJSDateToNDSTime(  JSContext *cx, JSObject *date_obj, NDS_TIME *nds_time );
static jsval allocateJavaScriptStringFromGB2312 (JSContext *cx, UBYTE *gb2312String);
static JSBool StoreStructurePointer(JSContext *cx, JSObject *obj, SERVICE_REF *p);
static SERVICE_REF *GetStructurePointer(JSContext *cx, JSObject *obj);
static SERVICE_REF *NewBlankStructure(JSContext *cx, JSObject *obj);
static void Finalize(JSContext *cx, JSObject *obj);
static void KillStructure(JSContext *cx, JSObject *obj);
static void SetupFromServiceRef(JSContext *cx, JSObject *obj, SERVICE_REF *ref);
static void SetupFromTypeAndIndex(JSContext *cx, JSObject *obj, int type, int sevice_number_index);
static void SetupFromChannel(JSContext *cx, JSObject *obj, int channel);
static void SetupFromCurrent(JSContext *cx, JSObject *obj);
static JSBool setFromFirstOfType( JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval );
static JSBool setFromPseudoChannelNumber( JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval );
static void GetServiceUpDown(UBYTE NextPrev, JSContext *cx, JSObject *obj, jsval *rval, BOOLEAN bMatchServiceType);
static JSBool JSGetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSGetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSSetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool JSSetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp);
static JSBool setFromCurrent( JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval );
static JSBool setFromLastEPGService(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool next(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool previous(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool nextInBouquet(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool prevInBouquet(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool getEventInformation(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static JSBool currentComponentStatus( JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval );
static JSBool EnableComponent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval);
static jsval ComponentStatusToJSVal(COMPONENT_STATUS componentStatus);
static JSBool setFromServiceEvent( JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval );

/* ***************************************************************************

  S T A T I C   P r o p e r t i e s

	String		networkName						Name of the current network.
    Integer     currentServiceStatus            Running status of the currently tuned service

	Integer		SRVC_TYPE_NDS_ALL_TYPES			These properties are constants
	Integer		SRVC_TYPE_DIGITAL_TV			which describe various types
	Integer		SRVC_TYPE_DIGITAL_RADIO			of service.
	Integer		SRVC_TYPE_TELETEXT
	Integer		SRVC_TYPE_NVOD_REFERENCE
	Integer		SRVC_TYPE_NVOD_TIME_SHIFT
	Integer		SRVC_TYPE_MOSAIC
	Integer		SRVC_TYPE_PAL_CODED
	Integer		SRVC_TYPE_SECAM_CODED
	Integer		SRVC_TYPE_D_D2_MAC_CODED
	Integer		SRVC_TYPE_FM_RADIO
	Integer		SRVC_TYPE_NTSC_CODED
	Integer		SRVC_TYPE_DATA_BROADCAST
	Integer		SRVC_TYPE_PURE_INTERACTIVE

	Integer		BOOKING_PREFER_AUTO_TUNE		These properties are constants for
	Integer		BOOKING_PPV_EVENT				use with the booking reminder methods
	Integer		BOOKING_REJECT
	Integer		BOOKING_ACCEPT_AND_AUTO_TUNE
	Integer		BOOKING_ACCEPT_DO_NOT_AUTO_TUNE

	Method		onBookingReminder				The method to be called when a
												booking reminder is received

*************************************************************************** */

enum SPROP
{
	SPROP_NETWORKNAME					= -1,
    SPROP_CURRENT_SERVICE_STATUS		= -2,

	/* The following 14 "properties" are actually used as constants for a service type */
	SPROP_SRVC_TYPE_NDS_ALL_TYPES		= -3,
	SPROP_SRVC_TYPE_DIGITAL_TV			= -4,
	SPROP_SRVC_TYPE_DIGITAL_RADIO		= -5,
	SPROP_SRVC_TYPE_TELETEXT			= -6,
	SPROP_SRVC_TYPE_NVOD_REFERENCE		= -7,
	SPROP_SRVC_TYPE_NVOD_TIME_SHIFT		= -8,
	SPROP_SRVC_TYPE_MOSAIC				= -9,
	SPROP_SRVC_TYPE_PAL_CODED			= -10,
	SPROP_SRVC_TYPE_SECAM_CODED			= -11,
	SPROP_SRVC_TYPE_D_D2_MAC_CODED		= -12,
	SPROP_SRVC_TYPE_FM_RADIO			= -13,
	SPROP_SRVC_TYPE_NTSC_CODED			= -14,
	SPROP_SRVC_TYPE_DATA_BROADCAST		= -15,
	SPROP_SRVC_TYPE_PURE_INTERACTIVE	= -16,
    SPROP_CT_VIDEO						= -17,
    SPROP_CT_AUDIO						= -18,
    SPROP_CT_DATA						= -19,
    SPROP_CT_SUBTITLES					= -20,
    SPROP_CT_TELETEXT					= -21,
    SPROP_CT_DSMCC						= -22,
    SPROP_IS_CURRENT_SERVICE_BLOCKED	= -23,
    SPROP_ON_BOOKING_REMINDER			= -24,
    SPROP_BOOKING_PREFER_AUTO_TUNE		= -25,
    SPROP_BOOKING_PPV_EVENT				= -26,
    SPROP_BOOKING_REJECT				= -27,
    SPROP_BOOKING_ACCEPT_AND_AUTO_TUNE	= -28,
    SPROP_BOOKING_ACCEPT_NO_AUTO_TUNE	= -29
};

static JSPropertySpec f_sienq_static_properties[] = {
   {"networkName",					SPROP_NETWORKNAME,					JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
    {"currentServiceStatus",		SPROP_CURRENT_SERVICE_STATUS,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_NDS_ALL_TYPES",		SPROP_SRVC_TYPE_NDS_ALL_TYPES, 		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_DIGITAL_TV",		SPROP_SRVC_TYPE_DIGITAL_TV, 		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_DIGITAL_RADIO",		SPROP_SRVC_TYPE_DIGITAL_RADIO, 		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_TELETEXT",			SPROP_SRVC_TYPE_TELETEXT, 			JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_NVOD_REFERENCE",	SPROP_SRVC_TYPE_NVOD_REFERENCE,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_NVOD_TIME_SHIFT",	SPROP_SRVC_TYPE_NVOD_TIME_SHIFT,	JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_MOSAIC",			SPROP_SRVC_TYPE_MOSAIC, 			JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_PAL_CODED",			SPROP_SRVC_TYPE_PAL_CODED, 			JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_SECAM_CODED",		SPROP_SRVC_TYPE_SECAM_CODED, 		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_D_D2_MAC_CODED",	SPROP_SRVC_TYPE_D_D2_MAC_CODED,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_FM_RADIO",			SPROP_SRVC_TYPE_FM_RADIO, 			JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_NTSC_CODED",		SPROP_SRVC_TYPE_NTSC_CODED, 		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_DATA_BROADCAST",	SPROP_SRVC_TYPE_DATA_BROADCAST,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"SRVC_TYPE_PURE_INTERACTIVE",	SPROP_SRVC_TYPE_PURE_INTERACTIVE,	JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"CT_VIDEO",	                SPROP_CT_VIDEO,						JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"CT_AUDIO",	                SPROP_CT_AUDIO,						JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"CT_DATA",	                    SPROP_CT_DATA,						JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"CT_SUBTITLES",	            SPROP_CT_SUBTITLES,					JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"CT_TELETEXT",	                SPROP_CT_TELETEXT,					JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"CT_DSMCC",	                SPROP_CT_DSMCC,						JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
    {"isCurrentServiceBlocked",     SPROP_IS_CURRENT_SERVICE_BLOCKED,	JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{ON_BOOKING_REMINDER_NAME,		SPROP_ON_BOOKING_REMINDER,			JSPROP_PERMANENT,					NULL, JSSetStaticProperty},
	{"BOOKING_PREFER_AUTO_TUNE",	SPROP_BOOKING_PREFER_AUTO_TUNE,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"BOOKING_PPV_EVENT",			SPROP_BOOKING_PPV_EVENT,			JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"BOOKING_REJECT",				SPROP_BOOKING_REJECT,				JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"BOOKING_ACCEPT_AND_AUTO_TUNE",SPROP_BOOKING_ACCEPT_AND_AUTO_TUNE,	JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},
	{"BOOKING_ACCEPT_NO_AUTO_TUNE",	SPROP_BOOKING_ACCEPT_NO_AUTO_TUNE,	JSPROP_PERMANENT | JSPROP_READONLY,	JSGetStaticProperty, NULL},

    {0}
};


/* ***************************************************************************

  S T A T I C M e t h o d s

	Integer	    currentComponentStatus( component_type )

		Return the status of the currently tuned component of the specified type

*************************************************************************** */

static JSFunctionSpec f_sienq_static_methods[] =
{
	{"currentComponentStatus",		    currentComponentStatus,     1, 0, 0},
    {"enableComponent",                 EnableComponent,            2, 0, 0},
    {0}
};


/* ***************************************************************************

  I N S T A N C E   P r o p e r t i e s

	String		name				The name of the service.
	String		provider			The name of the service provider.
	int			serviceType			The type of service. This will be one of the
									SRVC_TYPE_xxx constants which are available
									as static properties.
	int			eifPfFlag			The PF flag associated with this service.
	int			eitScFlag			The SC flag associated with this service.
	int			freeCaMode
	String		URL					A DVB URL which represents this service. This
									URL can be used to perform tuning / service
									selection.
	int			pseudoChannelNumber	The external channel number associated with
									this service.

*************************************************************************** */

enum IPROP
{
	IPROP_NAME			    =	-1,
	IPROP_PROVIDER		    =	-2,
	IPROP_SERVICETYPE	    =	-3,
	IPROP_EITPFFLAG		    =	-4,
	IPROP_EITSCFLAG		    =	-5,
	IPROP_FREECAMODE	    =	-6,
	IPROP_URL			    =	-7,
	IPROP_PSEUDOCHANNEL	    =	-8,
    IPROP_ONCOMPSTATUSEVENT =   -9
};

static JSPropertySpec f_sienq_instance_properties[] =
{
	{ "name",				IPROP_NAME,				JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
	{ "provider",			IPROP_PROVIDER,			JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
	{ "serviceType",		IPROP_SERVICETYPE,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
	{ "eitPfFlag",			IPROP_EITPFFLAG,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
	{ "eitScFlag",			IPROP_EITSCFLAG,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
	{ "freeCaMode",			IPROP_FREECAMODE,		JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
	{ "URL",				IPROP_URL,				JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
	{ "pseudoChannelNumber",IPROP_PSEUDOCHANNEL,	JSPROP_PERMANENT | JSPROP_READONLY,	JSGetInstanceProperty,	NULL,	},
    { ONCOMPSTATUS_PROP_NAME, IPROP_ONCOMPSTATUSEVENT, JSPROP_PERMANENT             , NULL,                               JSSetInstanceProperty},
    {0}
};

/* ***************************************************************************

  I N S T A N C E   M e t h o d s

	(void)	setFromFirstOfType( type )

		Reinitialise the current class from a new service reference derived
		from the first service in the Bouquet of the given type.

	(void)	setFromPseudoChannelNumber( channel )

		Reinitialise the current class from a new service reference derived
		from the given pseudo channel number.

	(void)	setFromCurrent()

		Reinitalise the current class from a service reference derived from
		the currently tuned service.

	(void)	setFromLastEPGService()

		Reinitalise the current class from a service reference derived from
		the last view service whilst in the EPG

	ServiceEvent getEventInformation( next )

		Create a ServiceEvent class instance which describes either the
		current event or the next one for this service. NEXT is set to
		true for the next event.

	(void)	next()

		Reinitialise the current class with the next logical channel of the same
        Service Type from it's current.

	(void)	previous()

		Reinitialise the current class with the previous logical channel of the same
        Service Type from it's current.

    (void) nextInBouquet()

        Reinitialise the current class with the next logical channel from it's current.

    (void) prevInBouquet()

        Reinitialise the current class with the previous logical channel from it's current.

    (void) setFromServiceEvent( ServiceEvent )

        Reinitialise the current class to the Service specified in the Event

*************************************************************************** */

static JSFunctionSpec f_sienq_instance_methods[] =
{
	{"setFromFirstOfType",		        setFromFirstOfType,         1, 0, 0 },
	{"setFromPseudoChannelNumber",		setFromPseudoChannelNumber, 1, 0, 0 },
	{"setFromCurrent",					setFromCurrent,				0, 0, 0 },
	{"getEventInformation",				getEventInformation,		2, 0, 0 },
	{"next",							next,						0, 0, 0 },
	{"previous",						previous,					0, 0, 0 },
	{"setFromLastEPGService",			setFromLastEPGService,  	0, 0, 0 },
	{"nextInBouquet",					nextInBouquet,				0, 0, 0 },
	{"prevInBouquet",					prevInBouquet,				0, 0, 0 },
	{"setFromServiceEvent",				setFromServiceEvent,		1, 0, 0 },
    {0}
};

/**
 * Javascript class description structure.
 */
static JSClass f_sienq_class =
{
    "ServiceEnquiry",
    JSCLASS_HAS_PRIVATE,
    JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,  JS_PropertyStub,
    JS_EnumerateStub, JS_ResolveStub,   JS_ConvertStub,   Finalize,
    JSCLASS_NO_OPTIONAL_MEMBERS
};


/**
 * Store a given private data pointer into a javascript object.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data pointer is to be set.
 * @param	p		New private data pointer.
 *
 * @return	JS_TRUE
 */
static JSBool StoreStructurePointer( JSContext *cx, JSObject *obj, SERVICE_REF *p )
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
static SERVICE_REF *GetStructurePointer( JSContext *cx, JSObject *obj )
{
	return ( (SERVICE_REF *)JS_GetPrivate( cx, obj ) );
}

/**
 * Create a new private data structure and associate it with the given script object.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data pointer is to be set.
 *
 * @return	Pointer to the SERVICE_REF structure created
 */
static SERVICE_REF *NewBlankStructure(JSContext *cx, JSObject *obj)
{
	JSBool rc = JS_FALSE;

	SERVICE_REF	*p = BROWSER_malloc(sizeof(SERVICE_REF));

	if (p != NULL)
	{
		rc = StoreStructurePointer(cx, obj, p);
		if (rc == JS_FALSE)
		{
			BROWSER_free((void*)p);
            p = NULL;
		}
	}
	return p;
}

/**
 * Destroy any private data structure associated with the given script object.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object.
 *
 * @return	Nothing.
 */
static void KillStructure(JSContext *cx, JSObject *obj)
{
	SERVICE_REF *p = GetStructurePointer(cx, obj);

	if (p != NULL)
	{
		BROWSER_free((void*)p);
	}
	StoreStructurePointer(cx, obj, NULL);
}

/**
 * Set up the private data for the given script object using an NDS Core service_reference
 * structure.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data is to be set.
 * @param	ref		Core service reference to store.
 *
 * @return	Nothing.
 */
static void SetupFromServiceRef(JSContext *cx, JSObject *obj, SERVICE_REF *ref)
{
	SERVICE_REF	*sr = GetStructurePointer(cx, obj);

    /* Create a new object structure if one does not already exist*/
    if (sr == NULL)
    {
        sr = NewBlankStructure(cx, obj);
    }

	if (sr != NULL)
	{
		/* Copy service reference information */
		*sr = *ref;
	}
}

/**
 * Set up the private data for the given script object using an NDS Core service type and
 * service offset index.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data is to be set.
 * @param	type	Core Service Type.
 * @param	index	Zero based offset into list of services of the given type to use to
 *					gain a service reference and configure this object.
 *
 * @return	Nothing.
 */
static void SetupFromTypeAndIndex(JSContext *cx, JSObject *obj, int type, int sevice_number_index)
{
	STATUS	status = ERROR;
	SERVICE_REF	ref;

	status = APIServiceRef((UBYTE)type, (USHORT)sevice_number_index, &ref);

	if (status == OK)
	{
		SetupFromServiceRef(cx, obj, &ref);
	}
    else
    {
        /* Destroy the service reference structure that is associated with this object */
        KillStructure(cx, obj);
    }
}

/**
 * Set up the private data for the given script object using a given pseudo channel number.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data is to be set.
 * @param	channel	Pseudo channel number to use.
 *
 * @return	Nothing.
 */
static void SetupFromChannel(JSContext *cx, JSObject *obj, int channel)
{
	STATUS	status = ERROR;
	SERVICE_REF	ref;

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
	LOCATOR service_locator = {0};
	status = ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(channel,
				SOURCE_TYPE_BROADCASTER, JS_FALSE, &service_locator);
	if (status == OK)
	{
		ref.service_id = service_locator.loc.srv_ref.service_id;
		ref.original_network_id= service_locator.loc.srv_ref.original_network_id;
		ref.transport_stream_id = service_locator.loc.srv_ref.transport_stream_id;
	}
#else
	status = APIPseudoChToServiceRef((USHORT)channel, &ref, BAT);
#endif

	if (status == OK)
	{
		SetupFromServiceRef(cx, obj, &ref);
	}
    else
    {
        /* Pseudo channel number must not exist so destroy the service reference
           structure that is associated with this object */
        KillStructure(cx, obj);
    }
}

/**
 * Set up the private data for the given script object using the current service.
 *
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data is to be set.
 *
 * @return	Nothing.
 */
static void SetupFromCurrent(JSContext *cx, JSObject *obj)
{
	STATUS	        status = ERROR;
	SERVICE_REF	    ref;
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
	LOCATOR current_loc = {0};
#else
	SERVICE_STATUS  sstatus;
	TAG             tempConn;
#endif

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
	status = ENGAPIStreamStateGetCurrentLiveLocator(&current_loc);
	if (status == OK)
	{
		ref.service_id = current_loc.loc.srv_ref.service_id;
		ref.original_network_id = current_loc.loc.srv_ref.original_network_id;
		ref.transport_stream_id = current_loc.loc.srv_ref.transport_stream_id;
	}
#else
	APPMGRGetCurrentXConnection (&tempConn);

	status = APPMGRServiceCurrentServiceStatus(&ref, &sstatus, tempConn);
#endif

	if (status == OK)
	{
		SetupFromServiceRef(cx, obj, &ref);
	}
    else
    {
        /* Destroy the service reference structure that is associated with this object */
        KillStructure(cx, obj);
    }
}

/**
 * Step forward or backward to next service in list
 *
 * @param	NextPrev	direction of step (NEXT/PREV)
 * @param	cx		Javascript context.
 * @param	obj		Script object whose private data is to be set.
 * @param	rval	Pointer to return value.
 *
 * @return	Nothing.
 */
static void GetServiceUpDown(UBYTE NextPrev, JSContext *cx, JSObject *obj, jsval *rval, BOOLEAN bMatchServiceType)
{
	STATUS status;
	UBYTE		originalType;
	USHORT		originalChannel;
	UBYTE		currentType;
	USHORT		currentChannel;
    UBYTE       loopCount = 0;
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
	LOCATOR		service_locator = {0};
#endif

	SERVICE_REF *p = GetStructurePointer(cx, obj);

    /* Initialise the return value to false */
    *rval = BOOLEAN_TO_JSVAL(JS_FALSE);

	if ((p!=NULL) && (APICommenceServiceEnquiry() == OK))
	{
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
		if (OK == (status = ENGAPIStreamStateGetCurrentLiveLocator(&service_locator)))
		{
			status = ENGAPIDvbSimGetServiceType(&service_locator, &originalType);
			status |= ENGAPIDvbSimGetPseudoChannelNumber(&service_locator, &originalChannel);
		}
#else
		APPMGREnquiryGetServiceType(p, &originalType );
		APPMGREnquiryServiceRefToPseudoCh(p, &originalChannel, BAT);
#endif
		currentChannel = originalChannel;

		if(NextPrev == NEXT)
		{
			currentChannel++;
			if (currentChannel > LAST_PSEUDO_CHANNEL) currentChannel = FIRST_PSEUDO_CHANNEL;
		}
		else		/* PREV */
		{
			currentChannel--;
			if (currentChannel < FIRST_PSEUDO_CHANNEL) currentChannel = LAST_PSEUDO_CHANNEL;
		}

        /* CQ14412 JS SI Enquiry cannot handle NextCh beyond 999
         * Extend LAST_PSEUDO_CHANNEL to 1999 (DBS use up to 1010)
         * loopCount: ensure we don't have some extreme pseudo channel that is outside
         * the LAST_PSEUDO_CHANNEL range resulting in an infinite loop.
         *
         * Case 1:
         * ch = 12345;
         * starts at 1, loop count = 0
         * gets to 1999, loop = 1
         *
         * Case 2:
         * ch = 100
         * starts at 101, loop = 0
         * gets to 1999, loop = 1, ch = 1
         * gets back round to 101 & exists.
         * want to keep LAST_PSEUDO_CHANNEL manageable to avoid hugh loops but big enough
         * to catch most cases.
         */
		while ((currentChannel != originalChannel) && (loopCount < 2))
		{
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
			status = ENGAPIDvbSimGetServiceLocatorFromPseudoChannelNumber(currentChannel,
				SOURCE_TYPE_BROADCASTER, JS_FALSE, &service_locator);
#else
			SERVICE_REF	ref;
			status = APIPseudoChToServiceRef(currentChannel, &ref, BAT);
#endif

			if (status == OK)
			{
                /* If bMatchServiceType then we are looking for the next service of
                 * the same Service Type, otherwise just get the next service in the bouquet */
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
				ENGAPIDvbSimGetServiceType(&service_locator, &currentType);
#else
				APPMGREnquiryGetServiceType(&ref, &currentType );
#endif
				if ((!bMatchServiceType) || (currentType == originalType))
				{
					/* found match */
					SetupFromChannel(cx, obj, (int)currentChannel);
					*rval = BOOLEAN_TO_JSVAL(JS_TRUE);
					break;
				}
			}

			if(NextPrev == NEXT)
			{
				currentChannel++;
				if (currentChannel > LAST_PSEUDO_CHANNEL)
                {
                    currentChannel = FIRST_PSEUDO_CHANNEL;
                    loopCount++;
                }
			}
			else	/* PREV */
			{
				currentChannel--;
				if (currentChannel < FIRST_PSEUDO_CHANNEL)
                {
                    currentChannel = LAST_PSEUDO_CHANNEL;
                    loopCount++;
                }
			}
		}

		APIFinishServiceEnquiry();
	}
}
#endif /*DIRECTV*/

/* Perform GB2312->Unicode->UTF8 conversion */
static jsval allocateJavaScriptStringFromGB2312(JSContext *cx, UBYTE *gb2312String)
{
    jsval   ret = JSVAL_NULL;
    STATUS  status;
    UBYTE   *tmpUnicodeBuff;
    UBYTE   *tmpUTF8Buff;
    USHORT  dvb_gb2312_len;
    USHORT  utf8_len;
    APPMGR_CONVERT_TEXT_BUFFER_FN conversionFunc = NULL;

    if (gb2312String != NULL)
    {
        /* Use the registered GB2312 -> UNICODE translation algorithm, if available */
        status = APPMGRGetTextConversionFn(CHARSET_GB2312, CHARSET_UNICODE, &conversionFunc);
        if ((status == OK) && (conversionFunc != NULL))
        {
            APIStrLen(gb2312String, &dvb_gb2312_len);
            /* For safety, assume the Unicode buffer will be twice as large as the GB2312
               buffer. For GB2312 strings that only contain ASCII (8 bit characters) this
               is a good assumption. However, for double byte GB2312 this can be a waste.
               The alternative would be to scan the GB string (...s...l...o...w...) */
            tmpUnicodeBuff = BROWSER_malloc((dvb_gb2312_len*2)+1);
            if (tmpUnicodeBuff != NULL)
            {
                /* Convert GB2312 -> Unicode */
                conversionFunc(gb2312String, dvb_gb2312_len, tmpUnicodeBuff);
                /* Calculate the length of the UTF8 buffer as Unicode length +
                   50%. Use 50% as 2 bytes of Unicode can at most occupy 3 bytes
                   of UTF8 */
                APIStrLen(tmpUnicodeBuff, &utf8_len);
                utf8_len += (utf8_len/2);
                tmpUTF8Buff = BROWSER_malloc(utf8_len);
                if (tmpUTF8Buff != NULL)
                {
                    /* Now convert Unicode->UTF8 */
                    ConvertUCS2ToUTF8(tmpUnicodeBuff, tmpUTF8Buff, utf8_len, FALSE/*RTL*/);
                    ret = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)tmpUTF8Buff ));
                    BROWSER_free(tmpUTF8Buff);
                }
                BROWSER_free(tmpUnicodeBuff);
            }
        }
    }
    return ret;
}

/*  Allocate a new JavaScript string object based on the supplied string
    params:
        cx  : IN : JavaScript context
        src : IN : Pointer to source data for string. May have a DVB prefix
    return new JavaScript string ID or JSVAL_NULL on error
*/

jsval allocateJavaScriptString(JSContext *cx, UBYTE *src)
{
    jsval ret;
    if (DVB_PREFIX(src[0])==0)
    {
        /* ANSI string with no DVB prefix */
        ret = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)src));
    }
    else  if (DVB_PREFIX(src[0])==CHARSET_GB2312)
    {
        ret = allocateJavaScriptStringFromGB2312(cx, src);
    }
    else
    {
        /* string with DVB prefix that is NOT GB2312, just strip the prefix byte */
        ret = STRING_TO_JSVAL(JS_NewStringCopyZ(cx, (char *)&src[1]));
    }
    return ret;
}

#ifndef DIRECTV
static JSBool JSGetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    SERVICE_REF serviceRef;
    SERVICE_STATUS serviceStatus;
    TAG     tempConn;
    UBYTE  temp_sienq_buffer_size = MAX_SIENQ_TEXT_LEN; /* Needs to be reset on each enquiry otherwise
                                                    * API takes this  as max, then reduces the value
                                                    * if not enough info, resulting in diminishing length !!
                                                    */
	STATUS status;

    /* Initialise the return value to NULL */
    *vp = JSVAL_NULL;

    if (JSVAL_IS_INT(id))
    {
		jsint	slot	=	JSVAL_TO_INT(id);

		switch(slot)
		{
		    case SPROP_NETWORKNAME:
			    status = APICommenceNetworkEnquiry();
			    if (status == OK)
			    {
				    status = APINetworkName(g_temp_sienq_buffer, temp_sienq_buffer_size);
				    if (status != OK)
                    {
					    strcpy((char*)g_temp_sienq_buffer, "Unknown");
				    }
				    APIFinishNetworkEnquiry();
			    }
                else
                {
    			    strcpy( (char*)g_temp_sienq_buffer, "#error" );
                }
                *vp = allocateJavaScriptString(cx, g_temp_sienq_buffer);
			    break;

            case SPROP_CURRENT_SERVICE_STATUS:

                *vp = INT_TO_JSVAL(-1);  /* default to ERROR */

                APPMGRGetCurrentXConnection (&tempConn);
                status = APPMGRServiceCurrentServiceStatus(&serviceRef, &serviceStatus, tempConn);
                if (status == OK)
                {
                    switch(serviceStatus)
                    {
                        case SS_SERVICE_RUNNING:
                            *vp = INT_TO_JSVAL(0);  /* OK */
                            break;
                        case SS_STARTUP:
                        case SS_AWAITING_SIGNAL_LOCK:
                        case SS_AWAITING_SERVICE_INFORMATION:
                            *vp = INT_TO_JSVAL(1);  /* WAITING */
                            break;
                        case SS_NO_SIGNAL_LOCK:
                        case SS_NO_SERVICE_SELECTED:
                        case SS_SERVICE_UNAVAILABLE:
                            /* Use default value of ERROR */
                            break;
                        default:
                            /* Use default value of ERROR */
                            break;
                    }
                }
                break;

		    case SPROP_SRVC_TYPE_NDS_ALL_TYPES:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_NDS_ALL_TYPES);
			    break;
		    case SPROP_SRVC_TYPE_DIGITAL_TV:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_DIGITAL_TV);
			    break;
		    case SPROP_SRVC_TYPE_DIGITAL_RADIO:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_DIGITAL_RADIO);
			    break;
		    case SPROP_SRVC_TYPE_TELETEXT:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_TELETEXT);
			    break;
		    case SPROP_SRVC_TYPE_NVOD_REFERENCE:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_NVOD_REFERENCE);
			    break;
		    case SPROP_SRVC_TYPE_NVOD_TIME_SHIFT:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_NVOD_TIME_SHIFT);
			    break;
		    case SPROP_SRVC_TYPE_MOSAIC:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_MOSAIC);
			    break;
		    case SPROP_SRVC_TYPE_PAL_CODED:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_PAL_CODED);
			    break;
		    case SPROP_SRVC_TYPE_SECAM_CODED:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_SECAM_CODED);
			    break;
		    case SPROP_SRVC_TYPE_D_D2_MAC_CODED:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_D_D2_MAC_CODED);
			    break;
		    case SPROP_SRVC_TYPE_FM_RADIO:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_FM_RADIO);
			    break;
		    case SPROP_SRVC_TYPE_NTSC_CODED:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_NTSC_CODED);
			    break;
		    case SPROP_SRVC_TYPE_DATA_BROADCAST:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_DATA_BROADCAST);
			    break;
		    case SPROP_SRVC_TYPE_PURE_INTERACTIVE:
			    *vp = INT_TO_JSVAL(SRVC_TYPE_PURE_INTERACTIVE);
			    break;
            case SPROP_CT_VIDEO:
			    *vp = INT_TO_JSVAL(CT_VIDEO);
                break;
            case SPROP_CT_AUDIO:
			    *vp = INT_TO_JSVAL(CT_AUDIO);
                break;
            case SPROP_CT_DATA:
			    *vp = INT_TO_JSVAL(CT_DATA);
                break;
            case SPROP_CT_SUBTITLES:
			    *vp = INT_TO_JSVAL(CT_SUBTITLES);
                break;
            case SPROP_CT_TELETEXT:
			    *vp = INT_TO_JSVAL(CT_TELETEXT);
                break;
            case SPROP_CT_DSMCC:
			    *vp = INT_TO_JSVAL(CT_DSMCC);
                break;
            case SPROP_IS_CURRENT_SERVICE_BLOCKED:
                {
                    BOOLEAN isBlocked;
                    STATUS service_status = APPMGRIsCurrentServiceBlocked(&isBlocked);

                    if (service_status == OK)
                    {
                        /* Return blocked status */
                        *vp = BOOLEAN_TO_JSVAL(isBlocked);
                    }
                }
                break;
			case SPROP_BOOKING_PREFER_AUTO_TUNE:
				*vp = INT_TO_JSVAL(APPMGR_BOOK_PREFER_AUTO_TUNE);
                break;
			case SPROP_BOOKING_PPV_EVENT:
				*vp = INT_TO_JSVAL(APPMGR_BOOK_PPV_EVENT);
                break;
			case SPROP_BOOKING_REJECT:
				*vp = INT_TO_JSVAL(APPMGR_BOOK_REJECT);
                break;
			case SPROP_BOOKING_ACCEPT_AND_AUTO_TUNE:
				*vp = INT_TO_JSVAL(APPMGR_BOOK_ACCEPT_AND_AUTO_TUNE);
                break;
			case SPROP_BOOKING_ACCEPT_NO_AUTO_TUNE:
				*vp = INT_TO_JSVAL(APPMGR_BOOK_ACCEPT_NO_AUTO_TUNE);
                break;
            default:
                break;
		}
	}

	return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :	JSSetStaticProperty
* Description   :	Called when the javascript interpreter sets a static property
*					of the iVG object, currently the only thing that can be set is
*					onBookingReminder
*
* Parameters    :
* Changes       :	f_onBookingReminderObject
*					f_onBookingReminderFrame
* Returns       :	JS_TRUE or JS_FALSE if there was a problem
*
*****************************************************************************/
static JSBool JSSetStaticProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    JSBool jsbRetVal = JS_FALSE;
    jsint slot;
	BOOLEAN enable;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch(slot)
        {
            case SPROP_ON_BOOKING_REMINDER:

                /* If the value we are setting is a JS function */
                if (JSVAL_IS_FUNCTION(g_JavascriptContext, *vp))
                {
                    /* Store a reference to this object and the current frame */
                    f_onBookingReminderObject = obj;
                    f_onBookingReminderFrame = GetCurrentJSFrame();
					enable = TRUE;
					/* Enable booking reminders */
					APPMGRInvokeOperation(APPMGR_CB_BOOK_ENABLEREMINDERS, (void*)&enable);
                }
                /* If we were called with 'undefined', unregister the handler */
                else if (JSVAL_IS_VOID(*vp))
                {
                    /* Reset all stored handler details */
                    f_onBookingReminderObject = NULL;
                    f_onBookingReminderFrame = NULL;

					/* Disable booking reminders */
					enable = FALSE;
            		APPMGRInvokeOperation(APPMGR_CB_BOOK_ENABLEREMINDERS, (void*)&enable);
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
* Function Name : JavaScriptHandleBookingReminder
* Description   : Called when a Booking Reminder marker event is received
* Parameters    : None
* Changes       :
* Returns       : OK        - event handled successfully
*                 ERROR		- event not handled
*
*****************************************************************************/
STATUS JavaScriptHandleBookingReminder(void)
{
    JSBool jsbSuccess;
    jsval handler;

	/* If we have an iVG object with the onStatusEvent handler defined */
    if (f_onBookingReminderObject != NULL)
    {
        /* Attempt to get its onBookingReminder property */
        jsbSuccess = JS_GetProperty(g_JavascriptContext, f_onBookingReminderObject,
									ON_BOOKING_REMINDER_NAME, &handler);

        if (jsbSuccess == JS_TRUE)
        {
            /* If this property is a JS function */
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
				APPMGR_CB_BOOK_SIGNALITVREMINDER_DATA reminder_data;
				jsval rc;
				jsval serviceEvent;
				jsval jsflags;
				JSObject *eventObj;
				jsval argv[2];

				if (APPMGRRetrieveBookingReminder(&reminder_data) == OK)
				{
				    /* Change our service ref and event in to a Service Event
				     * object that JS can use */

				    eventObj = CreateJSServiceEventObject(g_JavascriptContext,
													    reminder_data.service_ref,
													    &reminder_data.event);
				    if ( eventObj != NULL )
				    {
				        serviceEvent = OBJECT_TO_JSVAL( eventObj );

				        jsflags = INT_TO_JSVAL(reminder_data.flags);

				        argv[0] = serviceEvent;
				        argv[1] = jsflags;

				        jsbSuccess = CallJSFunctionValue(f_onBookingReminderFrame,
												        g_JavascriptContext,
												        f_onBookingReminderObject,
												        handler,
												        2,
												        argv,
												        &rc);

                        if (jsbSuccess == JS_TRUE)
                        {
                            return OK;
                        }
                    }
                }
            }
        }
    }
    return ERROR;
}

/*****************************************************************************
*
* Function Name : currentComponentStatus
* Description   : Return the status of the currently tuned component of
*                 the specified type.
*
* Parameters    : component type
* Changes       : -
*                 rval - 0=OK, 1=Waiting, -1=unspecified error
* Returns       : JS_TRUE
*
*****************************************************************************/
static JSBool currentComponentStatus( JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval )
{
    STATUS status;
    SERVICE_REF serviceRef;
    COMPONENT_TYPE componentType;
    COMPONENT_STATUS componentStatus;
    TAG xConnection;

    *rval = INT_TO_JSVAL(-1); /* default return value to ERROR */

	if (argc == 1)
	{
		if (JSVAL_IS_INT(argv[0]))
        {
            componentType = (COMPONENT_TYPE)JSVAL_TO_INT(argv[0]);  /* allow for any casting issues */

            APPMGRGetCurrentXConnection (&xConnection);
            status = APPMGRServiceCurrentComponentStatus (&serviceRef, componentType, &componentStatus, xConnection);

            if (status == OK)
            {
                *rval = ComponentStatusToJSVal(componentStatus);
            }
        }
    }

    return (JS_TRUE);
}

/*****************************************************************************
*
* Function Name : EnableComponent
* Description   : Native implementation of the enableComponent method.
*
* Parameters    : enableComponent(componentId, bEnable)
*                 componentType - Component to enable/disable e.g. CT_AUDIO
*                 bEnable       - Enable flag. Set to true to enable or false
*                                 to disable.
* Changes       :
* Returns       : JS_TRUE always
*
*****************************************************************************/
static JSBool EnableComponent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    COMPONENT_TYPE componentType;
    BOOLEAN bEnable;
    TAG xConnection;

    if (argc == 2)
    {
        if (JSVAL_IS_INT(argv[0]) && JSVAL_IS_BOOLEAN(argv[1]))
        {
            componentType = (COMPONENT_TYPE)JSVAL_TO_INT(argv[0]);
            bEnable = (BOOLEAN)JSVAL_TO_BOOLEAN(argv[1]);

            /* Do not allow the video or DSMCC components to be disabled */
            if ((componentType != CT_VIDEO) && (componentType != CT_DSMCC))
            {
                APPMGRGetCurrentXConnection(&xConnection);
                APPMGRServiceEnableComponent(componentType, bEnable, xConnection);
            }
        }
    }

    return JS_TRUE;
}

/*****************************************************************************
*
* Function Name : ComponentStatusToJSVal
* Description   : map Core COMPONENT_STATUS values to user friendly returns for
*                 JS enquiry.
*                 Used by currentComponentStatus and onComponentStatus
*
* Parameters    : COMPONENT_TYPE
* Changes       : -
* Returns       : rval - 0=OK, 1=Waiting, -1=unspecified error
*
*****************************************************************************/

static jsval ComponentStatusToJSVal(COMPONENT_STATUS componentStatus)
{
    jsval rval;

    switch(componentStatus)
    {
    case CS_RUNNING:
        rval = INT_TO_JSVAL(0); /* OK */
        break;
    case CS_AWAITING_CW_VALID:
    case CS_WAITING_RUNNING:
        rval = INT_TO_JSVAL(1); /* Waiting */
        break;
    case CS_NOT_RUNNING:
    case CS_RUNNING_TIMEOUT:
        rval = INT_TO_JSVAL(-1); /* Error */
        break;
    default:
        rval = INT_TO_JSVAL(-1); /* Error */
        break;
    }
    return(rval);
}

/**
 * Routine to query an instance specific property.
 *
 * @param	cx		Javascript context pointer.
 * @param	obj		Javascript object.
 * @param	id		Idenfifier of the property to query.
 * @param	vp		Pointer to return result.
 *
 * @return	JS_TRUE always
 */
static JSBool JSGetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    UBYTE  temp_sienq_buffer_size = MAX_SIENQ_TEXT_LEN;

	STATUS status;
	SERVICE_REF *p = GetStructurePointer( cx, obj );

    /* Initialise the return value to NULL */
    *vp = JSVAL_NULL;

    if ((p != NULL) && JSVAL_IS_INT(id))
    {
		jsint	slot = JSVAL_TO_INT( id );

		switch( slot )
		{
		    case IPROP_NAME:

				status = APPMGREnquiryGetServiceName(p, g_temp_sienq_buffer, temp_sienq_buffer_size );
                if (status!=OK)
                {
        		    strcpy( (char*)g_temp_sienq_buffer,"#error");
                }

                *vp = allocateJavaScriptString(cx, g_temp_sienq_buffer);
			    break;

		    case IPROP_PROVIDER:
			    status = APPMGREnquiryGetServiceProvider(p, g_temp_sienq_buffer, temp_sienq_buffer_size );
                if (status!=OK)
                {
        		    strcpy( (char*)g_temp_sienq_buffer,"#error");
                }

                *vp = allocateJavaScriptString(cx, g_temp_sienq_buffer);
			    break;

		    case IPROP_SERVICETYPE:
			    {
				    UBYTE serviceType=0;
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
					LOCATOR service_locator = {0};
					ENGAPIAppbaseGetLocatorFromServiceReference(p, &service_locator);
					status = ENGAPIDvbSimGetServiceType(&service_locator, &serviceType);
#else
				    status = APPMGREnquiryGetServiceType(p, &serviceType );
#endif
				    if ( status == OK )
				    {
                        *vp = INT_TO_JSVAL( (int)serviceType );
				    }
			    }
			    break;

		    case IPROP_EITPFFLAG:
		    case IPROP_EITSCFLAG:
		    case IPROP_FREECAMODE:
			    {
				    SERV_INFO	serviceInfo;
				    status = APPMGREnquiryGetServiceInfo( p, &serviceInfo );
				    if ( status == OK)
				    {
					    switch( slot )
					    {
					    case IPROP_EITPFFLAG:
						    *vp = INT_TO_JSVAL( serviceInfo.eitpf_flag );
						    break;
					    case IPROP_EITSCFLAG:
						    *vp = INT_TO_JSVAL( serviceInfo.eitsc_flag );
						    break;
					    case IPROP_FREECAMODE:
						    *vp = INT_TO_JSVAL( serviceInfo.free_ca_mode );
						    break;
					    }
				    }
			    }
			    break;

		    case IPROP_URL:
			    sprintf( (char *)g_temp_sienq_buffer, "dvb://%X.%X.%X",
											    p->original_network_id,
											    p->transport_stream_id,
											    p->service_id );
                *vp = allocateJavaScriptString(cx, g_temp_sienq_buffer);
			    break;

		    case IPROP_PSEUDOCHANNEL:
			    {
					USHORT pseudoCh;
#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
					LOCATOR service_locator = {0};

					if (OK == (status = ENGAPIStreamStateGetCurrentLiveLocator(&service_locator)))
					{
						status = ENGAPIDvbSimGetPseudoChannelNumber(&service_locator, &pseudoCh);
					}
#else
					    status = APPMGREnquiryServiceRefToPseudoCh(p, &pseudoCh, BAT );
					    if ( status != OK )
					    {
						    status = APPMGREnquiryServiceRefToPseudoCh(p, &pseudoCh, NIT );
					    }
#endif
				    if ( status == OK )
				    {
				        *vp = INT_TO_JSVAL( (int)pseudoCh );
                    }
				    break;
			    }

            default:
                break;
		}
	}
	return JS_TRUE;
}


static JSBool setFromFirstOfType(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	if (argc == 1)
	{
		if (JSVAL_IS_INT(argv[0]))
		{
			SetupFromTypeAndIndex(cx, obj, JSVAL_TO_INT(argv[0]), 0);
		}
	}
	return JS_TRUE;
}

static JSBool setFromPseudoChannelNumber(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	if (argc == 1)
	{
		if (JSVAL_IS_INT(argv[0]))
		{
			SetupFromChannel(cx, obj, JSVAL_TO_INT(argv[0]));
		}
	}
	return JS_TRUE;
}

static JSBool setFromCurrent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	if (argc == 0)
	{
		SetupFromCurrent(cx, obj);
	}
	return JS_TRUE;
}

static JSBool setFromLastEPGService( JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval )
{
	STATUS status = ERROR;
	SERVICE_REF ref;

	if (argc == 0)
    {
        status = APPMGREnquireLastEPGServiceViewed(&ref);

	    if (status == OK)
	    {
		    SetupFromServiceRef(cx, obj, &ref);
	    }
    }
    return JS_TRUE;
}

static JSBool next(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	GetServiceUpDown(NEXT, cx, obj, rval, TRUE);

	return JS_TRUE;
}

static JSBool previous(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	GetServiceUpDown(PREV, cx, obj, rval, TRUE);

	return JS_TRUE;
}

static JSBool nextInBouquet(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	GetServiceUpDown(NEXT, cx, obj, rval, FALSE);

	return JS_TRUE;
}

static JSBool prevInBouquet(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	GetServiceUpDown(PREV, cx, obj, rval, FALSE);

	return JS_TRUE;
}

static JSBool getEventInformation(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	STATUS			status = ERROR;
	JSObject		*eventObj = NULL;
	GENRE_SCH_GRID_EVENT    grid_event;
	SERVICE_REF     *pServiceRef = GetStructurePointer(cx, obj);
    NDS_TIME        nds_date_time;

	UBYTE	pf = JSVAL_TO_BOOLEAN(argv[0]) ? 1 : 0;

    /* Initialise the return value to NULL */
    *rval = JSVAL_NULL;

    if (pServiceRef!=NULL)
    {
        if (argc == 2)
        {
            /* Get the start time of the event from the object */
            JSObject *jsDate_object = JSVAL_TO_OBJECT(argv[1]);

            if (jsDate_object)
            {
                status = ConvertJSDateToNDSTime( cx, jsDate_object, &nds_date_time);
            }
        }
        else if ( argc == 1 )
	    {
		    status = APIGetUtcNdsCurrentTime(&nds_date_time);
        }

        if (status == OK)
	    {
		    grid_event.event_start_day  = nds_date_time.mjd;
		    grid_event.event_start_time = nds_date_time.mutc;
		    grid_event.event_name = g_temp_sienq_buffer;
		    grid_event.event_id = 0;

		    /* SK: Abstracted through app manager to cope with api3/4 differences
             * status = APIGenreSchGridEvent(*pServiceRef, pf, MAX_EVENT_NAME_LEN, &grid_event);
             */
            status = APPMGRGenreSchEventEnq(pServiceRef, pf, APPMGR_MAX_EVENT_NAME_LEN, &grid_event);

#ifdef OUTPUT_DEBUG_INFO
            DEBUG_OutputDebugString( "grid_event day=%d time=%d '%s'\n",
                             			    grid_event.event_start_day,
                                            grid_event.event_start_time,
			                                grid_event.event_name);
            DEBUG_OutputDebugString( "APPMGRGenreSchEventEnq()=%s\n",status==OK?"OK":"ERROR");
#endif
	    }

	    if ( status == OK )
	    {
		    eventObj = CreateJSServiceEventObject( cx, *pServiceRef, &grid_event );
		    if ( eventObj != NULL )
		    {
			    *rval = OBJECT_TO_JSVAL( eventObj );
		    }
	    }
    }
	return JS_TRUE;
}

/*****************************************************************************
*
* Function Name :   ConvertJSDateToNDSTime
* Description   :   Converts the Javascript DATE class into NDS format (MJD and UTC)
*
* Parameters    :
* Changes       :
* Returns       :
*
*****************************************************************************/
#define SECS_PER_DAY    (86400L)
#define MJD_1_JAN_1970  (0x9E8B)

static STATUS ConvertJSDateToNDSTime( JSContext *cx, JSObject *date_obj, NDS_TIME *nds_time)
{
    ULONG secs_since_1970;

    secs_since_1970 = (ULONG)(js_DateGetMsecSinceEpoch(cx, date_obj)/1000);

    nds_time->mjd = (USHORT)((secs_since_1970 / SECS_PER_DAY) + MJD_1_JAN_1970);
    nds_time->mutc = secs_since_1970 % SECS_PER_DAY;

    return OK;
}

static JSBool JSSetInstanceProperty(JSContext *cx, JSObject *obj, jsval id, jsval *vp)
{
    jsint slot;

    if (JSVAL_IS_INT(id))
    {
        slot = JSVAL_TO_INT(id);

        switch(slot)
        {
            case IPROP_ONCOMPSTATUSEVENT:

                /* If the value we are setting is a JS function */
                if (JSVAL_IS_FUNCTION(g_JavascriptContext, *vp))
                {
                    /* Store a reference to this object and the current frame */
                    f_onCompStatusObject = obj;
                    f_onCompStatusFrame = GetCurrentFrame();
                }
                /* Otherwise if this object matches the active handler object */
                else if (f_onCompStatusObject == obj)
                {
                    /* Reset all stored handler details */
                    f_onCompStatusObject = NULL;
                    f_onCompStatusFrame = NULL;
                }
                break;

            default:
                break;
        }
    }
    return JS_TRUE;
}


/*****************************************************************************
*
* Function Name : JavaScriptHandleCurrentComponentStatus
* Description   : Called by the application to handle an EV_COMPONENT_STATUS event
*                 Allows JS app to identify a status change in the current tuned components
* Parameters    : Passes component_type, component_status to JS handler
* Changes       : None
* Returns       : STATUS_DEFER_DEFAULT
*
*****************************************************************************/
STATUS JavaScriptHandleCurrentComponentStatus(void *payload)
{
    JSBool jsbSuccess;
    jsval handler;
    jsval argv[2];
    jsval retVal;
    PL_COMPONENT_STATUS *pl;

    /* If we have a serviceEnquiry object with the onComponentStatusEvent handler defined */
    if (f_onCompStatusObject != NULL)
    {
        /* Attempt to get its onStatusEvent property */
        jsbSuccess = JS_GetProperty(g_JavascriptContext, f_onCompStatusObject,
            ONCOMPSTATUS_PROP_NAME, &handler);

        if (jsbSuccess == JS_TRUE)
        {
            /* If this property is a JS function */
            if (JSVAL_IS_FUNCTION(g_JavascriptContext, handler))
            {
                pl = (PL_COMPONENT_STATUS *)payload;

                /* Setup the request handle argument */
                argv[0] = INT_TO_JSVAL(pl->component);
                argv[1] = ComponentStatusToJSVal(pl->status);

                jsbSuccess = CallJSFunctionValue(f_onCompStatusFrame,
                                                 g_JavascriptContext,
                                                 f_onCompStatusObject,
                                                 handler, 2, argv, &retVal);

            }
        }
    }
    return STATUS_DEFER_DEFAULT; /* Always cascade the event to the EPG */
}

/**
 * Set up the private data for the given ServiceEnquiry object from a ServiceEvent.
 *
 * @param	event	The event to setup the service from.
 *
 * @return	TRUE if set up successfully, FALSE otherwise.
 */
static JSBool setFromServiceEvent(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
	JSObject*	srvcEvent;
	jsval		pServiceRef;
	JSBool		jsbSuccess = JS_FALSE;

	if ((argc == 1) && (JSVAL_IS_OBJECT(argv[0])))
	{
		srvcEvent = JSVAL_TO_OBJECT(argv[0]);

		jsbSuccess = JS_GetProperty(g_JavascriptContext, srvcEvent,
									SERVICE_REF_NAME, &pServiceRef);

		if (jsbSuccess == JS_TRUE)
        {
            SetupFromServiceRef(cx, obj, (SERVICE_REF*)pServiceRef);
        }
	}
	return jsbSuccess;
}

/* ***************************************************************************

  C o n s t r u c t o r   /   F i n a l i z e r

*************************************************************************** */

static JSBool ServiceEnquiry(JSContext *cx, JSObject *obj, uintN argc, jsval *argv, jsval *rval)
{
    /* Single item constructor, parameter is pseudochannel number */
	if (JS_InstanceOf(cx, obj, &f_sienq_class, argv) && (argc <= 1))
	{
            if ((argc == 1) && JSVAL_IS_INT(argv[0]))
            {
                SetupFromChannel(cx, obj, JSVAL_TO_INT(argv[0]));
            }
            /* No arguments */
            else
            {
                SetupFromCurrent(cx, obj);
            }

        JS_DefineProperties( cx, obj, f_sienq_instance_properties );
	}
	return JS_TRUE;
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
static void Finalize(JSContext *cx, JSObject *obj)
{
	KillStructure(cx, obj);

    /* Reset any component status event handler details if this object is
     * the active handler object
     */
    if (obj == f_onCompStatusObject)
    {
        f_onCompStatusObject = NULL;
        f_onCompStatusFrame = NULL;
    }
}

/****************************************************************************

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

JSObject *InitJSServiceEnquiryClass( JSContext *cx, JSObject *obj )
{
	f_jsobjectServiceEventPrototype = JS_InitClass(cx,
												obj,
												NULL,
												&f_sienq_class,
												ServiceEnquiry,                 /* Constructor */
												1,                              /* MAXARGS */
												f_sienq_instance_properties,    /* Properties */
												f_sienq_instance_methods,       /* Methods */
												f_sienq_static_properties,      /* Static Properies */
												f_sienq_static_methods);        /* Static Methods */

	return f_jsobjectServiceEventPrototype;
}


/*****************************************************************************
*
* Function Name : BrowserBooking_HandleBookingReminderSignal
* Description   : This is the registered callback for APPMGR_CB_BOOK_SIGNALITVREMINDER
*                 Calls the app manager reminder handler, which stores the
*                 reminder. Then sets a marker event which we'll get later
*                 to allow us to retrieve the stored event and deal with it.
*
* Parameters    : standard callback parameters
*
* Returns       : status
*
*****************************************************************************/
STATUS BrowserBooking_HandleBookingReminderSignal(ULONG interface_identifier, void *params)
{
    STATUS status;

    status = APPMGRHandleBookingReminderSignal(interface_identifier, params);
    if (status == OK)
    {
        status = APISetMarkerEvent(MARKER_BOOKING_REMINDER);
    }

    return status;
}
/* ***************************************************************************

  E N D   O F   S O U R C E

*************************************************************************** */

#endif /*DIRECTV*/
