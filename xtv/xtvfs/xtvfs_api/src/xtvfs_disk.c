/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: XTVFS API implementation.

  	Project:		XTV
	Module:			XTVFS
    File:       xtvfs_disk.c
    Author:     ALamdan, Semion Zak, Ofer Ben-Eliyahu

  Description:  XTVFS Disk API.

  ===========================================================================
  VSS file:    $Workfile: xtvfs_disk.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 4/14/04 16:45 $    $Modtime: 4/14/04 15:18 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "freespace.h"
#include "inout.h"
#include "xtvfspower.h"
#include "xtvfsutil.h"
#include "xtvfs.h"
#include "xtvhdwrap.h"
#include "msd_high.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_disk.c",XFS) 
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/
extern const int  g_StreamAllocationUnit; /* Stream cluster size (in sectors) */

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int s_LowDiskIsOpened = 0;		/* temporary, fast patch for legacy box */ 
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XTVFSSTATUS XTVFS_ClaimDiskAccessEx(int diskno);
XTVFSSTATUS XTVFS_ReleaseDiskAccessEx(int diskno);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XTVFSSTATUS XTVFS_GetDeviceSize(char *drive_letter, XSECTOR *p_num_sectors)
{
	int ppartno ; 
	char * pc_parseppart_retVal = NULL; 
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_GetDeviceSize);

	XDEBUG_APIENTER_2(0u,"drive_letter=%s, p_num_sectors=%p", drive_letter, p_num_sectors); 

	pc_parseppart_retVal = pc_parseppart(&ppartno, drive_letter, ILLEGAL_CONTEXT) ; 
	XERR_CHECK_RAISE(NULL != pc_parseppart_retVal,status, XTVFS_ERROR) ;

	*p_num_sectors = (XtvfsGetDiskInfo(ppartno))->TotalLba;

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT

	XDEBUG_APIEXIT_2(0u, "status=0x%x, *p_num_sectors=" XSECTOR_FORMAT_STRING, status, *p_num_sectors);
	return status ;
}

/*===========================================================================*/
/* Free all physical partitions reside in the given disk */
int pc_dskfree(int diskno)
{
   int ppartno = 0;
   XDEBUG_DEFINE_FUNC(pc_dskfree);

	/* If XTVFS is not initialized, exit with error */
   CHECK_XTVFS_INIT("pc_dskfree")
   /*Check the disk is initialized*/
   CHECK_DISK_INIT("pc_dskfree",diskno)


   for(ppartno = 0; ppartno < MAX_NUM_PHYS_PARTS ; ppartno++){
	   /*Free the pparts that reside on the given disk only*/
	   if((IS_OPEN_PPART(ppartno)) &&(PPARTNO_TO_DISKNO(ppartno) == diskno)){
           OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
		   if(!pc_ppartfree(ppartno,TRUE)){
			   XDEBUG_ERROR_2(0u,"XTVFS::pc_dskfree: pc_ppartfree(%d) failed, diskno = %d !!!!!", ppartno,diskno);
			   OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
               return FALSE;
		   }
		   OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	   }
   }
    XDEBUG_LOW_REPORT_1(0u," Ended successfully, diskno = %d ",diskno);
	return (TRUE);
}

/*===========================================================================*/
/* XHOpen is not used to get information about the disk since the info is got when the disk is attached.
   The drivers inform about disk existence and its info in attach process and registration layer
   keeps it. XHOpen is used to tell the driver that the disk is actually
   going to be used*/
