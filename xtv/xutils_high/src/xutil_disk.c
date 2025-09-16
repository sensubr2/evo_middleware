/*****************************************************************************\
  Copyright (C) 2005  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <assert.h>
#include <string.h>
#include <errno.h>
#endif


#include <stdarg.h>
#include <stdio.h>
/* project include files */
#include "xdebug_ng.h" 
#include "xutils_common.h"
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#include "sam.h"
#endif
#include "xtvfsapi.h"
#include "xtvhdtests.h"
#include "xt_t048.h"
#include "xtv1_037.h"
#include "xsetup.h"
#include "xutils.h"
#include "xinfo.h"
#include "ctlg.h"
#include "xutil_disk.h"
#include "x37_utils_high.h"
#include "xdevman_xtv.h"
#include "x37_xdevman.h"

#ifdef XTVSER_CONFIG_PDM_ON
    #include "pdmapi.h"
#endif/*XTVSER_CONFIG_PDM_ON*/

#include "xinfo.h"
#include "ctlg.h"
#include "xinit_int.h"
#include "alarm.h"
#include "fsm.h"
#include "tdate.h"
#include "xclient.h"




extern XSTATUS PANEL_DeleteFile  (_in_  XCHAR* file_name);

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__, UTLH)

/* disk drive name */
#define XTV_DRIVE "A:\\"
#ifdef XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE
#define MAX_ENUM_FILES ((XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE) * 20)
#else  /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */
#define MAX_ENUM_FILES 20000 /* max file num for enumeration*/
#endif /* XTVSER_CONFIG_PROJECT_XCATALOG_MAX_SIZE */

#define FORMAT_DELAY   5000

#define XUTIL_DISK_ID			info.c[0]
#define XUTIL_DISK_TEST_ID 		info.c[1]
#define XUTIL_DISK_TEST_RES 	info.c[2]
#define XUTIL_DISK_TEST_INTERP 	info.c[3]



typedef enum E_XUTIL_DISK_MSG_TYPE_ {
	E_XUTIL_DISK_MSG_TYPE_DISK_CHECK_RESULT = E_XUTILS_NOTIFY_INTERNAL_XUTIL_DISK_MODULE_START,   /* message containing HDD test results */
	E_XUTIL_DISK_MSG_TYPE_GHOST_CLEANUP_START,
	E_XUTIL_DISK_MSG_TYPE_GHOST_CLEANUP_PROCESS_NEXT_EVENT
} E_XUTIL_DISK_MSG_TYPE;

/* Possible XUTIL FSM inputs */
typedef enum XUTIL_INPUT_ {
    	E_XUTIL_DISK_INP_NONE = 0,
	E_XUTIL_DISK_INP_GHOST_CLEANUP_START,
	E_XUTIL_DISK_INP_GHOST_CLEANUP_PROCESS_NEXT,
	E_XUTIL_DISK_INP_GHOST_CLEANUP_ERROR,
	E_XUTIL_DISK_INP_GHOST_CLEANUP_FINISH,	
	E_XUTIL_DISK_INP_GHOST_CLEANUP_ABORT,
	E_XUTIL_DISK_INP_LAST	
} XUTIL_INPUT;

/* Possible XUTIL FSM states (internal) */
typedef enum XUTIL_INT_ST_
{
	E_XUTIL_GHOST_CLEANUP_ST_NONE = 0,
	E_XUTIL_GHOST_CLEANUP_ST_START,
	E_XUTIL_GHOST_CLEANUP_ST_PROCESSING,	
	E_XUTIL_GHOST_CLEANUP_ST_PROCESS_FINISHED,
	E_XUTIL_GHOST_CLEANUP_ST_PROCESS_ABORT,
	E_XINIT_INT_ST_LAST
} XINIT_INT_ST;

/*maximum number of components which participate in the cleanup process*/
#define MAX_CLEANUP_PROCESS_REGISTRATIONS 2

#define XTVSER_GHOST_FILES_CLEANUP_DELAY_IN_MS     			(3 * MILI_PER_SEC) /* 3 ms */
#define XTVSER_TIME_RESOLUTION_FILE_LAST_MODIFICATION 	(60*60)  /* 1 hour in seconds */

/* project should provide us the Resolution time in seconds like below 
example: PROJECT_DEFINES += XTVSER_CFG_GHOST_CLEANUP_RESOLUTION_TIME=7*24*3600 (for 7 days)*/
#ifndef XTVSER_CFG_GHOST_CLEANUP_RESOLUTION_TIME
	#define XUTIL_DISK_TIME_RESOLUTION_FOR_GHOST_CLEANUP 	(3*24*3600)
#else
	#define XUTIL_DISK_TIME_RESOLUTION_FOR_GHOST_CLEANUP		(XTVSER_CFG_GHOST_CLEANUP_RESOLUTION_TIME) 
#endif

#ifdef XTVSER_FEATURE_HDD_EXTENDER
#define XTVSER_GHOST_FILES_EXTERNAL_DELAY_CLEANUP			(3*MILI_PER_SEC)
#define XTVSER_GHOST_EXTERNAL_FILES_TO_DELETE					50
#endif
typedef struct XUTIL_CLEANUP_PROCESS_FUNCS_
{
	PRE_CLEANUP_PROCESS_FUNC pre_cleanup_func;
	CHECK_IS_IN_DB_FUNC is_in_db_func;
	POST_CLEANUP_PROCESS_FUNC post_cleanup_func;
} XUTIL_CLEANUP_PROCESS_FUNCS;

#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
#define XUTILS_HIGH_SAM_CLIENT_ID (15)
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/

/* Disk Check flag */
static XBOOL Is_Disk_in_Check = XFALSE;

/*array for cleanup process registration functions*/
static XUTIL_CLEANUP_PROCESS_FUNCS Cleanup_Process_Array[MAX_CLEANUP_PROCESS_REGISTRATIONS];

/* handle of finite state machine */
static XHANDLE			Xutils_diskFsm = 0;
static int 					Xtvfs_context = 0;
static xtvfsStatusObject  	Xutil_fsStat;
static ALARM_REL 		Ghostcleanup_Alarm;
static XULONG 			XUtils_GhostCleanupInterval = XUTIL_DISK_TIME_RESOLUTION_FOR_GHOST_CLEANUP;

extern XDEVMAN_USER_HANDLE XutilsHighDeviceUser;
#ifdef XTVSER_FEATURE_HDD_EXTENDER
static int 					Xtvfs_ghost_context = 0;
static xtvfsStatusObject  	Xutil_ghost_fsStat;
static ALARM_REL 		pTimer;
static XBOOL ghost_clean_status = XFALSE;
static XCHAR drive_Letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH];
#endif
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
PRVFUNC XSTATUS XUTIL_DISK_FsSizeToPscSize (XI64 fs_size, XULONG *size);
PRVFUNC XSTATUS XUTIL_DISK_EnumerateDir(char *path);
PRVFUNC void XUTIL_DISK_DirPrint(char* fname, xtvfsStatusObject pstat);
PRVFUNC void XUTIL_DISK_CreateFullName(char *fullName, xtvfsStatusObject pstat, Nboolean isDir);
PRVFUNC XBOOL XUTIL_DISK_GetIsCleanUpProcess(void);
PRVFUNC	void XUTIL_DISK_HDDTestCallback (char * drive_id, int test_id, void *outParams);
PRVFUNC	XSTATUS XUTIL_DISK_HDDTestNotifyRes (char drive_id, int test_id, int res_code, int interp);
PRVFUNC XSTATUS XUTIL_DISK_Lock(void);
PRVFUNC XSTATUS XUTIL_DISK_UnLock(void);
PRVFUNC void XUTIL_DISK_PreDeleteGhostFiles(void);
PRVFUNC XSTATUS XUTIL_DISK_DeleteGhostFiles(void);
PRVFUNC void XUTIL_DISK_PostDeleteGhostFiles(void);
PRVFUNC XSTATUS XUTIL_DISK_DeleteGhostFile(xtvfsStatusObject pstat);

PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_Start(_in_out_ void *pReserved);
PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_ProcessNext(_in_out_ void *pReserved);
PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_ProcessFinish (_in_out_ void *pReserved);
PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_ProcessAbort (_in_out_ void *pReserved);
PRVFUNC XSTATUS  XUTIL_DISK_GhostFilesCleanupTimerSet ( void );
PRVFUNC XSTATUS XUTIL_DISK_GhostFilesCleanupTimerNotify(_in_ ALARM_REL *timer);
PRVFUNC XLONG XUTIL_DISK_CalcFileModifiedIntervel ( void );
PRVFUNC XSTATUS XUTIL_DISK_GhostFilesTerm ( void );
PRVFUNC XSTATUS XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(XCHAR driveLetter, XUSHORT *diskIndex, XDEVMAN_LOGICAL_DEVICE_HANDLE * device_handle);
#ifdef XTVSER_FEATURE_HDD_EXTENDER
PRVFUNC XSTATUS XUTILS_GhostNotify(_in_ ALARM_REL *timer);
PRVFUNC XSTATUS XUTIL_DISK_DeleteEhddGhostFile(_in_ xtvfsStatusObject pstat);
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_ConvertSizeToSeconds (_in_ XULONG size,
											_out_ XDURATION *duration);
/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_TotalDiskSizeInKB (_out_ XULONG *totalSpace,
										_out_ XULONG *freeSpace);
/*---------------------------------------------------------------------------*/
#if 0 /*Not used as multiple disk support is added*/

PRVFUNC XBOOL XUTIL_IsInternalDiskOnly (void);
#endif
/*---------------------------------------------------------------------------*/

static FSM_ENTRY XUtilsDiskEntries[] =
{
	E(  E_XUTIL_GHOST_CLEANUP_ST_NONE,								/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_START,						/* input */
		E_XUTIL_GHOST_CLEANUP_ST_START,								/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_Start ),				/* action */

	E(  E_XUTIL_GHOST_CLEANUP_ST_PROCESS_FINISHED,								/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_START,						/* input */
		E_XUTIL_GHOST_CLEANUP_ST_START,								/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_Start ),				/* action */

	E(  E_XUTIL_GHOST_CLEANUP_ST_START,								/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_ERROR,						/* input */
		E_XUTIL_GHOST_CLEANUP_ST_NONE,								/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_ProcessAbort ),		/* action */

	E(  E_XUTIL_GHOST_CLEANUP_ST_START,								/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_PROCESS_NEXT,				/* input */
		E_XUTIL_GHOST_CLEANUP_ST_PROCESSING,						/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_ProcessNext ),		/* action */

	E(  E_XUTIL_GHOST_CLEANUP_ST_PROCESSING,								/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_PROCESS_NEXT,				/* input */
		E_XUTIL_GHOST_CLEANUP_ST_PROCESSING,						/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_ProcessNext ),		/* action */

	E(  E_XUTIL_GHOST_CLEANUP_ST_PROCESSING,								/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_ERROR,						/* input */
		E_XUTIL_GHOST_CLEANUP_ST_NONE,								/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_ProcessAbort ),		/* action */

	E(  E_XUTIL_GHOST_CLEANUP_ST_PROCESSING,						/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_FINISH,						/* input */
		E_XUTIL_GHOST_CLEANUP_ST_PROCESS_FINISHED,								/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_ProcessFinish ),		/* action */

	E(  FSM_ALL_STATES,												/* state */
		E_XUTIL_DISK_INP_GHOST_CLEANUP_ABORT,						/* input */
		E_XUTIL_GHOST_CLEANUP_ST_NONE,								/* new state */
		(FSM_ACTION)XUTIL_DISK_GHOSTCLEANUP_ProcessAbort ),		/* action */		

};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

PUBFUNC void XUTIL_DISK_Init(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_Init)

	XSTATUS stat = X_OK;
	int i;
	FSM_INIT	xutils_fsminit; /* FSM initialization structure */

	for (i=0; i<MAX_CLEANUP_PROCESS_REGISTRATIONS; i++)
	{
		Cleanup_Process_Array[i].pre_cleanup_func  = XNULL;
		Cleanup_Process_Array[i].is_in_db_func	   = XNULL;
		Cleanup_Process_Array[i].post_cleanup_func = XNULL;
	}
	
	/* create the finite state machine */
  	memset( &xutils_fsminit, 0, sizeof(FSM_INIT) );

  	xutils_fsminit.num_entries  = XELEMENTS(XUtilsDiskEntries);
  	xutils_fsminit.entries      = XUtilsDiskEntries;
  	xutils_fsminit.data		  = NULL;
