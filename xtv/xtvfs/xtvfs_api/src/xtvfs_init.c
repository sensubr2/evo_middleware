/*****************************************************************************\
  Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.

  ===========================================================================
  \Implementation details: XTVFS API implementation.

  	Project:		XTV
	Module:			XTVFS
    File:       xtvfs_init.c
    Author:     ALamdan, Semion Zak, Ofer Ben-Eliyahu

  Description:  XTVFS Init API

  ===========================================================================
  VSS file:    $Workfile: xtvfs_init.c $    $Revision: 4 $
  VSS last change:    $Author: Obeneliy $    $Date: 21/04/04 13:25 $    $Modtime: 21/04/04 13:24 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
/* project include files */
#include "xtvfs.h"
#include "xtvdisk.h"
#include "extent.h"
#include "freespace.h"
#include "inout.h"
#include "xporting.h"
#include "xtvfsdeltask.h"
#include "xtvfsutil.h"
#include "xtvfspower.h"
#include "xtvfstest.h"
#include "msd_high.h"
#include "xtvfs_driver.h"
#include "xtvfs_xdebug.h"
#include "msd_high.h"
#include "xtvfstask.h"
#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif /*XTVSER_FEATURE_PMON_ON*/

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_VAR(XFS)
XDEBUG_DEFINE_FILE("xtvfs_init.c",XFS)

#define TIME_OUT			15  /* Seconds */
#define INIT_MAX_RETRIES	(XFS_USE_2nd_FAT_COPY >= XFS_USE_2nd_FAT_COPY_ONLY_IN_INIT)
#ifdef HIDE_DISK
#define DEFAULT_OR_MAKE		"@(#)XTVFS hidden space params from make"
#else
#define DEFAULT_OR_MAKE		"@(#)XTVFS hidden space params target default"
#endif
#define NO_VALUE -1 
#define OCCUPIED 1
#define MAX_NUM_PARAM_BAG MAX_NUM_PHYS_PARTS*2

#define MAX_DEVICE_NAME_LEN 16 
#define INTERNAL_DISKNO 0
#define DEVICE_NAME_BUFFER_SIZE 20   


typedef enum ppart_state{
	GOOD,
	BAD,
	VERY_BAD,
	PROGRAM_ERROR
}PPART_STATE;
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/
extern const char *xtvfs_ver_version_str;
extern const char *xtvfs_api_ver_version_str;
extern const int  g_StreamAllocationUnit; /* Stream cluster size (in sectors) */
extern const char xtvfs_hidden_space_str[];
extern const char *Platform_ver_version_str;
extern const char Recovery_version_str[];
extern const char Xtvfs_Init_TimeOut_str[];
extern const char Xtvfs_Additional_Const_Data_Partition_str[];

const char        xtvfs_hidden_space_st[] = DEFAULT_OR_MAKE;

/* XTVFS states in text (used for debug mainly) */
static const char s_StateName_Undef[]   = "UNDEF !!!!!";
static const char s_StateName_Working[] = "WORKING";
static const char s_StateName_INI[]     = "INIT_NOT_INITIALISED";
static const char s_StateName_IIP[]     = "INIT_IN_PROCESS";
static const char s_StateName_IF[]      = "INIT_FAILED";
static const char s_StateName_ITO[]     = "INIT_TIMED_OUT";
static const char s_StateName_FIP[]     = "FORMAT_IN_PROCESS";
static const char s_StateName_FF[]      = "FORMAT_FAILED";
static const char s_StateName_SIP[]     = "SHUTDOWN_IN_PROCESS";
static const char s_StateName_ERROR[]   = "Unknown state or Internal error !!!!!";

/*****************************************************************************\
  \Variables
\*****************************************************************************/

int        s_bInitialized = XFALSE;   /* FS initialization indicator  */
static int s_Sem_init = 0;            /* FS semaphores initialization indicator */
XI64       Looping_size;              /* Global variable for looping files. This should be implemented into the INODE structure on the disk */
XI64       file_size_looping;         /* Current virtual pointer for looping position */
static	   XTVFS_STATE s_XtvfsState[MAX_NUM_PHYS_PARTS] ;
static     XULONG s_XTVFS_Init_Duration[MAX_NUM_PHYS_PARTS] ;
static int	s_mount_count = 0;		/* mount counter */

/* holds the ppart info got from Dev. Manager*/
static PPART_INFO ppart_info[MAX_NUM_PARAM_BAG] ;

/* this array is indexed by ppartno, and holds the drive letter bound to it. 
    The array holds the drive letter by int, drive_letter-'A' */
static int ppart_to_drive_letter[MAX_NUM_PHYS_PARTS] ; 
static char ppart_to_device_name[MAX_NUM_PHYS_PARTS][MAX_DEVICE_NAME_LEN+1];

static int s_CheckOtvErtMap = FALSE;

static XBOOL s_FastMount = XFALSE;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XTVFSSTATUS XTVFS_CheckPpartInit(int ppartno);
static void xtvfs_init_activate_xdebug(void);
static int XtvfsGetDefaultExtentBase(int handle);
static XTVFSSTATUS RecoverFilesThatHaveIncorrectMetaData(char * PpartPath); 


XTVFSSTATUS SemInit(void);
#ifdef __KERNEL__
int X_NDS_OS_DeleteAllSemaphores (void);
#endif

/* Internal routines */
static XTVFSSTATUS init_xtvfs_data_array(void);
static XTVFSSTATUS Init(void);
static void SetXtvfsInitDuration (int ppartno,XULONG duration);
static XTVFSSTATUS init_xtvfs_pparts_data_array(int ppartno);
XTVFSSTATUS init_xtvfs_disks_data_array(int diskno);
static void init_init_state(int ppartno);
static XTVFSSTATUS CheckDriveLetterFormat(char *drive_letter) ;
static XTVFSSTATUS FindUnboundPpartno(int* ppartno, int isInternal) ;
static void UnbindDriveLetterFromPpartno(int ppartno) ;
static void BindDriveLetterToPpartno(int ppartno,char *drive_letter, char* device_name) ;
static int DriveLetterNotInUse(char * drive_letter);
static PPART_STATE PpartState(int ppartno);
static XTVFSSTATUS FailMountIfOtvErtDoesNotExist(void);
static XTVFSSTATUS MountPartition (char* PpartPath, int bmake_cemetery, int* ppartno);

extern void dir(char* root, char* PATTERN);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
void XTVFS_SetFastMount(XBOOL arg)
{
    s_FastMount = arg;
}

XBOOL XTVFS_GetFastMount(void)
{
    return s_FastMount;
}

void XtvfsSetCheckOtvertmap(void)
{
	s_CheckOtvErtMap = TRUE ; 
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Init(void)
/*!<
  \Description: General Init of XTVFS.
  \Parameters:  None.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR ;
	XDEBUG_DEFINE_FUNC(XTVFS_Init) ; 
	XDEBUG_APIENTER_0(0u,""); 
	/* If XTVFS is already initialized, exit */
	if(s_bInitialized) {
		status = XTVFS_SUCCEED ; 
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " Finished, already initialized");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_FAIL,s_bInitialized);
	} else {
#ifdef XTVSER_FEATURE_PMON_ON
        PMON_PERF_BOOT_FILESYS_START(-1)
#endif /*XTVSER_FEATURE_PMON_ON*/
		status =  XTVFS_InitOnly() ; 
	
		if (XTVFS_SUCCEED == status) {
			/*Simulate the attach of disk 0, as integration with drivers has not been completed yet*/
			status = BindAndMountInternalDisk(TRUE);
#ifndef MASS_PRODUCTION
			if (XTVFS_SUCCEED == status) {
				INOUT_EnableDisableLongSemHoldReport(0);
				dir("A:","*");
				INOUT_EnableDisableLongSemHoldReport(1);
			}
#endif
		}
#ifdef XTVSER_FEATURE_PMON_ON
        PMON_PERF_BOOT_FILESYS_END(-1)
#endif /*XTVSER_FEATURE_PMON_ON*/
	}

	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	set_errno(status) ; 

	return status ; 
}

/*===========================================================================*/
XTVFSSTATUS BindAndMountInternalDisk(int performMount) 
{
	XTVFSSTATUS stat = XTVFS_ERROR;
	int			skip = FALSE;

	/*Assigning diskno = 0 and PpartPath = "A:" assumes drive A to be mapped
	  to physical partition number 0, hence to disk number 0*/
	int			diskno = INTERNAL_DISKNO ; 
    char        PpartPath[] = "A:";
	char		device_name_buffer[DEVICE_NAME_BUFFER_SIZE]; 

	XDEBUG_DEFINE_FUNC(BindAndMountInternalDisk);
	XDEBUG_LOW_REPORT_1(0u, "Enter: performMount = %d", performMount);


	XERR_GO_S(FALSE == IS_OPEN_DISK(diskno));
	skip = TRUE;

	MSD_HIGH_GetInternalDeviceName(device_name_buffer, DEVICE_NAME_BUFFER_SIZE); 

	stat = XTVFS_Bind(device_name_buffer,device_name_buffer,PpartPath, NO_VALUE);
	XERR_GO(XTVFS_SUCCEED == stat);


	if ( TRUE == performMount ) {
		/*Meanwhile we don't support multi partitions on one disk*/
		stat = XTVFS_Mount(PpartPath);
		XERR_GO(XTVFS_SUCCEED == stat);
	}

	stat = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT 

	if(XTVFS_SUCCEED != stat)
	{
		if(TRUE == skip)
		{
			XDEBUG_WARNING_0(0u, "Skipped function - already open");
			}
		else
		{
			if(XTVFS_UnBind(PpartPath) != XTVFS_SUCCEED)
			{
				XDEBUG_ERROR_0(0u, "Unable to unmount");
		}
	}
	}

	return stat;

}

/*===========================================================================*/
int XtvFsInitialised(void)
{
	/* Return the indication whether XTVFS has been initialized or not */
	return s_bInitialized;
}
/*===========================================================================*/
void XtvFsUnInit(void)
{
	/* Set XTVFS initialized indicator to not initialized */
	s_bInitialized = XFALSE;
}
/*===========================================================================*/
static void XtvFsInit(void)
{
	/* Set XTVFS initialized indicator to initialized */
	s_bInitialized = XTRUE;
}

/*===========================================================================*/
void XtvFsSemUnInit(void)
{
	/* Set semaphores initialized indicator to not initialized */
	 s_Sem_init = 0;
#ifdef __KERNEL__
	X_NDS_OS_DeleteAllSemaphores();
#endif
	FreeSpaceUnInit();

}
/*===========================================================================*/
void Reinit(void)
{
	/* Set XTVFS initlaized indicator to not initialized */
	s_bInitialized = XFALSE;
	/* Finish Extent action */
	ExtentFinish();
    /* Init XTVFS */
	Init();
}
/*===========================================================================*/
XTVFSSTATUS SemInit(void)
/*!<
  \Description: XTVFS Semaphores Initialization :
   1. Init InOut count and semaphore.
   2. Init Extent InOut semaphore.
   3. Init FS Semaphores.
   4. Init Extent semaphores.
  \Parameters:  None.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS ret;

	/* Check if XTVFS Semaphores were already been initialized */
	if(s_Sem_init) {
		return XTVFS_SUCCEED;
	}
    /* Init InOut count and semaphore */
	InOutStart();
    /* Init Extent InOut semaphore */
	ExtInOutStart();
	/* Init FS Semaphores. If it failes, exit with error */
	ret = FsSemInit();
	if(ret) {
		return ret;
	}
	/* Init Extent semaphores. If it failes, exit with error */
	ret = ExtSemInit();
	if(ret) {
		return ret;
	}
	/* Mark XTVFS semaphores init is done, and exit */
	s_Sem_init = 1;
	return XTVFS_SUCCEED;
}
/*===========================================================================*/
static XTVFSSTATUS Init(void)
/*!<
  \Description: XTVFS Initialization :
   1.  XTVFS semaphores initialization.
   2.  Clear Memory Initialised Flag.
   3.  If FAT memory cache enabled, initialize it.
   4.  Extent mechanism initialization.
   5.  Init the data structures holding data of physical partitions.
   6.  Init the data structures holding data of disks.
   5.  Mark XTVFS is initialized (s_bInitialized).
   6.  If XTVFS task enabled, create and init the task.
  \Parameters:  None.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS ret;
	XULONG		cur_time, end_time, start_time;

	XDEBUG_DEFINE_FUNC(Init); 

	XDEBUG_WARNING_1(0u, "%s", xtvfs_ver_version_str);
	XDEBUG_LOW_REPORT_2(0u, "%s,  StreamAllocationUnit = %d", xtvfs_ver_version_str, g_StreamAllocationUnit);
	XDEBUG_LOW_REPORT_1(0u, "%s", xtvfs_api_ver_version_str);
	XDEBUG_LOW_REPORT_1(0u, "%s", Platform_ver_version_str);
	XDEBUG_LOW_REPORT_1(0u, "%s", xtvfs_hidden_space_st);
	XDEBUG_LOW_REPORT_1(0u, "%s", xtvfs_hidden_space_str);
	XDEBUG_LOW_REPORT_1(0u, "%s", Recovery_version_str);
	XDEBUG_LOW_REPORT_1(0u, "%s", Xtvfs_Init_TimeOut_str);
	XDEBUG_LOW_REPORT_1(0u, "%s", Xtvfs_Additional_Const_Data_Partition_str);
	XDEBUG_WARNING_1 (0u, "XSECTOR size %d", sizeof(XSECTOR));
	

	cur_time = X_NDS_OS_Get_Time_In_Ticks();
	start_time = cur_time;

	ret = SemInit();
	if(ret) {
		XDBG_Printf("\n  SZ@NDS : Init: SemInit failed 0x%x", ret);
	}
    ret = init_xtvfs_data_array();
	if(XTVFS_SUCCEED != ret){
		XDEBUG_LOW_REPORT_1(0u, "XTVFS::Init: init_xtvfs_data_array failed. ret = 0x%x", ret);
		return ret;
	}

	ExtentInit();
	/*Init all structures holding physical partitions' data*/
    ret = init_xtvfs_pparts_data_array(MAX_NUM_PHYS_PARTS);
	if(XTVFS_SUCCEED != ret){
		XDEBUG_LOW_REPORT_1(0u, "XTVFS::Init: init_xtvfs_pparts_data_array failed. ret = 0x%x", ret);
		return ret;
	}

	/*Init all structures holding disks' data*/
    ret = init_xtvfs_disks_data_array(MAX_NUM_DISKS);
	if(XTVFS_SUCCEED != ret){
		XDEBUG_LOW_REPORT_1(0u, "XTVFS::Init: init_xtvfs_disks_data_array failed. ret = 0x%x", ret);
		return ret;
	}

	/* Mark XTVFS is initialized */
	XtvFsInit() ;

	/* If XTVFS task enabled, create and init the task */	
