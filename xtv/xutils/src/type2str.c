/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
	Set of functions for converting of variable different types to string.
  ===========================================================================
  \File       : type2str.c
  \Created    : March 09, 2005 14:56:20
  \Author     : L.Rosin
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  $History: $
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
/* what include do we still need? */
#include "xutils_common.h"
#include "pscser_common.h"

#include "type2str.h"
#include "xinfo.h"
#include "ctlg.h"
#include "live.h"
#include "tv_core.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("TYPE2STR", XUTL)


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* local ( static ) */



/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* local ( static ) */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* local ( static ) */
#ifdef TYPE_TO_STRING_ON

#ifndef XTVSER_CONFIG_PROJECT_MOR
PRVFUNC XSTATUS TYPE2STR_IpProgramRef(	_in_ const MW_IP_PROGRAM_REF ip_program_ref,
								  _out_ XSTRING str );
#endif /* XTVSER_CONFIG_PROJECT_MOR */
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XConnID( _in_ /*XCONNID*/int value )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XConnID)
	switch (value)
	{
	/* New XCONNID s */
	case E_XCONNID_T1_LIVE1:
		return "E_XCONNID_T1_LIVE1";
	case E_XCONNID_T2_LIVE1:
		return "E_XCONNID_T2_LIVE1";
	case E_XCONNID_T3_LIVE1:
		return "E_XCONNID_T3_LIVE1";
	case E_XCONNID_T4_LIVE1:
		return "E_XCONNID_T4_LIVE1";
	case E_XCONNID_T1_LIVE2:
		return "E_XCONNID_T1_LIVE2";
	case E_XCONNID_T2_LIVE2:
		return "E_XCONNID_T2_LIVE2";
	case E_XCONNID_T3_LIVE2:
		return "E_XCONNID_T3_LIVE2";
	case E_XCONNID_T4_LIVE2:
		return "E_XCONNID_T4_LIVE2";
	case E_XCONNID_T1_RECORD:
		return "E_XCONNID_T1_RECORD";
	case E_XCONNID_T2_RECORD:
		return "E_XCONNID_T2_RECORD";
	case E_XCONNID_T3_RECORD:
		return "E_XCONNID_T3_RECORD";
	case E_XCONNID_T4_RECORD:
		return "E_XCONNID_T4_RECORD";
	case E_XCONNID_PLAY1:
		return "E_XCONNID_PLAY1";
	case E_XCONNID_PLAY2:
		return "E_XCONNID_PLAY2";
	case E_XCONNID_VOD_PLAY1:
		return "E_XCONNID_VOD_PLAY1";
	case E_XCONNID_VOD_PLAY2:
		return "E_XCONNID_VOD_PLAY2";
	case E_XCONNID_T1_DTUNE: 
		return "E_XCONNID_T1_DTUNE"; 
	case E_XCONNID_T2_DTUNE: 
		return "E_XCONNID_T2_DTUNE"; 
	case E_XCONNID_T3_DTUNE: 
		return "E_XCONNID_T3_DTUNE"; 
	case E_XCONNID_T4_DTUNE: 
		return "E_XCONNID_T4_DTUNE"; 
	case E_XCONNID_OTT_ABR1_RECORD:
		return "E_XCONNID_OTT_ABR1_RECORD";
	case E_XCONNID_OTT_ABR1_LIVE1:
		return "E_XCONNID_OTT_ABR1_LIVE1";
	case E_XCONNID_AD_PLAY1:
		return "E_XCONNID_AD_PLAY1";
#ifdef FEATURE_USB_CAM
    case E_XCONNID_USB_CAM:
        return "E_XCONNID_USB_CAM_LIVE";
#endif
	}
	return "E_XCONNID_INVALID_VALUE";
}
/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XBOOL( _in_ /*XBOOL*/int value )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XBOOL)
	switch( value )
	{
	case XTRUE:
        return "XTRUE";
	case XFALSE:
        return "XFALSE";
	default:
		if( value )
		{
			return "(x)true";
		}
		else
		{
			return "(x)false";
		}
	}
}

