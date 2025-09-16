/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Management of ppv rental expiration time feature.
	 The expiration time is set by setting the property E_PPVMAN_PROP_EXPIRATION_TIME for that event.
	 If this property is set to 0, that means this ppv program never expires.

  ===========================================================================
  VSS file:    $Workfile: Rental_Expiry.c $    $Revision: 26 $
  VSS last change:    $Author: karthikg $    $Date: 7/29/10 5:31p $    $Modtime: 7/19/10 4:30p $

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
#include "xdb.h"
#include "xca.h"
#include "ppvman.h"
#include "rental_expiry.h"
#include "mil_xtv_pscm_milestones.h"
#include "mil_debug_api.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifdef XTVSER_FEATURE_ENABLE_PPV_REPURCHASE
typedef struct _rentalexpiry_obj
{
    XPPVMAN_LIST_HANDLE ppvman_list_handle;
    XCATHANDLE catalog_handle;
    ALARM_ABS alarm;
    PPVMAN_ID next_expired;
    XBOOL alarm_on;
}
RENTALEXPIRY_OBJ;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, XPSCHED)

static RENTALEXPIRY_OBJ Rental_Expiry;

static XBOOL RentalExpiry_IsEnabled = XFALSE;
static void	*Rental_expirysem = NULL;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS RENTAL_EXPIRY_FindNextExpired (PPVMAN_ID *prog_id _out_);

PRVFUNC XLONG RENTAL_EXPIRY_SortExpired ( XPPVMAN_LIST_HANDLE ppvman_list_handle,
								  PPVMAN_HANDLE progHandle1,
								  PPVMAN_HANDLE progHandle2);

PRVFUNC XBOOL RENTAL_EXPIRY_FilterExpired (XPPVMAN_LIST_HANDLE ppvman_list_handle,
                                    										PPVMAN_HANDLE ppvprog_handle);

PRVFUNC XSTATUS RENTAL_EXPIRY_SetAlarm(PPVMAN_ID prog_id);

PRVFUNC XSTATUS RENTAL_EXPIRY_AlarmCallback (ALARM_ABS *alarm _in_);

PRVFUNC XSTATUS RENTAL_EXPIRY_HandleExpired(PPVMAN_ID prog_id);

PRVFUNC XSTATUS RENTAL_EXPIRY_IsExpirationTimePassed (XPPVMAN_LIST_HANDLE ppvman_list_handle,
																				 PPVMAN_HANDLE prog_handle,
																			        XBOOL *is_expired);
PRVFUNC XSTATUS RENTAL_EXPIRY_getHandle (XPPVMAN_LIST_HANDLE *ppvman_list_handle);

PRVFUNC XSTATUS RENTAL_EXPIRY_Enable(void);

