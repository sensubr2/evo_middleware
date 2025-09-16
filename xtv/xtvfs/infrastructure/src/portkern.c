/*
 portkern.c*/
/**/
/*   EBS - ERTFS*/
/**/
/*   Copyright EBS Inc , 1993,1994,1995*/
/*   All rights reserved.*/
/*   This code may not be redistributed in source or linkable object form*/
/*   without the consent of its author.*/
/**/
/**/
/*    Module description:*/
/*        This file contains subroutines that are kernel specific.*/
/*        See also portkern.h*/

#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

#include "xtvdisk.h"
#include "xtvporting.h"
#include "xtvfsutil.h"
#include "xporting.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("portkern.c",XFS)

extern const char *infrastructure_ver_version_str ;
typedef enum drive_sem_status{
	DRIVE_SEM_STATUS_NOT_INITIALISED = 0,
	DRIVE_SEM_STATUS_INIT_IN_PROCESS,
	DRIVE_SEM_STATUS_OK,
	DRIVE_SEM_STATUS_ERROR
} DRIVE_SEM_STATUS;

/* Should we use separate semaphore for each logical partition ?
   Should we use the same semaphore for both logical partitions 
   of the same physical partition?
   This is depended on the definition of SEPARATE_STREAM_SEMAPHORE.
   The macro SEM_INDEX returns the right index depending on this definition also*/
#ifdef SEPARATE_STREAM_SEMAPHORE
#define NUM_LOG_PARTS_SEMS MAX_NUM_PHYS_PARTS*MAX_NUM_LOGIC_PARTS
#else
#define NUM_LOG_PARTS_SEMS MAX_NUM_PHYS_PARTS
#endif
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static unsigned long s_LastTime[MAX_NUM_PHYS_PARTS] ;
static unsigned long s_StartTime[MAX_NUM_PHYS_PARTS] ;
static DRIVE_SEM_STATUS  s_DiskSemStatus[MAX_NUM_DISKS] = {DRIVE_SEM_STATUS_NOT_INITIALISED};

/* Declare semaphores */

/*Smaphore for logical partition access*/
void        *fs_logpartsem[NUM_LOG_PARTS_SEMS];
static int	s_gSemCount[NUM_LOG_PARTS_SEMS];
/*Smaphore for every disk - synchronizing access to the disk */
void *fs_iosem[MAX_NUM_DISKS];
void *fs_critsem;

void init_user_table(void);
XTVFSSTATUS XtvfsResetContextCWD(int ppartno);
int ks_claim_disk_io_lazy(int diskno);

/*This function is part of semaphores creation which is done as part
   XTVFS initialization(SemInit()).
  The init process takes care that semaphores creation won't happen more than once*/
XTVFSSTATUS FsSemInit()
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	int i = 0;
	int iret = 0;

	XDBG_Printf("SZ@NDS XTVFS:  %s \n", infrastructure_ver_version_str);
	
	memset(s_LastTime,0,sizeof(s_LastTime));
	memset(s_StartTime,0,sizeof(s_StartTime));
	
	for(i = 0; i < MAX_NUM_DISKS;i++){
		s_DiskSemStatus[i] = DRIVE_SEM_STATUS_NOT_INITIALISED;
	}

	for (i = 0; i < NUM_LOG_PARTS_SEMS; i++){
		if ((ret = (XTVFSSTATUS)X_NDS_OS_CreateSemaphore(&fs_logpartsem[i], 1)) != 0) {
			return ret;
		}
		s_gSemCount[i] = 1;
	}
	for (i = 0; i < MAX_NUM_DISKS; i++){
		iret = ks_claim_disk_io_lazy(i);
		if(iret){
			return XTVFS_E_NO_MEM;
		}
		ks_release_drive_io(i);
	}
	/* Semaphores for exclusive access to the buffer pool and other critical regions.. */
	if ((ret = (XTVFSSTATUS)X_NDS_OS_CreateSemaphore(&fs_critsem, 1)) != 0) {
		return(ret);
	}

	return(ret);
}

int ks_resource_init(void)   /*__fn__*/
{
	/* Initialize a user table */
	init_user_table();
	return(TRUE);
}

/* Claim and release semaphores. These are called by macros defied in
   portkern.h
*/

