/*****************************************************************************\
  Copyright (C) 2013  : CISCO Video Technologies Pvt. Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in CISCO Video Technologies Pvt. Ltd.
  without whose prior written permission its contents must not be published,
  adapted or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
\Implementation details: This file contains an interface functions that
						 communicates with any other component.
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/*****************************************************************************\
  \Include Derivatives
\*****************************************************************************/

#include "rcm.h"
#include "rcm_internal_db.h"
#include "xutil_disk.h"
#include "tdate.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/

typedef struct _RCM_INTERNAL_BOOL_PROP
{
    XULONG is_temp : 1;
    XULONG is_playing : 1;
    XULONG is_foreground : 1;
    XULONG is_reminder : 1;
    XULONG is_keep : 1;
    XULONG is_temp_bg : 1;
    XULONG is_strategy_record : 1;
    XULONG is_pvod_expiry : 1;
    XULONG is_disappeared : 1;
    XULONG is_deleted : 1;
    XULONG is_conflict_info_avail : 1;
    XULONG is_schedule_info_avail : 1;
    XULONG is_copy : 1;
    XULONG is_viewed : 1;
    XULONG is_ippv : 1;
    XULONG is_oppv : 1;
    XULONG is_ca_viewd : 1;
    XULONG is_manual : 1;
    XULONG is_rb : 1;
    XULONG is_sfrb : 1;
    XULONG is_strategy_series : 1;
    XULONG is_conflict_marked_deleted : 1;
    XULONG is_quota_reserved : 1;
#ifdef XTVSER_FEATURE_PDL
	XULONG is_cimp : 1;
#endif

} RCM_INTERNAL_BOOL_PROP;

typedef struct _RCM_INTERNAL_DB
{
    XULONG                 program_id;
    XUSHORT                 program_handle;
    XULONG                 start_time;
    XLONG                  duration;
    XLONG                  event_status;
    XCHAR                   record_state;
    XULONG                 fg_dest_id;
    XULONG                 internal_record_status;
    XULONG                 planner_flags;
    XULONG                 rb_last_save_point;
    XULONG                 record_time;
    XULONG                 duration_real;
    XULONG                 program_size;
    XULONG                 quota_id;
    XULONG                 logical_channel;
    XULONG                 booking_client_id;
    XULONG                 booking_type;
    XULONG                 xpush_priority;
    XULONG                 reminder_status;
    XULONG                 content_move_state;
    XULONG                 program_expected_size;
    XLOCATOR	           locator;
	XLOCATOR_EVENT	       loc_event;
	XLOCATOR_IP_PROGRAM	   ip_locator;
    XDATA                   disk_label;
    RCM_INTERNAL_BOOL_PROP  booleanProperties;

} RCM_INTERNAL_DB;

