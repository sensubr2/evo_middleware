

/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: XPUSHB PVOD life cycle code

  ===========================================================================
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xpush_common.h"
#include "xpushcommon_common.h"
#include "pvod_lifecycle.h"

#ifdef XPUSH_CONFIG_PVOD

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XPSH)

#define     ONE_HOUR_IN_MILLI  TD_HOUR*1000

#define     MIN_DURATION_IN_MILLI   3*TD_MINUTE*1000
#define     MAX_DURATION_IN_MILLI   TD_MAX_DURATION*1000


#define     MIN(x,y)    ((x)<(y) ? (x) : (y))
#define     MAX(x,y)    ((x)>(y) ? (x) : (y))

#define     PVODLC_MSG_TYPE_LC_EXPIRED  15

static ALARM_REL LC_Alarm;

/*****************************************************************************\
  \Extern Functions
\*****************************************************************************/

/*****************************************************************************\
  \Functions Declarations
\*****************************************************************************/

PRVFUNC XSTATUS LC_SetExpiration(_in_ XTIME next_expiry_time);

PRVFUNC XSTATUS LC_ScanAndUpdate(_out_ XTIME *pMin_expiry_time, _in_ XBOOL is_signup_locked);

PRVFUNC XSTATUS LC_Expired(_in_ ALARM_REL *pLc_alarm);

PRVFUNC XSTATUS LC_UpdateWinChange( _in_    XCATHANDLE      cat_handle,
                                    _in_    XPROGHANDLE     prog_handle,
                                    _in_    XSIGNUP_LIST_HANDLE signup_list_handle,
                                    _in_    E_XCATALOG_PROP win_prop,
                                    _in_    XTIME           current_time,
                                    _out_   XBOOL           *pIs_win_changed,
                                    _out_   XTIME           *pMin_exp_time  );

