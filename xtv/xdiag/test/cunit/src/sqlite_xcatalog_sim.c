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
#include "sqlite_xcatalog_sim.h"
#include "tv_core.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("sqlite_xcatalog_sim.c", STUB);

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


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static sqlite3 *db = NULL;
static void * ctlg_sem = NULL;
static char stmt_buf[2500]; /* Buffer for SQL statements */
static int ctlg_lock_count = 0; /* Reference count for catalog lock to allow re-entrance */
static unsigned long locking_task_id;
static QUOTA_FREE_SPACE_CALLBACK quotaFreeCallback;
static QUOTA_RESERVE_SPACE_CALLBACK quotaReserveCallback;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC char *SQLITE_XCATALOG_SIM_TYPE2STR_Xprop( _in_ /*E_XCATALOG_PROP & E_XCATALOG_PROP_INTERNAL*/const int prop_num );


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* Private functions */
/*********************/

PRVFUNC char *SQLITE_XCATALOG_SIM_TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP & E_XCATALOG_PROP_INTERNAL*/const int prop_num )
{
	switch( prop_num )
	{
	case E_XCATALOG_PROP_PROGRAM_ID: return "E_XCATALOG_PROP_PROGRAM_ID";
	case E_XCATALOG_PROP_LOCATOR_EVENT: return "E_XCATALOG_PROP_LOCATOR_EVENT";
	case E_XCATALOG_PROP_START_TIME: return "E_XCATALOG_PROP_START_TIME";
	case E_XCATALOG_PROP_DURATION: return "E_XCATALOG_PROP_DURATION";
	case E_XCATALOG_PROP_START_TIME_EXTENSION: return "E_XCATALOG_PROP_START_TIME_EXTENSION";
	case E_XCATALOG_PROP_END_TIME_EXTENSION: return "E_XCATALOG_PROP_END_TIME_EXTENSION";
	case E_XCATALOG_PROP_RECORD_TIME: return "E_XCATALOG_PROP_RECORD_TIME";
	case E_XCATALOG_PROP_DURATION_REAL: return "E_XCATALOG_PROP_DURATION_REAL";
	case E_XCATALOG_PROP_LOCAL_START_TIME: return "E_XCATALOG_PROP_LOCAL_START_TIME";
	case E_XCATALOG_PROP_LOCAL_RECORD_TIME: return "E_XCATALOG_PROP_LOCAL_RECORD_TIME";
	case E_XCATALOG_PROP_EVENT_STATUS: return "E_XCATALOG_PROP_EVENT_STATUS";
	case E_XCATALOG_PROP_RECORD_REASON: return "E_XCATALOG_PROP_RECORD_REASON";
	case E_XCATALOG_PROP_PRIORITY: return "E_XCATALOG_PROP_PRIORITY";
	case E_XCATALOG_PROP_BOOKING_CLIENT_ID: return "E_XCATALOG_PROP_BOOKING_CLIENT_ID";
	case E_XCATALOG_PROP_CLIENT_BITS: return "E_XCATALOG_PROP_CLIENT_BITS";
	case E_XCATALOG_PROP_PROGRAM_SIZE_KB: return "E_XCATALOG_PROP_PROGRAM_SIZE_KB";
	case E_XCATALOG_PROP_COPY: return "E_XCATALOG_PROP_COPY";
	case E_XCATALOG_PROP_COPY_INDEX: return "E_XCATALOG_PROP_COPY_INDEX";
	case E_XCATALOG_PROP_COPIED: return "E_XCATALOG_PROP_COPIED";
	case E_XCATALOG_PROP_VIEWED: return "E_XCATALOG_PROP_VIEWED";
	case E_XCATALOG_PROP_KEEP: return "E_XCATALOG_PROP_KEEP";
	/*case E_XCATALOG_PROP_IS_EIT_ARRIVED : return "E_XCATALOG_PROP_IS_EIT_ARRIVED";*/
	case E_XCATALOG_PROP_CONFLICT_MARKED_DELETED : return "E_XCATALOG_PROP_CONFLICT_MARKED_DELETED";
	case E_XCATALOG_PROP_TAPING_ALLOWED: return "E_XCATALOG_PROP_TAPING_ALLOWED";
	case E_XCATALOG_PROP_CA_VIEWED: return "E_XCATALOG_PROP_CA_VIEWED";
	case E_XCATALOG_PROP_SCHEDULE_CHANGED: return "E_XCATALOG_PROP_SCHEDULE_CHANGED";
	case E_XCATALOG_PROP_STRATEGY_RECORD: return "E_XCATALOG_PROP_STRATEGY_RECORD";
	case E_XCATALOG_PROP_STRATEGY_REMIND: return "E_XCATALOG_PROP_STRATEGY_REMIND";
	case E_XCATALOG_PROP_STRATEGY_LINK: return "E_XCATALOG_PROP_STRATEGY_LINK";
	case E_XCATALOG_PROP_STRATEGY_RESUME: return "E_XCATALOG_PROP_STRATEGY_RESUME";
	case E_XCATALOG_PROP_EVENT_NAME: return "E_XCATALOG_PROP_EVENT_NAME";
	case E_XCATALOG_PROP_EXT_EVENT_DESCR: return "E_XCATALOG_PROP_EXT_EVENT_DESCR";
	case E_XCATALOG_PROP_LOGICAL_CHANNEL: return "E_XCATALOG_PROP_LOGICAL_CHANNEL";
	case E_XCATALOG_PROP_CHANNEL_NAME: return "E_XCATALOG_PROP_CHANNEL_NAME";
	case E_XCATALOG_PROP_SHOW_ITEM: return "E_XCATALOG_PROP_SHOW_ITEM";
	case E_XCATALOG_PROP_INFO_NAME: return "E_XCATALOG_PROP_INFO_NAME";
	case E_XCATALOG_PROP_LAST_POSITION: return "E_XCATALOG_PROP_LAST_POSITION";
	case E_XCATALOG_PROP_STRATEGY_FOREGROUND: return "E_XCATALOG_PROP_STRATEGY_FOREGROUND";
	case E_XCATALOG_PROP_REMINDER_SHOWN: return "E_XCATALOG_PROP_REMINDER_SHOWN";
	case E_XCATALOG_PROP_IPPV: return "E_XCATALOG_PROP_IPPV";
	case E_XCATALOG_PROP_OPPV: return "E_XCATALOG_PROP_OPPV";
    case E_XCATALOG_PROP_SERIES_ID: return "E_XCATALOG_PROP_SERIES_ID";
	case E_XCATALOG_PROP_CA_SERV_DATA: return "E_XCATALOG_PROP_CA_SERV_DATA";
	case E_XCATALOG_PROP_CA_SERV_DATA_LENGTH: return "E_XCATALOG_PROP_CA_SERV_DATA_LENGTH";
	case E_XCATALOG_PROP_RENTAL_PERIOD: return "E_XCATALOG_PROP_RENTAL_PERIOD";
	case E_XCATALOG_PROP_EXPIRATION_TIME: return "E_XCATALOG_PROP_EXPIRATION_TIME";
	case E_XCATALOG_PROP_TEMP: return "E_XCATALOG_PROP_TEMP";
	case E_XCATALOG_PROP_MANUAL_RECORD: return "E_XCATALOG_PROP_MANUAL_RECORD";
	case E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY: return "E_XCATALOG_PROP_MANUAL_RECORD_FREQUENCY";
	case E_XCATALOG_PROP_REVIEW_BUFFER: return "E_XCATALOG_PROP_REVIEW_BUFFER";
	case E_XCATALOG_PROP_SAVE_FROM_RB: return "E_XCATALOG_PROP_SAVE_FROM_RB";
	case E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE: return "E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE";
	case E_XCATALOG_PROP_PURCHASE_PACKET_VALID: return "E_XCATALOG_PROP_PURCHASE_PACKET_VALID";
	case E_XCATALOG_PROP_PURCHASE_PACKETS: return "E_XCATALOG_PROP_PURCHASE_PACKETS";
	case E_XCATALOG_PROP_MED: return "E_XCATALOG_PROP_MED";
    case E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET: return "E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET";
	case E_XCATALOG_PROP_PED: return "E_XCATALOG_PROP_PED";
	case E_XCATALOG_PROP_FED: return "E_XCATALOG_PROP_FED";
	case E_XCATALOG_PROP_MULTI_PART : return "E_XCATALOG_PROP_MULTI_PART";
	case E_XCATALOG_PROP_RATING: return "E_XCATALOG_PROP_RATING";
	case E_XCATALOG_PROP_GENRE: return "E_XCATALOG_PROP_GENRE";
#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
	case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY: return "E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY";
	case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY: return "E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY";
	case E_XCATALOG_PROP_UPDATES_TEMPORARY: return "E_XCATALOG_PROP_UPDATES_TEMPORARY";
	case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY: return "E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY";
	case E_XCATALOG_PROP_FLAGS: return "E_XCATALOG_PROP_FLAGS";
#endif
    case E_XCATALOG_PROP_ADDED_AS_LINKED: return "E_XCATALOG_PROP_ADDED_AS_LINKED";
	case E_XCATALOG_PROP_FECM_ID: return "E_XCATALOG_PROP_FECM_ID";
	/* project-specific properties */
	/* TBD do we need to convert these ? */
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	case E_XCATALOG_PROP_LINK_ID: return "E_XCATALOG_PROP_LINK_ID";
	case E_XCATALOG_PROP_BUY_WIN_START: return "E_XCATALOG_PROP_BUY_WIN_START";
	case E_XCATALOG_PROP_BUY_WIN_END: return "E_XCATALOG_PROP_BUY_WIN_END";
	case E_XCATALOG_PROP_WIN_PRICE: return "E_XCATALOG_PROP_WIN_PRICE";

	case E_XCATALOG_PROP_CA_FLAGS: return "E_XCATALOG_PROP_CA_FLAGS";
#ifdef SKY_TEMPORARY_PROPERTIES
	case E_XCATALOG_PROP_NETWORK_ID_TEMPORARY: return "E_XCATALOG_PROP_NETWORK_ID_TEMPORARY";
	case E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY: return "E_XCATALOG_PROP_TRANSPORT_ID_TEMPORARY";
	case E_XCATALOG_PROP_SERVICE_ID_TEMPORARY: return "E_XCATALOG_PROP_SERVICE_ID_TEMPORARY";
#endif
#endif
	/* internal properties */
	case E_XCATALOG_PROP_INTERNAL_RECORD_STATUS: return "E_XCATALOG_PROP_INTERNAL_RECORD_STATUS";
	case E_XCATALOG_PROP_CONFLICT_EXISTS: return "E_XCATALOG_PROP_CONFLICT_EXISTS";
	case E_XCATALOG_PROP_LANG_NAME: return "E_XCATALOG_PROP_LANG_NAME";
	case E_XCATALOG_PROP_DELETION_TIME_ENDED: return "E_XCATALOG_PROP_DELETION_TIME_ENDED";
#ifdef RECORD_EXTENSIONS
	case E_XCATALOG_PROP_START_TIME_EXTENDED: return "E_XCATALOG_PROP_START_TIME_EXTENDED";
	case E_XCATALOG_PROP_DURATION_EXTENDED: return "E_XCATALOG_PROP_DURATION_EXTENDED";
#endif
	case E_XCATALOG_PROP_RB_ID: return "E_XCATALOG_PROP_RB_ID";
	case E_XCATALOG_PROP_RECORD_STATE: return "E_XCATALOG_PROP_RECORD_STATE";
	case E_XCATALOG_PROP_FG_DEST_ID: return "E_XCATALOG_PROP_FG_DEST_ID";
	case E_XCATALOG_PROP_TEMP_CLIENT_ID: return "E_XCATALOG_PROP_TEMP_CLIENT_ID";
	case E_XCATALOG_PROP_IS_TEMP_BACKGROUND: return "E_XCATALOG_PROP_IS_TEMP_BACKGROUND";
	case E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED: return "E_XCATALOG_PROP_RECORD_WAIT_FOR_RESCHED";
	case E_XCATALOG_PROP_PLAYING: return "E_XCATALOG_PROP_PLAYING";
	case E_XCATALOG_PROP_RECORD_START_GT_OFFSET: return "E_XCATALOG_PROP_RECORD_START_GT_OFFSET";
	case E_XCATALOG_PROP_RECORD_END_GT_OFFSET: return "E_XCATALOG_PROP_RECORD_END_GT_OFFSET";
	case E_XCATALOG_PROP_RECORD_START_REX_OFFSET: return "E_XCATALOG_PROP_RECORD_START_REX_OFFSET";
	case E_XCATALOG_PROP_RECORD_END_REX_OFFSET: return "E_XCATALOG_PROP_RECORD_END_REX_OFFSET";
	case E_XCATALOG_PROP_IS_EVENT_TRACKED: return "E_XCATALOG_PROP_IS_EVENT_TRACKED";
	case E_XCATALOG_PROP_PECM_STATE : return "E_XCATALOG_PROP_PECM_STATE";
	case E_XCATALOG_PROP_RETRY_TIME : return "E_XCATALOG_PROP_RETRY_TIME";
	case E_XCATALOG_PROP_HISTORY_STATE : return "E_XCATALOG_PROP_HISTORY_STATE";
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
	case E_XCATALOG_PROP_SIGNUP_HANDLE_ROW : return  "E_XCATALOG_PROP_SIGNUP_HANDLE_ROW"; break;
	case E_XCATALOG_PROP_BOOKING_TYPE : return  "E_XCATALOG_PROP_BOOKING_TYPE"; break;
	case E_XCATALOG_PROP_DISK_QUOTA_ID : return  "E_XCATALOG_PROP_DISK_QUOTA_ID"; break;
	case E_XCATALOG_PROP_XPUSH_BITS : return  "E_XCATALOG_PROP_XPUSH_BITS"; break;
	case E_XCATALOG_PROP_PVOD_EXPIRATION_TIME : return  "E_XCATALOG_PROP_PVOD_EXPIRATION_TIME"; break;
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

    case E_XCATALOG_PROP_BOOKING_TIME: return "E_XCATALOG_PROP_BOOKING_TIME"; break;
    case E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS: return "E_XCATALOG_PROP_DOWNLOAD_BOOKING_STATUS"; break;
    case E_XCATALOG_PROP_FILE_NAME: return "E_XCATALOG_PROP_FILE_NAME"; break;
    case E_XCATALOG_PROP_PARENTAL_LOCK: return "E_XCATALOG_PROP_PARENTAL_LOCK"; break;
    case E_XCATALOG_PROP_RECORD_BOOKING_STATUS: return "E_XCATALOG_PROP_RECORD_BOOKING_STATUS"; break;
//    case E_XCATALOG_PROP_SERVICE_TYPE: return "E_XCATALOG_PROP_SERVICE_TYPE"; break;
    case E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME: return "E_XCATALOG_PROP_UTC_OFFSET_AT_START_TIME"; break;
	default:
		break;
	} /*switch*/
	return "XCATALOG_PROP UNKNOWN";
}