void ks_claim_loglpart(int lpart_index)
{
	XDEBUG_DEFINE_FUNC(ks_claim_loglpart) /* automatically added */ 
	if((lpart_index >= NUM_LOG_PARTS_SEMS) || (lpart_index < 0 )){
		XDEBUG_ERROR_1(0u,"XTVFS::ks_claim_loglpart: invalid parameter. lpart_index = %d !!!!!", lpart_index);
		return;
	}

#ifdef DEBUG_SEMA
	XDBG_Printf("\nSZ@NDS claim_loglpart: %d\n", lpart_index);
#endif

	X_NDS_OS_RequestSemaphore(fs_logpartsem[lpart_index]);

#ifdef DEBUG_SEMA
	XDBG_Printf(" <<<\n");
#endif

	if(s_gSemCount[lpart_index] != 1) {
		XDBG_Printf("\n In: s_gSemCount[%d] = %d != 1\n", lpart_index, s_gSemCount[lpart_index]);
	}
	s_gSemCount[lpart_index]--;
}

void ks_release_loglpart(int lpart_index)
{
	XDEBUG_DEFINE_FUNC(ks_release_loglpart) /* automatically added */ 
	if((lpart_index >= NUM_LOG_PARTS_SEMS) || (lpart_index < 0 )){
		XDEBUG_ERROR_1(0u,"XTVFS::ks_claim_loglpart: invalid parameter. lpart_index = %d !!!!!", lpart_index);
		return;
	}
	if(s_gSemCount[lpart_index] != 0) {
		XDBG_Printf("\n Out:s_gSemCount[%d] = %d != 0\n", lpart_index, s_gSemCount[lpart_index]);
	}
	s_gSemCount[lpart_index]++;

	X_NDS_OS_ReleaseSemaphore(fs_logpartsem[lpart_index]);

#ifdef DEBUG_SEMA
	XDBG_Printf("\nSZ@NDS release_loglpart: %d>>>\n", lpart_index);
#endif
}

void ks_claim_fscritical(void)
{
#ifdef DEBUG_SEMA
	XDBG_Printf("\nSZ@NDS claim_fscritical:\n");
#endif
    
	X_NDS_OS_RequestSemaphore(fs_critsem);

#ifdef DEBUG_SEMA
	XDBG_Printf(" <<<\n");
#endif
}

void ks_release_fscritical(void)
{
	X_NDS_OS_ReleaseSemaphore(fs_critsem);

#ifdef DEBUG_SEMA
	XDBG_Printf("\nSZ@NDS release_fscritical: %d >>>\n", fs_critsem);
#endif
}

/*static unsigned long sDriveHoldTime, sMaxDriveHoldTime = 2;*/
void ks_claim_drive_io(int diskno)
{

#ifdef DEBUG_SEMA
	XDBG_Printf("\nSZ@NDS claim_drive_io , disk = %d:\n",diskno);
#endif

	X_NDS_OS_RequestSemaphore(fs_iosem[diskno]);

#ifdef DEBUG_SEMA
	XDBG_Printf(" <<<\n");
#endif
	/*
	#ifdef DEBUG
	  sDriveHoldTime = X_NDS_OS_Get_Time_In_Ticks();
	#endif
	*/
}
/*---------------------------------------------------------------------------*/
int ks_claim_drive_io_lazy(int diskno)
/*!<
  \Description: Request the disk semaphore. Create and initialize the semaphore on the first call. 
				The function is reentrant.
  \Parameters: 
      \- driveno : 
  \Return:	XTVFS_SUCCEED on success, error code on error
\*---------------------------------------------------------------------------*/
{
	int ret = 0;
	int create_sem = 0;
	int i = 0;

	/* Checks if the semaphore should be created. It is done in critical section to avoid race condition as the function 
	    is reentrant, and we only want the semaphore to be created once (so using a local variable for this indication) */
	X_NDS_OS_Enter_Critical();
	if(DRIVE_SEM_STATUS_NOT_INITIALISED == s_DiskSemStatus[diskno]){	/* Not initialized yet */
		s_DiskSemStatus[diskno] = DRIVE_SEM_STATUS_INIT_IN_PROCESS;
		create_sem = 1;
	}
	X_NDS_OS_Exit_Critical();

	if (create_sem) {		
		ret = X_NDS_OS_CreateSemaphore(&fs_iosem[diskno], 1) ;
		s_DiskSemStatus[diskno] = ret ? DRIVE_SEM_STATUS_ERROR : DRIVE_SEM_STATUS_OK;
	} 
	else {
		/* The semaphore might be in the process of creation by other thread. Wait until it is created, but also we limit
		    the waiting period */
		for( i = 0; (i < 100) & (DRIVE_SEM_STATUS_INIT_IN_PROCESS == s_DiskSemStatus[diskno]); i++){
			X_NDS_OS_Time_Delay((X_NDS_OS_Time_Tick_Per_Sec() / 100) + 1);
		}
	}

	if (DRIVE_SEM_STATUS_OK != s_DiskSemStatus[diskno]){
		return 1;	/* error */
	}
	ks_claim_drive_io(diskno);
	return 0;	/* success */
}