//  xutils_fsminit.data		  = (void *)&Xutil_fsStat;

	/* name for TRACE. max 19 chars! see init.name declaration */
	sprintf ((char *)xutils_fsminit.name, "XUTIL_DISK");

  	Xutils_diskFsm  = FSM_Init( &xutils_fsminit );

	if (Xutils_diskFsm  == 0) {
		XERR_RAISE(stat, XSTATUS_ERROR);
	}

	ALARM_ClearREL(&Ghostcleanup_Alarm);

	XDEBUG_EXIT_POINT;
	
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_Term(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_Term)

	XSTATUS stat = X_OK;
	int i;

	ALARM_ClearREL(&Ghostcleanup_Alarm);

	/* clear XUTIL_DISK FSM */
	if (Xutils_diskFsm != 0) {
		FSM_Term (Xutils_diskFsm);
		Xutils_diskFsm = 0;
	}
	
	for (i=0; i<MAX_CLEANUP_PROCESS_REGISTRATIONS; i++)
	{
		Cleanup_Process_Array[i].pre_cleanup_func  = XNULL;
		Cleanup_Process_Array[i].is_in_db_func	   = XNULL;
		Cleanup_Process_Array[i].post_cleanup_func = XNULL;
	}
	return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ReceiveMessage (XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_ReceiveMessage)

	XSTATUS stat = X_OK;
	
	switch (pMsg->XTYPE) {
	case E_XUTIL_DISK_MSG_TYPE_DISK_CHECK_RESULT:
		stat = XUTIL_DISK_HDDTestNotifyRes (pMsg->XUTIL_DISK_ID, pMsg->XUTIL_DISK_TEST_ID, 
			pMsg->XUTIL_DISK_TEST_RES, pMsg->XUTIL_DISK_TEST_INTERP);
		break;
		
	case E_XUTIL_DISK_MSG_TYPE_GHOST_CLEANUP_PROCESS_NEXT_EVENT:
			FSM_Input (Xutils_diskFsm, E_XUTIL_DISK_INP_GHOST_CLEANUP_PROCESS_NEXT);
		break;

	case E_XUTIL_DISK_MSG_TYPE_GHOST_CLEANUP_START:
			FSM_Input (Xutils_diskFsm, E_XUTIL_DISK_INP_GHOST_CLEANUP_START);
		break;
		
	default:
		break;
	};		
	
	return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxSizeByBitrate(XDURATION duration,
													  XULONG max_bitrate,
													  XULONG ave_bitrate,
													  XULONG* size _out_)
{

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_ComputeApproxSizeByBitrate)

    XSTATUS stat = X_OK;

	UNUSED_ARG(max_bitrate)

    /* ave_bitrate is bits per second. to make it kilobyte per second ,
	we need to divide it by bit per kilo byte (8*1024)
    then we can use duration*ave_bitrate.*/

    ave_bitrate = ave_bitrate / BIT_PER_KILO_BYTE;

    if (duration*ave_bitrate > 0) {
        *size = (XULONG) (duration * ave_bitrate);
    }
    else {
        /* In case of overflow */
        *size = 0;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ComputeApproxDurationByBitrate (XULONG size,
														   XULONG max_bitrate,
														   XULONG ave_bitrate,
														   XDURATION *duration _out_)
{

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_ComputeApproxDurationByBitrate)
    
	XSTATUS stat = X_OK;
	XULONG internal_ave_bitrate = 1;
	
	UNUSED_ARG(max_bitrate)

    /* ave_bitrate is bits per second. to make it kilobyte per second ,
	we need to divide it by bit per kilo byte (8*1024)
    then we can use size/ave_bitrate.    */
    
    if (ave_bitrate == 0) {
		XDEBUG_ASSERT_ZERO ("bad param - ave_bitrate is zero(0) !!");
		stat = X_ERROR;
	}
	
    if (stat == X_OK) {
		
		internal_ave_bitrate = ave_bitrate;
	    
	    ave_bitrate = ave_bitrate / BIT_PER_KILO_BYTE;
	    
		if (ave_bitrate != 0) {
	    	*duration = (XDURATION) size / ave_bitrate;
	   	} else {
	   		/* ave_bitrate may be zerro, this will happen since ave_bitrate is of type ulong, and while we devide 
			   we may get a result smaller than 1 resulting in 0 */
			
			XDEBUG_WARNING_0(0u,"ave_bitrate is now zero(0) !!");
			
			if (size < internal_ave_bitrate){
				*duration = (XDURATION) (size * BIT_PER_KILO_BYTE) / internal_ave_bitrate; 	
			} else {
				*duration = (XDURATION) (size / internal_ave_bitrate) * BIT_PER_KILO_BYTE;
			}   	
		}
	} /* if (stat == X_OK) */
    return stat;
}

#ifdef XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT  

static unsigned long timevaldiff(struct timeval * end, struct timeval * start)
{
	XDEBUG_DEFINE_FUNC(timevaldiff)
		
	unsigned long t_sec = 0;
	unsigned long t_usec = 0;

	if(end->tv_sec >= start->tv_sec )
	{

    	if(end->tv_sec > start->tv_sec || end->tv_usec >= start->tv_usec)
		{
			t_sec  = end->tv_sec - start->tv_sec;
			if(end->tv_usec < start->tv_usec)
			{
				t_sec--;
				/*Calcuation in micro seconds*/
				t_usec = 1000*1000 - (start->tv_usec-end->tv_usec);
			}
			else
				t_usec = end->tv_usec - start->tv_usec;
		}
		else
		{
			/*wrap around ?! */
			XDEBUG_LOW_REPORT_0(0u, "PROFILE_DISK_ACCESS: how did we get here?" );
			assert(0);
		}	
	}
	else
	{
			/*wrap around ?! */	
		XDEBUG_LOW_REPORT_0(0u, "PROFILE_DISK_ACCESS: how did we get here");
		assert(0);

	}
	/* FIXME : DIFF of moer than 2500 seconds can not be returned. But if u want to return more than 2500 seconds here, you have a bigger problem.*/
    return (t_sec*1000*1000 + t_usec);

}

/* This is the ext2 version which completely bypasses XDevman for now.*/
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFormat(void)
{



	XDEBUG_DEFINE_FUNC(XUTIL_DiskFormat)

  XSTATUS stat = X_OK;
	
	int exec_ret = 0;
	int waitpid_ret = 0;
	int child_pid = 0;
	int child_stat = 0; 
	struct timeval sval;
	struct timeval eval;

	XDEBUG_LOW_REPORT_0(0u, "entered");
  
  
  /* Don't Call PSC_GetFatalError in case of format because */
  /* If there's a fatal error, the box must be able to format ! */
  /* If the power was taken down during a format, the next time the box boots up */
  /* the PSC is in fatal error, and there is no way to recover from that */

  /* Set the Leds On */
  if (stat == X_OK)
    stat = XUTIL_SetAnimationLed(XTRUE);


	/* TODO: Do we check if HDD is working as expected here ?  */
	/* Do the actual formatting here */
  
    XDEBUG_LOW_REPORT_1(0u,"FORMAT exec: In parent process of pid = %d", getpid());      


	/* Uncomment this line to format in the EPG process */
	/*system("/bin/sh ex2format.sh"); */

	
	gettimeofday(&sval, 0);
	child_pid = vfork();
	if ( -1 ==	 child_pid )
	  {
		XDEBUG_ERROR_1(0u, "FORMAT exec: fork failed becase of %s!!", strerror(errno));	  
		stat = XSTATUS_ERROR;
		XDEBUG_ASSERT (stat == XSTATUS_OK);	

	  }
	
	if ( 0 ==	child_pid )
	  {
	  	int exec_ret_child = 0;
		/*We are in the child */
		XDEBUG_LOW_REPORT_1(0u,"FORMAT exec: In child process of pid = %d", getpid());	   
	
		/*execve the format script here*/
		/*TODO: The linx part size will be an argument here  */
		exec_ret_child = execve("./ex2format.sh", NULL, NULL);
		if (exec_ret_child == -1) 
		  {
			perror("execve failed because of:");
			XDEBUG_LOW_REPORT_0(0u,"FORMAT exec: launching script failed. Returning error to parent process.");	  
			_exit(-1); /*NOTE that we can exit() only from the child process.*/
		  } 
	
	  }
	


  /*We are in the parent, everything is okay with the fork. */
  XDEBUG_LOW_REPORT_1(0u,"FORMAT exec: In parent process of pid = %d", getpid());      

  /*waitpid on the child here*/
  /*return val should be pid of the child and stat_loc should be zero. */
  waitpid_ret = waitpid (child_pid, &child_stat, 0);

  if((waitpid_ret != child_pid )|| (child_stat != 0))
    {
      XDEBUG_LOW_REPORT_3(0u,"FORMAT exec: waitpid_ret =%d child_pid = %d child_stat = %d", waitpid_ret, child_pid, child_stat);
      XDEBUG_LOW_REPORT_0(0u,"FORMAT exec: running script failed. Returning error to Cmd line");      
      assert(0);
    }

  
  gettimeofday(&eval, 0);  
  XDEBUG_LOW_REPORT_1(0u, "FORMAT exec: success in %lu sec", timevaldiff(&eval, &sval)/1000000uL);


  /* Set the Leds Off */
  if (stat == X_OK)
  {
    stat = XUTIL_SetAnimationLed(XFALSE);
  }

  /* NOTE: assume a box reboot after format - so no point to turn the disk power off */
	XDEBUG_LOW_REPORT_0(0u, "XMW_WarmBoot about to be called after delay.");

	/* add a delay for now */ /*This is in addition to the actual format code which waits for the child to complete.*/
	XUTIL_Delay(20000);

	
	if (stat == X_OK)
	{
		XMW_WarmBoot();
	}
	

	XDEBUG_EXTAFTER_0(0u, "XMW_WarmBoot");

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

	return stat;


}


#else /*XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT*/

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFormat(void)
{

	XDEBUG_DEFINE_FUNC(XUTIL_DiskFormat)

  XSTATUS stat = X_OK;
  XDEVMAN_PHYSICAL_DEVICE_TYPE deviceType = E_XDEVMAN_PHYSICAL_DEVICE_TYPE_MASS_STORAGE_GENERIC;
  XDEVMAN_PHYSICAL_DEVICE_HANDLE hPDevices[XDEVMAN_MAX_DEVICES];
  XUSHORT returnedDevicesNum = 0;
  XUSHORT i = 0;
  XUSHORT j = 0;
  XDEVMAN_PHYSICAL_DEVICE_INFO phDeviceInfo;
  XDEVMAN_LOGICAL_DEVICE_INFO logDeviceInfo;
  XDEVMAN_PROCESS_INFO procInfo,suspendProcInfo;
  XBOOL diskFormatted = XFALSE;
  XBOOL dev_reg = XFALSE;
#ifdef XTVSER_FEATURE_HDD_EXTENDER 
  XDEVMAN_PHYSICAL_DEVICE_HANDLE waiting_list[XDEVMAN_MAX_DEVICES]; 
  XUSHORT num_of_session = 0;
  XUSHORT main_disk_number =0;
#endif


XDEBUG_EAPIENTER_0(0u, "");

#ifdef XTVSER_FEATURE_HDD_EXTENDER  
  for(i = 0;i < XDEVMAN_MAX_DEVICES;i++)
  {
        waiting_list[i] = XDEVMAN_ILLEGAL_HANDLE;
  }
#endif

  
  memset(&procInfo, 0, sizeof(XDEVMAN_PROCESS_INFO));
  memset(&suspendProcInfo, 0, sizeof(XDEVMAN_PROCESS_INFO));

  stat = XDEVMAN_SetDefaultProcessInfo(E_XDEVMAN_PROCESS_TYPE_FORMAT, &procInfo);
	/* switched to devman format */
	procInfo.type = E_XDEVMAN_PROCESS_TYPE_FORMAT;
	/* warm boot is called at the end of the function */
	procInfo.data.formatData.bRebootRequired = XFALSE; 

    
    suspendProcInfo.type = E_XDEVMAN_PROCESS_TYPE_DISK_SUSPEND;
    suspendProcInfo.data.formatData.bRebootRequired = XFALSE; 
  
  /* Don't Call PSC_GetFatalError in case of format because */
  /* If there's a fatal error, the box must be able to format ! */
  /* If the power was taken down during a format, the next time the box boots up */
  /* the PSC is in fatal error, and there is no way to recover from that */

  /* Set the Leds On */
  if (stat == X_OK)
    stat = XUTIL_SetAnimationLed(XTRUE);

  if (stat == X_OK)
  {
    stat = XDEVMAN_GetConnectedPhysicalDevices(deviceType, hPDevices, &returnedDevicesNum);
    XDEBUG_LOW_REPORT_2(0u,"Number of physical devices =%d, stat =%d\n", returnedDevicesNum, stat);
    if (stat == X_OK)
    {
#ifdef XTVSER_FEATURE_HDD_EXTENDER
      stat = eHDDMGR_GetActiveSessionCount(&num_of_session);
      if(num_of_session != 0 && !stat){
              stat = eHDDMGR_StopActiveSessions();
      }
      while(num_of_session != 0 &&  !stat){
          XUTIL_Delay(FORMAT_DELAY);
          stat = eHDDMGR_GetActiveSessionCount(&num_of_session);
      }
#endif
	  if(XutilsHighDeviceUser == XDEVMAN_ILLEGAL_HANDLE)
	  {
	/*  changes were done for CQ [HDR4][CR 288 Support for format disk] Unable to Format disk from EPg screen when STB is corrupted of JOPA database file*/
	  		stat = XDEVMAN_AddDevicesUser((XCHAR *)"XUTILS_HIGH", E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL, &XutilsHighDeviceUser);
			XDEBUG_LOW_REPORT_1(0u,"XDEVMAN_AddDevicesUser the client %d",stat);
			dev_reg = XTRUE;
	  }
      for (i = 0; i < returnedDevicesNum; i++)
      {
        if (hPDevices[i] == XDEVMAN_ILLEGAL_HANDLE)
        {
          XDEBUG_WARNING_1 (0u,"Got illegal device handle in index %d for physical device. contiune to next device ",i);
          XDEBUG_ASSERT_ZERO("hPDevices[i] == XDEVMAN_ILLEGAL_HANDLE");
          continue;
        }
        stat = XDEVMAN_GetPhysicalDeviceInfo(hPDevices[i], &phDeviceInfo);
        XDEBUG_LOW_REPORT_3(0u, "Physical device handle =%d, number of logical devices =%d, stat =%d\n", 
                         hPDevices[i], phDeviceInfo.nLogicalDevicesNum, stat);
        if (stat == X_OK)
        {
          for (j = 0; j < phDeviceInfo.nLogicalDevicesNum; j++)
          {
            if (phDeviceInfo.phLDevices[j] != XDEVMAN_ILLEGAL_HANDLE)
            {
              if (stat == X_OK)
                stat = XDEVMAN_GetDeviceInfo(phDeviceInfo.phLDevices[j], &logDeviceInfo);  
              XDEBUG_LOW_REPORT_5(0u,"Going to request disk format. handle =%d, disk label =%s, driver letter =%s,Capability flag =%d,stat =%d\n", 
                               phDeviceInfo.phLDevices[j],
                               logDeviceInfo.deviceSpec.diskInfo.diskLabel, 
                               logDeviceInfo.deviceSpec.diskInfo.driveLetter, 
                               logDeviceInfo.nCapabilitiesFlags,
                               stat);              
#ifdef XTVSER_FEATURE_HDD_EXTENDER
              /*Check whether the Hard disk is Main Internal Hard disk*/
              if (strncmp((char *)logDeviceInfo.deviceSpec.diskInfo.driveLetter, XTV_DRIVE, 2)==0)
              {
                /*wait till all other disks are formatted*/
                waiting_list[main_disk_number++] = phDeviceInfo.phLDevices[j]; 
                XDEBUG_LOW_REPORT_2(0u,"Wait for main device with handle = %d and drive letter = %s to be formatted last",phDeviceInfo.phLDevices[j],logDeviceInfo.deviceSpec.diskInfo.driveLetter);
                continue;
              }
#endif
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
				if ((logDeviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR) == 0 )
				{
					continue;
				}
#endif 	
              if (stat == X_OK)
		            stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, phDeviceInfo.phLDevices[j], XDEVMAN_DEVICE_NEED_SHARE);
	            if(stat == X_OK)
		            stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, phDeviceInfo.phLDevices[j], 60000);
#ifndef XTVSER_FEATURE_HDD_EXTENDER
              if (stat == X_OK)
              {
                stat = XDEVMAN_RunProcess(phDeviceInfo.phLDevices[j],&suspendProcInfo);
              }            
#endif                
              if (stat == X_OK){
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
                /* Use the existing capabilities of the device for formatting*/
				procInfo.data.formatData.nCapabilitiesFlags = logDeviceInfo.nCapabilitiesFlags;
#endif
        	    stat = XDEVMAN_RunProcess(phDeviceInfo.phLDevices[j],&procInfo);
              }
              diskFormatted = XFALSE;

              while((diskFormatted == XFALSE) && (stat == X_OK))
              {
                stat = XDEVMAN_GetDeviceInfo(phDeviceInfo.phLDevices[j], &logDeviceInfo);
				if (stat != X_OK)
					break;
                if (logDeviceInfo.DeviceStates.DiskStates.ActivationState >= XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED )
                  diskFormatted = XTRUE;
                else
                  XUTIL_Delay(FORMAT_DELAY);
              }
	            if(stat == X_OK)
		            XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, phDeviceInfo.phLDevices[j], XDEVMAN_DEVICE_NEED_NONE); 
              
              XDEBUG_LOW_REPORT_5(0u, "Format finished, handle =%d, disk label =%s, driver letter =%s,Capability flag =%d, stat =%d\n", 
                               phDeviceInfo.phLDevices[j],
                               logDeviceInfo.deviceSpec.diskInfo.diskLabel, 
                               logDeviceInfo.deviceSpec.diskInfo.driveLetter, 
                               logDeviceInfo.nCapabilitiesFlags,
                               stat);                   
            }
            else
            {
              XDEBUG_WARNING_1 (0u, "Got illegal device handle in index %d for logical device. contiune to next device ",j);
              XDEBUG_ASSERT_ZERO("phDeviceInfo.phLDevices[j] == XDEVMAN_ILLEGAL_HANDLE");
              continue;            
            }
          } /* for j */
        }
      } /* for i */
      /*format the main Hard disk here*/
