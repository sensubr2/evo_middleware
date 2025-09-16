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
#include "ctlg_transcode.h"
#ifdef	XTVSER_FEATURE_METADATA
#include "pcdbif_rmd.h"
#endif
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

PRVFUNC XSTATUS TRANSCODE_SetPropFlags(void);
#ifdef XTVSER_FEATURE_EMD_SUPPORT
PRVFUNC XSTATUS CATALOG_PPVRUPDATE_SetPropFlags(void);
#endif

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
    PropBitmask[E_XCATALOG_PROP_RECORD_REPLAY_DESC] = E_PROP_WRITE_PROTECT;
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
#ifdef FEATURE_OPPV_EXPIRATION_BY_RENTAL
    PropBitmask[E_XCATALOG_PROP_VIEWED]                |= E_PROP_PSC_UPDATE_NEEDED;
#endif /*FEATURE_OPPV_EXPIRATION_BY_RENTAL*/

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
	PropBitmask[E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT]=E_PROP_PSC_UPDATE_NEEDED;
	PropBitmask[E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT]= E_PROP_PSC_UPDATE_NEEDED;
    PropBitmask[E_XCATALOG_PROP_IS_CONTENT_AVAILABLE] = E_PROP_COMMIT_FILTER;
    PropBitmask[E_XCATALOG_PROP_CONTENT_MOVE_STATE] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_TOTAL_SIZE_KB]	= E_PROP_VIRTUAL;

#ifdef XTVSER_FEATURE_XTAG
	PropBitmask[E_XCATALOG_PROP_TAG_INFO] = E_PROP_COMMIT_FILTER;
	PropBitmask[E_XCATALOG_PROP_AUTO_TAG_STATUS] = E_PROP_COMMIT_FILTER;
#endif
#endif

	/**
	 * E_XCATALOG_PROP_FILE_NAME being used in the filter/sort function,
	 * E_XFILTER_FILE_NAME_EXIST/E_XSORT_FILE_NAME.
	 */
	PropBitmask[E_XCATALOG_PROP_FILE_NAME] = E_PROP_COMMIT_FILTER | E_PROP_COMMIT_SORT;

#ifdef XTVSER_FEATURE_BDL
    PropBitmask[E_XCATALOG_PROP_UCRID] = E_PROP_COMMIT_FILTER | E_PROP_COMMIT_SORT;
#endif

	/* set flags for Orchid new properties */
	if(stat == X_OK)	{
		stat = CATALOG_setOrchidPropFlags();
	}

#ifdef E_XCATALOG_PROP_READY_FOR_PLAYBACK
	PropBitmask[E_XCATALOG_PROP_READY_FOR_PLAYBACK] = E_PROP_VIRTUAL;
#endif

#ifdef E_XCATALOG_PROP_IS_READY_FOR_STREAMING
	PropBitmask[E_XCATALOG_PROP_IS_READY_FOR_STREAMING] = E_PROP_VIRTUAL;
#endif
	PropBitmask[E_XCATALOG_PROP_IP_EVT_TYPE] =  E_PROP_NOT_IMPLEMENTED;


	/* set properties flag for catalog plugins functionalities */
	if(stat == X_OK)	{
		stat = CTLG_PLUGINS_SetPropFlags();
	}

	/*Set properties flag for transcoding*/
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT

	TRANSCODE_SetPropFlags();

#endif
#ifdef XTVSER_FEATURE_EMD_SUPPORT
	CATALOG_PPVRUPDATE_SetPropFlags();
#endif
	XDEBUG_LOW_REPORT_1(XDEBUG_LABU_MSG_FLAG,
		"CATALOG_initPropBitmask status: %d",stat);

	XDEBUG_ASSERT(stat == X_OK);

    return stat;
}



