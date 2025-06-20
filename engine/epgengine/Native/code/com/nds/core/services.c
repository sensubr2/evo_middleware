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
*  Project Name        :  Karakatoa
*  Task/Module Name    :  VM native methods
*  File Name           :  services.c
*  Author              :  James Wilson
*  Originated          :
*
*  Description         :  Implementation of com.nds.core.ServiceSelection native methods
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.13  $$Author:   kings  $$Date:   Sep 11 2003 16:51:42  $
*
******************************************************************************/
#include "natdata.h"

#ifndef FEATURE_STANDARD_JNI
#include "vm_defs.h"
#include "mchai.h"
#endif

#include "type.h"
#if API >= 40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "device.h"
#include "apigui.h"
#include "apisvm.h"
#include "apisienq.h"
#include "appmgr.h"

#include "com_nds.h"
#include "nds_comm.h"

#include "apiofs.h"
#include "api_cmm.h"
#include "appams.h"
#include "nat.h"
#include "applog.h"
static NatEnv *gEnv = NULL;

#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_SERVICE_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

#define		DISPATCH_NOSERVICE		(0)
#define		DISPATCH_NODSMCC		(1)
#define		DISPATCH_WITHDSMCC		(2)
#define		DISPATCH_DSMCCTIMEOUT	(3)

static BOOLEAN	f_lastEventHandlerResult	=	FALSE;
static ULONG	f_startPageDelay	=	1;
static ULONG	f_waitForStartPage	=	0;
static jobject	f_callbackObj			=	0;
static NAT_METHOD f_callbackMeth		=	NULLVAL;
static UBYTE	*f_lastStartURL = NULL;

/* Called by platform code on shutdown */
void com_nds_core_services_shutdown( void )
{
	EPGE_ENTRY_DBG(("services_shutdown"));
	if ( f_lastStartURL != NULL )
	{
		PDfree( f_lastStartURL );
		f_lastStartURL = NULL;
	}
      f_callbackMeth = NULLVAL;  /* CQ19285 clear the callback method */
	gEnv = NULL;

	EPGE_EXIT_DBG(("services_shutdown"));
}

/* iApp is calling tune while exiting so need to clear the timers before EPG launch */
void com_nds_core_services_complete_shutdown( void )
{
    f_startPageDelay    =   1;
    f_waitForStartPage  =   0;

    EPGE_DBG(("com_nds_core_services_complete_shutdown"));
}

static
BOOLEAN dispatch( int n )
{

	f_lastEventHandlerResult	=	FALSE;

	EPGE_ENTRY_DBG(("Services_dispatch"));

	if ( f_callbackMeth != NULLVAL )
	{
		CALL_VOID_METHOD_NPARAMS(gEnv,f_callbackMeth,
	               f_callbackObj,
	               0,   /* refs mask */
                   1,   /* num params */
	               n );
	}

	EPGE_EXIT_DBG(("Services_dispatch"));
	return f_lastEventHandlerResult;
}

STATUS SecondTicker( ULONG event, void *payload )
{
	EPGE_ENTRY_DBG(("SecondTicker"));
	if ( f_waitForStartPage != 0 )
	{
		f_waitForStartPage--;
		if ( f_waitForStartPage == 0 )
		{
			dispatch(DISPATCH_DSMCCTIMEOUT);
		}
	}

	EPGE_EXIT_DBG(("SecondTicker"));

	return STATUS_DEFER_DEFAULT;
}

STATUS StartTriggerHandler(ULONG event, void *payload)
{
	PL_OFS_START_URL_TRIGGER *pPayload = ( PL_OFS_START_URL_TRIGGER * )payload;
       BOOLEAN appTransitionLoggingEnabled;
       BOOLEAN nullURL = FALSE;
	STATUS rc = STATUS_DEFER_DEFAULT, status = NOT_OK;

	EPGE_ENTRY_DBG(("StartTriggerHandler"));

    APPAMS_IsTransitionLoggingEnabled(&appTransitionLoggingEnabled);

    EPGE_DBG(("StartTriggerHandler -> New start trigger is received"));

    if(appTransitionLoggingEnabled)
    {
        /* Signal that a new start trigger has been received */
        EPGE_DBG(("StartTriggerHandler -> Signal APPAMS that start trigger is received"));
        APPAMS_SignalStartTrigger(TRUE);
    }
    if ( f_lastStartURL != NULL )
    {
        PDfree( f_lastStartURL );
        f_lastStartURL = NULL;
    }

    if ( pPayload != NULL )
    {
        nullURL  = FALSE;
        f_lastStartURL = PDalloc(pPayload->payload_len);
        if ( f_lastStartURL != NULL )
        {
            EPGE_DBG(("StartTriggerHandler -> calling APIOfsReadStartUrlTriggerPayload"));

            #ifdef MHDK_STBS
                status = APPMGRGetiAppURL(pPayload->tag, f_lastStartURL, pPayload->payload_len);
            #else
                status =  APIOfsReadStartUrlTriggerPayload(pPayload->tag, f_lastStartURL, pPayload->payload_len);
            #endif


            if ( status != OK)
            {
                nullURL = TRUE;
                PDfree( f_lastStartURL );
                f_lastStartURL = NULL;
            }
        }
    }

    f_waitForStartPage = 0;
    if(nullURL == FALSE)
    {
    if ( dispatch(DISPATCH_WITHDSMCC) == TRUE )
    {
        rc = OK;
    }
    }
    else
    {
        rc = OK; /*Consume the triger*/
    }

	EPGE_DBG(("StartTriggerHandler -> status = %d", rc));
	EPGE_EXIT_DBG(("StartTriggerHandler"));

	return rc;
}

