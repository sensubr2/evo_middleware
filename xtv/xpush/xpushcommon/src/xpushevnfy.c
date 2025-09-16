/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:
This is the event notification layer
  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xpushcommon_common.h"

#if defined (XTVSER_FEATURE_BDL) ||( XTVSER_FEATURE_XADS)
#include "xinfo.h"
#include "ctlg.h"
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE(__FILE__, XPSH)

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/


/*****************************************************************************\
  \Extern Functions
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHEVNFY_HandlePvrMsg (XMSG *msg,
									XSIGNUP_LIST_HANDLE signup_list_handle,
									XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle);
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHEVNFY_pvrMsgInternal (XSIGNUP_LIST_HANDLE signup_list_handle,XMSG *msg);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHEVNFY_GetPvrMsgProgramId (XMSG *msg,XPROGRAM_ID *prog_id);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_PvrNotify (XULONG client_id,XCLIENT_notifyParams *params)
/*!<
  \Description: get pvr notifications, and convert them to messages.
		   	  If any work is to be done in the PSC context, it is important to
			  verify that the catalog in not locked. This is as the order of locks
			  is signup first and then the catalog. This can be a problem if the
			  signup database shall be locked in this context.
  \Parameters:
	\params-the notification parameters
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_PvrNotify)
	XSTATUS stat=X_OK;							/*function status*/
	XSTATUS signup_lock_stat = X_ERROR;
	XSIGNUP_OBJ* this;							/*this object*/
	XBOOL is_used=XTRUE;						/*is used-is message used*/
	XMSG msg;									/*msg to be sent to taks*/
	XPROGHANDLE prog_handle;					/*program handle*/
	XSIGNUP_HANDLE signup_handle;				/*program signup*/

	XBOOL is_rb = XFALSE;
#ifdef XPUSH_CONFIG_SUPPORT_HISTORY
	XULONG history_state;						/*history state of program*/
