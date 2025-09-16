/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: xtvfspower.c $    $Revision: 7 $
  VSS last change:    $Author: Ekoelewy $    $Date: 9/02/04 5:15p $    $Modtime: 8/30/04 12:01p $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#endif 
#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfs.h"
#include "xtvhd.h"
#include "xtvfsconf.h"
#include "xtvfspower.h"
#include "xtvfsport.h"
#include "errsim.h"
#include "xtvdisk.h"
#include "inout.h"
#include "xporting.h"
#include "xtvfsdeltask.h"
#include "xtvfs_xdebug.h"
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */



/*****************************************************************************\
  General Note: This version assume that there's one physical partition on each disk.
                This way,when we got power state change for certain disk from the driver
				we can use the first physical partition name found on disk to inform device manager(PSC)
				about the change and vise versa ,when receiveng command from device manager including
				physical partition name,we convert it to disk number and do the command without bothering
				how it's going to affect other physical partitions which reside on this disk
\*****************************************************************************/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfspower.c",XFS)

#define POWER_ON_TIMEOUT         30	     /* Sec to wait disk power on on Init */
#define DEL_TASK_ACC_WORK_TIME   20      /* mSec */
#define DEL_TASK_ACC_SLEEP_TIME  20      /* mSec */

#define DISK_IS_READY            1       /* Disk can respond to I/O requests */
#define DISK_IS_NOT_READY        0       /* Disk cannot respond to I/O requets, e.g. disk is sleep or
                                             #there was an error during previous power state change */
/*****************************************************************************\
  \ Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const char *powermngr_ver_version_str;
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int								s_PowerUp[MAX_NUM_DISKS] ;
static XTVFS_POWER_STATE_CHANGED_NOTIFY	s_XtvfsPowerStateChangedNotify = 0;


void init_disk_power_manager_data(int diskno)
/*!<
  \Description: Init the data of power manager.
  \Parameters:
      \- diskno : in, disk number
  \Returns: None
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(init_disk_power_manager_data) /* automatically added */ 
   /* if (MAX_NUM_DISKS == diskno) init all disks' data because it's XTVFS initialization */
   if(IS_VALID_DISK_NUMBER(diskno))
   {
	   /*Init given disk's data */
		   s_PowerUp[diskno] = DISK_IS_READY;
   }
   else{
	   /*diskno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:init_disk_power_manager_data Given diskno(= %d) is out of range. !!!!! ", diskno);
   }

}


/*Called by drivers to inform us about power change of disk*/
static void LowPowerStateChanged(
	int				driveno,
	XTV_POWER_STATE powerState	/* new power state */)
{
	int         ppartno;
	int 		diskno;
	PHPARTITION *phpart = 0;
	char part_name[MAX_DEV_NAME_LEN] = "A:";
	XDEBUG_DEFINE_FUNC(LowPowerStateChanged)

	/* convert driveno to diskno */
	XERR_GO(driveno >= 0); 
	ppartno = pc_driveno2prtno((MSD_DEVICE_ID)driveno);
	diskno = PPARTNO_TO_DISKNO(ppartno);
	XERR_GO(IS_VALID_DISK_NUMBER(diskno)); 

	/* Check if the FS driver reports on error */
	if ( E_XTV_POWER_STATE_ERROR == powerState ) {
		s_PowerUp[diskno] = DISK_IS_NOT_READY; /* Indicates a problem */
		XDEBUG_ERROR_1(0u, "LowPowerStateChanged(disk = %d) low level failure (powerState = E_XTV_POWER_STATE_ERROR)",diskno);
	} else {
		/* No error. Check new power state */
		if(XHddLowPowerReady(diskno, powerState)) {
			s_PowerUp[diskno] = DISK_IS_READY;
		} else {
			assert(!(DISK_IS_READY==s_PowerUp[diskno]));			/* Switch to sleep only by command from top */
			/* Recover */
			s_PowerUp[diskno] = DISK_IS_NOT_READY;
		}
#ifdef ENABLE_LP64_SUPPORT 
                XDEBUG_LOW_REPORT_4(0u, "LowPowerStateChanged (%d, %d), s_PowerUp = %d, s_XtvfsPowerStateChangedNotify = 0x%lx",diskno, powerState, s_PowerUp[diskno], (intptr_t) s_XtvfsPowerStateChangedNotify);
#else
		XDEBUG_LOW_REPORT_4(0u, "LowPowerStateChanged (%d, %d), s_PowerUp = %d, s_XtvfsPowerStateChangedNotify = 0x%x",diskno, powerState, s_PowerUp[diskno], (int) s_XtvfsPowerStateChangedNotify);
#endif
	}
	/* Issue the callback to XTVFS's client */
	XERR_GO (s_XtvfsPowerStateChangedNotify); 
	
	/*Lets's find the physical partition that resides on this disk
	  Currently, We have two limitations:
	  1. There's one p-part on every disk, so we can report of one p-part and ppartno == diskno
	  2. The API to device manager is old i.e. get p-part name */
	for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS ; ppartno++){
		/* Get physical partition structure. */
		phpart = pc_getpprt(ppartno,FALSE);
		if((phpart) && (MOUNT_PARTITION == phpart->ppart_state)) {
			/*If this p-part resides on our disk*/
			if(PPART_TO_DISKNO(phpart) == diskno){
				XDEBUG_LOW_REPORT_2(0u,"XTVFS::LowPowerStateChanged, Found physical partition(= %d) resides on disk( = %d) ",ppartno,diskno);
				break;
			}
		}
	}
	
	/*If not found any disk*/
	if(MAX_NUM_PHYS_PARTS == ppartno){ 
		XDEBUG_LOW_REPORT_1(0u,"XTVFS::LowPowerStateChanged, No physical partition was found for disk( = %d), assuming internal disk",diskno);
	} else {
		strcpy(part_name,GET_PPART_LETTER(phpart));
	}

	s_XtvfsPowerStateChangedNotify(part_name, powerState);

XDEBUG_EXIT_POINT
	return ; 
}

