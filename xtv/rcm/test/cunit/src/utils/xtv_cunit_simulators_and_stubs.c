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
#include "xdebug_ng.h"
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "xt_t048.h"
#include "tdate.h"
#include "xtv1_037.h"
/*#include "port2posix.h"*/
#include "alarm.h"
#include "x37_psched.h"
#include "xutils_common.h"

#include "xinfo.h"
#include "ctlg.h"
#include "xtvser_used_by_rcm.h"
#include "rcm.h"
#include "rcm_common.h"
//#include "project_stubs.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "manual_sized_xquota_test_support.h"

#include "diskprint.h"

XDEBUG_DEFINE_FILE ("cunit_simulators", RCM)
#define _FILE_NAME_		"cunit_simulators"

/*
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

*/
/*#define SIM_XCLIENT_SendNotification XCLIENT_SendNotification*/

//#define SIM_XTVServicesMWSendMsg XTVServicesMWSendMsg


int             RB_time_before_split;
const char *BDOM_VersionString = "BDOM_VersionString";
const char *MDI_VersionString = "MDI_VersionString";
const char *PDM_VersionString = "PDM_VersionString";
const char *PDM_UnitTest = "PDM_UnitTest";
//const char *XCLT_VersionString = "XCLT_VersionString";
const char *XDEV_VersionString = "XDEV_VersionString";
const char *XTVP_VersionString = "XTVP_VersionString";
//const char *XOSGLUE_VersionString = "XOSGLUE_VersionString";
//const char *XDB_VersionString = "XDB_VersionString";
//const char *XUTL_VersionString = "XUTL_VersionString";
const char *XPVR_VersionString = "XPVR_VersionString";
const char *XBGT_VersionString = "XBGT_VersionString";
const char *SERS_VersionString = "SERS_VersionString";
const char *BRIG_VersionString = "BRIG_VersionString";
//const char *OCP_VersionString = "OCP_VersionString";
const char *REMB_VersionString = "REMB_VersionString";
const char *XPSH_VersionString = "XPSH_VersionString";
const char *CRID_VersionString = "CRID_VersionString";
const char *PSCHED_VersionString = "PSCHED_VersionString";
const char *PSC_VersionString = "PSC_VersionString";
//const char *XSET_VersionString = "XSET_VersionString";


extern XCLIENT_ID client_id_gen;
extern int num_my_xclients;

extern int num_abs_alarms;
extern int num_rel_alarms;

extern XULONG xsetup_threshold;
extern XDEL_MODE disk_deletion_mode;

/* TEMP!!!!!!!!!!!!!! UNTIL CTLG FIXES 37 INTERFERENCE */
/* #define E_XCATALOG_PROP_START_TIME_EXTENDED 1981
	#define E_XCATALOG_PROP_DURATION_EXTENDED 1982
*/

/* This variable is being update by calling MY_XQUOTA_SetFreeSizeInKB
or when E_XCATALOG_PROP_CONFLICT_MARKED_DELETED is set */
XULONG quotaFreeSizeKB[XQUOTA_MAX_QUOTAS];
/************************************************************************/
/* Forward declarations                                                 */
/************************************************************************/
PRVFUNC char *MY_TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP &
									E_XCATALOG_PROP_INTERNAL*/
							  const int prop_num );

typedef int (__cdecl *compare )(const void *elem1, const void *elem2 );
#if 0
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
#endif
/* Global flag denoting whether assert is enabled or not */
static XBOOL is_assert_enabled = XTRUE; /* Default */

/* Global message, used to kill thread of RMG Message Queue. */
XUSHORT CANCEL_TASK = 1;

static  XULONG	TestNumber = 0;
static  XBOOL	in_init_stage = XTRUE;
/* Use in sending message simulation */
unsigned long task_handle = 0xffffffff;

XBOOL	first_init = XTRUE;

/* Forword decleration */
PUBFUNC void MSG_TASK_MessageLoop(_in_ void *data);