PRVFUNC XSTATUS RENTAL_EXPIRY_Disable(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_Term(void)
{

    XDEBUG_DEFINE_FUNC(EXPIRY_Term)

    return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_EnterMode)

	XSTATUS stat = XSTATUS_OK;
			
	if ((mode & (E_XMODE_PVR|E_XMODE_PDL))==0) 
	{
		if (RentalExpiry_IsEnabled == XTRUE) 
		{
			if (action == E_XMODE_ACTION_RUN) 
			{
				stat = RENTAL_EXPIRY_Disable();
				XERR_GO(stat == XSTATUS_OK);
			}
		}
	} 
	else /* one of the modes requiring XQuota is ON */
	{
		if (action == E_XMODE_ACTION_RUN) 
		{
			stat = RENTAL_EXPIRY_Enable();
			XERR_GO(stat == XSTATUS_OK);
		}
	}

XDEBUG_EXIT_POINT;

	XDEBUG_LOW_REPORT_3(0u,"mode requested = %d, action = %d, stat = %d", mode, action, stat);
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag)
{
	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_StopDeviceActivity)

	/* temporary patch until merge from Shrek 1 with disk accessibility */
	RENTAL_EXPIRY_Disable();

	return RENTAL_EXPIRY_Update();

}

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData)
{
	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_Notify)

	XSTATUS	stat = X_OK;
	XMSG msg;

	/* pass notification to the appropriate function according to type of change */
	switch (event) {

	case E_PSC_EVENT_PPVMAN_PROP_CHANGED:
		if (pEventData->catalog_data.prop_num == E_PPVMAN_PROP_EXPIRATION_TIME) {
			XDEBUG_LOW_REPORT_0(0u,"E_PPVMAN_PROP_EXPIRATION_TIME  changed\n");
			msg.XCLASS = PSC_MSG_CLASS;
			msg.XTYPE = E_PSC_NOTIFY_INTERNAL_RENTAL_EXPIRY_UPDATE_NEXT;
			stat = XTV_SendMessage (&msg);
		}
	break;

	default:
		break;
	} 

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_ReceiveMessage(XMSG *msg)
{

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_ReceiveMessage)

	XSTATUS stat = X_OK;
	XBOOL is_time = XFALSE;

	switch (msg->XTYPE) {
		case E_PSC_NOTIFY_INTERNAL_EVENT_RENTAL_EXPIRED:
			XDEBUG_LOW_REPORT_1(0u,"Rental Expired:[%d]\n", Rental_Expiry.next_expired);
			stat = RENTAL_EXPIRY_HandleExpired(Rental_Expiry.next_expired);
		break;
		
		case E_PSC_NOTIFY_INTERNAL_RENTAL_EXPIRY_UPDATE_NEXT:
			XDEBUG_LOW_REPORT_0(0u,"got E_PSC_NOTIFY_INTERNAL_RENTAL_EXPIRY_UPDATE_NEXT");
			stat = RENTAL_EXPIRY_Update();
			if (stat == E_PSC_TIME_NOT_AVAILABLE) {
				stat = X_OK;
			}
		break;
		default:
			XDEBUG_ERROR_1(0u,"Unknown message type=%d\n", msg->XTYPE);
		break;
	}

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_TimeArrived (void)
{

    XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_TimeArrived)

    XSTATUS stat = X_OK; /*function status*/

    if (stat == X_OK) {
        stat = RENTAL_EXPIRY_Update();
	}
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_Update(void)
{

    XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_Update)

    XSTATUS stat = X_OK;
	XSTATUS lock_stat = X_ERROR;
    XBOOL is_time = XFALSE;
    PPVMAN_ID prog_id;
	
	/* lock semaphore */
	if (stat == X_OK)
		stat = XUTIL_IsTimeAvailable (&is_time);
	if ((stat == X_OK) && (is_time == XFALSE))
		stat = E_PSC_TIME_NOT_AVAILABLE;
		
	if(stat == X_OK){
			lock_stat = X_NDS_OS_RequestSemaphore(Rental_expirysem);
			stat = lock_stat;
	}
		
	/* clear previous alarm */
	if ((stat == X_OK) && (Rental_Expiry.alarm_on == XTRUE)) {
		ALARM_ClearABS(&Rental_Expiry.alarm);
		Rental_Expiry.alarm_on = XFALSE;
	}

	if(RentalExpiry_IsEnabled == XTRUE)
	{
		/* Set timer for next program to expire. */
		if (stat == X_OK)
			stat = RENTAL_EXPIRY_FindNextExpired(&prog_id);
		if ((stat == X_OK) && (prog_id != PPVMAN_ILLEGAL_ID))
			stat = RENTAL_EXPIRY_SetAlarm(prog_id);
		
		PPVMAN_Display (Rental_Expiry.ppvman_list_handle);
	}
	/* release semaphore */
	if(lock_stat == X_OK){
		lock_stat = X_NDS_OS_ReleaseSemaphore(Rental_expirysem); 
	}
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;
		
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RENTAL_EXPIRY_DeleteExpired(XPPVMAN_LIST_HANDLE ppvman_list_handle,
                                     PPVMAN_HANDLE Ppvman_handle,
                                     XBOOL *was_deleted)
{

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_DeleteExpired)

	XSTATUS stat = X_OK;
	XSTATUS cat_stat = X_OK;	
	XSTATUS lock_stat = X_OK;
	XULONG i = 0;
	XULONG		ca_data_length = 0;
	XULONG		NumItemsFound = 0;
	XBOOL is_expired;
	XBOOL	purchased = XFALSE; /* had_already_ca_handle */
	XDATA tempData;
	XCA_HANDLE_TYPE xcaHandle;
	XPROGHANDLE prog_HandleArray[XCATALOG_MAX_SAME_PPVID_PROGRAM_ITEMS];
	PPVMAN_ID ppvManId = PPVMAN_ILLEGAL_ID;


	/*catalog lock status*/

	if (stat == X_OK)
		lock_stat = PPVMAN_Lock();
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;

	*was_deleted = XFALSE;

	/* check if past expiration time */
	if (stat == X_OK){
		stat = RENTAL_EXPIRY_IsExpirationTimePassed(ppvman_list_handle, Ppvman_handle, &is_expired);
	}

	if (stat == X_OK)
		stat = PPVMAN_GetPropNumber(ppvman_list_handle, Ppvman_handle, E_PPVMAN_PROP_CA_SERV_DATA_LENGTH, &ca_data_length);
	
	if (stat == X_OK && ca_data_length > 0 ) {
		purchased = XTRUE;
	}

	XDEBUG_LOW_REPORT_3(0u,"about to decide if to del purchased= %d, is_expired= %d, stat = %d.",purchased, is_expired,stat);

	/* actual delete program. */
	if ( (stat == X_OK) && (is_expired == XTRUE) && (purchased == XTRUE) ) 
	{
		if (stat == X_OK)	
		stat = PPVMAN_GetId ( ppvman_list_handle, Ppvman_handle, &ppvManId);
		/* find the correcponding prog handle from catalog*/
		if (stat == X_OK)
			cat_stat  = XCATALOG_FindByPPVmanIDAll(Rental_Expiry.catalog_handle, ppvManId, &NumItemsFound, prog_HandleArray);
	
		/* If deleting last event and need to delete from ca - cancel event in the card */
		if (stat == X_OK)  
		{
			tempData.data = xcaHandle.ca_info;
			stat = PPVMAN_GetPropData (ppvman_list_handle, Ppvman_handle, E_PPVMAN_PROP_CA_SERV_DATA, &tempData);
			xcaHandle.ca_info_length = tempData.length;
			if (stat == X_OK) {
				stat = XCA_CancelProgram (xcaHandle);
			}
		}
		/* Delete from ppv manager db */
		if (stat == X_OK)  {
			stat = PPVMAN_RemoveCaEvent (ppvman_list_handle, Ppvman_handle);
			if (stat == X_OK)
				*was_deleted = XTRUE;
		}

		/* reset id value if event was deleted or event was not found in ppv manager db */
		if ((stat == X_OK) || (stat == PPVMAN_ERR_NOT_FOUND)) {
			 if ((cat_stat == X_OK) && (NumItemsFound > 0 ) )
			 {
			 	for (i=0; i < NumItemsFound; i++) 
				{
					stat = CATALOG_SetPropNumberInternal (Rental_Expiry.catalog_handle, prog_HandleArray[i], 
													E_XCATALOG_PROP_PPVMAN_ID, PPVMAN_ILLEGAL_ID, XTRUE);
			 	}
			}
		}		
	}
	if (lock_stat == X_OK)
		lock_stat = PPVMAN_UnLock();
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;
	
	return stat;
}