#endif
	XCATHANDLE cat_handle;						/*catalog handle to use*/

	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (this->xsignup_ready==XFALSE){
		XDEBUG_LOW_REPORT_0(0u, "xsignup not ready yet\n");
		stat=X_ERROR;
	}

	if ((stat==X_OK)&&(client_id==this->pvr_client_id))
	{
		msg.XCLASS= XSIGNUP_NOTIFY_CLASS;
		msg.XTYPE= (XUSHORT) params->reason;

		XDEBUG_HIGH_REPORT_2(0u, "%d,%d\n",params->identifier,params->result.unsigned_val);
		XDEBUG_HIGH_REPORT_3(0u, "reason:%d,[%d,%d]\n",
			params->reason,params->result.unsigned_short_val[0],params->result.unsigned_short_val[1]);

		/*lock signup database*/
		/* we need to lock the database when calling XSIGNUP_RefreshUcrid.
		 * we do it in the following cases:
		 * 1)E_XCATALOG_NOTIFY_PROGRAM_DELETED
		 * 2)E_XCATALOG_PROP_HISTORY_STATE property update
		 * */
		if ((params->reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED)||
			(params->reason == E_XCATALOG_NOTIFY_PROGRAM_UPDATED))
		{
			if (stat == X_OK)
			{
				signup_lock_stat = XSIGNUP_ReadLock (this->cridres_signup_handle);
			}
			if ((signup_lock_stat != X_OK) && (stat == X_OK))
			{
				stat = signup_lock_stat;
			}
		}

		if (stat == X_OK)
		{
			switch (params->reason)
			{

		case E_XCONFLICT_NOTIFY_OCCURRED:
#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM

			if (params->result.unsigned_short_val[0] ==E_XCONFLICT_TYPE_DISK_IMMEDIATE){
				msg.PVR_MSG_PROGRAM_ID=params->identifier;
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
				MIL_LOG_2(stat,XPUSH_PVR_NOTIFICATION__PROG_ID_d_REASON_s,
								 msg.PVR_MSG_PROGRAM_ID,"Disk Conflict");
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
			}
			else {
				is_used=XFALSE;
			}
#else
			is_used=XFALSE;
#endif /*XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM*/
		break;

		/*Workaround: listen to end playback notifications as the catalog does not handle
		 *cases where the client deletes an event durting playback and as a result the event
		 *will get deleted only when playback ends. The signup manager can delete such events
		 *only due to MAX_CONTENT*/
		case E_XPVR_NOTIFY_STOP_PLAY:
			msg.PVR_MSG_PROGRAM_ID=params->identifier;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
			msg.PVR_MSG_PROGRAM_ID=params->identifier;
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
			MIL_LOG_2(stat,XPUSH_PVR_NOTIFICATION__PROG_ID_d_REASON_s,
			 			   msg.PVR_MSG_PROGRAM_ID,"Record Start");
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
			msg.PVR_MSG_PROGRAM_ID=params->identifier;
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
			MIL_LOG_2(stat,XPUSH_PVR_NOTIFICATION__PROG_ID_d_REASON_s,
			 			   msg.PVR_MSG_PROGRAM_ID,"Record Stop");
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
			msg.PVR_MSG_PROGRAM_ID=params->identifier;
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
			MIL_LOG_2(stat,XPUSH_PVR_NOTIFICATION__PROG_ID_d_REASON_s,
			 			   msg.PVR_MSG_PROGRAM_ID,"Record Failed");
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
			MIL_LOG_2(stat,XPUSH_PVR_NOTIFICATION__PROG_ID_d_REASON_s,
			 			   params->identifier,"Program Deleted");
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
			/*
			* There is no problem calling XSIGNUP_RefreshUcrid in the context of the PSC
			* as when this message is sent, the Catalog is not locked. This is important
			* as the locks order is first signup and then the catalog.
			* In addition, in the the PROGRAM_DELETE notification we call
			* XSIGNUP_RefreshUcrid in the PSC context, as the entry might will not
			* exist in the catalog any more if handled in our context...
			*/
			if (params->result.unsigned_val==XFALSE)
			{
				cat_handle=this->pvr_cat_all_handle;
					stat=XCATALOG_FindById (cat_handle,&prog_handle,params->identifier);
				if (stat==X_OK){
					stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,
														prog_handle,
														&signup_handle);
				}

				if (stat==X_OK){
					stat=XPUSHEVNFY_RefreshUcrid (this->cridres_signup_handle,
												 signup_handle,
												 cat_handle,
												 prog_handle);
				}
				XDEBUG_LOW_REPORT_4(0u, "Deleted:%d,signup[%d,%d]0x%x\n",
								params->identifier,signup_handle.id,
								signup_handle.row,stat);

				/* detach event from its signup upon deletion */
				if (stat==X_OK){
					signup_handle.id  = XSIGNUP_ILLEGAL_ID;
					signup_handle.row = XSIGNUP_ILLEGAL_ROW;
					stat = XSIGNUP_SetCatalogSignupHandle (cat_handle,
														prog_handle,
														signup_handle);
				}

				if (stat==E_XSIGNUP_INVALID_HANDLE){
					XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
					stat=X_OK;
				}
				if (stat==XCATALOG_WARN_DIDNT_FIND_BY_ID){
					XDEBUG_HIGH_REPORT_1(0u, "Transcode item:%d\n",params->identifier);
					stat=X_OK;
				}
				is_used=XFALSE;
			}
			else {
				is_used=XFALSE;
			}
		break;
		/*incase event was changed to be cancelled*/
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
#ifdef XPUSH_CONFIG_MILESTONE_DEBUG
			MIL_LOG_2(stat,XPUSH_PVR_NOTIFICATION__PROG_ID_d_REASON_s,
			 			   params->identifier,"Program Updated");
#endif /*XPUSH_CONFIG_MILESTONE_DEBUG*/
			if (params->result.unsigned_val ==E_XCATALOG_PROP_CANCELLED){
				msg.PVR_MSG_PROGRAM_ID=params->identifier;
				msg.PVR_MSG_REASON =params->result.unsigned_val;
					XDEBUG_LOW_REPORT_2(0u, "Cancelled:%d,0x%x\n",	params->identifier,stat);


				} /*E_XCATALOG_PROP_CANCELLED update*/
				/* Waiver 154: reset the event's signup handle. Client id is set to
				* 'default' by the Catalog. */
				else if (params->result.unsigned_val == E_XCATALOG_PROP_CLIENT_BOOKING_DELETED)
				{
					cat_handle=this->pvr_cat_all_handle;

					stat=XCATALOG_FindById (cat_handle,
											&prog_handle,
											params->identifier);


					/*ULive00403063 = we didn't recognize whether we have an XPUSH event deleted or just cut&save*/
				    if (stat == X_OK)
				    {
				        stat = XCATALOG_GetPropBool (cat_handle,
													prog_handle,
													E_XCATALOG_PROP_CLIENT_BOOKING_DELETED,
													&is_rb);
				    }
					if ((stat == X_OK) && (is_rb == XTRUE))
					{
						signup_handle.id  = XSIGNUP_ILLEGAL_ID;
						signup_handle.row = XSIGNUP_ILLEGAL_ROW;
						stat = XSIGNUP_SetCatalogSignupHandle (cat_handle,
															prog_handle,
															signup_handle);

						XDEBUG_LOW_REPORT_4(0u, "Save from RB (detaching from signup): %d,signup[%d,%d]0x%x\n",
							params->identifier,signup_handle.id,signup_handle.row,stat);

					}
					is_used=XFALSE;
				} /*E_XCATALOG_PROP_SAVE_FROM_RB update*/
#ifdef XPUSH_CONFIG_SUPPORT_HISTORY

				else if (params->result.unsigned_val ==E_XCATALOG_PROP_HISTORY_STATE){
					cat_handle=this->pvr_cat_all_handle;

					stat=XCATALOG_FindById (cat_handle,
											&prog_handle,
											params->identifier);
				if (stat==X_OK){
						stat=XCATALOG_GetPropNumber (cat_handle,
													prog_handle,
													E_XCATALOG_PROP_HISTORY_STATE,
													&history_state);
				}
				if ((stat==X_OK)&&(history_state ==E_XHISTORY_STATE_SAVING)){
					if (stat==X_OK){
							stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,
																prog_handle,
																&signup_handle);
					}
					if (stat==X_OK){
						stat=XSIGNUP_DB_CheckHandle (signup_handle);
					}
					if (stat==X_OK){
							stat=XPUSHEVNFY_RefreshUcrid (this->cridres_signup_handle,
														signup_handle,
														cat_handle,
														prog_handle);
					}
					XDEBUG_LOW_REPORT_4(0u, "History Saving:%d,signup[%d,%d]0x%x\n",params->identifier,signup_handle.id,signup_handle.row,stat);

					if (stat==E_XSIGNUP_INVALID_HANDLE){
						XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
						stat=X_OK;
					}
				}
				is_used=XFALSE;
				} /*E_XCATALOG_PROP_HISTORY_STATE update*/
#endif /*XPUSH_CONFIG_SUPPORT_HISTORY*/
			else {
				is_used=XFALSE;
			}
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
			/*msg.DELETE_MSG_PROGRAM_ID=params->identifier;
			msg.DELETE_MSG_STATUS=params->result.unsigned_val; */
			is_used=XFALSE;
		break;
		default:
			is_used=XFALSE;
		break;
			}/*switch */
		}/* (client_id==this->pvr_client_id) */

		/* unlock signup database*/
		if ((params->reason == E_XCATALOG_NOTIFY_PROGRAM_DELETED)||
			(params->reason == E_XCATALOG_NOTIFY_PROGRAM_UPDATED))
		{
			if (signup_lock_stat == X_OK)
			{
				signup_lock_stat = XSIGNUP_ReadUnlock (this->cridres_signup_handle);
			}
			if ((signup_lock_stat != X_OK) && (stat == X_OK))
			{
				stat = signup_lock_stat;
		}
	}
	} /* (stat == X_OK)*/


	if ((stat==X_OK)&&(is_used==XTRUE))
	{
		
		if (this->xsignup_ready == XTRUE) {
			XDEBUG_LOW_REPORT_2(0u, "USE:%d,%d\n",params->identifier,params->result.unsigned_val);
			stat=XPUSHSEQ_Notify (&msg);

		}
		else {
			XDEBUG_LOW_REPORT_2(0u, "USE:%d,%d. Notification was not sent as XSIGNUP is NOT ready... \n",params->identifier,params->result.unsigned_val);
		}
	}
	return stat;
}
/*---------------------------------
is seq msg
--------------------------------*/
PKGFUNC XBOOL XPUSHEVNFY_IsPvrMsg (XMSG *msg){
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_IsPvrMsg)
	XBOOL is_msg=XFALSE;
	XSTATUS stat=X_OK;

	if (stat==X_OK){
		if ((msg->XCLASS==XSIGNUP_NOTIFY_CLASS)&&
			(msg->XTYPE>=E_XNOTIFY_TYPE_EXTERNAL_FIRST)&&
			(msg->XTYPE<=E_XNOTIFY_TYPE_EXTERNAL_LAST)){
				is_msg=XTRUE;
		}
	}
	return is_msg;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_PvrMsg (XMSG *msg)