#ifdef XTVFS_TASK
	XTVFS_TASK_Init(XtvfsTimeConditionedFlush);
#endif  /* XTVFS_TASK */
	
	
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	cur_time = end_time - start_time;

	/* Init the file recovery in case of power cut and files with extra cluster mechanism */
	CHKDSK_InitFilesToRecover(); 

	XDEBUG_LOW_REPORT_2(0u, "XTVFS Init total time %lu ticks %lu msec", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );

	return ret;
}

/*===========================================================================*/
XTVFSSTATUS InitDisk(int diskno)
/*!<
  \Description: Disk Initialization :
  \Parameters:
      \- diskno  :in, disk number
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(InitDisk) /* automatically added */ 
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	XULONG		cur_time, end_time, start_time;
	XDRIVE		*pdisk = 0;
    PHPARTITION *phypart = 0;

	/*Get the disk we work on */
	pdisk = pc_dskno2disk(diskno,FALSE);
	if(!pdisk){
		XDEBUG_ERROR_1(0u," XTVFS::InitDisk, Wrong parameter,diskno = %d !!!!!", diskno);
		return XTVFS_ERROR;
	}
	/*Shout when trying to init disk twice*/
    if(pdisk->is_open){
		XDEBUG_ERROR_1(0u," XTVFS::InitDisk, Disk is already opened. diskno = %d !!!!!", diskno);
		return XTVFS_ERROR;
	}

	cur_time = X_NDS_OS_Get_Time_In_Ticks();
	start_time = cur_time;
	/*Meanwhile, assume it's not multi partitions and also assume diskno always equal to ppartno*/
	phypart = pc_getpprt(diskno,FALSE);
	if(!phypart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::InitDisk Physical partition(= %d) is not supported !!!!!",diskno);
		return XTVFS_E_DEVICE;
	}

	/*Init all structures holding disks' data*/
    ret = init_xtvfs_disks_data_array(diskno);
	if(XTVFS_SUCCEED != ret){
		XDBG_Printf("\nXTVFS::InitDisk: init_xtvfs_disks_data_array failed. ret = 0x%x", ret);
		return ret;
	}

	ret = XtvfsUtilOpenDisk(diskno);
    if(XTVFS_SUCCEED != ret){
		XDBG_Printf("\n XTVFS::InitDisk, Disk = %d ,XtvfsUtilOpenDisk has failed", diskno);
		return XTVFS_ERROR;
	}

    /*Get disk serial number*/
	devio_read_serial(diskno, (char *) pdisk->disk_serial_number);
    if(XTVFS_SUCCEED == ret){
		ret = XtvfsPowerInit(diskno);
			if(XTVFS_SUCCEED != ret){
				XDEBUG_ERROR_2(0u,"XTVFS::InitDisk : XtvfsPowerInit failed, diskno = %d,ret = %d !!!!!", diskno,ret);
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_ERR , "XtvfsPowerInit failed,diskno = %d, ret = %d !!!!!", diskno,ret);
                XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT_DISK, XDAT_STATUS_FAIL,ret);
				XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_INIT_DISK, "XtvfsPowerInit failed");
				/*XtvfsSetState (XTVFS_STATE_INIT_FATAL);*/
			}
			else {
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_TRACE , ":  diskno = %d XtvfsPowerInit succeeded",diskno);
            }
	}
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	cur_time = end_time - start_time;
	XDBG_Printf("\n XTVFS::InitDisk Disk %d , total time %u ticks %u msec, stat = %d\n", diskno,cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() ,ret);
    if(XTVFS_SUCCEED == ret){
		pdisk->is_open = 1;
	}
	return ret;
}


void UnInitPpart(int ppartno)
{
	LPARTITION  *plpart_data = 0;
	LPARTITION  *plpart_stream = 0;

	pc_ppartfree(ppartno, 1);	
	plpart_data = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE);
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if(plpart_data){
		plpart_data->is_open = 0;
	}
	if(plpart_stream){
		plpart_stream->is_open = 0;
	}
}




/*---------------------------------------------------------------------------*/
XTVFSSTATUS InitPpart(int diskno,int ppartno,int b_fullInit)
/*!<
  \Description: Physical partition Initialization :
   1. Set Init time value of max retries of FAT reads.
   2. Allow timeout after reading bad sector, if necessary.
   3. Initialize data of logical partitions structures from disk.
   4. Scan&Check all files on physical partition.
   5. Count the free space clusters of data and Stream partition.
   6. If free space manager enabled, check&link free space.
  \Parameters:
      \- diskno     :in, disk number
      \- ppartno    :in, physical partition number
	  \- b_fullInit :in, full init says init in foreground
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(InitPpart) /* automatically added */ 
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	XULONG		cur_time, end_time, free_time, free_time1, start_time;
    PHPARTITION *phypart;
    int         current_default_ppartno = 0;
	ARGSUSED_INT(diskno) ;

    if(IS_OPEN_PPART(ppartno)){
		XDEBUG_ERROR_1(0u," XTVFS::InitPpart, ppart is already opened. ppartno = %d !!!!!", ppartno);
		return XTVFS_ERROR;
	}
    /*Check that the ppart in bound state*/
    if(!IS_BOUND_PPART(ppartno)){
		XDEBUG_ERROR_1(0u," XTVFS::InitPpart, ppart is not bound. ppartno = %d !!!!!", ppartno);
		return XTVFS_ERROR;
	}
	phypart = pc_getpprt(ppartno,FALSE);
	if(!phypart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::InitPpart Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}
	/* count number of mount operation on the phpart.
	   used for deletion task running - in case of remount (counter increase)
	   the task shouldn't continue to delete. there is no need for semaphore 
	   cause deletion task also check that ppart_stat = MOUNT_PARTITION. 
	   so if we start doing remount and the task :
	   1. runs before updating ppart_state update -> ppart_state is unmout -> stop delete
	   2. runs after updating ppart_state update -> mount_count is changed -> stop delete
	*/ 
	phypart->mount_count++;
    phypart->ppart_state = MOUNT_PARTITION;

	/* 
	  MUST be done before the call to XTVFS_CheckPpartInit
	  where phypart->proot_obj is initialized.
    */
	phypart->proot_obj = NULL;

	cur_time = X_NDS_OS_Get_Time_In_Ticks();
	start_time = cur_time;


	/*FAT32 don't need retries*/
	if(!XtvfsIsFat32Ppart(ppartno)){
		/* set Init time value of max retries of FAT reads */
		SetFatReadMaxRetries(INIT_MAX_RETRIES);
		/* Allow timeout after reading bad sector, if necessary (to give time to the disk to finish its recovery) */
		SetWaitErrorTimeout(ppartno,XFS_IO_TIMEOUT >= XFS_IO_TIMEOUT_ONLY_IN_RECOVERY);
	}

	/* Get the current default partition number */
	if (!pc_getdflt_ppartno(ILLEGAL_CONTEXT,&current_default_ppartno)) {
		tm_printf("XTVFS::InitPpart Error Getting Default partition number !!!!!\n");
		phypart->ppart_state = BOUND_PARTITION;
		return XTVFS_ERROR;

	}

    /*Set default partition number to the one that we are initializing*/
	if(!pc_setdflt_ppartno(ILLEGAL_CONTEXT,ppartno)){
		XDEBUG_ERROR_1(0u,"XTVFS::InitPpart(ppartno = %d), pc_setdflt_ppartno has failed !!!!!",ppartno);
	}

	/* Set XTVFS init timeout to the defined value for normal init, and to infinity in case of background recovery */
	if (b_fullInit) {
		XtvfsTimeOutSet(ppartno,XTVFS_INIT_TIMEOUT);
		XDBG_Printf("XTVFS: Init: normal init, set init timeout to %d Sec \n", XTVFS_INIT_TIMEOUT);
	}
	else {
		/* Partial init for background recovery */
		XtvfsTimeOutSet(ppartno,0);
		XDBG_Printf("XTVFS: Init: partial init, set init timeout to 0 Sec \n");
	}

	XtvfsSetState(ppartno,XTVFS_STATE_INIT_IN_PROCESS);


    /* Check and scan the fat and files of partition*/
	ret = XTVFS_CheckPpartInit(ppartno);
	end_time = X_NDS_OS_Get_Time_In_Ticks();
	cur_time = end_time - start_time;
	XDBG_Printf("\nXTVFS::InitPpart XTVFS_CheckPpartInit time %u ticks %u msec", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );
	/* If the disk OK, do the following : */
	if((b_fullInit) && (XTVFS_SUCCEED == ret)) {
		/* Count (and save) the free clusters on Data and Stream partition */
		pc_ifree(ppartno,DATA_PARTITION);
		free_time = X_NDS_OS_Get_Time_In_Ticks();
 		cur_time = free_time - end_time;
		XDBG_Printf("\n XTVFS::InitPpart pc_ifree() of data partition: time %u ticks %u msec", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );
        /* If free space manager enabled, initialize it */
#ifdef FREE_SPACE
		FreeSpaceInit(ppartno);
		LinkFreeSpace(ppartno);
#else
		pc_ifree(ppartno,STREAM_PARTITION); /* The known free clusters of the stream partition is calculated by FreeSpaceManager if it exists */
#endif  /* FREE_SPACE */

		free_time1 = X_NDS_OS_Get_Time_In_Ticks();
 		cur_time = free_time1 - free_time;
		XDBG_Printf("\n XTVFS::InitPpart FreeSpaceInit and LinkFreeSpace of stream partition : time %u ticks %u msek", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec());

#ifdef FREE_SPACE
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
		FreeSpaceCheck(ppartno,1);
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
#endif /* FREE_SPACE */


        XtvfsEventNotify(GET_PPART_LETTER(phypart), XTVFS_EVENT_MOUNT);
/*phypart->is_initialized = 1;*/
	}
	/*FAT32 don't need retries*/
	if(!XtvfsIsFat32Ppart(ppartno)){
		/* set default value of max retries of FAT reads */
		SetFatReadMaxRetries(-1);
		/* Disable the timeout after HDD low read error for run time, if necessary */
		SetWaitErrorTimeout(ppartno,XFS_IO_TIMEOUT >= XFS_IO_TIMEOUT_ALWAYS);
	}

    /*Set default partition number back to what it was*/
	if(!pc_setdflt_ppartno(ILLEGAL_CONTEXT,current_default_ppartno)){
		XDEBUG_ERROR_1(0u,"XTVFS::InitPpart(ppartno = %d), pc_setdflt_ppartno has failed !!!!!",current_default_ppartno);
		ret = XTVFS_ERROR;
	}
	/*Set state back to bound in case the mount failed*/
	if(XTVFS_SUCCEED != ret){
		UnInitPpart(ppartno);
		phypart->ppart_state = BOUND_PARTITION;
	}
	set_errno(ret);
	end_time = X_NDS_OS_Get_Time_In_Ticks();
 	cur_time = end_time - start_time;
	SetXtvfsInitDuration (ppartno, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );

	/* Update XTVFS state if was not modified before. In case of partial init, the caller should update the XTVFS state */
	if( b_fullInit && (XTVFS_STATE_INIT_IN_PROCESS == s_XtvfsState[ppartno]) ){
		XtvfsSetState(ppartno,(XTVFS_SUCCEED == ret) ? XTVFS_STATE_WORKING : XTVFS_STATE_INIT_FAILED);
	}

	/*prints extra testing results*/
	Do_XDAT_post_init(ppartno,ret);
    XDBG_Printf("\n XTVFS::InitPpart InitPpart total time %u ticks %u msec", cur_time, cur_time * 1000 / X_NDS_OS_Time_Tick_Per_Sec() );

	return ret;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS BindPpart(int diskno,int ppartno, char *drive_letter, int handle)
