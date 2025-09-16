/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:	XCATALOG properties util functions.

  ===========================================================================
  VSS file:    $Workfile: proputils.c $    $Revision: 1 $
  VSS last change:    $Author: mfriedli $    $Date: 14/1/07 4:59p $    $Modtime: 14/1/07 4:59p $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

/* project include files */
#include "xdebug_ng.h"
#include "catalog_common.h"
#include "ctlg_plugins.h"
#include "xca.h"
#include "ppvman.h"
#include "series.h"
#include "pvr.h"
#include "caconvert.h"
#include "rb.h"
#include "plugin_bdl.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, CTLG)
XDEBUG_DEFINE_FUNC(UNKNOWN)

/* bitmask of single property */
X_PROP_FLAGS PropBitmask[NUM_PROPS];

/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS CATALOG_setPerClientDefaults(XCATHANDLE catHandle _in_,
											 XPROGHANDLE progHandle _in_);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_initPropBitmask(void)
{
    XSTATUS stat = X_OK;
    XLONG i;

	/* make sure property ranges are correct */
	if (E_XCATALOG_PROP_INTERNAL_LAST > XCATALOG_PROP_XTVSER_RANGE_END){
		stat = XCATALOG_ERR_PROP_UNINIT;
		XDEBUG_ASSERT_ZERO("XTV properties exceed the allowed range");
	}

	if (E_XCATALOG_PROP_XCATALOG_INTERNAL_LAST > XCATALOG_PROP_CTLG_RANGE_END){
		stat = XCATALOG_ERR_PROP_UNINIT;
		XDEBUG_ASSERT_ZERO("Catalog properties exceeded the allowed range");
	}

    for (i = 0;i < NUM_PROPS;i++) {
        PropBitmask[i] = 0;
    }

    PropBitmask[E_XCATALOG_PROP_STRATEGY_FOREGROUND] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_RB_ID] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_FG_DEST_ID] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED] = E_PROP_COMMIT_SORT;
    PropBitmask[E_XCATALOG_PROP_TEMP_CLIENT_ID] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_CONFLICT_MARKED_DELETED] = E_PROP_COMMIT_FILTER;

#ifdef RECORD_EXTENSIONS

    PropBitmask[E_XCATALOG_PROP_START_TIME] = E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_START_TIME_EXTENDED] = E_PROP_COMMIT_SORT | E_PROP_SET_UPDATES |
		E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_DURATION_EXTENDED] = E_PROP_COMMIT_FILTER | E_PROP_SET_UPDATES |
		E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_DURATION] = E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_START_TIME_EXTENSION] = E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_END_TIME_EXTENSION] = E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_TEMP_REX] = E_PROP_COMMIT_FILTER;

#else

    PropBitmask[E_XCATALOG_PROP_START_TIME] = E_PROP_COMMIT_SORT | E_PROP_SET_UPDATES |
		E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_DURATION] = E_PROP_COMMIT_FILTER | E_PROP_SET_UPDATES |
		E_PROP_PSC_UPDATE_NEEDED;

#endif

    PropBitmask[E_XCATALOG_PROP_RECORD_TIME] = E_PROP_PSC_UPDATE_NEEDED;


    PropBitmask[E_XCATALOG_PROP_EVENT_STATUS] = /* SARA:leave in comment until
		we make a special function for reminders:
		E_PROP_WRITE_PROTECT|*/E_PROP_COMMIT_FILTER | E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY] = E_PROP_COMMIT_SORT |E_PROP_PSC_UPDATE_NEEDED;
    /* separate E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY booleans */
    PropBitmask[E_XCATALOG_PROP_COPY] = E_PROP_COMMIT_SORT;
    PropBitmask[E_XCATALOG_PROP_COPIED] = E_PROP_COMMIT_SORT;
    PropBitmask[E_XCATALOG_PROP_VIEWED] = E_PROP_COMMIT_SORT;
    PropBitmask[E_XCATALOG_PROP_KEEP] = E_PROP_COMMIT_SORT;
    PropBitmask[E_XCATALOG_PROP_TAPING_ALLOWED] = E_PROP_COMMIT_SORT;
	PropBitmask[E_XCATALOG_PROP_CA_VIEWED] = E_PROP_COMMIT_SORT | E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_SCHEDULE_CHANGED] = E_PROP_COMMIT_SORT;

#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)

    PropBitmask[E_XCATALOG_PROP_PARENT_EVENT_VALID] = E_PROP_COMMIT_SORT;
	PropBitmask[E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW] = E_PROP_COMMIT_FILTER | E_PROP_COMMIT_SORT;

