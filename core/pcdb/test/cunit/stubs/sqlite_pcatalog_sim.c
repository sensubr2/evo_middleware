/*****************************************************************************\
  Copyright (c) NDS Limited 2007
  
  P R O P R I E T A R Y & C O N F I D E N T I A L
  
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  NDS Limited and may not be used except in accordance with the terms
  of the licence that you have entered into with NDS Limited.
  Use of this material without an express licence from NDS Limited
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  */
/*****************************************************************************\
  \Implementation details: 

  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include "xdebug_ng.h" 
#include <stdlib.h>

#include "sqlite3.h"
#include "xporting.h"
#include "sqlite_pcatalog_sim.h"
#include "tv_core.h"
#include "type.h"
#include "p37_ctlg.h"
#include "apitype.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("SQLITE_PCATALOG_sim.c", STUB);

typedef struct _QUERY_CB_NUMBER_PARAM
{
	long*         pReturnValue;
	unsigned long cbCalled;
} QUERY_CB_NUMBER_PARAM;

typedef struct _QUERY_CB_STRING_PARAM
{
	char*         pReturnValue;
	unsigned long cbCalled;
} QUERY_CB_STRING_PARAM;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

//extern FILE *hSQLITE_QUERY_File;
extern int rbTestcaseIndex;
extern int playStart;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static sqlite3 *pctlg_db = NULL;
static void * pctlg_sem = NULL;
static char pctlg_stmt_buf[4000]; /* Buffer for SQL statements */
static int pctlg_lock_count = 0; /* Reference count for catalog lock to allow re-entrance */
static unsigned long pctlg_locking_task_id;
static QUOTA_FREE_SPACE_CALLBACK quotaFreeCbk;
static QUOTA_RESERVE_SPACE_CALLBACK quotaReserveCbk;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC char *SQLITE_PCATALOG_SIM_TYPE2STR_Xprop( _in_ /*E_XCATALOG_PROP & E_XCATALOG_PROP_INTERNAL*/const int prop_num );


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* Private functions */
/*********************/