PUBFUNC	XSTATUS	RCMSIM_CancelJob(XRCM_JOB_HANDLE	job_handle,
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
			stat = SQLITE_XCATALOG_SIM_FindById(&prog_handle, job_info.specific_info.recording_info.prog_id);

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


PUBFUNC	XSTATUS	RCMSIM_StopRecording(XRCM_JOB_HANDLE	job_handle,
								 XBOOL				retain_fixed_disk,
								 XBOOL				is_user_cancellation)
{

	XSTATUS			stat = X_OK;
	RCM_JOB_INFO	job_info;
	int i;
	int j;
	RCM_BATCH_UPDATE_HANDLE	batch_handle;
	XPROGHANDLE		prog_handle;
	XUCHAR rec_state;
	XCATHANDLE		db;

	stat = RCM_GetJobInfo (job_handle, &job_info);
	XDEBUG_ASSERT(stat == X_OK);
	XDEBUG_ASSERT(job_info.job_type == E_RCM_JOB_TYPE_RECORDING);


	/* Mark job's internal record status as "recorded" */
	if (X_OK == stat)
	{
		stat = SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(&db);
	}
	if (X_OK == stat)
	{
		stat = SQLITE_XCATALOG_SIM_FindById(&prog_handle, job_info.specific_info.recording_info.prog_id);
	}
	if (X_OK == stat)
	{
		stat = XCATALOG_GetPropNumber(db, prog_handle, E_XCATALOG_PROP_RECORD_STATE, (XULONG*)&rec_state);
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
	stat = RCM_GetJobInfo (job_handle, &job_info);

	return stat;
}

PUBFUNC	XSTATUS	RCMSIM_StopTransocde(XRCM_JOB_HANDLE	job_handle)
{
	XSTATUS			stat = X_OK;
	RCM_JOB_INFO	job_info;

	stat = RCM_GetJobInfo (job_handle, &job_info);
	stat = RCM_BeginReleasing(job_handle, &job_info.assignment);

	if (X_OK == stat)
	{
		stat = RCM_ResourcesReleased(job_handle, &job_info.assignment);
	}
		stat = RCM_GetJobInfo (job_handle, &job_info);
return stat;
}
PUBFUNC	XSTATUS	RCMSIM_EndStreaming(XRCM_JOB_HANDLE	job_handle)
{
	XSTATUS			stat = X_OK;
	RCM_JOB_INFO	job_info;

	stat = RCM_GetJobInfo (job_handle, &job_info);
	stat = RCM_BeginReleasing(job_handle, &job_info.assignment);

	if (X_OK == stat)
	{
		stat = RCM_ResourcesReleased(job_handle, &job_info.assignment);
	}
return stat;
}

PUBFUNC	XSTATUS	RCMSIM_DeleteRecording(XRCM_JOB_HANDLE	job_handle)
{
	XSTATUS			stat = X_OK;
	RCM_JOB_INFO	job_info;

	stat = RCM_GetJobInfo (job_handle, &job_info);
	stat = RCM_BeginReleasing(job_handle, &job_info.assignment);

	if (X_OK == stat)
	{
		stat = RCM_ResourcesReleased(job_handle, &job_info.assignment);
	}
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
	XCATHANDLE				db;

/*
	sprintf (stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';",
		MY_TYPE2STR_Xprop(prop_num), val, prog_handle);

	stat = exec_stmt(stmt_buf);
*/
	stat = SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(&db);

	stat = SQLITE_XCATALOG_SIM_SetPropNumber(prog_handle, prop_num, val);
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
	XCATHANDLE				db;

/*
	sprintf (stmt_buf, "update ctlg set %s=%d where E_XCATALOG_PROP_PROGRAM_HANDLE='%u';",
		MY_TYPE2STR_Xprop(prop_num), val, prog_handle);

	stat = exec_stmt(stmt_buf);
*/

	stat = SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(&db);

	stat = SQLITE_XCATALOG_SIM_SetPropNumber(prog_handle, prop_num, val);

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


/*---------------------------------------------------------------------------*/
PUBFUNC void MSG_TASK_MessageLoop(_in_ void *data)
/*!<
  \Description: The main message loop of STUBS
  \Parameters:
      \- data : OS specific data
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MSG_TASK_MessageLoop)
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
			XDEBUG_ERROR_2(0u, "New test started while GetMessage was blocked. blocked test=%d Current test=%d",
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

/* If param is true then notifications from RCM to EPG are suppressed from now on.
If param is false, no notifications are suppressed.

Default behavior is that all messages are NOT suppressed */

PUBFUNC XSTATUS MY_XCLIENT_SuppressNotifications(_in_ XBOOL suppress_notifications)
{
	/* currently, this function is meaningless, because anyway - XCLIENT_SendNotification stub just returns X_OK.
	Leaving it just to prevent link errors... */
	are_notifications_supressed = suppress_notifications;
	return X_OK;
}

PUBFUNC XSTATUS MY_CreateLive(_in_ RCM_CLIENT_HANDLE client,
							  _in_ int channel,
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
//		event_ref.service_ref.channel_key = (XUSHORT)channel;

		stat = XMW_LOCATOR_MakeEvent(XFALSE, event_ref, &source_loc);
	}

	if(X_OK == stat){
		stat = RCM_CreateJob(&creation_params, client, p_job_handle);
	}

	return stat;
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
#ifdef XTVSER_FEATURE_STREAMING_SUPPORT
	case E_RCM_JOB_TYPE_CONTENT_STREAM:
		params.specific.cs = p_params->specific.cs;
		break;
#endif        
#ifdef XTVSER_FEATURE_SIDELOADING_SUPPORT 
	case E_RCM_JOB_TYPE_TRANSCODE:
		params.specific.tr = p_params->specific.tr;
		break;
#endif		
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
	XDEBUG_DEFINE_FUNC(MY_XTV_Init)

	XSTATUS	stat;

	XDEBUG_Init();

	XDEBUG_Start();

#ifndef _POSIX
    stat = XTVFS_Init();
	if (stat != XSTATUS_OK) {
		return stat;
	}
#endif

	TestNumber++;
	/* Process for messages handling */
	/* Create thread for RCM message queue only once.*/
	if (first_init)
	{
		stat = X_NDS_OS_CreateProcess("MSG_TASK", MSG_TASK_MessageLoop, X_NDS_OS_PRIORITY_10, 1024*10, 10,	sizeof (XMSG), &task_handle );
		XDEBUG_LOW_REPORT_1(0u, "creating message task. task handle %d", task_handle);
		first_init = XFALSE;
	}

	/* Init sqlite catalog simulation must be before quota simulation */
	SQLITE_XCATALOG_SIM_Init();

	/* Initialize quota sizes (for one-disk - we construct 2 quota-parts. for two-disks (external-disk tests) - this should be changed, and 4 quota-parts should be constructed, etc.) */
	MANUAL_SIZED_XQUOTA_Construct();


	client_id_gen = 1;
	num_abs_alarms = 0;
	num_rel_alarms = 0;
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
	XDEBUG_DEFINE_FUNC(MY_Stubs_Term)

	int		res = X_NDS_OS_STATUS_OK;
	XSTATUS stat;
	XCATHANDLE	db;

	XCATALOG_Lock (0);

	RCM_Term();
	/* Close DB */
	stat = SQLITE_XCATALOG_SIM_GetOpenedCatalogHandle(&db);
	stat = XCATALOG_Close(db);
	CONFIGURATOR_Term();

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
		/* XDEBUG_Perform_Cmd(FIXED_MENU_E, ABORT_DISABLED_E, 0 ); */
		is_assert_enabled = XTRUE;
	}
	return X_OK;
}

PUBFUNC XSTATUS MY_XDEBUG_DisableAssert(void)
{
	if (XTRUE == is_assert_enabled)
	{
		/* XDEBUG_Perform_Cmd(FIXED_MENU_E, ABORT_DISABLED_E, 0 ); */
		is_assert_enabled = XFALSE;
	}
	return X_OK;
}


/********************************/
/* Labrat function for OPC stub */
/********************************/

XSTATUS MY_SetIsSameTransportStream( XBOOL isSame)
{
	GMS_LOCATOR_SetIsSameTransportStream(isSame);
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
//	event_ref.service_ref.channel_key = (XUSHORT)channel;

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

	return SQLITE_XCATALOG_SIM_SetData(prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR,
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

	return SQLITE_XCATALOG_SIM_SetData(prog_handle, E_XCATALOG_PROP_FG_DEST_XLOCATOR,
		&xdata);
}


/************************************************************************/
/* XTVFS stubs		                                                    */
/************************************************************************/
/*int XTVFS_Read(xtvfsFile handle,char *buffer, int numbytes)
{
	return 0;
}*/

PUBFUNC char *TYPE2STR_Xmsg( _in_ const XMSG *msg )
{
	XDEBUG_DEFINE_FUNC(TYPE2STR_Xmsg)

		if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_START ) &&
			( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_RECORD_MODULE_RANGE_END ) )
		{
			return "E_PSC_NOTIFY_RECORD_MSG";
		}
		if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_START ) &&
			( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_PLAY_MODULE_RANGE_END ) )
		{
			return "E_PSC_NOTIFY_PLAY_MSG";
		}
		if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_VOD_PLAY_MODULE_RANGE_START ) &&
			( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_VOD_PLAY_MODULE_RANGE_END ) )
		{
			return "E_PSC_NOTIFY_VOD_PLAY_MSG";
		}
		if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_START ) &&
			( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_RB_MODULE_RANGE_END ) )
		{
			return "E_PSC_NOTIFY_RB_MSG";
		}
		if( ( msg->XTYPE >= PANEL_MSG_FIRST ) &&
			( msg->XTYPE <= PANEL_MSG_LAST ) )
		{
			return "E_PSC_NOTIFY_PVR_MSG";
		}
		if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_START ) &&
			( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_LIVE_MODULE_RANGE_END ) )
		{
			return "E_PSC_NOTIFY_INTERNAL_LIVE_MSG";
		}
		if( ( msg->XTYPE >= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_START ) &&
			( msg->XTYPE <= E_PSC_NOTIFY_INTERNAL_DTUNE_MODULE_RANGE_END ) )
		{
			return "E_PSC_NOTIFY_INTERNAL_DTUNE_MSG";
		}

		switch( msg->XTYPE )
		{
		case E_XCONFLICT_NOTIFY_OCCURRED:
			return "E_XCONFLICT_NOTIFY_OCCURRED";
		case E_XCONFLICT_NOTIFY_RESOLVED:
			return "E_XCONFLICT_NOTIFY_RESOLVED";
		case E_XPVR_NOTIFY_CREATED_LIVE:
			return "E_XPVR_NOTIFY_CREATED_LIVE";
		case E_XPVR_NOTIFY_START_LIVE:
			return "E_XPVR_NOTIFY_START_LIVE";
		case E_XPVR_NOTIFY_STOP_LIVE:
			return "E_XPVR_NOTIFY_STOP_LIVE";
		case E_XPVR_NOTIFY_DESTROYED_LIVE:
			return "E_XPVR_NOTIFY_DESTROYED_LIVE";
		case E_XPVR_NOTIFY_LIVE_SNATCHED:
			return "E_XPVR_NOTIFY_LIVE_SNATCHED";
		case E_XPVR_NOTIFY_END_LIVE:
			return "E_XPVR_NOTIFY_END_LIVE";
		case E_XPVR_NOTIFY_WARN_LIVE:
			return "E_XPVR_NOTIFY_WARN_LIVE";
		case E_XPVR_NOTIFY_CREATED_DTUNE:
			return "E_XPVR_NOTIFY_CREATED_DTUNE";
		case E_XPVR_NOTIFY_START_DTUNE:
			return "E_XPVR_NOTIFY_START_DTUNE";
		case E_XPVR_NOTIFY_STOP_DTUNE:
			return "E_XPVR_NOTIFY_STOP_DTUNE";
		case E_XPVR_NOTIFY_DESTROYED_DTUNE:
			return "E_XPVR_NOTIFY_DESTROYED_DTUNE";
		case E_XPVR_NOTIFY_DTUNE_SNATCHED:
			return "E_XPVR_NOTIFY_DTUNE_SNATCHED";
		case E_XPVR_NOTIFY_WARN_DTUNE:
			return "E_XPVR_NOTIFY_WARN_DTUNE";
		case E_XPVR_NOTIFY_CREATED_RECORD:
			return "E_XPVR_NOTIFY_CREATED_RECORD";
		case E_XPVR_NOTIFY_START_RECORD:
			return "E_XPVR_NOTIFY_START_RECORD";
		case E_XPVR_NOTIFY_STOP_RECORD:
			return "E_XPVR_NOTIFY_STOP_RECORD";
		case E_XPVR_NOTIFY_DESTROYED_RECORD:
			return "E_XPVR_NOTIFY_DESTROYED_RECORD";
		case E_XPVR_NOTIFY_CREATED_PLAY:
			return "E_XPVR_NOTIFY_CREATED_PLAY";
		case E_XPVR_NOTIFY_START_PLAY:
			return "E_XPVR_NOTIFY_START_PLAY";
		case E_XPVR_NOTIFY_STOP_PLAY:
			return "E_XPVR_NOTIFY_STOP_PLAY";
		case E_XPVR_NOTIFY_DESTROYED_PLAY:
			return "E_XPVR_NOTIFY_DESTROYED_PLAY";
		case E_XPVR_NOTIFY_SPEED:
			return "E_XPVR_NOTIFY_SPEED";
		case E_XPVR_NOTIFY_OFFSET:
			return "E_XPVR_NOTIFY_OFFSET";
		case E_XPVR_NOTIFY_REACHED_BEGIN:
			return "E_XPVR_NOTIFY_REACHED_BEGIN";
		case E_XPVR_NOTIFY_REACHED_END:
			return "E_XPVR_NOTIFY_REACHED_END";
		case E_XPVR_NOTIFY_REACHED_INTERRUPTION:
			return "E_XPVR_NOTIFY_REACHED_INTERRUPTION";
		case E_XPVR_NOTIFY_REACHED_NEW_EVENT: /*NEW_RB*/
			return "E_XPVR_NOTIFY_REACHED_NEW_EVENT";
		case E_XCATALOG_NOTIFY_PROGRAM_DELETED:
			return "E_XCATALOG_NOTIFY_PROGRAM_DELETED";
			/*internal notifications (inside PSC)*/
		case E_PSC_NOTIFY_INTERNAL_SCHEDULER:
			return "E_PSC_NOTIFY_INTERNAL_SCHEDULER";
		case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_TIMER:
			return "E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_TIMER";
		case E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_DISK_POWER_CHANGE:
			return "E_PSC_NOTIFY_INTERNAL_DISK_MONITOR_DISK_POWER_CHANGE";
		case E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE:
			return "E_PSC_NOTIFY_INTERNAL_XSEMS_CHANGE";
		case E_XCATALOG_NOTIFY_PROGRAM_REMINDER:
			return "E_XCATALOG_NOTIFY_PROGRAM_REMINDER";
		case E_XCATALOG_NOTIFY_PROGRAM_ADDED:
			return "E_XCATALOG_NOTIFY_PROGRAM_ADDED";
		case E_XCATALOG_NOTIFY_PROGRAM_UPDATED:
			return "E_XCATALOG_NOTIFY_PROGRAM_UPDATED";
		case E_XPVR_NOTIFY_TUNING_STATE_CHANGED:
			return "E_XPVR_NOTIFY_TUNING_STATE_CHANGED";
			/* to end the notifications */
		case E_XNOTIFY_TYPE_EXTERNAL_LAST:
			return "E_XNOTIFY_TYPE_EXTERNAL_LAST";
		default:
			break;
		}
		return "XNOTIFY_TYPE UKNOWN";
}

