/*****************************************************************************\
	Copyright (C) 2003  : NDS Ltd.

	P R O P R I E T A R Y        C O N F I D E N T I A L


	The copyright of this document is vested in NDS Ltd. without whose prior
	written permission its contents must not be published,adapted
	or reproduced in any form or disclosed or issued to any third party.

	===========================================================================
	\Implementation details:

	===========================================================================
	
	  General stubs for checking RCM on LabRat on a Fusion based tree

\*****************************************************************************/


/*****************************************************************************\
	\Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <assert.h>
#include <time.h>
#include <stdlib.h>
#include <sqlite3.h>
//#include <malloc.h>

/* project include files */
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "xt_t048.h"
#include "tdate.h"
#include "xtv1_037.h"
#include "port2posix.h"
#include "alarm.h"
#include "x37_psched.h"

#include "xinfo.h"
#include "ctlg.h"
#include "xtvser_used_by_rcm.h"
#include "rcm.h"
#include "rcm_common.h"
#include "project_stubs.h"

#include "diskprint.h"

XDEBUG_DEFINE_FILE_INFO(E_RCM_FILE_ID_LAST_FW_FILE+1, "labrat_simulators");
#define _FILE_NAME_		"labrat_simulators"

//#define WITH_SIM	1
#define WITHOUT_SIM 

#ifdef  WITHOUT_SIM
#define SIM_XCATALOG_Open XCATALOG_Open
#define SIM_XCATALOG_Close XCATALOG_Close
#define SIM_XCATALOG_Lock XCATALOG_Lock 
#define SIM_XCATALOG_Unlock XCATALOG_Unlock 
#define SIM_XCATALOG_GetIndex XCATALOG_GetIndex 
#define SIM_XCATALOG_SetClient XCATALOG_SetClient
#define SIM_XCATALOG_GetClient XCATALOG_GetClient
#define SIM_XCATALOG_GetNumItems XCATALOG_GetNumItems
#define SIM_XCATALOG_GetItem XCATALOG_GetItem 
#define SIM_XCATALOG_FindById XCATALOG_FindById 
#define SIM_XCATALOG_GetPropertyInfo XCATALOG_GetPropertyInfo
#define SIM_XCATALOG_SetPropData  XCATALOG_SetPropData
#define SIM_XCATALOG_SetPropString XCATALOG_SetPropString
#define SIM_XCATALOG_SetPropNumber XCATALOG_SetPropNumber
#define SIM_XCATALOG_SetPropBool XCATALOG_SetPropBool
#define SIM_XCATALOG_GetPropData XCATALOG_GetPropData 
#define SIM_XCATALOG_GetPropString XCATALOG_GetPropString 
#define SIM_XCATALOG_GetPropNumber XCATALOG_GetPropNumber 
#define SIM_XCATALOG_GetPropBool XCATALOG_GetPropBool 
#define SIM_XCATALOG_GetProgramId XCATALOG_GetProgramId
#define SIM_XCATALOG_GetApproxRemainProgSize XCATALOG_GetApproxRemainProgSize

#define SIM_CATALOG_GetEventRef 	CATALOG_GetEventRef
	
#define SIM_XQUOTA_IsRecordingAllowed XQUOTA_IsRecordingAllowed
#define SIM_XQUOTA_GetMaxSizeInKB XQUOTA_GetMaxSizeInKB
#define SIM_XQUOTA_GetFreeSizeInKB XQUOTA_GetFreeSizeInKB
#define SIM_XQUOTA_GetUsedSizeInKB XQUOTA_GetUsedSizeInKB
#define SIM_XQUOTA_GetMaxSizeInSeconds XQUOTA_GetMaxSizeInSeconds
#define SIM_XQUOTA_GetFreeSizeInSeconds XQUOTA_GetFreeSizeInSeconds
#define SIM_XQUOTA_GetUsedSizeInSeconds XQUOTA_GetUsedSizeInSeconds
#define SIM_XQUOTA_IsPresent XQUOTA_IsPresent
#define SIM_XQUOTA_GetLimitPerProgram XQUOTA_GetLimitPerProgram
#define SIM_XQUOTA_GetWarningLimit XQUOTA_GetWarningLimit

#define SIM_XSETUP_GetMinimumRecordingDiskSize XSETUP_GetMinimumRecordingDiskSize
#define SIM_XSETUP_GetDeletionMode XSETUP_GetDeletionMode

#define SIM_XTVServicesMWSendMsg XTVServicesMWSendMsg

/*#define SIM_XCLIENT_SendNotification XCLIENT_SendNotification*/

#endif

/* TEMP!!!!!!!!!!!!!! UNTIL CTLG FIXES 37 INTERFERENCE */
#define E_XCATALOG_PROP_START_TIME_EXTENDED 1981
#define E_XCATALOG_PROP_DURATION_EXTENDED 1982

/* This variable is being update by calling MY_XQUOTA_SetFreeSizeInKB 
or when E_XCATALOG_PROP_CONFLICT_MARKED_DELETED is set */
static XULONG quotaFreeSizeKB[XQUOTA_MAX_QUOTAS];
/************************************************************************/
/* Forward declarations                                                 */
/************************************************************************/
PRVFUNC char *MY_TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP &
									E_XCATALOG_PROP_INTERNAL*/
							  const int prop_num );

typedef int (__cdecl *compare )(const void *elem1, const void *elem2 );
void qsort( void *base, size_t num, size_t width, compare compFunc)
{
	/* Bubble sort. Too bad Fusion's stdlib.h doesn't have qsort ... */
	char tmp[500]; /* arbitrary value */
	int elemI;
	int again;
	int index;

	for (again = 1; again;)
	{
		for (again = 0, elemI = 0, index = 0; index < (int)(num-1); elemI += width, ++index)
		{
			if (compFunc((void*)((int)base + elemI), (void*)((int)base + elemI + width)) > 0) 
			{
				memcpy(tmp, (void*)((int)base+elemI), width);
				memcpy((void*)((int)base+elemI), (void*)((int)base+elemI+width), width);
				memcpy((void*)((int)base+elemI+width), tmp, width);
				again = 1;
			}
		}
	}
}

/************************************************************************/
/* XCLIENT definitions													*/
/************************************************************************/
/* RCM, 2 EPGs and spare */
#define MAX_MY_CLIENTS (4) 

typedef struct _MY_XCLIENT {
	XUCHAR		*name;
	XCLIENT_ID  id;
	int			dest;
} MY_XCLIENT;

/* Generator for xclient ids */
static XCLIENT_ID client_id_gen = 1;
static MY_XCLIENT my_clients[MAX_MY_CLIENTS];
static int num_my_xclients = 0;

/* Global flag denoting whether assert is enabled or not */
static XBOOL is_assert_enabled = XTRUE; /* Default */

/************************************************************************/
/* Alarm functionality simulators                                       */
/************************************************************************/
#define MAX_ALARMS (10)

typedef struct _MY_ALARM_REL
{
	ALARM_REL	*alarm_rel;
	XULONG		alarm_set_time; /* Time in which alarm was set */
} MY_ALARM_REL; 


XULONG system_current_time_in_sec; /* Used in TDATE simulator therefore not a static variable */


static ALARM_ABS *abs_alarms[MAX_ALARMS];
static int num_abs_alarms = 0;

static MY_ALARM_REL rel_alarms[MAX_ALARMS];
static int num_rel_alarms = 0;

/* Global message, used to kill thread of RMG Message Queue. */
XUSHORT CANCEL_TASK = 1;

static  XULONG	TestNumber = 0;
static  XBOOL	in_init_stage = XTRUE;
/* Use in sending message simulation */
unsigned long task_handle = 0xffffffff;

XBOOL	first_init = XTRUE;

/* Forword decleration */
PUBFUNC void MSG_TASK_MessageLoop(_in_ void *data);

PUBFUNC XSTATUS ALARM_SetABS(ALARM_ABS *pTimer)
{
	XDEBUG_DEFINE_FUNC_INFO("ALARM_SetABS");

	SIM_XCATALOG_Lock(100);

	XDEBUG_ASSERT(num_abs_alarms < MAX_ALARMS);
	abs_alarms[num_abs_alarms] = pTimer;
	num_abs_alarms++;
	SIM_XCATALOG_Unlock(100);

	return X_OK;
}
PUBFUNC XSTATUS ALARM_ClearABS(ALARM_ABS *pTimer)
{
	int i;
	XSTATUS stat = X_ERROR;

	SIM_XCATALOG_Lock(100);

	for (i = 0; i < num_abs_alarms; ++i)
	{
		if (abs_alarms[i] == pTimer)
		{
			abs_alarms[i] = abs_alarms[num_abs_alarms - 1];
			num_abs_alarms--;
			stat = X_OK;
			break;
		}
	}
	SIM_XCATALOG_Unlock(100);

	return stat;
}