PRVFUNC char *SQLITE_PCATALOG_SIM_TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP & E_XCATALOG_PROP_INTERNAL*/const int prop_num )
{
	switch( prop_num )
	{
	case E_XCATALOG_PROP_PROGRAM_ID: return "E_XCATALOG_PROP_PROGRAM_ID"; break;
	case E_XCATALOG_PROP_LOCATOR_EVENT: return "E_XCATALOG_PROP_LOCATOR_EVENT"; break;
	case E_XCATALOG_PROP_START_TIME: return "E_XCATALOG_PROP_START_TIME"; break;
	case E_XCATALOG_PROP_DURATION: return "E_XCATALOG_PROP_DURATION"; break;
	case E_XCATALOG_PROP_START_TIME_EXTENSION: return "E_XCATALOG_PROP_START_TIME_EXTENSION"; break;
	case E_XCATALOG_PROP_END_TIME_EXTENSION: return "E_XCATALOG_PROP_END_TIME_EXTENSION"; break;
	case E_XCATALOG_PROP_RECORD_TIME: return "E_XCATALOG_PROP_RECORD_TIME"; break;
	case E_XCATALOG_PROP_DURATION_REAL: return "E_XCATALOG_PROP_DURATION_REAL"; break;
	case E_XCATALOG_PROP_LOCAL_START_TIME: return "E_XCATALOG_PROP_LOCAL_START_TIME"; break;
	case E_XCATALOG_PROP_LOCAL_RECORD_TIME: return "E_XCATALOG_PROP_LOCAL_RECORD_TIME"; break;
	case E_XCATALOG_PROP_EVENT_STATUS: return "E_XCATALOG_PROP_EVENT_STATUS"; break;
	case E_XCATALOG_PROP_RECORD_REASON: return "E_XCATALOG_PROP_RECORD_REASON"; break;
	case E_XCATALOG_PROP_PRIORITY: return "E_XCATALOG_PROP_PRIORITY"; break;
	case E_XCATALOG_PROP_BOOKING_CLIENT_ID: return "E_XCATALOG_PROP_BOOKING_CLIENT_ID"; break;
	case E_XCATALOG_PROP_CLIENT_BITS: return "E_XCATALOG_PROP_CLIENT_BITS"; break;
	case E_XCATALOG_PROP_PROGRAM_SIZE_KB: return "E_XCATALOG_PROP_PROGRAM_SIZE_KB"; break;
	case E_XCATALOG_PROP_COPY: return "E_XCATALOG_PROP_COPY"; break;
	case E_XCATALOG_PROP_COPY_INDEX: return "E_XCATALOG_PROP_COPY_INDEX"; break;
	case E_XCATALOG_PROP_COPIED: return "E_XCATALOG_PROP_COPIED"; break;
	case E_XCATALOG_PROP_VIEWED: return "E_XCATALOG_PROP_VIEWED"; break;
	case E_XCATALOG_PROP_KEEP: return "E_XCATALOG_PROP_KEEP"; break;
	/*case E_XCATALOG_PROP_IS_EIT_ARRIVED : return "E_XCATALOG_PROP_IS_EIT_ARRIVED";*/
	case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED : return "E_XCATALOG_PROP_CONFLICT_MARKED_DELETED"; break;
	case E_XCATALOG_PROP_TAPING_ALLOWED: return "E_XCATALOG_PROP_TAPING_ALLOWED"; break;
	case E_XCATALOG_PROP_CA_VIEWED: return "E_XCATALOG_PROP_CA_VIEWED"; break;
	case E_XCATALOG_PROP_SCHEDULE_CHANGED: return "E_XCATALOG_PROP_SCHEDULE_CHANGED"; break;
	case E_XCATALOG_PROP_STRATEGY_RECORD: return "E_XCATALOG_PROP_STRATEGY_RECORD"; break;
	case E_XCATALOG_PROP_STRATEGY_REMIND: return "E_XCATALOG_PROP_STRATEGY_REMIND"; break;
	case E_XCATALOG_PROP_STRATEGY_LINK: return "E_XCATALOG_PROP_STRATEGY_LINK"; break;
	case E_XCATALOG_PROP_STRATEGY_RESUME: return "E_XCATALOG_PROP_STRATEGY_RESUME"; break;
	case E_XCATALOG_PROP_EVENT_NAME: return "E_XCATALOG_PROP_EVENT_NAME"; break;
	case E_XCATALOG_PROP_EXT_EVENT_DESCR: return "E_XCATALOG_PROP_EXT_EVENT_DESCR"; break;
	case E_XCATALOG_PROP_LOGICAL_CHANNEL: return "E_XCATALOG_PROP_LOGICAL_CHANNEL"; break;
	case E_XCATALOG_PROP_CHANNEL_NAME: return "E_XCATALOG_PROP_CHANNEL_NAME"; break;
	case E_XCATALOG_PROP_SHOW_ITEM: return "E_XCATALOG_PROP_SHOW_ITEM"; break;
	case E_XCATALOG_PROP_INFO_NAME: return "E_XCATALOG_PROP_INFO_NAME"; break;
	case E_XCATALOG_PROP_LAST_POSITION: return "E_XCATALOG_PROP_LAST_POSITION"; break;
	case E_XCATALOG_PROP_CLIENT_PLAY_POSITION: return "E_XCATALOG_PROP_CLIENT_PLAY_POSITION"; break;
	case E_XCATALOG_PROP_STRATEGY_FOREGROUND: return "E_XCATALOG_PROP_STRATEGY_FOREGROUND"; break;
	case E_XCATALOG_PROP_REMINDER_SHOWN: return "E_XCATALOG_PROP_REMINDER_SHOWN"; break;
	case E_XCATALOG_PROP_IPPV: return "E_XCATALOG_PROP_IPPV"; break;
	case E_XCATALOG_PROP_OPPV: return "E_XCATALOG_PROP_OPPV"; break;
    case E_XCATALOG_PROP_SERIES_ID: return "E_XCATALOG_PROP_SERIES_ID"; break;
	case E_XCATALOG_PROP_CA_SERV_DATA: return "E_XCATALOG_PROP_CA_SERV_DATA"; break;
	case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH: return "E_XCATALOG_PROP_CA_SERV_DATA_LENGTH"; break;
	case E_XCATALOG_PROP_RENTAL_PERIOD: return "E_XCATALOG_PROP_RENTAL_PERIOD"; break;
	case E_XCATALOG_PROP_EXPIRATION_TIME: return "E_XCATALOG_PROP_EXPIRATION_TIME"; break;
	case E_XCATALOG_PROP_OFFER_ID: return "E_XCATALOG_PROP_OFFER_ID"; break;
	case E_XCATALOG_PROP_TEMP: return "E_XCATALOG_PROP_TEMP"; break;
	case E_XCATALOG_PROP_MANUAL_RECORD: return "E_XCATALOG_PROP_MANUAL_RECORD"; break;
	case E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY: return "E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY"; break;
	case E_XCATALOG_PROP_REVIEW_BUFFER: return "E_XCATALOG_PROP_REVIEW_BUFFER"; break;
	case E_XCATALOG_PROP_SAVE_FROM_RB: return "E_XCATALOG_PROP_SAVE_FROM_RB"; break;
	case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE: return "E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE"; break;
	case E_XCATALOG_PROP_PURCHASE_PACKET_VALID: return "E_XCATALOG_PROP_PURCHASE_PACKET_VALID"; break;
	case E_XCATALOG_PROP_PURCHASE_PACKETS: return "E_XCATALOG_PROP_PURCHASE_PACKETS"; break;
    case E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET: return "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET"; break;
	case E_XCATALOG_PROP_PED: return "E_XCATALOG_PROP_PED"; break;
	case E_XCATALOG_PROP_FED: return "E_XCATALOG_PROP_FED"; break;
	case E_XCATALOG_PROP_MULTI_PART : return "E_XCATALOG_PROP_MULTI_PART"; break;
	case E_XCATALOG_PROP_RATING: return "E_XCATALOG_PROP_RATING"; break;
	case E_XCATALOG_PROP_GENRE: return "E_XCATALOG_PROP_GENRE"; break;
#ifdef PCATALOG_CONFIG_USE_BITMASK_PROPS
	case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY: return "E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY"; break;
	case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY: return "E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY"; break;
	case E_XCATALOG_PROP_UPDATES_TEMPORARY: return "E_XCATALOG_PROP_UPDATES_TEMPORARY"; break;
	case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY: return "E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY"; break;
	case E_XCATALOG_PROP_FLAGS: return "E_XCATALOG_PROP_FLAGS"; break;
#endif
    case E_XCATALOG_PROP_ADDED_AS_LINKED: return "E_XCATALOG_PROP_ADDED_AS_LINKED"; break;
	case E_XCATALOG_PROP_FECM_ID: return "E_XCATALOG_PROP_FECM_ID"; break;
	/* project-specific properties */
	/* TBD do we need to convert these ? */
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	case E_XCATALOG_PROP_LINK_ID: return "E_XCATALOG_PROP_LINK_ID"; break;
	case E_XCATALOG_PROP_BUY_WIN_START: return "E_XCATALOG_PROP_BUY_WIN_START"; break;
	case E_XCATALOG_PROP_BUY_WIN_END: return "E_XCATALOG_PROP_BUY_WIN_END"; break;
	case E_XCATALOG_PROP_WIN_PRICE: return "E_XCATALOG_PROP_WIN_PRICE"; break;

	case E_XCATALOG_PROP_CA_FLAGS: return "E_XCATALOG_PROP_CA_FLAGS"; break;
#ifdef SKY_TEMPORARY_PROPERTIES
	case E_XCATALOG_PROP_NETWORK_ID_TEMPORARY: return "E_XCATALOG_PROP_NETWORK_ID_TEMPORARY"; break;
	case E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY: return "E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY"; break;
	case E_XCATALOG_PROP_SERVICE_ID_TEMPORARY: return "E_XCATALOG_PROP_SERVICE_ID_TEMPORARY"; break;
#endif
#endif
	/* internal properties */
	case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS: return "E_XCATALOG_PROP_INTERNAL_RECORD_STATUS"; break;
	case E_XCATALOG_PROP_CONFLICT_EXISTS: return "E_XCATALOG_PROP_CONFLICT_EXISTS"; break;
	case E_XCATALOG_PROP_LANG_NAME: return "E_XCATALOG_PROP_LANG_NAME"; break;
	case E_XCATALOG_PROP_DELETION_TIME_ENDED: return "E_XCATALOG_PROP_DELETION_TIME_ENDED"; break;
#ifdef RECORD_EXTENSIONS
	case E_XCATALOG_PROP_START_TIME_EXTENDED: return "E_XCATALOG_PROP_START_TIME_EXTENDED"; break;
	case E_XCATALOG_PROP_DURATION_EXTENDED: return "E_XCATALOG_PROP_DURATION_EXTENDED"; break;
#endif
	case E_XCATALOG_PROP_RB_ID: return "E_XCATALOG_PROP_RB_ID"; break;
	case E_XCATALOG_PROP_RECORD_STATE: return "E_XCATALOG_PROP_RECORD_STATE"; break;
	case E_XCATALOG_PROP_FG_DEST_ID: return "E_XCATALOG_PROP_FG_DEST_ID"; break;
	case E_XCATALOG_PROP_TEMP_CLIENT_ID: return "E_XCATALOG_PROP_TEMP_CLIENT_ID"; break;
	case E_XCATALOG_PROP_IS_TEMP_BACKGROUND: return "E_XCATALOG_PROP_IS_TEMP_BACKGROUND"; break;
	case E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED: return "E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED"; break;
	case E_XCATALOG_PROP_PLAYING: return "E_XCATALOG_PROP_PLAYING"; break;
	case E_XCATALOG_PROP_RECORD_START_GT_OFFSET: return "E_XCATALOG_PROP_RECORD_START_GT_OFFSET"; break;
	case E_XCATALOG_PROP_RECORD_END_GT_OFFSET: return "E_XCATALOG_PROP_RECORD_END_GT_OFFSET"; break;
	case E_XCATALOG_PROP_RECORD_START_REX_OFFSET: return "E_XCATALOG_PROP_RECORD_START_REX_OFFSET"; break;
	case E_XCATALOG_PROP_RECORD_END_REX_OFFSET: return "E_XCATALOG_PROP_RECORD_END_REX_OFFSET"; break;
	case E_XCATALOG_PROP_IS_EVENT_TRACKED: return "E_XCATALOG_PROP_IS_EVENT_TRACKED"; break;
	case E_XCATALOG_PROP_PECM_STATE : return "E_XCATALOG_PROP_PECM_STATE"; break;
	case E_XCATALOG_PROP_RETRY_TIME : return "E_XCATALOG_PROP_RETRY_TIME"; break;
	case E_XCATALOG_PROP_HISTORY_STATE : return "E_XCATALOG_PROP_HISTORY_STATE"; break;
    case E_XCATALOG_PROP_STREAM_ENCODING_TYPE: return "E_XCATALOG_PROP_STREAM_ENCODING_TYPE"; break;
    case E_XCATALOG_PROP_STREAM_DEFINITION_TYPE: return  "E_XCATALOG_PROP_STREAM_DEFINITION_TYPE"; break;
    case E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE: return  "E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE"; break;
	case E_XCATALOG_PROP_IS_RE_PURCHASABLE: return  "E_XCATALOG_PROP_IS_RE_PURCHASABLE"; break;
	case E_XCATALOG_PROP_RECALC_EXPIRATION_TIME: return  "E_XCATALOG_PROP_RECALC_EXPIRATION_TIME"; break;
	case E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME: return  "E_XCATALOG_PROP_PVOD_EXPIRY_WINDOW_START_TIME"; break;
	case E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW: return  "E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW"; break;
	case E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME : return  "E_XCATALOG_PROP_PLANNER_VISIBILITY_TIME"; break;
	case E_XCATALOG_PROP_UCRID : return  "E_XCATALOG_PROP_UCRID"; break;
	case E_XCATALOG_PROP_PLANNER_FLAGS : return  "E_XCATALOG_PROP_PLANNER_FLAGS"; break;
	case E_XCATALOG_PROP_SIGNUP_HANDLE_ID : return  "E_XCATALOG_PROP_SIGNUP_HANDLE_ID"; break;
	case E_XCATALOG_PROP_BOOKING_TYPE : return  "E_XCATALOG_PROP_BOOKING_TYPE"; break;
	case E_XCATALOG_PROP_DISK_QUOTA_ID : return  "E_XCATALOG_PROP_DISK_QUOTA_ID"; break;
	case E_XCATALOG_PROP_XPUSH_BITS : return  "E_XCATALOG_PROP_XPUSH_BITS"; break;
	case E_XCATALOG_PROP_EXPIRATION_POLICY : return  "E_XCATALOG_PROP_EXPIRATION_POLICY"; break;
	case E_XCATALOG_PROP_IS_RECORD_LED_ON : return  "E_XCATALOG_PROP_IS_RECORD_LED_ON"; break;
	case E_XCATALOG_PROP_IS_ENABLE_GT_USE : return  "E_XCATALOG_PROP_IS_ENABLE_GT_USE"; break;
	case E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE : return  "E_XCATALOG_PROP_IS_ENFORCE_GT_AUTO_MODE"; break;
	case E_XCATALOG_PROP_IS_TO_BE_REMOVED : return  "E_XCATALOG_PROP_IS_TO_BE_REMOVED"; break;
	case E_XCATALOG_PROP_SCHEDULED_START_OFFSET : return  "E_XCATALOG_PROP_SCHEDULED_START_OFFSET"; break;
	case E_XCATALOG_PROP_SCHEDULED_END_OFFSET : return  "E_XCATALOG_PROP_SCHEDULED_END_OFFSET"; break;
	case E_XCATALOG_PROP_IS_DELETED : return  "E_XCATALOG_PROP_IS_DELETED"; break;
	case E_XCATALOG_PROP_DISAPPEARED : return "E_XCATALOG_PROP_DISAPPEARED"; break;
	case E_XCATALOG_PROP_STRATEGY_SERIES : return "E_XCATALOG_PROP_STRATEGY_SERIES"; break;
	case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT : return "E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT"; break;
	case E_XCATALOG_PROP_XPUSH_PRIORITY : return "E_XCATALOG_PROP_XPUSH_PRIORITY"; break;
	case E_XCATALOG_PROP_INTERNAL_REMIND_STATUS : return "E_XCATALOG_PROP_INTERNAL_REMIND_STATUS"; break;
	case E_XCATALOG_PROP_FG_DEST_XLOCATOR : return "E_XCATALOG_PROP_FG_DEST_XLOCATOR"; break;
	/*case E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB: return "E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB"; break;*/
	case E_XCATALOG_PROP_IS_QUOTA_RESERVED : return "E_XCATALOG_PROP_IS_QUOTA_RESERVED"; break;
	case E_XCATALOG_PROP_STRATEGY_CIMP : return "E_XCATALOG_PROP_STRATEGY_CIMP"; break;
	case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB : return "E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB"; break;
	case E_XCATALOG_PROP_DISK_LABEL : return "E_XCATALOG_PROP_DISK_LABEL"; break;

    case E_XCATALOG_PROP_BOOKING_DEVICE: return "E_XCATALOG_PROP_BOOKING_DEVICE"; break;
    case E_XCATALOG_PROP_BOOKING_TIME: return "E_XCATALOG_PROP_BOOKING_TIME"; break;
    case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS: return "E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS"; break;
    case E_XCATALOG_PROP_FILE_NAME: return "E_XCATALOG_PROP_FILE_NAME"; break;
    case E_XCATALOG_PROP_IS_RECORDING_SHAREABLE: return "E_XCATALOG_PROP_IS_RECORD_SHAREABLE"; break;
    case E_XCATALOG_PROP_SYSTEM_SHAREABLE: return "E_XCATALOG_PROP_SYSTEM_SHAREABLE"; break;
    case E_XCATALOG_PROP_PARENTAL_LOCK: return "E_XCATALOG_PROP_PARENTAL_LOCK"; break;
    case E_XCATALOG_PROP_RECORD_BOOKING_STATUS: return "E_XCATALOG_PROP_RECORD_BOOKING_STATUS"; break;
    case E_XCATALOG_PROP_SERVICE_TYPE: return "E_XCATALOG_PROP_SERVICE_TYPE"; break;
    case E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME: return "E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME"; break;
	case E_XCATALOG_PROP_IS_FAILED: return "E_XCATALOG_PROP_IS_FAILED"; break;
    case E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS:return "E_XCATALOG_PROP_AUTOTUNE_BOOKING_STATUS"; break;
    case E_XCATALOG_PROP_IS_DOWNLOAD_EVENT:return "E_XCATALOG_PROP_IS_DOWNLOAD_EVENT"; break;
    case E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD:return "E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD"; break;
    case E_XCATALOG_PROP_REMINDER_BOOKING_STATUS: return "E_XCATALOG_PROP_REMINDER_BOOKING_STATUS"; break;
    case E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS: return "E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS"; break;
    case E_XCATALOG_PROP_IS_FULLY_VIEWED: return "E_XCATALOG_PROP_IS_FULLY_VIEWED"; break;
	case E_XCATALOG_PROP_PVOD_EXPIRATION_TIME : return  "E_XCATALOG_PROP_PVOD_EXPIRATION_TIME"; break;
    case E_XCATALOG_PROP_GROUP_PROGRAM_ID: return "E_XCATALOG_PROP_GROUP_PROGRAM_ID"; break;
	case E_XCATALOG_PROP_MED: return "E_XCATALOG_PROP_MED"; break;
    case E_XCATALOG_PROP_HEP_VIEWED: return "E_XCATALOG_PROP_HEP_VIEWED"; break;
    case E_XCATALOG_PROP_IPVOD_EXPIRY_DATE: return "E_XCATALOG_PROP_IPVOD_EXPIRY_DATE"; break;
    case E_XCATALOG_PROP_SIGNUP_HANDLE_ROW: return "E_XCATALOG_PROP_SIGNUP_HANDLE_ROW"; break;
    case E_XCATALOG_PROP_IS_TRAILER: return "E_XCATALOG_PROP_IS_TRAILER"; break;
    case E_XCATALOG_PROP_HELP_VIDEO: return "E_XCATALOG_PROP_HELP_VIDEO"; break;
    case E_XCATALOG_PROP_IS_MARKETING_VIDEO: return "E_XCATALOG_PROP_IS_MARKETING_VIDEO"; break;
    case E_XCATALOG_PROP_MEDIA_POSTER:return "E_XCATALOG_PROP_MEDIA_POSTER";break;
    case E_XCATALOG_PROP_AUDIO_LANGUAGE:return "E_XCATALOG_PROP_AUDIO_LANGUAGE";break;
    case E_XCATALOG_PROP_SUBTITLE_LANGUAGE	   :return "E_XCATALOG_PROP_SUBTITLE_LANGUAGE";break;
    case E_XCATALOG_PROP_CRITIC_REVIEW	   :return "E_XCATALOG_PROP_CRITIC_REVIEW";break;
    case E_XCATALOG_PROP_AWARD_INFO		   :return "E_XCATALOG_PROP_AWARD_INFO";break;
    case E_XCATALOG_PROP_KEYWORD_TAG :return "E_XCATALOG_PROP_KEYWORD_TAG";break;
    case E_XCATALOG_PROP_CREDIT_INFO  :return "E_XCATALOG_PROP_CREDIT_INFO";break;
    case E_XCATALOG_PROP_EPISODE_NUMBER:return "E_XCATALOG_PROP_EPISODE_NUMBER";break;
    case E_XCATALOG_PROP_SEASON_NUMBER:return "E_XCATALOG_PROP_SEASON_NUMBER";break;    
    case E_XCATALOG_PROP_AUDIO_FORMAT:return "E_XCATALOG_PROP_AUDIO_FORMAT";break;
    case E_XCATALOG_PROP_ASPECT_RATIO:return "E_XCATALOG_PROP_ASPECT_RATIO";break;
    case E_XCATALOG_PROP_YEAR_OF_RELEASE:return "E_XCATALOG_PROP_YEAR_OF_RELEASE";break;
    case E_XCATALOG_PROP_COUNTRY_OF_RELEASE:return "E_XCATALOG_PROP_COUNTRY_OF_RELEASE";break;
    case E_XCATALOG_PROP_MARKET_MESSAGE:return "E_XCATALOG_PROP_MARKET_MESSAGE";break;
    case E_XCATALOG_PROP_STAR_RATING:return "E_XCATALOG_PROP_STAR_RATING";break;
   
    
    default:
		break;
	} /*switch*/
	return "XCATALOG_PROP UNKNOWN";
}

