/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	PSC to CA module
							Functions calling CA (Rental module)

  ===========================================================================
  VSS file:    $Workfile: PSCCA.c $    $Revision: 41 $
  VSS last change:    $Author: Snovogro $    $Date: 7/06/04 11:43 $    $Modtime: 7/06/04 11:23 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "xca.h"
#include "pscca.h"
#include "expiry.h"
#include "ppvman.h"
#include "event.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
typedef struct
{
    XCATHANDLE cat_handle;
}
PSCCA_OBJ;

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XBOOL Is_ppvmanDB_Active = XFALSE;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PRVFUNC XSTATUS PSCCA_UpdateProgram (XPROGRAM_ID prog_id,
									 XTIME expirationTime, XBOOL isViewed);

PRVFUNC XSTATUS PSCCA_HandleUpdate (PPVMAN_ID ppvManId);

PRVFUNC XSTATUS PsccaGetProgramInfo (PPVMAN_ID ppvManId, XTIME *expirationTime,
									 XBOOL *isViewed);

PRVFUNC XSTATUS PsccaGetProgramCaHandle (PPVMAN_ID ppvManId, XDATA *xcaHandle);

PRVFUNC XSTATUS PSCCA_GetHandle (XCATHANDLE *catHandle) ;

PRVFUNC XSTATUS PsccaSynchronizeProgram (XCATHANDLE catHandle,
										 XPROGHANDLE progHandle);

