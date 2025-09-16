/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Management of PSC expiration time feature.
	 Expired programs can be either PPV events or other events that a PSC client
	 had set a time for their expiration.
	 The expiration time is set by setting the property E_XCATALOG_PROP_EXPIRATION_TIME for that event.
	 If this property is set to 0, that means this program never expires.

  ===========================================================================
  VSS file:    $Workfile: Expiry.c $    $Revision: 26 $
  VSS last change:    $Author: Dtoubian $    $Date: 4/14/04 5:31p $    $Modtime: 4/14/04 4:30p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h"
#include "pscser_common.h"

/* project include files */
#include "xinfo.h"
#include "ctlg.h"
#include "event.h"
#include "xca.h"
#include "ppvman.h"
#include "xca_purchase.h"
#include "caconvert.h"
#include "xutils.h"
#include "expiry.h"
#include "mil_xtv_pscm_milestones.h"
#include "mil_debug_api.h"
#include "xinit_int.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

typedef struct _expiry_obj
{
    XCATHANDLE cat_handle;
    ALARM_ABS alarm;
    XPROGRAM_ID next_expired;
    XBOOL alarm_on;
}
EXPIRY_OBJ;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XPSCHED)

static EXPIRY_OBJ Expiry;

static XBOOL ExpiryIsEnabled = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS EXPIRY_CheckReCalcExpiry (_in_ XCATHANDLE cat_handle,
                                     	_in_ XPROGHANDLE prog_handle,
										 _out_ XBOOL * ok_to_proceed_del );

PRVFUNC XSTATUS EXPIRY_FindNextExpired (XPROGHANDLE *prog_handle _out_);

PRVFUNC XLONG EXPIRY_SortExpired ( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2);

PRVFUNC XBOOL EXPIRY_FilterExpired (XCATHANDLE cat_handle,   /* NEW DB */
                                    XPROGHANDLE prog_handle);

PRVFUNC XSTATUS EXPIRY_SetAlarm(XPROGHANDLE prog_handle _in_);

PRVFUNC XSTATUS EXPIRY_AlarmCallback (ALARM_ABS *alarm _in_);

PRVFUNC XSTATUS EXPIRY_HandleExpired(XPROGRAM_ID prog_id);

PRVFUNC XSTATUS EXPIRY_IsExpirationTimePassed (XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XBOOL *is_expired);
#ifdef XTVSER_RECALC_EXPIRY
PRVFUNC XSTATUS EXPIRY_IsFEDPassed (XCATHANDLE cat_handle,
        									XPROGHANDLE prog_handle,
        									XBOOL *is_fed_passed);
#endif


PRVFUNC XSTATUS EXPIRY_getHandle (XCATHANDLE *cat_handle);

PRVFUNC XSTATUS EXPIRY_GetExpirationTime( XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle,
									   XTIME* pExpirationTime);

PRVFUNC XSTATUS EXPIRY_updateAllExpirationTime (void);
PRVFUNC XSTATUS EXPIRY_RefreshAndUpdate(void);

PRVFUNC XSTATUS EXPIRY_Enable(void);

