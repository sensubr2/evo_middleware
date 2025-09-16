/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	catalog upgrade module
							management of upgrade between catlaog versions.

  ===========================================================================
  VSS file:    $Workfile: ctlg_upgrade.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 05/06/07 19:47 $    $Modtime: 05/06/07 19:47 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */


/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "series.h"
#include "xca.h"
#include "pscca.h"
#include "ppvman.h"
#include "rb.h"
#include "pvr.h"
#include "event.h"
#include "ctlg_wl.h"
#include "ctlg_upgrade.h"
#include "plugin_ipvod.h"
#include "plugin_collapse.h"
#include "plugin_pdl.h"
#include "plugin_pullvod.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Whether to update manual record items, after boot.*/
static XBOOL Is_UpdateLinkManualRec = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS CATALOG_UpdateNewVersionCp65ManRec (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersionDST (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersionSL (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersion2SR (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersionPhase4 (void);

#ifdef RECORD_EXTENSIONS
PRVFUNC XSTATUS CATALOG_UpdateNewVersionExtensions (void);
#endif

PRVFUNC XSTATUS CATALOG_UpdateNewVersionHD (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersionHPF1 (void);

PRVFUNC XSTATUS CATALOG_UpdateOldVersionHPF1 (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersionPVOD (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersionOrchid (void);

PRVFUNC XSTATUS CATALOG_UpdateNewVersionIpVod (void);

PRVFUNC XSTATUS CATALOG_UpdateLinkManualRec (void);



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_UpdateVersion(_in_ XUCHAR currentVersion,
									  _in_ XUCHAR prevVersion,
									  _in_ XBOOL is_Bridge)
{
	XDEBUG_DEFINE_FUNC(CATALOG_UpdateVersion)
	XSTATUS	stat = X_OK;

    /* SARA_: Perhaps this belongs to a different function. */
    if( (is_Bridge == XTRUE) &&	(Is_UpdateLinkManualRec == XFALSE) ){
		stat = CATALOG_UpdateLinkManualRec();
		XERR_GO(stat == XSTATUS_OK);
		Is_UpdateLinkManualRec = XTRUE;
    }

    if (prevVersion <= XTV_CP065_MAN_REC_VERSION_NUMBER){
		stat = CATALOG_UpdateNewVersionCp65ManRec();
		XERR_GO(stat == XSTATUS_OK);
	}

	/* Since this upgrade might happen after the initial
		run we need to use a different version number.	*/
    if( (prevVersion <= XTV_CP065_MAN_REC_VERSION_NUMBER) ||
		(prevVersion == XTV_NO_DST_VERSION_NUMBER) )
	{	/* ignore dst stat since this problem will happen only in very old versions	*/
        CATALOG_UpdateNewVersionDST();
	}

    if (prevVersion <= XTV_RB_VERSION_NUMBER){
		stat = CATALOG_UpdateNewVersionSL();
		XERR_GO(stat == XSTATUS_OK);
	}
    if (prevVersion <= XTV_SL_VERSION_NUMBER){
		stat = CATALOG_UpdateNewVersion2SR();
		XERR_GO(stat == XSTATUS_OK);
	}

    if (prevVersion <= XTV_2SR_VERSION_NUMBER){
		stat = CATALOG_UpdateNewVersionPhase4();
		XERR_GO(stat == XSTATUS_OK);
	}
#ifdef RECORD_EXTENSIONS
	/* code in the function below should be added to the version with record extensions */
	if (prevVersion <= (XTV_PHASE4_VERSION_NUMBER)){
		stat = CATALOG_UpdateNewVersionExtensions();
		XERR_GO(stat == XSTATUS_OK);
    }
#endif

    if (prevVersion < XTV_HD_VERSION_NUMBER){
		stat = CATALOG_UpdateNewVersionHD();
		XERR_GO(stat == XSTATUS_OK);
    }

    if (prevVersion < XTV_HPF1_VERSION_NUMBER){
        stat = CATALOG_UpdateNewVersionHPF1();
		XERR_GO(stat == XSTATUS_OK);
    }

	/* code for supprting rollback from future version */
    if (prevVersion > XTV_HPF1_VERSION_NUMBER){
        CATALOG_UpdateOldVersionHPF1(); /* always we want OK. */
    }

	if (prevVersion < (XTV_PVOD_VERSION_NUMBER)){
		stat = CATALOG_UpdateNewVersionPVOD();
		XERR_GO(stat == XSTATUS_OK);
	}

	if (prevVersion < (XTV_ORCHID_VERSION_NUMBER)){
		stat = CATALOG_UpdateNewVersionOrchid();
		XERR_GO(stat == XSTATUS_OK);
	}

	if (prevVersion < (XTV_IP_VOD_VERSION_NUMBER)){
		stat = CATALOG_UpdateNewVersionIpVod();
		XERR_GO(stat == XSTATUS_OK);
	}

	XDEBUG_EXIT_POINT;
    return CATALOG_DEBUG_RETURN(stat);
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_setOrchidPropFlags(void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_setOrchidPropFlags)
	XSTATUS stat = X_OK;

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_EVENT_BOOKING_STATUS,E_PROP_VIRTUAL);
	}		

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_RB_BOOKING_STATUS,E_PROP_COMMIT_SORT | E_PROP_PSC_UPDATE_NEEDED);
	}		

	/* E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS is currently handled only by PSCLight code and not by XCATALOG. */
	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS,E_PROP_NOT_IMPLEMENTED);
	}	

	if(stat == X_OK){
		stat = CATALOG_setPropFlags(E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,E_PROP_COMMIT_SORT | E_PROP_COMMIT_FILTER);
	}	

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_updateBookingStatusProps(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
{
	XDEBUG_DEFINE_FUNC(CATALOG_updateBookingStatusProps)
	XSTATUS stat = X_OK;
	XULONG	booking_stat = E_XEVENT_STAT_ILLEGAL;
	XULONG	internal_record_stat = E_INTERNAL_REC_NONE;
	/* paramters to calculate & set to DB */
	XBOOL	is_failed = XFALSE;
	XULONG	content_stat = E_XCONTENT_STATUS_ILLEGAL;
	XULONG  record_booking_stat = E_XRECORD_BOOKING_STATUS_ILLEGAL;
	XULONG  remind_booking_stat = E_XREMINDER_BOOKING_STATUS_ILLEGAL; 

	/* if one of the properties: E_XCATALOG_PROP_EVENT_STATUS, 
								 E_XCATALOG_PROP_RB_BOOKING_STATUS,
								 E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,	
		was changed, we recalculate the new booking properties */

	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_BOOKING_STATUS, 
			&booking_stat);
	}

	if(stat == X_OK){
		stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, 
			&internal_record_stat);
	}

	if(stat == X_OK){
		CATALOG_GetNewScheduledEventStatus(booking_stat, internal_record_stat, &is_failed,
										   &content_stat, &record_booking_stat, &remind_booking_stat);
	}

	/* set calculated values to DB */
	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_FAILED,is_failed,XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS, content_stat, XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_RECORD_BOOKING_STATUS, record_booking_stat, XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_REMINDER_BOOKING_STATUS, remind_booking_stat, XFALSE);
	}

	XDEBUG_LOW_REPORT_7(XDEBUG_LABU_MSG_FLAG ,
		"HandleBookingPropertyUpdate:prog_handle:%d,booking:%d,internal_rec:%d,record_booking:%d,content:%d,remind_booking:%d,is_failed:%d \n",
		prog_handle,booking_stat,internal_record_stat, record_booking_stat,content_stat,remind_booking_stat,is_failed);

	return stat;
}
#if defined (XTVSER_FEATURE_BDL)

