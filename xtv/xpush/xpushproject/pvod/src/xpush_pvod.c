

/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: signup manager code

  ===========================================================================
  VSS file:    $Workfile: xsignup.c $    $Revision: 73 $
  VSS last change:    $Author: Mfriedma $    $Date: 11/03/04 4:07p $    $Modtime: 11/03/04 4:03p $

  NOTES:
  1-Functions that has internal are called inside of locked sessions.
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xpush_common.h"
#include "xclient.h"
#include "pvod_lifecycle.h"

#ifdef XPUSH_CONFIG_PVOD

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)

#define XPUSH_TEST_GROUP
#undef  XPUSH_TEST_GROUP

#define XPUSH_TEST_CRID_ID  "10002"
#ifdef XPUSH_CONFIG_PATCH_4_SKEVT_CORUPPTION
#define PVOD_MAX_DURATION (MILI_PER_HOUR*5)
#endif /*XPUSH_CONFIG_PATCH_4_SKEVT_CORUPPTION*/

/*SkyIt specific define*/
#define NUM_CONTENT_PROMO				2 /*Number of content in a promo event*/


static XCATHANDLE pvod_cat_handle;

static XSIGNUP_FUNC_TABLE pvod_table;

static const char Base64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

/*****************************************************************************\
  \Extern Functions
\*****************************************************************************/

/*****************************************************************************\
  \Functions Declarations
\*****************************************************************************/

XSTATUS PVOD_Add (int id, int prog_id);
XSTATUS PVOD_Delete (int id);

void PVOD_b64_decode (const char * src, int srclength,  char * target,int *counter);
void PVOD_memcpy_to_short (unsigned short * target,unsigned char * src);


PRVFUNC XSTATUS PVOD_HandleSuccessEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle);

PRVFUNC XSTATUS PVOD_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version);

PRVFUNC XSTATUS PVOD_ShouldProgramDeleteByPolicy (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
			                                     _in_ E_XSIGNUP_DELETION_ACTION del_action,
												 _out_ XBOOL *should_delete);
												 
/*****************************************************************************\
  \Functions Bodies
\*****************************************************************************/


/*---------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_RegisterPVOD (_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
								_in_ XPUSH_XSIGNUP_INFO	* signup_info,
								_out_ XSIGNUP_HANDLE *pSignup_handle)

/*!<
  \Description: Register a signup with application defaults
  \Parameters:
      \- signup_list_handle : The handle for the signup list
      \- signup_info : The application non default values
      \- pSignup_handle : The signup handle
  \Returns:
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_RegisterPVOD)

	XSTATUS stat=X_OK;
	XSTATUS del_stat=X_OK;
	XSTATUS signup_lock_stat = XSTATUS_ERROR;
#ifdef XPUSH_TEST_GROUP
    XPUSH_CRID  test_crid;
#endif /*XPUSH_TEST_GROUP*/

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XPUSH_XSIGNUP_INFO*:[-])", signup_list_handle);

#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif /*XTVSER_CONFIG_XPUSH_ON*/
	pSignup_handle->id=XSIGNUP_ILLEGAL_ID;
	pSignup_handle->row=XSIGNUP_ILLEGAL_ROW;

	stat=XSIGNUP_GetFatalError ();
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
#ifdef XPUSH_TEST_GROUP
        strcpy(test_crid.buf,XPUSH_TEST_CRID_ID);
        stat=XSIGNUP_Add (signup_list_handle,&(test_crid),pSignup_handle);
#else
        stat=XSIGNUP_Add (signup_list_handle,&(signup_info->crid),pSignup_handle);
#endif /*XPUSH_TEST_GROUP*/
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,F_XSIGNUP_DONT_BOOK_CRITERIA_NEVER);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_TYPE, F_XBOOKING_TYPE_PUSH | F_XBOOKING_TYPE_RECURRING);
	}
#ifdef XTVSER_CONFIG_PROJECT_SKYIT
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_DELETION_ACTION,E_XSIGNUP_DELETION_ACTION_MAKE_EXPIRY);
	}
#else
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_DELETION_ACTION,E_XSIGNUP_DELETION_ACTION_ALL_BUT_SAVED);
	}
#endif /*XTVSER_CONFIG_PROJECT_SKYIT*/
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,F_XSIGNUP_BOOKING_DELETION_CRITERIA_XPUSH_PARTIAL_AND_FAILED);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_NUM_CONTENT,MAX_NUM_CONTENT_ALL);
	}

	if (stat==X_OK){
        stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_PRIORITY, signup_info->priority);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_DISK_QUOTA,XQUOTA_ID_NETWORK);

	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,F_XSIGNUP_VISIBILITY_FLAGS_NONE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_PLANNER_VISIBILITY,E_XPLANNER_VISIBILITY_RECORD_SUCCESS);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,F_XPLANNER_FLAGS_ON_DEMAND_PLANNER);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_STRATEGY,(F_XBOOKING_STRATEGY_RECORD | F_XBOOKING_STRATEGY_BACKGROUND_REC));
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_SAVE,E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_HISTORY_STATE,E_XHISTORY_STATE_UNDEF);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_IS_GUARD_TIME_ON,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,XTRUE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_IS_RECORD_LED_ON,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_FinishProcess (signup_list_handle,(*pSignup_handle),XTRUE)	;
	}

	/*Mika Friedman added to handle errors */
	if ((stat!=X_OK) &&(stat !=W_XSIGNUP_SIGNUP_EXIST) && (signup_lock_stat ==X_OK)) {
		XDEBUG_ERROR_3(0u, "an error occured while adding [%d,%d]0x%x\n",pSignup_handle->id,pSignup_handle->row,stat);
		del_stat=XSIGNUP_CommitDeleteItem (signup_list_handle,(*pSignup_handle));
		if (del_stat !=X_OK){
			XDEBUG_ERROR_3(0u, "deletion of bad registration[%d,%d] was bad 0x%x\n",pSignup_handle->id,pSignup_handle->row,del_stat);
		}
		else {
			XDEBUG_LOW_REPORT_3(0u, "deletion of bad registration[%d,%d] was ok 0x%x\n",pSignup_handle->id,pSignup_handle->row,del_stat);
		}
	}

	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	XDEBUG_LOW_REPORT_3(0u, "[%d,%d],0x%x\n",pSignup_handle->id,pSignup_handle->row,stat);
	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d])", stat, pSignup_handle->id, pSignup_handle->row);
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XSIGNUP_UnRegisterPVOD (_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
								_in_ XSIGNUP_HANDLE signup_handle)