PRVFUNC XSTATUS EXPIRY_Disable(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_Term(void)
{
    XDEBUG_DEFINE_FUNC(EXPIRY_Term)

	XDEBUG_APIENTER_0(0u, "started");

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", X_OK);

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(EXPIRY_EnterMode)

	XSTATUS stat = XSTATUS_OK;
			
	if ((mode & (E_XMODE_PVR|E_XMODE_PDL))==0) 
	{
		if (ExpiryIsEnabled == XTRUE) 
		{
			if (action == E_XMODE_ACTION_RUN) 
			{
				stat = EXPIRY_Disable();
				XERR_GO(stat == XSTATUS_OK);
			}
		}
	} 
	else /* one of the modes requiring XQuota is ON */
	{
		if (action == E_XMODE_ACTION_RUN) 
		{
			stat = EXPIRY_Enable();
			XERR_GO(stat == XSTATUS_OK);
		}
	}

XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_3(0u, "mode requested = %d, action = %d, stat = %d", mode, action, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag)
{
	/* temporary patch until merge from Shrek 1 with disk accessibility */
	EXPIRY_Disable();

	return EXPIRY_Update();

}


/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC(EXPIRY_Notify)

  	XSTATUS	stat = X_OK;
  	XMSG msg;

	XDEBUG_HIGH_REPORT_1(0u, "Event = %d", event);

	/* pass notification to the appropriate function according to type of change */
	switch (event) {
		case E_PSC_EVENT_XCA_PURCHASE_ANALYZE_ENDED:
			XDEBUG_HIGH_REPORT_1(0u, "Analyze finished:[%d]\n", pEventData-> xca_purchase_data.prog_id);

    	    msg.XCLASS = PSC_MSG_CLASS;
    	    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_EVENT_EXPIRED;
    	    stat = XTV_SendMessage (&msg);

			break;
		case E_PSC_EVENT_SETUP_GRACE_PERIOD_CHANGED:
			XDEBUG_HIGH_REPORT_0(0u, "Grace period changed\n");

    	    msg.XCLASS = PSC_MSG_CLASS;
    	    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_ALL;
    	    stat = XTV_SendMessage (&msg);

			break;
		case E_PSC_EVENT_CATALOG_PROP_CHANGED:
			if ((pEventData->catalog_data.prop_num == E_XCATALOG_PROP_EXPIRATION_TIME) || 
                            (pEventData->catalog_data.prop_num == E_XCATALOG_PROP_PECM_STATE)) {
				XDEBUG_HIGH_REPORT_0(0u, "E_XCATALOG_PROP_EXPIRATION_TIME or E_XCATALOG_PROP_PECM_STATE changed\n");
		   	    msg.XCLASS = PSC_MSG_CLASS;
    		    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_NEXT;
    			stat = XTV_SendMessage (&msg);
			}
			break;
		
		default:
			break;
  	} /* switch */

	XDEBUG_HIGH_REPORT_1(0u, "Finished with status = %d", (XLONG)stat);

  	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_XCLIENT_Notify(_in_ XCLIENT_notifyParams *params)
{
	XDEBUG_DEFINE_FUNC(EXPIRY_XCLIENT_Notify)
	
	XSTATUS	stat = X_OK;
  	XMSG msg;

	switch (params->reason)
	{
	case E_XDEVMAN_NOTIFY_POWER_STATE_CHANGED:
	case E_XDEVMAN_NOTIFY_ACTIVATION_STATE_CHANGED:
    	    msg.XCLASS = PSC_MSG_CLASS;
			msg.XTYPE = E_PSC_NOTIFY_INTERNAL_EXPIRY_DISK_POWER_CHANGE;
			stat = XTV_SendMessage(&msg);
			break;
		default:
			break;
	}
	return stat;		
}

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_ReceiveMessage(XMSG *msg)
{

    XDEBUG_DEFINE_FUNC(EXPIRY_ReceiveMessage)

    XSTATUS stat = X_OK;
	XBOOL is_time = XFALSE;

	XDEBUG_APIENTER_1(0u, "Message type = %d", msg->XTYPE);

    switch (msg->XTYPE) {
    case E_PSC_NOTIFY_INTERNAL_EVENT_EXPIRED:
        XDEBUG_HIGH_REPORT_1(0u, "Expired:[%d]\n", Expiry.next_expired);
        stat = EXPIRY_HandleExpired(Expiry.next_expired);
        break;
    case E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_ALL:
		/* update expiration time only if time is available */
		stat = XUTIL_IsTimeAvailable (&is_time);
		if ((stat == X_OK) && (is_time == XTRUE)) {
        	XDEBUG_HIGH_REPORT_0(0u, "update all");
        	stat = EXPIRY_updateAllExpirationTime();
		}
        break;
	case E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_NEXT:
        XDEBUG_HIGH_REPORT_0(0u, "got E_PSC_NOTIFY_INTERNAL_EXPIRY_UPDATE_NEXT");
		stat = EXPIRY_Update();
        if (stat == E_PSC_TIME_NOT_AVAILABLE) {
			stat = X_OK;
        }
        break;
	case E_PSC_NOTIFY_INTERNAL_EXPIRY_DISK_POWER_CHANGE:
		stat = EXPIRY_RefreshAndUpdate();
		break;
    default:
        XDEBUG_ERROR_1(0u, "Unknown message type=%d\n", msg->XTYPE);
        break;
    }

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_TimeArrived (void)
{

    XDEBUG_DEFINE_FUNC(EXPIRY_TimeArrived)

    XSTATUS stat = X_OK; /*function status*/

	XDEBUG_APIENTER_0(0u, "started");

    if (stat == X_OK) {
    	stat = EXPIRY_updateAllExpirationTime();
	}
    if (stat == X_OK) {
        stat = EXPIRY_Update();
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_Update(void)
{

    XDEBUG_DEFINE_FUNC(EXPIRY_Update)

    XSTATUS stat = X_OK;
    XBOOL is_time = XFALSE;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_APIENTER_0(0u, "started");

	if (stat == X_OK)
		stat = XUTIL_IsTimeAvailable (&is_time);
	if ((stat == X_OK) && (is_time == XFALSE))
		stat = E_PSC_TIME_NOT_AVAILABLE;

	/* clear previous alarm */
	if ((stat == X_OK) && (Expiry.alarm_on == XTRUE)) {
		ALARM_ClearABS(&Expiry.alarm);
		Expiry.alarm_on = XFALSE;
	}

	if(ExpiryIsEnabled == XTRUE)
	{
		/* Set timer for next program to expire. */
		if (stat == X_OK)
			stat = EXPIRY_FindNextExpired(&prog_handle);
		if ((stat == X_OK) && (prog_handle != XPROGHANDLE_ILLEGAL))
			stat = EXPIRY_SetAlarm(prog_handle);
	}

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS EXPIRY_DeleteExpired(XCATHANDLE cat_handle,
                                     XPROGHANDLE prog_handle,
                                     XBOOL *was_deleted)
{

    XDEBUG_DEFINE_FUNC(EXPIRY_DeleteExpired)

    XSTATUS stat = X_OK;
	XSTATUS cat_lock_stat = X_OK;
#ifdef PSC_DEBUG_ON
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif
    XBOOL is_playing = XFALSE;
	XBOOL is_expired;
	XBOOL ok_to_proceed_del = XTRUE;

	XDEBUG_APIENTER_2(0u, "Catalog handle = 0x%x, Program handle = %d", cat_handle, prog_handle);

	/*catalog lock status*/
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    *was_deleted = XFALSE;
    /* check if past expiration time */
    if (stat == X_OK){
        stat = EXPIRY_IsExpirationTimePassed(cat_handle, prog_handle, &is_expired);
	}

    /* don't delete currently playing program -
		it will be deleted after playback was stopped. */
    if ((stat == X_OK) && (is_expired == XTRUE)){
        is_playing = EVENT_InPlayingState(cat_handle, prog_handle);
    }

	/***** new PFD - should be after checking the EXPIRY_IsExpirationTimePassed */
	if ( (stat == X_OK) && (is_expired == XTRUE) && (is_playing == XFALSE) ){

		stat = EXPIRY_CheckReCalcExpiry ( cat_handle,prog_handle, &ok_to_proceed_del );
		/* if the dates will be recalc a new alarm will be triggered (internaly) -
			and in this task no delete will be done. */

		if ( stat != X_OK && stat != XSTATUS_ASYNCHRONOUS ){
			/** ///???
				if we had any kind of error during re calc of expiration time we delete
			**/
			ok_to_proceed_del = XTRUE;
			stat = X_OK;
		}
	}
	/*****/

	XDEBUG_HIGH_REPORT_5(0u, "about to decide if to del prog_id= %d, is_expired= %d, is_playing= %d, ok_to_proceed_del= %d. stat = %d.",
			prog_id,is_expired,is_playing,ok_to_proceed_del,stat);

	/* actual delete program. */
    if ( (stat == X_OK) && (is_expired == XTRUE)
			&& (is_playing == XFALSE) && (ok_to_proceed_del == XTRUE) ) {
/*CQ464136*/
#ifdef PSC_DEBUG_ON
		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id); /* for debug */
#endif
        if (stat == X_OK) {
            XDEBUG_HIGH_REPORT_1(0u, "DeleteInt prog_handle=%d \n", prog_handle);
            stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle,
#ifdef XTVSER_AVOID_CA_DEL_STRATEGY
				E_DEL_STRATEGY_CANCEL_SRB | E_DEL_STRATEGY_DELETE_CONTENT);
#else
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB | E_DEL_STRATEGY_DELETE_CONTENT);
#endif
            if ((stat == W_CATALOG_WAIT_STOP_RECORD) || (stat == W_CATALOG_WAIT_STOP_PLAY)) {
                stat = X_OK;
            }
            if (stat == X_OK) {
                XDEBUG_HIGH_REPORT_1(0u, "Program was deleted prog_id=%d\n", prog_id);
				MIL_LOG_1(stat, EVENT_WAS_EXPIRED__PROG_ID_d, prog_id); 

                *was_deleted = XTRUE;
            }
        }
    }
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_APIEXIT_1(0u, "Finished with status = %d", (XLONG)stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_updateAllExpirationTime (void)
/*!<
  \Description: Update expiration time for all events in the catalog.
  \Parameters:
      \- void
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_updateAllExpirationTime)
    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR;                 /*catalog lock status*/
    XSTATUS handle_stat = X_ERROR;                 /*catalog program handle status*/
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG i = 0;
	XULONG num_items = 0;

	/* obtain catalog handle, use general handle because sort and filter of expiry are related to expiration data and lock it */
	if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle, &num_items);

	for ( i=0; i< num_items; i++) {
    	if (stat == X_OK)
        	handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
    	if ((handle_stat != X_OK) && (stat == X_OK))
        	stat = handle_stat;
		/* need to recalc expiration date for all programs in case they get in and out of expiration filter */
		if (stat == X_OK) {
			stat = XCATALOG_CalculateExpirationDate (cat_handle, prog_handle);
		}
    	/*free program handle*/
    	if (handle_stat == X_OK)
        	handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    	if ((handle_stat != X_OK) && (stat == X_OK))
        	stat = handle_stat;
	}

	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_HIGH_REPORT_1(0u, "return stat= %d.",stat);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_CheckReCalcExpiry (_in_ XCATHANDLE cat_handle,
                                     	_in_ XPROGHANDLE prog_handle,
										 _out_ XBOOL * ok_to_proceed_del )
/*!<
  \Description: Find next program that expires.
  \Parameters:
      \- prog_id : ID of next to expire program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_CheckReCalcExpiry)
    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_OK;                 /*catalog lock status*/

	XUSHORT	ca_data_length = 0;
	XBOOL	purchased = XFALSE; /* had_already_ca_handle */
	XBOOL	re_calc_exp_time = XFALSE;
	XBOOL	is_analyzing = XFALSE;
	XBOOL	is_purchase_info_valid = XFALSE;
#ifdef XTVSER_RECALC_EXPIRY
	XBOOL	is_fed_passed = XFALSE;
#endif
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
	XDATA	pips_data = {0,0};
	/*Making it static to reduce stack usage*/
	static unsigned char purchase_data_array [MW_MAX_PURCHASE_DATA_SIZE];

	(* ok_to_proceed_del) = XTRUE;

    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;


	/* check if event is purchased */
	if (stat == X_OK){
		stat = XCATALOG_GetProgramId (cat_handle,prog_handle,&prog_id);
	}
	if (stat == X_OK) {
		stat = XCATALOG_GetPropShort(cat_handle,prog_handle,
			E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, &ca_data_length);
	}
	if (stat == X_OK && ca_data_length > 0 ) {
		purchased = XTRUE;  /* had_already_ca_handle == purchased already */
	}

	/* check if need to recalc expiration dates */
	if (stat == X_OK){
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,
						E_XCATALOG_PROP_RECALC_EXPIRATION_TIME,&re_calc_exp_time );
	}

	

#ifdef XTVSER_RECALC_EXPIRY
	if(stat == X_OK){
		stat = EXPIRY_IsFEDPassed(cat_handle,prog_handle,&is_fed_passed);
	}
	if (	(stat == X_OK)
			/* && (Event is PPV or RENT) */
			//&& ( purchased /* || (purchased && is_re_purchasable) */ )  /*We check for MED in case FECM is set*/
			&& ( re_calc_exp_time == XTRUE ) && (is_fed_passed == XFALSE)  )/* Dont query any data from verifier in case FED has passed*/

#else
	if (	(stat == X_OK)
			/* && (Event is PPV or RENT) */
			&& ( !purchased /* || (purchased && is_re_purchasable) */ )  /* not bought */
			&& ( re_calc_exp_time == XTRUE )      )
#endif
	{

		stat = XCA_PURCHASE_IsAnalyzing (prog_id, &is_analyzing);

		if( ! is_analyzing ) {

			if (stat == X_OK){
				stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
					E_XCATALOG_PROP_PURCHASE_PACKET_VALID, &is_purchase_info_valid);
			}
			if ( (stat == X_OK) && (is_purchase_info_valid) ){

				pips_data.length = MW_MAX_PURCHASE_DATA_SIZE;
				pips_data.data = purchase_data_array;
					/* we could put it on Stack because the XCA_PURCHASE_AnalyzePurchase
						will put the data on here memory synchrony */
				stat = XCATALOG_GetPropData (cat_handle, prog_handle,
						E_XCATALOG_PROP_PURCHASE_PACKETS,&pips_data);
			}

			/* analyze the packet and recalc expiry date: */
			if ( (stat == X_OK) && (is_purchase_info_valid) ){
				XDEBUG_HIGH_REPORT_1(0u, "analyzing bundle (prog_id:%d) before del for recalc of expiry dates.",prog_id);
				stat = XCA_PURCHASE_AnalyzePurchaseData( pips_data.data,
												F_XCA_PURCHASE_ANALYZE_ACTION_UPDATE_DATES, /* action */
												prog_id);
				/* is the expiry date was touched - an alarm will set on,
					we can't guarantee that (errors etc.) so we also need an
					alarm here. */
			}
		} else { /* if in the middle of analyzing  */
			XDEBUG_HIGH_REPORT_1(0u, "in the middle of analyzing bundle (prog_id:%d).",prog_id);
			/* nothing special */
		}

		/* we are now just started or in middle of analyzing */
		/* any way - we don't want to delete yet, let's wait */
		(* ok_to_proceed_del) = XFALSE;

		if (stat == X_OK){
			stat = XSTATUS_ASYNCHRONOUS;
		}

		/* we will receive an notify when the analyzing is done */

	} else { /* the event is purchased OR was recalced already - don't change old behaviour */
		XDEBUG_HIGH_REPORT_1(0u, "the event (prog_id:%d) is purchased OR was recalced already - don't change old behaviour.",prog_id);
		(* ok_to_proceed_del) = XTRUE;
	}


	if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_HIGH_REPORT_2(0u, "return stat= %d, *ok_to_proceed_del= %d.",stat,(* ok_to_proceed_del) );

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_FindNextExpired (XPROGHANDLE *prog_handle _out_)
/*!<
  \Description: Find next program that expires.
  \Parameters:
      \- prog_handle : Program handle of next to expire program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_FindNextExpired)

    XCATHANDLE cat_handle;
    XSTATUS stat = X_OK; /*status of function*/
    XSTATUS handle_stat = X_ERROR; /*program handle status*/

    *prog_handle = XPROGHANDLE_ILLEGAL;
    cat_handle = XCATHANDLE_ILLEGAL;

    if (stat == X_OK) {
        stat = EXPIRY_getHandle (&cat_handle);
    }
    /*find first program by expiration time sort*/
    if (stat == X_OK)
        handle_stat = XCATALOG_GetItem (cat_handle, prog_handle, 0);
    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

	/*Check whether the program is in the filter*/
	/*
	*CQ1108191 - When the recording resumes for a push event, expiration time is set to zero, and thus it falls out of filter.
	*Filter called here explicitly as the change is not yet commited.
	*/
	if ((stat == X_OK) && !(EXPIRY_FilterExpired(cat_handle, *prog_handle)))
		*prog_handle = XPROGHANDLE_ILLEGAL;
	
    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;

    /*if no program was found,prog id would be illegal*/
    if (handle_stat == W_CATALOG_NO_INDEX) {
        XDEBUG_LOW_REPORT_0(0u, "MK@NDS:EXPIRY_FindNextExpired:no program to set for expiration\n");
        stat = X_OK;
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_GetExpirationTime( XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle,
									   XTIME* pExpirationTime)
/*!<
  \Description: Get expiration time for the given event.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- pExpirationTime :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(EXPIRY_GetExpirationTime)

	XSTATUS stat = X_OK;
	XBOOL conversion_required = XFALSE;

	pExpirationTime->milli = 0;
	pExpirationTime->time = 0;

	if(stat == X_OK)
	{
	    stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_EXPIRATION_TIME, &(pExpirationTime->time));
	}

	if(pExpirationTime->time != BAD_EXPIRATION_DATE)
	{
		if(stat == X_OK)
		{
			stat = CACONVERT_GetConversionRequired(cat_handle, prog_handle, &conversion_required);
		}
		if((stat == X_OK) && (conversion_required == XTRUE))
		{
			stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_FED, &(pExpirationTime->time));
		}
	}


	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG EXPIRY_SortExpired ( XCATHANDLE cat_handle,
								  XPROGHANDLE progHandle1,
								  XPROGHANDLE progHandle2)
/*!<
  \Description: Sort catalog by expiration date.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_SortExpired)

    XTIME expiration_date1, expiration_date2;
    XPROGRAM_ID progId1, progId2;		/*programs id's*/
    XSTATUS stat1 = X_OK, stat2 = X_OK ;

    XCATALOG_GetPropNumber (cat_handle, progHandle1,
		E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&progId1);
    XCATALOG_GetPropNumber (cat_handle, progHandle2,
		E_XCATALOG_PROP_PROGRAM_ID, (XULONG *)&progId2);
    if (progId1 == progId2) /*same program*/
        return 0;

    expiration_date1.milli = 0;
    expiration_date2.milli = 0;

	stat1 = EXPIRY_GetExpirationTime(cat_handle, progHandle1, &expiration_date1);
	stat2 = EXPIRY_GetExpirationTime(cat_handle, progHandle2, &expiration_date2);

    /* If I can't read one's time ,it is to be last
      and if I can't read both I preserve the order*/
    if (stat2 != X_OK)
        return -1;
    if (stat1 != X_OK)
        return 1;

    /* Now ,I'm sure both times acquired normally : */
    /* return the right order if no equality */
    if (TDATE_Compare (expiration_date1, expiration_date2) != 0)
        return TDATE_Compare (expiration_date1, expiration_date2);
    /* If all equals, sort by program ids */
    if (progId1 < progId2) {
        return -1;
    }
    return 1;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL EXPIRY_FilterExpired (XCATHANDLE cat_handle,    /* NEW DB */
                                    XPROGHANDLE prog_handle)
/*!<
  \Description: Filter all events with valid expiration date.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_FilterExpired)
    XSTATUS stat = XSTATUS_OK;
    XBOOL is_playing, is_del, is_temp, is_available, is_accessible;
    XTIME expiration_date;
    XUCHAR updates;
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XUCHAR purchased_offer_type = (XUCHAR)0;
    
    expiration_date.time = XCATALOG_EXP_DATE_DEFAULT;

	EXPIRY_GetExpirationTime(cat_handle, prog_handle, &expiration_date);
    /* programs with non-valid expiration date are removed. */
    if (expiration_date.time == XCATALOG_EXP_DATE_DEFAULT)
        return XFALSE;
    /* program currently playing are not included -
		to handle cases of expired programs currently playing -
		avoid attempting to delete them in a loop. */
    is_playing = EVENT_InPlayingState(cat_handle, prog_handle);
    if (is_playing == XTRUE)
        return XFALSE;

    /*josie added for 2377271 - added for Buy to Own Feature*/

    stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
            E_XCATALOG_PROP_PURCHASED_OFFER_TYPE, &purchased_offer_type);
    if((XSTATUS_OK == stat) && (E_XPURCHASED_OFFER_TYPE_BUYTOOWN == purchased_offer_type) 
        || (E_XPURCHASED_OFFER_TYPE_ISU== purchased_offer_type)){
        /*if this event is Buy to Own or ISU, SHOULD NOT FALL IN EXPIRY FILTER.*/
        return XFALSE;
    }
    
    /*mika added 12/06/01 - if program is going to be deleted ,
		don't put it in filter*/
    XCATALOG_GetPropU8 (cat_handle, prog_handle,
		E_XCATALOG_PROP_UPDATES_TEMPORARY, &updates);
    is_del = (UPDATE_IS_DEL (updates)) ? XTRUE : XFALSE;
    if (is_del == XTRUE)
        return XFALSE;

	/* don't update temp programs */
	is_temp = (UPDATE_IS_TEMP (updates)) ? XTRUE : XFALSE;
	if (is_temp == XTRUE)
		return XFALSE;

	if(CATALOG_IsReviewBuffer(cat_handle, prog_handle) ==XTRUE)
	{
		return XFALSE;
	}
	XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
	   	(XULONG *) &history_state);
	if (history_state == E_XHISTORY_STATE_SAVED || history_state == E_XHISTORY_STATE_SAVING)
	{
		return XFALSE;
	}

	XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_FILE_AVAILABLE, &is_available);
	
	XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_FILE_ACCESSIBLE, &is_accessible);

	if(is_available != XTRUE || is_accessible != XTRUE)
	{
		return XFALSE;
	}
    return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_SetAlarm(XPROGHANDLE prog_handle)