XSTATUS ALARM_SetREL(ALARM_REL *pTimer)
{
	XDEBUG_DEFINE_FUNC_INFO("ALARM_SetREL");

	SIM_XCATALOG_Lock(100);

	XDEBUG_ASSERT(num_rel_alarms < MAX_ALARMS);
	rel_alarms[num_rel_alarms].alarm_rel = pTimer;
	rel_alarms[num_rel_alarms].alarm_set_time = system_current_time_in_sec;
	num_rel_alarms++;
	
	SIM_XCATALOG_Unlock(100);
	return X_OK;
}
XSTATUS ALARM_ClearREL(ALARM_REL *pTimer)
{
	int i;
	XSTATUS stat = X_ERROR;
	
	SIM_XCATALOG_Lock(100);

	for (i = 0; i < num_rel_alarms; ++i)
	{
		if (rel_alarms[i].alarm_rel == pTimer)
		{
			rel_alarms[i] = rel_alarms[num_rel_alarms - 1];
			num_rel_alarms--;
			stat = X_OK;
			break;
		}
	}
	SIM_XCATALOG_Unlock(100);

	return stat;
}


/************************************************************************/
/* Time functionality simulators                                        */
/************************************************************************/


/* Triggers alarms based on the variable system_current_time_in_sec */
static void triggerAlarms(void)
{
	XDEBUG_DEFINE_FUNC_INFO("triggerAlarms");
	int i;
	XTIME current_time;
	XTIME rel_alarm_time;

	ALARM_ABS *abs_alarm;
	MY_ALARM_REL rel_alarm;

	current_time.time = system_current_time_in_sec;
	current_time.milli = 0;

	/* Trigger abs alarms */
	i = 0;
	while (i < num_abs_alarms)
	{
		if ( (TDATE_Compare(abs_alarms[i]->time, current_time)) <= 0 )
		{
			abs_alarm = abs_alarms[i];

			/* Timer has expired - trigger it */
			XDEBUG_ASSERT (abs_alarm->timer_proc(abs_alarm) == X_OK);
			/* Remove timer if it was not revoked by callback - advance to next timer */
			if (abs_alarm == abs_alarms[i])
			{
				abs_alarms[i] = abs_alarms[num_abs_alarms - 1];
				--num_abs_alarms;
			}
		}
		else
		{
			/* Advance to next timer */
			i++;
		}
	}

	/* Trigger rel alarms */
	i = 0;
	while (i < num_rel_alarms)
	{
		rel_alarm_time.time = rel_alarms[i].alarm_set_time;
		rel_alarm_time.milli = rel_alarms[i].alarm_rel->milli;

		if ( (TDATE_Compare(rel_alarm_time, current_time)) < 0 )
		{
			rel_alarm = rel_alarms[i];

			/* Timer has expired - trigger it */
			XDEBUG_ASSERT (rel_alarm.alarm_rel->timer_proc(rel_alarm.alarm_rel) == X_OK);
			/* Remove timer if it was not revoked by callback - advance to next timer */
			if (rel_alarm.alarm_rel == rel_alarms[i].alarm_rel)
			{
				rel_alarms[i] = rel_alarms[num_rel_alarms - 1];
				--num_rel_alarms;
			}
		}
		else
		{
			/* Advance to next timer */
			i++;
		}
	}
}


PUBFUNC XSTATUS MY_TIME_SetClock(XULONG current_time_in_sec)
{
	XDEBUG_DEFINE_FUNC_INFO("MY_TIME_SetClock");
	
	XDEBUG_TRACE1_1("Time in seconds %d", current_time_in_sec);

	SIM_XCATALOG_Lock(100);
	system_current_time_in_sec = current_time_in_sec;
	triggerAlarms();

	SIM_XCATALOG_Unlock(100);

	return X_OK;
}

PUBFUNC XSTATUS MY_TIME_AddMinute(void)
{
	SIM_XCATALOG_Lock(100);
	system_current_time_in_sec += 60;
	triggerAlarms();
	SIM_XCATALOG_Unlock(100);
	return X_OK;
}

PUBFUNC XSTATUS MY_TIME_AddHour(void)
{
	SIM_XCATALOG_Lock(100);
	system_current_time_in_sec += 60*60;
	triggerAlarms();
	SIM_XCATALOG_Unlock(100);
	return X_OK;
}

/************************************************************************/
/* CTLG stubs                                                           */
/************************************************************************/

/* _S_i_n_g_l_e_ Catalog database */
static sqlite3 *db = NULL;
static void * ctlg_sem = NULL;
static char stmt_buf[2000]; /* Buffer for SQL statements */
static int ctlg_lock_count = 0; /* Reference count for catalog lock to allow re-entrance */
static unsigned long locking_task_id;
static RCM_CLIENT rcm_client;
static RCM_CLIENT_HANDLE rcm_client_handle;

typedef struct _QUERY_CB_NUMBER_PARAM
{
	int	*pReturnValue;
	int cbCalled;
} QUERY_CB_NUMBER_PARAM;

/******************** Private XCATALOG Simulator stuff ***********************/


static XSTATUS exec_stmt(const char* stmt)

{
	XDEBUG_DEFINE_FUNC_INFO("exec_stmt");
	char *zErrMsg = 0;
	int rc;
	
	rc = sqlite3_exec(db, stmt, NULL, 0, &zErrMsg);
	if( rc!=SQLITE_OK ){
		XDEBUG_ERR1_1("SQL error: %s\n", zErrMsg);
		sqlite3_free(zErrMsg);
		return X_ERROR;
	}
	return X_OK;
}

static XSTATUS exec_stmt_cb(const char* stmt, int (*xCallback)(void*,int,char**,char**), void* cb_param)
{
	XDEBUG_DEFINE_FUNC_INFO("exec_stmt_cb");
	char *zErrMsg = 0;
	int rc;
	rc = sqlite3_exec(db, stmt, xCallback, cb_param, &zErrMsg);
	if( rc!=SQLITE_OK ){
		XDEBUG_ERR1_1("SQL error: %s\n", zErrMsg);
		sqlite3_free(zErrMsg);
		return X_ERROR;
	}
	return X_OK;
}