#ifdef XTVSER_FEATURE_EMD_SUPPORT
PRVFUNC XSTATUS CATALOG_PPVRUPDATE_SetPropFlags(void)
{
    PropBitmask [E_XCATALOG_PROP_SIGNUP_HANDLE_ID]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_SIGNUP_HANDLE_ROW]                 |= E_PROP_PPVR_UPDATE_REQUIRED;

	/* Enable property updates . */
    PropBitmask [E_XCATALOG_PROP_BOOKING_CLIENT_ID]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET]               |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_STRATEGY_CIMP]                     |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IPVOD_CATALOGUE_ID]                |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IPVOD_PROGRAMME_ID]                |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID]          |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_RATING]                            |= E_PROP_PPVR_UPDATE_REQUIRED;


	/*List of properties for which update should be sent to ppvr*/
	PropBitmask [ E_XCATALOG_PROP_IS_DELETED ]                      |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_EVENT_NAME ]                      |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_EXT_EVENT_DESCR ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_EXT_EVENT_DESCR_EXTENDED ]        |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_LOGICAL_CHANNEL ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;

	PropBitmask [ E_XCATALOG_PROP_VIEWED ]                          |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_SHOW_ITEM ]                       |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_LOCATOR_EVENT ]                   |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_RECORD_BOOKING_STATUS ]           |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS ]         |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask[ E_XCATALOG_PROP_STRATEGY_RECORD ]                  |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask	[ E_XCATALOG_PROP_STRATEGY_REMIND ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask[ E_XCATALOG_PROP_BOOKING_TYPE ]                     |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_IS_DOWNLOAD_EVENT ]               |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_AUTO_TUNE ]                       |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_TEMP ]                            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_STRATEGY_RESUME ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_START_TIME ]                      |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_REMINDER_SHOWN ]                  |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_RECORD_REASON ]                   |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_CANCELLED ]                       |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_DISAPPEARED ]                     |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_KEEP ]                            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_PRIORITY ]                        |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_COPY ]                            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_DELETE_ON_BOOTUP ]                |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_FED ]                             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE ]         |= E_PROP_PPVR_UPDATE_REQUIRED;


	PropBitmask [E_XCATALOG_PROP_CANCELLED]                         |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_PLAYING  ]                         |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS]            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_FAILED            ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_EXPIRATION_TIME      ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_BOOKING_TIME         ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_LAST_POSITION        ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_PROGRAM_SIZE_KB      ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_DISK_QUOTA_ID        ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_DURATION             ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_DURATION_REAL        ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_RECORD_TIME          ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_EVENT_STATUS         ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_RECORD_START_GT_OFFSET]            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_EIT_START_OFFSET     ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_EIT_END_OFFSET       ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_VIEWED_STATUS        ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_REVIEW_BUFFER        ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_SAVE_FROM_RB         ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_SAVE_FROM_RB_EXTENT  ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_COPIED               ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_LAST_POSITION        ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_FULLY_VIEWED      ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_RECORD_REPLAY_DESC   ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_CONTENT_AVAILABLE ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_FILE_NAME            ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_ADDED_AS_LINKED            ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_START_TIME_EXTENSION            ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_FECM_ID            ]             |= E_PROP_PPVR_UPDATE_REQUIRED;

	/* PPV Properties */
	PropBitmask [ E_XCATALOG_PROP_IPPV ]                            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_OPPV ]                            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_MED ]                             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_PRICE_STR ]                       |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_CA_VIEWED ]                       |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_PURCHASE_TAG ]                    |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_CA_SERV_DATA ]                    |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_CA_SERV_DATA_LENGTH ]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_GP_CORRECTION ]                   |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_MULTI_OFFER_METADATA ]            |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [ E_XCATALOG_PROP_OPPV_OPCODE ]                     |= E_PROP_PPVR_UPDATE_REQUIRED;

	/* PPV - HEP Properties */
	PropBitmask [E_XCATALOG_PROP_HEP_PURCHASED    ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_OFFER_ID         ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;

	/* Series Properties */
	PropBitmask [E_XCATALOG_PROP_UCRID            ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_UCRID_EXPIRY_DATE]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_SERIES_ID        ]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_EST_OFFER]                      |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_LINEAR_EPISODE_NUMBER]             |= E_PROP_PPVR_UPDATE_REQUIRED;

	/* PDL Properties */
	PropBitmask [ E_XCATALOG_PROP_IS_DOWNLOAD_EVENT ]               |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_PROGRESSIVE_VIEW_ALLOWED]       |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME]      |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_CONTENT_SRC_URL]                   |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_CONTENT_OECM_URL]                  |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB]          |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_XTV_S_ASSET_ID]                    |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_PURCHASE_PACKETS]                  |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_PURCHASE_PACKET_VALID]             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS]           |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_PLAYBACK_RECOMMENDED]              |= E_PROP_PPVR_UPDATE_REQUIRED;


	PropBitmask [E_XCATALOG_PROP_IMPEXP_STATE_CONT]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IMPEXP_STATE_MD]                   |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_START_TIME]                        |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_CIMP_DURATION]                     |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS]        |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_END_TIME]                          |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_PROGRAM_FINAL_DOWNLOAD_SIZE_BYTES] |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_QUOTA_RESERVED]                 |= E_PROP_PPVR_UPDATE_REQUIRED;


	/* Transcoding Properties */
	PropBitmask [E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS]          |= E_PROP_PPVR_UPDATE_REQUIRED;


	PropBitmask [E_XCATALOG_PROP_MANUAL_RECORD]                     |= E_PROP_PPVR_UPDATE_REQUIRED;

	/* Signup Properties */

	/* FEATURE_HDD_EXTENDER properties */
	PropBitmask [E_XCATALOG_PROP_CONTENT_MOVE_STATE]                |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_IS_CONTENT_AVAILABLE]              |= E_PROP_PPVR_UPDATE_REQUIRED;


	/* MRDVR properties */
	PropBitmask [E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT]         |= E_PROP_PPVR_UPDATE_REQUIRED;

	PropBitmask [E_XCATALOG_PROP_GENRE]                             |= E_PROP_PPVR_UPDATE_REQUIRED;
	PropBitmask [E_XCATALOG_PROP_CHANNEL_NAME]                      |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_IS_STREAMABLE]                     |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_IS_SIDELOADABLE]                   |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_AUDIO_LANGUAGE]                    |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_TRANSFORM_PERCENTAGE]              |= E_PROP_PPVR_UPDATE_REQUIRED;
	/* ENCRYPTION properties */
    PropBitmask [E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE]           |= E_PROP_PPVR_UPDATE_REQUIRED;

    PropBitmask [E_XCATALOG_PROP_SUBTITLE_LANGUAGE]                 |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_EXTENDED_EVENT_INFO]               |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_IS_FUSION_RECORDING]               |= E_PROP_PPVR_UPDATE_REQUIRED;
    PropBitmask [E_XCATALOG_PROP_IS_EVENT_REF_NOT_DVB_SI]           |= E_PROP_PPVR_UPDATE_REQUIRED;
    return X_OK;
}


PUBFUNC XBOOL CATALOG_IsPPVRUpdateRequired(_in_ XCATALOG_PROP prop_num)
{

	if (PropBitmask[prop_num] & E_PROP_PPVR_UPDATE_REQUIRED)
     {
		   return XTRUE;
	 }
	   return XFALSE;


}

#endif

PRVFUNC XSTATUS TRANSCODE_SetPropFlags(void)
{

    PropBitmask[E_XCATALOG_PROP_PROGRAM_ID] |= 			    E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_DURATION_REAL] |=           E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_TRANSCODE_ERROR_REASON]|=           E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_BOOKING_CLIENT_ID] |=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_PROGRAM_SIZE_KB] |= 	 E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_DISK_QUOTA_ID]|=         E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_LAST_POSITION] |= 		 E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_EXPIRATION_TIME]|=       E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_IS_DELETED]|=            E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_BOOKING_TIME] |=         E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_IS_FAILED]|=            E_PROP_TRANSCODE;
   PropBitmask[E_XCATALOG_PROP_IS_QUOTA_RESERVED] |=    E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_DISK_LABEL] |=    E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_FILE_NAME] |=  E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_UNIQUE_DISK_ID] |=  E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_IS_TO_BE_REMOVED ]|=   E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_SESSION_CONFIG_OPTIONS]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_LIST_POSITION]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_SESSION_TYPE]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_RESUMED]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_SESSION_RESUME_ORDER]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_SESSION_SUSPEND_REASON]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_IS_SESSION_TO_BE_STARTED]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_SESSION_LAST_ERROR]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_MSP_SESSION_STATE]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_STRATEGY_TRANSCODE]|=	 E_PROP_TRANSCODE;
      PropBitmask[E_XCATALOG_PROP_SOURCE_PROG_ID] |= 	 E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_PROFILE_ID] |= 	 E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_BOOKING_CLIENT_NAME] |= 	 E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_BOOKING_STATUS] |=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_LICENSE_BLOB] |= 			 E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_LICENSE_BLOB_LENGTH] |=             E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH] |=             E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_SUB_LICENSE_BLOB] |=             E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_IS_BEING_TRANSFERRED]|=  E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_TOTAL_TRANSFER_COUNT] |=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_CURRENT_TRANSFER_COUNT]|=  E_PROP_TRANSCODE;
     PropBitmask[E_XCATALOG_LICENSE_EXPIRATION_TIME] |=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_BOOKING_TYPE] |= 		 E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_UNIQUE_DISK_ID] |=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_SOURCE_PROG_HANDLE]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_AUDIO_ENCODING_TYPE]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_AUDIO_LANGUAGE]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSFERRED_TO_DEVICE]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSFORM_COMPLETION_TIME]|= E_PROP_TRANSCODE;
    PropBitmask[ E_XCATALOG_PROP_PLAYING ]|=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_MSP_SCHEDULE_REASON]|=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_MSP_REORDER_STATUS]|=  E_PROP_TRANSCODE;
    PropBitmask[E_XCATALOG_PROP_TRANSFORM_PERCENTAGE]|=  E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_SUBTITLE_ENCODING_TYPE]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_SUBTITLE_LANGUAGE]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_SIGNUP_ID]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_SERIES_ID]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_TRANSCODE_IS_LINKED_TO_SERIES]|= E_PROP_TRANSCODE;

	PropBitmask[E_XCATALOG_PROP_FULL_FILE_PATH]|= E_PROP_TRANSCODE;
	PropBitmask[E_XCATALOG_PROP_FULL_FILE_PATH]|= E_PROP_VIRTUAL;

	PropBitmask[E_XCATALOG_PROP_EVENT_NAME]  |=      E_PROP_FOREIGN;
	PropBitmask[E_XCATALOG_PROP_LOGICAL_CHANNEL] |=  E_PROP_FOREIGN;
	PropBitmask[E_XCATALOG_PROP_CHANNEL_NAME] |=     E_PROP_FOREIGN;
    PropBitmask[E_XCATALOG_PROP_EXT_EVENT_DESCR] |=  E_PROP_FOREIGN;
    PropBitmask[E_XCATALOG_PROP_SIGNUP_HANDLE_ID] |= E_PROP_FOREIGN;
    PropBitmask[E_XCATALOG_PROP_SIGNUP_HANDLE_ROW] |=E_PROP_FOREIGN;
    PropBitmask[E_XCATALOG_PROP_EXTENDED_EVENT_INFO_ADDITIONAL] |=E_PROP_FOREIGN;
    PropBitmask[E_XCATALOG_PROP_SERIES_ID] |=E_PROP_FOREIGN;