static XSTATUS exec_stmt(const char* stmt)

{
	XDEBUG_DEFINE_FUNC(exec_stmt)
	char *zErrMsg = 0;
	int rc;
	
	rc = sqlite3_exec(db, stmt, NULL, 0, &zErrMsg);
	if( rc!=SQLITE_OK ){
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
	rc = sqlite3_exec(db, stmt, xCallback, cb_param, &zErrMsg);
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

int less_goofy_sqlite3_step(sqlite3_stmt *pStatement)
{
	int rc;
	rc = sqlite3_step(pStatement);
	if( rc==SQLITE_ERROR ){
		rc = sqlite3_reset(pStatement);
	}
	return rc;
}


/*****************/
/* XCATALOG APIs */
/*===========================================================================*/
XSTATUS XCATALOG_Open (_in_out_ XCATHANDLE 	 *pCat_handle,
					   _in_     const XUCHAR *cat_name)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_Open)

	XSTATUS stat = X_OK;
	char *zErrMsg = 0;
	int rc;
	int j;

	j = sprintf (stmt_buf, "SQL_ctlg.db");

	sqlite3_init();
	
	rc = sqlite3_open((const char*)stmt_buf, &db);
	if( rc ){
		XDEBUG_ERROR_1(0u, "sqlite3_open failed. Can't open database: %s\n", sqlite3_errmsg(db));
		sqlite3_close(db);
		return X_ERROR;
	}
    else{
		/* Set return value and create semaphore */
		*pCat_handle = db;
 	}
	return stat;
}