/*!<
  \Description: Set the alarm to expiration date of next program.
  \Parameters:
      \- prog_handle : Program handle of next to expire program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_SetAlarm)

    XSTATUS stat = X_OK;
    XTIME expiration_date;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

    if (stat == X_OK) {
        stat = EXPIRY_getHandle (&cat_handle);
    }
    /* get program expiration time */
    if (stat == X_OK)
	{
		expiration_date.milli = 0;
		EXPIRY_GetExpirationTime(cat_handle, prog_handle, &expiration_date);
	}
	/*Get the program id*/	
    if (stat == X_OK) {
		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    }
    /* set timer to new expiration time */
    if (stat == X_OK) {
        /* store program id */
        Expiry.next_expired = prog_id;
        Expiry.alarm.time.time = expiration_date.time;
        Expiry.alarm.time.milli = 0;
        stat = ALARM_SetABS(&Expiry.alarm);
    }
    if (stat == X_OK)
        Expiry.alarm_on = XTRUE;

	XDEBUG_HIGH_REPORT_2(0u, "prog_id:%d, time:0x%x",Expiry.next_expired, Expiry.alarm.time.time);
	
	MIL_LOG_2(stat, ALARM_WAS_SET__PROG_ID_d_TIME_d, Expiry.next_expired, Expiry.alarm.time.time);

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_AlarmCallback (ALARM_ABS *alarm _in_)
/*!<
  \Description: Alarm notify function when expiration time arrived.
  \Parameters:
      \- _in_ :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_AlarmCallback)

    XMSG msg;
    XSTATUS stat;

	(void)alarm;
    stat = X_OK;

    Expiry.alarm_on = XFALSE;

    msg.XCLASS = PSC_MSG_CLASS;
    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_EVENT_EXPIRED;
    stat = XTV_SendMessage (&msg);
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_HandleExpired(XPROGRAM_ID prog_id)
/*!<
  \Description: Handle program expired message.
  \Parameters:
      \- prog_id : Program id of expired program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_HandleExpired)

    XSTATUS stat = X_OK, handle_stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR;                 /*catalog lock status*/
    XCATHANDLE cat_handle;
    XPROGHANDLE prog_handle;
    XBOOL was_deleted = XFALSE;


	/* lock the catalog and get the program handle */
    if (stat == X_OK) {
        stat = EXPIRY_getHandle (&cat_handle);
    }
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    if (stat == X_OK)
        handle_stat = XCATALOG_FindById (cat_handle, & prog_handle, prog_id);
    if (handle_stat != X_OK)
        stat = handle_stat;

    /* delete expired program */
    if (stat == X_OK)
        stat = EXPIRY_DeleteExpired(cat_handle, prog_handle, & was_deleted);

    /* free handles */
    if (handle_stat == X_OK)
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    if (handle_stat != X_OK)
        stat = handle_stat;
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;


	if (stat == XSTATUS_ASYNCHRONOUS){
		/* deletion caused some asynchronous action */
		/* nothing special - Expiry will be called when action ends */

	} else { /* OK or some error */
		/* no need for this: if ((stat == X_OK) || (stat == XCATALOG_WARN_DIDNT_FIND_BY_ID)) */

		/* We set alarm for next event in any way */
		stat = EXPIRY_Update();

	}

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_IsExpirationTimePassed (XCATHANDLE cat_handle,
        XPROGHANDLE prog_handle,
        XBOOL *is_expired)