/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XConnEventStatus( _in_ /*XCONN_EVENT_STATUS*/int value )
{
	int event_status = value;
	XDEBUG_DEFINE_FUNC(TYPE2STR_XConnEventStatus)
	switch( event_status )
	{
	case XCONN_EVENT_STATUS_ERROR_NO_INFO:
		return "XCONN_EVENT_STATUS_ERROR_NO_INFO";
	case XCONN_EVENT_STATUS_NEW_EVENT:
		return "XCONN_EVENT_STATUS_NEW_EVENT";
	}
	return "XCONN_EVENT_STATUS_INVALID_VALUE";
}

/*---------------------------------------------------------------------------*/
PUBFUNC char *TYPE2STR_XStatus( _in_ const XSTATUS stat )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XStatus)

	switch( stat )
	{
	case XSTATUS_OK:				return "XSTATUS_OK";
	case XSTATUS_ERROR:				return "XSTATUS_ERROR";
	case XSTATUS_PARAM_ERROR:		return "XSTATUS_PARAM_ERROR";
	case XSTATUS_IN_USE:			return "XSTATUS_IN_USE";
	case XSTATUS_NOT_AVAILABLE:		return "XSTATUS_NOT_AVAILABLE";
	case XSTATUS_DISK_FULL:			return "XSTATUS_DISK_FULL";
	case XSTATUS_ASYNCHRONOUS:		return "XSTATUS_ASYNCHRONOUS";
	case XSTATUS_TUNER_CONFLICT:	return "XSTATUS_TUNER_CONFLICT";
	case XSTATUS_OK_TUNER_CHANGED:	return "XSTATUS_OK_TUNER_CHANGED";
	case XSTATUS_OK_NO_RETUNE:		return "XSTATUS_OK_NO_RETUNE";
	case XSTATUS_NOT_INITIALIZED:	return "XSTATUS_NOT_INITIALIZED";
	case XSTATUS_OK_TUNER_DEFERRED:	return "XSTATUS_OK_TUNER_DEFERRED";
	default:
		break;
	}
	return "XSTATUS_UNKNOWN";
}
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_Xtime( _in_ XTIME time, _out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_Xtime)
	TDATE_GREGORIAN	gtime;
	XDURATION offset;
	XSTATUS stat = X_OK;

	str[0] = '\0'; /* clear output string */

	if( ( time.time == 0 ) && ( time.milli == 0 ) )
	{
		strcpy ((char*)str, "00:00:00");
    }
    else
	{
		stat = TDATE_GetTimeZone (&offset);
		if( stat == X_OK )
		{
			time = TDATE_Add (time, offset);
		}
		if( stat == X_OK )
		{
			stat = TDATE_ToGregorian(time, &gtime);
		}
		if( stat==X_OK )
		{
			sprintf((char *)str, "%02d/%02d/%d %02d:%02d:%02d",
					gtime.day, gtime.month, gtime.year,
					gtime.hours, gtime.mins, gtime.secs);
		}
	}
    return stat;
}
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_Xlocator(	_in_ const XLOCATOR *xlocator,
									_out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_Xlocator)
	MW_EVENT_REF mw_event_ref;
 #ifndef XTVSER_CONFIG_PROJECT_MOR
	MW_IP_PROGRAM_REF ip_program_ref;	/* for IP-VOD locator */
 #endif
    XULONG decoder_id = 0;
	XUCHAR	loc_type;
	XBOOL	is_valid_event;

	XSTATUS stat = X_OK;
	int len = 0;

	str[0] = '\0'; /* clear output string */

    if( stat == X_OK )
	{
		stat = XMW_LOCATOR_GetType(xlocator, &loc_type);
    }

    if( stat == X_OK )
	{
		switch( loc_type )
		{
		case XLOCATOR_TYPE_EVENT_DVB_SI:
			stat = XMW_LOCATOR_ReadEvent( xlocator, &is_valid_event, &mw_event_ref );
#if defined(XTVSER_CONFIG_PROJECT_DIRECTV) || defined(XTVSER_CONFIG_PROJECT_MOR)
/* DVB system tv_core.h type */

#if defined (DVB_PLATFORM)
			if( stat == X_OK )
			{
				len = sprintf(	(char *)str,
								"[si event:%d,%d,%d:%d:%d]",
								mw_event_ref.original_network_id,
								mw_event_ref.transport_stream_id,
								mw_event_ref.service_id,
								mw_event_ref.event_id,
								is_valid_event );
            }
/* DSS system tv_core.h type */
#else /*(if defined(A3_PLATFORM) || defined(DSS_PLATFORM)*/
			if( stat == X_OK )
			{
				len = sprintf(	(char *)str,
								"[dss object:%d,%d,%d:%d:%d:%d]",
								mw_event_ref.network,
                                mw_event_ref.frequency_index,
								mw_event_ref.channel_object_id,
								mw_event_ref.prog_object_id,
								mw_event_ref.start_time.time,
								is_valid_event );
			}
#endif
            if(!( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN )))
                stat = XSTATUS_ERROR;
			XDEBUG_ASSERT( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) );