void ks_release_drive_io(int diskno)
{
	X_NDS_OS_ReleaseSemaphore(fs_iosem[diskno]);

#ifdef DEBUG_SEMA
	XDBG_Printf("\nSZ@NDS release_drive_io: disk = %d>>>\n",diskno);
#endif
	
}






/* Timer management functions
 ********************************************************************
 ks_get_ticks() - get period since system startup
 
   Returns number of ticks since system startup
*/


static SYSTEM_USER user_table[NUM_USERS];

void init_user_table(void)
{
	int i;
	OS_CLAIM_FSCRITICAL()
	memset((PFBYTE)user_table, 0, sizeof(user_table));
	for(i = 0; i < NUM_USERS; i++)
		user_table[i].priority = ORIGINAL_PRIORITY;
	OS_RELEASE_FSCRITICAL()
}

int GetNewContext(void)
{
	int i;

	OS_CLAIM_FSCRITICAL()
	    /* Didn't find one.. so assign one from between 0 and n-1 */
	    for (i = NUM_USERS - 1; (i > 0) && user_table[i].task_handle ; i--)
		;
	    memset((PFBYTE)&user_table[i], 0, sizeof(user_table[i]));
	    user_table[i].priority = ORIGINAL_PRIORITY;
	    user_table[i].task_handle = BAD_TASK_HANDLE;
	OS_RELEASE_FSCRITICAL()
	return i;
}

void FreeContext(int i)
{
	if((i < 0) || (i >= NUM_USERS)) {
		return;
	}
   OS_CLAIM_FSCRITICAL()
   /* Release user's cwd */
	if (user_table[i].lcwd != 0) {
		OS_RELEASE_FSCRITICAL()
		pc_freeobj((DROBJ *)(user_table[i].lcwd));
        OS_CLAIM_FSCRITICAL()
		user_table[i].lcwd = 0;
	}

	user_table[i].task_handle = 0;
	user_table[i].priority = ORIGINAL_PRIORITY;
	user_table[i].dfltppart = 0; /*default ppart number*/
	OS_RELEASE_FSCRITICAL()
}

static PSYSTEM_USER GetNewSystemUser(unsigned long t)
{
    int i = GetNewContext();

	OS_CLAIM_FSCRITICAL()
        user_table[i].task_handle = t;
        OS_RELEASE_FSCRITICAL()

   return(&user_table[i]);
}

int GetUserContext(void)
{
	int i;
	unsigned long t;

	t = X_NDS_OS_Get_Task_Handle();
    OS_CLAIM_FSCRITICAL()
   /*Check if already exist and if exist return the index of the exisiting*/
	for (i = NUM_USERS - 1; i > 0; i--) {
		if (t == user_table[i].task_handle){
			OS_RELEASE_FSCRITICAL()
			return(i);
		}
	}
	OS_RELEASE_FSCRITICAL()
   /*If not already exist get new one*/
	return GetNewSystemUser(t) - &user_table[0];
}


PSYSTEM_USER get_system_user(void)
{
	int i = GetUserContext();
	return(&user_table[i]);
}

PSYSTEM_USER GetContextUser(int context)
{
	XDEBUG_DEFINE_FUNC(GetContextUser) /* automatically added */ 
	if(context == ILLEGAL_CONTEXT) {
		return get_system_user();
	}
	if ((context < 0) ||(context >= NUM_USERS)){
		XDEBUG_ERROR_1(0u,"XTVFS::GetContextUser , Invalid context(= %d ) !!!!!!", context);
		context = 0;
	}
	return(&user_table[context]);
}

/* pc_free_all_users() - Run down the user list releasing physical partition resources
 *
 * This routine is called by RTFS when it closes a physical partition.
 * The routine must release the current directory object for that physical partition
 * for each user. If a user does not have a CWD for the physical partition it should
 * not call pc_freeobj.
 *
 * In the reference port we cycle through our array of user structures
 * to provide the enumeration. Other implementations are equally valid.
 */

void  pc_free_all_users(int ppartno)                            /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_free_all_users) /* automatically added */ 
   XTVFSSTATUS   stat = XTVFS_SUCCEED;
   stat = XtvfsResetContextCWD(ppartno);
   if(XTVFS_SUCCEED != stat){
	   XDEBUG_ERROR_1(0u,"XTVFS::pc_free_all_users XtvfsResetContextCWD failed stat = %d  !!!!!!", stat);
   }

}


