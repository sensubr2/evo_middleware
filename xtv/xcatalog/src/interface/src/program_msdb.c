/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	Catalog programs module
							Implementation of programs functions.

  ===========================================================================
  VSS file:    $Workfile: programs.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 16/09/07 12:14 $    $Modtime: 16/09/07 12:14 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "xclient.h"
#include "xsched.h"
#include "pvr.h"
#include "record.h"
#include "rb.h"
#include "live.h"
#include "xutil_disk.h"
#include "xutils.h"
#include "rcm.h"
#include "psc_rcm.h"
#include "xca.h"
#include "pscca.h"
#include "caconvert.h"
#include "xsems.h"
#include "series.h"
#include "expiry.h"
#include "play.h"
#include "vodplay.h"
#include "event.h"
#include "ppvman.h"
#include "mil_xtv_xcatalog_milestones.h"
#include "mil_debug_api.h"
#include "plugin_ipvod.h"
#include "rental_expiry.h"
#include "pvr_type2str.h"

#include "stdint.h"
#include "system_common.h"
#include "dbengine_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
//#define myprintf //printf
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* when deleting many events in the same time, the PSC msg queue can overflow
optimization - dont send more then one msg at a time,
if is_remove_msg_waiting is true that means the PSC already sent one msg */
static XBOOL is_remove_msg_waiting = XFALSE;

/*the prog_handle of the event which is currently adding in catalog*/
static XPROGRAM_ID current_added_prog = XPROGRAM_ID_ILLEGAL;

/* the default policy which is used for updating record reasons,
can be one of: E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK,
			   E_XREC_REASON_POLICY_KEEP_LAST_NON_OK */
static XREC_REASON_POLICY RecResDefPolicy = E_XREC_REASON_POLICY_KEEP_LAST_NON_OK;

extern DBENGINE_API_Stmt *pInsertHDDStmt;
extern DBENGINE_API_Stmt *pInsertRAMStmt;
extern DBENGINE_API_Stmt *pMaxRowStmt;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS CATALOG_actualAddItem ( XCATHANDLE cat_handle,
                                        XPROGHANDLE *prog_handle,
                                        XLOCATOR_EVENT *event_ref,
                                        XTIME *c_time,
                                        XDURATION duration,
                                        XBOOKING_STRATEGY strategy);

PRVFUNC XSTATUS CATALOG_SetDSATBookingParams( XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XLOCATOR_EVENT *event_ref,
											 XTIME *c_time,
											 XDURATION duration,
											 XBOOKING_STRATEGY strategy);

PRVFUNC XSTATUS CATALOG_actualRemove (XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle);

PRVFUNC XSTATUS CATALOG_HandleProgramToDeleteMsg(XMSG *msg) ;

PRVFUNC XSTATUS CATALOG_HandleAddLinkedManualRecordMsg (_in_ XPROGRAM_ID prog_id);


/* TODO move it to PVR module ?*/
#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
PRVFUNC XSTATUS CATALOG_ExistOtherRemRecNonRB (_in_ XPROGRAM_ID prog_id, _out_ XBOOL *pIsExistRemRec);
#endif

PRVFUNC XSTATUS CATALOG_ExistOtherRem (_in_ XPROGRAM_ID prog_id, _out_ XBOOL *pIsExistRem);

PRVFUNC XSTATUS CATALOG_SaveInHistory(XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle);

PRVFUNC XSTATUS CATALOG_checkSize (XCATHANDLE cat_handle);

PRVFUNC XSTATUS CATALOG_IsLinkedFlag (_in_ CATALOG_LINKED_INFO *pLinked_info,
										_out_ XBOOL *pIs_linked);

PRVFUNC XSTATUS CATALOG_checkLinkedExists(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle_head,
										  XLOCATOR_EVENT event_ref,
										  XTIME c_time,
										  XBOOL is_link,
										  XBOOL *is_exist);

PRVFUNC XSTATUS CATALOG_CheckDeleteStrategy(_in_ XULONG delete_strategy,
											_in_ XBOOL is_RB);

PRVFUNC XSTATUS CATALOG_CancelSaveFromRB(_in_ XCATHANDLE	cat_handle,
										 _in_ XPROGHANDLE	prog_handle,
										 _in_ XULONG		delete_strategy);

PRVFUNC XSTATUS CATALOG_StopRecording(_in_ XCATHANDLE		cat_handle,
									  _in_ XPROGHANDLE		prog_handle,
									  _in_ XULONG			delete_strategy,
									  _in_ XPROGRAM_ID		prog_id,
									  _in_ XHISTORY_STATE	history_state);

PRVFUNC XSTATUS CATALOG_StopPlaying(_in_ XCATHANDLE		cat_handle,
									_in_ XPROGHANDLE	prog_handle,
									_in_ XULONG			delete_strategy,
									_in_ XPROGRAM_ID	prog_id,
									_in_ XHISTORY_STATE	history_state);

PRVFUNC XSTATUS CATALOG_StopConversion(_in_ XCATHANDLE		cat_handle,
									   _in_ XPROGHANDLE		prog_handle,
									   _in_ XULONG			delete_strategy,
									   _in_ XPROGRAM_ID		prog_id,
									   _in_ XHISTORY_STATE	history_state);

PRVFUNC XSTATUS XCATALOG_InsertIntoTable(_in_ XPROGRAM_ID	*progid,
										 _in_ XPROGRAM_ID   *rowid);

PRVFUNC XSTATUS XCATALOG_SqliteProgId(int *sqlite_handle, int *prgId);
static unsigned long X_NDS_OS_Get_Time_In_MSeconds();

/*This is another jugad*/
XBOOL isPDLDownload = XFALSE;
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetIndex(XCATHANDLE cat_handle _in_,
                                  XPROGHANDLE progHandle,
                                  XULONG *indx _out_)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_GetIndex)

    XSTATUS stat = X_OK; /*function status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XUSHORT short_index = 0xFFFF;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK)
	{
		stat = XINFO_GetItemIndex(cat_handle, progHandle, &short_index);
    }

	if (stat == X_OK) {
		*indx = short_index;
	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddItem(
            _in_  XCATHANDLE        cat_handle,
            _out_ XPROGHANDLE    *pProg_handle,
            _in_  XLOCATOR_EVENT    *pEvent_ref,
            _in_  XTIME             *pTime,
            _in_  XDURATION         duration,
            _in_  XBOOKING_STRATEGY strategy)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_AddItem)


	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_0(0u, "(void)");

	//TODO: REmove the profiling code after dev/int complete
	//old = X_NDS_OS_Get_Time_In_MSeconds();


    /* check for errors */
	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	/* if client didn't specify if he want b/g or f/g data then use defaults - for backwards compatibility*/
	if ((stat == X_OK) && (STRATEGY_IS_FOREGROUND_RECORDING(strategy) == XFALSE) &&
			(STRATEGY_IS_BACKGROUND_RECORDING(strategy) == XFALSE)) {
		stat = CATALOG_getDefaultFG (&strategy);
	}

	/* only one of the strategies can be set at the same time */
	XDEBUG_ASSERT (!((STRATEGY_IS_FOREGROUND_RECORDING(strategy) == XTRUE) && (STRATEGY_IS_BACKGROUND_RECORDING(strategy) == XTRUE)));

	if (stat == X_OK) {
        stat = CATALOG_AddItemInternal(cat_handle, pProg_handle, pEvent_ref,
			pTime, duration, strategy, XPVR_RB_HANDLE_ILLEGAL);
	}

	//	new = X_NDS_OS_Get_Time_In_MSeconds();
	//printf("\nTime taken in is XCATALOG_AddItem is %d,stat=%d\n",(new-old),stat);
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddManualItem (XCATHANDLE cat_handle _in_,
        XPROGHANDLE *prog_handle _out_,
        XLOCATOR_EVENT *event_ref _in_,
        XTIME *c_time _in_ ,
        XDURATION duration _in_,
        XBOOKING_STRATEGY strategy _in_,
        XRECORD_MAN_FREQUENCY Frequency)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_AddManualItem)
#ifdef PSC_DEBUG_ON
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /*FOR QC*/
#endif
    XSTATUS stat = X_OK; /*function status*/

	XDEBUG_EAPIENTER_5(0u, "(XCATHANDLE:0x%x, XLOCATOR_EVENT:[-], XTIME:[time:%d], XDURATION:%d, XBOOKING_STRATEGY:%d, XRECORD_MAN_FREQUENCY:%d)",
		cat_handle, c_time->time, duration, strategy, Frequency);

    /* check for errors */
	stat = PSC_GetFatalError();

	/* validate frequency is legal */
	if ((stat == X_OK) && (Frequency >= E_XRECORD_MAN_FREQUENCY_LAST))
	{
		XDEBUG_ERROR_1(0u,"frequency %d is not valid!\n", Frequency);
		XDEBUG_ASSERT (XFALSE);
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    XUTIL_PrintTimeStamp ((XUCHAR *)"CATALOG_AddManualItem", XTRUE);

    /* in debug version only, check if strategy is FG, if so assert !! */
    if (stat == X_OK && STRATEGY_IS_FOREGROUND_RECORDING(strategy) == XTRUE) {
        XDEBUG_ASSERT_ZERO("Manual booking cant have a FG strategy !!");
        stat = XCATALOG_ERR_INVALID_PARAMS;
    }

    if (stat == X_OK) {
        stat = CATALOG_actualAddItem (cat_handle, prog_handle,
			event_ref, c_time, duration, strategy);   /* NEW_MANREC */
    }
    if (stat == X_OK) {
       stat = CATALOG_SetPropBooleanInternal (cat_handle,
			*prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, XTRUE, XTRUE);
    }
    if (stat == X_OK)
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			*prog_handle, E_XCATALOG_PROP_ADDED_AS_LINKED, (XULONG) XFALSE, XTRUE);

    /*rating property*/
    if (stat == X_OK)
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			*prog_handle, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, Frequency, XTRUE);

    if ((stat == X_OK) && (Frequency != E_XRECORD_MAN_FREQUENCY_ONCE)) {
        /*program was added as linked so we need to set it*/
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			*prog_handle, E_XCATALOG_PROP_ADDED_AS_LINKED, (XULONG) XTRUE, XTRUE);
    }

	/*SOFTWARE_DOWNLOAD events are hidden and should be visible only in the TODO and SOFTWARE_DOWNLOAD filters*/
	if ((stat == X_OK) && STRATEGY_IS_SOFTWARE_DOWNLOAD (strategy)){
        stat =   CATALOG_SetPropNumberInternal (cat_handle,
				*prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XFALSE, XTRUE);
	}

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    if (stat == X_OK) /*FOR QC*/
        XCATALOG_GetProgramId (cat_handle, *prog_handle, &prog_id);
#endif

    MIL_LOG_3(stat,MANUAL_RECORD_ITEM_BOOKED__XCATHANDLE_x_XPROGRAM_ID_d_STATUS_d,
		cat_handle, prog_id, stat);
    XDEBUG_HIGH_REPORT_3(0u,"QC:Manual record item Booked:chandle:%x,pid:%d,status:0x%x\n",
		cat_handle, prog_id, stat);

    XUTIL_PrintTimeStamp ((XUCHAR *)"CATALOG_AddManualItem", XFALSE);

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XPROGHANDLE*:%d)", stat, *prog_handle);

    return CATALOG_DEBUG_RETURN (stat);
}

/*============================================================================*/
PUBFUNC XSTATUS XCATALOG_AddItemFromRB (
		_in_ XCATHANDLE cat_handle,
		_in_ XPROGHANDLE prog_handle,
		_out_ XPROGHANDLE *pNew_prog_handle){

	XDEBUG_DEFINE_FUNC(XCATALOG_AddItemFromRB)
	XSTATUS stat=X_OK;
	XBOOL	isExistInRB=XFALSE;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)",cat_handle, prog_handle);

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK)
		stat = RB_isEventInReviewBuffer (cat_handle,prog_handle,&isExistInRB);

	if (stat == X_OK && isExistInRB==XTRUE){
		stat = RB_SetSaveItemFromRBInternal (cat_handle,prog_handle,XTRUE);
		if (stat == X_OK)
			*pNew_prog_handle = prog_handle;
	}

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XPROGHANDLE*:%d)", stat, *pNew_prog_handle);

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_AddIpProgramItem (_in_  XCATHANDLE			cat_handle,
									   _out_ XPROGHANDLE		*pProg_handle,
									   _in_  XLOCATOR_IP_PROGRAM    *pIp_vod_loc,
									   _in_  XIP_PROGRAM_BOOKING_PARAMS *pBooking_params)
{

	XDEBUG_DEFINE_FUNC(XCATALOG_AddIpProgramItem)
	XSTATUS		stat = X_OK;
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /* for debug output */

	*pProg_handle = XPROGHANDLE_ILLEGAL;

	XDEBUG_EAPIENTER_1(0u, "(XCATHANDLE:0x%x)",cat_handle);

	/* check for errors */
	stat = PSC_GetFatalError();

	/** validate input parameters **/
	/* validate cat_handle */
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	XUTIL_PrintTimeStamp ((XUCHAR *)"XCATALOG_AddIpProgramItem", XTRUE);

	if(stat == X_OK){

		isPDLDownload = XTRUE;
		stat = CATALOG_actualAddIpProgramItem(cat_handle, pProg_handle, pIp_vod_loc, pBooking_params);
	}

	if ((stat == X_OK) && (prog_id == XPROGRAM_ID_ILLEGAL)){
		stat = XCATALOG_GetProgramId(cat_handle, *pProg_handle, &prog_id);/* for debug output */
		}

	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG,
		"QC:IPVOD AssetBooked:chandle:%x,pid:%d,status:0x%x\n",
		cat_handle, prog_id, stat);

	XUTIL_PrintTimeStamp ((XUCHAR *)"XCATALOG_AddIpProgramItem", XFALSE);

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d, XPROGHANDLE:%d)", stat, *pProg_handle);

	return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_StartProcess ( _in_ XCATHANDLE     cat_handle,
                                        _in_ XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_StartProcess)

    XBOOL isTemp = XTRUE;
    XBOOL isTempSRB = XTRUE;
    XBOOL isTempBackground = XTRUE;
   XBOOL is_temp_rex = XTRUE;
	/* use to read the E_XCATALOG_PROP_TEMP_CLIENT_ID prop */
    XCLIENT_ID tempClientID = XCLIENT_ILLEGAL_ID;
    XSTATUS cat_lock_stat = X_ERROR;	/* catalog lock status */

	XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)",cat_handle, prog_handle);

    /* check for errors */
	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog-might be long, but synchroic, so we better do it*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* check if event is already in temp state */
    if (stat==X_OK) {
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &isTemp);
    }
    if (stat==X_OK) {
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_TEMP_BACKGROUND, &isTempBackground);
    }
    if (stat==X_OK) {
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_SRB, &isTempSRB);
    }
	if (stat == X_OK){
		 stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP_REX,&is_temp_rex);
	}
    if (stat==X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_TEMP_CLIENT_ID, &tempClientID);
    }

    if (stat==X_OK) {
        if (isTemp==XFALSE && isTempBackground==XFALSE && isTempSRB==XFALSE && is_temp_rex==XFALSE && tempClientID==XCLIENT_ILLEGAL_ID) {
            stat = CATALOG_StartProcessInternal(cat_handle, prog_handle);
        }
        else { /* <--- event is already in temp state */
            stat = XCATALOG_ERR_PROGRAM_IN_TRANSITION;
        }
    }
    XDEBUG_HIGH_REPORT_3(0u,"Finished: cat_handle= 0x%x, prog_handle= 0x%x, stat=%d", cat_handle, prog_handle, stat);

    /*lock catalog-might be long, but synchroic, so we better do it*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_StartProcessInternal(
        _in_  XCATHANDLE  cat_handle,
        _in_  XPROGHANDLE prog_handle)

{
    XDEBUG_DEFINE_FUNC(CATALOG_StartProcessInternal)

    XSTATUS stat = X_OK;
    XCLIENT_ID tempClientID = XCLIENT_ILLEGAL_ID; /* use to read the E_XCATALOG_PROP_TEMP_CLIENT_ID prop */

    /* set E_XCATALOG_PROP_TEMP_CLIENT_ID to the calling client */
    stat = XCATALOG_GetClient(cat_handle, &tempClientID);
    if (stat != X_OK || tempClientID == XCLIENT_ILLEGAL_ID) {
        XDEBUG_ASSERT_ZERO("no xclient found");
        if (stat==X_OK)
            stat = XCATALOG_ERR_INVALID_PARAMS;
    }
    else {
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_TEMP_CLIENT_ID, tempClientID, XTRUE);
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FinishProcess (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle,
                                        XBOOL do_commit)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_FinishProcess)

    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
    XCLIENT_ID callingClientID = XCLIENT_ILLEGAL_ID; /*the client ID of the client that called this function*/
    XCLIENT_ID tempClientID = XCLIENT_ILLEGAL_ID; /*the client ID of the client that put this event into temp state*/
    XCLIENT_ID bookingClientID = XCLIENT_ILLEGAL_ID;/*id of booking client of that program*/
    XUCHAR updatesBitmask = UPDATE_DEFAULT;  /* updates need to be done to catalog*/
    XBOOL isTemp = XFALSE;			/*is program temporary*/
    XBOOL isTempSRB = XFALSE;
    XBOOL isTempBG = XFALSE;
    XBOOL isNew = XFALSE;
    XBOOL is_resumed = XFALSE;
    XBOOL isBG = XFALSE;
    XSTATUS stat = X_OK;				/*function status*/
    XSTATUS cat_lock_stat = X_ERROR;	/*catalog lock status*/
	XDATA ca_data;                   /* ca data for deleing ca purchase when doing un-sfrb */
    int numItemsFound = 0;
    XPROGRAM_ID progIdArray[XCATALOG_MAX_SAME_REF_ITEMS];
    int i = 0;
	XBOOL is_strategy_record = XFALSE;
	XBOOL is_strategy_remind = XFALSE;
	XBOOL is_temp_rex = XFALSE;
	XPROGHANDLE tmp_prog_handle;
	XBOOL	isProgDeleting = XFALSE;
	XBOOL	isExistRem = XFALSE;
	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;
	XACTION_ON_FINISH_PROCESS_FALSE has_action_finish_proc_false = E_XCATALOG_NO_ACTION;
	XBOOL isIpVod = XFALSE;

#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
    XBOOL	isExistRemRecNonRB = XFALSE;
