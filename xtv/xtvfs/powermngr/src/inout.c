/*InOut.c*/
#ifndef __KERNEL__
#include <assert.h>
#include <string.h>
#else 
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */ 
#include "xtvfs.h"
#include "xtvporting.h"
#include "pushsem.h"
#include <xtvdisk.h>
#include "xtvfspower.h"
#include "inout.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("inout.c",XFS)

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define BAD_HANDLE	((void*)-1)

/*****************************************************************************\
  \Variables
\*****************************************************************************/


PushSem s_SemHandle[MAX_NUM_PHYS_PARTS] ;
/* semaphore for DMA sync - per HD */
void *s_SyncSem[MAX_NUM_DISKS] ;

static int	s_SemQue[MAX_NUM_PHYS_PARTS];


int isLongSemHoldReportEnabled = 1;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static unsigned long	s_time[MAX_NUM_PHYS_PARTS];
#ifdef DEBUG_SEMA
static unsigned long	s_t[MAX_NUM_PHYS_PARTS] ;
#endif
int				s_SemCount[MAX_NUM_PHYS_PARTS] ;
/*This function is part of semaphores creation,
  which is done as part XTVFS initialization(SemInit()).
  The init process takes care that semaphores creation won't happen more than once*/
void InOutStart()
{
	XDEBUG_DEFINE_FUNC(InOutStart)
	int res;
	int i = 0;

	for(i = 0 ; i < MAX_NUM_PHYS_PARTS ; i++){
		/*Set to initial value */
		s_SemHandle[i] = BAD_HANDLE;
#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
		res	= PushSemCreate (&s_SemHandle[i]);
		if(!res)
			XDBG_Printf("\nSZ@NDS InOutStart: PushSemCreate(%i) failed\n",i);
#else
		res	= X_NDS_OS_CreateSemaphore (&s_SemHandle[i], 1);
		if(X_NDS_OS_STATUS_OK != res) {
			XDBG_Printf("\nSZ@NDS InOutStart: X_NDS_OS_CreateSemaphore(%i) failed\n",i);
		}
#endif /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE */
	}

    for(i = 0; i < MAX_NUM_DISKS ; i++){
		/*Set to initial value */
		s_SyncSem[i] = BAD_HANDLE;
		/* init the DMA Sync semaphor */
		res = InitSync(i);
		if ( res != XTVFS_SUCCEED ) {
			XDEBUG_ERROR_1(0u,"XTVFS::InOutStart InitSync(%i) failed !!!!!",i);
		}

	}
}
void InOutFinish(void)
{
	int i = 0;

	for(i = 0 ; i < MAX_NUM_PHYS_PARTS ; i++){
		/*Set to initial value */
		s_SemHandle[i] = BAD_HANDLE;
	}

    for(i = 0; i < MAX_NUM_DISKS ; i++){
		/*Set to initial value */
		s_SyncSem[i] = BAD_HANDLE;
	}

}