PUBFUNC XSTATUS CATALOG_updateBDLProperties(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(CATALOG_updateBDLProperties)
	XSTATUS stat = X_OK;

				stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, XFALSE, XFALSE);
				if( stat == X_OK)
					{
						stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE, 0, XFALSE); 	
					}
				if( stat == X_OK)
					{
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_LAST_TRANMISSION_TIME, 0, XFALSE); 	
					}
				if( stat == X_OK)
					{
				stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DATA_CONTENT, XFALSE, XFALSE); 	
					}
				if( stat == X_OK)
					{
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CE_POSITION_IN_TE, 0, XFALSE); 	
					}
				if( stat == X_OK)
					{
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BDL_MGR_STATUS, 0, XFALSE); 	
					}
				if( stat == X_OK)
					{
				
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY, 0, XFALSE); 	
					}
	return stat;
	
}
#endif /* XTVSER_FEATURE_BDL*/

PUBFUNC XSTATUS CATALOG_updateCompDeviceProps(XCATHANDLE cat_handle,
												 XPROGHANDLE prog_handle)
{

	XDEBUG_DEFINE_FUNC(CATALOG_updateCompDeviceProps)
	XSTATUS stat = X_OK;

	X_SERVICE_TYPE default_service = E_XSERVICE_ALL_TYPES;
	


	stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, 
			E_XCATALOG_PROP_SERVICE_TYPE, (XULONG)default_service,XFALSE);
	
	
	if (stat == X_OK)
			{
				 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_RECORDING_SHAREABLE, XFALSE, XFALSE);
						
			}
	if (stat == X_OK)
			{
				stat = CATALOG_SetPropStringInternal(cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_DEVICE, (XUCHAR *)"",XFALSE);
			}
	if(stat == X_OK)
			{
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME, (XULONG)0,XFALSE);
			}
	if(stat == X_OK)
			{
				stat= CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SYSTEM_SHAREABLE, XFALSE,XFALSE);
			}
	if(stat == X_OK)
			{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_OFFER_ID, (XULONG)0,XFALSE);
			}
	if(stat == X_OK)
			{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,  E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,0,XTRUE);
			}
	
	return stat;
	
}