/*!<
  \Description: Register a signup with application defaults
  \Parameters:
      \- psignup_list_handle : The handle for the signup list
      \- signup_handle : the signup_handle
      XSTATUS_OK             upon successful completion
      other XSTATUS value if error occured
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(XSIGNUP_UnRegisterPVOD)
	XSTATUS stat=X_OK;
	XSTATUS signup_lock_stat = XSTATUS_ERROR;

	XDEBUG_APIENTER_3(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XSIGNUP_HANDLE:[id:%d, row:%d])", 
							signup_list_handle,	signup_handle.id, signup_handle.row);

#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif /*XTVSER_CONFIG_XPUSH_ON*/
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_CommitDeleteItem (signup_list_handle,signup_handle);
	}

	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	XDEBUG_LOW_REPORT_3(0u, "[%d,%d],0x%x\n",signup_handle.id,signup_handle.row,stat);

	XDEBUG_APIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

PUBFUNC XSTATUS XSIGNUP_RegisterPromoPVOD (_in_ XSIGNUP_LIST_HANDLE     signup_list_handle,
								_in_ XPUSH_XSIGNUP_INFO	* signup_info,
								_out_ XSIGNUP_HANDLE *pSignup_handle)
/*!<
	\Description: Register a promo signup with application defaults
	 \Parameters:
		  \- signup_list_handle : The handle for the signup list
		  \- signup_info : The application non default values
		  \- pSignup_handle : The signup handle
	 \Returns:
		  XSTATUS_OK			 upon successful completion
		  other XSTATUS value if error occured
\*===========================================================================*/