PRVFUNC XSTATUS PsccaSynchronizeDb (void);

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Init (void)
{

    XDEBUG_DEFINE_FUNC(PSCCA_Init)

    XSTATUS stat = X_OK; /*function status*/

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_EnterMode( _in_ XSYSTEM_MODE_BITMASK mode,
								   _in_ XSYSTEM_MODE_ACTION action,
								   _in_ XINIT_CHANGE_MODE_CALLBACK cb,
								   _in_ XULONG tag)
{
	XDEBUG_DEFINE_FUNC(PSCCA_EnterMode)

	XSTATUS stat = X_OK;

	switch (mode)
	{
		case SYSTEM_MODE_LIVE_ONLY:
			if (action == E_XMODE_ACTION_RUN)
			{
				if (Is_ppvmanDB_Active) {
					stat = PSCCA_Term();
					Is_ppvmanDB_Active = XFALSE;
				}
			}
			break;

		case SYSTEM_MODE_FULL_PVR:
			if(action == E_XMODE_ACTION_PREPARE)
			{
				stat = XCA_Init();

				if (stat == X_OK) {
					stat = PPVMAN_Init ();
					Is_ppvmanDB_Active = XTRUE;
				}
			}
			else if (action == E_XMODE_ACTION_RUN)
			{
				stat = PSCCA_Run();
			}
			break;
		 default:
			XDEBUG_LOW_REPORT_1(0u, "Unsupported mode=%d\n",mode);
			break;
	}

	XDEBUG_LOW_REPORT_1(0u, "PSCCA_EnterMode finished stat=%d\n",(XLONG)stat);

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_StopDeviceActivity( _in_	XDEVMAN_LOGICAL_DEVICE_HANDLE	hDevice,
												_in_	XSTOP_DEVICE_REASON				reason,
												_in_	XINIT_STOP_DEVICE_CALLBACK		cb_func,
												_in_	XULONG							compTag)
{
	XDEBUG_DEFINE_FUNC(PSCCA_StopDeviceActivity)
	XSTATUS stat = X_OK;

	/* currently, do nothing. The closure is done in EnterMode function,
	when moving from PVR mode to LIVE mode. */

	XDEBUG_LOW_REPORT_1(0u, "PSCCA_StopDeviceActivity finished stat=%d\n",(XLONG)stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Term (void)
{

    XDEBUG_DEFINE_FUNC(PSCCA_Term)

    XSTATUS stat = X_OK; /*function status*/

    stat = XCA_Shut();

    if (stat == X_OK) {
        stat = PPVMAN_Shut ();
    }


    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_ReceiveMessage(XMSG *msg)
{
    XDEBUG_DEFINE_FUNC(PSCCA_ReceiveMessage)

    XSTATUS stat = X_OK;

    switch (msg->XTYPE) {
    case E_PSC_NOTIFY_INTERNAL_XCA_PPV_UPDATE:
    case E_PSC_NOTIFY_INTERNAL_PPVMAN_CHECK_NEXT:
        stat = PPVMAN_ReceiveMessage (msg);
        break;

    case E_PSC_NOTIFY_INTERNAL_PPVMAN_EVENT_CHANGE:
        stat = PSCCA_HandleUpdate(msg->MSG_PPVMAN_ID);
        break;
    default:
        XDEBUG_ERROR_1(0u,"Unknown message type=%d\n", msg->XTYPE);
        break;
    }
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Run (void)
{

    XDEBUG_DEFINE_FUNC(PSCCA_Run)

    XSTATUS stat = X_OK; /*function status*/

    if (stat == X_OK) {
        stat = PsccaSynchronizeDb();
    }
    if (stat == X_OK) {
        stat = PPVMAN_Run();
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_Play (XCATHANDLE cat_handle,
                            XPROGHANDLE prog_handle,
							XCONNECTION play_xcon,
                            XBOOL is_start)
{
    XDEBUG_DEFINE_FUNC(PSCCA_Play)

    XSTATUS stat; /* function return status */
    XBOOL isManualRecord = XFALSE;  /* Whether event is a manual record event */
	XBOOL	is_recording = XFALSE;    /*Whether event is currently being recorded*/
    PPVMAN_ID ppvManId;   /* id of ppv manager entry */
    XDATA tempData;    /* temporary variable used for getting ca handle */
    XCA_HANDLE_TYPE xcaHandle; /* xca handle of event */

    stat = X_OK;
    xcaHandle.ca_info_length = 0;

    /* Get program ppv manager id */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }

    /* Get CA record handle for PPV event */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        tempData.data = xcaHandle.ca_info;
        stat = PsccaGetProgramCaHandle (ppvManId, &tempData);
        xcaHandle.ca_info_length = tempData.length;
    }

    /* If not PPV event , check if manual record */
    if ((stat == X_OK) && (ppvManId == PPVMAN_ILLEGAL_ID)) {
        stat = CATALOG_IsManualRecordingItem(cat_handle, prog_handle, &isManualRecord);
    }
	/* checks if the event is currently being recorded (near to live)*/
        if (stat == X_OK) {
		is_recording = EVENT_InRecordingState (cat_handle, prog_handle);
        }

    if ( stat == X_OK ) {
        /*call CA monitor*/
		stat = XCA_MonitorService (play_xcon, is_start, isManualRecord, is_recording, xcaHandle);
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_AddItem (XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle,
							   XCA_HANDLE_TYPE xcaHandle)
{
    XDEBUG_DEFINE_FUNC(PSCCA_AddItem)

    XSTATUS stat;   /* function return status */
    XSTATUS ppvManStat;  /* status of handle allocated for ppv man db */
    PPVMAN_HANDLE ppvManHandle;  /* handle for ppv manager db */
    PPVMAN_ID old_ppvManId, ppvManId;   /* id for ppv manager db */
	XPROGRAM_ID prog_id;
    XTIME expirationTime;
    XBOOL isViewed;
	XPPVMAN_LIST_HANDLE ppvman_list_handle;
#ifdef SUPPORT_OLD_XCA

    XSTATUS catLockStat;  /*catalog lock status */
    XULONG programsCount;
    XCDATA data;
#endif

    stat = X_OK;
    ppvManStat = X_ERROR;
    ppvManHandle = PPVMAN_ILLEGAL_HANDLE;
    ppvManId = PPVMAN_ILLEGAL_ID;
    old_ppvManId = PPVMAN_ILLEGAL_ID;
    isViewed = XFALSE;
    expirationTime.time = 0;
    expirationTime.milli = 0;
	prog_id = XPROGRAM_ID_ILLEGAL;

    stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);

    /* If program already points to ppv event - remove that reference */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &old_ppvManId);
    }
    /* Add new entry (or increase counter for that event */
    if (stat == X_OK) {
        ppvManStat = PPVMAN_AddCaEvent (	ppvman_list_handle, xcaHandle, &ppvManHandle);
        stat = ppvManStat;
    }
    /* store new ppv manager id in PSC DB */
    if (stat == X_OK) {
        stat = PPVMAN_GetId (ppvman_list_handle, ppvManHandle, &ppvManId);
    }

    if ((stat == X_OK) && (old_ppvManId != PPVMAN_ILLEGAL_ID) &&
		(ppvManId == old_ppvManId)) {

        stat = PSCCA_DeleteItem (cat_handle, prog_handle, XFALSE);
    }
    else if ((stat == X_OK) && (old_ppvManId != PPVMAN_ILLEGAL_ID) &&
		(ppvManId != old_ppvManId)) {

        stat = PSCCA_DeleteItem (cat_handle, prog_handle, XTRUE);
    }

    if (stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, ppvManId, XTRUE);
    }
    /* Update program ca information */

	if (stat == X_OK) {
		stat = XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);
	}
    if (stat == X_OK) {
        stat = PsccaGetProgramInfo (ppvManId, &expirationTime, &isViewed);
    }
    if (stat == X_OK) {
        stat = PSCCA_UpdateProgram (prog_id, expirationTime, isViewed);
    }
    /* If event is not initialized, then we don't use data of ppv manager
		but function should still return OK.
    	Data will be updated when received from card */
    if (stat == PPVMAN_ERR_NOT_CA_INITIALIZED) {
        stat = X_OK;
    }
#ifdef SUPPORT_OLD_XCA
    catLockStat = X_ERROR;
    programsCount = 0;

    if (stat == X_OK) {
        stat = PPVMAN_GetPropNumber (ppvman_list_handle, ppvManHandle,
			E_PPVMAN_PROP_NUM_PROGRAMS, &programsCount);
    }
    /* Set ca data length and ca data in db for the first event - for rollback support. */
    if ((stat == X_OK) && (programsCount == 1)) {
        catLockStat = XCATALOG_Lock (catHandle);
        stat = catLockStat;
        data.length = xcaHandle.ca_info_length;
        data.data = xcaHandle.ca_info;
        if (stat == X_OK) {
            stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, data.length);
        }
        if (stat == X_OK) {
            stat = XINFO_Write_Prop_Data (cat_handle, prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA, &data);
        }
        if (catLockStat == X_OK)
            catLockStat = XCATALOG_Unlock (catHandle);
        if ((catLockStat != X_OK) && (stat == X_OK))
            stat = catLockStat;
    }

#endif

    /* release handle */
    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_DeleteItem(XCATHANDLE cat_handle,
								 XPROGHANDLE prog_handle,
								 XBOOL is_ca_delete)
{
    XDEBUG_DEFINE_FUNC(PSCCA_DeleteItem)

    XSTATUS stat;   /* function return status */
    XSTATUS ppvManStat;  /* status of handle allocated for ppv man db */
    PPVMAN_HANDLE ppvManHandle;   /* handle for ppv manager db */
    PPVMAN_ID ppvManId;    /* id for ppv manager db */
    XULONG programCount; /* number of programs pointing to this ppv entry */
    XDATA tempData;
    XCA_HANDLE_TYPE xcaHandle;
    XPPVMAN_LIST_HANDLE ppvman_list_handle;

    stat = X_OK;
    ppvManStat = X_ERROR;
    ppvManHandle = PPVMAN_ILLEGAL_HANDLE;
    ppvManId = PPVMAN_ILLEGAL_ID;
    programCount = 0;

    stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);

    /* look for entry in ppv manager db */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        ppvManStat = PPVMAN_FindById (ppvman_list_handle, ppvManId, &ppvManHandle);
        stat = ppvManStat;
    }
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        stat = PPVMAN_GetPropNumber (ppvman_list_handle, ppvManHandle,
			E_PPVMAN_PROP_NUM_PROGRAMS, &programCount);
    }
    /* If deleting last event and need to delete from ca - cancel event in the card */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID) &&
		(programCount <= 1) && (is_ca_delete == XTRUE)) {

        tempData.data = xcaHandle.ca_info;
        stat = PPVMAN_GetPropData (ppvman_list_handle, ppvManHandle,
			E_PPVMAN_PROP_CA_SERV_DATA, &tempData);
        xcaHandle.ca_info_length = tempData.length;
        if (stat == X_OK) {
            stat = XCA_CancelProgram (xcaHandle);
        }
    }
    /* Delete from ppv manager db */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        stat = PPVMAN_RemoveCaEvent (ppvman_list_handle, ppvManHandle);
    }
    /* reset id value if event was deleted or event was not found in ppv manager db */
    if ((stat == X_OK) || (stat == PPVMAN_ERR_NOT_FOUND)) {
        stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, PPVMAN_ILLEGAL_ID, XTRUE);
    }

    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetExpirationDate (XCATHANDLE cat_handle,
        XPROGHANDLE prog_handle,
        XTIME *xtime)
{
    XDEBUG_DEFINE_FUNC(PSCCA_GetExpirationDate)

    XSTATUS stat;   /* function return status */
    PPVMAN_ID ppvManId;   /* id for ppv manager db */
    XBOOL isViewed;

    stat = X_OK;
    ppvManId = PPVMAN_ILLEGAL_ID;
    xtime->time = XCATALOG_EXP_DATE_DEFAULT;
    xtime->milli = 0;

    /* Get program ppv manager id */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }
    /* Read expiration time */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        /* If entry exists in ppv manager db - use data stored there */
        stat = PsccaGetProgramInfo (ppvManId, xtime, &isViewed);
    }

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetViewedBit (XCATHANDLE cat_handle,
                                    XPROGHANDLE prog_handle,
                                    XBOOL *viewed)
{

    XDEBUG_DEFINE_FUNC(PSCCA_GetViewedBit)

    XSTATUS stat;           /* function return status */
    PPVMAN_ID ppvManId;     /* id for ppv manager db */
    XTIME expirationTime;

    stat = X_OK;
    ppvManId = PPVMAN_ILLEGAL_ID;

    /* Get program ppv manager id */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }

    /* Get ca viewed status */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        /* If entry is stored in ppv manager db - use value from there */
        stat = PsccaGetProgramInfo (ppvManId, &expirationTime, viewed);
    }

    if (((stat == X_OK) && (ppvManId == PPVMAN_ILLEGAL_ID)) ||
		(stat == PPVMAN_ERR_NOT_CA_INITIALIZED)) {

        /* If entry is not stored in ppv manager db, return false. */
        *viewed = XFALSE;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetCaHandle (XCATHANDLE cat_handle,
                                   XPROGHANDLE prog_handle,
                                   XDATA *xcaHandle)
{
    XDEBUG_DEFINE_FUNC(PSCCA_GetCaHandle)

    XSTATUS stat;           /* function return status */
    PPVMAN_ID ppvManId;     /* id for ppv manager db */

    stat = X_OK;
    ppvManId = PPVMAN_ILLEGAL_ID;

    /* Get program ppv manager id */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }

    /* Get ca viewed status */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        /* If entry is stored in ppv manager db - use value from there */
        stat = PsccaGetProgramCaHandle (ppvManId, xcaHandle);
    }
    else if (stat == X_OK) {
        /* If entry is not stored in ppv manager db, return length = 0 */
        xcaHandle->length = 0;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_GetNumSameItems (XCATHANDLE cat_handle,
                                   XPROGHANDLE prog_handle,
                                   XULONG *pNumSame)
{
    XDEBUG_DEFINE_FUNC(PSCCA_GetNumSameItems)

    XSTATUS stat;           /* function return status */
    XSTATUS ppvManStat;  /* status of ppv manager handle */
    PPVMAN_HANDLE ppvManHandle; /* ppv manager handle */
    PPVMAN_ID ppvManId;     /* id for ppv manager db */
    XPPVMAN_LIST_HANDLE ppvman_list_handle;

    stat = X_OK;
    ppvManStat = X_ERROR;
    ppvManId = PPVMAN_ILLEGAL_ID;

	*pNumSame = 0;

	stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);

    /* Get program ppv manager id */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }

    /* Find entry in ppv manager interface */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        ppvManStat = PPVMAN_FindById (ppvman_list_handle, ppvManId, &ppvManHandle);
        stat = ppvManStat;
    }
    /* Read information */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)) {
        stat = PPVMAN_GetPropNumber (ppvman_list_handle, ppvManHandle,
			E_PPVMAN_PROP_NUM_PROGRAMS, pNumSame);
    }
    /* release handle */
    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsXTVEntitled(XBOOL *is_entitled)
{
    XDEBUG_DEFINE_FUNC(PSCCA_IsXTVEntitled)

    XSTATUS stat = X_OK;

    stat = XCA_IsXTVEntitled(is_entitled);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsPaired(XBOOL *is_paired)
{
    XDEBUG_DEFINE_FUNC(PSCCA_IsPaired)

    XSTATUS stat = X_OK;

    stat = XCA_IsPaired(is_paired);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_TimeArrived (void)
{

    XDEBUG_DEFINE_FUNC(PSCCA_TimeArrived)

    XSTATUS stat = X_OK; /*function status*/

    stat = XCA_TimeArrived();

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsCaPropInitialized(XCATHANDLE catHandle,
										  XPROGHANDLE progHandle,
										  XCATALOG_PROP propNum, XBOOL *val)
{

    XDEBUG_DEFINE_FUNC(PSCCA_IsCaPropInitialized)

    XSTATUS stat;
    PPVMAN_ID ppvManId;

    stat = X_OK;
    ppvManId = PPVMAN_ILLEGAL_ID;

    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (catHandle,
			progHandle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }
    if (stat == X_OK) {
        /* Properties are always initialized in ppv manager db */
        if (ppvManId != PPVMAN_ILLEGAL_ID) {
            *val = XTRUE;
        }
        else {
            /* Property is meaningless if program doesn't exist
				in ppv manager db so return not initalized */
            *val = XFALSE;
        }
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PSCCA_IsValid (XCATHANDLE cat_handle,
							   XPROGHANDLE prog_handle,
							   XBOOL* pIsValid)
{
    XDEBUG_DEFINE_FUNC(PSCCA_IsValid)

    XSTATUS stat = X_OK;
    XSTATUS ppvManStat = X_ERROR;  /* status of ppv manager handle */
    PPVMAN_ID ppvManId;   /* id for ppv manager db */
    PPVMAN_HANDLE ppvManHandle; /* ppv manager handle */
    XPPVMAN_LIST_HANDLE ppvman_list_handle;
    ppvManId = PPVMAN_ILLEGAL_ID;
	*pIsValid = XFALSE;

    stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);

    /* Get program ppv manager id */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }

    /* Find entry in ppv manager interface */
    if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID)){
        ppvManStat = PPVMAN_FindById (ppvman_list_handle, ppvManId, &ppvManHandle);
        stat = ppvManStat;
    }

	if ((stat == X_OK) && (ppvManId != PPVMAN_ILLEGAL_ID))
	{
		stat = PPVMAN_IsValid(ppvman_list_handle, ppvManHandle, pIsValid);
	}

    /* release handle */
    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PSCCA_HandleUpdate (PPVMAN_ID ppvManId)
/*!<
  \Description: Initialization - add all the events at start time
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(PSCCA_HandleUpdate)

    XSTATUS stat;     /*function status*/
    XSTATUS handleStat;  /*program handle status*/
    XSTATUS catLockStat;  /*catalog lock status */
    XCATHANDLE	catHandle;
    XPROGHANDLE	progHandle; /*program handle*/
    XULONG size;					/*num of items in catalog*/
    XULONG indx;					/*index in catalog*/
    XTIME expirationTime;
    XBOOL isViewed;
    PPVMAN_ID tempPpvManId;
	XPROGRAM_ID progId;

    stat = X_OK;
    handleStat = X_ERROR;
    catLockStat = X_ERROR;
	progId = XPROGRAM_ID_ILLEGAL;

    if (stat == X_OK) {
        stat = PsccaGetProgramInfo (ppvManId, &expirationTime, &isViewed);
    }
    if (stat == X_OK) {
        stat = PSCCA_GetHandle (&catHandle);
    }
    if (stat == X_OK) {
        catLockStat = XCATALOG_Lock (catHandle);
        stat = catLockStat;
    }
    /*get num items*/
    if (stat == X_OK) {
        stat = XCATALOG_GetNumItems (catHandle, &size);
    }
    if (stat == X_OK) {
        for (indx = 0; indx < size; indx++) {
            /*get program handle*/
            if (stat == X_OK) {
                handleStat = XCATALOG_GetItem (catHandle, &progHandle , indx);
                stat = handleStat;
            }
            if (stat == X_OK) {
                stat = XCATALOG_GetPropNumber (catHandle, progHandle, E_XCATALOG_PROP_PPVMAN_ID, &tempPpvManId);
            }
            /* if program has the same ppv manager id - update its ca related propoerties. */
            if ((stat == X_OK) && (tempPpvManId == ppvManId)) {
				if(stat == X_OK){
					stat = XCATALOG_GetProgramId(catHandle,progHandle,&progId);
				}
				if (stat == X_OK) {
					stat = PSCCA_UpdateProgram (progId, expirationTime, isViewed);
				}
            }
            /*free program handle*/
            if (handleStat == X_OK)
                handleStat = XCATALOG_FreeProgramHandle (
					catHandle, progHandle);
            if ((handleStat != X_OK) && (stat == X_OK))
                stat = handleStat;
        } /*for*/
    } /*if lock*/
    /*unlock catalog*/
    if (catLockStat == X_OK)
        catLockStat = XCATALOG_Unlock (catHandle);
    if ((catLockStat != X_OK) && (stat == X_OK))
        stat = catLockStat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PSCCA_UpdateProgram (XPROGRAM_ID prog_id,
									 XTIME expirationTime,
									 XBOOL isViewed)
/*!<
  \Description: Update a program after a change in the CA params
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(PSCCA_UpdateProgram)

    XSTATUS stat;
    XULONG priority;
    XEVENT_EXT_STATUS event_ext_status;		/*extended status*/
    XSTATUS catLockStat;  /*catalog lock status */
    XSTATUS handle_stat;
    XCATHANDLE catHandle;
    XPROGHANDLE progHandle;

    stat = X_OK;
    catLockStat = X_ERROR;
    handle_stat = X_ERROR;
    priority = E_XPRIORITY_NULL;
    catHandle = XCATHANDLE_ILLEGAL;
    progHandle = XPROGHANDLE_ILLEGAL;

	/* NOTE that need to use PSCCA handle and not EPG's since need to change E_XCATALOG_PROP_PRIORITY, and changing
	this property is limited according to the the client who own the catalog handle, and e.g. the value
	PSCCA_VIEWED_PPV_PRIORITY is too high for EPG to change	*/
	if (stat == X_OK) {
        stat = PSCCA_GetHandle(&catHandle);
    }


    if (stat == X_OK) {
        catLockStat = XCATALOG_Lock (catHandle);
        stat = catLockStat;
	}
	if (stat==X_OK)
	{
//        printf("\nCATALOG_FindById From pscca");
        handle_stat=XCATALOG_FindById (catHandle,&progHandle,prog_id);
	}
	if ((handle_stat!=X_OK)&&(stat==X_OK))
		stat=handle_stat;

    /* set expiration time related properties */
#ifdef SUPPORT_OLD_XCA

    if (stat == X_OK){
        stat = CATALOG_SetPropNumberInternal (catHandle,
			progHandle, E_XCATALOG_PROP_DELETION_TIME_ENDED, expirationTime.time, XTRUE);
	}
#endif



    /* Set CA viewed status */
    if (stat == X_OK)
        stat = XCATALOG_GetPropNumber (catHandle,
			progHandle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, (XULONG *) & event_ext_status);
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (catHandle,
			progHandle, E_XCATALOG_PROP_PRIORITY, (XULONG *) & priority);
    }
    /* Viewed PPVs have special priority */
    if (stat == X_OK) {
        if (isViewed == XTRUE) {
            EXT_STAT_SET_CA_VIEWED(event_ext_status);
            priority = PSCCA_VIEWED_PPV_PRIORITY;
        }
        else {
            EXT_STAT_CLR_CA_VIEWED(event_ext_status);
            if (priority == PSCCA_VIEWED_PPV_PRIORITY) {
                priority = E_XPRIORITY_MID;
            }
        }
        stat = CATALOG_SetPropNumberInternal (catHandle,
			progHandle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, event_ext_status, XTRUE);

    }

	/* calculate new expiration date, only after setting ca viewed property */
	if (stat == X_OK)
	{
		stat = XCATALOG_CalculateExpirationDate(catHandle, progHandle);
	}

	if (handle_stat==X_OK)
        handle_stat=XCATALOG_FreeProgramHandle (catHandle,progHandle);
	if ((handle_stat!=X_OK)&&(stat==X_OK))
		stat=handle_stat;

    /*unlock catalog*/
    if (catLockStat == X_OK)
        catLockStat = XCATALOG_Unlock (catHandle);
    if ((catLockStat != X_OK) && (stat == X_OK))
        stat = catLockStat;
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PsccaGetProgramInfo (PPVMAN_ID ppvManId,
									 XTIME *expirationTime,
									 XBOOL *isViewed)
/*!<
  \Description: Get program information from ppv manager db
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(PsccaGetProgramInfo)

    XSTATUS stat;     /*function status*/
    XSTATUS ppvManStat;  /* status of ppv manager handle */
    XULONG tempNum;    /* temp variable for DB access */
    PPVMAN_HANDLE ppvManHandle; /* ppv manager handle */
   XPPVMAN_LIST_HANDLE ppvman_list_handle;

    stat = X_OK;
    ppvManStat = X_ERROR;

	stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);
    /* Find entry in ppv manager interface */
    if (stat == X_OK) {
        ppvManStat = PPVMAN_FindById (ppvman_list_handle, ppvManId, &ppvManHandle);
        stat = ppvManStat;
    }

    /* Read properties */
    if (stat == X_OK) {
        stat = PPVMAN_GetPropNumber (ppvman_list_handle, ppvManHandle,
			E_PPVMAN_PROP_IS_VIEWED, &tempNum);
        *isViewed = (XBOOL)tempNum; /* E_PPVMAN_PROP_IS_VIEWED property is actualy boolean */
    }

    if (stat == X_OK) {
        expirationTime->milli = 0;
        stat = PPVMAN_GetPropNumber (ppvman_list_handle, ppvManHandle,
			E_PPVMAN_PROP_EXPIRATION_TIME, &(expirationTime->time));
    }

    /* release handle */
    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PsccaGetProgramCaHandle (PPVMAN_ID ppvManId,
										 XDATA *xcaHandle)