#endif /* XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE */

	XDEBUG_EAPIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XBOOL:%d)",cat_handle, prog_handle, do_commit);

	MIL_LOG_0(stat, ADD_EVENT_FINISH_PROCESS_BEGIN__);
    XUTIL_PrintTimeStamp ((XUCHAR *)"XCATALOG_FinishProcess", XTRUE);

	ca_data.length = 0;
	/* NOTE:This is just a Workaround until DTV CQ 55407 will be fixed. Shlomo Armoni */
	/* ca_data.data = NULL; */
	ca_data.data = (XUCHAR *)"";

    /* check for errors: */
	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*lock catalog-might be long, but synchroic, so we better do it*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* check the calling client ID is the same as the evnet E_XCATALOG_PROP_TEMP_CLIENT_ID */
    if (stat == X_OK) {
        stat = XCATALOG_GetClient(cat_handle, &callingClientID);
    }
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_TEMP_CLIENT_ID, &tempClientID);
    }

    if (stat==X_OK && (tempClientID != callingClientID) && (tempClientID != XCLIENT_ILLEGAL_ID))  {
        stat = XCATALOG_ERR_INVALID_PARAMS;
        XDEBUG_ASSERT_ZERO("wrong client id");
    }

    /* get the 3 temp flags and the new flag status */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG*) &updatesBitmask);
    }
    if (stat == X_OK) {
        isTemp = (XBOOL)UPDATE_IS_TEMP(updatesBitmask);
        isNew = (XBOOL)UPDATE_IS_NEW(updatesBitmask);
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
            E_XCATALOG_PROP_IS_TEMP_BACKGROUND, &isTempBG);
    }
    if(stat == X_OK) {
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
            E_XCATALOG_PROP_TEMP_SRB, &isTempSRB);
    }

	if (stat == X_OK){
		 stat = XCATALOG_GetPropBool(cat_handle,
				prog_handle, E_XCATALOG_PROP_TEMP_REX,&is_temp_rex);
	}

    if (stat == X_OK) {
        if (!(
            (isTemp==XTRUE && isTempBG==XFALSE && isTempSRB==XFALSE && is_temp_rex==XFALSE) ||
            (isTemp==XFALSE && isTempBG==XTRUE && isTempSRB==XFALSE && is_temp_rex==XFALSE) ||
            (isTemp==XFALSE && isTempBG==XFALSE && isTempSRB==XTRUE && is_temp_rex==XFALSE) ||
            (isTemp==XFALSE && isTempBG==XFALSE && isTempSRB==XFALSE && is_temp_rex==XTRUE) ||
			(isTemp==XFALSE && isTempBG==XFALSE && isTempSRB==XFALSE && is_temp_rex==XFALSE)||
			(isTempSRB==XTRUE && isTemp==XTRUE)
            ))



        {
            XDEBUG_ASSERT_ZERO("No more than one of the 4 temp flags can be on at any given time");
            stat = XCATALOG_ERR_INVALID_PARAMS;
        }
    }

    /* clear flags and reset E_XCATALOG_PROP_TEMP_CLIENT_ID */
    if (stat==X_OK) {
        stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,
            E_XCATALOG_PROP_TEMP_CLIENT_ID, XCLIENT_ILLEGAL_ID);
    }
    if (stat == X_OK) {


		if( (do_commit == XFALSE) && (isTempSRB == XTRUE) && CATALOG_IsReviewBuffer(cat_handle,prog_handle)){

			XDEBUG_HIGH_REPORT_0(0u,"In the fix of bug NDSqc00093832");
			stat = RB_ClearSaveItem(cat_handle,prog_handle);
		}
        stat = CATALOG_SetTempSRBInternal(cat_handle, prog_handle, XFALSE);
    }
    if (stat == X_OK) {
        stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_IS_TEMP_BACKGROUND, XFALSE, XFALSE);
    }


	if(stat == X_OK)
		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
		E_XCATALOG_PROP_STRATEGY_RESUME, &is_resumed);


    if (stat == X_OK) {
		if(  (do_commit == XFALSE && isTemp == XTRUE && is_resumed == XFALSE))  //different handling in this case .(for RCM)
			UPDATE_SET_DEL(updatesBitmask);
		UPDATE_CLR_TEMP(updatesBitmask);
        UPDATE_CLR_NEW (updatesBitmask);
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_UPDATES_TEMPORARY, updatesBitmask, XFALSE);
    }
	if (stat == X_OK){
		 stat = CATALOG_SetPropBooleanInternal(cat_handle,
				prog_handle, E_XCATALOG_PROP_TEMP_REX, XFALSE, XFALSE);
	}

    if (stat == X_OK) {
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
    }

    if(do_commit==XTRUE) {
		XDEBUG_LOW_REPORT_1(0u, " - DO_COMMIT=TRUE prog_handle = %d\n started", prog_handle );

		if(stat == X_OK){
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
		}

		if(stat == X_OK){
			stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND, &is_strategy_remind);
		}

		if (stat == X_OK)
            stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
                E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIpVod);

        if (stat == X_OK && (is_strategy_record == XTRUE)) {
            if (stat == X_OK)
                stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BACKGROUND, &isBG);

            if( isTempBG == XTRUE )
			{
				XDEBUG_LOW_REPORT_1(0u, " - FG 2 BG prog_handle = %d\n", prog_handle );
                /* if the event is a BG recording, check there is no other BG recording
				in the catalog with the same event ref */
                if (stat == X_OK)
				{
                    stat = XPVR_ResolveSameContent(prog_id, &numItemsFound, progIdArray);
				}

                for( i = 0; stat == X_OK && i < numItemsFound; i++ )
				{
                    if( prog_id == progIdArray[i] )
					{
						XDEBUG_LOW_REPORT_1(0u, "the FG program (prog_handle = %d) needs to be deleted\n", prog_handle );
                        /*
						the program needs to be deleted, this mean there is
                        already other BG recording running for this same locator.
						*/
						if( stat == X_OK )
						{
							stat = CATALOG_SetPropBooleanInternal( cat_handle, prog_handle,
														E_XCATALOG_PROP_IS_TEMP_BACKGROUND,
														XTRUE,
														XFALSE );
						}
						if( stat == X_OK )
						{
							/* convert the recording to BG recording (FG 2 BG) */
							stat = CATALOG_SetPropNumberInternal( cat_handle,
																prog_handle,
                                                                E_XCATALOG_PROP_FG_DEST_ID,
																(XULONG)XPVR_DEST_ID_ILLEGAL,
																XTRUE );
						}
						if( stat == X_OK )
						{
							stat = CATALOG_RefreshProgram(cat_handle, prog_handle);
						}
						if( stat == X_OK )
						{
							stat = XCATALOG_CommitDeleteItem( cat_handle, prog_handle );
							if( stat == XSTATUS_ASYNCHRONOUS )
							{
								stat = X_OK;
							}
						}
						if( stat == X_OK )
						{
							isProgDeleting = XTRUE;
						}
                    }
					else
					{
						if( stat == X_OK )
						{

							//TODO: Remove print after dev / int complete
							//myprintf("\nCATALOG_FindById From Program1");
							stat = XCATALOG_FindById( cat_handle, &tmp_prog_handle, progIdArray[i] );
						}
						XDEBUG_HIGH_REPORT_1(0u, "the BG program (prog_handle = %d) needs to be deleted\n", tmp_prog_handle );
						if( stat == X_OK )
						{
							stat = XCATALOG_CommitDeleteItem( cat_handle, tmp_prog_handle );
							if( stat == XSTATUS_ASYNCHRONOUS )
							{
								stat = X_OK;
							}
						}
					}
                }
            }

			if( ( isNew == XTRUE ) && ( isBG == XTRUE ) )
			{
				XDEBUG_LOW_REPORT_1(0u, " - Add new item prog_handle = %d\n", prog_handle );

				/* TODO: join  CATALOG_ExistOtherRem with CATALOG_ExistOtherRemRec and put in PVR*/
				stat = CATALOG_ExistOtherRem (prog_id, &isExistRem);

				if ((stat == X_OK) && (isExistRem == XTRUE)) {
					XDEBUG_LOW_REPORT_1(0u, "New Record added %d already exist as Reminder \n", prog_handle );
					/* set the temp_client_id again to allow EPG to call again finishprocess */
					if (stat==X_OK) {
						stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,
							E_XCATALOG_PROP_TEMP_CLIENT_ID, callingClientID);
					}
					/* set the is_temp again to allow EPG to call again finishprocess */
					if (stat == X_OK) {
						UPDATE_SET_TEMP(updatesBitmask);
						stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
							E_XCATALOG_PROP_UPDATES_TEMPORARY, updatesBitmask, XFALSE);
					}
					stat = X_ERROR;
				}

				if( stat == X_OK )
				{
					stat = XPVR_ResolveSameContent( prog_id, &numItemsFound, progIdArray );
				}

				for( i = 0; i < numItemsFound; i++ )
				{
					/* Need to delete all the progids in the array */
					XDEBUG_LOW_REPORT_1(0u, "the BG program (prog Id = %d) needs to be deleted\n", progIdArray[i] );

					if( stat == X_OK ) {
						//myprintf("\nCATALOG_FindById From Program2");
						stat = XCATALOG_FindById(cat_handle, &tmp_prog_handle, progIdArray[i]);
					}

					if( stat == X_OK ) {
						stat = XCATALOG_CommitDeleteItem(cat_handle, tmp_prog_handle);
						if( stat == XSTATUS_ASYNCHRONOUS )
						{
							stat = X_OK;
						}
					}
						if( stat == X_OK ) {
						stat = XCATALOG_FreeProgramHandle(cat_handle, tmp_prog_handle);
					}
				}
			}
		}
#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
/* If we're trying to add a REMIND event - will not add the program if there exists another REMIND event or
		a RECORD event which is NOT a RB event. Real RB events (i.e. not recorded) should not intefere in adding a new REMIND program */
		else if (stat == X_OK && (is_strategy_remind == XTRUE)) {
			/*TODO: change CATALOG_ExistOtherRemRec to a PVR function.*/
			if (isNew == XTRUE) {
				stat = CATALOG_ExistOtherRemRecNonRB (prog_id, &isExistRemRecNonRB);
				if ((stat == X_OK) && (isExistRemRecNonRB == XTRUE)) {
					XDEBUG_LOW_REPORT_1(0u, "New Reminder added %d already exist as Reminder or Record \n", prog_handle );
					/* set the temp_client_id again to allow EPG to call again finishprocess */
					if (stat==X_OK) {
						stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,
							E_XCATALOG_PROP_TEMP_CLIENT_ID, callingClientID);
					}
					/* set the is_temp again to allow EPG to call again finishprocess */
					if (stat == X_OK) {
						UPDATE_SET_TEMP(updatesBitmask);
						stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
							E_XCATALOG_PROP_UPDATES_TEMPORARY, updatesBitmask, XFALSE);
					}
					stat = X_ERROR;
				}
			}
		}
#endif
		else if ((stat == X_OK) && (isIpVod == XTRUE)) {
//TBD on XTV6 when ordering this function- can we call this function on higher step in the code.
			stat = Catalog_FinishProcessIpVod(cat_handle, prog_handle, do_commit);
			if(stat == XCATALOG_WARN_PROGRAM_ALREADY_EXIST){
				isProgDeleting = XTRUE;
			}
		}

		if( XFALSE == isProgDeleting )
		{
			if (stat == X_OK && isTempBG == XTRUE) {
				/* convert the recording to BG recording (FG 2 BG) */
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
					E_XCATALOG_PROP_FG_DEST_ID, (XULONG)XPVR_DEST_ID_ILLEGAL, XTRUE);
			}

			if (stat == X_OK)
				stat = CATALOG_RefreshProgram(cat_handle, prog_handle);

			/* All the updates regarding new event added are done here
			because this is where the event is really added. */
			if ((stat == X_OK) && (isNew == XTRUE)) {
				stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
					E_XCATALOG_PROP_BOOKING_CLIENT_ID, &bookingClientID);

				/* Send event added notification. */
				if (stat == X_OK) {
					stat = XCLIENT_NotifyEvent (E_XCATALOG_NOTIFY_PROGRAM_ADDED, prog_id, 0, bookingClientID);
				}
			}
#ifdef  XTVSER_FEATURE_PCDB
            if((stat == X_OK) && (isNew == XFALSE) && (isTemp == XTRUE) && ((is_strategy_record == XTRUE)||(is_strategy_remind == XTRUE))){
                    stat = CATALOG_notifyPropertySetChanged(cat_handle, prog_handle);
                }
#endif

		}

    }
    else /* <--- do_commit == XFALSE */
    {
        XDEBUG_LOW_REPORT_1(0u, " - DO_COMMIT=FALSE prog_handle = %d\n started", prog_handle );


        if(isTemp == XTRUE) {
            if(is_resumed) {
                if(stat == X_OK) {
                    stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                        E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE, XFALSE);
                }
                if(stat == X_OK) {
                    stat = CATALOG_RefreshProgram(cat_handle, prog_handle);
                }
            }
            else {
                if(stat == X_OK) {

                    stat = CATALOG_CommitDeleteItemInternal (cat_handle, prog_handle, E_DEL_STRATEGY_DEL_CA);
                }
                /* we don`t expect here W_CATALOG_WAIT_STOP or W_CATALOG_WAIT_STOP_PLAY or XCATALOG_WARN_WAIT_STOP_CONVERSION or XSTATUS_ASYNCHRONOUS
                .... status for temp event */
                XDEBUG_ASSERT(stat == X_OK);
            }
        }
		else{
			if(isTempSRB == XTRUE) {
			if(!CATALOG_IsReviewBuffer(cat_handle,prog_handle)){
			if(is_resumed) {
                if(stat == X_OK) {
                    stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                        E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE, XTRUE);

						stat = Record_FindByProgram (prog_id, &rec_handle);
						stat = Record_Stop (rec_handle, XFALSE);

                }
            }
            else if(stat == X_OK) {

                stat = RB_ClearSaveItem(cat_handle, prog_handle);
				stat = CATALOG_CommitDeleteItemInternal (cat_handle, prog_handle, E_DEL_STRATEGY_DEL_CA);

            }
			}
			/* we should delete CA info only if it is not resumed recording */
			if (stat == X_OK)
			{
				stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle,
					E_XCATALOG_PROP_CA_SERV_DATA, (XCDATA*)(&ca_data), XTRUE);
			}


        }
			else {

				/*patch for solving cases when the EPG calls finish_process TRUE and RB_Stop and there's conflict
				and the EPG wants to remove the program.EPG is responsible for setting the prop
				E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE to the correct value.
				This patch has to be removed ASAP*/

				if(stat == X_OK) {
				stat = XCATALOG_GetPropNumber(cat_handle,
					prog_handle, E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE,(XULONG*)&has_action_finish_proc_false);
				}

				switch(has_action_finish_proc_false){

					case E_XCATALOG_ACTION_DELETE:
						{
							if(stat == X_OK) {
								stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, E_DEL_STRATEGY_DEL_CA);
							}

							if(stat == X_OK) {
								stat = Record_FindByProgram (prog_id, &rec_handle);
							}
							if(stat == X_OK)
								stat = Record_Stop (rec_handle, XFALSE);

							if(stat == X_OK){
								stat = CATALOG_SetPropNumberInternal(cat_handle,
									prog_handle, E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE,E_XCATALOG_NO_ACTION,XTRUE);
							}
							XDEBUG_HIGH_REPORT_1(0u,"do_commit = false , action = E_XCATALOG_ACTION_DELETE ,stat = [0x%x]\n",stat);
							break;

						}

					case E_XCATALOG_ACTION_STOP_REC :
						{
							if(stat == X_OK) {
								stat = RB_ClearSaveItem(cat_handle,prog_handle);
							}
							if(stat == X_OK) {
								stat = Record_FindByProgram (prog_id, &rec_handle);
							}
							if(stat == X_OK)
								stat = Record_Stop (rec_handle, XFALSE);

							if(stat == X_OK) {
								stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
									E_XCATALOG_PROP_STRATEGY_RESUME, XFALSE, XTRUE);
							}

							if(stat == X_OK){
								stat = CATALOG_SetPropNumberInternal(cat_handle,
								prog_handle, E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE,E_XCATALOG_NO_ACTION,XTRUE);
							}

							XDEBUG_HIGH_REPORT_1(0u,"do_commit = false ,action = E_XCATALOG_ACTION_STOP_REC,stat = [0x%x]\n",stat);
							break;
				}

					default : break;

				}



			}
        }


        XDEBUG_HIGH_REPORT_5(0u,"FINISH PROCESS - EVENT CANCELLED prog_handle=%d\n, isTemp=%d, isTempSRB=%d, is_resumed=%d, status=%d",
            prog_handle, isTemp, isTempSRB, is_resumed, stat);
    }

    /*lock catalog-might be long, but synchroic, so we better do it*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	MIL_LOG_4(stat,ADD_EVENT_FINISHED__XCATHANDLE_x_XPROGRAM_ID_d_DO_COMMIT_d_STATUS_d,
        cat_handle, prog_id, do_commit, stat);
    XDEBUG_HIGH_REPORT_4(0u,"QC:Event Finished:chandle:%x,pid:%d,doCommit:%d,status:0x%x\n",
        cat_handle, prog_id, do_commit, stat);
    XUTIL_PrintTimeStamp ((XUCHAR *)"XCATALOG_FinishProcess", XFALSE);

	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}/* XCATALOG_FinishProcess end */

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FreeProgramHandle(XCATHANDLE cat_handle,
                                           XPROGHANDLE prog_handle)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_FreeProgramHandle)

    XSTATUS stat = X_OK;
#if 0 /*Usage is also in if 0*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
#endif

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /*call xinfo layer to free program handle*/
    XDEBUG_HIGH_REPORT_2(0u,"%x,%d\n", cat_handle, prog_handle);

/*Dummy return for CQ464082*/
    return CATALOG_DEBUG_RETURN (stat);

