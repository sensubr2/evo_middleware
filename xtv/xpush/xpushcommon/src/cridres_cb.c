/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: cridres callback functions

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


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CB_Initlized (_out_ XULONG *client_data)
{

	XDEBUG_DEFINE_FUNC(CRIDRES_CB_Initlized)
	XSIGNUP_OBJ *this;							/*this object*/
	/*XBOOL do_resolve=XTRUE;	*/					/*should this signup do resolution*/
	XMSG msg;									/*message to be sent*/
	XSTATUS stat=X_OK;							/*stat*/
	/*XSTATUS sem_lock_stat=X_ERROR;*/				/*lock stat-db*/

	XDEBUG_EAPIENTER_0(0u, "(void)");

	stat=XSIGNUP_GetFatalError ();
	this=XSIGNUP_GetThis ();

	if (stat==W_XSIGNUP_NOT_READY_YET){
		stat=X_OK;
	}

	*client_data=0;

	XDEBUG_LOW_REPORT_1(0u, "Is Ready:%d",this->xsignup_ready);
	
	/*if xsignup is ready*/
	if (this->xsignup_ready==XTRUE){
		this->cridres_ready=XTRUE;
		if (stat==X_OK){
			msg.XCLASS=XSIGNUP_NOTIFY_CLASS;
			msg.XTYPE=E_XSIGNUP_MSG_TYPE_CRIDRES_INIT;
			stat=XPUSHSEQ_Notify (&msg);
		}
	}
	/*if xsignup manager isn't ready yet, set flag to on-signup manager will handle this*/
	else if (this->xsignup_ready==XFALSE){
		this->cridres_ready=XTRUE;
		stat=X_OK;
	}

	XDEBUG_EAPIEXIT_2(0u, "(XSTATUS:%d) _out_:(XULONG*:%d)", stat, *client_data);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CB_Query  (	_in_ XULONG client_data,
									_in_ XPUSH_CRID *crid2, 
									_out_ XSIGNUP_HANDLE *pSignup_handle,
									_out_ XBOOL *is_stored){

	XDEBUG_DEFINE_FUNC(CRIDRES_CB_Query)
	XSTATUS stat=X_OK;							/*function status*/
	XSTATUS signup_lock_stat=X_ERROR;			/*status error*/
	XPUSH_CRID crid;							/*case crid*/
	XSIGNUP_OBJ* this;							/*this object*/
	XBOOL is_del=XFALSE;
	XSIGNUP_LIST_HANDLE signup_list_handle;

	XDEBUG_EAPIENTER_1(0u, "(XULONG:%d, XPUSH_CRID:[-])", client_data);
	TRACEMSG("");

	this=XSIGNUP_GetThis ();
	*is_stored=XFALSE;
	pSignup_handle->id=XSIGNUP_ILLEGAL_ID;
	pSignup_handle->row=XSIGNUP_ILLEGAL_ROW;

	
	stat=XSIGNUP_GetFatalError ();
	
	stat=XPUSHUTIL_CridToUpperCase (crid2,&crid);

	signup_list_handle=this->cridres_signup_handle;
	if (stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadLock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	if (stat==X_OK){
		stat=XSIGNUP_FindByCrid (signup_list_handle,pSignup_handle,&crid);
	}
	if (stat==X_OK){
		stat=XSIGNUP_IsDel (signup_list_handle,*pSignup_handle,&is_del);
	}
	if ((stat==X_OK)&&(is_del==XFALSE)){
		*is_stored=XTRUE;
	}
	if (signup_lock_stat==X_OK){
		signup_lock_stat=XSIGNUP_ReadUnlock (signup_list_handle);
	}
	if ((signup_lock_stat!=X_OK)&&(stat==X_OK)){
		stat=signup_lock_stat;
	}
	/*if wasn't found*/
	if (stat==W_XSIGNUP_NO_ITEM){
		stat=X_OK;
	}
	XDEBUG_EAPIEXIT_4(0u, "(XSTATUS:%d) _out_:(XSIGNUP_HANDLE*:[id:%d, row:%d], XBOOL*:%d)", 
						stat, pSignup_handle->id, pSignup_handle->row, *is_stored);
	return stat;
}

									
/* Use 9 seconds as a benchmark since when I return E_CRIDRES_QUE_IS_FULL, Core will wait 10 seconds before sending
 * new crid resolutions.
 */

#define CRIDRES_TIMEOUT (2*MILI_PER_SEC)
#define XPUSH_CYCLE_DURATION (CRIDRES_TIMEOUT - (1*MILI_PER_SEC))
#define MAX_CRIDRES_PER_XPUSH_CYCLE (5)		/* once every two seconds */
#define MAX_CRIDRES_PENDING_MESSAGES (10)	/* once every two seconds */
/*===========================================================================*/
PUBFUNC XSTATUS CRIDRES_CB_ResultAvailable (_in_ XULONG client_data,_in_ XCRIDRES_HANDLE handle){
	XDEBUG_DEFINE_FUNC(CRIDRES_CB_ResultAvailable)
	XSTATUS stat=X_OK;
#ifdef XPUSH_CONFIG_SYNCH_RESOLUTION
	XSIGNUP_OBJ *this;
#else
	XMSG msg;
	static XTIME recent[MAX_CRIDRES_PER_XPUSH_CYCLE];
	XTIME now = {0,0};
	int i, empty;
	long dif;
#endif

	XDEBUG_EAPIENTER_2(0u, "(XULONG:%d, XCRIDRES_HANDLE:%d)", client_data, handle);
	TRACEMSG("");

	stat=XSIGNUP_GetFatalError ();

#ifndef XPUSH_CONFIG_SYNCH_RESOLUTION
	/* don't allow more than MAX_CRIDRES_PER_XPUSH_CYCLE requests in XPUSH_CYCLE_DURATION. If more requests are received,
	 * return E_CRIDRES_QUE_IS_FULL */

	if (stat == X_OK){
		stat=TDATE_GetCurrent (&now);
	}
	if (stat == X_OK)
	{
		empty = -1;
		for (i = 0; i < MAX_CRIDRES_PER_XPUSH_CYCLE; ++i)
		{
			/* I don't need to lock access to the static array recent[],
			 * since this function is always called from a single Core thread (as per Rob Fisher) */
			dif = TDATE_Diff (now,recent[i]);

			/* check for dif < 0 as defensive code in case time is reset to an earlier time */
			if (dif < 0 || dif > XPUSH_CYCLE_DURATION)
			{
				empty = i;
				break;
			}
		}
	   /*when reading xpush_pending_messages variable we don't protect it using a semaphore because 
		*the accuracy is not important. It is possible that we will read a value 
		*that is basically larger than needed. This will result in returning an error
		*to crid resolver, earlier than needed, but it has no critical effect */
		if ((empty < 0) || 
			(XSIGNUP_GetNumOfPendingCRIDRESMsg() > MAX_CRIDRES_PENDING_MESSAGES))
		{
			stat = E_CRIDRES_QUE_IS_FULL;
		}
		else {
			recent[empty] = now;
		}
	}
#endif /*not XPUSH_CONFIG_SYNCH_RESOLUTION*/

#ifdef XPUSH_CONFIG_SYNCH_RESOLUTION
	if (stat==X_OK){
		this=XSIGNUP_GetThis ();
		stat=XPUSHBOOKER_ProcessCrid (this->internal_signup_handle,
			this->pvr_cat_handle,
			handle);
	}
#else
	if (stat==X_OK)
	{
		msg.XCLASS=XSIGNUP_NOTIFY_CLASS;
		msg.XTYPE=E_XSIGNUP_MSG_TYPE_CRIDRES_RESOLVE;
		msg.XSIGNUP_MSG_INFO_HANDLER=handle;
		stat=XPUSHSEQ_Notify (&msg);
		if (stat == X_OK)
		{
			XSIGNUP_IncrementPendingCRIDRESMsg();
		}

		else if (stat == E_XPUSHSEQ_SEND_MSG_FAILED)
		{
			stat=E_CRIDRES_QUE_IS_FULL;
		}
		else{} /* other errors cannot be returned from XPUSHSEQ_Notify */
	}
#endif /*XPUSH_CONFIG_SYNCH_RESOLUTION*/

	XDEBUG_LOW_REPORT_2(0u, "handle %x, status %x\n",handle, stat);
	XDEBUG_EAPIEXIT_1(0u, "(XSTATUS:%d)", stat);
	return stat;
}