/*!<
  \Description: Get record handle from ppv manager db
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(PsccaGetProgramCaHandle)

    XSTATUS stat;     /*function status*/
    XSTATUS ppvManStat;  /* status of ppv manager handle */
    PPVMAN_HANDLE ppvManHandle; /* ppv manager handle */
   XPPVMAN_LIST_HANDLE ppvman_list_handle;

    stat = X_OK;
    ppvManStat = X_ERROR;

	stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);

    /* Find entry in ppv manager interface */
    if (stat == X_OK) {
        ppvManStat = PPVMAN_FindById (ppvman_list_handle, ppvManId, &ppvManHandle);
        stat = ppvManStat;
    }
    /* Read information */
    if (stat == X_OK) {
        stat = PPVMAN_GetPropData (ppvman_list_handle, ppvManHandle,
			E_PPVMAN_PROP_CA_SERV_DATA, xcaHandle);
    }
    /* release handle */
    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PSCCA_GetHandle (XCATHANDLE *catHandle)
/*!<
  \Description: Get handle to catalog
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(PSCCA_GetHandle)

    XSTATUS stat;

    stat = X_OK;

    stat = CATALOG_GetInternalHandle (catHandle);

    return stat;
}

/* Synchronize ppv manager db and psc catalog */
PRVFUNC XSTATUS PsccaSynchronizeDb (void)
{
    XDEBUG_DEFINE_FUNC(PsccaSynchronizeDb)

    XCATHANDLE	cat_handle;
    XPROGHANDLE	prog_handle; /*program handel*/
    int size;					/*num of items in catalog*/
    int i;					/*index in catalog*/
    XSTATUS stat = X_OK;			/*function status*/
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XBOOL	is_RB = XFALSE;

    if (stat == X_OK) {
        stat = PPVMAN_RefreshProgramsCounter();
    }
    if (stat == X_OK) {
        stat = PSCCA_GetHandle(&cat_handle);
    }
    /* lock catalog */
    if (stat == X_OK)
        cat_lock_stat = XCATALOG_Lock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;
    /*get num items*/
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems (cat_handle, (XULONG *) & size);
    /* for each program check if ca related */
    if (stat == X_OK) {
        for (i = 0;i < size;i++) {
            handle_stat = X_ERROR;
            /*get program handle*/
            if (stat == X_OK)
                handle_stat = XCATALOG_GetItem (
					cat_handle, &prog_handle, i);
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
            /* Synchronize one program */
            if (stat == X_OK) {
                stat = PsccaSynchronizeProgram (cat_handle, prog_handle);
            }
            /* Ignore cases when ca info not yet available */
            if (stat == PPVMAN_ERR_NOT_CA_INITIALIZED) {
                stat = X_OK;
            }
            /* If synchronization failed for some reason - remove entry from DB */
            if ((stat != X_OK) && (handle_stat == X_OK)) {

				//fix for edge case
				stat = CATALOG_IsReviewBufferItem (cat_handle, prog_handle, &is_RB) ;
				if ((stat == X_OK) && (is_RB) ){
					CATALOG_SetIsReviewBuffer(cat_handle, prog_handle,XPVR_RB_HANDLE_ILLEGAL,XFALSE);

				}

                /* No need to change index since deleted items are not filtered out */
                XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);
                stat = CATALOG_CommitDeleteItemInternal(cat_handle,
					prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_CANCEL_SRB |
					E_DEL_STRATEGY_DELETE_CONTENT);

                /* Programs will probably not be recording or
					in playback at this init stage. */
                if ((stat == W_CATALOG_WAIT_STOP_RECORD) ||
					(stat == W_CATALOG_WAIT_STOP_PLAY) ||
					(stat == XCATALOG_WARN_WAIT_STOP_CONVERSION)) {

                    stat = X_OK;
                }
            }
            /*free program handle*/
            if (handle_stat == X_OK)
                handle_stat = XCATALOG_FreeProgramHandle (
					cat_handle, prog_handle);
            if ((handle_stat != X_OK) && (stat == X_OK))
                stat = handle_stat;
        } /*for*/
    } /*if lock*/
    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PsccaSynchronizeProgram (XCATHANDLE catHandle,
										 XPROGHANDLE progHandle)
