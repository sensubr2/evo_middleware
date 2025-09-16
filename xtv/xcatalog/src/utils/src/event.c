/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: event internal functions
						   event time and state functions

  ===========================================================================
  VSS file:    $Workfile: event.c $    $Revision: 28 $
  VSS last change:    $Author: Dtoubian $    $Date: 5/03/04 3:14p $    $Modtime: 5/03/04 12:01p $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS EVENT_getTimeDurationAndCurrent (XCATHANDLE cat_handle _in_,
												 XPROGHANDLE prog_handle _in_,
												 XTIME *pTime, XDURATION *duration,
												 XTIME *current_time);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsPast (XCATHANDLE cat_handle _in_,
                            XPROGHANDLE prog_handle _in_)
{
    XTIME current_time = XTIME_NULL;
    XTIME event_time = XTIME_NULL;
    XTIME end_time = XTIME_NULL;
    XDURATION duration = XDURATION_NULL;

    XSTATUS stat = X_OK; /*function status*/
    XBOOL ret = XFALSE; /*return value*/


	if (stat == X_OK)
    stat = EVENT_getTimeDurationAndCurrent (cat_handle, prog_handle, &event_time, &duration, &current_time);
    /*get program end time*/
    end_time.time = 0;
    end_time.milli = 0;
    if (stat == X_OK)
        end_time = TDATE_Add (event_time, duration);
    /*if program ended before current_time*/
    ret = XFALSE;

    if ((stat == X_OK) && (TDATE_Diff (end_time, current_time) <= 0))
        ret = XTRUE;

    XDEBUG_HIGH_REPORT_3(0u,"cat_handle= %x, prog_handle= %d ret=%d\n", cat_handle, prog_handle, ret);

    return ret;
}



/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsCloseToEnd (
							XCATHANDLE cat_handle _in_,
                            XPROGHANDLE prog_handle _in_,
                            XLONG		threshold_in_ms _in_)
{
    XTIME current_time = XTIME_NULL;
    XTIME event_time = XTIME_NULL;
    XTIME end_time = XTIME_NULL;
    XDURATION duration = XDURATION_NULL;

    XSTATUS stat = X_OK; /*function status*/
    XBOOL ret = XFALSE; /*return value*/


	if (stat == X_OK)
    stat = EVENT_getTimeDurationAndCurrent (cat_handle, prog_handle, &event_time, &duration, &current_time);
    /*get program end time*/
    end_time.time = 0;
    end_time.milli = 0;
    if (stat == X_OK)
        end_time = TDATE_Add (event_time, duration);
    /*if program ended before current_time*/
    ret = XFALSE;

    if ((stat == X_OK) && (TDATE_Diff (end_time, current_time) <= threshold_in_ms))
        ret = XTRUE;

    XDEBUG_HIGH_REPORT_3(0u,"cat_handle= %x, prog_handle= %d ret=%d\n", cat_handle, prog_handle, ret);

    return ret;
}