static XSTATUS exec_stmt(const char* stmt)

{
	XDEBUG_DEFINE_FUNC(exec_stmt)
	char *zErrMsg = 0;
    XCHAR *err_msg = NULL;
	int rc;
	
	rc = sqlite3_exec(pctlg_db, stmt, NULL, 0, &zErrMsg);
    
	if( rc!=SQLITE_OK ){
        
        (void) DBENGINE_API_Errmsg( pctlg_db,(char**)&err_msg);
        printf("ERROR MESSAGE %s",err_msg);
         
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", zErrMsg);
		sqlite3_free(zErrMsg);
		return X_ERROR;
	}
	return X_OK;
}

static XSTATUS exec_stmt_cb(const char* stmt, 
                            int (*xCallback)(void*,int,char**,char**), 
                            void* cb_param)
{
	XDEBUG_DEFINE_FUNC(exec_stmt_cb)
	char *zErrMsg = 0;
	int rc;
	rc = sqlite3_exec(pctlg_db, stmt, xCallback, cb_param, &zErrMsg);
	if( rc!=SQLITE_OK ){
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", zErrMsg);
		sqlite3_free(zErrMsg);
		return X_ERROR;
	}
	return X_OK;
}

/* SQL Number query callback */
static int CB_GetPropNumberFromQueryResult(void    *pVal, 
					   int 	   number_of_columns, 
					   char    *returned_values[], 
					   char    *returned_column_names[])
{
	QUERY_CB_NUMBER_PARAM *p_cb_param = (QUERY_CB_NUMBER_PARAM*)pVal;

	if(returned_values == NULL){
	    return SQLITE_ABORT;
	}

	if (number_of_columns != 1 )
		return SQLITE_ABORT;

	p_cb_param->cbCalled = 1;
    if(NULL == returned_values[0])  {
        *(p_cb_param->pReturnValue) = 0;
    }
    else    {
        *(p_cb_param->pReturnValue) = atoi(returned_values[0]);
#ifdef PCDB_DEBUG_NON_SEARCHABLE_FIELDS
//        printf("%lu (0x%08lx)\n",*(p_cb_param->pReturnValue),*(p_cb_param->pReturnValue));
#endif        
    }
	return SQLITE_OK;
}

/* SQL String query callback */
static int CB_GetPropStringFromQueryResult(
                            void    *pVal, 
                            int 	number_of_columns, 
                            char    *returned_values[], 
                            char    *returned_column_names[])
{
	QUERY_CB_STRING_PARAM *p_cb_param = (QUERY_CB_STRING_PARAM*)pVal;

    if(returned_values == NULL){
	    return SQLITE_ABORT;
	}

	if (number_of_columns != 1 )
		return SQLITE_ABORT;

	p_cb_param->cbCalled = 1;
    if((NULL != returned_values[0]) && (NULL != p_cb_param->pReturnValue)); {
        if(NULL == returned_values[0])  {
            strcpy(p_cb_param->pReturnValue , "");
        }
        else {
            strcpy(p_cb_param->pReturnValue , returned_values[0]);
        }
    }
    return SQLITE_OK;
}

int less_silly_sqlite3_step(sqlite3_stmt *pStatement)
{
	int rc;
	rc = sqlite3_step(pStatement);
	if( rc==SQLITE_ERROR ){
		rc = sqlite3_reset(pStatement);
	}
	return rc;
}


char create_pctlg_stmt_buf[] = "CREATE TABLE [pctlg] ("
"[E_XCATALOG_PROP_PROGRAM_ID] INTEGER NOT NULL PRIMARY KEY,\n" 
"[E_XCATALOG_PROP_PROGRAM_HANDLE] INTEGER,\n" 
"[E_XCATALOG_PROP_START_TIME] integer,\n" 
"[E_XCATALOG_PROP_STRATEGY_REMIND] integer,\n" 
"[E_XCATALOG_PROP_KEEP] integer,\n" 
"[E_XCATALOG_PROP_LOGICAL_CHANNEL] integer,\n" 
"[E_XCATALOG_PROP_BOOKING_CLIENT_ID] integer,\n" 
"[E_XCATALOG_PROP_BOOKING_TYPE] integer,\n" 
"[E_XCATALOG_PROP_INTERNAL_REMIND_STATUS] integer,\n" 
"[E_XCATALOG_PROP_LOCATOR_EVENT] blob,\n" 
"[E_XCATALOG_PROP_SERIES_ID] integer,\n" 
"[E_XCATALOG_PROP_EVENT_NAME] text,\n" 
"[E_XCATALOG_PROP_BOOKING_DEVICE] integer,\n" 
"[E_XCATALOG_PROP_CHANNEL_NAME] text,\n" 
"[E_XCATALOG_PROP_REMINDER_BOOKING_STATUS] INTEGER,\n" 
"[XCATALOG_PROP] INTEGER);";

char prim_key_pctlg_stmt_buf[] = "CREATE INDEX [INDEXATION] ON [pctlg] ([E_XCATALOG_PROP_PROGRAM_ID]);";

/*****************/
/* XCATALOG APIs */
/*===========================================================================*/
XSTATUS PCATALOG_Open (_in_out_ XCATHANDLE 	 *pCat_handle,
					   _in_     const XUCHAR *cat_name)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_Open)

	XSTATUS stat = X_OK;
	char *zErrMsg = 0;
	int rc;
	int j;

	j = sprintf (pctlg_stmt_buf, "SQL_pctlg.db");
	
	#ifndef _POSIX
	sqlite3_init();
	#endif
	
	rc = sqlite3_open((const char*)pctlg_stmt_buf, &pctlg_db);
	if( rc ){
		XDEBUG_ERROR_1(0u, "sqlite3_open failed. Can't open database: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_close(pctlg_db);
		return X_ERROR;
	}
    else{
#if 0
	stat = exec_stmt(create_pctlg_stmt_buf);	
	/* Handle locators */
		if (stat == X_OK)	{
			stat = exec_stmt(prim_key_pctlg_stmt_buf);
		}
		/* Set return value and create semaphore */
#endif
		*pCat_handle = pctlg_db;
 	}
	return stat;
}

/* @brief Closes a catalog */
XSTATUS PCATALOG_Close ( _in_ XCATHANDLE cat_handle)
{
	XSTATUS stat = X_OK;
/*	char close_stmt_buf[] = "drop table pctlg;";
	XDEBUG_ASSERT(cat_handle == pctlg_db);
	stat = exec_stmt(close_stmt_buf);	*/
	/* Handle locators */
	if (stat == X_OK)	{
		sqlite3_close(cat_handle);
	}
	return X_OK;
}

XSTATUS PCATALOG_Lock ( _in_ XCATHANDLE cat_handle)
{
	if (pctlg_sem == NULL)
	{
		X_NDS_OS_CreateSemaphore(&pctlg_sem, 1 /* Create semaphore as unlocked */);
		pctlg_lock_count = 0;
	}
	XDEBUG_ASSERT(pctlg_sem != NULL);

	if ((pctlg_lock_count == 0) || (pctlg_locking_task_id != X_NDS_OS_Get_Task_Handle()))
	{
		/* No one is locking the catalog or a task different than the one locking
		has requested a lock */
		XDEBUG_ASSERT (X_NDS_OS_RequestSemaphore(pctlg_sem) == X_OK);
		pctlg_locking_task_id = X_NDS_OS_Get_Task_Handle();
	}
	/* If locking task is trying to-reacquire lock then this is incremented
	without actually trying to lock. This is also incremented in first lock */
	pctlg_lock_count++;

	return X_OK;
}

XSTATUS PCATALOG_Unlock (_in_ XCATHANDLE cat_handle)
{
	XDEBUG_ASSERT(pctlg_sem != NULL);
	XDEBUG_ASSERT (pctlg_locking_task_id == X_NDS_OS_Get_Task_Handle());
	XDEBUG_ASSERT (pctlg_lock_count > 0);
	pctlg_lock_count--;
	if (pctlg_lock_count == 0)
	{
		return X_NDS_OS_ReleaseSemaphore (pctlg_sem);
	}
	return X_OK;
}