/*Disabled for CQ464082*/
#if 0
    /*catalog lock*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    /*free handle*/
    if (stat == X_OK)
        stat = XINFO_Free_Program_Handle (cat_handle, prog_handle);
    /*catalog unlock*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    return CATALOG_DEBUG_RETURN (stat);
#endif

}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_CopyProperties(XCATHANDLE cat_handle,
										XPROGHANDLE from_prog_handle,
										XPROGHANDLE to_prog_handle,
										XCATALOG_COPY_PROP_OPTIONS options)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_CopyProperties)

    XSTATUS	stat = X_OK;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XSTATUS cat_lock_stat = X_ERROR;

	XBOOL from_prog_strategy = XFALSE;
	XBOOL to_prog_strategy = XFALSE;
	XBOOL from_program_cancelled = XFALSE;
	XBOOL to_program_cancelled = XFALSE;

	XULONG xulong_data = 0;
	XUSHORT xushort_data = 0;
	XUCHAR xuchar_data = 0;
	XBOOL xbool_data = 0;
	XUCHAR info_name[MW_MAX_EVENT_SYNOPSIS];
	XDATA reason_data;
	XUCHAR reason_text[XCATALOG_REASON_TEXT_MAX_LEN];
	XDATA private_data;
	XUCHAR private_data_char[XCATALOG_PRIVATE_DATA_MAX_LEN];
	XUCHAR lang_name[4];
    XDATA	xca_handle;
    XUSHORT	xca_handle_length;
    XUCHAR	xca_handle_data[MAX_STRING_PROPERTY_SIZE];
	MW_CACHED_PRIVATE_DATA cached_data;
	MW_EXTENDED_PRIVATE_DATA extended_data;
	XBOOL is_eit_arrived = XFALSE;
	XUSHORT extended_evt_info_length = 0;


	reason_data.data = (XUCHAR*)reason_text;
	reason_data.length = XCATALOG_REASON_TEXT_MAX_LEN;

	private_data.data = (XUCHAR*)private_data_char;
	xca_handle.data = (XUCHAR*)xca_handle_data;

    if (stat == X_OK)
	{
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	XDEBUG_HIGH_REPORT_2(0u,"Copy property from %d to %d started", from_prog_handle, to_prog_handle);

	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropBool (cat_handle, from_prog_handle,
			E_XCATALOG_PROP_CANCELLED, &from_program_cancelled);
	}

	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropBool (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_CANCELLED, &to_program_cancelled);
	}

	if(stat == X_OK)
	{
		switch(options.action)
		{
		case E_XCATALOG_COPY_PROP_ACTION_UPGRADE:

			stat = XCATALOG_GetPropBool (cat_handle, from_prog_handle,
				E_XCATALOG_PROP_STRATEGY_REMIND, &from_prog_strategy);

			if(stat == X_OK)
			{
				stat = XCATALOG_GetPropBool (cat_handle, to_prog_handle,
					E_XCATALOG_PROP_STRATEGY_RECORD, &to_prog_strategy);
			}

			if((stat == X_OK)&&
				((from_prog_strategy != XTRUE) || (to_prog_strategy != XTRUE) ||
				(from_program_cancelled == XTRUE) || (to_program_cancelled == XTRUE)))
			{
				XDEBUG_ASSERT_ZERO("Upgrade permitted only from remind to record!!!");
				stat = XCATALOG_ERR_INVALID_PARAMS;
			}
			break;
		case E_XCATALOG_COPY_PROP_ACTION_DOWNGRADE:
			stat = XCATALOG_GetPropBool (cat_handle, to_prog_handle,
				E_XCATALOG_PROP_STRATEGY_REMIND, &to_prog_strategy);

			if(stat == X_OK)
			{
				stat = XCATALOG_GetPropBool (cat_handle, from_prog_handle,
					E_XCATALOG_PROP_STRATEGY_RECORD, &from_prog_strategy);
			}

			if((stat == X_OK)&&
				((from_prog_strategy != XTRUE) || (to_prog_strategy != XTRUE) ||
				(from_program_cancelled == XTRUE) || (to_program_cancelled == XTRUE)))
			{
				XDEBUG_ASSERT_ZERO("Downgrade permitted only from record to remind!!!");
				stat = XCATALOG_ERR_INVALID_PARAMS;
			}
			break;
		case E_XCATALOG_COPY_PROP_ACTION_HISTORY:
			stat = XCATALOG_GetPropBool (cat_handle, from_prog_handle,
				E_XCATALOG_PROP_STRATEGY_RECORD, &from_prog_strategy);

			if((stat == X_OK) && (from_prog_strategy == XFALSE))
			{
				stat = XCATALOG_GetPropBool (cat_handle, from_prog_handle,
					E_XCATALOG_PROP_STRATEGY_REMIND, &from_prog_strategy);
			}

			if((stat == X_OK)&&
				((from_prog_strategy != XTRUE) || (from_program_cancelled == XTRUE)))
			{
				XDEBUG_ASSERT_ZERO("History copy action permitted only from record or remind!!!");
				stat = XCATALOG_ERR_INVALID_PARAMS;
			}
			break;
		default:
			XDEBUG_ASSERT_ZERO("Here is illegal copy action!!!");
			stat = XCATALOG_ERR_INVALID_PARAMS;
			break;
		}
	}

#ifdef RECORD_EXTENSIONS
	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_START_TIME_EXTENSION, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_START_TIME_EXTENSION, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_END_TIME_EXTENSION, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_END_TIME_EXTENSION, xulong_data, XFALSE);
	}
#endif

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_RECORD_REASON, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_RECORD_REASON, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_PRIORITY, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_PRIORITY, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_BOOKING_CLIENT_ID, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_BOOKING_CLIENT_ID, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_CLIENT_BITS, (XULONG *)(&xushort_data));
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_CLIENT_BITS, (XULONG)xushort_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_DISK_QUOTA_ID, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_DISK_QUOTA_ID, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_COPY, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_COPY, xbool_data, XFALSE);
	}


	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID, &xbool_data);
	}

	if(stat == X_OK)
	{
		stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_COPY_INDEX, (XULONG*)(&xuchar_data));
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_COPY_INDEX, xuchar_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_COPIED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_COPIED, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_VIEWED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_VIEWED, xbool_data, XFALSE);
	}

#ifdef E_XCATALOG_PROP_IS_FULLY_VIEWED
	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_IS_FULLY_VIEWED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_IS_FULLY_VIEWED, xbool_data, XFALSE);
	}
#endif /* E_XCATALOG_PROP_IS_FULLY_VIEWED */
	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_KEEP, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_KEEP, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_TAPING_ALLOWED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_TAPING_ALLOWED, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_CA_VIEWED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_CA_VIEWED, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_SCHEDULE_CHANGED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_SCHEDULE_CHANGED, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_STRATEGY_LINK, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_STRATEGY_LINK, xbool_data, XFALSE);
	}

	if(is_linked == XTRUE)
	{
		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
				E_XCATALOG_PROP_LINK_ID, &xulong_data);
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
				E_XCATALOG_PROP_LINK_ID, xulong_data, XFALSE);
		}

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
				E_XCATALOG_PROP_ADDED_AS_LINKED, (XULONG*)(&xuchar_data));
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
				E_XCATALOG_PROP_ADDED_AS_LINKED, xuchar_data, XFALSE);
		}

		if(stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
				E_XCATALOG_PROP_LEAD_ID, &xulong_data);
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
				E_XCATALOG_PROP_LEAD_ID, xulong_data, XFALSE);
		}
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_STRATEGY_SERIES, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_STRATEGY_SERIES, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_SHOW_ITEM, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_SHOW_ITEM, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
		memset(info_name,0,MW_MAX_EVENT_SYNOPSIS);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropString (cat_handle,from_prog_handle, E_XCATALOG_PROP_INFO_NAME, (XUCHAR*)(info_name));
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropStringInternal (cat_handle, to_prog_handle, E_XCATALOG_PROP_INFO_NAME,
			(XUCHAR *)(info_name), XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_IPPV, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_IPPV, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_OPPV, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_OPPV, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_RENTAL_PERIOD, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_RENTAL_PERIOD, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
		memset(reason_data.data, 0, XCATALOG_REASON_TEXT_MAX_LEN);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropData (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_REASON_TEXT, &reason_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropDataInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_REASON_TEXT, (XCDATA *)&reason_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_DISAPPEARED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_DISAPPEARED, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_BUY_WIN_START, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_BUY_WIN_START, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_BUY_WIN_END, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_BUY_WIN_END, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_WIN_PRICE, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_WIN_PRICE, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_PLANNER_FLAGS, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_PLANNER_FLAGS, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_PLANNER_VISIBILITY, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_PLANNER_VISIBILITY, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_PLANNER_SORT_ORDER, (XULONG *) &xushort_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_PLANNER_SORT_ORDER, (XULONG) xushort_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ID, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ID, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG *)(&xushort_data));
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG)xushort_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_BOOKING_TYPE, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropNumber (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG *) &xulong_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, xulong_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_CA_ENTITLED, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_CA_ENTITLED, xbool_data, XFALSE);
	}

	if(stat == X_OK)
	{
		memset(private_data.data, 0, XCATALOG_PRIVATE_DATA_MAX_LEN);
	}

#ifdef E_XCATALOG_PROP_AUTO_TUNE
	if (stat == X_OK)
	{
        stat = XCATALOG_GetPropBool (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_AUTO_TUNE, &xbool_data);
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropBooleanInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_AUTO_TUNE, xbool_data, XFALSE);
	}

#endif /* E_XCATALOG_PROP_AUTO_TUNE */
	if(stat == X_OK)
	{
		memset(lang_name,0,4);
	}

	if(stat == X_OK)
	{
        stat = XCATALOG_GetPropString (cat_handle,from_prog_handle,
			E_XCATALOG_PROP_LANG_NAME, (XUCHAR*)(&lang_name));
	}

	if(stat == X_OK)
	{
        stat = CATALOG_SetPropStringInternal (cat_handle, to_prog_handle,
			E_XCATALOG_PROP_LANG_NAME, (XUCHAR *)(lang_name), XFALSE);
	}

#ifdef E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH
	if (stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle,  from_prog_handle,
										E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH, (XULONG *) &extended_evt_info_length);
	}
	if (stat == X_OK){
		stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
				E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH, extended_evt_info_length, XFALSE);
	}
#endif

	if(stat == X_OK)
	{
		stat = XCATALOG_GetCachedData(cat_handle, from_prog_handle, &cached_data);
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_SetCachedData(cat_handle, to_prog_handle, &cached_data);
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_GetExtendedData(cat_handle, from_prog_handle, &extended_data);
	}

	if(stat == X_OK)
	{
		stat = XCATALOG_SetExtendedData(cat_handle,to_prog_handle, &extended_data);
	}

//TBD - add copy of E_XCATALOG_PROP_RB_ID
//TBD- should we copy ipvod properties?
	if((options.action == E_XCATALOG_COPY_PROP_ACTION_UPGRADE) ||
		(options.action == E_XCATALOG_COPY_PROP_ACTION_DOWNGRADE))
	{
		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropNumber (cat_handle, from_prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, (XULONG *) & xca_handle_length);
		}

		if (stat == X_OK)
		{
			XDEBUG_ASSERT(xca_handle_length<=MAX_STRING_PROPERTY_SIZE);
		    xca_handle.length = xca_handle_length;
		}

		if (stat == X_OK)
		{
			stat = XCATALOG_GetPropData (cat_handle, from_prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA, &xca_handle);
		}

		if (stat == X_OK)
		{
			stat = CATALOG_SetPropDataInternal (cat_handle,to_prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA, (XCDATA *) & xca_handle, XFALSE);
		}

		if (stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal (cat_handle, to_prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, xca_handle.length, XFALSE);
		}
	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_HIGH_REPORT_2(0u,"Copy property from %d to %d finished", from_prog_handle, to_prog_handle);
	XDEBUG_ASSERT(stat == X_OK);