/*!<
  \Description: get expiration time and check if program expired.
  \Parameters:
		IN:
		  \- cat_handle : Catalog handle.
		  \- prog_handle : Expired program handle.
		OUT:
		  \- is_expired : TRUE if program had expired.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_IsExpirationTimePassed)

    XTIME expiration_date = XTIME_NULL, current_time = XTIME_NULL;
    XSTATUS stat = X_OK;
    XUCHAR purchased_offer_type = (XUCHAR)0;

    *is_expired = XTRUE;

    stat = XCATALOG_GetPropU8 (cat_handle, prog_handle,
            E_XCATALOG_PROP_PURCHASED_OFFER_TYPE, &purchased_offer_type);
    if ((stat == XSTATUS_OK )&& ((E_XPURCHASED_OFFER_TYPE_BUYTOOWN == purchased_offer_type) 
											|| (E_XPURCHASED_OFFER_TYPE_ISU== purchased_offer_type))) {
        /*if this event is Buy to Own or ISU, SHOULD NOT EXPIRE.*/
        XDEBUG_LOW_REPORT_1(0u,"Buy to own asset\n",prog_handle);
        *is_expired = XFALSE;
        return stat;
    }

	expiration_date.milli = 0;
    expiration_date.time = XCATALOG_EXP_DATE_DEFAULT;
	EXPIRY_GetExpirationTime(cat_handle, prog_handle, &expiration_date);

    if (stat == X_OK) {
        stat = TDATE_GetCurrent (&current_time);
    }
    if (stat == X_OK) {
        /*there is no expiration time*/
        if (expiration_date.time == XCATALOG_EXP_DATE_DEFAULT) {
            *is_expired = XFALSE;
        }
        /*if there is expiration time , check if passed*/
        else {
            if (TDATE_Diff (expiration_date, current_time) < 0) {
                *is_expired = XTRUE;
            }
            else {
                *is_expired = XFALSE;
            }
        }
    }
    return stat;
}