#endif
	/* End of E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY flags */

    PropBitmask[E_XCATALOG_PROP_STRATEGY_RECORD] = E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_STRATEGY_REMIND] = E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_STRATEGY_LINK] = E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_STRATEGY_SERIES] = E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_STRATEGY_RESUME] = E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_PRIORITY] = E_PROP_COMMIT_FILTER | E_PROP_SET_UPDATES |
		E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_LOGICAL_CHANNEL] = E_PROP_COMMIT_SORT |
		E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_SHOW_ITEM] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_EXPIRATION_TIME] = E_PROP_COMMIT_SORT | E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_PPVMAN_ID] = E_PROP_SET_UPDATES | E_PROP_WRITE_PROTECT |
		E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_INTERNAL_RECORD_STATUS] = E_PROP_COMMIT_SORT | E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_PLAYING] = E_PROP_WRITE_PROTECT |
		E_PROP_COMMIT_SORT | E_PROP_PSC_UPDATE_NEEDED;

    PropBitmask[E_XCATALOG_PROP_INTERNAL_REMIND_STATUS] = E_PROP_WRITE_PROTECT |
		E_PROP_COMMIT_SORT;

    PropBitmask[E_XCATALOG_PROP_UPDATES_TEMPORARY] = E_PROP_COMMIT_FILTER | E_PROP_PSC_UPDATE_NEEDED;

	/* separate E_XCATALOG_PROP_UPDATES_TEMPORARY booleans*/
    PropBitmask[E_XCATALOG_PROP_IPPV] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_TEMP] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_IS_DELETED] = E_PROP_COMMIT_FILTER | E_PROP_WRITE_PROTECT;
    PropBitmask[E_XCATALOG_PROP_NEW] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_DISAPPEARED] = E_PROP_COMMIT_FILTER | E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_CANCEL] = E_PROP_COMMIT_FILTER;
	/* End of E_XCATALOG_PROP_UPDATES_TEMPORARY flags*/

    PropBitmask[E_XCATALOG_PROP_COPY_INDEX] = E_PROP_COMMIT_SORT;
    PropBitmask[E_XCATALOG_PROP_EVENT_NAME] = E_PROP_COMMIT_FILTER;

    PropBitmask[E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY] = E_PROP_COMMIT_FILTER;

	/*separate E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY booleans */
    PropBitmask[E_XCATALOG_PROP_OPPV] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_MANUAL_RECORD] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_REVIEW_BUFFER] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_SAVE_FROM_RB] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE] = E_PROP_COMMIT_FILTER;
	/* internal properties */
    PropBitmask[E_XCATALOG_PROP_DST] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_TEMP_PLAYED_RB] = E_PROP_COMMIT_FILTER;


    PropBitmask[E_XCATALOG_PROP_MED]				   =  E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_FED]				   =  E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_CA_SERV_DATA]	   	   =  E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_CA_SERV_DATA_LENGTH]   =  E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_MULTI_PART]   		   =  E_PROP_PSC_UPDATE_NEEDED;

#ifdef XTVSER_CONFIG_PROJECT_MOR
	PropBitmask[E_XCATALOG_PROP_GP_CORRECTION] = E_PROP_PSC_UPDATE_NEEDED;
#else /*XTVSER_CONFIG_PROJECT_MOR*/
	PropBitmask[E_XCATALOG_PROP_GP_CORRECTION] =  E_PROP_NOT_IMPLEMENTED;
#endif /*XTVSER_CONFIG_PROJECT_MOR*/
	PropBitmask[E_XCATALOG_PROP_IS_RE_PURCHASABLE]	   =  E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_PURCHASE_PACKET_VALID] =  E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_CANCELLED]				= E_PROP_COMMIT_FILTER | E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_HISTORY_STATE] = E_PROP_COMMIT_FILTER;

	PropBitmask[E_XCATALOG_PROP_RETRY_TIME] = E_PROP_COMMIT_SORT;
	PropBitmask[E_XCATALOG_PROP_PECM_STATE] = E_PROP_COMMIT_FILTER | E_PROP_PSC_UPDATE_NEEDED;
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
    PropBitmask[E_XCATALOG_PROP_PLANNER_FLAGS] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_PLANNER_VISIBILITY] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_PLANNER_SORT_ORDER] = E_PROP_COMMIT_SORT;
#endif

    PropBitmask[E_XCATALOG_PROP_STREAM_DEFINITION_TYPE] = E_PROP_PSC_UPDATE_NEEDED;

	PropBitmask[E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_PLANNER_FLAGS] = E_PROP_COMMIT_FILTER | E_PROP_COMMIT_SORT;
	PropBitmask[E_XCATALOG_PROP_BOOKING_TYPE] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_DISK_QUOTA_ID] = E_PROP_COMMIT_FILTER | E_PROP_COMMIT_SORT;
	PropBitmask[E_XCATALOG_PROP_EXPIRATION_POLICY] = E_PROP_COMMIT_FILTER | E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_PVOD_EXPIRATION_TIME] = E_PROP_COMMIT_FILTER | E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_IS_TO_BE_REMOVED] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_SCHEDULED_START_OFFSET] = E_PROP_WRITE_PROTECT;
	PropBitmask[E_XCATALOG_PROP_SCHEDULED_END_OFFSET] = E_PROP_WRITE_PROTECT;
#ifdef XTVSER_CONFIG_PROJECT_FOXTEL_GP
	PropBitmask[E_XCATALOG_PROP_RENTAL_GRACE_PERIOD] = E_PROP_WRITE_PROTECT;
#endif

#ifdef E_XCATALOG_PROP_IS_EPG_VIEWED
	PropBitmask[E_XCATALOG_PROP_IS_EPG_VIEWED] = E_PROP_VIRTUAL;
#endif /* E_XCATALOG_PROP_IS_EPG_VIEWED */
	PropBitmask[E_XCATALOG_PROP_GROUP_PROGRAM_ID] =
		E_PROP_VALIDATION_REQUEIRED | E_PROP_COMMIT_FILTER |E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_BOOKING_TIME] = E_PROP_WRITE_PROTECT | E_PROP_COMMIT_SORT;