/*!<
  \Description: handle pvr messages
  \Parameters:
      \- msg : the pvr message
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_pvrMsg)
	XSIGNUP_OBJ *this;
	XSTATUS stat=X_OK;

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();

	if (stat==X_OK){
		stat=XPUSHEVNFY_pvrMsgInternal (this->internal_signup_handle,msg);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHEVNFY_pvrMsgInternal (XSIGNUP_LIST_HANDLE signup_list_handle,XMSG *msg)
/*!<
  \Description: handle pvr messages-with db according to context
  \Parameters:
      \- msg : the pvr message
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_pvrMsgInternal)

	XSTATUS stat=X_OK;
	/*XSTATUS handle_stat=X_ERROR;*/
	XSTATUS cat_lock_stat=X_ERROR;
	XSTATUS xsignup_lock_stat=X_ERROR;
	XSIGNUP_OBJ *this;
	XCATHANDLE cat_handle;
	XPROGHANDLE prog_handle;
	XPROGRAM_ID prog_id;
	/*XBOOL is_msg_relevant=XFALSE;*/

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();
	//cat_handle=this->pvr_cat_handle;
	cat_handle=this->pvr_xpush_client_handle;

	if (stat==X_OK){
		stat=XPUSHEVNFY_GetPvrMsgProgramId (msg,&prog_id);
	}
	if (stat==X_OK){
		/*lock signup db*/
		if (stat==X_OK){
			xsignup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
		}
		if ((xsignup_lock_stat!=X_OK)&&(stat==X_OK)){
			stat=xsignup_lock_stat;
		}
		/*lock psc*/
		if (stat==X_OK){
			cat_lock_stat=XCATALOG_Lock (cat_handle);
		}
		if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=cat_lock_stat;
		}
		/*if deleted , find by id might fail-still needs toi handle it here*/
		if (stat==X_OK){
			if (msg->type==E_XCATALOG_NOTIFY_PROGRAM_DELETED){
				stat=XPUSHEVNFY_HandleDeleted (msg,this->internal_signup_handle,this->pvr_cat_handle);
			}
			else {
				stat=XCATALOG_FindById (cat_handle,&prog_handle,prog_id);
				if (stat==X_OK){
					stat=XPUSHEVNFY_HandlePvrMsg (msg,signup_list_handle,cat_handle,prog_handle);
				}/*if found*/
			}/*else*/
		}/*if stat*/
		/*unlock psc*/
		if (cat_lock_stat==X_OK){
			cat_lock_stat=XCATALOG_Unlock (cat_handle);
		}
		if ((cat_lock_stat !=X_OK)&&(stat==X_OK)){
			stat=cat_lock_stat;
		}
		/*unlock crid db*/
		if (xsignup_lock_stat==X_OK){
			xsignup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
		}
		if ((xsignup_lock_stat!=X_OK)&&(stat==X_OK)){
			stat=xsignup_lock_stat;
		}
		/*program wasn't found- not real error,
		as it may relate to non personalization programs*/
		if (stat== XCATALOG_WARN_DIDNT_FIND_BY_ID){
			XDEBUG_HIGH_REPORT_1(0u, "prog %d wasn't found\n",prog_id);
			stat=X_OK;
		}
	}/*if program found*/
	/*if not init message*/
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHEVNFY_GetPvrMsgProgramId (XMSG *msg,XPROGRAM_ID *prog_id)
/*!<
  \Description: get pvr program identifier from message
  \Parameters:
      \- msg : the pvr message
	  \- prog id : the pvr program identifier
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_GetPvrMsgProgramId)
	XSTATUS stat=X_OK;

	*prog_id=XPROGRAM_ID_ILLEGAL;
	switch (msg->XTYPE){

		case E_XCONFLICT_NOTIFY_OCCURRED:
				*prog_id=msg->PVR_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
				*prog_id=msg->PVR_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
				*prog_id=msg->PVR_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL :
				*prog_id=msg->PVR_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;
		/*case E_XCATALOG_NOTIFY_PROGRAM_PROPERTY_VIEWED:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;
		*/
		case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
			*prog_id=msg->DELETE_MSG_PROGRAM_ID;
		break;

		default:
			break;
	}
	return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XPUSHEVNFY_HandlePvrMsg (XMSG *msg,
									XSIGNUP_LIST_HANDLE signup_list_handle,
									XCATHANDLE cat_handle,
									XPROGHANDLE prog_handle)