/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsCurrent (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XTIME current_time = XTIME_NULL;
    XTIME eventTime = XTIME_NULL;
    XTIME end_time = XTIME_NULL;
    XDURATION duration = XDURATION_NULL;
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    stat = EVENT_getTimeDurationAndCurrent (cat_handle, prog_handle, &eventTime, &duration, &current_time);

    ret = XTRUE;
    /*program hasn't started yet*/
    if ((stat == X_OK) && (TDATE_Diff (eventTime, current_time) > 0))
        ret = XFALSE;
    /*get program end time*/
    end_time.time = 0;
    end_time.milli = 0;
    if (stat == X_OK)
        end_time = TDATE_Add (eventTime, duration);
    /*program was broadcasted*/
    if ((stat == X_OK) && (TDATE_Compare (end_time, current_time) <= 0))
        ret = XFALSE;

    XDEBUG_HIGH_REPORT_3(0u,"MK@NDS:      cat_handle= %x, prog_handle= %d ret=%d\n", cat_handle, prog_handle, ret);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsFuture (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XTIME current_time = XTIME_NULL;
    XTIME eventTime = XTIME_NULL;
    XDURATION duration = XDURATION_NULL;
    XSTATUS stat = X_OK;
    XBOOL ret = XFALSE;

    stat = EVENT_getTimeDurationAndCurrent (cat_handle, prog_handle, &eventTime, &duration, &current_time);
    /*if program didn't started before current_time*/
    ret = XFALSE;
    if ((stat == X_OK) && (TDATE_Diff (eventTime, current_time) > 0))
        ret = XTRUE;


    XDEBUG_HIGH_REPORT_3(0u,"MK@NDS:      cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle, ret);


    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecord(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XEVENT_STATUS event_status;	/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_RECORD:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecording(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XEVENT_STATUS event_status;	/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_RECORDING:
            ret = XTRUE;
            break;
        case E_XEVENT_STAT_PARTIAL_RECORDING:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsRecorded(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XEVENT_STATUS event_status;	/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_RECORDED:
            ret = XTRUE;
            break;
        case E_XEVENT_STAT_PARTIAL_RECORDED:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);


    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsFailed(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XEVENT_STATUS event_status;	/*event status*/
    XSTATUS stat = X_OK;			/*function status*/
    XBOOL ret = XTRUE;			/*return value*/

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *) & event_status);
    if (stat == X_OK) {
        switch (event_status) {
        case E_XEVENT_STAT_FAILED_RECORDING:
            ret = XTRUE;
            break;
        default:
            ret = XFALSE;
            break;
        }
    }


    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_IsDeffered(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    /*need to use defer property and to check this issue*/
    return XFALSE;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InNoRecordState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XFALSE;

    ret = XFALSE;

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_REC_NONE) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InToRecordState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_REC_TO_RECORD) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InRecordingState(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_REC_START_REQ) {
            ret = XTRUE;
        }
        else if (rec_stat == E_INTERNAL_REC_RECORDING) {
            ret = XTRUE;
        }
        else if (rec_stat == E_INTERNAL_REC_STOP_REQ) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InActualRecordingState(XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_REC_RECORDING) {
            ret = XTRUE;
        }
        else if (rec_stat == E_INTERNAL_REC_STOP_REQ) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InRecordedState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);
    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_REC_RECORDED) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InNoPlayState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XSTATUS stat = X_OK;
	XBOOL isPlay = XFALSE;
    XBOOL isNoPlay = XFALSE;

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, &isPlay);

    if (stat == X_OK) {
		if(isPlay == XTRUE){
			isNoPlay = XFALSE;
		}
    }
    else { /* error returned */
        isNoPlay = XFALSE;
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return isNoPlay;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InPlayingState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    XSTATUS stat = X_OK;
    XBOOL ret = XFALSE;

    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, &ret);

    if (stat != X_OK) {
        ret = XFALSE;
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InLiveState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REC rec_stat; /*record status*/
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG *) & rec_stat);

    if (stat == X_OK) {
        if (rec_stat == E_INTERNAL_LIVE_CHANNEL) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

//NEWREMIND
/*===========================================================================*/
PUBFUNC XBOOL EVENT_InViewedState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REMIND remind_stat; /*remind status*/	//NEWREMIND
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, (XULONG *) & remind_stat);

    if (stat == X_OK) {
        if (remind_stat == E_INTERNAL_REM_REMINDED) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InNoRemindState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REMIND remind_stat; /*remind status*/	//NEWREMIND
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, (XULONG *) & remind_stat);

    if (stat == X_OK) {
        if (remind_stat == E_INTERNAL_REM_NONE) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_InToRemindState (XCATHANDLE cat_handle _in_, XPROGHANDLE prog_handle _in_)
{

    E_INTERNAL_REMIND remind_stat; /*remind status*/	//NEWREMIND
    XSTATUS stat = X_OK;
    XBOOL ret = XTRUE;

    ret = XFALSE;
    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, (XULONG *) & remind_stat);

    if (stat == X_OK) {
        if (remind_stat == E_INTERNAL_REM_TO_REMIND) {
            ret = XTRUE;
        }
        else {
            ret = XFALSE;
        }
    }

    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %d \n", cat_handle, prog_handle);

    return ret;
}

/*===========================================================================*/
PUBFUNC XBOOL EVENT_isSameService(XCATHANDLE cat_handle _in_,
        XPROGHANDLE prog_handle1 _in_,
        XPROGHANDLE prog_handle2 _in_)
{

	XBOOL is_same_service = XFALSE;
    XLOCATOR_EVENT event_ref1 ;
    XLOCATOR_EVENT event_ref2 ;
	XSTATUS  status = X_OK;

	if (status == X_OK)
	{
		status = CATALOG_GetEventRef (cat_handle, prog_handle1, &event_ref1);
	}

	if (status == X_OK)
	{
	    status = CATALOG_GetEventRef (cat_handle, prog_handle2, &event_ref2);
	}

	if (status == X_OK)
	{
		status = XMW_LOCATOR_IsSameService (&event_ref1, &event_ref2, &is_same_service);
	}

	return is_same_service;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EVENT_getTimeDurationAndCurrent (XCATHANDLE cat_handle _in_,
        XPROGHANDLE prog_handle _in_,
        XTIME *pTime _out_,
        XDURATION *duration _out_,
        XTIME *current_time _out_)
/*!<
  \Description: get current time,and the event time and duration to compare
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XSTATUS stat = X_OK;	/*function status*/

    stat = TDATE_GetCurrent(current_time);
    if (stat == X_OK) {
        pTime->milli = 0;
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED, (XULONG*) & (pTime->time) );
    }
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *)duration);


    XDEBUG_HIGH_REPORT_1(0u,"stat:%d\n", stat);
    XDEBUG_HIGH_REPORT_2(0u,"cat_handle= %x, prog_handle= %x \n", cat_handle, prog_handle);
    XDEBUG_HIGH_REPORT_2(0u,"time_sec = %d, time_mili = %d \n", pTime->time, pTime->milli);
    XDEBUG_HIGH_REPORT_1(0u,"duration = %d \n", *duration);
    XDEBUG_HIGH_REPORT_2(0u,"current time sec = %d, current time mili = %d \n", current_time->time, current_time->milli);


    return stat;
}