STATUS ServiceStatusHandler(ULONG event, void *payload)
{
	COMPONENT_STATUS    component_status;
	STATUS              rc = STATUS_DEFER_DEFAULT;
	TAG                 tempConn;
	APPMGR_SERVICE_STATUS *pl = (APPMGR_SERVICE_STATUS *)payload;

	EPGE_ENTRY_DBG(("ServiceStatusHandler"));

    EPGE_DBG(("ServiceStatusHandler -> service status = %d", pl->status));

	switch( pl->status )
	{
	case SS_SERVICE_UNAVAILABLE:
		if ( dispatch(DISPATCH_NOSERVICE) == TRUE )
		{
			rc = OK;
		}
		break;
	case SS_SERVICE_RUNNING:

        APPMGRGetCurrentXConnection (&tempConn);

        EPGE_DBG(("ServiceStatusHandler -> calling APPMGRServiceCurrentComponentStatus"));

		if ( APPMGRServiceCurrentComponentStatus(&(pl->serviceRef),
                                                 CT_DSMCC,
                                                 &component_status,
                                                 tempConn) == OK )
		{
            EPGE_DBG(("ServiceStatusHandler -> component status = %d", component_status));
			switch( component_status )
			{
			case CS_AWAITING_CW_VALID:
			case CS_WAITING_RUNNING:
			case CS_RUNNING_TIMEOUT:
			case CS_RUNNING:
				/* Begin waiting for start page trigger */
				f_waitForStartPage	=	f_startPageDelay;
				break;

			/* Assume these codes mean I don't have a valid DSMCC */

			case CS_NOT_RUNNING:
			default:
				if ( dispatch(DISPATCH_NODSMCC) == TRUE )
				{
					rc = OK;
				}
				break;
			}
		} else {
			/* Failed to get DSMCC status - assume we don't have any! */
			if ( dispatch(DISPATCH_NODSMCC) == TRUE )
			{
				rc = OK;
			}
		}
		break;
	case SS_STARTUP:
	case SS_AWAITING_SIGNAL_LOCK:
	case SS_NO_SIGNAL_LOCK:
	case SS_NO_SERVICE_SELECTED:
	case SS_AWAITING_SERVICE_INFORMATION:
	default:
		break;
	}

	EPGE_DBG(("ServiceStatusHandler -> status = %d", rc));

	EPGE_EXIT_DBG(("ServiceStatusHandler"));
	return rc;
}

NATEXPORT void NATCALL Java_com_nds_core_ServiceSelection_getCurrentService( NatEnv *env , jclass thisClass, jobject jnetwork, jobject jtransport, jobject jservice )
{
	SERVICE_STATUS	status;
	SERVICE_REF		ref;
       TAG             tempConn;

	NAT_INT_OBJREF network ,transport,service;

	gEnv=env;
	network = (NAT_INT_OBJREF)NAT_GET_OBJREF( env,jnetwork );
	transport = (NAT_INT_OBJREF)NAT_GET_OBJREF( env,jtransport);
	service = (NAT_INT_OBJREF)NAT_GET_OBJREF( env,jservice );
	EPGE_ENTRY_DBG(("ServiceSelection_getCurrentService"));

      APPMGRGetCurrentXConnection (&tempConn);
	APPMGRServiceCurrentServiceStatus( &ref, &status, tempConn );
	NAT_SET_INT(env, service, value, (jint)ref.service_id);
	NAT_SET_INT(env, transport, value, (jint)ref.transport_stream_id);
	NAT_SET_INT(env, network, value, (jint)ref.original_network_id);

	EPGE_DBG(("ServiceSelection_getCurrentService -> Service id = 0x%x, transport id = 0x%x, network id = 0x%x",
				ref.service_id, ref.transport_stream_id, ref.original_network_id));
	EPGE_EXIT_DBG(("ServiceSelection_getCurrentService"));
}


