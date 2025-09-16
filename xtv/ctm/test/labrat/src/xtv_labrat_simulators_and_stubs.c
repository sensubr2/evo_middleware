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
/*#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <assert.h>
#include <time.h>
#include <stdlib.h>
#include <sqlite3.h>
#include <malloc.h>
*/
#include <stdio.h>
#include <string.h>
/* project include files */
#include "xtvser_common.h"
#include "xtvtypes.h"
#include "xporting.h"
#include "xt_t048.h"
#include "tdate.h"
#include "xtv1_037.h"
#include "port2posix.h"
#include "alarm.h"

/*#include "xinfo.h"
#include "ctlg.h"
#include "rcm.h"
#include "rcm_common.h"

*/
#include "diskprint.h"


#include "xtv_labrat_simulators_and_stubs.h"
#include "ctm_ft_xdebug.h"

#ifdef _FILE_NAME_
#undef _FILE_NAME_
#endif /* _FILE_NAME_ */

#define _FILE_NAME_	"labrat_simulators"

/************************************************************************/
/* Forward declarations                                                 */
/************************************************************************/
PUBFUNC XSTATUS CTM_STUB_Lock (void);
PUBFUNC XSTATUS CTM_STUB_Unlock (void);

PUBFUNC void MSG_TASK_MessageLoop(_in_ void *data);

/************************************************************************/
/* Variables                                                            */
/************************************************************************/
/* Global flag denoting whether assert is enabled or not */
static XBOOL is_assert_enabled = XTRUE; /* Default */

/* Task synchronization semaphore, used in CTMTask.cpp */
void* task_sync_sem; 


/************************************************************************/
/* Constants                                                            */
/************************************************************************/


/************************************************************************/
/* XDEBUG stubs                                                         */
/************************************************************************/
/* Stub for xtv_version */
char * XTV_VER_VersionName(void)
{
	return "MOCK_CTM_VersionString";
}


/************************************************************************/
/* Alarm simulators														*/
/************************************************************************/
#define MAX_ALARMS (10)

typedef struct _CTMSTUB_ALARM_REL
{
	ALARM_REL	*alarm_rel;
	XULONG		alarm_set_time; /* Time in which alarm was set */
} CTMSTUB_ALARM_REL; 


XULONG system_current_time_in_sec; /* Used in TDATE simulator therefore not a static variable */


static ALARM_ABS *abs_alarms[MAX_ALARMS];
static int num_abs_alarms = 0;

static CTMSTUB_ALARM_REL rel_alarms[MAX_ALARMS];
static int num_rel_alarms = 0;

/* Global message, used to kill thread of RMG Message Queue. */
XUSHORT CANCEL_TASK = 1;

/* Use in sending message simulation */
unsigned long task_handle = 0xffffffff;

XBOOL	first_init = XTRUE;

PUBFUNC XSTATUS ALARM_SetABS(ALARM_ABS *pTimer)
{
	CTM_STUB_Lock();

	XDEBUG_ASSERT(num_abs_alarms < MAX_ALARMS);
	abs_alarms[num_abs_alarms] = pTimer;
	num_abs_alarms++;
	CTM_STUB_Unlock();

	return X_OK;
}
PUBFUNC XSTATUS ALARM_ClearABS(ALARM_ABS *pTimer)
{
	int i;
	XSTATUS stat = X_ERROR;

	CTM_STUB_Lock();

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
	CTM_STUB_Unlock();

	return stat;
}


XSTATUS ALARM_SetREL(ALARM_REL *pTimer)
{
	CTM_STUB_Lock();

	XDEBUG_ASSERT(num_rel_alarms < MAX_ALARMS);
	rel_alarms[num_rel_alarms].alarm_rel = pTimer;
	rel_alarms[num_rel_alarms].alarm_set_time = system_current_time_in_sec;
	num_rel_alarms++;
	
	CTM_STUB_Unlock();
	return X_OK;
}
XSTATUS ALARM_ClearREL(ALARM_REL *pTimer)
{
	int i;
	XSTATUS stat = X_ERROR;
	
	CTM_STUB_Lock();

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
	CTM_STUB_Unlock();

	return stat;
}