#ifdef E_XCATALOG_PROP_IS_REMOTE_BOOKING
	PropBitmask[E_XCATALOG_PROP_IS_REMOTE_BOOKING] = E_PROP_VIRTUAL;
#endif /* E_XCATALOG_PROP_IS_REMOTE_BOOKING */

    PropBitmask[E_XCATALOG_PROP_IS_DOWNLOAD_EVENT] = E_PROP_VIRTUAL;

/* added for filter addition - CQ 479615 */
#ifdef XTVSER_CONFIG_PROJECT_MOR
		PropBitmask[E_XCATALOG_PROP_IS_TRAILER] = E_PROP_COMMIT_FILTER;
		PropBitmask[E_XCATALOG_PROP_IS_MARKETING_VIDEO] = E_PROP_COMMIT_FILTER;
		PropBitmask[E_XCATALOG_PROP_HELP_VIDEO] = E_PROP_COMMIT_FILTER;
#endif /* XTVSER_CONFIG_PROJECT_MOR */
/* CQ691272 Record state change should reflect in the filter  - RB body only and LP filter fix for KBW*/
PropBitmask[E_XCATALOG_PROP_RECORD_STATE] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_SYSTEM_SHAREABLE] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_IS_RECORDING_SHAREABLE] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_OFFER_ID] = E_PROP_COMMIT_FILTER;
#ifdef XTVSER_CONFIG_PROJECT_MOR
	PropBitmask[E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT] = E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_IS_LOCAL_PLAYBACK] = E_PROP_PSC_UPDATE_NEEDED;
#endif

	/* set flags for Orchid new properties */
	if(stat == X_OK)	{
		stat = CATALOG_setOrchidPropFlags();
	}

#ifdef E_XCATALOG_PROP_READY_FOR_PLAYBACK
	PropBitmask[E_XCATALOG_PROP_READY_FOR_PLAYBACK] = E_PROP_VIRTUAL;