XTVFSSTATUS XHOpen(int diskno)
{
	XDEBUG_DEFINE_FUNC(XHOpen) /* automatically added */ 
	XSTATUS				xstat ; 
	XTVFSSTATUS        ret;
    XHddLow_DRIVE_INFO disk_info;

	/* Is the disk already opened ? */
    if(IS_OPEN_DISK(diskno)){
		XDEBUG_ERROR_0(0u,"OB@NDS : XHOpen do nothing, because was opened previously !!!!!");
		return XTVFS_SUCCEED;
	}
#ifndef MODERN_PLATFORM
	/* Here we assume that the internal disk is bound to 0 */
	if( (s_LowDiskIsOpened) && (diskno == 0) ){
		XDEBUG_ERROR_0(0u,"SZ@NDS : XHOpen do nothing, because was opened previously and MODERN_PLATFORM is NOT defined !!!!!");
		return XTVFS_SUCCEED;
		}
#endif 

	XDBG_Printf ("OB@NDS : XHOpen run\n");
   /* fill the struct with zeros */
    memset(&disk_info, 0, sizeof(XHddLow_DRIVE_INFO));

    /* set structure size as we know it, the driver will set it to the size
       it recognize - this way it can be compatible between versions */
    disk_info.StructureSize = sizeof(XHddLow_DRIVE_INFO);
	xstat = MSD_HIGH_Open(pc_getpprt(diskno,FALSE)->msd_dev_id,&disk_info); 
	ret = (X_OK == xstat)? XTVFS_SUCCEED : XTVFS_ERROR ; 
	if(XTVFS_SUCCEED != ret){
		XDEBUG_ERROR_2(0u,"OB@NDS : XHOpen : XHddLowOpen failed, diskno = %d, ret = %d !!!!!",diskno,ret);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_ERR , " XHddLowOpen failed ret= 0x%x diskno= %d !!!!!",ret,diskno);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_ERR , " !!!!! replace disk or check connections !!!!!");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT_DISK, XDAT_STATUS_FAIL,ret);
		XDAT_LOG_SetTestText (E_XDAT_TEST_XTVFS_INIT_DISK, "XHddLowOpen failed, replace disk or check connections!!");
		/*XtvfsSetState (XTVFS_STATE_INIT_FATAL);*/
		set_errno(ret);
		return ret;
	}
	else {
		XDBG_Printf ("OB@NDS : XHOpen : XHddLowOpen succeded, diskno = %d, ret = %d \n",diskno,ret);
		XTVFS_Report_XDAT(E_XDAT_TEST_XTVFS_INIT_DISK, E_XDAT_LOG_LEVEL_TRACE , " XHddLowOpen succeeded");
		XDAT_LOG_SetTestResult (E_XDAT_TEST_XTVFS_INIT_DISK, XDAT_STATUS_PASS,(XULONG)disk_info.TotalLba);
	}
		/* If there was a problem with the size of low level disk information, set it right */
    if(disk_info.StructureSize > sizeof(XHddLow_DRIVE_INFO)) {
		/* driver has more data than XTVFS supports */
		disk_info.StructureSize = sizeof(XHddLow_DRIVE_INFO);
	}
	/*Set the disk info in the disk info holder which is simulation for Reg layer*/
    XtvfsSetDiskInfo(&disk_info,diskno);

	s_LowDiskIsOpened = 1;
	/* Set the last error and exit */
	set_errno(ret);
   	XDBG_Printf ("XTVFS: XHOpen finished, diskno = %d, ret = %d \n",diskno,ret);
	return ret;
}
/*===========================================================================*/
XTVFSSTATUS XHClose(int diskno)
{
	XTVFSSTATUS stat = XTVFS_ERROR;
    int         res;

	XDEBUG_DEFINE_FUNC(XHClose);
	XDEBUG_LOW_REPORT_1(0u,"Enter: diskno=%d",diskno);

	res = pc_dskfree(diskno);
	XERR_CHECK_RAISE(TRUE == res,stat,XTVFS_E_ARGUMENT);

	stat = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_1(0u,"Exit: stat=0x%x", stat);
	set_errno(stat);
	return (stat);
}


XTVFSSTATUS XTVFS_ClaimDiskAccessEx(int diskno)
{
	int	  res;

	res = ks_claim_drive_io_lazy(diskno);
	if(res){
		return XTVFS_E_NO_MEM;
	}


#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS
	/* Reset DiskAccess counter */
	ResetDiskAccessCounter(diskno);
#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */

	set_errno(XTVFS_SUCCEED);
	return(XTVFS_SUCCEED);
}
/*===========================================================================*/
/*For backward compatibility we leave this function as is
  and call XTVFS_ClaimDiskAccessEx with diskno=0 */