#ifdef E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME
	PropBitmask[E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME] |=E_PROP_FOREIGN;

#endif
	PropBitmask[E_XCATALOG_PROP_RATING] |=E_PROP_FOREIGN;
	PropBitmask[E_XCATALOG_PROP_GENRE] |=E_PROP_FOREIGN;
	PropBitmask[E_XCATALOG_PROP_FLAGS] |=E_PROP_FOREIGN;
	PropBitmask[E_XCATALOG_PROP_CONTENT_ID] |=E_PROP_FOREIGN;
    return X_OK;

}


PUBFUNC XBOOL CATALOG_IsForeignProperty(_in_ XCATALOG_PROP prop_num)
{

	if (PropBitmask[prop_num] & E_PROP_FOREIGN)
     {
		   return XTRUE;
	 }
	   return XFALSE;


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
PUBFUNC XBOOL CATALOG_IsTranscodeProp (_in_ XCATALOG_PROP prop_num)
{
    if (PropBitmask[prop_num] &  E_PROP_TRANSCODE) {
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
					stat = XCATALOG_FindById(catalog_internal_handle,&group_prog_handle,group_program_id);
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



PUBFUNC XSTATUS CATALOG_GetDefaultStringValue(_in_ XCATALOG_PROP     prop_num,void* val)
{



	switch(prop_num)

	{

		case E_XCATALOG_PROP_LANG_NAME:
			strcpy((char*)val ,"eng");
			break;


		case E_XCATALOG_PROP_CONTENT_OECM_URL:
		case E_XCATALOG_PROP_UNIQUE_DISK_ID:
	 	case E_XCATALOG_PROP_BOOKING_DEVICE:
#if (defined(XTVSER_CONFIG_PROJECT_MOR)&& defined(XTVSER_FEATURE_METADATA))
		case E_XCATALOG_PROP_COUNTRY_OF_RELEASE:
		case E_XCATALOG_PROP_MARKET_MESSAGE:
#endif
		case E_XCATALOG_PROP_CONTENT_SRC_URL:

			strcpy((char*)val,"");
			break;

		default:
				strcpy((char*)val ,"");


	}

	return X_OK;

}
PUBFUNC XSTATUS CATALOG_GetDefaultBoolValue(_in_ XCATALOG_PROP     prop_num,void* val)
{


	switch(prop_num)
	{

		/*bool zeros*/
		case E_XCATALOG_PROP_STRATEGY_RECORD:
		case E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD:
		case E_XCATALOG_PROP_STRATEGY_LINK:
		case E_XCATALOG_PROP_STRATEGY_SERIES:
		case E_XCATALOG_PROP_STRATEGY_RESUME:
		case E_XCATALOG_PROP_STRATEGY_REMIND:
		case E_XCATALOG_PROP_PLAYING:
		case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:
		case E_XCATALOG_PROP_SCHEDULE_INFO_IS_INVALID:
		case E_XCATALOG_PROP_PURCHASE_PACKET_VALID:
		case E_XCATALOG_PROP_IS_GROUP_HEADER:
		case E_XCATALOG_PROP_HEP_VIEWED:
		case E_XCATALOG_PROP_IS_LOCAL_PLAYBACK:
		case E_XCATALOG_PROP_SYSTEM_SHAREABLE:
		case E_XCATALOG_PROP_IS_RECORDING_SHAREABLE:

		case E_XCATALOG_PROP_XPUSH_STATUS_NOTIFY_SIGNUP:
		case E_XCATALOG_PROP_RB_FAILED_EVENT:
		case E_XCATALOG_PROP_RB_SIZE_COUNTED:
		case E_XCATALOG_PROP_DELETE_ON_BOOTUP:
		case E_XCATALOG_PROP_IS_MARKETING_VIDEO:
		case E_XCATALOG_PROP_IS_TRAILER:
		case E_XCATALOG_PROP_IS_THUMBNAIL_EXISTS:
		case E_XCATALOG_PROP_CLIENT_BOOKING_DELETED:
		case E_XCATALOG_PROP_VIEWED:
		case E_XCATALOG_PROP_CA_VIEWED:
		case E_XCATALOG_PROP_SCHEDULE_CHANGED:
		case E_XCATALOG_PROP_PARENT_EVENT_VALID:
		case E_XCATALOG_PROP_COPY:
		case E_XCATALOG_PROP_COPIED:
		case E_XCATALOG_PROP_KEEP:
		case E_XCATALOG_PROP_RADIO_SERVICE:
		case E_XCATALOG_PROP_IS_EIT_ARRIVED:
		case E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW:
#ifdef E_XCATALOG_PROP_IS_ENTITLED
		case E_XCATALOG_PROP_IS_ENTITLED:
#endif
		case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED:

		case E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE:
		case E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED:
		case E_XCATALOG_PROP_IS_TEMP_BACKGROUND:
		case E_XCATALOG_PROP_RECALC_EXPIRATION_TIME:
		case E_XCATALOG_PROP_IS_RE_PURCHASABLE:
		case E_XCATALOG_PROP_MULTI_PART:
		case E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE:
		case E_XCATALOG_PROP_IS_EVENT_TRACKED:
		case E_XCATALOG_PROP_CANCELLED:
        case    E_XCATALOG_PROP_IPPV:
        case  E_XCATALOG_PROP_OPPV:
        case    E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET:
			*(XBOOL*)val = XFALSE;
			break;

		case E_XCATALOG_PROP_IS_CONTENT_AVAILABLE:
		case E_XCATALOG_PROP_TAPING_ALLOWED:
		case E_XCATALOG_PROP_IS_ENABLE_GT_USE:

			*(XBOOL*)val = XTRUE;
			break;
		default:
			*(XBOOL*)val = XFALSE;
			XDEBUG_LOW_REPORT_1(0,"NO case for this property %d .Returning FALSE.Pls add the case \n",prop_num);
	}

	return X_OK;



}
PUBFUNC XSTATUS CATALOG_GetDefaultLongValue(_in_ XCATALOG_PROP     prop_num,void* val)
{

	return	CATALOG_GetDefaultNumberValue(prop_num,val);
}

PUBFUNC XSTATUS CATALOG_GetDefaultShortValue(_in_ XCATALOG_PROP     prop_num,void* val)
{


	XULONG value;
	XSTATUS stat = X_OK;

	stat = CATALOG_GetDefaultNumberValue(prop_num,(void*) &value);
	*(XUSHORT*)val = (XUSHORT)value;

	return X_OK;

}
PUBFUNC XSTATUS CATALOG_GetDefaultCharValue(_in_ XCATALOG_PROP     prop_num,void* val)
{

	XULONG value;
	XSTATUS stat;

	stat = CATALOG_GetDefaultNumberValue(prop_num,(void*)&value);
	*(XUCHAR*)val = (XUCHAR)value;

	return X_OK;

}
PUBFUNC XSTATUS CATALOG_GetDefaultXI64Value(_in_ XCATALOG_PROP     prop_num,void* val)
{
	return X_OK;
}
PUBFUNC XSTATUS CATALOG_GetDefaultDataValue(_in_ XCATALOG_PROP     prop_num,void* val)
{
        XSTATUS stat;
        XLOCATOR_EVENT locator_event;
        	MW_EVENT_REF event_ref;
            event_ref.service_id = (XUSHORT)0;
            event_ref.transport_stream_id = (XUSHORT)0;
            event_ref.original_network_id = (XUSHORT)0;
    event_ref.event_id = (XUSHORT)0;

            stat = XMW_LOCATOR_EVENT_Make(XTRUE,event_ref,&locator_event);


	switch(prop_num)
	{

#ifdef E_XCATALOG_PROP_OPPV_OPCODE

		case E_XCATALOG_PROP_OPPV_OPCODE:

			((XDATA*)val)->length = XCATALOG_OPPV_CODE_DATA_MAX_LEN;
			memcpy(((XDATA*)val)->data,"\0\0\0\0\0",XCATALOG_OPPV_CODE_DATA_MAX_LEN);
			break;
#endif
#if (defined(XTVSER_CONFIG_PROJECT_MOR)&& defined(XTVSER_FEATURE_METADATA))
		case E_XCATALOG_PROP_MEDIA_POSTER:
			((XDATA*)val)->length = XCATALOG_RMD_MEDIA_DATA_MAX_SIZE;
			memset(((XDATA*)val)->data,'\0',XCATALOG_RMD_MEDIA_DATA_MAX_SIZE);
			break;
		case E_XCATALOG_PROP_AUDIO_LANGUAGE:
			((XDATA*)val)->length = XCATALOG_RMD_AUDIO_LANGUAGE_MAX_SIZE;
			memset(((XDATA*)val)->data,'\0',XCATALOG_RMD_AUDIO_LANGUAGE_MAX_SIZE);
			break;
		case E_XCATALOG_PROP_SUBTITLE_LANGUAGE:
			((XDATA*)val)->length = XCATALOG_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE;
			memset(((XDATA*)val)->data,'\0',XCATALOG_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE);
			break;
		case E_XCATALOG_PROP_CRITIC_REVIEW:
			((XDATA*)val)->length = XCATALOG_RMD_EVENT_CRITIC_LIST_MAX_SIZE;
			memset(((XDATA*)val)->data,'\0',XCATALOG_RMD_EVENT_CRITIC_LIST_MAX_SIZE);
			break;
		case E_XCATALOG_PROP_AWARD_INFO:
			((XDATA*)val)->length = XCATALOG_RMD_AWARD_LIST_MAX_SIZE;
			memset(((XDATA*)val)->data,'\0',XCATALOG_RMD_AWARD_LIST_MAX_SIZE);
			break;

		case E_XCATALOG_PROP_KEYWORD_TAG:
			((XDATA*)val)->length = XCATALOG_RMD_KEYWORD_TAG_LIST_MAX_SIZE;
			memset(((XDATA*)val)->data,'\0',XCATALOG_RMD_KEYWORD_TAG_LIST_MAX_SIZE);
			break;


		case E_XCATALOG_PROP_CREDIT_INFO:
			((XDATA*)val)->length = XCATALOG_RMD_CREDIT_MAX_SIZE;
			memset(((XDATA*)val)->data,'\0',XCATALOG_RMD_CREDIT_MAX_SIZE);
			break;

#endif
    case E_XCATALOG_PROP_LOCATOR_EVENT:

        ((XDATA*)val)->length = sizeof(locator_event);
                memcpy(((XDATA*)val)->data,&locator_event,sizeof(locator_event));
                break;

        case E_XCATALOG_PROP_CONTENT_SKIP_OFFSETS:
             ((XDATA*)val)->length = XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN;
             memset(((XDATA*)val)->data,0x00,XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN);
             break;

		default:
			((XDATA*)val)->length = 0;
			XDEBUG_LOW_REPORT_1(0,"NO case for this property %d .Returning 0 size .Pls add the case \n",prop_num);


	}


	return X_OK;
}
PUBFUNC XSTATUS CATALOG_GetDefaultNumberValue(_in_ XCATALOG_PROP     prop_num,void* val)
{



	switch(prop_num)
	{
		case E_XCATALOG_PROP_START_TIME:
		case E_XCATALOG_PROP_DURATION:
		case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
		case E_XCATALOG_PROP_INTERNAL_REMIND_STATUS:
		case E_XCATALOG_PROP_EVENT_STATUS:
		case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY:
		case E_XCATALOG_PROP_ADDED_AS_LINKED:
		case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY:
		case E_XCATALOG_PROP_ACTION_ON_FINISH_PROCESS_FALSE:
		case E_XCATALOG_PROP_RECORD_REASON:
		case E_XCATALOG_PROP_CONFLICT_EXISTS:
		case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY:
		case E_XCATALOG_PROP_RECORD_TIME:

		case E_XCATALOG_PROP_LINK_ID :
		case E_XCATALOG_PROP_LEAD_ID:

		case E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY:
		case E_XCATALOG_PROP_RENTAL_PERIOD:
		case E_XCATALOG_PROP_PPVMAN_ID:
		case E_XCATALOG_PROP_DELETE_STRATEGY:
		case E_XCATALOG_PROP_CLIENT_BITS:
		case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT:
		case E_XCATALOG_PROP_RB_END_TIME_EVENT:
#ifdef RECORD_EXTENSIONS
		case E_XCATALOG_PROP_START_TIME_EXTENSION:
		case E_XCATALOG_PROP_END_TIME_EXTENSION:
#endif

		case E_XCATALOG_PROP_GP_CORRECTION	 :
		case E_XCATALOG_PROP_PECM_STATE:
		case E_XCATALOG_PROP_RETRY_TIME :
		case E_XCATALOG_PROP_COPY_INDEX:
		case E_XCATALOG_PROP_STREAM_ENCODING_TYPE  :
		case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE:
		case E_XCATALOG_PROP_REMINDER_SHOWN :
		case E_XCATALOG_PROP_RECORD_STATE :
		case E_XCATALOG_PROP_HISTORY_STATE	:
		case E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME :
		case E_XCATALOG_PROP_UCRID :
		case E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME :
		case E_XCATALOG_PROP_XPUSH_PRIORITY :
		case E_XCATALOG_PROP_BUY_WIN_START :
		case E_XCATALOG_PROP_BUY_WIN_END :
		case E_XCATALOG_PROP_WIN_PRICE :
		case E_XCATALOG_PROP_CA_FLAGS :

		case E_XCATALOG_PROP_GENRE :
#ifdef XTVSER_FEATURE_EGT_EXTENSION

		case E_XCATALOG_PROP_END_GUARD_TIME_EXTENSION:
#endif

#ifdef E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH
		case E_XCATALOG_PROP_EXTENDED_EVENT_INFO_LENGTH:
#endif


#ifdef XTVSER_CONFIG_PROJECT_MOR
		case E_XCATALIOG_PROP_ACTUAL_BODY_START_TIME :
		case E_XCATALOG_PROP_CATCHUP_BROADCAST_START_TIME :
		case E_XCATALOG_PROP_RECORD_REPLAY_DESC:
#endif
		case E_XCATALOG_PROP_SERVICE_TYPE:
		case E_XCATALOG_PROP_OFFER_ID :
#ifdef XTVSER_CONFIG_PROJECT_MOR
		case E_XCATALOG_PROP_REMOTE_PLAY_SESSION_COUNT :
		case E_XCATALOG_PROP_CLIENT_PLAY_POSITION :
#endif
		case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS :
#if (defined(XTVSER_CONFIG_PROJECT_MOR)&& defined(XTVSER_FEATURE_METADATA))
		case E_XCATALOG_PROP_STAR_RATING:
		case E_XCATALOG_PROP_EPISODE_NUMBER:
		case E_XCATALOG_PROP_SEASON_NUMBER:
		case E_XCATALOG_PROP_YEAR_OF_RELEASE  :
		case E_XCATALOG_PROP_EVENT_CA_TYPE :
		case E_XCATALOG_PROP_IS_RMD_PROPS_UPDATED	:
#endif

#ifndef XTVSER_FEATURE_COLLAPSE
		case E_XCATALOG_PROP_COLLAPSE_HIDDEN:
		case E_XCATALOG_PROP_COLLAPSE_VIEWED:
		case E_XCATALOG_PROP_COLLAPSE_RECORDED:
		case E_XCATALOG_PROP_COLLAPSE_ON_DEMAND:
		case E_XCATALOG_PROP_COLLAPSE_ON_DEMAND_BOX_OFFICE:
		case E_XCATALOG_PROP_SEARCH_BY_PARAMS:
#endif
#ifndef XTVSER_FEATURE_IP_PROGRAMS
		case E_XCATALOG_PROP_IPVOD_CATALOGUE_ID:
		case E_XCATALOG_PROP_IPVOD_PROGRAMME_ID:
		case E_XCATALOG_PROP_IPVOD_GROUP_PROGRAMME_ID:
#endif

#ifdef XTVSER_FEATURE_PULLVOD
		case E_XCATALOG_PROP_IPVOD_ASSET_TYPE:
		case E_XCATALOG_PROP_IS_TRAILER_EXISTS:
		case E_XCATALOG_PROP_MEMBERS_NUM:
		case E_XCATALOG_PROP_MEMBERS_NOT_VIEWED:
#endif

#ifdef XTVSER_FEATURE_PDL
		case E_XCATALOG_PROP_IMPEXP_STATE_MD:
		case E_XCATALOG_PROP_IMPEXP_STATE_CONT:

		case E_XCATALOG_PROP_XTV_S_ASSET_ID_LENGTH:


#ifdef E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT
		case E_XCATALOG_PROP_MSP_SESSION_RETRY_ATTEMPT:
#endif
		case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
		case E_XCATALOG_PROP_DOWNLOAD_COMPLETION_STATUS:
		case E_XCATALOG_PROP_END_TIME:
		case E_XCATALOG_PROP_CIMP_DURATION:
#endif

#ifdef XTVSER_FEATURE_BDL
		case E_XCATALOG_PROP_PROGRAM_EXPECTED_LOW_BYTE:
		case E_XCATALOG_PROP_LAST_TRANMISSION_TIME:
		case E_XCATALOG_PROP_CE_POSITION_IN_TE:
		case E_XCATALOG_PROP_BDL_MGR_STATUS:
		case E_XCATALOG_PROP_PARTIAL_CHUNK_POLICY:


#endif

		case E_XCATALOG_PROP_SERIES_ID:
			*(XULONG*)val =0;
			break;
		case E_XCATALOG_PROP_FED:
		case E_XCATALOG_PROP_MED:
		case E_XCATALOG_PROP_PED:
		case E_XCATALOG_PROP_PVOD_EXPIRATION_TIME:
#ifdef XTVSER_FEATURE_PVOD_CONTROL

		case E_XCATALOG_PROP_HEADEND_PVOD_EXPIRATION_TIME:
#endif
			*(XULONG*)val =XCATALOG_EXP_DATE_DEFAULT;
			break;
		case E_XCATALOG_PROP_RECORD_START_GT_OFFSET:
		case E_XCATALOG_PROP_RECORD_END_GT_OFFSET:
		case E_XCATALOG_PROP_RECORD_START_REX_OFFSET:
		case E_XCATALOG_PROP_RECORD_END_REX_OFFSET:
		case E_XCATALOG_PROP_EIT_START_OFFSET:
		case E_XCATALOG_PROP_EIT_END_OFFSET :
		case E_XCATALOG_PROP_SCHEDULED_START_OFFSET:
		case E_XCATALOG_PROP_SCHEDULED_END_OFFSET :
		case E_XCATALOG_PROP_RB_RECORD_START_POSITION :
			*(XULONG*)val =XDURATION_MAX;
			break;

		case E_XCATALOG_PROP_SHOW_ITEM:
			*(XULONG*)val =1;
			break;

		case E_XCATALOG_PROP_RB_ID :
			*(XULONG*)val =RB_ID_ILLEGAL;
			break;

		case E_XCATALOG_PROP_TEMP_CLIENT_ID :
			*(XULONG*)val =XCLIENT_ILLEGAL_ID;
			break;



		case E_XCATALOG_PROP_PLANNER_FLAGS	:
			*(XULONG*)val =F_XPLANNER_FLAGS_PLANNER;
			break;
		case E_XCATALOG_PROP_SIGNUP_HANDLE_ROW :
		case E_XCATALOG_PROP_FECM_ID:
			*(XULONG*)val = 0xffff;
			break;
		case E_XCATALOG_PROP_FG_DEST_ID:
			*(XULONG*)val = XPVR_DEST_ID_ILLEGAL;
			break;

		case E_XCATALOG_PROP_EXPIRATION_POLICY:
			*(XULONG*)val =F_XEXPIRATION_POLICY_IPPV ;
			break;
		case E_XCATALOG_PROP_VALID_FROM_VERSION_NUMBER:
			*(XULONG*)val =XTV_PVOD_VERSION_NUMBER ;
			break;
#ifdef XTVSER_FEATURE_PULLVOD
		case E_XCATALOG_PROP_IPVOD_EXPIRY_DATE :
			*(XULONG*)val =XCATALOG_EXP_DATE_DEFAULT ;
			break;

#endif

            case E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE :
                    *(XULONG*)val = XCONTENT_ENCRYPTION_TYPE_CA;
                    break;


	default:
			*(XULONG*)val =0 ;
			XDEBUG_LOW_REPORT_1(0,"NO case for this property %d .Returning 0.Pls add the case \n",prop_num);
	}
	return X_OK;

}
/*===========================================================================*/
PUBFUNC XSTATUS CATALOG_SetDefaultValues (	XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle)
{

	/*all program updates flags are cleared in beginning*/
	XUCHAR updates = UPDATE_DEFAULT;
	XSTATUS stat = X_OK ;				/*function status*/
	X_EXT_FLAGS	ext_flags = 0;
	X_CONFLICT_FLAGS ext_conflict_bits = 0;
	MW_EVENT_REF event_ref;
	XLOCATOR_EVENT locator_event;
    XCATALOG_CONTENT_MOVE_STATE content_move_state = E_XCATALOG_CONTENT_MOVE_STATE_UNDEF;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
     XDEVMAN_LOGICAL_DEVICE_HANDLE devices_handle[XDEVMAN_MAX_DEVICES];
     XUSHORT   devices_num = 0;
     XDATA dev_val;
     XUCHAR disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN] = {0};
     XULONG capable_check;
#endif
#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	XUCHAR* series_id_invalid = "\0\0\0\0\0\0";
	XDATA series_id;
#endif

#ifdef E_XCATALOG_PROP_OPPV_OPCODE
	XUCHAR* opcode_invalid = (XUCHAR*)"\0\0\0\0\0";
	XDATA	 oppv_code;
#endif
    XDVB_SERVICE_GENRE_INFO service_genre;
    XDATA xservice_genre;

#ifdef E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME
	XLONG offset_invalid = 0x7FFFFFFF;
#endif

#if (defined(XTVSER_CONFIG_PROJECT_MOR)&& defined(XTVSER_FEATURE_XTAG))
	XI64 bitval;
#endif

#if (defined(XTVSER_CONFIG_PROJECT_MOR)&& defined(XTVSER_FEATURE_METADATA))
	PCDB_RMD_MEDIA_DATA media_Data;
	PCDB_RMD_AUDIO_LANGUAGE_LIST audio_list;
	PCDB_RMD_SUBTITLE_LANGUAGE_LIST subtitle_list;
	PCDB_RMD_EVENT_CRITIC_LIST critic_list;
	PCDB_RMD_AWARD_LIST award_list;
	PCDB_RMD_KEYWORD_TAG keword_tag;
	PCDB_RMD_CREDIT credit_list;
	XDATA meta_data;

#endif

	XUSHORT i =0;


#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	XTRANSCODE_PROGRAM_ID_LIST transcode_program_ids = {{0}};
	XTRANSCODE_PROFILE_ID_LIST profile_id = {{0,}};
	XDATA  transProgDetails;
#endif
    XUCHAR  content_group_str[] = "";
    XDATA content_group_id;
	XAUDIO_INFO audio_info;
	XAUDIO_TYPE audio_type ;
	XDATA audio_data;

    XUCHAR skip_offset_info[XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN] = {0x00};
    XDATA  content_skip_offsets;

    content_group_id.data = (XUCHAR *)content_group_str;

    content_group_id.length = 0;

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
	series_id.data = series_id_invalid;
	series_id.length = MW_MAX_SERIES_ID_SIZE;
#endif

#ifdef E_XCATALOG_PROP_OPPV_OPCODE
	oppv_code.data = opcode_invalid;
	oppv_code.length = XCATALOG_OPPV_CODE_DATA_MAX_LEN;
#endif
    XI64 pts_val;

    memset(&audio_info, 0, sizeof(audio_info));
    memset(&service_genre, 0, sizeof(service_genre));

	/*we need to set directly temp into DB ,
	since afterwards we use temp in set prop*/
	if (stat == X_OK) {
		UPDATE_SET_TEMP(updates);
		UPDATE_SET_NEW(updates);

	//	stat = XINFO_Write_Prop_Num (cat_handle, prog_handle,
			//E_XCATALOG_PROP_UPDATES_TEMPORARY, updates);

        XCATALOG_SetPropNumber(cat_handle, prog_handle,
			E_XCATALOG_PROP_UPDATES_TEMPORARY, updates);

	}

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

	/* Set client related defaults. */
	if (stat == X_OK) {

		stat = CATALOG_setPerClientDefaults(cat_handle,
			prog_handle);

	}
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
	if (stat == X_OK) {
		stat = CATALOG_SetPropStringInternal(cat_handle,
			prog_handle, E_XCATALOG_PROP_FUSION_VFILE_LOCATOR, (XUCHAR *)"", XTRUE);
	}

    if (stat == X_OK){
        stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_ARCHIVE_CONTENT, (XULONG)E_XARCHIVE_STATE_UNDEF, XTRUE);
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
            prog_handle, E_XCATALOG_PROP_LINEAR_EPISODE_NUMBER, (XULONG) 0, XFALSE);

    }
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

	if (stat == X_OK)
	{
		for(i=0; i<BYTES_SERVICE_GENRE_LEN;i++){
			service_genre.genre_list[i] = 0;
			}
		service_genre.genre_list_size = (XUCHAR)0;

		xservice_genre.data = (XUCHAR *)&service_genre ;
		xservice_genre.length = sizeof(service_genre);
		stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_SERVICE_GENRE, (XCDATA*)&xservice_genre, XFALSE);

	}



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
    if(stat==X_OK)
        stat=CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_REPLAY_DESC, (XUCHAR)0, XFALSE);
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT

    if(stat==X_OK)
    {
        stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, devices_handle,&devices_num);

        if(stat==X_OK)
        {
            for(i = 0; i< devices_num;i++)
            {
                dev_val.data = (XUCHAR *)&capable_check;
                dev_val.length = sizeof(XULONG);
                stat = XDEVMAN_GetLogicalDeviceProp(devices_handle[i],XDEVMAN_LOGICAL_DEVICE_PROP_CAPABILITIES_FLAG,&dev_val);
                XDEBUG_LOW_REPORT_1(0u,"Capability flag = %d",capable_check);
                if((stat == X_OK) && (((capable_check) & XDEVMAN_LD_CAPABILITY_PVR) != 0))
                {
                    dev_val.data = disk_id;
                    dev_val.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
                    stat = XDEVMAN_GetLogicalDeviceProp(devices_handle[i],XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&dev_val);
                    break;
                }
            }
            if(stat==X_OK)
            {
                stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID,
                                                    (XUCHAR *)disk_id, XFALSE);
            }
        }
    }