#endif /*XTVSER_CONFIG_PROJECT_DIRECTV*/

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_CommitDeleteItem(
            _in_ XCATHANDLE     cat_handle,
            _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_CommitDeleteItem)

	XSTATUS stat = X_OK;

	XDEBUG_APIENTER_2(0u, "cat handle = %d prog handle = %d", cat_handle, prog_handle);

    /* check for errors */
	stat = PSC_GetFatalError();
	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        stat = CATALOG_CommitDeleteItemInternal (cat_handle, prog_handle,
				                                 E_DEL_STRATEGY_CANCEL_SRB);
    }
	/* fix status to 37 status */
	if ((stat==W_CATALOG_WAIT_STOP_RECORD) || (stat==W_CATALOG_WAIT_STOP_PLAY) ||
		(stat == XCATALOG_WARN_WAIT_STOP_CONVERSION)) {
        stat=XSTATUS_ASYNCHRONOUS;
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetNumSamePPVItems (XCATHANDLE cat_handle _in_,
                                             XPROGHANDLE prog_handle _in_,
                                             _out_     XULONG *pNum_items)
{
    XDEBUG_DEFINE_FUNC(XCATALOG_GetNumSamePPVItems)

    XSTATUS stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

	if (stat == X_OK) {
        stat = PSCCA_GetNumSameItems (cat_handle, prog_handle, pNum_items);
	}

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_GetSubtotalSizeinKB(XCATHANDLE cat_handle,
                                             XPROGHANDLE prog_handle,
                                             XULONG * aggragte_capacity)
{

    XDEBUG_DEFINE_FUNC(XCATALOG_GetSubtotalSizeinKB)

    XPROGHANDLE checked_prog_handle = XPROGHANDLE_ILLEGAL;/*program handle*/
    XULONG i = 0, num = 0; /*searching on catalog*/
    XSTATUS stat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XSTATUS	handle_stat = X_ERROR; /*program handle status*/
    XBOOL is_strategy_record = XFALSE;	/*program record strategy*/
    XULONG size = 0;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
    XPROGRAM_ID cheched_prog_id = XPROGRAM_ID_ILLEGAL;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /* lock catalog */
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    *aggragte_capacity = size;

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    if (stat == X_OK) {
        stat = XCATALOG_GetProgramId (cat_handle,
			prog_handle, &prog_id);
    }

    if (stat == X_OK && num > 0) {

        handle_stat = XCATALOG_GetItem (cat_handle,
			&checked_prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        if (stat == X_OK) {

            stat = XCATALOG_GetProgramId (cat_handle,
				checked_prog_handle, &cheched_prog_id);
        }

        for (i = 0 ; (stat == X_OK) && (i < num) &&
			(cheched_prog_id != prog_id) ; i++){

            if (stat == X_OK && i > 0) {

                handle_stat = XCATALOG_GetItem (
					cat_handle, &checked_prog_handle, i);
                if ((handle_stat != X_OK) && (stat == X_OK))
                    stat = handle_stat;
            }

            if (stat == X_OK)
                stat = XCATALOG_GetProgramId (
					cat_handle, checked_prog_handle, &cheched_prog_id);

            if (cheched_prog_id != prog_id) {

				if(stat == X_OK){
					stat = XCATALOG_GetPropBool (cat_handle, checked_prog_handle,
						E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
				}

                if (stat == X_OK && (is_strategy_record == XTRUE)) {
                    if (stat == X_OK)

                        stat = XCATALOG_GetPropNumber (
							cat_handle, checked_prog_handle,
							E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG *) & size);

                    if (size > 0 && stat == X_OK)
                        *aggragte_capacity += size;

                    XDEBUG_HIGH_REPORT_3(0u,"PROG ID = %d - PROG SIZE = %u - TOTAL SIZE = %u \n",
						cheched_prog_id, size, *aggragte_capacity);
                }
            }
            /*free program handle*/
            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (
					cat_handle, checked_prog_handle);
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        }

        if (i == 0) {
            if (handle_stat == X_OK)
                stat = XCATALOG_FreeProgramHandle (
					cat_handle, checked_prog_handle);
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        }
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    XDEBUG_HIGH_REPORT_1(0u,"TOTAL SIZE = %u \n", *aggragte_capacity);

	return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/

#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY

PUBFUNC XSTATUS XCATALOG_IsCACompatible(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _out_ XBOOL *is_compatible)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_IsCACompatible)
	XSTATUS stat = X_OK;
	XUCHAR  xinfo_key_buf[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH]; /* buffer into which the CA compatibility key is read from xinfo db */
	XUSHORT xinfo_key_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;
	XDATA key_buf_data;
	XUCHAR out_desc[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH];
    XULONG out_desc_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/


	*is_compatible = XFALSE;

    /* lock catalog */
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if(stat == X_OK) {
		/* read the compatibility key from the xinfo DB */
		key_buf_data.length = xinfo_key_len;
		key_buf_data.data = xinfo_key_buf;
		stat = XCATALOG_GetPropData(cat_handle,prog_handle, E_XCATALOG_PROP_CA_COMPATIBILTY_KEY, &key_buf_data);
	}


	if ((key_buf_data.data == XNULL)||(key_buf_data.length == 0)||(stat != X_OK))
	{
		/* the compatibility key was not properly read from the xinfo DB,
		therefore assume that the event is not compatible */
		*is_compatible = XFALSE;

		XDEBUG_WARNING_1(0u," error while reading the compatibility key from xinfo DB. Assuming event is not compatible. stat = %d", stat);
	}

	if (stat == X_OK)
	{
		stat = XCA_CheckPlayabilityCode(xinfo_key_buf, out_desc,( XUSHORT *) &out_desc_len);

		/* the second byte of the out_desc is the result of the validation (see n3t060.h) */
		if ((stat == X_OK) && (out_desc[2] == E_XCA_IS_COMPATIBLE))
		{
			*is_compatible = XTRUE;
		}

		else
		{
			/* if we come here, it means that:
				 1. Event is not compatible as per the verifier API
			 			OR
			 	2. The call to the verifire API failed
				So we assume that the event is incompatible.
			*/
			*is_compatible = XFALSE;
		}
	}

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	XDEBUG_HIGH_REPORT_4(0u," result = %d for cat_handle = %d prog_handle = %d. API stat = %d", *is_compatible, cat_handle, prog_handle, stat);

	return stat;

}

/*===========================================================================*/

#else

PUBFUNC XSTATUS XCATALOG_IsCACompatible(_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _out_ XBOOL *is_compatible)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_IsCACompatible)
	XSTATUS stat = X_OK;

	/* playability feature is not enabled, therefore return true for all events */
	*is_compatible = XTRUE;
	 return stat;
}

#endif

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddItemInternal (_in_ XCATHANDLE cat_handle,
										 _out_ XPROGHANDLE *pProg_handle,
										 _in_ XLOCATOR_EVENT *pEvent_ref,
										 _in_ XTIME *pTime,
										 _in_ XDURATION duration,
										 _in_ XBOOKING_STRATEGY strategy,
                                         _in_ XPVR_RB_HANDLE pvrRbHandle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_AddItemInternal)

    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL; /*FOR QC*/
    XSTATUS stat = X_OK; /*function status*/
    XSTATUS rbHandleStat = X_OK;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XCATHANDLE rb_cat_handle = XCATHANDLE_ILLEGAL;
    XBOOL isInStopRB_Process = XFALSE;
    int numItemsFound = 0;
    XLOCATOR locator;
	XPVR_DEST_ID destID = XPVR_DEST_ID_ILLEGAL;
    XPROGHANDLE progHandleArray[XCATALOG_MAX_SAME_REF_ITEMS];
    XCONNID	stubXconnId = E_XCONNID_UNDEF;
    XBOOL found = XFALSE;
    RB_HANDLE rbHandle = RB_HANDLE_ILLEGAL;
    RB_HANDLE progRbHandle = RB_HANDLE_ILLEGAL;
    XPROGHANDLE newProgHandle = XPROGHANDLE_ILLEGAL;
    int i = 0;
	XUCHAR chRB_ID = RB_ID_ILLEGAL;

	XDEBUG_APIENTER_5(0u, "(XCATHANDLE:0x%x, XLOCATOR_EVENT:[-], XTIME:[time:%d], XDURATION:%d, XBOOKING_STRATEGY:%d, XPVR_RB_HANDLE:%d)",
		cat_handle, pTime->time, duration, strategy, pvrRbHandle);

    *pProg_handle = XPROGHANDLE_ILLEGAL;

    XUTIL_PrintTimeStamp ((XUCHAR *)"CATALOG_AddItemInternal", XTRUE);
    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
    /* if pvrRbHandle != XPVR_RB_HANDLE_ILLEGAL the strategy must be XTV (not remind and not FG strategy) */
	XDEBUG_ASSERT(
        (pvrRbHandle != XPVR_RB_HANDLE_ILLEGAL && STRATEGY_IS_XTV(strategy) && !STRATEGY_IS_XTV_REMIND(strategy) && !STRATEGY_IS_FOREGROUND_RECORDING(strategy)) ||
        (pvrRbHandle == XPVR_RB_HANDLE_ILLEGAL));
#endif

    if (STRATEGY_IS_FOREGROUND_RECORDING(strategy) && pvrRbHandle == XPVR_RB_HANDLE_ILLEGAL) {
        /*
	 FG bookings must share the booking client RB if there is one
        check if there is a RB that associated to the calling client destination which
		already have that event in it
		*/
        if (stat == X_OK)
            stat = CATALOG_GetFirstDestIDOfClient(cat_handle, &destID);

		if ((stat == X_OK) && (destID == XPVR_DEST_ID_ANY)) {
			XMW_LOCATOR_MakeFromLocatorEvent(pEvent_ref, &locator);
			rbHandleStat = RB_FindBySrc(&locator, &rbHandle);

		} else {
			if (stat == X_OK) {
				stat = XCATALOG_ConvertDestIdToDestLocator (destID, &locator);
			}
        	if (stat==X_OK)
            	rbHandleStat = RB_FindByDestination(&locator, &rbHandle);
		}

        if (stat==X_OK && rbHandleStat!=RB_ERR_NOT_FOUND && rbHandle!=RB_HANDLE_ILLEGAL && (!STRATEGY_IS_XTV_REMIND(strategy)) ) {
            /*
             there is a RB running on this dest, check if the event is part of the RB file
             if the RB is in stopping return error (the client should try booking again later)
			*/
            if (stat == X_OK)
                isInStopRB_Process = RB_IsStopping(rbHandle, &stubXconnId);

            if ((stat == X_OK) && (isInStopRB_Process == XTRUE)) {
                XDEBUG_HIGH_REPORT_0(0u,"Error: RB is in stop process, can't do SFRB for the FG booking.\n");
                stat = X_ERROR;
            }

            if (stat==X_OK)
                stat = RB_GetRBCatalog (RB_HANDLE_ILLEGAL ,&rb_cat_handle);

            if (stat==X_OK)
                stat = XCATALOG_FindByRefAll(rb_cat_handle, pEvent_ref, pTime, &numItemsFound, progHandleArray);

            for (i=0, found = XFALSE ; stat==X_OK && i<numItemsFound ; i++) {
                if (found == XTRUE) {
                    stat = XCATALOG_FreeProgramHandle(rb_cat_handle, progHandleArray[i]);
                    continue;
                }
                if (stat==X_OK){
                    stat = XCATALOG_GetPropNumber(rb_cat_handle, progHandleArray[i],
                        E_XCATALOG_PROP_RB_ID, (XULONG*) &chRB_ID);
						pvrRbHandle = chRB_ID;
                }
                if (stat != X_OK) break;
                if (stat==X_OK)
                    stat = RB_GetHandleByPvrRbHandle(pvrRbHandle, &progRbHandle);
                if (progRbHandle == rbHandle) {
                    *pProg_handle = progHandleArray[i];
                    found = XTRUE;
                }
                else {
                    stat = XCATALOG_FreeProgramHandle(rb_cat_handle, progHandleArray[i]);
                }
            } /* <--- end of for loop */
            if (stat != X_OK)
                /* if there is an error, free all program handles, ignore errors */
                for (i=0 ; i<numItemsFound ; i++)
                    XCATALOG_FreeProgramHandle(rb_cat_handle, progHandleArray[i]);
        }
    } /* <--- end of if (STRATEGY_IS_FOREGROUND_RECORDING(strategy)) */

    if (*pProg_handle != XPROGHANDLE_ILLEGAL) {
        /* event was found in the RB catalog */
        if (stat == X_OK) {
            stat = XCATALOG_AddItemFromRB(rb_cat_handle, *pProg_handle, &newProgHandle);
        }
        /* do commit because otherwise the show item may not work if the event is marked as "temp" */
        if (stat == X_OK) {
            //stat = CATALOG_CommitItem (rb_cat_handle, newProgHandle, E_COMMIT_CHANGE_SORT);
            //printf("\nCalling from CATALOG_AddItemInternal\n");
            stat = CATALOG_CommitItem (rb_cat_handle, newProgHandle, E_COMMIT_ADD);
        }
        /*
		convert the prog handle of the RB catalog to prog handle of the calling client catalog,
        and free the RB catalog prog handle
		*/
        if (stat == X_OK) {
            stat = XCATALOG_GetProgramId(rb_cat_handle, newProgHandle, &prog_id);
        }
        if (stat == X_OK) {
            stat = XCATALOG_FreeProgramHandle (rb_cat_handle, newProgHandle);
        }
        if (stat == X_OK) {
//			myprintf("\nCATALOG_FindById From Program3");
            stat = XCATALOG_FindById(cat_handle, pProg_handle, prog_id);
        }

        /*
        the temp_SFRB flag is on, so we must call startProcess internal
		*/
        if (stat == X_OK)
            stat = CATALOG_StartProcessInternal (cat_handle, *pProg_handle);
        XDEBUG_HIGH_REPORT_0(0u,"Event already exists in RB, the FG booking request did SFRB.\n");
    }


		/*
		<--- *pProg_handle == XPROGHANDLE_ILLEGAL
		(strategy == BG) or (strategy == FG and event not found in the RB catalog) or
		(pvrRbHandle != XPVR_RB_HANDLE_ILLEGAL)
		add a new program to the catalog
		*/
	if(stat == X_OK && found == XFALSE){

			stat = CATALOG_actualAddItem(cat_handle, pProg_handle, pEvent_ref, pTime, duration, strategy);
			XDEBUG_LOW_REPORT_1(0u, "after CATALOG_actualAddItem,stat=%d",stat);
		}




	else if ((stat == X_OK) && (STRATEGY_IS_XTV(strategy))) {
		if ((stat == X_OK) && (EVENT_InRecordedState (rb_cat_handle, *pProg_handle) == XTRUE) &&
			(EVENT_IsPast (rb_cat_handle, *pProg_handle) == XFALSE)) {
					XDEBUG_HIGH_REPORT_1(0u,"STRATEGY SET RESUME RECORDING in additeminternal for prog_handle = %d",*pProg_handle);
				stat = CATALOG_SetPropBooleanInternal (rb_cat_handle, *pProg_handle,E_XCATALOG_PROP_STRATEGY_RESUME,XTRUE,XTRUE);
        }
    }

	XDEBUG_LOW_REPORT_1(0u, "after E_XCATALOG_PROP_STRATEGY_RESUME,stat=%d",stat);


	if (pvrRbHandle != XPVR_RB_HANDLE_ILLEGAL) {
        if (stat == X_OK)
            stat = CATALOG_SetIsReviewBuffer (cat_handle, *pProg_handle, pvrRbHandle, XTRUE);
    }
    XDEBUG_LOW_REPORT_1(0u, "after CATALOG_SetIsReviewBuffer,stat=%d",stat);

/*CQ464031*/
#ifdef PSC_DEBUG_ON
    if ((stat == X_OK) && (prog_id == XPROGRAM_ID_ILLEGAL))
        stat = XCATALOG_GetProgramId(cat_handle, *pProg_handle, &prog_id);/* for debug output */
#endif

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	MIL_LOG_3(stat, EVENT_BOOKED__XCATHANDLE_x_XPROGRAM_ID_d_STATUS_d,
		cat_handle, prog_id, stat);

    XDEBUG_HIGH_REPORT_3(0u,"QC: Event Booked:chandle:%x,pid:%d,status:0x%x\n",
		cat_handle, prog_id, stat);

    XUTIL_PrintTimeStamp ((XUCHAR *)"CATALOG_AddItemInternal", XFALSE);

	XDEBUG_APIEXIT_2(0u, "(XSTATUS:%d, XPROGHANDLE*:%d)", stat, *pProg_handle);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
/* should we seperate initial messages then external messages?*/
PUBFUNC XSTATUS CATALOG_ReceiveMessage (XMSG *msg,
										XBOOL *b_used)
{

    XDEBUG_DEFINE_FUNC(CATALOG_ReceiveMessage)

    XSTATUS stat;
    stat = X_OK;

    XDEBUG_APIENTER_4(0u,"(XMSG:[msg_class:%d, type:%d, info:[l[0]:0x%x, l[1]:0x%x]])", msg->msg_class, msg->type, msg->info.l[0], msg->info.l[1]);

    XDEBUG_HIGH_REPORT_2(0u,"%d,%d\n", msg->XCLASS, msg->XTYPE);

    switch (msg->XCLASS) {
    case PSC_MSG_CLASS:
        switch (msg->XTYPE) {
        case E_PSC_NOTIFY_INTERNAL_CATALOG_TO_REMOVE:
            stat = CATALOG_HandleProgramToDeleteMsg(msg);
            break;
        case E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_MANUAL_REC_LINK:
            stat = CATALOG_HandleAddLinkedManualRecordMsg(msg -> CATALOG_MSG_PROGRAM_ID);
            break;
        case E_PSC_NOTIFY_INTERNAL_CATALOG_DEBUG_TIMER:
			stat = CATALOG_DEBUG_ReceiveMessage(msg, b_used);
			break;
#ifdef XTVSER_FEATURE_FIT_SUPPORT
		case E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_FAKE_EVENT:
			XCATALOG_AddFakeEventAsync(msg -> CATALOG_MSG_FAKE_EVENT_QUOTA_ID);
			break;
#endif /*XTVSER_FEATURE_FIT_SUPPORT*/

        default:
            XDEBUG_HIGH_REPORT_2(0u,"%d,%d unknown\n", msg->XCLASS, msg->XTYPE);
            break;
        } /*switch type*/
        break;
    } /* switch class*/

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CommitDeleteItemInternal(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle,
												 XULONG delete_strategy)
{
    XDEBUG_DEFINE_FUNC(CATALOG_CommitDeleteItemInternal)

    XPROGRAM_ID		prog_id = XPROGRAM_ID_ILLEGAL;	/*to be used with connections*/
	XHISTORY_STATE	history_state = E_XHISTORY_STATE_UNDEF;
	XCATALOG_CONFIRM_DELETION_STATUS confirm_deletion_stat = E_XCATALOG_CONFIRM_DELETION_STATUS_ILLEGAL; /* confirmation before actual delete */
	XBOOL	is_group_header = XFALSE;
	XBOOL	is_RB = XFALSE;
	XBOOL	pbSaveRequested = XFALSE;
	XSTATUS	stat;
    XSTATUS	temp_stat;
	XBOOL	is_lock = XFALSE;

	XDEBUG_APIENTER_3(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XULONG:%d)",cat_handle, prog_handle, delete_strategy);

    /*note: this function deletes programs-if they are in
	record/play mode it requests stop and programs will be deleted
    only after record and/or playback stopped.*/

	/* Handle group deletion */
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_GROUP_HEADER, &is_group_header);
	XERR_GO(stat == XSTATUS_OK);
    if (is_group_header == XTRUE)
	{
		stat = Catalog_DeleteGroupMembers(cat_handle,prog_handle);
		XERR_GO(stat == XSTATUS_OK);
	}

	LOCK_XCATALOG(stat, cat_handle, is_lock);	XERR_GO(stat == XSTATUS_OK);

 	stat = CATALOG_IsReviewBufferItem (cat_handle, prog_handle, &is_RB);
	XERR_GO(stat == XSTATUS_OK);

	/* Check the input delete_strategy - this function sets default valuos on error*/
	CATALOG_CheckDeleteStrategy(delete_strategy, is_RB);

	/* Wait for all RBs to finish their asynchronous stop process (if needed) */
	stat = CATALOG_IsSavedOrSaveingItemFromRB(cat_handle, prog_handle, &pbSaveRequested);	XERR_GO(stat == XSTATUS_OK);
	if (pbSaveRequested == XTRUE)
	{
		UNLOCK_XCATALOG(stat, cat_handle, is_lock);		/* Unlock the catalog */
		XERR_GO(stat == XSTATUS_OK);
		/* TBD- should we realy not care about the return status of RB_WaitStop? */
		RB_WaitStop(RB_HANDLE_ILLEGAL);
		LOCK_XCATALOG(stat, cat_handle, is_lock);		/* Relock the catalog */
		XERR_GO(stat == XSTATUS_OK);
	}

    if ( (is_RB == XTRUE) &&
		 ((delete_strategy & E_DEL_STRATEGY_CANCEL_SRB) != 0) )
	{	/* The event should now be hidden */
        stat = CATALOG_CancelSaveFromRB(cat_handle, prog_handle, delete_strategy);
		XERR_GO(stat == XSTATUS_OK);
    }
    else
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);
		XERR_GO(stat == XSTATUS_OK);

		/*get program id*/
		stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);
		XERR_GO(stat == XSTATUS_OK);

        /* Save action for debug journaling*/
        CATALOG_DEBUG_SaveAction(prog_id, cat_handle, E_XCATALOG_JOURNAL_ACTION_DELETE,0);

        /* If program is recorded, needs to stop its recording */
		stat = CATALOG_StopRecording(cat_handle, prog_handle, delete_strategy, prog_id, history_state);
		XERR_GO( ((stat == XSTATUS_OK) || (stat == W_CATALOG_WAIT_STOP_RECORD)) );
		temp_stat = stat;

        /* Check if program is playing and if it is stop all its playbacks */
		stat = CATALOG_StopPlaying(cat_handle, prog_handle, delete_strategy, prog_id, history_state);
		XERR_GO( ((stat == XSTATUS_OK) || (stat == W_CATALOG_WAIT_STOP_PLAY)) );
		temp_stat = (temp_stat == XSTATUS_OK)  ? stat : temp_stat;

		/* Check if program is scheduled and if it is, Stop the CA Conversion */
		stat = CATALOG_StopConversion(cat_handle, prog_handle, delete_strategy, prog_id, history_state);
		if ( ((stat == XSTATUS_OK) && ((delete_strategy & E_DEL_STRATEGY_IGNORE_RUNNING) == 0)) )
		{
			stat = temp_stat;
		}
		XERR_GO(stat == XSTATUS_OK);

        /* set program as to delete, so if deletion process will be cut in the middle due to power off,
			this program will be deleted at deleteCleanup.
		   Also this flag will be used when need to wait for program to stop record/playback. */
		if ( ((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) != 0) &&
			 (history_state != E_XHISTORY_STATE_UNDEF) )
		{	/* No commit here since otherwise program might be filtered out of catalog */
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
												 E_XHISTORY_STATE_SAVING, XFALSE);
		}
		else
		{	/* No commit here since otherwise program might be filtered out of catalog */
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XTRUE, XFALSE);
		}
		XERR_GO(stat == XSTATUS_OK);


		UNLOCK_XCATALOG(stat, cat_handle, is_lock);	/* unlock catalog before getting confirmation */
		XERR_AB(stat == XSTATUS_OK);
		/* get confirmation from all clients that have registered confirm-deletion callbacks */
		stat = CATALOG_GetDeleteConfirmation(prog_id, &confirm_deletion_stat);
		XERR_GO(stat == XSTATUS_OK);
		XDEBUG_HIGH_REPORT_2(0u, "Delete confirmation for pid: %d, stat: 0x%x",
													prog_id, confirm_deletion_stat);

		if (confirm_deletion_stat == E_XCATALOG_CONFIRM_DELETION_STATUS_WAIT)
		{	/* If one of the clients does not approve deletion - return XSTATUS_ASYNCHRONOUS and do not delete */
			XDEBUG_HIGH_REPORT_0(0u, "QC:Event was not removed because deletion was not confirmed");
			stat = XSTATUS_ASYNCHRONOUS;
		}
		else
		{	/* Do the actual deletion */
			stat = CATALOG_actualDelete (cat_handle, prog_handle, delete_strategy);
			MIL_LOG_3(stat, EVENT_DELETED__XCATHANDLE_x_XPROGRAM_ID_d_STATUS_d, cat_handle, prog_id, stat);
			XDEBUG_HIGH_REPORT_3(0u, "QC:Event Removed:chandle:%x, pid:%d, status:0x%x",
														cat_handle, prog_id, stat);
		}
    } /*( (is_RB == XTRUE) && ((delete_strategy & E_DEL_STRATEGY_CANCEL_SRB) != 0) ) */

	XDEBUG_EXIT_POINT;
	UNLOCK_XCATALOG(temp_stat, cat_handle, is_lock);		/* unlock catalog if needed */

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_StartAddItem(_in_ XCATHANDLE cat_handle,_out_ XPROGHANDLE *prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_StartAddItem)

	XSTATUS stat = X_OK;


#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY

	XDATA	PlayabilityCode;

	XUCHAR  key_buf[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH];
	XUSHORT out_desc_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;

#endif
	XPROGRAM_ID prog_id = XPROGHANDLE_ILLEGAL;
	XCATHANDLE cat_handle_psc = 0;
	XULONG Number = 0;

	//old = X_NDS_OS_Get_Time_In_MSeconds();

	if( X_OK == CATALOG_GetInternalHandle(&cat_handle_psc))
	{
		if( X_OK == XCATALOG_SqliteGetNumWoRefresh(cat_handle_psc,&Number))
		{
			XDEBUG_LOW_REPORT_0(0u,"New implementation here.");
		}
#if 0
		else
		{
		}
#endif
		if( Number > ( XCATALOG_MAX_SIZE - 3))
		{
			stat = CATALOG_checkSize(cat_handle);
			XDEBUG_LOW_REPORT_0(0u,"Old implementation here");
		}
	}
	else
	{
		stat = CATALOG_checkSize(cat_handle);
		XDEBUG_LOW_REPORT_0(0u,"Old implementation here");

	}

	/* Verify there is room for another program. */
	/*if (stat == X_OK) {
		stat = CATALOG_checkSize(cat_handle);
	}*/
	//new = X_NDS_OS_Get_Time_In_MSeconds();
	//	myprintf("\nTime taken in CATALOG_checkSize is %d\n",(new-old));
	/*create new program */
	if (stat == X_OK)
		stat = XINFO_New_Program (cat_handle, prog_handle);

	if (stat != X_OK) {
		*prog_handle = XPROGHANDLE_ILLEGAL;
	}

	/*Insert into appropriate table*/
	if( X_OK == stat )
	{
		stat = XCATALOG_InsertIntoTable((XPROGRAM_ID *)prog_handle,&prog_id);
		XDEBUG_LOW_REPORT_2(0u, "After XCATALOG_InsertIntoTable prog_id=%d, prog handle=%d",prog_id,*prog_handle);
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetProgramId(cat_handle, *prog_handle, &prog_id);
		current_added_prog = prog_id;
	}
//	myprintf("\nAfter calling XCATALOG_GetProgramId,stat=%d,current_added_prog=%d\n",stat,current_added_prog);
	XDEBUG_LOW_REPORT_2(0u, "After XCATALOG_GetProgramId stat=%d, prcurrent_added_prog=%d",stat,current_added_prog);

	stat = X_OK;

	/* Set default values for all relevant properties. */
	if (stat == X_OK) {
		stat = CATALOG_SetDefaultValues (cat_handle, *prog_handle);
	}

	/* Set general booking properties, */
	if (stat == X_OK) {
		stat = CATALOG_SetAddItemProperties (cat_handle, *prog_handle);
	}


#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY

	    stat = XCA_GetPlayabilityCode (&key_buf,&out_desc_len);

		 
	       XDEBUG_HIGH_REPORT_0(0u,"Got the Playability Code from Verifier\n");
	
		if (stat == X_OK ) {
			PlayabilityCode.data = (XUCHAR *)&key_buf;
			PlayabilityCode.length = out_desc_len;
	
			if(stat == X_OK)
				stat = XCATALOG_SetPropData(cat_handle,*prog_handle, E_XCATALOG_PROP_CA_COMPATIBILTY_KEY,(XCDATA*)&PlayabilityCode);


		
		}
	
	
	#endif


	XDEBUG_LOW_REPORT_1(0u, "After calling CATALOG_SetAddItemProperties,stat=%d",stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_CommitAddItem(XCATHANDLE cat_handle,XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CommitAddItem)

	XSTATUS stat = X_OK;

	/* Refresh DB */
	if (stat == X_OK)
	{
		//printf("\nCalling from CATALOG_CommitAddItem\n");
		stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_ADD);
	}

	if (stat == X_OK) {
		stat = CATALOG_StartProcessInternal(cat_handle, prog_handle);
	}

	current_added_prog = XPROGRAM_ID_ILLEGAL;

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_notifyPropertyChanged(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP prop_num,
											  XBOOL notify_clients)
{

    XDEBUG_DEFINE_FUNC(CATALOG_notifyPropertyChanged)
    XSTATUS stat = X_OK;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
    XUCHAR updates = UPDATE_DEFAULT;
	PSC_EVENT_DATA event_data; /* the data related to the internal notification */

	/*name of booking client of that program*/
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;



    stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);

	if(prog_id == current_added_prog) //disable notify from catalog to clients to increase performance
		return stat;

	/* send internal notification to other psc modules */
	if (stat == X_OK) {
		event_data.catalog_data.prog_id = prog_id;
		event_data.catalog_data.prop_num = prop_num;
        stat = XTV_Notify (E_PSC_EVENT_CATALOG_PROP_CHANGED, &event_data);
	}

    /* if event is not temp event send notification to PSC clients */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_UPDATES_TEMPORARY, (XULONG *) &updates);
    }
    if ((stat == X_OK) && (!UPDATE_IS_TEMP(updates)) && (notify_clients == XTRUE)) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);

        if (stat == X_OK)
        stat = XCLIENT_NotifyEvent (E_XCATALOG_NOTIFY_PROGRAM_UPDATED,
			prog_id, prop_num, clientID);
    }

    return stat;
}
/*===========================================================================*/
#ifdef XTVSER_FEATURE_PCDB