/* SK 240303:
 * This function is now redundant but is required for earlier classes.zip.
 * It has been replaced by tuneToDVBURL() below which calls the common APPMGR routine .
 */
NATEXPORT jboolean NATCALL Java_com_nds_core_ServiceSelection_tuneToService(NatEnv *env , jclass thisClass, jint jnetwork, jint jtransport, jint jservice, jint timeout, jboolean track_last_tuned_service )
{
	jboolean rc		=	(jboolean)NAT_FALSE;
	SERVICE_STATUS	status;
	SERVICE_REF		ref;
       TAG     tempConn;
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	BOOLEAN track_last_service = FALSE;
#endif

	EPGE_ENTRY_DBG(("ServiceSelection_tuneToService"));
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	if ( track_last_tuned_service == (jboolean)NAT_FALSE)
	{
		track_last_service = FALSE;
	} else {
		track_last_service = TRUE;
	}
#endif

	if ( timeout < 1 )
	{
		f_startPageDelay = 1;
	} else {
		f_startPageDelay = (ULONG)timeout;
	}

	APPMGRGetCurrentXConnection (&tempConn);

    EPGE_DBG(("ServiceSelection_tuneToService -> calling APPMGRServiceCurrentServiceStatus"));

	if ( APPMGRServiceCurrentServiceStatus( &ref, &status, tempConn ) == OK )
	{
		if ( ( (jint)(ref.original_network_id) != jnetwork ) ||
			 ( (jint)(ref.service_id) != jservice ) ||
			 ( (jint)(ref.transport_stream_id) != jtransport ) )
		{
			if ( jtransport != 0 )
	        {
	            ref.transport_stream_id = (USHORT)jtransport;
	        }
			ref.original_network_id = (USHORT)jnetwork;
			ref.service_id = (USHORT)jservice;
#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
			if ( APPMGRServiceSelectService(&ref, tempConn, track_last_service, TRUE) == OK )
			{
				rc = (jboolean)1;
			}
#else
			if ( APPMGRServiceSelectService(&ref, tempConn) == OK )
			{
				rc = (jboolean)1;
			}
#endif
		}
	}
	else
	{
	    /* CQ#143486 */
	    if ( jtransport != 0 )
	    {
	        ref.transport_stream_id = (USHORT)jtransport;
	    }
	    ref.original_network_id = (USHORT)jnetwork;
	    ref.service_id = (USHORT)jservice;
#if defined (FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION) && ! defined (WIN32)
	    if ( APPMGRServiceSelectService(&ref, tempConn, track_last_tuned_service, TRUE) == OK )
	    {
	        rc = (jboolean)1;
	    }
#else
	    if ( APPMGRServiceSelectService(&ref, tempConn) == OK )
	    {
	        rc = (jboolean)1;
	    }
#endif
	}
    EPGE_DBG(("ServiceSelection_tuneToService -> Service id = 0x%x, transport id = 0x%x, network id = 0x%x", ref.service_id, ref.transport_stream_id, ref.original_network_id));
	EPGE_DBG(("ServiceSelection_tuneToService -> status = %d", rc));

	EPGE_EXIT_DBG(("ServiceSelection_tuneToService"));
	return rc;
}