/* int set_errno() - set errno for the calling task
*/
/*    Saves errno for the calling task in array based on callers taskid.*/
/**/
/*    Returns -1*/
int set_errno(int error)    /*__fn__*/
{
	get_system_user()->rtfs_errno = error;
	return(-1);
}

void SetContextErr(int context, int err)
{
	GetContextUser(context)->rtfs_errno = err;
}


/* ********************************************************************
 int get_errno() - get errno for the calling task
 Returns errno for the calling task in array based on callers taskid.*/

int get_errno(int context)    /*__fn__*/
{
	PSYSTEM_USER puser = (context == ILLEGAL_CONTEXT) ? get_system_user() : GetContextUser(context);
	return puser->rtfs_errno;
}

/* Miscelaneous functions */

void pc_report_error(int error_number)          /*__fn__*/
{
	tm_printf_2("Error %d\n", error_number);
}


 
XTVFSSTATUS XtvfsGetContextCWDWithoutLock(int context, char *path)
{
	DROBJ         *pobj;
	XTVFSSTATUS   stat = XTVFS_SUCCEED;
    char          ppart_str[] = "A:\\";
	

	pobj = (DROBJ *)(GetContextUser(context)->lcwd);
    /*There's match between dfltppart and CWD. dfltppart is better since CWD can be zero by pc_free_all_user*/
    ppart_str[0] = (char) (ppart_str[0] + GetContextUser(context)->dfltppart);
	/* Default directory - ROOT of regarding disk */
	strcpy(path, ppart_str);
	if ((pobj && pobj->finode->fname[0]) ) {    
		char *pblank = strchr(pobj->finode->fname, ' ');
		int size = 8;
		if(pblank) {
			size = pblank - pobj->finode->fname;
			if(size > 8) {
				size = 8;
			}
		}
		strncat(path, pobj->finode->fname, size);
		pblank = strchr(pobj->finode->fext, ' ');
		if(!pblank) {
			size = 3;
		} else {
			size = pblank - pobj->finode->fext;
		}
		if(size) {
			strcat(path, ".");
			if(size > 3) {
				size = 3;
			}
			strncat(path, pobj->finode->fext, size);
		}
		strcat(path, "\\");
	
#ifdef DEBUG
	   if (stat == XTVFS_SUCCEED)
		   XDBG_Printf("XTVFS::XtvfsGetContextCWDWithoutLock directory :%s Succeed \n",path);
#endif
   }

	SetContextErr(context, stat);
	return stat;
}
 
/*DROBJ *XtvfsGetContextCWD(int context)
{
	return (DROBJ *)GetContextUser(context)->lcwd;
}
*/
XTVFSSTATUS XtvfsSetContextCWD(int context,DROBJ *pcwd)
{
	XDEBUG_DEFINE_FUNC(XtvfsSetContextCWD) /* automatically added */ 

	XTVFSSTATUS stat = XTVFS_SUCCEED;
	PSYSTEM_USER puser = 0;
    if(!pcwd){
		XDEBUG_ERROR_1(0u,"XTVFS::XtvfsSetContextCWD Null Parameter. pcwd = 0, context = %d . !!!!!",context);          
        return XTVFS_ERROR;
    }
	puser = GetContextUser(context);

	/*Free the existing CWD*/
	if (puser->lcwd != 0) {
		pc_freeobj((DROBJ *)puser->lcwd);
	}
	puser->lcwd = (PFVOID)pcwd;
	/*Set the default physical partition number which CWD resides in*/
	pc_setdflt_ppartno(context,DROBJ_TO_PPARTNO(pcwd));
	return stat;
} 