XTVFSSTATUS XtvfsPowerInit(int diskno)
{
	XDEBUG_DEFINE_FUNC(XtvfsPowerInit) /* automatically added */ 
	XSTATUS		ret;
	XTVFSSTATUS	stat = XTVFS_SUCCEED;


	XDBG_Printf("SZ@NDS XTVFS:  %s \n", powermngr_ver_version_str);

	/*This function is called once for all disks*/
	ret =  XHddLowAttachPowerObserver(LowPowerStateChanged);
	if(ret) {
	  XDEBUG_ERROR_0(0u,"SZ@NDS: XtvfsPowerInit: failed to register power observer !!!!!");
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_ERR , ": diskno = %d, XHddLowAttachPowerObserver failed ret = 0x%x !!!!!",diskno,ret);
		stat = XTVFS_ERROR;
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_TRACE , ": diskno = %d, XHddLowAttachPowerObserver succeeded",diskno);
	}

	return stat;
}
XTVFSSTATUS Init_disk_power_state(int diskno)
{
	XDEBUG_DEFINE_FUNC(Init_disk_power_state) /* automatically added */ 
	XTVFSSTATUS stat = XTVFS_SUCCEED;
#ifdef DEBUG
	XDBG_Printf("XTVFS::Init_disk_power_state started\n");
#endif /*DEBUG */

	XERR_CHECK_RAISE(IS_VALID_DISK_NUMBER(diskno), stat, XTVFS_ERROR); 
	stat = InitDiskPowerState(diskno);
	/*If the set has been done succesfully*/
	if(XTVFS_SUCCEED == stat){
		s_PowerUp[diskno] = DISK_IS_READY;
	}
	else{
		XDEBUG_ERROR_1(0u,"XTVFS::Init_disk_power_state InitDiskPowerState failed , stat = %d !!!!!", stat);
	}
XDEBUG_EXIT_POINT
#ifdef DEBUG
	XDBG_Printf("XTVFS::Init_disk_power_state finished, stat = %d\n", stat);
#endif
	return stat;
}