/* SQL query callback */
static int CB_GetPropNumberFromQueryResult(void *pVal, 
										int number_of_columns, 
										char *returned_values[], 
										char *returned_column_names[])
{
	QUERY_CB_NUMBER_PARAM *p_cb_param = (QUERY_CB_NUMBER_PARAM *)pVal;

	if(returned_values == NULL){
	    return SQLITE_ABORT;
	}

	if (number_of_columns != 1 )
		return SQLITE_ABORT;

	p_cb_param->cbCalled = 1;
	*(p_cb_param->pReturnValue) = atoi(returned_values[0]);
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


static XSTATUS MY_XCATALOG_SetData (_in_ int prog_handle,
									_in_ XCATALOG_PROP prop_num,
									_in_ XDATA *pData /* data to set */)
{
	XDEBUG_DEFINE_FUNC_INFO("MY_XCATALOG_SetData");

	sqlite3_stmt *pStmt;
	XSTATUS stat = X_OK;
	int rc;
	sprintf (stmt_buf, "update ctlg set %s=(?) where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		MY_TYPE2STR_Xprop(prop_num), prog_handle); 
	rc = sqlite3_prepare(db,	/* Database handle */
		stmt_buf,				/* SQL statement, UTF-8 encoded */
		-1,						/* If >= zero, then stmt is read up to the first null terminator */
		&pStmt,					/* OUT: Statement handle */
		0						/* OUT: Pointer to unused portion of zSql */
		);
    if( rc ){
		XDEBUG_ERR1_1("SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }
	
	rc = sqlite3_bind_blob(pStmt, 1 /* index of wildcard '?' */, pData->data, pData->length, SQLITE_TRANSIENT);
    if( rc ){
		XDEBUG_ERR1_1("SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }

	rc = less_goofy_sqlite3_step(pStmt);
	if (rc != SQLITE_DONE)
	{
		XDEBUG_ERR1_1("SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
	}

	rc = sqlite3_finalize(pStmt);
    if( rc ){
		XDEBUG_ERR1_1("SQL error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }

	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS MY_XCATALOG_SetPartialEntry(CTLG_PARTIAL_ENTRY *pEntry)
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
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u);",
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
	is_cimp, expected_size, disk_label, conflict_marked_deleted);

	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		XLOCATOR_EVENT	event_loc;
		XLOCATOR		loc;


		loc.type.event.channel_object_id = pEntry->prog_id; 
		loc.type.event.frequency_index = 3;
		loc.type.event.network = 1;
		loc.type.event.prog_object_id = pEntry->prog_id;
		loc.type.event.start_time = pEntry->start_time;
		loc.type.event.tag = 3;	

		stat = XMW_LOCATOR_EVENT_MakeFromLocator(&loc, &event_loc);

		xdata.data = (XUCHAR*)&event_loc;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS MY_XCATALOG_SetRecordingEntry(CTLG_RECORDING_ENTRY *pEntry)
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
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u);",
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
	is_cimp, expected_size, conflict_marked_deleted);

	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		XLOCATOR_EVENT	event_loc;
		XLOCATOR		loc;


		loc.type.event.channel_object_id = pEntry->channel_id; 
		loc.type.event.frequency_index = 3;
		loc.type.event.network = 1;
		loc.type.event.prog_object_id = pEntry->channel_id;
		loc.type.event.start_time = pEntry->start_time;
		loc.type.event.tag = 3;	

		stat = XMW_LOCATOR_EVENT_MakeFromLocator(&loc, &event_loc);

		xdata.data = (XUCHAR*)&event_loc;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

/**  @brief Insert a partial entry into the catalog
  @param[in, out] pEntry global to set (also returned as the out value)
*/
PUBFUNC XSTATUS MY_XCATALOG_SetPvodEntry(CTLG_PARTIAL_ENTRY *pEntry)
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
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u);",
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
	is_cimp, expected_size, conflict_marked_deleted);

	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		XLOCATOR_EVENT	event_loc;
		XLOCATOR		loc;


		loc.type.event.channel_object_id = pEntry->prog_id; 
		loc.type.event.frequency_index = 3;
		loc.type.event.network = 1;
		loc.type.event.prog_object_id = pEntry->prog_id;
		loc.type.event.start_time = pEntry->start_time;
		loc.type.event.tag = 3;	

		stat = XMW_LOCATOR_EVENT_MakeFromLocator(&loc, &event_loc);

		xdata.data = (XUCHAR*)&event_loc;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}


PUBFUNC XSTATUS MY_XCATALOG_SetCDLEntry(CDL_PARTIAL_ENTRY *pEntry)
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
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u);", 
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
	is_cimp,pEntry->size, is_quota_reserved, conflict_marked_deleted);
	printf(stmt_buf);
	stat = exec_stmt(stmt_buf);	
	/* Handle locators */
	if (stat == X_OK)
	{
		XLOCATOR	dest;
		stat = XMW_LOCATOR_MakeDecoder(1, &dest);
		xdata.data = (XUCHAR*)&dest;
		xdata.length = sizeof(XLOCATOR);
		stat = MY_XCATALOG_SetData(pEntry->prog_id, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		XLOCATOR_EVENT	event_loc;
		XLOCATOR		loc;


		loc.type.event.channel_object_id = pEntry->prog_id; 
		loc.type.event.frequency_index = 3;
		loc.type.event.network = 1;
		loc.type.event.prog_object_id = pEntry->prog_id;
		loc.type.event.start_time = 0;
		loc.type.event.tag = 3;	

		stat = XMW_LOCATOR_EVENT_MakeFromLocator(&loc, &event_loc);

		xdata.data = (XUCHAR*)&event_loc;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = MY_XCATALOG_SetData(pEntry->prog_id, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}

/* Insert an entry into the catalog */
PUBFUNC XSTATUS MY_XCATALOG_SetEntry(_in_ CTLG_ENTRY *pEntry)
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
	"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED) \n"
	" values (%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, \n"
	"%u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u, %u);", 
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
	pEntry->conflict_marked_deleted);

	stat = exec_stmt(stmt_buf);	
	
	/* Handle locators */
	if (stat == X_OK)
	{
		xdata.data = (XUCHAR*)pEntry->p_fg_dest_xlocator;
		xdata.length = sizeof(XLOCATOR);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR, &xdata);
	}
	if (stat == X_OK)
	{
		xdata.data = (XUCHAR*)pEntry->p_locator_event;
		xdata.length = sizeof(XLOCATOR_EVENT);
		stat = MY_XCATALOG_SetData(pEntry->prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
	}
	return stat;
}
PUBFUNC XSTATUS MY_XCATALOG_RemoveEntry(_in_ int prog_id)
{
	sprintf (stmt_buf, "delete from ctlg where E_XCATALOG_PROP_PROGRAM_ID='%u';", prog_id);
	return exec_stmt(stmt_buf);	
}

PUBFUNC	XSTATUS	MY_CancelJob(XRCM_JOB_HANDLE	job_handle,
							 RCM_CLIENT_INSTRUCTION_TYPE	instruction_type)
{

	XSTATUS			stat = X_OK;
	RCM_JOB_INFO	job_info;
	XPROGHANDLE		prog_handle;

	stat = RCM_GetJobInfo (job_handle, &job_info);
	XDEBUG_ASSERT(stat == X_OK);

	/* Release resources of job (tuner or/and OC ) */
	/* TBD Zachi: DO NOT RELEASE THE FIXED DISK */
	stat = RCM_BeginReleasing(job_handle, &job_info.assignment);
	stat = RCM_ResourcesReleased(job_handle, &job_info.assignment);

	switch (job_info.job_type) 
	{
	case E_RCM_JOB_TYPE_RECORDING:
				
		if ( (instruction_type & F_RCM_CLIENT_INSTRUCTION_TYPE_REMOVE_FROM_CATALOG) != 0)
		{
			stat = RCM_DestroyJob(job_handle);
		}
		else if ((instruction_type & F_RCM_CLIENT_INSTRUCTION_TYPE_MAKE_GHOST) != 0)
		{
			RCM_BATCH_UPDATE_HANDLE	batch_handle;
			/* Set the program as "ghost" in the CATALOG */
			stat = MY_XCATALOG_FindById(&prog_handle, job_info.specific_info.recording_info.prog_id);
				
			stat = RCM_BeginBatchUpdate(&batch_handle);
				
			stat = MY_XCATALOG_SetPropNumber_UpdateJob (prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, XFALSE);
			stat = MY_XCATALOG_SetPropNumber_UpdateJob (prog_handle, E_XCATALOG_PROP_STRATEGY_REMIND, XFALSE);
			stat = MY_XCATALOG_SetPropNumber_UpdateJob (prog_handle, E_XCATALOG_PROP_SHOW_ITEM, (XULONG) XFALSE);		

			stat = RCM_EndBatchUpdate(batch_handle);
			
		}
	
		break; /* case E_RCM_JOB_TYPE_RECORDING */
		
	case E_RCM_JOB_TYPE_LIVE:
		stat = RCM_DestroyJob(job_handle);
		break;
	default:
		break;
	} /* switch */
	
	return stat;
}


PUBFUNC	XSTATUS	MY_StopRecording(XRCM_JOB_HANDLE	job_handle,
								 XBOOL				retain_fixed_disk,
								 XBOOL				is_user_cancellation)
{

	XSTATUS			stat = X_OK;
	RCM_JOB_INFO	job_info;
	int i;
	int j;
	RCM_BATCH_UPDATE_HANDLE	batch_handle;
	XPROGHANDLE		prog_handle;
	int rec_state;

	stat = RCM_GetJobInfo (job_handle, &job_info);
	XDEBUG_ASSERT(stat == X_OK);
	XDEBUG_ASSERT(job_info.job_type == E_RCM_JOB_TYPE_RECORDING);


	/* Mark job's internal record status as "recorded" */
	if (X_OK == stat)
	{
		stat = MY_XCATALOG_FindById(&prog_handle, job_info.specific_info.recording_info.prog_id);
	}
	if (X_OK == stat)
	{
		stat = SIM_XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_RECORD_STATE, &rec_state);
	}

	if (X_OK == stat)
	{
		stat = RCM_BeginBatchUpdate(&batch_handle);
	}

	if (X_OK == stat)
	{
		/* Jobs canceled by the user or after SGT are not resumed automatically by the STB */
		if ((is_user_cancellation == XTRUE) || (rec_state == E_RECORD_STATE_BODY || rec_state == E_RECORD_STATE_EGT))
		{
			stat = MY_XCATALOG_SetPropNumber_UpdateJob (prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_RECORDED);
		}
		else
		{
			stat = MY_XCATALOG_SetPropNumber_UpdateJob (prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, E_INTERNAL_REC_TO_RECORD);
		}
	}	

	if (X_OK == stat)
	{
		stat = RCM_EndBatchUpdate(batch_handle);
	}

	/* Release resources. Remove fixed disk so that it is not released */
	
	if (retain_fixed_disk)
	{
		for (i = 0; i < job_info.assignment.num_assignments; ++i)
		{
			if (F_RCM_RESOURCE_TYPE_DISK == job_info.assignment.resource_assignments[i].resource_identifier.resource_type)
			{
				j = 0;
				while (j < job_info.assignment.resource_assignments[i].num_uses)
				{
					if (E_RCM_USE_TYPE_DISK_SPACE == job_info.assignment.resource_assignments[i].use_assignments[j].resource_use.use_type)
					{	
						/* Replace fixed disk with last use and decrease number of uses by 1 */
						job_info.assignment.resource_assignments[i].use_assignments[j] = 
							job_info.assignment.resource_assignments[i].use_assignments[job_info.assignment.resource_assignments[i].num_uses - 1];
						job_info.assignment.resource_assignments[i].num_uses--;
						break; /* Out of while */
					}
				}
			}
		}
	}

	stat = RCM_BeginReleasing(job_handle, &job_info.assignment);
	if (X_OK == stat)
	{
		stat = RCM_ResourcesReleased(job_handle, &job_info.assignment);
	}

	return stat;
}