XTVFSSTATUS InFunc(int ppartno,int powerCheckNeeded)
{
	XDEBUG_DEFINE_FUNC(InFunc) /* automatically added */ 
	int res;
    int diskno = PPARTNO_TO_DISKNO(ppartno);  
	if(BAD_HANDLE == s_SemHandle[ppartno]) {
		XDEBUG_WARNING_1(0u,"SZ@NDS In(%d): Non initialised !!!",ppartno);
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
	if ((diskno == 0) && powerCheckNeeded) {
		if(!XtvfsPowerIsOn(diskno)) {
			set_errno(XTVFS_E_POWER);
			return XTVFS_E_POWER;
		}
	}
#ifdef DEBUG_SEMA
	if(s_t[ppartno] == X_NDS_OS_Get_Task_Handle()) {
		XDEBUG_ERROR_1(0u,"SZ@NDS !!!!! In(%d): The same task handle !!!!! ",ppartno);
		set_errno(XTVFS_ERROR);
		return XTVFS_ERROR;
	}
	XDBG_Printf("\nSZ@NDS In(%d):\n",ppartno);
#endif

	s_SemQue[ppartno]++;
#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE

	res = PushSemRequest(s_SemHandle[ppartno]);
	if(!res)
		XDBG_Printf("\nSZ@NDS In(%d): PushSemRequest failed\n",ppartno);
#else

    res = X_NDS_OS_RequestSemaphore (s_SemHandle[ppartno]);

#ifdef DEBUG_SEMA
    s_t[ppartno] = X_NDS_OS_Get_Task_Handle();
    XDBG_Printf(" <<<\n");
#endif /* DEBUG_SEMA */

	if(X_NDS_OS_STATUS_OK != res) {
		XDBG_Printf("\nSZ@NDS In(%d): X_NDS_OS_RequestSemaphore failed\n",ppartno);
	}
#endif /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE */

	s_SemQue[ppartno]--;
	s_time[ppartno] = XtvCurrentTime();
	if(s_SemCount[ppartno] != 1) {
		XDBG_Printf("\nSZ@NDS In(%d): s_SemCount(%d) = %d != 1\n", ppartno,ppartno,s_SemCount[ppartno]);
	}
	s_SemCount[ppartno]--;

	return XTVFS_SUCCEED;
}

void Out(int ppartno,char* FNAME_, unsigned long FTIME_)
{
	OutOptionalFlush(ppartno, FNAME_, FTIME_, TRUE) ; 
}

void OutOptionalFlush(int ppartno,char* FNAME_, unsigned long FTIME_, int flush)
{
	XDEBUG_DEFINE_FUNC(OutOptionalFlush) /* automatically added */ 
	int           res;
    unsigned long c_time;
	PHPARTITION  *phpart; 
	
	ARGSUSED_INT((int) FTIME_) ; 
	ARGSUSED_PVOID((PFVOID)FNAME_) ; 
	
	if(BAD_HANDLE == s_SemHandle[ppartno]) {
		XDBG_Printf("\nSZ@NDS In(%d): Non initialised \n",ppartno);
		return;
	}

	if(s_SemCount[ppartno] != 0) {
		XDBG_Printf("\n SZ@NDS Out(%d):s_SemCount(%d) = %d != 0\n", ppartno,ppartno,s_SemCount[ppartno]);
	}
	s_SemCount[ppartno]++;
	if (TRUE == flush) {
#ifdef FLUSH_FAT
		phpart = pc_getpprt(ppartno,FALSE); 
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION)) ;     /* Grab exclusive access to the logical partition */
		pc_flush_all_fil(ppartno);
		pc_flushfat(ppartno,DATA_PARTITION);
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
		if (FALSE == phpart->isDataOnlyPartition) {
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));      /* Grab exclusive access to the logical partition */
		pc_flushfat(ppartno,STREAM_PARTITION);
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
		}
#endif
	}
    c_time = XtvCurrentTime();
	if(c_time >= s_time[ppartno]) {
		s_time[ppartno] = c_time - s_time[ppartno];
	} else {
		s_time[ppartno] = (0xFFFFFFFF - s_time[ppartno]) + c_time + 1;
	}
	if((s_time[ppartno] > CRITICAL_TIME) && (isLongSemHoldReportEnabled == 1)) {
		XDEBUG_ERROR_3(0u,"Semaphore held for %lu msec in %s, task = %lu ", s_time[ppartno], FNAME_, X_NDS_OS_Get_Task_Handle());
	}

#ifdef DEBUG_SEMA
	s_t[ppartno] = 0;
#endif
#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
	res = PushSemRelease (s_SemHandle[ppartno]);
	if(!res)
		XDBG_Printf("\n SZ@NDS Out(%d): PushSemRelease failed \n",ppartno);
#else
	res = X_NDS_OS_ReleaseSemaphore (s_SemHandle[ppartno]);

#ifdef DEBUG_SEMA
	XDBG_Printf("\nSZ@NDS Out: >>>\n");
#endif /* DEBUG_SEMA */

	if(X_NDS_OS_STATUS_OK != res) {
		XDBG_Printf("\n SZ@NDS Out(%d): X_NDS_OS_ReleaseSemaphore failed \n",ppartno);
	}
#endif /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE */
}

int GetInCount(int ppartno)
{
	int ret;
	ret = 1 - s_SemCount[ppartno];
	return ret;
}