PUBFUNC XSTATUS CATALOG_notifyPropertySetChanged(XCATHANDLE cat_handle,XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_notifyPropertySetChanged)
    XSTATUS stat = X_OK;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;

    stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);

    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);
    }
        if (stat == X_OK){
        stat = XCLIENT_NotifyEvent (E_XCATALOG_NOTIFY_PROPERTY_SET_UPDATED,
			prog_id, 0, clientID);
    }
    return stat;
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddLinkedEvent (XCATHANDLE cat_handle,
                                        XPROGHANDLE prog_handle_head,
                                        CATALOG_LINKED_INFO *info)
{

    XDEBUG_DEFINE_FUNC(CATALOG_AddLinkedEvent)

    XPROGHANDLE prog_handle_linked = XPROGHANDLE_ILLEGAL;/*linked program handle*/
    XPROGRAM_ID lead_prog_id = XPROGRAM_ID_ILLEGAL; /*linked program id*/
    XPROGRAM_ID linked_prog_id = XPROGRAM_ID_ILLEGAL; /*linked program id*/
    XBOOKING_STRATEGY strategy = 0;         /*strategy of linked event*/
    XSTATUS stat = X_OK;					/*function status*/
    XSTATUS handle_stat = X_ERROR;          /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR;
    XEVENT_EXT_STATUS head_ext_stat = 0;
    XEVENT_EXT_STATUS linked_ext_stat = 0;
   	XPRIORITY head_priority = E_XPRIORITY_NULL;
    XRECORD_MAN_FREQUENCY frequency = E_XRECORD_MAN_FREQUENCY_ONCE;
    XLONG dst_Diff = 0;
    XBOOL is_exist = XFALSE;
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;
	XBOOL is_linked_flag = XFALSE; /* whether the event info contains linked flag or not */
	XBOOL is_parental_lock = XFALSE; /* parental lock status */
	XBOOL is_radio_service = XFALSE; /* whether program is on a radio service or not */
#ifdef RECORD_EXTENSIONS
	XDURATION start_extension;
	XDURATION end_extension;
#endif
#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	/*in DirecTV series id is string*/
    XUCHAR head_series_id_char[MW_MAX_SERIES_ID_SIZE];
	XDATA head_series_id;
	head_series_id.data = head_series_id_char;
	head_series_id.length = MW_MAX_SERIES_ID_SIZE;
#else
    XULONG head_series_id = SER_DEF_ID_NUMBER;
#endif

#ifdef XTVSER_FEATURE_EGT_EXTENSION
    XULONG end_guard_time_ext = 0;
#endif /* XTVSER_FEATURE_EGT_EXTENSION  */

	XDEBUG_APIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, CATALOG_LINKED_INFO:[-])",cat_handle, prog_handle_head);

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
        stat = CATALOG_IsLinkedFlag (info, &is_linked_flag);
	}
    /* Check if linked event alreadt exists, and if so, mark it as linked. */
    if (stat == X_OK) {

        stat = CATALOG_checkLinkedExists(cat_handle,
			prog_handle_head, info -> event_locator, info->start_time, is_linked_flag, &is_exist);

    }
    if ((stat == X_OK) && (is_exist)) {
        stat = W_CATALOG_PROGRAM_ALREADY_EXIST;
    }
    /*strategy should be same as previous program, except FG & BG which should be cleared */
    if (stat == X_OK) {

		/* Get booking strategy of head program*/
        stat = CATALOG_GetBookingStrategy(cat_handle,prog_handle_head,&strategy);

        /*if there is a linked event , we want to get it. otherwise - no*/
        if (stat == X_OK) {
            if (is_linked_flag == XTRUE) {
                STRATEGY_SET_LINK (strategy);
            }
            else {
                STRATEGY_CLR_LINK (strategy);
            }
        }
        /* Clear FG & BG bits */
        if (stat == X_OK) {
                STRATEGY_CLR_BACKGROUND_RECORDING(strategy);
                STRATEGY_CLR_FOREGROUND_RECORDING(strategy);
		}
    }
	if (stat == X_OK) {
    /*add linked event if it doesn't already exist. */
    if (CATALOG_IsManualRecordItem(cat_handle,
		prog_handle_head)) {

		/* Manual recordings are BG */
		STRATEGY_SET_BACKGROUND_RECORDING(strategy);

        /* Add manual record linked item */
        if (stat == X_OK) {

            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle_head, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY,
				(XULONG *) & frequency);

        }
        /* next time of linked manual record should consider DST differences.*/
        if (stat == X_OK)
            stat = TDATE_GetDST_Diff(info -> start_time, &dst_Diff);
        if (stat != X_OK) {
            XDEBUG_HIGH_REPORT_1(0u,"TDATE_GetDST stat=%d \n", stat);
        }
        if (stat == X_OK && dst_Diff != 0)					/*NEW_DST*/
            info -> start_time = TDATE_Add(info -> start_time, dst_Diff);


        /*add linked event -should we lock db?*/
        if (stat == X_OK)

            handle_stat = XCATALOG_AddManualItem(
				cat_handle, &prog_handle_linked, &(info->event_locator), &(info -> start_time),
				info->duration, strategy, frequency); /* NEW_MANREC */

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_linked, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, frequency,
				XTRUE);

    }
    else { /* non manual recordings */

		/* Set back to default strategy */
		stat = CATALOG_getDefaultFG(&strategy);

        /* SARA_: Used to be addXSIItem with XTRUE at the end. */
        if (stat == X_OK)

            handle_stat = CATALOG_actualAddItem (cat_handle,
				&prog_handle_linked,  &(info->event_locator), &(info -> start_time), info->duration,
				strategy);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
    	}
	} /* if(STAT==X_OK) */
    /* Set properties that come from MW */
    /* duration property */
    if (stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_DURATION, info->duration, XFALSE);
	}
#ifdef RECORD_EXTENSIONS
	if (stat == X_OK) {
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle_head,E_XCATALOG_PROP_START_TIME_EXTENSION,(XULONG *)&start_extension);
	}
	if (stat == X_OK) {
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle_head,E_XCATALOG_PROP_END_TIME_EXTENSION,(XULONG *)&end_extension);
	}

    if (stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_START_TIME_EXTENSION, start_extension, XFALSE);
	}

    if (stat == X_OK)
	{
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_END_TIME_EXTENSION, end_extension, XFALSE);
	}
#endif

	if (info -> is_cached_valid == XTRUE)
	{
		if(stat == X_OK)
		{
        stat = XCATALOG_SetCachedData (cat_handle, prog_handle_linked, &(info -> cached_data));
	}
		if(stat == X_OK)
		{
			stat = XCATALOG_SetPropBool(cat_handle, prog_handle_linked, E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XTRUE);
		}
	}

	if ((stat == X_OK) && (info -> is_extended_valid == XTRUE)) {
        stat = XCATALOG_SetExtendedData (cat_handle, prog_handle_linked, &(info -> extended_data));
	}
    /* Set PSC properties */
    /*program was added as linked so we need to set it*/
    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_ADDED_AS_LINKED, (XULONG) XTRUE, XFALSE);

    /*set at head event , next program event id*/
    if (stat == X_OK) {

        stat = XCATALOG_GetProgramId (cat_handle,
			prog_handle_linked, &linked_prog_id);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_head, E_XCATALOG_PROP_LINK_ID, linked_prog_id, XTRUE);

    }
    if (stat == X_OK) {

        stat = XCATALOG_GetProgramId (cat_handle,
			prog_handle_head, &lead_prog_id);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_linked, E_XCATALOG_PROP_LEAD_ID, lead_prog_id, XFALSE);

    }
    /* set extended status - keep ant taping allowed same as head. */
    if (stat == X_OK) {

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY,
			(XULONG *) & head_ext_stat);

    }
    if (stat == X_OK) {
        if (EXT_STAT_IS_TAPING_ALLOWED(head_ext_stat)) {
            EXT_STAT_SET_TAPING_ALLOWED(linked_ext_stat);
        }
        else {
            EXT_STAT_CLR_TAPING_ALLOWED(linked_ext_stat);
        }
        if (EXT_STAT_IS_KEEP(head_ext_stat)) {
            EXT_STAT_SET_KEEP(linked_ext_stat);
        }
        else {
            EXT_STAT_CLR_KEEP(linked_ext_stat);
        }

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, linked_ext_stat,
			XFALSE);

    }
    /* set series link same as head */
    if ((stat == X_OK) && (STRATEGY_IS_SERIES(strategy))) {
#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	/*in DirecTV series id is string*/
		stat = XCATALOG_GetPropData (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_SERIES_ID, &head_series_id);

        if (stat == X_OK) {

            stat = CATALOG_SetPropDataInternal (cat_handle,
				prog_handle_linked, E_XCATALOG_PROP_SERIES_ID,(XCDATA*)&head_series_id, XFALSE);

        }
#else
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_SERIES_ID, &head_series_id);

        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle_linked, E_XCATALOG_PROP_SERIES_ID, head_series_id, XFALSE);

        }
#endif
    }

    /* client id the same as the head client. */
    if (stat == X_OK) {

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);

    }
    if (stat == X_OK) {

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_BOOKING_CLIENT_ID, clientID, XFALSE);

    }

    /* parental lock status will be "or" with the head status. */
    if (stat == X_OK) {

        stat = XCATALOG_GetPropBool (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_PARENTAL_LOCK, &is_parental_lock);

    }
    if ((stat == X_OK) && (is_parental_lock == XTRUE)) {

        stat = CATALOG_SetPropBooleanInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_PARENTAL_LOCK, XTRUE, XFALSE);

    }

    /* copy radio service flag from head to linked */
    if (stat == X_OK) {

        stat = XCATALOG_GetPropBool (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_RADIO_SERVICE, &is_radio_service);

    }
    if (stat == X_OK) {

        stat = CATALOG_SetPropBooleanInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_RADIO_SERVICE, is_radio_service, XFALSE);

    }

	/* Priority will be the same as head priority. */
    if (stat == X_OK) {

        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_PRIORITY, (XULONG *) & head_priority);

    }
    if (stat == X_OK) {

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_PRIORITY, head_priority, XFALSE);

    }
#ifdef XTVSER_FEATURE_EGT_EXTENSION

/* Copy end guard time extension */
	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION, &end_guard_time_ext);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle_linked, E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION, end_guard_time_ext, XFALSE);
	}

#endif /* XTVSER_FEATURE_EGT_EXTENSION  */
    if (stat == X_OK)

        stat = XCATALOG_FinishProcess (cat_handle, prog_handle_linked, XTRUE);

    /*unlock and free program handle*/
    if (handle_stat == X_OK)

        handle_stat = XCATALOG_FreeProgramHandle (
			cat_handle, prog_handle_linked);

    if ((handle_stat != X_OK) && (stat == X_OK))
        stat = handle_stat;
    if (stat == W_CATALOG_PROGRAM_ALREADY_EXIST) {
        stat = X_OK;
    }
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddManualLinkedEvent (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_AddManualLinkedEvent)

	XSTATUS				stat=X_OK;
	XSTATUS cat_lock_stat=X_ERROR;	/*catlog lock status*/
	XRECORD_MAN_FREQUENCY	Frequency=0;
	CATALOG_LINKED_INFO	info;      /* linked event information */
	XPROGRAM_ID linked_id=XPROGRAM_ID_ILLEGAL;	/*linked program id*/

	XDEBUG_APIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)",cat_handle, prog_handle);

	/*lock catalog*/
	if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
		stat=cat_lock_stat;
	}

	if (stat==X_OK)
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_LINK_ID,&linked_id);

    if (stat==X_OK && CATALOG_IsManualRecordItem(cat_handle,prog_handle) &&
			(linked_id==XPROGRAM_ID_ILLEGAL))
	{
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, (XULONG*)&Frequency);
		if(stat==X_OK && Frequency != E_XRECORD_MAN_FREQUENCY_ONCE)
		{
            stat=CATALOG_GetManualRecordLinkedInfo (cat_handle,prog_handle,&info);
			if (stat == X_OK) {
                stat=CATALOG_AddLinkedEvent (cat_handle,prog_handle,&info);
			}
		}
	}


	/*unlock catalog*/
	if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
		stat=cat_lock_stat;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_AddReviewBuffer(XCATHANDLE cat_handle,
                                        XPROGHANDLE *prog_handle,
                                        XLOCATOR_EVENT *event_ref,
										XPVR_RB_HANDLE pvrRbHandle)
{ /* NEW_RB */

    XDEBUG_DEFINE_FUNC(CATALOG_AddReviewBuffer)

    XTIME current_time = XTIME_NULL;		/*current time*/
    XBOOKING_STRATEGY strategy = 0;			/*strategy of program*/
    XSTATUS stat = X_OK;					/*function status*/
#ifdef PSC_DEBUG_ON
	XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
#endif

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    if (stat == X_OK) {
        STRATEGY_SET_XTV(strategy);
    }

	if (stat == X_OK) {
		stat = CATALOG_getDefaultFG(&strategy);
    }

    /*get time*/
    if (stat == X_OK)
        stat = TDATE_GetCurrent (&current_time);

    /*add item*/
    if (stat == X_OK) {
        stat = CATALOG_AddItemInternal (cat_handle, prog_handle, event_ref, &current_time,
            0x7FFFFFFF, strategy, pvrRbHandle);
    }
	XDEBUG_LOW_REPORT_1(0u, "after CATALOG_AddItemInternal,stat=%d",stat);
	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,*prog_handle, E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID,
		 XTRUE, XTRUE);

/*CQ464031*/
#ifdef PSC_DEBUG_ON
	if (stat == X_OK)
		stat = XCATALOG_GetProgramId (cat_handle, *prog_handle, &prog_id);
#endif

    XDEBUG_HIGH_REPORT_1(0u,"RB - %d - end\n", prog_id);

    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_DeleteItem(XCATHANDLE cat_handle,
						   XPROGHANDLE prog_handle)
{

    XDEBUG_DEFINE_FUNC(CATALOG_DeleteItem)

    XSTATUS stat;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

    stat = X_OK;

    /*see comments in commit - need to decide what should be done in commit
    and what should be done here. As for now we only set the delete flag
	for conflict resolution*/

    /*catalog lock*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    /*delete*/
    if (stat == X_OK)
        stat = XINFO_Delete_Program(cat_handle, prog_handle);

    /*catalog unlock*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);

    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_UndeleteItem(XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle)
{

    XDEBUG_DEFINE_FUNC(CATALOG_UndeleteItem)

    XSTATUS stat;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/

    stat = X_OK;

    /*catalog lock*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*undelete*/
    if (stat == X_OK)
        stat = XINFO_Undelete_Program (cat_handle, prog_handle);

    /*catalog unlock*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsDeletedItem (XCATHANDLE cat_handle,
                               XPROGHANDLE prog_handle,
                               XBOOL *isDeleted)
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsDeletedItem)

    XSTATUS stat ;
    XSTATUS cat_lock_stat = X_ERROR;

    stat = X_OK;

	stat = PSC_GetFatalError();

	if ((stat == X_OK) && (cat_handle == XCATHANDLE_ILLEGAL)) {
		stat = E_CATALOG_NULL_POINTER;
	}

    /* lock catalog */
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock(cat_handle);
        stat = cat_lock_stat;
    }
    /*needs to call XINFO layer*/
    if (stat == X_OK)
        stat = XINFO_Is_Delete (cat_handle, prog_handle, isDeleted);

    /* unlock catalog */
    if (cat_lock_stat == X_OK) {
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    }
    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_actualDelete (XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle,
                                      XULONG delete_strategy)
{

    XDEBUG_DEFINE_FUNC(CATALOG_actualDelete)

	/*id of deleted program to send to application*/
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

	/*message we send to application to tell it,
	deletion is finished*/
    XMSG msg;

    XBOOL is_change = XFALSE;	/*is changed*/
    XSTATUS stat = X_OK;        /*function status*/
    XSTATUS cat_lock_stat = X_ERROR;/*catalog lock*/
    XBOOL is_RB = XFALSE;
    XBOOL is_ca_delete = XFALSE;/* Whether to delete from ca module or not */
	XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;

#ifdef TIME_STAMP_DEBUG

    XDEBUG_HIGH_REPORT_2(0u,"CATALOG_actualDelete Before X_NDS_OS_Get_Time_In_Ticks=%u, T.P.S=%u \n",
		X_NDS_OS_Get_Time_In_Ticks(), X_NDS_OS_Time_Tick_Per_Sec());

#endif

    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /*get program id to send it to application*/
    if (stat == X_OK)

        stat = XCATALOG_GetProgramId (cat_handle,
			prog_handle, &prog_id);


    XDEBUG_HIGH_REPORT_2(0u," 1 :id [%d] stat[0x%x]\n", prog_id, stat);

	if(stat == X_OK)
	{
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, (XULONG*)&history_state);
	}

	if((stat == X_OK) && (((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) &&
		(history_state == E_XHISTORY_STATE_SAVED ||
		history_state == E_XHISTORY_STATE_SAVING))==XFALSE))
	{
    /*do all the things that we do in delete*/
        stat = CATALOG_DeleteItem (cat_handle, prog_handle);
	}

	/*CQ54657: Calling XSEMS_Delete() after CATALOG_DeleteItem(),
	*so that if XSEMS_Update() is called in case the list was full,  the deleted item is not added again into the list.*/
    /*update SEMS without program*/
    if (stat == X_OK)
        stat = XSEMS_Delete (cat_handle, prog_handle);
    if (stat == E_PSC_TUNING_INFO_NOT_AVAILABLE) {
        XDEBUG_ERROR_0(0u,"delete before xsems exist\n");
        stat = X_OK;
    }

    XDEBUG_HIGH_REPORT_2(0u," 2 :id [%d] stat[0x%x]\n", prog_id, stat);

    if (stat == X_OK) {
        is_ca_delete = (XBOOL)(delete_strategy & E_DEL_STRATEGY_DEL_CA);
        stat = PSCCA_DeleteItem(cat_handle, prog_handle, is_ca_delete);

		if( stat == PPVMAN_ERR_INVALID_HANDLE )
		{
			/* Ignore this error. The ppv event is not in the database
			as it was already deleted.*/
			stat = X_OK;
		}
    }
    /* Attempt to delete file without checking if already exist -
	to make sure file is deleted. */
    if (stat == X_OK) {
        stat = CATALOG_IsReviewBufferItem(cat_handle,prog_handle, &is_RB) ;
    }
    if ((stat == X_OK) && (!is_RB)) {
#ifdef TIME_STAMP_DEBUG
        XDEBUG_HIGH_REPORT_2(0u,"XINFO_Commit_Delete_Program Before X_NDS_OS_Get_Time_In_Ticks=%u, T.P.S=%u \n",
			X_NDS_OS_Get_Time_In_Ticks(), X_NDS_OS_Time_Tick_Per_Sec());
#endif

        stat = CATALOG_deleteRecordFile (cat_handle,prog_handle, XFALSE);

#ifdef TIME_STAMP_DEBUG

        XDEBUG_HIGH_REPORT_2(0u,"XINFO_Commit_Delete_Program After X_NDS_OS_Get_Time_In_Ticks=%u, T.P.S=%u \n",
			X_NDS_OS_Get_Time_In_Ticks(), X_NDS_OS_Time_Tick_Per_Sec());

#endif

    }
    XDEBUG_HIGH_REPORT_2(0u," 4 :id [%d] stat[0x%x]\n", prog_id, stat);

    /*refresh so program won't be in catalog*/
    if (stat == X_OK)
	{
        //stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_CHANGE_FILTER);
        //printf("\nCalling from CATALOG_actualDelete\n");
        stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_ADD);
	}

    XDEBUG_HIGH_REPORT_2(0u," 5 :id [%d] stat[0x%x]\n", prog_id, stat);

    /*check if in changing/deletion loop*/
    if (stat == X_OK)
        stat = CATALOG_IsChangesLoop (&is_change);

    /*update scheduler without program- if not in a changing/deletion loop*/
    if ((stat == X_OK) && (is_change == XFALSE) &&
        (EVENT_InLiveState(cat_handle, prog_handle) == XFALSE)) {

        stat = SCHEDULER_Update ();
    }
    if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        XDEBUG_ERROR_0(0u,"Cdelete before scheduler exist\n");
        stat = X_OK;
    }

    /*write to disk - if not in a changing/deletion loop*/
    if ((stat == X_OK) && (is_change == XFALSE) &&
        (EVENT_InLiveState(cat_handle, prog_handle) == XFALSE)) {

        stat = CATALOG_WriteToDisk (cat_handle);
    }

	if ((stat == X_OK) && (((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) &&
			(history_state == E_XHISTORY_STATE_SAVING))==XTRUE))
	{
		stat = CATALOG_SaveInHistory(cat_handle, prog_handle);
	}
    else if ((stat == X_OK) && (((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) &&
			((history_state == E_XHISTORY_STATE_SAVING) ||
			(history_state == E_XHISTORY_STATE_SAVED)))==XFALSE))
	{
        stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_IS_TO_BE_REMOVED, XTRUE, XTRUE);
	    if ((stat == X_OK) && (is_remove_msg_waiting == XFALSE)) {
		    is_remove_msg_waiting = XTRUE;

           msg.XCLASS = PSC_MSG_CLASS;
           msg.XTYPE = E_PSC_NOTIFY_INTERNAL_CATALOG_TO_REMOVE;
           msg.CATALOG_MSG_PROGRAM_ID = prog_id;
           stat = CATALOG_SendMessage(&msg);

		   /*Message posting failed, reset the global to FALSE to allow next messages to be sent*/
		   if(stat != X_OK)
		   {
			   XDEBUG_HIGH_REPORT_0(0u,"Delete message posting failed.\n");
			   is_remove_msg_waiting = XFALSE;
			   stat = X_OK;
		   }
        }
    }
    XDEBUG_HIGH_REPORT_2(0u," 6 :id [%d] stat[0x%x]\n", prog_id, stat);

    /* program display */
    CATALOG_DEBUG_DISPLAY_PROG (cat_handle, prog_handle);/* NEW_DBG */

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /*sizes printing*/
    if (stat == X_OK) {
		/* ignore return status of debug display function */
        stat = XUTIL_DISK_DisplayDiskSizes ();   /* NEW_DBG */
		stat = X_OK;
	}