/******************** Public XCATALOG Simulator stuff ***********************/
PUBFUNC XSTATUS SIM_XCATALOG_Open ( _in_out_ XCATHANDLE *pCat_handle,
							   _in_ XUCHAR *cat_name)
{
	XDEBUG_DEFINE_FUNC_INFO("SIM_XCATALOG_Open");

	XSTATUS stat = X_OK;
	char *zErrMsg = 0;
	int rc;
	int j;
	const char * ctlg_create_stmt = 
		"drop table if exists ctlg; \n"
		"create table ctlg(E_XCATALOG_PROP_PROGRAM_ID	INTEGER , \n"
		"E_XCATALOG_PROP_PROGRAM_HANDLE				INTEGER PRIMARY KEY, \n"
		"E_XCATALOG_PROP_START_TIME					INTEGER, \n"
		"E_XCATALOG_PROP_DURATION					INTEGER, \n"
		"E_XCATALOG_PROP_DURATION_EXTENDED			INTEGER, \n"
		"E_XCATALOG_PROP_EVENT_STATUS				INTEGER, \n"
		"E_XCATALOG_PROP_RECORD_STATE				INTEGER, \n"
		"E_XCATALOG_PROP_FG_DEST_ID					INTEGER, \n"
		"E_XCATALOG_PROP_INTERNAL_RECORD_STATUS		INTEGER, \n"
		"E_XCATALOG_PROP_PLANNER_FLAGS				INTEGER, \n"
		"E_XCATALOG_PROP_TEMP						INTEGER, \n"
		"E_XCATALOG_PROP_PLAYING					INTEGER, \n"
		"E_XCATALOG_PROP_STRATEGY_FOREGROUND		INTEGER, \n"
		"E_XCATALOG_PROP_STRATEGY_REMIND			INTEGER, \n"
		"E_XCATALOG_PROP_KEEP						INTEGER, \n"
		"E_XCATALOG_PROP_IS_TEMP_BACKGROUND			INTEGER, \n"
		"E_XCATALOG_PROP_STRATEGY_RECORD			INTEGER, \n"
		"E_XCATALOG_PROP_IS_IN_PVOD_EXPIRY_WINDOW	INTEGER, \n"
		"E_XCATALOG_PROP_DISAPPEARED				INTEGER, \n"
		"E_XCATALOG_PROP_IS_DELETED					INTEGER, \n"
		"E_XCATALOG_PROP_COPY						INTEGER, \n"
		"E_XCATALOG_PROP_VIEWED						INTEGER, \n"
		"E_XCATALOG_PROP_IPPV						INTEGER, \n"
		"E_XCATALOG_PROP_OPPV						INTEGER, \n"
		"E_XCATALOG_PROP_CA_VIEWED					INTEGER, \n"
		"E_XCATALOG_PROP_MANUAL_RECORD				INTEGER, \n"
		"E_XCATALOG_PROP_REVIEW_BUFFER				INTEGER, \n"
		"E_XCATALOG_PROP_SAVE_FROM_RB				INTEGER, \n"
		"E_XCATALOG_PROP_STRATEGY_SERIES			INTEGER, \n"
		"E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT	INTEGER, \n"
		"E_XCATALOG_PROP_RECORD_TIME				INTEGER, \n"
		"E_XCATALOG_PROP_DURATION_REAL				INTEGER, \n"
		"E_XCATALOG_PROP_PROGRAM_SIZE_KB			INTEGER, \n"
		"E_XCATALOG_PROP_DISK_QUOTA_ID				INTEGER, \n"
		"E_XCATALOG_PROP_LOGICAL_CHANNEL			INTEGER, \n"
		"E_XCATALOG_PROP_BOOKING_CLIENT_ID			INTEGER, \n"	
		"E_XCATALOG_PROP_BOOKING_TYPE				INTEGER, \n"
		"E_XCATALOG_PROP_XPUSH_PRIORITY				INTEGER, \n"
		"E_XCATALOG_PROP_INTERNAL_REMIND_STATUS		INTEGER, \n"
		"E_XCATALOG_PROP_FG_DEST_XLOCATOR			BLOB, \n"	
		"E_XCATALOG_PROP_LOCATOR_EVENT				BLOB, \n"
		"E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB		INTEGER, \n"
		"E_XCATALOG_PROP_CONFLICT_INFO_AVAILABLE	INTEGER, \n"
		"E_XCATALOG_PROP_SCHEDULE_INFO_AVAILABLE	INTEGER, \n"
		"E_XCATALOG_PROP_DISK_LABEL					INTEGER, \n"
		"E_XCATALOG_PROP_CONFLICT_MARKED_DELETED	INTEGER, \n"	
		"E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB				INTEGER, \n"
		"E_XCATALOG_PROP_STRATEGY_CIMP						INTEGER, \n"
		"E_XCATALOG_PROP_IS_QUOTA_RESERVED			INTEGER \n"
		");"
		;

	j = sprintf (stmt_buf, "/NDS/"); 
	j += sprintf (stmt_buf + j, cat_name);

	rc = sqlite3_init();
	if( rc ){
		fprintf(stderr, "Can't init sqlite3: %s\n", sqlite3_errmsg(db));
		sqlite3_close(db);
		return X_ERROR;
	}
	
	rc = sqlite3_open((const char*)stmt_buf, &db);
	if( rc ){
		XDEBUG_ERR1_1("Can't open database: %s\n", sqlite3_errmsg(db));
		sqlite3_close(db);
		return X_ERROR;
	}
	stat= exec_stmt(ctlg_create_stmt);
	if (stat == X_OK)
	{
		/* Set return value and create semaphore */
		*pCat_handle = db;
		stat= exec_stmt("CREATE INDEX INDEXATION ON ctlg(E_XCATALOG_PROP_PROGRAM_ID)");
	}



	return stat;
}

/* @brief Closes a catalog */
PUBFUNC XSTATUS SIM_XCATALOG_Close ( _in_ XCATHANDLE cat_handle)
{
	XDEBUG_ASSERT(cat_handle == db);
	sqlite3_close(cat_handle);
	return X_OK;
}


PUBFUNC XSTATUS SIM_XCATALOG_Lock ( _in_ XCATHANDLE cat_handle)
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

PUBFUNC XSTATUS SIM_XCATALOG_Unlock (_in_ XCATHANDLE cat_handle)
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

XSTATUS SIM_XCATALOG_SetPropBool (
	   		_in_  XCATHANDLE     cat_handle,
			_in_  int			 prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XBOOL          val)
{
	XULONG					prog_size;
	XULONG					quota_id;
	
	XDEBUG_ASSERT(cat_handle == db);
	sprintf (stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		MY_TYPE2STR_Xprop(prop_num), val, prog_handle); 

		/* If the property is E_XCATALOG_PROP_CONFLICT_MARKED_DELETED update the free size of teh quota */
	if ( prop_num == E_XCATALOG_PROP_CONFLICT_MARKED_DELETED)
	{
		SIM_XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_DISK_QUOTA_ID, &quota_id);
		if ( quota_id == XQUOTA_ID_USER)
		{
			SIM_XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_PROGRAM_SIZE_KB, &prog_size);
			quotaFreeSizeKB[XQUOTA_ID_USER] += prog_size;
		}	

	}	
	else if ( prop_num == E_XCATALOG_PROP_IS_QUOTA_RESERVED)
	{
		SIM_XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB, &prog_size);
		if ( val == XTRUE)
		{
			quotaFreeSizeKB[XQUOTA_ID_USER] -= prog_size;	
		}
		else
		{
			quotaFreeSizeKB[XQUOTA_ID_USER] += prog_size;	
		}
	}	
	
	return exec_stmt(stmt_buf);	
}

PUBFUNC XSTATUS MY_XCATALOG_SetPropNumber(
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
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
		MY_TYPE2STR_Xprop(prop_num), val, prog_handle); 

	stat = exec_stmt(stmt_buf);                

	return stat;	
}

PUBFUNC XSTATUS MY_XCATALOG_SetPropNumber_UpdateJob_In_Batch (
			_in_  XPROGHANDLE prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XULONG          val,
			_in_  RCM_BATCH_UPDATE_HANDLE	batch_handle)
{
	XSTATUS	stat = X_OK;
	XRCM_JOB_HANDLE			job;

	RCM_JOB_UPDATE_INFO		info;
	XPROGRAM_ID				prog_id;

	sprintf (stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		MY_TYPE2STR_Xprop(prop_num), val, prog_handle); 

	stat = exec_stmt(stmt_buf);
	
	/* In order to save calls for beginBatchUpdate - RCM_Update - EndBatchUpdate
	We call to this functions immediately after the setProp is called*/

	stat = XCATALOG_GetProgramId(db, prog_handle, &prog_id);

	stat = XRCM_GetRecordJobByProgId(prog_id, &job);
	if (X_OK == stat)
	{
		info.specific_info.xcatalog_prop = prop_num;
		info.type = E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED;

		stat = RCM_UpdateJob(batch_handle, job, &info);
	}

	return stat;	
}