/*===========================================================================================
                  PRIVATE FUNCTIONS
===========================================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionCp65ManRec(void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionCp65ManRec)

    XSTATUS stat = X_OK;
    XSTATUS handle_stat = X_ERROR; /*program handle status*/
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE checked_prog_handle = XPROGHANDLE_ILLEGAL;/*program handle*/
    XULONG i = 0, num = 0; /*searching on catalog*/
    XBOOL is_strategy_record = XFALSE; /* is booking strategy is record*/
    XULONG size = 0;
    XEVENT_STATUS event_status = (XEVENT_STATUS)0; /*event status*/
    XULONG rentalPeriod = 0;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle,
			&checked_prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        /* update program size */
        if(stat == X_OK){
                stat = XCATALOG_GetPropBool (cat_handle, checked_prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
        }

        if (stat == X_OK)

            stat = XCATALOG_GetPropNumber (cat_handle,
				checked_prog_handle, E_XCATALOG_PROP_EVENT_STATUS,
				(XULONG *) & event_status);

        if (stat == X_OK && (is_strategy_record == XTRUE)) {
            if (stat == X_OK)

                stat = XCATALOG_GetPropNumber (
					cat_handle, checked_prog_handle,
					E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG *) & size);

            if ((stat == X_OK) && (size == 0))	/* NEW_SPACE_AVE */
            {
                if (event_status == E_XEVENT_STAT_RECORDED ||
					event_status == E_XEVENT_STAT_PARTIAL_RECORDED)
                {

                    stat = CATALOG_GetProgramSizeInKB (
						cat_handle, checked_prog_handle, &size);

                    if (stat == X_OK) {

                        stat = CATALOG_SetPropNumberInternal (
							cat_handle, checked_prog_handle,
							E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG)size, XTRUE);

                        XDEBUG_HIGH_REPORT_2(0u,"ITEM #%d UPDATE PROGRAM SIZE KB TO %u \n",
							i, size);

                    }
                }
            }
        }

        /* update rental period */
        if (stat == X_OK)

            stat = XCATALOG_GetPropNumber (cat_handle,
				checked_prog_handle, E_XCATALOG_PROP_RENTAL_PERIOD,
				(XULONG *) & rentalPeriod);

        if (stat == X_OK && rentalPeriod == 24*SEC_PER_HOUR)	/* NEW_SPACE_AVE */
        {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				checked_prog_handle, E_XCATALOG_PROP_RENTAL_PERIOD,
				(XULONG)30 * SEC_PER_HOUR, XTRUE);

            XDEBUG_HIGH_REPORT_1(0u,"ITEM #%d UPDATE RENTAL PERIOD TO 30 \n", i);
        }

        /* update new properties */
        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				checked_prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG) 0, XTRUE);

        if (stat == X_OK)

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				checked_prog_handle, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, (XULONG)0,
				XTRUE);

        XDEBUG_HIGH_REPORT_1(0u,"ITEM #%d SET E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY & Manual_Record_Frequency \n", i);

        /*free program handle*/
        if (handle_stat == X_OK)

            handle_stat = XCATALOG_FreeProgramHandle (
				cat_handle, checked_prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
    }

    if (num > 0)
        XDEBUG_HIGH_REPORT_1(0u,"TOTAL SIZE = %d	\n", num);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionDST (void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionDST)

    XSTATUS stat = X_OK;
    XSTATUS	handle_stat = X_ERROR; /* program handle status */
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE checked_prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
    XTIME	start_time = XTIME_NULL;		/*program start time*/
    XULONG i = 0, num = 0; /* searching on catalog */
    XBOOL	is_DST = XFALSE;
    X_EXT_FLAGS	ext_flags = 0;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle,
			&checked_prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        if (stat == X_OK) {
            start_time.milli = 0;
			/* May be in the future it is better to change to E_XCATALOG_PROP_START_TIME_EXTENDED */
            stat = XCATALOG_GetPropNumber (cat_handle,
				checked_prog_handle, E_XCATALOG_PROP_START_TIME, (XULONG *) & (start_time.time));

        }

        if (stat == X_OK) {
            stat = TDATE_GetDST(start_time, &is_DST);
        }

        if (stat == X_OK)

            stat = XCATALOG_GetPropU8 (cat_handle,
				checked_prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, & ext_flags);

        if (stat == X_OK) {
            if (is_DST) {
                EXT_FLAGS_SET_DST(ext_flags);
            }
            else {
                EXT_FLAGS_CLR_DST(ext_flags);
            }
            if (stat == X_OK)

                stat = CATALOG_SetPropNumberInternal (
					cat_handle, checked_prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY,
					(XULONG)ext_flags, XTRUE);

        }

        XDEBUG_HIGH_REPORT_2(0u,"ITEM #%d SET is_DST=%d\n", i, is_DST);

        /* free program handle */
        if (handle_stat == X_OK)

            handle_stat = XCATALOG_FreeProgramHandle (
				cat_handle, checked_prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
    }

    if (num > 0)
        XDEBUG_HIGH_REPORT_1(0u,"TOTAL SIZE = %d	\n", num);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionSL (void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionSL)

    XSTATUS stat = X_OK;
    XSTATUS	handle_stat = X_ERROR; /* program handle status */
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL; /* program handle */
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;
    XULONG i = 0, num = 0; /* searching on catalog */
    XBOOL is_strategy_record = XFALSE;
    XBOOL is_strategy_remind = XFALSE;
    XBOOL is_strategy_link = XFALSE;
    XUCHAR file_name[XFILE_NAME_MAX_LEN];
    E_INTERNAL_REMIND remind_stat = E_INTERNAL_REM_NONE;
    XCLIENT_ID defaultClientID = XCLIENT_ILLEGAL_ID;
    XULONG deletion_time = XCATALOG_EXP_DATE_DEFAULT;
    XBOOL is_ppv = XFALSE;
    X_EXT_FLAGS ext_flags = 0;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {
        remind_stat = E_INTERNAL_REM_NONE;

        handle_stat = XCATALOG_GetItem (cat_handle,
			&prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
        /* Update previous reminders to have XTV_REMIND flag */
        if (stat == X_OK) {
            stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD, &is_strategy_record);
        }

	if(stat == X_OK){
            stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND, &is_strategy_remind);
        }

	XDEBUG_HIGH_REPORT_1(0u,"before changes: item #%d",i);
        CATALOG_DEBUG_PRINT_EVENT_STRATEGY_STRING(cat_handle,prog_handle);

        if ((stat == X_OK) && (is_strategy_record == XFALSE)) {
            is_strategy_remind = XTRUE;
            remind_stat = E_INTERNAL_REM_TO_REMIND;
        }
        /* Set client id to default */
	    if (stat == X_OK)
		{
		    stat = XCLIENT_FindByName((XUCHAR*)(XCLIENT_DEFAULT_CLIENT_NAME), &defaultClientID);
		}
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, defaultClientID, XTRUE);
        }

        /* Set series defaults */
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_CLIENT_BITS, 0, XTRUE);

        }
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_SERIES_ID, SER_DEF_ID_NUMBER, XTRUE);

        }

        /* Set file name defaults */
        if (stat == X_OK) {

            stat = CATALOG_SetPropStringInternal(cat_handle,
				prog_handle, E_XCATALOG_PROP_FILE_NAME, (XUCHAR *)"", XTRUE);

        }
        if ((stat == X_OK) && (EVENT_IsRecorded(cat_handle, prog_handle))) {

            stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);
            if (stat == X_OK)
                stat = CATALOG_ConvertProgramIdToFileName(prog_id, file_name);
            if (stat == X_OK)
            stat = CATALOG_SetPropStringInternal(cat_handle,
				prog_handle, E_XCATALOG_PROP_FILE_NAME, file_name, XTRUE);

        }

        /* Set reminder internal status */
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, remind_stat, XTRUE);

        }
        if (stat == X_OK) {
                stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,XFALSE,XTRUE);
        }
        if (stat == X_OK) {
            stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND, is_strategy_remind,XTRUE);
	}

	if(stat == X_OK){
		stat = XCATALOG_GetPropBool (cat_handle, prog_handle,E_XCATALOG_PROP_STRATEGY_LINK, &is_strategy_link);

	if ((is_strategy_link == XTRUE) && (EVENT_InActualRecordingState(cat_handle, prog_handle))) {
                XDEBUG_ERROR_1(0u,"PSC NEW VERSION SL updated linked 0x%x\n", stat);
                stat = X_OK;
            }
        }

        if (stat == X_OK) {

            stat = CATALOG_IsPPVItem(cat_handle,
				prog_handle, &is_ppv);

        }
        if (stat == X_OK) {

            if (is_ppv) {

                stat = XINFO_Read_Prop_Num(cat_handle, prog_handle,
					E_XCATALOG_PROP_DELETION_TIME_ENDED, &deletion_time);

            }
            else {
                deletion_time = XCATALOG_EXP_DATE_DEFAULT;
            }
        }

        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_EXPIRATION_TIME, deletion_time, XTRUE);

        }
        /* When updating from previous version,
		we assume all programs have info available */
        if (stat == X_OK) {

            stat = XCATALOG_GetPropU8 (cat_handle,
				prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, & ext_flags);

        }
        EXT_FLAGS_SET_INFO_AVAILABLE(ext_flags);
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XTRUE);

        }

        XDEBUG_HIGH_REPORT_2(0u,"after changes: item #%d, prog_handle=%d\n",
			i, prog_handle);
		CATALOG_DEBUG_PRINT_EVENT_STRATEGY_STRING(cat_handle,prog_handle);

        /* If handle was received but update failed for some reason,
		then remove that entry. */
        if ((handle_stat == X_OK) && (stat != X_OK)) {

            XDEBUG_ERROR_3(0u,"PSC NEW VERSION SL: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

            XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);

            stat = CATALOG_CommitDeleteItemInternal(cat_handle,
				prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);

        }
        /* free program handle */
        if (handle_stat == X_OK)

            handle_stat = XCATALOG_FreeProgramHandle (
				cat_handle, prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersion2SR (void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersion2SR)

    XSTATUS stat;
    XSTATUS	handle_stat = X_ERROR; /* program handle status */
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XDATA data;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
    XULONG i = 0, num = 0; /* searching on catalog */
	XULONG temp_ca_length = 0;
    XUSHORT ca_length = 0;
    XCA_HANDLE_TYPE xca_handle;


    stat = X_OK;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle,
			&prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG) 0,
				XTRUE); /*RB_SAVE - Duration from start RB to last
						stop Rec\set save RB to off*/
        }
        if (stat == X_OK) {
			/* RB_SAVE - Duration from start RB to last stop Rec\set save RB to off */
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG) XDURATION_MAX, XTRUE);
        }
        if (stat == X_OK) {

            /* RB_SAVE - End review buffer Recording Duration point in the specific event */
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_RB_END_TIME_EVENT, (XULONG) 0, XTRUE);

        }
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, (XULONG) 0, XTRUE);

        }

        /* Initialize ppv manager id to illegal value */
        if (stat == X_OK) {

            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_PPVMAN_ID, PPVMAN_ILLEGAL_ID, XTRUE);

        }
        if (stat == X_OK) {

            stat = XINFO_Read_Prop_Num (cat_handle, prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, & temp_ca_length);
			
			ca_length = temp_ca_length;

        }
        if ((stat == X_OK) && (ca_length > 0)) {
            /* Add new entry to ppv manager db for that event */
            data.data = xca_handle.ca_info;
			XDEBUG_ASSERT(ca_length<=XCA_SERV_DATA_MAX_LEN);
			data.length = ca_length;
            xca_handle.ca_info_length = ca_length;

            stat = XINFO_Read_Prop_Data (cat_handle, prog_handle,
				E_XCATALOG_PROP_CA_SERV_DATA, &data);

            if (stat == X_OK) {

                stat = PSCCA_AddItem (cat_handle,
					prog_handle, xca_handle);

            }

            XDEBUG_HIGH_REPORT_3(0u,"PSC NEW VERSION 2SR: updated ppv entry: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

        }
        /* If handle was received but update failed for some reason,
		then remove that entry. */
        if ((handle_stat == X_OK) && (stat != X_OK)) {

            XDEBUG_ERROR_3(0u,"PSC NEW VERSION 2SR: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

            XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);

            stat = CATALOG_CommitDeleteItemInternal(cat_handle,
				prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);

        }
        /* free program handle */
        if (handle_stat == X_OK)

            handle_stat = XCATALOG_FreeProgramHandle (
				cat_handle, prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
    } /* for (i=0...) */
    XDEBUG_ERROR_3(0u,"PSC NEW VERSION 2SR: prog_handle=%d, index=%d, stat=0x%x\n",
		prog_handle, i, stat);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionPhase4 (void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionPhase4)

    XSTATUS stat;
    XSTATUS	handle_stat = X_ERROR; /* program handle status */
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
    XULONG i = 0, num = 0; /* searching on catalog */
	XTIME local_time = XTIME_NULL;  /* start time or record time - for setting local time values*/
    X_EXT_FLAGS	ext_flags = 0;   /* for checking the DST flag */
	MW_EVENT_REF mw_event_ref;
	XLOCATOR_EVENT locatorEvent;
	XBOOL is_ext_init = XFALSE;

    stat = X_OK;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle,
			&prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        if (stat == X_OK) {
			/* RB_SAVE - Duration from start RB to beginning of event */
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET, (XULONG) XDURATION_MAX, XTRUE);
        }
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_END_OFFSET,
					(XULONG) XDURATION_MAX, XTRUE);	/*RB_SAVE - Duration from start recording to end EIT of the event*/
		}
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_START_OFFSET,
					(XULONG) XDURATION_MAX, XTRUE);	/*RB_SAVE - Duration from start recording to start SKEVT of the event*/
		}
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_SCHEDULED_END_OFFSET,
					(XULONG) XDURATION_MAX, XTRUE);	/*RB_SAVE - Duration from start recording to end SKEVT of the event*/
		}

        if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION, (XULONG) XDURATION_MAX,
													XTRUE);
        }
        if (stat == X_OK) {
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_DELETE_STRATEGY, (XULONG) 0, XTRUE);

        }