XSTATUS PCATALOG_SetPropBool (_in_  XCATHANDLE     cat_handle,
							  _in_  XPROGHANDLE	   prog_handle,
                              _in_  XCATALOG_PROP  prop_num,
   			                  _in_  XBOOL          val)
{
	XULONG	prog_size;
	XULONG	quota_id;
	
	XDEBUG_ASSERT(cat_handle == pctlg_db);
	sprintf (pctlg_stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_PCATALOG_SIM_TYPE2STR_Xprop(prop_num), val, prog_handle); 

		/* If the property is E_XCATALOG_PROP_CONFLICT_MARKED_DELETED update the free size of teh quota */
	if (( prop_num == E_XCATALOG_PROP_CONFLICT_MARKED_DELETED) && (quotaFreeCbk != NULL))
	{
		PCATALOG_GetPropNumber(pctlg_db, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
		if ( quota_id == XQUOTA_ID_USER)
		{
			PCATALOG_GetPropNumber(pctlg_db, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, &prog_size);
			quotaFreeCbk(XQUOTA_ID_USER, XQUOTA_PART_ILLEGAL, prog_size);
		}	

	}	
	else if ( prop_num == E_XCATALOG_PROP_IS_QUOTA_RESERVED)
	{
		PCATALOG_GetPropNumber(pctlg_db, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &prog_size);
		if ( val == XTRUE)
		{
			if (quotaReserveCbk != NULL) {
				quotaReserveCbk(XQUOTA_ID_USER, XQUOTA_PART_ILLEGAL, prog_size);
			}
		}
		else
		{
			if (quotaFreeCbk != NULL) {
				quotaFreeCbk(XQUOTA_ID_USER, XQUOTA_PART_ILLEGAL, prog_size);
			}
		}
	}	
	
	return exec_stmt(pctlg_stmt_buf);	
}
#if 0
/** @brief Set a boolean property for the program handle given.
    @param[in]	cat_handle	The handle for the catalog {HANDLE}
    @param[in]	prog_handle	The handle of the item to be updated
    @param[in]	prop_num	The property to set.
    @param[in]	val			The new value for that property.
    @param[in]	do_commit	If to commit the change.
    @return #XSTATUS_OK             Upon successful completion.
    @return Other #XSTATUS value if an error occurred.
    @see 
*/
PUBFUNC XSTATUS PCATALOG_SetPropBooleanInternal(XCATHANDLE 	cat_handle _in_,
                                               XPROGHANDLE 	prog_handle _in_,
                                               XCATALOG_PROP 	prop_num _in_,
                                               XBOOL 		val _in_,
                                               XBOOL 		do_commit _in_){
	XSTATUS stat;

	stat = PCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING,XTRUE);
    return stat;
}
#endif

XSTATUS PCATALOG_GetPropNumber(_in_  XCATHANDLE     cat_handle,
            				   _in_  XPROGHANDLE 	prog_handle,
            		           _in_  XCATALOG_PROP 	prop_num,
           		               _out_ XULONG         *pVal)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_GetPropNumber)

	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;
	XDEBUG_ASSERT(cat_handle == pctlg_db);

	cb_param.cbCalled = 0;
	cb_param.pReturnValue = (long*)pVal;

	sprintf (pctlg_stmt_buf, 
		"select %s from pctlg where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_PCATALOG_SIM_TYPE2STR_Xprop(prop_num), prog_handle); 
    
#ifdef PCDB_DEBUG_NON_SEARCHABLE_FIELDS
    //printf("PCATALOG_GetProp %s :", SQLITE_PCATALOG_SIM_TYPE2STR_Xprop(prop_num));

#endif
	if(playStart == 1)
	{
	    stat = exec_stmt_cb(pctlg_stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	}
	else
	{
		exec_stmt_cb(pctlg_stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	}
	
	if(playStart == 1)
	{
	   if ((stat == X_OK) && (cb_param.cbCalled != 1))
	    {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", pctlg_stmt_buf);
            stat = X_ERROR;
        }
	}
	else
	{
		*pVal = 1;
	}
	
	return stat;
}

XSTATUS PCATALOG_GetPropBool (_in_  XCATHANDLE     cat_handle,
			      _in_  XPROGHANDLE    prog_handle,
			      _in_  XCATALOG_PROP  prop_num,
			      _out_ XBOOL          *pVal)
{
    XULONG temp = 0;
    XSTATUS stat = X_ERROR;
    stat = PCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num, &temp);
    *pVal = (XBOOL)temp;    
    return stat ;
}

XSTATUS PCATALOG_GetPropXI64 (_in_  XCATHANDLE     cat_handle,
			      _in_  XPROGHANDLE    prog_handle,
			      _in_  XCATALOG_PROP  prop_num,
			      _out_ XI64          *pVal)
{
    XULONG temp = 0;
	XLONG dummy = 0;
    XSTATUS stat = X_ERROR;
    stat = PCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num, &temp);
    pVal->DontUseIt[1] = temp;
    return stat ;
}

XSTATUS PCATALOG_GetProgramId (_in_  XCATHANDLE     cat_handle,
			       _in_  XPROGHANDLE    prog_handle,
			       _in_  XPROGRAM_ID    *p_prog_id)
{
    XPROGRAM_ID temp = 0;
    XSTATUS stat = X_ERROR;
    stat = PCATALOG_GetPropNumber(cat_handle, prog_handle, 
                                E_XCATALOG_PROP_PROGRAM_ID, &temp);
    *p_prog_id = (XPROGRAM_ID)temp;    
    return stat ;
}

XSTATUS PCATALOG_GetSIPropData(_in_  XCATHANDLE     cat_handle,
                              _in_  DVB_EVENT_REF   *ev_ref,
                              _in_  XCATALOG_PROP prop_num,
           		              _in_out_ XDATA          	*pData) 
{
    return XSTATUS_ERROR;
}

XSTATUS PCATALOG_GetSIPropString(_in_  XCATHANDLE     cat_handle,
                              _in_  DVB_EVENT_REF   *ev_ref,
                              _in_  XCATALOG_PROP prop_num,
                              _in_out_ XUCHAR      *str)
{
    return XSTATUS_ERROR;
}

XSTATUS PCATALOG_GetSIPropNumber(_in_  XCATHANDLE   cat_handle,
                              _in_  DVB_EVENT_REF   *ev_ref,
                              _in_  XCATALOG_PROP   prop_num,
           		              _out_ XULONG          *pVal)
{
    return XSTATUS_ERROR;
}

XSTATUS PCATALOG_GetSIPropChar(_in_  XCATHANDLE     cat_handle,
                              _in_  DVB_EVENT_REF   *ev_ref,
                              _in_  XCATALOG_PROP   prop_num,
                              _out_ XUCHAR          *pVal)
{
    return XSTATUS_ERROR;
} 

XSTATUS PCATALOG_GetPropShort(_in_  XCATHANDLE     cat_handle,
                              _in_  XPROGHANDLE prog_handle,
                              _in_  XCATALOG_PROP prop_num,
                              _out_ XUSHORT         *pVal )
{
    XULONG temp = 0;
    XSTATUS stat = X_ERROR;
    stat = PCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num,&temp);
    *pVal = (XUSHORT)temp;    
    return stat ;
}

XSTATUS PCATALOG_GetPropLong(_in_  XCATHANDLE		cat_handle,
                             _in_  XPROGHANDLE		prog_handle,
                             _in_  XCATALOG_PROP	prop_num,
                             _out_ XULONG			*pVal)
{
    return PCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num,(XULONG*)pVal);
}
XSTATUS PCATALOG_GetPropChar(_in_  XCATHANDLE     cat_handle,
                  _in_  XPROGHANDLE    prog_handle,
                  _in_  XCATALOG_PROP  prop_num,
                  _out_ XUCHAR          *pVal)
{
    XULONG temp = 0;
    XSTATUS stat = X_ERROR;
    stat = PCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num,&temp);
    *pVal = (XUCHAR)temp;    
    return stat ;
}
#if 0
XSTATUS PCATALOG_GetPropertyInfo (_in_  XCATHANDLE      cat_handle,
                                  _in_  XCATALOG_PROP 	prop_num,
                                  _out_ XUSHORT 	    *pNum_items,
                                  _out_ XPROP_TYPE 	    *pProp_type)
{
	XSTATUS stat = X_ERROR;


	switch (prop_num)
	{
	case E_XCATALOG_PROP_PROGRAM_ID:
	case E_XCATALOG_PROP_START_TIME:
#ifdef RECORD_EXTENSIONS
	case E_XCATALOG_PROP_DURATION_EXTENDED:
#endif
	case E_XCATALOG_PROP_EVENT_STATUS:
	case E_XCATALOG_PROP_FG_DEST_ID:
	case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS:
	case E_XCATALOG_PROP_PLANNER_FLAGS:
	case E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT:
	case E_XCATALOG_PROP_RECORD_TIME:
	case E_XCATALOG_PROP_DURATION_REAL:
	case E_XCATALOG_PROP_PROGRAM_SIZE_KB:
	case E_XCATALOG_PROP_DISK_QUOTA_ID:
	case E_XCATALOG_PROP_LOGICAL_CHANNEL:
	case E_XCATALOG_PROP_BOOKING_CLIENT_ID:
    case E_XCATALOG_PROP_EXPIRATION_TIME:
    case E_XCATALOG_PROP_OFFER_ID:
    case E_XCATALOG_PROP_SIGNUP_HANDLE_ID:    
    case E_XCATALOG_PROP_BOOKING_TYPE:
	case E_XCATALOG_PROP_XPUSH_PRIORITY:
	case E_XCATALOG_PROP_INTERNAL_REMIND_STATUS:
		*pNum_items = 1;
		*pProp_type = E_XPROP_TYPE_ULONG;
		stat = X_OK;
		break;

	case E_XCATALOG_PROP_DURATION:
		*pNum_items = 1;
		*pProp_type = E_XPROP_TYPE_LONG;
		stat = X_OK;
		break;
		
	case E_XCATALOG_PROP_RECORD_STATE:
		*pNum_items = 1;
		*pProp_type = E_XPROP_TYPE_UCHAR;
		stat = X_OK;
		break;
		
	case E_XCATALOG_PROP_TEMP:
	case E_XCATALOG_PROP_PLAYING:
	case E_XCATALOG_PROP_STRATEGY_FOREGROUND:
	case E_XCATALOG_PROP_STRATEGY_REMIND:
	case E_XCATALOG_PROP_KEEP:
	case E_XCATALOG_PROP_IS_TEMP_BACKGROUND:
	case E_XCATALOG_PROP_STRATEGY_RECORD:
	case E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW:
	case E_XCATALOG_PROP_DISAPPEARED:
	case E_XCATALOG_PROP_IS_DELETED:
	case E_XCATALOG_PROP_COPY:
	case E_XCATALOG_PROP_VIEWED:
	case E_XCATALOG_PROP_IPPV:
	case E_XCATALOG_PROP_OPPV:
	case E_XCATALOG_PROP_CA_VIEWED:
	case E_XCATALOG_PROP_MANUAL_RECORD:
	case E_XCATALOG_PROP_REVIEW_BUFFER:
	case E_XCATALOG_PROP_SAVE_FROM_RB:
	case E_XCATALOG_PROP_STRATEGY_SERIES:
	case E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE:
	case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE:
	case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED:
		*pNum_items = 1;
		*pProp_type = E_XPROP_TYPE_BOOLEAN;
		stat = X_OK;
		break;

	case E_XCATALOG_PROP_FG_DEST_XLOCATOR:
		*pNum_items = sizeof(XLOCATOR);
		*pProp_type = E_XPROP_TYPE_CHAR;
		stat = X_OK;
		break;

	case E_XCATALOG_PROP_DISK_LABEL:
		*pNum_items = XTV_DISK_LABEL_LENGTH;
		*pProp_type = E_XPROP_TYPE_CHAR;
		stat = X_OK;
		break;
		
	case E_XCATALOG_PROP_LOCATOR_EVENT:
		*pNum_items = sizeof(XLOCATOR_EVENT);
		*pProp_type = E_XPROP_TYPE_CHAR;
		stat = X_OK;
		break;
	default:
		break;		
	}
	return stat;
}
#endif