PUBFUNC XSTATUS MY_XCATALOG_SetPropNumber_UpdateJob (
			_in_  XPROGHANDLE	prog_handle,
			_in_  XCATALOG_PROP prop_num,
   			_in_  XULONG          val)
{
	XSTATUS	stat = X_OK;
	XRCM_JOB_HANDLE			job;
	RCM_BATCH_UPDATE_HANDLE	batch_handle;

	RCM_JOB_UPDATE_INFO		info;
	XPROGRAM_ID				prog_id;

	sprintf (stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		MY_TYPE2STR_Xprop(prop_num), val, prog_handle); 

	stat = exec_stmt(stmt_buf);
	if (X_OK == stat)	
	{
		/* In order to save calls for beginBatchUpdate - RCM_Update - EndBatchUpdate
		We call to this functions immediately after the setProp is called*/

		stat = XCATALOG_GetProgramId(db, prog_handle, &prog_id);
		stat = XRCM_GetRecordJobByProgId(prog_id, &job);
	}
	if (X_OK == stat)
	{
		stat = RCM_BeginBatchUpdate(&batch_handle);
	}
	if (X_OK == stat)
	{
		info.specific_info.xcatalog_prop = prop_num;
		info.type = E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED;

		stat = RCM_UpdateJob(batch_handle, job, &info);
	}
	if (X_OK == stat)
	{
		stat = RCM_EndBatchUpdate(batch_handle);
	}                  
	return stat;	
}




PUBFUNC XSTATUS SIM_XCATALOG_GetPropNumber(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _out_ XULONG         *pVal)
{
	XDEBUG_DEFINE_FUNC_INFO("SIM_XCATALOG_GetPropNumber");

	XSTATUS stat = X_OK;
	int		*ptr;
	QUERY_CB_NUMBER_PARAM cb_param;
	XDEBUG_ASSERT(cat_handle == db);


	cb_param.cbCalled = 0;
	cb_param.pReturnValue = pVal;

	sprintf (stmt_buf, 
		"select %s from ctlg \
		 where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		MY_TYPE2STR_Xprop(prop_num), prog_handle); 

	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if ( (stat == X_OK) && (cb_param.cbCalled != 1) )
	{
		XDEBUG_ERR1_1("Failed query %s\n", stmt_buf);
		stat = X_ERROR;
	}
	return stat;
}

PUBFUNC XSTATUS SIM_XCATALOG_GetPropBool (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE prog_handle,
		_in_  XCATALOG_PROP prop_num,
		_out_ XBOOL          *pVal)
{
	return SIM_XCATALOG_GetPropNumber(cat_handle, prog_handle, prop_num, pVal);
}

PUBFUNC XSTATUS SIM_XCATALOG_GetProgramId (
		_in_  XCATHANDLE     cat_handle,
		_in_  XPROGHANDLE	 prog_handle,
		_in_  XPROGRAM_ID	 *p_prog_id)
{
	return SIM_XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_PROGRAM_ID, p_prog_id);
}