{
	XDEBUG_DEFINE_FUNC(XSIGNUP_RegisterPromoPVOD)
	XSTATUS stat=X_OK;
	XSTATUS del_stat=X_OK;
	XSTATUS signup_lock_stat;
#ifdef XPUSH_TEST_GROUP
    XPUSH_CRID  test_crid;
#endif /*XPUSH_TEST_GROUP*/

	XDEBUG_APIENTER_1(0u, "(XSIGNUP_LIST_HANDLE:0x%x, XPUSH_XSIGNUP_INFO*:[-])", signup_list_handle);

#ifndef XTVSER_CONFIG_XPUSH_ON
	return (W_XSIGNUP_NOT_READY_YET);
#endif /*XTVSER_CONFIG_XPUSH_ON*/
	pSignup_handle->id=XSIGNUP_ILLEGAL_ID;
	pSignup_handle->row=XSIGNUP_ILLEGAL_ROW;
	stat=XSIGNUP_GetFatalError ();
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
#ifdef XPUSH_TEST_GROUP
        strcpy(test_crid.buf,XPUSH_TEST_CRID_ID);
        stat=XSIGNUP_Add (signup_list_handle,&(test_crid),pSignup_handle);
#else
        stat=XSIGNUP_Add (signup_list_handle,&(signup_info->crid),pSignup_handle);
#endif /*XPUSH_TEST_GROUP*/
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_DONT_BOOK_CRITERIA,F_XSIGNUP_DONT_BOOK_CRITERIA_NEVER);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_TYPE, F_XBOOKING_TYPE_PUSH | F_XBOOKING_TYPE_PROMO | F_XBOOKING_TYPE_RECURRING);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_DELETION_ACTION,E_XSIGNUP_DELETION_ACTION_NONE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,F_XSIGNUP_BOOKING_DELETION_CRITERIA_XPUSH_PARTIAL_AND_FAILED);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_NUM_CONTENT,NUM_CONTENT_PROMO);
	}
	if (stat==X_OK){
        stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_PRIORITY, signup_info->priority);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_DISK_QUOTA,XQUOTA_ID_NETWORK);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_SIGNUP_VISIBILITY_FLAGS,F_XSIGNUP_VISIBILITY_FLAGS_NONE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_PLANNER_VISIBILITY,E_XPLANNER_VISIBILITY_RECORD_SUCCESS);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_PLAY_FLAGS,F_XPLANNER_FLAGS_ON_DEMAND_PLANNER);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_STRATEGY,(F_XBOOKING_STRATEGY_RECORD | F_XBOOKING_STRATEGY_BACKGROUND_REC));
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_BOOKING_SAVE,E_XSIGNUP_BOOKING_SAVE_TILL_DISK_FULL);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropNumber (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_HISTORY_STATE,E_XHISTORY_STATE_UNDEF);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_IS_GUARD_TIME_ON,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,XTRUE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,(*pSignup_handle),E_XSIGNUP_PROP_IS_RECORD_LED_ON,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_FinishProcess (signup_list_handle,(*pSignup_handle),XTRUE)	;
	}

	if ((stat!=X_OK) &&(stat !=W_XSIGNUP_SIGNUP_EXIST) && (signup_lock_stat ==X_OK)) {
		XDEBUG_ERROR_3(0u, "an error occured while adding [%d,%d]0x%x\n",pSignup_handle->id,pSignup_handle->row,stat);
		del_stat=XSIGNUP_CommitDeleteItem (signup_list_handle,(*pSignup_handle));
		if (del_stat !=X_OK){
			XDEBUG_ERROR_3(0u, "deletion of bad registration[%d,%d] was bad 0x%x\n",pSignup_handle->id,pSignup_handle->row,del_stat);
		}
		else {
			XDEBUG_LOW_REPORT_3(0u, "deletion of bad registration[%d,%d] was ok 0x%x\n",pSignup_handle->id,pSignup_handle->row,del_stat);
		}
	}
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_WriteUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	XDEBUG_LOW_REPORT_3(0u, "[%d,%d],0x%x\n",pSignup_handle->id,pSignup_handle->row,stat);
	XDEBUG_APIEXIT_3(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d])", stat, pSignup_handle->id, pSignup_handle->row);
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_Ready (void ){
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
	XSTATUS stat=X_OK;

	if (stat==X_OK) {
        stat=XCLIENT_NotifyEvent(XPUSHSEQ_MSG_TYPE_READY,XPROGRAM_ID_ILLEGAL,0,XCLIENT_ILLEGAL_ID);
	}

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_InternalReady (void ){
/*!<
  \Description:
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
	XSTATUS stat=X_OK;

	if (stat==X_OK) {
        stat = PVOD_LC_Reset (XFALSE);
	}

    return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_BestEvent (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											_in_ XSIGNUP_HANDLE signup_handle,
											_in_ XRESOLVE_INFO *info,
											_in_ XPROGRAM_ID prog_id,
											_in_ XBOOL *continue_array,
											_in_ XULONG array_size,
											_out_ XULONG *pBestEventIndex){
/*!<
  \Description: best event which choose recorded, or earliest
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
      \- info : info from cridres
      \- prog_id : program id in psc (or illegal if no such program)
      \- continue_array : array of which locators are valid
      \- array_size : size of conitnue array
      \- pBestEventIndex : index of the best in array , or best is in psc
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(PVOD_BestEvent)

	XSTATUS stat=X_OK;
	XPROGHANDLE prog_handle;
	XCATHANDLE cat_handle;
	XBOOL to_continue=XTRUE;	/*to continue in function*/
	XEVENT_STATUS ev_stat;		/*psc event status*/
	XTIME min_time = {0,0};		/* earliest time of all locators*/
	XTIME time     = {0,0};		/*locators start time*/
	XULONG i;					/*index*/
	XDATA data;					/*data to read event ref*/
	XLOCATOR_EVENT event_ref;	/*event ref*/
	XLOCATOR psc_locator;		/*program locator*/
	XBOOL is_same=XFALSE;		/*is locators the same*/

	*pBestEventIndex=array_size+1;
	cat_handle=pvod_cat_handle;


	XDEBUG_LOW_REPORT_1(0u, "prog_id%d\n",prog_id);

	/*check psc event status*/
	if ((stat==X_OK)&&(prog_id !=XPROGRAM_ID_ILLEGAL)){
		stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
		if (stat==X_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&ev_stat);
		}
		if (stat==X_OK){
			switch (ev_stat){
				case E_XEVENT_STAT_RECORDED:
				case E_XEVENT_STAT_RECORDING:
					*pBestEventIndex= BEST_EVENT_IS_PROGRAM_ID;
					to_continue=XFALSE;
					XDEBUG_LOW_REPORT_0(0u, "old was best because its recorded\n");
				break;
				default:
				break;
			}/*end of switch*/
		}/*end of stat*/
	}/*end of stat and ev status*/

	/*set minimum time to psc time if exist , or to zero*/
	if ((stat==X_OK)&&(to_continue==XTRUE)){
		XDEBUG_LOW_REPORT_1(0u, "checking time:prog_id%d\n",prog_id);

		if (prog_id !=XPROGRAM_ID_ILLEGAL){
			*pBestEventIndex= BEST_EVENT_IS_PROGRAM_ID;
			min_time.milli=0;
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&min_time.time);
		}
		else {
			min_time.time=0;
		}
	}
	XDEBUG_LOW_REPORT_1(0u, "at start:min_time:%d\n",min_time.time);

	/*find the earliest locator*/
	if ((stat==X_OK)&&(to_continue==XTRUE)){
		for (i=0;i<array_size;i++){
			if (continue_array [i]==XTRUE){
				time=info->result.loc_info [i].start_time;
				if (TDATE_Diff (time,min_time)<0){
					min_time=time;
					*pBestEventIndex=i;
					XDEBUG_LOW_REPORT_2(0u, "i:%d:min_time:%d\n",i,min_time.time);

				}
				else if (min_time.time==0){
					min_time=time;
					*pBestEventIndex=i;
					XDEBUG_LOW_REPORT_2(0u, "was zero:i:%d:min_time:%d\n",i,min_time.time);

				}/*else*/
			}/*if continue array [i] is true*/
		}/*for */
	}
	XDEBUG_LOW_REPORT_1(0u, "best before locator compare:%d\n",(*pBestEventIndex));

	/*check if chosen locator has same locator as in psc*/
	if ((stat==X_OK)&&
	(to_continue==XTRUE)&&
	(prog_id !=XPROGRAM_ID_ILLEGAL) &&
	((*pBestEventIndex)!= BEST_EVENT_IS_PROGRAM_ID)){
		/*get psc program locator*/
		if (stat==X_OK){
			data.data=(XUCHAR*)&event_ref;
			data.length=sizeof(event_ref);
			stat=XCATALOG_GetPropData (cat_handle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
		}
		if (stat == X_OK){
			XMW_LOCATOR_MakeFromLocatorEvent(&event_ref,&psc_locator);
		}
		/*compare locators*/
		if (stat==X_OK){
			stat=XMW_LOCATOR_IsSame (&(info->result.loc_info [(	*pBestEventIndex)].locator),&(psc_locator),&is_same);
		}
		if ((stat==X_OK)&&(is_same==XTRUE)){
			*pBestEventIndex= BEST_EVENT_IS_PROGRAM_ID;
		}
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_DefProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									_in_ XSIGNUP_HANDLE signup_handle){
/*!<
  \Description: set signup default properties
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(PVOD_DefProps)

	XSTATUS stat=X_OK;

	stat=XPUSHDEF_DefProps (signup_list_handle,signup_handle);

	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GUARD_TIME_ON,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,XTRUE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,XFALSE);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetPropBool (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_ACTIVE,XFALSE);
	}

	return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS PVOD_CopyProps (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle){
/*!<
  \Description: copy signup properties to event
  \Parameters:
      \- signup_list_handle : db view
      \- signup_handle : the signup handle
      \- cat_handle : catalog handle
      \- _prog_handle : program handle

  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(PVOD_CopyProps)


	XSTATUS stat=X_OK;


	XBOOL is_gt_on=XFALSE;
	XBOOL is_gt_auto=XTRUE;
	XBOOL is_led_on=XFALSE;

	stat=XPUSHDEF_CopyProps (signup_list_handle,signup_handle,cat_handle,prog_handle);


	if (stat==X_OK){
	    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GUARD_TIME_ON,&is_gt_on);
	}
	if (stat==X_OK){
        stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_ENABLE_GT_USE,is_gt_on);
	}
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_GT_AUTOMATIC_MODE_ON,&is_gt_auto);
	}
	if (stat==X_OK){
        stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE,is_gt_auto);
	}
	if (stat==X_OK){
	    stat=XSIGNUP_GetPropBoolInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_IS_RECORD_LED_ON,&is_led_on);
	}
	if (stat==X_OK){
        stat=XCATALOG_SetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_IS_RECORD_LED_ON,is_led_on);
	}
	XDEBUG_LOW_REPORT_4(0u, "gt:%d,auto:%d,led:%d,0x%x\n",is_gt_on,is_gt_auto,is_led_on,stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_CreateEventInfo (XRESOLVE_INFO *info, int best, XPUSH_EVENT_DATA *event_data ){
/*!<
  \Description: parse event data from base64 encoded criders info
  \Parameters:
      \- info : cridres info
      \- best : index of best event
      \- event_data : event data
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(PVOD_CreateEventInfo)

	XSTATUS stat=X_OK;
    XDATA                       orig_md_locator;
    XUCHAR                      decoded_str[50];
    int                         decoded_str_len = 0;
    XUCHAR                      *p_str;
    XUSHORT                     start_time;
    TDATE_MODIFIED_JULIAN_DATE  mjd_time;
    XUSHORT                     duration;
    //TDATE_GREGORIAN             time;

#ifdef PVOD_THIRTY_MIN_TEST_MODE
    XTIME                       current = {0,0};

    TDATE_GetCurrent(&current);
#endif /*PVOD_THIRTY_MIN_TEST_MODE*/


	event_data->visibility_time.milli=0;
	event_data->project.win_exp_time.milli=0;
	event_data->project.exp_time.milli=0;


	/*mika added -check status */
    stat=XPUSHDEF_CreateEventInfo(info,best,event_data);

	/*need to do here parsing to the locator meta data*/
	if (stat==X_OK){

        orig_md_locator = info->result.ucrid_info.metadata;

        PVOD_b64_decode ((const char *)orig_md_locator.data, (int)orig_md_locator.length, (char *)decoded_str, &decoded_str_len);
        decoded_str [decoded_str_len]='\0';
        p_str = decoded_str;

        p_str += sizeof (XULONG); /*skip the program id*/

        /* parse visibility start time */
        PVOD_memcpy_to_short (&(mjd_time.mjd),(XUCHAR *)p_str);
        p_str += sizeof (XUSHORT);
        PVOD_memcpy_to_short (&(start_time),(XUCHAR *)p_str);
        p_str += sizeof (XUSHORT);
        mjd_time.day_time = (XULONG)start_time * 2;
        stat = TDATE_FromMJD (&(mjd_time), &(event_data->visibility_time));
#ifdef PVOD_THIRTY_MIN_TEST_MODE
        event_data->visibility_time.time = current.time;
        event_data->visibility_time.milli = 0;
#endif /*PVOD_THIRTY_MIN_TEST_MODE*/

        /* parse expiration start time */
        PVOD_memcpy_to_short (&(mjd_time.mjd),(XUCHAR *)p_str);
        p_str += sizeof (XUSHORT);
        mjd_time.day_time = 0;
        stat = TDATE_FromMJD (&(mjd_time), &(event_data->project.win_exp_time));
#ifdef PVOD_THIRTY_MIN_TEST_MODE
        event_data->project.win_exp_time = TDATE_Add(current, 3000000);
#endif /*PVOD_THIRTY_MIN_TEST_MODE*/

        /* parse expiry time */
        PVOD_memcpy_to_short (&(mjd_time.mjd),(XUCHAR *)p_str);
        p_str += sizeof (XUSHORT);
        mjd_time.day_time = 0;
        stat = TDATE_FromMJD (&(mjd_time), &(event_data->project.exp_time));
#ifdef PVOD_THIRTY_MIN_TEST_MODE
        event_data->project.exp_time= TDATE_Add(current, 4800000);
#endif /*PVOD_THIRTY_MIN_TEST_MODE*/
        stat = PVOD_LC_CheckValidExpiration (&(event_data->project.exp_time));

        /* parse trailer duration */
        PVOD_memcpy_to_short (&(duration),(XUCHAR *)p_str);
        p_str += sizeof (XUSHORT);
        event_data->project.trailer_duration = (XULONG)duration*1000; /* We get the duration in seconds instead of milliseconds */
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_SetDefInfo (XCATHANDLE cat_handle,XPROGHANDLE prog_handle){
/*!<
  \Description: set default properties to psc
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(PVOD_SetDefInfo)
	XSTATUS stat=X_OK;
	XULONG expiration_policy = 0;

	stat=XPUSHDEF_SetDefInfo  (cat_handle, prog_handle);

	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_BITS,0);
	}
	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_POLICY ,&expiration_policy);
	}
	if (stat==X_OK){
		expiration_policy=expiration_policy | F_XEXPIRATION_POLICY_PVOD;
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EXPIRATION_POLICY ,expiration_policy);
	}
	XDEBUG_LOW_REPORT_2(0u, "exp_policy[0x%x],0x%x\n",expiration_policy,stat);

	if (stat==X_OK){
        stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PLANNER_FLAGS,(XULONG)F_XPLANNER_FLAGS_UNDEF);
    }
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_CopyInfo (XPUSH_CONTENT_REF *content_ref,XPUSH_EVENT_DATA *event_data,
					   XCATHANDLE cat_handle,XPROGHANDLE prog_handle){
/*!<
  \Description: copy info from resolution to psc
  \Parameters:
      \- content_ref :
      \- event_data :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(PVOD_CopyInfo)
	XSTATUS stat=X_OK;

	stat=XPUSHDEF_CopyInfo  (content_ref,event_data,cat_handle, prog_handle);
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME,event_data->visibility_time.time);
	}
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME,event_data->project.win_exp_time.time);
	}
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PVOD_EXPIRATION_TIME,event_data->project.exp_time.time);
	}
	if (stat==X_OK){
		stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_TRAILER_DURATION,event_data->project.trailer_duration);
	}

	XDEBUG_HIGH_REPORT_3(0u, "%d:trailer duration:%d,0x%x\n",prog_handle,event_data->project.trailer_duration,stat);
	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_HandleExistUcrid (_in_ XRESOLVE_INFO *info,
											 _in_ XPUSH_CONTENT_REF *content_ref,
											 _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                             _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XBOOL *pTo_continue){
/*!<
  \Description:
  \Parameters:
      \- info :
      \- content_ref :
      \- signup_list_handle :
      \- cat_handle :
      \- pTo_continue :
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(PVOD_HandleExistUcrid)

	XSTATUS stat=X_OK;
	XPUSH_EVENT_DATA event_data;			/*resolution data*/
	XPROGHANDLE prog_handle;				/*program handle*/
	XPUSH_UCRID ucrid;						/*program ucrid*/
	XUCHAR ca_flags = 0;
    XBOOL is_viewed = XFALSE;
    XBOOL is_ca_viewed = XFALSE;
    XTIME exp_time = {0,0};
	XULONG num=0;
	XLONG i=0;
    XBOOL is_exist=XFALSE;
	XTIME update_vis_time = {0,0};

	/*if info contain no locators,
	find ucrid in psc.
	if exist, update info*/
	*pTo_continue=XTRUE;

	if (info->result.loc_info_size==0){
		XDEBUG_LOW_REPORT_1(0u, "no locators for ucrid:%d\n",content_ref->ucrid);

		stat=XPUSHBOOKER_CreateEventInfo (info,0,&event_data);
		if (stat==X_OK){
			stat=XCATALOG_GetNumItems (cat_handle,&num);
			if (stat==X_OK){
				i=(XLONG) num-1;
				XDEBUG_LOW_REPORT_1(0u, "loop from %d to 0\n",i);
			}
		}
		/*for all events, check if same ucrid-loop from end to begin*/
		if (stat==X_OK){
			for (i=(XLONG) (num-1);i>=0;i--){
				stat=XCATALOG_GetItem (cat_handle,&prog_handle,(XULONG) i);
				if (stat==X_OK){
					stat=XSIGNUP_GetCatalogUcrid (cat_handle,prog_handle,&ucrid);
				}
				/*if ucrid is same, update booking with data*/
				if ((stat==X_OK)&&(XPUSHUTIL_UcridIsEqual (content_ref->ucrid,ucrid)==XTRUE)){
					XDEBUG_LOW_REPORT_2(0u, "%d,ucrid:%d\n",prog_handle,ucrid);

                    /* Don't update trailer duration */
                    stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_TRAILER_DURATION,&(event_data.project.trailer_duration));

                    /* Check if ppv and viewd */
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_CA_FLAGS, (XULONG*) &ca_flags);
                    }
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_VIEWED, &is_viewed);
                    }
                    if (stat==X_OK){
                        stat=XCATALOG_GetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_CA_VIEWED, &is_ca_viewed);
                    }
                    if (stat==X_OK){
                        if (((ca_flags & (IPPV_FLAG | OPPV_FLAG))!=0) && (is_viewed || is_ca_viewed)){
                            /*if PPV event is viewed expiration time can't be changed */
                            XDEBUG_LOW_REPORT_1(0u, "Program[%d] is viewed PPV!\n",prog_handle);
                            stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, &(exp_time.time));
                            if (stat==X_OK){
                                event_data.project.exp_time.time=exp_time.time;
                                event_data.project.exp_time.milli=0;
                            }
                        }
                    }
					if (stat==X_OK){
						update_vis_time.time=event_data.visibility_time.time;
						update_vis_time.milli=event_data.visibility_time.milli;
						stat=PVOD_LC_CheckIfVisabilityUpdates (cat_handle,prog_handle,signup_list_handle,signup_handle,
							update_vis_time,
							&event_data.visibility_time);
					}
					if (stat==X_OK){
						stat=XPUSHBOOKER_CopyInfo (content_ref,&event_data,cat_handle,prog_handle);
					}
					if (stat==X_OK){
						stat=PVOD_LC_CheckVisibilityUpdate (cat_handle,prog_handle,signup_list_handle,signup_handle);
					}
                    is_exist=XTRUE;
					XDEBUG_LOW_REPORT_3(0u, "%d,ucrid:%d,0x%x\n",prog_handle,ucrid,stat);

				}
			}/*for*/
		}/*if stat*/
        if (is_exist==XTRUE){
            stat = PVOD_LC_Reset (XTRUE);
        }
		/*if there were no locators, nothing to book-no point to continue*/
		*pTo_continue=XFALSE;
	}/*if size is 0*/
	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS PVOD_HandleBookedLocator (_in_ XCATHANDLE cat_handle,
										  _in_ XPROGHANDLE prog_handle,
										  _out_ E_XSIGNUP_REJECTION_REASON *reject_reason){
/*!<
  \Description: handle special cases of booked locator
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/

	XSTATUS stat;
	stat=XPUSHDEF_HandleBookedLocator (cat_handle,prog_handle,reject_reason);
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_ShouldProgramDeleteByPolicy (_in_ XCATHANDLE cat_handle,
												 _in_ XPROGHANDLE prog_handle,
			                                     _in_ E_XSIGNUP_DELETION_ACTION del_action,
												 _out_ XBOOL *should_delete)
/*!<
  \Description: delete a cref based on signup policy
  \Parameters:
	\cat_handle-catalog_handle
	\prog_handle-program handle
	\should_delete-should program be deleted
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(PVOD_ShouldProgramDeleteByPolicy)

	XSTATUS stat=X_OK;									/*function status*/
	XULONG bits=0;
#ifdef XTVSER_CONFIG_PROJECT_SKYIT
    XTIME   current_time = {0,0};
	XTIME       planner_visibility_time = {0,0};
	int         time_comp_res;
#endif /*XTVSER_CONFIG_PROJECT_SKYIT*/


	*should_delete=XFALSE;
	/*if pvod policy-handle, else default to handle*/
	switch (del_action){
		case E_XSIGNUP_DELETION_ACTION_ALL_BUT_SAVED:
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_BITS,&bits);
			if (stat==X_OK){
				if (bits & F_XPUSH_CATALOG_BITS_SAVED){
					*should_delete=XFALSE;
                    stat = PVOD_LC_DisconnectProgram (cat_handle, prog_handle);
				}
				else {
					*should_delete=XTRUE;
				}
			}
			XDEBUG_LOW_REPORT_3(0u, "0x%x,del:%d,0x%x\n",bits,(*should_delete),stat);
		break;

#ifdef XTVSER_CONFIG_PROJECT_SKYIT
		case E_XSIGNUP_DELETION_ACTION_MAKE_EXPIRY:
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_XPUSH_BITS,&bits);
			if (stat == XSTATUS_OK){
				stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,
            		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, &(planner_visibility_time.time));
			}
			if (stat==X_OK){
					stat = TDATE_GetCurrent(&current_time);
			}
			if (stat == XSTATUS_OK){
		        time_comp_res = TDATE_Compare(current_time, planner_visibility_time);
		    }

			if (stat==X_OK){
				if (bits & F_XPUSH_CATALOG_BITS_SAVED){
					*should_delete=XFALSE;
					XDEBUG_LOW_REPORT_0(0u, "Saved Event\n");
				}
				else if(time_comp_res >= 0){
					*should_delete=XFALSE;

					XDEBUG_LOW_REPORT_0(0u, "Visibilty time of pVOD event is on\n");

					if (stat==X_OK){
						stat=XCATALOG_SetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME,current_time.time);
					}
					if(stat==X_OK){
						stat = XCATALOG_SetPropBool(cat_handle,prog_handle, E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, XTRUE);
					}
					if (stat == XSTATUS_OK){
	                    stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,
	                            E_XCATALOG_PROP_SIGNUP_HANDLE_ID, XSIGNUP_ILLEGAL_ID);
	                }
	                if (stat == XSTATUS_OK){
	                    stat = XCATALOG_SetPropNumber(cat_handle, prog_handle,
	                            E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, XSIGNUP_ILLEGAL_ROW);
	                }
				}
				else {
					*should_delete=XTRUE;
				}
			}
			XDEBUG_LOW_REPORT_3(0u, "0x%x,del:%d,0x%x\n",bits,(*should_delete),stat);
		break;