/*!<
  \Description: Bind the physical partition.
   1.  Allocate resources for this partition.
   2.  Reset data structures related to this partition.
   3.  Connect between physical partition and its logical partitions
   4.  Set the partition state to bind.
  \Parameters:
      \- diskno          : in, disk number
      \- ppartno         : in, physical partition number
	  \- partition_name  : in, The name of the partition.(e.g /dev/sda1) in linux and TBD in legacy).
      \- drive_letter    : in, The partition letter allocated by Device manager.Used in XTVFS API's.
	  \- handle          : in, The handle of the parameter bag. This function requires a vaild handle.

  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat = XTVFS_ERROR;
    PHPARTITION *phypart;
    LPARTITION  *plpart;
	XDRIVE * xdrive; 

	XDEBUG_DEFINE_FUNC(BindPpart);
	XDEBUG_LOW_REPORT_4(0u, "Enter: diskno=%d ppartno=%d driver_letter=%s handle=%d",
		diskno, ppartno,  drive_letter, handle);
	/* Validate that the given ppart bag is valid*/
	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle), stat, XTVFS_E_ARGUMENT); 

	phypart = pc_getpprt(ppartno,FALSE);
	XERR_CHECK_RAISE(NULL != phypart,stat,XTVFS_ERROR);
	xdrive = pc_dskno2disk(ppartno,FALSE);
	XDEBUG_ASSERT(NULL != xdrive); 


	xdrive->default_extent_file_base = XtvfsGetDefaultExtentBase(handle); 

	/*Set the partition data as given*/
    strncpy(phypart->ppart_letter, drive_letter, MAX_DEV_NAME_LEN-1);
	phypart->ppart_letter[MAX_DEV_NAME_LEN-1] = '\0';

	/*Set partition number*/
	phypart->ppart_number = ppartno;

	/*Set disk number */
	SET_PPART_DISKNO(phypart,diskno);

   /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE);
	XERR_CHECK_RAISE(0 != plpart, stat, XTVFS_E_DEVICE);

	/*Connect data lpartition to physical partition*/
	plpart->phpart = phypart;

   /* Get Pointer to the structure of stream partition */
	plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,FALSE);
	XERR_CHECK_RAISE(0 != plpart, stat, XTVFS_E_DEVICE);
		plpart->phpart = phypart;

	/*Set ppart state to bound*/
	phypart->ppart_state = BOUND_PARTITION;

	stat = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT 
	
	XDEBUG_LOW_REPORT_1(0u, "Exit: stat=0x%x", stat);
	return stat;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS UnBindPpart(int ppartno)
/*!<
  \Description: UnBind the physical partition.
   1.  Deallocate resources for this partition.
   2.  Reset data structures related to this partition.
   3.  Set the partition state to none.
  \Parameters:
      \- ppartno    :in, physical partition number
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat = XTVFS_ERROR;
    PHPARTITION *phypart;
	int diskno ; 
	XDEBUG_DEFINE_FUNC(UnBindPpart); 

	diskno = PPARTNO_TO_DISKNO(ppartno); 

	SET_DISK_FORMAT_ALLOWED(diskno,0); 

	/*Reset all data related to given physical partition*/
	stat = init_xtvfs_pparts_data_array(ppartno);
	XERR_GO(XTVFS_SUCCEED == stat); 

	phypart = pc_getpprt(ppartno,FALSE);
	if(!phypart ) {
		XERR_RAISE(stat, XTVFS_E_DEVICE); 
	}

    /*Set ppart state to non state*/
	phypart->ppart_state = NONE_PARTITION;

	stat = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT

    XDEBUG_LOW_REPORT_1(0u, " XTVFS::UnBindPpart  ended , stat = %d", stat );
	return stat;
}

/*===========================================================================*/
XTVFSSTATUS XtvfsGetDeviceName(int ppartno, unsigned int buffer_size ,char * device_name)
/*!<
  \Description: Retrievs the device name by the ppartno. 
  \Parameters:
      \- ppartno		:in, physical partition number. 
	  \- device_name	:out, the name of the device

  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XtvfsGetDeviceName) /* automatically added */ 
	XTVFSSTATUS stat ; 

	if (buffer_size < MAX_DEVICE_NAME_LEN+1) {
		XDEBUG_ERROR_0(0u,"XtvfsGetDeviceName not enough space in buffer !!!!!");  
		stat = XTVFS_ERROR; 
	} else {
		if (NO_VALUE == ppart_to_drive_letter[ppartno]) {
			XDEBUG_ERROR_1(0u,"XtvfsGetDeviceName : ppartno = %d is not bound!!!!! ", ppartno);  
			stat = XTVFS_ERROR ; 
		} else {
			strcpy(device_name, ppart_to_device_name[ppartno]);
			XDBG_Printf("XtvfsGetDeviceName : device_name=%s, ppartno = %d\n",device_name, ppartno);  
			stat = XTVFS_SUCCEED;
		}
	}
	return stat ; 
}

/*===========================================================================*/
/*
Important Note :   Initialization Code from pc_memry.c MUST be merged to thses functions
*/
/*===========================================================================*/
static XTVFSSTATUS init_xtvfs_pparts_data_array(int ppartno)
/*!<
  \Description: Initialization of data structures related to physical partitions :
                Could be called on XTVFS init for initializing all pparts structure,
				or on certain ppart init for initializing specific ppart structure only.
   1.  Init data holders array regarding to pparts.
   2.  Reset physical partition data structures .
   3.  Reset logical partition data structures .
   2.  Init the data regarding IO which is disk related.
  \Parameters:
      \- ppartno  :in, physical partition number. MAX_NUM_PHYS_PARTS indicates all the pparts.

  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	XtvfsInitPpartsStructure(ppartno);
	/*Reset the lparts data structures of given ppart. Must be before FatInit*/
	XtvfsInitLpartsStructure(ppartno);
    init_init_state(ppartno);
	init_cluster_buffers(ppartno);
	init_freechain_data(ppartno);
    init_inout_data(ppartno);
	/* Allocate and initialize FAT RAM structures for ppart */
	ret = FatInit(ppartno);
    if(XTVFS_SUCCEED != ret){
		XDBG_Printf("\n XTVFS::FatInit ,ppartno = %d ,FatInit has failed", ppartno);
		return ret;
	}

    return ret;
}
/*===========================================================================*/
XTVFSSTATUS init_xtvfs_disks_data_array(int diskno)
/*!<
  \Description: Initialization of data structures raelated to disks :
                Could be called on XTVFS init for initializing all disks structure
				or on certain disk init for initializing that disks structure only.
   1.  Reset disks data structures .
   2.  Init the data regarding IO which is disk related.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(init_xtvfs_disks_data_array) /* automatically added */ 
    /* MAX_NUM_DISKS indicates to initialize all disks structures,so here MAX_NUM_DISKS is valid parameter*/
	if((MAX_NUM_DISKS == diskno) || (IS_VALID_DISK_NUMBER(diskno))){
		XtvfsInitDiskStructure(diskno);
		init_disk_devio_data(diskno);
	}
	else{
		/*diskno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS::init_xtvfs_disks_data_array Given diskno(= %d) is out of range. !!!!! ", diskno);
		return XTVFS_E_ARGUMENT;
	}
	return XTVFS_SUCCEED;
}
/*===========================================================================*/
static XTVFSSTATUS init_xtvfs_data_array()
/*!<
  \Description: Initialization of general data structures in XTVFS :
                This should be executed on XTVFS init only
   1.  Init blocks pool array .
   2.  Init drobjs pool array.
   3.  Init finodes pool array.
   4.  Init files pool array.
   5.  Init user table pool array.
   6.  Init format allowed flag(for all pparts) and observer data.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(init_xtvfs_data_array)
    XTVFSSTATUS ret = XTVFS_SUCCEED;
	XSTATUS     init_ret;

	if(XTRUE == s_bInitialized){
		XDEBUG_WARNING_0(0u," !!! XTVFS::init_xtvfs_data_array. XTVFS is already initialized. s_bInitialized = XTRUE  !!! ");
        return XTVFS_ERROR;
	}
	pc_init_blks_pool();
	pc_init_drobjs_pool();
	pc_init_finodes_pool();
	pc_init_files_pool();
	XBIT_Init_data();

	/* Call the kernel specific initialization code */
	if (!ks_resource_init()) {
		XDEBUG_ERROR_0(0u," XTVFS_ERROR  Init of tables has been failed !!!!!");
		ret = XTVFS_ERROR;
		return ret;
	}
	init_observer_data();
	init_smarttest();
	/*This should be done by Registration layer for every driver that registers itself.
	  Meanwhile it's here	*/
	/* Initialize LowLevel HD */
	init_ret = XHddLowInit((XHddLow_CRITICAL_ERROR_HANDLER)critical_error_handler);
	if(CRITICAL_ERROR_ABORT == init_ret) {
		return(XTVFS_ERROR);
	}
	return ret;
}