#endif


	/* set properties flag for catalog plugins functionalities */
	if(stat == X_OK)	{
		stat = CTLG_PLUGINS_SetPropFlags();
	}

	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"CATALOG_initPropBitmask status: %d",stat);

	XDEBUG_ASSERT(stat == X_OK);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_setPropFlags(_in_ XCATALOG_PROP prop_num, _in_ X_PROP_FLAGS prog_flags)
{

	XSTATUS stat = X_OK;

	/* if a property is not implemented, no other flag can be set */
	if(stat == X_OK){
		if((prog_flags & E_PROP_NOT_IMPLEMENTED) && (prog_flags != E_PROP_NOT_IMPLEMENTED)){
			stat = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_WARNING_2(XDEBUG_LABU_MSG_FLAG,
			"Can't set additional flag to un-implemented property prop_num=%d,prop_flags=%d",prop_num,prog_flags);
		}
	}

	if(stat == X_OK)
	{

		if((prop_num >= 0) && (prop_num < NUM_PROPS ))	{

			if(PropBitmask[prop_num] == 0) /* forbid setting property flags more then once, to avoid ambiguity */
				PropBitmask[prop_num] = prog_flags;
			else{
				stat = XCATALOG_ERR_INVALID_PARAMS;
				XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"set property flags twice is not allowed, prop_num = %d", prop_num);
			}
		}
		else {
			stat = XCATALOG_ERR_INVALID_PARAMS;
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
				"trying to set flags of unknown property, prop_num = %d", prop_num);
		}
	}



	return stat;

}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsCommitSort (_in_ XCATALOG_PROP prop_num)
{
    if (PropBitmask[prop_num] & E_PROP_COMMIT_SORT) {
        return XTRUE;
    }
    return XFALSE;
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsCommitFilter (_in_ XCATALOG_PROP prop_num)
{
    if (PropBitmask[prop_num] & E_PROP_COMMIT_FILTER) {
        return XTRUE;
    }
    return XFALSE;
}


/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsSetUpdates(_in_ XCATALOG_PROP prop_num)
{
    if (PropBitmask[prop_num] & E_PROP_SET_UPDATES) {
        return XTRUE;
    }
    return XFALSE;
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsPscUpdateNeeded(_in_ XCATALOG_PROP prop_num)
{
    if (PropBitmask[prop_num] & E_PROP_PSC_UPDATE_NEEDED) {
        return XTRUE;
    }
    return XFALSE;
}


/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsWriteProtect (_in_ XCATALOG_PROP prop_num)
{

    if (PropBitmask[prop_num] & E_PROP_WRITE_PROTECT) {
        return XTRUE;
    }
    return XFALSE;
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsVirtual (_in_ XCATALOG_PROP prop_num)
{
	if (PropBitmask[prop_num] & E_PROP_VIRTUAL) {
		return XTRUE;
	}
	return XFALSE;
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsValidationRequeired(_in_ XCATALOG_PROP prop_num )
{

	if (PropBitmask[prop_num] & E_PROP_VALIDATION_REQUEIRED) {
		return XTRUE;
	}
	return XFALSE;
}

/*===========================================================================*/
PUBFUNC XBOOL CATALOG_IsNotImplemented(_in_ XCATALOG_PROP prop_num )
{
	if (PropBitmask[prop_num] & E_PROP_NOT_IMPLEMENTED) {
		return XTRUE;
	}
	return XFALSE;
}

/*===========================================================================*/
PUBFUNC  XSTATUS CATALOG_IsLegalPropData(XCATHANDLE cat_handle,
											 XPROGHANDLE prog_handle,
											 XCATALOG_PROP prop_num,
											 XCDATA *data, XBOOL* isLegal)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLegalPropString(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP prop_num,
											  XUCHAR *str, XBOOL* isLegal)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLegalPropNumber(XCATHANDLE cat_handle,
											  XPROGHANDLE prog_handle,
											  XCATALOG_PROP prop_num,
											  XULONG val, XBOOL* isLegal)
{

    XSTATUS stat = X_OK;

    switch (prop_num) {
    case E_XCATALOG_PROP_GROUP_PROGRAM_ID:
		stat = CATALOG_IsLegalGroupProgramId(cat_handle,prog_handle,val,isLegal);
        break;
    default:
		XDEBUG_ASSERT_ZERO("no legality check is implemented to XCATALOG property");
		stat = XCATALOG_ERR_INVALID_PARAMS;
        break;
    }

	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLegalPropBoolean(XCATHANDLE cat_handle,
											   XPROGHANDLE prog_handle,
											   XCATALOG_PROP prop_num,
											   XBOOL val, XBOOL* isLegal)
{
	return X_OK;
}

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_IsLegalGroupProgramId(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XULONG group_program_id, XBOOL* isLegal)
{

	XSTATUS stat = X_OK;
	XPROGRAM_ID program_id = XPROGRAM_ID_ILLEGAL;
	XCATHANDLE catalog_internal_handle = XCATHANDLE_ILLEGAL;
	XPROGHANDLE group_prog_handle = XPROGHANDLE_ILLEGAL;

	*isLegal = XTRUE;

	if(group_program_id != XPROGRAM_ID_ILLEGAL)/* XPROGRAM_ID_ILLEGAL is legal value */
	{
		/* group_program_id must differ program_id of same program */
		if(stat == X_OK){
			stat = XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_PROGRAM_ID,&program_id);
		}
		if(stat == X_OK){
			if(group_program_id == program_id){
				*isLegal = XFALSE;
				XDEBUG_ASSERT_ZERO("group_program_id equals program_id of the same program");
			}
			else
			{
		/* Search for the group header on catalog internal handle	*/
				stat = CATALOG_GetInternalHandle(&catalog_internal_handle);
				if(stat == X_OK)
				{
//					printf("\nCATALOG_FindById From prop utils1");
					stat = XCATALOG_FindById(catalog_internal_handle,&group_prog_handle,group_program_id);
				}
				if(stat == XCATALOG_WARN_DIDNT_FIND_BY_ID){
					*isLegal = XFALSE;
					stat = X_OK;
					XDEBUG_ASSERT_ZERO("group program_id not found in XCATALOG");
				}
			}
		}
	}

	if(stat != X_OK){
		*isLegal = XFALSE;
		XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,"wrong status %d",stat);
	}

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetDefaultValues (	XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{

	/*all program updates flags are cleared in beginning*/
	XUCHAR updates = UPDATE_DEFAULT;
	XSTATUS stat = X_OK ;				/*function status*/
	MW_EVENT_REF event_ref;
	XLOCATOR_EVENT locator_event;

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XUCHAR* series_id_invalid = "\0\0\0\0\0\0";
	XDATA series_id;
#endif

#ifdef E_XCATALOG_PROP_OPPV_OPCODE
	XUCHAR* opcode_invalid = (XUCHAR*)"\0\0\0\0\0";
	XDATA	 oppv_code;
#endif

#ifdef E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME
	XLONG offset_invalid = 0x7FFFFFFF;
#endif

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	series_id.data = series_id_invalid;
	series_id.length = MW_MAX_SERIES_ID_SIZE;
#endif

#ifdef E_XCATALOG_PROP_OPPV_OPCODE
	oppv_code.data = opcode_invalid;
	oppv_code.length = XCATALOG_OPPV_CODE_DATA_MAX_LEN;
#endif

	/*we need to set directly temp into DB ,
	since afterwards we use temp in set prop*/
	if (stat == X_OK) {
		UPDATE_SET_TEMP(updates);
		UPDATE_SET_NEW(updates);

		stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
			E_XCATALOG_PROP_UPDATES_TEMPORARY, updates);

	}

#if 0
	/*set default to strategy properties */
	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RECORD,XFALSE,XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD,XFALSE,XFALSE);
	}

#ifndef XTVSER_CONFIG_PROJECT_DIRECTV
	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_LINK,XFALSE,XFALSE);
	}
#endif /* XTVSER_CONFIG_PROJECT_DIRECTV */


	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_SERIES,XFALSE,XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_RESUME,XFALSE,XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STRATEGY_REMIND,XFALSE,XFALSE);
	}

	/* set default start time */
	if(stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_START_TIME, (XULONG) 0, XFALSE);
	}

	/* set default duration */
	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_DURATION, (XULONG) 0, XFALSE);