PUBFUNC XSTATUS SIM_XCATALOG_GetPropertyInfo (
            _in_  XCATHANDLE             cat_handle,
								_in_ XCATALOG_PROP prop_num,
					 _out_ XUSHORT *pNum_items,
					 _out_ XPROP_TYPE *pProp_type)
{
	XSTATUS stat = X_ERROR;


	switch (prop_num)
	{
	case E_XCATALOG_PROP_PROGRAM_ID:
	case E_XCATALOG_PROP_START_TIME:
	case E_XCATALOG_PROP_DURATION_EXTENDED:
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



PUBFUNC XSTATUS MY_XCATALOG_FindById (
                                   _out_ XPROGHANDLE *pProg_handle,
                                   _in_  XPROGRAM_ID    id)
{

	*pProg_handle = (XPROGHANDLE)id;
	return X_OK;
}


PUBFUNC XSTATUS SIM_XCATALOG_FindById ( _in_  XCATHANDLE     cat_handle,
                                   _out_ XPROGHANDLE *pProg_handle,
                                   _in_  XPROGRAM_ID    id)
{
	XDEBUG_DEFINE_FUNC_INFO("SIM_XCATALOG_FindById");
	XSTATUS stat = X_OK;
	QUERY_CB_NUMBER_PARAM cb_param;


	XDEBUG_ASSERT(cat_handle == db);
	sprintf (stmt_buf, 
		"select E_XCATALOG_PROP_PROGRAM_HANDLE from ctlg \
		 where E_XCATALOG_PROP_PROGRAM_ID='%u';", id); 
	cb_param.cbCalled = 0;
	cb_param.pReturnValue = pProg_handle;
	stat = exec_stmt_cb(stmt_buf, CB_GetPropNumberFromQueryResult, &cb_param);
	if ( (stat == X_OK) && (cb_param.cbCalled != 1) )
	{
		XDEBUG_ERR1_1("Failed query %s\n", stmt_buf);
		stat = X_ERROR;
	}
	return stat;
}
/* This function take the duration and return the prog size according to the formula
(which is NOI accurate it is only for testing) 1 second == 100KB */
PUBFUNC XSTATUS SIM_XCATALOG_GetApproxRemainProgSize (XCATHANDLE cat_handle,
												  XPROGHANDLE prog_handle,
												  XULONG *size)
{
	XDEBUG_DEFINE_FUNC_INFO("SIM_XCATALOG_GetApproxRemainProgSize");
	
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
		XDEBUG_ERR1_1("Failed query %s\n", stmt_buf);
		stat = X_ERROR;
	}
	return stat;
}


PUBFUNC XSTATUS SIM_XCATALOG_GetPropData(
            _in_  XCATHANDLE     cat_handle,
            _in_  XPROGHANDLE prog_handle,
            _in_  XCATALOG_PROP prop_num,
            _in_out_ XDATA          *pData)
{
	XDEBUG_DEFINE_FUNC_INFO("SIM_XCATALOG_GetPropData");

	sqlite3_stmt *pStmt;
	int rc;

	if (prop_num == E_XCATALOG_PROP_DISK_LABEL) {
		sprintf(pData->data,"disk1");
		pData->length = 5;
		return X_OK;
	}

	sprintf (stmt_buf, "select %s from ctlg where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';", 
		MY_TYPE2STR_Xprop(prop_num) ,prog_handle); 
	rc = sqlite3_prepare(db,	/* Database handle */
		stmt_buf,				/* SQL statement, UTF-8 encoded */
		-1,						/* If >= zero, then stmt is read up to the first null terminator */
		&pStmt,					/* OUT: Statement handle */
		0						/* OUT: Pointer to unused portion of zSql */
		);
    if( rc ){
		XDEBUG_ERR1_1("Error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }
	
	rc = less_goofy_sqlite3_step(pStmt);
	if (rc != SQLITE_ROW)
	{
		XDEBUG_ERR1_1("Error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
	}

	memcpy (pData->data, sqlite3_column_blob(pStmt, 0), pData->length);

	rc = sqlite3_finalize(pStmt);
    if( rc ){
		XDEBUG_ERR1_1("Error: %s\n", sqlite3_errmsg(db));
		sqlite3_finalize(pStmt);
		return X_ERROR;
    }


	return X_OK;
	
}

PUBFUNC XSTATUS SIM_XCATALOG_GetPropString(
	_in_  XCATHANDLE     cat_handle,
	_in_  XPROGHANDLE prog_handle,
	_in_  XCATALOG_PROP prop_num,
	_in_out_ XUCHAR         *str)
{
	XDEBUG_DEFINE_FUNC_INFO("SIM_XCATALOG_GetPropString");

	if (prop_num == E_XCATALOG_PROP_DISK_LABEL) {
		sprintf(str,"disk1");
	}
	else {
		str = XNULL;
	}

	return X_OK;
}

PUBFUNC XSTATUS SIM_CATALOG_GetEventRef (XCATHANDLE cat_handle,
									 XPROGHANDLE prog_handle,
									 XLOCATOR_EVENT *event_ref)
{
	XDATA xdata;

	xdata.data = (XUCHAR *)event_ref;
	xdata.length = sizeof(XLOCATOR_EVENT);
	return SIM_XCATALOG_GetPropData (cat_handle, prog_handle, E_XCATALOG_PROP_LOCATOR_EVENT, &xdata);
}


/*---------------------------------------------------------------------------*/
PUBFUNC void MSG_TASK_MessageLoop(_in_ void *data)
/*!<
  \Description: The main message loop of STUBS
  \Parameters:
      \- data : OS specific data
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC_INFO("MSG_TASK_MessageLoop");
	XMSG	msg;
	int		res;
	XULONG	test_number;

	while (task_handle == 0xffffffff)
	{
        X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec()/4 );
	}

	while (1)
	{
		test_number = TestNumber;
		res = X_NDS_OS_Get_MessageEx (task_handle, &msg, sizeof(msg));
        /* If we are still in same test */
		if (test_number == TestNumber)
		{

		
        if (res == X_NDS_OS_STATUS_OK)
		{
			if (msg.type == CANCEL_TASK)
			{
				/* returning from this function is same as killing the thread */
				return;
			}
			if (!in_init_stage)
				RCM_ReceiveMessage(&msg);			
		}
	}
		else
		{
			XDEBUG_ERR1_2("New test started while GetMessage was blocked. blocked test=%d Current test=%d",
				test_number, TestNumber);
		}
	}

}

PUBFUNC XSTATUS SIM_XTVServicesMWSendMsg(XMSG *msg)
{

	XSTATUS	stat = X_OK;
	
	
	stat = X_NDS_OS_Send_MessageEx(task_handle, msg, sizeof(XMSG)); 
	
	/* Insert a delay of 1 second,so the message will recieved before teh test will end. */
//	X_NDS_OS_Time_Delay(2*X_NDS_OS_Time_Tick_Per_Sec());
	return X_OK;
}


/************************************************************************/
/* XCLIENT functionality                                                */
/*						                                                */
/* Configurable in sending out notifications that can be verified by    */
/* LabRat tests.														*/
/************************************************************************/
static are_notifications_supressed = XFALSE;

PUBFUNC XSTATUS SIM_XCLIENT_SendNotification(
											 _in_ XCLIENT_ID from_client_id,
											 _in_ XCLIENT_ID to_client_id,
											 _in_ XUSHORT event,
											 _in_ XULONG identifier,
											 _in_ XULONG result,
											 _in_ XCLIENT_NOTIFY_FILTER_DATA* pNotify_filter_data)
{
	XDEBUG_DEFINE_FUNC_INFO("SIM_XCLIENT_SendNotification");
	
	XSTATUS stat = X_ERROR;

	if (are_notifications_supressed)
	{
		XDEBUG_TRACE1_2("Suppressing event %d for identifier 0x%x", event, identifier);
		stat = X_OK;
	}
	else
	{
		/* Allow verification in tests */
		stat = MY_XCLIENT_SendNotification(from_client_id, to_client_id, event, identifier,
			result, pNotify_filter_data);
	}
	return stat;
}

/* If param is true then notifications from RCM to EPG are suppressed from now on.
If param is false, no notifications are suppressed. 

Default behavior is that all messages are NOT suppressed */

PUBFUNC XSTATUS MY_XCLIENT_SuppressNotifications(_in_ XBOOL suppress_notifications)
{	
	are_notifications_supressed = suppress_notifications;
	return X_OK;
}


/************************************************************************/
/* XQUOTA functionality                                                 */
/*						                                                */
/* Stubbed by RCM (not a LabRat simulator because of performance issues */
/* and no real benefit)                                                 */
/************************************************************************/

static XULONG quotaMaxSizeKB[XQUOTA_MAX_QUOTAS];

static XULONG quotaUsedSizeKB[XQUOTA_MAX_QUOTAS];

static XDURATION quotaMaxSizeSeconds[XQUOTA_MAX_QUOTAS];
static XDURATION quotaFreeSizeSeconds[XQUOTA_MAX_QUOTAS];
static XDURATION quotaUsedSizeSeconds[XQUOTA_MAX_QUOTAS];

static XBOOL quotaIsPresent[XQUOTA_MAX_QUOTAS];
static XBOOL quotaIsRecAllowed[XQUOTA_MAX_QUOTAS];

static XULONG warningLimit[XQUOTA_MAX_QUOTAS];

static XULONG xsetup_threshold = 0;
static XDEL_MODE disk_deletion_mode = E_XDEL_MODE_AUTO;

PUBFUNC XSTATUS MY_XQUOTA_SetIsRecordingAllowed(XQUOTA_ID id, XBOOL isAllowed)
{
	quotaIsRecAllowed[id] = isAllowed;
	return X_OK;
}
PUBFUNC XSTATUS SIM_XQUOTA_IsRecordingAllowed(XQUOTA_ID id, XBOOL* pIsAllowed) 
{
	*pIsAllowed = (quotaIsRecAllowed[id] != 0);
	return X_OK;
}
PUBFUNC XSTATUS MY_XQUOTA_SetMaxSizeInKB(_in_ XQUOTA_ID id,
										 _in_ XULONG size)
{
	quotaMaxSizeKB[id] = size;
	return X_OK;
}
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInKB(_in_ XQUOTA_ID id,
				      _out_ XULONG* pSize)
{
	*pSize = quotaMaxSizeKB[id];
	return X_OK;
}
PUBFUNC XSTATUS MY_XQUOTA_SetFreeSizeInKB(_in_ XQUOTA_ID id,
										  _in_ XULONG size)
{
	quotaFreeSizeKB[id] = size;
	return X_OK;
}

PUBFUNC XSTATUS XQUOTA_GetFreeSizeInKB(_in_ XQUOTA_ID id,
				       _out_ XULONG* pSize)
{
	*pSize = quotaFreeSizeKB[id];
	return X_OK;
}
PUBFUNC XSTATUS MY_XQUOTA_SetUsedSizeInKB(_in_ XQUOTA_ID id,
										  _in_ XULONG size)
{
	quotaUsedSizeKB[id] = size;
	return X_OK;
}
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInKB(_in_ XQUOTA_ID id,
				       _out_ XULONG* pSize)
{
	*pSize = quotaUsedSizeKB[id];
	return X_OK;
}

PUBFUNC XSTATUS MY_XQUOTA_SetMaxSizeInSeconds(_in_ XQUOTA_ID id,
											  _in_ XDURATION duration)
{
	quotaMaxSizeSeconds[id] = duration;
	return X_OK;
}
PUBFUNC XSTATUS XQUOTA_GetMaxSizeInSeconds(_in_ XQUOTA_ID id,
					   _out_ XDURATION* pDuration)
{
	*pDuration = quotaMaxSizeSeconds[id];
	return X_OK;
}
PUBFUNC XSTATUS MY_XQUOTA_SetFreeSizeInSeconds(_in_ XQUOTA_ID id,
											   _in_ XDURATION duration)
{
	quotaFreeSizeSeconds[id] = duration;
	return X_OK;
}
PUBFUNC XSTATUS XQUOTA_GetFreeSizeInSeconds(_in_ XQUOTA_ID id,
		       		  	    _out_ XDURATION* pDuration)
{
	*pDuration = quotaFreeSizeSeconds[id];
	return X_OK;
}
PUBFUNC XSTATUS MY_XQUOTA_SetUsedSizeInSeconds(_in_ XQUOTA_ID id,
											   _in_ XDURATION duration)
{
	quotaUsedSizeSeconds[id] = duration;
	return X_OK;
}
PUBFUNC XSTATUS XQUOTA_GetUsedSizeInSeconds(_in_ XQUOTA_ID id,
				  	    _out_ XDURATION* pDuration)
{
	*pDuration = quotaUsedSizeSeconds[id];
	return X_OK;
}

PUBFUNC XSTATUS MY_XQUOTA_SetPresent (_in_ XQUOTA_ID quota_id,
									  _in_ XBOOL is_present)
{
	quotaIsPresent[quota_id] = is_present;
	return X_OK;
}
PUBFUNC XSTATUS XQUOTA_IsPresent (_in_ XQUOTA_ID quota_id,
                                  _out_ XBOOL* pIs_present)
{
	*pIs_present = (quotaIsPresent[quota_id] != 0);
	return X_OK;
}

PUBFUNC XSTATUS XQUOTA_GetLimitPerProgram(XCATHANDLE cat_handle,
										  XPROGHANDLE prog_handle,
										  XULONG *pLimitPerProgram)
{
	*pLimitPerProgram = 268800; /* 7 minutes of recording in SD (standard definition) */
	return X_OK;
}

PUBFUNC XSTATUS MY_XQUOTA_SetWarningLimit(XQUOTA_ID id, 
										  XULONG limit)
{
	warningLimit[id] = limit;
	return X_OK;
}
PUBFUNC XSTATUS XQUOTA_GetWarningLimit(XQUOTA_ID id, XULONG* pLimit)
{
	*pLimit = warningLimit[id];
	return X_OK;
}

PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG *pSize)
{
	/* Used in RCM for debug purposes only - hard coded value */
	*pSize = 0;
	return X_OK;
}

PUBFUNC XSTATUS XUTIL_DiskSizeInKB (_out_ XULONG *pSize)
{
	/* Used in RCM for debug purposes only */
	*pSize = 0;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_SetMinimumRecordingDiskSize (_in_ XULONG size)
{
	xsetup_threshold = size;
	return X_OK;
}

PKGFUNC XSTATUS XSETUP_GetMinimumRecordingDiskSize (_out_ XULONG *pSize)
{
	*pSize = xsetup_threshold;
	return X_OK;
}

PUBFUNC XSTATUS MY_XSETUP_SetDeletionMode (_out_ XDEL_MODE mode)
{
	disk_deletion_mode = mode;
	return X_OK;
}
PUBFUNC XSTATUS XSETUP_GetDeletionMode (_out_ XDEL_MODE *pMode)
{
	*pMode = disk_deletion_mode;
	return X_OK;
}

/************************************************************************/
/* XCLIENT and related XPVR functionality                               */
/************************************************************************/

/* Used only by RCM */
PUBFUNC XSTATUS XCLIENT_Add(_in_ XUCHAR * client_name,
							_out_ XCLIENT_ID *pClient_id)
{
	return MY_XCLIENT_Add(client_name, -1 /* Illegal ID for RCM dest */, pClient_id);
}

/* Used for adding EPGs as XCLIENTS */
PUBFUNC XSTATUS MY_XCLIENT_Add(_in_ XUCHAR *client_name,
							   _in_ int dest,
							   _out_ XCLIENT_ID *pClient_id)
{
	XSTATUS stat = X_OK;
	
	SIM_XCATALOG_Lock(100);
	
	if (num_my_xclients >= MAX_MY_CLIENTS)
	{
		stat = X_ERROR;
	}
	else
	{
		my_clients[num_my_xclients].name = client_name;
		my_clients[num_my_xclients].id = client_id_gen;
		my_clients[num_my_xclients].dest = dest;
		*pClient_id = my_clients[num_my_xclients].id;
		client_id_gen++;
		num_my_xclients++;
	}
	SIM_XCATALOG_Unlock(100);
	return stat;
}

PUBFUNC XSTATUS XPVR_GetClientDestinations(_in_ XCLIENT_ID xclient_id,
					   _out_ int       * pNum_dest,
					   _out_ XLOCATOR  * pDest)
{
	XSTATUS stat = X_ERROR;
	int i;
	SIM_XCATALOG_Lock(100);
	*pNum_dest = 0;

	for (i = 0; i < MAX_MY_CLIENTS; ++i)
	{
		if (my_clients[i].id == xclient_id)
		{
			XDEBUG_ASSERT(my_clients[i].dest >= 0);
			*pNum_dest = 1;
			stat = XMW_LOCATOR_MakeDecoder((XULONG)(my_clients[i].dest), pDest);
			break;
		}
	}
	SIM_XCATALOG_Unlock(100);
	return stat;
}

PUBFUNC XSTATUS XPVR_GetDestinationClients(_in_ XLOCATOR * pDest,
					   _out_ int * pNum_xclients,
					   _out_ XCLIENT_ID * pXclient_id)
{
	XSTATUS stat = X_ERROR;
	XULONG dest;
	int i;
	
	SIM_XCATALOG_Lock(100);

	XMW_LOCATOR_ReadDecoder(pDest, dest);
	for (i = 0; i < MAX_MY_CLIENTS; ++i)
	{
		if (my_clients[i].dest == dest)
		{
			stat = X_OK;
			*pXclient_id = my_clients[i].id;
			break;
		}
	}
	SIM_XCATALOG_Unlock(100);
	return stat;
}

PUBFUNC XSTATUS MY_CreateLive(_in_ RCM_CLIENT_HANDLE client,
							  _in_ XULONG channel,
							  _in_ int dest,
							  _in_ XBOOL is_monitored,
							  _out_ XRCM_JOB_HANDLE *p_job_handle)
{
	XSTATUS stat = X_OK;
	XLOCATOR source_loc;
	XLOCATOR dest_loc;
	JOB_PARAMS creation_params;
	MW_EVENT_REF event_ref;

	creation_params.type = E_RCM_JOB_TYPE_LIVE;
	creation_params.specific.live.p_dest = &dest_loc;
	creation_params.specific.live.p_source = &source_loc;
	creation_params.specific.live.strategy = 
		( is_monitored ? F_XPVR_LIVE_STRATEGY_MONITOR : F_XPVR_LIVE_STRATEGY_NONE );

	if(X_OK == stat){
		stat = XMW_LOCATOR_MakeDecoder(dest, &dest_loc);
	}
	
	if(X_OK == stat){
		memset(&event_ref, 0, sizeof(event_ref));
		event_ref.channel_object_id = channel;
		
		stat = XMW_LOCATOR_MakeEvent(XFALSE, event_ref, &source_loc);
	}

	if(X_OK == stat){
		stat = RCM_CreateJob(&creation_params, client, p_job_handle);
	}

	return stat;
}

PUBFUNC XSTATUS XPVR_GetPlaybackDestination( _in_ XCONNECTION play_xcon, 
            _out_ XLOCATOR *pDest)
{
	return X_ERROR;
}

PUBFUNC XSTATUS XCATALOG_ConvertDestIdToDestLocator(
    _in_ XULONG fgDestId,
    _out_ XLOCATOR *pFgDestLocator)
{
	return X_ERROR;
}

/************************************************************************/
/* prop 2 string function (private because original has many ifdefs for */
/* DTV and Sky                                                          */
/************************************************************************/
PRVFUNC char *MY_TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP &
									E_XCATALOG_PROP_INTERNAL*/
							  const int prop_num )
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
	case E_XCATALOG_PROP_PED: return "E_XCATALOG_PROP_PED";
	case E_XCATALOG_PROP_FED: return "E_XCATALOG_PROP_FED";
	case E_XCATALOG_PROP_MULTI_PART : return "E_XCATALOG_PROP_MULTI_PART";
#ifdef XCATALOG_CONFIG_USE_BITMASK_PROPS
	case E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY: return "E_XCATALOG_PROP_EVENT_EXT_STATUS_TEMPORARY";
	case E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY: return "E_XCATALOG_PROP_BOOKING_STRATEGY_TEMPORARY";
	case E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY: return "E_XCATALOG_PROP_EXT_FLAGS_TEMPORARY";
	case E_XCATALOG_PROP_UPDATES_TEMPORARY: return "E_XCATALOG_PROP_UPDATES_TEMPORARY";
	case E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY: return "E_XCATALOG_PROP_CONFLICT_BITS_TEMPORARY";
#endif
	/* project-specific properties */
	/* TBD do we need to convert these ? */
#ifdef XTVSER_CONFIG_PROJECT_SKY_PLUS
	case E_XCATALOG_PROP_RATING: return "E_XCATALOG_PROP_RATING";
	case E_XCATALOG_PROP_GENRE: return "E_XCATALOG_PROP_GENRE";
	case E_XCATALOG_PROP_ADDED_AS_LINKED: return "E_XCATALOG_PROP_ADDED_AS_LINKED";
	case E_XCATALOG_PROP_LINK_ID: return "E_XCATALOG_PROP_LINK_ID";
	case E_XCATALOG_PROP_BUY_WIN_START: return "E_XCATALOG_PROP_BUY_WIN_START";
	case E_XCATALOG_PROP_BUY_WIN_END: return "E_XCATALOG_PROP_BUY_WIN_END";
	case E_XCATALOG_PROP_WIN_PRICE: return "E_XCATALOG_PROP_WIN_PRICE";
	case E_XCATALOG_PROP_FECM_ID: return "E_XCATALOG_PROP_FECM_ID";
	case E_XCATALOG_PROP_FLAGS: return "E_XCATALOG_PROP_FLAGS";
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
	case E_XCATALOG_PROP_START_TIME_EXTENDED: return "E_XCATALOG_PROP_START_TIME_EXTENDED";
	case E_XCATALOG_PROP_DURATION_EXTENDED: return "E_XCATALOG_PROP_DURATION_EXTENDED";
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
	case E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB: return "E_XCATALOG_PROP_REMAINING_PROG_SIZE_KB"; break;
	case E_XCATALOG_PROP_IS_QUOTA_RESERVED : return "E_XCATALOG_PROP_IS_QUOTA_RESERVED"; break;
	case E_XCATALOG_PROP_STRATEGY_CIMP : return "E_XCATALOG_PROP_STRATEGY_CIMP"; break;
	case E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB : return "E_XCATALOG_PROP_PROGRAM_EXPECTED_SIZE_KB"; break;
	case E_XCATALOG_PROP_DISK_LABEL : return "E_XCATALOG_PROP_DISK_LABEL"; break;
	default:
		break;
	} /*switch*/
	return "XCATALOG_PROP UNKNOWN";
}