/*!<
  \Description: handle pvr messages
  \Parameters:
      \- msg : the pvr message

	  \- signup_list_handle-handle to signup DB
	  \- cat_handle-catalog handle
	  \- prog_handle_handle-catalog handle
  \Returns: XSTATUS_OK if ok, other if error

\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_handlePvrMsg)
	XSIGNUP_OBJ* this;
	XSTATUS stat=X_OK;

	this=XSIGNUP_GetThis ();
	stat=XSIGNUP_GetFatalError ();

	if (stat==X_OK){
		switch (msg->XTYPE){
#ifndef XTVSER_CONFIG_SYSTEM_TYPE_PVOD_RCM
		case E_XCONFLICT_NOTIFY_OCCURRED:
			stat=this->table.handle_disk_conflict_func (msg,this->internal_signup_handle,cat_handle,prog_handle);
		break;
#endif

		case E_XPVR_NOTIFY_STOP_PLAY:
			stat=XPUSHEVNFY_HandlePlayback (msg,this->internal_signup_handle,cat_handle,prog_handle);
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
			stat=XPUSHEVNFY_HandleRecord (msg,this->internal_signup_handle,cat_handle,prog_handle);
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
			stat=XPUSHEVNFY_HandleRecord (msg,this->internal_signup_handle,cat_handle,prog_handle);
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
			stat=XPUSHEVNFY_HandleRecord (msg,this->internal_signup_handle,cat_handle,prog_handle);
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
			stat=XPUSHEVNFY_HandleUpdated (msg,this->internal_signup_handle,cat_handle,prog_handle);
		break;
		default:
			XDEBUG_HIGH_REPORT_1(0u, "un-dealt type:%d\n",msg->XTYPE);
		break;
		}
	}

	return stat;
}


/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleDelCriteria (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									   _in_ XSIGNUP_HANDLE signup_handle,
									   _in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle,
										_in_ F_XSIGNUP_BOOKING_DELETION_CRITERIA state_criteria,
										_out_ XBOOL *is_del){
/*!<
  \Description: copy play flags from signup to program
  \Parameters:
      \- signup_list_handle : signup db list
      \- signup_handle : the signup to copy from
      \- cat_handle : the catalog handle
      \- prog_handle : the program to copy too
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_HandleDelCriteria)
	XSTATUS stat=X_OK;									/*function status*/
	XULONG temp_long;									/*temporary to read values*/
	F_XSIGNUP_BOOKING_DELETION_CRITERIA del_criteria;	/*deletion criteria*/
	XSIGNUP_OBJ *this;									/*this object*/

	this=XSIGNUP_GetThis ();

	*is_del=XFALSE;
	/*get deletion criteria*/
	if (stat==X_OK){
		stat=XSIGNUP_GetPropNumberInternal (signup_list_handle,signup_handle,E_XSIGNUP_PROP_BOOKING_DELETION_CRITERIA,&temp_long);
		if (stat==X_OK){
			del_criteria=(F_XSIGNUP_BOOKING_DELETION_CRITERIA)temp_long;
		}
	}
	/*if needs to be deleted*/
	if ((stat==X_OK)&&(del_criteria & state_criteria)){
		/*delete program*/
		stat=this->table.del_prog_by_reason_func (cat_handle,prog_handle,E_XSIGNUP_DELETION_REASON_DEL_CRITERIA);
		*is_del=XTRUE;
	}/*if needs to be deleted*/
	return stat;
}