#else
    if(stat==X_OK)
        stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_UNIQUE_DISK_ID,
                                                (XUCHAR *)"", XFALSE);

#endif
        if(stat==X_OK)
         stat = CATALOG_SetPropNumberInternal(cat_handle , prog_handle ,E_XCATALOG_PROP_CONTENT_MOVE_STATE,content_move_state,XFALSE);
         if(stat==X_OK)
         stat = CATALOG_SetPropBooleanInternal(cat_handle ,prog_handle ,E_XCATALOG_PROP_IS_CONTENT_AVAILABLE,XTRUE,XFALSE);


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
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_HEP_VIEWED,XFALSE,XFALSE);
        }

		if(stat == X_OK) {
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_ID,(XCDATA *)&content_group_id,XFALSE);
		}

		if(stat == X_OK) {
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_INSTANCE_ID,(XCDATA *)&content_group_id,XFALSE);
		}
		if(stat == X_OK) {
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_GROUP_ID,(XCDATA *)&content_group_id,XFALSE);
		}

        if(stat == X_OK) {
            stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PARENT_GROUP_ID,(XCDATA *)&content_group_id,XFALSE);
        }

        if(stat == X_OK) {
            stat = stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_PARENT_GROUP_ID_LENGTH,0,XFALSE);
        }

		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PDL_DURATION_CONVERTED,XFALSE,XFALSE);
		}

		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_MSP_REORDER_STATUS,0,XFALSE);
		}