XTVFSSTATUS XTVFS_ClaimDiskAccess(void)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_ClaimDiskAccess); 
	XDEBUG_EAPIENTER_0(0u,""); 
	status = XTVFS_ClaimDiskAccessEx(INTERNAL_XTVFS_DISK);
	XDEBUG_EAPIEXIT_1(0u,"status=0x%x",status); 
	return status; 
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_ReleaseDiskAccessEx(int diskno)
{


	OS_RELEASE_DRIVE_IO(diskno);

#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS
	/* Reset DiskAccess counter */
	ResetDiskAccessCounter(diskno);
#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */

	set_errno(XTVFS_SUCCEED);
	return(XTVFS_SUCCEED);
}

/*===========================================================================*/
/*For backward compatibility we leave this function as is
  and call XTVFS_ReleaseDiskAccess with diskno=0 */
XTVFSSTATUS XTVFS_ReleaseDiskAccess(void)
{
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_ReleaseDiskAccess); 
	XDEBUG_EAPIENTER_0(0u, ""); 
	status = XTVFS_ReleaseDiskAccessEx(INTERNAL_XTVFS_DISK);
	XDEBUG_EAPIEXIT_1(0u, "status=0x%x",status); 
	return status; 
}

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_DiskFreeSpace"
#undef FTIME_
#define FTIME_ XTVFS_DiskFreeSpace_Time_
XTVFSSTATUS XTVFS_DiskFreeSpace(char* PpartStr, XTVFSSpaceInfo *ppartInfo )
{
	unsigned long FTIME_;
	XSECTOR       freeBlocks, totalBlocks, expectedFreeBlocks;
	XTVFSSTATUS   status = XTVFS_ERROR;
	/* Converting the net hidden space from clusters to sectors */
	XSECTOR		  net_hidden_blocks = ((XSECTOR)(STREAM_HIDDEN_CLUSTERS-STREAM_TOTAL_RELEASED_CLUSTERS))*g_StreamAllocationUnit;
    int           ppartno;
	int			  semTaken=FALSE; 
	XDEBUG_DEFINE_FUNC(XTVFS_DiskFreeSpace); 
	XDEBUG_APIENTER_2(0u,"PpartStr=%s,ppartInfo=%p",PpartStr,ppartInfo);

	/* If XTVFS is not initialized, exit with error */
    CHECK_XTVFS_INIT("XTVFS_DiskFreeSpace")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,PpartStr,ILLEGAL_CONTEXT,"XTVFS_DiskFreeSpace")
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_DiskFreeSpace",ppartno)

	In(ppartno)
	semTaken = TRUE; 
	/* Get number of total blocks in partition, number of free sectors in partition, and number of expected blocks
	    to be freed by the XTVFS deletion task */
	status = pc_free(PpartStr,&totalBlocks,&freeBlocks, &expectedFreeBlocks);
	XERR_GO(XTVFS_SUCCEED == status); 
	/* This API will return the total expected free space */
    freeBlocks += expectedFreeBlocks;
	/* If FREE_SPACE manager is enabled, we should decrement from the number of free sectors
	   the sectors which in singles clusters */
#ifdef FREE_SPACE
	freeBlocks -= (XSECTOR)(GetSinglesCount(ppartno)) * g_StreamAllocationUnit;
	XDEBUG_LOW_REPORT_2(0u, "ppartno = %d, s_SinglesCount = %lu", ppartno ,GetSinglesCount(ppartno));
#endif
	if(freeBlocks > totalBlocks) {
		XDEBUG_ERROR_3(0u,"SZ@NDS !!!!!XTVFS_DiskFreeSpace: ppartno = %d, freeBlocks = "XSECTOR_FORMAT_STRING" > totalBlocks = "XSECTOR_FORMAT_STRING, ppartno,freeBlocks, totalBlocks);
	}