/************************************************************************/
/* RCM stub. See xtvser_used_by_rcm.h									*/
/************************************************************************/
PUBFUNC XSTATUS MY_RCM_CreateJob(
								 _in_		MY_JOB_PARAMS			*p_params,
								 _in_		RCM_CLIENT_HANDLE	client_handle,
								 _out_		XRCM_JOB_HANDLE		*p_handle)
{
	JOB_PARAMS params;
	params.type = p_params->type;
	switch (params.type)
	{
	case E_RCM_JOB_TYPE_LIVE:
		params.specific.live = p_params->specific.live;
		break;
	case E_RCM_JOB_TYPE_REVIEW_BUFFER:
		params.specific.rb = p_params->specific.rb;
		break;
	case E_RCM_JOB_TYPE_RECORDING:
		params.specific.recording = p_params->specific.recording;
		break;
	case E_RCM_JOB_TYPE_CDL:
		params.specific.cdl = p_params->specific.cdl;
		break;
	case E_RCM_JOB_TYPE_DATA_ACQUISITION:
		params.specific.da = p_params->specific.da;
		break;
	default:
		return X_ERROR;
		break;
	}
	return RCM_CreateJob(&params, client_handle, p_handle);
}


PUBFUNC XSTATUS MY_RCM_UpdateJob(
					_in_		RCM_BATCH_UPDATE_HANDLE		handle,
					_in_		XRCM_JOB_HANDLE				job,
					_in_		MY_RCM_JOB_UPDATE_INFO			*p_info)
{
	RCM_JOB_UPDATE_INFO info;
	
	info.type = p_info->type;
	
	switch (p_info->type)
	{
	case E_RCM_JOB_UPDATE_TYPE_CATALOG_PROPERTY_CHANGED:
		info.specific_info.xcatalog_prop = p_info->specific_info.xcatalog_prop;
		break;
	case E_RCM_JOB_UPDATE_TYPE_INTERNAL:
		info.specific_info.internal_update = p_info->specific_info.internal_update;
		break;
	case E_RCM_JOB_UPDATE_ASSIGNMENT_PURPOSE:
		info.specific_info.assign_purpose = p_info->specific_info.assign_purpose;
		break;
	case E_RCM_JOB_UPDATE_REQUIRED_RESOURCE:
		info.specific_info.quota_part_handle = p_info->specific_info.quota_part_handle;
		break;

	default:
		return X_ERROR;
		break;
	}
	return RCM_UpdateJob(handle, job, &info);
}