/* @brief Closes a catalog */
XSTATUS XCATALOG_Close ( _in_ XCATHANDLE cat_handle)
{
	XDEBUG_ASSERT(cat_handle == db);
	sqlite3_close(cat_handle);
	return X_OK;
}


XSTATUS XCATALOG_Lock ( _in_ XCATHANDLE cat_handle)
{
	if (ctlg_sem == NULL)
	{
		X_NDS_OS_CreateSemaphore(&ctlg_sem, 1 /* Create semaphore as unlocked */);
		ctlg_lock_count = 0;
	}
	XDEBUG_ASSERT(ctlg_sem != NULL);

	if ((ctlg_lock_count == 0) || (locking_task_id != X_NDS_OS_Get_Task_Handle()))
	{
		/* No one is locking the catalog or a task different than the one locking
		has requested a lock */
		XDEBUG_ASSERT (X_NDS_OS_RequestSemaphore(ctlg_sem) == X_OK);
		locking_task_id = X_NDS_OS_Get_Task_Handle();
	}
	/* If locking task is trying to-reacquire lock then this is incremented
	without actually trying to lock. This is also incremented in first lock */
	ctlg_lock_count++;

	return X_OK;
}

XSTATUS XCATALOG_Unlock (_in_ XCATHANDLE cat_handle)
{
	XDEBUG_ASSERT(ctlg_sem != NULL);
	XDEBUG_ASSERT (locking_task_id == X_NDS_OS_Get_Task_Handle());
	XDEBUG_ASSERT (ctlg_lock_count > 0);
	ctlg_lock_count--;
	if (ctlg_lock_count == 0)
	{
		return X_NDS_OS_ReleaseSemaphore (ctlg_sem);
	}
	return X_OK;
}