/* Support backward compatability for OLD_STYLE_XINFO properties */
		if (stat == X_OK){
			stat = XCATALOG_GetPropShort (cat_handle,
				prog_handle, E_XCATALOG_PROP_RESERVED_1, &(mw_event_ref.event_id));
		}
#ifndef XTVSER_CONFIG_PROJECT_MOR
		mw_event_ref.service_ref.flags = (XUSHORT)XLOCATOR_FLAGS_NONE;
		if (stat == X_OK){
			stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_RESERVED_2,(XULONG *) &(mw_event_ref.service_ref.channel_key));
		}
		if (stat == X_OK){
			stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_RESERVED_3,(XULONG *) &(mw_event_ref.service_ref.svl_id));
		}
#endif

		if (stat == X_OK){
			stat = XMW_LOCATOR_EVENT_Make(XTRUE,mw_event_ref,&locatorEvent);
		}

		if (stat == X_OK){
			stat = CATALOG_SetEventRef (cat_handle,prog_handle,locatorEvent);
		}
/* End: Support backward compatability for OLD_STYLE_XINFO properties */

		if (stat == X_OK){
				stat = XCATALOG_IsPropInitialized(cat_handle,
					prog_handle, E_XCATALOG_PROP_COPY_INDEX,&is_ext_init);
		}
		if ((stat == X_OK) && !is_ext_init){
			    stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_COPY_INDEX, XCATALOG_COPY_INDEX_DEFAULT,XTRUE);
		}

		/* set local start time value */
        if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_START_TIME, &(local_time.time));

        }
        if (stat == X_OK) {
            stat = XCATALOG_GetPropU8 (cat_handle,
				prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, & ext_flags);
        }
		/* set according to DST flag - time zone information is not available at this point so we rely on that flag */
        if (stat == X_OK) {
			if (EXT_FLAGS_IS_DST(ext_flags) == XTRUE) {
                stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_LOCAL_START_TIME, local_time.time + (1 * MILI_PER_HOUR), XTRUE);
			} else {
                stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_LOCAL_START_TIME, local_time.time, XTRUE);
			}
        }