#elif !defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) /*of ifdef (XTVSER_CONFIG_PROJECT_DIRECTV) || defined(XTVSER_CONFIG_PROJECT_MOR)*/
			if( stat == X_OK )
			{
                len = sprintf( (char *)str,
								"[si event:%d,%d,%d:%d:%d]",
								mw_event_ref.service_ref.network_id,
                                mw_event_ref.service_ref.transport_id,
								mw_event_ref.service_ref.service_id,
								mw_event_ref.event_id,
								is_valid_event );
			}
            if(!( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN )))
                stat = XSTATUS_ERROR;
			XDEBUG_ASSERT( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) );
#endif /*(XTVSER_CONFIG_PROJECT_DIRECTV) || defined(XTVSER_CONFIG_PROJECT_MOR)*/
            break;
		case XLOCATOR_TYPE_EVENT_XSI:
			stat = XMW_LOCATOR_ReadEvent( xlocator, &is_valid_event, &mw_event_ref );
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
			if( stat == X_OK )
			{
				len = sprintf(	(char *)str,
								"[xsi event:%d,%d:%d:%d]",
								mw_event_ref.service_ref.channel_key,
                                mw_event_ref.service_ref.svl_id,
								mw_event_ref.event_id,
								is_valid_event );
			}
            if(!( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN )))
                stat = XSTATUS_ERROR;
			XDEBUG_ASSERT( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) );
#endif
			break;
		case XLOCATOR_TYPE_DECODER:
			stat = XMW_LOCATOR_ReadDecoder( xlocator, &decoder_id );
            if( stat == X_OK )
			{
				sprintf((char *)str, "[decoder:%lu]", decoder_id);
			}
			break;

#ifndef XTVSER_CONFIG_PROJECT_MOR
		case XLOCATOR_TYPE_IP_PROGRAM:
			/* Get IP-VOD ref from the locator */
			stat = XMW_LOCATOR_ReadIpProgram(xlocator, &ip_program_ref);

			if (stat == X_OK)
			{
				stat = TYPE2STR_IpProgramRef(ip_program_ref, str);
			}
			break;
#endif
		case XLOCATOR_TYPE_NULL:
			/* L.R. */
			strcpy( (char *)str, "[NULL:Locator]" );
			break;
		/*G.M comment out*/
		/*case XLOCATOR_TYPE_EVENT_LOCK:*/
			/* L.R. */
			/*strcpy( (char *)str,  "[EVENT_LOCK:Locator]" );
			break;*/
		default:
			/*G.M for XLOCATOR_TYPE_EVENT_LOCK fix*/
			/*stat = XSTATUS_PARAM_ERROR;*/
			strcpy( (char *)str,  "[unknown]" );
			break;
        } //switch
    } //if

    return stat;
}
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_XlocatorEvent(	_in_ const XLOCATOR_EVENT *xlocatorEvent,
									   _out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XlocatorEvent)

	MW_EVENT_REF mw_event_ref;
