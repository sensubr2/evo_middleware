/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	catalog booking module
							management of booking Catalog items.

  ===========================================================================
  VSS file:    $Workfile: ctlg_booking.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 01/07/07 12:55 $    $Modtime: 01/07/07 12:55 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h" 
#include "catalog_common.h"
#include "pvr.h"
#include "plugin_pullvod.h"
#include "plugin_pdl.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

/* Stucture for saving bit number per property */
typedef struct _PROP_VAL
{
	XCATALOG_PROP prop_num;
	XULONG		  val;			
} PROP_VAL;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Array for saving strategy properties mapping to the event booking strategy values */
static PROP_VAL PropStrategyVals[]= {
	{E_XCATALOG_PROP_STRATEGY_RECORD,F_XBOOKING_STRATEGY_RECORD},
	{E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD,F_XBOOKING_STRATEGY_SOFTWARE_DOWNLOAD},
#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
	{E_XCATALOG_PROP_STRATEGY_BACKGROUND,F_XBOOKING_STRATEGY_BACKGROUND_REC},/* mapping to virtual property */
	{E_XCATALOG_PROP_STRATEGY_LINK,F_XBOOKING_STRATEGY_RESERVED_1},
#else /* XTVSER_CONFIG_PROJECT_DIRECTV */
	{E_XCATALOG_PROP_RESERVED_4,F_XBOOKING_STRATEGY_BACKGROUND_REC}, /* was STRATEGY_TUNER_HOLDER bit*/
	{E_XCATALOG_PROP_STRATEGY_BACKGROUND,F_XBOOKING_STRATEGY_RESERVED_1}, /* virtual property */
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */
	{E_XCATALOG_PROP_STRATEGY_SERIES,F_XBOOKING_STRATEGY_RESERVED_2},
	{E_XCATALOG_PROP_STRATEGY_RESUME,F_XBOOKING_STRATEGY_RESERVED_3},
	{E_XCATALOG_PROP_STRATEGY_FOREGROUND,F_XBOOKING_STRATEGY_FOREGROUND_REC}, /* virtual property */
	{E_XCATALOG_PROP_STRATEGY_REMIND,F_XBOOKING_STRATEGY_REMIND},
	/* F_XBOOKING_STRATEGY_AUTOTUNE currently supported only in PSCLite*/
#ifndef XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY
	{E_XCATALOG_PROP_STRATEGY_PULL_VOD,F_XBOOKING_STRATEGY_PULL_VOD},
	{E_XCATALOG_PROP_STRATEGY_CIMP,F_XBOOKING_STRATEGY_CIMP},
#endif /* XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY */
	{XCATALOG_PROP_ILLEGAL, F_XBOOKING_STRATEGY_NONE},
};

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/* temp functions for calculating new booking properties as virtual properties
In the future these properties will be actual properties and will be set directly */
/*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS	CATALOG_GetNewScheduledEventStatus(_in_  XULONG	booking_stat,
												   _in_  XULONG	internal_record_stat,
												   _out_ XBOOL	*is_failed,
												   _out_ XULONG	*content_stat,
												   _out_ XULONG	*record_booking_stat,
												   _out_ XULONG	*remind_booking_stat) 
{
	XSTATUS status = XSTATUS_PARAM_ERROR;
	
	/* Set default values */
	*is_failed = XFALSE;
	*content_stat = E_XCONTENT_STATUS_ILLEGAL;
	*record_booking_stat = E_XRECORD_BOOKING_STATUS_ILLEGAL;
	*remind_booking_stat = E_XREMINDER_BOOKING_STATUS_ILLEGAL;

	switch(booking_stat)
	{
		case E_XEVENT_STAT_ILLEGAL:
			/* Keep the default values*/
			break;

		case E_XEVENT_STAT_RECORD:
			*content_stat = E_XCONTENT_STATUS_NO_CONTENT;
			switch(internal_record_stat)
			{
				case E_INTERNAL_REC_TO_RECORD:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_TO_RECORD;
					break;
				case E_INTERNAL_REC_START_REQ:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_STARTING_RECORD;
					break;
				default:
					XDEBUG_WARNING_1( 0u, 
						"E_XEVENT_STAT_RECORD and internal_record_stat[%d] not defined", internal_record_stat);
					break;
			}	/* End switch(internal_record_stat) */
			break;

		case E_XEVENT_STAT_RECORDING:
			*content_stat = E_XCONTENT_STATUS_ALL;
			switch(internal_record_stat)
			{
				case E_INTERNAL_REC_RECORDING:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_RECORDING;
					break;
				case E_INTERNAL_REC_STOP_REQ:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_ENDING_RECORD;
					break;
				default:
					XDEBUG_WARNING_1( 0u, 
						"E_XEVENT_STAT_RECORDING and internal_record_stat[%d] not defined", internal_record_stat);
					break;
			}	/* End switch(internal_record_stat) */
			break;

		case E_XEVENT_STAT_PARTIAL_RECORDING:
			*content_stat = E_XCONTENT_STATUS_PARTIAL;
			switch(internal_record_stat)
			{
				case E_INTERNAL_REC_RECORDING:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_RECORDING;
					break;
				case E_INTERNAL_REC_STOP_REQ:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_ENDING_RECORD;
					break;
				default:
					XDEBUG_WARNING_1( 0u, 
						"E_XEVENT_STAT_PARTIAL_RECORDING and internal_record_stat[%d] not defined", internal_record_stat);
					break;
			}	/* End switch(internal_record_stat) */
			break;

		case E_XEVENT_STAT_FAILED_RECORDING:
			*content_stat = E_XCONTENT_STATUS_NO_CONTENT;
			*is_failed	 = XTRUE;
			switch(internal_record_stat)
			{
				case E_INTERNAL_REC_TO_RECORD:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_TO_RECORD;
					break;
				case E_INTERNAL_REC_START_REQ:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_STARTING_RECORD;
					break;
				case E_INTERNAL_REC_RECORDED:
				case E_INTERNAL_REC_RECORDING:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_ENDED;
					break;
				default:
					XDEBUG_WARNING_1( 0u, 
						"E_XEVENT_STAT_FAILED_RECORDING and internal_record_stat[%d] not defined", internal_record_stat);
					break;
			}	/* End switch(internal_record_stat) */
			break;

		case E_XEVENT_STAT_RECORDED:
			*content_stat = E_XCONTENT_STATUS_ALL;
			switch(internal_record_stat)
			{
				case E_INTERNAL_REC_TO_RECORD:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_TO_RECORD;
					break;
				case E_INTERNAL_REC_START_REQ:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_STARTING_RECORD;
					break;
				case E_INTERNAL_REC_RECORDED:
				case E_INTERNAL_REC_RECORDING:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_ENDED;
					break;
				default:
					XDEBUG_WARNING_1( 0u, 
						"E_XEVENT_STAT_RECORDED and internal_record_stat[%d] not defined", internal_record_stat);
					break;
			}	/* End switch(internal_record_stat) */
			break;

		case E_XEVENT_STAT_PARTIAL_RECORDED:
			*content_stat = E_XCONTENT_STATUS_PARTIAL;
			switch(internal_record_stat)
			{
				case E_INTERNAL_REC_TO_RECORD:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_TO_RECORD;
					break;
				case E_INTERNAL_REC_START_REQ:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_STARTING_RECORD;
					break;
				case E_INTERNAL_REC_RECORDED:
				case E_INTERNAL_REC_RECORDING:
					*record_booking_stat = E_XRECORD_BOOKING_STATUS_ENDED;
					break;
				default:
					XDEBUG_WARNING_1( 0u, 
						"E_XEVENT_STAT_PARTIAL_RECORDED and internal_record_stat[%d] not defined", internal_record_stat);
					break;
			}	/* End switch(internal_record_stat) */
			break;

		case E_XEVENT_STAT_REMIND:
			*remind_booking_stat = E_XREMINDER_BOOKING_STATUS_TO_REMIND;
			break;

		case E_XEVENT_STAT_REMINDED:
			*remind_booking_stat = E_XREMINDER_BOOKING_STATUS_REMINDED;
			break;

		case E_XEVENT_REMIND_STAT_FAILED:
			*remind_booking_stat = E_XREMINDER_BOOKING_STATUS_REMINDED;
			*is_failed			 = XTRUE;
			break;

		case E_XEVENT_AUTOTUNE_STAT_TO_AUTOTUNE:
		case E_XEVENT_AUTOTUNE_STAT_REMINDED:
		case E_XEVENT_AUTOTUNE_STAT_AUTOTUNED:
		case E_XEVENT_AUTOTUNE_STAT_FAILED:
			/* we don't deal with Auto-tune statuses */
			XDEBUG_WARNING_1( 0u, "[%d] Auto-tune statuses not supported", booking_stat);
			XERR_GO(status == XSTATUS_OK);
			break;

		case E_XEVENT_STAT_SUSPENDED_RECORDING:
			*record_booking_stat = E_XRECORD_BOOKING_STATUS_SUSPENDED;
			*content_stat		 = E_XCONTENT_STATUS_CORRUPTED;
			break;

		case E_XEVENT_STAT_FAILED_RECORDING_CORRUPTED:
			*record_booking_stat = E_XRECORD_BOOKING_STATUS_ENDED;
			*content_stat		 = E_XCONTENT_STATUS_CORRUPTED;
			*is_failed			 = XTRUE;
			break;

		default:
			XDEBUG_ERROR_1( 0u, "[%d] Wrong booking_stat", booking_stat);
			XERR_GO(status == XSTATUS_OK);
			break;
	} /* End switch(booking_stat)*/

	status = XSTATUS_OK;
	XDEBUG_HIGH_REPORT_6(0u, 
						"CATALOG_GetNewScheduledEventStatus: booking:%d, internal_rec:%d,"
						" is_failed:%d, content:%d, record_booking:%d,  remind_booking:%d",				
						booking_stat, internal_record_stat, *is_failed, *content_stat,
						*record_booking_stat,*remind_booking_stat);

	XDEBUG_EXIT_POINT;
	return (status);
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_GetBookingStrategy(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOKING_STRATEGY* strategy)
{
	XSTATUS stat = X_OK;
	int indx = 0;
	XBOOL isStrategyOn = XFALSE;

	*strategy = 0;

	/* Get properties value and set them into strategy */
	while((stat == X_OK) && (PropStrategyVals[indx].val != F_XBOOKING_STRATEGY_NONE)){
				
		stat = XCATALOG_GetPropBool(cat_handle,prog_handle,PropStrategyVals[indx].prop_num,&isStrategyOn);

		if((stat == X_OK) && (isStrategyOn == XTRUE)){
			*strategy = *strategy | PropStrategyVals[indx].val ;
		}
		indx++;
	}/*end while */

	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetBookingStrategy(XCATHANDLE cat_handle,
										   XPROGHANDLE prog_handle,
										   XBOOKING_STRATEGY strategy,
										   XBOOL do_commit)
{
	XSTATUS stat = X_OK;
	int indx = 0;
	XBOOL isStrategyOn = XFALSE;
	XPVR_DEST_ID destID = XPVR_DEST_ID_ILLEGAL;
	XBOOL shouldPropertyBeSet = XTRUE;

	/* Set booking strategy properties according the strategy */

	/* check if the strategy is FG or BG */
	if (stat == X_OK) {
		if (strategy & F_XBOOKING_STRATEGY_FOREGROUND_REC) {
			/* strategy == FG */
			stat = CATALOG_GetFirstDestIDOfClient(cat_handle, &destID);
			if (stat == X_OK) {
				stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
					E_XCATALOG_PROP_FG_DEST_ID, destID, do_commit);
			}
		}
		else { /* strategy == BG */
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
				E_XCATALOG_PROP_FG_DEST_ID, (XULONG)XPVR_DEST_ID_ILLEGAL, do_commit);
		}
	}