/*===========================================================================*/
XTVFSSTATUS XTVFS_CheckFileSystem (char *PpartPath, XFS_CHECK_MODE mode, XFS_CHECK_RESULT *result)
/*!<
  \Description: Checks the XTVFS metadata on the disk. If fix option is enabled, XTVFS tries to fix it as possible.
  \Parameters:
  	  \- PpartPath :	in,  partition path
      \- mode   :	in,  How to run (check only or check&fix)
      \- result :   out,
		XFS_CHECK_OK		= 0,	 XTVFS could be mounted
		XFS_CHECK_FATAL		= 1,	 XTVFS is damaged without possibility to restore
		XFS_CHECK_FAILED	= 2,	 XTVFS is damaged, but it is possible to restore

  \Returns:
	XTVFS_SUCCEED if XTVFS is OK,
	error code, if XTVFS is damaged
\*===========================================================================*/
{
	XTVFSSTATUS status = XTVFS_ERROR;
	int			old_protection;
	int         ppartno = -1; /* discover uninitialised */
    int         diskno;
	XDEBUG_DEFINE_FUNC(XTVFS_CheckFileSystem); 
	XDEBUG_APIENTER_3(0u, "PpartPath=%s,mode=0x%x,result=%p", PpartPath,mode,result); 

	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT )) {
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	old_protection = isXtvfsWriteProtectEnable();

		/*get the disk number of ppart*/
	diskno = PPARTNO_TO_DISKNO(ppartno);
		if(XFS_CHECK_MODE_CHECK == mode){
			XtvfsWriteProtectEnable( 1 );
		}

		status = InitPpart(diskno,ppartno,0);
		if(XFS_CHECK_MODE_CHECK == mode){
			XtvfsWriteProtectEnable( old_protection );
		}

		if(XTVFS_SUCCEED == status){
			*result = XFS_CHECK_OK;
			XtvfsSetState(ppartno,XTVFS_STATE_INIT_NOT_INITIALISED);
		}
		else if ( XTVFS_STATE_INIT_TIMED_OUT == s_XtvfsState[ppartno] ) {
			*result = XFS_CHECK_FAILED;
			/* No need to update the XTVFS state */
		}
		else if ( XFS_CHECK_MODE_CHECK == mode ) {
			*result = XFS_CHECK_FAILED;
			/* In check mode, the check can fail only becuase of the write protection, so we set XTVFS state
				to not initialized, as there is a posibility that it can be fixed during init or if recovery is
				executed in fix mode */
			XtvfsSetState(ppartno,XTVFS_STATE_INIT_NOT_INITIALISED);
		}
		else {
			*result = XFS_CHECK_FATAL;
			XtvfsSetState(ppartno,XTVFS_STATE_INIT_FAILED);
		}
 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*result=%d",status,*result); 
	return status;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetState(char *PpartPath, XTVFS_STATE *pstate)
/*!<
  \Description: Gets XTVFS status. Could be called any time
  \Parameters:
	  \- PpartPath  : in, Physical partition name
      \- pstate : out : XTVFS state
  \Returns: XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	int ppartno;
	XTVFSSTATUS status = XTVFS_ERROR ; 
	XDEBUG_DEFINE_FUNC(XTVFS_GetState); 
	XDEBUG_APIENTER_2(0u,"PpartPath=%s,pstate=%p",PpartPath,pstate); 
	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT);
	}

	*pstate = s_XtvfsState[ppartno];
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*pstate=%lu",status,*pstate); 
	return status;
}
/*===========================================================================*/
const char * XTVFS_GetStateName (XTVFS_STATE state)
/*!<
  \Description: Converts the XTVFS state number into meaningful text string
  \Parameters:
      \- state : in : XTVFS state
  \Returns: Pointer to the relevant text
\*---------------------------------------------------------------------------*/
{
	const char * stateName = NULL; 
	XDEBUG_DEFINE_FUNC(XTVFS_GetStateName); 
	XDEBUG_APIENTER_1(0u,"state=%lu",state); 
	switch (state) {
		case XTVFS_STATE_UNDEF:
			stateName = s_StateName_Undef;
			break ; 
		case XTVFS_STATE_WORKING:
			stateName = s_StateName_Working;
			break ; 
		case XTVFS_STATE_INIT_NOT_INITIALISED:
			stateName = s_StateName_INI;
			break ; 
		case XTVFS_STATE_INIT_IN_PROCESS:
			stateName = s_StateName_IIP;
			break ; 
		case XTVFS_STATE_INIT_FAILED:
			stateName = s_StateName_IF;
			break ; 
		case XTVFS_STATE_INIT_TIMED_OUT:
			stateName = s_StateName_ITO;
			break ; 
		case XTVFS_STATE_FORMAT_IN_PROCESS:
			stateName = s_StateName_FIP;
			break ; 
		case XTVFS_STATE_FORMAT_FAILED:
			stateName = s_StateName_FF;
			break ; 
		case XTVFS_STATE_SHUTDOWN_IN_PROCESS:
			stateName = s_StateName_SIP;
			break ; 
		default:
			stateName = s_StateName_ERROR;
			break ; 
	}
	XDEBUG_APIEXIT_1(0u,"name=%s",stateName);
	return stateName; 
}
       
XULONG XTVFS_GetXtvfsInitDuration (char *PpartPath)
{
	XULONG duration;
	int    ppartno;
	char   * pc_parseppart_retval = NULL ; 
	XDEBUG_DEFINE_FUNC(XTVFS_GetXtvfsInitDuration); 
	XDEBUG_APIENTER_1(0u,"PpartPath=%s",PpartPath); 

	ARGSUSED_PVOID((PFVOID) pc_parseppart_retval); 
	pc_parseppart_retval = pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT); 
	/* 
	  CQ532846
	  Since this function returns duration and not status, in case of error,
	  as can happen when there is no disk, we return XTVFS_E_ARGUMENT as the
	  duration (though it has nothing to do with duration).
	  This is not the ideal behavior but it was the old behavior and it works.
	 */
	XERR_CHECK_RAISE(NULL != pc_parseppart_retval, duration, XTVFS_E_ARGUMENT); 
	
	X_NDS_OS_Enter_Critical();
	duration = s_XTVFS_Init_Duration[ppartno];
	X_NDS_OS_Exit_Critical ();
	
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"duration=%lu",duration); 

	return (duration);
}

/*---------------------------------------------------------------------------*/
void XtvfsSetState(int ppartno,XTVFS_STATE state)
/*!<
  \Description: Sets XTVFS status. Could be called any time
  \Parameters:
      \- PpartPath : in  : physical partition number.
      \- pstate    : out : XTVFS state
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XtvfsSetState); 
	s_XtvfsState[ppartno] = state;
	XDEBUG_LOW_REPORT_3(0u," XtvfsSetState: ppartno = %d,  new state = %s (%d)", ppartno, XTVFS_GetStateName(state), (int)state);
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XTVFS_InitSetTimeout(char *PpartPath,XULONG timeout)
/*!<
  \Description: Set max. time for ppart init.
  \Parameters:
      \- PpartPath : in  : physical partition name.
      \- timeout : in :max. time, timeout=0 means no boundary
  \Returns:
  \Returns: XTVFS_SUCCEED
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVFS_InitSetTimeout) /* automatically added */ 
	int ppartno;

	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XDEBUG_ERROR_1(0u,"XTVFS::XTVFS_InitSetTimeout : wrong parameter, PpartPath = %s.!!!!!",PpartPath);
		return XTVFS_E_ARGUMENT;
	}

	XtvfsTimeOutSet(ppartno,timeout);
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
unsigned long XTVFS_GetXtvfsInitTimeOut (void)
/*!<
  \Description: Gets the defined XTVFS init timeout value.
  \Parameters: None.
  \Returns: The defined XTVFS init timeout (Sec)
\*---------------------------------------------------------------------------*/
{

#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_GetXtvfsInitTimeOut timeout = %u Sec \n", XTVFS_INIT_TIMEOUT);
#endif
	return (XTVFS_INIT_TIMEOUT);
}

/*---------------------------------------------------------------------------*/
static void SetXtvfsInitDuration (int ppartno,XULONG duration)
/*!<
  \Description: Sets the last XTVFS init duration.
  \Parameters:
      \- ppartno : in, Physical partition number.
      \- duration : in, XTVFS init duration (mSec)
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	X_NDS_OS_Enter_Critical();
	s_XTVFS_Init_Duration[ppartno] = duration;
	X_NDS_OS_Exit_Critical();

#ifdef DEBUG
	XDBG_Printf ("XTVFS: SetXtvfsInitDuration ppartno = %d,duration = %u mSec \n", ppartno,duration);
#endif
	return;
}

static void init_init_state(int ppartno)
{
	XDEBUG_DEFINE_FUNC(init_init_state) /* automatically added */ 
	int i = 0;

	/* If (MAX_NUM_PHYS_PARTS == ppartno) init all p-part's data becuse it's FS initialization */
	if(MAX_NUM_PHYS_PARTS == ppartno){
		memset(s_XTVFS_Init_Duration,0,sizeof(s_XTVFS_Init_Duration));
		for( i = 0; i < MAX_NUM_PHYS_PARTS; i++){
			s_XtvfsState[i] = XTVFS_STATE_INIT_NOT_INITIALISED;
		}
	}
	else if(IS_VALID_PPART_NUMBER(ppartno)){
		s_XTVFS_Init_Duration[ppartno] = 0 ;
		s_XtvfsState[ppartno] = XTVFS_STATE_INIT_NOT_INITIALISED;
	}
	else{
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS::init_init_state Given ppartno(= %d) is out of range. !!!!! ", ppartno);

	}

}
/*===========================================================================*/
XTVFSSTATUS XTVFS_Bind (char *device_name, char *partition_name, char *drive_letter,int PpartInfoHandle)
/*!<
  \Description: Bind a partition using the data pointed by PpartInfoHandle.
                The user must set partition data to the parameter bag before binding a partition.
                Allocate resources partially but do not initialize partition from disk.
  \Parameters:
        \- device_name     : in ,  The name of the physical device.(e.g. /dev/sda in linux and TBD in legacy).
  	    \- partition_name  : in ,  The name of the partition.(e.g. /dev/sda1) in linux and TBD in legacy).
        \- drive_letter    : in ,  The partition letter allocated by Device manager.Used in XTVFS API's.
		\- PpartInfoHandle : in ,  The handle to Physical partition info.

  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XSTATUS		xstat ; 
	int         ppartno = -1 ;
    XDRIVE      *pdisk = 0;
	int         diskno;
	int			handle = -1 ; 
	/*These variable are patch for binding the internal disk */
	char internal_disk_dletter = 'A' ; 
	char internal_disk_dletter_lower = 'a' ; 
	const int  internal_disk_diskno  =  INTERNAL_DISKNO  ; 
	/*End of patch variables */

	PHPARTITION *phpart = 0;
	MSD_DEVICE_ID   devId;

	XDEBUG_DEFINE_FUNC(XTVFS_Bind);
	XDEBUG_APIENTER_4(0u, "device_name=%s,partition_name=%s,drive_letter=%s,PpartInfoHandle=%d",
				device_name, partition_name,drive_letter,PpartInfoHandle);
    /*Check that pointers are valid */
	status = XTVFS_E_ARGUMENT;
	XERR_GO((device_name != NULL) && (partition_name != NULL)  && (drive_letter!= NULL)); 

	/* Validate the format of the drive letter string */
	XERR_GO(CheckDriveLetterFormat(drive_letter) == XTVFS_SUCCEED); 

	/* validates that the drive letter is not already in use*/
	if (!DriveLetterNotInUse(drive_letter)) {
		XERR_RAISE(status,XTVFS_ERROR);
	}

	/*This patch is for the case that we bind the internal disk*/
	if ((*drive_letter == internal_disk_dletter) || (*drive_letter == internal_disk_dletter_lower)) {
		ppartno = internal_disk_diskno ; 
	} else {
		/* Finds an unbound ppartno */
		if (FindUnboundPpartno(&ppartno, 0) != XTVFS_SUCCEED)  {
			XERR_RAISE(status, XTVFS_ERROR);
		}
	}
	
 	if((INVALID_PPART_INFO_BAG_HANDLE != PpartInfoHandle) && 
		(ppart_info[PpartInfoHandle].default_extent_file_base != EXTENT_FILE_BASED_DISC))
	{
		device_name = partition_name;	/* for partition based the partition_name is used to identify the volume */
 		if(ppart_info[PpartInfoHandle].default_extent_file_base == EXTENT_FILE_BASED_CLUSTER)
		{
			XDEBUG_WARNING_0(0u,"binding cluster based");
		} else {
			XDEBUG_WARNING_0(0u,"binding partition based");
		}
 	} else {
 		XDEBUG_WARNING_0(0u,"binding disk based");
 	}
	/* Bind the Ppartno to the given drive letter and device name */
	BindDriveLetterToPpartno(ppartno,drive_letter,device_name); 

	xstat = XtvfsDrivers_ConnectDevice(partition_name);
	XERR_CHECK_RAISE(X_OK == xstat, status, XTVFS_ERROR);

	xstat = MSD_HIGH_GetIdFromString(partition_name, &(pc_getpprt(ppartno,FALSE)->msd_dev_id));
	XERR_CHECK_RAISE(X_OK == xstat, status, XTVFS_ERROR);

	/*Currently, disk number is as partition number */
	diskno = PPARTNO_TO_DISKNO(ppartno);

	/*Check that the partition is not already mounted*/
    if(IS_OPEN_PPART(ppartno)){
		XERR_RAISE(status, XTVFS_ERROR); 
	}
	/*Check that the partition is not already bound*/
    if(IS_BOUND_PPART(ppartno)){
		XERR_RAISE(status, XTVFS_ERROR); 
	}

    /*If the disk is not opened, initialize disk*/
	if(!IS_OPEN_DISK(diskno)){
		status = InitDisk(diskno);
		XERR_GO(XTVFS_SUCCEED == status) ; 
		
	}

	/*Get the disk we work on */
	pdisk = pc_dskno2disk(diskno,TRUE);
	if(!pdisk ) {
		XERR_RAISE(status, XTVFS_ERROR); 
	}

	if(INVALID_PPART_INFO_BAG_HANDLE != PpartInfoHandle){
		handle = PpartInfoHandle;
	} else {
		/* Simulate the calls for parameter bag info */
		status = XTVFS_CreatePpartInfoBag(drive_letter,&handle);
		ASSERT_OR_XERR_GO_NO_DISK(XTVFS_SUCCEED == status);
	}
	
	/*Set Data */
	pdisk->bytspsector = 512;


	/*Bind the partition */
	status = BindPpart(diskno,ppartno,drive_letter,handle);
	XERR_GO (XTVFS_SUCCEED == status); 	

	/*As default - Format of ptables and pparts on this disk is allowed*/
	SET_DISK_FORMAT_ALLOWED(diskno,1);

	status = XTVFS_SUCCEED; 