/************************************************************************/
/* Stub for general XTV initializations                                 */
/************************************************************************/
PUBFUNC XSTATUS MY_XTV_Init(void)
{
	XDEBUG_DEFINE_FUNC_INFO("MY_XTV_Init");

	XSTATUS	stat;

	XDEBUG_Init();

	XDEBUG_Start();
	TestNumber++;
	/* Process for messages handling */
	/* Create thread for RCM message queue only once.*/
	if (first_init)
	{
		stat = X_NDS_OS_CreateProcess("MSG_TASK", MSG_TASK_MessageLoop, X_NDS_OS_PRIORITY_10, 1024*10, 10,	sizeof (XMSG), &task_handle );
		XDEBUG_TRACE1_1("creating message task. task handle %d", task_handle);
		first_init = XFALSE;
	}

	/* Initialize quota sizes */
	memset(quotaMaxSizeKB, 0, XQUOTA_MAX_QUOTAS*sizeof(XULONG));
	memset(quotaFreeSizeKB, 0, XQUOTA_MAX_QUOTAS*sizeof(XULONG));
	memset(quotaUsedSizeKB, 0, XQUOTA_MAX_QUOTAS*sizeof(XULONG));

	memset(quotaMaxSizeSeconds, 0, XQUOTA_MAX_QUOTAS*sizeof(XDURATION));
	memset(quotaFreeSizeSeconds, 0, XQUOTA_MAX_QUOTAS*sizeof(XDURATION));
	memset(quotaUsedSizeSeconds, 0, XQUOTA_MAX_QUOTAS*sizeof(XDURATION));

	memset(quotaIsPresent, 1, XQUOTA_MAX_QUOTAS*sizeof(XBOOL)); /* All quotas are present by default */
	memset(quotaIsRecAllowed, 1, XQUOTA_MAX_QUOTAS*sizeof(XBOOL)); /* Recording on all quotas is allowed by default */

	memset(warningLimit, 0, XQUOTA_MAX_QUOTAS*sizeof(XULONG));

	client_id_gen = 1;
	num_abs_alarms = 0;
	num_rel_alarms = 0;
	ctlg_lock_count = 0;
	xsetup_threshold = 0;
	disk_deletion_mode = E_XDEL_MODE_AUTO;
	num_my_xclients = 0;
	are_notifications_supressed = XFALSE;
	
	TestNumber++;
	MY_XDEBUG_EnableAssert(); /* Default */

	in_init_stage = XFALSE;
	return X_OK;
}


PUBFUNC XSTATUS MY_Stubs_Term()
{
	XDEBUG_DEFINE_FUNC_INFO("MY_Stubs_Term");

	int rc;
	XMSG	msg;
	int		res = X_NDS_OS_STATUS_OK;
	
	XCATALOG_Lock (0);

	RCM_Term();
	/* Close DB */
	rc = sqlite3_close(db);
	XDEBUG_ASSERT(rc == SQLITE_OK);

	/* Close all timers */
	num_rel_alarms = 0;
	num_abs_alarms = 0;
	
	in_init_stage = XTRUE;

	XCATALOG_Unlock (0);

	return X_OK;
}

/************************************************************************/
/* Functions for enabling / disabling assertions						*/
/************************************************************************/

/* The goal of this function is only to hold a place in labrat executers 
array. This function should be called before message loop funciton is called */
PUBFUNC XSTATUS MY_XDEBUG_InitExecuter(void)
{
	XLONG	offset;
	TDATE_GetTimeZone(&offset);
	return X_OK;
}

PUBFUNC XSTATUS MY_XDEBUG_EnableAssert(void)
{
	if (XFALSE == is_assert_enabled)
	{
		XDEBUG_Perform_Cmd(FIXED_MENU_E, ABORT_DISABLED_E, 0 /* menu value */);
		is_assert_enabled = XTRUE;
	}
	return X_OK;
}

PUBFUNC XSTATUS MY_XDEBUG_DisableAssert(void)
{
	if (XTRUE == is_assert_enabled)
	{
		XDEBUG_Perform_Cmd(FIXED_MENU_E, ABORT_DISABLED_E, 0 /* menu value */);
		is_assert_enabled = XFALSE;
	}
	return X_OK;
}


/********************************/
/* Labrat function for OPC stub */
/********************************/
static XBOOL isSameTransportStream = XFALSE;

XSTATUS XMW_LOCATOR_IsSameTransportStream(const XLOCATOR_EVENT *locator1, 
										  const XLOCATOR_EVENT *locator2, 
										  XBOOL *pIsSame)
{
	*pIsSame = isSameTransportStream;
	return X_OK;
}

XSTATUS MY_SetIsSameTransportStream( XBOOL isSame)
{
	isSameTransportStream = isSame;
	return X_OK;
}

/* Stub for xtv_version */
char * XTV_VER_VersionName(void)
{
	return "MOCK_RCM_VersionString";
}

/************************************************************************/
/* Locator Helpers                                                      */
/************************************************************************/

PUBFUNC XSTATUS MY_LOCATOR_Destroy(LOCATOR_HANDLE loc_handle)
{
	XSTATUS stat = X_ERROR;

	if(NULL != loc_handle)
	{
		free(loc_handle);
		stat = X_OK;
	}

	return stat;
}


PUBFUNC XSTATUS MY_LOCATOR_ConstructNull(LOCATOR_HANDLE *p_loc_handle)
{
	XSTATUS stat = X_ERROR;

	p_loc_handle = malloc(sizeof(XLOCATOR));

	if(NULL != p_loc_handle)
	{
		stat = XMW_LOCATOR_MakeNull(p_loc_handle);

		if(X_OK != stat)
		{
			free(p_loc_handle);
			p_loc_handle = NULL;
		}
	}

	return stat;
}

PUBFUNC XSTATUS MY_LOCATOR_ConstructDecoder(XULONG decoder_id, 
											LOCATOR_HANDLE *p_loc_handle)
{
	XSTATUS stat = X_ERROR;

	p_loc_handle = malloc(sizeof(XLOCATOR));

	if(NULL != p_loc_handle)
	{
		stat = XMW_LOCATOR_MakeDecoder(decoder_id, p_loc_handle);
		
		if(X_OK != stat)
		{
			free(p_loc_handle);
			p_loc_handle = NULL;
		}
	}
	
	return stat;
}

PUBFUNC XSTATUS MY_LOCATOR_ConstructEvent(XULONG channel, 
										  LOCATOR_HANDLE *p_loc_handle)
{
	MW_EVENT_REF event_ref;
	XSTATUS stat = X_ERROR;

	p_loc_handle = malloc(sizeof(XLOCATOR_EVENT));

	memset(&event_ref, 0, sizeof(event_ref));
	event_ref.channel_object_id = channel;

	if(NULL != p_loc_handle)
	{
		stat = XMW_LOCATOR_EVENT_Make(XFALSE, event_ref, p_loc_handle);

		if(X_OK != stat)
		{
			free(p_loc_handle);
			p_loc_handle = NULL;
		}
	}

	return stat;
}

PUBFUNC XSTATUS MY_XCATALOG_SetDestination (XPROGHANDLE prog_handle,
											LOCATOR_HANDLE loc_handle)
{
	XDATA xdata;
	
	/* the destination is saved as xlocator so there is no need to convert
	to other type */

	xdata.data = loc_handle;
	xdata.length = sizeof(XLOCATOR);

	return MY_XCATALOG_SetData(prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR,
		&xdata);
}

PUBFUNC XSTATUS MY_XCATALOG_SetSource(XPROGHANDLE prog_handle,
									  LOCATOR_HANDLE loc_handle)
{
	XDATA xdata;
	
	/* the source is saved as event locator so there is a need to convert
	to this type */

	xdata.data = loc_handle;
	xdata.length = sizeof(XLOCATOR_EVENT);

	return MY_XCATALOG_SetData(prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR,
		&xdata);
}