/************************************************************************/
/* Time & timers simulators												*/
/************************************************************************/


/* Triggers alarms based on the variable system_current_time_in_sec */
static void triggerAlarms(void)
{
	int i;
	XTIME current_time;
	XTIME rel_alarm_time;

	ALARM_ABS *abs_alarm;
	CTMSTUB_ALARM_REL rel_alarm;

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


PUBFUNC XSTATUS CTMSTUB_TIME_SetClock(XULONG current_time_in_sec)
{
	XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "Time in seconds %d", current_time_in_sec);

	CTM_STUB_Lock();
	system_current_time_in_sec = current_time_in_sec;
	triggerAlarms();

	CTM_STUB_Unlock();

	return X_OK;
}

/************************************************************************/
/* Semaphore simulator                                                  */
/************************************************************************/
#define NULL ((void*)0)
static void * ctlg_sem = NULL;
int ctlg_lock_count = 0;
unsigned int locking_task_id = 0;
PUBFUNC XSTATUS CTM_STUB_Lock (void)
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

PUBFUNC XSTATUS CTM_STUB_Unlock (void)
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

/************************************************************************/
/* Stubs for XTV initialization and termination                         */
/************************************************************************/


/*---------------------------------------------------------------------------*/
PUBFUNC void MSG_TASK_MessageLoop(_in_ void *data)
/*!<
\Description: The main message loop of STUBS
\Parameters:
\- data : OS specific data
\Returns:
\*---------------------------------------------------------------------------*/
{

	XMSG	msg;
	int		res;

	while (task_handle == 0xffffffff)
	{
		X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec()/4 );
	}

	while (1)
	{
		res = X_NDS_OS_Get_MessageEx (task_handle, &msg, sizeof(msg));
		if (res == X_NDS_OS_STATUS_OK)
		{
			if (msg.type == CANCEL_TASK)
			{
				/* returning from this function is same as killing the thread */
				return;
			}
			/* Notify CTM ------- Requires new API */
			//CTM_ReceiveMessage(&msg);
		}
	}

}

/* Sending messages */
PUBFUNC XSTATUS XTVServicesMWSendMsg(XMSG *msg)
{

	XSTATUS	stat = X_OK;


	stat = X_NDS_OS_Send_MessageEx(task_handle, msg, sizeof(XMSG)); 

	return X_OK;
}

PUBFUNC XSTATUS CTMSTUB_XTV_Init(void)
{

	XSTATUS	stat;
	
	XDEBUG_Init();

	XDEBUG_Start();
	
	/* Process for messages handling */
	if (first_init)
	{
		stat = X_NDS_OS_CreateProcess("MSG_TASK", MSG_TASK_MessageLoop, X_NDS_OS_PRIORITY_10, 1024*10, 10,	sizeof (XMSG), &task_handle );
		/* Create thread for message queue only once.*/
		first_init = XFALSE;
	}

	num_abs_alarms = 0;
	num_rel_alarms = 0;
	ctlg_lock_count = 0;
	CTMSTUB_XDEBUG_EnableAssert(); /* Default */
	return X_OK;
}


PUBFUNC XSTATUS CTMSTUB_XTV_Term()
{
	return X_OK;
}

/************************************************************************/
/* Functions for enabling / disabling assertions						*/
/************************************************************************/

PUBFUNC XSTATUS CTMSTUB_XDEBUG_EnableAssert(void)
{
	if (XFALSE == is_assert_enabled)
	{
		XDEBUG_Perform_Cmd(FIXED_MENU_E, ABORT_DISABLED_E, 0 /* menu value */);
		is_assert_enabled = XTRUE;
	}
	return X_OK;
}