XSTATUS XCATALOG_SetPropBool (_in_  XCATHANDLE     cat_handle,
							  _in_  XPROGHANDLE	   prog_handle,
                              _in_  XCATALOG_PROP  prop_num,
   			                  _in_  XBOOL          val)
{
	XULONG	prog_size;
	XULONG	quota_id;
	
	XDEBUG_ASSERT(cat_handle == db);
	sprintf (stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_XCATALOG_SIM_TYPE2STR_Xprop(prop_num), val, prog_handle); 

		/* If the property is E_XCATALOG_PROP_CONFLICT_MARKED_DELETED update the free size of teh quota */
	if (( prop_num == E_XCATALOG_PROP_CONFLICT_MARKED_DELETED) && (quotaFreeCallback != NULL))
	{
		XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
		if ( quota_id == XQUOTA_ID_USER)
		{
			XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, &prog_size);
			quotaFreeCallback(XQUOTA_ID_USER, XQUOTA_PART_ILLEGAL, prog_size);
		}	

	}	
	else if ( prop_num == E_XCATALOG_PROP_IS_QUOTA_RESERVED)
	{
		XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &prog_size);
		if ( val == XTRUE)
		{
			if (quotaReserveCallback != NULL) {
				quotaReserveCallback(XQUOTA_ID_USER, XQUOTA_PART_ILLEGAL, prog_size);
			}
		}
		else
		{
			if (quotaFreeCallback != NULL) {
				quotaFreeCallback(XQUOTA_ID_USER, XQUOTA_PART_ILLEGAL, prog_size);
			}
		}
	}	
	
	return exec_stmt(stmt_buf);	
}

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
PUBFUNC XSTATUS CATALOG_SetPropBooleanInternal(XCATHANDLE 	cat_handle _in_,
                                               XPROGHANDLE 	prog_handle _in_,
                                               XCATALOG_PROP 	prop_num _in_,
                                               XBOOL 		val _in_,
                                               XBOOL 		do_commit _in_){
	XSTATUS stat;

	stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_PLAYING,XTRUE);
    return stat;
}