XDEBUG_EXIT_POINT 

	if ( (status != XTVFS_SUCCEED)  &&(ppartno != NO_VALUE) ) {
		UnbindDriveLetterFromPpartno(ppartno) ; 
                phpart = pc_getpprt(ppartno,FALSE);
                devId = phpart->msd_dev_id ;
                XtvfsDrivers_DisconnectDeviceDefault(devId);
	}

    if ((INVALID_PPART_INFO_BAG_HANDLE != handle) && (INVALID_PPART_INFO_BAG_HANDLE == PpartInfoHandle) ) {
	    XTVFS_DestroyPpartInfoBag(handle) ;  
    }

	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);  
	
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_UnBind(char *PpartPath)
/*!<
  \Description: Unbind the given partition letter.

  \Parameters:
		\- PpartPath :	Physical partition name e.g.  "A:", "B:",... .
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XSTATUS		ret = X_ERROR; 
	int         ppartno;
	int			diskno;
	XDRIVE		*pdisk;
	MSD_DEVICE_ID   devId; 
	LPARTITION  *plpart_data = 0;
	LPARTITION  *plpart_stream = 0;
	PHPARTITION *phpart = 0;

	XDEBUG_DEFINE_FUNC(XTVFS_UnBind); 

	XDEBUG_APIENTER_1(0u,"PpartPath=%s",PpartPath);

	ARGSUSED_INT((int) ret); 
	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	phpart = pc_getpprt(ppartno,FALSE);
	XERR_GO(NULL != phpart); 
	devId = phpart->msd_dev_id ; 

	diskno = PPARTNO_TO_DISKNO(ppartno) ;

	/* Free all blocks associated with the physical partition   */
	plpart_data = pc_prtno2prt(ppartno, DATA_PARTITION, FALSE);
	plpart_stream = pc_prtno2prt(ppartno, STREAM_PARTITION, FALSE);
	if (NULL != plpart_data) {
		pc_free_all_blk(plpart_data);
	}
	if (FALSE == phpart->isDataOnlyPartition) {
		if (NULL != plpart_stream) {
			pc_free_all_blk(plpart_stream);
		}
	}
		
	/* Close the disk */
	status = 	XtvfsUtilCloseDisk(diskno) ;
	XERR_GO (XTVFS_SUCCEED == status );

	status = UnBindPpart(ppartno);
	XERR_GO (XTVFS_SUCCEED == status);

	/* Unbinds the drive letter from the ppartno*/
	UnbindDriveLetterFromPpartno(ppartno) ; 

	/*Get the disk we work on */
	pdisk = pc_dskno2disk(diskno,TRUE);
	XERR_GO (NULL !=pdisk );
	pdisk->is_open = 0;

	ret = XtvfsDrivers_DisconnectDevice(devId);
	XERR_CHECK_RAISE(X_OK == ret, status, XTVFS_ERROR) ;
	status = XTVFS_SUCCEED ; 

XDEBUG_EXIT_POINT

	
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status;
}

static XTVFSSTATUS FailMountIfOtvErtDoesNotExist(void)
{
	int drobjAllocated = FALSE ; 
	XTVFSSTATUS status = XTVFS_ERROR; 	
	DROBJ * pobj ; 
	XDEBUG_DEFINE_FUNC(FailMountIfOtvErtDoesNotExist) ;

	XDEBUG_MILESTONE_0(0u, "Enter:"); 
	status = pc_fndnode("A:\\OTVERT.MAP", &pobj, ILLEGAL_CONTEXT); 
	/* if it was not found, and no OTVERT.MAP, we fail the mount*/
	XERR_GO(XTVFS_SUCCEED == status); 
	drobjAllocated = TRUE ; 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	s_CheckOtvErtMap = FALSE ; 
	if (TRUE == drobjAllocated) {
		pc_freeobj(pobj); 		
	}
	XDEBUG_MILESTONE_1(0u, "Exit:status=0x%x",status); 
	return status ; 
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Mount (char *PpartPath)
/*!<
  \Description: Prepare the given partition for work.

  \Parameters:
		\- PpartPath :	Physical partition name e.g.  "A:", "B:",... .
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
    XTVFSSTATUS status = XTVFS_ERROR;
    int    ppartno = -1, is_mounted = 0;
    XDEBUG_DEFINE_FUNC(XTVFS_Mount) ; 
    XDEBUG_APIENTER_1(0u, "PpartPath=%s",PpartPath);

    status = MountPartition(PpartPath, 1, &ppartno);
    XERR_GO(XTVFS_SUCCEED == status);
    is_mounted = 1;
    
    /* This check is for migration from legacy (OTV) to fusion. 
    The flag is turned on only for this purpose. 
    We also assume here that no external disk will be without copy of
    the boot sector. 
    */
    if ( (0 == ppartno) && (TRUE == s_CheckOtvErtMap)) {
	/* Note that this function returns error also if the boot sector was fixed*/
	status = FailMountIfOtvErtDoesNotExist();
        XERR_GO(XTVFS_SUCCEED == status); 
    }

    status = XTVFS_SUCCEED ;
    
XDEBUG_EXIT_POINT 

    if((XTVFS_SUCCEED != status) && is_mounted)
    {
        XTVFS_UnMountWithoutLock(ppartno, 0);
    }
    XDEBUG_APIEXIT_2(0u,"status=0x%x, s_mount_count=%d",status, s_mount_count);
    return status;

}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_UnMount"
#undef FTIME_
#define FTIME_ XTVFS_UnMount_Time_
XTVFSSTATUS XTVFS_UnMount (char *PpartPath,int b_DiskExtracted)
/*!<
  \Description: UnMount the given partition letter.
                Deallocate partition's resources.
  \Parameters:
		\- PpartPath :	    in :Physical partition name e.g.  "A:", "B:",... .
		\- b_DiskExtracted, in : Indicate whether the disk was phusically extracted.
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	unsigned long FTIME_ = XtvCurrentTime(); 
	XTVFSSTATUS status = XTVFS_ERROR;
	int         ppartno;
	int			semTaken = FALSE ;
	int     partno;
	XDEBUG_DEFINE_FUNC(XTVFS_UnMount); 
	XDEBUG_APIENTER_2(0u,"PpartPath=%s,b_DiskExtracted=%d",
							PpartPath,b_DiskExtracted);

	if (!pc_parseppart( &ppartno, PpartPath, ILLEGAL_CONTEXT)){
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	In_NoPowerCheck(ppartno); 
	semTaken = TRUE ;        
	status = XTVFS_UnMountWithoutLock(ppartno, b_DiskExtracted); 
	XERR_GO (XTVFS_SUCCEED == status) ;

    if((!b_DiskExtracted) && XTVFS_GetFastMount()){
        status = MountPartition(PpartPath, 0, &partno);
        XERR_GO (XTVFS_SUCCEED == status) ;
        status = XTVFS_UnMountWithoutLock(ppartno, b_DiskExtracted); 
        XERR_GO (XTVFS_SUCCEED == status) ;
    } 

	status = XTVFS_SUCCEED ;

XDEBUG_EXIT_POINT
	if (TRUE == semTaken) {
		OutOptionalFlush(ppartno,FNAME_,FTIME_, FALSE) ; 
	}

	XDEBUG_APIEXIT_2(0u,"status=0x%x, s_mount_count=%d",status, s_mount_count);
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_IsMounted (char *pPartPath, int* pIsMounted)
/*!<
  \Description: Tests whether the partition has been mounted or not.
  \Parameters:	
	\- pPartPath: in, physical partition name e.g.  "A:", "B:",.. . if pPartPath == NULL - refer it as internal disk.
	\- pIsMounted:  out, TRUE if it is mounted; otherwise FALSE.
  \Returns: XTVFS_SUCCEED if pPartPath exists, other if not.
<<< there is no use of semaphore. we assume PVR call this function only after the partition is mounted >>>
\*===========================================================================*/