//TBD- Hermes compiler don't like empty ifdef!
//#ifdef TIME_STAMP_DEBUG


//    XDEBUG_LOW_REPORT_2(CATALOG_actualDelete After X_NDS_OS_Get_Time_In_Ticks=%u, T.P.S=%u \n",
//		X_NDS_OS_Get_Time_In_Ticks(), X_NDS_OS_Time_Tick_Per_Sec());

//#endif

	MIL_LOG_2(stat, EVENT_ACTUAL_DELETE__XPROGRAM_ID_d_STATUS_d,
		prog_id, stat);

    XDEBUG_HIGH_REPORT_2(0u," 7 :id [%d] stat[0x%x]\n", prog_id, stat);

    return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/
PKGFUNC XSTATUS CATALOG_SetFailedEvent(_in_ XCATHANDLE cat_handle ,
									   _in_ XPROGHANDLE prog_handle,
									   _in_ XRECORD_REASON reason,
									   _in_	XREC_REASON_POLICY	policy)
{

	XDEBUG_DEFINE_FUNC(CATALOG_SetFailedEvent)

    XSTATUS stat=X_OK;
    XPROGRAM_ID prog_id,linked_id=XPROGRAM_ID_ILLEGAL;
    XMSG msg;
	XCLIENT_ID client_id = XCLIENT_ILLEGAL_ID; /* client id - for message filtering */
	XBOOL is_disappeared = XFALSE;

	XDEBUG_APIENTER_4(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XRECORD_REASON:%d, XREC_REASON_POLICY:%d )",cat_handle, prog_handle, reason, policy);

	if (stat == X_OK) {
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_DISAPPEARED,&is_disappeared);
	}
	if (stat ==X_OK) {
/* if  XTVSER_CONFIG_DISPLAY_DISAPPEARED is NOT defined, then check for disappeared events here
    	and delete disappeared events straight -away, (without setting them as failed) */
#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
		if (is_disappeared == XFALSE){
#endif

    if (stat==X_OK){
        stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG) E_XEVENT_STAT_FAILED_RECORDING,XFALSE);
    }
			if (stat==X_OK) {
        stat=CATALOG_SetPropNumberInternal (cat_handle,prog_handle,E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,(XULONG) E_INTERNAL_REC_RECORDED,XTRUE);
			}
	/* if we got here with reason OK, set the reason to UNKNOWN because OK is not a valid reason for failed event */
	if (reason == E_XREC_ERR_REASON_OK) {
		reason = E_XREC_ERR_REASON_UNKNOWN;
		policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;
	}
    if (stat==X_OK) {
		/* update the reason */
		stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, reason, policy, XTRUE);
    }

    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_TIME, 0, XTRUE);
    }
    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_DURATION_REAL, 0, XTRUE);
    }
    if (stat == X_OK) {
        stat = CATALOG_SetDefaultBGStrategy (cat_handle, prog_handle);
	}
    if (stat == X_OK) {
	    stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);
    }
    if (stat==X_OK) {
        stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_LINK_ID,&linked_id);
        if (stat==X_OK && CATALOG_IsManualRecordItem(cat_handle,prog_handle) && (linked_id==XPROGRAM_ID_ILLEGAL))
        {
            msg.XCLASS=PSC_MSG_CLASS;
            msg.XTYPE=(XUSHORT) E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_MANUAL_REC_LINK;
            msg.CATALOG_MSG_PROGRAM_ID=prog_id;
            CATALOG_SendMessage(&msg);
        }
    }

	/* remove file from disk */
	if (stat == X_OK) {
        stat = CATALOG_deleteRecordFile (cat_handle, prog_handle, XFALSE);
	}

	/* send notification to clients */
	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &client_id);
    }
    if (stat==X_OK) {
        stat=XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL,prog_id,reason,client_id);
    }
	XDEBUG_HIGH_REPORT_3(0u,"prog_id=%d, reason=%d, stat=0x%x\n",prog_id,reason,stat);
#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
	}
	else
	{
		/* if trying to fail a disappeared event- delete it */
		stat = CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, E_DEL_STRATEGY_DEL_CA);
	}
#endif

	}

	XDEBUG_HIGH_REPORT_3(0u,"prog_id=%d, reason=%d, stat=0x%x\n",prog_id,reason,stat);
    return CATALOG_DEBUG_RETURN (stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_UpdateRecReason(_in_	XCATHANDLE			cat_handle ,
										_in_	XPROGHANDLE			prog_handle,
										_in_	XRECORD_REASON		new_reason,
										_in_	XREC_REASON_POLICY	policy,
										_in_	XBOOL				do_commit) {

	XDEBUG_DEFINE_FUNC(CATALOG_UpdateRecReason)

	XSTATUS stat = X_OK;
    XRECORD_REASON old_reason = E_XREC_ERR_REASON_OK;
	XRECORD_REASON reason = E_XREC_ERR_REASON_OK;
	XBOOL change_reason = XTRUE;

	XUCHAR record_state = E_RECORD_STATE_UNDEF;

	XDEBUG_APIENTER_5(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d, XRECORD_REASON:%d, XREC_REASON_POLICY:%d, XBOOL:%d )",cat_handle, prog_handle, reason, policy, do_commit);

	/* if we are after the event body, we don't want to change the reason
		(probably this is non relevant reason) */

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber ( cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_STATE, (XULONG *) & record_state );
	}

	if (stat == X_OK) {
		stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_REASON,(XULONG *)&old_reason);
	}

	if (stat == X_OK){
		switch (record_state){

			case E_RECORD_STATE_PRE_TUNE:
			case E_RECORD_STATE_SGT:
			case E_RECORD_STATE_SREX:
			case E_RECORD_STATE_BODY:
			case E_RECORD_STATE_EREX:
				change_reason = XTRUE;
				break;

			case E_RECORD_STATE_EGT:
			case E_RECORD_STATE_PAST_EGT:
				if(old_reason == E_XREC_ERR_REASON_OK || new_reason == E_XREC_ERR_FILE_LOST)
				{
					change_reason = XTRUE;
				}
				else
				{
					change_reason = XFALSE;
				}
				break;

			case E_RECORD_STATE_UNDEF:
			case E_RECORD_STATE_LAST:
				// do nothing - leave change_reason as default
				break;

			case E_RECORD_STATE_STOPPING:
			case E_RECORD_STATE_STOPPED:
				XDEBUG_ASSERT_ZERO("should not be in this state");
				break;

		}
	}

	if (change_reason == XTRUE) {
		if (stat == X_OK) {

			reason = old_reason;

			if ( (new_reason == E_XREC_ERR_REASON_UNKNOWN)
					|| (new_reason == E_XREC_WARN_REASON_UNKNOWN) ) {
					/* those reasons should ONLY be inserted if we really have no knowledge
					  of a better reason, hence the policy is always KEEP_FIRST */
				policy = E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK;
			}
			else if(old_reason == E_XREC_ERR_REASON_DISAPPEARED)
			{
				/*if the event had disappered reason set earlier, we must override with the new reason*/
				policy = E_XREC_REASON_POLICY_OVERRIDE;
			}
			else if (policy == E_XREC_REASON_POLICY_DEFAULT) {
				policy = RecResDefPolicy;	/* set the default policy */
			}

			switch (policy) {
				case E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK:
					if (old_reason == E_XREC_ERR_REASON_OK) {
						reason = new_reason;
					}
					break;

				case E_XREC_REASON_POLICY_KEEP_LAST_NON_OK:
					if (new_reason != E_XREC_ERR_REASON_OK) {
						reason = new_reason;
					}
					break;

				case E_XREC_REASON_POLICY_OVERRIDE:
			 		reason = new_reason;
			 		break;

				default:
					XDEBUG_ASSERT_ZERO("Unknown record-reason update policy");

			} /* switch */

			stat = CATALOG_SetPropNumberInternal (
				cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REASON, (XULONG)reason,
				do_commit);

			XDEBUG_LOW_REPORT_4(0u,"cat_handle %p, prog_handle %d, old_reason was %d, updated_reason is %d",
				cat_handle, prog_handle, old_reason, reason);

		}

	} /* (change_reason == XTRUE) */

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return CATALOG_DEBUG_RETURN (stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_RefreshProgram(
        _in_  XCATHANDLE  cat_handle,
        _in_  XPROGHANDLE prog_handle)
{
    XDEBUG_DEFINE_FUNC(CATALOG_RefreshProgram)

    XSTATUS stat = X_OK;
    XSTATUS	cat_lock_stat = X_ERROR;
    X_EXT_FLAGS extFlagsBitmask = 0;
    XBOOL isManualRec = XFALSE;
    XBOOL isIpvod = XFALSE;
	PSC_EVENT_DATA event_data; /* the data related to the internal notification */
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

	XDEBUG_APIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)",cat_handle, prog_handle);

    /* lock catalog */
    cat_lock_stat = XCATALOG_Lock(cat_handle);
    stat = cat_lock_stat;

    if (stat == X_OK) {
        //stat = CATALOG_CommitItem(cat_handle, prog_handle, E_COMMIT_CHANGE_SORT);
//        myprintf("\nCalling from CATALOG_RefreshProgram\n");
        stat = CATALOG_CommitItem(cat_handle, prog_handle, E_COMMIT_ADD);
    }

    /* Update scheduler module */
    if (stat == X_OK) {
        XDEBUG_HIGH_REPORT_0(0u,"update scheduler\n");
        stat = SCHEDULER_Update();
    }
    if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        XDEBUG_ERROR_0(0u,":time wasn't available yet,scheduler not updated");
        stat = X_OK;
    }

    if(stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
            E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG*) &extFlagsBitmask);
        isManualRec = (XBOOL)EXT_FLAGS_IS_MANUAL_REC(extFlagsBitmask);
    }

    if(stat == X_OK) {
        stat = XCATALOG_GetPropBool  (cat_handle, prog_handle,
            E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, &isIpvod);
    }

    /* Add item to sems list */
    if ((stat == X_OK) && (isManualRec == XFALSE)&& (isIpvod == XFALSE)){
        XDEBUG_HIGH_REPORT_0(0u,"update SEMS\n");
        stat = XSEMS_Add(cat_handle, prog_handle);
    }
    if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        XDEBUG_ERROR_0(0u,"time wasn't available yet,sems added\n");
        stat = X_OK;
    }
    if (stat == E_PSC_TUNING_INFO_NOT_AVAILABLE) {
        XDEBUG_ERROR_0(0u,"tuning info wasn't available yet,sems not added\n");
        stat = X_OK;
    }

	/* update expiry & rental expiry module */
	if (stat == X_OK) {
        	stat = EXPIRY_Update();
		stat = RENTAL_EXPIRY_Update();
	       if (stat == E_PSC_TIME_NOT_AVAILABLE) {
       		XDEBUG_ERROR_0(0u,"time wasn't available yet,expiration not updated\n");
		        stat = X_OK;
	      }
    }

    /*write to disk*/
    if (stat == X_OK)
        stat = CATALOG_WriteToDisk (cat_handle);

	/* send internal notification to other psc modules */
	if (stat == X_OK) {
    	stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
	}
	if (stat == X_OK) {
		event_data.catalog_data.prog_id = prog_id;
		event_data.catalog_data.prop_num = XCATALOG_PROP_ILLEGAL;
        stat = XTV_Notify (E_PSC_EVENT_CATALOG_PROG_REFRESHED, &event_data);
	}

	XDEBUG_HIGH_REPORT_0(0u,"=========== AFTER PROGRAM REFRESH ============\n");
    CATALOG_DEBUG_DISPLAY_PROG (cat_handle, prog_handle);

    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

    return stat;
}

PUBFUNC XSTATUS XCATALOG_ContinueDeletion(_in_ XCATHANDLE  cat_handle,
							              _in_ XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_ContinueDeletion)
	XSTATUS stat = X_OK;
	XBOOL is_to_del = XFALSE;

	XDEBUG_APIENTER_2(0u, "(XCATHANDLE:0x%x, XPROGHANDLE:%d)",cat_handle, prog_handle);

    if (stat == X_OK) {
		stat = XCATALOG_GetPropBool(cat_handle,
			prog_handle, E_XCATALOG_PROP_IS_DELETED, &is_to_del);
	}

	if((stat == X_OK) && (is_to_del == XFALSE))
	{
		XDEBUG_WARNING_1(0u,"Trying to continue deletion of prog_handle:%d which was not set to be deleted", prog_handle);
		stat = XCATALOG_ERR_INVALID_PARAMS;
	}

	/* Continue deletion process */
	if ((stat == X_OK) && (is_to_del == XTRUE))
	{
		stat = XCATALOG_CommitDeleteItem(cat_handle, prog_handle);
	}

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);

	return stat;
}
/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_actualAddItem ( XCATHANDLE cat_handle,
                                        XPROGHANDLE *prog_handle,
                                        XLOCATOR_EVENT *event_ref,
                                        XTIME *c_time,
                                        XDURATION duration,
                                        XBOOKING_STRATEGY strategy)
/*!<
\Description: Add new item to catalog, and setting default values for properties.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_actualAddItem)

    XSTATUS stat = X_OK ;				/*function status*/
    XSTATUS cat_lock_stat = X_ERROR;	/*catalog lock*/
    XPROGRAM_ID prog_id = XPROGHANDLE_ILLEGAL;
    PSC_RCM_JOB_HANDLE rcmJobHandle = PSC_RCM_JOB_HANDLE_ILLEGAL;

    /*catalog lock*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	/* Verify there is a place in Catalog and actual insert item to DB */
    if (stat == X_OK) {
		stat = CATALOG_StartAddItem(cat_handle,prog_handle);
    }
	XDEBUG_LOW_REPORT_1(0u, "after CATALOG_StartAddItem,stat is %d",stat);

	/* set DSAT event booking properties */
	if (stat == X_OK) {
		stat = CATALOG_SetDSATBookingParams(cat_handle,*prog_handle,event_ref,c_time,duration,strategy);
	}
	XDEBUG_LOW_REPORT_1(0u, "after CATALOG_SetDSATBookingParams,stat is %d",stat);

	/* Commit insert item changes and StartProccess */
    if (stat == X_OK) {
		stat = CATALOG_CommitAddItem(cat_handle,*prog_handle);
    }
	XDEBUG_LOW_REPORT_1(0u, "after CATALOG_CommitAddItem,stat is %d",stat);
	/* Create a record job for this event */
	if (stat == X_OK)
		stat = XCATALOG_GetPropNumber (cat_handle,
			*prog_handle, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) &prog_id);
	XDEBUG_LOW_REPORT_1(0u, "after XCATALOG_GetPropNumber,stat is %d",stat);

    if (stat == X_OK) {
		stat = PSC_RCM_CreateRecordJob(prog_id, &rcmJobHandle);

			if(stat == XSTATUS_NOT_INITIALIZED)
			 		 stat = X_OK;

    }

	XDEBUG_LOW_REPORT_1(0u, "after PSC_RCM_CreateRecordJob, stat is %d",stat);
    if(stat == X_OK){
		CATALOG_DEBUG_SaveAction(prog_id, cat_handle, E_XCATALOG_JOURNAL_ACTION_BOOK,0);
	}

	XDEBUG_LOW_REPORT_1(0u, "after CATALOG_DEBUG_SaveAction,stat is %d",stat);
	/*catalog unlock*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;


	/*debugging*/
	XDEBUG_LOW_REPORT_4(XDEBUG_LABU_MSG_FLAG , "cat_handle0x%x,prog_handle:%d,prog_id:%d stat:0x%x\n",
		cat_handle, *prog_handle, prog_id, stat);

	return CATALOG_DEBUG_RETURN (stat);

}  /* end of CATALOG_actualAddItem */

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_SetDSATBookingParams( XCATHANDLE cat_handle,
									   XPROGHANDLE prog_handle,
									   XLOCATOR_EVENT *event_ref,
									   XTIME *c_time,
									   XDURATION duration,
									   XBOOKING_STRATEGY strategy)
/*!<
  \Description:  Set DSAT booking parameters to a Catalog entry properties
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_SetDSATBookingParams)
	XSTATUS stat = X_OK;
	XRECORD_REASON reason = E_REC_ERR_REASON_OKAY;
	XDURATION allowed_latency = XDURATION_NULL;
	XDURATION diff = XDURATION_NULL;
	XTIME current_time = XTIME_NULL;

    if (stat == X_OK) {
        stat = TDATE_GetCurrent(&current_time);

		/* even if time not available then
		we set current time to start time for calculations. */
        if (stat != X_OK) {
            current_time = *c_time;
            stat = X_OK;
        }
    }

    if (stat == X_OK) {

        stat = XSETUP_GetAllowedLatency(
			&allowed_latency);

    }

    diff = TDATE_Diff(current_time, *c_time);

    if (stat == X_OK) {
    /* If program was booked after it started then
		we set the reason to start missed. */
	if (diff > allowed_latency) {
        reason = E_REC_WARN_REASON_WRONG_TIMING;
		}
		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RECORD_REASON, (XULONG) reason, XFALSE);
    }

	XDEBUG_LOW_REPORT_1(0u, " E_XCATALOG_PROP_RECORD_REASON,stat=%d",stat);
    if (stat == X_OK) {
		stat = CATALOG_SetBookingStrategy(cat_handle,prog_handle,strategy,XFALSE);
    }
    XDEBUG_LOW_REPORT_1(0u, "after CATALOG_SetBookingStrategy,stat=%d",stat);

    /*set event ref properties*/
    if (stat == X_OK) {
		stat = CATALOG_SetEventRef (cat_handle, prog_handle, *event_ref);
    }
    XDEBUG_LOW_REPORT_1(0u, "after CATALOG_SetEventRef,stat=%d",stat);
    /*set time property*/
    if ((stat == X_OK) && (c_time != XNULL)) {

        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG) c_time->time, XFALSE);

    }

    if (stat == X_OK)

        stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_DURATION, (XULONG) duration, XFALSE);

	return stat;
	}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_actualRemove (XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: Does actual removal from DB of program.
  \Parameters:
		In:
			cat_handle:		The handle for the catalog
			prog_handle:	The handle of the item to be deleted.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_actualRemove)

	/*id of deleted program to send to application*/
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

	/*message we send to application to tell it,
	deletion is finished*/
    XBOOL is_change = XFALSE;			/*is changed*/
    XSTATUS stat = X_OK;                /*function status*/
    XSTATUS cat_lock_stat = X_ERROR;		/*catalog lock*/

	/*id of booking client of that program*/
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;

    XTIME start_time = XTIME_NULL;
    XDURATION duration = XDURATION_NULL;
    XBOOL is_temp = XFALSE;
    PSC_RCM_JOB_HANDLE rcmJobHandle = PSC_RCM_JOB_HANDLE_ILLEGAL;

    /*get program id to send it to application*/
    if (stat == X_OK)
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);

    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);

    }
    if (stat == X_OK) {
        stat = CATALOG_IsTempItem(cat_handle, prog_handle, &is_temp);

    }
    /* Call outside lock because it might require
	some updates to the catalog and locks. */
    if (!is_temp) {
        XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, prog_id, XFALSE, clientID);
    }

    /* lock catalog */
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK) {
        XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED, &(start_time.time));

    }
    if (stat == X_OK) {
        XCATALOG_GetPropNumber (cat_handle, prog_handle,
			E_XCATALOG_PROP_DURATION_EXTENDED, (XULONG *)&duration);
    }

    /* remove the record job from RCM, do this before XINFO_Commit_Delete_Program, because RCM may try check some event props */
    if (stat == X_OK)
        stat = PSC_RCM_FindRecordJobByProgId(prog_id, &rcmJobHandle);

   	if (stat == X_OK)
        stat = PSC_RCM_FindRecordJobByProgId(prog_id, &rcmJobHandle);

    if (stat == X_OK) {
        stat = PSC_RCM_DestroyJob(rcmJobHandle);
	} else if (stat == PSC_RCM_ERR_NOT_FOUND) {
		/* ignore the case when event is not in the RCM */
		stat = X_OK;
	}

    /*actual deleting from DB*/
    if (stat == X_OK)
    {
        stat = XINFO_Commit_Delete_Program (cat_handle, prog_handle);

	}

    XDEBUG_HIGH_REPORT_2(0u," 4 :id [%d] stat[0x%x]\n", prog_id, stat);

    /*refresh so program won't be in catalog*/
    if (stat == X_OK)
    {
        stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_DEL);
	}

    XDEBUG_HIGH_REPORT_2(0u," 5 :id [%d] stat[0x%x]\n", prog_id, stat);

    /*check if in changing/deletion loop*/
    if (stat == X_OK)
        stat = CATALOG_IsChangesLoop (&is_change);

	/*write to disk - if not in a changing/deletion loop*/
    if ((stat == X_OK) && (is_change == XFALSE)) {
        stat = CATALOG_WriteToDisk (cat_handle);
    }

    XDEBUG_HIGH_REPORT_2(0u," 6 :id [%d] stat[0x%x]\n", prog_id, stat);

    /* Clients notification - no need to notify for temp programs. */
    if (!is_temp) {
        XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_DELETED, prog_id, XTRUE, clientID);
    }
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    MIL_LOG_2(stat, EVENT_DELETE_FROM_DB__XPROGRAM_ID_d_STATUS_d, prog_id, stat);

    XDEBUG_HIGH_REPORT_2(0u," 7 :id [%d] stat[0x%x]\n", prog_id, stat);

    return CATALOG_DEBUG_RETURN (stat);

}