/*---------------------------------------------------------------------------*/
#ifdef XTVSER_RECALC_EXPIRY
PRVFUNC XSTATUS EXPIRY_IsFEDPassed (XCATHANDLE cat_handle,
        XPROGHANDLE prog_handle,
        XBOOL *is_fed_passed)
/*!<
  \Description: get FED and check if current time is greater.
  \Parameters:
		IN:
		  \- cat_handle : Catalog handle.
		  \- prog_handle : Expired program handle.
		OUT:
		  \- is_expired : TRUE if FED has passed.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_IsExpirationTimePassed)

    XTIME FED = XTIME_NULL, current_time = XTIME_NULL;
    XSTATUS stat = X_OK;
    XUCHAR purchased_offer_type = (XUCHAR)0;

    *is_fed_passed  = XTRUE;

    stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_PURCHASED_OFFER_TYPE, (XULONG *)&purchased_offer_type);
    if ((stat == XSTATUS_OK )&&(E_XPURCHASED_OFFER_TYPE_BUYTOOWN == purchased_offer_type) 
        || (E_XPURCHASED_OFFER_TYPE_ISU== purchased_offer_type)) {
        /*if this event is Buy to Own or ISU, SHOULD NOT EXPIRE.*/
        XDEBUG_LOW_REPORT_1(0u,"Buy to own asset\n",prog_handle);
        *is_fed_passed = XFALSE;
        return stat;
    }

	FED.milli = 0;
    FED.time = XCATALOG_EXP_DATE_DEFAULT;
	stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
				E_XCATALOG_PROP_FED, &(FED.time));

    if (stat == X_OK) {
        stat = TDATE_GetCurrent (&current_time);
    }
    if (stat == X_OK) {
        /*there is no expiration time*/
        if (FED.time == XCATALOG_EXP_DATE_DEFAULT) {
            *is_fed_passed = XFALSE;
        }
        /*if there is expiration time , check if passed*/
        else {
            if (TDATE_Diff (FED, current_time) < 0) {
                *is_fed_passed = XTRUE;
            }
            else {
                *is_fed_passed = XFALSE;
            }
        }
    }
    return stat;
}