/*****************************************************************************/
						  /* Private Functions */ 
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RENTAL_EXPIRY_FindNextExpired (_out_ PPVMAN_ID *prog_id)
/*!<
  \Description: Find next program that expires.
  \Parameters:
      \- prog_id : ID of next to expire program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_FindNextExpired)

	XPPVMAN_LIST_HANDLE ppvman_list_handle;
	PPVMAN_HANDLE ppvman_handle;
	XSTATUS stat = X_OK; /*status of function*/
	XSTATUS handle_stat = X_ERROR; /*program handle status*/

	*prog_id = PPVMAN_ILLEGAL_ID;
	ppvman_handle = PPVMAN_ILLEGAL_HANDLE;
	ppvman_list_handle = XPPVLIST_HANDLE_ILLEGAL;

	if (stat == X_OK) {
		stat = RENTAL_EXPIRY_getHandle (&ppvman_list_handle);
	}
	/*find first program by expiration time sort*/
	if (stat == X_OK)
		handle_stat = PPVMAN_GetItem (ppvman_list_handle, &ppvman_handle, 0);
	if ((handle_stat != X_OK) && (stat == X_OK))
		stat = handle_stat;

	/*if first was found get its id*/
	if (stat == X_OK)
		stat = PPVMAN_GetId (ppvman_list_handle, ppvman_handle, prog_id);
	/*free program handle*/
	if (handle_stat == X_OK)
		handle_stat = PPVMAN_FreeHandle ( ppvman_handle);
	
	if ((handle_stat != X_OK) && (stat == X_OK))
		stat = handle_stat;

	/*if no program was found,prog id would be illegal*/
	if (handle_stat == DB_ERR_NO_REC) {
		XDEBUG_LOW_REPORT_0(0u,"MK@NDS:RENTAL_EXPIRY_FindNextExpired:no program to set for expiration\n");
		stat = X_OK;
	}
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG RENTAL_EXPIRY_SortExpired ( XPPVMAN_LIST_HANDLE ppvman_list_handle,
								  PPVMAN_HANDLE progHandle1,
								  PPVMAN_HANDLE progHandle2)