XTVFSSTATUS XtvfsResetContextCWD(int ppartno)
{
	XTVFSSTATUS   stat = XTVFS_SUCCEED;
	int i = 0;
    
	for (i = 0; i < NUM_USERS; i++) {
		OS_CLAIM_FSCRITICAL()
		if ((user_table[i].task_handle) &&
          (user_table[i].lcwd) &&
          (user_table[i].dfltppart == ppartno)){
			  OS_RELEASE_FSCRITICAL()
              FreeContext(i);
		}
		else{
			OS_RELEASE_FSCRITICAL()
		}
	}
	
	return stat;
} 
 
 
/*---------------------------------------------------------------------------*/
int ks_claim_disk_io_lazy(int diskno)
/*!<
  \Description: Request the disk semaphore. Create and initialize the semaphore on the first call. 
				The function is reentrant.
  \Parameters: 
      \- diskno : 
  \Return:	XTVFS_SUCCEED on success, error code on error
\*---------------------------------------------------------------------------*/
{
	int ret = 0;
	int create_sem = 0;
	int i = 0;

	/* Checks if the semaphore should be created. It is done in critical section to avoid race condition as the function 
	    is reentrant, and we only want the semaphore to be created once (so using a local variable for this indication) */
	X_NDS_OS_Enter_Critical();
	if(DRIVE_SEM_STATUS_NOT_INITIALISED == s_DiskSemStatus[diskno]){	/* Not initialized yet */
		s_DiskSemStatus[diskno] = DRIVE_SEM_STATUS_INIT_IN_PROCESS;
		create_sem = 1;
	}
	X_NDS_OS_Exit_Critical();

	if (create_sem) {		
		ret = X_NDS_OS_CreateSemaphore(&fs_iosem[diskno], 1) ;
		s_DiskSemStatus[diskno] = ret ? DRIVE_SEM_STATUS_ERROR : DRIVE_SEM_STATUS_OK;
	} 
	else {
		/* The semaphore might be in the process of creation by other thread. Wait until it is created, but also we limit
		    the waiting period */
		for( i = 0; (i < 100) & (DRIVE_SEM_STATUS_INIT_IN_PROCESS == s_DiskSemStatus[diskno]); i++){
			X_NDS_OS_Time_Delay((X_NDS_OS_Time_Tick_Per_Sec() / 100) + 1);
		}
	}

	if (DRIVE_SEM_STATUS_OK != s_DiskSemStatus[diskno]){
		return 1;	/* error */
	}
	ks_claim_drive_io(diskno);
	return 0;	/* success */
}


/*---------------------------------------------------------------------------*/
int  XtvfsTimeIsOver(int ppartno)
/*!<
  \Description: Check if the InitPpart process timeout has expired. 
				The function handles a case of ONE potential timer overflow (we cannot handle more than one overflow, unless
				 using date and time, but these are not always available (in the various platforms) at the time XTVFS init 
				 is executed.
                If the timeout has expired, it also changes the XTVFS state to XTVFS_STATE_INIT_TIMED_OUT.
  \-Parameters:
      \-ppartno  :in  : Physical partition number.
  \Returns: 1 if time is over; 
			0 if not.
\*---------------------------------------------------------------------------*/
{
	unsigned long	current_time = X_NDS_OS_Get_Time_In_Ticks();
	int				ret = 0;

	if( (!s_StartTime[ppartno]) &&  (!s_LastTime[ppartno]) ){ /* no timeout */
		return 0;
	}

	/* We handle also cases of timer overflow (we assume up to one overflow is possible). There are 2 types of overflows:
	   1. Overflow in the calculation of s_LastTime 
	   2. Overflow of the current time */
	if(s_StartTime[ppartno] < s_LastTime[ppartno]){
		/* No last time overflow, so if there was overflow in current time and it is smaller than the start time, 
		    it means that timeout has expired. If not, if current time bigger than last time, timeout has expired */
		ret = (current_time < s_StartTime[ppartno]) || /* current time overflow */
				( s_LastTime[ppartno] < current_time); /* No current time overflow */
	} 
	else {
		/* Last time overflow. So timeout is expired if current time smaller than the start time (current time overflow) 
		    and bigger than the last time */
		ret = (current_time < s_StartTime[ppartno]) && ( s_LastTime[ppartno] < current_time);
	}

	if(ret){
		XtvfsSetState(ppartno,XTVFS_STATE_INIT_TIMED_OUT);
	}

	return ret;
}

/*---------------------------------------------------------------------------*/
void XtvfsTimeOutSet(int ppartno,unsigned long timeout)	/* sec */
/*!<
  \Description: Sets the XTVFS init process timeout
  \Parameters: 
      \- timeout : in : the timeout in sec.
  \Returns: none.
\*---------------------------------------------------------------------------*/
{
	if(timeout){
		s_StartTime[ppartno] = X_NDS_OS_Get_Time_In_Ticks();
		s_LastTime[ppartno] = s_StartTime[ppartno] + timeout * X_NDS_OS_Time_Tick_Per_Sec();
	} 
	else {			/* no timeout */
		s_StartTime[ppartno] = 0;
		s_LastTime[ppartno]	= 0;	
	}
#ifdef DEBUG
	XDBG_Printf ("XTVFS: XtvfsTimeOutSet ppartno = %d,timeout = %u, startTime = %u, lastTime = %u \n", 
		ppartno,timeout, s_StartTime, s_LastTime);
#endif
}

 