PUBFUNC XSTATUS CTMSTUB_XDEBUG_DisableAssert(void)
{
	if (XTRUE == is_assert_enabled)
	{
		XDEBUG_Perform_Cmd(FIXED_MENU_E, ABORT_DISABLED_E, 0 /* menu value */);
		is_assert_enabled = XFALSE;
	}
	return X_OK;
}

/************************************************************************/
/* XI64 simulator                                                       */
/************************************************************************/

void XI64Set(XI64* ptarget, const XI64* porigin)
{
	if(porigin) {
		*ptarget = *porigin;
	} else {
		ptarget->DontUseIt[0] = 0;
		ptarget->DontUseIt[1] = 0;
	}
}

void	XI64SetLong(XI64* ptarget, XLONG high, XULONG low) 
{
	ptarget->DontUseIt[0] = low;
	ptarget->DontUseIt[1] = high;
}
void	XI64GetLong(const XI64* ptarget, XLONG* phigh, XULONG* plow)
{
	*plow = ptarget->DontUseIt[0];
	*phigh = ptarget->DontUseIt[1];
}

XBOOL64	XI64Equal0(const XI64* ptarget)
{
	return (XBOOL64)((ptarget->DontUseIt[0] == 0) &&
		(ptarget->DontUseIt[1] == 0));
}

XBOOL64	XI64Negative(const XI64* ptargetf)
{
	return (ptargetf->DontUseIt[1] < 0);
}