#ifndef ROLLBACK_SUPPORT
		/* set local record time value */
        if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle,
				prog_handle, E_XCATALOG_PROP_RECORD_TIME, &(local_time.time));

        }
		/* set according to DST flag - time zone information is not available at this point so we rely on that flag */
        if (stat == X_OK) {
			/* if the record time is 0 it means it wasn't set, so no need to add DST offset  */
			if ((EXT_FLAGS_IS_DST(ext_flags) == XTRUE) && (local_time.time != 0)) {
                stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_LOCAL_RECORD_TIME, local_time.time + (1 * MILI_PER_HOUR), XTRUE);
			} else {
                stat = CATALOG_SetPropNumberInternal (cat_handle,
					prog_handle, E_XCATALOG_PROP_LOCAL_RECORD_TIME, local_time.time, XTRUE);
			}
        }
#endif
		if (stat == X_OK)
		{
            stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_DISK_QUOTA_ID, XQUOTA_ID_DEFAULT, XTRUE);
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, XFALSE, XTRUE);
		}
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MULTI_PART, XFALSE, XTRUE);
		}
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, XFALSE, XTRUE);
		}



        /* If handle was received but update failed for some reason,
		then remove that entry. */
        if ((handle_stat == X_OK) && (stat != X_OK)) {

            XDEBUG_ERROR_3(0u,"PSC NEW VERSION phase 4: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

            XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);

            stat = CATALOG_CommitDeleteItemInternal(cat_handle,
				prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);

        }
        /* free program handle */
        if (handle_stat == X_OK)

            handle_stat = XCATALOG_FreeProgramHandle (
				cat_handle, prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
    } /* for (i=0...) */
    XDEBUG_ERROR_3(0u,"PSC NEW VERSION phase 4: prog_handle=%d, index=%d, stat=0x%x\n",
		prog_handle, i, stat);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;

}
#ifdef RECORD_EXTENSIONS
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionExtensions (void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionExtensions)

    XSTATUS stat;
    XSTATUS	handle_stat = X_ERROR; /* program handle status */
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
    XULONG i = 0, num = 0; /* searching on catalog */
	XTIME time = XTIME_NULL;  /* start time or record time - for setting local time values*/

    stat = X_OK;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++)
	{

        handle_stat = XCATALOG_GetItem (cat_handle,
			&prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        if (stat == X_OK)
		{
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_START_TIME_EXTENSION, (XULONG) 0, XTRUE);
        }
        if (stat == X_OK)
		{
            stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_END_TIME_EXTENSION, (XULONG) 0, XTRUE);
        }

		/* If handle was received but update failed for some reason,
		then remove that entry. */
        if ((handle_stat == X_OK) && (stat != X_OK)) {

            XDEBUG_ERROR_3(0u,"PSC NEW VERSION phase 4: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

            XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);

            stat = CATALOG_CommitDeleteItemInternal(cat_handle,
				prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);

        }
        //free program handle
        if (handle_stat == X_OK)

            handle_stat = XCATALOG_FreeProgramHandle (
				cat_handle, prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

    } /* for (i=0...) */
    XDEBUG_ERROR_3(0u,"PSC NEW VERSION EXTENSIONS: prog_handle=%d, index=%d, stat=0x%x\n",
		prog_handle, i, stat);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;

}
#endif
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionHD (void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionHD)

    XSTATUS stat = X_OK;
    XSTATUS item_stat = X_OK;
    XSTATUS	handle_stat = X_ERROR; //program handle status
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;//program handle
    XULONG i = 0, num = 0; //searching on catalog

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK)
        stat = cat_lock_stat = XCATALOG_Lock (cat_handle);

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; i < num ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat; //keep the error in stat (the func returned value)

        if (handle_stat != X_OK)
            continue;

        item_stat = X_OK;
        //reset the new props:
        item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_STREAM_ENCODING_TYPE, (XULONG)XSTREAM_ENCODING_TYPE_UNDEF, XTRUE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG)XSTREAM_DEFINITION_TYPE_UNDEF, XTRUE);

        /* If handle was received but update failed for some reason,
        then remove that entry. */
        if (item_stat != X_OK) {
            if (stat == X_OK)
                stat = item_stat; //keep the error in stat (the func returned value)

            XDEBUG_ERROR_3(0u,"PSC NEW VERSION HD: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
                prog_handle, i, stat);

            XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);

            CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
        }

        //free program handle
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat; //keep the error in stat (the func returned value)
    } /* for (i=0...) */

    XDEBUG_HIGH_REPORT_1(0u,"finished: stat=%d\n", stat);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionHPF1 (void)
/*!<
  \Description: updatw of new prop in rollforward.
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionHPF1)

    XSTATUS stat;
    XSTATUS	handle_stat = X_ERROR; //program handle status
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;//program handle
    XULONG i = 0, num = 0; //searching on catalog

    stat = X_OK;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle,
			&prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

		/* do here the changes of new prop - to the default values */

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_EVENT_TRACKED, XFALSE, XFALSE);
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, XFALSE, XTRUE);
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_SERVICE_INFO_AVAILABLE, XFALSE, XTRUE);
		}

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, XFALSE, XTRUE);
		}

#ifndef XTV_PROJECT_GETSD_PVR
		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_FED,
				(XULONG)XCATALOG_EXP_DATE_DEFAULT, XTRUE );
		}