/*!<
  \Description: Sort catalog by expiration date.
  \Parameters:
      \- cat_handle :
      \- progHandle1 :
      \- progHandle2 :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_SortExpired)

	XTIME expiration_date1, expiration_date2;
	PPVMAN_ID progId1, progId2;		/*programs id's*/
	XSTATUS stat1 = X_OK, stat2 = X_OK ;

	PPVMAN_GetId(ppvman_list_handle, progHandle1,&progId1);
	PPVMAN_GetId(ppvman_list_handle, progHandle2,&progId2);
	if (progId1 == progId2)  /*same program*/
		return 0;

	expiration_date1.milli = 0;
	expiration_date2.milli = 0;

	PPVMAN_GetPropNumber (ppvman_list_handle, progHandle1,
								E_PPVMAN_PROP_EXPIRATION_TIME, (XULONG*)&expiration_date1);
	PPVMAN_GetPropNumber (ppvman_list_handle, progHandle2,
								E_PPVMAN_PROP_EXPIRATION_TIME, (XULONG*)&expiration_date1);

	/* If I can't read one's time ,it is to be last
	and if I can't read both I preserve the order*/
	if (stat2 != X_OK)
		return -1;
	if (stat1 != X_OK)
		return 1;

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
PRVFUNC XBOOL RENTAL_EXPIRY_FilterExpired (XPPVMAN_LIST_HANDLE ppvman_list_handle,   
                                    										PPVMAN_HANDLE ppvprog_handle)
/*!<
  \Description: Filter all events with valid expiration date.
  \Parameters:
      \- cat_handle :
      \- prog_handle :
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_FilterExpired)

	XTIME expiration_date;

	expiration_date.time = XCATALOG_EXP_DATE_DEFAULT;

	PPVMAN_GetPropNumber (ppvman_list_handle, ppvprog_handle,
								E_PPVMAN_PROP_EXPIRATION_TIME, (XULONG*)&expiration_date);

	/* programs with non-valid expiration date are removed. */
	if (expiration_date.time == XCATALOG_EXP_DATE_DEFAULT)
		return XFALSE;

	return XTRUE;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RENTAL_EXPIRY_SetAlarm(PPVMAN_ID prog_id)
/*!<
  \Description: Set the alarm to expiration date of next program.
  \Parameters:
      \- prog_id : Program id of next expired program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_SetAlarm)

	XSTATUS stat = X_OK, handle_stat = X_OK;
	XTIME expiration_date;
	PPVMAN_HANDLE prog_handle;
	XPPVMAN_LIST_HANDLE ppvman_list_handle = XPPVLIST_HANDLE_ILLEGAL;
	XUCHAR timeStr[30];

	if (stat == X_OK) {
		stat = RENTAL_EXPIRY_getHandle (&ppvman_list_handle);
	}
	/* get program expiration time */
	if (stat == X_OK)
		handle_stat = PPVMAN_FindById (ppvman_list_handle, prog_id, &prog_handle );
	if (handle_stat != X_OK)
		stat = handle_stat;
	if (stat == X_OK)
	{
		expiration_date.milli = 0;
		PPVMAN_GetPropNumber (ppvman_list_handle, prog_handle, 
									E_PPVMAN_PROP_EXPIRATION_TIME, (XULONG*)&expiration_date);
	}
	/* set timer to new expiration time */
	if (stat == X_OK) {
		/* store program id */
		Rental_Expiry.next_expired = prog_id;
		Rental_Expiry.alarm.time.time = expiration_date.time;
		Rental_Expiry.alarm.time.milli = 0;
		stat = ALARM_SetABS(&Rental_Expiry.alarm);
	}
	if (stat == X_OK)
		Rental_Expiry.alarm_on = XTRUE;

	stat = TYPE2STR_Xtime (Rental_Expiry.alarm.time, timeStr);

	XDEBUG_LOW_REPORT_3(0u,"prog_id:%d, time:0x%x=%s",Rental_Expiry.next_expired, Rental_Expiry.alarm.time.time, timeStr);

	MIL_LOG_2(stat, ALARM_WAS_SET__PROG_ID_d_TIME_d, Rental_Expiry.next_expired, Rental_Expiry.alarm.time.time);

	/* free program handle */
	if (handle_stat == X_OK)
		handle_stat = PPVMAN_FreeHandle(prog_handle);
	if (handle_stat != X_OK)
		stat = handle_stat;
	
	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RENTAL_EXPIRY_AlarmCallback (_in_ ALARM_ABS *alarm )