#ifdef XTVSER_FEATURE_HDD_EXTENDER
      for(i = 0;i < main_disk_number;i++)
        {
            /*Format all disks with drive letter A:*/
            if (waiting_list[i] != XDEVMAN_ILLEGAL_HANDLE)
            {
              if (stat == X_OK)
                stat = XDEVMAN_GetDeviceInfo(waiting_list[i], &logDeviceInfo);  
              XDEBUG_LOW_REPORT_5(0u,"Going to request disk format. handle =%d, disk label =%s, driver letter =%s,Capability flag =%d,stat =%d\n", 
                               waiting_list[i],
                               logDeviceInfo.deviceSpec.diskInfo.diskLabel, 
                               logDeviceInfo.deviceSpec.diskInfo.driveLetter, 
                               logDeviceInfo.nCapabilitiesFlags,
                               stat);  


              /*Check whether the Hard disk is Main Internal Hard disk*/
              if (strncmp((char *)logDeviceInfo.deviceSpec.diskInfo.driveLetter, XTV_DRIVE, 2)==0)
              {
               
                XDEBUG_LOW_REPORT_0(0u,"Formatting Main Hard Disk");
               
              }
              else
              {
                XDEBUG_LOW_REPORT_0(0u,"Code should nt come here");
                XDEBUG_ASSERT_ZERO("Not Main Hard Disk");
                
              }

              if (stat == X_OK)
		            stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, waiting_list[i], XDEVMAN_DEVICE_NEED_SHARE);
	            if(stat == X_OK)
		            stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, waiting_list[i], 60000);
              if (stat == X_OK)
              {
                stat = XDEVMAN_RunProcess(waiting_list[i],&suspendProcInfo);
              } 
              if (stat == X_OK){

                /* Use the existing capabilities of the device for formatting*/
				procInfo.data.formatData.nCapabilitiesFlags = logDeviceInfo.nCapabilitiesFlags;
        	    stat = XDEVMAN_RunProcess(waiting_list[i],&procInfo);
              }
              diskFormatted = XFALSE;

              while(diskFormatted == XFALSE)
              {
                stat = XDEVMAN_GetDeviceInfo(waiting_list[i], &logDeviceInfo); 
                if (logDeviceInfo.DeviceStates.DiskStates.ActivationState >= XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED )
                  diskFormatted = XTRUE;
                else
                  XUTIL_Delay(FORMAT_DELAY);
              }
	            if(stat == X_OK)
		            XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, waiting_list[i], XDEVMAN_DEVICE_NEED_NONE); 
              
              XDEBUG_LOW_REPORT_5(0u, "Format finished, handle =%d, disk label =%s, driver letter =%s,Capability flag =%d, stat =%d\n", 
                               waiting_list[i],
                               logDeviceInfo.deviceSpec.diskInfo.diskLabel, 
                               logDeviceInfo.deviceSpec.diskInfo.driveLetter, 
                               logDeviceInfo.nCapabilitiesFlags,
                               stat);                   
            }
            else
            {
              XDEBUG_WARNING_1 (0u, "Got illegal device handle in index %d of waiting_list ",i);
              XDEBUG_ASSERT_ZERO("waiting_list[i] == XDEVMAN_ILLEGAL_HANDLE");
                          
            }
            
        }
#endif

		if(dev_reg == XTRUE){
			stat = XDEVMAN_RemoveDevicesUser(XutilsHighDeviceUser, E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL);
			XDEBUG_LOW_REPORT_1(0u,"XDEVMAN_RemoveDevicesUser %d \n",stat);
			dev_reg = XFALSE;
		}
    }
    else
    {
      XDEBUG_WARNING_1 (0u, "Failed to get connected physical devices, stat =%d ",stat);
    }
  }


  /* Set the Leds Off */
  if (stat == X_OK)
    stat = XUTIL_SetAnimationLed(XFALSE);
  
  /* NOTE: assume a box reboot after format - so no point to turn the disk power off */
	XDEBUG_EXTBEFORE_0(0u, "XMW_WarmBoot");

  /* This is just a hack . The proper fix needs to be identified */  
      XUTIL_Delay(10000);

	
	if (stat == X_OK)
			XMW_WarmBoot();
	
	

	XDEBUG_EXTAFTER_0(0u, "XMW_WarmBoot");

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

  return stat;
}
#endif /*XTVSER_FEATURE_LINUX_FILESYSTEM_SUPPORT*/
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
PUBFUNC XSTATUS XUTIL_FormatLogicalDevice(_in_ XDEVMAN_LOGICAL_DEVICE_HANDLE hLDeviceHandle,_in_ XULONG Capability_Flag )
{
    
    XDEBUG_DEFINE_FUNC(XUTIL_FormatLogicalDevice)
    XSTATUS stat = X_OK;
    XSTATUS cat_stat = X_OK;
    XUSHORT Max_Try = 5;
    XCATHANDLE eHDD_cat_handle = XCATHANDLE_ILLEGAL;
    XDEVMAN_LOGICAL_DEVICE_INFO logDeviceInfo;
    filterFUNC eHDDContentFilterFunc =XNULL;
    XBOOL diskFormatted = XFALSE;
    XUSHORT num_of_session = 0;
    XDEVMAN_PROCESS_INFO procInfo;
	XBOOL	IsForeignDisc = XFALSE;

    memset(&procInfo, 0, sizeof(XDEVMAN_PROCESS_INFO));
    stat = XDEVMAN_SetDefaultProcessInfo(E_XDEVMAN_PROCESS_TYPE_FORMAT, &procInfo);
	/* switched to devman format */
	procInfo.type = E_XDEVMAN_PROCESS_TYPE_FORMAT;
	/* warm boot is called at the end of the function */
	procInfo.data.formatData.bRebootRequired = XFALSE; 
    /* Set the Leds On */
     if (stat == X_OK)
       stat = XUTIL_SetAnimationLed(XTRUE);
    if(stat == X_OK){

        if(hLDeviceHandle != XDEVMAN_ILLEGAL_HANDLE){
         
            stat = XDEVMAN_GetDeviceInfo(hLDeviceHandle, &logDeviceInfo);  
            XDEBUG_LOW_REPORT_5(0u,"Going to request disk format. handle =%d, disk label =%s, driver letter =%s,Capability flag =%d,stat =%d\n", 
                               hLDeviceHandle,
                               logDeviceInfo.deviceSpec.diskInfo.diskLabel, 
                               logDeviceInfo.deviceSpec.diskInfo.driveLetter, 
                               logDeviceInfo.nCapabilitiesFlags,
                               stat);
		   if((logDeviceInfo.DeviceStates.DiskStates.ActivationState != XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT)&& \
		   			(logDeviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR))
            {
			    stat = XUTIL_DiskFormat();
                /*Formats all the connected Hard disks.The Internal main hard disk is formatted in the end */
			   
		    }
            else{

                if((logDeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT) || 
                    (logDeviceInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_DATABASE)){

                   IsForeignDisc = (logDeviceInfo.DeviceStates.DiskStates.ActivationState == XDEVMAN_DISK_ACTIVATION_STATE_FOREIGN_FORMAT);
                   
                    if (stat == X_OK){

                            /* Use the existing capabilities of the device for formatting*/
			    	        procInfo.data.formatData.nCapabilitiesFlags = logDeviceInfo.nCapabilitiesFlags;
                
        	                stat = XDEVMAN_RunProcess(hLDeviceHandle,&procInfo);
                    }
                    diskFormatted = XFALSE;

                    while((diskFormatted == XFALSE) && (stat == X_OK))
                    {
                        stat = XDEVMAN_GetDeviceInfo(hLDeviceHandle, &logDeviceInfo); 
                        if((stat != X_OK) || (logDeviceInfo.nLastErrorStatus == XDEVMAN_ERR_DRIVE_FORMAT_FAILED))
							break;
						
                        if (logDeviceInfo.DeviceStates.DiskStates.ActivationState >= XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED )
                        {
                        	diskFormatted = XTRUE;
                        } 
                        else
                        {
                        	XUTIL_Delay(FORMAT_DELAY);
                        }	
						
                    }
	              
		               
                    XDEBUG_LOW_REPORT_6(0u, "Format finished, handle =%d, disk label =%s, driver letter =%s,Capability flag =%d,Activation State =%d, stat =%d\n", 
                               hLDeviceHandle,
                               logDeviceInfo.deviceSpec.diskInfo.diskLabel, 
                               logDeviceInfo.deviceSpec.diskInfo.driveLetter, 
                               logDeviceInfo.nCapabilitiesFlags,
                               logDeviceInfo.DeviceStates.DiskStates.ActivationState,
                               stat);
                    
		    }
 #ifdef XTVSER_FEATURE_HDD_EXTENDER
            else{
                stat = eHDDMGR_GetActiveSessionCount(&num_of_session);
                if(num_of_session != 0 && !stat)
                {
                    stat = eHDDMGR_StopActiveSessions();
                }
                while(num_of_session != 0 && Max_Try != 0 && !stat)
                {
                    XUTIL_Delay(FORMAT_DELAY);
                    stat = eHDDMGR_GetActiveSessionCount(&num_of_session);
                    Max_Try--;
                }
                if(num_of_session == 0 && stat == X_OK){
                    stat = APPFUNC_GetFilterByType(E_XFILTER_EXTERNAL_DEVICE_SPECIFIC_RECORD,&eHDDContentFilterFunc);
                    if (stat == X_OK) {
		                cat_stat = CATALOG_OpenPSCCatalog (&eHDD_cat_handle,eHDDContentFilterFunc, XNULL,
			            (unsigned char*)"CTLG_EXTERNAL_CONTENT");
                }

                if ((stat == X_OK) && (cat_stat != X_OK)){
		                stat = cat_stat;
	            }
	   
                if(stat == X_OK){
                stat = XCATALOG_SetFilterData(eHDD_cat_handle,(XULONG)hLDeviceHandle);
                }
                if(stat == X_OK){
                    stat = XCATALOG_SyncDeleteAllWithoutNotification(eHDD_cat_handle);
                }
				
             	if(stat == X_OK){
					stat = XCATALOG_Close(eHDD_cat_handle);
             	}
                if (stat == X_OK)
		            stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, hLDeviceHandle, XDEVMAN_DEVICE_NEED_SHARE);
	            if(stat == X_OK)
		            stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, hLDeviceHandle, 60000);
                if (stat == X_OK){

                /* Use the existing capabilities of the device for formatting*/
				procInfo.data.formatData.nCapabilitiesFlags = logDeviceInfo.nCapabilitiesFlags;
                
        	    stat = XDEVMAN_RunProcess(hLDeviceHandle,&procInfo);
                }
                diskFormatted = XFALSE;

                while(diskFormatted == XFALSE)
                {
                    stat = XDEVMAN_GetDeviceInfo(hLDeviceHandle, &logDeviceInfo); 
                    if (logDeviceInfo.DeviceStates.DiskStates.ActivationState >= XDEVMAN_DISK_ACTIVATION_STATE_FORMATTED )
                        diskFormatted = XTRUE;
                    else
                        XUTIL_Delay(FORMAT_DELAY);
                }
	            if(stat == X_OK)
		            XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, hLDeviceHandle, XDEVMAN_DEVICE_NEED_NONE); 
              
                    XDEBUG_LOW_REPORT_6(0u, "Format finished, handle =%d, disk label =%s, driver letter =%s,Capability flag =%d,Activation State =%d,stat =%d\n", 
                               hLDeviceHandle,
                               logDeviceInfo.deviceSpec.diskInfo.diskLabel, 
                               logDeviceInfo.deviceSpec.diskInfo.driveLetter, 
                               logDeviceInfo.nCapabilitiesFlags,
                               logDeviceInfo.DeviceStates.DiskStates.ActivationState,
                               stat);    
             
                
                }else if(stat == X_OK){
              
                    stat = XSTATUS_TIMEOUT_ERROR;
                }
                else{
                    XDEBUG_LOW_REPORT_1(0u,"Status Error value = %d",stat);
                }
            }
 #endif
        }
            
        }
        else{
            
            XDEBUG_WARNING_0(0u,"Illegal device handle passed");
            XDEBUG_ASSERT_ZERO("hLDevicehandle == XDEVMAN_ILLEGAL_HANDLE");
        }
   }
  /* Set the Leds Off */
    if (stat == X_OK)
        stat = XUTIL_SetAnimationLed(XFALSE);
  

	/*No rebot after formatting external disks*/