#endif /*XTV_PROJECT_GETSD_PVR*/

		if (stat == X_OK) {
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MED,
				(XULONG)XCATALOG_EXP_DATE_DEFAULT, XTRUE );
		}
		if (stat == X_OK) {
     	   stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
        	    E_XCATALOG_PROP_PURCHASE_PACKET_VALID, XFALSE, XTRUE);
    	}

		if (stat == X_OK) {
     	   stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
        	    E_XCATALOG_PROP_IS_RE_PURCHASABLE, XFALSE, XTRUE);
    	}
		if(stat == X_OK) {
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_MULTI_PART, XFALSE, XTRUE);
		}
		if (stat == X_OK) {
     	   stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
        	    E_XCATALOG_PROP_RECALC_EXPIRATION_TIME, XFALSE, XTRUE);
    	}

        /* If handle was received but update failed for some reason,
		then remove that entry. */
        if ((handle_stat == X_OK) && (stat != X_OK)) {

            XDEBUG_ERROR_3(0u,"PSC NEW VERSION phase 4: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

            XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);

            stat = CATALOG_CommitDeleteItemInternal(cat_handle,
				prog_handle, E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);

        }
        /* free program handle */
		if (handle_stat == X_OK){
            handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		}
		if ((handle_stat != X_OK) && (stat == X_OK)){
            stat = handle_stat;
		}
    } /* for (i=0...) */
    XDEBUG_ERROR_3(0u,"PSC NEW VERSION HPF 1: prog_handle=%d, index=%d, stat=0x%x\n",
		prog_handle, i, stat);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);

}


/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateOldVersionHPF1 (void)
/*!<
\Description:  supporting rollback from future versions to this version.
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CATALOG_UpdateOldVersionHPF1)

	XSTATUS stat = X_OK;

	/* delete new RB files */
	if (stat == X_OK) {
		stat = CTLG_WL_DeleteFile((XUCHAR *)"RBS001");
	}
	if (stat == X_OK) {
		stat = CTLG_WL_DeleteFile((XUCHAR *)"RBS002");
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionPVOD(void)
/*!<
  \Description:
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionPVOD)

    XSTATUS stat;
    XSTATUS	handle_stat = X_ERROR; /* program handle status */
    XSTATUS item_stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
    XULONG i = 0, num = 0; /* searching on catalog */
    XBOOKING_STRATEGY default_fg_strategy = 0;  /* default booking strategy. */
	XUCHAR	specialMsgString[MW_MAX_EVENT_SYNOPSIS];
	XBOOL isInitialized = XFALSE;
	XBOOL isManRec = XFALSE;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XBOOL is_tuner_holder = XFALSE; /* get F_E_STRATEGY_TUNER_HOLDER bit */
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */

#ifdef XTV_PROJECT_GETSD_PVR
    XULONG          booking_type=F_XBOOKING_TYPE_UNDEF;
#endif /*XTV_PROJECT_GETSD_PVR*/

#ifdef XTV_PROJECT_DBSSD_PVR
	XULONG booking_type = F_XBOOKING_TYPE_UNDEF;
	XEVENT_STATUS event_status = E_XEVENT_STAT_ILLEGAL;
#endif


    stat = X_OK;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }
    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; i < num ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat; /* keep the error in stat (the func returned value) */

        if (handle_stat != X_OK)
            continue;

        item_stat = X_OK;
        /* reset the new props: */
        item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
            E_XCATALOG_PROP_RECORD_START_GT_OFFSET, (XULONG)XDURATION_MAX, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_RECORD_END_GT_OFFSET, (XULONG)XDURATION_MAX, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_RECORD_START_REX_OFFSET, (XULONG)XDURATION_MAX, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_RECORD_END_REX_OFFSET, (XULONG)XDURATION_MAX, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_RB_ID, (XULONG)RB_ID_ILLEGAL, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_TEMP_CLIENT_ID, (XULONG)XCLIENT_ILLEGAL_ID, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_REMINDER_SHOWN, (XULONG)0, XFALSE);

        if (item_stat == X_OK) {
			item_stat = CATALOG_getDefaultFG (&default_fg_strategy);
		}

		/* For all events, set the default strategy BG or FG */
		/* If the default is FG set the dest id ANY */
		if (item_stat == X_OK) {
			if (STRATEGY_IS_BACKGROUND_RECORDING (default_fg_strategy) == XTRUE){
            	item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                	E_XCATALOG_PROP_FG_DEST_ID, XPVR_DEST_ID_ILLEGAL, XFALSE);

			} else {

				if (item_stat==X_OK) {
					/* check if its a manual record */
					item_stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, &isManRec);
				}
				if (item_stat==X_OK){
					if (isManRec == XTRUE) {

						item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
							E_XCATALOG_PROP_FG_DEST_ID, XPVR_DEST_ID_ILLEGAL, XFALSE);
					}
					else {
						/*isManRec == XFALSE*/
            	item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                	E_XCATALOG_PROP_FG_DEST_ID, XPVR_DEST_ID_ANY, XFALSE);

					}
				}
			}
		}

		if(item_stat == X_OK){

			item_stat = CATALOG_SetPropNumberInternal (cat_handle,
				prog_handle, E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE,(XULONG)E_XCATALOG_NO_ACTION,XFALSE);

		}
	XDEBUG_HIGH_REPORT_2(0u,"event %d, finished: stat=%d\n", prog_handle, stat);
	CATALOG_DEBUG_PRINT_EVENT_STRATEGY_STRING(cat_handle,prog_handle);
        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_RECORD_STATE, (XULONG)E_RECORD_STATE_UNDEF, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_IS_TEMP_BACKGROUND, XFALSE, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED, XFALSE, XFALSE);

        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_PLAYING, XFALSE, XFALSE);


		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID,
			XFALSE, XFALSE);


        if (item_stat == X_OK)
            item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                E_XCATALOG_PROP_IS_EVENT_TRACKED, XFALSE, XTRUE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, XFALSE, XFALSE);

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_IS_EIT_ARRIVED, XFALSE, XFALSE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_XPUSH_PRIORITY, (XULONG)0, XFALSE);

#endif /*XTVSER_CONFIG_PROJECT_SKY_PLUS*/
		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, (XULONG)0, XFALSE);


		
#ifndef DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT
        if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG)F_XPLANNER_FLAGS_PLANNER, XFALSE);