PUBFUNC char *TYPE2STR_Xprop( _in_ /* E_XCATALOG_PROP &
								   E_XCATALOG_PROP_INTERNAL*/
								   const int prop_num )
{
	char ret[10];
	strcpy(ret,"UNKNOWN");
	return ret;
}

#if 0
PUBFUNC XSTATUS XSETUP_GetSingleTuner (
									   _out_  XBOOL *singleTuner )
{
	*singleTuner = XFALSE;
	return XSTATUS_OK;
}
#endif

static XUCHAR num_of_tuners_per_fe[XLAST_FRONTEND];
XSTATUS XMW_SetTotalFrontendsOfType(_in_ const XFRONTEND_TYPE front_end_type ,_in_ XUCHAR number_of_frontends/* \XRPC OUT */)
{
	if ( front_end_type < XLAST_FRONTEND )
			num_of_tuners_per_fe [front_end_type] = number_of_frontends;

	return X_OK;
}


XSTATUS XMW_GetTotalFrontendsOfType(_in_ const XFRONTEND_TYPE front_end_type ,_out_ XUCHAR *number_of_frontends/* \XRPC OUT */)
{
	*number_of_frontends = num_of_tuners_per_fe[front_end_type];
	return X_OK;
}
XSTATUS XMW_LOCATOR_GetFrontEndType (_in_ const XLOCATOR   *src_locator/* \XRPC IN */, _out_ XFRONTEND_TYPE *frontend_type/* \XRPC OUT */ )
{
	XUSHORT programId;

	programId = (src_locator->type.event.service_id[0] << 8) | src_locator->type.event.service_id[1];

	if(programId > 0 && programId < 100)
	{
		*frontend_type = XSATELLITE_FRONTEND;
	}
	else if (programId >= 100 && programId < 200)
	{
		*frontend_type = XTERRESTRIAL_FRONTEND;
	}

	return XSTATUS_OK;
}