XTVFSSTATUS XTVFS_SetPowerState(					/* change power state */
	char			*fsPpartName,		/* Temporarily partition name e.g. "a:","b:" etc */
	XTV_POWER_STATE powerState)
{
	XSTATUS		xstat;
	XTVFSSTATUS status;
	int			diskno;
	int         ppartno;
    int driveno;
	XDEBUG_DEFINE_FUNC(XTVFS_SetPowerState); 
	XDEBUG_APIENTER_2(0u,"fsPpartName=%s,powerState=%d",fsPpartName,powerState); 

	if(!pc_parseppart( &ppartno, fsPpartName, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	diskno = PPARTNO_TO_DISKNO(ppartno);
	XERR_CHECK_RAISE(IS_VALID_DISK_NUMBER(diskno), status, XTVFS_ERROR); 
	driveno = pc_prtno2driveno(ppartno);
	XERR_CHECK_RAISE(driveno != -1, status, XTVFS_ERROR);

	/* If current power state is ready - flush all XTVFS buffers */
	if( DISK_IS_READY == s_PowerUp[diskno] ) {
		status = XtvfsPowerChangeFlush(diskno);
		if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_2(0u,"XtvfsPowerChangeFlush failed, disk = %d, status = 0x%x ",diskno,status);
		}
	}
	/* Check new power state */
	if(!XHddLowPowerReady(driveno, powerState)) {
		XDEBUG_LOW_REPORT_1(0u,"disk = %d , new power state is considered as not ready",diskno);
		/* Mark disk not ready to block calls to XTVFS */
		if( DISK_IS_READY == s_PowerUp[diskno] ) {
			s_PowerUp[diskno] = DISK_IS_NOT_READY;
		}
	} else {
		XDEBUG_LOW_REPORT_1(0u,"disk = %d ,new power state is considered as ready",diskno);
		/* Marking the disk as ready will be done in the callback, after the disk will be ready */
	}

	xstat = XHddLowSetPowerState(driveno, powerState);
	if(xstat) {
		XDEBUG_ERROR_4(0u,"setting new power state failed (XHddLowSetPowerState failed), ppartno = %d, diskno = %d, powerState = 0x%x, stat = %d",
			ppartno,diskno, powerState, xstat);
		s_PowerUp[diskno] = DISK_IS_NOT_READY; /* Indicates a problem */
		XERR_RAISE(status, XTVFS_ERROR); 
	}
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status ; 
}

XTVFSSTATUS XTVFS_GetPowerState(					/* power state query */
	char			*fsPpartName,		/*Temporarily partition name e.g. "a" */
	XTV_POWER_STATE *powerState
)
{
	XTVFSSTATUS status = XTVFS_SUCCEED; 
	XSTATUS		xstatus;
	int			diskno;
	int			ppartno;
	int         driveno;
	XDEBUG_DEFINE_FUNC (XTVFS_GetPowerState); 
	XDEBUG_APIENTER_2(0u,"fsPpartName=%s,powerState=%p",fsPpartName,powerState);  


	if(!pc_parseppart( &ppartno, fsPpartName, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}
	diskno = PPARTNO_TO_DISKNO(ppartno);
	XERR_CHECK_RAISE(IS_VALID_DISK_NUMBER(diskno), status, XTVFS_ERROR); 
	driveno = pc_prtno2driveno(ppartno);
    XERR_CHECK_RAISE(driveno != -1, status, XTVFS_ERROR);

	xstatus = XHddLowGetPowerState(driveno, powerState);
	if(xstatus) {
		XDEBUG_ERROR_4(0u,"XHddLowGetPowerState failed, ppartno = %d, diskno = %d, powerState = 0x%x, xstatus = %d",
			ppartno,diskno, *powerState, xstatus);
		XDEBUG_ERROR_0(0u,"XTVFS now blocks calls, as the HDD power state is unknown");
		s_PowerUp[diskno] = DISK_IS_NOT_READY; /* Indicates a problem */
		XERR_RAISE(status, XTVFS_ERROR); 
	}
	/* Check if the power state is unknown */
	if ( E_XTV_POWER_STATE_ERROR == *powerState ) {
		XDEBUG_ERROR_0(0u,"XTVFS_GetPowerState powerState = E_XTV_POWER_STATE_ERROR !!!!!");
		if ( DISK_IS_READY == s_PowerUp[diskno] ) {
			/* Unknown power state, but XTVFS does not aware of that !!!!! */
			assert (!( (DISK_IS_READY == s_PowerUp[diskno]) && (E_XTV_POWER_STATE_ERROR == *powerState)) );
			s_PowerUp[diskno] = DISK_IS_NOT_READY; /* Indicates a problem */
		}
	}
	else {
		/* Validate that XTVFS and the returned power state are synchronized */
		/* (1): XTVFS thinks disk power is ready, but FS driver thinks power is not ready */
		if ( (DISK_IS_READY == s_PowerUp[diskno]) && !XHddLowPowerReady(driveno, *powerState) ) {
			assert(!(DISK_IS_READY==s_PowerUp[diskno]) || XHddLowPowerReady(driveno, *powerState));
			/* Update XTVFS */
			s_PowerUp[diskno] = DISK_IS_NOT_READY;
		}
		/* (2): XTVFS thinks disk power is not ready, but FS driver thinks power is ready */
		if ( (DISK_IS_NOT_READY==s_PowerUp[diskno]) && XHddLowPowerReady(driveno, *powerState) ) {
			assert((DISK_IS_READY==s_PowerUp[diskno]) || !XHddLowPowerReady(driveno, *powerState));
			s_PowerUp[diskno] = DISK_IS_READY;
		}
	}
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*powerState=%d",status, *powerState); 
	return status;
}


/* ask XTVFS to call callback on every power state change */
XTVFSSTATUS XTVFS_AttachPowerObserver(XTVFS_POWER_STATE_CHANGED_NOTIFY callback)
{
	XTVFSSTATUS status = XTVFS_ERROR ; 
	XDEBUG_DEFINE_FUNC(XTVFS_AttachPowerObserver); 
	XDEBUG_APIENTER_1(0u,"callback=%p",callback); 
	s_XtvfsPowerStateChangedNotify = callback;
	status = XTVFS_SUCCEED; 
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status; 
}

/* ask XTVFS to stop call callback on every power state change */
void XTVFS_DetachAllPowerObservers(void)
{
	s_XtvfsPowerStateChangedNotify = 0;
}


/* ask XTVFS which power states are supported */
XTVFSSTATUS XTVFS_GetAvailablePowerStates(
	char			*fsPpartName,		/* Temporarily partition name e.g. "a" */
	int *powerState		/* out, ORed supported power states */
)
{
	XTVFSSTATUS status = XTVFS_ERROR ;
	XSTATUS		xstat;
	int			ppartno;
	int         driveno;
	XDEBUG_DEFINE_FUNC(XTVFS_GetAvailablePowerStates); 
	XDEBUG_APIENTER_2(0u,"fsPpartName=%s,powerState=%p",fsPpartName,powerState); 

	if(!pc_parseppart( &ppartno, fsPpartName, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT);
	}
	driveno = pc_prtno2driveno(ppartno);
    XERR_CHECK_RAISE(driveno != -1, status, XTVFS_ERROR);

	xstat = XHddLowGetAvailablePowerStates(driveno, powerState);
	XERR_CHECK_RAISE(XSTATUS_OK == xstat, status, XTVFS_ERROR); 

	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*powerState=%d",status, *powerState); 
	return status ; 
}

/*===========================================================================*/
int XtvfsPowerIsOn(int diskno)
/*!<
  \Description:
  \Returns: 1 if power is ON, 0 if sleep
\*===========================================================================*/
{
	return ((IS_VALID_DISK_NUMBER(diskno))&&(DISK_IS_READY == s_PowerUp[diskno]));
}

/*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS XtvfsPowerChangeFlush(int diskno)
/*!<
  \Description: Flushes all XTVFS buffers to disk (before power state change)
\*===========================================================================*/
{
	unsigned long  del_task_sleep_time_orig, del_task_work_time_orig;
    int ppartno;
#ifdef DEBUG
		XDBG_Printf("XtvfsPowerChangeFlush: started\n");
#endif /* DEBUG */

	/* Acclerate del task activity */
	del_task_sleep_time_orig = DelTaskGetSleepTimeBetweenDel();
	del_task_work_time_orig = DelTaskGetWorkTime();
	DelTaskSetSleepTimeBetweenDel (DEL_TASK_ACC_SLEEP_TIME);
	DelTaskSetWorkTime(DEL_TASK_ACC_WORK_TIME);

	/* Restore del task original sleep time */
	DelTaskSetSleepTimeBetweenDel (del_task_sleep_time_orig);
	DelTaskSetWorkTime(del_task_work_time_orig);

    for(ppartno = 0;ppartno < MAX_NUM_PHYS_PARTS; ppartno++){
		if(diskno != PPARTNO_TO_DISKNO(ppartno)) {
			continue;
		}
	while(GetInCount(ppartno) || BackgroundFreeChainIsBuisy()) {
#ifdef DEBUG
		XDBG_Printf("XtvfsPowerChangeFlush: ppartno = %d,FS is buisy, waiting \n",ppartno);
#endif /* DEBUG */
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec() / 10);
	}

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION)) ;     /* Grab exclusive access to the disk */
	pc_flush_all_fil(ppartno);
	pc_flushfat(ppartno,DATA_PARTITION);
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION)) ;     /* Grab exclusive access to the disk */
	pc_flushfat(ppartno,STREAM_PARTITION);
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
	}