#if (defined XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT && !defined ENABLE_EXT2_FOR_DVRLITE)
  /* NOTE: assume a box reboot after format - so no point to turn the disk power off */
	XDEBUG_EXTBEFORE_0(0u, "XMW_WarmBoot");

	if ((stat == X_OK)&&(IsForeignDisc==XTRUE))
		XMW_WarmBoot();

	XDEBUG_EXTAFTER_0(0u, "XMW_WarmBoot");
#endif /* XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT */

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
    

}
#endif
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskCleanUp(void)
{

	XDEBUG_DEFINE_FUNC(XUTIL_DiskCleanUp)

    XSTATUS    stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "");

    /* Turn the Disk ON */
   	XUTIL_HIGH_DevicePowerON();

    /* Set Clean-Up Process attempts : 3  */
    if (stat == X_OK)
        stat = XSETUP_SetCleanUpProcessAttempts(3);

#ifdef XTVSER_CONFIG_PDM_ON
    PDM_DeleteDBAfterTerm();
#endif/*XTVSER_CONFIG_PDM_ON*/

	XUTIL_HIGH_DevicePowerON();

	/* terminate XTV modules */
	if (stat == X_OK) {
		stat = XUTIL_XTV_Term ();
	}

    /* Reboot */
    XUTIL_WarmBoot();

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}
							
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_RegisterCleanupProcess(_in_ PRE_CLEANUP_PROCESS_FUNC pre_cleanup_func,
												  _in_ CHECK_IS_IN_DB_FUNC is_in_db_func,
												  _in_ POST_CLEANUP_PROCESS_FUNC post_cleanup_func)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_RegisterCleanupProcess)

	XSTATUS      stat = X_OK;
	XSTATUS sem_stat = X_ERROR;
	int i = 0;

	/*pre/post_cleanup_func can be NULL, is_in_db_func cannot be NULL*/
	if(is_in_db_func == XNULL)
	{
		XDEBUG_LOW_REPORT_0(XDEBUG_LABU_MSG_FLAG,
			"Trying to register an is_in_db callback which is NULL");
		stat = XUTILS_ERR_NULL_POINTER;
	}
	
	if (stat == X_OK)
	{
		sem_stat = XUTIL_DISK_Lock();
		if (sem_stat != X_OK)
		{
			stat = sem_stat;
			XDEBUG_LOW_REPORT_1 (0u,"failed to lock XUTIL. stat = %d", stat);
		}
	
		if (stat == X_OK)
		{
			while ((i<MAX_CLEANUP_PROCESS_REGISTRATIONS) && 
				   (Cleanup_Process_Array[i].is_in_db_func != XNULL))
			{
				i++;
			}
			if (i<MAX_CLEANUP_PROCESS_REGISTRATIONS)
			{
				Cleanup_Process_Array[i].pre_cleanup_func  = pre_cleanup_func;
				Cleanup_Process_Array[i].is_in_db_func	   = is_in_db_func;
				Cleanup_Process_Array[i].post_cleanup_func = post_cleanup_func;
			}
			else
			{
				/*if reach this assert - increase MAX_CLEANUP_PROCESS_REGISTRATIONS*/
				XDEBUG_ASSERT_ZERO("Cannot register cleanup process callback functions. Increase max size.");
				stat = XUTILS_ERR_CLEANUP_REGISTRATION_OVERSIZE;
			}
		}	
	}

	if(sem_stat == X_OK)
	{
		XUTIL_DISK_UnLock();
	}

	return stat;
}											
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_CleanUpProcess()
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_CleanUpProcess)

    XSTATUS      stat = X_OK;
    XULONG       attempt = 0;

				
	/*NOTE: After implementing diskmon separation - will need to monitor the disk status, 
			and cannot rely on xinit to do so*/

    if (XUTIL_DISK_GetIsCleanUpProcess() == XTRUE) {

        stat = XSETUP_GetCleanUpProcessAttempts(&attempt);

        if ((stat == X_OK) && (attempt > 0)) {
            attempt --;
            stat = XSETUP_SetCleanUpProcessAttempts(attempt);
        } else {
            /* attempt == 0, nothing to do */
            return stat;
        }

        /* Set the Leds On */
        if (stat == X_OK)
            stat = XUTIL_SetAnimationLed(XTRUE);

        XDEBUG_HIGH_REPORT_0(0u,"Before - DiskCleanUp \n");
		XUTIL_DISK_PrintDiskContent();

		/*things that need to be done before deletion*/
        XUTIL_DISK_PreDeleteGhostFiles();

		if (stat == X_OK)
			stat = XUTIL_DISK_DeleteGhostFiles();

		/*things that need to be done after deletion*/
		XUTIL_DISK_PostDeleteGhostFiles();

        if (stat == X_OK)
            stat = CATALOG_DeleteFailedAndHideEventsFile();


        if (stat == X_OK)
            stat = XSETUP_SetCleanUpProcessAttempts(0);

        XDEBUG_HIGH_REPORT_0(0u,"After - DiskCleanUp \n");
		XUTIL_DISK_PrintDiskContent();

        /* Set the Leds Off */
        if (stat == X_OK)
            stat = XUTIL_SetAnimationLed(XFALSE);

    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskSizeInKB (_out_ XULONG *size)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DiskSizeInKB)

	XULONG freeSpace;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "");

	stat = XUTIL_TotalDiskSizeInKB (size,&freeSpace);

	XDEBUG_EAPIEXIT_2(0u, "size:%u, status:%d", *size, stat);

	return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInKB (_out_ XULONG *size)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DiskFreeSizeInKB)

	XULONG totalSpace;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "");

	stat = XUTIL_TotalDiskSizeInKB (&totalSpace,size);

	XDEBUG_EAPIEXIT_2(0u, "size:%u, status:%d", *size, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskUsedSizeInKB (_out_ XULONG *size)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DiskUsedSizeInKB)

    XSTATUS stat;
	XULONG totalSpace;
	XULONG freeSpace;

	XDEBUG_EAPIENTER_0(0u, "");

	stat = XUTIL_TotalDiskSizeInKB (&totalSpace,&freeSpace);

	if(stat == XSTATUS_OK) {
		*size = totalSpace - freeSpace;
	}

	XDEBUG_EAPIEXIT_2(0u, "size:%u, status:%d", *size, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskSizeInSeconds (_out_ XDURATION *duration)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DiskSizeInSeconds)

    XULONG size;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "");

    *duration = 0;

    stat = XUTIL_DiskSizeInKB (&size);
	if (stat == X_OK) {
		stat = XUTIL_ConvertSizeToSeconds (size,duration);
	}

	XDEBUG_EAPIEXIT_2(0u, "duration:%u, status:%d", *duration, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskFreeSizeInSeconds (_out_ XDURATION *duration)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DiskFreeSizeInSeconds)

    XULONG size;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "");

    *duration = 0;

    stat = XUTIL_DiskFreeSizeInKB (&size);
	if (stat == X_OK) {
		stat = XUTIL_ConvertSizeToSeconds (size,duration);
	}

	XDEBUG_EAPIEXIT_2(0u, "duration:%u, status:%d", *duration, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DiskUsedSizeInSeconds (_out_ XDURATION *duration)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DiskUsedSizeInSeconds)

    XULONG size;
    XSTATUS stat = X_OK;

	XDEBUG_EAPIENTER_0(0u, "");

    *duration = 0;

    stat = XUTIL_DiskUsedSizeInKB (&size);

	if (stat == X_OK) {
		stat = XUTIL_ConvertSizeToSeconds (size,duration);
	}

	XDEBUG_EAPIEXIT_2(0u, "duration:%u, status:%d", *duration, stat);

    return(stat);
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_PrintDiskContent(void)
{

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_PrintDiskContent)

    XSTATUS stat = X_OK;
#ifdef PSC_DEBUG_ON

    XDEBUG_HIGH_REPORT_0(0u,"=================================== Printing DIR ===================================\n");

    XDEBUG_HIGH_REPORT_0(0u,"\n       Name              :   Size(high:low)     : Date : Time : Type");

#ifdef XTVSER_CONFIG_PLATFORM_STBS	
	/* RSS changed the path for STBS*/
	stat = XUTIL_DISK_EnumerateDir("/NDS/A/*");
#else
	stat = XUTIL_DISK_EnumerateDir("A:\\*"); /* KTAL use A:\ */
#endif /* STBS */

#endif
    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_ExecuteTest(_in_ XUCHAR* drive_id, _in_ XULONG test_id, _in_ XCDATA *pData)
{
	
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_ExecuteTest)
	
	XSTATUS								stat = X_OK;
#ifndef XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2
	XSTATUS								sem_stat = X_ERROR;
	static XHddTest_ShortTestResult					shortTestOutParams;
	XBOOL								is_XTV_Terminated = XTRUE;
	
	XDEBUG_EAPIENTER_3(0u, "drive_id:%s, test_id:%u, data length:%u,", drive_id, test_id, pData->length);
	XDEBUG_EAPIENTER_10(0u, "data (first 10) --->" "%02x %02x %02x %02x %02x %02x %02x %02x %02x %02x...", 
			pData->data[0],pData->data[1],pData->data[2],pData->data[3],pData->data[4],
			pData->data[5],pData->data[6],pData->data[7],pData->data[8],pData->data[9]); 

	sem_stat = XUTIL_DISK_Lock();
	if ((stat == X_OK) && (sem_stat !=X_OK)){
		stat = sem_stat;
		XDEBUG_LOW_REPORT_1 (0u,"failed to lock XUTIL. stat = %d", stat);
	}
	
	if (stat == X_OK) {
		stat = XINIT_IsXTVTerminated(&is_XTV_Terminated);
	}
	
	
	if ((Is_Disk_in_Check == XTRUE) || (is_XTV_Terminated == XFALSE)) {
		XDEBUG_WARNING_2 (0u,"can't start HDD test. Is_Disk_in_Check = %d, is_XTV_Terminated = %d ",Is_Disk_in_Check, is_XTV_Terminated);
		stat = X_ERROR;
	} else {
		if ((stat == X_OK) && (XHDDTEST_SHORT_TEST == test_id)) { /* do the short test */
			shortTestOutParams.Size = sizeof(XHddTest_ShortTestResult);
			stat = XTVFS_TestExecuteOnDisk ((char*)drive_id, (int)test_id, pData, &shortTestOutParams, XUTIL_DISK_HDDTestCallback);
			if (stat == XTVFS_SUCCEED){
				Is_Disk_in_Check = XTRUE;
				stat = X_OK;
			} else { /* an error occured */
				stat = X_ERROR;
			}
		} else {
			stat = X_ERROR;
			XDEBUG_ASSERT_ZERO("not supported HDD test");
		}
		
		/* if we had an immediaate error , no callback will be called 
		to check that EPG deals with error code returned by this function*/
	}
	
	if(sem_stat == X_OK) {
		sem_stat = XUTIL_DISK_UnLock();
	}
#endif // XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2
	
	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

	return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_AbortTest(_in_ XUCHAR* drive_id, _out_ XULONG *pResult) {
	

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_AbortTest)
	
	XSTATUS		stat = X_OK;

	XDEBUG_EAPIENTER_1(0u, "drive_id:%s", drive_id);

#ifndef XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2
	
	
	if (stat == X_OK) {
		stat = XTVFS_TestAbort((char*)drive_id, (int *) pResult); /* the pResult is of kind (XHddTest_AbortResult*) */
	}
	
	Is_Disk_in_Check = XFALSE;
#endif // XTVSER_CONFIG_PLATFORM_FOXTEL_PVR2
	
	XDEBUG_EAPIEXIT_2(0u, "result:%u, status:%d", *pResult, stat);

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_DISK_FsSizeToPscSize (_in_ XI64 fs_size,_out_ XULONG *size)
/*!<
  \Description: convert file system size in bytes,to catalog size in kilo bytes
  \Parameters:
  \Returns:
\*---------------------------------------------------------------------------*/
{
    //XDEBUG_DEFINE_FUNC_INFO("XUTIL_DISK_FsSizeToPscSize");
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_FsSizeToPscSize)

    XLONG high;

    XI64ShiftR(&fs_size, &fs_size, 10);
    XI64GetLong(&fs_size, &high, size);

    return X_OK;
}