void	XI64Sub(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin - *poffset */
{
	XULONG	org_poriginf_zero = (XULONG)poriginf->DontUseIt[0];
	XULONG	org_poffset_zero =  (XULONG)poffsetf->DontUseIt[0];

	presultf->DontUseIt[1] = poriginf->DontUseIt[1] - poffsetf->DontUseIt[1];
	presultf->DontUseIt[0] = poriginf->DontUseIt[0] - poffsetf->DontUseIt[0];

	if (org_poriginf_zero < org_poffset_zero)
		presultf->DontUseIt[1] -=1;
}

void XI64Add(XI64* presultf, const XI64* poriginf, const XI64* poffsetf) /* *presult = *porigin + *poffset */
{
	XLONG 	add2high=0;
	XBOOL64	chk4carry=XTRUE;

	if(((signed)poriginf->DontUseIt[0] < 0)&&((signed)poffsetf->DontUseIt[0] < 0))	{
		add2high=1;
		chk4carry=XFALSE;
	}
	else if(((signed)poriginf->DontUseIt[0] >= 0)&&((signed)poffsetf->DontUseIt[0] >= 0))	{
		add2high=0;
		chk4carry=XFALSE;
	}

	presultf->DontUseIt[0] = poriginf->DontUseIt[0] + poffsetf->DontUseIt[0];
	presultf->DontUseIt[1] = poriginf->DontUseIt[1] + poffsetf->DontUseIt[1];

	if (chk4carry==XTRUE)
		add2high=((signed)presultf->DontUseIt[0] >= 0 ) ? 1 : 0;

	presultf->DontUseIt[1] += add2high;
}

char*	XI64ToChar(const XI64* ptarget)
{
	XLONG  high;
	XULONG low;
	static char	s_buffer[50];

	if(ptarget) {
		XI64GetLong(ptarget, &high, &low);
		sprintf(s_buffer,"(%ld, %lu)", high, low);
	} else
		strcpy(s_buffer, "00");
	return s_buffer;
}

XBOOL64	XI64GE(const XI64* ptargetf, const XI64* poriginf)
{

	if (ptargetf->DontUseIt[1] > poriginf->DontUseIt[1])
		return XTRUE;

	if (ptargetf->DontUseIt[1] < poriginf->DontUseIt[1])
		return XFALSE;

	return ((unsigned)ptargetf->DontUseIt[0] >= (unsigned)poriginf->DontUseIt[0]);

}

/************************************************************************/
/* XTVFS simulator														*/
/************************************************************************/
XTVFSSTATUS XTVFS_Close(					/* close the file */
						xtvfsFile	handle			/* in, The file handle */
						)
{
	return X_OK;
}


int         XTVFS_Read(						/* Reads a designated number of bytes from a file. Returns actual number of readen bytes */
					   xtvfsFile	handle,			/* in, The file handle */
					   char*		buffer,			/* out, array that obtains the data from the file */
					   int			numbytes		/* in, total number of bytes to read */
					   )
{
	char temp[188] = {'G', '\x1F', '\xFF', '\x10', 'N', 'D', 'S', ' ', 'F', 'i', 'l', 'e', ' ', 'F', 'o', 'r', 'm', 'a', 't', '\0', '\x01', '\0', '\xBC', '\x01', '\0', '\a', '\f', '\x01', '\0', '\0', '\0', '\0', '\0', '\0', '\0', 'J', '\0', '\x01', '\0', '\x01', '\0', '<', '\xA0', '\b', 'A', 'S', 'S', 'E', 'T', ' ', 'I', 'D', '\0', '\0', '\0', '\x02', '\0', '\x02', '\0', '\x13', '\x01', '$', 'h', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\xBC', '\0', '\0', '\0', '\0', '\x02', 'K', '\x7F', 'D', '\0', '\x02', '\0', '\x13', '\x03', '\x1D', '\xE5', '\0', '\0', '\0', '\0', '\x02', 'K', '\x80', '\0', '\0', '\0', '\0', '\0', '\0', '\x04', '\x81', '&', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\0', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF', '\xFF'};

	int i;
	
	for (i=0;i<188;i++)
		*(buffer+i) = temp[i];

	*(buffer+188) = '\n';
	//a = sprintf(buffer,"%s","G\x1F\xFF\x10NDS File Format\x00\x01\x00\xBC\x01\x00\a\f\x01\x00\x00\x00\x00\x00\x00\x00J\x00\x01\x00\x01\x00<\xA0\bASSET ID\x00\x00\x00\x02\x00\x02\x00\x13\x01$h\x00\x00\x00\x00\x00\x00\x00\xBC\x00\x00\x00\x00\x02K\x7F");
	//b = sprintf(buffer,"%s%s",buffer,"D\x00\x02\x00\x13\x03\x1D\xE5\x00\x00\x00\x00\x02K\x80\x00\x00\x00\x00\x00\x00\x04\x81&\x00\x00\x00\x00\x00\x00\x00\x00\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF\xFF");
	//a = sprintf(buffer,"%s","G.ÿ.NDS File Format.¼...J..< .ASSET ID....$h¼.KD....å.K€.&ÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿÿ");
	return numbytes;

}

XTVFSSTATUS XFS_Open(						/* Open file */
					 char*			filename,	/* in, The name of the recorded file to open */
					 xtvfsMode		mode,		/* in, mode of the file to open */
					 XI64*			pfilesize,	/* for future use */
					 xtvfsFile*		handle		/* out, file handle of the opened file */
					 )
{
	return X_OK;
}

XTVFSSTATUS XTVFS_Delete(							/* Deletes a file. */
				char*		fileName				/* in, The name of the file to delete */
				)
{
	XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "XTVFS_Delete: Deleting TOC file in path %s", fileName);
	return XTVFS_SUCCEED;
}



/************************************************************************/
/* MS simulator (for invoking callbacks                                 */
/************************************************************************/

PUBFUNC XSTATUS CTMSTUB_MSNFY_STATE(MSNFY_State		   func,
									XCONNECTION	       xcon,
									MS_STATUS	       error_state_status,
									MS_ITEM_STATE      newState)
{
	func(xcon, error_state_status, newState);
	return X_OK;
}

PUBFUNC XSTATUS CTMSTUB_MSNFY_EOF(MSNFY_EOF			   func,
								  XCONNECTION	       xcon,
								  XBOOL				   isEof)
{
	func(xcon, isEof);
	return X_OK;
}

PUBFUNC XSTATUS CTMSTUB_MSNFY_INFO(MSNFY_PDL_ItemInfo		func,
								   XCONNECTION				xcon,
								   MS_STATUS				status,
								   const MS_PDL_ITEM_INFO	*p_info)
{
	func(xcon, status, p_info);
	return X_OK;
}

PUBFUNC XSTATUS CTMSTUB_MSNFY_PROGRESS(	MSNFY_MonitorEvent	func,
									   XCONNECTION xcon, XULONG monitorId,
									   MS_STATUS status, const MS_ITEM_EVENT *p_event)
{
	func(xcon, monitorId, status, p_event);
	return X_OK;
}

/************************************************************************/
/* FLM helpers                                                          */
/************************************************************************/
/*
static FLM_CallbackObject persistentCbObj;
static FLM_OPTION_VALUE_LIST persistentValListObj;
static FLM_OPTION_VALUE	persistentFlmOptValue[MAX_FLM_OPT_SIZE];
static CTMSTUB_FLM_OPTION_VALUE_LIST persistentStubValListObj;
static CTMSTUB_FLM_OPTION_VALUE	persistentStubFlmOptValue[MAX_FLM_OPT_SIZE];
static void INT_CTMSTUB_PersistFlmObj(FLM_CallbackObject* cb, FLM_CallbackObject** persistentCB)
{
	persistentCbObj = *cb;
	*persistentCB = &persistentCbObj;
}
static void INT_CTMSTUB_PersistFlmValueList(FLM_OPTION_VALUE_LIST* valList, FLM_OPTION_VALUE_LIST** persistentValList)
{
	persistentValListObj = *valList;
	*persistentValList = &persistentValListObj;
}

static void INT_CTMSTUB_PersistFlmStubValueList(CTMSTUB_FLM_OPTION_VALUE_LIST* stubValList, CTMSTUB_FLM_OPTION_VALUE_LIST** persistentValList)
{
	int i;

	persistentStubValListObj.optValues = persistentStubFlmOptValue;
	persistentStubValListObj.count = stubValList->count;
	for (i = 0; i < stubValList->count; ++i)
	{
		persistentStubValListObj.optValues[i].opt = stubValList->optValues[i].opt;
		strcpy (&(persistentStubValListObj.optValues[i].value), stubValList->optValues[i].value);
	}
	*persistentValList = &persistentStubValListObj;
}


FLM_STATUS CTMSTUB_FLM_Open(FLM_CallbackObject* cb)
{
	FLM_CallbackObject* persistentCB;

	INT_CTMSTUB_PersistFlmObj(cb, &persistentCB);

	return FLM_Open(persistentCB);
}


FLM_STATUS CTMSTUB_FLM_SetOpt(FLM_Handle handle, CTMSTUB_FLM_OPTION_VALUE_LIST* optList)
{
	CTMSTUB_FLM_OPTION_VALUE_LIST* persistentStubValList;
	FLM_OPTION_VALUE_LIST	valList;
	FLM_OPTION_VALUE_LIST	*persistentValList;
	int i;

	INT_CTMSTUB_PersistFlmStubValueList(optList, &persistentStubValList);

	valList.optValues = persistentFlmOptValue;
	valList.count = persistentStubValList->count;
	for (i = 0; i < persistentStubValList->count; ++i)
	{
		valList.optValues[i].opt = persistentStubValList->optValues[i].opt;
		valList.optValues[i].value = &(persistentStubValList->optValues[i].value);
	}

	INT_CTMSTUB_PersistFlmValueList(&valList, &persistentValList);
	return FLM_SetOpt(handle, persistentValList);
}
*/
/* Globals for storing parameters given by FLM in order to send notifications from HTTP stack */
static notify_t gNotify;
static void*	gTag;
static handle_t gSessionHandle;
o_http_handle_t SIM_o_http_req_open(http_hdr_t_ hdr, char *url, http_method_t method, void *tag, 
								notify_t notify, handle_t session_handle,
								char *data, size_t len)
{
	gNotify = notify;
	gTag = tag;
	gSessionHandle = session_handle;
	return HTTP_NO_COND;
}
/*
int32 CTMSTUB_FLM_NotifyHttpResponse(int32 event, int32 detail)
{
	return gNotify(gSessionHandle, event, gTag, detail);
}
*/

/************************************************************************/
/* Listeners simulator (for invoking callbacks                                 */
/************************************************************************/

PRVFUNC void ImpexpCtmProgressListener(CTM_TRANSFER_HANDLE transfer_handle, CTM_LISTENER_PROGRESS_NOTIFY_EVENT event,
									   CTM_LISTENER_NOTIFY_PARAMS_HANDLE paramHandle) 
{

   XSTATUS stat = X_OK;
   XULONG userData = 0;
   XI64	currByteCount, fileCount;
   XDURATION prevTimeStamp;
   //SESSION_ENTRY *session;

   XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "ImpexpCtmProgressListener: paramHandle=0x%x", paramHandle);

   //XDEBUG_DEFINE_FUNC_INFO("ImpexpCtmProgressListener");

   stat = CTM_LISTENER_GetUserData(paramHandle, &userData);
   XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "ImpexpCtmProgressListener: userData=0x%x", userData);
   //XERR_OK_AB_PRINT(stat);

   /*
   stat = ImpexpGetSessionFromHandle((IMPEXP_HANDLE)userData, &session);
   XERR_OK_AB_PRINT(stat);
	*/

   switch (event) {
	case E_CTM_LISTENER_PROGRESS_NOTIFY_EV_REPORT:

		//DO I NEED TO LOCK???

		stat = CTM_LISTENER_GetCurrByteCount(paramHandle, &currByteCount);
		XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "ImpexpCtmProgressListener: currByteCount=%s", XI64ToChar(&currByteCount));
		//XERR_OK_AB_PRINT(stat);

		stat = CTM_LISTENER_GetFileByteCount(paramHandle, &fileCount);
		XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "ImpexpCtmProgressListener: currFileCount=%s", XI64ToChar(&fileCount));

		stat = CTM_LISTENER_GetPrevTimeStamp(paramHandle, &prevTimeStamp);
		//XERR_OK_AB_PRINT(stat);
		break;

	default:
		break;									   
   }

   //ImpexpDebug();
   //XDEBUG_EXIT_POINT;
}