/*!<
  \Description: Synchronize matching entry in ppv manager db - if exists
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(PsccaSynchronizeProgram)

    XSTATUS stat;
    XSTATUS ppvManStat;
    PPVMAN_ID ppvManId;
    PPVMAN_HANDLE ppvManHandle;
    XTIME expirationTime;
    XBOOL isViewed;
    XPROGRAM_ID progId;
    XPPVMAN_LIST_HANDLE ppvman_list_handle;

    stat = X_OK;
    ppvManStat = X_ERROR;
    ppvManId = PPVMAN_ILLEGAL_ID;
	progId = XPROGRAM_ID_ILLEGAL;

    stat = PPVMAN_GetInternalHandle(&ppvman_list_handle);

    /* Obtain ppv manager id of program */
    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (catHandle,
			progHandle, E_XCATALOG_PROP_PPVMAN_ID, &ppvManId);
    }
    if (ppvManId == PPVMAN_ILLEGAL_ID) {
        return stat;
    }
    /* Increase ppv manager program counter */
    if (stat == X_OK) {
        ppvManStat = PPVMAN_FindById (ppvman_list_handle, ppvManId, &ppvManHandle);
        stat = ppvManStat;
    }
    if (stat == X_OK) {
        stat = PPVMAN_AddProgramRef (ppvman_list_handle, ppvManHandle);
    }
    if (ppvManStat == X_OK) {
        ppvManStat = PPVMAN_FreeHandle (ppvManHandle);
    }
    /* Synchronize program Info */
    if (stat == X_OK) {
        stat = PsccaGetProgramInfo (ppvManId, &expirationTime, &isViewed);
    }
    if (stat == X_OK) {
		stat = XCATALOG_GetProgramId(catHandle,progHandle,&progId);
    }
    if (stat == X_OK) {
        stat = PSCCA_UpdateProgram (progId, expirationTime, isViewed);
    }

    return stat;
}