/*---------------------------------------------------------------------------*/
PRVFUNC void XUTIL_DISK_DirPrint(char* fname, xtvfsStatusObject pstat)
/*!<
  \Description: Prints file properties of the given xtvfsStatusObject
  \Parameters:
				fname - the full name of the file
				pstat - xtvfsStatusObject to print its' parameters
  \Returns:
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_DirPrint)

#define ADIRENT 0x10

    long	high;
    unsigned long	low;

	UNUSED_ARG(*fname)
	UNUSED_ARG(pstat)

    XI64GetLong(&pstat.fsize, &high, &low);

    XDEBUG_HIGH_REPORT_7(0u,"\n %25s : %10d : %10u : %u :%02d:%02d:%02d ",
    			    fname, high, low, pstat.fdate, ((pstat.ftime) & 0xF800) >> 11,
					((pstat.ftime) & 0x07E0) >> 5, (pstat.ftime) & 0x001F);

    if (pstat.fattribute & ADIRENT)
	{
        XDEBUG_HIGH_REPORT_0(0u," D");
	}

	return;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_DISK_EnumerateDir(char *path)
/*!<
  \Description: Enumerates all the directory's items
  \Parameters:
			path - the path to start the enumeration from
  \Returns:
\*----------------------------------------------------------------------------*/
{
	static int num_files = 0;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    SAM_STATUS  fsStat;
#else
	XTVFSSTATUS fsStat;
#endif
	xtvfsStatusObject fsStatObj;
	char newPath[32];
	int isDir;

	/* Turn the Disk ON */
   	XUTIL_HIGH_DevicePowerON();
	
	isDir = 0;

	if (num_files >= MAX_ENUM_FILES)
		return X_ERROR;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    fsStat = SAM_GFirst(XUTILS_HIGH_SAM_CLIENT_ID,&fsStatObj,path);
    if (fsStat != SAM_OK)
	{
		fsStat = SAM_GDone(XUTILS_HIGH_SAM_CLIENT_ID,&fsStatObj);
		return X_ERROR;
	}
#else
	fsStat = XTVFS_GFirst(&fsStatObj, path) ;
	if (fsStat != XTVFS_SUCCEED)
	{
		fsStat = XTVFS_GDone(&fsStatObj);
		return X_ERROR;
	}
#endif

	/* no printing when filename is "." or ".." */
	if ( (strcmp(fsStatObj.filename, ".") != 0)  && (strcmp(fsStatObj.filename, "..") != 0 ) )
	{
		num_files++;
		XUTIL_DISK_CreateFullName(newPath, fsStatObj, 0);
		XUTIL_DISK_DirPrint(newPath, fsStatObj);
#ifdef  XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        fsStat = SAM_IsDir(XUTILS_HIGH_SAM_CLIENT_ID,newPath, &isDir);
#else
		fsStat = XTVFS_IsDir(newPath, &isDir);
#endif

		/* the path is a dir, its' content should be enumearated */
		if (isDir)
		{
			XUTIL_DISK_CreateFullName(newPath, fsStatObj, isDir);
			XUTIL_DISK_EnumerateDir(newPath);
		}
	}
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    while ( SAM_GNext(XUTILS_HIGH_SAM_CLIENT_ID,&fsStatObj) != SAM_ERROR)
#else
	while ( XTVFS_GNext(&fsStatObj) != XTVFS_ERROR)
#endif
	{
		if ( (strcmp(fsStatObj.filename, ".") != 0)  && (strcmp(fsStatObj.filename, "..") != 0 ) )
		{
			num_files++;
			if (num_files >= MAX_ENUM_FILES)
				return X_ERROR;
			XUTIL_DISK_CreateFullName(newPath, fsStatObj, 0);
			XUTIL_DISK_DirPrint(newPath, fsStatObj);
 #ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
            fsStat = SAM_IsDir( XUTILS_HIGH_SAM_CLIENT_ID,newPath, &isDir);
 #else
			fsStat = XTVFS_IsDir(newPath, &isDir);
 #endif

			/* the path is a dir, its' content should be enumearated */
			if (isDir)
			{
				XUTIL_DISK_CreateFullName(newPath, fsStatObj, isDir);
				XUTIL_DISK_EnumerateDir(newPath);
			}
		}
	}
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    fsStat = SAM_GDone(XUTILS_HIGH_SAM_CLIENT_ID,&fsStatObj);
#else
	fsStat = XTVFS_GDone(&fsStatObj);
#endif
	XUTIL_HIGH_DevicePowerOFF();

	return fsStat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC void XUTIL_DISK_CreateFullName(char *fullName, xtvfsStatusObject pstat, Nboolean isDir)
/*!<
  \Description: Sets a full file name including its path according to the xtvfsStatusObject
  \Parameters:
			fullName - the full name to be returned
			pstat -	xtvfsStatusObject with the file information
			isDir - indicates if that file should be treated like a directory (add '\\' to it)
  \Returns:
\*----------------------------------------------------------------------------*/

{
    int i,j;

    i = j = 0;
	memset(fullName, '\0', 32);
	strcpy(fullName, pstat.path);

	while (fullName[i] != '\0')
		i++;

	if(fullName[i-1] != '\\')
	{
		fullName[i] = '\\';
		i++;
	}

	while (pstat.filename[j] != '\0')
	{
		fullName[i+j] = pstat.filename[j];
		j++;
	}
	if (isDir)
	{
		fullName[i+j] = '\\';
		fullName[i+j+1] = '*';
	}
	return;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XBOOL XUTIL_DISK_GetIsCleanUpProcess(void)
/*!<
  \Description: To know if The CleanUp Process is running
  \Parameters:
  \Returns:
\*----------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_GetIsCleanUpProcess)

    XULONG   attempt = 0;
    XSTATUS  stat    = X_OK;

    stat = XSETUP_GetCleanUpProcessAttempts(&attempt);

    if ((stat == X_OK) && (attempt != 0))
        return XTRUE;

    return XFALSE;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DISK_DisplayDiskSizes (void)
{

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_DisplayDiskSizes)

    XSTATUS stat = X_OK;

#ifdef PSC_DEBUG_ON
    XULONG disk_size = 0;
    XDURATION disk_duration = XDURATION_NULL;
    XULONG limit = 0;
    XDURATION limit_sec = XDURATION_NULL;


    XDEBUG_HIGH_REPORT_0(0u,"=========DISK SIZES==========================\n");
    if (stat == X_OK)
        stat = XUTIL_DiskSizeInKB (&disk_size);
    if (stat == X_OK)
        stat = XUTIL_DiskSizeInSeconds (&disk_duration);
    if (stat == X_OK)

        XDEBUG_HIGH_REPORT_2(0u,"====Disk Size:\t\tKB[%u]\tSEC[%d] \n", disk_size,	disk_duration);

    if (stat == X_OK)
        stat = XSETUP_GetDiskSizeLimit(&limit_sec);
    if (stat == X_OK)
        stat = XSETUP_GetDiskSizeLimitInKB(&limit);
    if (stat == X_OK)
        stat = XUTIL_DiskFreeSizeInKB (&disk_size);
    if (stat == X_OK)
        stat = XUTIL_DiskFreeSizeInSeconds (&disk_duration);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Disk Free:\t\tKB[%u]\tSEC[%d] \n", disk_size,	disk_duration);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Limit for recording:\tKB[%u]\tSEC[%d] \t \n", limit, limit_sec);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Free for recording :\tKB[%u]\tSEC[%d] \t \n",
			disk_size - limit, disk_duration - limit_sec);


    if (stat == X_OK)
        stat = XUTIL_DiskUsedSizeInKB (&disk_size);
    if (stat == X_OK)
        stat = XUTIL_DiskUsedSizeInSeconds (&disk_duration);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Disk Used:\t\tKB[%u]\tSEC[%d] \n", disk_size,	disk_duration);

#endif

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC	void XUTIL_DISK_HDDTestCallback (char * drive_id, int test_id, void *outParams)
/*!<
\Description: callback function of type (*XTVFS_TestCallback) 
\Parameters: 
\- driveno : 
\- outParams : 
\Returns: 
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_HDDTestCallback)
	
	XMSG msg;
	XSTATUS stat = XSTATUS_OK;
	
	UNUSED_ARG(stat)

    msg.XCLASS = XUTILS_MSG_CLASS;
    msg.XTYPE = E_XUTIL_DISK_MSG_TYPE_DISK_CHECK_RESULT;
    msg.XUTIL_DISK_ID = *drive_id;
	msg.XUTIL_DISK_TEST_ID = test_id;
    msg.XUTIL_DISK_TEST_RES = ((XHddTest_ShortTestResult*)outParams)->ResultCode;
	msg.XUTIL_DISK_TEST_INTERP = ((XHddTest_ShortTestResult*)outParams)->Interpretation;	
	
	stat = XUTIL_SendMessage(&msg);

	XDEBUG_ASSERT(stat == XSTATUS_OK);
}


/*---------------------------------------------------------------------------*/
PRVFUNC	XSTATUS XUTIL_DISK_HDDTestNotifyRes (char drive_id, int test_id, int res_code, int interp)
/*!<
\Description: 
\Parameters: 
\Returns: 
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XUTIL_HDDTestNotifyRes)
	
	XSTATUS stat = X_OK;
	XNOTIFY_PAYLOAD msg1;
	XNOTIFY_PAYLOAD msg2;
	
	Is_Disk_in_Check = XFALSE;
	
	msg1.result.unsigned_char_val[0] = drive_id;
	msg1.result.unsigned_char_val[1] = test_id;
	
	if (XHDDTEST_SHORT_TEST == test_id) {
		msg2.result.unsigned_char_val[0] = res_code;
		msg2.result.unsigned_char_val[1] = interp;
	} else { /* different test */
		/* should have copy the first 4 bytes from (*outParams) to msg.result (=param_2)*/
		/* should have copy the next 2 bytes from *(outParams+4) to first 2 bytes of msg.identifier (=param_1)*/
		XDEBUG_ASSERT_ZERO("not supported HDD test");
	}
	
    if (stat == X_OK) {
        stat=XCLIENT_NotifyEvent(E_XUTIL_NOTIFY_DISK_CHECK_RESULT ,	msg1.result.unsigned_val , msg2.result.unsigned_val , XCLIENT_ILLEGAL_ID );
	}
	
    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_DISK_Lock(void)
/*!<
\Description: 
\Parameters: 
\Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_Lock)

	XSTATUS stat = X_OK;

	if(stat == X_OK){
		stat = XUTIL_Lock ();
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_DISK_UnLock(void)
/*!<
\Description: 
\Parameters: 
\Returns: 
\*---------------------------------------------------------------------------*/
{

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_UnLock)
	
	XSTATUS stat = X_OK;

	if(stat == X_OK){
		stat = XUTIL_UnLock ();
	}

	return stat;
}

/* disk drive name */
#define XTV_DRIVE_FORMAT "%s:\\"

/*===========================================================================*/
PRVFUNC XSTATUS XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(XCHAR driveLetter, XUSHORT *diskIndex, XDEVMAN_LOGICAL_DEVICE_HANDLE *device_handle )
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle)

    XSTATUS stat = X_OK;
    XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
    XUSHORT existingDiskCount;
	XUSHORT i = 0;
    XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

    *diskIndex = XDEVMAN_MAX_DEVICES;
    stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
	XERR_GO(stat == XSTATUS_OK);
	
	for(i = 0; i < existingDiskCount; i++) 
	{
	    stat = XDEVMAN_GetDeviceInfo(existingDisks[i],&devInfo);
	    if(stat == XSTATUS_OK) {	
			if(devInfo.deviceSpec.diskInfo.driveLetter[0] == driveLetter) {
				*diskIndex = i;
                *device_handle = existingDisks[i];
				break;
			}
		}
	}

	XDEBUG_EXIT_POINT;
	if((*diskIndex == XDEVMAN_MAX_DEVICES) && (stat == X_OK)) {
		stat = XSTATUS_ERROR;
	}
    return stat;
}

/*===========================================================================*/

PUBFUNC XSTATUS XUTIL_DriveSizeInKB (_in_ XCHAR *drvString,_out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DriveSizeInKB)

    XTVFSSpaceInfo disk;
    XSTATUS status = X_OK;
    XDEVMAN_LOGICAL_DEVICE_HANDLE logical_devHandle = XDEVMAN_ILLEGAL_HANDLE;
    
    XUSHORT i =0, diskIndex = 0;
    static XBOOL initDone = XFALSE;
    XBOOL  firsttime = XFALSE;
    static XULONG lastDriveSize[XDEVMAN_MAX_DEVICES];
    
    if(initDone == XFALSE){
    for(i = 0; i < XDEVMAN_MAX_DEVICES; i++) {
            lastDriveSize[i] = 0;
       }
        status = XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(drvString[0], &diskIndex , &logical_devHandle);
	    XERR_GO(status == XSTATUS_OK);

        status = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_SHARE);
        XERR_GO(status == XSTATUS_OK);
    
        status = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, logical_devHandle, 60000);
        XERR_GO(status == XSTATUS_OK);
        initDone = XTRUE;
        firsttime = XTRUE;
    }

    *size = 0;

    
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        status = SAM_DiskFreeSpace( XUTILS_HIGH_SAM_CLIENT_ID,(char *)drvString, &disk);
#else
    	status = XTVFS_DiskFreeSpace((char *)drvString, &disk);
#endif
	if (status == XTVFS_E_POWER) /* disk power is off */
	{
		*size = lastDriveSize[diskIndex];
         XDEBUG_WARNING_2(0u,"XTVFS_DiskFreeSpace returned XTVFS_E_POWER for %s! lastDriveSize=%ld\n",drvString, *size);
		status = X_OK;
	}
	else if(status == XSTATUS_OK) {
		status = XUTIL_DISK_FsSizeToPscSize(disk.disktotalspace, size);
		if (status == XSTATUS_OK) {
            lastDriveSize[diskIndex] = *size;   /* save last value to be used for queries when the disk power is off */
	}
		
	}
    if(status == X_OK && firsttime == XTRUE){
         status = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_NONE);
    }
    XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_2(0u,"Finished. status=%d size=%ld \n", status,	*size);
    return status;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DriveFreeSizeInKB (_in_ XCHAR *drvString, _out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DriveFreeSizeInKB)

    XTVFSSpaceInfo disk;
    XSTATUS stat = X_OK;
    XDEVMAN_LOGICAL_DEVICE_HANDLE logical_devHandle = XDEVMAN_ILLEGAL_HANDLE;
    XUSHORT i =0, diskIndex = 0;
    XBOOL  firsttime = XFALSE;
    static XBOOL initDone = XFALSE;
    static XULONG lastFreeSizeKb[XDEVMAN_MAX_DEVICES];

    if(initDone == XFALSE) {
		for(i = 0; i < XDEVMAN_MAX_DEVICES; i++) {
			lastFreeSizeKb[i] = 0;
		}
		initDone = XTRUE;
        stat = XUTIL_DISK_ConvertDriveLetterToIndexAndDeviceHandle(drvString[0], &diskIndex , &logical_devHandle);
	    XERR_GO(stat == X_OK);

        stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_SHARE);
        XERR_GO(stat == X_OK);
    
        stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, logical_devHandle, 60000);
        XERR_GO(stat == X_OK);
        firsttime = XTRUE;
    
	}
     *size = 0;

    
    
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        stat = SAM_DiskFreeSpace( XUTILS_HIGH_SAM_CLIENT_ID,(char *)drvString, &disk);
#else
    	stat = XTVFS_DiskFreeSpace((char *)drvString, &disk);