#endif


	/* set default locator (0) */
	memset (&event_ref,0,sizeof(MW_EVENT_REF));

	/* If default values of MW_EVENT_REF are not 0, should be added to this section */
	#ifdef XTVSER_CONFIG_PROJECT_MOR
		event_ref.service_id = (XUSHORT)0;
		event_ref.transport_stream_id = (XUSHORT)0;
		event_ref.original_network_id = (XUSHORT)0;
	#else
	event_ref.service_ref.channel_key = (XUSHORT)0;
	event_ref.service_ref.svl_id = (XUSHORT)0;
	event_ref.service_ref.flags = (XUSHORT)0;
	#endif
	event_ref.event_id = (XUSHORT)0;

	if (stat == X_OK) {
		stat = XMW_LOCATOR_EVENT_Make(XTRUE,event_ref,&locator_event);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetEventRef(cat_handle,prog_handle,locator_event);
	}

#if 0
	/*set default:not recording*/
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
			(XULONG) E_INTERNAL_REC_NONE, XFALSE);

	}
	/*set default :not playing*/
	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING, XFALSE, XFALSE);
	}
	/*set default :no reminder*/
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_INTERNAL_REMIND_STATUS,
			(XULONG)E_INTERNAL_REM_NONE, XFALSE);

	}
	/*set default :no status*/
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EVENT_STATUS,
			(XULONG)E_XEVENT_STAT_ILLEGAL, XFALSE);

	}
	/*set default :no schedule info is available*/
	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, XFALSE, XFALSE);
	}




	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID,
		XFALSE, XFALSE);


	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY, (XULONG)ext_flags, XFALSE);

	}
	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_ADDED_AS_LINKED, (XULONG) XFALSE, XFALSE);

	/*set status and reason properties*/
	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY, 0, XFALSE);

	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE,E_XCATALOG_NO_ACTION,XFALSE);

	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RECORD_REASON, (XULONG) E_REC_ERR_REASON_OKAY, XFALSE);

	}

	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_CONFLICT_EXISTS, XFALSE, XFALSE);


	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY, (XULONG)ext_conflict_bits,
			XFALSE);

	}

	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_LOGICAL_CHANNEL, 0, XFALSE);


	/*set real time and real duration to 0 property*/
	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_RECORD_TIME, (XULONG)0, XFALSE);

	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_DURATION_REAL, (XULONG) 0, XFALSE);

	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, (XULONG) 0, XFALSE);

	/*set show property to true (default)*/
	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XTRUE, XFALSE);

	/*set default linked id,and last position*/
	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_LINK_ID, XPROGRAM_ID_ILLEGAL, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_LEAD_ID, XPROGRAM_ID_ILLEGAL, XFALSE);

	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_LAST_POSITION, 0, XFALSE);

	if (stat == X_OK)

		stat = CATALOG_SetPropNumberInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY,
		(XULONG)E_XRECORD_MAN_FREQUENCY_ONCE, XFALSE);

#endif
	/* Set client related defaults. */
	if (stat == X_OK) {

		stat = CATALOG_setPerClientDefaults(cat_handle,
			prog_handle);

	}

#if 0


	/*set ca defaults - since props should be initilized */
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_RENTAL_PERIOD, (XULONG) 0, XFALSE);

	}
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_EXPIRATION_TIME, XCATALOG_EXP_DATE_DEFAULT, XFALSE);

	}

#ifdef SUPPORT_OLD_XCA
	/* Initialize those properties, in order to
	support old mechanism in case of rollback. */
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CA_SERV_DATA_LENGTH, 0, XFALSE);

	}
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_DELETION_TIME_ENDED, 0, XFALSE);
	}
#endif
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_PPVMAN_ID, PPVMAN_ILLEGAL_ID, XFALSE);

	}
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_DELETE_STRATEGY, 0, XFALSE);

	}
	if (stat == X_OK)

		stat = CATALOG_SetPropStringInternal (cat_handle,
		prog_handle, E_XCATALOG_PROP_LANG_NAME, (XUCHAR *)"eng", XTRUE);

	if (stat == X_OK) {

		stat = CATALOG_SetPropStringInternal(cat_handle,
			prog_handle, E_XCATALOG_PROP_FILE_NAME, (XUCHAR *)"", XTRUE);

	}
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_SERIES_ID, (XCDATA*)&series_id, XFALSE);
	}
#else
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_SERIES_ID, (XULONG) SER_DEF_ID_NUMBER, XFALSE);

	}
#endif
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_CLIENT_BITS, (XULONG) 0, XFALSE);

	}
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
			(XULONG) 0, XTRUE);	/*RB_SAVE - Duration from start RB
								to last stop Rec\set save RB to off*/

	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle, E_XCATALOG_PROP_EIT_START_OFFSET,
			(XULONG) XDURATION_MAX, XTRUE);	/*RB_SAVE - Duration from start recording to start EIT of the event*/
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

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RB_RECORD_START_POSITION,
			(XULONG) XDURATION_MAX, XTRUE);	/*RB_SAVE - start offset of the program within the file*/

	}
	if (stat == X_OK) {

		stat = CATALOG_SetPropNumberInternal (cat_handle,
			prog_handle, E_XCATALOG_PROP_RB_END_TIME_EVENT,
			(XULONG) 0, XTRUE);	/*RB_SAVE - End review buffer Recording
								Duration point in the specific event*/

	}


	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_FG_DEST_ID, (XULONG)XPVR_DEST_ID_ILLEGAL, XFALSE);
	}

	/*******************************/