#ifdef XTVSER_FEATURE_XTAG
		if(stat == X_OK)
		{
			XI64SetLong(&bitval,0,0);
			stat = CATALOG_SetPropXI64Internal(cat_handle,prog_handle,E_XCATALOG_PROP_TAG_INFO,&bitval,XFALSE);
		}
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_AUTO_TAG_STATUS,(XULONG) AUTOTAG_CHECK_NOT_INITIATED,XFALSE);
		}
#endif
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_BLOCK_EVENT_RENAME,XFALSE,XFALSE);

        }
		if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle, E_XCATALOG_PROP_PLAYBACK_RECOMMENDED,XFALSE,XFALSE);

        }

		if(stat == X_OK)
		{
                stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_LICENSE_BLOB_LENGTH,0, XFALSE);
        }
		if(stat == X_OK)
		{
                stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SUB_LICENSE_BLOB_LENGTH,0, XFALSE);
        }

        if(stat == X_OK){
            stat = CATALOG_SetPropStringInternal(cat_handle,prog_handle, E_XCATALOG_PROP_GROUP_TITLE,(XUCHAR *)"",XFALSE);
        }

        if(stat == X_OK){
            stat = CATALOG_SetPropStringInternal(cat_handle,prog_handle, E_XCATALOG_PROP_PARENT_GROUP_TITLE,(XUCHAR *)"",XFALSE);
        }

        if(stat == X_OK){
            stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_GROUP_TYPE,
            0,XFALSE);
        }

        if(stat == X_OK){
            stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle, E_XCATALOG_PROP_PARENT_GROUP_TYPE,0,XFALSE);
        }

        if(stat == X_OK) {
                stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CONTENT_INSTANCE_ID_LENGTH,
                        0,XFALSE);
        }
     	if(stat == X_OK)
     	{

			audio_info.num_of_stream_info = 0;
			audio_type.encoding_type = XSTREAM_ENCODING_TYPE_UNDEF;
			strcpy((char *)audio_type.lang,"");
			for(i=0;i<XCATALOG_AUDIO_INFO_SIZE;i++){
				audio_info.audio_info_array[i] = audio_type;
			}
			audio_data.data = (XUCHAR *)&audio_info;
			audio_data.length = sizeof(XAUDIO_INFO);
			stat = CATALOG_SetPropDataInternal(cat_handle,prog_handle,E_XCATALOG_PROP_AUDIO_INFORMATION ,(XCDATA *)&audio_data,XFALSE);
     	}


        if(stat == X_OK)
		{
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                                                  E_XCATALOG_PROP_IS_SIDELOADABLE,
                                                  XTRUE,XFALSE);

        }

        if(stat == X_OK)
	    {
			stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                                                  E_XCATALOG_PROP_IS_STREAMABLE
			                                     ,XTRUE,XFALSE);

        }

        if(stat == X_OK)
        {
            stat = CATALOG_SetPropBooleanInternal(cat_handle, prog_handle,
                                                 E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT
                                                 ,XFALSE,XFALSE);
        }