#endif /*XTVSER_CONFIG_PROJECT_SKYIT*/
		default:
			stat=XPUSHDEF_ShouldProgramDeleteByPolicy (cat_handle,prog_handle,del_action,should_delete);
		break;
	}/*switch del action*/
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_IsProgramPartialByTimeDuration (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle,
													  _in_ XBOOL is_past,
													  _in_out_ XBOOL *pIs_partial){

	XDEBUG_DEFINE_FUNC(PVOD_IsProgramPartialByTimeDuration)


	XSTATUS stat=X_OK;
	XTIME  time        = {0,0};
	XTIME  record_time = {0,0};
	XULONG duration;
	XULONG real_duration;			/*program real duration*/
#ifdef TYPE_TO_STRING_ON
	XUCHAR time_str [TIME_STR_SIZE];
	XUCHAR record_time_str [TIME_STR_SIZE];
#endif /*TYPE_TO_STRING_ON*/


/*check of time and duration*/
	if (stat==X_OK){
		time.milli=0;
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(time.time));
	}
	if (stat==X_OK){
		record_time.milli=0;
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_TIME,&(record_time.time));
		}
	/*compare times*/
	if (stat==X_OK){
		/*check time-at start and end*/
			if (TDATE_Diff (record_time,time)>XSIGNUP_CONTENT_TOLERANCE_LENGTH) {
			*pIs_partial=XTRUE;
				XDEBUG_LOW_REPORT_1(0u, "partial due time:%d\n",prog_handle);
#ifdef TYPE_TO_STRING_ON
			if (stat==X_OK){
				stat=TYPE2STR_Xtime (time,time_str);
			}
			if (stat==X_OK){
				stat=TYPE2STR_Xtime (record_time,record_time_str);
			}
			XDEBUG_LOW_REPORT_2(0u, "approx=%s,real=%s\n",time_str,record_time_str);
#endif /*TYPE_TO_STRING_ON*/
		}
	}
	/*duration check-only if not partial yet, and if end*/
	if ((stat==X_OK)&&(is_past==XTRUE)&&((*pIs_partial)==XFALSE)){
		if (stat==X_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION,&duration);
		}
		if (stat==X_OK){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,&real_duration);
		}
		/*check duration-at end only*/
		if ((stat==X_OK)&& (duration> (real_duration + XSIGNUP_CONTENT_TOLERANCE_LENGTH))) {
			*pIs_partial=XTRUE;
				XDEBUG_LOW_REPORT_1(0u, "partial due duration:%d\n",prog_handle);
			}
		}/*stat*/
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_IsProgramPartialByPPVInfo (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle,
													  _in_out_ XBOOL *pIs_partial){

	XDEBUG_DEFINE_FUNC(PVOD_IsProgramPartialByPPVInfo)
	XSTATUS stat=X_OK;
	XBOOL is_valid=XTRUE;			/*is fecm valid*/
	XBOOL is_init=XTRUE;			/*is properties initilized*/

	stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_PURCHASE_PACKET_VALID,&is_valid);
	if ((stat==X_OK)&&(is_valid==XFALSE)){
		*pIs_partial=XTRUE;
		XDEBUG_LOW_REPORT_1(0u, "partial-no FECM %d\n",prog_handle);
	}
	if (stat==X_OK){
		stat=XCATALOG_IsPropInitialized (cat_handle,prog_handle,E_XCATALOG_PROP_SPECIAL_MSG,&is_init);
	}
	if ((stat==X_OK)&&(is_init==XFALSE)){
		*pIs_partial=XTRUE;
		XDEBUG_LOW_REPORT_1(0u, "partial-no Marketing %d\n",prog_handle);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_ProgStatus (_in_ XCATHANDLE cat_handle,
								_in_ XPROGHANDLE prog_handle,
								 _out_ XBOOL *is_current,
								 _out_ XBOOL *is_past){
/*!<
  \Description:
  \Parameters:
      \- cat_handle :
      \- prog_handle :
      \- is_current :
      \- is_past :
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(PVOD_ProgStatus)

	XSTATUS stat=X_OK;
	XEVENT_STATUS event_status;

	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	}
	if (stat==X_OK){
		switch (event_status){
			case E_XEVENT_STAT_RECORDING:
			case E_XEVENT_STAT_PARTIAL_RECORDING:
				*is_current=XTRUE;
			break;
			case E_XEVENT_STAT_RECORDED:
			case E_XEVENT_STAT_PARTIAL_RECORDED:
				*is_past=XTRUE;
			break;
			default:
				*is_current=XFALSE;
				*is_past=XFALSE;
			break;
		}
	}
	XDEBUG_HIGH_REPORT_3(0u, "%d,cur=%d,past=%d\n",prog_handle,(*is_current),(*is_past));
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XBOOL PVOD_IsProgramPartial (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
													  _in_ XSIGNUP_HANDLE signup_handle,
													  _in_ XCATHANDLE cat_handle,
													  _in_ XPROGHANDLE prog_handle){
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(PVOD_IsProgramPartial)

	XSTATUS stat=X_OK;
	XBOOL is_partial=XFALSE;
	XBOOL is_sched_info=XFALSE;		/*is event info avialable*/
	XBOOL is_init=XTRUE;			/*is properties initilized*/
	XBOOL is_ppv=XFALSE;			/*is program ppv*/
	XUCHAR ca_flags = 0;
	XBOOL is_current=XFALSE;
	XBOOL is_past=XFALSE;
#ifdef XPUSH_CONFIG_DEBUG_ON
	XPROGRAM_ID prog_id;
#endif
#ifdef XPUSH_CONFIG_PATCH_4_SKEVT_CORUPPTION
	XUCHAR name [MW_MAX_EVENT_NAME+1];	/*event name*/
	XDURATION duration_real;
#endif /*TYPE_TO_STRING_ON*/
	is_partial=XPUSHDEF_IsProgramPartial (signup_list_handle,signup_handle,cat_handle,prog_handle);
	/*check state of event*/
	if ((stat==X_OK)&&(is_partial==XFALSE)){
		stat=PVOD_ProgStatus (cat_handle,prog_handle,&is_current,&is_past);
	}
	/*check of time and duration*/
	if ((stat==X_OK)&&(is_partial==XFALSE)&&((is_current==XTRUE)||(is_past==XTRUE))){
		stat=PVOD_IsProgramPartialByTimeDuration (signup_list_handle,signup_handle,cat_handle,prog_handle,is_past,&is_partial);
	}/*time checks*/

	/*if no schedule info-check at end only*/
	if ((stat==X_OK)&&(is_partial==XFALSE)&&(is_past==XTRUE)){
		if (stat==X_OK){
			stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,&is_sched_info);
		}
		if ((stat==X_OK)&& (is_sched_info==XFALSE)){
			is_partial=XTRUE;
			XDEBUG_LOW_REPORT_1(0u, "partial-no sched info %d\n",prog_handle);
		}
	}/*schedule info test*/
	/*if ppv, check fecm and marketing message-check at end only*/
	if ((stat==X_OK)&&(is_partial==XFALSE)&&(is_past==XTRUE)){
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_CA_FLAGS,(XULONG *)&ca_flags);
			/*set is_ppv to true, and if ca flags bits are off , set it to false*/
			if (stat==X_OK){
				is_ppv=XTRUE;

				if ((ca_flags & (IPPV_FLAG | OPPV_FLAG))==0){
					is_ppv=XFALSE;
				}
				XDEBUG_LOW_REPORT_2(0u, "ppv:%d,0x%x\n",is_ppv,ca_flags);
			}
			if ((stat==X_OK)&& (is_ppv ==XTRUE)){
				stat=PVOD_IsProgramPartialByPPVInfo (signup_list_handle,signup_handle,cat_handle,prog_handle,&is_partial);
			}/*is ppv*/
	}/*ppv tests*/

	/*check synopsis-at end only*/
	if ((stat==X_OK)&&(is_partial==XFALSE)&&(is_past==XTRUE)){
		stat=XCATALOG_IsPropInitialized (cat_handle,prog_handle,E_XCATALOG_PROP_EXT_EVENT_DESCR,&is_init);
		if ((stat==X_OK)&&(is_init==XFALSE)){
			is_partial=XTRUE;
			XDEBUG_LOW_REPORT_1(0u, "partial-no synopsis %d\n",prog_handle);
		}/*synopsis not initilized*/
	}/*synopsis test*/