#ifdef DEBUG
	else
		XDBG_Printf("\nSZ@NDS XTVFS_DiskFreeSpace: ppartno = %d, freeBlocks = "XSECTOR_FORMAT_STRING", totalBlocks = "XSECTOR_FORMAT_STRING", net hidden = "XSECTOR_FORMAT_STRING"\n",
					ppartno,freeBlocks, totalBlocks, net_hidden_blocks);
#endif

	/*** Hiding disk space ****/
	/* check total space greater than hidden space*/
	if ( totalBlocks > net_hidden_blocks ) {
		totalBlocks -= net_hidden_blocks;
#ifdef DEBUG
		XDBG_Printf("\nSZ@NDS XTVFS_DiskFreeSpace: ppartno = %d, totalBlocks (before hiding) ("XSECTOR_FORMAT_STRING"), net hidden ("XSECTOR_FORMAT_STRING"), totalBlocks (after hiding) ("XSECTOR_FORMAT_STRING")\n",
			ppartno,totalBlocks+net_hidden_blocks, net_hidden_blocks, totalBlocks);
#endif /* DEBUG */
	}
	else {
		XDEBUG_ERROR_3(0u,"SZ@NDS XTVFS_DiskFreeSpace: ppartno = %d, totalBlocks ("XSECTOR_FORMAT_STRING")  <= net hidden ("XSECTOR_FORMAT_STRING") !!!!!",
			ppartno, totalBlocks, net_hidden_blocks);
		assert(totalBlocks <= net_hidden_blocks);
		totalBlocks = (XSECTOR)g_StreamAllocationUnit; /* return value in case of wrong disk size. */
		XDEBUG_ERROR_1(0u,"SZ@NDS XTVFS_DiskFreeSpace: => totalBlocks (after hiding) ("XSECTOR_FORMAT_STRING")!!!!!",totalBlocks);

		/* In case of such error - set free space to result in zero space available!
		   We set it equal to net_hidden_blocks in order to use the subtraction afterwards (in order to prevent
		   too much nesting */
		XDEBUG_ERROR_3(0u,"SZ@NDS XTVFS_DiskFreeSpace: ppartno = %d, freeBlocks ("XSECTOR_FORMAT_STRING") set to match net hidden space ("XSECTOR_FORMAT_STRING")!!!!!",
			ppartno, freeBlocks, net_hidden_blocks);
		freeBlocks  = net_hidden_blocks;
	}

	/* Check free space greater than hidden space */
	if ( freeBlocks >= net_hidden_blocks ) {
		freeBlocks -= net_hidden_blocks;
#ifdef DEBUG
		XDBG_Printf("\nSZ@NDS XTVFS_DiskFreeSpace: ppartno = %d, freeBlocks (before hiding) ("XSECTOR_FORMAT_STRING"), net hidden ("XSECTOR_FORMAT_STRING"), freeBlocks (after hiding) ("XSECTOR_FORMAT_STRING")\n",
			ppartno,freeBlocks+net_hidden_blocks, net_hidden_blocks, freeBlocks);
#endif /* DEBUG */
	}
	else {
		XDEBUG_ERROR_3(0u,"SZ@NDS XTVFS_DiskFreeSpace: ppartno = %d, freeBlocks ("XSECTOR_FORMAT_STRING")  < net hidden ("XSECTOR_FORMAT_STRING") !!!!!",
					ppartno,freeBlocks, net_hidden_blocks);
		assert( freeBlocks < net_hidden_blocks );
		freeBlocks = 0;						  /* return value in case of wrong free space */
		XDEBUG_ERROR_1(0u,"SZ@NDS XTVFS_DiskFreeSpace: => freeBlocks (after hiding) ("XSECTOR_FORMAT_STRING") !!!!!",freeBlocks);
	}

	/* Put the numbers in XTVFSSpaceInfo data structure, and translate from units of
	   sectors to units of bytes by shifting by 9 */
	XI64SetXsector(&ppartInfo->diskfreespace, freeBlocks);
	XI64ShiftL(&ppartInfo->diskfreespace, &ppartInfo->diskfreespace, 9);

	XI64SetXsector(&ppartInfo->disktotalspace, totalBlocks);
	XI64ShiftL(&ppartInfo->disktotalspace, &ppartInfo->disktotalspace, 9);

	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	if (TRUE == semTaken) {
		Out(ppartno,FNAME_,  FTIME_);
	}
	set_errno(status);
	return status;
}

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_DiskDataFreeSpace"
#undef FTIME_
#define FTIME_ XTVFS_DiskDataFreeSpace_Time_