#endif

		if (stat == XTVFS_E_POWER) /* disk power is off */
		{
		
			*size = lastFreeSizeKb[diskIndex];
            
            XDEBUG_WARNING_2(0u,"XTVFS_DiskFreeSpace returned XTVFS_E_POWER for %s! lastFreeSizeKb=%ld\n",drvString, *size);
			stat = X_OK;
		}
	else if (stat == X_OK)
	{
		stat = XUTIL_DISK_FsSizeToPscSize(disk.diskfreespace, size);
			if (stat == X_OK)
				lastFreeSizeKb[diskIndex] = *size;
		}
    if(stat == X_OK && firsttime == XTRUE){
        stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, logical_devHandle, XDEVMAN_DEVICE_NEED_NONE);
     }
    
    XDEBUG_EXIT_POINT;
	XDEBUG_HIGH_REPORT_2(0u,"Finished. stat=%d size=%ld \n", stat,	*size);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DriveUsedSizeInKB (_in_ XCHAR *drvString,_out_ XULONG *size)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DriveUsedSizeInKB)

    XULONG size1, size2;
    XSTATUS stat;
    stat = X_OK;
    *size = 0;

    if (stat == X_OK)
        stat = XUTIL_DriveSizeInKB (drvString,&size1);
    if (stat == X_OK)
        stat = XUTIL_DriveFreeSizeInKB (drvString,&size2);
    if (stat == X_OK)
        *size = size1 - size2;
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DriveFormat(_in_ XCHAR *drvString)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DriveFormat)

    XSTATUS stat = X_OK;
	XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO pInfo;
	XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle;
	XDEVMAN_PROCESS_INFO procInfo;

	XDEBUG_EAPIENTER_1(0u, "drive:%s", drvString);

    /* Don't Call PSC_GetFatalError in case of format because */
    /* If there's a fatal error, the box must be able to format ! */
    /* If the power was taken down during a format, the next time the box boots up */
    /* the PSC is in fatal error, and there is no way to recover from that */

	/* TODO temp - if drive is A: go to the legacy format.... */
    /*Holds good for external Hard disk too.If Internal hard disk is formatted external Hard disk must be formatted too.*/
	if(drvString && (drvString[0] == 'A')) {
      
		stat = XUTIL_DiskFormat();
		XERR_GO(0);
	}
	/* Get the device handle */
	pInfo.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_DRIVE_LETTER;
	strcpy((char *)pInfo.value.driveLetter,(char *)drvString);

	stat = XDEVMAN_FindLogicalDeviceHandle(&pInfo,&devHandle);
	XERR_GO(stat == XSTATUS_OK);

    /* Set the Leds On */
	stat = XUTIL_SetAnimationLed(XTRUE);
	XERR_GO(stat == XSTATUS_OK);

    /* Turn the Disk ON */
   	XUTIL_HIGH_DevicePowerON();

/*	TODO XTV stop to uncomplicate the situation (temporary) */
	stat = XUTIL_XTV_PartTerm();
	XERR_GO(stat == XSTATUS_OK);

	/* switched to devman format */
	procInfo.type = E_XDEVMAN_PROCESS_TYPE_FORMAT;
	/*	we want a warm reboot after the format now. Change to false to remove this */
	procInfo.data.formatData.bRebootRequired = XTRUE; 

	stat = XDEVMAN_RunProcess(devHandle,&procInfo);

   /* turn on the disk OFF */
	XUTIL_HIGH_DevicePowerON();

XDEBUG_EXIT_POINT;

	XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DRIVE_PrintDiskContent(_in_ XCHAR *drvString)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DRIVE_PrintDiskContent)

    XSTATUS status = XSTATUS_OK;

	UNUSED_ARG(*drvString)

#ifdef PSC_DEBUG_ON

	XDEBUG_HIGH_REPORT_0(0u,"=================================== Printing DIR ===================================\n");

	XDEBUG_HIGH_REPORT_0(0u,"\n       Name              :   Size(high:low)     : Date : Time : Type");

	status = XUTIL_DISK_EnumerateDir((char *)drvString);

#endif
    return status;
}


/*===========================================================================*/
PUBFUNC XSTATUS XUTIL_DRIVE_DisplayDiskSizes (void)
{

    XDEBUG_DEFINE_FUNC(XUTIL_DRIVE_DisplayDiskSizes)

    XSTATUS stat = X_OK;

#ifdef PSC_DEBUG_ON
    XULONG disk_size = 0;
    XDURATION disk_duration = XDURATION_NULL;
    XULONG limit = 0;
    XDURATION limit_sec = XDURATION_NULL;
	XDEVMAN_LOGICAL_DEVICE_HANDLE devHandle = XDEVMAN_ILLEGAL_HANDLE;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;

	/* TODO */
    XDEBUG_HIGH_REPORT_0(0u,"=========DISK SIZES==========================\n");
    if (stat == X_OK)
		stat = XDEVMAN_GetDeviceInfo(devHandle,&devInfo);
    if (stat == X_OK)
        stat = XUTIL_DriveSizeInKB (devInfo.deviceSpec.diskInfo.driveLetter,&disk_size);
	stat = XUTIL_ConvertSizeToSeconds (disk_size, &disk_duration);
    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Disk Size:\t\tKB[%u]\tSEC[%d] \n", disk_size,	disk_duration);

    if (stat == X_OK)
        stat = XSETUP_GetDiskSizeLimit(&limit_sec);
    if (stat == X_OK)
        stat = XSETUP_GetDiskSizeLimitInKB(&limit);
    if (stat == X_OK)
        stat = XUTIL_DriveFreeSizeInKB (devInfo.deviceSpec.diskInfo.driveLetter,&disk_size);
	stat = XUTIL_ConvertSizeToSeconds (disk_size, &disk_duration);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Disk Free:\t\tKB[%u]\tSEC[%d] \n", disk_size,	disk_duration);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Limit for recording:\tKB[%u]\tSEC[%d] \t \n", limit, limit_sec);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Free for recording :\tKB[%u]\tSEC[%d] \t \n",
			disk_size - limit, disk_duration - limit_sec);


    if (stat == X_OK)
        stat = XUTIL_DriveUsedSizeInKB (devInfo.deviceSpec.diskInfo.driveLetter,&disk_size);
	stat = XUTIL_ConvertSizeToSeconds (disk_size, &disk_duration);

    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_2(0u,"====Disk Used:\t\tKB[%u]\tSEC[%d] \n", disk_size,	disk_duration);

/*	if (stat == X_OK)
		stat = XUTIL_Display();*/
#endif

    return stat;
}

/*===========================================================================*/

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XUTIL_TotalDiskSizeInKB (_out_ XULONG *totalSpace,
										_out_ XULONG *freeSpace)
/** @brief Calculates total size of all disk provided by xdevman
  * @param[out] totalSpace Pointer to total space
  * @param[out] freeSpace Pointer to free space
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XUTIL_TotalDiskSizeInKB)
    XSTATUS stat = X_OK;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks[XDEVMAN_MAX_DEVICES];
	XUSHORT existingDiskCount;
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
    XTVFSSpaceInfo disk;
	XBOOL firsttime = XFALSE;
    XULONG dtotal = 0;
    XULONG dfree = 0;
    /* last values to be used when disk is off */
    static XULONG last_dtotal[XDEVMAN_MAX_DEVICES];
    static XULONG last_dfree[XDEVMAN_MAX_DEVICES];
    static XBOOL initDone = XFALSE;
    XUSHORT i = 0;
    
    if(initDone == XFALSE) {
       for(i = 0; i < XDEVMAN_MAX_DEVICES; i++) {
           last_dtotal[i] = 0;
           last_dfree[i] = 0;
       }
       initDone = XTRUE;
       firsttime = XTRUE;
    }
	

	*totalSpace = 0;
	*freeSpace = 0;

	stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
	XERR_GO(stat == XSTATUS_OK);

	for(i = 0; i < existingDiskCount; i++) {
		stat = XDEVMAN_GetDeviceInfo(existingDisks[i],&devInfo);
		XERR_GO(stat == XSTATUS_OK);

		/* only for hard disk types */
		if( (devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_INTERNAL) && 
				(devInfo.deviceType != E_XDEVMAN_LOGICAL_DEVICE_TYPE_DISK_EXTERNAL_EXPANSION) )  {
			continue;
		}

		if(devInfo.DeviceStates.DiskStates.ActivationState != XDEVMAN_DISK_ACTIVATION_STATE_ACTIVE) {
			continue;
		}
        /*consider only disks with PVR capability*/
		if(!(devInfo.nCapabilitiesFlags & XDEVMAN_LD_CAPABILITY_PVR)) {
			continue;
		}
        if(firsttime == XTRUE){
            if (stat == X_OK)
                stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, existingDisks[i], XDEVMAN_DEVICE_NEED_SHARE);
            if(stat == X_OK)
                stat = XDEVMAN_WaitForDeviceIsReadyForUser(XutilsHighDeviceUser, existingDisks[i], 60000);
        }
        if(stat == X_OK)
		    stat = XTVFS_DiskFreeSpace((char *)devInfo.deviceSpec.diskInfo.driveLetter, &disk);
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        stat = SAM_DiskFreeSpace( XUTILS_HIGH_SAM_CLIENT_ID,(char *)devInfo.deviceSpec.diskInfo.driveLetter, &disk);
#else
    	stat = XTVFS_DiskFreeSpace((char *)devInfo.deviceSpec.diskInfo.driveLetter, &disk);
#endif
		/* check if we get disk off error */
		if(stat==XTVFS_E_POWER)
		{
            /* use last kept values */
			dtotal = last_dtotal[existingDisks[i]];
			dfree = last_dfree[existingDisks[i]];
            
			XDEBUG_WARNING_3(0u,"XTVFS_DiskFreeSpace returned XTVFS_E_POWER for devHandle %x! last_dtotal=%ld last_dfree=%ld\n",
				existingDisks[i], last_dtotal[existingDisks[i]], last_dfree[existingDisks[i]]);
			stat = X_OK;
		}
		else
		{
		XERR_GO(stat == XSTATUS_OK);

		stat = XUTIL_DISK_FsSizeToPscSize(disk.disktotalspace,&dtotal);
		XERR_GO(stat == XSTATUS_OK);
			last_dtotal[existingDisks[i]] = dtotal;

		stat = XUTIL_DISK_FsSizeToPscSize(disk.diskfreespace,&dfree);
		XERR_GO(stat == XSTATUS_OK);
			last_dfree[existingDisks[i]] = dfree;
			
		}

		*totalSpace += dtotal;
		*freeSpace += dfree;
        if(firsttime == XTRUE)
        stat = XDEVMAN_SetDeviceNeed(XutilsHighDeviceUser, existingDisks[i], XDEVMAN_DEVICE_NEED_NONE);
          
		XDEBUG_HIGH_REPORT_4(0u,"devHandle %x Total: %d  Free: %d stat=%d\n",existingDisks[i],dtotal,dfree,stat);
    }

XDEBUG_EXIT_POINT;
    return stat;
}

/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS XUTIL_ConvertSizeToSeconds (_in_ XULONG size,
											_out_ XDURATION *duration)
/** @brief Converts disk size to seconds of recording time
  * @param[in] size Free size of disk(s)
  * @param[out] duration Pointer to the recording time available
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XUTIL_ConvertSizeToSeconds)

    XULONG max_average = 0;
    XULONG max_bitrate = 0;
    XSTATUS stat;

    *duration = 0;

    stat = XSETUP_GetDefaultMaxBitrate (&max_bitrate);
	XERR_GO(stat == XSTATUS_OK);

	stat = XSETUP_GetDefaultAverageBitrate (&max_average);
	XERR_GO(stat == XSTATUS_OK);

	stat = XUTIL_DISK_ComputeApproxDurationByBitrate (size,max_bitrate, max_average, duration);

	XDEBUG_HIGH_REPORT_4(0u,"Size: %d  MaxBitrate: %d  MaxAvg: %d Duration: %d\n",size,max_bitrate,max_average,*duration);

XDEBUG_EXIT_POINT;
    return stat;
}
/*---------------------------------------------------------------------------*/
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
PRVFUNC XSTATUS XUTIL_DISK_DeleteGhostFiles(void)
{

	#define ADIRENT 0x10

    XDEBUG_DEFINE_FUNC(XUTIL_DISK_DeleteGhostFiles)

    XSTATUS           stat = X_OK;
    xtvfsStatusObject fsStat;

   
    if (stat == X_OK)
        stat = SAM_GFirst(XUTILS_HIGH_SAM_CLIENT_ID,&fsStat,"*.*");
        
    while (stat == X_OK) {
		if(fsStat.fattribute & ADIRENT)
            stat = XUTIL_DISK_DeleteGhostFile(fsStat);

        if (stat == X_OK)
            stat = SAM_GNext(XUTILS_HIGH_SAM_CLIENT_ID,&fsStat);
	}

    stat = SAM_GDone( XUTILS_HIGH_SAM_CLIENT_ID,&fsStat);


    return (stat);
}

#else
PRVFUNC XSTATUS XUTIL_DISK_DeleteGhostFiles(void)
{

	#define ADIRENT 0x10

    XDEBUG_DEFINE_FUNC(XUTIL_DISK_DeleteGhostFiles)

    XSTATUS           stat = X_OK;
    int               context;
	xtvfsStatusObject fsStat;

    stat = XTVFS_OpenContext(&context);

    if (stat == X_OK)
        stat = XTVFS_GFirstEx(&fsStat, "*.*", context);

    while (stat == X_OK) {
		if(fsStat.fattribute & ADIRENT)
            stat = XUTIL_DISK_DeleteGhostFile(fsStat);

        if (stat == X_OK)
            stat = XTVFS_GNext(&fsStat);
	}

    stat = XTVFS_GDone(&fsStat);

	if (stat == X_OK) {
		XTVFS_CloseContext(context);
	}

    return (stat);
}
#endif

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS XUTIL_DISK_DeleteGhostFile(xtvfsStatusObject pstat)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_DeleteGhostFile)
	
	XSTATUS status = X_OK;
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
     XUCHAR filename[XFILE_FULL_PATH_NAME_MAX_LEN];
#endif
#ifdef XTVSER_FEATURE_HDD_EXTENDER 
		strcpy((char*)drive_Letter,(char*)"A:");
		status = XUTIL_DISK_DeleteEhddGhostFile(pstat);
		XDEBUG_HIGH_REPORT_1(0u,"Return value of XUTIL_DISK_DeleteEhddGhostFile %s",status);