/*****************************************************************************\
  \Functions Bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_Reset(_in_ XBOOL is_signup_locked)
{
    XDEBUG_DEFINE_FUNC(PVOD_LC_Reset)

    XTIME   min_expiry_time = {0,0};
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_LOW_REPORT_0(0u, "Start.\n");

    stat = ALARM_ClearREL(&LC_Alarm);
    XDEBUG_ASSERT(stat==XSTATUS_OK);

    stat = LC_ScanAndUpdate(&min_expiry_time, is_signup_locked);

    stat = LC_SetExpiration(min_expiry_time);

    XDEBUG_LOW_REPORT_1(0u, "End. stat = %d\n", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_ProcessEndOfRecording(  _in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                _in_ XSIGNUP_HANDLE signup_handle)
{
    XDEBUG_DEFINE_FUNC(PVOD_LC_ProcessEndOfRecording)

    XTIME       planner_visibility_time = {0,0};
    XTIME       current_time            = {0,0};
    int         time_comp_res;
    XULONG      planner_flags;
    XULONG      play_flags;
    XSTATUS     stat = XSTATUS_OK;

    XDEBUG_HIGH_REPORT_2(0u, "Start. cat_handle = %d, prog_handle = %d.\n", cat_handle, prog_handle);

    planner_visibility_time.milli = 0;
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(planner_visibility_time.time));

    if (stat == XSTATUS_OK)
    {
        stat = TDATE_GetCurrent(&current_time);
    }
    if (stat == XSTATUS_OK)
    {
        time_comp_res = TDATE_Compare(current_time, planner_visibility_time);
    }
    if ( (stat == XSTATUS_OK) && (time_comp_res >= 0) )
    {
        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
        if (stat == XSTATUS_OK)
        {
            stat = XSIGNUP_GetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, &play_flags);
			 if (stat == XSTATUS_OK){
            planner_flags = planner_flags | play_flags;
            stat = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags);
			}
			else if (stat == E_XSIGNUP_INVALID_HANDLE) {  /*  in the scenario (NDSqc00136967) we got here with error 175 = E_XSIGNUP_INVALID_HANDLE -
															which can happen in rare cases where signup doesn't exist, so we set stat to X_OK*/
				XDEBUG_ERROR_2(0u, "prog %d belongs to a non existing signup will set stat:0x%x as OK! \n",prog_handle,stat);
				stat = XSTATUS_OK;
			}

            XDEBUG_LOW_REPORT_2(0u, "Planner flags is set to on demand for prog %d,0x%x.\n", prog_handle,stat);
        }
    }
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	MIL_LOG_1(stat,XPUSH_LIFE_CYCLE_RECORING_ENDED__PROGRAM_HANDLE_d,prog_handle);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
    XDEBUG_HIGH_REPORT_1(0u, "End. stat = %d.\n", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XBOOL PVOD_LC_IsMsg (_in_ XMSG *msg)
{
    XBOOL is_lc_msg = XFALSE;

    if (msg->type == PVODLC_MSG_TYPE_LC_EXPIRED)
    {
        is_lc_msg = XTRUE;
    }

    return is_lc_msg;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_HandleMsg (_in_ XMSG *msg)
{
    XSTATUS stat = XSTATUS_OK;

    if (msg->type == PVODLC_MSG_TYPE_LC_EXPIRED)
    {
        stat = PVOD_LC_Reset(XFALSE);
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_DisconnectProgram (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(PVOD_LC_DisconnectProgram)

    XTIME   current_time = {0,0};
    XTIME   exp_time     = {0,0};
    XBOOL   dummy = XTRUE;
    XSIGNUP_OBJ *this;
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_HIGH_REPORT_2(0u, "Start. cat_handle = %d, prog_handle = %d.\n", cat_handle, prog_handle);

    this = XSIGNUP_GetThis ();

    stat = TDATE_GetCurrent(&current_time);

    if (stat == XSTATUS_OK)
    {
        exp_time.time = current_time.time;
        exp_time.milli = 0;
        stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, exp_time.time);
    }
    if (stat == XSTATUS_OK)
    {
        stat = LC_UpdateWinChange(cat_handle, prog_handle, this->internal_signup_handle,
                E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, current_time, &dummy, &exp_time);
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_CheckValidExpiration (_in_out_ XTIME *pExp_time)
{
    XDEBUG_DEFINE_FUNC(PVOD_LC_CheckValidExpiration)

    XTIME   current_time = {0,0};
    XTIME   max_exp_time = {0,0};
    XULONG  max_exp_duration_part = (XULONG)PARTIAL_EXP_DURATION_IN_MILLI;  /* See patch bellow */
    int     time_comp_res;
    int     i = 0;
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_HIGH_REPORT_1(0u, "Start. pExp_time = %d.\n", pExp_time->time);

    stat = TDATE_GetCurrent(&current_time);

    if (stat == XSTATUS_OK)
    {
        max_exp_time.time = current_time.time;
        max_exp_time.milli = current_time.milli;
        /* Barak&Roee: A patch to add MAX_EXP_DURATION days duration which is
			too long for LONG type (become minus) -
			Therefore instead of MAX_EXP_DURATION duration we will add 
			PARTIAL_EXP_DURATION_IN_MILLI divided to PARTIAL_EXP_MULITPLIER, PARTIAL_EXP_MULITPLIER times */
        for (i = 0; i < PARTIAL_EXP_MULITPLIER ; i++)
        {
            max_exp_time = TDATE_Add(max_exp_time, max_exp_duration_part);
       			XDEBUG_LOW_REPORT_3(0u, "loop %d Adding %u max_exp_time=%d", 
				i, max_exp_duration_part, max_exp_time);
        }
        time_comp_res = TDATE_Compare(*pExp_time, max_exp_time);
    }
    if ( (stat == XSTATUS_OK) && (time_comp_res >= 0) )
    {
        pExp_time->time = max_exp_time.time;
        pExp_time->milli = max_exp_time.milli;
        XDEBUG_LOW_REPORT_1(0u, "pExp_time is over MAX_EXPIRATION days - changed to %d.\n", pExp_time->time);
    }

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_CheckIfVisabilityUpdates ( _in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                _in_ XSIGNUP_HANDLE signup_handle,
												_in_ XTIME update_vis_time,
												_out_ XTIME *pVis_time)
{
    XDEBUG_DEFINE_FUNC(PVOD_LC_CheckIfVisabilityUpdates)

	XTIME   planner_visibility_time = {0,0};
    XTIME   current_time            = {0,0};
    XULONG  planner_flags;
    XULONG  play_flags;
 
    XSTATUS stat = XSTATUS_OK;
#ifdef TYPE_TO_STRING_ON
	XSTATUS debug_stat=X_OK;
	XUCHAR time_str [TIME_STR_SIZE];
#endif
	/*set default to illegla value*/
    pVis_time->time=update_vis_time.time;
	pVis_time->milli=update_vis_time.milli;

    planner_visibility_time.milli = 0;
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(planner_visibility_time.time));

    if (stat == XSTATUS_OK)
    {
        stat = TDATE_GetCurrent(&current_time);
    }
    

#ifdef TYPE_TO_STRING_ON
	if (stat==X_OK){
		if (debug_stat==X_OK){
			debug_stat=TYPE2STR_Xtime (current_time,time_str);
		}
		XDEBUG_LOW_REPORT_2(0u, "current[%s][0x%x]\n",time_str,debug_stat);
		if (debug_stat==X_OK){
			debug_stat=TYPE2STR_Xtime (update_vis_time,time_str);
		}
		XDEBUG_LOW_REPORT_2(0u, "update[%s][0x%x]\n",time_str,debug_stat);
		if (debug_stat==X_OK){
			debug_stat=TYPE2STR_Xtime (planner_visibility_time,time_str);
		}
		XDEBUG_LOW_REPORT_2(0u, "planner[%s][0x%x]\n",time_str,debug_stat);
	}
#endif
	/*removed by Yaron Sternbach as it is never used */
/*
	if (stat == XSTATUS_OK)
    {
        time_comp_res = TDATE_Compare (update_vis_time, current_time);
    }
*/
	if (stat == XSTATUS_OK) {
        stat = XSIGNUP_GetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, &play_flags);
    }
	if (stat==X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
	}
	XDEBUG_LOW_REPORT_4(0u, "planner vis:%d,signup vis:%d,flags:%x,0x%x\n",planner_flags,play_flags,(planner_flags & play_flags) ,stat);
	/*only if update is in future but contnent already visible don't update*/
    if(stat == XSTATUS_OK) {
		if ( (planner_flags & play_flags) !=0) {
			pVis_time->time=planner_visibility_time.time;
			pVis_time->milli=planner_visibility_time.milli;
			XDEBUG_LOW_REPORT_0(0u, "flag is visible->don't change\n");
		}
		else {
			pVis_time->time=update_vis_time.time;
			pVis_time->milli=update_vis_time.milli;
			XDEBUG_LOW_REPORT_0(0u, "flag is not visible->change\n");
		}
	}
	
#ifdef TYPE_TO_STRING_ON
	if (stat==X_OK){
		if (debug_stat==X_OK){
			debug_stat=TYPE2STR_Xtime ((*pVis_time),time_str);
		}
		XDEBUG_LOW_REPORT_2(0u, "new:[%s][0x%x]\n",time_str,debug_stat);
	}

	if (stat==X_OK){
		if ( ((planner_flags & play_flags) ==0) && 
			(TDATE_Diff (current_time,update_vis_time)>0) &&
			(TDATE_Diff (planner_visibility_time,current_time)>0)){
			XDEBUG_LOW_REPORT_0(0u, "flag moved back\n");
		}
	}
#endif

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS PVOD_LC_CheckVisibilityUpdate ( _in_ XCATHANDLE cat_handle,
                                                _in_ XPROGHANDLE prog_handle,
                                                _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                                _in_ XSIGNUP_HANDLE signup_handle)
{
    XDEBUG_DEFINE_FUNC(PVOD_LC_CheckVisibilityUpdate)


    XTIME   planner_visibility_time = {0,0};
    XTIME   current_time            = {0,0};
    int     time_comp_res;
    XULONG  planner_flags;
    XULONG  play_flags;
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_HIGH_REPORT_2(0u, "Start. cat_handle = %d, prog_handle = %d.\n", cat_handle, prog_handle);

    planner_visibility_time.milli = 0;
    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(planner_visibility_time.time));

    if (stat == XSTATUS_OK)
    {
        stat = TDATE_GetCurrent(&current_time);
    }
    if (stat == XSTATUS_OK)
    {
        time_comp_res = TDATE_Compare(planner_visibility_time, current_time);
    }
	/*if planner time is in future-update visability time.
	else- don't*/
    if ( (stat == XSTATUS_OK) && (time_comp_res >= 0) )
    {
        stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
        if (stat == XSTATUS_OK)
        {
            stat = XSIGNUP_GetPropNumber(signup_list_handle, signup_handle, E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, &play_flags);
        }
        if ( (stat == XSTATUS_OK) && ( (planner_flags & play_flags) != 0 ) )
        {
            planner_flags = planner_flags & ~(play_flags);
            stat = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags);
            XDEBUG_LOW_REPORT_1(0u, "Visibility for prog %d was shut down.\n", prog_handle);
        }
    }

    XDEBUG_HIGH_REPORT_1(0u, "End. stat = %d.\n", stat);
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
	MIL_LOG_1(stat,XPUSH_LIFE_CYCLE_VISIBILITY_WINDOW_UPDATE__PROGRAM_HANDLE_d,prog_handle);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LC_SetExpiration(_in_ XTIME next_expiry_time)
/*!<
  \Description: Calculates the next expiration time for life cycle and set an alarm for it
  \Parameters: next_expiry_time - the nearest visibility/expiration_start/expiry time in pvod catalog
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
 {
    XDEBUG_DEFINE_FUNC(LC_SetExpiration)

    XTIME   current_time = {0,0};
    XSTATUS stat = XSTATUS_OK;

    XDEBUG_HIGH_REPORT_1(0u, "Start. next_expiry_time = %d.\n", next_expiry_time.time);

    stat = TDATE_GetCurrent(&current_time);

    if (stat == XSTATUS_OK)
    {
        LC_Alarm.milli = MIN( MAX( MIN_DURATION_IN_MILLI, TDATE_Diff(next_expiry_time, current_time) ), ONE_HOUR_IN_MILLI );
        LC_Alarm.repeat = XFALSE;
        LC_Alarm.timer_proc = LC_Expired;
        LC_Alarm.userdata = XNULL;

        stat = ALARM_SetREL(&LC_Alarm);
    }

    XDEBUG_HIGH_REPORT_2(0u, "End. Next LC iteration at %d, stat = %d.\n", LC_Alarm.milli, stat);

    return stat;
 }


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LC_ScanAndUpdate(_out_ XTIME *pMin_expiry_time, _in_ XBOOL is_signup_locked)
/*!<
  \Description: Scan the pvod DB and updates the relevant properties when needed
  \Parameters: pMin_expiry_time - the nearest visibility/expiration_start/expiry time in pvod catalog
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
 {
    XDEBUG_DEFINE_FUNC(LC_ScanAndUpdate)

    XCATHANDLE  cat_handle;
    XPROGHANDLE prog_handle;
    XSIGNUP_LIST_HANDLE signup_list_handle;
    XTIME       current_time    = {0,0};
    XBOOL       is_win_changed = XTRUE;
    XULONG      num_items_in_cat = 0;
    XLONG       i = 0;
	XSIGNUP_OBJ *this;
    XSTATUS     stat = XSTATUS_OK;
    XSTATUS             signup_lock_stat = XSTATUS_ERROR;
    XSTATUS     cat_lock_stat = XSTATUS_ERROR;

    XDEBUG_HIGH_REPORT_0(0u, "Start.\n");

    this = XSIGNUP_GetThis ();
    cat_handle = this->pvr_xpush_client_handle;
    signup_list_handle = this->internal_signup_handle;

	/*don't lock if already locked,
	if locked changed status to ok*/
    if (!is_signup_locked)
    {
        signup_lock_stat = XSIGNUP_WriteLock (signup_list_handle);
	}
	else {
		signup_lock_stat = X_OK;
	}

    if ( (signup_lock_stat != XSTATUS_OK ) && ( stat == XSTATUS_OK) )
    {
        stat = signup_lock_stat;
    }

    if (stat == XSTATUS_OK)
    {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    }
    if ( (cat_lock_stat != XSTATUS_OK ) && ( stat == XSTATUS_OK) )
    {
        stat = cat_lock_stat;
    }

    if (stat == XSTATUS_OK)
    {
        stat = TDATE_GetCurrent(&current_time);
    }

    if (stat == XSTATUS_OK)
    {
        *pMin_expiry_time = TDATE_Add(current_time, MAX_DURATION_IN_MILLI);

        stat = XCATALOG_GetNumItems(cat_handle, &num_items_in_cat);
	}

    if ( (stat == XSTATUS_OK) && (num_items_in_cat > 0) )
    {
        for (i = num_items_in_cat-1 ; i >= 0 ; i--)
        {
            stat = XCATALOG_GetItem(cat_handle, &prog_handle, (XULONG)i);
            XDEBUG_HIGH_REPORT_2(0u, "index = %d, prog_handle = %d.\n", i, prog_handle);

            if (stat == XSTATUS_OK)
            {
                stat = LC_UpdateWinChange(cat_handle, prog_handle, signup_list_handle,
                        E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, current_time, &is_win_changed, pMin_expiry_time);
            }

            if ( (stat == XSTATUS_OK) && (is_win_changed != XTRUE))
            {
                stat = LC_UpdateWinChange(cat_handle, prog_handle, signup_list_handle,
                        E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME, current_time, &is_win_changed, pMin_expiry_time);

                if (stat == XSTATUS_OK)
                {
                    stat = LC_UpdateWinChange(cat_handle, prog_handle, signup_list_handle,
                            E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, current_time, &is_win_changed, pMin_expiry_time);
                }
            }
        }
    }

    if (cat_lock_stat == XSTATUS_OK)
    {
        cat_lock_stat = XCATALOG_Unlock(cat_handle);
    }
    if ( (cat_lock_stat != XSTATUS_OK) && (stat == XSTATUS_OK) )
    {
        stat = cat_lock_stat;
    }

    if ( (!is_signup_locked) && (signup_lock_stat == XSTATUS_OK) )
    {
        signup_lock_stat = XSIGNUP_WriteUnlock (signup_list_handle);
	}
    if ( (signup_lock_stat != XSTATUS_OK ) && ( stat == XSTATUS_OK) )
    {
        stat = signup_lock_stat;
    }

    XDEBUG_HIGH_REPORT_3(0u, "End. pMin_expiry_time = %d, lock_stat = %d, stat = %d.\n", pMin_expiry_time->time, cat_lock_stat, stat);

    return stat;
 }


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LC_Expired(_in_ ALARM_REL *pLc_alarm)
/*!<
  \Description: LC_Alarm callback
  \Parameters: pLc_alarm - prototype parameter - no real meaning in this case
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XMSG        msg;
    XSTATUS     stat = XSTATUS_OK;

    msg.msg_class = XPUSHSEQ_NOTIFY_CLASS;
    msg.type = PVODLC_MSG_TYPE_LC_EXPIRED;

    stat = XPUSHSEQ_Notify(&msg);
    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS LC_UpdateWinChange( _in_    XCATHANDLE      cat_handle,
                                    _in_    XPROGHANDLE     prog_handle,
                                    _in_    XSIGNUP_LIST_HANDLE signup_list_handle,
                                    _in_    E_XCATALOG_PROP win_prop,
                                    _in_    XTIME           current_time,
                                    _out_   XBOOL           *pIs_win_changed,
                                    _out_   XTIME           *pMin_exp_time  )
/*!<
  \Description: Update relevant properties when entering a new LC window
  \Parameters:
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(LC_UpdateWinChange)

    XSIGNUP_HANDLE  signup_handle;
    XTIME       win_change_time = {0,0};
    int         time_comp_res;
    XULONG      planner_flags;
    XULONG          play_flags;
    XBOOL       is_in_exp_win;
    XULONG      event_status;
    XSTATUS     stat = XSTATUS_OK;

    XDEBUG_HIGH_REPORT_3(0u, "Start. prog_handle = %d, property = %d, current_time = %d.\n", prog_handle, win_prop, current_time.time);

    *pIs_win_changed = XFALSE;

    win_change_time.milli = 0;

    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, win_prop, &(win_change_time.time));
    XDEBUG_HIGH_REPORT_1(0u, "win_change_time = %d.\n", win_change_time.time);

    if (stat == XSTATUS_OK)
    {
        time_comp_res = TDATE_Compare(current_time, win_change_time);
    }

    if ( (stat == XSTATUS_OK) && (time_comp_res >= 0) )
    {
        *pIs_win_changed = XTRUE;

        switch(win_prop)
        {
            case E_XCATALOG_PROP_PVOD_EXPIRATION_TIME:
                stat = XCATALOG_SetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, XFALSE);

                if (stat == XSTATUS_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                            E_XCATALOG_PROP_SIGNUP_HANDLE_ID, &(signup_handle.id));
                }
                if (stat == XSTATUS_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                            E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG *)&(signup_handle.row));
                }
                if (stat == XSTATUS_OK)
                {
                    stat = XSIGNUP_GetPropNumber(signup_list_handle, signup_handle,
                            E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, &play_flags);
                }
                if (stat == XSTATUS_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);
                }
                if (stat == XSTATUS_OK)
                {
                    planner_flags = planner_flags & ~(play_flags);
                    stat = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags);
                }
                if (stat == XSTATUS_OK)
                {
                    stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,
                            E_XCATALOG_PROP_SIGNUP_HANDLE_ID, XSIGNUP_ILLEGAL_ID);
                }
                if (stat == XSTATUS_OK)
                {
                    stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,
                            E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, XSIGNUP_ILLEGAL_ROW);
                }

		        XDEBUG_LOW_REPORT_1(0u, "Program[%d] is been expired.\n", prog_handle);
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
				MIL_LOG_1(stat,XPUSH_LIFE_CYCLE_WINDOW_UPDATE_PROGRAM_EXPIRED__PROGRAM_HANDLE_d,prog_handle);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
                break;

            case E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME:
                stat = XCATALOG_GetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, &is_in_exp_win);

                if ( (stat == XSTATUS_OK) && (is_in_exp_win != XTRUE) )
                {
                    	
					XDEBUG_LOW_REPORT_1(0u, "Program[%d] enters expiry window.\n", prog_handle);
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
                	MIL_LOG_1(stat,XPUSH_LIFE_CYCLE_WINDOW_UPDATE_ENTER_EXPIRY_WINDOW__PROGRAM_HANDLE_d,prog_handle);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
					stat = XCATALOG_SetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, XTRUE);
                }
	
                break;

            case E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME:
                stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, &planner_flags);

                if (stat == XSTATUS_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                            E_XCATALOG_PROP_SIGNUP_HANDLE_ID, &(signup_handle.id));
                }
                if (stat == XSTATUS_OK)
                {
                    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
                            E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG *)&(signup_handle.row));
                }
                if (stat == XSTATUS_OK)
                {
                    stat = XSIGNUP_GetPropNumber(signup_list_handle, signup_handle,
                            E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS, &play_flags);
                }

                if ( (stat == XSTATUS_OK) && !(planner_flags & play_flags) )
                {

				    XDEBUG_LOW_REPORT_1(0u, "Program[%d] enters visibility window.\n", prog_handle);
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
					MIL_LOG_1(stat,XPUSH_LIFE_CYCLE_WINDOW_UPDATE_ENTER_VISIBILITY_WINDOW__PROGRAM_HANDLE_d,prog_handle);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
                    stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_EVENT_STATUS, &event_status);
                    if( (stat == XSTATUS_OK) && (event_status == E_XEVENT_STAT_RECORDED) )
                    {
									
                        XDEBUG_LOW_REPORT_1(0u, "Program[%d] has been recoeded successfully.\n", prog_handle);
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
						MIL_LOG_1(stat,XPUSH_LIFE_CYCLE_WINDOW_UPDATE_RECORDED_SUCCESSFULLY__PROGRAM_HANDLE_d,prog_handle);
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
						planner_flags = planner_flags | play_flags;
                        stat = XCATALOG_SetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, planner_flags);
                    }
                }

                break;

            default:
                stat = XSTATUS_PARAM_ERROR;
                XDEBUG_ERROR_1(0u, "Property[%d] is not suitable.\n", win_prop);
                break;
        }
    }
    else
    {
        if (stat == XSTATUS_OK)
        {
            time_comp_res = TDATE_Compare(*pMin_exp_time, win_change_time);
        }
        if ( (stat == XSTATUS_OK) && (time_comp_res > 0) )
        {
            pMin_exp_time->time = win_change_time.time;
            pMin_exp_time->milli = win_change_time.milli;
        }
    }

    XDEBUG_HIGH_REPORT_3(0u, "End. pIs_win_changed = %d, pMin_exp_time = %d, stat = %d.\n", *pIs_win_changed, pMin_exp_time->time, stat);

    return stat;
}

#endif /*XPUSH_CONFIG_PVOD*/