XTVFSSTATUS XTVFS_DiskDataFreeSpace( char* pPartPath, XTVFSSpaceInfo* diskInfo, /* total + free */
				unsigned long * pAadditionalConstSizeMB)
{
	unsigned long FTIME_;
	XSECTOR       freeBlocks, totalBlocks;
	XTVFSSTATUS   status = XTVFS_ERROR;
    int           ppartno;
	int			  semTaken=FALSE; 
	PHPARTITION   *phpart;
	XDEBUG_DEFINE_FUNC(XTVFS_DiskDataFreeSpace); 
	XDEBUG_APIENTER_2(0u,"PpartStr=%s,ppartInfo=%p",pPartPath,diskInfo);

	/* If XTVFS is not initialized, exit with error */
    CHECK_XTVFS_INIT("XTVFS_DiskDataFreeSpace")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,pPartPath,ILLEGAL_CONTEXT,"XTVFS_DiskDataFreeSpace")
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_DiskDataFreeSpace",ppartno)

	In(ppartno)
	semTaken = TRUE; 
	
	/* Get additional const data  */
	phpart = pc_getpprt(ppartno, TRUE); 
	XERR_CHECK_RAISE_S(NULL != phpart, status, XTVFS_ERROR);
	*pAadditionalConstSizeMB = phpart->AdditionalConstData;
	
	/* Get number of total blocks in partition and number of free sectors in partition */
	status = pc_free_data(pPartPath,&totalBlocks,&freeBlocks);
	XERR_GO(XTVFS_SUCCEED == status); 

	XDEBUG_LOW_REPORT_3(0u, "totalBlocks = "XSECTOR_FORMAT_STRING" , freeBlocks = "XSECTOR_FORMAT_STRING" , phpart->AdditionalConstData = %lu \n",
					totalBlocks, freeBlocks, phpart->AdditionalConstData);

	/* Put the numbers in XTVFSSpaceInfo data structure, and translate from units of
	   sectors to units of bytes by shifting by 9 */
	XI64SetXsector(&diskInfo->diskfreespace, freeBlocks);
	XI64ShiftL(&diskInfo->diskfreespace, &diskInfo->diskfreespace, 9);

	XI64SetXsector(&diskInfo->disktotalspace, totalBlocks);
	XI64ShiftL(&diskInfo->disktotalspace, &diskInfo->disktotalspace, 9);

	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	if (TRUE == semTaken) {
		Out(ppartno,FNAME_,  FTIME_);
	}
	set_errno(status);
	return status;
}

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_PpartFreeSpace"
#undef FTIME_
#define FTIME_ XTVFS_PpartFreeSpace_Time_
XTVFSSTATUS XTVFS_PpartFreeSpace(char* PpartStr, XTVFSSpaceInfo *ppartInfo )
{
	XTVFSSTATUS  status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_PpartFreeSpace); 
	XDEBUG_APIENTER_2(0u,"PpartStr=%s,ppartInfo=%p",PpartStr,ppartInfo); 

	status = XTVFS_DiskFreeSpace(PpartStr, ppartInfo);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_3(0u,"status=0x%x,diskfreespace=%s,disktotalspace=%s",
		status, XI64ToChar(&ppartInfo->diskfreespace), XI64ToChar1(&ppartInfo->disktotalspace)); 
	return status;

}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetTotalReleasedDiskSpace"
#undef FTIME_
#define FTIME_ XTVFS_GetTotalReleasedDiskSpace_
XTVFSSTATUS XTVFS_GetTotalReleasedDiskSpace(char *PpartStr,XTVFSHiddenSpaceInfo *hiddenSpaceInfo)
{

	XTVFSSTATUS   status = XTVFS_ERROR;
	XSECTOR       hidden_blocks, released_blocks;
    int           ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_GetTotalReleasedDiskSpace); 
	XDEBUG_APIENTER_2(0u,"PpartStr=%s,hiddenSpaceInfo=%p",PpartStr,hiddenSpaceInfo); 

	/* If XTVFS is not initialized, exit with error */
    CHECK_XTVFS_INIT("XTVFS_GetTotalReleasedDiskSpace")
    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,PpartStr,ILLEGAL_CONTEXT,"XTVFS_GetTotalReleasedDiskSpace")
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_GetTotalReleasedDiskSpace",ppartno)

    /* Note: cast the first var to XSECTOR, so it will now be 64 bits, then times by sector size
     * Otherwise, first the multiplication will be done and there will be an overflow */
	hidden_blocks = ((XSECTOR)(STREAM_HIDDEN_CLUSTERS))*g_StreamAllocationUnit;
	released_blocks = ((XSECTOR)STREAM_TOTAL_RELEASED_CLUSTERS)*g_StreamAllocationUnit;

	/* Put the numbers in XTVFSSpaceInfo data structure, and translate from units of
		   sectors to units of bytes by shifting by 9 */
	XI64SetXsector(&hiddenSpaceInfo->totalReleasedSpace, released_blocks);
	XI64ShiftL(&hiddenSpaceInfo->totalReleasedSpace, &hiddenSpaceInfo->totalReleasedSpace, 9);

	XI64SetXsector(&hiddenSpaceInfo->hiddenSpace, hidden_blocks);
	XI64ShiftL(&hiddenSpaceInfo->hiddenSpace, &hiddenSpaceInfo->hiddenSpace, 9);

	status = XTVFS_SUCCEED ; 
	XDEBUG_APIEXIT_3(0u,"status=0x%x,hidden_space=%s,released_space=%s",status,XI64ToChar(&hiddenSpaceInfo->hiddenSpace),XI64ToChar1 (&hiddenSpaceInfo->totalReleasedSpace)); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