#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT
	if(stat == X_OK)
		{
			stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_TOTAL_TRANSCODE_SIZE_KB,0, XFALSE);
		}

		if(stat == X_OK)
		{
                stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_ACTIVE_TRANSCODE_SESSIONS_COUNT,0, XFALSE);
        }
		if(stat == X_OK)
		{
                stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_ACTIVE_TRANSFER_SESSION_COUNT,0, XFALSE);
        }

		if(stat == X_OK)
		{
            for (i =0 ;i<XCATALOG_MAX_TRANS_PROFILE_IDS;i++)
            {
                transcode_program_ids.TransProgramId[i] = XPROGRAM_ID_ILLEGAL;
                profile_id.TransProfileId[i] = XPROFILE_ID_ILLEGAL;
            }
			transProgDetails.data = (XUCHAR*)&transcode_program_ids;
			transProgDetails.length = sizeof(XTRANSCODE_PROGRAM_ID_LIST);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_TRANSCODE_PROG_IDS,(XCDATA *)&transProgDetails, XFALSE);
		}

		if(stat == X_OK)
		{

			transProgDetails.data = (XUCHAR*)&profile_id;
			transProgDetails.length = sizeof(XTRANSCODE_PROFILE_ID_LIST);
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_TRANSCODE_BOOKING_PROFILES,(XCDATA *)&transProgDetails, XFALSE);
		}