#else
	XBOOL is_file_in_db = XFALSE;
	XUSHORT i;

	for(i=0; (i<MAX_CLEANUP_PROCESS_REGISTRATIONS) && (is_file_in_db == XFALSE); i++) 
	{
		if (Cleanup_Process_Array[i].is_in_db_func != XNULL) 
		{
			/*NOTE: currently, there is no support for external disk */
			Cleanup_Process_Array[i].is_in_db_func((XCHAR *)"INTERNAL.DSK", (XUCHAR *)pstat.lfname, &is_file_in_db);
		}
	}
	/*if file is not in any of the databases - delete it*/
	if (is_file_in_db == XFALSE)
	{
		//TBD - move deletFile to XUTILS!!!
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
        

	strcpy(filename,(char*)"A:");
	strcat(filename,(XUCHAR *)"\\");
	strcat(filename,(XUCHAR *)pstat.lfname);
    status = PANEL_DeleteFile ((XCHAR *)filename);
    if (status == X_OK)
		{
			XDEBUG_HIGH_REPORT_1(0u,"File:[%s] deleted", filename);
		}
		else
		{
			XDEBUG_HIGH_REPORT_1(0u,"File:[%s] failed to be deleted", filename);
		}
#else
		status = PANEL_DeleteFile ((XCHAR *)pstat.lfname);
		
		if (status == X_OK)
		{
			XDEBUG_HIGH_REPORT_1(0u,"File:[%s] deleted", pstat.lfname);
		}
		else
		{
			XDEBUG_HIGH_REPORT_1(0u,"File:[%s] failed to be deleted", pstat.lfname);
		}
#endif
	}
#endif
	return X_OK;
}
/*---------------------------------------------------------------------------*/
PRVFUNC void XUTIL_DISK_PreDeleteGhostFiles(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_PreDeleteGhostFiles)
	
	XUSHORT i;

	for(i=0; i<MAX_CLEANUP_PROCESS_REGISTRATIONS; i++) 
	{
		if (Cleanup_Process_Array[i].pre_cleanup_func != XNULL) 
		{
			Cleanup_Process_Array[i].pre_cleanup_func();
		}
	}
}
/*---------------------------------------------------------------------------*/
PRVFUNC void XUTIL_DISK_PostDeleteGhostFiles(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_PostDeleteGhostFiles)

	XUSHORT i;

	for(i=0; i<MAX_CLEANUP_PROCESS_REGISTRATIONS; i++) 
	{
		if (Cleanup_Process_Array[i].post_cleanup_func != XNULL) 
		{
			Cleanup_Process_Array[i].post_cleanup_func();
		}
	}
}
/* EOF */
#if 0
/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL XUTIL_IsInternalDiskOnly(void)
/** @brief Checks if there is only one, internal disk A:\\
  * @param[out] is_internal_disk_only XTRUE if there is only one, internal disk A:\\
  * @returns XSTATUS
  */
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XUTIL_IsInternalDiskOnly)

    XSTATUS stat = X_OK;
	XUSHORT existingDiskCount=0;
	XDEVMAN_LOGICAL_DEVICE_HANDLE existingDisks [XDEVMAN_MAX_DEVICES];
	XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
    XBOOL is_internal_disk_only = XFALSE;

    stat = XDEVMAN_GetConnectedDevices(E_XDEVMAN_LOGICAL_DEVICE_TYPE_ALL,&(existingDisks[0]),&existingDiskCount);
	XERR_GO(stat == XSTATUS_OK);
	if(existingDiskCount==1)
	{
		stat = XDEVMAN_GetDeviceInfo(existingDisks[0],&devInfo);
		XERR_GO(stat == XSTATUS_OK);
		if (strncmp((char *)devInfo.deviceSpec.diskInfo.driveLetter, XTV_DRIVE, 2)==0)
		{
			is_internal_disk_only = XTRUE;
		}
	}
	
	XDEBUG_EXIT_POINT;
	
	XDEBUG_HIGH_REPORT_2(0u,"is_internal_disk_only=%d stat=%d", is_internal_disk_only, stat);
    return is_internal_disk_only;
}
#endif
/*---------------------------------------------------------------------------*/

/* XUTIL_DISK_GHOSTCLEAN_Start  () */
PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_Start(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_GHOSTCLEANUP_Start)
		
	XSTATUS 		stat = X_OK;
	XBOOL 			is_time; /*is time arrived*/
	XDURATION 		cleanupTime = XDURATION_MAX;
	XTIME			last_time_ght_activated,
		    			current_time;
	XLONG 			time_interval=0;
	

	current_time.time=0;
	current_time.milli=0;
	Xtvfs_context = 0;
	XDEBUG_LOW_REPORT_0 (0u,"Start");

	stat = XUTIL_IsTimeAvailable (&is_time);	
	if ((stat == X_OK) && (is_time == XTRUE)) {

		stat = XSETUP_GetLastSuccesfulCleanupTime(&cleanupTime);
		
		last_time_ght_activated.time = cleanupTime;
		last_time_ght_activated.milli = 0;
		if(TDATE_GetCurrent(&current_time) == XSTATUS_OK) 
		{
			current_time.milli=0;
			time_interval = TDATE_DiffInSeconds(current_time,last_time_ght_activated);
			if ( time_interval < XUtils_GhostCleanupInterval ) 
			{
				XDEBUG_LOW_REPORT_1 (0u,"The time for GHOST CLEANUP is not arrived- left_sec:%d\n",XUtils_GhostCleanupInterval-time_interval);
				stat = X_ERROR;
			}	
		}
		/* turn on the disk */
		if (stat == X_OK){
			XUTIL_HIGH_DevicePowerON( );
		}	
		
		if (stat == X_OK)
			XUTIL_DISK_PreDeleteGhostFiles ( );	
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        if (stat == X_OK)
	       	stat = SAM_GFirst(XUTILS_HIGH_SAM_CLIENT_ID,&Xutil_fsStat, "*.*");

#else
		if (stat == X_OK)
			stat = XTVFS_OpenContext(&Xtvfs_context);
		if (stat == X_OK)
	       	stat = XTVFS_GFirstEx(&Xutil_fsStat, "*.*", Xtvfs_context);
#endif

		if (stat  == X_OK) {			
			XDEBUG_LOW_REPORT_0 (0u,"Send FSM CLEANUP_PROCESS_NEXT");
			FSM_Input (Xutils_diskFsm,E_XUTIL_DISK_INP_GHOST_CLEANUP_PROCESS_NEXT);
		}
			
	} else {

		stat = X_ERROR;
	}

	if (stat  != X_OK) {
		XDEBUG_LOW_REPORT_0 (0u,"Send FSM CLEANUP_ERROR");
		FSM_Input (Xutils_diskFsm,E_XUTIL_DISK_INP_GHOST_CLEANUP_ERROR);		
	}
	
}
/*---------------------------------------------------------------------------*/
/*XUTIL_DISK_GHOSTCLEANUP_ProcessNext() */
PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_ProcessNext(_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_GHOSTCLEANUP_ProcessNext)
		
	XSTATUS 		stat = X_OK;
	XLONG			mtime_interval;
	
	mtime_interval = XUTIL_DISK_CalcFileModifiedIntervel();

	XDEBUG_LOW_REPORT_2 (0u," Processing Filename[%s] file modified time_interval[%d]", Xutil_fsStat.filename, mtime_interval);

	/* If last modification time should be > 1hour */
	if((Xutil_fsStat.fattribute & ADIRENT) && 
	  ( ( mtime_interval > XTVSER_TIME_RESOLUTION_FILE_LAST_MODIFICATION) ||
	    ( mtime_interval < 0) ))
	{
		XDEBUG_LOW_REPORT_0 (0u,"fattribute TRUE Check the ghost file");
		stat = XUTIL_DISK_DeleteGhostFile(Xutil_fsStat);
	}
	
	if (stat == X_OK)
	{
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
        stat = SAM_GNext(XUTILS_HIGH_SAM_CLIENT_ID,&Xutil_fsStat);
#else
		stat = XTVFS_GNext(&Xutil_fsStat);
#endif
		if (stat == X_OK){
			XUTIL_DISK_GhostFilesCleanupTimerSet (); 
		}else{
			FSM_Input (Xutils_diskFsm, E_XUTIL_DISK_INP_GHOST_CLEANUP_FINISH);
		}	
	}else{
		FSM_Input (Xutils_diskFsm, E_XUTIL_DISK_INP_GHOST_CLEANUP_ERROR);
		XDEBUG_LOW_REPORT_1 (0u,"ERR: Error while deleting Ghost File stat [%d]", stat );
	}	
	
	XDEBUG_LOW_REPORT_1 (0u,"end - stat %d", stat);
}
/*---------------------------------------------------------------------------*/
/*XUTIL_DISK_GHOSTCLEANUP_ProcessFinish() */
PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_ProcessFinish (_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_GHOSTCLEANUP_ProcessFinish)
		
	XSTATUS 		stat = X_OK;
	XTIME 			current_time = XTIME_NULL;

	XDEBUG_LOW_REPORT_0 (0u," Start " );

	stat = CATALOG_DeleteFailedAndHideEventsFile();

	XDEBUG_LOW_REPORT_1 (0u," Delete Failed And HideEvents File [%d]", stat );

	XUTIL_DISK_GhostFilesTerm ( );

	stat=TDATE_GetCurrent(&current_time);
	if (stat == X_OK) {
		stat = XSETUP_SetLastSuccesfulCleanupTime(current_time.time);
	}

	ALARM_ClearREL(&Ghostcleanup_Alarm);
	
	XDEBUG_LOW_REPORT_1 (0u," Ghost Clean-up Finished successfully [%d]", stat );

}
/*---------------------------------------------------------------------------*/
/*XUTIL_DISK_GHOSTCLEANUP_ProcessAbort() */
PRVFUNC void XUTIL_DISK_GHOSTCLEANUP_ProcessAbort (_in_out_ void *pReserved)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_GHOSTCLEANUP_ProcessAbort)
		
	XSTATUS 		stat = X_OK;

	XDEBUG_LOW_REPORT_0 (0u," START" );
	
	stat = XUTIL_DISK_GhostFilesTerm ( );
	
	XDEBUG_LOW_REPORT_1 (0u," Ghost Clean-up Aborted successfully [%d]", stat );
}


/*---------------------------------------------------------------------------*/
/*XUTIL_DISK_GhostFilesTerm() */
PRVFUNC XSTATUS XUTIL_DISK_GhostFilesTerm ( void )
{
	XSTATUS 		stat = X_OK;
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT

    stat = SAM_GDone( XUTILS_HIGH_SAM_CLIENT_ID,&Xutil_fsStat);
    if (stat == X_OK) {
			XUTIL_DISK_PostDeleteGhostFiles ( );
			/* turn off the disk */
			XUTIL_HIGH_DevicePowerOFF ();
		}
#else
	if ( Xtvfs_context != 0) {
		stat = XTVFS_GDone(&Xutil_fsStat);

		if (stat == X_OK) {
			XTVFS_CloseContext(Xtvfs_context);
		}

		if (stat == X_OK) {
			XUTIL_DISK_PostDeleteGhostFiles ( );
			/* turn off the disk */
			XUTIL_HIGH_DevicePowerOFF ();
		}
	}
#endif /*XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT*/

	return stat;

}

/*---------------------------------------------------------------------------*/

PRVFUNC XLONG XUTIL_DISK_CalcFileModifiedIntervel ( void )
/*---------------------------------------------------------------------------*/
{
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    SAMXTVFSFileStatus 	fileinfo;
    SAM_DATESTR         fs_mod_date;
#else
	XTVFSFileStatus 	fileinfo;
	DATESTR 		fs_mod_date;

#endif
	
	TDATE_GREGORIAN ModTimeG, TimeG;
	XTIME 			mtime_in_sec, ctime_in_sec;
	XLONG 			interval=0;		

	XDEBUG_DEFINE_FUNC(XUTIL_DISK_CalcFileModifiedIntervel)
#ifdef XTVSER_FEATURE_EXTx_FILESYSTEM_SUPPORT
    SAM_Stat( XUTILS_HIGH_SAM_CLIENT_ID, Xutil_fsStat.filename, &fileinfo);
#else
	XTVFS_stat(Xutil_fsStat.filename, &fileinfo);
#endif

	/*Get the last modified time from file system*/
	fs_mod_date = fileinfo.st_x_mtime;
	XDEBUG_LOW_REPORT_3(0u," Last Modified Time for the file [%s] fs_mod_date.date [%d] fs_mod_date.time [%d]", 
								Xutil_fsStat.filename, 
								fs_mod_date.date, 
								fs_mod_date.time);
	/* Convert to time format to work with ANSI time functions (check the get_system_time())*/
	ModTimeG.hours = ((fs_mod_date.time & 0xFFFFF800)>>11);
	ModTimeG.mins = ((fs_mod_date.time & 0x7E0 )>>5);
	ModTimeG.secs = (fs_mod_date.time & 0x1F  ) ;

	ModTimeG.year = ((fs_mod_date.date & 0xFFFFFE00)>>9);
	/*file system stores the years as subtract 80(relative to 1980 ), so here we need to add 80*/
	ModTimeG.year = ( ModTimeG.year + 1980 );
	
	ModTimeG.month = ((fs_mod_date.date & 0x1E0) >> 5);
	ModTimeG.day= (fs_mod_date.date & 0x1F);
	ModTimeG.wkday = 0; 
	ModTimeG.milli= 0; 
	
 	/*mktime - convert local time into calendar time */
	TDATE_FromGregorian(&ModTimeG, &mtime_in_sec);
	mtime_in_sec.milli = 0;
	/* Get the current time */
	TDATE_GetCurrent(&ctime_in_sec);
	TDATE_ToGregorian(ctime_in_sec,&TimeG);
	ctime_in_sec.milli = 0;

	/* Calculate the time difference */
	interval = TDATE_DiffInSeconds(ctime_in_sec,mtime_in_sec);

	XDEBUG_LOW_REPORT_3(0u,"File last modified time [%d] sec Current time[%d] sec Intervel[%d] sec ", 
									mtime_in_sec.time, 
									ctime_in_sec.time, 
									interval);
	return interval;

}
/*---------------------------------------------------------------------------*/
/* XUTIL_DISK_GhostFilesCleanupTimerSet ()*/
PRVFUNC XSTATUS  XUTIL_DISK_GhostFilesCleanupTimerSet ( void )
/*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_GhostFilesCleanupTimerSet)

    XSTATUS stat = XSTATUS_OK;

    Ghostcleanup_Alarm.milli = XTVSER_GHOST_FILES_CLEANUP_DELAY_IN_MS;
    Ghostcleanup_Alarm.timer_proc = XUTIL_DISK_GhostFilesCleanupTimerNotify;
    Ghostcleanup_Alarm.userdata = XNULL;
    Ghostcleanup_Alarm.repeat = XFALSE; /* NO REPEATS - to avoid message overload if the diskmon operations take long time */
    stat = ALARM_SetREL(&Ghostcleanup_Alarm);

    return stat;
}
/*---------------------------------------------------------------------------*/
/* XUTIL_DISK_GhostFilesCleanupNotify ()*/
PRVFUNC XSTATUS XUTIL_DISK_GhostFilesCleanupTimerNotify(_in_ ALARM_REL *timer)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_GhostFilesCleanupTimerNotify)
	XMSG msg;

	XDEBUG_LOW_REPORT_0 (0u,"Start - Timer Triggered for Next event");
	
	msg.XCLASS = XUTILS_MSG_CLASS;
	msg.XTYPE = E_XUTIL_DISK_MSG_TYPE_GHOST_CLEANUP_PROCESS_NEXT_EVENT;

	XUTIL_SendMessage(&msg);

	XDEBUG_LOW_REPORT_0 (0u,"End");
	
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
/* XUTIL_DISK_RunGhostFilesCleanup  () */
PUBFUNC XSTATUS  XUTIL_DISK_RunGhostFilesCleanup ( void )
/*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_RunGhostFilesCleanup)
	XSTATUS stat = X_OK;
	XMSG msg;

	msg.XCLASS = XUTILS_MSG_CLASS;
	msg.XTYPE = E_XUTIL_DISK_MSG_TYPE_GHOST_CLEANUP_START;
	XDEBUG_LOW_REPORT_0 (0u,"START");

	XUTIL_SendMessage(&msg);

	return stat;
}
/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* XUTIL_DISK_AbortGhostFilesCleanup ()*/
PUBFUNC XSTATUS  XUTIL_DISK_AbortGhostFilesCleanup ( void )
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_AbortGhostFilesCleanup)
	XSTATUS stat = X_OK;
	XUSHORT internal_state = 0; 

	stat = FSM_GetState(Xutils_diskFsm, &internal_state);
	XDEBUG_LOW_REPORT_1(0u,"START - FSM state [%d]", internal_state);
	
	if ((internal_state != E_XUTIL_GHOST_CLEANUP_ST_NONE)&&
		(internal_state !=E_XUTIL_GHOST_CLEANUP_ST_PROCESS_FINISHED))	
	{
		ALARM_ClearREL(&Ghostcleanup_Alarm);
		XDEBUG_LOW_REPORT_0(0u," Send Clean-up Abort FSM" );
		FSM_Input (Xutils_diskFsm, E_XUTIL_DISK_INP_GHOST_CLEANUP_ABORT);
	}

	return stat;
	XDEBUG_LOW_REPORT_1 (0u,"End stat %d", stat);
}	