static RCM_INTERNAL_DB  g_rcm_internal_db;

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS    RCM_INTERNAL_DB_Open(_out_ XCATHANDLE* db_handle)
{

	g_rcm_internal_db.booleanProperties.is_strategy_record = XTRUE;
	g_rcm_internal_db.booleanProperties.is_rb = XFALSE;
	g_rcm_internal_db.booleanProperties.is_sfrb = XFALSE;
	g_rcm_internal_db.booleanProperties.is_temp = XFALSE;
	g_rcm_internal_db.booleanProperties.is_foreground = XFALSE;
	g_rcm_internal_db.booleanProperties.is_temp_bg = XTRUE;
	g_rcm_internal_db.booleanProperties.is_manual = XTRUE;
	g_rcm_internal_db.rb_last_save_point = 0;
	g_rcm_internal_db.record_state = E_RECORD_STATE_UNDEF;

	*db_handle = (XCATHANDLE)RCM_INTERNAL_DB_HANDLE;

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_GetEventHndlForEventId(
											_in_ XCATHANDLE          dbHndl,
                                            _in_ XPROGRAM_ID         id,
                                            _out_ XPROGHANDLE*     pEventHndl)
{

    if(id == (XPROGRAM_ID)0xFFFFFFFE && dbHndl == (XCATHANDLE)0xFFFE)
    {
        *pEventHndl = 0xFFFE;
        return XSTATUS_OK;
    }

    return XSTATUS_ERROR;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_GetPropertyInfo(
										_in_ XCATHANDLE      dbHndl,
                                        _in_ XCATALOG_PROP   prop_num,
 										_out_ XUSHORT*          pDataSize,
                                        _out_ XPROP_TYPE*          pPropType)
{

    switch(prop_num)
    {
        case E_XCATALOG_PROP_DURATION:
        case E_XCATALOG_PROP_EVENT_STATUS:
            *pPropType = E_PROP_DATA_TYPE_LONG;
            *pDataSize = sizeof(XLONG);
            break;

        case E_XCATALOG_PROP_RECORD_STATE:
            *pDataSize = sizeof(XUCHAR);
            *pPropType = E_PROP_DATA_TYPE_UCHAR;
            break;

        case E_XCATALOG_PROP_START_TIME:
        case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
        case E_XCATALOG_PROP_PLANNER_FLAGS:
        case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT:
        case E_XCATALOG_PROP_RECORD_TIME:
        case E_XCATALOG_PROP_DURATION_REAL:
        case E_XCATALOG_PROP_PROGRAM_SIZE_KB:
        case E_XCATALOG_PROP_BOOKING_CLIENT_ID:
        case E_XCATALOG_PROP_BOOKING_TYPE:
        case E_XCATALOG_PROP_XPUSH_PRIORITY:
        case E_XCATALOG_PROP_INTERNAL_REMIND_STATUS:
        case E_XCATALOG_PROP_CONTENT_MOVE_STATE:
        case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
        case E_XCATALOG_PROP_LOGICAL_CHANNEL:
        case E_XCATALOG_PROP_DISK_QUOTA_ID:
        case E_XCATALOG_PROP_FG_DEST_ID:
            *pDataSize = sizeof(XULONG);
            *pPropType = E_PROP_DATA_TYPE_ULONG;
            break;

        case E_XCATALOG_PROP_TEMP:
        case E_XCATALOG_PROP_PLAYING:
        case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
        case E_XCATALOG_PROP_STRATEGY_REMIND:
        case E_XCATALOG_PROP_KEEP:
        case E_XCATALOG_PROP_COPY:
        case E_XCATALOG_PROP_VIEWED:
        case E_XCATALOG_PROP_IS_TEMP_BACKGROUND:
        case E_XCATALOG_PROP_STRATEGY_RECORD:
        case E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW:
        case E_XCATALOG_PROP_DISAPPEARED:
        case E_XCATALOG_PROP_SHOW_ITEM:
        case E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE:
        case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:
        case E_XCATALOG_PROP_IPPV:
        case E_XCATALOG_PROP_OPPV:
        case E_XCATALOG_PROP_CA_VIEWED:
        case E_XCATALOG_PROP_MANUAL_RECORD:
        case E_XCATALOG_PROP_REVIEW_BUFFER:
        case E_XCATALOG_PROP_SAVE_FROM_RB:
        case E_XCATALOG_PROP_STRATEGY_SERIES:
        case E_XCATALOG_PROP_STRATEGY_CIMP:
        case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED:
        case E_XCATALOG_PROP_IS_QUOTA_RESERVED:
        case E_XCATALOG_PROP_IS_DELETED:
            *pDataSize = sizeof(XBOOL);
            *pPropType = E_PROP_DATA_TYPE_BOOL;
            break;

        case E_XCATALOG_PROP_FG_DEST_XLOCATOR:
        case E_XCATALOG_PROP_LOCATOR_EVENT:
		case E_XCATALOG_PROP_LOCATOR_IP_PROGRAM:
        case E_XCATALOG_PROP_DISK_LABEL:
        case E_XCATALOG_PROP_UNIQUE_DISK_ID:
            *pDataSize = sizeof(XDATA);
            *pPropType = E_PROP_DATA_TYPE_UCHAR;
            break;

        default:
            return XSTATUS_ERROR;
    }

    return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_SetBool(_in_ XCATHANDLE dbHndl,
                                         _in_ XPROGHANDLE   		eventHndl,
                                         _in_ XCATALOG_PROP 		prop_num,
                                         _in_ XBOOL              	val)
{
	switch(prop_num)
	{

		case E_XCATALOG_PROP_STRATEGY_RECORD:
			g_rcm_internal_db.booleanProperties.is_strategy_record = val;
			break;

		case E_XCATALOG_PROP_STRATEGY_REMIND:
			g_rcm_internal_db.booleanProperties.is_reminder = val;
			break;

		case E_XCATALOG_PROP_TEMP:
			g_rcm_internal_db.booleanProperties.is_temp = val;
			break;

		case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED:
			g_rcm_internal_db.booleanProperties.is_conflict_marked_deleted = val;
			break;

		case E_XCATALOG_PROP_IS_QUOTA_RESERVED:
			g_rcm_internal_db.booleanProperties.is_quota_reserved = val;
			break;

#ifdef XTVSER_FEATURE_PDL
		case E_XCATALOG_PROP_STRATEGY_CIMP:
			g_rcm_internal_db.booleanProperties.is_cimp = val;
			break;
#endif

		default:
			return XSTATUS_ERROR;
	}
    return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_GetBool(_in_ XCATHANDLE      dbHndl,
                                         _in_ XPROGHANDLE   eventHndl,
                                         _in_ XCATALOG_PROP prop_num,
                                         _out_ XBOOL*            pVal)
{

    switch(prop_num)
    {
        case E_XCATALOG_PROP_TEMP:
            *pVal = g_rcm_internal_db.booleanProperties.is_temp;
            break;

        case E_XCATALOG_PROP_PLAYING:

            *pVal = g_rcm_internal_db.booleanProperties.is_playing;
            break;

        case E_XCATALOG_PROP_STRATEGY_FOREGROUND:

            *pVal = g_rcm_internal_db.booleanProperties.is_foreground;
            break;

        case E_XCATALOG_PROP_STRATEGY_REMIND:

            *pVal = g_rcm_internal_db.booleanProperties.is_reminder;
            break;

        case E_XCATALOG_PROP_KEEP:

            *pVal = g_rcm_internal_db.booleanProperties.is_keep;
            break;

        case E_XCATALOG_PROP_COPY:

            *pVal = g_rcm_internal_db.booleanProperties.is_copy;
            break;

        case E_XCATALOG_PROP_VIEWED:

            *pVal = g_rcm_internal_db.booleanProperties.is_viewed;
            break;

        case E_XCATALOG_PROP_IS_TEMP_BACKGROUND:

            *pVal = g_rcm_internal_db.booleanProperties.is_temp_bg;
            break;

        case E_XCATALOG_PROP_STRATEGY_RECORD:

            *pVal = g_rcm_internal_db.booleanProperties.is_strategy_record;
            break;

        case E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW:

            *pVal = g_rcm_internal_db.booleanProperties.is_pvod_expiry;
            break;

        case E_XCATALOG_PROP_DISAPPEARED:

            *pVal = g_rcm_internal_db.booleanProperties.is_disappeared;
            break;

        case E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE:

            *pVal = g_rcm_internal_db.booleanProperties.is_conflict_info_avail;
            break;

        case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:

            *pVal = g_rcm_internal_db.booleanProperties.is_schedule_info_avail;
            break;

        case E_XCATALOG_PROP_IPPV:

            *pVal = g_rcm_internal_db.booleanProperties.is_ippv;
            break;

        case E_XCATALOG_PROP_OPPV:

            *pVal = g_rcm_internal_db.booleanProperties.is_oppv;
            break;

        case E_XCATALOG_PROP_CA_VIEWED:

            *pVal = g_rcm_internal_db.booleanProperties.is_ca_viewd;
            break;

        case E_XCATALOG_PROP_MANUAL_RECORD:

            *pVal = g_rcm_internal_db.booleanProperties.is_manual;
            break;

        case E_XCATALOG_PROP_REVIEW_BUFFER:

            *pVal = g_rcm_internal_db.booleanProperties.is_rb;
            break;

        case E_XCATALOG_PROP_SAVE_FROM_RB:

            *pVal = g_rcm_internal_db.booleanProperties.is_sfrb;
            break;

        case E_XCATALOG_PROP_STRATEGY_SERIES:

            *pVal = g_rcm_internal_db.booleanProperties.is_strategy_series;
            break;

        case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED:

            *pVal = g_rcm_internal_db.booleanProperties.is_conflict_marked_deleted;
            break;

        case E_XCATALOG_PROP_IS_QUOTA_RESERVED:

            *pVal = g_rcm_internal_db.booleanProperties.is_quota_reserved;
            break;

        case E_XCATALOG_PROP_IS_DELETED:

            *pVal = g_rcm_internal_db.booleanProperties.is_deleted;
            break;

#ifdef XTVSER_FEATURE_PDL
        case E_XCATALOG_PROP_STRATEGY_CIMP:

            *pVal = g_rcm_internal_db.booleanProperties.is_cimp;
            break;
#endif

        default:
            return XSTATUS_ERROR;
    }

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_SetNumber(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _in_ XULONG            val)
{

    switch(prop_num)
    {
        case E_XCATALOG_PROP_DURATION:
            g_rcm_internal_db.duration = val;
            break;

        case E_XCATALOG_PROP_START_TIME:
            g_rcm_internal_db.start_time = val;
            break;

		case E_XCATALOG_PROP_RECORD_STATE:
			g_rcm_internal_db.record_state = val;
			break;

		case E_XCATALOG_PROP_PLANNER_FLAGS:
			g_rcm_internal_db.planner_flags = val;
			break;

		case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
			g_rcm_internal_db.program_expected_size = val;
			break;

        case E_XCATALOG_PROP_DISK_QUOTA_ID:

            g_rcm_internal_db.quota_id = val;
            break;

        default:
            return XSTATUS_ERROR;

    }

    return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_GetNumber(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ XULONG*          pVal)
{

    switch(prop_num)
    {
        case E_XCATALOG_PROP_DURATION:
            *pVal = g_rcm_internal_db.duration;
            break;

        case E_XCATALOG_PROP_EVENT_STATUS:

            *pVal = g_rcm_internal_db.event_status;
            break;

        case E_XCATALOG_PROP_RECORD_STATE:

            *pVal = g_rcm_internal_db.record_state;
            break;

        case E_XCATALOG_PROP_START_TIME:

            *pVal = g_rcm_internal_db.start_time;
            break;

        case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:

            *pVal = g_rcm_internal_db.internal_record_status;
            break;

        case E_XCATALOG_PROP_PLANNER_FLAGS:

            *pVal = g_rcm_internal_db.planner_flags;
            break;

        case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT:

            *pVal = g_rcm_internal_db.rb_last_save_point;
            break;

        case E_XCATALOG_PROP_RECORD_TIME:

            *pVal = g_rcm_internal_db.record_time;
            break;

        case E_XCATALOG_PROP_DURATION_REAL:

            *pVal = g_rcm_internal_db.duration_real;
            break;

        case E_XCATALOG_PROP_PROGRAM_SIZE_KB:

            *pVal = g_rcm_internal_db.program_size;
            break;

        case E_XCATALOG_PROP_BOOKING_CLIENT_ID:

            *pVal = g_rcm_internal_db.booking_client_id;
            break;

        case E_XCATALOG_PROP_BOOKING_TYPE:

            *pVal = g_rcm_internal_db.booking_type;
            break;

        case E_XCATALOG_PROP_XPUSH_PRIORITY:

            *pVal = g_rcm_internal_db.xpush_priority;
            break;

        case E_XCATALOG_PROP_INTERNAL_REMIND_STATUS:

            *pVal = g_rcm_internal_db.reminder_status;
            break;

        case E_XCATALOG_PROP_CONTENT_MOVE_STATE:

            *pVal = g_rcm_internal_db.content_move_state;
            break;

        case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:

            *pVal = g_rcm_internal_db.program_expected_size;
            break;

        case E_XCATALOG_PROP_LOGICAL_CHANNEL:

            *pVal = g_rcm_internal_db.logical_channel;
            break;

        case E_XCATALOG_PROP_DISK_QUOTA_ID:

            *pVal = g_rcm_internal_db.quota_id;
            break;

        case E_XCATALOG_PROP_FG_DEST_ID:

            *pVal = g_rcm_internal_db.fg_dest_id;
            break;

        default:
            return XSTATUS_ERROR;
    }

    return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_GetString(_in_ XCATHANDLE      dbHndl,
                                           _in_ XPROGHANDLE   eventHndl,
                                           _in_ XCATALOG_PROP prop_num,
                                           _out_ XUCHAR*           pVal)
{

	switch(prop_num)
	{
		case E_XCATALOG_PROP_DISK_LABEL:
			break;

		case E_XCATALOG_PROP_UNIQUE_DISK_ID:
			break;

		default:
			return XSTATUS_ERROR;
	}

	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_GetBlob(_in_ XCATHANDLE      dbHndl,
                                         _in_ XPROGHANDLE   eventHndl,
                                         _in_ XCATALOG_PROP prop_num,
                                         _out_ XDATA*            pVal)
{
	XSTATUS stat = XSTATUS_OK;

	switch(prop_num)
	{
		case E_XCATALOG_PROP_FG_DEST_XLOCATOR:
			stat = XMW_LOCATOR_Copy((XLOCATOR *)pVal->data, &g_rcm_internal_db.locator);
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF 
			XERR_AB(XSTATUS_OK == stat);
#endif
			break;

		case E_XCATALOG_PROP_LOCATOR_EVENT:
			stat = XMW_LOCATOR_EVENT_Copy((XLOCATOR_EVENT *)pVal->data, &g_rcm_internal_db.loc_event);
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF 
			XERR_AB(XSTATUS_OK == stat);
#endif
			break;

		case E_XCATALOG_PROP_LOCATOR_IP_PROGRAM:
			stat = XMW_LOCATOR_IP_PROGRAM_Copy((XLOCATOR_IP_PROGRAM *)pVal->data, &g_rcm_internal_db.ip_locator);
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF 
			XERR_AB(XSTATUS_OK == stat);
#endif
			break;

		default:
			return XSTATUS_ERROR;
	}

	XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_DB_SetBlob(_in_ XCATHANDLE      dbHndl,
                                         _in_ XPROGHANDLE   eventHndl,
                                         _in_ XCATALOG_PROP prop_num,
                                         _in_ XDATA*            pVal)
{

	XSTATUS stat = XSTATUS_OK;

	switch(prop_num)
	{
		case E_XCATALOG_PROP_FG_DEST_XLOCATOR:
			stat = XMW_LOCATOR_Copy(&g_rcm_internal_db.locator, (const XLOCATOR *) pVal->data);
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF 
			XERR_AB(XSTATUS_OK == stat);
#endif
			break;

		case E_XCATALOG_PROP_LOCATOR_EVENT:
			stat = XMW_LOCATOR_EVENT_Copy(&g_rcm_internal_db.loc_event, (const XLOCATOR_EVENT *)pVal->data);
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF 
			XERR_AB(XSTATUS_OK == stat);
#endif
			break;

		case E_XCATALOG_PROP_LOCATOR_IP_PROGRAM:
			stat = XMW_LOCATOR_IP_PROGRAM_Copy(&g_rcm_internal_db.ip_locator, (const XLOCATOR_IP_PROGRAM *)pVal->data);
#ifndef XDEBUG_CONFIG_DIRECT_PRINTF 
			XERR_AB(XSTATUS_OK == stat);
#endif
			break;

		default:
			return XSTATUS_ERROR;
	}

	XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/

/*!<
  \Description:

  \Parameters:
	  \-

  \Returns: 	XSTATUS_OK on success
			XSTATUS_ERROR on failure
\*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RCM_INTERNAL_UTIL_GetApproxRemainingEventSize(_in_ XCATHANDLE dbHndl,
												_in_ XPROGHANDLE eventHndl,
												_out_ XULONG * size)
{
	XSTATUS stat = XSTATUS_ERROR;

	XDURATION duration = 0;
	XTIME c_time = {0,0};
	XTIME current_time = {0,0};
	XTIME end_time = {0,0};
	XULONG max_bitrate = 0, max_average = 0;

	stat = RCM_INTERNAL_DB_GetNumber (
				dbHndl, eventHndl, E_XCATALOG_PROP_DURATION, (XULONG *) & duration);

	stat = RCM_INTERNAL_DB_GetNumber (
				dbHndl, eventHndl, E_XCATALOG_PROP_START_TIME, (XULONG *) & (c_time.time));


	/*in future programs if current time is larger then suppose time,
	reduce duration*/
	if (stat == XSTATUS_OK)
		stat = TDATE_GetCurrent(&current_time);

	if ((stat == XSTATUS_OK) && (TDATE_Diff (current_time, c_time) > 0))
	{

		end_time = TDATE_Add(c_time, duration);

		if ( TDATE_Diff (end_time , current_time) >= 0 )
			duration = duration - TDATE_Diff (current_time, c_time);

	}
	else if (stat == XSTATUS_NOT_AVAILABLE)
		/* No TDT yet -> Continue with the nominal time and duration. */
		stat = XSTATUS_OK;

	/*compute bitrate by duration*/
	if (stat == XSTATUS_OK)
	{
		/* default set to SD - 5.5 Mbps . 
		 a)This function is executed when the user is trying to book the future event in case of HDD almost reached to insufficent memory.
		     But dbhandle should be RCM_INTERNAL_DB_HANDLE. The below hardcoded value has to be to reviewed when project requires the bit rate change
		     for SD and HD videos.
		 b)This function is used by VIASAT project. 
		  */
		max_bitrate = max_average = 5.5 * 1024 * 1024;

		stat = XUTIL_DISK_ComputeApproxSizeByBitrate (
						(duration / 1000), max_bitrate, max_average, size);
	}
	return XSTATUS_OK;
}