#ifdef XPUSH_CONFIG_PATCH_4_SKEVT_CORUPPTION
	/*MF@NDS 16/11/2006 check if other values seems to be corrupted*/
	if ((stat==X_OK)&&(is_partial==XFALSE)&&(is_past==XTRUE)){
		stat=XCATALOG_IsPropInitialized (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_NAME,&is_init);
		if ((stat==X_OK)&&(is_init==XFALSE)){
			is_partial=XTRUE;
			XDEBUG_LOW_REPORT_1(0u, "partial-name not initlized %d\n",prog_handle);
		}/*name not initlized*/
		else if (stat==X_OK){
			stat=XCATALOG_GetPropString (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_NAME,name);
			if (stat==X_OK){
				if (strcmp ((const char*)name,"")==0){
					is_partial=XTRUE;
					XDEBUG_LOW_REPORT_1(0u, "partial-empty name %d\n",prog_handle);
				}
			}
		}/*empty name*/
	}
	/*MF@NDS 16/11/2006 check if other values seems to be corrupted-end*/
	/*MF@NDS 16/11/2006 check if duration seems to be corrupted*/
	if ((stat==X_OK)&&(is_partial==XFALSE)&&(is_past==XTRUE)){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_DURATION_REAL,(XULONG *)&duration_real);
		//XDEBUG_LOW_REPORT_2(0u, "real duration for %d is %d\n",prog_handle,duration_real);
		if ((stat==X_OK)&&(duration_real> PVOD_MAX_DURATION )){
			is_partial=XTRUE;
			XDEBUG_LOW_REPORT_2(0u, "partial-real duration is too long %d:%d\n",prog_handle,duration_real);
		}/*duration too long*/
	}
	/*MF@NDS 16/11/2006 check if duration seems to be corrupted-end*/