#ifdef XTVSER_FEATURE_HDD_EXTENDER
PUBFUNC XSTATUS XUTILS_DeleteGhostFile(XUCHAR *disk_letter)
{
	XDEBUG_DEFINE_FUNC(XUTILS_DeleteGhostFile)
	XSTATUS stat = X_OK;
	XMESSAGE_INFO msg_info;

	XDEBUG_LOW_REPORT_0(0u," call to delete ghost file ");

	ghost_clean_status = XFALSE;
	strcpy((char*)drive_Letter,(char*)disk_letter);
	strcpy((char*)msg_info.c ,(char*)disk_letter);
	XDEBUG_LOW_REPORT_1(0u," pass of drive letter in the message %s ",msg_info.c);
	stat = XInitChangeToBgContext(XTV_INIT_EXTERNAL_GHOST_CLEAN_START,msg_info);
	return stat;
}

PUBFUNC XSTATUS XUTIL_DISK_StartCleanMsg(XMSG *pMsg)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_StartCleanMsg)
	XSTATUS stat = X_OK;
	XUCHAR pattern[8];
	XMESSAGE_INFO  msg_info;
	Xtvfs_ghost_context = 0;
	strcpy((char*)pattern,(char*)pMsg->info.c);
	XDEBUG_LOW_REPORT_1(0u,"first print in the pattern from  massage %s \n",pattern);
	strcat((char*)pattern,(char*)"\\");
	strcat((char*)pattern,(char*)"*.*");
	XDEBUG_LOW_REPORT_1(0u,"final print in the pattern %s ",pattern);
	
	if (stat == X_OK){
		
		stat = XTVFS_OpenContext(&Xtvfs_ghost_context);
		XDEBUG_LOW_REPORT_2(0u," XTVFS_OpenContext stat %d context %d ",stat,Xtvfs_ghost_context);
		}
	if(stat == X_OK){
		stat = XTVFS_GFirstEx(&Xutil_ghost_fsStat, (char*)pattern, Xtvfs_ghost_context);
		XDEBUG_LOW_REPORT_1(0u,"XTVFS_GFirstEx stat %d ",stat);
		}
	if(stat == X_OK){
		stat = XUTIL_DISK_DeleteExternalGhostFile();
		XDEBUG_LOW_REPORT_1(0u," XUTIL_DISK_DeleteExternalGhostFile stat %d ",stat);
		}
	else
	{
		if(Xtvfs_ghost_context!=0){
			stat = XTVFS_GDone(&Xutil_ghost_fsStat);
			if (stat == X_OK) {
				XTVFS_CloseContext(Xtvfs_ghost_context);
			}
			if(stat == X_OK){
			XUTIL_DISK_PostDeleteGhostFiles ();
			}
		}
		/*send psc message to ehdd manager*/
		strcpy((char*)msg_info.c,(char*)drive_Letter);
		stat = XInitChangeToBgContext(XTV_INIT_EXTERNAL_GHOST_CLEAN_COMPLETED,msg_info);
	}
	XDEBUG_LOW_REPORT_1(0u,"return stat %d",stat);
	return stat;
}

PUBFUNC XSTATUS XUTIL_DISK_DeleteExternalGhostFile(void)
{
	#define ADIRENT 0x10
	XDEBUG_DEFINE_FUNC(XUTIL_DISK_DeleteExternalGhostFile)
	XSTATUS stat = X_OK;
	XUSHORT i;
	XMESSAGE_INFO  msg_info;
	
	ALARM_ClearREL(&pTimer); 
	
	ghost_clean_status = XTRUE;

	for(i=0;((i<XTVSER_GHOST_EXTERNAL_FILES_TO_DELETE)&&(stat == X_OK)&&(ghost_clean_status == XTRUE));i++)
	{
		
		XDEBUG_LOW_REPORT_2(0u,"file to be deleted %s  attribute %d ",Xutil_ghost_fsStat.lfname,Xutil_ghost_fsStat.fattribute);
		
		//fsStat.fattribute & ADIRENT
		if(Xutil_ghost_fsStat.fattribute & ADIRENT){
		stat = XUTIL_DISK_DeleteEhddGhostFile(Xutil_ghost_fsStat);
		XDEBUG_LOW_REPORT_2(0u,"after call to delete ghost %d iter %d ",stat,i);
		}
		if (stat == X_OK)
		{
			stat = XTVFS_GNext(&Xutil_ghost_fsStat);
		}	
	}
	XDEBUG_LOW_REPORT_1(0u," return statu of ghost file cleanup %d ",ghost_clean_status);
	if((stat == X_OK)&&(ghost_clean_status == XTRUE))
	{
		/* set alarm */
		ghost_clean_status = XFALSE;
		XDEBUG_LOW_REPORT_1(0u,"set alarm %d for next iteration",stat);
		pTimer.milli = XTVSER_GHOST_FILES_EXTERNAL_DELAY_CLEANUP;
		pTimer.timer_proc = XUTILS_GhostNotify;
		pTimer.userdata = XNULL;
		pTimer.repeat = XFALSE;
		stat = ALARM_SetREL(&pTimer);
	}
	else
	{
		XDEBUG_LOW_REPORT_1(0u,"clean up done return vale is error %d ",stat);
		ghost_clean_status = XFALSE;
		if(Xtvfs_ghost_context!=0){
			stat = XTVFS_GDone(&Xutil_ghost_fsStat);
			if (stat == X_OK) {
				XTVFS_CloseContext(Xtvfs_ghost_context);
			}
			if(stat == X_OK){
			XUTIL_DISK_PostDeleteGhostFiles ( );
			}
		}
		strcpy((char*)msg_info.c,(char*)drive_Letter);
		stat = XInitChangeToBgContext(XTV_INIT_EXTERNAL_GHOST_CLEAN_COMPLETED,msg_info);
		ALARM_ClearREL(&pTimer);
	}
	return stat;
}

PRVFUNC XSTATUS XUTILS_GhostNotify(_in_ ALARM_REL *timer)
{
	XDEBUG_DEFINE_FUNC(XUTILS_GhostNotify)
	XSTATUS stat = X_OK;
	XMESSAGE_INFO msg_info;

	XDEBUG_LOW_REPORT_0 (0u,"Start - Timer Triggered for Next event");

	XDEBUG_LOW_REPORT_0(0u," Start - sending msg");
	
	stat = XInitChangeToBgContext(XTV_INIT_EXTERNAL_GHOST_CLEAN_NEXT,msg_info);
	XDEBUG_LOW_REPORT_0 (0u,"End");
	
	return XSTATUS_OK;
}
PUBFUNC XSTATUS XUTIL_DiskStopGhostCleanup(void)
{
	XDEBUG_DEFINE_FUNC(XUTIL_DiskStopGhostCleanup)
	XSTATUS stat = X_OK;
	XMESSAGE_INFO msg_info;
	
	if(ghost_clean_status == XTRUE)
	{
		ghost_clean_status = XFALSE;
		stat = XSTATUS_ASYNCHRONOUS;
		XDEBUG_LOW_REPORT_0(0u,"ghost clean up is asynchronous");
	}
	else
	{
		XDEBUG_LOW_REPORT_0(0u,"ghost file clean up synchronous clear alarm ");
		if(Xtvfs_ghost_context!=0){
			stat = XTVFS_GDone(&Xutil_ghost_fsStat);
			if (stat == X_OK) {
				XTVFS_CloseContext(Xtvfs_ghost_context);
			}
			if(stat == X_OK){
			XUTIL_DISK_PostDeleteGhostFiles ( );
			}
		}
		strcpy((char*)msg_info.c,(char*)drive_Letter);
		stat = XInitChangeToBgContext(XTV_INIT_EXTERNAL_GHOST_CLEAN_COMPLETED,msg_info);
		ALARM_ClearREL(&pTimer);
	}
	return stat;
}
PRVFUNC XSTATUS XUTIL_DISK_DeleteEhddGhostFile(xtvfsStatusObject pstat)
{
    XDEBUG_DEFINE_FUNC(XUTIL_DISK_DeleteEhddGhostFile)
	
	XSTATUS status = X_OK;
	XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XSTATUS         cat_lock_stat = X_ERROR;/*catalog lock status*/
	int 			Num_items_found = 0;
	XPROGHANDLE prog_handle [ XCATALOG_MAX_SAME_FILE_NAME_ITEMS ] = {XPROGHANDLE_ILLEGAL};
	XUCHAR  disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
	XDATA   value;
	XDEVMAN_LOGICAL_DEVICE_PROP device_prop;
	XDEVMAN_LOGICAL_DEVICE_HANDLE	device_handle = XDEVMAN_ILLEGAL_HANDLE;
	XUCHAR filename[XFILE_FULL_PATH_NAME_MAX_LEN];

	strcpy(filename,(XUCHAR *)drive_Letter);
	strcat(filename,(XUCHAR *)"\\");
	strcat(filename,(XUCHAR *)pstat.lfname);

	//printf("\n amith file name %s \n",filename);
	XDEBUG_LOW_REPORT_1(0u,"Full File Path:[%s]", filename);
	
	if (status == X_OK) {
		status = CATALOG_GetHandle (&cat_handle);
	}
	if (status == X_OK)
		cat_lock_stat = XCATALOG_Lock (cat_handle);
	if ((cat_lock_stat != X_OK) && (status == X_OK))
		status=cat_lock_stat;
	if (status == X_OK)
	{
		status = XCATALOG_FindByFileNameAll(cat_handle, (XUCHAR *)pstat.lfname,&Num_items_found, prog_handle );
		XDEBUG_HIGH_REPORT_2(0u,"Number of items found %d for file name %s",Num_items_found,pstat.lfname);
		
	}	
	/*if file is not in any of the databases - delete it*/
	if ((!( Num_items_found > 0))&&(status == XCATALOG_WARN_DIDNT_FIND_BY_ID))
	{
		//TBD - move deletFile to XUTILS!!!
		status = PANEL_DeleteFile ((XCHAR *)filename);
		
		if (status == X_OK)
		{
			XDEBUG_HIGH_REPORT_1(0u,"File:[%s] deleted", filename);
		}
		else
		{
			XDEBUG_HIGH_REPORT_1(0u,"File:[%s] failed to be deleted", filename);
		}
	}
	else if(status == X_OK)
	{
		status = XCATALOG_GetPropString(cat_handle, prog_handle[0], E_XCATALOG_PROP_UNIQUE_DISK_ID, disk_id);
		XDEBUG_HIGH_REPORT_2(0u,"disk_id:[%s] for prog_handle %d", disk_id,prog_handle[0]);
			
			 if ((disk_id[0] != '\0')&&(status == X_OK)) {
				value.data = disk_id;
				value.length = strlen((char*)value.data);
				device_prop = XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID;
				status = XDEVMAN_FindLogicalDeviceHandleEx(device_prop, &value,&device_handle); 
				XDEBUG_HIGH_REPORT_1(0u,"return Logical device handle for unique id %d",status);
				
				if(status == X_OK){
					 value.length = XDEVMAN_MAX_DRIVE_LETTER_LENGTH;
					 status = XDEVMAN_GetLogicalDeviceProp(device_handle,XDEVMAN_LOGICAL_DEVICE_PROP_DRIVE_LETTER,&value); 
					XDEBUG_HIGH_REPORT_2(0u,"Drive letter from disk unique id %s cleaup initiated for drive %s",value.data,drive_Letter); 
					
				}
				if((status == XDEVMAN_ERR_NOT_FOUND)||(strncmp((char*)value.data,(char*)drive_Letter,XDEVMAN_MAX_DRIVE_LETTER_LENGTH)!=0))
					status = PANEL_DeleteFile ((XCHAR *)filename);
			}
	}
	 if (cat_lock_stat == X_OK)
            cat_lock_stat = XCATALOG_Unlock (cat_handle);
     if ((cat_lock_stat != X_OK) && (status == X_OK))
			status=cat_lock_stat;
			
	return X_OK;
}
#endif