//	XULONG decoder_id = 0;
	XBOOL	is_valid_event;
	XSTATUS stat = X_OK;
	int len = 0;

	str[0] = '\0'; /* clear output string */

	if( stat == X_OK )
	{
		stat = XMW_LOCATOR_EVENT_Read( xlocatorEvent, &is_valid_event, &mw_event_ref );
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
		if( stat == X_OK )
		{
			len = sprintf(	(char *)str,
				"[xsi event:%d,%d:%d:%d][xlocator tag:%d]",
				mw_event_ref.service_ref.channel_key,
				mw_event_ref.service_ref.svl_id,
				mw_event_ref.event_id,
				is_valid_event,
				xlocatorEvent -> tag);
		}
        if(!( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) ))
                stat = XSTATUS_ERROR;
		XDEBUG_ASSERT( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) );
#elif defined XTVSER_CONFIG_PROJECT_MOR
		if( stat == X_OK )
		{
			len = sprintf(	(char *)str,
							"[si event:%d,%d,%d:%d:%d]",
							mw_event_ref.original_network_id,
							mw_event_ref.transport_stream_id,
							mw_event_ref.service_id,
							mw_event_ref.event_id,
							is_valid_event );
		}
        if(!( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) ))
                stat = XSTATUS_ERROR;
		XDEBUG_ASSERT( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) );
#else
#error "Not implemented"
#endif
	} //if

	return stat;
}

/*---------------------------------------------------------------------------*/
#ifndef XTVSER_CONFIG_PROJECT_MOR
PUBFUNC XSTATUS TYPE2STR_XlocatorIpProgram(	_in_ const XLOCATOR_IP_PROGRAM *xlocatorIpProgram,
									   _out_ XSTRING str )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XlocatorIpProgram)

	MW_IP_PROGRAM_REF	ip_program_ref;
	XSTATUS stat = X_OK;

	str[0] = '\0'; /* clear output string */

	if( stat == X_OK )
	{
		stat = XMW_LOCATOR_IP_PROGRAM_Read( xlocatorIpProgram, &ip_program_ref );
	}

	if( stat == X_OK ){
		stat = TYPE2STR_IpProgramRef(ip_program_ref,str);
	}

	return stat;
}
#endif /* XTVSER_CONFIG_PROJECT_MOR */

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_XtimeTime(XTIME time, XSTRING str)
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XtimeTime)
	TDATE_GREGORIAN	gtime;
	XUCHAR sec_str [3];
	XUCHAR min_str [3];
	XUCHAR hour_str [3];
	XDURATION offset;
	XSTATUS stat = X_OK;

	str[0] = '\0'; /* clear output string */

	if( ( time.time == 0 ) && ( time.milli == 0 ) )
	{
		strcpy ((char*)str, "00:00:00");
    }
    else
	{
		stat = TDATE_GetTimeZone (&offset);
		if( stat == X_OK )
			time = TDATE_Add (time, offset);
		if( stat == X_OK )
			stat = TDATE_ToGregorian(time, &gtime);

		/*Shlomi: fix for sprintf bug 16/12/03*/
		if( stat == X_OK )
		{
			if( gtime.hours < 10 )
			{
				sprintf((char *)hour_str, "0%d", gtime.hours);
			}
			else
			{
				sprintf((char *)hour_str, "%d", gtime.hours);
			}
			if( gtime.mins < 10 )
			{
				sprintf((char *)min_str, "0%d", gtime.mins);
			}
			else
			{
				sprintf((char *)min_str, "%d", gtime.mins);
			}
			if( gtime.secs < 10 )
			{
				sprintf((char *)sec_str, "0%d", gtime.secs);
			}
			else
			{
				sprintf((char *)sec_str, "%d", gtime.secs);
			}
			sprintf((char *)str, "%s:%s:%s", hour_str, min_str, sec_str);
		}
    }
    return stat;
}
/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS TYPE2STR_XtimeDate (XTIME time, XSTRING str)
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_XtimeDate)
	TDATE_GREGORIAN	gtime;
	XUCHAR day_str [3];
	XUCHAR mon_str [3];
	XDURATION offset;
	XSTATUS stat = X_OK;

	str[0] = '\0'; /* clear output string */

	if( ( time.time == 0 ) && ( time.milli == 0 ) )
	{
		strcpy ((char*)str, "00:00:00");
    }
    else
	{
		stat = TDATE_GetTimeZone (&offset);
		if( stat == X_OK )
			time = TDATE_Add (time, offset);
        if( stat == X_OK )
            stat = TDATE_ToGregorian(time, &gtime);
		/*Shlomi: fix for sprintf bug 16/12/03*/
		if( stat == X_OK )
		{
			if( gtime.month < 10 )
			{
				sprintf((char *)mon_str, "0%d", gtime.month);
			}
			else
			{
				sprintf((char *)mon_str, "%d", gtime.month);
			}
			if( gtime.day < 10 )
			{
				sprintf((char *)day_str, "0%d", gtime.day);
			}
			else
			{
				sprintf((char *)day_str, "%d", gtime.day);
			}
			sprintf((char *)str, "%s/%s/%d", day_str, mon_str, gtime.year);
		}
    }
    return stat;
}
/*---------------------------------------------------------------------------*/
#ifndef XTVSER_CONFIG_PROJECT_MOR
PRVFUNC XSTATUS TYPE2STR_IpProgramRef(	_in_ const MW_IP_PROGRAM_REF ip_program_ref,
									_out_ XSTRING str )