/*TODO: move to a PVR function*/
#ifdef XTVSER_CONFIG_SYSTEM_TYPE_DUAL_DECODE
/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_ExistOtherRemRecNonRB(_in_ XPROGRAM_ID prog_id, _out_ XBOOL *pIsExistRemRec)
{
	XDEBUG_DEFINE_FUNC(CATALOG_ExistOtherRemRecNonRB)

	XSTATUS			stat = X_OK;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS			cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS			handle_stat = X_ERROR;
	XLOCATOR_EVENT	event_locator;
	XTIME			c_time = XTIME_NULL;
	XPROGHANDLE		prog_handles[XCATALOG_MAX_SAME_REF_ITEMS];
	XBOOL			isTemp = XFALSE;
    XBOOL           isRB = XFALSE;
    XBOOL           isSFRB = XFALSE;
    XBOOL           isRBOnlyNotRecord = XFALSE;
	int				num_items_found = 0;
	int				i = 0;

	*pIsExistRemRec = XFALSE;

	/*get catalog handle*/
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
//		myprintf("\nCATALOG_FindById From Program4");
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
  	}

    if (stat == X_OK) {
        stat = CATALOG_GetEventRef (cat_handle, prog_handle, &event_locator);
	}

	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED,(XULONG *) &(c_time.time));
	}

	/* Find all prog_handles which are having the same locator */
	if (stat == X_OK){
		stat = XCATALOG_FindByRefAll(cat_handle, &event_locator, &c_time,	&num_items_found, prog_handles);
	}

	/* check if there is something diff than the curr handle */
	for ( i = 0 ; i < num_items_found && prog_handles[i]!=XPROGHANDLE_ILLEGAL ; i++ ){
		if (prog_handles[i] != prog_handle) {

            if (stat == X_OK) {
			stat = CATALOG_IsTempItem (cat_handle, prog_handles[i], &isTemp);
            }

            /*check if RB item */
            if (stat == X_OK) {
                stat = CATALOG_IsReviewBufferItem(cat_handle, prog_handles[i], &isRB);
            }

            /* check if SFRB */
            if (stat == X_OK) {
                stat = CATALOG_IsSaveRequestFromRB(cat_handle, prog_handles[i], &isSFRB);
            }

            /* Real RB events which are not SFRB are not taken in account */
            if ((isRB == XTRUE) && (isSFRB == XFALSE)) {
                isRBOnlyNotRecord = XTRUE;
            }
            /* an event already exists if:
            1. Is NOT temp (=RECORD strategy)
            2. Is SFRB
            */
            if ((stat == X_OK) && (isTemp == XFALSE) && (isRBOnlyNotRecord == XFALSE)) {
				*pIsExistRemRec = XTRUE;
				break;
			}
		}
	}

	/* free handles */
	for ( i = 0 ; i < num_items_found && prog_handles[i]!=XPROGHANDLE_ILLEGAL ; i++ ){
		XCATALOG_FreeProgramHandle (cat_handle, prog_handles[i]);
	}


	/* free program and catalog handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
  	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	return stat;

}

#endif
/*TODO: move to a PVR function*/
/*===========================================================================*/
PRVFUNC XSTATUS CATALOG_ExistOtherRem (_in_ XPROGRAM_ID prog_id, _out_ XBOOL *pIsExistRem)
{
	XSTATUS			stat = X_OK;
	XCATHANDLE		cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS			cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE		prog_handle = XPROGHANDLE_ILLEGAL;
	XSTATUS			handle_stat = X_ERROR;
	XLOCATOR_EVENT	event_locator;
	XTIME			c_time = XTIME_NULL;
	XPROGHANDLE		prog_handles[XCATALOG_MAX_SAME_REF_ITEMS];
	XBOOL			isTemp = XFALSE;
	XBOOL			isRemind = XFALSE;
	int				num_items_found = 0;
	int				i = 0;

	*pIsExistRem = XFALSE;

	/*get catalog handle*/
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	if (stat == X_OK) {
//		myprintf("\nCATALOG_FindById From Program5");
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
		stat = handle_stat;
	}

    if (stat == X_OK) {
        stat = CATALOG_GetEventRef (cat_handle, prog_handle, &event_locator);
	}

	if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED,(XULONG *) &(c_time.time));
	}

	/* Find all prog_handles which are having the same locator */
	if (stat == X_OK){
		stat = XCATALOG_FindByRefAll(cat_handle, &event_locator, &c_time,	&num_items_found, prog_handles);
	}

	/* check if there is something diff than the curr handle */
	for ( i = 0 ; i < num_items_found && prog_handles[i]!=XPROGHANDLE_ILLEGAL ; i++ ){
		if (prog_handles[i] != prog_handle) {
			if (stat == X_OK)
				stat = CATALOG_IsTempItem (cat_handle, prog_handles[i], &isTemp);
			if (stat == X_OK)
				stat = XCATALOG_GetPropBool(cat_handle, prog_handles[i], E_XCATALOG_PROP_STRATEGY_REMIND, &isRemind);

			if ((stat == X_OK) && (isTemp == XFALSE) && (isRemind == XTRUE)) {
				*pIsExistRem = XTRUE;
				break;
			}
		}
	}

	/* free handles */
	for ( i = 0 ; i < num_items_found && prog_handles[i]!=XPROGHANDLE_ILLEGAL ; i++ ){
		XCATALOG_FreeProgramHandle (cat_handle, prog_handles[i]);
	}



	/* free program and catalog handle */
	if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
	}

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_HandleProgramToDeleteMsg(XMSG *msg)
/*!<
  \Description: Handle msg for program removal.
				Actual removal from DB is done in PSC context,
				because client callback might take too long.
  \Parameters:
		In:
			cat_handle:		The handle for the catalog
			prog_handle:	The handle of the item to be deleted.
  \Returns:
\*---------------------------------------------------------------------------*/

{

    XDEBUG_DEFINE_FUNC(CATALOG_HandleProgramToDeleteMsg)

    XSTATUS stat = X_OK;
	XSTATUS handle_stat = X_ERROR;
    XSTATUS cat_lock_stat = X_ERROR;/*catalog lock*/
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;
	XULONG numItems = 0;
	XULONG i = 0;
	XULONG numItemsToBeRemoved = 0;
	XBOOL isToBeRemoved = XFALSE;
	static XPROGHANDLE to_be_removed_prog_handles[XCATALOG_MAX_SIZE];


    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
/*fix for deadlocks pb*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

	is_remove_msg_waiting = XFALSE;

	if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, (XULONG*) &numItems);

	/* pass on the catalog and store ALL the events that are marked as to be removed in a static array*/
	for (i = 0; (i < numItems) && (stat == X_OK); i++) {
		stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);
		if (stat != X_OK)
			break;

		stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
			E_XCATALOG_PROP_IS_TO_BE_REMOVED, &isToBeRemoved);

		if ((stat == X_OK) && (isToBeRemoved == XTRUE)) {
			to_be_removed_prog_handles[numItemsToBeRemoved++] = prog_handle;
		}
        }


    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

	/*the static array has been filled with prog_handles of events to be removed*/
/*This function has to be called ONLY from PSC context.The catalog should be unlocked
to prevent from deadlocks in the client callback.*/





	/* pass on the catalog and remove ALL the events that are marked as to be removed */
    for (i = 0; (i < numItemsToBeRemoved) && (stat == X_OK); i++) {


		if (stat == X_OK) {
			stat = CATALOG_actualRemove(cat_handle, to_be_removed_prog_handles[i]);
			//printf("\nCalled CATALOG_actualRemove for CATALOG_actualRemove\n");
			to_be_removed_prog_handles[i] = XPROGHANDLE_ILLEGAL;
		}


		handle_stat = XCATALOG_FreeProgramHandle(cat_handle, prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
	}
	/*What I did here is that I removed the commit call from within actual
	  remove to outside, this will ensure that time taken is less*/
	//stat = CATALOG_CommitItem (cat_handle, prog_handle, E_COMMIT_DEL);


    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_HandleAddLinkedManualRecordMsg (_in_ XPROGRAM_ID prog_id)
/*!<
  \Description: Handle msg for adding manual record event.
  \Parameters:
		In:
			prog_id:		The program to add linked manual record event for.
  \Returns:
\*---------------------------------------------------------------------------*/

{

    XDEBUG_DEFINE_FUNC(CATALOG_HandleAddLinkedManualRecordMsg)

    XSTATUS stat = X_OK;
	XSTATUS handle_stat=X_ERROR;/*program handle status*/
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;

	if (stat==X_OK) {
        stat=CATALOG_GetInternalHandle (&cat_handle);
	}

	/*find program*/
	if (stat==X_OK)
	{
//        myprintf("\nCATALOG_FindById From Program6");
        handle_stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
	}
	if ((handle_stat!=X_OK)&&(stat==X_OK))
		stat=handle_stat;
	/* add manual record item */
	if (stat==X_OK) {
        stat = CATALOG_AddManualLinkedEvent (cat_handle,prog_handle);
	}

	/*free program handle*/
	if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle (cat_handle,prog_handle);
	if ((handle_stat!=X_OK)&&(stat==X_OK))
		stat=handle_stat;

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_SaveInHistory(XCATHANDLE cat_handle,
                                      XPROGHANDLE prog_handle)
/*!<
  \Description: Saves the entry in the catalog content deletion.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_SaveInHistory)

	XSTATUS stat = X_OK;

	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_PROGRAM_SIZE_KB, 0, XFALSE);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_TEMP, XFALSE, XFALSE);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_HISTORY_STATE, E_XHISTORY_STATE_SAVED, XTRUE);
	}

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_checkSize (XCATHANDLE cat_handle)
/*!<
  \Description: check size of catalog and if full try
				to delete dissappeared program
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_checkSize)

    XULONG size;
    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    /*initialize size*/
    size = 0;

    /*lock catalog*/
    if (stat == X_OK) {
        lock_stat = XCATALOG_Lock (cat_handle);
        stat = lock_stat;
    }

    /*get size of db (not just number of items in filter)*/
    if (stat == X_OK)
        stat = CATALOG_GetSize (cat_handle, &size);
    /*try and delete a dissapeared program if getting close to end*/
    if ((stat == X_OK) && (size >= XCATALOG_MAX_SIZE - 2)) {
        stat = XSEMS_DeleteDissappearIfCatalogFull ();
    } /*if catalog is full, return error. */
    if ((stat == X_OK) && (size >= XCATALOG_MAX_SIZE)) {
        stat = E_CATALOG_DB_FULL;
    }
    /*unlock catalog*/
    if (lock_stat == X_OK)
        lock_stat = XCATALOG_Unlock (cat_handle);
    if ((lock_stat != X_OK) && (stat == X_OK))
        stat = lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_IsLinkedFlag (_in_ CATALOG_LINKED_INFO *pLinked_info,
									  _out_ XBOOL *pIs_linked)
/*!<
  \Description: Returns whether there is a linked program attached to the given program according to its info
  \Parameters:
		In:
			pLinked_info: information of the linked program.
		Out:
			pIs_linked: whether there is a linked program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_IsLinkedFlag)

    XSTATUS	stat = X_OK;

	*pIs_linked = XFALSE;

#ifdef XTVSER_CONFIG_MW_OPENTV /* XTVSER_CONFIG_PROJECT_SKY_PLUS - TBD Is this per project or per middleware */

#define OTV_LINKED_FLAG_BIT 0x800

	if ((stat == X_OK) && (pLinked_info->is_cached_valid == XTRUE) && (pLinked_info->cached_data.flags & OTV_LINKED_FLAG_BIT)) {
		*pIs_linked = XTRUE;
	}
#elif defined(XTVSER_CONFIG_PROJECT_DIRECTV) || defined(XTVSER_CONFIG_PROJECT_MOR)
	*pIs_linked = XFALSE;
#else
#error "Not implemented for this project"
#endif

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_checkLinkedExists(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle_head,
										  XLOCATOR_EVENT event_ref,
										  XTIME c_time,
										  XBOOL is_link,
										  XBOOL *is_exist)
/*!<
  \Description: Checks if linked event already exists and if it does,
				update linked flag.
  \Parameters:
		In:
		  \- cat_handle :			catalog handle.
		  \- prog_handle_head :		handle of "parent" program.
		  \- event_ref :			event ref of linked event.
		  \- c_time :					time of linked event.
		  \- is_link :				is linked event linked to another event.
		Out:
		  \- is_exist :				whether the linked event exists.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_checkLinkedExists)

    XSTATUS stat = X_OK;
	XBOOL	is_head_strategy_record = XFALSE; /* is booking strategy of header is record */
	XBOOL	is_head_strategy_series = XFALSE; /* is booking strategy of header is series */
	XBOOL	is_linked_strategy_series = XFALSE; /* is booking strategy of linked is series */
	XBOOL	is_linked_strategy_link = XFALSE;	/* is booking strategy of linked is link */
	XBOOL	is_linked_strategy_remind = XFALSE; /* is booking strategy of linked is remind */
	XBOOL	is_linked_strategy_record = XFALSE; /* is booking strategy of linked is record */
    XEVENT_EXT_STATUS head_ext_stat = 0;
    XEVENT_EXT_STATUS linked_ext_stat = 0;
    XPRIORITY head_priority = E_XPRIORITY_NULL;
    XPRIORITY linked_priority = E_XPRIORITY_NULL;
	XBOOL is_parental_lock = XFALSE; /* parental lock status */
	XBOOL is_radio_service = XFALSE; /* whether program is on a radio service or not */
#ifdef PSC_DEBUG_ON
    XPROGRAM_ID linked_prog_id = XPROGRAM_ID_ILLEGAL;/* program id for debug. */
#endif
    int i = 0;
    int numItemsFound = 0;
    XPROGHANDLE progHandleArray[XCATALOG_MAX_SAME_REF_ITEMS];

#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	/*in DirecTV series id is string*/
    XUCHAR head_series_id_char[MW_MAX_SERIES_ID_SIZE];
	XDATA head_series_id;
	head_series_id.data = head_series_id_char;
	head_series_id.length = MW_MAX_SERIES_ID_SIZE;
#else
    XULONG head_series_id = SER_DEF_ID_NUMBER;
#endif


    *is_exist = XFALSE;
    /* Get head program strategies */
    if (stat == X_OK) {
		stat = XCATALOG_GetPropBool (cat_handle,prog_handle_head,
			E_XCATALOG_PROP_STRATEGY_RECORD, &is_head_strategy_record);
	}
	if(stat == X_OK){
		stat = XCATALOG_GetPropBool (cat_handle,prog_handle_head,
			E_XCATALOG_PROP_STRATEGY_SERIES, &is_head_strategy_series);
    }

    /* Get head program ext info. */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle_head,
            E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & head_ext_stat);
    }
    /* Get head priority */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle_head,
            E_XCATALOG_PROP_PRIORITY, (XULONG *) & head_priority);
    }
    if (stat == X_OK) {

#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	/*in DirecTV series id is string*/
		stat = XCATALOG_GetPropData (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_SERIES_ID, &head_series_id);
#else
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle_head, E_XCATALOG_PROP_SERIES_ID, (XULONG *) & head_series_id);
#endif

    }

    /* find all events with the given ref */
    if (stat == X_OK) {
        stat = XCATALOG_FindByRefAll (cat_handle, &event_ref, &c_time, &numItemsFound, progHandleArray);
    }

    for (i=0; (i<numItemsFound) && (stat==X_OK); i++) {

		stat = XCATALOG_GetPropBool(cat_handle, progHandleArray[i], E_XCATALOG_PROP_STRATEGY_REMIND, &is_linked_strategy_remind);

		if (stat == X_OK) {
			stat = XCATALOG_GetPropBool(cat_handle, progHandleArray[i], E_XCATALOG_PROP_STRATEGY_SERIES, &is_linked_strategy_series);
		}
		if (stat == X_OK) {
			stat = XCATALOG_GetPropBool(cat_handle, progHandleArray[i], E_XCATALOG_PROP_STRATEGY_RECORD, &is_linked_strategy_record);
		}


        if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle, progHandleArray[i],
                E_XCATALOG_PROP_PRIORITY, (XULONG *) & linked_priority);
        }
        if (stat == X_OK) {
            /* Set linked event strategy according to data. */
            if (is_link) {
                is_linked_strategy_link = XTRUE;
            }
            else {
                is_linked_strategy_link = XFALSE;
            }
            if (is_linked_strategy_remind == XTRUE) {
                is_linked_strategy_remind = XFALSE;

				/* Only if strategy was remind and parent strategy
				is record then need to upgrade strategy. */
                if (is_head_strategy_record == XTRUE) {
                    is_linked_strategy_record = XTRUE;
                }
            }
            /* Set series properties to be the same as the parent. */


#ifdef	XTVSER_CONFIG_PROJECT_DIRECTV	/*in DirecTV series id is string*/
			if ((is_head_strategy_series == XTRUE) &&(head_series_id.length > 0)&&
					(strcmp((char *)head_series_id.data,"")!=0)) {

                is_linked_strategy_series = XTRUE;

                stat = CATALOG_SetPropDataInternal (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_SERIES_ID, (XCDATA*)&head_series_id, XTRUE);
            }

#else
            if ((is_head_strategy_series == XTRUE) &&
				(head_series_id != SER_DEF_ID_NUMBER)) {

                is_linked_strategy_series = XTRUE;

                stat = CATALOG_SetPropNumberInternal (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_SERIES_ID, head_series_id, XTRUE);
            }
#endif	/*XTVSER_CONFIG_PROJECT_DIRECTV*/

			/* Need to set first the "false" strategy, because an assert will be reached if we try to switch on one
			and the other one is already on */
			if ((stat == X_OK) && (is_linked_strategy_record == XFALSE))
			{
                stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
						E_XCATALOG_PROP_STRATEGY_RECORD, XFALSE, XTRUE);

				if (stat == X_OK)
				{
                    stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
		                    E_XCATALOG_PROP_STRATEGY_REMIND, is_linked_strategy_remind, XTRUE);
                }
            }
			/* else - because one of these strategies -record\remind have to be on */
			else if ((stat == X_OK) && (is_linked_strategy_remind == XFALSE))
			{
                stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
						E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE, XTRUE);

				if (stat == X_OK)
				{
					stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
						E_XCATALOG_PROP_STRATEGY_RECORD, is_linked_strategy_record, XTRUE);
				}
			}
            /* If record & remind are on  - assert */
            else
            {
                XDEBUG_ASSERT_ZERO("Both record and remind bits ON are forbidden!");
                stat = XCATALOG_ERR_INVALID_PARAMS;
            }




			if (stat == X_OK) {
				stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
					E_XCATALOG_PROP_STRATEGY_LINK, is_linked_strategy_link, XTRUE);
			}
			if (stat == X_OK) {
				stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_STRATEGY_SERIES, is_linked_strategy_series, XTRUE);
			}

            /* Set keep status */
            if ((stat == X_OK) && (EXT_STAT_IS_KEEP(head_ext_stat))) {
                stat = XCATALOG_GetPropNumber (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & linked_ext_stat);

                if (stat == X_OK) {
                    EXT_STAT_SET_KEEP(linked_ext_stat);

                    stat = CATALOG_SetPropNumberInternal (cat_handle, progHandleArray[i],
                        E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, linked_ext_stat, XTRUE);
                }
            }

    		/* parental lock status will be "or" with the head status. */
    		if (stat == X_OK) {
        		stat = XCATALOG_GetPropBool (cat_handle, prog_handle_head,
                    E_XCATALOG_PROP_PARENTAL_LOCK, &is_parental_lock);
    		}
    		if ((stat == X_OK) && (is_parental_lock == XTRUE)) {
        		stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_PARENTAL_LOCK, XTRUE, XFALSE);
    		}

    		/* copy radio service flag from head to linked */
    		if (stat == X_OK) {
        		stat = XCATALOG_GetPropBool (cat_handle, prog_handle_head,
                    E_XCATALOG_PROP_RADIO_SERVICE, &is_radio_service);
    		}
    		if (stat == X_OK) {
        		stat = CATALOG_SetPropBooleanInternal (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_RADIO_SERVICE, is_radio_service, XFALSE);
    		}

            /* Set priority */
            if ((stat == X_OK) && (head_priority > linked_priority)) {
                stat = CATALOG_SetPropNumberInternal (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_PRIORITY, head_priority, XTRUE);
            }
            if (stat == X_OK) {
                stat = CATALOG_SetPropNumberInternal (cat_handle, progHandleArray[i],
                    E_XCATALOG_PROP_ADDED_AS_LINKED, XTRUE, XTRUE);
            }