/*!<
  \Description: Alarm notify function when expiration time arrived.
  \Parameters:
      \- _in_ :
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_AlarmCallback)

    XMSG msg;
    XSTATUS stat;

    stat = X_OK;

    msg.XCLASS = PSC_MSG_CLASS;
    msg.XTYPE = E_PSC_NOTIFY_INTERNAL_EVENT_RENTAL_EXPIRED;
    stat = XTV_SendMessage (&msg);
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RENTAL_EXPIRY_HandleExpired(PPVMAN_ID prog_id)
/*!<
  \Description: Handle program expired message.
  \Parameters:
      \- prog_id : Program id of expired program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_HandleExpired)

	XSTATUS stat = X_OK, handle_stat = X_OK;
	XSTATUS lock_stat = X_ERROR;                 /*catalog lock status*/
	XPPVMAN_LIST_HANDLE ppvman_list_handle;
	PPVMAN_HANDLE prog_handle;
	XBOOL was_deleted = XFALSE;

	/* lock the catalog and get the program handle */
	if (stat == X_OK) {
		stat = RENTAL_EXPIRY_getHandle (&ppvman_list_handle);
	}
	if (stat == X_OK)
		lock_stat = PPVMAN_Lock();
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;
	if (stat == X_OK)
		handle_stat = PPVMAN_FindById (ppvman_list_handle, prog_id, &prog_handle);
	if (handle_stat != X_OK)
		stat = handle_stat;

	/* delete expired program */
	if (stat == X_OK) {
		XDEBUG_LOW_REPORT_1(0u,"Delete: Prog ID[%d]\n", prog_id);		
		stat = RENTAL_EXPIRY_DeleteExpired(ppvman_list_handle, prog_handle, &was_deleted);
	}	

	/* free handles */
	if (handle_stat == X_OK)
		handle_stat = PPVMAN_FreeHandle( prog_handle);
	
	if (handle_stat != X_OK)
		stat = handle_stat;
	if (lock_stat == X_OK)
		lock_stat = PPVMAN_UnLock ();
	
	if ((lock_stat != X_OK) && (stat == X_OK))
		stat = lock_stat;

	if ((stat == XSTATUS_ASYNCHRONOUS) || (stat == PPVMAN_ERR_NOT_FOUND) ){
		stat = X_OK;
	} else { /* OK or some error */
		/* We set alarm for next event in any way */
		stat = RENTAL_EXPIRY_Update();
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RENTAL_EXPIRY_IsExpirationTimePassed (XPPVMAN_LIST_HANDLE ppvman_list_handle,
																				 PPVMAN_HANDLE prog_handle,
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

	XDEBUG_DEFINE_FUNC(RENTAL_EXPIRY_IsExpirationTimePassed)

	XTIME expiration_date = XTIME_NULL, current_time = XTIME_NULL;
	XSTATUS stat = X_OK;

	*is_expired = XTRUE;

	expiration_date.milli = 0;
	expiration_date.time = XCATALOG_EXP_DATE_DEFAULT;
	PPVMAN_GetPropNumber (ppvman_list_handle, prog_handle,
								E_PPVMAN_PROP_EXPIRATION_TIME, (XULONG*)&expiration_date);

	if (stat == X_OK) {
		stat = TDATE_GetCurrent (&current_time);
	}
	if (stat == X_OK) 
	{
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
PRVFUNC XSTATUS RENTAL_EXPIRY_getHandle (XPPVMAN_LIST_HANDLE *ppvman_list_handle)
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

	if (Rental_Expiry.ppvman_list_handle != XPPVLIST_HANDLE_ILLEGAL) {
	    *ppvman_list_handle = Rental_Expiry.ppvman_list_handle;
	}
	else {
	    stat = XCATALOG_ERR_NULL_POINTER;
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RENTAL_EXPIRY_Enable(void)
{
	XDEBUG_DEFINE_FUNC(EXPIRY_Enable)

	XSTATUS stat = X_OK; /*function status*/
	int os_stat= X_NDS_OS_STATUS_OK;
	sortFUNC   timeSort;
	filterFUNC ppvFilter;

	if(RentalExpiry_IsEnabled  == XFALSE)
	{
		/* set timer values */
		Rental_Expiry.alarm.timer_proc = RENTAL_EXPIRY_AlarmCallback;
		Rental_Expiry.alarm.userdata = &(Rental_Expiry.next_expired);
		Rental_Expiry.alarm_on = XFALSE;

		/* open view that includes only programs that have expiration date */
		stat = PPVMAN_DB_OpenInternal (&(Rental_Expiry.ppvman_list_handle),
										     (XDB_FILTER) RENTAL_EXPIRY_FilterExpired, 
										     (XDB_SORT) RENTAL_EXPIRY_SortExpired, 
										     (XUCHAR *) "Ppvman_RntlExpiry");

		/* open catalog that includes only programs that have valid ppvman ID*/
		if (stat == X_OK)
			stat = APPFUNC_GetSortByType(E_XSORT_TIME, &timeSort);
		
		if (stat == X_OK)
			stat = APPFUNC_GetFilterByType(E_XFILTER_PPVMAN_ID_EXIST, &ppvFilter);

		if (stat == X_OK)
			stat = XCATALOG_OpenInternal (&(Rental_Expiry.catalog_handle),
										     (XDB_FILTER) ppvFilter, 
										     (XDB_SORT) timeSort, 
										     (XUCHAR *) "Catalog_RntlExpiry");

		if (!Rental_expirysem ) {			
#ifndef SEM_DEBUG
			os_stat=X_NDS_OS_CreateSemaphore(&(Rental_expirysem), 1);
#else
			os_stat=X_NDS_OS_CreateSemaphore(&(Rental_expirysem), 1,"RENTAL_EXPIRY::Rental_expirysem");
#endif
			if ((stat==X_OK)&&(os_stat !=X_NDS_OS_STATUS_OK)){
				stat = X_ERROR;
			}
		}
		RentalExpiry_IsEnabled = XTRUE;
	}

	return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS RENTAL_EXPIRY_Disable(void)
{
	XSTATUS stat = X_OK;

	if(RentalExpiry_IsEnabled == XTRUE)
	{
		if (Rental_Expiry.alarm_on == XTRUE) 
		{
			ALARM_ClearABS(&Rental_Expiry.alarm);
			Rental_Expiry.alarm_on = XFALSE;
		}

		stat = PPVMAN_Close(Rental_Expiry.ppvman_list_handle);

		if(stat == X_OK)
		{
			RentalExpiry_IsEnabled = XFALSE;
		}
	}

	return stat;
}

#else
/*****************************************************************************/
							  /* Stub Functions */ 
/*****************************************************************************/
PUBFUNC XSTATUS RENTAL_EXPIRY_EnterMode(XSYSTEM_MODE_BITMASK mode,
								 XSYSTEM_MODE_ACTION action,
								 XINIT_CHANGE_MODE_CALLBACK cb_func,
								 XULONG compTag)
{
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RENTAL_EXPIRY_StopDeviceActivity(XDEVMAN_LOGICAL_DEVICE_HANDLE hDevice,
										  XSTOP_DEVICE_REASON reason,
										  XINIT_STOP_DEVICE_CALLBACK cb_func,
										  XULONG compTag)
{
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RENTAL_EXPIRY_Notify(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA * pEventData)
{
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RENTAL_EXPIRY_ReceiveMessage(XMSG *msg)
{
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RENTAL_EXPIRY_TimeArrived (void)
{
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
PUBFUNC XSTATUS RENTAL_EXPIRY_Update(void)
{
	return XSTATUS_OK;
}

#endif /* XTVSER_FEATURE_ENABLE_PPV_REPURCHASE */