XSTATUS PCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                            _out_ XPROGHANDLE 	 *pProg_handle,
                            _in_  XPROGRAM_ID    id)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_FindById)
	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;


	XDEBUG_ASSERT(cat_handle == pctlg_db);
	sprintf (pctlg_stmt_buf, 
		"select E_XCATALOG_PROP_PROGRAM_HANDLE from pctlg \n"
		 "where E_XCATALOG_PROP_PROGRAM_ID = %u;", id); 

	cb_param.cbCalled = 0;
	cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(pctlg_stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK) {
        if(cb_param.cbCalled != 1)	{
    		XDEBUG_ERROR_1(0u, "Failed query %s\n", pctlg_stmt_buf);
            stat = X_ERROR;
        }
        else {
            *pProg_handle = (XPROGHANDLE)tmp_prog_handle;
        }
	}
	return stat;
}
#if 0
/* This function take the duration and return the prog size according to the formula
(which is NOI accurate it is only for testing) 1 second == 100KB */
XSTATUS PCATALOG_GetApproxRemainProgSize (XCATHANDLE cat_handle,
					  XPROGHANDLE prog_handle,
					  XULONG *size)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_GetApproxRemainProgSize)
	
	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;


	XDEBUG_ASSERT(cat_handle == pctlg_db);
	sprintf (pctlg_stmt_buf, 
		"select E_XCATALOG_PROP_PROGRAM_SIZE_KB from pctlg \
		 where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", prog_handle); 
	cb_param.cbCalled = 0;
	cb_param.pReturnValue = size;
	stat = exec_stmt_cb(pctlg_stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);		
	
	if ( (stat == X_OK) && (cb_param.cbCalled != 1) )
	{
		XDEBUG_ERROR_1(0u, "Failed query %s\n", pctlg_stmt_buf);
		stat = X_ERROR;
	}
	return stat;
}

#endif
XSTATUS PCATALOG_GetPropData( _in_  XCATHANDLE     	cat_handle,
            		      _in_  XPROGHANDLE 	prog_handle,
            		      _in_  XCATALOG_PROP 	prop_num,
           		      _in_out_ XDATA          	*pData)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_GetPropData)

	sqlite3_stmt *pStmt;
	int rc;
    void* p_Temp_Blob = NULL;

	if (prop_num == E_XCATALOG_PROP_DISK_LABEL) {
		sprintf(pData->data,"disk1");
		pData->length = 5;
		return X_OK;
	}

	sprintf (pctlg_stmt_buf, "select %s from pctlg where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_PCATALOG_SIM_TYPE2STR_Xprop(prop_num) ,prog_handle); 
	rc = sqlite3_prepare(pctlg_db,	/* Database handle */
		pctlg_stmt_buf,				/* SQL statement, UTF-8 encoded */
		-1,						/* If >= zero, then stmt is read up to the first null terminator */
		&pStmt,					/* OUT: Statement handle */
		0						/* OUT: Pointer to unused portion of zSql */
		);
    if( rc ){
		XDEBUG_ERROR_1(0u, "Error: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }
	
	rc = less_silly_sqlite3_step(pStmt);
	if (rc != SQLITE_ROW)
	{
		XDEBUG_ERROR_1(0u, "Error: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
	}

    p_Temp_Blob  = sqlite3_column_blob(pStmt, 0);
    if(NULL != p_Temp_Blob )   {
    	memcpy (pData->data, p_Temp_Blob, pData->length);
    }

	rc = sqlite3_finalize(pStmt);
    if( rc ){
		XDEBUG_ERROR_1(0u, "Error: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }


	return X_OK;
	
}

XSTATUS PCATALOG_GetPropString(_in_  XCATHANDLE     cat_handle,
                               _in_  XPROGHANDLE 	prog_handle,
                               _in_  XCATALOG_PROP 	prop_num,
                               _in_out_ XUCHAR      *str)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_GetPropString)


	XSTATUS stat = X_OK;
	QUERY_CB_STRING_PARAM cb_param;
	XDEBUG_ASSERT(cat_handle == pctlg_db);

	cb_param.cbCalled = 0;
	cb_param.pReturnValue = str;

    switch(prop_num)
    {
        case E_XCATALOG_PROP_DISK_LABEL:
            sprintf(str,"disk1");
            break;
        case E_XCATALOG_PROP_FILE_NAME:
        case E_XCATALOG_PROP_CHANNEL_NAME:
        case E_XCATALOG_PROP_EXT_EVENT_DESCR:
        case E_XCATALOG_PROP_EVENT_NAME:
        case E_XCATALOG_PROP_MARKET_MESSAGE:
        case E_XCATALOG_PROP_COUNTRY_OF_RELEASE:
            sprintf (pctlg_stmt_buf, 
                "select %s from pctlg where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
                SQLITE_PCATALOG_SIM_TYPE2STR_Xprop(prop_num), prog_handle); 
            stat = exec_stmt_cb(pctlg_stmt_buf, CB_GetPropStringFromQueryResult, &cb_param);
            if (stat == X_OK)     {   
                if (cb_param.cbCalled != 1) {
                    XDEBUG_ERROR_1(0u, "Failed query %s\n", pctlg_stmt_buf);
                    stat = X_ERROR;
                }
                else    {
                    sprintf(str,cb_param.pReturnValue);    
                }
            }
            break;
		default:
		    str = XNULL;
            break;
    }
	return stat;
}
#if 0 
XSTATUS PCATALOG_GetEventRef (XCATHANDLE 	cat_handle,
			     XPROGHANDLE 	prog_handle,
	                     XLOCATOR_EVENT 	*event_ref)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_GetEventRef)
	XDATA xdata;

	xdata.data = (XUCHAR *)event_ref;
	xdata.length = sizeof(XLOCATOR_EVENT);
	return PCATALOG_GetPropData (cat_handle, prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS PCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_FilterSortType)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCATALOG_FindFirstType (
            _in_  XCATHANDLE      cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _out_ XPROGHANDLE     *pProg_handle)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_FindFirstType)

	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;


	XDEBUG_ASSERT(cat_handle == pctlg_db);
	sprintf (pctlg_stmt_buf, 
		"SELECT E_XCATALOG_PROP_PROGRAM_HANDLE FROM pctlg LIMIT 1;"); 

    cb_param.cbCalled = 0;
    cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(pctlg_stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", pctlg_stmt_buf);
            stat = XINFO_ERR_NO_SUCH_PROG;
    	}
        else {
            *pProg_handle = (XPROGHANDLE)tmp_prog_handle;
        }
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PCATALOG_FindNextType (
            _in_  XCATHANDLE      cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _in_  XPROGHANDLE     prog_old,
            _out_ XPROGHANDLE     *pProg_new                                       )
{
	XDEBUG_DEFINE_FUNC(PCATALOG_FindNextType)

    XSTATUS stat = X_OK;
    QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;
    
    XDEBUG_ASSERT(cat_handle == pctlg_db);
    sprintf (pctlg_stmt_buf, 
            "SELECT E_XCATALOG_PROP_PROGRAM_HANDLE FROM pctlg where \n"
      "rowid =(1 + (SELECT rowid FROM pctlg where E_XCATALOG_PROP_PROGRAM_HANDLE = %u));",
      prog_old); 

    cb_param.cbCalled = 0;
    cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(pctlg_stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", pctlg_stmt_buf);
            stat = X_ERROR;
    	}
        else {
            *pProg_new = (XPROGHANDLE)tmp_prog_handle;
        }
	}
    return stat;
}
#if 0
/*===========================================================================*/
PUBFUNC XSTATUS PCATALOG_FindPrevType (XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE prog_old,
                                       XPROGHANDLE *pProg_new                    )
{
	XDEBUG_DEFINE_FUNC(PCATALOG_FindPrevType)
        
    XSTATUS stat = X_OK;
    QUERY_CB_NUMBER_PARAM cb_param;
    
    XDEBUG_ASSERT(cat_handle == pctlg_db);
    sprintf (pctlg_stmt_buf, 
            "SELECT E_XCATALOG_PROP_PROGRAM_HANDLE FROM pctlg where \n"
      "rowid =((SELECT rowid FROM pctlg where E_XCATALOG_PROP_PROGRAM_HANDLE = %u) - 1);",
      prog_old); 
    
    cb_param.cbCalled = 0;
    cb_param.pReturnValue = (long*)pProg_new;
    
    stat = exec_stmt_cb(pctlg_stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
    if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", pctlg_stmt_buf);
            stat = X_ERROR;
        }
    }
    return stat;
}
#endif

PUBFUNC XSTATUS PCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_SetClient)
	XSTATUS ret;
	memset(&ret, 0, sizeof(ret));
	return ret;
}
#if 0
XSTATUS PCATALOG_ConvertDestIdToDestLocator(_in_ XULONG 	fgDestId,
    					    _out_ XLOCATOR 	*pFgDestLocator)
{
	XDEBUG_DEFINE_FUNC(PCATALOG_ConvertDestIdToDestLocator)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	/* Not implemented */
	XDEBUG_ASSERT(0);
	return ret;
}

/* Test-support functions */
/**************************/


PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_SetData (_in_ int 		   prog_handle,
					     _in_ XCATALOG_PROP    prop_num,
					     _in_ XDATA 	   *pData /* data to set */)
{
	XDEBUG_DEFINE_FUNC(SQLITE_PCATALOG_SIM_SetData)

	sqlite3_stmt *pStmt;
	XSTATUS stat = X_OK;
	int rc;
	sprintf (pctlg_stmt_buf, "update ctlg set %s=(?) where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_PCATALOG_SIM_TYPE2STR_Xprop(prop_num), prog_handle); 
	rc = sqlite3_prepare(pctlg_db,	/* Database handle */
		pctlg_stmt_buf,				/* SQL statement, UTF-8 encoded */
		-1,						/* If >= zero, then stmt is read up to the first null terminator */
		&pStmt,					/* OUT: Statement handle */
		0						/* OUT: Pointer to unused portion of zSql */
		);
    if( rc ){
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }
	
	rc = sqlite3_bind_blob(pStmt, 1 /* index of wildcard '?' */, pData->data, pData->length, SQLITE_TRANSIENT);
    if( rc ){
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }

	rc = less_silly_sqlite3_step(pStmt);
	if (rc != SQLITE_DONE)
	{
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
	}

	rc = sqlite3_finalize(pStmt);
    if( rc ){
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(pctlg_db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }

	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_SetPartialRecordedEntry(PCTLG_PARTIAL_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;
    XDATA xData_pPkt;

	int duration_extended = 0;
	int event_status= E_XEVENT_STAT_RECORDED;
	//int record_state=E_RECORD_STATE_BODY; 
	int	fg_dest_id=1;
	int	record_status=E_INTERNAL_REC_RECORDED;
	int	planner_flags=F_XPLANNER_FLAGS_PLANNER;
	int	temp=1;
	int playing=0;
	int strategy_foreground=0;
	int strategy_remind=0 ;
	int keep= 0;
	int temp_background=0 ;
	int strategy_recored=1 ;
	int is_in_pvod_expiry=0 ;
	int disappeared= 0;
	int is_deleted= 0;
	int copy= 0;
	int viewed=0 ;
	int ippv=0 ;
	int oppv=0 ;
	int ca_viewed= 0;
	int manual_record= 0;  
	int review_buffer=0 ;
	int save_from_rb=0 ;
	int strategy_series= 0; 
	int rb_last_save_point=0 ;
	int record_time=65479 ; 
	int duration_real= 0; 
	int program_size_kb=1048576;
	int disk_quota_id=0x55;
    int expiration_time=0;
    int offer_id=0x44;    
	int booking_client_id= 0;
	int booking_type=F_XBOOKING_TYPE_EXPLICIT ; 
	int xpush_priority= 0; 
	int remind_status=0 ;
	int remaining_prog_size=0;
	int conflict_info_available=1; 
	int schedule_info_available = 1;
	int conflict_marked_deleted=0;
	int is_cimp = 0;
	int expected_size = 0;
	int disk_label = 20;
    unsigned long int utc_offset = 1234567;
    unsigned long int book_time  = 98754;
    unsigned long int start_ime_ext = 134791;
    int FECM_ID = 0x3333;
    char channel_name[] = "my_channel_is_a_test_channel";
    char purchace_packets[300] = "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123\n"
                              "purchace_packets 123456789123";
	XDEBUG_ASSERT(pctlg_db != NULL);

	/* Insert numeric values as regular statement */
    sprintf (pctlg_stmt_buf, "insert or replace into ctlg ( \n"
    "E_XCATALOG_PROP_RECORD_BOOKING_STATUS,    \n"
    "E_XCATALOG_PROP_REMINDER_BOOKING_STATUS,    \n"
    "E_XCATALOG_PROP_IS_FAILED,    \n"
    "E_XCATALOG_PROP_IS_TRAILER,    \n"
    "E_XCATALOG_PROP_HELP_VIDEO,    \n"
    "E_XCATALOG_PROP_IS_MARKETING_VIDEO,    \n"
    "E_XCATALOG_PROP_CONTENT_PARTIAL_STATUS,    \n"
    "E_XCATALOG_PROP_IS_DOWNLOAD_EVENT,    \n"
    "E_XCATALOG_PROP_STRATEGY_SOFTWARE_DOWNLOAD,    \n"
    "E_XCATALOG_PROP_PROGRAM_ID,    \n"
    "E_XCATALOG_PROP_PROGRAM_HANDLE,    \n"
    "E_XCATALOG_PROP_START_TIME,    \n"
    "E_XCATALOG_PROP_DURATION,    \n"
    "E_XCATALOG_PROP_DURATION_EXTENDED,    \n"
    "E_XCATALOG_PROP_FG_DEST_ID,    \n"
    "E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,    \n"
    "E_XCATALOG_PROP_PLANNER_FLAGS,    \n"
    "E_XCATALOG_PROP_TEMP,    \n"
    "E_XCATALOG_PROP_PLAYING,    \n"
    "E_XCATALOG_PROP_STRATEGY_FOREGROUND,    \n"
    "E_XCATALOG_PROP_STRATEGY_REMIND,    \n"
    "E_XCATALOG_PROP_IS_TEMP_BACKGROUND,    \n"
    "E_XCATALOG_PROP_STRATEGY_RECORD,    \n"
    "E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW,    \n"
    "E_XCATALOG_PROP_DISAPPEARED,    \n"
    "E_XCATALOG_PROP_IS_DELETED,    \n"
    "E_XCATALOG_PROP_COPY,    \n"
    "E_XCATALOG_PROP_VIEWED,    \n"
    "E_XCATALOG_PROP_IPPV,    \n"
    "E_XCATALOG_PROP_OPPV,    \n"
    "E_XCATALOG_PROP_CA_VIEWED,    \n"
    "E_XCATALOG_PROP_MANUAL_RECORD,    \n"
    "E_XCATALOG_PROP_REVIEW_BUFFER,    \n"
    "E_XCATALOG_PROP_SAVE_FROM_RB,    \n"
    "E_XCATALOG_PROP_STRATEGY_SERIES,    \n"
    "E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,    \n"
    "E_XCATALOG_PROP_RECORD_TIME,    \n"
    "E_XCATALOG_PROP_DURATION_REAL,    \n"
    "E_XCATALOG_PROP_PROGRAM_SIZE_KB,    \n"
    "E_XCATALOG_PROP_DISK_QUOTA_ID,    \n"
    "E_XCATALOG_PROP_EXPIRATION_TIME,    \n"
    "E_XCATALOG_PROP_OFFER_ID,    \n"
    "E_XCATALOG_PROP_LOGICAL_CHANNEL,    \n"
    "E_XCATALOG_PROP_BOOKING_CLIENT_ID,    \n"
    "E_XCATALOG_PROP_BOOKING_TYPE,    \n"
    "E_XCATALOG_PROP_XPUSH_PRIORITY,    \n"
    "E_XCATALOG_PROP_INTERNAL_REMIND_STATUS,    \n"
    "E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB,    \n"
    "E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE,    \n"
    "E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE,    \n"
    "E_XCATALOG_PROP_STRATEGY_CIMP,    \n"
    "E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB,    \n"
    "E_XCATALOG_PROP_DISK_LABEL,    \n"
    "E_XCATALOG_PROP_CONFLICT_MARKED_DELETED,    \n"
    "E_XCATALOG_PROP_GENRE,    \n"
    "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,    \n"
    "E_XCATALOG_PROP_SERIES_ID,    \n"
    "E_XCATALOG_PROP_RATING,    \n"
    "E_XCATALOG_PROP_STREAM_DEFINITION_TYPE,    \n"
    "E_XCATALOG_PROP_FLAGS,    \n"
    "E_XCATALOG_PROP_EVENT_NAME,    \n"
    "E_XCATALOG_PROP_EXT_EVENT_DESCR,    \n"
    "E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS,    \n"
    "E_XCATALOG_PROP_PARENTAL_LOCK,    \n"
    "E_XCATALOG_PROP_KEEP,    \n"
    "E_XCATALOG_PROP_IS_RECORD_SHAREABLE,    \n"
    "E_XCATALOG_PROP_SYSTEM_SHAREABLE,    \n"
    "E_XCATALOG_PROP_FED,     \n"
    "E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME, \n"
    "E_XCATALOG_PROP_BOOKING_TIME,  \n"
    "E_XCATALOG_PROP_START_TIME_EXTENSION,   \n"
    "E_XCATALOG_PROP_FECM_ID,   \n"
    "E_XCATALOG_PROP_CHANNEL_NAME, \n"
    "E_XCATALOG_PROP_SIGNUP_HANDLE_ID)    values (  \n"
    "%u,  %u,  %u,  %u,  %u,  %u,  %u,  %u,  %u, \n"
    "%u,  %u,  %u,  %u,  %u,  %u,  %u,  %u, \n"
    "%u,  %u,  %u,  %u,  %u,  %u,  %u,  %u, \n"
    "%u,  %u,  %u,  %u,  %u,  %u,  %u,  %u,  %u,  %u, \n"
    "%u,  %u,  %u,  %u,  %u,  %u,  %u,  %u,  %u,  %u, \n"
    "%u,  %u,  %u,  %u,  %u,  %u,  %u,  %u,  %u,  %u, \n"
    "%u,  %u,  %u,  %u,  %u,  \"%s\",  \"%s\",  %u,   \n"
    "%u,  %u,  %u,  %u,  %u, %u, %u, %u, %u, \"%s\", %u );",
     pEntry->record_booking_status, pEntry->reminder_booking_status,
     pEntry->isFailed, pEntry->isTrailer, pEntry->isHelpVid, 
     pEntry->isMarketingVid, pEntry->content_status, pEntry->isDownload,
     pEntry->isSoftwareDownload, 
     pEntry->prog_id, pEntry->prog_handle, pEntry->start_time,
     pEntry->duration, duration_extended,  
     fg_dest_id, record_status,
     planner_flags, pEntry->temp, playing, strategy_foreground,
     pEntry->isRemind, temp_background, pEntry->isRecord,
     is_in_pvod_expiry,  disappeared, is_deleted, copy,
     pEntry->viewed,  pEntry->ippv, pEntry->oppv, ca_viewed,
     pEntry->manual_record,  review_buffer, save_from_rb,
     strategy_series, rb_last_save_point,  record_time,
	 pEntry->durationReal, program_size_kb, disk_quota_id, pEntry->expirationTime, offer_id, 
     pEntry->logical_channel, booking_client_id,  pEntry->booking_type, 
     xpush_priority, remind_status,  remaining_prog_size, conflict_info_available,
     schedule_info_available,  is_cimp, expected_size,
     disk_label, conflict_marked_deleted,  pEntry->event_genre,
     pEntry->isIpAsset, pEntry->series_id,  pEntry->parental_rating,
     pEntry->stream_def, 0x33,  pEntry->event_title, pEntry->event_synopsis,
     pEntry->download_booking_status, pEntry->bIsParentalLock, pEntry->bIsKeep,
     pEntry->bIsUserShareable, pEntry->bIsSystemShareable, pEntry->fed,
     utc_offset, book_time, start_ime_ext, FECM_ID, channel_name, pEntry->signupHandleId);


//    printf("\n\n\n query string  = %s\n\n",pctlg_stmt_buf);
	stat = exec_stmt(pctlg_stmt_buf);	

	if (stat != X_OK)	{
		printf("%s\n",pctlg_stmt_buf);
	}
    //fprintf(hSQLITE_QUERY_File,"%s\n",pctlg_stmt_buf);
    
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		XLOCATOR_EVENT	event_loc;
		XLOCATOR		loc;

		loc.type.event.event_id[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.event_id[1] = (pEntry->prog_id & 0x000000FF);
		loc.type.event.service_id[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.service_id[1] = (pEntry->prog_id & 0x000000FF);
		loc.type.event.tag = 3;	

		stat = XMW_LOCATOR_EVENT_MakeFromLocator(&loc, &event_loc);

		xdata.data = (XUCHAR*)&event_loc;
		xdata.length = sizeof(XLOCATOR_EVENT);
        stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, 
                                    E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
        xData_pPkt.data = (XUCHAR*)purchace_packets;
        xData_pPkt.length = 300;
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, 
                                    E_XCATALOG_PROP_PURCHASE_PACKETS,&xData_pPkt);
	}
	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_SetPartialEntry(PCTLG_PARTIAL_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

	int duration_extended = 0;
	int event_status= E_XEVENT_STAT_RECORD;
	int record_state=E_RECORD_STATE_BODY; 
	int	fg_dest_id=1;
	int	record_status=E_INTERNAL_REC_RECORDING;
	int	planner_flags=F_XPLANNER_FLAGS_PLANNER;
	int	temp=1;
	int playing=0;
	int strategy_foreground=0;
	int strategy_remind=0 ;
	int keep= 0;
	int temp_background=0 ;
	int strategy_recored=1 ;
	int is_in_pvod_expiry=0 ;
	int disappeared= 0;
	int is_deleted= 0;
	int copy= 0;
	int viewed=0 ;
	int ippv=0 ;
	int oppv=0 ;
	int ca_viewed= 0;
	int manual_record= 0;  
	int review_buffer=0 ;
	int save_from_rb=0 ;
	int strategy_series= 0; 
	int rb_last_save_point=0 ;
	int record_time=0 ; 
	int duration_real= 0; 
	int program_size_kb=100 ;
	int disk_quota_id=1; 
	int booking_client_id= 0;
	int booking_type=F_XBOOKING_TYPE_EXPLICIT ; 
	int xpush_priority= 0; 
	int remind_status=0 ;
	int remaining_prog_size=0;
	int conflict_info_available=1; 
	int schedule_info_available = 1;
	int conflict_marked_deleted=0;
	int is_cimp = 0;
	int expected_size = 0;
	int disk_label = 20;
	XDEBUG_ASSERT(pctlg_db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (pctlg_stmt_buf, "insert into ctlg ( \n"
	"E_XCATALOG_PROP_PROGRAM_ID, \n"
	"E_XCATALOG_PROP_PROGRAM_HANDLE, \n"
	"E_XCATALOG_PROP_START_TIME, \n"
	"E_XCATALOG_PROP_DURATION, \n"
	"E_XCATALOG_PROP_DURATION_EXTENDED, \n"
	"E_XCATALOG_PROP_EVENT_STATUS, \n"
	"E_XCATALOG_PROP_RECORD_STATE, \n"
	"E_XCATALOG_PROP_FG_DEST_ID, \n"
	"E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, \n"
	"E_XCATALOG_PROP_PLANNER_FLAGS, \n"
	"E_XCATALOG_PROP_TEMP, \n"
	"E_XCATALOG_PROP_PLAYING, \n"
	"E_XCATALOG_PROP_STRATEGY_FOREGROUND, \n"
	"E_XCATALOG_PROP_STRATEGY_REMIND, \n"
	"E_XCATALOG_PROP_KEEP, \n"
	"E_XCATALOG_PROP_IS_TEMP_BACKGROUND, \n"
	"E_XCATALOG_PROP_STRATEGY_RECORD, \n"
	"E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, \n"
	"E_XCATALOG_PROP_DISAPPEARED, \n"
	"E_XCATALOG_PROP_IS_DELETED, \n"
	"E_XCATALOG_PROP_COPY, \n"
	"E_XCATALOG_PROP_VIEWED, \n"
	"E_XCATALOG_PROP_IPPV, \n"
	"E_XCATALOG_PROP_OPPV, \n"
	"E_XCATALOG_PROP_CA_VIEWED, \n"
	"E_XCATALOG_PROP_MANUAL_RECORD, \n"
	"E_XCATALOG_PROP_REVIEW_BUFFER, \n"
	"E_XCATALOG_PROP_SAVE_FROM_RB, \n"
	"E_XCATALOG_PROP_STRATEGY_SERIES, \n"
	"E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, \n"
	"E_XCATALOG_PROP_RECORD_TIME, \n"
	"E_XCATALOG_PROP_DURATION_REAL, \n"
	"E_XCATALOG_PROP_PROGRAM_SIZE_KB, \n"
	"E_XCATALOG_PROP_DISK_QUOTA_ID, \n"
	"E_XCATALOG_PROP_LOGICAL_CHANNEL, \n"
	"E_XCATALOG_PROP_BOOKING_CLIENT_ID, \n"
	"E_XCATALOG_PROP_BOOKING_TYPE, \n"
	"E_XCATALOG_PROP_XPUSH_PRIORITY, \n"
	"E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, \n"
	"E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB, \n"
	"E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, \n"
	"E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, \n"
	"E_XCATALOG_PROP_STRATEGY_CIMP, \n"
	"E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, \n"
	"E_XCATALOG_PROP_DISK_LABEL, \n"
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, \n"
    "E_XCATALOG_PROP_GENRE, \n"
    "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, \n"
    "E_XCATALOG_PROP_SERIES_ID, \n"
    "E_XCATALOG_PROP_RATING, \n"
    "E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, \n"
    "E_XCATALOG_PROP_FLAGS, \n"    
	"E_XCATALOG_PROP_EVENT_NAME, \n"
	"E_XCATALOG_PROP_EXT_EVENT_DESCR) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %s, %s);",
	pEntry->prog_id, pEntry->prog_handle, pEntry->start_time,
	pEntry->duration, duration_extended, event_status, 
	record_state, fg_dest_id, record_status,
	planner_flags, pEntry->temp, playing,
	strategy_foreground, strategy_remind, keep,
	temp_background, strategy_recored, is_in_pvod_expiry,
	disappeared, is_deleted, copy, viewed,
	ippv, oppv, ca_viewed, manual_record,  review_buffer,
	save_from_rb, strategy_series, rb_last_save_point,
	record_time, duration_real, program_size_kb,
	disk_quota_id, pEntry->prog_id, booking_client_id,
	booking_type, xpush_priority, remind_status,
	remaining_prog_size, conflict_info_available, schedule_info_available,
	is_cimp, expected_size, disk_label, conflict_marked_deleted,
    0, 0, 0, 0, 0, 0, "TITLE_UNAVAILABLE", "SYNOPSIS_UNAVAILABLE");


	stat = exec_stmt(pctlg_stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		XLOCATOR_EVENT	event_loc;
		XLOCATOR		loc;

		loc.type.event.event_id[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.event_id[1] = (pEntry->prog_id & 0x000000FF);
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
		loc.type.event.channel_key[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.channel_key[1] = (pEntry->prog_id & 0x000000FF);
#endif
#ifdef XTVSER_CONFIG_PROJECT_MOR
		loc.type.event.service_id[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.service_id[1] = (pEntry->prog_id & 0x000000FF);
#endif
		loc.type.event.tag = 3;	

		stat = XMW_LOCATOR_EVENT_MakeFromLocator(&loc, &event_loc);

		xdata.data = (XUCHAR*)&event_loc;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_SetPvodEntry(PCTLG_PARTIAL_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

	int duration_extended = 0;
	int event_status= E_XEVENT_STAT_RECORD;
	int record_state=E_RECORD_STATE_BODY; 
	int	fg_dest_id=1;
	int	record_status=E_INTERNAL_REC_RECORDING;
	int	planner_flags=F_XPLANNER_FLAGS_PLANNER;
	int	temp=XFALSE;
	int playing=0;
	int strategy_foreground=0;
	int strategy_remind=0 ;
	int keep= 0;
	int temp_background=0 ;
	int strategy_recored=1 ;
	int is_in_pvod_expiry=0 ;
	int disappeared= 0;
	int is_deleted= 0;
	int copy= 0;
	int viewed=0 ;
	int ippv=0 ;
	int oppv=0 ;
	int ca_viewed= 0;
	int manual_record= 0;  
	int review_buffer=0 ;
	int save_from_rb=0 ;
	int strategy_series= 0; 
	int rb_last_save_point=0 ;
	int record_time=0 ; 
	int duration_real= 0; 
	int program_size_kb=100 ;
	int disk_quota_id=XQUOTA_ID_NETWORK; 
	int booking_client_id= 0;
	int booking_type=F_XBOOKING_TYPE_PUSH; 
	int xpush_priority= 0; 
	int remind_status=0 ;
	int remaining_prog_size=0;
	int conflict_info_available=1; 
	int schedule_info_available = 1;
	int conflict_marked_deleted=0;
	int is_cimp = 0;
	int expected_size = 0;
	XDEBUG_ASSERT(pctlg_db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (pctlg_stmt_buf, "insert into ctlg ( \n"
	"E_XCATALOG_PROP_PROGRAM_ID, \n"
	"E_XCATALOG_PROP_PROGRAM_HANDLE, \n"
	"E_XCATALOG_PROP_START_TIME, \n"
	"E_XCATALOG_PROP_DURATION, \n"
	"E_XCATALOG_PROP_DURATION_EXTENDED, \n"
	"E_XCATALOG_PROP_EVENT_STATUS, \n"
	"E_XCATALOG_PROP_RECORD_STATE, \n"
	"E_XCATALOG_PROP_FG_DEST_ID, \n"
	"E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, \n"
	"E_XCATALOG_PROP_PLANNER_FLAGS, \n"
	"E_XCATALOG_PROP_TEMP, \n"
	"E_XCATALOG_PROP_PLAYING, \n"
	"E_XCATALOG_PROP_STRATEGY_FOREGROUND, \n"
	"E_XCATALOG_PROP_STRATEGY_REMIND, \n"
	"E_XCATALOG_PROP_KEEP, \n"
	"E_XCATALOG_PROP_IS_TEMP_BACKGROUND, \n"
	"E_XCATALOG_PROP_STRATEGY_RECORD, \n"
	"E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, \n"
	"E_XCATALOG_PROP_DISAPPEARED, \n"
	"E_XCATALOG_PROP_IS_DELETED, \n"
	"E_XCATALOG_PROP_COPY, \n"
	"E_XCATALOG_PROP_VIEWED, \n"
	"E_XCATALOG_PROP_IPPV, \n"
	"E_XCATALOG_PROP_OPPV, \n"
	"E_XCATALOG_PROP_CA_VIEWED, \n"
	"E_XCATALOG_PROP_MANUAL_RECORD, \n"
	"E_XCATALOG_PROP_REVIEW_BUFFER, \n"
	"E_XCATALOG_PROP_SAVE_FROM_RB, \n"
	"E_XCATALOG_PROP_STRATEGY_SERIES, \n"
	"E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, \n"
	"E_XCATALOG_PROP_RECORD_TIME, \n"
	"E_XCATALOG_PROP_DURATION_REAL, \n"
	"E_XCATALOG_PROP_PROGRAM_SIZE_KB, \n"
	"E_XCATALOG_PROP_DISK_QUOTA_ID, \n"
	"E_XCATALOG_PROP_LOGICAL_CHANNEL, \n"
	"E_XCATALOG_PROP_BOOKING_CLIENT_ID, \n"
	"E_XCATALOG_PROP_BOOKING_TYPE, \n"
	"E_XCATALOG_PROP_XPUSH_PRIORITY, \n"
	"E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, \n"
	"E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB, \n"
	"E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, \n"
	"E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, \n"
	"E_XCATALOG_PROP_STRATEGY_CIMP, \n"
	"E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, \n"
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, \n"
    "E_XCATALOG_PROP_GENRE, \n"
    "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, \n"
    "E_XCATALOG_PROP_SERIES_ID, \n"
    "E_XCATALOG_PROP_RATING, \n"
    "E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, \n"
    "E_XCATALOG_PROP_FLAGS, \n"    
	"E_XCATALOG_PROP_EVENT_NAME, \n"
	"E_XCATALOG_PROP_EXT_EVENT_DESCR) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %s, %s);",
	pEntry->prog_id, pEntry->prog_handle, pEntry->start_time,
	pEntry->duration, duration_extended, event_status, 
	record_state, fg_dest_id, record_status,
	planner_flags, pEntry->temp, playing,
	strategy_foreground, strategy_remind, keep,
	temp_background, strategy_recored, is_in_pvod_expiry,
	disappeared, is_deleted, copy, viewed,
	ippv, oppv, ca_viewed, manual_record,  review_buffer,
	save_from_rb, strategy_series, rb_last_save_point,
	record_time, duration_real, program_size_kb,
	disk_quota_id, pEntry->prog_id, booking_client_id,
	booking_type, xpush_priority, remind_status,
	remaining_prog_size, conflict_info_available, schedule_info_available,
	is_cimp, expected_size, conflict_marked_deleted,
    0, 0, 0, 0, 0, 0, "TITLE_UNAVAILABLE", "SYNOPSIS_UNAVAILABLE");


	stat = exec_stmt(pctlg_stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		XLOCATOR_EVENT	event_loc;
		XLOCATOR		loc;

		loc.type.event.event_id[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.event_id[1] = (pEntry->prog_id & 0x000000FF);
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
		loc.type.event.channel_key[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.channel_key[1] = (pEntry->prog_id & 0x000000FF);
#endif
#ifdef XTVSER_CONFIG_PROJECT_MOR
		loc.type.event.service_id[0] = (pEntry->prog_id & 0x0000FF00) >> 8;
		loc.type.event.service_id[1] = (pEntry->prog_id & 0x000000FF);
#endif
		loc.type.event.tag = 3;	

		stat = XMW_LOCATOR_EVENT_MakeFromLocator(&loc, &event_loc);

		xdata.data = (XUCHAR*)&event_loc;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

/* Insert an entry into the catalog */
PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_SetEntry(_in_ PCTLG_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

	XDEBUG_ASSERT(pctlg_db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (pctlg_stmt_buf, "insert into pctlg ( \n"
	"E_XCATALOG_PROP_PROGRAM_ID, \n"
	"E_XCATALOG_PROP_PROGRAM_HANDLE, \n"
	"E_XCATALOG_PROP_START_TIME, \n"
	"E_XCATALOG_PROP_DURATION, \n"
	"E_XCATALOG_PROP_DURATION_EXTENDED, \n"
	"E_XCATALOG_PROP_EVENT_STATUS, \n"
	"E_XCATALOG_PROP_RECORD_STATE, \n"
	"E_XCATALOG_PROP_FG_DEST_ID, \n"
	"E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, \n"
	"E_XCATALOG_PROP_PLANNER_FLAGS, \n"
	"E_XCATALOG_PROP_TEMP, \n"
	"E_XCATALOG_PROP_PLAYING, \n"
	"E_XCATALOG_PROP_STRATEGY_FOREGROUND, \n"
	"E_XCATALOG_PROP_STRATEGY_REMIND, \n"
	"E_XCATALOG_PROP_KEEP, \n"
	"E_XCATALOG_PROP_IS_TEMP_BACKGROUND, \n"
	"E_XCATALOG_PROP_STRATEGY_RECORD, \n"
	"E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW, \n"
	"E_XCATALOG_PROP_DISAPPEARED, \n"
	"E_XCATALOG_PROP_IS_DELETED, \n"
	"E_XCATALOG_PROP_COPY, \n"
	"E_XCATALOG_PROP_VIEWED, \n"
	"E_XCATALOG_PROP_IPPV, \n"
	"E_XCATALOG_PROP_OPPV, \n"
	"E_XCATALOG_PROP_CA_VIEWED, \n"
	"E_XCATALOG_PROP_MANUAL_RECORD, \n"
	"E_XCATALOG_PROP_REVIEW_BUFFER, \n"
	"E_XCATALOG_PROP_SAVE_FROM_RB, \n"
	"E_XCATALOG_PROP_STRATEGY_SERIES, \n"
	"E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, \n"
	"E_XCATALOG_PROP_RECORD_TIME, \n"
	"E_XCATALOG_PROP_DURATION_REAL, \n"
	"E_XCATALOG_PROP_PROGRAM_SIZE_KB, \n"
	"E_XCATALOG_PROP_DISK_QUOTA_ID, \n"
	"E_XCATALOG_PROP_LOGICAL_CHANNEL, \n"
	"E_XCATALOG_PROP_BOOKING_CLIENT_ID, \n"
	"E_XCATALOG_PROP_BOOKING_TYPE, \n"
	"E_XCATALOG_PROP_XPUSH_PRIORITY, \n"
	"E_XCATALOG_PROP_INTERNAL_REMIND_STATUS, \n"
	"E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB, \n"
	"E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE, \n"
	"E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE, \n"
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED, \n"
    "E_XCATALOG_PROP_GENRE, \n"
    "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET, \n"
    "E_XCATALOG_PROP_SERIES_ID, \n"
    "E_XCATALOG_PROP_RATING, \n"
    "E_XCATALOG_PROP_STREAM_DEFINITION_TYPE, \n"
    "E_XCATALOG_PROP_FLAGS, \n"    
	"E_XCATALOG_PROP_EVENT_NAME, \n"
	"E_XCATALOG_PROP_EXT_EVENT_DESCR) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, \"%s\", \"%s\");", 
	pEntry->prog_id, pEntry->prog_handle, pEntry->start_time,
	pEntry->duration, pEntry->duration_extended, pEntry->event_status, 
	pEntry->record_state, pEntry->fg_dest_id, pEntry->record_status,
	pEntry->planner_flags, pEntry->temp, pEntry->playing,
	pEntry->strategy_foreground, pEntry->strategy_remind, pEntry->keep,
	pEntry->temp_background, pEntry->strategy_recored, pEntry->is_in_pvod_expiry,
	pEntry->disappeared, pEntry->is_deleted, pEntry->copy, pEntry->viewed,
	pEntry->ippv, pEntry->oppv, pEntry->ca_viewed, pEntry->manual_record,  pEntry->review_buffer,
	pEntry->save_from_rb, pEntry->strategy_series, pEntry->rb_last_save_point,
	pEntry->record_time, pEntry->duration_real, pEntry->program_size_kb,
	pEntry->disk_quota_id, pEntry->logical_channel, pEntry->booking_client_id,
	pEntry->booking_type, pEntry->xpush_priority, pEntry->remind_status,
	pEntry->remaining_prog_size, pEntry->conflict_info_available, pEntry->schedule_info_available,
	pEntry->conflict_marked_deleted, 
	pEntry->event_genre, pEntry->isIpAsset, pEntry->series_id,
	pEntry->parental_rating, pEntry->stream_def, pEntry->prop_flags,
	pEntry->event_title, pEntry->event_synopsis);

	stat = exec_stmt(pctlg_stmt_buf);	
	
	/* Handle locators */
	if (stat == X_OK)
	{
		xdata.data = (XUCHAR*)pEntry->p_fg_dest_xlocator;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		xdata.data = (XUCHAR*)pEntry->p_locator_event;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = SQLITE_PCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_RemoveEntry(_in_ int prog_id)
{
	sprintf (pctlg_stmt_buf, "delete from pctlg where E_XCATALOG_PROP_PROGRAM_ID='%u';", prog_id);
	return exec_stmt(pctlg_stmt_buf);	
}

PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_SetPropNumber(_in_  XPROGHANDLE 	prog_handle,
						  _in_  XCATALOG_PROP 	prop_num,
   						  _in_  XULONG          val)
{
	XSTATUS	stat = X_OK;
	XRCM_JOB_HANDLE			jobs[3];
	XRCM_JOB_SET			job_set;

	job_set.actual_num_jobs = 0;
	job_set.is_all = 0;
	job_set.max_jobs = 3;
	job_set.p_jobs = jobs;

	sprintf (pctlg_stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_PCATALOG_SIM_TYPE2STR_Xprop(prop_num), val, prog_handle); 

	stat = exec_stmt(pctlg_stmt_buf);                

	return stat;	
}

PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_FindById (_out_ XPROGHANDLE    *pProg_handle,
                                   	      _in_  XPROGRAM_ID    id)
{

	*pProg_handle = (XPROGHANDLE)id;
	return X_OK;
}

PUBFUNC XSTATUS SQLITE_PCATALOG_SIM_GetOpenedCatalogHandle(_out_ XCATHANDLE *pCat_handle)
{
	*pCat_handle = pctlg_db;
	return X_OK;
}

PUBFUNC void SQLITE_PCATALOG_SIM_Init(void)
{
	pctlg_lock_count = 0;
	quotaFreeCbk = NULL;
	quotaReserveCbk = NULL;
}

PUBFUNC	XSTATUS SQLITE_PCATALOG_SIM_RegisterQuotaNfyCallback(_in_ QUOTA_FREE_SPACE_CALLBACK	free_callback,
							     _in_ QUOTA_RESERVE_SPACE_CALLBACK	reserve_callback)
{
	quotaFreeCbk = free_callback;
	quotaReserveCbk = reserve_callback;	
	return X_OK;
}

#endif