#endif

#endif
		/*properties for companion devices-END*/

	/* set last property with do_commit = XTRUE*/
#if (defined(XTVSER_CONFIG_PROJECT_MOR)&& defined(XTVSER_FEATURE_METADATA))

		if(stat == X_OK){
			meta_data.data = (XUCHAR*)&media_Data;
			memset(meta_data.data,'\0',XCATALOG_RMD_MEDIA_DATA_MAX_SIZE);
			meta_data.length = XCATALOG_RMD_MEDIA_DATA_MAX_SIZE;
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MEDIA_POSTER,(XCDATA *)&meta_data,XFALSE);
		}
		if(stat == X_OK){
			meta_data.data = (XUCHAR*)&audio_list;
			memset(meta_data.data,'\0',XCATALOG_RMD_AUDIO_LANGUAGE_MAX_SIZE);
			meta_data.length = XCATALOG_RMD_AUDIO_LANGUAGE_MAX_SIZE;
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_AUDIO_LANGUAGE,(XCDATA *)&meta_data,XFALSE);
		}
		if(stat == X_OK){
			meta_data.data = (XUCHAR*)&subtitle_list;
			memset(meta_data.data,'\0',XCATALOG_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE);
			meta_data.length = XCATALOG_RMD_SUBTITLE_LANGUAGE_LIST_MAX_SIZE;
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_SUBTITLE_LANGUAGE,(XCDATA *)&meta_data,XFALSE);
		}

		if (stat == X_OK) {
			stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_COUNTRY_OF_RELEASE, (XUCHAR *)"", XFALSE);
		}
		if (stat == X_OK) {
			stat = CATALOG_SetPropStringInternal(cat_handle, prog_handle, E_XCATALOG_PROP_MARKET_MESSAGE, (XUCHAR *)"", XFALSE);
		}
		if(stat == X_OK){
			meta_data.data = (XUCHAR*)&critic_list;
			memset(meta_data.data,'\0',XCATALOG_RMD_EVENT_CRITIC_LIST_MAX_SIZE);
			meta_data.length = XCATALOG_RMD_EVENT_CRITIC_LIST_MAX_SIZE;
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CRITIC_REVIEW,(XCDATA *)&meta_data,XFALSE);
		}
		if(stat == X_OK){
			meta_data.data = (XUCHAR*)&award_list;
			memset(meta_data.data,'\0',XCATALOG_RMD_AWARD_LIST_MAX_SIZE);
			meta_data.length = XCATALOG_RMD_AWARD_LIST_MAX_SIZE;
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_AWARD_INFO,(XCDATA *)&meta_data,XFALSE);
		}
		if(stat == X_OK){
			meta_data.data = (XUCHAR*)&keword_tag;
			memset(meta_data.data,'\0',XCATALOG_RMD_KEYWORD_TAG_LIST_MAX_SIZE);
			meta_data.length = XCATALOG_RMD_KEYWORD_TAG_LIST_MAX_SIZE;
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_KEYWORD_TAG,(XCDATA *)&meta_data,XFALSE);
		}
		if(stat == X_OK){
			meta_data.data = (XUCHAR*)&credit_list;
			memset(meta_data.data,'\0',XCATALOG_RMD_CREDIT_MAX_SIZE);
			meta_data.length = XCATALOG_RMD_CREDIT_MAX_SIZE;
			stat = CATALOG_SetPropDataInternal(cat_handle, prog_handle, E_XCATALOG_PROP_CREDIT_INFO,(XCDATA *)&meta_data,XFALSE);
		}

		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_STAR_RATING,0,XFALSE);
		}
		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_EPISODE_NUMBER,0,XFALSE);
		}
		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_SEASON_NUMBER,0,XFALSE);
		}
			if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_AUDIO_FORMAT,E_PCDB_RMD_AUDIO_TYPE_UNDEF,XFALSE);
		}
		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_ASPECT_RATIO,E_PCDB_RMD_ASPECT_RATIO_TYPE_UNDEF,XFALSE);
		}
		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_YEAR_OF_RELEASE,0,XFALSE);
		}
		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_EVENT_CA_TYPE ,0,XFALSE);
		}
		if(stat == X_OK){
			stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_IS_RMD_PROPS_UPDATED ,0,XFALSE);
		}