/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RefreshUcrid (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XSIGNUP_HANDLE signup_handle,
									   _in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle){
/*!<
  \Description: refresh ucrid, if current event was deleted
  \Parameters:
      \- signup_handle : the signup by which event was booked
      \- cat_handle : the catalog handle
      \- prog_handle : the program to be deleted
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_RefreshUcrid)
	XSTATUS stat=X_OK;									/*function status*/
	XPUSH_UCRID ucrid;									/*ucrid of deleted program*/
	XTIME start_time = {0,0};							/*event start time*/
	XLOCATOR_EVENT event_ref;							/*deleted event locator*/
	XDATA data;											/*data for locator*/
	XSIGNUP_OBJ *this;									/*this object*/
	XBOOL is_suppressed = XFALSE;						/*is ucrid suppressed*/
	XBOOL is_manrec;									/*is program manual recording*/
	XUCHAR time_str [TIME_STR_SIZE];
	XPUSH_CONTENT_REF content_ref;


	this=XSIGNUP_GetThis ();

	/*this change was made so if current ucrid booking was deleted,
	xpush will book other future occurances of it
	NOTE:calling cridres will be made only if cridres is ready,
	and  this ucrid isn't suppressed,
	and if event isn't manual recording
	NOTE:as this function is called under psc locked,
	we can't do signup lock or access signup db at all !*/
	if(stat==X_OK){
		stat=XSIGNUP_GetCatalogUcrid (cat_handle,prog_handle,&ucrid);
	}
	if (stat==X_OK)
	{
		stat = XPUSHUTIL_MakeContentRefFromUCRID(ucrid,&content_ref);
	}
#ifdef XTVSER_CONFIG_SUPPRESS_ON
	if (stat == X_OK)
	{
		stat = XPUSHBOOKER_CheckSuppress(signup_list_handle,signup_handle,
										&content_ref,&is_suppressed);
	}
#endif /*XTVSER_CONFIG_SUPPRESS_ON*/
	if (stat==X_OK){
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_MANUAL_RECORD,&is_manrec);
	}
	/*if crid res is ready and not suppressed,and not manrec
	try to find new instances of this ucrid*/
	if ((stat==X_OK)
		&&(this->cridres_ready==XTRUE)
		&&(is_suppressed == XFALSE)
		&&(is_manrec == XFALSE))
	{
		data.data=(XUCHAR*)&event_ref;
		data.length=sizeof(event_ref);
		stat=XCATALOG_GetPropData (cat_handle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
		if(stat==X_OK){
			start_time.milli=0;
			stat=XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_START_TIME,&(start_time.time));
		}
		if (stat==X_OK){
			stat=TYPE2STR_Xtime(start_time,(XUCHAR*)time_str);
			XDEBUG_LOW_REPORT_2(0u, "[%24s],0x%x\n",time_str,stat);
		}

        /*NA@NDS change ESPN series support 8/8/2005*/
        /*If the ucrid is not valid don't call to locatorcancelled*/
		if (stat==X_OK){
            if(content_ref.ucrid!=XPUSH_NO_UCRID)
            {
			    stat=CRIDRES_LocatorCancelled (signup_handle,content_ref.ucrid,&event_ref,&start_time );
			    XDEBUG_LOW_REPORT_4(0u, "[%d,%d] [%d] will be searched again:0x%x\n",signup_handle.id,signup_handle.row,content_ref.ucrid,stat);
			    /*since cridres still returns an error*/
			    stat=X_OK;
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "No ucrid! ucrid=%d\n",content_ref.ucrid);
            }
        }
        /*End of changes*/



	}/*if cridres is ready and ucrid isn't suppressed*/

	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleDeleted (_in_ XMSG *msg,
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ XCATHANDLE cat_handle){

	XSTATUS stat=X_OK;
	#ifdef XTVSER_FEATURE_XADS
	XPROGHANDLE prog_handle;
	XPROGRAM_ID prog_id;
	XSIGNUP_OBJ *this;
	F_XBOOKING_TYPE  booking_type;	/*booking type */
	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();

	 if (stat==X_OK){
		stat=XPUSHEVNFY_GetPvrMsgProgramId (msg,&prog_id);
	}
	
	   if ( (stat==X_OK)&&(this->status_cb != XNULL) ){
        /*We can't check if this is an Ad event (as it been deleted already) 
          so we notify on all the events*/
	       this->status_cb(prog_id,E_XPUSH_DAM_EVENT_STATUS_DELETED);
			
	}
	
	#endif

	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleUpdated (_in_ XMSG *msg,
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle){
/*!<
  \Description: handle program updated notification
  \Parameters:
	  \- msg:the notification parameters
	  \- signup_list_handle :signup db view
      \- cat_handle : catalog handle
      \- prog_handle : program handle-of the program whos recording state has changed
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_HandleUpdated)
	XSTATUS stat=X_OK;								/*function status*/
	XSTATUS signup_lock_stat=X_ERROR;				/*signup lock status*/
	XSTATUS cat_lock_stat=X_ERROR;					/*catalog lock status*/
	XSIGNUP_HANDLE signup_handle;					/*signup handle*/
	XBOOL is_cancelled=XFALSE;						/*was program cancelled*/

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*get signup handle*/
	if (stat==X_OK){
		stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_CheckHandle (signup_handle);
	}
	/*if a cancelled message, refresh ucrid*/
	if ((stat==X_OK)&&(msg->PVR_MSG_REASON==E_XCATALOG_PROP_CANCELLED)){
		XDEBUG_LOW_REPORT_1(0u, "cancelled prog:%d\n",prog_handle);
		stat=XCATALOG_GetPropBool (cat_handle,prog_handle,E_XCATALOG_PROP_CANCELLED ,&is_cancelled);
		if ((stat==X_OK)&&(is_cancelled==XTRUE)){
			stat=XPUSHEVNFY_RefreshUcrid (signup_list_handle,signup_handle,cat_handle,prog_handle);
		}
	}
	if (stat==E_XSIGNUP_INVALID_HANDLE){
		XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
		stat=X_OK;
	}
	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	return stat;
}



/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandlePlayback (_in_ XMSG *msg,
										_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
										_in_ XCATHANDLE cat_handle,
										_in_ XPROGHANDLE prog_handle)
/*!<
  \Description: handle playback notifications
  \Parameters:
	  \- msg:the notification parameters
	  \- signup_list_handle :signup db view
      \- cat_handle : catalog handle
      \- prog_handle : program handle-of the program whos playback mode has changed
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_HandlePlayback)
	XSTATUS stat = X_OK;
	XSTATUS signup_lock_stat= X_ERROR;
	XSTATUS cat_lock_stat	= X_ERROR;
	XSIGNUP_HANDLE signup_handle;

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*get signup handle*/
	if (stat==X_OK){
		stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
	}
	if (stat==X_OK){
		switch (msg->type)
		{
			case E_XPVR_NOTIFY_STOP_PLAY:
				/*propagate max num of content. MAX_CONTENT adjustment is required in case an
				 *event of this signup was in playback when we previously tried to adjust it. */
				stat = XSIGNUP_PropagateProperty(signup_list_handle,cat_handle,signup_handle,E_XSIGNUP_PROP_NUM_CONTENT);
				XDEBUG_LOW_REPORT_4(0u, ">[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);
				break;
			default:
				break;
		}/*switch*/
	}

	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_HandleRecord (_in_ XMSG *msg,
	_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
	_in_ XCATHANDLE cat_handle,
	_in_ XPROGHANDLE prog_handle){
/*!<
  \Description: handle recording notifications
  \Parameters:
	  \- msg:the notification parameters
	  \- signup_list_handle :signup db view
      \- cat_handle : catalog handle
      \- prog_handle : program handle-of the program whos recording state has changed
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_HandleRecord)
	XSTATUS stat=X_OK;
	XSTATUS signup_lock_stat=X_ERROR;
	XSTATUS cat_lock_stat=X_ERROR;
	XSIGNUP_HANDLE signup_handle;

	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
		cat_lock_stat=XCATALOG_Lock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	/*get signup handle*/
	if (stat==X_OK){
		stat=XSIGNUP_GetCatalogSignupHandle (cat_handle,prog_handle,&signup_handle);
	}
	if (stat==X_OK){
		stat=XSIGNUP_DB_CheckHandle (signup_handle);
	}
	if (stat==X_OK){
		switch (msg->type){
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_START:
			if (stat==X_OK){
				stat=XPUSHEVNFY_RecordStarted (signup_list_handle,signup_handle,cat_handle,prog_handle);
			}
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP:
			if (stat==X_OK){
				stat=XPUSHEVNFY_RecordStopped (signup_list_handle,signup_handle,cat_handle,prog_handle);
			}
		break;
		case E_XCATALOG_NOTIFY_PROGRAM_RECORD_FAIL:
			stat=XPUSHEVNFY_RecordFailed (signup_list_handle,signup_handle,cat_handle,prog_handle);
		break;
	    default:
		break;
		}/*switch*/
	}/*if*/

	if (stat==E_XSIGNUP_INVALID_HANDLE){
		XDEBUG_HIGH_REPORT_1(0u, "not xpush:%d\n",prog_handle);
		stat=X_OK;
	}
	/*unlock*/
	if (cat_lock_stat==X_OK){
		cat_lock_stat=XCATALOG_Unlock (cat_handle);
	}
	if ((cat_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=cat_lock_stat;
	}
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordStarted (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
									  _in_ XSIGNUP_HANDLE signup_handle,
									  _in_ XCATHANDLE cat_handle,
									  _in_ XPROGHANDLE prog_handle){
/*!<
  \Description: handle recording started
  \Parameters:
	  \-this :signup manager object
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_RecordStarted)
	XSTATUS stat=X_OK;
    /*according the to the of PVOD requirment if event is started after 10 seconds from start
      it is regarded as partial the changes is made by NA@NDS 2/2/2006 2:16:41 PM*/
    XBOOL is_del=XFALSE;
	XSIGNUP_OBJ *this;
#ifdef XTVSER_FEATURE_BDL
	XBOOL is_strategy_bdl = XFALSE;
#endif
	
	this=XSIGNUP_GetThis ();

	XDEBUG_LOW_REPORT_4(0u, "<[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);
	if (stat == X_OK)
	{
    	if (XTRUE == this->table.is_program_partial_func (signup_list_handle,signup_handle,cat_handle,prog_handle))
		{
#ifdef XTVSER_FEATURE_BDL
			stat = XCATALOG_GetPropBool(cat_handle, prog_handle, 
									E_XCATALOG_PROP_STRATEGY_BDL, &is_strategy_bdl);
	  		if(is_strategy_bdl == XFALSE )
	  		{
#endif	  

				stat=XPUSHEVNFY_HandleDelCriteria (signup_list_handle,
											        signup_handle,
											        cat_handle,
											        prog_handle,
											        F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL,
											        &is_del);
#ifdef XTVSER_FEATURE_BDL		
			  }/* is_strategy_bdl == XFALSE */
			  else
			  {
			   /* Incase of BDL event status Event status can be partial ONLY incase of PFR 
			       so we need to retain such BDL recording */
			  }
#endif	  

         }/* XTRUE == this->table.is_program_partial_func*/
	  
	}/* stat == X_OK */

	/*do what needs to be done when recording starts, if the program wasn't deleted */
	if ((stat == X_OK) && (is_del == XFALSE))
	{
		stat=this->table.handle_start_of_recording_func(cat_handle,prog_handle,signup_list_handle,signup_handle);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordFailed			(_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											 _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
										 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: handle recording has failed
  \Parameters:
      \- signup_list_handle : signup db view
      \- signup_handle : the signup of this program
      \- cat_handle : catalog handle
      \- prog_handle : the program which stopped recording
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_RecordFailed)
	XSTATUS stat=X_OK;
	XBOOL is_del=XFALSE;

	XDEBUG_LOW_REPORT_4(0u, "<[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);

	if (stat==X_OK){
		stat=XPUSHEVNFY_HandleDelCriteria (signup_list_handle,
											signup_handle,
											cat_handle,
											prog_handle,
											F_XSIGNUP_BOOKING_DELETION_CRITERIA_FAILED,
											&is_del);
	}
	/*refresh ucrid if program was not deleted. If it is deleted, then the ucrid
	 *is refreshed upon the deletion notification . */
	if ((stat == X_OK) && (is_del == XFALSE))
	{
		XCATALOG_SetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP, XTRUE);
		stat = XPUSHEVNFY_RefreshUcrid(signup_list_handle,signup_handle,cat_handle,prog_handle);
	}
	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordPartialStopped (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											 _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XPROGHANDLE prog_handle)
/*!<
  \Description: handle recording has partilly ended
  \Parameters:
      \- signup_list_handle : signup db view
      \- signup_handle : the signup of this program
      \- cat_handle : catalog handle
      \- prog_handle : the program which stopped recording
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_RecordPartialStopped)
	XSTATUS stat=X_OK;
	XBOOL is_del=XFALSE;

	XDEBUG_LOW_REPORT_4(0u, "<[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);

	if (stat==X_OK){
		stat=XPUSHEVNFY_HandleDelCriteria (signup_list_handle,
											signup_handle,
											cat_handle,
											prog_handle,
											F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL,
											&is_del);
	}
	XDEBUG_LOW_REPORT_4(0u, ">[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);

	return stat;
}
/* -- Note: This function is currently NOT in use by none of xpush projects-- */
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordXpushPartialStopped (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											 _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XPROGHANDLE prog_handle){
/*!<
  \Description: handle recording has partilly ended

  \Parameters:
      \- signup_list_handle : signup db view
      \- signup_handle : the signup of this program
      \- cat_handle : catalog handle
      \- prog_handle : the program which stopped recording
  \Returns:
\*---------------------------------------------------------------------------*/
	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_RecordXpushPartialStopped)
	XSTATUS stat=X_OK;
	XBOOL is_del=XFALSE;

	XDEBUG_LOW_REPORT_4(0u, "<[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);

	if (stat==X_OK){
		stat=XPUSHEVNFY_HandleDelCriteria (signup_list_handle,
											signup_handle,
											cat_handle,
											prog_handle,
											F_XSIGNUP_BOOKING_DELETION_CRITERIA_XPUSH_PARTIAL,
											&is_del);
	}
		XDEBUG_LOW_REPORT_4(0u, ">[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);

	return stat;
}
/*---------------------------------------------------------------------------*/
PKGFUNC XSTATUS XPUSHEVNFY_RecordStopped (_in_ XSIGNUP_LIST_HANDLE signup_list_handle,
											 _in_ XSIGNUP_HANDLE signup_handle,
											 _in_ XCATHANDLE cat_handle,
											 _in_ XPROGHANDLE prog_handle){
/*!<
  \Description: handle recording has fully ended
  \Parameters:
      \- signup_list_handle : signup db view
      \- signup_handle : the signup of this program
      \- cat_handle : catalog handle
      \- prog_handle : the program which stopped recording
  \Returns:
\*---------------------------------------------------------------------------*/

	XDEBUG_DEFINE_FUNC(XPUSHEVNFY_RecordStopped)
	XSTATUS stat=X_OK;
	XBOOL is_del=XFALSE;
	XSIGNUP_OBJ *this;
#ifdef XTVSER_FEATURE_BDL
	XBOOL is_strategy_bdl = XFALSE;
	XEVENT_STATUS event_status = E_XEVENT_STAT_ILLEGAL;
#endif
	
	this=XSIGNUP_GetThis ();
	XDEBUG_LOW_REPORT_4(0u, "<[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);
#ifdef XTVSER_FEATURE_BDL
	stat = XCATALOG_GetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_BDL,&is_strategy_bdl);
	if( (stat == X_OK) && (is_strategy_bdl == XTRUE))
	{
	  stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS,(XULONG *)&event_status);
	  if((stat == X_OK)&&(event_status == E_XEVENT_STAT_SUSPENDED_RECORDING))
	  {
		/* The BDL event is in suspended state so the next UCRID locator to be informed by CRID 
		   Resolver */
		stat = XPUSHEVNFY_RefreshUcrid(signup_list_handle,signup_handle,cat_handle,prog_handle);
		XDEBUG_LOW_REPORT_2(0u,"for BDL Program handle[%d] XPUSHEVNFY_RefreshUcrid stat:[%d]",prog_handle,stat);
		return(stat);
	  }	
	}
#endif

	if (stat == X_OK)
	{
		if (XTRUE == this->table.is_program_partial_func (signup_list_handle,signup_handle,cat_handle,prog_handle))
		{
			stat=XPUSHEVNFY_HandleDelCriteria (signup_list_handle,
											signup_handle,
											cat_handle,
											prog_handle,
											F_XSIGNUP_BOOKING_DELETION_CRITERIA_PARTIAL,
											&is_del);
		}
		else
		{
            stat=this->table.handle_success_end_of_recording_func(cat_handle,prog_handle,signup_list_handle,signup_handle);
		}
	}
	/*propagate max num of content, if the program wasn't deleted */
	if ((stat == X_OK) && (is_del == XFALSE))
	{
		XCATALOG_SetPropBool(cat_handle, prog_handle,E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP, XTRUE);
		stat = XSIGNUP_PropagateProperty(signup_list_handle,cat_handle,signup_handle,E_XSIGNUP_PROP_NUM_CONTENT);
		/*activities that should happen in any case of recording ends*/
		if (stat==X_OK){
			stat=this->table.handle_end_of_recording_func(cat_handle,prog_handle,signup_list_handle,signup_handle);
		}
	}
	XDEBUG_LOW_REPORT_4(0u, ">[%d,%d][%d]0x%x\n",signup_handle.id,signup_handle.row,prog_handle,stat);

	return stat;
}