/*===========================================================================*/
XTVFSSTATUS InitSync(int diskno)
/*!<
  \Description: Initialize the XHddLowDMA sync semaphor
  \Parameters:  
    \- diskno  : in: Disk number.
  \Returns: XTVFS_SUCCEED if ok.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(InitSync) /* automatically added */ 
  int res;

  if(!IS_VALID_DISK_NUMBER(diskno)){
      XDEBUG_ERROR_1(0u,"XTVFS::InitSync: Wrong parameter. diskno = %d !!!!!",diskno);
	  return XTVFS_ERROR;
  }
  /*Do nothing but don't fail the function if sem exists*/
  if(BAD_HANDLE != s_SyncSem[diskno]) {
      XDEBUG_WARNING_1(0u,"XTVFS::InitSync: SyncSem[%d] already exists !!!",diskno);
	  return XTVFS_SUCCEED;
  }
  res	= X_NDS_OS_CreateSemaphore (&s_SyncSem[diskno], 0);
  if(X_NDS_OS_STATUS_OK != res) {
	  XDEBUG_ERROR_1(0u,"SZ@NDS InitSync: X_NDS_OS_CreateSemaphore(%d) failed!!!!!",diskno);
	  return XTVFS_ERROR;
  }
    
  return XTVFS_SUCCEED;
}
  
/*===========================================================================*/
XTVFSSTATUS SyncLock(int diskno)
/*!<
  \Description: Synchronize between XHddLowDMA and its callback
  \Parameters:  
      \- diskno      : in, Disk number. 
  \Returns: XTVFS_SUCCEED if ok.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(SyncLock) /* automatically added */ 
	int res;
	
	if(BAD_HANDLE == s_SyncSem[diskno]) {
		XDEBUG_WARNING_1(0u,"XTVFS::SyncLock(%d): Non initialised !!!",diskno);
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
	res = X_NDS_OS_RequestSemaphore(s_SyncSem[diskno]);
	if ( res != X_NDS_OS_STATUS_OK ) {
		XDEBUG_ERROR_1(0u,"SZ@NDS SyncUnLock(%d) failed !!!!!",diskno);
		return XTVFS_ERROR;
	}
	return XTVFS_SUCCEED;
}
/*===========================================================================*/
XTVFSSTATUS SyncUnLock(int diskno)
/*!<
  \Description: Synchronize between XHddLowDMA and its callback
  \Parameters:  
      \- diskno      : in, Disk number. 
  \Returns: XTVFS_SUCCEED if ok.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(SyncUnLock) /* automatically added */ 
	int res;

	if(BAD_HANDLE == s_SyncSem[diskno]) {
		XDEBUG_WARNING_1(0u,"XTVFS::SyncUnLock(%d): Non initialised !!!",diskno);
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
	
	res = X_NDS_OS_ReleaseSemaphore(s_SyncSem[diskno]);
	if ( res != X_NDS_OS_STATUS_OK ) {
		XDEBUG_ERROR_1(0u,"SZ@NDS SyncUnLock(%d) failed !!!!!",diskno);
		return XTVFS_ERROR;
	}
	return XTVFS_SUCCEED;
}
/*===========================================================================*/
void init_inout_data(int ppartno)

/*!<
  \Description: Init the data of inout - semaphores and counters
  \Parameters:  
      \- ppartno : in , physical partition number
  \Returns: None
\*===========================================================================*/

{
	XDEBUG_DEFINE_FUNC(init_inout_data) /* automatically added */ 
   int         idx = 0;
   static int  first_init = 1;
   
   if(first_init){
	   first_init = 0;
	   /* if (MAX_NUM_PHYS_PARTS == ppartno) init all physical partitions' data because it's XTVFS initialization */
	   if(MAX_NUM_PHYS_PARTS == ppartno){
		   memset(s_SemQue,0,sizeof(s_SemQue));
		   memset(s_time,0,sizeof(s_time));	 
#ifdef DEBUG_SEMA		   
		   memset(s_t,0,sizeof(s_t));	   
#endif /* DEBUG_SEMA */
		   for(idx = 0 ; idx < MAX_NUM_PHYS_PARTS ; idx++){
			   s_SemCount[idx] = 1;
		   }
	   }
	   else if(IS_VALID_PPART_NUMBER(ppartno)){
		   s_SemQue[ppartno] = 0;
		   s_time[ppartno] = 0;
#ifdef DEBUG_SEMA
		   s_t[ppartno] = 0;
#endif
		   s_SemCount[ppartno] = 1;

	   }
	   else{
			/*ppartno is not valid - out of range*/
			XDEBUG_ERROR_1(0u,"XTVFS:init_inout_data Given ppartno(= %d) is out of range. !!!!! ", ppartno);
	   }
   }
}

void INOUT_EnableDisableLongSemHoldReport(int isEnabled)
{
	isLongSemHoldReportEnabled = isEnabled;
}