#endif
	if (stat == X_OK)
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_IS_GROUP_HEADER,XFALSE,XTRUE);

    if(stat == X_OK){
        stat = CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_PURCHASED_OFFER_TYPE,0,XFALSE);
    }


    if (stat == X_OK) {
		stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle,
			E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE, (XULONG)XCONTENT_ENCRYPTION_TYPE_CA, XFALSE);
	}

    if (stat == X_OK){
		stat = CATALOG_SetPropBooleanInternal(cat_handle,prog_handle,E_XCATALOG_PROP_IS_EST_OFFER,XFALSE,XTRUE);
    }

    if(stat == X_OK) {
        content_skip_offsets.data = skip_offset_info;
        memset(content_skip_offsets.data,0x00,XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN);
        content_skip_offsets.length = XCATALOG_MAX_CONTENT_SKIP_OFFSETS_LEN;
        stat = CATALOG_SetPropDataInternal(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_SKIP_OFFSETS,(XCDATA*)&content_skip_offsets,XFALSE);
    }

    if(stat == X_OK)
    {
        XI64SetLong(&pts_val,0,0);

        stat = CATALOG_SetPropXI64Internal(cat_handle,prog_handle,E_XCATALOG_PROP_AD_INPTS,&pts_val,XFALSE);

        if (stat == X_OK) {
            stat = CATALOG_SetPropXI64Internal(cat_handle, prog_handle,
                    E_XCATALOG_PROP_AD_OUTPTS, &pts_val, XFALSE);
        }
        if (stat == X_OK) {
            stat = CATALOG_SetPropXI64Internal(cat_handle, prog_handle,
                    E_XCATALOG_PROP_AD_DURATION, &pts_val, XFALSE);
        }
    }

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
		case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB:
			*val = 0;
			break;
		case E_XCATALOG_PROP_IP_EVT_TYPE:
			*val = 0;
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