#ifdef _POSIX 
XSTATUS XTVServicesMWSendMsg (XMSG *msg)
{
    RCM_ReceiveMessage(msg);
	return(XSTATUS_OK);
}
#endif

PUBFUNC XSTATUS XUTIL_SendMessage (XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC(XUTIL_SendMessage)

    XSTATUS stat;
    stat = X_OK;

if ((pMsg->XTYPE >= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_START) &&
								(pMsg->XTYPE <= E_XUTILS_NOTIFY_INTERNAL_ALARM_MODULE_END)) {
	stat = ALARM_ReceiveMessage(pMsg);
}

//    XTVServicesMWSendMsg (pMsg);

    return stat;

}

#if 0
PUBFUNC XSTATUS XUTIL_IsTimeAvailable (XBOOL *is_init)
{
    XDEBUG_DEFINE_FUNC(XUTIL_IsTimeAvailable)

    XSTATUS stat = X_OK;
    *is_init = XTRUE;
//    *is_init = Psc_time_available;
    return stat;
}
#endif

XSTATUS XINIT_GetTimeout(_out_	XDURATION *pTimeout	 )
{
	return 0;
}

XSTATUS XINIT_SetTimeElapsed(	XDURATION elapsed_duration	 )
{
	return 0;
}

  XSTATUS XDEVMAN_AddDevicesNativeUser(XCHAR* pcUserName,
									 XDEVMAN_LOGICAL_DEVICE_TYPE deviceType,
									 XDEVMAN_NATIVE_USER_CALLBACK cbkNotify,
									 XULONG nUserData,
									 XDEVMAN_USER_HANDLE* phDeviceUser)
  {
	  return 0;
  }

  PUBFUNC XSTATUS DEVICEMAN_UnregisterClient(_in_ DEVICEMAN_CLIENT_HANDLE hClient)
  {
	  return 0;
  }

  PUBFUNC XSTATUS XTV_SendMessage (XMSG *msg)
  {
	  return 0;
  }

  PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxSizeByBitrate(XDURATION duration,
													  XULONG max_bitrate,
													  XULONG ave_bitrate,
													  XULONG* size _out_)
  {
	  return 0;
  }
#if 0
  static XUCHAR num_of_tuners_per_fe[XLAST_FRONTEND];
  XSTATUS XMW_SetTotalFrontendsOfType(_in_ const XFRONTEND_TYPE front_end_type ,_in_ XUCHAR number_of_frontends/* \XRPC OUT */)
  {
                  if ( front_end_type < XLAST_FRONTEND )
                                                  num_of_tuners_per_fe [front_end_type] = number_of_frontends;
  
                  return X_OK;
  }

  
  XSTATUS XMW_GetTotalFrontendsOfType(_in_ const XFRONTEND_TYPE front_end_type ,_out_ XUCHAR *number_of_frontends/* \XRPC OUT */)
  {
                  *number_of_frontends = num_of_tuners_per_fe[front_end_type];
                  return X_OK;
  }
 #endif 

 