PRVFUNC void StateListenerCB(	CTM_SESSION_HANDLE session,
								CTM_TRANSFER_HANDLE transfer, CTM_CONTENT_TYPE tranfer_type, CTM_TRANSFER_EVENT event,
								CTM_LISTENER_NOTIFY_PARAMS_HANDLE params)
{
	XSTATUS stat = X_OK;
	CTM_NFY_EXT_INFO_VAL info;
	CTM_TRANSFER_ERROR	error;

	stat = CTM_LISTENER_GetExtendedInfo(params, E_CTM_LISTENER_NFY_URL_REDIRECTION, &info);
	XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "StateListenerCB: info=%s", info.pUrlRedirection);

	stat = CTM_LISTENER_GetErrorCode(params, &error);
	XDEBUG_LAB_LOG_1(XDEBUG_LEVEL_HIGH_REPORT | XDEBUG_LABU_MSG_FLAG, "StateListenerCB: error=%d", error);
}

PUBFUNC XSTATUS CTMSTUB_LISTENER_AttachProgressListener(CTM_TRANSFER_HANDLE transfer,
														CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
														CTM_LISTENER_HANDLE *pListener_handle)
{
	return CTM_LISTENER_AttachProgressListener(transfer,ImpexpCtmProgressListener,bag,pListener_handle);
}

PUBFUNC XSTATUS CTMSTUB_LISTENER_AttachStateListener(CTM_TRANSFER_HANDLE transfer,
													CTM_LISTENER_REQUEST_PARAMS_HANDLE bag,
													CTM_LISTENER_HANDLE *pListener_handle)
{
	return CTM_LISTENER_AttachStateListener(transfer,StateListenerCB,bag,pListener_handle);
}