/*CQ464031*/
#ifdef PSC_DEBUG_ON
            XCATALOG_GetProgramId(cat_handle, progHandleArray[i], &linked_prog_id);
#endif

            XDEBUG_HIGH_REPORT_2(0u,"found and updated existing linked program: prog_id=%d, stat=0x%x\n",
				linked_prog_id, stat);

            *is_exist = XTRUE;
        }

        if (stat == X_OK) {
            stat = XCATALOG_FreeProgramHandle(cat_handle, progHandleArray[i]);
        }
    } /*  <--- end of for */

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CheckDeleteStrategy(_in_ XULONG delete_strategy,
											_in_ XBOOL is_RB)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CheckDeleteStrategy)

	XSTATUS status = XSTATUS_OK;

	/* Check the input: any call to this function must specify exactly one of
	 * the flags CANCEL_SRB or RB_FULL_DELETE, unless it is certain that the
	 * event being deleted is not an RB event, in which case it is okay for
	 * neither flag to be specified.
	 * If both flags were set:
	 *  - in debug mode, assert.
	 *  - in non-debug mode, we will default to CANCEL_SRB.
	 */
	if ( ((delete_strategy & E_DEL_STRATEGY_CANCEL_SRB) != 0) &&
		 ((delete_strategy & E_DEL_STRATEGY_RB_FULL_DELETE) != 0) )
	{
		XDEBUG_ASSERT_ZERO("Cannot specify both CANCEL_SRB and RB_FULL_DELETE");
		delete_strategy &= ~E_DEL_STRATEGY_RB_FULL_DELETE;	/* shut off the RB_FULL_DELETE bit */
		XDEBUG_ERROR_0( 0u, "Cannot specify both CANCEL_SRB and RB_FULL_DELETE - set CANCEL_SRB as default");
		status = XCATALOG_ERR_INVALID_PARAMS;
	}

	/* ... Or if no flag was set:
	 *  - in debug mode, we assert if the event is an RB event.
	 *  - in non-debug mode, we will default to CANCEL_SRB.
	 */
	if ( (is_RB == XTRUE) &&
		 ((delete_strategy & E_DEL_STRATEGY_CANCEL_SRB) == 0) &&
		 ((delete_strategy & E_DEL_STRATEGY_RB_FULL_DELETE) == 0) )
	{	/* There is no RB delete strategy */
		XDEBUG_ASSERT_ZERO("There is no RB delete strategy");
		delete_strategy |= E_DEL_STRATEGY_CANCEL_SRB;	/* Set E_DEL_STRATEGY_CANCEL_SRB bit : */
		XDEBUG_ERROR_0( 0u, "There is no RB delete strategy - set CANCEL_SRB as default");
		status = XCATALOG_ERR_INVALID_PARAMS;
	}

	if ( (is_RB == XTRUE) &&
		 ((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) != 0) )
	{
		XDEBUG_ERROR_0( 0u, "Content can`t be deleted at RB item");
		delete_strategy &= ~E_DEL_STRATEGY_DELETE_CONTENT;	/* shut off the E_DEL_STRATEGY_DELETE_CONTENT bit */
		status = XCATALOG_ERR_INVALID_PARAMS;
	}

	return(status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_CancelSaveFromRB(_in_ XCATHANDLE	cat_handle,
										 _in_ XPROGHANDLE	prog_handle,
										 _in_ XULONG		delete_strategy)
{
	XDEBUG_DEFINE_FUNC(CATALOG_CancelSaveFromRB)

	XSTATUS	stat = XSTATUS_OK;			/* function status*/
	XDATA	ca_data;

	 /* The event should now be hidden */
	 stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG)XFALSE, XFALSE);
	 XERR_GO(stat == XSTATUS_OK);

	 /* The event is considered deleleted from the client/user's point of view, and is now a "pure" RB event */
	 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CLIENT_BOOKING_DELETED, (XULONG)XTRUE, XFALSE);

	 stat = CATALOG_SetSaveRequestFromRB(cat_handle, prog_handle, XFALSE);
	 XERR_GO(stat == XSTATUS_OK);

	 /* RB_SAVE */
	 stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, 0, XFALSE);
	 XERR_GO(stat == XSTATUS_OK);

	 /*cq479439 fix*/
	 stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RB_BOOKING_STATUS, E_XEVENT_STAT_ILLEGAL, XFALSE);
	 XERR_GO(stat == XSTATUS_OK);

	/*cq755500 fix*/
	 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_VIEWED, XFALSE, XFALSE);
	 XERR_GO(stat == XSTATUS_OK);
	 stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,E_XCATALOG_PROP_LAST_POSITION, (XULONG)0, XFALSE);
	 XERR_GO(stat == XSTATUS_OK);


	 ca_data.length = 0;
	 ca_data.data	= (XUCHAR *)"";
	 stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CA_SERV_DATA, (XCDATA*)(&ca_data), XFALSE);
	 XERR_GO(stat == XSTATUS_OK);

	 /* Clean KEEP property */
	 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_KEEP, XFALSE, XFALSE);			 XERR_GO(stat == XSTATUS_OK);
	 /* Clean parental lock property */
	 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PARENTAL_LOCK, XFALSE, XFALSE);  XERR_GO(stat == XSTATUS_OK);
	 /* Clean Series Link properties */
	 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_LINK, XFALSE, XFALSE);  XERR_GO(stat == XSTATUS_OK);
	 stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_LINK_ID, (XULONG)0, XFALSE);	 XERR_GO(stat == XSTATUS_OK);
	 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_SERIES, XFALSE, XFALSE);	 XERR_GO(stat == XSTATUS_OK);

	 stat = CATALOG_CommitItem(cat_handle, prog_handle, E_COMMIT_DEL);
//	 printf("\nCalled delete refresh from CATALOG_CancelSaveFromRB\n");

	XDEBUG_EXIT_POINT;
    return (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_StopRecording(_in_ XCATHANDLE		cat_handle,
									  _in_ XPROGHANDLE		prog_handle,
									  _in_ XULONG			delete_strategy,
									  _in_ XPROGRAM_ID		prog_id,
									  _in_ XHISTORY_STATE	history_state)
{
	XDEBUG_DEFINE_FUNC(CATALOG_StopRecording)

	RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;  /* handle to the record module for the program in case it is recording */
	XSTATUS stat;

	/*check if program is recording */
	stat = Record_FindByProgram (prog_id, &rec_handle);

	/*if program is recorded, needs to stop its recording*/
	if (stat == XSTATUS_OK)
	{
		if (history_state == E_XHISTORY_STATE_SAVED)
		{
			XDEBUG_ERROR_2( 0u,
							"CATALOG_StopRecording: history illegal [prog_id:%d, history_state:%d]",
							prog_id, history_state);
		}

		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_DELETE_STRATEGY,
												delete_strategy, XTRUE);
		XERR_GO(stat == XSTATUS_OK);

		if ( ((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) != 0) &&
			 (history_state != E_XHISTORY_STATE_UNDEF) )
		{
			stat = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
										  E_XHISTORY_STATE_SAVING);
			XERR_GO(stat == XSTATUS_OK);
		}
		else
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XTRUE, XTRUE);
			XERR_GO(stat == XSTATUS_OK);
		}

		/* set reason to requested before stopping the recording - to avoid unknown reasons */
		stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_ERR_REASON_REQUESTED,
									   E_XREC_REASON_POLICY_KEEP_FIRST_NON_OK, XTRUE);
		XERR_GO(stat == XSTATUS_OK);

		stat = Record_Stop(rec_handle, XFALSE);		XERR_GO(stat == XSTATUS_OK);
		stat = W_CATALOG_WAIT_STOP_RECORD;
	}
	else
	{
		XERR_GO(stat == RECORD_ERR_NOT_FOUND);
		stat = XSTATUS_OK;
	}

	XDEBUG_EXIT_POINT;
    return (stat);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_StopPlaying(_in_ XCATHANDLE		cat_handle,
									_in_ XPROGHANDLE	prog_handle,
									_in_ XULONG			delete_strategy,
									_in_ XPROGRAM_ID	prog_id,
									_in_ XHISTORY_STATE	history_state)
{
	XDEBUG_DEFINE_FUNC(CATALOG_StopPlaying)
	XBOOL is_playing = XFALSE;
	PLAY_HANDLE		play_handle		  = PLAY_HANDLE_ILLEGAL;	/* handle to the playback module for the program in case it is playing */
	VOD_PLAY_HANDLE	ipvod_play_handle = VOD_PLAY_HANDLE_ILLEGAL;/* handle to the VODPlay module for the program in case it is playing */
	XSTATUS			status;


	/* check if the program refers to a disk playback */
	status = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, &is_playing);
	XERR_GO_S(status == XSTATUS_OK);
	XDEBUG_LOW_REPORT_2(0u,"isplaying %d for proghandle %d",is_playing,prog_handle);
	status = Play_FindByProgram (prog_id, PLAY_HANDLE_ILLEGAL, &play_handle);
	if (status == PLAY_ERR_NOT_FOUND)
	{	/* check if the program refers to a VOD Play */
		status = VODPlay_FindByProgram(prog_id, VOD_PLAY_HANDLE_ILLEGAL, &ipvod_play_handle);
	}
	if((status == XSTATUS_OK)||(is_playing == XTRUE))
	{
		status = XSTATUS_OK;
	}
	else
	{
		status = X_ERROR;
	}

	XDEBUG_LOW_REPORT_2(0u,"play error status %d for proghandle %d",status,prog_handle);
	XERR_GO_S(status == XSTATUS_OK);

	if (history_state == E_XHISTORY_STATE_SAVED)
	{
		XDEBUG_ERROR_2( 0u, "CATALOG_StopPlaying: history illegal [prog_id:%d, history_state:%d]",
											  prog_id, history_state);
	}

	status = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_DELETE_STRATEGY,
											  delete_strategy, XTRUE);
	XERR_GO(status == XSTATUS_OK);

	if ( ((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) != 0) &&
		 (history_state != E_XHISTORY_STATE_UNDEF) )
	{
		status = XCATALOG_SetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
										   E_XHISTORY_STATE_SAVING);
	}
	else
	{
		status = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XTRUE, XTRUE);
		XDEBUG_LOW_REPORT_1(0u,"play event marked for deletion for proghandle %d",prog_handle);
	}
	XERR_GO(status == XSTATUS_OK);

	XDEBUG_EXIT_POINT;
	/* If we secceide we should wait for play stop */
	status = (status == XSTATUS_OK) ? W_CATALOG_WAIT_STOP_PLAY : XSTATUS_OK;
    return (status);
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_StopConversion(_in_ XCATHANDLE		cat_handle,
									   _in_ XPROGHANDLE		prog_handle,
									   _in_ XULONG			delete_strategy,
									   _in_ XPROGRAM_ID		prog_id,
									   _in_ XHISTORY_STATE	history_state)
{
	XDEBUG_DEFINE_FUNC(CATALOG_StopConversion)

	XSTATUS	status;
	XBOOL 	isScheduled;

	status = CACONVERT_IsScheduled(prog_id, &isScheduled);
	XERR_GO(status == XSTATUS_OK);
	if (isScheduled != XTRUE)
	{	/* There no need to stop the conversion*/
		status = XSTATUS_ERROR;
		XERR_GO_S(status == XSTATUS_OK);
	}

	if (history_state == E_XHISTORY_STATE_SAVED)
	{
		XDEBUG_ERROR_2( 0u, "CATALOG_StopConversion: history illegal [prog_id:%d, history_state:%d]",
											  prog_id, history_state);
	}

	if ( ((delete_strategy & E_DEL_STRATEGY_DELETE_CONTENT) != 0) &&
		 (history_state != E_XHISTORY_STATE_UNDEF) )
	{
		status = XCATALOG_SetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_HISTORY_STATE,E_XHISTORY_STATE_SAVING);
	}
	else
	{
		status = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, XTRUE, XTRUE);
	}
	XERR_GO(status == XSTATUS_OK);

	status = CACONVERT_StopConversion(prog_id);

	XDEBUG_EXIT_POINT;
	/* If we secceide we should wait for conversion stop */
	status = (status == XSTATUS_OK) ? XCATALOG_WARN_WAIT_STOP_CONVERSION : XSTATUS_OK;
    return (status);
}


XBOOL m_isInserted = XFALSE;
/*---------------------------------------------------------------------------*/
#if 1
PRVFUNC XSTATUS XCATALOG_InsertIntoTable(_in_ XPROGRAM_ID	*progid,
										 _in_ XPROGRAM_ID   *rowid)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_InsertIntoTable)
	SYSTEM_STATUS status = 0;
	int *sqlite_handle;
	XPROGRAM_ID sqlite_ProgId = 0;
	XUSHORT progHndl = 0;
	XUCHAR	deleted = 0;
	XPROGRAM_ID prog_id = 0,row_id = 0;
	XCHAR *err_msg = NULL;

	//unsigned long old= 0, new = 0;

	//old = X_NDS_OS_Get_Time_In_MSeconds();

	if( X_OK != CATALOG_GetSqliteHandle(&sqlite_handle))
	{
		XDEBUG_ERROR_0(0u, "****Failed in CATALOG_GetSqliteHandle");
		return X_ERROR;
	}

	XDEBUG_LOW_REPORT_1(0u, "sqlite_handle is 0x%x\n",sqlite_handle);

	getNextFree(&progHndl);
	if(progHndl != prog_id)
	{
		XDEBUG_ERROR_2(0u, "*** TARUN *** something wong !!!!! progHndl = %d prog_id = %d ",progHndl,prog_id );
	}
	XDEBUG_LOW_REPORT_2(0u, "*** TARUN *** progHndl = %d prog_id = %d ",progHndl,prog_id );

	/*We are checking here whether the generated program id matches with our logic*/
	XCATALOG_SqliteProgId(sqlite_handle,(int *)&sqlite_ProgId);

	//if( (sqlite_ProgId + 1) == row_id )
	{
		row_id = (sqlite_ProgId + 1);
		*rowid = (sqlite_ProgId + 1);
	}
	*progid = progHndl;
	prog_id = progHndl;

	XDEBUG_LOW_REPORT_2(0u, "*** TARUN *** progHndl = %d row id  = %d ",progHndl,row_id );
	//Catalog_GetInsertStmts(&pStmtHDD,&pStmtRAM);
	//if( XTRUE == isPDLDownload )
	{
		status = DBENGINE_API_BindInt(pInsertHDDStmt,1,(int32_t)prog_id);
		status |= DBENGINE_API_BindInt(pInsertHDDStmt,2,(int32_t)row_id);

	if( DBENGINE_API_STATUS_OK != status )
	{
			XDEBUG_ERROR_1(0u, "Failed in Binding string for HDD insertion,status=0x%x",status);
			(void) DBENGINE_API_Errmsg((DBENGINE_API_DbContext*) sqlite_handle,(char**)&err_msg);
			XDEBUG_ERROR_1(0u, "prepare failed err is %s",err_msg);
			return X_ERROR;
	}

		status = DBENGINE_API_Step(pInsertHDDStmt);

		sqlite3_clear_bindings(pInsertHDDStmt);
		if( DBENGINE_API_STATUS_OK != DBENGINE_API_Reset(pInsertHDDStmt))
	{
			XDEBUG_ERROR_0(0u, "Failed in reset");
			return X_ERROR;
		}
	}
	status = DBENGINE_API_BindInt(pInsertRAMStmt,1,(int32_t)prog_id);
	status |= DBENGINE_API_BindInt(pInsertRAMStmt,2,(int32_t)row_id);
	if( XFALSE == isPDLDownload )
	{
		status |= DBENGINE_API_BindInt(pInsertRAMStmt,3,1);
	}
	else
	{
		status |= DBENGINE_API_BindInt(pInsertRAMStmt,3,0);
	}
	isPDLDownload = XFALSE;
	if( DBENGINE_API_STATUS_OK != status )
	{
		XDEBUG_ERROR_1(0u, "Failed in Binding string for RAM insertion,status=0x%x",status);
		(void) DBENGINE_API_Errmsg((DBENGINE_API_DbContext*) sqlite_handle,(char**)&err_msg);
		XDEBUG_ERROR_1(0u, "prepare failed err is %s",err_msg);

		return X_ERROR;
	}

	status = DBENGINE_API_Step(pInsertRAMStmt);

	sqlite3_clear_bindings(pInsertRAMStmt);
	if( DBENGINE_API_STATUS_OK != DBENGINE_API_Reset(pInsertRAMStmt))
	{
		XDEBUG_ERROR_0(0u, "Failed in reset");
		return X_ERROR;
	}
	CATALOG_AddInRAMCache(prog_id,row_id);
	CATALOG_SqliteSetNumPropFromRamTable(prog_id,E_XCATALOG_PROP_INFO_DELETED,(XULONG)deleted);
	m_isInserted = XTRUE;
	return X_OK;
}
#endif

PRVFUNC XSTATUS XCATALOG_SqliteProgId(int *sqlite_handle, int *prgId)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SqliteProgId)
	SYSTEM_STATUS status = 0;
	DBENGINE_API_Stmt *pStmt = pMaxRowStmt;
	int intermediataVal = 0;

//	unsigned long old= 0, new = 0;

	//old = X_NDS_OS_Get_Time_In_MSeconds();

	/*status = DBENGINE_API_Prepare((DBENGINE_API_DbContext*)sqlite_handle,(char *)selectString,(strlen((char *)selectString)+1),&pStmt,(void*) 0);

	if( DBENGINE_API_STATUS_OK != status )
	{
		myprintf("\n****Failed in DBENGINE_API_Prepare,status=0x%x\n",status);
		return X_ERROR;
	}*/


	status = DBENGINE_API_Step(pStmt);

	if( DBENGINE_API_STATUS_ROW == status)
	{
		status = DBENGINE_API_ColumnInt(pStmt,0,&intermediataVal);
		if( DBENGINE_API_STATUS_OK == status )
		{
			XDEBUG_LOW_REPORT_1(0u, "the max program id received is %d",intermediataVal);
			*prgId = intermediataVal;
		}
	}

	if( DBENGINE_API_STATUS_OK != DBENGINE_API_Reset(pStmt))
	{
		printf("\nFailed in reset in XCATALOG_SqliteProgId\n");
		return X_ERROR;
	}
//	new = X_NDS_OS_Get_Time_In_MSeconds();
//	printf("\nIN XCATALOG_SqliteProgId,time taken is %d\n",(new-old));
	return X_OK;
}

static unsigned long X_NDS_OS_Get_Time_In_MSeconds()
{
#if TIMING_DEBUG_ON
    unsigned long result;
    // get start time stamp
    struct timeval time;
    gettimeofday(&time, NULL);
    result = time.tv_sec*1000 + time.tv_usec/1000;
    return result;
#else
	return 0;
#endif
}

/* EOF */