#endif /*XTVSER_RECALC_EXPIRY*/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_getHandle (XCATHANDLE *cat_handle)
/*!<
  \Description: get internal expiry catalog handle
  \Parameters:
      \- cat_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(EXPIRY_getHandle)

    XSTATUS stat;

    stat = X_OK;

    if (Expiry.cat_handle != XCATHANDLE_ILLEGAL) {
        *cat_handle = Expiry.cat_handle;
    }
    else {
        stat = E_CATALOG_NULL_POINTER;
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_Enable(void)
{
    XDEBUG_DEFINE_FUNC(EXPIRY_Enable)

    XSTATUS stat = X_OK; /*function status*/

#ifdef XTVSER_FEATURE_DB_OVER_SQLITE
	XDB_FILTER  xdbfilterfunc;
	XDB_SORT	xdbsortfunc;
#endif 



	if(ExpiryIsEnabled  == XFALSE)
	{
		/* set timer values */
		Expiry.alarm.timer_proc = EXPIRY_AlarmCallback;
		Expiry.alarm.userdata = &(Expiry.next_expired);
		Expiry.alarm_on = XFALSE;

#ifndef XTVSER_FEATURE_DB_OVER_SQLITE
		/* open catalog that includes only programs that have expiration date */
		stat = CATALOG_OpenPSCCatalog (&(Expiry.cat_handle),
				(XDB_FILTER) EXPIRY_FilterExpired, (XDB_SORT) EXPIRY_SortExpired, (XUCHAR *) "Expiry");
#else 
		/*Get the filter and sort function */

		/*For Sqlite , use the below code.Done this way to maintain the interface*/
		stat = APPFUNC_GetFilterByType(E_XFILTER_EXPIRED,&xdbfilterfunc);
		if (stat == X_OK){
			XDEBUG_LOW_REPORT_0(0u, "status = ok for APPFUNC_GetFilterByType(E_XFILTER_EXPIRED)");
			stat = APPFUNC_GetSortByType(E_XSORT_EXPRIED,&xdbsortfunc);
		}

		if (stat == X_OK){
			XDEBUG_LOW_REPORT_0(0u, "status = ok for APPFUNC_GetSortByType(E_XSORT_EXPRIED)");
			stat = CATALOG_OpenPSCCatalog (&(Expiry.cat_handle), xdbfilterfunc,xdbsortfunc, (XUCHAR *) "Expiry");
	    	XDEBUG_LOW_REPORT_1(0u, "status of CATALOG_OpenPSCCatalog : %d",stat);

		}

#endif 

		ExpiryIsEnabled = XTRUE;
	}

    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS EXPIRY_Disable(void)
{
	XSTATUS stat = X_OK;

	if(ExpiryIsEnabled == XTRUE)
	{
		if (Expiry.alarm_on == XTRUE) 
		{
			ALARM_ClearABS(&Expiry.alarm);
			Expiry.alarm_on = XFALSE;
		}
		if ( stat == X_OK ) {
			stat = XCATALOG_Close(Expiry.cat_handle);		
			Expiry.cat_handle = XCATHANDLE_ILLEGAL;
			stat = X_OK; /* ignore status in case handle already closed */				
		}
		if(stat == X_OK)
		{
			ExpiryIsEnabled = XFALSE;
		}
	}

	return stat;
}

PRVFUNC XSTATUS EXPIRY_RefreshAndUpdate(void)
{
	XCATHANDLE cat_handle;	
	XSTATUS cat_lock_stat = X_OK;
	XSTATUS stat = X_OK;

	if ( ExpiryIsEnabled == XTRUE ) {

		if (stat == X_OK) {
			stat = EXPIRY_getHandle (&cat_handle);
		}
		if (stat == X_OK)
			cat_lock_stat = XCATALOG_Lock (cat_handle);
		if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat = cat_lock_stat;
		if(stat == X_OK)
			stat = CATALOG_CleanFilterSort(cat_handle,  XFALSE, XFALSE);		
		if (stat == X_OK)
			cat_lock_stat = XCATALOG_Unlock (cat_handle);
		if ((cat_lock_stat != X_OK) && (stat == X_OK))
			stat = cat_lock_stat;	
		if (stat == X_OK)
			stat = EXPIRY_Update();
	}
	return stat;
}