extern int rbTestcaseIndex;
extern int playStart;

XSTATUS XCATALOG_GetPropNumber(_in_  XCATHANDLE     cat_handle,
            				   _in_  XPROGHANDLE 	prog_handle,
            		           _in_  XCATALOG_PROP 	prop_num,
           		               _out_ XULONG         *pVal)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropNumber)

	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;
	XDEBUG_ASSERT(cat_handle == db);

	cb_param.cbCalled = 0;
	cb_param.pReturnValue = (long*)pVal;

	sprintf (stmt_buf, 
		"select %s from ctlg where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_XCATALOG_SIM_TYPE2STR_Xprop(prop_num), prog_handle); 

	if(playStart == 1)
	{
	    stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	}
	else
	{
		exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	}
	
	if(playStart == 1)
	{
	   if ((stat == X_OK) && (cb_param.cbCalled != 1))
	    {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
            stat = X_ERROR;
        }
	}
	else
	{
		*pVal = 1;
	}
	
	return stat;
}

XSTATUS XCATALOG_GetPropBool (_in_  XCATHANDLE     cat_handle,
			      _in_  XPROGHANDLE    prog_handle,
			      _in_  XCATALOG_PROP  prop_num,
			      _out_ XBOOL          *pVal)
{
	return XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num, (XULONG*)pVal);
}

XSTATUS XCATALOG_GetProgramId (_in_  XCATHANDLE     cat_handle,
			       _in_  XPROGHANDLE    prog_handle,
			       _in_  XPROGRAM_ID    *p_prog_id)
{
	return XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, p_prog_id);
}

XSTATUS XCATALOG_GetPropShort(_in_  XCATHANDLE     cat_handle,
                              _in_  XPROGHANDLE prog_handle,
                              _in_  XCATALOG_PROP prop_num,
                              _out_ XUSHORT         *pVal )
{
    return XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num,(XULONG*)pVal);
}

XSTATUS XCATALOG_GetPropLong(_in_  XCATHANDLE		cat_handle,
                             _in_  XPROGHANDLE		prog_handle,
                             _in_  XCATALOG_PROP	prop_num,
                             _out_ XULONG			*pVal)
{
    return XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num,(XULONG*)pVal);
}
XSTATUS XCATALOG_GetPropChar(_in_  XCATHANDLE     cat_handle,
                  _in_  XPROGHANDLE    prog_handle,
                  _in_  XCATALOG_PROP  prop_num,
                  _out_ XUCHAR          *pVal)
{
    return XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num,(XULONG*)pVal);
}

XSTATUS XCATALOG_GetPropertyInfo (_in_  XCATHANDLE      cat_handle,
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

XSTATUS XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                            _out_ XPROGHANDLE 	 *pProg_handle,
                            _in_  XPROGRAM_ID    id)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindById)
	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;


	XDEBUG_ASSERT(cat_handle == db);
	sprintf (stmt_buf, 
		"select E_XCATALOG_PROP_PROGRAM_HANDLE from ctlg \n"
		 "where E_XCATALOG_PROP_PROGRAM_ID = %u;", id); 

	cb_param.cbCalled = 0;
	cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK) {
        if(cb_param.cbCalled != 1)	{
    		XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
            stat = X_ERROR;
        }
        else {
            *pProg_handle = (XPROGHANDLE)tmp_prog_handle;
        }
	}
	return stat;
}

/* This function take the duration and return the prog size according to the formula
(which is NOI accurate it is only for testing) 1 second == 100KB */
XSTATUS XCATALOG_GetApproxRemainProgSize (XCATHANDLE cat_handle,
					  XPROGHANDLE prog_handle,
					  XULONG *size)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetApproxRemainProgSize)
	
	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;


	XDEBUG_ASSERT(cat_handle == db);
	sprintf (stmt_buf, 
		"select E_XCATALOG_PROP_PROGRAM_SIZE_KB from ctlg \
		 where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", prog_handle); 
	cb_param.cbCalled = 0;
	cb_param.pReturnValue = size;
	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);		
	
	if ( (stat == X_OK) && (cb_param.cbCalled != 1) )
	{
		XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
		stat = X_ERROR;
	}
	return stat;
}