/*!<
  \Description: generate debug string representing IP-VOD reference.
  \Parameters:
		\- ip_program_ref : Ip-Vod reference to convert
		\- str : The output string
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XSTATUS stat = X_OK;
	int		len = 0;
	XUCHAR	*start_pos = 0;
	int		uri_len = 0;

	if (stat == X_OK)
	{
		switch (ip_program_ref.tag) {
			case XLOCATOR_TYPE_IP_PROGRAM_URI:

				/* If there's not enough room to store the entire URI plus the seven      */
				/* surrounding characters ("[uri:" before the URI, and "]\0" after it...  */
				uri_len = strlen((char*)ip_program_ref.data.uri);
				if (uri_len > (PSCTYPE_MAX_LOCATOR_STRING_LEN - 7))
				{
					/* Print the URI with leading ellipsis ("...") */
					/* Chop off all but the last N characters, where N leaves room for the       */
					/* eight characters of "[uri:..." before the URI, and the two "]\0" after it. */
					start_pos = (unsigned char*)ip_program_ref.data.uri + uri_len - PSCTYPE_MAX_LOCATOR_STRING_LEN + 10;
						len = sprintf((char *)str, "[uri:...%s]", start_pos);
				}
				else {
					len = sprintf((char *)str, "[uri:%s]", ip_program_ref.data.uri);
				}
				break;
			case XLOCATOR_TYPE_IP_PROGRAM_ID:
				len = sprintf(	(char *)str,
					"[ipprogram id:%u,%lu:%lu]",
					ip_program_ref.data.ip_program_id.catalogue_id,
					ip_program_ref.data.ip_program_id.programme_id,
					ip_program_ref.data.ip_program_id.group_programme_id );
				break;
			default:
				len = sprintf( (char *)str, "[ipprogram ref: unknown tag 0x%x]", ip_program_ref.tag);
				break;
		}/* end switch()*/
	}/* end if(stat == X_OK)*/

#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
    if(!( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) ))
                stat = XSTATUS_ERROR;
	XDEBUG_ASSERT( ( len >= 0 ) && ( len < PSCTYPE_MAX_LOCATOR_STRING_LEN ) );
#else
#error "Not implemented"
#endif

	return stat;
}
#endif /* XTVSER_CONFIG_PROJECT_MOR */

#endif /* TYPE_TO_STRING_ON */

/* EOF */