#endif /*XPUSH_CONFIG_PATCH_4_SKEVT_CORUPPTION*/

#ifdef XPUSH_CONFIG_DEBUG_ON
	if (stat==X_OK){
		stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&prog_id);
	}
	XDEBUG_LOW_REPORT_4(0u, "%d,%d,is:%d,0x%x\n",prog_id,prog_handle,is_partial,stat);
#endif/*XPUSH_CONFIG_DEBUG_ON*/

	return is_partial;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_BookingFinished (void)
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XSTATUS stat=X_OK;

    stat=XPUSHDEF_BookingFinished();

    if (stat==X_OK){
        stat=PVOD_LC_Reset (XTRUE);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_HandleSuccessEndOfRecording ( _in_ XCATHANDLE cat_handle,
                                            _in_ XPROGHANDLE prog_handle,
                                            _in_ XSIGNUP_LIST_HANDLE signup_list_handle,
                                            _in_ XSIGNUP_HANDLE signup_handle)
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XSTATUS stat=X_OK;

    stat=XPUSHDEF_HandleSuccessEndOfRecording (cat_handle, prog_handle, signup_list_handle, signup_handle);

    if (stat==X_OK){
        stat=PVOD_LC_ProcessEndOfRecording (cat_handle, prog_handle, signup_list_handle, signup_handle);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_SchemaChange (_in_ XULONG new_version,_in_ XULONG old_version)
/*!<
\Description:
\Parameters:
\- version :
\Returns:
\*---------------------------------------------------------------------------*/
{
	XSTATUS stat = X_OK;
	stat=XPUSHDEF_SchemaChange (new_version,old_version);
	return stat;
}/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL PVOD_IsMsg (_in_ XMSG *msg)
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XBOOL is_pvod_msg=XFALSE;

    is_pvod_msg=XPUSHDEF_IsMsg (msg);

    is_pvod_msg=PVOD_LC_IsMsg (msg);

    return is_pvod_msg;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVOD_HandleMsg (_in_ XMSG *msg)
/*!<
  \Description:
  \Parameters:
      \- signup_list_handle :
      \- signup_handle :
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XSTATUS stat=X_OK;

    stat=XPUSHDEF_HandleMsg (msg);

    if (stat==X_OK){
        stat=PVOD_LC_HandleMsg (msg);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
void PVOD_b64_decode (const char * src, int srclength,  char * target,int *counter)
{
    unsigned char input[4];
    unsigned char output[3];
    unsigned int i;
    char * iter;
	iter= (char *)src;   /* [SY@NDS, 30/06/05] Warnings removal */
	*counter=0;

    while (3 < srclength)
    {
        input[0] = (strchr(Base64, (int)(*iter++))-Base64);
        input[1] = (strchr(Base64, (int)(*iter++))-Base64);
        input[2] = (strchr(Base64, (int)(*iter++))-Base64);
        input[3] = (strchr(Base64, (int)(*iter++))-Base64);
        srclength -= 4;

        output[0] = (input[0] << 2) + (input[1] >> 4);;
        output[1] = (input[1] << 4) + (input[2] >> 2);
        output[2] = (input[2] << 6) + (input[3]);

        target [(*counter)++]= (char)output[0];
        target [(*counter)++]= (char)output[1];
        target [(*counter)++]= (char)output[2];
    }

    // Check extra bits, < 24 bits left
    if (0 != srclength)
    {
        input[0] = input[1] = input[2] = input[3] = '\0';
        for (i=0; (int)i < srclength; i++)
        {
            input[i] = (strchr(Base64, (int)(*iter++))-Base64);
        }

        output[0] = (input[0] << 2) + (input[1] >> 4);;
        output[1] = (input[1] << 4) + (input[2] >> 2);
        output[2] = (input[2] << 6) + (input[3]);

        target [(*counter)++]= output[0];
        if (srclength == 3)
        {
            target [(*counter)++]= output[1];
        }
    }
}

/*----------------------------------------
convert a decode result of b64 to short
------------------------------------*/
void PVOD_memcpy_to_short (unsigned short * target,unsigned char * src)
{
	//int i;
	//int len=2;
	unsigned short target2;
	*target=0;
	/*first byte=src[0] *8 + second byte src [1]*/
	target2=((src [0] * 0x100) + (src[1]));
	*target=target2;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSH_PROJECT_Init (void){
/*!<
  \Description: init project
  \Parameters:
      \- void :
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSH_PROJECT_Init)

	XSTATUS stat=X_OK;

	XDEBUG_LOW_REPORT_0(0u, "PROJECT is PVOD for sky plus\n");

	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		stat=XCATALOG_Open (&pvod_cat_handle,(XUCHAR *)"PROJ");
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetBestEventFunc (PVOD_BestEvent);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetResolveFilterFunc (XPUSHDEF_ResolveFilter);
	}
	if (stat==X_OK){
		stat=XSIGNUP_SetReadyFunc (PVOD_Ready);
	}
	pvod_table.ready_func=PVOD_Ready;
    pvod_table.internal_ready_func=PVOD_InternalReady;
	pvod_table.best_func=PVOD_BestEvent;
	pvod_table.resolve_filter_func=XNULL;
	pvod_table.get_filter_func=XNULL;
	pvod_table.get_sort_func=XNULL;
	pvod_table.def_props_func =PVOD_DefProps;
	pvod_table.copy_props_func =PVOD_CopyProps;
	pvod_table.create_event_info_func=PVOD_CreateEventInfo;
	pvod_table.set_def_info_func =PVOD_SetDefInfo;
	pvod_table.copy_info_func =PVOD_CopyInfo;
	pvod_table.handle_exist_ucrid_func =PVOD_HandleExistUcrid;
	pvod_table.handle_booked_locator_func=PVOD_HandleBookedLocator;
	pvod_table.handle_new_locator_func=XNULL;
	pvod_table.should_program_delete_func=PVOD_ShouldProgramDeleteByPolicy;
	pvod_table.is_program_partial_func=PVOD_IsProgramPartial;
    pvod_table.booking_finished_func=PVOD_BookingFinished;
    pvod_table.handle_start_of_recording_func=XNULL;
	pvod_table.handle_end_of_recording_func=XNULL;
	pvod_table.handle_success_end_of_recording_func=PVOD_HandleSuccessEndOfRecording;
	pvod_table.schema_change_func=PVOD_SchemaChange;
    pvod_table.is_xpush_msg_func=PVOD_IsMsg;
    pvod_table.handle_xpush_msg_func=PVOD_HandleMsg;
    pvod_table.handle_disk_conflict_func=XNULL;

	if (stat==X_OK){
		stat=XPUSHDEF_SetProjectFunctions (&pvod_table);
	}

	return stat;
}

#ifdef XPUSH_CONFIG_PVOD_TESTING_FUNCS

static XBOOL app_first=XTRUE;
static XSIGNUP_LIST_HANDLE app_list_handle;

/*===========================================*/
XSTATUS PVOD_Add (int id, int prog_id){
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle;
	XPUSH_XSIGNUP_INFO info;
	XPROGHANDLE prog_handle;

	if (app_first==XTRUE){
	    XSIGNUP_Open (&app_list_handle,(XSTRING)"APP");
		app_first=XFALSE;
	}

	sprintf ((char *)info.crid.buf,"%x",id);
    info.priority = XPUSH_MIN_PRIORITY;

	stat=XSIGNUP_RegisterPVOD (app_list_handle,&info,&signup_handle);

	if (prog_id !=XPROGRAM_ID_ILLEGAL){
		stat=XCATALOG_FindById (pvod_cat_handle,&prog_handle,prog_id);
		if (stat==X_OK){
	//		stat=XCATALOG_SetPropBool (pvod_cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,XFALSE);
	//		stat=XCATALOG_SetPropBool (pvod_cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_LINK,XFALSE);
		}
	}
	return stat;
}

XSTATUS PVOD_Delete (int id){
	XSTATUS stat=X_OK;
	XSIGNUP_HANDLE signup_handle;
	XPUSH_XSIGNUP_INFO info;
	//XPROGHANDLE prog_handle;

	if (app_first==XTRUE){
	    XSIGNUP_Open (&app_list_handle,(XSTRING)"APP");
		app_first=XFALSE;
	}
	sprintf ((char *)info.crid.buf,"%x",id);

	stat=XSIGNUP_FindByCrid (app_list_handle,&signup_handle,&(info.crid));
	if (stat==X_OK){
		stat=XSIGNUP_UnRegisterPVOD (app_list_handle,signup_handle);
	}
	return stat;
}
#endif /*XPUSH_CONFIG_PVOD_TESTING_FUNCS*/

#endif /*XPUSH_CONFIG_PVOD*/