{
	int			ppartno= -1;
	char		pPartPathInternal[] = "A:";
	XTVFSSTATUS status = XTVFS_ERROR;

	XDEBUG_DEFINE_FUNC(XTVFS_IsMounted) ; 
	XDEBUG_APIENTER_1(0u, "pPartPath=%s",pPartPath);

	/* if pPartPath == NULL - refer it as internal disk */
	if (pPartPath == NULL)
	{
		pPartPath = pPartPathInternal;
	}
	if (!pc_parseppart( &ppartno, pPartPath, ILLEGAL_CONTEXT))
	{
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}
	*pIsMounted = IS_OPEN_PPART(ppartno);
	status = XTVFS_SUCCEED ;
	
XDEBUG_EXIT_POINT
	
	XDEBUG_APIEXIT_2(0u,"status=0x%x, *pIsMounted = %d",status, *pIsMounted);
	return status;	
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_UnMountWithoutLock(int ppartno , int b_DiskExtracted) 
{
	XTVFSSTATUS stat = XTVFS_ERROR;

	XDEBUG_DEFINE_FUNC(XTVFS_UnMountWithoutLock); 

	XDEBUG_LOW_REPORT_2(0u,"Unmount without lock  of %d ,Started. b_DiskExtracted = %d.",ppartno,b_DiskExtracted);

	/*Check that the partition is in mount state*/
    if(!IS_OPEN_PPART(ppartno)){
		XERR_RAISE(stat, XTVFS_ERROR); 
	}

	/* Deallocates resources and turns file to zombies */
  	stat = XtvfsUtilClosePpart(ppartno,b_DiskExtracted);
	XERR_GO(XTVFS_SUCCEED == stat);

	/* after unmounted, requests for deletion are being ignored.
	   that means that XTVFS task dosent continue to delete, but it also 
	   doesn't initialize it parameters.therefore we call freechain data  */
	init_freechain_data(ppartno);

	stat = XTVFS_SUCCEED ; 

XDEBUG_EXIT_POINT
	s_mount_count--;	/* decrement count even if there is an error, as the partition will not be used */

	XDEBUG_LOW_REPORT_2(0u, "UnmountWithoutLock ppartno = %d Ended. stat = %d ",ppartno,stat);
	return stat;
}

/*===========================================================================*/
static XTVFSSTATUS MountPartition (char* PpartPath, int bmake_cemetery, int* ppartno)
{
    XTVFSSTATUS status = XTVFS_ERROR;
    int     diskno;
    char    cemetery[16] = {0};
    int     len = sizeof(cemetery) - 1;
    unsigned char attrib;
    int           context;
    XDEBUG_DEFINE_FUNC(MountPartition) ; 
    XDEBUG_APIENTER_2(0u, "PpartPath=%s bmake_cemetery = %d",PpartPath, bmake_cemetery);

    if (!pc_parseppart(ppartno, PpartPath, ILLEGAL_CONTEXT)){
	XERR_RAISE(status, XTVFS_E_ARGUMENT); 
    }
    if (s_mount_count == 0) {
        /* no mounted drives, reset extent buffer usage state so it will be used in the mount of the first file */
	ResetExtentPoolState();
    }

    /* Get disk number related to ppartno*/
    diskno = PPARTNO_TO_DISKNO(*ppartno);
    status = pc_init_partition_geometry(diskno); 
    XERR_GO(XTVFS_SUCCEED == status);
    status = InitPpart(diskno,*ppartno,1);
    XERR_GO(XTVFS_SUCCEED == status);
    status = RecoverFilesThatHaveIncorrectMetaData(PpartPath); 
    ASSERT_OR_XERR_GO_NO_DISK(XTVFS_SUCCEED == status);
    //cemetery creation:
    stringCopyWithSize(cemetery, PpartPath, len);
    len -= strlen(cemetery);
    strncat(cemetery, FILE_CEMETERY_NAME, len);

    if(bmake_cemetery)
    {
        if(!isXtvfsWriteProtectEnable())
        {
            status = pc_deltree(cemetery, -1);
            if(status != XTVFS_SUCCEED)
            {
                pc_get_attributes(cemetery, &attrib, -1);
                pc_set_attributes(cemetery, (XUCHAR)(attrib & (~AHIDDEN)), -1);
                status = pc_deltree(cemetery, -1);
            }
            status = pc_mkdir(cemetery, -1);
            XERR_GO(XTVFS_SUCCEED == status);
            /* Mark the cemetery as hidden in order to hide it from the API's clients */		
            context = GetUserContext();
            pc_get_attributes(cemetery, &attrib, context);
            pc_set_attributes(cemetery, (XUCHAR)(attrib | AHIDDEN), context);
        }
    }

    status = XTVFS_SUCCEED ;
    s_mount_count++;
	
XDEBUG_EXIT_POINT 

    /* Flush the linux cache in order to have everything in the disk, including the cemetery. */
    if (*ppartno != -1) {
	po_flush_partition(*ppartno);
    }
    XDEBUG_APIEXIT_2(0u,"status=0x%x, s_mount_count=%d",status, s_mount_count);
    return status;
}
/*===========================================================================*/


XTVFSSTATUS XTVFS_SetPartitionLabel (char *PpartPath,char *label)
/*!<
  \Description: Set the label to given partition.
  \Parameters:
		\- PpartPath : in ,	Physical partition name e.g.  "A:", "B:",... .
		\- label :	   in , The label to set.
                            The size must comply to the 'XTVFS_MAX_DISK_LABEL_NAME' definition (defined in xtvfsapi.h).
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	int ppartno; 
	XDEBUG_DEFINE_FUNC(XTVFS_SetPartitionLabel); 
	XDEBUG_APIENTER_2(0u,"ppartPath=%s,label=%s",PpartPath,label); 

	if (NULL == pc_parseppart(&ppartno,PpartPath,-1)) {
		XERR_RAISE(status,XTVFS_ERROR); 
	}

	status = XtvfsWritePartitionLabel(ppartno,label);
	XERR_GO(XTVFS_SUCCEED == status);
	
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status; 
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_GetPartitionLabel(char *PpartPath,char *label)
/*!<
  \Description: Get the label to given partition.
  \Parameters:
		\- PpartPath : in ,  Physical partition name e.g.  "A:", "B:",... .
		\- label :	   out , The label of the given partition.
                             The size must comply to the 'XTVFS_MAX_DISK_LABEL_NAME' definition (defined in xtvfsapi.h).
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	int ppartno ;
	XDEBUG_DEFINE_FUNC(XTVFS_GetPartitionLabel);
	XDEBUG_APIENTER_1(0u,"ppartPath=%s",PpartPath); 

	if (NULL == pc_parseppart(&ppartno,PpartPath,-1)) {
		XERR_RAISE(status,XTVFS_ERROR); 
	}

	status = XtvfsReadPartitionLabel(ppartno,label);
	XERR_GO(XTVFS_SUCCEED == status);

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"label=%s,status=0x%x",label, status); 
	return status; 

}

/*===========================================================================*/
XTVFSSTATUS XTVFS_CreatePpartInfoBag(char *PpartPath,int *handle)
/*!<
  \Description: Allocate Parameter bag for setting partition parameters.
                previous values are deleted.
				Valid only before binding the partition.
  \Parameters:
		\- PpartPath : in ,  Physical partition name e.g.  "A:", "B:",... .
		\- handle :	   out ,  handle of partition parameters bag.
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR;
	int           idx ;
	unsigned long additional_const_data_size = 0;
	XDEBUG_DEFINE_FUNC(XTVFS_CreatePpartInfoBag);

	XDEBUG_APIENTER_2(0u,"PpartPath=%s,handle=%p",PpartPath,handle); 
	ARGSUSED_PVOID((PFVOID)PpartPath); 

	/*Allocate bag*/
	idx = 0 ; 
	OS_CLAIM_FSCRITICAL()
	while ( (idx < MAX_NUM_PHYS_PARTS) && (ppart_info[idx].is_allocated == OCCUPIED)) {
		++idx ; 
	}
	if (idx < MAX_NUM_PHYS_PARTS) {
		ppart_info[idx].is_allocated = OCCUPIED ; 
	}
	OS_RELEASE_FSCRITICAL()
	XERR_CHECK_RAISE(idx < MAX_NUM_PHYS_PARTS,status,XTVFS_ERROR);
	*handle = idx;
	/* End of Allocation of parameter bag */

	ppart_info[*handle].is_four_k_layout = FALSE ; 
	ppart_info[*handle].update_modification_time = TRUE ;
	ppart_info[*handle].default_extent_file_base = EXTENT_FILE_BASED_DISC ;
	ppart_info[*handle].is_invisible = FALSE ;
	ppart_info[*handle].partition_type = XTVFS_PARTITION_TYPE_STREAM_AND_DATA; 
	memset(&ppart_info[*handle].partition_label,0,sizeof(ppart_info[*handle].partition_label));
#ifndef XTVSER_CONFIG_QUOTA_SNT_EPG2009 /* MSCQ721562:  CLONE of 799150:skynz requirement to set the disk partition to 5 gb */
	additional_const_data_size = ADD_CONST_DATA_PAR_SIZE;
#endif
	ppart_info[*handle].additional_const_data_size = additional_const_data_size;

	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x,handle=%d",status, *handle);
	return status;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_DestroyPpartInfoBag(int handle)
/*!<
  \Description: Destroy partition bag info.
                Valid only in bound state.
				The user should destroy the bag right after setting parameters and calling
				to bind the partition.
  \Parameters:
		\- handle :	  in ,  handle of partition parameters bag.
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_DestroyPpartInfoBag); 

	XDEBUG_APIENTER_1(0u,"handle=%d", handle); 
	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle), status, XTVFS_ERROR); 
	memset(&ppart_info[handle],0,sizeof(PPART_INFO));
	ppart_info[handle].is_allocated = NO_VALUE ; 
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x", status); 
	return status;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoSectorSize(int handle,XUSHORT sector_size)
/*!<
  \Description: Set sector size to the partition bag represented by the given handle.
				This command is valid only before the partition is bound.
  \Parameters:
		\- handle :	     in ,  handle of partition parameters bag.
		\- sector_size : in ,  sector size to set.
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoSectorSize); 
	ARGSUSED_INT(handle);
	ARGSUSED_INT((int)sector_size); 
	XDEBUG_WARNING_0(0u,"DEPRECATED"); 
	return XTVFS_SUCCEED; 
}

XTVFSSTATUS XTVFS_SetPpartInfoFourKPartitionLayout(int handle)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoFourKPartitionLayout);
	XDEBUG_APIENTER_1(0u, "handle=%d",handle); 

	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle),status,XTVFS_ERROR); 

	ppart_info[handle].is_four_k_layout = TRUE ; 

	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u, "status=0x%x",status); 
	return status;
}

XTVFSSTATUS XTVFS_SetPpartInfoPartitionType(int handle,XPARTITON_TYPE partition_type)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoPartitionType);
	XDEBUG_APIENTER_2(0u, "handle=%d,partition_type=%d",handle,partition_type); 

	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle),status,XTVFS_ERROR); 

	switch (partition_type) {
		case E_XPARTITION_TYPE_DATA_ONLY:
			ppart_info[handle].partition_type = XTVFS_PARTITION_TYPE_DATA_ONLY; 
				/* When partition is data only, additional data size should be 0
			   Since there is no component responsible for monitoring this, 
			   it is done here, but in the future this should be controlled
			   by a higher level component */
			XTVFS_SetPpartInfoAdditionalConstSize(handle, 0);
			break;
		case E_XPARTITION_TYPE_STREAM_AND_DATA:
			ppart_info[handle].partition_type = XTVFS_PARTITION_TYPE_STREAM_AND_DATA; 
			break ; 
		default:
			XERR_RAISE(status,XTVFS_ERROR); 
	}

	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u, "status=0x%x",status); 
	return status;
}

XTVFSSTATUS XTVFS_SetPpartInfoPartitionLabel(int handle,char* partition_label)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoPartitionLabel);
	XDEBUG_APIENTER_2(0u, "handle=%d,partition_label=%s",handle,partition_label); 

	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle),status,XTVFS_ERROR); 

	strncpy(ppart_info[handle].partition_label, partition_label, XTVFS_MAX_DISK_LABEL_NAME);
	
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u, "status=0x%x",status); 
	return status;
}

XTVFSSTATUS XTVFS_BindInfoSetManageVolumeAsDisc(int handle)
{
	return BindInfoSetManageVolume(handle, EXTENT_FILE_BASED_DISC);
}

XTVFSSTATUS XTVFS_BindInfoSetManageVolumeAsPartition(int handle)
{
	return BindInfoSetManageVolume(handle, EXTENT_FILE_BASED_PARTITION);
}

XTVFSSTATUS XTVFS_BindInfoSetManageVolumeAsPartitionClusterBased(int handle)
{
	return BindInfoSetManageVolume(handle, EXTENT_FILE_BASED_CLUSTER);
}

XTVFSSTATUS BindInfoSetManageVolume(int handle, EXTENT_FILE_BASE base)
{
	XTVFSSTATUS stat = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_BindInfoSetManageVolume);

	XDEBUG_LOW_REPORT_1(0u, "Enter: handle=%d",handle); 

	/* Check that the handle is valid */
	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle),stat,XTVFS_ERROR); 

	/* Set data*/
	ppart_info[handle].default_extent_file_base = base;
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_2(0u, "Exit: stat=0x%x, base = %d",stat, base); 
	return stat;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoTotalSectors(int handle,XI64 *xtotal_sectors)
/*!<
  \Description: Set sector size to the partition bag represented by the given handle.
				This command is valid only before the partition is bound.
  \Parameters:
		\- handle :	       in ,  handle of partition parameters bag.
		\- xtotal_sectors : in ,  total number of sectors in partition.
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoTotalSectors); 
	ARGSUSED_INT(handle);
	ARGSUSED_PVOID((PFVOID)xtotal_sectors); 
	XDEBUG_WARNING_0(0u, "DEPRECATED"); 
	return XTVFS_SUCCEED;
}


/*===============================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoDontUpdateModificationTime(int handle)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoDontUpdateModificationTime); 
	XDEBUG_APIENTER_1(0u,"handle=%d",handle);

	/* Check that the handle is valid */
	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle), status, XTVFS_ERROR); 

	/*Set data*/
	ppart_info[handle].update_modification_time = FALSE ; 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status;
}

/*===============================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoAdditionalConstSize(int handle,unsigned long additional_const_size)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoPartitionType); 
	XDEBUG_APIENTER_2(0u,"handle=%d, additional_const_size=%lu",handle, additional_const_size);

	/* Check that the handle is valid */
	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle), status, XTVFS_ERROR); 

	/*Set data*/
	ppart_info[handle].additional_const_data_size = additional_const_size ; 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status;

}

/*===============================================================*/
XTVFSSTATUS XTVFS_SetPpartInfoInvisible(int handle, int isInvisible)
{
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_SetPpartInfoInvisible);
	XDEBUG_APIENTER_2(0u, "handle=%d, isInvisible = %d",handle, isInvisible); 

	/* Check that the handle is valid */
	XERR_CHECK_RAISE(TRUE == isPpartBagHandleValid(handle), status, XTVFS_ERROR); 

	/*Set data*/
	ppart_info[handle].is_invisible = isInvisible ; 

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	return status;

}

/*===========================================================================*/
int XTVFS_GetPpartInfoInvisible(int handle)
/*!<
	\Description: Return the isInvisible parameter from the parameter bag.
	\Parameters:
		\- handle		: in ,	a handle into the relevant parameter bag.
	\Returns:  isInvisible parameter.
\*---------------------------------------------------------------------------*/
{
	return ppart_info[handle].is_invisible; 
}


/*===========================================================================*/
unsigned long XtvfsGetAdditionalConstDataSize(int handle)
/*!<
	\Description: Return the additional const data size parameter from the parameter bag.
	\Parameters:
		\- handle       : in ,  a handle into the relevant parameter bag.
	\Returns:  additional const data size parameter.
\*---------------------------------------------------------------------------*/
{
	return ppart_info[handle].additional_const_data_size; 
}

/*===========================================================================*/
int XtvfsGetUpdateModificationTime(int handle)
/*!<
  \Description: Return the update modification time parameter from the parameter bag.
  \Parameters:
		\- handle        : in ,  a handle into the relevant parameter bag.
  \Returns:  update modification time parameter.
\*---------------------------------------------------------------------------*/
{
    return ppart_info[handle].update_modification_time;
}

/*===========================================================================*/
int XtvfsGetIsFourKPartitionLayout(int handle)
/*!<
\Description: Return the 4k partition layout parameter from the parameter bag.
	\Parameters:
	\- handle        : in ,  a handle into the relevant parameter bag.
	\Returns:  4k partition layout parameter.
\*---------------------------------------------------------------------------*/
{
	return ppart_info[handle].is_four_k_layout ; 
}
/*===========================================================================*/
static int XtvfsGetDefaultExtentBase(int handle)
/*!<
	\Description: Return the volume is partition parameter from the parameter bag.
	\Parameters:
		\- handle					: in ,  a handle into the relevant parameter bag.
	\Returns: volume is partition parameter.
\*---------------------------------------------------------------------------*/
{
	return ppart_info[handle].default_extent_file_base;
}
/*===========================================================================*/
XTVFS_PARTITION_FORMAT_TYPE XtvfsGetPartitionType(int handle)
/*!<
	\Description: Return the partition type parameter from the parameter bag.
	\Parameters:
		\- handle			: in ,  a handle into the relevant parameter bag.
	\Returns: partition type parameter.
\*---------------------------------------------------------------------------*/
{
	return ppart_info[handle].partition_type;
}
/*===========================================================================*/
char* XtvfsGetPpartInfoPartitionLabel(int handle)
/*!<
	\Description: Return the partition label parameter from the parameter bag.
	\Parameters:
		\- handle			: in ,	a handle into the relevant parameter bag.
	\Returns: partition type parameter.
\*---------------------------------------------------------------------------*/
{
	return ppart_info[handle].partition_label;
}
/*===========================================================================*/