#ifdef DEBUG
		XDBG_Printf("XtvfsPowerChangeFlush: (diskno = %d) finished\n",diskno);
#endif /* DEBUG */

	return XTVFS_SUCCEED;
}

int XTVFS_PowerReady(
	char			*fsPpartName,		/* Temporarily partition name e.g. "a" */
	XTV_POWER_STATE powerState)
{
	int			ppartno;
	int			retval = 0 ; 
	int         driveno;
	XDEBUG_DEFINE_FUNC(XTVFS_PowerReady); 
	XDEBUG_APIENTER_2(0u,"fsPpartName=%s,powerState=%d",fsPpartName,powerState); 

	if(!pc_parseppart( &ppartno, fsPpartName, ILLEGAL_CONTEXT)){
		XDEBUG_ERROR_1(0u,"Wrong Parameter fsPpartName = %s",fsPpartName);
		XERR_RAISE(retval,0); 
	}
	driveno = pc_prtno2driveno(ppartno);
    XERR_CHECK_RAISE(driveno != -1, retval, 0);
	retval = XHddLowPowerReady(driveno, powerState);
	/* we do not set the status here to a success constant, as required from the template,
		because the function previously returned the value that was returned from XHddLowPowerReady.
	*/
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"retval=%d",retval); 
	return retval; 
}
/*===========================================================================*/
XTVFSSTATUS InitDiskPowerState(int diskno)
/*!<
  \Description: Set power state of given disk to E_XTV_POWER_STATE_ON.
                Wait predefined time to validate the status is on.
				Note:This function is called when disk is attached.
   Returns:  XTVFS_SUCCEED if the power state iset to E_XTV_POWER_STATE_ON succeesfully,XTVFS_E_POWER otherwise.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(InitDiskPowerState) /* automatically added */ 
	XSTATUS			ret;
	XTVFSSTATUS    stat = XTVFS_SUCCEED;
	int             i = 0;
	int         driveno;
	XTV_POWER_STATE power_state;

	XERR_CHECK_RAISE(IS_VALID_DISK_NUMBER(diskno), stat, XTVFS_ERROR);
    driveno = pc_prtno2driveno(diskno);
    XERR_CHECK_RAISE(driveno != -1, stat, XTVFS_ERROR);
 #ifdef DEBUG
	XDBG_Printf("XTVFS:InitDiskPowerState of disk %d started. driveno=%d\n",diskno,driveno);