#ifdef RECORD_EXTENSIONS
	if ((stat == X_OK) && (time != XNULL))
	{
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_START_TIME_EXTENSION, 0, XFALSE);
	}
	if ((stat == X_OK) && (time != XNULL))
	{
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_END_TIME_EXTENSION, 0, XFALSE);
	}
#endif


/**pdl**/
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_DISK_QUOTA_ID, (XULONG)XQUOTA_ID_USER, XFALSE);
	}

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal (cat_handle,prog_handle, E_XCATALOG_PROP_PURCHASE_PACKET_VALID,
		XFALSE, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_FED,
		(XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE );
	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MED,
		(XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE );
	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PED,
		(XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE );

	if ((stat == X_OK) && (CATALOG_IsNotImplemented(E_XCATALOG_PROP_GP_CORRECTION) == XFALSE)) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,E_XCATALOG_PROP_GP_CORRECTION, (XULONG)0, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_PECM_STATE, (XUCHAR)CACONVERT_DEFAULT_STATE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
			E_XCATALOG_PROP_RETRY_TIME, (XULONG)0, XFALSE);
	}

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_FLAGS, F_XPLANNER_FLAGS_UNDEF,XFALSE);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_VISIBILITY, (XULONG)0,XFALSE);
	}
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, (XULONG)0,XFALSE);
	}
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLANNER_SORT_ORDER,(XULONG)0,XFALSE);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TYPE, (XULONG)F_XBOOKING_TYPE_UNDEF,XFALSE);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_EPISODE_TITLE, (XUCHAR *)"", XFALSE);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_UCRID, 0, XFALSE);
	}
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ID, 0, XFALSE);
	}
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, 0, XFALSE);
	}
#endif

	if(stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CANCELLED, XFALSE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_COPY_INDEX,
			(XUCHAR)XCATALOG_COPY_INDEX_DEFAULT,XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_STREAM_ENCODING_TYPE, (XULONG)XSTREAM_ENCODING_TYPE_UNDEF, XFALSE);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, (XULONG)XSTREAM_DEFINITION_TYPE_UNDEF, XFALSE);
	}


	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_IS_EVENT_TRACKED, XFALSE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, XFALSE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_MULTI_PART, XFALSE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_IS_RE_PURCHASABLE, XFALSE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RECALC_EXPIRATION_TIME, XFALSE, XFALSE);
	}
/*******************here **************/


	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_START_GT_OFFSET, (XULONG)XDURATION_MAX, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_END_GT_OFFSET, (XULONG)XDURATION_MAX, XFALSE);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_START_REX_OFFSET, (XULONG)XDURATION_MAX, XFALSE);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_END_REX_OFFSET, (XULONG)XDURATION_MAX, XFALSE);
	}


	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RB_ID, (XULONG)RB_ID_ILLEGAL, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_TEMP_CLIENT_ID, (XULONG)XCLIENT_ILLEGAL_ID, XFALSE);/* this prop will be updated later in startProcess */
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_REMINDER_SHOWN, (XULONG)0, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_STATE, (XULONG)E_RECORD_STATE_UNDEF, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_IS_TEMP_BACKGROUND, XFALSE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED, XFALSE, XFALSE);
	}

	if (stat == X_OK) {
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_IS_EVENT_TRACKED, XFALSE, XFALSE);
	}

	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE,
			(XULONG)E_XHISTORY_STATE_UNDEF, XFALSE);
	}

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME, (XULONG)0, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_UCRID, (XULONG)NO_UCRID, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_PLANNER_FLAGS, (XULONG)F_XPLANNER_FLAGS_PLANNER, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_SIGNUP_HANDLE_ID, (XULONG)0, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_SIGNUP_HANDLE_ROW, (XULONG)0xffff, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_EXPIRATION_POLICY, (XULONG)F_XEXPIRATION_POLICY_IPPV, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_PVOD_EXPIRATION_TIME, (XULONG)XCATALOG_EXP_DATE_DEFAULT, XFALSE);

	if(stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_RECORD_LED_ON, XTRUE, XFALSE);

	if(stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENABLE_GT_USE, XTRUE, XFALSE);

	if(stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE, XFALSE, XFALSE);

	if(stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_TO_BE_REMOVED, XFALSE, XTRUE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, XFALSE, XFALSE);


/*******************here **************/

#ifdef E_XCATALOG_PROP_IS_ENTITLED
    if (stat == X_OK)
        stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
        E_XCATALOG_PROP_IS_ENTITLED, XFALSE, XFALSE);
#endif /* E_XCATALOG_PROP_IS_ENTITLED */