NATEXPORT jboolean NATCALL Java_com_nds_core_ServiceSelection_tuneToDVBURL(NatEnv *env , jclass thisClass, jbyteArray jURL, jint timeout, jboolean track_last_tuned_service, jint mount_carousel)
{
	jboolean rc		=	(jboolean)NAT_FALSE;
	jsize url_length;
	UBYTE* jtemp_url = NULL;
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	BOOLEAN rememberLastService = FALSE;
#endif
	EPGE_ENTRY_DBG(("ServiceSelection_tuneToDVBURL"));
#ifdef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
	if ( track_last_tuned_service == (jboolean)NAT_FALSE )
	{
		rememberLastService = FALSE;
	} else {
		rememberLastService = TRUE;
	}
#endif
	if (jURL != 0)
	{
		url_length=NAT_GET_ARRAY_LEN(env,jURL);
		if (url_length > MAX_STRING_BUFFER_SIZE)
		{
			url_length = MAX_STRING_BUFFER_SIZE;
		}
		jtemp_url = (UBYTE*)NAT_GET_BYTEARRAY_ELEMENTS(env, jURL);

		if(jtemp_url != NULL)
		{
			memcpy(tempStringBuffer, jtemp_url, url_length );
		tempStringBuffer[url_length] = '\0';

		if ( timeout < 1 )
		{
			f_startPageDelay = 1;
		} else {
			f_startPageDelay = (ULONG)timeout;
		}

        EPGE_DBG(("ServiceSelection_tuneToDVBURL -> start page delay = %d, url = 0x%x", f_startPageDelay, tempStringBuffer));

        EPGE_DBG(("ServiceSelection_tuneToDVBURL -> calling APPMGRHandleDVBURL"));

#ifndef FEATURE_INTERACTIVES_SUPPORTED_FOR_FUSION
		if (APPMGRHandleDVBURL(tempStringBuffer) == APPMGR_ERROR_NONE)
		{
			rc = (jboolean)1;
		}
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jURL, jtemp_url);
		}
		else
		{
			EPGE_DBG(("ServiceSelection_tuneToDVBURL -> jtemp_url is NULL"));
		}
#else
		if (APPMGRHandleDVBURL(tempStringBuffer, rememberLastService, mount_carousel) == APPMGR_ERROR_NONE)
		{
			rc = (jboolean)1;
		}
			NAT_RELEASE_BYTEARRAY_ELEMENTS(env, jURL, jtemp_url);
		}
		else
		{
			EPGE_DBG(("ServiceSelection_tuneToDVBURL -> jtemp_url is NULL"));
		}
#endif
	}

	EPGE_DBG(("ServiceSelection_tuneToDVBURL -> status = %d", rc));
	EPGE_EXIT_DBG(("ServiceSelection_tuneToDVBURL"));

	return(rc);
}

NATEXPORT void NATCALL Java_com_nds_core_ServiceSelection_setCallback( NatEnv *env , jclass thisClass, jobject callbackObject )
{
	NAT_CLASSREF clsp = NULLVAL;
	int meth_index = 0;

	EPGE_ENTRY_DBG(("ServiceSelection_setCallback"));

	if (callbackObject == 0)
	{
		f_callbackObj = 0;
		f_callbackMeth = NULLVAL;
	}
	else
	{
		clsp = NAT_GET_OBJCLASSREF(env,callbackObject);
		if(clsp != NULLVAL)
		{
			f_callbackObj	  =	callbackObject;
			gEnv = env;
		#ifndef FEATURE_STANDARD_JNI
			meth_index = clsp->first_method_index;
		#endif
			f_callbackMeth = NAT_GET_METHOD(env, clsp,meth_index, "serviceSelectEvent", "(I)V");
		}
		else
		{
			EPGE_DBG(("Java_com_nds_core_ServiceSelection_setCallback: Failed to set the call back"));
		}
	}

	EPGE_EXIT_DBG(("ServiceSelection_setCallback"));
}

NATEXPORT jint NATCALL Java_com_nds_core_ServiceSelection_getStartURL( NatEnv *env , jclass thisCLass, jbyteArray returnArray )
{
	jint	rc	=	-1;
	USHORT	length;

	EPGE_ENTRY_DBG(("ServiceSelection_getStartURL"));

	if ( f_lastStartURL != NULL )
	{
		if ( APIStrLen( f_lastStartURL, &length ) == OK )
		{
			if ( returnArray == (jbyteArray)0 )
			{
				rc = (jint)length;
			} else {
				jbyte *a = NAT_GET_BYTEARRAY_ELEMENTS(env, returnArray);
				jsize len=NAT_GET_ARRAY_LEN(env,returnArray);
				if(a != NULL)
				{
				if ( length <= len )
				{
					if ( APIStrCpy((UBYTE*)a, f_lastStartURL) == OK )
					{
						rc = (jint)length;
					}
				}
					NAT_RELEASE_BYTEARRAY_ELEMENTS(env, returnArray, a);
			}
				else
				{
					EPGE_DBG(("ServiceSelection_getStartURL -> a is NULL"));
				}
			}
		}
	}

	EPGE_DBG(("ServiceSelection_getStartURL -> length of the url = %d", rc));

	EPGE_EXIT_DBG(("ServiceSelection_getStartURL"));

	return rc;
}

NATEXPORT void NATCALL Java_com_nds_core_ServiceSelection_setEventHandlerReturn( NatEnv *env , jclass thisClass, jboolean r )
{
	EPGE_ENTRY_DBG(("ServiceSelection_setEventHandlerReturn"));

	if ( r == (jboolean)0 )
	{
		f_lastEventHandlerResult = FALSE;
	} else {
		f_lastEventHandlerResult = TRUE;
	}

	EPGE_EXIT_DBG(("ServiceSelection_setEventHandlerReturn"));
}