static XTVFSSTATUS FindUnboundPpartno(int* ppartno, int isInternal) 
/*!<
  \Description: seeks an unbound ppartno in the mapping of ppart to drive letters.
  For internal return INTERNAL_DISKNO after verifying its free.
  \Parameters:
		\- ppartno : in ,  the physical partition number. 
		\- isInternal : in ,  true if this is an internal disk. 

  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/
{
	int i = 0 ; 
	XDEBUG_DEFINE_FUNC(FindUnboundPpartno)

	OS_CLAIM_FSCRITICAL() ;
	if (isInternal){
		if (ppart_to_drive_letter[INTERNAL_DISKNO] != NO_VALUE){
			XDEBUG_ERROR_1(0u," ppartno %d alerady bounded for non internal disk.",INTERNAL_DISKNO);
			return XTVFS_ERROR ; 
		}
		*ppartno = INTERNAL_DISKNO;
		return XTVFS_SUCCEED ; 
	}
	while (((i<MAX_NUM_PHYS_PARTS) && (ppart_to_drive_letter[i] != NO_VALUE)) 
#ifdef XTVSER_FEATURE_HDD_EXTENDER
			/* In eHDD project we don't want to give the INTERNAL_DISKNO for external disk */
			|| (i == INTERNAL_DISKNO) 
#endif			
			){
		++i ; 
	}

	OS_RELEASE_FSCRITICAL() ; 

	if (i < MAX_NUM_PHYS_PARTS) {
		*ppartno = i ; 
		return XTVFS_SUCCEED ; 
	} else {
		return XTVFS_ERROR ; 
	}
}

int IsUsedPpartno(int ppartno)
{
	return (ppart_to_drive_letter[ppartno] != NO_VALUE);
}

/*===========================================================================*/
static int DriveLetterNotInUse(char * drive_letter)
/*!<
  \Description: validates that the drive letter is not already in use  
  \Parameters:
		\- drive_letter      : in ,  the drive letter used .
\*---------------------------------------------------------------------------*/
{
	return 	(FindLetterInPpartMap(*drive_letter) == MAX_NUM_PHYS_PARTS)	;
}



/*===========================================================================*/
static void UnbindDriveLetterFromPpartno(int ppartno) 
/*!<
  \Description: deletes the relevant entry from the ppart to drive letter mapping
				Assumes ppartno is in the legal range. 
  \Parameters:
		\- ppartno       : in ,  partition number.
\*---------------------------------------------------------------------------*/
{
	OS_CLAIM_FSCRITICAL() ; 
	ppart_to_drive_letter[ppartno]	= NO_VALUE ; 
	ppart_to_device_name[ppartno][0] ='\0';
	OS_RELEASE_FSCRITICAL(); 
	XDBG_Printf("UnbindDriveLetterFromPpartno: ppartno=%d, device_name=%s\n",ppartno,ppart_to_device_name[ppartno]);
}


/*===========================================================================*/
static XTVFSSTATUS CheckDriveLetterFormat(char *drive_letter) 
/*!<
  \Description: validates the format of the drive letter given. 
  \Parameters:
		\- drive_letter  : in ,  the drive_letter string
  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/

{
	int int_drive_letter ; 

	if ( (drive_letter == NULL) || (*(drive_letter+1) != ':')) 
	{
		return XTVFS_E_ARGUMENT;
	}

	int_drive_letter = (int) (pc_byte2upper(*drive_letter) - 'A');

	if  ((int_drive_letter <0) || (int_drive_letter > 26)) 
	{
		return XTVFS_E_ARGUMENT;
	}


	return XTVFS_SUCCEED ; 
}

/*===========================================================================*/
static void BindDriveLetterToPpartno(int ppartno,char *drive_letter, char *device_name) 
/*!<
  \Description: finds a physical part number for the drive letter.  
				assumes ppartno is within bounds
  \Parameters:
  		\- ppartno	     : in ,  the physical part number
		\- drive_letter  : in ,  the drive_letter string

  \Returns: XTVFS_SUCCEED for success or any other error value for error.
\*---------------------------------------------------------------------------*/

{
	ppart_to_drive_letter[ppartno] = (int) (pc_byte2upper(*drive_letter) - 'A'); 
	strcpy(ppart_to_device_name[ppartno],device_name);
	XDBG_Printf("BindDriveLetterToPpartno: ppartno=%d, DriveLetter=%s, device_name=%s\n",ppartno,drive_letter,ppart_to_device_name[ppartno]);
}



/******************************************************************************
        pc_parseppart -  Get a physical partition number from a path specifier
 
Description
        Take a path specifier in path and extract the physical partition number from it.
        If the second character in path is ':' then the first char is assumed
        to be a physical partition specifier and 'A' is subtracted from it to give the
        physical partition number. If the physical partition number is valid, ppartno is updated and
        a pointer to the text just beyond ':' is returned. Otherwise null
        is returned.
        If the second character in path is not ':' then the default physical partition number
        is put in ppartno and path is returned.
 
Returns
        Returns NULL on a bad physical partition number, otherwise a pointer to the first
        character in the rest of the path specifier.
***************************************************************************/

char *pc_parseppart(int *ppartno, char  *path, int context)                              /* __fn__*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	char *p = path;
	int idx = -1; 
	XDEBUG_DEFINE_FUNC(pc_parseppart); 
	/*  Checks if path starts with a letter and than ':'.
	    If so,tries to get the drive physical part number. 
		Otherwise, returns the default physical drive number (if assigned)
	*/
	if (CheckDriveLetterFormat(path) != XTVFS_SUCCEED) {
		XERR_CHECK_RAISE(pc_getdflt_ppartno(context,&idx),status, XTVFS_ERROR); 
	} else {
		idx = FindLetterInPpartMap(*p);
		XERR_CHECK_RAISE(idx < MAX_NUM_PHYS_PARTS,status, XTVFS_ERROR); 

		/* If there is a free ppartno, set return value to full path 
		without the drive letter*/
		p += 2;
	}

	*ppartno = idx ; 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if(status != XTVFS_SUCCEED)
	{
		XDEBUG_WARNING_3(0u,"ppartno=%p, path=%s, context=%d", ppartno, path, context); 
		p = NULL;
	}	
	return p; 
}

/*===========================================================================*/
int FindLetterInPpartMap(char p) 
/*!<
  \Description: searches for the drive letter in the mapping
  \Parameters:
  		\- p			 : in ,  the drive letter

  \Returns: the idx found in the array, of MAX_NUM_PHYSICAL_PARTS if not found
\*---------------------------------------------------------------------------*/

{
		int int_drive_letter;
		int idx = 0 ; 

		int_drive_letter = (int) (pc_byte2upper(p) - 'A');

		/* searching for a the letter(minus 'A') in the array*/
		while ((idx < MAX_NUM_PHYS_PARTS) && 
			   (ppart_to_drive_letter[idx] != int_drive_letter))  ++idx ;

		return idx ; 
}

/*===========================================================================*/
void UnBindPpartByNo(int ppartno) 
/*!<
  \Description: unbinds a partition by number 
  \Parameters:
  		\- ppartno		 : in ,  the physical partition number
  \Returns: 
\*---------------------------------------------------------------------------*/
{

	char PpartPath[] = "A:" ; 
	PpartPath[0] += (char) ppart_to_drive_letter[ppartno] ; 
	XTVFS_UnBind(PpartPath) ; 
}



/*===========================================================================*/
XTVFSSTATUS XTVFS_CheckPpartInit(int ppartno)
{
	XDEBUG_DEFINE_FUNC(XTVFS_CheckPpartInit) /* automatically added */ 
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	int			state;
        unsigned char attrib;

    /* 
          Check the physical partition and determine its state (Good, Bad etc ) 

          if(state != VERY_BAD) then the root drobj is cached in phpart (done 
          in RootDirCpyInit -> RootDirCpySetRootSize)	
        */
	state = PpartState(ppartno);

	/* According to the physical partition state : */
	switch (state) {
	case GOOD:
	        if(!XTVFS_GetFastMount())
                {
                    /* The physical partition is OK. Scan the physical partition (and fix error if there are any) */
                    XDBG_Printf(" \n Physical partition( = %d) state is good: Scanning...",ppartno);
                    XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Partition_Scan started");
                    ret = XtvfsScanPartition(ppartno, XTVFS_FIX);
                    if(XTVFS_SUCCEED == ret) {
                        XDBG_Printf("\n XTVFS ppartno = %d, Scan: OK\n",ppartno);
                        XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Partition_Scan finished , ppartno = %d",ppartno);
                        break;
                    }
                    XDBG_Printf("\n SZ@NDS XTVFS_CheckPpartInit( = %d) Scan failed\n",ppartno);
                    XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Partition_Scan failed , ppartno = %d ret=0x%x!!!!!",ret,ppartno);
                } 
		break;

	case BAD:
		/* The ppart is not OK. Try to scan the ppart. If it will succeeded, assume
		   that the ppart is OK */  
		XDBG_Printf(" \n Bad physical partition( = %d) state: Scanning...",ppartno);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Bad disk state: Partition_Scan(=%d) started",ppartno);
		ret = XtvfsScanPartition(ppartno, XTVFS_FIX);
		if(XTVFS_SUCCEED == ret) {
			XDBG_Printf("\n XTVFS ppartno = %d, Scan: OK\n",ppartno);
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_TRACE , " Partition_Scan(=%d) finished OK",ppartno);
                        /*on fast mount we use the FILE_CEMETERY_NAME absense to indicate the clearness, so we remove it after the check */
			ret = pc_deltree(FILE_CEMETERY_NAME, -1);
			if(ret != XTVFS_SUCCEED)
			{
			    pc_get_attributes(FILE_CEMETERY_NAME, &attrib, -1);
			    pc_set_attributes(FILE_CEMETERY_NAME, (XUCHAR)(attrib & (~AHIDDEN)), -1);
			    ret = pc_deltree(FILE_CEMETERY_NAME, -1);
			}
			break;
		}
		XDBG_Printf("\n SZ@NDS XTVFS_CheckPpartInit , partno = %d, Scan failed\n",ppartno);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Partition_Scan failed ppartno = %d,ret=0x%x!!!!!",ret,ppartno);

		break;

	case VERY_BAD:
		/* The physical partition is not functioning. Currently Just exit with error.
		   In the past we tried to close access to the ppart, open again and format the physical partition.
		   It seems a radical step to do, maybe need to think on middle steps before format	*/
		XDEBUG_ERROR_1(0u," SZ@NDS Very Bad physical partition( =%d) state: Formating recommended !!!!!",ppartno);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Partition_Scan(=%d) very_bad_disk_no_scan!!!!!",ppartno);
        XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " Very_bad_state Formatting recommended !!!!!");
		ret = XTVFS_E_PARTITION;
		break;
	default:
		/* for example "PROGRAM_ERROR" */
		ret = XTVFS_ERROR;
		break;
	}
	return ret;
}
/*===========================================================================*/
static PPART_STATE PpartState(int ppartno)
/*!<
  \Description: Check the physical partition state in several steps :
    1. Check the status of mounting the physical partition (failure => physical partition state is VERY_BAD).
	2. Get pointer to the logical data partition data structure of this physical partition
	   (failure => physical partition state is PROGRAM_ERROR).
	3. Read FAT entry for cluster number 1 (failure => physical partition state is VERY_BAD).
	   This word is reserved, and have 2 indications about the logical partition state (logical partition clean and logical partition 
	   errors encountered indication - see FAT32).
	4. Check logical partition clean bit and logical partition errors encounters (failure => physical partition state is BAD, 
	   success => logical partition state is GOOD).
  \Parameters: 
     \- ppartno : in , physical partition number
  \Returns: ppart state.
\*---------------------------------------------------------------------------*/
{
	PPART_STATE		ret;
	XTVFSSTATUS             status;
	DROBJ                   *pobj;
	LPARTITION*		plpart;
	CLUSTERTYPE		value1;

	/* Mount the ppart, and check the returned status (if the ppart is already mounted, nothing will
	   be done) */
        XDEBUG_DEFINE_FUNC(PpartState);

	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	if(pc_ppart_init(ppartno)){
		/* Failed to mount physical partition, mark physical partition state as VERY_BAD */
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " PpartState_failed_mounting_ppart failed ppart_VERY_BAD, ppartno = %d!!!!!",ppartno);
		ret = VERY_BAD;
	}
	else {
		/* Try to convert a ppart number to a pointer to the LPARTITION data structure */
		plpart = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE);
		if(!plpart){
			/* The conversion failed, mark physical partition state as PROGRAM_ERROR */
			XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " PpartState_failed_mounting_ppart failed PROGRAM_ERROR, ppartno = %d!!!!!",ppartno);
			ret = PROGRAM_ERROR;
		}
		else {
			/* The conversion succeeded. Try to get the value store in the FAT for cluster number 1 (FAT[1]) */
			if(!pc_faxx(plpart, 1, &value1)){
				/* Failed to read from FAT. Mark disk state as VERY_BAD */
				XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_PPART, E_XDAT_LOG_LEVEL_ERR , " PpartState_read_FAT_first_cluster failed ppart_VERY_BAD, ppartno = %d!!!!!",ppartno);
				ret = VERY_BAD;
			}
			else {
			/*on fast mount we use the FILE_CEMETERY_NAME absense to indicate the clearness, is file exist we make fs check */
			    status = pc_fndnode (FILE_CEMETERY_NAME,  &pobj, -1);
                            if(status == XTVFS_SUCCEED)
                            {
			        pc_freeobj(pobj);
                            }
			    ret = (  XTVFS_SUCCEED == status) ? BAD : GOOD;
			}
		}
	}
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	return ret;
}