#if defined(XTVSER_CONFIG_PROJECT_SKY_PLUS) || defined(XTVSER_CONFIG_PROJECT_MOR)

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME, (XULONG)0, XFALSE);
	if(stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, XFALSE, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_IS_EIT_ARRIVED, XFALSE, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
		E_XCATALOG_PROP_XPUSH_PRIORITY, (XULONG)0, XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_RADIO_SERVICE,XFALSE,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_BUY_WIN_START,0,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_BUY_WIN_END,0,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_WIN_PRICE,0,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_CA_FLAGS,0,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_FECM_ID,0xFFFF,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_GENRE,0,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_COPY,XFALSE,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_COPIED,XFALSE,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_KEEP,XFALSE,XFALSE);

	/* By default taping should be allowed.
	If the booking client has an FECM, it will set this property according to the FECM.
	For pVOD and Rembook PPV recordings, the PSC does a FECM query in order to determine things like CA	expiry date.
	So it should also get the CA taping status and update this property according to the results.
	BTW, the default value of this property should be XTRUE.
	*/
	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_TAPING_ALLOWED,XTRUE,XFALSE);


	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_PARENT_EVENT_VALID,XFALSE,XFALSE);

#endif /* XTVSER_CONFIG_PROJECT_SKY_PLUS*/

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_VIEWED,XFALSE,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_CA_VIEWED,XFALSE,XFALSE);

	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_SCHEDULE_CHANGED,XFALSE,XFALSE);


	/* set default value to download booking status */
	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,
												E_XDOWNLOAD_BOOKING_STATUS_ILLEGAL,XFALSE);
	}

	/* set default value to catalog plugins added properties */

	if (stat == X_OK){
		stat = CTLG_PLUGINS_SetDefaultValues(cat_handle, prog_handle);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_GROUP_PROGRAM_ID,
			XPROGRAM_ID_ILLEGAL,XFALSE);
	}

	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_BOOKING_TIME,
			0,XFALSE);
	}

#ifdef E_XCATALOG_PROP_CGMS_A_DATA
	if(stat == X_OK) {
        stat = CATALOG_SetPropNumberInternal( cat_handle, prog_handle,
                                               E_XCATALOG_PROP_CGMS_A_DATA,
                                               (XULONG)CGMS_A_DEFAULT_VALUE, XFALSE);
    }
#endif /* E_XCATALOG_PROP_CGMS_A_DATA */

#ifdef XTVSER_FEATURE_EGT_EXTENSION
    if (stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION,0,XFALSE);
	}
#endif /* XTVSER_FEATURE_EGT_EXTENSION   */
	if(stat == X_OK){
		stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER,
			XTV_PVOD_VERSION_NUMBER,XFALSE);
	}

	if (stat == X_OK)
        stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,E_XCATALOG_PROP_CLIENT_BOOKING_DELETED,(XULONG)XFALSE,XFALSE);

#if defined(XTVSER_CONFIG_PROJECT_MOR)
	/* these properties are added for the on demand UI project, which is MOR specific*/
	if (stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_DELETE_ON_BOOTUP,XFALSE,XFALSE);
	}

	if (stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_IS_MARKETING_VIDEO,XFALSE,XFALSE);
	}

	if (stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle, E_XCATALOG_PROP_IS_TRAILER, XFALSE, XFALSE);
	}
	if (stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_THUMBNAIL_EXISTS, XFALSE, XFALSE);
	}

#endif


	 if (stat == X_OK)
 	{
       	 stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RB_SIZE_COUNTED, XFALSE, XFALSE);
	}
	if (stat == X_OK){
        stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RB_FAILED_EVENT, XFALSE, XFALSE);
	}

	if (stat == X_OK){
        stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP, XFALSE, XFALSE);
	}

	if (stat == X_OK){
        stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_OECM_URL, (XUCHAR *)"", XFALSE);
	}

#ifdef E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH
	 if (stat == X_OK)
	 {
		  stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH, 0, XFALSE);
	 }
#endif

#ifdef E_XCATALOG_PROP_OPPV_OPCODE
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_OPPV_OPCODE, (XCDATA*)&oppv_code, XFALSE);
	}
#endif



#ifdef E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME
	if (stat == X_OK)
	{
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME, offset_invalid, XFALSE);
	}
#endif

#ifdef XTVSER_CONFIG_PROJECT_MOR
	if(stat==X_OK)
		stat=CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME, (XULONG)0, XFALSE);
    if(stat==X_OK)
        stat=CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME, (XULONG)0, XFALSE);
#endif
/*properties for companion devices-START*/

		if (stat == X_OK)
			{
				stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_SERVICE_TYPE,(XULONG)E_XSERVICE_ALL_TYPES,XFALSE);
			}

		if (stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_RECORDING_SHAREABLE, XTRUE, XFALSE);
		}


		if (stat == X_OK)
		{
			stat = CATALOG_SetPropStringInternal(cat_handle,prog_handle,E_XCATALOG_PROP_BOOKING_DEVICE, (XUCHAR *)"",XFALSE);
		}
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SYSTEM_SHAREABLE,XFALSE,XFALSE);
		}
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_OFFER_ID,(XULONG)0, XFALSE);
		}
#ifdef XTVSER_CONFIG_PROJECT_MOR

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT,0, XFALSE);
		}
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_IS_LOCAL_PLAYBACK,XFALSE,XFALSE);
		}
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CLIENT_PLAY_POSITION,0, XFALSE);
		}
#endif
		/*properties for companion devices-END*/
#endif

	/* set last property with do_commit = XTRUE*/
	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_IS_GROUP_HEADER,XFALSE,XTRUE);

	/*debugging*/
	XDEBUG_LOW_REPORT_3(XDEBUG_LABU_MSG_FLAG , "cat_handle0x%x,prog_handle:%d stat:0x%x\n",
		cat_handle, prog_handle, stat);

	return CATALOG_DEBUG_RETURN (stat);

}  /* end of CATALOG_SetDefaultValues */