XSTATUS XCATALOG_GetPropData( _in_  XCATHANDLE     	cat_handle,
            		      _in_  XPROGHANDLE 	prog_handle,
            		      _in_  XCATALOG_PROP 	prop_num,
           		      _in_out_ XDATA          	*pData)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropData)

	sqlite3_stmt *pStmt;
	int rc;

	if (prop_num == E_XCATALOG_PROP_DISK_LABEL) {
		sprintf(pData->data,"disk1");
		pData->length = 5;
		return X_OK;
	}

	sprintf (stmt_buf, "select %s from ctlg where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_XCATALOG_SIM_TYPE2STR_Xprop(prop_num) ,prog_handle); 
	rc = sqlite3_prepare(db,	/* Database handle */
		stmt_buf,				/* SQL statement, UTF-8 encoded */
		-1,						/* If >= zero, then stmt is read up to the first null terminator */
		&pStmt,					/* OUT: Statement handle */
		0						/* OUT: Pointer to unused portion of zSql */
		);
    if( rc ){
		XDEBUG_ERROR_1(0u, "Error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }
	
	rc = less_goofy_sqlite3_step(pStmt);
	if (rc != SQLITE_ROW)
	{
		XDEBUG_ERROR_1(0u, "Error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
	}

	memcpy (pData->data, sqlite3_column_blob(pStmt, 0), pData->length);

	rc = sqlite3_finalize(pStmt);
    if( rc ){
		XDEBUG_ERROR_1(0u, "Error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }


	return X_OK;
	
}

XSTATUS XCATALOG_GetPropString(_in_  XCATHANDLE     cat_handle,
                               _in_  XPROGHANDLE 	prog_handle,
                               _in_  XCATALOG_PROP 	prop_num,
                               _in_out_ XUCHAR      *str)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetPropString)


	XSTATUS stat = X_OK;
	QUERY_CB_STRING_PARAM cb_param;
	XDEBUG_ASSERT(cat_handle == db);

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
            sprintf (stmt_buf, 
                "select %s from ctlg where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
                SQLITE_XCATALOG_SIM_TYPE2STR_Xprop(prop_num), prog_handle); 
            stat = exec_stmt_cb(stmt_buf, CB_GetPropStringFromQueryResult, &cb_param);
            if (stat == X_OK)     {   
                if (cb_param.cbCalled != 1) {
                    XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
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

XSTATUS CATALOG_GetEventRef (XCATHANDLE 	cat_handle,
			     XPROGHANDLE 	prog_handle,
	                     XLOCATOR_EVENT 	*event_ref)
{
	XDEBUG_DEFINE_FUNC(CATALOG_GetEventRef)
	XDATA xdata;

	xdata.data = (XUCHAR *)event_ref;
	xdata.length = sizeof(XLOCATOR_EVENT);
	return XCATALOG_GetPropData (cat_handle, prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FilterSortType(
            _in_ XCATHANDLE         cat_handle,
            _in_ XFILTER_FUNC_TYPE filter_type,
            _in_ XSORT_FUNC_TYPE   sort_type)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FilterSortType)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	XDEBUG_HIGH_REPORT_0(0u, "Stub function, start");
	return ret;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindFirstType (
            _in_  XCATHANDLE      cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _out_ XPROGHANDLE     *pProg_handle)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindFirstType)

	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;


	XDEBUG_ASSERT(cat_handle == db);
	sprintf (stmt_buf, 
		"SELECT E_XCATALOG_PROP_PROGRAM_HANDLE FROM ctlg LIMIT 1;"); 

    cb_param.cbCalled = 0;
    cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
            stat = X_ERROR;
    	}
        else {
            *pProg_handle = (XPROGHANDLE)tmp_prog_handle;
        }
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindNextType (
            _in_  XCATHANDLE      cat_handle,
            _in_  XSORT_FUNC_TYPE sort_type,
            _in_  XPROGHANDLE     prog_old,
            _out_ XPROGHANDLE     *pProg_new                                       )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindNextType)

    XSTATUS stat = X_OK;
    QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;
    
    XDEBUG_ASSERT(cat_handle == db);
    sprintf (stmt_buf, 
            "SELECT E_XCATALOG_PROP_PROGRAM_HANDLE FROM ctlg where \n"
      "rowid =(1 + (SELECT rowid FROM ctlg where E_XCATALOG_PROP_PROGRAM_HANDLE = %u));",
      prog_old); 

    cb_param.cbCalled = 0;
    cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
            stat = X_ERROR;
    	}
        else {
            *pProg_new = (XPROGHANDLE)tmp_prog_handle;
        }
	}
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XCATALOG_FindPrevType (XCATHANDLE cat_handle,
                                       XSORT_FUNC_TYPE sort_type,
                                       XPROGHANDLE prog_old,
                                       XPROGHANDLE *pProg_new                    )
{
	XDEBUG_DEFINE_FUNC(XCATALOG_FindPrevType)
        
    XSTATUS stat = X_OK;
    QUERY_CB_NUMBER_PARAM cb_param;
    
    XDEBUG_ASSERT(cat_handle == db);
    sprintf (stmt_buf, 
            "SELECT E_XCATALOG_PROP_PROGRAM_HANDLE FROM ctlg where \n"
      "rowid =((SELECT rowid FROM ctlg where E_XCATALOG_PROP_PROGRAM_HANDLE = %u) - 1);",
      prog_old); 
    
    cb_param.cbCalled = 0;
    cb_param.pReturnValue = (long*)pProg_new;
    
    stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
    if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
            stat = X_ERROR;
        }
    }
    return stat;
}