#endif	/* DEBUG */
	/*Temporarily set power state of internal disk here.Later,it will be done from attach process,as other disks*/
	ret = XHddLowSetPowerState(driveno, E_XTV_POWER_STATE_ON);
	/* Remove checking stat, as some of the FS drivers return an error if the disk's power state was
	    already on. The disk power state is checked immedialtely after that by getting the disk's power state */
	/* if(stat)
		return XTVFS_ERROR; */
    if ( X_OK != ret ) {
        XDEBUG_ERROR_3(0u,"XTVFS::InitDiskPowerState: XHddLowSetPowerState() for disk %d failed, ret = 0x%x. driveno=%d !!!!!", diskno, ret, driveno);
        /* Set 'ret' to 'X_OK', since some of the FS drivers return an error if the disk's power state was already on. */
        ret = X_OK;
    }
 #ifdef DEBUG
	else {
        XDBG_Printf("XTVFS::InitDiskPowerState: XHddLowSetPowerState() for disk %d completed successfully. driveno=%d\n", diskno, driveno);
    }
#endif	/* DEBUG */
	XHddLowGetPowerState(driveno, &power_state);
	while(power_state != E_XTV_POWER_STATE_ON) {
#ifdef DEBUG
		XDBG_Printf("\nXTVFS::InitDiskPowerState Waiting for disk %d ... driveno=%d\n",diskno,driveno);
#endif

		if ( i++ >= POWER_ON_TIMEOUT ) {
			/* waiting more than POWER_ON_TIMEOUT sec. */
			XDEBUG_ERROR_2(0u,"XTVFS::InitDiskPowerState waiting for disk %d timed out, power error. driveno=%d!!!!!",diskno,driveno);
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " diskno = %d,InitDiskPowerState_SetPowerOn out, power error. driveno=%d!!!!!",diskno,driveno);
			s_PowerUp[diskno] = DISK_IS_NOT_READY;
			stat =  XTVFS_E_POWER;
			break;
		}
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
		XHddLowGetPowerState(driveno, &power_state);
	}
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_TRACE , "  diskno = %d, driveno = %d XtvfsPowerInit_SetPowerOn succeeded",diskno, driveno);
XDEBUG_EXIT_POINT
    return stat;
}