/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetAddItemProperties (XCATHANDLE cat_handle, XPROGHANDLE prog_handle){

	XSTATUS stat = X_OK;
	XTIME cur_time;

	/* set booking time to current time */
	if (stat == X_OK) {
		stat = TDATE_GetCurrent(&cur_time);
	}
	if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BOOKING_TIME,cur_time.time,XFALSE);
	}
	/* If current time is not available (for example when there is no RF connection)
	we don't set the booking time property but the function shall return status O.K. */
	if (stat == XSTATUS_NOT_AVAILABLE) {
		stat = X_OK;
	}

	return stat;

}
/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_GetNotImpPropBool(_in_ XCATHANDLE		cat_handle,
											_in_ XPROGHANDLE	prog_handle,
											_in_ XCATALOG_PROP	prop_num,
											_out_ XBOOL			*val)
{
	XSTATUS stat = X_OK;

    switch (prop_num) {
	    case E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET:
		case E_XCATALOG_PROP_STRATEGY_PULL_VOD:
		case E_XCATALOG_PROP_STRATEGY_CIMP:

#ifdef E_XCATALOG_PROP_IS_PRIMARY_VIEWED
		case E_XCATALOG_PROP_IS_PRIMARY_VIEWED:
#endif /* E_XCATALOG_PROP_IS_PRIMARY_VIEWED */
			*val = XFALSE;
			break;
case E_XCATALOG_PROP_IS_FILE_ACCESSIBLE:
			*val = XTRUE;
			break;
		default:
			stat = XCATALOG_ERR_PROP_UNINIT;

			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"trying to set undefined XCATALOG property, number = %d",prop_num);

			XDEBUG_ASSERT_ZERO("can't get property that is not implemented");
			break;
    }

	return stat;
}

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_GetNotImpPropNumber(_in_ XCATHANDLE	cat_handle,
											  _in_ XPROGHANDLE	prog_handle,
											  _in_ XCATALOG_PROP	prop_num,
											  _out_ XULONG		*val)
{
	XSTATUS stat = X_OK;

    switch (prop_num) {
	    case E_XCATALOG_PROP_IPVOD_EXPIRY_DATE:
			*val = XCATALOG_EXP_DATE_DEFAULT;
			break;
		default:
			stat = XCATALOG_ERR_PROP_UNINIT;
			XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"trying to set undefined XCATALOG property, number = %d",prop_num);

			XDEBUG_ASSERT_ZERO("can't get property that is not implemented");
			break;
    }

	return stat;
}

/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_GetNotImpPropData(_in_ XCATHANDLE		cat_handle,
											_in_ XPROGHANDLE	prog_handle,
											_in_ XCATALOG_PROP	prop_num,
											_out_ XDATA			*val)
{
	XSTATUS stat = X_OK;

	stat = XCATALOG_ERR_PROP_UNINIT;

	XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
	"trying to set undefined XCATALOG property, number = %d",prop_num);


	XDEBUG_ASSERT_ZERO("can't get property that is not implemented");

	return stat;

}


/*===========================================================================*/
PUBFUNC	XSTATUS	CATALOG_GetNotImpPropString(_in_ XCATHANDLE	cat_handle,
											  _in_ XPROGHANDLE	prog_handle,
											  _in_ XCATALOG_PROP	prop_num,
											  _out_ XUCHAR		*str)

{
	XSTATUS stat = X_OK;

	stat = XCATALOG_ERR_PROP_UNINIT;

	XDEBUG_WARNING_1(XDEBUG_LABU_MSG_FLAG,
			"trying to set undefined XCATALOG property, number = %d",prop_num);

	XDEBUG_ASSERT_ZERO("can't get property that is not implemented");

	return stat;
}

/*===========================================================================================
PRIVATE FUNCTIONS
===========================================================================================*/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS CATALOG_setPerClientDefaults(XCATHANDLE catHandle _in_,
											 XPROGHANDLE progHandle _in_)
/*!<
  \Description: Set default of client related properties.
  \Parameters:
		In:
			cat_handle :		Handle of booking catalog.
			prog_handle	:		Handle of new program.
  \Returns:
\*---------------------------------------------------------------------------*/
{

    XSTATUS stat = X_OK;
    XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;
    XPRIORITY bookingPriority = E_XPRIORITY_NULL;

    if (stat == X_OK) {

        stat = XCATALOG_GetClient(catHandle, &clientID);
    }

    if (stat == X_OK)
	{
		stat = XCLIENT_GetPropNumber(clientID, E_XCLIENT_PROP_BOOKING_PRIORITY,
			(XULONG *) & bookingPriority);
    }
    if (stat == X_OK) {


        stat = CATALOG_SetPropNumberInternal (catHandle,
			progHandle, E_XCATALOG_PROP_BOOKING_CLIENT_ID, clientID, XTRUE);

    }
    if (stat == X_OK) {

        stat = CATALOG_SetPropNumberInternal (catHandle,
			progHandle, E_XCATALOG_PROP_PRIORITY, bookingPriority, XTRUE);

    }

    return CATALOG_DEBUG_RETURN (stat);
}