PUBFUNC XSTATUS XCATALOG_SetClient(_in_ XCATHANDLE catHandle, _in_ XCLIENT_ID clientId)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_SetClient)
	XSTATUS ret;
	memset(&ret, 0, sizeof(ret));
	return ret;
}

XSTATUS XCATALOG_ConvertDestIdToDestLocator(_in_ XULONG 	fgDestId,
    					    _out_ XLOCATOR 	*pFgDestLocator)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_ConvertDestIdToDestLocator)
	XSTATUS ret;

	memset(&ret, 0, sizeof(ret));

	/* Not implemented */
	XDEBUG_ASSERT(0);
	return ret;
}

/* Test-support functions */
/**************************/


PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetData (_in_ int 		   prog_handle,
					     _in_ XCATALOG_PROP    prop_num,
					     _in_ XDATA 	   *pData /* data to set */)
{
	XDEBUG_DEFINE_FUNC(SQLITE_XCATALOG_SIM_SetData)

	sqlite3_stmt *pStmt;
	XSTATUS stat = X_OK;
	int rc;
	sprintf (stmt_buf, "update ctlg set %s=(?) where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_XCATALOG_SIM_TYPE2STR_Xprop(prop_num), prog_handle); 
	rc = sqlite3_prepare(db,	/* Database handle */
		stmt_buf,				/* SQL statement, UTF-8 encoded */
		-1,						/* If >= zero, then stmt is read up to the first null terminator */
		&pStmt,					/* OUT: Statement handle */
		0						/* OUT: Pointer to unused portion of zSql */
		);
    if( rc ){
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }
	
	rc = sqlite3_bind_blob(pStmt, 1 /* index of wildcard '?' */, pData->data, pData->length, SQLITE_TRANSIENT);
    if( rc ){
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }

	rc = less_goofy_sqlite3_step(pStmt);
	if (rc != SQLITE_DONE)
	{
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
	}

	rc = sqlite3_finalize(pStmt);
    if( rc ){
		XDEBUG_ERROR_1(0u, "SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }

	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(CTLG_PARTIAL_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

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
	XDEBUG_ASSERT(db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (stmt_buf, "insert into ctlg ( \n"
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
	pEntry->record_state, fg_dest_id, record_status,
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

	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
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
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}


/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPartialEntry(CTLG_PARTIAL_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

	int duration_extended = 0;
	int event_status= E_XEVENT_STAT_RECORD;
	//int record_state=E_RECORD_STATE_BODY; 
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
	XDEBUG_ASSERT(db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (stmt_buf, "insert into ctlg ( \n"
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
	pEntry->record_state, fg_dest_id, record_status,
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


	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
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
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetRecordingEntry(CTLG_RECORDING_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

	int duration_extended = 0;
	int event_status= E_XEVENT_STAT_RECORD;
	//int record_state=E_RECORD_STATE_BODY; 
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
	XDEBUG_ASSERT(db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (stmt_buf, "insert into ctlg ( \n"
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
	pEntry->record_state, fg_dest_id, record_status,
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


	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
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
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPvodEntry(CTLG_PARTIAL_ENTRY *pEntry)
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
	XDEBUG_ASSERT(db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (stmt_buf, "insert into ctlg ( \n"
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
	pEntry->record_state, fg_dest_id, record_status,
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


	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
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
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}


PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetCDLEntry(CDL_PARTIAL_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

	int start_time = 0;
	int duration_extended = 0;
	int duration = 0;
	int event_status= 0;
	//int record_state=E_RECORD_STATE_BODY; 
	int	fg_dest_id=1;
	int	record_status=0;
	int	record_state=0;
	int	planner_flags=0;
	int	temp=0;
	int playing=0;
	int strategy_foreground=0;
	int strategy_remind=0 ;
	int keep= 0;
	int temp_background=0 ;
	int strategy_recored=0 ;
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
	int program_size_kb=pEntry->size ;
	int disk_quota_id=1; 
	int booking_client_id= 0;
	int booking_type=0 ; 
	int xpush_priority= 0; 
	int remind_status=0 ;
	int remaining_prog_size=0;
	int conflict_info_available=1; 
	int schedule_info_available = 1;
	int conflict_marked_deleted=0;
	int	is_cimp = 1;
	int channel_id;
	int is_quota_reserved = 0;
	/* set prog id the same as prog_handle same as channel_id*/
	channel_id = (int)pEntry->prog_id;
	XDEBUG_ASSERT(db != NULL);

	
	/* Insert numeric values as regular statement */
	sprintf (stmt_buf, "insert into ctlg ( \n"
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
	"E_XCATALOG_PROP_IS_QUOTA_RESERVED, \n"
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
	pEntry->prog_id, pEntry->prog_handle, start_time,
	duration, duration_extended, event_status, 
	record_state, fg_dest_id, record_status,
	planner_flags, temp, playing,
	strategy_foreground, strategy_remind, keep,
	temp_background, strategy_recored, is_in_pvod_expiry,
	disappeared, is_deleted, copy, viewed,
	ippv, oppv, ca_viewed, manual_record,  review_buffer,
	save_from_rb, strategy_series, rb_last_save_point,
	record_time, duration_real, program_size_kb,
	disk_quota_id, channel_id, booking_client_id,
	booking_type, xpush_priority, remind_status,
	remaining_prog_size, conflict_info_available, schedule_info_available,
	is_cimp,pEntry->size, is_quota_reserved, conflict_marked_deleted,
    0, 0, 0, 0, 0, 0, "TITLE_UNAVAILABLE", "SYNOPSIS_UNAVAILABLE");

	printf(stmt_buf);
	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_id, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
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
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_id, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

/* Insert an entry into the catalog */
PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetEntry(_in_ CTLG_ENTRY *pEntry)
{
	XSTATUS stat;

	XDATA xdata;

	XDEBUG_ASSERT(db != NULL);

	/* Insert numeric values as regular statement */
	sprintf (stmt_buf, "insert into ctlg ( \n"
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

	stat = exec_stmt(stmt_buf);	
	
	/* Handle locators */
	if (stat == X_OK)
	{
		xdata.data = (XUCHAR*)pEntry->p_fg_dest_xlocator;
		xdata.length = sizeof(XLOCATOR);
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		xdata.data = (XUCHAR*)pEntry->p_locator_event;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = SQLITE_XCATALOG_SIM_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_RemoveEntry(_in_ int prog_id)
{
	sprintf (stmt_buf, "delete from ctlg where E_XCATALOG_PROP_PROGRAM_ID='%u';", prog_id);
	return exec_stmt(stmt_buf);	
}

PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_SetPropNumber(_in_  XPROGHANDLE 	prog_handle,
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

	sprintf (stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		SQLITE_XCATALOG_SIM_TYPE2STR_Xprop(prop_num), val, prog_handle); 

	stat = exec_stmt(stmt_buf);                

	return stat;	
}

PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_FindById (_out_ XPROGHANDLE    *pProg_handle,
                                   	      _in_  XPROGRAM_ID    id)
{

	*pProg_handle = (XPROGHANDLE)id;
	return X_OK;
}

PUBFUNC XSTATUS SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(_out_ XCATHANDLE *pCat_handle)
{
	*pCat_handle = db;
	return X_OK;
}

PUBFUNC void SQLITE_XCATALOG_SIM_Init(void)
{
	ctlg_lock_count = 0;
	quotaFreeCallback = NULL;
	quotaReserveCallback = NULL;
}

PUBFUNC	XSTATUS SQLITE_XCATALOG_SIM_RegisterQuotaNfyCallback(_in_ QUOTA_FREE_SPACE_CALLBACK	free_callback,
							     _in_ QUOTA_RESERVE_SPACE_CALLBACK	reserve_callback)
{
	quotaFreeCallback = free_callback;
	quotaReserveCallback = reserve_callback;	
	return X_OK;
}

PUBFUNC XSTATUS XCATALOG_GetNumItems( _in_  XCATHANDLE cat_handle,
                                     _out_ XULONG     *pNumEntries)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetNumItems)

    XSTATUS stat = X_OK;
    QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;
    
    XDEBUG_ASSERT(cat_handle == db);
    sprintf (stmt_buf,  "SELECT COUNT(E_XCATALOG_PROP_PROGRAM_ID) from ctlg;");

	cb_param.cbCalled = 0;
    cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
            stat = X_ERROR;
    	}
        else {
            *pNumEntries = (XPROGHANDLE)tmp_prog_handle;
        }
	}
    return stat;	
}
PUBFUNC XSTATUS XCATALOG_GetItem( _in_  XCATHANDLE     cat_handle,
                                 _out_ XPROGHANDLE *pProg_handle                 /* \XRPC OUT */ ,
                                 _in_  XULONG         item_index)
{
	XDEBUG_DEFINE_FUNC(XCATALOG_GetItem)

    XSTATUS stat = X_OK;
    QUERY_CB_NUMBER_PARAM cb_param;
    XULONG  tmp_prog_handle;
    
    XDEBUG_ASSERT(cat_handle == db);
    sprintf (stmt_buf, 
            "SELECT E_XCATALOG_PROP_PROGRAM_HANDLE FROM ctlg where rowid = %u;", item_index);

	cb_param.cbCalled = 0;
    cb_param.pReturnValue = &tmp_prog_handle;

	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if (stat == X_OK)     {   
        if (cb_param.cbCalled != 1) {
            XDEBUG_ERROR_1(0u, "Failed query %s\n", stmt_buf);
            stat = X_ERROR;
    	}
        else {
            *pProg_handle = (XPROGHANDLE)tmp_prog_handle;
        }
	}
    return stat;

}