#else /*DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT is defined */

		/* This below piece of code is added because: In DBS SD PVR using xtv4, there are PUSH events 
		  * on the disk. After roll forward, the planner flags of these should be F_XPLANNER_FLAGS_ON_DEMAND_PLANNER.
		  * And the push events that are booked (by xpush module) - they should have planner flags as 
		  * F_XPLANNER_FLAGS_UNDEF because they should not be shown in any screen. For all other events,
		  * the planner flag should be F_XPLANNER_FLAGS_PLANNER.  
		  * CQ 455712 - milindam 23/06/2009
		  */

			/*read the booking type of the event that is on the box*/
			/* note: booking type is used to distinguish push and regular events - */
			if (item_stat == X_OK)
				item_stat = XCATALOG_GetPropNumber(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, &booking_type);
			
			if ((booking_type & F_XBOOKING_TYPE_PUSH) == 0 )
			{	
				/*event is not push */
				if (item_stat == X_OK)
					item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
						E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG)F_XPLANNER_FLAGS_PLANNER, XFALSE);			
			}
			else 
			{	/* event is push therefore we check record status*/
				if (item_stat == X_OK)
				{
					item_stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, &event_status);
				}
				/*CQ611590 For recorded push plannerflag should be set*/
				if (item_stat == X_OK)
				{	
					/* note that we are checking the event state that was stored in xtv4 - so this property.*/
					if (event_status == E_XEVENT_STAT_RECORDED) 
					{
						/*fully recorded push event, needs to be shown in the on demand planner*/
						item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
						E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG)F_XPLANNER_FLAGS_ON_DEMAND_PLANNER, XFALSE);
					}
					else 
					{	
						/* push event that is booked for recording / presently recording
						  * So we dont show it in the push screens either. */
						item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
						E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG)F_XPLANNER_FLAGS_UNDEF, XFALSE);						
					}
				}						
			}		
#endif


#if (!(defined (XTV_PROJECT_GETSD_PVR)) && !(defined( DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT)))

        if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_UCRID, (XULONG)NO_UCRID, XFALSE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_SIGNUP_HANDLE_ID, (XULONG)0, XFALSE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG)0xffff, XFALSE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_BOOKING_TYPE, (XULONG)F_XBOOKING_TYPE_UNDEF, XFALSE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG)XQUOTA_ID_USER, XFALSE);

#else /* GET SD PVR  or DBS SD PVR roll forward */
		if (item_stat == X_OK)
		    item_stat = XCATALOG_GetPropNumber (cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_TYPE,&booking_type);

		if ((item_stat == X_OK) && (booking_type == F_XBOOKING_TYPE_UNDEF))
		{
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
					E_XCATALOG_PROP_BOOKING_TYPE, (XULONG)F_XBOOKING_TYPE_EXPLICIT, XFALSE);
		} 
#endif /* XTV_PROJECT_GETSD_PVR || DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT*/ 		

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_EXPIRATION_POLICY, (XULONG)F_XEXPIRATION_POLICY_IPPV, XFALSE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, (XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE);

		if (item_stat == X_OK)
			item_stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME, (XULONG)0, XFALSE);


		if(item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, XFALSE, XFALSE);
		/* After rollfwd LED should not glow for PUSH events */
#ifndef DBS_SDPVR_XTV_ROLLFORWARD_SUPPORT

		if(item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_RECORD_LED_ON, XTRUE, XFALSE);
#else  /* For DBSSDPVR  LED should not glow for PUSH*/
		if (booking_type & F_XBOOKING_TYPE_PUSH)
		{	
			if(item_stat == X_OK)
				item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_RECORD_LED_ON, XFALSE, XFALSE);
		}
		else
		{
			if(item_stat == X_OK)
				item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_RECORD_LED_ON, XTRUE, XFALSE);
		}
#endif

		if(item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_ENABLE_GT_USE, XTRUE, XFALSE);

		if(item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE, XFALSE, XFALSE);

		if(item_stat == X_OK)
			item_stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_IS_TO_BE_REMOVED, XFALSE, XTRUE);

		/* copy the content of the old E_XCATALOG_PROP_SPECIAL_MSG_OLD_DONT_USE (41 byte long)
		to the new E_XCATALOG_PROP_SPECIAL_MSG (257 bytes long) */
		if (item_stat == X_OK) {
			item_stat = XCATALOG_IsPropInitialized(cat_handle, prog_handle,
				E_XCATALOG_PROP_SPECIAL_MSG_OLD_DONT_USE, &isInitialized);

			if (item_stat == X_OK && isInitialized == XTRUE){
				if (item_stat == X_OK){
					item_stat = XCATALOG_GetPropString (cat_handle, prog_handle,
						E_XCATALOG_PROP_SPECIAL_MSG_OLD_DONT_USE, (XUCHAR *)specialMsgString);

					XDEBUG_ASSERT(item_stat == X_OK);
				}

				if (item_stat == X_OK)
					item_stat = CATALOG_SetPropStringInternal (cat_handle, prog_handle,
					E_XCATALOG_PROP_SPECIAL_MSG, (XUCHAR *)specialMsgString, XTRUE);
			}
		}


        /* If handle was received but update failed for some reason,
        then remove that entry. Also if event was a tuner_holder event in DirecTV project */
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
    /* get F_E_STRATEGY_TUNER_HOLDER bit, instead of using strategy */
    if (item_stat == X_OK)
        item_stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
                    E_XCATALOG_PROP_RESERVED_4, &is_tuner_holder);

    if ((item_stat != X_OK) || (is_tuner_holder == XTRUE)) {
#else
        if (item_stat != X_OK) {
#endif
            if (stat == X_OK)
                stat = item_stat; /* keep the error in stat (the func returned value) */

            XDEBUG_ERROR_3(0u,"PSC NEW VERSION PVOD: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
                prog_handle, i, stat);

            XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n", prog_handle);

            CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, 
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
        }

        /* free program handle */
        handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat; /* keep the error in stat (the func returned value) */
    }

    XDEBUG_HIGH_REPORT_1(0u,"finished: stat=%d\n", stat);

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return CATALOG_DEBUG_RETURN (stat);

}

/*===========================================================================*/