/*===========================================================================*/
XTVFSSTATUS XTVFS_InitOnly(void)
/*!<
  \Description: Performs an initialization of the XTV File System
  \Parameters:  None
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	int			i; 
	XSTATUS ret = X_ERROR ; 
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_InitOnly); 
	XDEBUG_APIENTER_0(0u,""); 
	ARGSUSED_INT((int)ret); 
	/* If XTVFS is already initialized, exit */
	if(s_bInitialized) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " Finished, already initialized");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_FAIL,s_bInitialized);
	} else {

	xtvfs_init_activate_xdebug(); 

	/* Initialize physical part to drive letter mapping */
	for (i = 0 ; i < MAX_NUM_PHYS_PARTS; ++i)
	{
		ppart_to_drive_letter[i] = NO_VALUE ; 
		ppart_info[i].is_allocated = NO_VALUE ; 
	}

	/* Call cause XDAT_LOG_SetTestResult first to allow  XDAT to initialize itself, before call to LOG_Store....*/
	/* use customized number for debugging, it should not be in the XDAT report */
	XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_PASS,5588);
	XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " Started");

	/* Init XTVFS */
	status = Init();
	if (XTVFS_SUCCEED != status) {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_ERR , " Failed. ret = 0x%x",status);
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_FAIL,status);
			XERR_GO(XTVFS_SUCCEED == status); 
	}
	else {
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT, E_XDAT_LOG_LEVEL_TRACE , " Succeeded");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT, XDAT_STATUS_PASS,0);
	}
		ret = XtvfsDrivers_RegisterPrimaryDriver(); 
		ASSERT_OR_XERR_GO_NO_DISK(X_OK == ret); 
	}

	/* Set Initialization Returned error and exit */
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	set_errno(status);
	return status;
	
}
static XTVFSSTATUS RecoverSingleFileThatHasIncorrectMetaData(char * cur_filename, CLUSTERTYPE lastExtentCluster)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	xtvfsFile handle ; 
	CLUSTERTYPE next_cluster ; 
	CLUSTERTYPE last_cluster ; 
	XI64 cur_file_size ; 
	XI64 loop_file_size ; 
	DROBJ * cur_drobj ; 
	LPARTITION *cur_plpart ; 
	int isFatSizeLessThanFileSizeorEXT; 
	XDEBUG_DEFINE_FUNC(RecoverSingleFileThatHasIncorrectMetaData); 
	status = pc_fndnode(cur_filename,&cur_drobj,ILLEGAL_CONTEXT); 
	XERR_GO(XTVFS_SUCCEED == status); 

	/* get file size */
	XI64Set(&cur_file_size,&cur_drobj->finode->fsize); 
	cur_plpart = cur_drobj->plpart ; 

	/* traverse the FAT chain of the file until we get to round up file size, or maximum fat size.  
	When we leave this loop there are two options :
	1. We have reached the end of the FAT chain. next_cluster is equal zero and
		loop_file_size is = number of clusters in the chain * size of cluster in bytes.
		last_cluster points to the last cluster of the chain. 
		isFatSizeLessThanFileSizeorEXT = TRUE
	2. We have reached past the file size as in the directory entry or extent table. 
		file size is smaller or equal to the FAT chain. last_cluster == next cluster = 
		the last cluster that corresponds with the minimum size from the direntry or extent table. 
		isFatSizeLessThanFileSizeorEXT = FALSE
	*/
	XI64Set(&loop_file_size,&cur_drobj->plpart->xbytespcluster); 
	/* get first cluster from the directory entry */
	last_cluster = pc_finode_cluster(cur_drobj->plpart,cur_drobj->finode); 
	isFatSizeLessThanFileSizeorEXT = FALSE ; 
	next_cluster = last_cluster;
	while (!XI64GE(&loop_file_size,&cur_file_size) && (last_cluster != lastExtentCluster)) {
		next_cluster = pc_clnext(cur_drobj->plpart,last_cluster); 
		if (0 == next_cluster) {
			XDEBUG_WARNING_2(0U," FAT chain is shorter than fsize = %s and size from extent"
				"file name = %s", XI64ToChar(&cur_file_size), cur_filename);
			isFatSizeLessThanFileSizeorEXT = TRUE ; 
			break ; 
		}
		last_cluster = next_cluster ; 
		XI64Add(&loop_file_size,&loop_file_size, &cur_drobj->plpart->xbytespcluster);  
	}

	if (isFatSizeLessThanFileSizeorEXT || !XI64GE(&loop_file_size,&cur_file_size)) {
		if(last_cluster == lastExtentCluster){
			XDEBUG_WARNING_1(0U,"last_cluster == lastExtentCluster=%lu", last_cluster);
			}
		XDEBUG_WARNING_2(0U,"File %s: fsize = %s is bigger Than size In FAT or extent, ",
						cur_filename, XI64ToChar(&cur_drobj->finode->fsize));
		XDEBUG_WARNING_1(0U,"min size In FAT or extent = %s. truncating fsize",
						XI64ToChar(&loop_file_size));
		
		XI64Set(&cur_drobj->finode->fsize,&loop_file_size); 
		pc_update_inode(cur_drobj,FALSE,FALSE); 
	}
		next_cluster = pc_clnext(cur_drobj->plpart,last_cluster);
		/* First terminate chain - if power cut happens after terminate chain finishes, the rest of the chain will be lost
			chain upon next boot. 
			if we free the leftover chain first, we will have a chain with no end in case of power
			cut after finishing ForegroundFreeChain.*/
	if(	next_cluster){
		XDEBUG_WARNING_2(0U,"File Size is less Than size In FAT, file = %s," 
				"cluster = %lu. Truncating FAT", cur_filename, last_cluster);
		
		pc_pfaxxterm(cur_drobj->plpart,last_cluster); 
		ForegroundFreeChain(cur_drobj->plpart, next_cluster, 0); /* part of chain could be freed as lost clusters */
	}

	/* free the DROBJ object as it is no longer needed*/
	pc_freeobj(cur_drobj); 

	if ((STREAM_PARTITION == cur_plpart->partition_type) && (last_cluster != lastExtentCluster)) {
		XDEBUG_WARNING_2(0U,"File Size in Extent table is bigger Than size In FAT," 
							"file = %s, cluster = %lu. Fixing Extent file",	
							cur_filename, last_cluster
						);
		status = XTVFS_OpenExWithoutLock(cur_filename, XFS_MODE_VFS |
						XFS_MODE_RDWR | XFS_MODE_APPEND, NULL, &handle, -1, 1); 
		XERR_GO(XTVFS_SUCCEED == status); 

		status = ExtentSetLastCluster(pc_fd2file(handle,0)->ext_file_mem_handle, last_cluster);
		XERR_GO(XTVFS_SUCCEED == status); 
		
		status = XTVFS_Close(handle); 
		XERR_GO(XTVFS_SUCCEED == status); 
	}

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	return status ; 
}



/*===========================================================================*/
static XTVFSSTATUS RecoverFilesThatHaveIncorrectMetaData(char * PpartPath)
/*!<
	\Description: A list of files, that the chain in the fat was more than one 
				  cluster bigger than the actual file size is saved during the InitPpart process
				  In this function we read the list, and fix the size both in the FAT and in the
				  Extent file.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	unsigned int number_of_files_to_recover; 
	unsigned int idx ; 
	char * cur_filename ; 
	unsigned long last_ext_cluster;
	XDEBUG_DEFINE_FUNC(RecoverFilesThatHaveIncorrectMetaData); 
	
	number_of_files_to_recover = CHKDSK_GetMaxNumberOfFilesToRecover(); 
	for (idx =0 ; idx < number_of_files_to_recover; ++idx) 
	{
		cur_filename = CHKDSK_GetFilenameToRecoverByIndex(idx, &last_ext_cluster); 
		if ( (NULL != cur_filename) && (0 == strncmp(PpartPath, cur_filename,2))) {
			XDEBUG_LOW_REPORT_1(0u,"recovering file with incorrect metadata %s",cur_filename); 
			RecoverSingleFileThatHasIncorrectMetaData(cur_filename, last_ext_cluster); 
			CHKDSK_SetRecoveredFileByIndex(idx); 
		}
	}
	status = XTVFS_SUCCEED; 
	return status ; 
}

/*===========================================================================*/
static void xtvfs_init_activate_xdebug(void)
/*!<
  \Description: Initialize the xdebug mechanism, and registers XTVFS. Also 
				starts the task if needed. 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(xtvfs_init_activate_xdebug) /* automatically added */ 
#if !defined(__KERNEL__) && !defined(XTVFS_DONT_REGISTER_XDEBUG) 
	XTVServicesMWDebugInit(); 
	/* if XDEBUG_CONFIG_DIRECT_PRINTF defined, then XDEBUG_REGISTER is defined as 0 */
	#ifndef XDEBUG_CONFIG_DIRECT_PRINTF
		#ifdef XTVFS_UNIT 
			XDEBUG_REGISTER(XFS, XTRUE, EXTRA_DEBUG | XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD) | XDEBUG_BIT_ID(XDEBUG_LEVEL_API) | XDEBUG_BIT_ID(XDEBUG_LEVEL_MSG) | XDEBUG_BIT_ID(XDEBUG_LEVEL_EAPI), xtvfs_ver_version_str ,(XDEBUG_UNIT_TEST) XDEBUG_UNIT_TEST_NONE);
		#else
			#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
				XDEBUG_REGISTER(XFS, XFALSE, XDEBUG_BIT_ID(XDEBUG_LEVEL_API) | 
						XDEBUG_BIT_ID(XDEBUG_LEVEL_EAPI) | IMPORTANT_DEBUG | 
						XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD) | XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT), 
					xtvfs_ver_version_str ,(XDEBUG_UNIT_TEST) XDEBUG_UNIT_TEST_NONE);   
			 #else
			 	XDEBUG_REGISTER(XFS, XTRUE, XDEBUG_BIT_ID(XDEBUG_LEVEL_API) | 
						XDEBUG_BIT_ID(XDEBUG_LEVEL_EAPI) | IMPORTANT_DEBUG | 
						XDEBUG_BIT_ID(XDEBUG_LEVEL_ALL_OLD) | XDEBUG_BIT_ID(XDEBUG_LEVEL_LOW_REPORT), 
					xtvfs_ver_version_str ,(XDEBUG_UNIT_TEST) XDEBUG_UNIT_TEST_NONE);
			 #endif
		#endif
	#endif
#endif
}

/** @brief validates that the given handle is a previously allocated valid ppart bag handle
	@param[in] handle Parameter bag handle
	@return TRUE if and only if the handle is a valid parameter bag handle.
*/
int isPpartBagHandleValid(int handle) 
{
	/**
	The objective of the code below is to verify that the given handle is an index into the ppart bags
	array, and that the ppart bag was actually allocated
	*/
	return ((handle < MAX_NUM_PARAM_BAG) && (handle >= 0) && (OCCUPIED == ppart_info[handle].is_allocated))  ; 
}

/*===========================================================================*/
int XtvfsGetMountCount(void)
/*!<
	\Description: Return the mount count.
	\Parameters:
	\Returns:  mount count. Zero if no drives are mounted.
\*---------------------------------------------------------------------------*/
{
	return s_mount_count; 
}

int IsXtvfsWorking(int ppartno)
{
	return s_XtvfsState[ppartno] == XTVFS_STATE_WORKING;
}