#ifndef XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY
	/* Set Plug-ins properties using specific function as the properties are not implemented on stubbed version */
	if(stat == X_OK){
		if(strategy	& F_XBOOKING_STRATEGY_PULL_VOD){
			isStrategyOn = XTRUE;
		}
		else{
			isStrategyOn = XFALSE;
		}
		stat = CATALOG_SetPullVodStrategy(cat_handle,prog_handle,isStrategyOn,do_commit);
	}

	if(stat == X_OK){
		if(strategy	& F_XBOOKING_STRATEGY_CIMP){
			isStrategyOn = XTRUE;
		}
		else{
			isStrategyOn = XFALSE;
		}
		stat = CATALOG_SetCIMPStrategy(cat_handle,prog_handle,isStrategyOn,do_commit);
	}
#endif /* XTVSER_CONFIG_37_PRE_PDL_COMPATIBILITY */

	/* Set all other strategy properties */
	while((stat == X_OK) && (PropStrategyVals[indx].val != F_XBOOKING_STRATEGY_NONE)){

		/* Values which are mapped to virtual properties are not treated by this while loop */
		if((PropStrategyVals[indx].val == F_XBOOKING_STRATEGY_FOREGROUND_REC) 
			|| (PropStrategyVals[indx].val == F_XBOOKING_STRATEGY_BACKGROUND_REC)
			|| (PropStrategyVals[indx].val == F_XBOOKING_STRATEGY_PULL_VOD)
			|| (PropStrategyVals[indx].val == F_XBOOKING_STRATEGY_CIMP)){
				shouldPropertyBeSet = XFALSE;
		}
		
		/* Check if strategy is ON or OFF */
		if (shouldPropertyBeSet == XTRUE){
			if(strategy	& PropStrategyVals[indx].val){
						isStrategyOn = XTRUE;
			}
		else{
			isStrategyOn = XFALSE;
		}
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,
			PropStrategyVals[indx].prop_num,isStrategyOn,do_commit);
		}

		indx++;
		shouldPropertyBeSet = XTRUE;
	}/*end while */

	return stat;
}

/* EOF */