PRVFUNC XSTATUS CATALOG_UpdateNewVersionOrchid(void)
{
	XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionOrchid)

	XSTATUS stat = X_OK;
	XSTATUS	handle_stat = X_ERROR; /* program handle status */
	XSTATUS item_stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
	XULONG i = 0, num = 0; /* searching on catalog */

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle(&cat_handle);
	}
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	for (i = 0 ; i < num ; i++) {

		handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the function returned value) */

		if (handle_stat != X_OK)
			continue;

		item_stat = X_OK;

        /* set download booking status */
		if(stat == X_OK){
		    stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
												E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,XFALSE); 
	    }

	    /* set default value to Collapse properties */  
	    if(stat == X_OK){
		    stat = CTLG_PLUGIN_CLPS_SetDefaultValues(cat_handle,prog_handle);
		}

		if (item_stat != X_OK) {
			if (stat == X_OK)
				stat = item_stat; /* keep the error in stat (the func returned value) */

			XDEBUG_ERROR_3( 0u, 
				"PSC NEW VERSION Orchid: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
				"DeleteInt prog_handle=%d \n", prog_handle);
			CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, 
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
		}

		/* free program handle */
		handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the func returned value) */
	}

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
		"finished: stat=%d\n", stat);

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateNewVersionIpVod(void)
/*!<
\Description: Update Catalog entries to adjust IpVod version 
\Parameters:
\Returns:
\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(CATALOG_UpdateNewVersionIpVod)

	XSTATUS stat = X_OK;
	XSTATUS	handle_stat = X_ERROR; /* program handle status */
	XSTATUS item_stat = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
	XSTATUS cat_lock_stat = X_ERROR; /*catalog lock*/
	XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;/* program handle */
	XULONG i = 0, num = 0; /* searching on catalog */

	if (stat == X_OK) {
		stat = CATALOG_GetInternalHandle(&cat_handle);
	}
	if (stat == X_OK) {
		cat_lock_stat = XCATALOG_Lock (cat_handle);
		stat = cat_lock_stat;
	}
	if (stat == X_OK)
		stat = XCATALOG_GetNumItems(cat_handle, &num);

	for (i = 0 ; i < num ; i++) {

		handle_stat = XCATALOG_GetItem (cat_handle, &prog_handle, i);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the function returned value) */

		if (handle_stat != X_OK)
			continue;

		item_stat = X_OK;
		/* reset the new props added in IPVOD version: */  
		item_stat = CTLG_PLUGIN_IPVOD_SetDefaultValues(cat_handle, prog_handle);	        	
		item_stat = CTLG_PLUGIN_PULLVOD_SetDefaultValues(cat_handle, prog_handle);	        	
		item_stat = CTLG_PLUGIN_PDL_SetDefaultValues(cat_handle, prog_handle);	        		


		/* Update the new booking properties according old properties.
		new properties:
		E_XCONTENT_STATUS_ILLEGAL,
		E_XREMINDER_BOOKING_STATUS_ILLEGAL,
		E_XRECORD_BOOKING_STATUS_ILLEGAL,
		E_XCATALOG_PROP_IS_FAILED
		old properties:
		E_XCATALOG_PROP_EVENT_STATUS,
		E_XCATALOG_PROP_RB_BOOKING_STATUS,
		E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
		This code assumes old properties are already updated when calling next function */

		if(stat == X_OK){
			stat = CATALOG_updateBookingStatusProps(cat_handle, prog_handle);
		}

		if (item_stat != X_OK) {
			if (stat == X_OK)
				stat = item_stat; /* keep the error in stat (the func returned value) */

			XDEBUG_ERROR_3( 0u, 
				"PSC NEW VERSION IP-PROGRAMS: update failed: prog_handle=%d, index=%d, stat=0x%x\n",
				prog_handle, i, stat);

			XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
				"DeleteInt prog_handle=%d \n", prog_handle);
			CATALOG_CommitDeleteItemInternal(cat_handle, prog_handle, 
				E_DEL_STRATEGY_DEL_CA | E_DEL_STRATEGY_RB_FULL_DELETE);
		}

		/* free program handle */
		handle_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
		if ((handle_stat != X_OK) && (stat == X_OK))
			stat = handle_stat; /* keep the error in stat (the func returned value) */
	}

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG ,
		"finished: stat=%d\n", stat);

	/*unlock catalog*/
	if (cat_lock_stat == X_OK)
		cat_lock_stat = XCATALOG_Unlock (cat_handle);
	if ((cat_lock_stat != X_OK) && (stat == X_OK))
		stat = cat_lock_stat;

	return CATALOG_DEBUG_RETURN (stat);

}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_UpdateLinkManualRec (void)
/*!<
  \Description: 
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC(CATALOG_UpdateLinkManualRec)

    XSTATUS stat = X_OK;
    XSTATUS	handle_stat = X_ERROR;	/*program handle status*/
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS cat_lock_stat = X_ERROR;/*catalog lock*/
    XPROGHANDLE checked_prog_handle = XPROGHANDLE_ILLEGAL; /* program handle */
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL, linked_id = XPROGRAM_ID_ILLEGAL; /*program id*/
    XULONG i = 0, num = 0;			/*searching on catalog*/
    XRECORD_MAN_FREQUENCY frequency = E_XRECORD_MAN_FREQUENCY_ONCE;
    XMSG msg;

    if (stat == X_OK) {
        stat = CATALOG_GetInternalHandle(&cat_handle);
    }
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;

    }

    if (stat == X_OK)
        stat = XCATALOG_GetNumItems(cat_handle, &num);

    for (i = 0 ; (stat == X_OK) && (i < num) ; i++) {

        handle_stat = XCATALOG_GetItem (cat_handle,
			&checked_prog_handle, i);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;

        if (CATALOG_IsManualRecordItem(cat_handle,
			checked_prog_handle)) {

            if (stat == X_OK) {

                stat = XCATALOG_GetPropShort (
					cat_handle, checked_prog_handle,
					E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY, & frequency);

            }
            if (stat == X_OK)

                stat = XCATALOG_GetPropNumber (
					cat_handle, checked_prog_handle, E_XCATALOG_PROP_LINK_ID,
					&linked_id);


            if (stat == X_OK && linked_id == XPROGRAM_ID_ILLEGAL &&
				frequency != E_XRECORD_MAN_FREQUENCY_ONCE &&
                EVENT_IsPast(cat_handle,
				checked_prog_handle) == XTRUE) {


                stat = XCATALOG_GetProgramId (
					cat_handle, checked_prog_handle, &prog_id);

                msg.XCLASS = PSC_MSG_CLASS;
                msg.XTYPE = (XUSHORT) E_PSC_NOTIFY_INTERNAL_CATALOG_ADD_MANUAL_REC_LINK;
                msg.CATALOG_MSG_PROGRAM_ID = prog_id;

                stat = CATALOG_SendMessage (&msg);

                if (stat == X_OK)

                    XDEBUG_HIGH_REPORT_1(0u,"CATALOG_SendMessage add ManLinked = %d	\n",
						prog_id);

            }
        }

        /* free program handle */
        if (handle_stat == X_OK)

            handle_stat = XCATALOG_FreeProgramHandle (
				cat_handle, checked_prog_handle);

        if ((handle_stat != X_OK) && (stat == X_OK))
            stat = handle_stat;
    }

    /*unlock catalog*/
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    return stat;
}

/*---------------------------------------------------------------------------*/

/* EOF */