XSECTOR XTVFS_GetDiskTotalLba(int diskno)
{
	return (XtvfsGetDiskInfo(diskno))->TotalLba;
}

/*===========================================================================*/
XSECTOR XTVFS_GetPpartTotalLba(int ppartno)
{
	XDEBUG_DEFINE_FUNC(XTVFS_GetPpartTotalLba) /* automatically added */ 
	PHPARTITION *phpart = 0;

	/* Get physical partition structure. ppartno range is also checked there */
	phpart = pc_getpprt(ppartno,FALSE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::XTVFS_GetPpartTotalLba. Physical partition(= %d) is not supported !!!!!",ppartno);
		return 0;
	}
	/*If ppart is initialized*/
	if(phpart->ppart_state == MOUNT_PARTITION){
		return phpart->physical_partition_end;
	}
	else{
		/*If the devio function is called before ppart initialization,take the size from disk data*/
		return XTVFS_GetDiskTotalLba(PPARTNO_TO_DISKNO(ppartno));
	}
}


/*The reg. layer needs to supply this function*/
/*===========================================================================*/
XULONG XTVFS_GetRequiredAlignment(int diskno)
{
	ARGSUSED_INT(diskno) ; 
	return (BUFFER_ALIGNMENT);
}
/*===========================================================================*/


/*These two functions are only for backward compatibility. must be checked if this is the intention of callee(EPG)*/

XTVFSSTATUS XtvfsUtilClose(int diskno)
{
	return XtvfsUtilCloseDisk(diskno);
}
XTVFSSTATUS XtvfsUtilOpen(int diskno)
{
	return XtvfsUtilOpenDisk(diskno);
}

