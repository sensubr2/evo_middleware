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

  	Project:	XTV
	Module:		XTVFS
    File:       xtvfs_file.c
    Date:		8/05/04
    Author:     ALamdan, Semion Zak, Ofer Ben-Eliyahu
 
  Description:  XTVFS Files API.	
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

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif

/* project include files */
#include "xtvdisk.h"
#include "xtvhdwrap.h"
#include "extent.h"
#include "extmanager.h"
#include "freespace.h"
#include "inout.h"
#include "xtvfspower.h"
#include "xtvfsfreespace.h"
#include "xtvfs_gc_info.h"
#include "xtvfs_xdebug.h"
#include "XtvfsProcInternal.h"
#include "ExtentClusterApi.h"

#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#include <sys/time.h>
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_file.c",XFS)

#define MAX_RECORD	    0x8000  /* 32Kbytes */
#define LOG_SECTOR_SIZE	(9)     /* 2^9 = 512 bytes per sector */
#define SECTOR_ALIGN        0x000001FF /* 512 bytes alligned mask */
#define CLUSTERS_THRESHOLD 5	/* if difference between fsize and max offset is bigger - we cannot fix */

#define ERR_EXIT(stat,context)				\
  SetContextErr((context), (stat));			\
  return (stat);

#define XTVFS_FILE_XERR_GO(expression) if (!(expression)) { XDEBUG_ERROR_2(0u,"Error in file=%s, line=%d !!!!!",__FILE__,__LINE__); goto XTVFS_FILE_EXIT_POINT;}
/* typedef for UpdateStreamHandles: what action to perform: */
typedef enum {
	XTVFS_ACTION_CHECK = 0,		/* only check for handles in chopped area and warn */
	XTVFS_ACTION_UPDATE = 1		/* update stream handles */
} XTVFS_ACTION_T;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/
extern const int  g_StreamAllocationUnit; /* Stream cluster size (in sectors) */
extern const char *xtvfs_ver_version_str;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static unsigned long s_PreviousFlushTime = 0;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int valid_sfn(char *filename);

XTVFSSTATUS StreamFileDivide(PC_FILE *pfile, BLOCKT	blockno, XULONG	size, char *newFileName, int context);
static XTVFSSTATUS UpdateStreamHandles(xtvfsFile handle, XULONG ChopSectors, XTVFS_ACTION_T action );
XTVFSSTATUS DivideDataFile(xtvfsFile handle, XULONG size, char* newFileName, int context);
/* Internal routines */
static XTVFSSTATUS UpdateOneStreamHandle(PC_FILE* pfile, XI64* xChopedBytes, int context);
static XTVFSSTATUS XTVFS_OpenExtent(char *filename, xtvfsMode mode, PCFD handle, int context, int isRecoveryMode);
static  XTVFSSTATUS FileOpen(char *filename, xtvfsMode mode, word rtfs_flag, 
							 word rtfs_mode, int  context, int	 bfileExists, PCFD *pfd, int isRecoveryMode);
static unsigned long CalculateClusterOffset(PC_FILE *pfile, XI64* ptempnumbytes);
XTVFSSTATUS ReadWithoutLoc(xtvfsFile handle,char *buffer,int numbytes, int* pbytesRead);
XTVFSSTATUS GetSizeWithoutLoc(xtvfsFile handle,XI64* size);
XTVFSSTATUS GetFreeBlocksWithoutLock(xtvfsFile handle,XI64* numbytes,LBA *lba, long start_cluster, int method);
XTVFSSTATUS GetBlocksForWrite(xtvfsFile handle,XI64* numbytes,LBA *lba, LBA *nextLba);
XTVFSSTATUS AllocateAndWriteStream(xtvfsFile handle, char *buffer, int numbytes, int *pbytesWritten);
XTVFSSTATUS WriteStreamWithoutLock(xtvfsFile handle,char *buffer,int numbytes,int* pbytesWritten);
XTVFSSTATUS ReadDMAWithoutLock( xtvfsFile handle, char *buffer, int numbytes, int *pbytesRead);
XTVFSSTATUS XTVFS_GetMinOffsetWithoutLock(xtvfsFile handle, XI64* pnumbytes);
XTVFSSTATUS XtvfsAllocateContiguousBlocksWithoutLock( xtvfsFile handle,XI64* numbytes,LBA *lba, int method);
XTVFSSTATUS XTVFS_StatExWithoutLock(char *filename,XTVFSFileStatus *info, int context);
XTVFSSTATUS XTVFS_RenameExWithoutLock(char *oldFileName,char *newFileName, int context);
XTVFSSTATUS XTVFS_FileDivideWithoutLock(xtvfsFile handle, XULONG size, char* newFileName);
XTVFSSTATUS XTVFS_CloseWithoutLock(xtvfsFile handle);
XTVFSSTATUS XTVFS_DeleteExWithoutLock(char *fileName, int context);
static XTVFSSTATUS UpdateRangePointer(xtvfsFile handle,XI64* RangeNumbytes);
static int CheckFptrRange(PC_FILE *pfile, XULONG ChopSectors);
static XTVFSSTATUS CheckHandlesPositions(xtvfsFile handle, XI64 *new_size);
static XTVFSSTATUS SetSizeWithoutLock(xtvfsFile handle,XI64* size);
void SetMinOffsetForEmptyFile(PC_FILE *pfile);
static XTVFSSTATUS XtvfsSetSizeBeforeClose(int handle);
static int IsLastWriteHandle(xtvfsFile handle);
static XTVFSSTATUS CheckExtentFileConsistency(PC_FILE *	pfile);
static XTVFSSTATUS XTVFS_CloseWithoutLockEx(xtvfsFile handle, unsigned long *pblocks);

#ifdef DEBUG
static void AnalizeGetFreeContiguousBlocksResults(int ppartno, XTVFSSTATUS ret,  
												  XSECTOR lba, int context);
#endif /* DEBUG */

#ifdef XTVSER_FEATURE_PMON_ON
PRVFUNC inline double Timeval_Subtract(struct timeval *x, struct timeval *y);
PRVFUNC inline void InWithPmon(int ppartno,struct timeval *ptv1, struct timeval *ptv2, double *pwait_time);
PRVFUNC inline void OutWithPmon(int ppartno,char *FNAME_,unsigned long FTIME_,struct timeval *ptv2, struct timeval *ptv3, 
										double *pwait_time,int* pbytesWritten);
#endif

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
#define PRINT_VESRION_EACH_N_OPENES 15  /* Print the version each n calling to this function */
#undef FNAME_
#define FNAME_ "XTVFS_OpenEx"
#undef FTIME_
#define FTIME_ XTVFS_OpenEx_Time_
XTVFSSTATUS XTVFS_OpenEx(char *filename, xtvfsMode mode, XI64* pfilesize,xtvfsFile *handle, int context) 
{
	unsigned long FTIME_;
	XTVFSSTATUS   status=XTVFS_ERROR;
    int           ppartno = MAX_NUM_PHYS_PARTS;
	static int    s_open_counter = 0;
	
	XDEBUG_DEFINE_FUNC(XTVFS_OpenEx); 
	XDEBUG_APIENTER_5(0u,"filename=%s,mode=0x%lx,pfilesize=%p,handle=%p,context=%d", filename, mode, pfilesize, handle, context); 
    
	/* Init handle to return failure */
	*handle = -1;

	if (mode & XFS_MODE_VFS)
	{
		if ((s_open_counter % PRINT_VESRION_EACH_N_OPENES)==0) {
			/* version string needs to be printed more than once
			   it has been decided to print it in this function so
			   that it won't be overkill, but still sure to find   */
			XDEBUG_WARNING_1(0, "%s", xtvfs_ver_version_str);
			s_open_counter = 1; /* reset in order to avoid overflow*/
		} else {
			s_open_counter++;
		}
	}
	
	/*Macro checks that XTVFS is initialized.If not initialized ,prints and set the proper error value and jump to exit */
	IS_XTVFS_INIT("XTVFS_OpenEx",status); /* Goes to exit If XTVFS is not initizlied yet */

    /*Get ppartno from path and check validation.Print,set error and jump to exit if error occured */
    GET_PPART_NUMBER_BY_NAME(ppartno,filename,"XTVFS_OpenEx",context,status) ;

	In(ppartno)
	status = XTVFS_OpenExWithoutLock (filename, mode, pfilesize, handle, context, 0);
#ifdef XTVSER_FEATURE_PMON_ON
    PMON_PERF_XTVFSMON_OPEN(*handle, filename, mode );
#endif
	Out(ppartno,FNAME_,  FTIME_);
	XERR_GO(XTVFS_SUCCEED == status || XTVFS_E_NOENT == status); 
	XERR_GO_S(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED;
exit:
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u, "status=0x%x, *handle=%d", status, *handle); 
	SetContextErr(context, status);
	return status;
}
/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
XTVFSSTATUS XTVFS_OpenExWithoutLock(
			char 		*filename, 
			xtvfsMode 	mode, 
			XI64		*pfilesize,
			xtvfsFile 	*handle, 
			int 		context, 
			int 		isRecoveryMode
			)
{
	XDEBUG_DEFINE_FUNC(XTVFS_OpenExWithoutLock) /* automatically added */ 
	word          rtfs_flag,rtfs_mode;
	/* unsigned char attrib = 0; */
	XTVFSSTATUS   status = XTVFS_ERROR;
	int	          b_file_exists = 0;	/* if stream file exists, it will not be deleted on extent open failure */
    XI64          fptr_range;
    XI64          sub_range;	
	int           ppartno;

	ARGSUSED_PVOID((PFVOID)pfilesize) ; 
    /* Init handle to return failure */
	*handle = -1;
    /*Get ppartno from path and check validation */
	if (!pc_parseppart( &ppartno, filename, context))	{  
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}
	XERR_CHECK_RAISE(IS_OPEN_PPART(ppartno), status, XTVFS_E_DEVICE); 

#ifndef VFAT
	/* Validate the short file name */
	if(!valid_sfn(filename)) {
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}
#endif /* VFAT */
	/* non - error correction is allowed only for stream partition files */
	XERR_CHECK_RAISE( ( !(mode & XFS_MODE_NOERRCOR)||( mode & XFS_MODE_VFS ) ) , status, XTVFS_E_ARGUMENT); 

	/* Build the rtfs_flags and rtfs_mode according to the file mode (xtvfsMode) */
	rtfs_flag = 0;
	rtfs_mode = 0;
	if ( mode & XFS_MODE_READ) {
		rtfs_mode = PS_IREAD | PO_RDWR;
	}

	if ( mode & XFS_MODE_WRITE) {
#ifdef XTVFS_FULL_DEBUG
		XDEBUG_LOW_REPORT_1(0u,"try to open file %s for writing",filename);
#endif /*DEBUG */
		rtfs_mode = PS_IWRITE | PO_RDWR;
	}

	if ( mode & XFS_MODE_CREATE) {
		rtfs_flag |= PO_CREAT;
	}

	if ( mode & XFS_MODE_VFS) {
		/* Stream file. Check if the file already exists */

		DROBJ *pnode = 0;
		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
		status = pc_fndnode(filename, &pnode, context);
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
		if(!status) {
			if(pnode != 0) {
				/* Stream file already exists. Set an indication for later use */
				b_file_exists = 1;
				pc_freeobj(pnode);
			}
		}
		/* attrib = AVFS; */
		rtfs_flag |= AVFS;
	}

	if ( mode & XFS_MODE_APPEND) {
		rtfs_flag |= PO_APPEND;
	}

	if ( mode & XFS_MODE_WR_ONLY) {
		rtfs_flag |= PO_WRONLY;
	}
	if ( mode & XFS_MODE_EXCLUSIVE) {
		rtfs_flag |= PO_EXCL;
	}

	if ( mode & XFS_MODE_RDWR) {
		rtfs_flag |= PO_RDWR;
	}

	if ( mode & XFS_MODE_TRUNCATE) {
		rtfs_flag |= PO_TRUNC;
	}

	if ( mode & XFS_MODE_NOERRCOR ) { /* we already make sure only stream partition files can use this feature */
	  rtfs_flag |= PO_NOERRCORRECTION;
	}
    /* Now try to open the file */
	status = FileOpen(filename, mode, rtfs_flag,rtfs_mode, context, b_file_exists, handle, isRecoveryMode);
	if (XTVFS_E_NOENT == status) {
		XERR_CHECK_RAISE_S(XTVFS_SUCCEED == status, status, XTVFS_E_NOENT); 
	}
	if( XTVFS_SUCCEED != status) {
		/* If the file open failed, If the file is a Stream file in Write Only mode and Append, try
		   open it in truncate mode */
		if ((mode & XFS_MODE_APPEND) && (mode & XFS_MODE_WR_ONLY) && (mode & XFS_MODE_VFS)) {
			rtfs_flag &= ~PO_APPEND;
			rtfs_flag |= PO_TRUNC;		/* append failed - try truncate */
			status = FileOpen(filename, mode, rtfs_flag,rtfs_mode, context, b_file_exists, handle, isRecoveryMode);
		}
		XERR_GO(XTVFS_SUCCEED == status); 
	}
   /*Handle here the mode of file pointer range */

        /*default value for opened file is -1. In APPEND mode we change it to 0 to protect the cluster that fptr points to
	  UpdateRangePointer knows to handle negative value so don't be worried of this */
        XI64SetLong(&fptr_range,0L,0L);
        XI64SetLong(&sub_range,0L,1);
        XI64Sub(&fptr_range,&fptr_range,&sub_range);

	XDEBUG_LOW_REPORT_2(0u,"%s was opened successfully, handle=%d",filename, *handle);
	/* Move the file pointer to the end for stream opened for append*/
	if ( (mode & XFS_MODE_VFS) && (rtfs_flag & PO_APPEND)) {
            /*In case of append,change fptr_range to 0 meaning avoid cutting this point.
              If looping, leave as -1 meaning the handle is ignored during the cut/divide 
			   check (unless the handle will be used and the range will be updated accordingly) */
		if(!(mode & XFS_MODE_LOOPING)) {
                XI64SetLong(&fptr_range,0L,0L);
		}
	    status = StreamSeek(*handle, 0, XFS_SEEK_MODE_END, 0, 1);
		if(XTVFS_SUCCEED != status){
			XDEBUG_ERROR_3(0u,"%s po_lseek return 0x%x, handle=%d",filename, status, *handle);
		}
	}
	/*Update fptr_range. values here can be -1(default) or 0(append)*/
	status = UpdateRangePointer(*handle,&fptr_range);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XFS_Open(char *filename,xtvfsMode mode, XI64* pfilesize, xtvfsFile *handle)
{
	int context = GetUserContext();
	XTVFSSTATUS status = XTVFS_ERROR ;
	status = XTVFS_OpenEx(filename, mode, pfilesize, handle, context);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_SetWriteVerifyMode"
#undef FTIME_
#define FTIME_ FNAME_XTVFS_SetWriteVerifyMode_
XTVFSSTATUS XTVFS_SetWriteVerifyMode(xtvfsFile handle, XFS_WRITE_VERIFY_MODE mode)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status = XTVFS_SUCCEED;
	int           ppartno;
    PC_FILE       *pfile = 0;
	XDEBUG_DEFINE_FUNC(XTVFS_SetWriteVerifyMode); 
	XDEBUG_APIENTER_2(0u, "handle=%d, mode=0x%x",handle, mode); 
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_SetWriteVerifyMode")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_SetWriteVerifyMode")

	In(ppartno)
#ifdef DEBUG
	XDBG_Printf ("OB@NDS: XTVFS_SetWriteVerifyMode : ppartno = %d, handle = %d, new mode = %d\n",
		ppartno,handle, mode);
#endif

	status = po_set_write_verify_mode (handle, mode);
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_3(0u,"OB@NDS: XTVFS_SetWriteVerifyMode : po_set_write_verify_mode failed, ppartno = %d, handle = %d, status = %d!!!!!", 
			ppartno,handle, status);
	}

	Out(ppartno,FNAME_,  FTIME_);
	XDEBUG_APIEXIT_1(0u, "status=0x%x",status); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetWriteVerifyMode"
#undef FTIME_
#define FTIME_ FNAME_XTVFS_GetWriteVerifyMode_
XTVFSSTATUS XTVFS_GetWriteVerifyMode(xtvfsFile handle, XFS_WRITE_VERIFY_MODE *mode)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status;
	int           i_mode;
	int           ppartno;
    PC_FILE       *pfile = 0;
	XDEBUG_DEFINE_FUNC(XTVFS_GetWriteVerifyMode); 
	XDEBUG_APIENTER_2(0u, "handle=%d, mode=%p", handle,mode); 
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_GetWriteVerifyMode")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_GetWriteVerifyMode")

	In(ppartno)

	status = po_get_write_verify_mode (handle, &i_mode);
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_3(0u,"OB@NDS: XTVFS_GetWriteVerifyMode : po_get_write_verify_mode failed, ppartno = %d,  handle = %d, status = %d!!!!!", ppartno,handle, status);
		*mode = XFS_WRITE_VERIFY_MODE_OFF;
	}
	else {
		*mode = (XFS_WRITE_VERIFY_MODE)i_mode;
#ifdef DEBUG
	XDBG_Printf ("OB@NDS: XTVFS_GetWriteVerifyMode : ppartno = %d, handle = %d, mode = %d\n", ppartno,handle, *mode);
#endif
	}

	Out(ppartno,FNAME_,  FTIME_);
	XDEBUG_APIEXIT_2(0u, "status=0x%x, *mode=0x%x", status,*mode); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
int XTVFS_Read(xtvfsFile handle,char *buffer, int numbytes)
{
	int bytesRead;
	XTVFS_ReadEx(handle, buffer, numbytes, &bytesRead);
	return bytesRead;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_ReadEx"
#undef FTIME_
#define FTIME_ FNAME_XTVFS_ReadEx_
XTVFSSTATUS XTVFS_ReadEx(xtvfsFile handle,char *buffer,int numbytes, int* pbytesRead)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status = XTVFS_SUCCEED;
	int           ppartno;
    PC_FILE       *pfile = 0;
#ifdef XTVSER_FEATURE_PMON_ON	
	struct        timeval	tv, tv_new, tv_3;
	struct        timezone tz; 
	double        access_time, wait_time;	
#endif
	XDEBUG_DEFINE_FUNC(XTVFS_ReadEx); 
	XDEBUG_APIENTER_4(0u, "handle=%d,buffer=%p,numbytes=%d, pbytesRead=%p", handle, buffer, numbytes, pbytesRead); 
	
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_ReadEx")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_ReadEx")
#ifdef XTVSER_FEATURE_PMON_ON	
		/* PLOG:first time stamp */
		gettimeofday(&tv, &tz);
#endif

	In(ppartno)
#ifdef	XTVSER_FEATURE_PMON_ON	
	/* PLOG:second time stamp */
	gettimeofday(&tv_new, &tz);
	/* tcount_2 = XtvCurrentTime(); */
	wait_time = Timeval_Subtract(&tv_new, &tv); 	
#endif	

	/* decide what read method to use (data or stream) */
    if ( pfile->flag & AVFS ) {
		/* DMA read for files in stream partition */
		status = ReadDMAWithoutLock(handle, buffer, numbytes, pbytesRead);
		if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_4(0u,"OB@NDS : XTVFS_ReadEx : ReadDMAWithoutLock failed, handle = %d, buffer = %p, numbytes = %d, status = %d !!!!!",
				handle, buffer, numbytes, status);
		}
	} 
    else {
		/* Read the data from the file in data partition */
		status = ReadWithoutLoc( handle, buffer, numbytes,  pbytesRead);
		if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_4(0u,"OB@NDS : XTVFS_ReadEx : ReadWithoutLoc failed, handle = %d, buffer = %p, numbytes = %d, status = %d !!!!!",
				handle, buffer, numbytes, status);
		}
	}
	/*Set fptr_range to 0 indicating that there's no range used by drivers except current cluster fptr points to*/
	pfile->fptr_range = 0 ;
	if (!XI64Equal0(&pfile->seek_after_eof_fptr)){
		/* Read after "seek after EOF": we print a warning and EOF is returned (since fptr is in EOF).
		    The seek_after_eof_fptr keep hold the seeking point for the next write. */
		XDEBUG_WARNING_1(0u,"Read after Seek after EOF. seek_after_eof_fptr=%s.", XI64ToChar(&pfile->seek_after_eof_fptr));
	}

#ifdef	XTVSER_FEATURE_PMON_ON	
	/* PLOG third time stamp */
	gettimeofday(&tv_3, &tz);
	access_time = Timeval_Subtract(&tv_3, &tv_new); 	
	/* access_time = XtvCurrentTime()- tcount_2; */
	PMON_PERF_XTVFSMON_READ_TRACE(handle, wait_time*1000, access_time*1000, *pbytesRead)
#endif	

	/* don't call Out because nothing changed in on disk data and we don't need flush after read */
	OutOptionalFlush(ppartno,FNAME_,  FTIME_, FALSE);

	XDEBUG_APIEXIT_2(0u, "status=0x%x, *pbytesRead=%d",status,*pbytesRead); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
int XTVFS_Write(xtvfsFile handle,char *buffer,int numbytes,XTVFS_Trans trans_handle)
{
	int		    bytesWritten;
    XTVFSSTATUS status;
	
	ARGSUSED_INT((int)trans_handle)  ; 
	status = XTVFS_WriteEx(handle, buffer, numbytes, &bytesWritten);
	if(XTVFS_SUCCEED != status) {
		bytesWritten = -1;
	}
	return bytesWritten;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_WriteEx"
#undef FTIME_
#define FTIME_ XTVFS_WriteEx_Time_
static unsigned long FTIME_;
XTVFSSTATUS XTVFS_WriteEx(xtvfsFile handle,char *buffer,int numbytes,int* pbytesWritten)
{
	XTVFSSTATUS   status = XTVFS_SUCCEED;
	int           ppartno, sem_taken = FALSE;
    PC_FILE       *pfile = 0;
#ifdef XTVSER_FEATURE_PMON_ON	
	struct        timeval	tv, tv_new, tv_3;
	struct        timezone tz; 
	double        access_time, wait_time;		
#endif	
	XDEBUG_DEFINE_FUNC(XTVFS_WriteEx); 
	XDEBUG_APIENTER_4(0u, "handle=%d,buffer=%p,numbytes=%d,pbytesWritten=%p", handle,buffer,numbytes,pbytesWritten); 

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_WriteEx")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"XTVFS_WriteEx")

	*pbytesWritten = 0;

	/* decide what write method to use */
	if ( pfile->flag & AVFS ) {
		/* DMA write for files in stream partition 
		   Semaphore is taken inside */
		status = AllocateAndWriteStream(handle, buffer, numbytes, pbytesWritten);
		if (XTVFS_SUCCEED != status) {
		  XDEBUG_ERROR_4(0u,"OB@NDS : XTVFS_WriteEx : AllocateAndWriteStream failed, handle = %d, buffer = %p, numbytes = %d, status = %d !!!!!",
			  handle, buffer, numbytes, status);
		}
		XERR_GO_P(status, XTVFS_SUCCEED);
	} else {
	
#ifdef XTVSER_FEATURE_PMON_ON	
		/* 
			  PLOG:first time stamp 
			  tcount_1 = XtvCurrentTime(); 
			*/
		gettimeofday(&tv, &tz);
#endif
	
		In(ppartno)
		sem_taken = TRUE;

#ifdef XTVSER_FEATURE_PMON_ON	
		/* 
			  PLOG:second time stamp
			  tcount_2 = XtvCurrentTime();
			  wait_time = tcount_2-tcount_1;
			*/
		gettimeofday(&tv_new, &tz);
		wait_time = Timeval_Subtract(&tv_new, &tv); 	
#endif	
	  /* Write the data to the file in data partition */
		status = WriteWithoutLoc(handle, buffer, numbytes, numbytes, pbytesWritten);
	  	if (XTVFS_SUCCEED != status) {
			  XDEBUG_ERROR_4(0u,"OB@NDS : XTVFS_WriteEx : WriteWithoutLoc failed, handle = %d, buffer = %p, numbytes = %d, status = %d !!!!!/n",
				  handle, buffer, numbytes, status);
	  	}
		XERR_GO_P(status, XTVFS_SUCCEED);
	}
    /*Set fptr_range to 0 for indicating that there's no range used by drivers except current cluster fptr points to*/
	pfile->fptr_range = 0;

	/* one way out of the function */
XDEBUG_EXIT_POINT
// func_exit:
	if (sem_taken == TRUE){
		
#ifdef	XTVSER_FEATURE_PMON_ON	
	/*
          PLOG third time stamp
	    access_time = XtvCurrentTime()- tcount_2;
       */
	gettimeofday(&tv_3, &tz);
	access_time = Timeval_Subtract(&tv_3, &tv_new); 	
	PMON_PERF_XTVFSMON_WRITE_TRACE(handle, wait_time*1000, access_time*1000, *pbytesWritten)
#endif	
		Out(ppartno,FNAME_,  FTIME_);
	}

	XDEBUG_APIEXIT_2(0u, "status=0x%x, *pbytesWritten=%d",status,*pbytesWritten); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetSize"
#undef FTIME_
#define FTIME_  XTVFS_GetSize_Time_

XTVFSSTATUS XTVFS_GetSize(xtvfsFile handle,XI64 *size)
{
	XTVFSSTATUS	  status;
	unsigned long FTIME_;
	int           ppartno;
    PC_FILE       *pfile = 0;
	XDEBUG_DEFINE_FUNC(XTVFS_GetSize); 
	XDEBUG_APIENTER_2(0u,"handle=%d,size=%p", handle,size); 

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_GetSize")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_GetSize")

	In(ppartno)
	status = GetSizeWithoutLoc(handle, size);
	Out(ppartno,FNAME_,  FTIME_);
	XDEBUG_APIEXIT_2(0u,"status=0x%x,*size=%s",status, XI64ToChar(size));
	return status;
}
/*===========================================================================*/

/* 
	Previously the function WAS XTVFS_SetSize (both for stream and data).
	Currently the function is used by XTVFS_SetSize for data files 
	It is used to set size to 0 for stream files as well, because XTVFS_SetMaxOffset
	return error in this case.
	It is by OldSetSize for backward compatibility tests.
	
*/	

XTVFSSTATUS XTVFS_SetDataSize(xtvfsFile handle, XI64 *size)
{
	unsigned long   FTIME_; 
	XTVFSSTATUS		status;
	int             ppartno;
    PC_FILE         *pfile = 0;

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_SetDataSize")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"XTVFS_SetDataSize")

#ifdef DEBUG
	XDBG_Printf("SZ@NDS XTVFS_SetDataSize: ppartno = %d, handle = %d, size = %s \n",ppartno,handle, XI64ToChar(size));
#endif

	In(ppartno)
    status =  SetSizeWithoutLock(handle,size);

#ifdef DEBUG
	if (XTVFS_SUCCEED == status)
		XDBG_Printf("SZ@NDS XTVFS_SetDataSize: succeded \n");
#endif

	Out(ppartno,FNAME_,  FTIME_);
	set_errno(status);
	return (status);
}


#undef FNAME_
#define FNAME_ "XTVFS_SetSize"
#undef FTIME_
#define FTIME_ XTVFS_SetSize_Time_

XTVFSSTATUS XTVFS_SetSize(xtvfsFile handle, XI64 *size)
{
	XTVFSSTATUS		status;
	XDEBUG_DEFINE_FUNC(XTVFS_SetSize); 
	XDEBUG_EAPIENTER_2(0u,"handle=%d,size=%s", handle,XI64ToChar(size)); 

    status =  XTVFS_SetMaxOffset(handle, size);
	
	XDEBUG_EAPIEXIT_1(0u,"status=0x%x",status);
	set_errno(status);
	return (status);
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_CutFromHead"
#undef FTIME_
#define FTIME_ XTVFS_CutFromHead_Time_

XTVFSSTATUS XTVFS_CutFromHead(xtvfsFile handle, XULONG size)
{
	unsigned long   FTIME_;
	int	            extent_handle;
	PC_FILE *		pfile;
	XTVFSSTATUS		status;
	XULONG			size_cut;
	int				context;
    XULONG          low;
	XLONG           high;
    XI64            file_size;
	int             ppartno;
	XI64			curMinOffset;
	XI64			sizeInBytes;
	XI64			curNumbytes;
	XI64			zero;

	XDEBUG_DEFINE_FUNC(XTVFS_CutFromHead);
	XDEBUG_APIENTER_2(0u,"handle=%d,size(in sectors)=%lu",handle,size); 
	
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_CutFromHead")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"XTVFS_CutFromHead")

	/* Checking function argument : If size to cut = 0 , exit */
	if(!size) { 
		XDEBUG_APIEXIT_0(0u,"status=XTVFS_E_ARGUMENT"); 
		return (XTVFS_E_ARGUMENT);
	}
	
	In(ppartno)
	
    /* Should be an integer multiply of clusters */
	if(size % GET_SECPALLOC_BY_FILE(pfile)) {
		XDEBUG_ERROR_2(0u,"Size To Cut(= %lu sectors) Must Be Multiplication Of Cluster Size(= %d sectors)",
					size,GET_SECPALLOC_BY_FILE(pfile));
		XERR_RAISE(status,XTVFS_E_ARGUMENT);
	}

	/* Get file's extent file handle */
	status = GetExtHandle(handle, &extent_handle);
	XERR_GO(XTVFS_SUCCEED == status);

	if(!extent_handle) { /* Data File */
		/* Translate size in sectors to size in bytes */
		size *= 512;		
		/* Cut head of data file, and exit */
		status = CutDataHead(handle, size);
		if (status) {
			XDEBUG_ERROR_2(0u,"SZ@NDS XTVFS_CutFromHead CutDataHead failed, handle = %d, status = %d!!!!!",
				handle,status);
		}
	}
	else { /* STREAM File*/

		/* If the cut point is beyond the file size, fail the cut */
		FinodeGetMaxOffset(pfile->pobj, &file_size);
		/*convert bytes number to sectors*/
		XI64ShiftR(&file_size,&file_size,LOG_SECTOR_SIZE);
		XI64GetLong(&file_size,&high,&low);
		/* Add minimum offset since cut size is given absolutely(unlike divide operation) */
		low += ExtentGetMinOffset(extent_handle);
		/*Must be less than file size */ 
		if(size >= low){ 
			XDEBUG_ERROR_2(0u," XTVFS_CutFromHead: Size To Cut(= %lu sectors) Must Be Smaller Than (File Size + min offset) ( = %lu sectors) !!!!!",
				size,low);
			XERR_RAISE(status,XTVFS_E_ARGUMENT);
		}


		context = GetUserContext();
		/* Calculate the size of the cut block and the block number of the end of the cut block
		   (The size in XTVFS_CutFromHead is related to the original file before any cut or divide actions.
			The size returned by CalculateExtentCutHead is the size relative to the current file (after all 
			the cut or divide actions that were done) */
		status = CalculateExtentCutHead(extent_handle, size, &size_cut, context);
		XERR_GO(XTVFS_SUCCEED == status);


#ifdef DEBUG
	XDBG_Printf("SZ@NDS XTVFS_CutFromHead: checking for sharing violation\n");
#endif
		/* check for sharing violations:
		   the stream can be opened by other handles if they do not point into the chopped area!!! */
		status = UpdateStreamHandles(handle, size_cut, XTVFS_ACTION_CHECK);
		if ( status ) {
			XDEBUG_ERROR_1(0u,"SZ@NDS XTVFS_CutFromHead: encountered sharing violation (status = 0x%x)!!!!!", status);
			XERR_GO(XTVFS_SUCCEED == status);
		}

		XI64SetLong(&sizeInBytes, 0, size);
		XI64ShiftL(&sizeInBytes, &sizeInBytes, 9); 
	
		status = XTVFS_GetMinOffsetWithoutLock(handle, &curMinOffset);
		ASSERT_OR_XERR_GO_NO_DISK(status == 0);
		
		XI64Sub(&curNumbytes, &sizeInBytes, &curMinOffset);
		XI64SetLong(&zero, 0, 0);
		status = XTVFS_FreeRangeWithoutLock(handle, &curMinOffset, &curNumbytes, &zero, &sizeInBytes);
		ASSERT_OR_XERR_GO_NO_DISK (status == 0) ;

#ifdef DEBUG
		XDBG_Printf("\nSZ@NDS XTVFS_CutFromHead: updating PC_FILE descriptors...\n");	
#endif
		/* update PC_FILE */
		status = UpdateStreamHandles(handle, size_cut, XTVFS_ACTION_UPDATE);
		if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_3(0u,"SZ@NDS XTVFS_CutFromHead: updating PC_FILE descriptors failed, handle = %d, size_cut = %lu, status = %d !!!!!", 
				handle, size_cut, status);	
		}
#ifdef DEBUG
		else {
			XDBG_Printf("SZ@NDS XTVFS_CutFromHead: ppartno = %d,handle = %d, return  = 0x%x \n", ppartno,handle,status);
		}
#endif

	} /* STREAM File */
XDEBUG_EXIT_POINT
	Out(ppartno,FNAME_,  FTIME_);
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	set_errno(status);
	return status;
}


/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_FileDivide"
#undef FTIME_
#define FTIME_ XTVFS_FileDivide_Time_
XTVFSSTATUS XTVFS_FileDivide(xtvfsFile handle, XULONG size, char* newFileName) 
{
	unsigned long   FTIME_;
	XTVFSSTATUS     status;
	int             ppartno;
    PC_FILE         *pfile = 0;
	XDEBUG_DEFINE_FUNC(XTVFS_FileDivide);
	XDEBUG_APIENTER_3(0u, "handle=%d,size(in sectors)=%lu,newFileName=%s", handle,size,newFileName); 

	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_FileDivide",status); 

    /*Get ppartno from handle and check validation.Print,set error and jump to exit if error occured */
    GET_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"XTVFS_FileDivide",status)

	/*Check the zombie state.Handle cannot be used since the disk was physically extracted*/     
	XERR_CHECK_RAISE(!pfile->is_zombie, status, XTVFS_E_ZOMBIE);

	In(ppartno)

	status = XTVFS_FileDivideWithoutLock (handle, size, newFileName);

	Out(ppartno,FNAME_,  FTIME_);
XDEBUG_EXIT_POINT
 exit:	/* exit labeled used by macro GET_PPART_NUMBER_BY_HANDLE */
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	set_errno(status);
	return status;
}

/*===========================================================================*/


#undef FNAME_
#define FNAME_ "XTVFS_GetMaxBlocksToRemove"
#undef FTIME_
#define FTIME_ XTVFS_GetMaxBlocksToRemove_Time_

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XTVFS_GetMaxBlocksToRemove ( xtvfsFile handle, XULONG *pMaxSectorOffset)
/*!<
  \Description: check if the given pMaxSectorOffset is less than all files fptrs-pfile->fptr_range, 
				and if not - fix it
  \Parameters: 
      \- handle : in handle to the pfile
      \- pMaxSectorOffset : in/out : size of sectors to chop after BOF
  \Returns: XTVFSSTATUS
  \NOTE: 	Currently there is duplication in checking the 'sharing violation'.
			When porting to main, unification should be considered.

\*---------------------------------------------------------------------------*/
{

	unsigned long   FTIME_;
	unsigned long   offset_block;
	XLONG		    high;
	XI64		    xoffset;
	PC_FILE 	    *pfile = 0, *OrigPfile = 0;
	XTVFSSTATUS     status = XTVFS_SUCCEED;
	int 		    i = 0, found = 0;
	FINODE* 	    finode;
	int             ppartno;
	XULONG			safe_offset;
	
	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_GetMaxBlocksToRemove",status); 

    GET_PPART_NUMBER_BY_HANDLE(OrigPfile, handle, PO_WRONLY|PO_RDWR, ppartno, FNAME_, status)
	In(ppartno)

	finode = OrigPfile->pobj->finode;
	/* Get file size, in bytes, Convert it into sectors*/
	XI64ShiftR(&xoffset, &finode->fsize, LOG_SECTOR_SIZE);
	XI64GetLong(&xoffset,&high,pMaxSectorOffset);
	/* find all opened files with this finode */
	for ( i = 0, found = 0 ; (i < pc_nuserfiles()) && (found < finode->opencount) ; i++ ) 
	{
		pfile = pc_fd2file(i, 0);
	
		if ( ! pfile || pfile->is_free || pfile->pobj->finode != finode ) /* i points to fd not interesting */
		{
			continue;
		}
		found++;
		/* Check all handles, including the cut handle. Use the range value to ignore
				the handles to be ignored in the check */
		if ( pfile->fptr_range < 0 )
		{
			continue;
		}
		/*convert fptr to block offset */
		XI64Set(&xoffset,&pfile->fptr);
		XI64ShiftR(&xoffset, &xoffset, LOG_SECTOR_SIZE);
		XI64GetLong(&xoffset,&high,&offset_block);
		safe_offset = offset_block - pfile->fptr_range;
		/* make pMaxSectorOffset <= safe_offset */
		if( (*pMaxSectorOffset > safe_offset))
		{
#ifdef DEBUG
			XDBG_Printf("OB@NDS : XTVFS_GetMaxBlocksToRemove: overwriting pMaxSectorOffset=%d with" 
				"safe_offset=%d",*pMaxSectorOffset, safe_offset);
#endif
			*pMaxSectorOffset = safe_offset;
		}
	}
	
	
	Out(ppartno,FNAME_,  FTIME_);
	/* only way out */
	exit:
		return status;  
}


/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
XTVFSSTATUS XTVFS_FileDivideWithoutLock(xtvfsFile handle, XULONG size, char* newFileName)
{	
	XDEBUG_DEFINE_FUNC(XTVFS_FileDivideWithoutLock) /* automatically added */ 
	int				extent_handle, context;
	BLOCKT			blockno;
	PC_FILE *		pfile;
	XTVFSSTATUS		stat = XTVFS_ERROR;
	char			*filename, fileext[9], topath[15], new_file_name[15], *dot, *ext = 0;
	XI64			xsize, max_offset;
	int             ppartno;
	int             new_ppartno;

    /* Get user context */
	context = GetUserContext();

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"XTVFS_FileDivideWithoutLock")
    /*Get ppartno from new file name and check validation */
    CHECK_PPART_LETTER(new_ppartno,newFileName,context,"XTVFS_FileDivideWithoutLock") 

#ifdef DEBUG
	XDBG_Printf("XTVFS::XTVFS_FileDivideWithoutLock: ppartno = %d, handle = %d, size = %u, newFileName = %s \n", ppartno,handle, size, newFileName);
#endif
   /*it's not allowed to rename/copy/divide file from one disk to another */
   if(ppartno != new_ppartno){
	   XDEBUG_WARNING_3(0u,"XTVFS::XTVFS_FileDivideWithoutLock: Source and destination file must reside on the same partition.!!! ppartno = %d, new_partno = %d,newFileName = %s ", ppartno,new_ppartno,newFileName);
       return XTVFS_E_ARGUMENT;
   }

	/* Check function argument size : */
	/* 1. Should be !=0 */
	if(!size) {
		return (XTVFS_E_ARGUMENT);
	}

	/* 2. Should be an integer multiply of clusters */
	if(size % GET_SECPALLOC_BY_FILE(pfile)) {
		return (XTVFS_E_ARGUMENT);
	}
	/* Translate size in sectors to size in bytes */
	XI64SetLong(&xsize, 0, size);
	XI64ShiftL(&xsize, &xsize, 9);
	/* 3. Should be less than the file size */
	FinodeGetMaxOffset(pfile->pobj, &max_offset);
	if(XI64GE(&xsize, &max_offset)) {
		return (XTVFS_E_ARGUMENT);
	}
    /* Validate that the new file name is different from the original file name */
	filename = pfile->pobj->finode->fname;
	pc_parsepath(topath, new_file_name, fileext, newFileName);
	dot = strchr(new_file_name, '.');
	if(dot) {
		ext = dot+1;
		*dot = 0;
	}
	dot = strchr(new_file_name, ' ');
	if(dot) {
		*dot = 0;
	}
	pc_str2upper(topath, filename);
	dot = strchr(topath, ' ');
	if(dot) {
		*dot = 0;
	}
	pc_str2upper(fileext, new_file_name);
	if(!strncmp(topath, fileext,8) && !(ext && strncmp(pfile->pobj->finode->fext, ext,3))) {
		XDEBUG_ERROR_2(0u,"SZ@NDS !!!!! XTVFS_FileDivideWithoutLock: filename = %s = newFileName = %s  ", topath, fileext);
		return XTVFS_E_EXIST;
	}
	/* Get Extent file handle */
	stat = GetExtHandle(handle, &extent_handle);
	if(stat) {
		return stat;
	}
	/* If extent handle =0  => the file is a data file. Use DivideDataFile to divide head of data file.
	   If extent handle !=0 => the file is a stream file. Use StreamFileDivide to cut head of stream file. */
	if(!extent_handle) {
		/* translate from sectors to bytes */
		size *= 512;
		/* Divide head of data file, and exit */
		stat = DivideDataFile(handle, size, newFileName, context);
		return stat;
	}
	/* The file is a stream file */
	/* check for sharing violations:
	   the stream can be opened by other handles if they do not point into the chopped area!!! */
#ifdef DEBUG
	XDBG_Printf("XTVFS::XTVFS_FileDivideWithoutLock: checking for sharing violation\n");
#endif
	stat = UpdateStreamHandles(handle, size, XTVFS_ACTION_CHECK);
	if ( stat ) {
		XDEBUG_ERROR_1(0u,"XTVFS::XTVFS_FileDivideWithoutLock encountered sharing violation (stat = 0x%x)!!!!!", stat);
		return stat;
	}

	/* Divide the extent file, and calculate the block number of the last cluster of the 
	   divide block in the stream file*/
	blockno = ExtentFileDevide(extent_handle, size, newFileName, context);
	if(!blockno) {
		return (XTVFS_ERROR);
	}
	/* Divide the head of the stream file */
	stat = StreamFileDivide(pfile, blockno, size, newFileName, context);
	if ( stat ) {
		XDEBUG_ERROR_5(0u,"XTVFS::XTVFS_FileDivideWithoutLock StreamFileDivide failed, blockno = "XSECTOR_FORMAT_STRING", size = %lu, newFileName = %s, context = %d, stat = %d !!!!!",
			blockno, size, newFileName, context, stat);	
		return stat;
	}
#ifdef DEBUG
	XDBG_Printf("\nXTVFS::XTVFS_FileDivideWithoutLock updating PC_FILE descriptors...\n");	
#endif
	/* update PC_FILE */
	stat = UpdateStreamHandles(handle, size, XTVFS_ACTION_UPDATE);
	if (XTVFS_SUCCEED != stat) {
		XDEBUG_ERROR_3(0u,"XTVFS::XTVFS_FileDivideWithoutLock updating PC_FILE descriptors failed, handle = %d, size = %lu, stat = %d !!!!!", 
			handle, size, stat);	
	}
#ifdef DEBUG
	else {
	XDBG_Printf("XTVFS::XTVFS_FileDivideWithoutLock ppartno = %d,new_ppartno = %d, handle = %d, return  = 0x%x \n",ppartno ,new_ppartno,handle, stat);
	}
#endif

	pfile->pobj->finode->DeletedClusters += (unsigned long) (size / g_StreamAllocationUnit) ; 


	return stat;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_FileTruncate"
#undef FTIME_
#define FTIME_ XTVFS_FileTruncate_Time_
XTVFSSTATUS XTVFS_Truncate(char* filename, XI64* size)
{
	unsigned long   FTIME_;
	XTVFSSTATUS     status, statc;
	xtvfsFile       handle;
	xtvfsMode       mode;
	XI64            xsize;
	XI64            xmin_offset;
	unsigned long   div_size;
	long            high;
	int             context;
	XTVFSFileStatus info;
	PC_FILE         *pfile;
	int             ppartno;
#ifndef USE_64DIV
	unsigned long   cluster_size;  /* in sectors */
#else
    XI64            xbytespcluster;
#endif

	static char		tmp_fname[EMAXPATH];

	XDEBUG_DEFINE_FUNC(XTVFS_Truncate);
	XDEBUG_APIENTER_2(0u,"filename=%s,size=%s", filename,XI64ToChar(size)); 

	/* General comments: 
	   =================
		1. The implementation of this function uses many APIs of XTVFS for simplicity. It is assumed 
		    that the additional execution time is negligible, at least for its usage for recovery 
	        after power cut
		2. Since we rename the file, the file must be closed (we check it here as current XTVFS_Rename
		    allows to change the name of the file also when its opened.
		   Since the file is closed, no need to check and update the file pointers (as we do in cut
		    from head or in divide).
		3. For data files, just use SetSizeWithoutLock() which is more efficient implementation.
		4. In the future, this implementation (for stream file) can be modified to use the planned 
		    Garbage Collection API.
	*/
	
	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_Truncate",status); 

	context = GetUserContext();

    /*Get ppartno from path and check validation.Print,set error and jump to exit if error occured */
    GET_PPART_NUMBER_BY_NAME(ppartno,filename,"XTVFS_Truncate",context,status) ;

	In(ppartno)


#ifdef DEBUG
	XDBG_Printf("XTVFS: XTVFS_FileTruncate started, ppartno = %d, filename = %s, new size = %s\n", 
		ppartno,filename, XI64ToChar (size)); 
#endif

	if ( XI64Negative (size) || XI64Equal0 (size) ) {
		XDEBUG_ERROR_3(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, new size is negative or zero (=%s) !!!!!",
			ppartno,filename, XI64ToChar (size));
		status = XTVFS_E_ARGUMENT;
		goto exito;
	}

	/* Get information about the file */
	status = XTVFS_StatExWithoutLock(filename, &info, context);
	if (XTVFS_SUCCEED !=status) {
		XDEBUG_ERROR_3(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, failed to get file info, status = %d !!!!!",
			ppartno,filename, status);
		goto exito;
	}

	/* Calculate the file open mode */
	mode = XFS_MODE_RDWR;
	if (info.private_fattribute & AVFS) {
		/* For stream file */
		mode += XFS_MODE_VFS + XFS_MODE_LOOPING;
	}

	/* Check if the file has another instance opened - if yes, exit with error */
	/* The check is done by openning the file and check the opencount in the finode, and
	    then of course closing the file */
	status = XTVFS_OpenExWithoutLock (filename, mode, 0, &handle, context, 0);
	if (XTVFS_SUCCEED !=status) {
		XDEBUG_ERROR_3(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, failed to check if the file is still opened , status = %d !!!!!",
			ppartno,filename, status);
		goto exito;
	}
	pfile = pc_fd2file(handle, 0);
	if (!pfile) {
		XDEBUG_ERROR_2(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, failed to check if the file is still opened (2)!!!!!", ppartno,filename);
		status = XTVFS_E_HANDLE;
		goto exitoc;
	}
	if ( pfile->pobj->finode->opencount > 1) {
		/* The file is opened by another client - exit with error */
		XDEBUG_ERROR_2(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, file is opened by another client, truncate failed !!!!!", ppartno,filename);
		status = XTVFS_E_ACCESS;
		goto exitoc;
	}

	/* For data file, just call SetSize and exit */
	if ( ! (info.private_fattribute & AVFS) ) {
#ifdef DEBUG
		XDBG_Printf("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, data file, just call SetSize(handle = %d, size = %s)\n",
				ppartno,filename, handle, XI64ToChar (size));
#endif
		/* Use local XI64 varibale, as it seems that SetSize resets it ... */
		XI64Set (&xsize, size);
		status = SetSizeWithoutLock(handle, &xsize);
		if (XTVFS_SUCCEED !=status) {
			XDEBUG_ERROR_5(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, data file, failed to set size, handle = %d, xsize = %s, status = %d !!!!!",
				ppartno,filename, handle, XI64ToChar (&xsize), status);
			goto exitoc;
		}
		status = XTVFS_CloseWithoutLock (handle);
		if ( XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_3(0u,"XTVFS: XTVFS_FileTruncate failed to close the data file, ppartno = %d,filename = %s, status = %d !!!!!",
				ppartno,filename, status);
			goto exito;
		}
#ifdef DEBUG
	XDBG_Printf("XTVFS: XTVFS_FileTruncate finished, data file, ppartno = %d,filename = %s, new size = %s\n", 
		ppartno,filename, XI64ToChar (size)); 
#endif
		goto exito;
	}

	/* ** From here - the file must be stream file ** */
	/* Close the stream file towards the rename action */
	status = XTVFS_CloseWithoutLock (handle);
	if ( XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_2(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, cannot close the file after checking if opened by another client, truncate failed !!!!!", ppartno,filename);
		goto exitoc;
	}

	/* The current implementation uses XTVFS_FileDivide, and therefore the new size
	    must be on cluster boundary */
#ifdef USE_64DIV
	XI64SetLong (&xbytespcluster, 0, info.st_blksize);
	XI64Set (&xsize, size);
	XI64Div (&xsize, size, &xbytespcluster);
	XI64Mul (&xsize, &xsize, &xbytespcluster);
	if ( !XI64Equal (size, &xsize) ) 
#else
	cluster_size = info.st_blksize >> 9;
	XI64ShiftR(&xsize, size, 9);
	XI64GetLong(&xsize, &high, &div_size);
	if((!cluster_size) || (div_size % cluster_size)) 
#endif
	{
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, size = (%s) is not on cluster boundary (cluster size = %ld) !!!!!",
			ppartno,filename, XI64ToChar (size), info.st_blksize);
		status = XTVFS_E_ARGUMENT;
		goto exito;
	}

	/* Validate the new size (actually new absolute offset of the stream file) is between the current
	    maximum offset and minimum offset */
	if ( XI64GE (size, &info.st_size) ) {
		XDBG_Printf ("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, new size (= %s) ",ppartno, filename, XI64ToChar (size));
		XDEBUG_ERROR_1(0u,"of stream file is equal or bigger than the current max offset (= %s) !!!!!", XI64ToChar (&info.st_size)); 
		status = XTVFS_E_ARGUMENT;
		goto exito;
	}
#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, info.st_size = %s\n",
		ppartno,filename, XI64ToChar (&info.st_size));
#endif

	/* Create the temporary file name by changing the last character of the file name to _ */
	strncpy (tmp_fname, filename, EMAXPATH-1);
	tmp_fname[EMAXPATH-1] = '\0';
	tmp_fname[strlen(tmp_fname)-5] = '_';

#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, tmp_fname = %s\n", ppartno,filename, tmp_fname); 
#endif

	/* Rename the file */
	status = XTVFS_RenameExWithoutLock (filename, tmp_fname, context);
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_FileTruncate : XTVFS_RenameExWithoutLock failed, ppartno = %d,filename = %s, tmp_fname = %s, status = %d !!!!!",
			ppartno,filename, tmp_fname, status);
		goto exito;
	}

	/* Open the renamed file towards the divide */
	status = XTVFS_OpenExWithoutLock (tmp_fname, mode , 0, &handle, context, 0);
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, open renamed file %s failed, status = %d !!!!!",
			ppartno,filename, tmp_fname, status);
		goto exito;
	}

	/* Check that new offset is not equal or less than the minimum offset */
	XI64SetLong (&xmin_offset, 0, 0);
	status = XTVFS_GetMinOffsetWithoutLock (handle, &xmin_offset);
	if ( XTVFS_SUCCEED != status ) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, stream file, XTVFS_GetMinOffset failed, handle = %d, status = %d !!!!!",
			ppartno,filename, handle, status);
		goto exitoc;
	}
#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, stream file, min_offset = %s\n",
		ppartno,filename, XI64ToChar (&xmin_offset));
#endif
	if ( !XI64GR (size, &xmin_offset) ) {
		XDBG_Printf ("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, stream file, new size = (%s) <= ",
			ppartno,filename, XI64ToChar (size));
		XDEBUG_ERROR_1(0u,"min_offset (=%s) !!!!!", XI64ToChar (&xmin_offset));
		status = XTVFS_E_ARGUMENT;
		goto exitoc;
	}

	/* Calculate the divide point:
	   1. Calc the actual size of the file.
	   2. Convert to number of sectors */
	XI64Sub (&xsize, size, &xmin_offset);
	XI64ShiftR (&xsize, &xsize, LOG_SECTOR_SIZE);
	XI64GetLong (&xsize, &high, &div_size);
	if ( high ) {
		XDBG_Printf ("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, failed converting divide point to number of sectors, size = %s ",
			ppartno,filename, XI64ToChar (&xsize));
		XDEBUG_ERROR_2 (0u, "high = %ld (!=0 !!!!!), div_size = %lu !!!!!", high, div_size);
		status = XTVFS_E_ARGUMENT;
		goto exitoc;
	}
#ifdef DEBUG
		XDBG_Printf ("XTVFS: XTVFS_FileTruncate : ppartno = %d,filename = %s, divide point = %u sectors\n", 
			ppartno,filename, div_size);
#endif

	/* Divide the file */
	status = XTVFS_FileDivideWithoutLock (handle, div_size, filename);
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_5(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d, filename = %s, file divide failed, handle = %d, div_size = %ld, status = %d !!!!!",
			ppartno,filename, handle, div_size, status);
		goto exitoc;
	}

	/* Close the file and delete what is left from it */
	status = XTVFS_CloseWithoutLock (handle);
	if ( XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d, filename = %s,  failed to close the file, handle = %d, status = %d !!!!!",
			ppartno,filename, handle, status);
		goto exito;
	}
	status = XTVFS_DeleteExWithoutLock (tmp_fname , context);
	if ( XTVFS_SUCCEED != status ) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_FileTruncate : ppartno = %d, filename = %s, failed to delete %s, status = %d  !!!!!",
			ppartno,filename, tmp_fname, status);
		goto exito;
	}
#ifdef DEBUG
	XDBG_Printf("XTVFS: XTVFS_FileTruncate finished, ppartno = %d, filename = %s, new size = %s\n", 
		ppartno,filename, XI64ToChar (size)); 
#endif
	goto exito;

exitoc:
	/* Use different variable for status to keep the error in status */	
	statc = XTVFS_CloseWithoutLock (handle);
	if ( XTVFS_SUCCEED != statc) {
		XDEBUG_ERROR_3(0u,"XTVFS: XTVFS_FileTruncate failed to close the file, ppartno = %d, filename = %s, statc = %d !!!!!",
			ppartno,filename, statc);
	}

exito:
	Out(ppartno,FNAME_,  FTIME_);

exit:
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status);
	set_errno(status);
	return status;
}

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_Seek"
#undef FTIME_
#define FTIME_ XTVFS_Seek_Time_

XTVFSSTATUS XTVFS_Seek(xtvfsFile handle, XI64* offset, XFS_SEEK_MODE origin, XI64* newOffset)
{
	unsigned long FTIME_;
	XI64	      off;
	XTVFSSTATUS   status;
	PC_FILE*      pfile;
    int           ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_Seek); 
	XDEBUG_APIENTER_4(0u,"handle=%d,offset=%s,origin=0x%x,newOffset=%p", handle,XI64ToChar(offset),origin,newOffset); 
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_Seek")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_Seek")

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS XTVFS_Seek: handle = %d, offset = %s, origin = %d \n",handle, XI64ToChar(offset), origin);
#endif
	In(ppartno)
	/* If offset = 0, make it pointer to XI64 data which equals to zero */
	if(!offset) {
		offset = &off;
		XI64SetLong(&off, 0, 0);
	}


	if (!pfile->ext_file_mem_handle ) {
		/* Not legit handle (po_lseek will return an error) or not stream file. Move the file pointer */
	    status = po_lseek(handle,offset,origin, newOffset);
		if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_4(0u,"OB@NDS : XTVFS_Seek : DataSeek failed, handle = %d, offset = %s, origin = %d, status = %d !!!!!",
					handle, XI64ToChar(offset), origin, status);
		}
	} 
	else {
				/* Stream file */ 
#ifdef DEBUG
		XDBG_Printf ("OB@NDS: XTVFS_Seek : Stream seek, handle = %d, offset = %s, origin = %d \n",handle, XI64ToChar(offset), origin);
#endif
		/* ok to seek */
			status = StreamSeek(handle, offset, origin, newOffset, 1);
		if (XTVFS_SUCCEED != status) {
			XDEBUG_ERROR_4(0u,"OB@NDS : XTVFS_Seek : StreamSeek failed, handle = %d, offset = %s, origin = %d, status = %d !!!!!",
				handle, XI64ToChar(offset), origin, status);
		}
	}

    /*Set fptr_range to 0 indicating that current cluster is used and should not be cut only
	  if the seek has succeeded (since if not, the file pointer is still in the previous location and
	  should be remain with the previous range)*/
    if(XTVFS_SUCCEED == status){
        pfile->fptr_range = 0 ;
    }

#ifdef XTVFS_FULL_DEBUG
	if(!status) {
		/* Errors were printed already above ... */
		XDBG_Printf("SZ@NDS XTVFS_Seek: succeeded, handle = %d \n", handle);
	}
#endif
	/* don't call Out because nothing changed in on disk data and we don't need flush after seek */
	OutOptionalFlush(ppartno,FNAME_,  FTIME_, FALSE);

	XDEBUG_APIENTER_2(0u,"status=0x%x, *newOffset=%s",status, ((NULL != newOffset)? XI64ToChar(newOffset):"N/A")); 
	set_errno(status);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_Close"
#undef FTIME_
#define FTIME_ XTVFS_Close_Time_
XTVFSSTATUS XTVFS_CloseEx(xtvfsFile handle, unsigned long *pblocks)
{
	unsigned long   FTIME_ = XtvCurrentTime();
	XTVFSSTATUS     status = XTVFS_ERROR;
	int             ppartno = -1 ;
	int				semTaken = FALSE ; 
    PC_FILE         *pfile = 0;
	
	XDEBUG_DEFINE_FUNC(XTVFS_Close) ; 
	XDEBUG_APIENTER_1(0u,"handle=%d", handle) ; 

	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	if(!XtvFsInitialised()) {
		XERR_RAISE(status, XTVFS_E_INIT) ; 
	}

   /*Get ppartno from handle and check validation.Print,set error and jump to exit if error occured */
	pfile = pc_fd2file_ignore_zombie(handle, 0) ;
	if ( NULL == pfile ) {
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	if (FALSE == pc_fd_is_zombie(handle)) {
		ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);
		In(ppartno) 
		semTaken = TRUE ; 
	}
	/*PLOG */
#ifdef XTVSER_FEATURE_PMON_ON
	PMON_PERF_XTVFSMON_CLOSE(handle)
#endif
	status = XTVFS_CloseWithoutLockEx (handle, pblocks);
	XERR_GO (XTVFS_SUCCEED == status) ; 

	status = XTVFS_SUCCEED ; 
	
XDEBUG_EXIT_POINT 
	if (TRUE == semTaken) {
		Out(ppartno,FNAME_,FTIME_);
	}

	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	set_errno(status);
	return status;
}

XTVFSSTATUS XTVFS_Close(xtvfsFile handle)
{
	return XTVFS_CloseEx(handle, 0);
}

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
static XTVFSSTATUS XTVFS_CloseWithoutLockEx(xtvfsFile handle, unsigned long *pblocks)
{
	
	XTVFSSTATUS		stat = XTVFS_ERROR;
	int				ppartno = -1;
	char			file_name[15];
	PC_FILE			*pfile = 0;
	XI64			maxOffset, size_from_extent;

	XDEBUG_DEFINE_FUNC(XTVFS_CloseWithoutLock);

	XDEBUG_LOW_REPORT_1(0u,"XTVFS_CloseWithoutLock started, handle = %d" , handle);

	/*Get PC_FILE and check handle validity and related ppartno validity*/
	pfile = pc_fd2file_ignore_zombie(handle, 0);                   
	if (NULL == pfile) {
		set_errno(XTVFS_E_ARGUMENT);                        
		XERR_RAISE(stat,XTVFS_E_ARGUMENT); 
	}
	if (FALSE == pc_fd_is_zombie(handle)) {
		ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);      
		CHECK_PPART_NUMBER(ppartno,"XTVFS_CloseWithoutLock",XTVFS_E_ARGUMENT);
	}
	/*Set the size of the file according to fsize.Thus,we're setting the size in FAT,finode and extent to the same size
	  and avoiding the problems might occur in reboot when these three elemnts don't match*/
	if( (FALSE == pc_fd_is_zombie(handle)) && (IsLastWriteHandle(handle))){
		stat = XtvfsSetSizeBeforeClose(handle);
		if(XTVFS_SUCCEED != stat){
			/*Don't return error, but let the close process continue because the open will fix this*/
			XDEBUG_WARNING_1(0u," HANDLE = %d, XtvfsSetSizeBeforeClose has failed", handle);
		} else if(pblocks) {
			*pblocks = GetAllocatedBlocks(pfile);
		}
#ifdef DEBUG		
		if (pfile->pobj->finode->fattribute & AVFS){
			stat = FatChainExtentCompare(handle, 0);
			if(XTVFS_SUCCEED != stat){
				stat = FatChainExtentCompare(handle, 1);
				XDEBUG_ERROR_0(0u, "FAT - Extent inconsistent");
			}
		}
#endif		
	}
	/*print file size - actual and allocated size */

	if (pfile->pobj && pfile->pobj->finode)
	{
		pc_mfile(file_name, pfile->pobj->finode->fname, pfile->pobj->finode->fext);

		if (pfile->pobj->finode->fattribute & AVFS)
		{
			FinodeGetMaxOffset(pfile->pobj, &maxOffset);
			GetMaxOffset(pfile, &size_from_extent, 0);
		}

		XDEBUG_LOW_REPORT_3(0u,"closing file %s , actual size is (fsize): %s , allocated size is(alloced_size): %s",file_name,
			XI64ToChar(&(pfile->pobj->finode->fsize)),XI64ToChar1(&(pfile->pobj->finode->alloced_size)));
		if (pfile->pobj->finode->fattribute & AVFS)
		{
			XDEBUG_LOW_REPORT_2(0u,"finode maxoffset (fsize + deleted clusters): %s , maxoffset from extent file (alloced_size + deleted clusters): %s",
				XI64ToChar(&maxOffset), XI64ToChar1(&size_from_extent));
		}
	}
	/* Extent file close (if the file is a data file, nothing will be done) */
	ExtClose(handle);
	/* Close the file */
	stat = po_close(handle);
	PRINT_OR_XERR_GO_NO_DISK(!stat);
	/* Flush the FAT and all files to the disk */
	if (FALSE == pc_fd_is_zombie(handle)) {
		stat = po_flush_partition(ppartno);
		PRINT_OR_XERR_GO_NO_DISK(!stat);
	}
	stat = XTVFS_SUCCEED ;

XDEBUG_EXIT_POINT 

	if (!stat) {
		XDEBUG_LOW_REPORT_1(0u, "XTVFS_CloseWithoutLock %d ended Succesfully", handle);
	} 
	else {
		XDEBUG_WARNING_2(0u, "XTVFS_CloseWithoutLock %d stat = 0x%x", handle, stat);
	}
	return stat ; 
}

XTVFSSTATUS XTVFS_CloseWithoutLock(xtvfsFile handle)
{
	return XTVFS_CloseWithoutLockEx(handle, 0);
}

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_Flush"
#undef FTIME_
#define FTIME_ XTVFS_Flush_Time_

XTVFSSTATUS XTVFS_Flush(xtvfsFile handle)
{
	unsigned long FTIME_, current_time;
	XTVFSSTATUS   status = XTVFS_ERROR;
    int           ppartno;
    PC_FILE       *pfile = 0;	

	XDEBUG_DEFINE_FUNC(XTVFS_Flush);
	
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_Flush")
    /*-1 says flush all*/
	if(-1 == handle){
		/* Loop on all partitions and flush */
		for (ppartno=0; ppartno<MAX_NUM_PHYS_PARTS; ppartno++){
			if (IsUsedPpartno(ppartno) && IsXtvfsWorking(ppartno)){
				XDEBUG_LOW_REPORT_1(0u, "flush ppartno=%d", ppartno); 
				In(ppartno);
				/* Flush the file to disk */
				status = po_flush_partition(ppartno);
				Out(ppartno,FNAME_,  FTIME_);
#ifdef __KERNEL__
				if(XTVFS_SUCCEED == status){
					XtvfsFlushPageCache(ppartno);
				}
#endif
			}
		}
		current_time = XtvCurrentTime();
		if(s_PreviousFlushTime && (current_time > s_PreviousFlushTime)){
			SetXtvfsFlushInterval(current_time - s_PreviousFlushTime);	/* for /proc/xtvfs */
		} 
		s_PreviousFlushTime = current_time;
	}
    else if(handle >= 0){ /* Try to extract ppartno and PC_FILE from handle*/
		/*Get PC_FILE and check handle validity and related ppartno validity*/
		CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_Flush")
		In(ppartno)
		/* Flush the file to disk */
		status = po_flush(handle);
		Out(ppartno,FNAME_,  FTIME_);
	}
	else{
		XDBG_Printf(" XTVFS::XTVFS_Flush Wrong parameter handle = %d\n", handle);
        status = XTVFS_E_ARGUMENT;
	}
	set_errno(status);
	return status;
}

/*
	Calls XTVFS_Flush(-1) if from previous call elapsed more than MaxFlushPeriod msec.
	Return max time till next call.  
*/
unsigned long XtvfsTimeConditionedFlush()
{	
	unsigned long passedTime, flush_period = GetMaxFlushPeriod();
	XDEBUG_DEFINE_FUNC(XtvfsTimeConditionedFlush);
	if (timePassed (s_PreviousFlushTime, flush_period, &passedTime)){
		XTVFS_Flush(-1);
		passedTime = 0;
	}
	return flush_period - passedTime;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_Delete(char *fileName)
{
	int context = GetUserContext();
	XTVFSSTATUS status ;
	status = XTVFS_DeleteEx(fileName, context);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_DeleteEx"
#undef FTIME_
#define FTIME_ XTVFS_DeleteEx_Time_
XTVFSSTATUS XTVFS_DeleteEx(char *fileName, int context)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status = XTVFS_ERROR;
    int           ppartno = MAX_NUM_PHYS_PARTS;
	XDEBUG_DEFINE_FUNC(XTVFS_DeleteEx); 
	XDEBUG_APIENTER_2(0u,"filename=%s,context=%d", fileName,context); 
    
	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	XERR_CHECK_RAISE(XtvFsInitialised(),status, XTVFS_E_INIT); 

    /*Get ppartno from path and check validation.Print,set error and jump to exit if error occured */
	if (!pc_parseppart( &ppartno, fileName, context)) {  
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}
	if(!IS_OPEN_PPART(ppartno)){   		  
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}

	In(ppartno)
	status = XTVFS_DeleteExWithoutLock (fileName, context);
	Out(ppartno,FNAME_,  FTIME_);
	XERR_GO(XTVFS_SUCCEED == status || XTVFS_E_NOENT == status); 
	XERR_GO_S(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_1(0u,"status=0x%x", status); 
	SetContextErr(context, status);
	return status;
}
/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
XTVFSSTATUS XTVFS_DeleteExWithoutLock(char *fileName, int context)
{
	XTVFSSTATUS    status = XTVFS_ERROR;
    int            ppartno;
    unsigned char  attrib = 0;
	STAT		   file_stat;
	XDEBUG_DEFINE_FUNC(XTVFS_DeleteExWithoutLock) ;

    /*Get ppartno from  file name and check validation */
	if (!pc_parseppart( &ppartno, fileName, context)){  
		XERR_RAISE(status, XTVFS_E_ARGUMENT); 
	}
   
	/* Get attributes of the file. It checks that the file exist, and also give us information
	   whether the file is a data file or a stream file */
	status = pc_get_attributes(fileName,&attrib, context);
	XERR_GO(XTVFS_SUCCEED == status || XTVFS_E_NOENT == status); 
	XERR_GO_S(XTVFS_SUCCEED == status); 

	/* check if file is used */
	status = pc_stat(fileName, &file_stat, context);
	if(file_stat.st_opencount > 0){
		status = MarkFileForDeletion(fileName, context);
		XERR_GO (XTVFS_SUCCEED == status) ;
	} else {
		/* Delete the file */
		status = pc_unlink(fileName, context);
		XERR_GO (XTVFS_SUCCEED == status) ;
		/* If the file was a stream file, delete also the extent file */
		if(attrib & AVFS) {
			ExtentFileDelete(fileName, context);
		}
	}
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	return status;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_Rename(char *oldFileName,char *newFileName)
{
	int         context;
	XTVFSSTATUS status;
#ifdef ENABLE_ANDROID_SUPPORT
	return X_OK;
#endif
	context = GetUserContext();
	status = XTVFS_RenameEx(oldFileName, newFileName, context);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_RenameEx"
#undef FTIME_
#define FTIME_ XTVFS_RenameEx_Time_
XTVFSSTATUS XTVFS_RenameEx(char *oldFileName,char *newFileName, int context)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status = XTVFS_ERROR;
    int           ppartno = MAX_NUM_PHYS_PARTS;
    XDEBUG_DEFINE_FUNC(XTVFS_RenameEx); 
	XDEBUG_APIENTER_3(0u,"oldFileName=%s,newFileName=%s,context=%d",oldFileName,newFileName,context); 
	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_RenameEx",status); 

    /*Get ppartno from path and check validation.Print,set error and jump to exit if error occured */
    GET_PPART_NUMBER_BY_NAME(ppartno,oldFileName,"XTVFS_RenameEx",context,status) ;

	In(ppartno)
	status = XTVFS_RenameExWithoutLock (oldFileName, newFileName, context);
	Out(ppartno,FNAME_,  FTIME_);
	XERR_GO(XTVFS_SUCCEED == status); 
	status = XTVFS_SUCCEED; 
exit:
XDEBUG_EXIT_POINT
	SetContextErr(context, status);
	return status;
}
/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
XTVFSSTATUS XTVFS_RenameExWithoutLock(char *oldFileName,char *newFileName, int context)
{
	XDEBUG_DEFINE_FUNC(XTVFS_RenameExWithoutLock) /* automatically added */ 
	
	XTVFSSTATUS   stat;
    int           ppartno;
    int           new_ppartno;


    /*Get ppartno from old file name and check validation */
    CHECK_PPART_LETTER(ppartno,oldFileName,context,"XTVFS_RenameExWithoutLock") 
    /*Get new ppartno from new file name and check validation */
    CHECK_PPART_LETTER(new_ppartno,newFileName,context,"XTVFS_RenameExWithoutLock") 
   /*it's not allowed to rename/copy file from one partition to another */
   if(ppartno != new_ppartno){
	   XDEBUG_WARNING_4(0u,"XTVFS::XTVFS_RenameExWithoutLock: Source and destination file must reside on the same partition.!!! ppartno = %d, new_partno = %d,oldFileName = %s,newFileName = %s ", ppartno,new_ppartno,oldFileName,newFileName);
       return XTVFS_E_ARGUMENT;
   }
   
#ifndef VFAT
	/* Validate the routine arguments : */
	/* 1. Validate the file old name */
	if(!valid_sfn(oldFileName)) {
		XDBG_Printf("XTVFS::XTVFS_RenameExWithoutLock wrong short oldFileName (!8.3) %s \n",oldFileName);
		return XTVFS_E_ARGUMENT;
	}
	/* 2. Validate the file new name */
	if(!valid_sfn(newFileName)) {
		XDBG_Printf("XTVFS::XTVFS_RenameExWithoutLock wrong short newFileName (!8.3) %s \n",newFileName);
		return XTVFS_E_ARGUMENT;
	}
#endif /* VFAT */
	/* Rename the file */
	stat = pc_mv(oldFileName,newFileName, context);
	return stat;
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_stat(char *filename,XTVFSFileStatus *info)
{
	XTVFSSTATUS	status;
	int	        context;

	context = GetUserContext();
	status = XTVFS_StatEx(filename, info, context);
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_StatEx"
#undef FTIME_
#define FTIME_ XTVFS_StatEx_Time_
XTVFSSTATUS XTVFS_StatEx(char *filename,XTVFSFileStatus *info, int context) 
{
	unsigned long FTIME_;
	XTVFSSTATUS   status=XTVFS_ERROR;
    int           ppartno = MAX_NUM_PHYS_PARTS;
    XDEBUG_DEFINE_FUNC(XTVFS_StatEx); 
	XDEBUG_EAPIENTER_2(0u,"filename=%s,info=%p", filename,info); 
	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_StatEx",status); 

    /*Get ppartno from path and check validation.Print,set error and jump to exit if error occured */
    GET_PPART_NUMBER_BY_NAME(ppartno,filename,"XTVFS_StatEx",context,status) ;

	In(ppartno)
	status = XTVFS_StatExWithoutLock (filename, info, context);
	Out(ppartno,FNAME_,  FTIME_);
	XERR_CHECK_RAISE(XTVFS_SUCCEED == status || XTVFS_E_NOENT == status,status,XTVFS_ERROR); 
	XERR_CHECK_RAISE_S(XTVFS_SUCCEED == status,status,XTVFS_ERROR); 
	status = XTVFS_SUCCEED; 
exit:
XDEBUG_EXIT_POINT
	XDEBUG_EAPIEXIT_6(0u,"status=0x%x,st_size=%s,st_blocks=%lu,st_blksize=%ld,st_x_mtime.date=%d,st_x_mtime.time=%d",status,XI64ToChar(&info->st_size),info->st_blocks,info->st_blksize,info->st_x_mtime.date,info->st_x_mtime.time); 
	SetContextErr(context, status);
	return status;
}

/*---------------------------------------------------------------------------*/
void XtvfsCalculateTotalWrittenBytes(int ppartno, XI64* maxOffsetFromExtent, 
						XI64* fsize, XI64* totalWrittenBytes)
/*!<
  \Description: Calculates total Written Bytes by maxOffset From Extent file and total Written Bytes
  \Parameters: 
      \- ppartno :  in : Partition number
      \- maxOffsetFromExtent : in : maxOffset From Extent file, equal to total 
					Written Bytes, rounded up to multiple of 
					cluster or sector(legacy) size
      \- fsize : in : fsize . equal to total Written Bytes - deleted clusters size
      \- totalWrittenBytes : out : total Written Bytes
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	LPARTITION*   plpart;
	XI64		deleted_clusters_size, max_offset_rounded_up_cluster_size,
				fsize_rounded_up_cluster_size;
	XDEBUG_DEFINE_FUNC(XtvfsCalculateTotalWrittenBytes);
				
	/* for legacy files size_from_extent could be aligned only to sector. round it to up cluster size*/
	plpart = pc_prtno2prt(ppartno, STREAM_PARTITION, FALSE);
	XDEBUG_ASSERT( plpart != 0 );

	RoundBytesToClusterSize(plpart, &max_offset_rounded_up_cluster_size, maxOffsetFromExtent, 1);
	
	/* round fsize up to cluster size */
	RoundBytesToClusterSize(plpart, &fsize_rounded_up_cluster_size, fsize, 1);
	
	XI64Sub(&deleted_clusters_size, &max_offset_rounded_up_cluster_size, &fsize_rounded_up_cluster_size);
	XI64Add(totalWrittenBytes, &deleted_clusters_size, fsize);
}

/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
XTVFSSTATUS XTVFS_StatExWithoutLock(char *filename,XTVFSFileStatus *info, int context)
{
	int           tempreturn;
	STAT          pstat;
	XTVFSSTATUS   status = XTVFS_ERROR;
    int           ppartno;
	XI64		  size_from_extent;
	XDEBUG_DEFINE_FUNC(XTVFS_StatExWithoutLock); 
	XDEBUG_LOW_REPORT_3(0u, "Enter: filename=%s, info=%p, context=%d", filename,info, context); 

    /*Get ppartno from file name and check validation */
	if (!pc_parseppart( &ppartno, filename, context)){  
		XERR_RAISE(status,XTVFS_E_ARGUMENT); 
	}
#ifndef VFAT
	/* Validate routine argument filename */
	if(!valid_sfn(filename))
	{
		XERR_RAISE(status,XTVFS_E_ARGUMENT); 
	}
#endif /* VFAT */
	/* Get file statistics */
	tempreturn=pc_stat(filename,&pstat, context);
	XERR_CHECK_RAISE(XTVFS_SUCCEED == tempreturn || XTVFS_E_NOENT == tempreturn, status, XTVFS_ERROR) ;
	XERR_CHECK_RAISE_S(XTVFS_SUCCEED == tempreturn, status, XTVFS_E_NOENT) ;

	/* Does get file statistics succeed ? */
	/* Yes. If the file is a not opened stream file, get the file size (original size before any cut 
	or divide actions) from the extent file */
	if((pstat.fattribute & AVFS) && (pstat.st_opencount == 0)) {
		status = GetSizeFromExtentFile(filename, &size_from_extent,  context);
		XERR_GO(XTVFS_SUCCEED == status);

		XtvfsCalculateTotalWrittenBytes(ppartno, &size_from_extent, 
									&pstat.st_size, &pstat.st_size);
	}
	/* Copy the statistics to the return parameter */
	memcpy(info, &pstat, sizeof(XTVFSFileStatus));
	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if (XTVFS_SUCCEED != status) {
		pc_memfill(info, sizeof(XTVFSFileStatus),0);
	}
	XDEBUG_LOW_REPORT_1(0u, "status=0x%x",status); 
	return status;
}

/*===========================================================================*/
XTVFSSTATUS XTVFS_GetSafeOffset(char *filename,XI64* safeOffset)
{
	XTVFSSTATUS	status;
	int	        context;
	XDEBUG_DEFINE_FUNC(XTVFS_GetSafeOffset); 
	XDEBUG_APIENTER_2(0u,"filename=%s,safeOffset=%p",filename,safeOffset); 
	context = GetUserContext();
	status = XTVFS_GetSafeOffsetEx(filename, safeOffset, context);
	XDEBUG_APIEXIT_2(0u,"status=0x%x,safeoffset=%s",status,XI64ToChar(safeOffset)); 
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetSafeOffsetEx"
#undef FTIME_
#define FTIME_ XTVFS_GetSafeOffsetEx_Time_

#define SAFE_GAP    2 /* Stream clusters */

XTVFSSTATUS XTVFS_GetSafeOffsetEx(char *filename,XI64* safeOffset, int context)
{
	unsigned long   FTIME_;
	XTVFSSTATUS     status = XTVFS_SUCCEED, statc;
	xtvfsFile       handle;
	XTVFSFileStatus info;
	XI64            xmin_offset, xmax_offset, xmax_safe_offset; 
    int             ppartno;
	XDEBUG_DEFINE_FUNC(XTVFS_GetSafeOffsetEx); 
	XDEBUG_APIENTER_3(0u,"filename=%s,safeOffset=%p,context=%d",filename,safeOffset,context); 

	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_GetSafeOffsetEx",status); 

    /*Get ppartno from path and check validation */
    CHECK_PPART_LETTER(ppartno,filename,context,"XTVFS_OpenEx") 
	/*Check that ppartno indicates an initialized physical partition*/
    CHECK_PPART_INIT("XTVFS_OpenEx",ppartno)

	In(ppartno)

#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_GetSafeOffsetEx started, ppartno = %d,filename = %s, context = %d\n",
		ppartno,filename, context);
#endif

	/* If supplied pointer is null, exit with error */
	if (!safeOffset) {
		XDEBUG_ERROR_2(0u,"XTVFS: XTVFS_GetSafeOffsetEx: ppartno = %d,filename = %s, invalid safeOffset !!!!!",
			ppartno,filename);
		status = XTVFS_E_ARGUMENT;
		goto exito;
	}
	XI64SetLong (safeOffset, 0, 0);

	/* Get information about the file */
	status = XTVFS_StatExWithoutLock (filename, &info, context);
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_GetSafeOffsetEx: XTVFS_StatExWithoutLock failed, ppartno = %d, filename = %s, context = %d, status = %d !!!!!",
			ppartno,filename, context, status);
		goto exito;
	}
	
	/* Check that it is a stream file */
	if ( !(info.private_fattribute & AVFS) ) {
		/* Not a stream file, exit with error */
		XDEBUG_ERROR_2(0u,"XTVFS: XTVFS_GetSafeOffsetEx: ppartno = %d, filename = %s not a stream file !!!!!", ppartno,filename);
		status = XTVFS_E_ARGUMENT;
		goto exito;
	}

	/* Get max offset of the stream file */
	XI64Set (&xmax_offset, &info.st_size);
#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_GetSafeOffsetEx: ppartno = %d, filename = %s, max offset = %s\n", 
		ppartno,filename, XI64ToChar (&xmax_offset));
#endif

	/* Get min offset of the stream file */
	status = XTVFS_OpenExWithoutLock (filename, XFS_MODE_VFS + XFS_MODE_READ + XFS_MODE_RD_ONLY, 0, &handle, context, 0);
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_3(0u,"XTVFS: XTVFS_GetSafeOffsetEx: cannot open the file, ppartno = %d, filename = %s, status = %d !!!!!", 
			ppartno,filename, status);
		goto exito;
	}
	status = XTVFS_GetMinOffsetWithoutLock (handle, &xmin_offset); 
	if (XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_3(0u,"XTVFS: XTVFS_GetSafeOffsetEx: XTVFS_GetMinOffsetWithoutLock failed, ppartno = %d, filename = %s, status = %d !!!!!", 
			ppartno,filename, status);
		goto exitoc;
	}
#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_GetSafeOffsetEx: ppartno = %d, filename = %s, min offset = %s\n", 
		ppartno,filename, XI64ToChar (&xmin_offset));
#endif

	/* Check that (max_offset - safe_gap) is still bigger than the min offset */
	XI64SetLong (&xmax_safe_offset, 0, 2*info.st_blksize);
	/* XI64 is singed, so in case the safe offset is smaller than max_offset it will
	    be negative number and will be smaller than the min offset */
	XI64Sub (&xmax_safe_offset, &xmax_offset, &xmax_safe_offset);
	if ( ! XI64GR (&xmax_safe_offset, &xmin_offset) ) {
		/* max_offset-safe_gap < min_offset !!!, exit with error */
		XDEBUG_WARNING_3(0u,"XTVFS: XTVFS_GetSafeOffsetEx: max_safe_offset is less than min_offset !!!, ppartno = %d, filename = %s, max_offset = %s ,",
			ppartno,filename, XI64ToChar (&xmax_offset));
		XDBG_Printf ("max_safe_offset = %s ,", XI64ToChar (&xmax_safe_offset));
		XDEBUG_WARNING_1(0u,"min_offset = %s !!!", XI64ToChar (&xmin_offset));
		status = XTVFS_E_BOF; /* Meaning the file is too small */
		goto exitoc;
	}

	XI64Set (safeOffset, &xmax_safe_offset);

#ifdef DEBUG
	XDBG_Printf ("XTVFS: XTVFS_GetSafeOffsetEx finished, ppartno = %d, filename = %s, context = %d, safeOffset = %s\n",
		ppartno,filename, context, XI64ToChar (safeOffset));
#endif
	status = XTVFS_CloseWithoutLock (handle);
	if ( XTVFS_SUCCEED != status) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_GetSafeOffsetEx failed to close the file, ppartno = %d, filename = %s, context = %d, status = %d !!!!!",
			ppartno,filename, context, status);
	}
	goto exito;

exitoc:
	/* Keep the status in different variable in order to keep the error in status */
	statc = XTVFS_CloseWithoutLock (handle);
	if ( XTVFS_SUCCEED != statc) {
		XDEBUG_ERROR_4(0u,"XTVFS: XTVFS_GetSafeOffsetEx failed to close the file, ppartno = %d,filename = %s, context = %d, statc = %d !!!!!",
			ppartno,filename, context, statc);
	}

exito:
	Out(ppartno,FNAME_,  FTIME_);

exit:
	XDEBUG_APIEXIT_2(0u,"status=0x%x,safeoffset=%s",status,XI64ToChar(safeOffset)); 
	SetContextErr(context, status);
	return status;
}

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetMinOffset"
#undef FTIME_
#define FTIME_ XTVFS_GetMinOffset_Time_
XTVFSSTATUS XTVFS_GetMinOffset(xtvfsFile handle, XI64* pnumbytes)
{
	unsigned long FTIME_;
	XTVFSSTATUS   status;
	int           ppartno;
    PC_FILE       *pfile = 0;

	XDEBUG_DEFINE_FUNC(XTVFS_GetMinOffset);
	XDEBUG_APIENTER_2(0u, "handle=%d,pnumbytes=%p", handle,pnumbytes); 

	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_GetMinOffset",status); 

   /*Get ppartno from handle and check validation.Print,set error and jump to exit if error occured */
    GET_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_GetMinOffset",status)
	/*Check the zombie state.Handle cannot be used since the disk was physically extracted*/     
    XERR_CHECK_RAISE(!pfile->is_zombie, status, XTVFS_E_ZOMBIE);

	In(ppartno)

	status = XTVFS_GetMinOffsetWithoutLock (handle, pnumbytes);

	Out(ppartno,FNAME_,  FTIME_);
XDEBUG_EXIT_POINT
 exit:
	XDEBUG_APIEXIT_2(0u, "status=0x%x,pnumbytes=%s", status,XI64ToChar(pnumbytes)); 
	set_errno(status);
	return status;
}
/*- - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - - -*/
XTVFSSTATUS XTVFS_GetMinOffsetWithoutLock(xtvfsFile handle, XI64* pnumbytes)
{	XTVFSSTATUS   ret = XTVFS_SUCCEED;
	int	          ext_handle;
	unsigned long lba_offset;
	PC_FILE       *pfile;
    int           ppartno;

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_GetMinOffset")

	/* Get the extent file handle */
	ret = GetExtHandle(handle, &ext_handle);
	/* Get the minimal offset of the file from the extent data */
	lba_offset = ExtentGetMinOffset(ext_handle);
	/* Translate the minimal sectors in sectors to offset in bytes */
	XI64SetLong(pnumbytes, 0, lba_offset);
	XI64ShiftL(pnumbytes, pnumbytes, 9);
	return ret;
}
/*===========================================================================*/
/* unite it with GetMinOffset !!! */
/*---------------------------------------------------------------------------*/
#undef FNAME_
#define FNAME_ "XTVFS_GetMaxOffset"
#undef FTIME_
#define FTIME_ XTVFS_GetMaxOffset##_Time_
XTVFSSTATUS XTVFS_GetMaxOffset(xtvfsFile handle, XI64* pnumbytes)
{
	unsigned long FTIME_;
	int				ppartno;
	PC_FILE       *pfile;
	XTVFSSTATUS   status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(XTVFS_GetMaxOffset); 
	XDEBUG_APIENTER_2(0u,"handle=%d,pnumbytes=%p", handle,pnumbytes); 
    /* If XTVFS is not initialized yet. exit with error */
    CHECK_XTVFS_INIT("XTVFS_GetMaxOffset");
    /* Get file structure pointer */
	pfile = pc_fd2file(handle, 0);
	XERR_CHECK_RAISE(NULL != pfile,status,XTVFS_E_HANDLE); 
	if(!pfile->pobj || !pfile->pobj->plpart || !pfile->pobj->plpart->phpart){
		XERR_RAISE(status,XTVFS_ERROR); 
	}
	ppartno = pfile->pobj->plpart->phpart->ppart_number;
	In(ppartno)

	FinodeGetMaxOffset(pfile->pobj, pnumbytes);

	Out(ppartno, FNAME_,  FTIME_);
	status = XTVFS_SUCCEED; 
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"status=0x%x, *pnumbytes=%s",status, XI64ToChar(pnumbytes)); 
	set_errno(status);
	return status;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetMaxOffset(PC_FILE* pfile, XI64* pnumbytes, int b_read)
/*!<
  \Description: Calculates max file offset, based on:
  1. pfile->pobj->finode->fsize is number of file bytes on disk,
  2. Extent file has max offset rounded up to sector size
  \Parameters: 
      \- pfile :		in: PC_FILE*
      \- ext_handle :	in: extent file handle
      \- pnumbytes :	out: Max offset
      \- b_read: in : if 1 - according to fsize, for read; 
                         0 - according to extent table, rounded up to cluster size, for write
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	unsigned long 	cl_max_offset = 0;
	  if(b_read || (pfile->ext_file_mem_handle == 0)){
		  FinodeGetMaxOffset(pfile->pobj, pnumbytes);
	  } else { 
		/* Get the max offset of the file from the extent data (with cluster resolution)*/
		  cl_max_offset = ExtentClGetMaxOffset(pfile->ext_file_mem_handle);
		  /* Translate the max sectors in sectors to offset in bytes with cluster resolution*/
		  Cluster2BytesClusterStreamOfset(cl_max_offset, pnumbytes);
	  }
#ifdef DEBUG
	  XDBG_Printf ("XTVFS: GetMaxOffset :  b_read = %d, numbytes = %s  \n", b_read, XI64ToChar(pnumbytes));
#endif
	  return XTVFS_SUCCEED;
}


/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetFreeContiguousBlocks"
#undef FTIME_
#define FTIME_ XTVFS_GetFreeContiguousBlocks##_Time_

XTVFSSTATUS XTVFS_GetFreeContiguousBlocks( xtvfsFile handle,XI64* numbytes,LBA *lba, 
										  XTVFSDMACB pdmacompletecb)
/*!<
  \Description: allocate contiguous space for file. 
                backward compatibility wrapper for XTVFS_AllocateContiguousBlocks.
		all parameters checks are done inside GetFreeBlocksWithoutLock.
  \Parameters:  
      \- handle   : in , File handle. 
      \- numBytes : in , desireable number of contiguous bytes. 
                    out , actual number of contiguous bytes allocated.         
      \- lba      : out , LBA address of the begining of contiguous section.
      \- pdmacompletecb : in , call back pointer - not in use currently.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status ; 
	XDEBUG_DEFINE_FUNC(XTVFS_GetFreeContiguousBlocks); 
	ARGSUSED_PVOID((PFVOID)pdmacompletecb) ;
	#ifdef ENABLE_LP64_SUPPORT
	XDEBUG_EAPIENTER_4(0u,"handle=%d,pdmacompletecb = 0x%x,numbytes=%s,lba=%p", handle,(uintptr_t) pdmacompletecb,XI64ToChar(numbytes),lba);
	#else
	XDEBUG_EAPIENTER_4(0u,"handle=%d,pdmacompletecb = 0x%x,numbytes=%s,lba=%p", handle,(int) pdmacompletecb,XI64ToChar(numbytes),lba);
	#endif
	status = XtvfsAllocateContiguousBlocks(handle, numbytes, lba, PC_FIRST_FIT);
	XDEBUG_EAPIEXIT_3(0u,"status=0x%x,numbytes=%s,*lba=" XSECTOR_FORMAT_STRING,status,XI64ToChar(numbytes),*lba);
	return status; 
}

XTVFSSTATUS XtvfsAllocateFirstFreeChunkWithoutLock(xtvfsFile handle,XI64* numbytes,LBA *lba)
/*!<
  \Description: allocate contiguous space for file. 
	  	  	  	Take the first free chunk, even if it smaller then the size we need.
  \Parameters:	
	  \- handle   : in , File handle. 
	  \- numBytes : in , desireable number of contiguous bytes. 
					out , actual number of contiguous bytes allocated.		   
	  \- lba	  : out , LBA address of the begining of contiguous section.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	return XtvfsAllocateContiguousBlocksWithoutLock(handle,numbytes,lba, PC_ALWAYS_TAKE_FIRST);
}

#undef FNAME_
#define FNAME_ "XtvfsAllocateContiguousBlocks"
#undef FTIME_
#define FTIME_ XtvfsAllocateContiguousBlocks_Time_
XTVFSSTATUS XtvfsAllocateContiguousBlocks( xtvfsFile handle,XI64* numbytes,LBA *lba, int method)
/*!<
  \Description: allocate contiguous space for file. 
				wrapper for GetFreeBlocksWithoutLock. 
		The same as XTVFS_GetFreeContiguousBlocks without excessive parameter pdmacompletecb
		all parameters checks are done inside GetFreeBlocksWithoutLock.
  \Parameters:	
	  \- handle   : in , File handle. 
	  \- numBytes : in , desireable number of contiguous bytes. 
					out , actual number of contiguous bytes allocated.		   
	  \- lba	  : out , LBA address of the begining of contiguous section.
		  \- method : 		in , Allocation method.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
	{
    XTVFSSTATUS     status = XTVFS_ERROR;
	unsigned long  FTIME_ = 0 ;
	PC_FILE        *pfile;
    int            ppartno = -1 ;

	/*Get PC_FILE and check handle validity and related ppartno validity*/
	CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XtvfsAllocateContiguousBlocksWithoutLock")

	In(ppartno)

	status = XtvfsAllocateContiguousBlocksWithoutLock(handle, numbytes, lba, method);

	Out(ppartno,FNAME_,  FTIME_);

	return status;
}

XTVFSSTATUS XtvfsAllocateContiguousBlocksWithoutLock( xtvfsFile handle,XI64* numbytes,LBA *lba, int method)
/*!<
\Description: allocate contiguous space for file. 
			wrapper for GetFreeBlocksWithoutLock. 
	The same as XTVFS_GetFreeContiguousBlocks without excessive parameter pdmacompletecb
	all parameters checks are done inside GetFreeBlocksWithoutLock.
	When calling this function, the semaphore should be locked.
\Parameters:	
  \- handle   : in , File handle. 
  \- numBytes : in , desirable number of contiguous bytes.
				out , actual number of contiguous bytes allocated.		   
  \- lba	  : out , LBA address of the beginning of contiguous section.
	  \- method :		in , Allocation method.
\Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
    XTVFSSTATUS     status = XTVFS_ERROR;
	PC_FILE        *pfile;
    int            ppartno = -1 ;
	LPARTITION    *plpart_stream;
	XULONG   numBlocks;
	XLONG   high;

	XDEBUG_DEFINE_FUNC(XtvfsAllocateContiguousBlocksWithoutLock); 

	XDEBUG_LOW_REPORT_3(0u,"started, handle = %d  numbytes=%s, lba="XSECTOR_FORMAT_STRING" start", handle,XI64ToChar(numbytes),*lba);

	/*Check XTVFS is initialized*/
	if(!XtvFsInitialised()) {
		XERR_RAISE(status, XTVFS_E_INIT); 
	}
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XtvfsAllocateContiguousBlocksWithoutLock")
 
    status = GetFreeBlocksWithoutLock(handle, numbytes, lba, 0 , method);
	XERR_GO (XTVFS_SUCCEED == status) ;

    /*Set numbytes to fptr_range for indicating that this range might be used by drivers*/
    status = UpdateRangePointer(handle,numbytes);
	XERR_GO (XTVFS_SUCCEED == status) ;

	/* validate that the given lba is in the range of the partition */
 	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,FALSE);
	XI64GetLong(numbytes, &high, &numBlocks);
	numBlocks = ((XULONG)(numBlocks / 512)) + 1 ;
	XERR_AB( (*lba >= plpart_stream->firstclblock));
	assert( (*lba + numBlocks) <= XTVFS_GetPpartTotalLba(ppartno) );
	/* End of validation */

	status = XTVFS_SUCCEED; 

XDEBUG_EXIT_POINT

	XDEBUG_LOW_REPORT_1(0u,"ended, status = 0x%x", status); 
	return status;
}
/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetContiguousAllocatedBlocks"
#undef FTIME_
#define FTIME_ XTVFS_GetContiguousAllocatedBlocks_Time_

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XTVFS_GetContiguousAllocatedBlocks (xtvfsFile handle, XI64* offset, 
										XI64* pnumbytes, LBA * lba, XTVFSDMACB pdmacompletecb)
/*!<
  \Description: 
  \Parameters: 
      \- handle :			in, The file handle 
      \- offset :			in, region offset from the beginning of the file
      \- pnumbytes :		in/out, the number of required/available bytes 
      \- lba :				out, LBA of requested region 
      \- pdmacompletecb :	in, lba != pdmacompletecb mean bound returned *pnumbytes by EOF. 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	unsigned long   FTIME_;
	PC_FILE *		pfile = 0;
    int             ppartno;
	XTVFSSTATUS		status;

	/*Get PC_FILE and check handle validity and related ppartno validity*/
	CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_GetContiguousAllocatedBlocks")

	In(ppartno)

	status = GetContiguousAllocatedBlocksWithoutLock(handle, offset, pnumbytes, lba, pdmacompletecb);
	
	Out(ppartno,FNAME_,  FTIME_);

	return status;

}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetContiguousAllocatedBlocksWithoutLock (xtvfsFile handle, XI64* offset, 
										XI64* pnumbytes, LBA * lba, XTVFSDMACB pdmacompletecb)
/*!<
	Semaphore should be taken before calling this function.
  \Description: 
  \Parameters: 
	  \- handle :			in, The file handle 
	  \- offset :			in, region offset from the beginning of the file
	  \- pnumbytes :		in/out, the number of required/available bytes 
	  \- lba :				out, LBA of requested region 
	  \- pdmacompletecb :	in, lba != pdmacompletecb mean bound returned *pnumbytes by EOF. 
  \Returns: 
\*---------------------------------------------------------------------------*/
{

	XSECTOR	 		nextlba;
	long			high; 
	PC_FILE *		pfile = 0;
	XTVFSSTATUS		status = XTVFS_SUCCEED;
	XI64            xoffset, possible_size, max_offset_by_inode;
	unsigned long	lbaOffset, size;
	int				currentExtent;
	xtvfsFile		extent_handle;
	int				context;
    XI64            max_allowed_alloc,max_offset;
    unsigned long   next_low;
    unsigned long   abs_size_low;
    XLONG           abs_size_high, next_high;
    int             ppartno;
    int				b_read;
	PHPARTITION     *phpart = 0;
	XDEBUG_DEFINE_FUNC(GetContiguousAllocatedBlocksWithoutLock); 
	XDEBUG_EAPIENTER_4(0u, "handle=%d,offset=%s,pnumbytes=%s,lba=%p",handle,XI64ToChar(offset),XI64ToChar2(pnumbytes),lba);
	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("GetContiguousAllocatedBlocksWithoutLock")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"GetContiguousAllocatedBlocksWithoutLock")

	ARGSUSED_PVOID( (PFVOID) pdmacompletecb ) ; 

	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		status = XTVFS_E_DEVICE;  
		XDEBUG_EAPIEXIT_3(0u, "status=0x%x,pnumbytes=%s,*lba="XSECTOR_FORMAT_STRING,status,XI64ToChar(pnumbytes),*lba);
		return status;
	}

	/* Check routine argument offset */
	if(!offset) {
		status = XTVFS_ERROR;  
		XDEBUG_EAPIEXIT_3(0u, "status=0x%x,pnumbytes=%s,*lba="XSECTOR_FORMAT_STRING, status, XI64ToChar(pnumbytes),*lba);
		set_errno(status);
		return status;
	}

	/* Preventive EOF check */
	*lba = 0;
		
	if(XTVFS_SUCCEED == status){
               #ifdef ENABLE_LP64_SUPPORT
		b_read  = ((uintptr_t)lba != (uintptr_t)pdmacompletecb);	   
		#else	   
		b_read  = ((int)lba != (int)pdmacompletecb);
		#endif
		status = GetMaxOffset(pfile, &max_offset, b_read);
		if(status){
			XDEBUG_ERROR_1(0u,"GetContiguousAllocatedBlocks: GetMaxOffset has been failed (status = 0x%x)!!!!!", status);
		}
		else{
			/* Translate offset in bytes to offset in sectors (lbaOffset) */
			XI64ShiftR(&xoffset, offset, LOG_SECTOR_SIZE);
			XI64GetLong(&xoffset,&high, &lbaOffset);
			/* Translate file size in bytes to file size in sectors in sectors (lbaOffset) */
			XI64ShiftR(&max_offset, &max_offset, LOG_SECTOR_SIZE);
			XI64GetLong(&max_offset,&abs_size_high,&abs_size_low);
#ifdef DEBUG
			XDBG_Printf("GetContiguousAllocatedBlocks:abs_size_low  = %ul)\n", abs_size_low);
#endif
			/*Check that offset - Where we should start read from -  is not equal/greater to file size */
			if ((lbaOffset >= abs_size_low) && (b_read)){ /* for write check is wrong */
#ifdef DEBUG
				XDBG_Printf("XTVFS:: GetContiguousAllocatedBlocks: lbaOffset =  >= abs_size_low = %lu",
							lbaOffset, abs_size_low);
#endif
                XI64SetLong(pnumbytes,0L,0L);
				*lba = 0;
				status = XTVFS_E_EOF;
			}
		}
	}
	/* If any of the checks above failed, exit with error */
	if(status) {
		XDEBUG_EAPIEXIT_3(0u, "status=0x%x,pnumbytes=%s,*lba="XSECTOR_FORMAT_STRING, status, XI64ToChar(pnumbytes),*lba);
		set_errno(status);
		return status;
	}

    /*We want to limit the returned contiguous amount to  maximum 2 clusters.
    We do that by changing the amount requested to 2 clusters if it's bigger than 2 clusters
    and so , nothing should be change elsewhere*/
    /*Get cluster size of this partition*/
    XI64Set(&max_allowed_alloc,&pfile->pobj->plpart->xbytespcluster);
    /* Multiply with 2 for getting two clusters size */
    XI64ShiftL(&max_allowed_alloc, &max_allowed_alloc, 1);
    /*if the requested size is bigger than 2 clusters, change it to 2 clusters*/
    if(!XI64GE(&max_allowed_alloc,pnumbytes)){
        XI64Set(pnumbytes, &max_allowed_alloc);
    }

    /* Get file context, and init context error to none */
	context = GetUserContext();
	SetContextErr(context, 0);
#ifdef DEBUG
	XI64GetLong(offset, &high, &size);
	XDBG_Printf("SZ@NDS XTVFS: GetContiguousAllocatedBlocks offset %x %x\n", high, size);
#endif
#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS 
	/* Reset DiskAccess counter */
	ResetDiskAccessCounter(PPARTNO_TO_DISKNO(ppartno));
#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */
	/* Translate number of required bytes to number of required sectors (size) */
	XI64ShiftR(&possible_size, pnumbytes, LOG_SECTOR_SIZE);
	XI64GetLong(&possible_size, &high, &size);
	/* Get extent file handle */
	status = GetExtHandle(handle, &extent_handle);
	if(!status) {
		/* Find LBA and size of contiguous block corresponding to given file offset */
		status = ExtentGet(extent_handle, lbaOffset, &size, &currentExtent, lba, &nextlba, context);
        /*
		   There are many cases regarding relations between offset,fsize,allocated_size and requested size
		   1.Offset is not in the last chunk(extent)
		     1.1 requested area is within current extent. returned size is as requested.nextlba is next chunk.status = OK
		     1.2.requested area exceeds current extent.returned size is smaller than requested.nextlba is next chunk.status = OK 
		   
		   2.Offset is in the last chunk(extent)
		     2.1 requested area is within fsize. returned size is as requested.nextlba is -1.status = OK
		     2.2 requested area is exactly until fsize limit. returned size is as requested.nextlba is -1.status = OK
		     2.3 requested area exceeds fsize limit. returned size is smaller than requested.nextlba is -1.status = EOF
		     2.4 requested area exceeds also extent limit. returned size is smaller than requested.nextlba is -1.status = EOF
           
		   3. Offset is in the last chunk(extent) but greated than fsize. status = EOF
		 */
		 
		if(XTVFS_SUCCEED == status){
			/*If we at the last extent(chunk) we should check if we passed file size including min offset.
			(fsize might be smaller than size given by ExtentGet(). 
			  If it's smaller, we change the posibble size according to file size */
			if( (XSECTOR) (-1) == nextlba){
				/*If the written size is really smaller than allocated size*/
				if((abs_size_low - lbaOffset)  < size) {
					/*Change the possible size according to fsize */
					size = (abs_size_low - lbaOffset);
				}
			}

			/* Translate the size of contiguous block in sectors to size in bytes */
			XI64SetLong(&possible_size, 0, size);
			XI64ShiftL(&possible_size, &possible_size, LOG_SECTOR_SIZE);
			/* If the size of contiguous block that was found is bigger than the requested, return
		            the size which was found (sbagon?) */

			/* sbagon: updating PC_FILE, see detailed description in  GetBlocksForWrite.
			   ExtentGet always return pnumbytes as number of bytes till end of extent,
			   i.e.: the MAXIMUM num of contiguous bytes from the given offset.
			   therefore, we can use size returned by ExtentGet to know if we reach the chunk end) */
#ifdef DEBUG
			XDBG_Printf("GetContiguousAllocatedBlocks:possible_size  = %s)\n", XI64ToChar(&possible_size));
#endif
			if(XI64GE(pnumbytes, &possible_size)) {
				/* Do we have next extent?  */
				if ( nextlba == (XSECTOR) (-1) ) {
					/* There isn't any next extent - we are at EOF */
					nextlba = *lba + size - 1; /* round down the block pointer */
					/*If we are at last chunk(nextlba == -1) and we asked more than we got return EOF*
					  if(!XI64GE(&possible_size,pnumbytes)) {
					  status = XTVFS_E_EOF;
					  }*/
				}
				XI64Set(pnumbytes, &possible_size);
			}
			else{ /*If We read within the current chunk and did not reach its end,then*/
				/*Next lba is current lba offset plus the area we read*/
				XI64GetLong(pnumbytes,&next_high,&next_low);
				/*Here we set unsigned long with pnumnytes because we know it's maxiumum 2 clusters*/
            nextlba =  *lba + (next_low/GET_LPART_BYTESPSECTOR(pfile->pobj->plpart));
			}
			/* we need to update the PC_FILE pointer into the file */
			XI64Add(&pfile->fptr, offset, pnumbytes); /* we point to the end of read region */
		    pfile->fptr_cluster = pc_sec2cluster(pfile->pobj->plpart, nextlba - phpart->physical_partition_base);
		    pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster);

			/*Set pnumbytes to fptr_range for indicating that this range might be used by drivers*/
			if(XTVFS_SUCCEED == status){
				status = UpdateRangePointer(handle,pnumbytes);
			}

#ifdef DEBUG
			XDBG_Printf(" SZ@NDS Updating PC_FILE: fptr = %s, block = "XSECTOR_FORMAT_STRING", cluster = %lu\n",
						XI64ToChar(&pfile->fptr), pfile->fptr_block, pfile->fptr_cluster);
			XDBG_Printf(" SZ@NDS GetContiguousAllocatedBlocksWithoutLock: handle = %d lba = "XSECTOR_FORMAT_STRING", size = %u\n",handle, *lba, size);
			XDBG_Printf(" GetContiguousAllocatedBlocks: status = 0x%x, *pnumbytes = %s\n", status, XI64ToChar(pnumbytes));
#endif
		}
	}

	
	/* print warning in case of :
		- file size > allocated size
		- the requested lba was not found and it's not end of file
	*/
	if (   (XI64GR(&pfile->pobj->finode->fsize,&pfile->pobj->finode->alloced_size))
        || ( (*lba == 0) && (XI64GR(&max_offset,offset)) ) 
       ){
		XDEBUG_WARNING_3(0U, "	fsize = %s , alloced_size = %s , max_offset = %s",
				XI64ToChar(&pfile->pobj->finode->fsize), XI64ToChar1(&pfile->pobj->finode->alloced_size),
				XI64ToChar2(&max_offset));
		FinodeGetMaxOffset(pfile->pobj, &max_offset_by_inode);
		XDEBUG_WARNING_2(0U, " max_offset by inode = %s ,  offset = %s",
				 XI64ToChar(&max_offset_by_inode), XI64ToChar1(offset));
	}
	
	if(*lba) {
		XDEBUG_EAPIEXIT_3(0u, "status=0x%x,pnumbytes=%s,*lba=" XSECTOR_FORMAT_STRING,status,XI64ToChar(pnumbytes),*lba);
		SetContextErr(context, status);
		return status;
	} else {
		*lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */
		if(!status) {
		    status = XTVFS_ERROR;
		}
		XDEBUG_EAPIEXIT_3(0u, "status=0x%x,pnumbytes=%s,*lba="XSECTOR_FORMAT_STRING,status,XI64ToChar(pnumbytes),*lba);
		SetContextErr(context, status);
		return status;
	}
}
/*===========================================================================*/
XTVFSSTATUS XTVFS_GetFileClusterSize(xtvfsFile handle, XULONG*   pClusterSize )
/*!<
  \Description: returns file's cluster size
  \Parameters:  
      \- handle : in, handle of file for which cluster size is required.
      \- pClusterSize : out, the desired cluster size (0 if something went wrong)
  \Returns: XTVFS_SUCCEED if ok, else if error
\*---------------------------------------------------------------------------*/
{
    int             ppartno;
    PC_FILE         *pfile = 0;
	XTVFSSTATUS		status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(XTVFS_GetFileClusterSize); 
	XDEBUG_APIENTER_2(0u,"handle=%d,pClusterSize=%p", handle,pClusterSize);

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_GetFileClusterSize")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_GetFileClusterSize")

	XERR_CHECK_RAISE(NULL == pClusterSize,status, XTVFS_E_ARGUMENT); 
	*pClusterSize = pfile->pobj->plpart->bytespcluster;
	
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	XDEBUG_APIEXIT_2(0u,"handle=%d,*pClusterSize=%lu", handle,*pClusterSize);
	set_errno(status);
	return status;
}

static XTVFSSTATUS OpenExtentFile(char *filename, xtvfsMode mode, PCFD handle, int context,
		enum WriteFileOpenFlag* pflag, xtvfsFile* pextHandle)
/*!<
  \Description: Opens extent file for stream file. Extent file can be opened as Read Only,
   or as Write (Truncate (default) or Append or Looping).
   Open the Extent file in a mode derived from the Stream file mode.
      If open file in append mode failed, if the stream file size is 0, open the extent again
	   in truncate mode. It will init the extent file.
  \Parameters:
      \- filename : in, Stream file name.
      \- mode     : in, Stream file mode.
	  \- handle   : in, Stream file handle.
	  \- context  : in, Context handle.
	  \- pflag	  : out, open flag
 	  \- pextHandle: out, extent file memory handle
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS ret;
	XI64        size;
	XDEBUG_DEFINE_FUNC(OpenExtentFile)

	*pflag = WFOF_RegularWrite;
	/* If Stream file mode is also Read Only, open the Extent file as Read Only */
	if (mode & XFS_MODE_RD_ONLY) {
		*pflag = WFOF_ReadOnly;
		ret = ExtentReadFileOpen(filename, pextHandle, context);
	} else {
		/* Get extent file mode out of stream file mode (Truncate, or Append),
		 and open the Extent file */
		if (mode & XFS_MODE_TRUNCATE) {
			*pflag = WFOF_Truncate;
		} else if (mode & XFS_MODE_APPEND) {
			*pflag = WFOF_Append;
		}

		ret = ExtentWriteFileOpen(filename, *pflag, pextHandle, context);
		/* If Tried to open the extent file in Append mode and failed, check if the size of
		 the stream file is 0. If yes, try to open the extent file in truncate mode */
		if (ret && !(*pflag & WFOF_Truncate)) {
			ret = GetSizeWithoutLoc(handle, &size);
			if (ret || XI64Equal0(&size)) {
				*pflag = WFOF_Truncate;
				ret = ExtentWriteFileOpen(filename, *pflag, pextHandle, context);
			} else {
				XDEBUG_ERROR_3(0u,
						"SZ@NDS : XTVFS_OpenExtent failed, pflag = %d, stream size = %s,ret = %d !!!!! ",
						*pflag, XI64ToChar(&size), ret);
			}
		}
	}
	return ret;
}

// Calculate Deleted Clusters for pinode->fsize >= &max_offset
// fsize > max_offset is error, it should be fixed on mount
// DeletedClusters = 0 enables the file openning and fixing
static XTVFSSTATUS FsizeIsNotLessThanMaxOffset(FINODE* pinode, XI64* max_offset )
{
	int res;
	XI64 size, threshold;
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(FsizeIsNotLessThanMaxOffset);

	pinode->DeletedClusters = 0;
	// if the difference is too big to fix - return error
	XI64Sub(&size, &pinode->fsize, max_offset);
	XI64SetLong(&threshold, 0, CLUSTERS_THRESHOLD * g_StreamAllocationUnit);
	XI64ShiftL(&threshold, &threshold, 9);
	res = XI64GE(&size, &threshold);
	if (res) {
		XDEBUG_ERROR_2(0U, " fsize=%s >> max_offset=%s. Open failed  ",
				XI64ToChar(&pinode->fsize), XI64ToChar(max_offset));
		XERR_GO(!res);
	}
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}

// Calculate Deleted Clusters for pinode->fsize < &max_offset
static XTVFSSTATUS MaxOffsetIsBiggerThanFsize(FINODE* pinode,  XI64* max_offset, char* filename)
{
	XI64 size;
	long high;
	unsigned long sectors;
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(MaxOffsetIsBiggerThanFsize);

	XI64Sub(&size, max_offset, &pinode->fsize);
	XI64ShiftR(&size, &size, 9);
	XI64GetLong(&size, &high, &sectors);
	if (high) {
		XDEBUG_ERROR_2(0U, " high = %ld, fsize = %s ", high,
				XI64ToChar(&pinode->fsize));
		XDEBUG_ERROR_2(0U, " Name = %s alloced_size = %s ", filename,
				XI64ToChar(&pinode->alloced_size));
		XDEBUG_ERROR_1(0U, " size = %s ", XI64ToChar(&size));
		XDEBUG_ERROR_1(0U, " max_offset = %s ", XI64ToChar(max_offset));
		XERR_GO(!high);
	}
	pinode->DeletedClusters = sectors / g_StreamAllocationUnit;
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}

static XTVFSSTATUS CalculateDeletedClusters(
		xtvfsFile 				extHandle,	// extent file memory handle
	   	FINODE* 				pinode,		// in, stream inode
		enum WriteFileOpenFlag	flag,		// in open flag
		char* 					filename	// in, stream file name. Used only for debug output
		)
{
	XI64 max_offset;
	XTVFSSTATUS status = XTVFS_SUCCEED;
	XDEBUG_DEFINE_FUNC(CalculateDeletedClusters)
	
	if(pinode->opencount < 2){
		if(flag == WFOF_Truncate){
			pinode->DeletedClusters = 0;
		} else {
			Cluster2BytesClusterStreamOfset(ExtentClGetMaxOffset(extHandle), &max_offset);
			if (XI64GE(&pinode->fsize, &max_offset)) {
				status = FsizeIsNotLessThanMaxOffset(pinode, &max_offset);
			} else {
				status = MaxOffsetIsBiggerThanFsize(pinode, &max_offset, filename);
			}
		}
		XDEBUG_LOW_REPORT_1(0U, "DeletedClusters = %lu ", pinode->DeletedClusters);
	}
	return status;
}

static XTVFSSTATUS CheckAfterOpenExtentFile(
		PCFD 		handle,		//stream file handle
		FINODE** 	pinode,		//out, stream inode
		char** 		filename,	// in, stream file name. Used only for debug output
		xtvfsFile* 	extHandle	// in, extent file memory handle. Used only for debug output
		)
{
	XTVFSSTATUS status = XTVFS_ERROR, ret;
	xtvfsFile 	ext_file_handle;
	int 		res;
	PC_FILE 	*pfile, *pextfile;
	XDEBUG_DEFINE_FUNC(CheckAfterOpenExtentFile)

	/* Do some checks : GetFreeBlocksWithoutLock
	 1. Check that we can retrieve the extent handle from the Stream file structure */
	ret = GetExtFileHandle(handle, &ext_file_handle);
	XERR_CHECK_RAISE(!ret, status, ret);
	/*  2. Check that we can retrieve the Stream file structure from Stream file handle */
	pfile = pc_fd2file(handle, 0);
	XERR_GO(pfile);
	*pinode = pfile->pobj->finode;
	/*  3. Check that we can retrieve the Extent file structure from Extent file handle */
	pextfile = pc_fd2file(ext_file_handle, 0);
	XERR_GO(pextfile);
	/*  4. Check that the name of the Stream file and Extent file (without the extension) 
	 are identical */
	res = strncmp((char*) (*pinode)->fname, (char*) pextfile->pobj->finode->fname, 8);
	if (res) {
		XDEBUG_ERROR_2(0u, "stream/extent files inconsystancy: %s, %s \n ", 
						(*pinode)->fname, pextfile->pobj->finode->fname);
		XERR_GO(!res);
	}
	res = CheckExtentFileConsistency(pfile);
	if (res) {
		XDEBUG_WARNING_3(0U,
				"closing inconsistent file for %s, ext_file_handle = %d, extHandle = %d",
				*filename, ext_file_handle, *extHandle);
		XERR_GO(!res);
	}
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XTVFS_OpenExtent(char *filename, xtvfsMode mode, PCFD handle, int context, int isRecoveryMode)
/*!<
  \Description: Opens extent file for stream file. Extent file can be opened as Read Only,
   or as Write (Truncate (default) or Append or Looping).
   1. Open the Extent file in a mode derived from the Stream file mode.
      If open file in append mode failed, if the stream file size is 0, open the extent again
	   in truncate mode. It will init the extent file.
   2. Link between the Stream file and Extent file.
   3. Do some checks :
       a. Check that we can retrieve the extent handle from the Stream file structure.
	   b. Check that we can retrieve the Stream file structure from Stream file handle
	   c. Check that we can retrieve the Extent file structure from Extent file handle .
	   d. Check that the name of the Stream file and Extent file (without the extension) 
	       are identical.
  \Parameters:  
      \- filename : in, Stream file name.
      \- mode     : in, Stream file mode.
	  \- handle   : in, Stream file handle.
	  \- context  : in, Context handle.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVFS_OpenExtent)
	xtvfsFile	ext_handle;
	FINODE*		pinode = 0;
	XTVFSSTATUS ret, status = XTVFS_ERROR;
	enum WriteFileOpenFlag flag = WFOF_RegularWrite;
	int			is_file_opened = 0;

#ifdef DEBUG
	XDBG_Printf("\nNDS : XFS_Open: Open stream file \n");
#endif

    /* If Stream file mode is also Read Only, open the Extent file as Read Only */
	ret = OpenExtentFile(filename, mode,  handle, context, &flag, &ext_handle);
	XERR_CHECK_RAISE(!ret, status, ret);
	XERR_GO(ext_handle != (-1));
	is_file_opened = 1;
    /* Link between the Stream file and Extent file (by writing the Exntent file
	   handle in the Stream file structure */
	SetExtHandle(handle, ext_handle);

	status = CheckAfterOpenExtentFile(handle, &pinode, &filename, &ext_handle);
	XERR_GO(status == XTVFS_SUCCEED);
	status = CalculateDeletedClusters(ext_handle, pinode, flag, filename);
	XERR_GO(status == XTVFS_SUCCEED);
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if((status != XTVFS_SUCCEED) && is_file_opened){
		ExtentFileClose(ext_handle);
	}
	SetContextErr(context, status);
	return status;
	
}
/*---------------------------------------------------------------------------*/
static  XTVFSSTATUS FileOpen(char *filename, xtvfsMode mode, word rtfs_flag, word rtfs_mode, 
							 int  context, int	 bfileExists, PCFD *pfd, int isRecoveryMode)
/*!<
  \Description: Opens a file according to a specified mode, in a specified context.
   1. Open the file for access as specified in flag and mode.
   2. Validate that the file has been opened successfully.
   3. If the file is a Stream file :
       a. Open an Extent file related to the Stream file.
	   b. If the Extent file was not opened successfully :
	       1) Close the Stream file.
		   2) If the Stream file is new (created just now), delete the Stream file and the Extent file.
		      But if the Stream file was exist before calling FileOpen, we don't delete the files
			  because failure in opening the Extent file.
		   3) Exit with Error.
   4. If the file is not a Stream file (i.e. this is a data file), no extent file for data file, so just exit.
   
  \Parameters:  
      \- filename    : in,  The file name to be opened.
	  \- mode        : in,  Mode of the file to open.
	  \- rtfs_flag   : in,  Flags to define the access method to the file (Read Only, Read & Write,
	                        Create, Truncate etc).
	  \- rtfs_mode   : in,  Read/Write permissions.
	  \- context     : in,  Context handle.
	  \- bfileExists : in,  Indication if the Stream file already exists.
	  \- pfd         : out, File descriptor.

  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status  = XTVFS_ERROR;
	XTVFSSTATUS t_status;
	int			file_opened = FALSE; 
	XDEBUG_DEFINE_FUNC(FileOpen) 

	/* Open the file for access as specified in flag and mode */
	status = po_open(filename,rtfs_flag,rtfs_mode, context, pfd);
	XERR_GO(XTVFS_SUCCEED == status || XTVFS_E_NOENT == status); 
	XERR_GO_S(XTVFS_SUCCEED == status); 


	/* if succeeded, try to open an extent file*/
	file_opened = TRUE ; 
	/* Is the file that we opened is a Stream file ? */
	if(mode & XFS_MODE_VFS) {
		/* Yes, open its related extent file also */     
		status = XTVFS_OpenExtent(filename, mode, *pfd, context, isRecoveryMode);
		XERR_GO (XTVFS_SUCCEED == status); 
	} 
	else {	/* No, this is a data file. No extent file is related to data files */
		SetExtHandle(*pfd, 0);
	}

	status = XTVFS_SUCCEED ; 
XDEBUG_EXIT_POINT
	if ((XTVFS_SUCCEED != status) && (mode & XFS_MODE_VFS) && (TRUE == file_opened) ) {
        /* Close the Stream file */
		po_close(*pfd);
		/* If the Stream file existed before calling FileOpen, we don't want to erase it 
			because of failure in opening the extent file.
			If the stream file was created but creating extent file failed, delete it. */
		if((!bfileExists) ) {
			t_status = pc_unlink(filename, context);
			if( XTVFS_SUCCEED != t_status) {
				XDEBUG_ERROR_1(0u, "pc_unlink failed %s",filename);
			}
		}
	} 
	return status;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS ReadWithoutLoc(xtvfsFile handle,char *buffer,int numbytes, int* pbytesRead)
/*!<
  \Description: Reads numbytes number of bytes from the specified file and save the read data
                in a memory buffer.
  \Parameters:  
      \- handle     : in , File handle. 
      \- buffer     : out, Pointer to buffer in memory to read to.
	  \- numbytes   : in,  Number of bytes to read. 
	  \- pbytesRead : out, Number of read bytes.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	int         res = MAX_RECORD, result = 0;
	XTVFSSTATUS stat = XTVFS_SUCCEED;
   
	/* Loop to read chunks of MAX_RECORD, until the last chunk that was read is less than
	   MAX_RECORD or the left last chunk size is less than MAX_RECORD */
	while(numbytes > MAX_RECORD) {
		stat = po_read(handle,(byte*)buffer,MAX_RECORD, &res);
		/* If error in reading (and not error because of EOF), exit with error */
		if(stat && (stat != XTVFS_E_EOF)) {
			break;
		}
		/* Update variables : */
		result += res;             /* Number of read bytes after read the current chunk */
		numbytes	-= MAX_RECORD; /* Number of bytes left to read after the read the current chunk */
		buffer		+= MAX_RECORD; /* Update memory buffer pointer to the next data free space */
		/* If the last chunk is less than MAX_RECORD, break the while loop */
		if(res != MAX_RECORD) {
			break;
		}
	}
	/* If there was no error is the above readings, and data was left to read (less than a 
	   MAX_RECORD chunk), read the last chunk */
	if(!stat && numbytes) {
		stat = po_read(handle,(byte*)buffer, (word)numbytes, &res);
		/* If the read was succssful (including reaching to EOF), update number of read bytes */
		if(!stat || (stat == XTVFS_E_EOF)) {
			result += res;
		}
	}
	/* Return number of read bytes, error (if occured) and exit */
	*pbytesRead = result;
	return stat;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS WriteWithoutLoc(xtvfsFile handle, char *buffer, int numbytes_to_write, int numbytes_for_fsize, int* pbytesWritten)
/*!<
  \Description: Writes numbytes number of bytes from the specified memory buffer to a specified
                 file. The real content to write is numbytes_for_fsize but actually numbytes_to_write will be written.
                 This is useful for writing aligned numbytes but changing fsize according the real content.
  \Parameters:  
      \- handle     : in , File handle. 
      \- buffer     : in,  Pointer to buffer in memory to write from. should contain at least numbytes_to_write.
	  \- numbytes_to_write   : in,  Number of bytes to write.
	  \- numbytes_for_fsize   : in,  Number of bytes with the real content. This will influence fptr and also
	  	  	  	  	  	  	  	  	  FSize (if writing in the end of the file). should be <= numbytes_to_write.
	  \- pbytesWritten : out, Number of written bytes.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	int         res, result = 0;
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	PC_FILE *		pfile;
	XDEBUG_DEFINE_FUNC(WriteWithoutLoc) 

	*pbytesWritten = 0;

	if (numbytes_to_write < numbytes_for_fsize){
		/* This is an error*/
		XDEBUG_ERROR_3(0u, "handle=%d, Error. numbytes_to_write=%d < numbytes_for_fsize=%d",handle, numbytes_to_write, numbytes_for_fsize);
		return XTVFS_ERROR;
	}
	/* Loop to write chunks of MAX_RECORD, until the last chunk that was written is less than
	   MAX_RECORD or the left last chunk size is less than MAX_RECORD */
	while(numbytes_to_write > MAX_RECORD && numbytes_for_fsize >= MAX_RECORD) {
		ret = po_write(handle,(byte*)buffer,MAX_RECORD, &res);
		/* If error in writing, exit with error */
		if(ret) {
			break;
		}
		/* Update number of written bytes after write the current chunk */
		result += res; 
		/* If we didn't write a full MAX_RECORD, exit with error */
		if(res != MAX_RECORD) {
			ret = XTVFS_ERROR;
			break;
		}
		/* We write a full chunk of MAX_RECORD. Update the following variables and move to
		   write the next chunk */
		numbytes_to_write	-= MAX_RECORD; /* Update the number of left bytes to write */
		numbytes_for_fsize  -= MAX_RECORD; /* Update the number of left bytes with real content to write */
		buffer		+= MAX_RECORD; /* Update the memory buffer pointer to the next data to write */
	}
	/* If there was no error is the above writings, and data was left to write (less than a 
	   MAX_RECORD chunk), write the last chunk */
	if(!ret && numbytes_to_write) {
		ret = _po_write(handle,(byte*)buffer, numbytes_to_write, numbytes_for_fsize, &res);
		/* If writing succeeded, update number of written bytes */
		if(!ret){
			result += res;
        }
#if defined (XTVSER_FEATURE_HDD_EXTENDER)|| defined (XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT)
		else {
            XDEBUG_ERROR_0(0u,"_po_write failed!!!!!");
			*pbytesWritten = result;
 			return XTVFS_ERROR;
		}
#endif		
	}
	/* update modification time stamp of the file*/
	pfile = pc_fd2file(handle, PO_WRONLY|PO_RDWR);
	if (NULL != pfile) {
		ret = pc_update_inode(pfile->pobj, TRUE, TRUE) ; 
	} else {
		XDBG_Printf ("WriteWithoutLoc :  inode could not be obtained\n");
		ret = XTVFS_ERROR ; 
	}

	*pbytesWritten = result;
	return ret;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetSizeWithoutLoc(xtvfsFile handle,XI64* size)
/*!<
  \Description: Get file size. 
  \Parameters:  
      \- handle : in , File handle. 
      \- size   : out, File size (in bytes).
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	PC_FILE *pfile;

    /* Get file structure out of file descriptor */ 
	pfile = pc_fd2file(handle, 0);
	/* If didn't succeed, exit with error */
	if(!pfile) {
		set_errno(XTVFS_E_HANDLE);
		return XTVFS_E_HANDLE;
	}
	/*Check the zombie state.Handle cannot be used since the disk was physically extracted*/
	if(pfile->is_zombie){
#ifdef DEBUG
		XDBG_Printf ("XTVFS::GetSizeWithoutLoc handle = %d is in zombie state\n", handle);
#endif
		set_errno(XTVFS_E_ZOMBIE);
		return XTVFS_E_ZOMBIE; 
	}
	/* Get the file size */
	*size = pfile->pobj->finode->fsize;
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS StreamAllocate(int handle, XI64* requestedOffset, XULONG* pallocationStart, 
			XSECTOR* plbaStart, XULONG* pnumAlocatedSectors)
/*!<
  \Description:  Allocate clusters to a stream file according to offset. 
The allocation is not necessarily contiguous and may be composed of number of chunks.
In this case, this function allocates only the first chunk and should be called again to complete the allocation.

  \Parameters: 
      \- handle					: in : the file handle
      \- requestedOffset					: in : write offset in bytes. Must be bigger than or equal to Total Written Bytes
							   	 (see xtvfsapi.h for definition).
	\- pallocationStart			: out :sector offset of the last contiguous allocation.
		  						  Explanation: The usage of this function may allocate a collection of non contiguous areas. This output
		  						  parameter is used by the caller for caching purposes. It indicates the beginning of the last chunk.
  	\- plbaStart				: out : LBA of the allocation start
  	\- pnumAlocatedSectors	: out : number of Alocated Sectors of the current contiguous allocation.
								  Like pallocationStart, this parameter is also required for caching purposes.
  \Returns: XTVFSSTATUS
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		status = XTVFS_ERROR;
	PC_FILE *		pfile = NULL;
	XULONG			min_allocation_sectors = 2 * (XULONG)(g_StreamAllocationUnit), lba_offset;
	XI64            bytes2allocate, actual_allocated_bytes, written_max_offset, allocated_max_offset, zero, xallocated_sectors;
	long            high;
    int             ppartno = -1 ;
	int             b_fixed_fsize = 0;

	XDEBUG_DEFINE_FUNC(StreamAllocate);
	
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"StreamAllocate")

	/* Get the allocated max offset from the extent data (with cluster resolution)*/
	status = GetMaxOffset(pfile, &allocated_max_offset, 0);
	XERR_GO(status == XTVFS_SUCCEED);

	if(XI64GR(requestedOffset, &allocated_max_offset) && 
	   XI64GR(&pfile->pobj->finode->alloced_size, &pfile->pobj->finode->fsize)	){                     
        /* 
		   we are going to allocate after allocated size
		   this requires fsize = alloced_size
		   In any case we are going to make fsize bigger then
		   current allocated size, so now we temporary
		   increase fsize till current allocated size 
		*/
		XDEBUG_LOW_REPORT_4(0U, "Write after EOF but fsize = %s < alloced_size = %s, set it equal. requestedOffset = %s > allocated_max_offset (from extent) = %s",
						 XI64ToChar(&pfile->pobj->finode->fsize), XI64ToChar1(&pfile->pobj->finode->alloced_size),  XI64ToChar2(requestedOffset), XI64ToChar3(&allocated_max_offset));
		SetFsize(pfile->pobj, &pfile->pobj->finode->alloced_size);  
		b_fixed_fsize = 1;
	}

	/*  max offset = fsize + deleted clusters. Here allocated max offset is equal to "written" max offset. */
	FinodeGetMaxOffset(pfile->pobj, &allocated_max_offset);
	XI64ShiftR(&allocated_max_offset, &allocated_max_offset, 9);
	XI64GetLong(&allocated_max_offset, &high, pallocationStart);

    /* move fptr to EOF using extent file */
	XI64SetLong(&zero, 0, 0);
	status = StreamSeek(handle, &zero, XFS_SEEK_MODE_END, 0, 1);
	if (status) {
		ARGSUSED_INT(b_fixed_fsize);/* self assign to avoid warning of unused variable in release version */
		XDEBUG_ERROR_4(0U, "StreamSeek failed requestedOffset = %s, pallocationStart = %lu, stat = 0x%x, b_fixed_fsize = %d",
				XI64ToChar(requestedOffset), *pallocationStart, status, b_fixed_fsize);
	}

	status = CalculateAllocationSize(requestedOffset, *pallocationStart, min_allocation_sectors, &bytes2allocate, &lba_offset);
	XERR_GO(status == XTVFS_SUCCEED);

	actual_allocated_bytes = bytes2allocate;
	/* actual_allocated_bytes is in and out param*/
	status = XtvfsAllocateFirstFreeChunkWithoutLock(handle, &actual_allocated_bytes, plbaStart);
	if (status) {
		XDEBUG_ERROR_1(0U, "XtvfsAllocateFirstFreeChunkWithoutLock failed. status = %x",status);
		XERR_GO(status == XTVFS_SUCCEED);
	}
	XI64ShiftR(&xallocated_sectors, &actual_allocated_bytes, 9);
	XI64GetLong(&xallocated_sectors, &high, pnumAlocatedSectors);
	
	
XDEBUG_EXIT_POINT	

	if((status)&&(pfile)){
		GetMaxOffset(pfile, &allocated_max_offset, 0);
		XDEBUG_WARNING_4(0U, "  fsize = %s , b_fixed_fsize = %d , alloced_size = %s , written_max_offset = %s",
				 XI64ToChar(&pfile->pobj->finode->fsize), b_fixed_fsize,
				 XI64ToChar1(&pfile->pobj->finode->alloced_size),
				 XI64ToChar2(&allocated_max_offset));
		FinodeGetMaxOffset(pfile->pobj, &written_max_offset);
		XDEBUG_WARNING_2(0U, " max_offset by inode = %s , requestedOffset = %s",
						 XI64ToChar(&written_max_offset), XI64ToChar1(requestedOffset));
	}

	XDEBUG_LOW_REPORT_6(0U, "status = 0x%x, bytes2allocate= %s, actual_allocated_bytes=%s, *plbaStart = "XSECTOR_FORMAT_STRING", pallocationStart =%lu, requestedOffset to write = %s.",
		status, XI64ToChar(&bytes2allocate), XI64ToChar1(&actual_allocated_bytes), *plbaStart, *pallocationStart, XI64ToChar2(requestedOffset));

	return status;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS CalculateAllocationSize(XI64* offset, XULONG maxOffsetInSectors, 
					XULONG sectorsInMinAllocation, XI64* numbytes, XULONG *poffsetInSectors)
/*!<
  \Description: Calculates required allocation Size for write operation at 'offset'
  This function should only be called when the offset is beyond EOF.
  The returned numbytes will always be a in whole allocation units according to sectorsInMinAllocation.
  \Parameters: 
      \- offset					: in : write offset, bytes
      \- maxOffsetInSectors	: in : Max Offset of the file for write in sectors
      \- sectorsInMinAllocation : in : count of sectors In Minimal Allocation
      \- numbytes				: out: Count of bytes necessary to allocate for write.
      \- poffsetInSectors		: out: write offset in sectors
  \Returns: XTVFSSTATUS
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat = XTVFS_ERROR;
	XULONG			numsectors;
	long			high;
	XI64			xsector_offset;
	XDEBUG_DEFINE_FUNC(CalculateAllocationSize);

	XI64ShiftR(&xsector_offset, offset, 9);
	XI64GetLong(&xsector_offset, &high, poffsetInSectors);
	assert(0L == high);
	if (*poffsetInSectors < maxOffsetInSectors) {
		XDEBUG_ERROR_3(0U, "StreamSeek failed offset = %s, poffsetInSectors = %lu, maxOffsetInSectors = %lu",
						 XI64ToChar(offset), *poffsetInSectors, maxOffsetInSectors);
	    assert(*poffsetInSectors >= maxOffsetInSectors);
        return stat;
	}

	/* need to allocate more than just the gap between EOF and offset, because
	the intent is to write after the offset. */
	numsectors = ((*poffsetInSectors - maxOffsetInSectors + sectorsInMinAllocation)
					/sectorsInMinAllocation) * sectorsInMinAllocation;
	XI64SetLong(numbytes, 0L, numsectors);
	XI64ShiftL(numbytes, numbytes, 9);
	stat = XTVFS_SUCCEED;
	XDEBUG_LOW_REPORT_2(0u,  "CalculateAllocationSize : stat = 0x%x, numbytes = %s", stat, XI64ToChar(numbytes));
	return stat;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetBlocksForWrite(xtvfsFile handle,XI64* numbytes,LBA *lba, LBA *nextLba)
/*!<
  \Description: Get contiguous blocks for write (for stream files).
                if fptr at EOF, calling GetFreeBlocksWithoutLock, otherwise
		calling ExtentGet to write into sectors already allocated to file,
		EOF flag is true if fptr == alloced_size, therefore if we want to allocate
		size when fsize < alloced_size we'll use ExtentGet.

		moves PC_FILE pointer to the end of allocated area, changes fsize and alloced_size accordingly.
		returning nextLba as well as updating the PC_FILE, in case we write less than allocated.

		Requires In(), Out() locking before calling this function.
  \Parameters:  
      \- handle   : in , File handle. 
      \- numBytes : in , desirable number of contiguous bytes.
                    out, actual number of contiguous bytes allocated.         
      \- lba      : out, LBA address of the beginning of contiguous section.
      \- nextLba  : out, LBA address of next cluster. if we write and fill an extent
                          we want to know the LBA of the next extent so we may update 
			              the PC_FILE pointers.
			              If we wrote to the EOF, nextLba will be -1.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	PC_FILE		  *pfile;
	LPARTITION	  *plpart = 0;
	int			  context, cur_ext;
	XTVFSSTATUS	  err = XTVFS_SUCCEED;
	XULONG		  lbaOffset, con_sec_size, req_sec_size;
	XLONG		  high;
	LBA           next_fptr_block = 0;
	unsigned long extent_file_size = 0;
	XI64          xsize_extent;
	XI64			temp_offset, fsize; 
	int			  ppartno;
	LPART_TYPE	  lpart_type;
	PHPARTITION	  *phpart;
    XI64          xtemp, xmax_offset;
#ifndef USE_64DIV
  XULONG      low;
#endif

	XDEBUG_DEFINE_FUNC(GetBlocksForWrite) /* automatically added */ 

#ifdef DEBUG
	XDEBUG_LOW_REPORT_2 (0u, "Started, handle = %d, numbytes = %s", handle, XI64ToChar (numbytes));
#endif

	pfile = pc_fd2file(handle, PO_WRONLY | PO_RDWR); /* make sure we have write permission */
	if ( ! pfile || ! pfile->ext_file_mem_handle ) {
		XDEBUG_ERROR_1(0u,"wrong handle, pfile = %lu",
		  (XULONG)pfile );
		set_errno(XTVFS_E_HANDLE);
		return XTVFS_E_HANDLE;
	}
	/*Check the zombie state.Handle cannot be used since the disk was physically extracted*/
	if(pfile->is_zombie){
#ifdef DEBUG
		XDEBUG_LOW_REPORT_1 (0u,"handle = %d is in zombie state", handle);
#endif
		set_errno(XTVFS_E_ZOMBIE);
		return XTVFS_E_ZOMBIE; 
	}

	context = GetUserContext();

	if ( ! lba || ! numbytes  || !nextLba) {
		XDEBUG_ERROR_2(0u,"wrong parameters, lba = %lu, numbytes = %lu",
		  (XULONG)lba, (XULONG)numbytes );
		SetContextErr(context, XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}
	
	_synch_file_ptrs(pfile);
	/*Get the stream file's  real size(Not absolute) according to extent */
	err = GetFileSizeByExtHandle(pfile->ext_file_mem_handle,&extent_file_size);
	if (err) {
		XDEBUG_ERROR_2(0u,"GetFileSizeByExtHandle failed, ext_handle = %d,  err = %d",
		  pfile->ext_file_mem_handle, err);
		*nextLba = INVALID_LBA;
		*lba = INVALID_LBA;
		SetContextErr(context, err);
		return err;
	}
	/*Set the size read from extent*/
	XI64SetLong(&xsize_extent,0L,extent_file_size);
	/*Convert From sectors to bytes */
	XI64ShiftL(&xsize_extent, &xsize_extent, 9);  

	/* Call to GetFreeBlocksWithoutLock when:
     1. EOF
	 2. New file.
	 3. fptr at the end of the file.
	    3.1 First write after the file was closed,set sized,.
		3.2 When we reached to the end of preallocated area.
		There's overlapping between 1 and 3.2
		    but we joined them both with OR for being on the safe side
		This function is used only in MOR, where only cuts at the beginning of file is done 
		and no holes in the middle of the file. In this case the max. possible fptr is the size
		from the extent file. It is equal to fsize + min offset.
	*/
  if ((pfile->at_eof) || (pfile->fptr_cluster == 0) || (XI64Equal(&xsize_extent,&pfile->fptr)) ) { /* fptr_cluster == 0 when file is new */
       /*Allocate two clusers */
		XI64Set(numbytes, &(pfile->pobj->plpart->xbytespcluster)); 
		XI64ShiftL(numbytes, numbytes, 1);

    /* fptr points to EOF, allocate new clusters and change alloced_size (among other things) */
#ifdef DEBUG
	  XDEBUG_LOW_REPORT_2 (0u, "new file or @End of File Size/Enlarge last extent to cluster bounadries or @End of Alloced Size/Add Extent&FAT, handle = %d, numbytes = %s",
		  handle, XI64ToChar (numbytes));
#endif
	  *nextLba = INVALID_LBA;	/* we reached EOF, there will be no next cluster. */
	  err = GetFreeBlocksWithoutLock(handle, numbytes, lba, 0, PC_FIRST_FIT );
	  if(XTVFS_SUCCEED == err){
        err = UpdateRangePointer(handle,numbytes);
	  }
	  return err;	
	}

	/*** fptr is NOT at EOF, allocate clusters from extent ***/
	/*  alloced_size is NOT changed */

	plpart = pfile->pobj->plpart;
	/*Get physical partition number*/
	ppartno = LPART_TO_PPART_NUMBER(plpart);
	/*Get logical partition type */
	lpart_type = LPART_TYPE(plpart);
	/*Get the physical partition of our llogical partition*/
	phpart = LPART_TO_PPART(plpart);

	/* calculate lbaOffset */
	XI64ShiftR(&xtemp, &pfile->fptr, LOG_SECTOR_SIZE); /* convert offset in byte to sectors */
	XI64GetLong(&xtemp, &high, &lbaOffset);
	lbaOffset += ExtentGetMinOffset(pfile->ext_file_mem_handle);

	/* convert size to sectors */
	XI64ShiftR(&xtemp, numbytes, LOG_SECTOR_SIZE); /* convert size to sectors */
	XI64GetLong(&xtemp, &high, &req_sec_size); /* required contiguous sectors */
	con_sec_size = req_sec_size;
	err = ExtentGet(pfile->ext_file_mem_handle, lbaOffset, &con_sec_size, &cur_ext, lba, nextLba, context);
	if ( err ) {
		XDEBUG_ERROR_3(0u,"ExtentGet failed, ext_handle = %d, lbaOffset = %lu, err = %d ",
		  pfile->ext_file_mem_handle, lbaOffset, err);
	  *nextLba = INVALID_LBA;
	  *lba = INVALID_LBA;
		SetContextErr(context, err);
		return err;
	}
	XDEBUG_LOW_REPORT_3 (0u, "use previous allocation, lbaOffset = %lu, con_sec_size = %lu, req_sec_size = %lu, ",
	   lbaOffset, con_sec_size, req_sec_size);
  	XDEBUG_LOW_REPORT_3 (0u, "cur_ext = %u, lba = "XSECTOR_FORMAT_STRING", nextLba = "XSECTOR_FORMAT_STRING,cur_ext, *lba, *nextLba);
	/* updating fptr_block. there are four different cases:
     1. nextLba == -1, con_sec_size <= req_sec_size
     ----+----+----+
         |    |\\EOF
     ----+----+----+
         ^
	 fptr_block
     2. nextLba != -1, con_sec_size <= req_sec_size
     ----+----+----+    +----
         |    |\\\\|    |
     ----+----+----+    +----
                        ^
			nextLba, fptr_block
     3. con_sec_size > req_sec_size (writing across cluster boundary)
     ----+----+----+----+----
         |    |\\\\|\\\\|
     ----+----+----+----+----
                   ^
		   fptr_block
     4. con_sec_size > req_sec_size 
        (writing to cluster boundary, when next cluster already allocated for us)
     ----+----+----+----+
         |    |\\\\|    |
     ----+----+----+----+
                   ^
		   fptr_block
 */


	if ( con_sec_size > req_sec_size ) {
		/* we got more than we bargined. ignore the rest of extent for now */
		con_sec_size = req_sec_size; 
		/* calculating fptr_block is based on the current LBA, cases 3,4 */
		next_fptr_block = *lba + con_sec_size;	
	}
	else {
	/* We have less consecutive sectors than we bargined in this extent (which could be an internal 
	      extent or the last one) - cases 1,2 in the above chart */
		if ( *nextLba == (LBA)(-1) ) {
		  /* We are in the last extent - case 1 */
		  next_fptr_block = *lba + con_sec_size - 1; /* -1 so we round down to cluster boundary */
		} 
		else {
			/* We are in a middle extent - case 2 */
			next_fptr_block = *nextLba;
		}
	}
	pfile->fptr_cluster = pc_sec2cluster(plpart, next_fptr_block - phpart->physical_partition_base); /*Is that correct ? */
	pfile->fptr_block = pc_cl2sector(plpart, pfile->fptr_cluster);

	/* convert size back to bytes */
	XI64SetLong(&xtemp, 0L, con_sec_size);
	XI64ShiftL(numbytes, &xtemp, LOG_SECTOR_SIZE);

	/** move fptr to the end of designated area **/
	XI64Add(&pfile->fptr, &pfile->fptr, numbytes);
	XTVFS_GetMinOffsetWithoutLock(handle, &temp_offset); 
	XI64Add(&temp_offset,&temp_offset ,&pfile->fptr); 

	FinodeGetMaxOffset(pfile->pobj, &xmax_offset);
  	pfile->at_eof = XI64GE(&temp_offset, &xmax_offset);

	/* update finode */
  	if ( ! XI64GE(&xmax_offset, &temp_offset) ) {
  		XI64Sub(&xtemp, &temp_offset, &xmax_offset);
		XI64Add(&fsize, &xtemp, &pfile->pobj->finode->fsize);		
		/* SetFsize is moved after possible SetAlSize */
		/* 
		Sanity check: make sure alloced_size is bigger than fsize 
		Previously was done unconditionally, really is necessary only
		after fsize change, so it is in the if ( ! XI64GE(&xmax_offset, &temp_offset) ) {
		*/
	if ( ! XI64GE( &pfile->pobj->finode->alloced_size, &fsize) ) {
		XDEBUG_ERROR_1(0u,"GetBlocksForWrite: alloced_size < fsize %s <",
		XI64ToChar(&pfile->pobj->finode->alloced_size));
		/* try and re-calc alloced_size from fsize */
		XI64SetLong(&xtemp, 0L, plpart->byte_into_cl_mask);
		XI64Add(&xtemp, &xtemp, &fsize);
#ifdef USE_64DIV
    XI64Div(&xtemp, &xtemp, &plpart->xbytespcluster);
    XI64Mul(&xtemp, &xtemp, &plpart->xbytespcluster);
#else
	XI64ShiftR(&xtemp, &xtemp, 9);
	XI64GetLong(&xtemp, &high, &low);
	if(high){
  		XDEBUG_ERROR_1(0u,"GetBlocksForWrite high = %ld, != 0", high);
	}
	XI64SetLong(&xtemp, high, ( low / plpart->secpalloc ) * plpart->secpalloc );
	XI64ShiftL(&xtemp, &xtemp, 9);
#endif  /* USE_64DIV */
	SetAlSize(pfile->pobj, &xtemp);
	}

		OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,lpart_type));
    	SetFsize(pfile->pobj, &fsize);
		pc_update_inode(pfile->pobj, TRUE, TRUE); /* ignore errors - nothing to do if fails */
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,lpart_type));
	}
	XDEBUG_LOW_REPORT_2 (0u, "GetBlocksForWrite finished, handle = %d, numbytes = %s", handle, XI64ToChar (numbytes));

	SetContextErr(context, err);
	return err;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetFreeBlocksWithoutLock(xtvfsFile handle,XI64* numbytes,LBA *lba, long start_cluster, int method )
/*!<
  \Description: allocate contiguous space for file. 
                allocate as many _contiguous_ blocks as it can (or numbytes).
		Requires FS locking before calling this function.
		Moves PC_FILE pointer to EOF, allocate at EOF, fptr is incremented accordingly.
		Since it is called from both XTVFS_GetFreeContigBlocks and from XTVFS_Write for 
		 stream files, reset the counter of the Anti Lube Chaneling mechanism here.
		
  \Parameters:  
      \- handle   : in , File handle. 
      \- numBytes : in , desirable number of contiguous bytes. 
                    out , actual number of contiguous bytes allocated.         
      \- lba      : out , LBA address of the begining of contiguous section. (if lba != 0).
      \- start_cluster : in, the cluster to start allocating from.
      \- method : in, the method to choose the chunk to allocate. 	  
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetFreeBlocksWithoutLock) /* automatically added */ 
	PC_FILE        *pfile;
	unsigned int   clustersize;
	XI64           tempnumbytes, end_record, xtemp, xsaved_max_offset;
	XTVFSSTATUS    stat = XTVFS_SUCCEED;
	unsigned long  lba_offset, lba_size = 0, cluster_offset = 0, cur_time, cur_time1;
	signed long    high;
	unsigned long  low, free_clusters;
	int		       context = ILLEGAL_CONTEXT;
	int	           ext_handle;
	unsigned long  n_cluster;
	unsigned long  net_hidden_clusters;
	int            ppartno;
	PHPARTITION    *phpart = 0;
	int            b_use_allocated = 0;
    char           file_name[16];

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"GetFreeBlocksWithoutLock")

	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::GetFreeBlocksWithoutLock Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}

#ifdef DEBUG
    XDBG_Printf("SZ@NDS: GetFreeBlocksWithoutLock handle = %d start\n ", handle);
#endif
    cur_time = XtvCurrentTime();

#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS 
	/* Reset DiskAccess counter */
	ResetDiskAccessCounter(PPARTNO_TO_DISKNO(ppartno));
#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */

    XI64Set(&tempnumbytes, numbytes);
    /* Is there a problem with the file or extent file ? */
	XERR_CHECK_RAISE(!GetExtHandle(handle, &ext_handle), stat, XTVFS_E_HANDLE);
	XERR_CHECK_RAISE(ext_handle, stat, XTVFS_E_HANDLE);
	/* No, continue */
	context = GetUserContext();
	clustersize = (unsigned int)pfile->pobj->plpart->bytespcluster;
	free_clusters = pfile->pobj->plpart->known_free_clusters;
    /* Get the offset of the end of the file, and set the file pointer to EOF */
	FinodeGetMaxOffset( pfile->pobj, &end_record);
	/* Translate the offset in bytes to offset in sectors (lba_offset) */
	XI64ShiftR(&end_record, &end_record, LOG_SECTOR_SIZE);
	XI64GetLong(&end_record, &high, &lba_offset);
    /* Check that number of bytes to allocated is at least 1 cluster size */
    XI64GetLong(numbytes, &high, &low);
	if((high == 0) &&(low < clustersize)) {
		XDEBUG_WARNING_2(0u," SZ@NDS: GetFreeBlocksWithoutLock: little numbytes = %ld %lu: !!!", high, low);
		XERR_CHECK_RAISE_S(0, stat, XTVFS_ERROR);
	}
	/* Enough bytes requested. Check if we use all the file allocated size. 
       If not, we will use it now */
	if(!XI64Equal(&pfile->pobj->finode->fsize, &pfile->pobj->finode->alloced_size)) {
    /* No, we didn't use all the allocated space. 
       Calculate : 
       1. The number of sectors used ny the file in the last used cluster (cluster_offset)
       2. Left disk space (tempnumbytes = allocated space - file size) */
		cluster_offset = CalculateClusterOffset(pfile, &tempnumbytes);
		/* The file didn't use all of the allocated disk space. Now use it, before 
          allocated additional disk space */
		XI64Set(numbytes, &tempnumbytes);
		b_use_allocated = 1;
	}
	/* if alloced_size got corrupted - we might end up here... */
	XERR_CHECK_RAISE(!XI64Negative(numbytes), stat, XTVFS_ERROR);

	/* Check free space against net hidden space.
      Note that if the disk size is smaller than the required net hidden space, the below 
	  condition will be true and the function will return no space error (since its free space
	  is always equal or less than the disk size, and it will be smaller than the required 
	  net hidden space) */
	net_hidden_clusters = (unsigned long) (STREAM_HIDDEN_CLUSTERS - STREAM_TOTAL_RELEASED_CLUSTERS);
    /*If hidden is defined and if we didn't use the alreay allocated memory*/
    if (net_hidden_clusters ) {
	    /* compute number of cluster to allocate */
	    /* Round number of cluster up (but note that numbytes should be an integer multiply of stream
	      cluster size) */
		XI64SetLong (&xtemp, 0, ((XULONG)(g_StreamAllocationUnit)*512L-1L)); 
		XI64Add (&xtemp, &xtemp, numbytes); 
		XI64ShiftR(&xtemp, &xtemp, LOG_SECTOR_SIZE); /* convert to sectors */
		XI64GetLong(&xtemp, &high, &low);
		n_cluster = (unsigned long)(low / g_StreamAllocationUnit); /* convert to clusters */
	    /* Check that the left disk space after this allocation is not below the required net reserved space */
	    if ( (free_clusters - GetSinglesCount(ppartno)) < (n_cluster + net_hidden_clusters) ) {
			XDEBUG_ERROR_4(0u,"OB@NDS : GetFreeBlocksWithoutLock : No space (free - single - #cl < net_Hidden), free = %lu, singles = %lu, n_cluster = %lu, net_Hidden = %lu !!!!!",
				free_clusters, GetSinglesCount(ppartno), n_cluster, net_hidden_clusters);
			XDBG_Printf ("OB@NDS : GetFreeBlocksWithoutLock: STREAM_HIDDEN_CLUSTERS = %u, STREAM_TOTAL_RELEASED_CLUSTERS = %u\n",
				STREAM_HIDDEN_CLUSTERS, STREAM_TOTAL_RELEASED_CLUSTERS);
			XERR_CHECK_RAISE_S(0, stat, XTVFS_E_NOSPC);
	    }
#ifdef DEBUG
		else {
			XDBG_Printf("OB@NDS : GetFreeBlocksWithoutLock : free = %u, singles = %u, n_cluster = %u, Hidden = %u\n",
				free_clusters, GetSinglesCount(ppartno), n_cluster, net_hidden_clusters);
		}
#endif	/* DEBUG */
	}

	stat = StreamSeek(handle, 0, XFS_SEEK_MODE_END, &xsaved_max_offset, 0);
	/* Extend the file by numbytes number of bytes */
	stat = po_extend_file(handle,numbytes,start_cluster,method,FALSE, &tempnumbytes);
	if(stat) {
		XDEBUG_WARNING_2(0u," SZ@NDS: GetFreeBlocksWithoutLock: po_extend_file failed,handle = %d:, stat =0x%x !!!", 
			handle, stat);
		XERR_GO_S(0);
	} else {
		if(XI64Equal0(&tempnumbytes)) {
			XDEBUG_WARNING_1(0u," SZ@NDS: GetFreeBlocksWithoutLock: po_extend_file failed,handle = %d: !!!", handle);
			XERR_CHECK_RAISE_S(0, stat, XTVFS_ERROR);
		}
	}
	/* The extend of the file succeeded */

	/* Calculate the lba to the new allocated space (fptr_cluster is the cluster number
     of the last cluster of the file before the extension) */ 
    *lba = pc_cl2sector(pfile->pobj->plpart,pfile->fptr_cluster) + phpart->physical_partition_base; /*FAT32*/
    /* Add offset within the cluster if there is any */
    *lba += cluster_offset;
	if(!b_use_allocated)
	{
		/* Calculate number of new sectors added (lba_size), and update extent if the extension check succeeded ? */
		if(XTVFS_SUCCEED == stat) {
			/* Calculate number of new sectors added (lba_size), and update extent */
			XI64Set(numbytes, &tempnumbytes);
			XI64ShiftR(&tempnumbytes, &tempnumbytes, LOG_SECTOR_SIZE);
			XI64GetLong(&tempnumbytes, &high, &lba_size);
			/* correct solusion in case of error is free allocated space and return error 
			but leaved without check not to change current behavior*/
			ExtentAdd(ext_handle, lba_offset, *lba, lba_size, context);
		}
	}
  
     /* Move fptr to EOF */
	 stat = StreamSeek(handle, 0, XFS_SEEK_MODE_END, &end_record, 0);
	if((XTVFS_E_EOF == stat) || (XTVFS_E_BOF == stat)){
		stat = XTVFS_SUCCEED;
	}
#ifdef DEBUG
    XDBG_Printf(" SZ@NDS:XTVFS: GetFreeBlocksWithoutLock: fptr_cluster %d: lba = %u\n", pfile->fptr_cluster, *lba);
    XDBG_Printf(" SZ@NDS:XTVFS: GetFreeBlocksWithoutLock: stat =0x%x,  end_record = %s\n", stat, XI64ToChar(&end_record));
#endif
         XI64Sub(&xtemp, &end_record, &xsaved_max_offset);
	if(XI64GR(numbytes, &xtemp) && !b_use_allocated){
 	     pc_mfile(file_name, pfile->pobj->finode->fname, pfile->pobj->finode->fext) ;
             XDBG_Printf(" GetFreeBlocksWithoutLock: end_record - xsaved_max_offset = %s", XI64ToChar(&xtemp));
		XDBG_Printf(" < numbytes = %s, file name = %s !!!!!", XI64ToChar(numbytes), file_name);
             XDBG_Printf(" end_record = %s\n", XI64ToChar(&end_record));
             XDBG_Printf(" xsaved_max_offset = %s\n", XI64ToChar(&xsaved_max_offset));
    }
XDEBUG_EXIT_POINT
	if(XTVFS_SUCCEED != stat){
		*lba  = 0xFFFFFFFF;		 /* For them, who do not pay attention on return code */
	}
	else {
		/* after allocating new contiguous blocks alloced_size must equal fsize,
		   unless we in PC_ALWAYS_TAKE_FIRST method, which takes only what we have in the first free chunk */
		if (pfile&& method != PC_ALWAYS_TAKE_FIRST) {		  
			assert( XI64Equal( &pfile->pobj->finode->fsize, &pfile->pobj->finode->alloced_size ) );
		}
	}
#ifdef DEBUG
	AnalizeGetFreeContiguousBlocksResults(ppartno, stat, *lba, GetUserContext());
#endif
    /* Send alert if the run time of the routine was too long */
    cur_time1 = XtvCurrentTime() - cur_time;
#ifdef DEBUG
    XDBG_Printf(" SZ@NDS:  GetFreeBlocksWithoutLock: %u msec \n", cur_time1);
#endif
	if(cur_time1 > CRITICAL_TIME) {
		XDEBUG_ERROR_1(0u," SZ@NDS: !!!!! GetFreeBlocksWithoutLock: %lu msec ", cur_time1);
	}

	SetContextErr(context, stat);
	return stat;
}


/*---------------------------------------------------------------------------*/
#undef FNAME_
#define FNAME_ "AllocateAndWriteStream"
#undef FTIME_
#define FTIME_ AllocateAndWriteStream_Time_
XTVFSSTATUS AllocateAndWriteStream(xtvfsFile handle,char *buffer,int numbytes,int* pbytesWritten)
/*!<
  \Description: Writing data to stream partition using DMA.
		If space is not enough - allocate two clusters.
		This function takes the smaphore and releases it, in a loop.
		If file was opened in APPEND mode: always write it EOF (posix definition).
		If write offset is after EOF, allocate the hole between EOF and the writing offset, before writing.
		This hole is allocated in a loop: the first chunk in the free list is taken each time and the semaphore is taken and release each iteration.
		
  \Parameters:  
      \- handle   : in , file handle, should be opened for write.
      \- buffer   : in , buffer address from which to write. buffer address MUST be aligned
      \- numBytes : in , number of byte to write (buffer size). this number also MUST meet 
                         alignment requirements.
      \- pbytesWritten : out , how many bytes were actually written.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AllocateAndWriteStream) /* automatically added */ 
	PC_FILE*            pfile;
	LPARTITION          *plpart;
	int                 context=0;
	XTVFSSTATUS         status = XTVFS_SUCCEED;
	XULONG              lcd = 0, align = 0, allocation_start, allocated_numsectors;
	XSECTOR				lba_allocation_start;
	XI64                xdeleted, xoffset_2_write, xmax_allocated_offset, xhole_start;
    int                 ppartno;
	int 				sem_taken = FALSE, hole_allocated_chunks_counter = 0;	
	unsigned long 		FTIME_ = 0;
	unsigned long   	refTime;
	unsigned long   	passedTime=0;
#ifdef XTVSER_FEATURE_PMON_ON	
	struct        		timeval	tv1, tv2, tv3;
	double				wait_time;
#endif

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("AllocateAndWriteStream")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"AllocateAndWriteStream")

	XDEBUG_LOW_REPORT_2(0u,"start. handle %d, numbytes %d", handle, numbytes);
  	
	/* Take time to check that command does not take very long */
	refTime = XtvCurrentTime();

	/* check pointer */
	if ( ! pbytesWritten ) {
		XDEBUG_ERROR_1(0u,"bad pointer pbytesWritten = %p", pbytesWritten);
		XERR_RAISE(status,XTVFS_E_ARGUMENT);
	}

	/* defualt value */
	*pbytesWritten = 0;
  
	/* check buffer alignment */
	XTVFS_DiskRequiredAlignment(0,&align, 0); /* get just alignment and not sector size */

	if ( (unsigned long)(buffer) & align ) {
		XDEBUG_ERROR_2(0u,"buffer address is not aligned : %p, align = %lu", 
			buffer, align);
		XERR_RAISE(status,XTVFS_E_ARGUMENT);
	}
	if ( numbytes <= 0 ) {
		XDEBUG_ERROR_1(0u,"numbytes (%d) <=0",numbytes);
		XERR_RAISE(status,XTVFS_E_ARGUMENT);
	}
	/* numbytes should be LCD of sector and alignment 
	   assuming sector and alignment are powers of 2 therefore LCD is the bigger 
	   of the two */
	lcd = ( SECTOR_ALIGN > align ) ? SECTOR_ALIGN : align;
	if ( numbytes & lcd ) {
		XDEBUG_ERROR_2(0u,"numbytes = %d not multiply of %lu", numbytes, lcd+1);
		XERR_RAISE(status,XTVFS_E_ARGUMENT);
	}

#ifdef XTVSER_FEATURE_PMON_ON 
	/* We call here to InWithPmon just for have the start times of the write
	    (in case there is no hole allocation)*/    
	InWithPmon(ppartno, &tv1, &tv2, &wait_time);
#else
	In(ppartno)
#endif
	sem_taken = TRUE;

	
	plpart = pfile->pobj->plpart;
  	
	context = GetUserContext();

	if (pfile->do_not_allocate_hole && !XI64Equal0(&pfile->seek_after_eof_fptr)){
		SetMinOffsetForEmptyFile(pfile);
	}

	/*** for append file - we MUST seek EOF and write there (posix definition) 
	        Note: we ignore here seek_after_eof_fptr since it meaningless in append mode***/
	if ( pfile->flag & PO_APPEND ) {
		status = StreamSeek(handle, 0, XFS_SEEK_MODE_END, &xmax_allocated_offset, 1);
		if ( status 
			&& (XTVFS_E_EOF != status) && (XTVFS_E_BOF != status)
			) {
			XDEBUG_ERROR_2(0u,"StreamSeek done for append failed, handle = %d, status = %d", 
				handle, status);
			XERR_GO(status==XTVFS_SUCCEED);
		}
	} else if (!XI64Equal0(&pfile->seek_after_eof_fptr) && !pfile->do_not_allocate_hole){
		/* Handle seek after EOF case*/
		XI64SetLong(&xdeleted, 0, pfile->pobj->finode->DeletedClusters);
		XI64Mul(&xdeleted, &xdeleted, &plpart->xbytespcluster);
		XI64Add(&xoffset_2_write, &pfile->seek_after_eof_fptr, &xdeleted);
		
		status = GetMaxOffset(pfile, &xmax_allocated_offset, 0);
		if (status) {
			XDEBUG_ERROR_2(0u,"GetMaxOffset failed. handle = %d, status = %x",handle, status);
			XERR_GO(status==XTVFS_SUCCEED);
		}	
		XDEBUG_WARNING_2(0U, "Write after EOF. offset = %s > xmax_allocated_offset (from extent) = %s",
						 XI64ToChar(&pfile->seek_after_eof_fptr), XI64ToChar1(&xmax_allocated_offset));
		xhole_start = xmax_allocated_offset; /* save it for print purpose*/
		while (XI64GR(&xoffset_2_write, &xmax_allocated_offset)) {
			/* If we should write after EOF, the hole (between EOF and the offset we want to write in) should be allocated now.
				StreamAllocate allocate the first chunk in the free list, so we call it in a while untill all the requested size is allocated*/
			status = StreamAllocate(handle, &xoffset_2_write, &allocation_start, &lba_allocation_start, &allocated_numsectors);
			if(status) {
				XDEBUG_ERROR_1(0u,"StreamAllocate failed. status = %x", status);	
				XERR_GO(status==XTVFS_SUCCEED);
			}
			hole_allocated_chunks_counter++;
			
			/* Release the semaphore in order to let other tasks run.
			    We don't call OutWithPmon here since for PMON, we need to measure times only for the write itself 
			    and not for te hole allocation */
			Out(ppartno,FNAME_,  FTIME_);
			sem_taken = FALSE;

			/* Take again the semaphore to keep allocating or to start writing */
#ifdef XTVSER_FEATURE_PMON_ON 
			/* We call here to InWithPmon just for have the start times of the write (in case this is the last iteration
			     in the loop). This override the previous calling (before the loop).*/	   
			InWithPmon(ppartno, &tv1, &tv2);
#else
			In(ppartno)
#endif
			sem_taken = TRUE;

			status = GetMaxOffset(pfile, &xmax_allocated_offset, 0);
			if (status) {
				XDEBUG_ERROR_2(0u,"GetMaxOffset failed. handle = %d, status = %x",handle, status);
				XERR_GO(status==XTVFS_SUCCEED);
			}
		}	
		
		if (XI64GE(&xmax_allocated_offset, &xoffset_2_write)) {
			/* Reset seek_after_eof_fptr */
			XI64SetLong(&pfile->seek_after_eof_fptr, 0L, 0L);
			/*
			We have 2 possible cases:
			1. Writing after EOF did not require new allocation. In this case we should seek forward to the writing point and set fsize accordingly.
			2. Writing after EOF require new allocation (done by StreamAllocate). In this case fptr points to the end of the last allocation and we
			   should return it back to the writing point and update fsize accordingly.
			*/
			status = StreamSeek(handle, &xoffset_2_write, XFS_SEEK_MODE_SET, 0, 0);
			if(status) {
				XDEBUG_ERROR_2(0u,"StreamSeek to %s failed. status = %x", XI64ToChar(&xoffset_2_write),status);
				XERR_GO(status==XTVFS_SUCCEED);
			}			
			SetFsize(pfile->pobj, &pfile->fptr);
		} 
		ARGSUSED_PVOID((PFVOID)&xhole_start);/* self assign to avoid warning of unused variable in release version */
		/* The hole been allocated. Lets prints some data regarding this */
		XDEBUG_LOW_REPORT_4(0u,"The hole been allocated in %d chunks. The hole allocateion start = %s, allocation end = %s, offset to write = %s", 
				hole_allocated_chunks_counter, XI64ToChar(&xhole_start), XI64ToChar1(&xmax_allocated_offset), XI64ToChar2(&xoffset_2_write));
	}

	/* Now allocate in a loop and write */
	status = WriteStreamWithoutLock(handle,buffer,numbytes,pbytesWritten);
	if (status) {
		XDEBUG_ERROR_2(0u,"WriteStreamWithoutLock failed. handle = %d, status = %x",handle, status);
		XERR_GO(status==XTVFS_SUCCEED);
	}

XDEBUG_EXIT_POINT
	if (sem_taken == TRUE) {
#ifdef	XTVSER_FEATURE_PMON_ON	
		OutWithPmon(ppartno,FNAME_,FTIME_,&tv2, &tv3, &wait_time, pbytesWritten);
#else
		Out(ppartno,FNAME_,  FTIME_);
#endif	
	}
	
	if (timePassed (refTime, IO_TIME_TH, &passedTime)) {
		XDEBUG_WARNING_2(0U, "status = 0x%x. AllocateAndWriteStream tooks %lu (mSec). ", status, passedTime);
	} else {
		XDEBUG_LOW_REPORT_2(0U, "status = 0x%x. AllocateAndWriteStream tooks %lu (mSec).", status, passedTime);
	}
	
    /*Set fptr_range to 0 for indicating that there's no range used by drivers except current cluster fptr points to*/
	pfile->fptr_range = 0;

	SetContextErr(context, status);
	return status;

}


XTVFSSTATUS WriteStreamWithoutLock(xtvfsFile handle,char *buffer,int numbytes,int* pbytesWritten)
/*!<
  \Description: Writing data to stream partition using DMA.
		If space is not enough - allocate two clusters.
		The smaphore is taken before calling this function..
		If file was opened in APPEND mode: always write it EOF (posix definition).
		The semaphore should be taken before calling this function.
		
  \Parameters:	
	  \- handle   : in , file handle, should be opened for write.
	  \- buffer   : in , buffer address from which to write. buffer address MUST be aligned
	  \- numBytes : in , number of byte to write (buffer size). this number also MUST meet 
						 alignment requirements.
	  \- pbytesWritten : out , how many bytes were actually written.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WriteStreamWithoutLock) /* automatically added */ 
	PC_FILE*            pfile;
	LPARTITION          *plpart;
	XULONG              low, sec2write, n_blocks_left;
	XLONG               high, n_left = numbytes, bytes2write;
	XSECTOR				saved_fptr_block;
	XI64 				xsaved_fptr, xsaved_max_offset, x_alloc, xdeleted, xsize;
	LBA                 lba = 0,nextLba = 0;	
	int					fptr_block_case = 0;
	PHPARTITION        *phpart = 0;	
    int                 ppartno;
	XTVFSSTATUS			status= XTVFS_ERROR;

	XDEBUG_LOW_REPORT_2(0u,"start. handle %d,  numbytes %d", handle, numbytes);

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"WriteStreamWithoutLock")    
	plpart = pfile->pobj->plpart;

	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"Physical partition(= %d) is not supported",ppartno);
		XERR_RAISE(status,XTVFS_E_DEVICE);
	}	

	/* check fptr alignment */
	XI64GetLong(&pfile->fptr, &high, &low);
	if ( low & SECTOR_ALIGN ) {
		XDEBUG_ERROR_1(0u,"file pointer is not aligned to sector: %lu", low);
		XERR_RAISE(status,XTVFS_E_ARGUMENT);
	}

	XI64Set(&xsaved_fptr, &pfile->fptr);
	FinodeGetMaxOffset(pfile->pobj, &xsaved_max_offset);
	/* save fptr, to increment it according to write command
	   GetFreeBlocks changes the fptr values according to allocated values. 
	*/

	/*** main loop ***/
	/* as long as we have data to write: 
	   > GetFreeBlocks
	   > write data to LBA returned from GetFreeBlocks
	*/

	n_left = numbytes;
	while ( n_left ) { 

		saved_fptr_block = pfile->fptr_block; /* in case GetFreeBlocks fails */

		/* get LBA and contiguous blocks */
		/* Get cluster size */
		XI64Set(&x_alloc, &(plpart->xbytespcluster)); 
		/* Allocate two cluster each time for stream file only */
		if ( pfile->ext_file_mem_handle ) {
			XI64ShiftL(&x_alloc, &x_alloc, 1);  
		}
        /*Ohad -  i changed that for not allocating 2 clusters when we have enough for this request*/
        XI64SetLong(&x_alloc,0L,n_left);
		status = GetBlocksForWrite(handle, &x_alloc, &lba, &nextLba); 

		if ( status || lba == (unsigned long)(-1) ) {
			/* restore LBA  */
			lba = saved_fptr_block + GET_PPART_BASE(phpart); /* offset in lba and not in fptr_block */
			nextLba = saved_fptr_block + GET_PPART_BASE(phpart);
			fptr_block_case = 2;	/* case for restoring */
			break;
		}
    
		XI64ShiftR(&x_alloc, &x_alloc, LOG_SECTOR_SIZE); /* convert alloc size form bytes to sectors */
		XI64GetLong(&x_alloc, &high, &sec2write);   /* how many sectors left in contiguous area */

		/* how many sectors we actually need to write */
		n_blocks_left = (n_left + SECTOR_ALIGN) >> LOG_SECTOR_SIZE;
 
		/* there are four scenarios regarding the computation of the next fptr_block
		   look at the GetBlocksForWrite to see detailed documentation... */
		if ( sec2write > n_blocks_left ) {
			/* cases 3,4 - we didn't reach the end of a contiguous area */
			sec2write = n_blocks_left; /* don't write more than the data we have... */
			fptr_block_case = 3;
		} 
		else {
			/* cases 1,2 - we reached the end of a contiguous area, check if there is another extent */
			if ( nextLba == (LBA)(-1) ) {
				/* No another extent */
				fptr_block_case = 1;
			} 
			else {
				/* Another extent exists */
				fptr_block_case = 2;
			}
		}
		/* update x_alloc according to sec2write */
		XI64SetLong(&x_alloc, 0L, sec2write);
		XI64ShiftL(&x_alloc, &x_alloc, LOG_SECTOR_SIZE);
		/* write the data */
		/* lba includes partition_base therefore RAW mode should be used ! */
		if ( ! devio_write(ppartno, lba, (byte*)buffer, sec2write, TRUE) ) {
			XDEBUG_ERROR_4(0U, "devio_write failed, ppartno = %d, lba = "XSECTOR_FORMAT_STRING", buffer = %lu, sec2write = %lu",
				ppartno, lba, (XULONG)buffer, sec2write);
			status = XTVFS_ERROR;
			break;
		}
		/* update counters */
		bytes2write = sec2write << LOG_SECTOR_SIZE;
		n_left -= bytes2write;
		buffer += bytes2write;
		*pbytesWritten += (int) bytes2write;
	} /* while n_left */

	/* update PC_FILE pointer and FINODE data */
	XI64SetLong(&x_alloc, 0L, *pbytesWritten);
	XI64Add(&pfile->fptr, &xsaved_fptr ,&x_alloc);
	/* fptr_block doesn't contain partition_base offset, LBA returned from GetFreeBlocks
	   contain that offset.
	   see GetBlocksForWrite for documentation regarding fptr_block_case.
	*/
	switch (fptr_block_case) {
	case 1:
		lba = lba + sec2write - 1;	/* round down */
		break;
	case 2:
		lba = nextLba;
		break;
	case 3:
		lba = lba + sec2write;	/* no round down */
		break;
	default:
		assert( 0 );		/* no way we reach here!!! */
		XDEBUG_ERROR_1(0u,"fptr_block_case = %d", fptr_block_case);
		status = XTVFS_ERROR;
    
	}
	pfile->fptr_cluster = pc_sec2cluster(plpart, lba - GET_PPART_BASE(phpart));
	pfile->fptr_block = pc_cl2sector(plpart, pfile->fptr_cluster); /* round down */
  
	XI64SetLong(&xdeleted, 0, pfile->pobj->finode->DeletedClusters);
	XI64Mul(&xdeleted, &xdeleted, &plpart->xbytespcluster);
	XI64Add(&xsize, &pfile->fptr, &xdeleted);
  
	/* update PC_FILE, FINODE data */
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	if (XI64GE(&xsize, &xsaved_max_offset) ) {
		SetFsize(pfile->pobj, &pfile->fptr);
		XI64Sub(&xsize, &pfile->pobj->finode->alloced_size, &pfile->pobj->finode->fsize);
		if(XI64GE(&xsize, &pfile->pobj->plpart->xbytespcluster)){
			pfile->pobj->finode->openflags |= OF_PREALLOCATE;
		} else {
			pfile->pobj->finode->openflags &= ~OF_PREALLOCATE;
		}
	}
	pc_update_inode(pfile->pobj, TRUE, TRUE); /* update the changes on the disk */
	/* there's nothing much to do if updates failed... */
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));

	pfile->at_eof = XI64GE(&pfile->fptr, &pfile->pobj->finode->alloced_size);

	XDEBUG_LOW_REPORT_3(0U, "finished : status = %x bytes written = %u, preallocate = 0x%x", 
				status, *pbytesWritten, pfile->pobj->finode->openflags & OF_PREALLOCATE);

XDEBUG_EXIT_POINT

	return status;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS ReadDMAWithoutLock( xtvfsFile handle, char *buffer, int numbytes, int *pbytesRead)
/*!<
  \Description: Read data from stream partition using DMA.
                Requires FS locking before this function is called.

  \Parameters:  
      \- handle   : in , file handle.
      \- buffer   : in , buffer address to which date is written. buffer address MUST be aligned
      \- numBytes : in , number of byte to read (buffer size). this number also MUST meet 
                         alignment requirements.
      \- pbytesRead : out , how many bytes were actually read.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ReadDMAWithoutLock) /* automatically added */ 
	PC_FILE*            pfile;
	LPARTITION          *plpart;
	int                 context, cur_ext /* unused */;
	XTVFSSTATUS         stat = XTVFS_SUCCEED, low_stat = XTVFS_SUCCEED;
	XULONG              low, lcd = 0, align = 0, lbaOffset, con_sec_size, req_sec_size;
	XLONG               high, n_left = numbytes, bytes2read;
	XI64                xtemp;
	LBA                 lba, nextLba;
    int                 ppartno;
	PHPARTITION         *phpart = 0;

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("ReadDMAWithoutLock")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"ReadDMAWithoutLock")

#ifdef DEBUG
	XDBG_Printf("\nSZ@NDS: ReadDMA: arguments: handle = %d, buffer = 0x%x, numbytes = %d\n",
				handle, (XULONG)buffer, numbytes);
#endif

	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::ReadDMAWithoutLock Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}
	
	context = GetUserContext();
	/* check pointer */
	if ( ! pbytesRead ) {
		XDEBUG_ERROR_1(0u,"SZ@NDS: ReadDMA: bad pointer pbytesRead = %p !!!!!", pbytesRead);
		stat = XTVFS_E_ARGUMENT;
		SetContextErr(context, stat);
		return stat;
	}

	/* check numbytes */
	if ( numbytes <= 0 ) {
		XDEBUG_ERROR_1(0u,"SZ@NDS: ReadDMA: numbytes <=0, numbytes = %d !!!!!", numbytes);
		stat = XTVFS_E_ARGUMENT;
		SetContextErr(context, stat);
		return stat;
	}

	/* defualt value */
	*pbytesRead = 0;

	/* check fptr alignment */
	XI64GetLong(&pfile->fptr, &high, &low);
	if ( low & SECTOR_ALIGN ) {
		XDEBUG_ERROR_1(0u,"SZ@NDS: ReadDMA: file pointer not aligned to sector: %lu!!!!!", low);
		stat = XTVFS_E_ARGUMENT;
		SetContextErr(context, stat);
		return stat;
	}

	/* check buffer alignment */
	XTVFS_DiskRequiredAlignment(PPARTNO_TO_DISKNO(ppartno),&align, 0); /* sector size not required */
	if ( (unsigned long)(buffer) & align ) {
		XDEBUG_ERROR_2(0u,"SZ@NDS: ReadDMA: buffer not aligned : buffer = %p, align = %lu !!!!!", buffer, align);
		stat = XTVFS_E_ARGUMENT;
		SetContextErr(context, stat);
		return stat;
	}
  
	/* numbytes should be LCD of sector and alignment 
	   assuming sector and alignment are powers of 2 therefore LCD is the bigger 
	   of the two */
	lcd = ( SECTOR_ALIGN > align ) ? SECTOR_ALIGN : align;
	if ( numbytes & lcd ) {
		XDEBUG_ERROR_2(0u,"SZ@NDS: ReadDMA: numbytes = %d not multiply of %lu!!!!!", numbytes, lcd);
		stat = XTVFS_E_ARGUMENT;
		SetContextErr(context, stat);
		return stat;
	}
	/* if we got here, the arguments are ok */

#ifdef ANTI_LUBE_CHAN_RANDOM_SEEKS 
	/* Reset DiskAccess counter */
	ResetDiskAccessCounter(PPARTNO_TO_DISKNO(ppartno));
#endif /* ANTI_LUBE_CHAN_RANDOM_SEEKS */

	plpart = pfile->pobj->plpart;

	/* Set the cluster and block file pointers if not already set   */
	_synch_file_ptrs(pfile);

	/*  how many bytes can be read from current fptr to EOF ? */
	XI64Sub(&xtemp, &pfile->pobj->finode->fsize, &pfile->fptr);
	XI64GetLong(&xtemp, &high, &low);
	if((!high) && ( ((XULONG)numbytes) > low)) {
#ifdef DEBUG
		XDBG_Printf("\nSZ@NDS: ReadDMA: near EOF, required to read more than available, high = %u, numbytes = %u, low = %u\n", high, numbytes,low);
#endif
		n_left = (int)low;
		stat = XTVFS_E_EOF;		/* we will read as much as we can and return EOF error */
	}
	while (n_left) {
		/* calculate offset for extent */
		XI64ShiftR(&xtemp, &pfile->fptr, LOG_SECTOR_SIZE); /* convert offset in byte to sectors */
		XI64GetLong(&xtemp, &high, &lbaOffset);
		lbaOffset += ExtentGetMinOffset(pfile->ext_file_mem_handle);
    
		/* convert size to sectors */
		req_sec_size = (n_left + SECTOR_ALIGN) >> LOG_SECTOR_SIZE; /* required sectors to read */
		con_sec_size = req_sec_size;

		/* get contiguous blocks from extent */
		/* don't use stat here, if we set stat to EOF it will not save that state. */
		low_stat = ExtentGet(pfile->ext_file_mem_handle, lbaOffset, &con_sec_size, &cur_ext, &lba, &nextLba, context);
		if ( low_stat ) {
			XDEBUG_ERROR_3(0u,"SZ@NDS ReadDMAWithoutLock: failed to get contiguous allocated blocks. ext_handle = %d, lbaOffset = %lu, stat = %d!!!!!", 
				pfile->ext_file_mem_handle, lbaOffset, stat);
			stat = low_stat;
			break;
		}

		if ( con_sec_size > req_sec_size ) {
			/* we got more than we bargined */
			con_sec_size = req_sec_size;
			/* next fptr_block is rounding LBA to cluster boundary. */
			nextLba = lba + con_sec_size; /* case 3,4 look at GetBlocksForWrite for details */
		} 
		else {
			/* we read to the end of an extent */
			if ( nextLba == (LBA)(-1) ) {
				/* case 1: reading to the EOF */
				nextLba = lba + con_sec_size - 1; /* round down block number */
			} 
			/* in case 2 (fptr needs to point to next extent) nextLba = nextLba - no need to change! */
		}

		/* read ! */
		/* lba includes partition_base therefore RAW mode should be used ! */
		if ( ! devio_read(ppartno, lba, (byte*)buffer, con_sec_size, TRUE) ) { 
			XDEBUG_ERROR_4(0u,"SZ@NDS ReadDMAWithoutLock: devio_read failed, ppartno = %d, lba = "XSECTOR_FORMAT_STRING", buffer = %p, con_sec_size = %lu !!!!!",
				ppartno, lba, buffer, con_sec_size);
			stat = XTVFS_E_HARDWARE;
			break;
		}

		/*  update counters */
		bytes2read = con_sec_size << LOG_SECTOR_SIZE;
		buffer += bytes2read;
		*pbytesRead += (int) bytes2read;
		n_left -= bytes2read; 

		/* update PC_FILE pointer */
		XI64SetLong(&xtemp, 0L, bytes2read);
		XI64Add(&pfile->fptr, &pfile->fptr, &xtemp);
		pfile->fptr_cluster = pc_sec2cluster(plpart, nextLba - GET_PPART_BASE(phpart));
		pfile->fptr_block = pc_cl2sector(plpart, pfile->fptr_cluster);
	} /* while n_left */

	/*** only exit point of the function ***/

	/* if fptr exceed file size, bring it back to EOF */
	if (XI64GE(&pfile->fptr, &pfile->pobj->finode->fsize)) {
		XI64Set(&pfile->fptr, &pfile->pobj->finode->fsize);
	}
	pfile->at_eof = XI64GE(&pfile->fptr, &pfile->pobj->finode->fsize);

#ifdef DEBUG
	XDBG_Printf("\nSZ@NDS: ReadDMAWithoutLock finished : stat = %x bytes read = %u\n", stat, *pbytesRead);
#endif

	SetContextErr(context, stat);
	return stat;
       
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS StreamSeek(xtvfsFile handle, XI64 *offset, XFS_SEEK_MODE origin, XI64 *newOffset, int b_read)
/*!<
  \Description: performing seek operation using extent
  > compute new fptr 
  > check new offset's alignment
  > retrieving LBA using ExtentGet
  > converting LBA to cluster value
  > adjusting pointers at file descriptor

  Note: ERTFS works with relative offset, we use absolute offset (from the recording start)
  \Parameters:  
  \- handle    : in, file handle for which we want to seek
  \- offset    : in, desired new offset
  \- origin    : in, where to compute the offset from 
  \- newOffset : out, what is the actual offset
  \Returns: XTVFS_SUCCEED if ok
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StreamSeek) /* automatically added */ 
	PC_FILE       *pfile;
	LPARTITION    *plpart;
	XI64          xoffset, file_pointer, /* absolute offset, unlike fptr */
				  xtemp, saved_fptr, xfile_offset, /* cut size */
				  xmax_offset;
	int           context, extent /* meaningless */;
	XTVFSSTATUS   stat = XTVFS_SUCCEED, stat_flag = XTVFS_SUCCEED;

	XULONG        low, min_sector_offset, deleted_sectors, lba_offset,/* abs stream offset */
					saved_fptr_cluster, size = 0 /* meaningless */;
	XSECTOR 	  saved_fptr_block, lba, unused_nextLba;
	XLONG         high;
    int           ppartno;
	PHPARTITION   *phpart = 0;

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"StreamSeek")

#ifdef DEBUG
	XDBG_Printf("\nSZ@NDS: StreamSeek started : handle = %d, offset = %s, origin = %d\n",
				handle, XI64ToChar(offset), origin);
#endif
	context = GetUserContext();
 	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::StreamSeek Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}

	/* calculate xfile_offset, used for absolute <-> relative translation for file_pointer and newOffset */
	min_sector_offset = ExtentGetMinOffset(pfile->ext_file_mem_handle);
	XI64SetLong(&xfile_offset, 0L, min_sector_offset);
	XI64ShiftL(&xfile_offset, &xfile_offset, LOG_SECTOR_SIZE);
	
	context = GetUserContext();
 
	if(!offset) {
		XI64SetLong(&xoffset, 0L, 0UL);
		offset = &xoffset;
	}

	plpart = pfile->pobj->plpart;
	pfile->do_not_allocate_hole = 0;
	GetMaxOffset(pfile, &xmax_offset, b_read);
	switch ( origin ) {
	case (XFS_SEEK_MODE_SET):
		XI64Set(&file_pointer, offset);
		break;
	case (XFS_SEEK_MODE_CUR):
		deleted_sectors = pfile->pobj->finode->DeletedClusters * pfile->pobj->plpart->secpalloc;
		if(deleted_sectors != min_sector_offset){ 
			assert((XFS_SEEK_MODE_CUR != origin) || (deleted_sectors == min_sector_offset));
			return XTVFS_ERROR;
		}
		if (!XI64Equal0(&pfile->seek_after_eof_fptr)) {
			/* This is Seek after "seek after EOF"*/
			XI64Add(&file_pointer, &pfile->seek_after_eof_fptr, offset);
		} else {
			XI64Add(&file_pointer, &pfile->fptr, offset);
		}
		XI64Add(&file_pointer, &file_pointer, &xfile_offset);
		break;
	case (XFS_SEEK_MODE_END):
		XI64Add(&file_pointer, &xmax_offset, offset);
		break;
	case XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC:
		/* This mode is only for empty file */
		if (!XI64Equal0(&xmax_offset)){
			XDEBUG_ERROR_1(0u,"XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC can be used only for empty files. handle = %d", handle);
			XERR_RAISE(stat, XTVFS_ERROR);
		}		
		/* In this mode offset should be cluster aligned */
		XI64ShiftR(&xtemp,offset,LOG_SECTOR_SIZE);	/* Convert from bytes to sectors */
		XI64GetLong(&xtemp, &high, &low);
		assert(high==0);
		if ( low % plpart->secpalloc) {
			XDEBUG_ERROR_1(0u,"SZ@NDS: StreamSeek: mode is XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC but offset is not cluster aligned, low = %lu !!!!!", low);
			XERR_RAISE(stat, XTVFS_E_ARGUMENT);
		}

		assert(pfile->pobj->finode->opencount <= 1);
		XI64Set(&file_pointer, offset);		
		pfile->do_not_allocate_hole = 1;
		break;
	default:
		XDEBUG_ERROR_1(0u,"SZ@NDS: StreamSeek: wrong origin value %d !!!!!", origin);
		XERR_RAISE(stat, XTVFS_E_INVAL);
	}

	/* check offset alignment */
	XI64GetLong(&file_pointer, &high, &low);
	if ( low & SECTOR_ALIGN ) {
		XDEBUG_ERROR_1(0u,"SZ@NDS: StreamSeek: offset is not sector aligned, low = %lu !!!!!", low);
		XERR_RAISE(stat, XTVFS_E_ARGUMENT);
	}

	/* if file pointer is outside file range, we move it back into range
	   seek, and notify with an appropriate error message.
	   if file pointer is negative - we try to seek at BOF (chopped area) */
	if (XI64GR(&xfile_offset, &file_pointer)) {
		XDBG_Printf("SZ@NDS: StreamSeek: xfile_offset = %s > ", 
					XI64ToChar(&xfile_offset));
		XDEBUG_ERROR_1(0u," file pointer = %s!!!!!", XI64ToChar(&file_pointer));
		stat_flag = XTVFS_E_BOF;
		file_pointer = xfile_offset;
	}
	/* if file size is smaller than new file pointer - we seek beyond EOF */
	if (  XI64GR(&file_pointer,  &xmax_offset) ) {
	    /* save file_pointer in seek_after_eof_fptr in order to allocate the hole (between current max_offset and file_pointer) on XTVFS_Write*/
	    /* Note: We do it also in append mode although seek have no meaning for this mode (writing in append mode is always in the end and read 
	                   return EOF when seek_after_eof_fptr is set) but we want to keep here posix behavior also for MOR*/
		/* translate lba into seek_after_eof_fptr */
		XI64Sub(&pfile->seek_after_eof_fptr, &file_pointer, &xfile_offset);				
		XDEBUG_WARNING_2(0u,"Seek after EOF: file pointer (%s) > file size (%s)",XI64ToChar(&file_pointer), XI64ToChar1(&xmax_offset));
		/* When seeking after EOF, fptr should point to EOF. */
		XI64Set(&file_pointer, &xmax_offset);
	} else {
		/* we are not seeking after EOF, so we can reset seek_after_eof_fptr */
		XI64SetLong(&pfile->seek_after_eof_fptr, 0L, 0L);			
	}

	/* convert byte offset to lba offset */
	XI64ShiftR(&xtemp, &file_pointer, LOG_SECTOR_SIZE);
	XI64GetLong(&xtemp, &high, &lba_offset);

	/* If file is zero size'd. were there   */
	if (XI64Equal0(&pfile->pobj->finode->fsize)) {
		if(newOffset){
			if (!XI64Equal0(&pfile->seek_after_eof_fptr)){
				XI64Add(newOffset, &pfile->seek_after_eof_fptr, &xfile_offset);				
		 	} else {
				XI64Set(newOffset, &xfile_offset);
		 	}
		}
		if ( XI64Equal(&file_pointer, &xfile_offset) ){
			stat = XTVFS_SUCCEED;
		} else if ( XI64GE(&file_pointer, &xfile_offset) ){
			stat = XTVFS_E_EOF;
		} else {
			stat = XTVFS_E_BOF;
		}
		goto func_exit;
	}

	/* seeking EOF is problematic using extent, since there is no extent starting there.
	   therefore, we will seek one sector before EOF. the fptr_cluster and fptr_block 
	   are the same as of EOF. In case we passed EOF, ExtentGet will return an EOF error */
	if ( XI64Equal( &file_pointer, &xmax_offset) ) {
		lba_offset--;
	}

	XI64Set(&saved_fptr, &pfile->fptr);
	saved_fptr_block = pfile->fptr_block;
	saved_fptr_cluster = pfile->fptr_cluster;

	stat = ExtentGet(pfile->ext_file_mem_handle, lba_offset, &size, &extent, (LBA*)&lba, &unused_nextLba, context);
	if ( stat ) { 
		/* fix the damage and exit */
		XI64Set(&pfile->fptr, &saved_fptr);
		pfile->fptr_block = saved_fptr_block;
		pfile->fptr_cluster = saved_fptr_cluster;
		goto func_exit;
	} else {
		/* ExtentGet succeeded, we want to signal by the stat_flag */
		stat = stat_flag;
	}
	lba -= GET_PPART_BASE(phpart); /* given LBA includes the partition base... */


	/* translate lba into fptr */
	XI64Sub(&pfile->fptr, &file_pointer, &xfile_offset);
	/*
	   fptr could be bigger than allocated size only for GCed files since
	   the location of the holes is unknown and the hole is not only at the beginning
	   of the file (i.e. cut).
	   Currently GC is only used in fusion where StreamSeek is only used with 
	   XFS_SEEK_MODE_END during write so it is not an issue.
	   For read StreamSeek is not used.
	   In cunit tests we may get to the situation where GC is used in non-Fusion
	   systems (windows and MOR).
	   The code below is commented out since otherwise read operation may fail
	   with EOF in ReadDMAWithoutLock though we are not at EOF.
	   
	if(XI64GR(&pfile->fptr, &pfile->pobj->finode->alloced_size)){
		pfile->fptr = pfile->pobj->finode->alloced_size;
	}
	*/
	
	pfile->fptr_cluster = pc_sec2cluster(plpart, lba);
	/* make sure block fits with cluster, we don't want lba inside a cluster. */
	pfile->fptr_block = pc_cl2sector(plpart, pfile->fptr_cluster);

	/* at_eof = 1 if current offset is equal to max offset for write */
	if(b_read){
		GetMaxOffset(pfile, &xmax_offset, 0);
	}
	pfile->at_eof = XI64GE(&file_pointer, &xmax_offset);
 
	if(newOffset){
		if (!XI64Equal0(&pfile->seek_after_eof_fptr)){
			XI64Add(newOffset, &pfile->seek_after_eof_fptr, &xfile_offset);				
		} else {
			XI64Set(newOffset, &file_pointer);
		}
	}

 XDEBUG_EXIT_POINT 
 func_exit:
	SetContextErr(context, stat);
	return stat;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS CutDataHead(xtvfsFile handle, XULONG size)
/*!<
  \Description: Cuts <size> number of bytes from a specified data file.
   1. Check that the file has a write access privilege.
   2. Convert size in bytes to size in clusters .
   3. Get the number of the first cluster of the file
   4. Loop on the cut block size in clusters, to find the number of the last cluster to cut,
      and also release the cut clusters.
   5. Set the first cluster of the file to the first cluster after the cut block.
   6. Calculate the new size and the new allocated size and set them
   7. Flush the file indoe to disk.
   8. Flush the file to disk.
  \Parameters:  
      \- handle : in, Data file handle 
	  \- size   : in, Size (number of bytes) to cut.
  \Returns: 1 if ok, 0 if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CutDataHead) /* automatically added */ 
	CLUSTERTYPE		cluster, nextcluster;
	LPARTITION      *plpart;
	int				n;
	PC_FILE         *pfile;
	XI64			xsize, xtmp;
	XTVFSSTATUS		ret;
    int             ppartno;

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"CutDataHead")

#ifdef DEBUG
	XDBG_Printf("SZ@NDS CutDataHead: handle = %d, size = %u \n", handle, size);
#endif

	/* Check that the file has a write access privilege */
	if (!pfile->pobj) {
		set_errno(XTVFS_ERROR);
		return (XTVFS_ERROR);
	}
	/* Convert size in bytes to size in clusters */
	plpart	= pfile->pobj->plpart;
	assert(plpart->bytespcluster);
	n = (int)(size / plpart->bytespcluster);
	if(size != n * plpart->bytespcluster) {
		set_errno(XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}
	/* If the file is opened more than once, a problem of synchronization may occur, because we 
	    don't update the file offset and pointers (PC_FILE fptr, fptr_cluster and fptr_block fields) of
		all the open instances of the file. We solve this problem internally for the extent files */
	if( (pfile->pobj->finode->opencount > 1) && (!IsFileExtent(pfile->pobj)) ){
		XDEBUG_ERROR_1(0u,"SZ@NDS !!!!! CutDataHead: opencount = %d !!!!! ", pfile->pobj->finode->opencount);
	}
    /* Get the number of the first cluster of the file */
	cluster = pc_finode_cluster(plpart, pfile->pobj->finode); /* FAT32 */
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	/* Loop on the cut block size in clusters, to find the number of the last cluster to cut
	   and also release the clusters in FAT */
	while (n--) {
		nextcluster = pc_clnext(plpart , cluster);
		pc_clrelease(plpart , cluster);
		cluster = nextcluster;
		/* If cluster = 0, it can be or because EOF or because an error. If n >0 , it is error */
		if ( (!cluster) && n ) {
			XDEBUG_ERROR_1(0u,"OB@NDS : CutDataHead : Error, cluster = 0, but n (=%d) > 0 !!!!!",n);
		}
	}
	/* Set the first cluster of the file to the first cluster after the cut block */
	pc_pfinode_cluster(plpart, pfile->pobj->finode, cluster);
	/* Calculate the new size and the new allocated size and set them */
	XI64SetLong(&xsize, 0, size);
	XI64Sub(&xtmp, &pfile->pobj->finode->alloced_size, &xsize);
	SetAlSize(pfile->pobj, &xtmp);
	XI64Sub(&xtmp, &pfile->pobj->finode->fsize, &xsize);
	SetFsize(pfile->pobj, &xtmp);
	/* Flush the file indoe to disk */
	pc_update_inode(pfile->pobj, TRUE, TRUE);
	/* Flush the file to disk */
	ret = _po_flush(pfile);
	_synch_file_ptrs(pfile);
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));

#ifdef DEBUG
	XDBG_Printf("SZ@NDS CutDataHead: succeed \n");
#endif

	set_errno(ret);
	return ret;
}
/*---------------------------------------------------------------------------*/
#ifdef DEBUG
static void CheckChain(LPARTITION * plpart, CLUSTERTYPE	start_cluster, CLUSTERTYPE clno, XULONG	clusters_count)
/*!<
  \Description: Check validity of cluster chain, when given the start cluster, the end cluster, 
                and number of clusters between them.
                USED ONLY FOR DEBUG PORPUSES !.
   \Parameters:  
      \- plpart         : in, Pointer to logical partition's LPARTITION data structure.
	  \- start_cluster  : in, Start cluster to check from.
	  \- clno           : in, The last cluster number expected.
	  \- clusters_count : in, Expected number of clusters from start_cluster to clno.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckChain)
	CLUSTERTYPE		nextcluster, cluster = start_cluster;
	XULONG			i;

	/* Run through the FAT, from start_cluster, clusters_count times */
	for(i = 0; i< clusters_count - 1; i++) {
		nextcluster = pc_clnext(plpart , cluster);
		cluster	= nextcluster;
	}
	/* Check if reached to clno cluster number */
	if(cluster != clno) {
		XDEBUG_ERROR_2(0u, "SZ@NDS: StreamFileDivide:cluster = %lu != clno = %lu !!!!!", cluster, clno);
		XDBG_Printf(" SZ@NDS: start cluster = %u, i = %d \n", start_cluster, i);
		ASSERT_OR_PRINT_NO_DISK(cluster == clno); 
	}
}
#endif /* DEBUG */

/*---------------------------------------------------------------------------*/
XTVFSSTATUS StreamFileDivide(PC_FILE *pfile, BLOCKT	blockno, XULONG	size, char *newFileName, int context)
/*!<
 \Description: Divide Stream file.
   1. Validate the size parameter.
   2. Get the first and last cluster numbers of the copied block.
   3. Create and open the new file to save the copied block in.
   4. Do the divide :
       a. Set the first cluster of the new file to the first cluster of the original file.
	   b. Set the first cluster of the original file to the cluster after the last cluster of the
	      copied block.
       c. Write a terminating value to the FAT at the last cluster of the copied block, to mark
	      that this cluster is the end of the new file.
	   d. Calculate the new size and allocated size for the original file, and set the correct 
	      size and allocated size for the new file and for the original file.
	   e. Flush the files' indoe to disk.
	   f. Close the new file.
	   g. Flush the FAT and all files on disk.
       
  \Parameters:  
      \- pfile       : in, Stream file name. 
	  \- blockno     : in, Block number : block number of the last cluster of the copied block).
	  \- size        : in, Number of sectors of the copied block.
	  \- newFileName : in, Filename to save the copied block in.
	  \- context     : in, Context handle.
  \Returns: 1 if ok, 0 if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(StreamFileDivide) /* automatically added */ 
	CLUSTERTYPE		clno, cluster, nextcluster;
	LPARTITION      *plpart;
	XI64			xsize, xtmp;
	PCFD			file_new;
	PC_FILE *		pnew_file;
	XTVFSSTATUS		ret;
	XULONG			clusters_count;
    int             ppartno;
	PHPARTITION     *phpart = 0;

	/* If blockno=0, nothing to divide */
	if(!blockno) {
		set_errno(XTVFS_SUCCEED);
		return (XTVFS_SUCCEED);
	}

    ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart );
	/* Get physical partition structure. */
	phpart = pc_getpprt(ppartno,TRUE);
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::StreamFileDivide Physical partition(= %d) is not supported !!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}

	plpart = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);

    /* Validate the size parameter  */
	clusters_count = size / plpart->secpalloc;
	if(!clusters_count || ((clusters_count * plpart->secpalloc) != size)) {
		return XTVFS_E_ARGUMENT;
	}
	assert(clusters_count);
    /* Get the last cluster of the copied block */
	clno	= pc_sec2cluster(plpart, blockno - GET_PPART_BASE(phpart));					
	/* Get the first cluster of the copied block */
	cluster = pc_finode_cluster(plpart, pfile->pobj->finode);	
	/* Create and open the new file to save the copied block in */
	ret = po_open(newFileName, PO_RDWR | PO_CREAT | PO_TRUNC | AVFS, PS_IWRITE, context, &file_new);
	if(ret) {
		set_errno(ret);
		return ret;
	}
	SetExtHandle(file_new, 0);
	pnew_file = pc_fd2file(file_new, 0);
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)));
	nextcluster = pc_clnext(plpart , clno);
	/* Set the first cluster of the new file to the first cluster of the original file */
	pc_pfinode_cluster(plpart, pnew_file->pobj->finode,cluster);
	/* Set the first cluster of the original file to the cluster after the last cluster of the
	   copied block */
	pc_pfinode_cluster(plpart, pfile->pobj->finode,nextcluster);
#ifdef DEBUG
	CheckChain(plpart, cluster, clno, clusters_count);
#endif /* DEBUG */
    /* Write a terminating value to the FAT at the last cluster of the copied block, to mark
	   that this cluster is the end of the new file */
	pc_pfaxxterm(plpart, clno);
    /* Calculate the new size and allocated size for the original file, and set the correct 
	   size and allocated size for the new file and for the original file */
	XI64SetLong(&xsize, 0, size);
	XI64ShiftL(&xsize, &xsize, 9);
	XI64Sub(&xtmp, &pfile->pobj->finode->alloced_size, &xsize);
	SetAlSize(pfile->pobj, &xtmp);
	XI64Sub(&xtmp, &pfile->pobj->finode->fsize, &xsize);
	SetFsize(pfile->pobj, &xtmp);
	SetAlSize(pnew_file->pobj, &xsize);
	SetFsize(pnew_file->pobj, &xsize);
	/* Flush the original file inode to disk */
	pc_update_inode(pfile->pobj, TRUE, TRUE);
	/* Flush the new file inode to disk */
	pc_update_inode(pnew_file->pobj, TRUE, TRUE);
    OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,LPART_TYPE(plpart)));	/* Close the new file */
	po_close(file_new);
	/* Flush the FAT and all files on disk */
	po_flush_partition(ppartno);

	set_errno(XTVFS_SUCCEED);
	return (XTVFS_SUCCEED);
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS UpdateStreamHandles(xtvfsFile handle, XULONG ChopSectors, XTVFS_ACTION_T action)
/*!<
  \Description: updates the PC_FILE pointers after chopping or dividing the stream.
    assumes FS is already locked (In() taken...)
    the reason for this update is explained below...
	It can also be used just to verify that there're no file pointers pointing to chopped area
	which is illegal case and should be avoid.
  \Parameters:
	\- handle       : in, file handle index of the stream file.
	\- ChopSectors  : in, Number of cut sectors. 
	\- action		: in, what to do? UPDATE: update handles, CHECK: check that there's no
						  handles in chopped area.
  \Returns: XTVFS_SUCCEED if OK, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateStreamHandles) /* automatically added */ 
	PC_FILE      *pfile = 0, *OrigPfile = 0;
	XTVFSSTATUS  err = XTVFS_SUCCEED, internal_err = XTVFS_SUCCEED;
	int          context, i = 0, found = 0;
	FINODE*      finode;
	XI64         xChopedBytes;

#ifdef DEBUG
	XDBG_Printf ("OB@NDS : UpdateStreamHandles started, handle = %d, ChopSectors = %u\n", handle, ChopSectors);
#endif
	/*** argument check ***/
	OrigPfile = pc_fd2file(handle, 0);
	if ( ! OrigPfile ) {
		XDEBUG_ERROR_1(0u,"OB@NDS : UpdateStreamHandles : wrong handle = %d, OrigPfile == 0 !!!!!", handle);
		set_errno(XTVFS_E_HANDLE);
		return XTVFS_E_HANDLE;
	}
	context = GetUserContext();
	XERR_CHECK_RAISE(OrigPfile->flag & AVFS, err, XTVFS_E_ARGUMENT); /* not a stream file ???? */
	finode = OrigPfile->pobj->finode;
	XERR_CHECK_RAISE(ChopSectors > 0, err, XTVFS_E_ARGUMENT);

	/* convert size to bytes */
	XI64SetLong(&xChopedBytes, 0L, ChopSectors);
	XI64ShiftL(&xChopedBytes, &xChopedBytes, LOG_SECTOR_SIZE);
	/* there's no point comparing xChopedBytes to fsize or fptr. fsize is already reduced, fptr can point into file */
	for ( i = 0, found = 0 ; (i < pc_nuserfiles()) && (found < finode->opencount) ; i++ ) {
		pfile = pc_fd2file(i, 0);
		OS_CLAIM_FSCRITICAL()
		if ( ! pfile || pfile->is_free || !pfile->pobj || pfile->pobj->finode != finode ){ /* i points to fd not interesting */
			OS_RELEASE_FSCRITICAL()
			continue;
		}
		OS_RELEASE_FSCRITICAL()
		found++;
		switch (action) {
		case XTVFS_ACTION_UPDATE:
			internal_err = UpdateOneStreamHandle(pfile, &xChopedBytes, context); /* don't exit upon error - 
																					try and fix all the descriptors */
			if (internal_err) {
				/* however, if an error occured - report it back ... */
				err = internal_err; 
				XDEBUG_ERROR_1(0u,"OB@NDS : UpdateStreamHandles : UpdateOneStreamHandle failed, i = %d !!!!!",i);
			}
			break;
		case XTVFS_ACTION_CHECK:
			/* Check all handles, excluding the cut handle. Use the range value to ignore
			    the handles to be ignored in the check */
		        if ((i == handle) || ( pfile->fptr_range < 0 )){
				continue;
			}
   			if(!CheckFptrRange(pfile,ChopSectors)) {
				XDBG_Printf("OB@NDS : UpdateStreamHandles : sharing violation! handle (%d) points into chopped area",i);
				XDBG_Printf(" fptr = %s, ", XI64ToChar(&pfile->fptr));
				XDEBUG_ERROR_1(0u," chopping = %s!!!!!", XI64ToChar(&xChopedBytes));
				XERR_CHECK_RAISE_S(0, err, XTVFS_E_ARGUMENT);
			}
			break;
		default:
			XDEBUG_ERROR_1(0u,"OB@NDS : UpdateStreamHandles : bad action value = %d!!!!!", action);
			XERR_CHECK_RAISE_S(0, err, XTVFS_E_ARGUMENT);
		}
	} 
	if ( found < finode->opencount ){
		XDEBUG_ERROR_2(0u,"OB@NDS : UpdateStreamHandles : found (= %d) < opencount = (%d) !!!!!",found,finode->opencount);
		err = XTVFS_ERROR;
	}

	/* only way out */
XDEBUG_EXIT_POINT
	SetContextErr(context, err);
	return err;  
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS UpdateOneStreamHandle(PC_FILE* pfile, XI64* xChopedBytes, int context)
/*!<
  \Description: updates the PC_FILE pointers after chopping the stream.
  file descriptor has three pointers: 
  fptr - points with byte precision into the file
  fptr_cluster - the cluster into which fptr points
  fptr_block   - LBA address at the begining of the cluster pointed by fptr_cluster
  > if file descriptor points to the middle of the file, or to its end there's no need to change 
  the cluster and block pointers - they are sync. Only fptr itself need to reflect the new
  offset from the BOF.
  > if file descriptor points to the choped area, it needs to be moved to the new BOF updating all
  three pointers.
  \Parameters:
  \- pfile        : in, PC_FILE descriptor of stream file.
  \- xChopedBytes : in, how many bytes were chopped.
  \Returns: XTVFS_SUCCEED if OK, other if error.
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateOneStreamHandle) /* automatically added */ 
	XTVFSSTATUS  err = XTVFS_SUCCEED;

	/*** arguments check ***/
	XERR_CHECK_RAISE(pfile, err, XTVFS_E_HANDLE);
	XERR_CHECK_RAISE(xChopedBytes, err, XTVFS_E_ARGUMENT);
	XERR_CHECK_RAISE(!XI64Equal0(xChopedBytes), err, XTVFS_E_ARGUMENT);

	_synch_file_ptrs(pfile);

	/** distinguish the cases of file pointers **/
        /*There are two legitimate states: 1. fptr > chop size. 2.Never used handle(fptr==0 and range < 0)
          Other cases aren't valid and the checks before the cut will avoid the cut execution as is sharing violation*/ 
	if ( XI64GE(&pfile->fptr, xChopedBytes) ) {
		/* 1st case: file pointer points to a legit area */
		XI64Sub(&pfile->fptr, &pfile->fptr, xChopedBytes);
		if (!XI64Equal0(&pfile->seek_after_eof_fptr)){
			XI64Sub(&pfile->seek_after_eof_fptr, &pfile->fptr, xChopedBytes);		
		}
	} /*cut handle can be 0 if opened before any write when file size was 0,otherwise >0*/
	else if ( pfile->fptr_range < 0 ) {
		XI64SetLong(&pfile->fptr, 0L, 0L);
		XI64SetLong(&pfile->seek_after_eof_fptr, 0L, 0L);
		pfile->fptr_cluster = pc_finode_cluster(pfile->pobj->plpart, pfile->pobj->finode);
		pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster);
		XDEBUG_WARNING_2(0u,"XTVFS::UpdateOneStreamHandle  of opened file but never used !!! fptr_cluster = %lu ,fptr_block =" XSECTOR_FORMAT_STRING, pfile->fptr_cluster,pfile->fptr_block);
		XDBG_Printf ( " xChopedBytes = %s\n", XI64ToChar (xChopedBytes));
	}
	else{ /*Invalid situation that logically would never happen, because before
                the cut we check exactly these states and if they exist we reject the cut*/
		XDBG_Printf ("XTVFS::UpdateOneStreamHandle : Invalid state fptr = %s,fptr_range = %d,fptr_block = "XSECTOR_FORMAT_STRING",fptr_cluster = %u, pfile = %u, ",
			XI64ToChar(&pfile->fptr),pfile->fptr_range,pfile->fptr_block,pfile->fptr_cluster, (XULONG)pfile);
		XDEBUG_ERROR_1(0u, " xChopedBytes = %s !!!!!", XI64ToChar (xChopedBytes));
	    XI64SetLong(&pfile->fptr, 0L, 0L);
	    XI64SetLong(&pfile->seek_after_eof_fptr, 0L, 0L);
		pfile->fptr_cluster = pc_finode_cluster(pfile->pobj->plpart, pfile->pobj->finode);
		pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster);
		err = XTVFS_ERROR;
	}

	/* one way out */
XDEBUG_EXIT_POINT
	SetContextErr(context,err);
	return err;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS DivideDataFile(xtvfsFile handle, XULONG size, char* newFileName, int context)
/*!<
 \Description: Divide Data file 
   1.  Check that the file has a write privilege.
   2.  Check that the size of the copied buffer is no bigger than the size of the file.
   3.  Check that the file number of open count is no bigger than 1 (otherwise - sharing error).
   4.  Convert the size in bytes to size in clusters.
   5.  Get the first cluster of the original data file.
   6.  Create and open the new file to save the copied block in.
   7.  Pass through the FAT to find the last cluster number of the copied block.
   8.  Mark it as EOF (for the new data file).
   9.  Set the first cluster of the new file to the first cluster of the original file.
   10. Set the first cluster of the original file to the cluster after the last cluster of the
	   copied block.
   11. Calculate the new size and allocated size for the original file, and set the correct 
	    size and allocated size for the new file and for the original file.
   12. Flush the files' indoe to disk.
   13. Close the new file.
   14. Flush the new file to disk.
   15. Validate the size of the new file.
       
  \Parameters:  
      \- handle      : in, Handle to the Data file 
	  \- size        : in, Number of bytes of the copied block.
	  \- newFileName : in, Filename of the new file to copy the block to 
	  \- context     : in, Context handle.
  \Returns: 1 if ok, 0 if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(DivideDataFile) /* automatically added */ 
	CLUSTERTYPE		cluster, nextcluster;
	LPARTITION      *plpart;
	long			n;
	PC_FILE			*pfile, *pdesination_file;
	XI64			xsize, xtmp;
	XTVFSSTATUS		ret = XTVFS_ERROR;
	PCFD			destination;
	word			rtfs_flag,rtfs_mode;
	STAT			stat;
	XULONG			file_size;
    int             ppartno;

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,PO_WRONLY|PO_RDWR,ppartno,"DivideDataFile")

	XDEBUG_APIENTER_2(0u, "DivideDataFile: handle = %d, size = %lu \n", handle, size);
    /* Check that the file has a write access privilege */
	XERR_GO(pfile->pobj && pfile->pobj->finode);

    /* Assuming the data file size in bytes is no longer than 32bits, check that the copied block
	   size is no bigger than the size of the file */
	XI64GetLong(&pfile->pobj->finode->fsize, &n, &file_size);
	if(size >=file_size ) {
		XDEBUG_ERROR_2(0u,"!!!!! SZ@NDS DivideDataFile: file_size = %lu <= size = %lu ", file_size, size);
		XERR_RAISE(ret,XTVFS_E_EOF);
	}
	XDBG_Printf("SZ@NDS DivideDataFile: opencount = %d  \n", pfile->pobj->finode->opencount);
	/* If open count > 1 it means that somebody else using the file, exit with error */
	if(pfile->pobj->finode->opencount > 1) {
		XDEBUG_ERROR_1(0u,"!!!!! SZ@NDS DivideDataFile: opencount = %d  ", pfile->pobj->finode->opencount);
		XERR_CHECK_RAISE_P(pfile->pobj->finode->opencount, 1, ret, XTVFS_E_SHARE);
	}
	/* Convert the size of copied block from bytes to number of clusters */
	plpart	= pfile->pobj->plpart;
	assert(plpart->bytespcluster);
	n = size / plpart->bytespcluster;
	XERR_CHECK_RAISE_P(size, n * plpart->bytespcluster, ret, XTVFS_E_ARGUMENT);
    /* Get number of first cluster of the data file */
	cluster = pc_finode_cluster(plpart, pfile->pobj->finode); /* FAT32 */
	rtfs_flag = PO_RDWR | PO_TRUNC | PO_CREAT;
	rtfs_mode = PS_IWRITE | PO_RDWR;
    /* Open the new file */
	ret = po_open(newFileName, rtfs_flag, rtfs_mode, context, &destination);
	pdesination_file = pc_fd2file(destination, PO_WRONLY|PO_RDWR);
	XERR_GO(pdesination_file && pdesination_file->pobj);
	/* Set the first cluster of the new file to the first cluster of the original data file */
	pc_pfinode_cluster(plpart, pdesination_file->pobj->finode, cluster);
	nextcluster = cluster;
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	/* Loop on the size of copied block in clusters, progress in clusters according to the FAT */
	while (n--) {
		cluster = nextcluster;
		nextcluster = pc_clnext(plpart, cluster);
		ASSERT_OR_XERR_GO_NO_DISK(nextcluster);
	}
	/* Mark the cluster of the end of the copied block as EOF (for the new file) */
	pc_pfaxxterm(plpart, cluster);
	/* Set the cluster after it to the first cluster of the original data file */
	pc_pfinode_cluster(plpart, pfile->pobj->finode, nextcluster);
	/* Calculate the new size and allocated size for the original file, and set the correct 
	   size and allocated size for the new file and for the original file */
	XI64SetLong(&xsize, 0, size);
	XI64Sub(&xtmp, &pfile->pobj->finode->alloced_size, &xsize);
	SetAlSize(pfile->pobj, &xtmp);
	XI64Sub(&xtmp, &pfile->pobj->finode->fsize, &xsize);
	SetFsize(pfile->pobj, &xtmp);
	SetAlSize(pdesination_file->pobj, &xsize);
	SetFsize(pdesination_file->pobj, &xsize);
    /* Flush the original file inode to disk */
	pc_update_inode(pfile->pobj, TRUE, TRUE);
	/* Flush the new file inode to disk */
	pc_update_inode(pdesination_file->pobj, TRUE, TRUE);
	/* Flush the original file to disk */
	ret = _po_flush(pfile);
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,DATA_PARTITION));
	/* Close the new file (and flush it to the disk) */
	po_close(destination);
	/* Validate the size of the new file */
	pc_stat(newFileName, &stat, context);
	ASSERT_OR_XERR_GO_NO_DISK(XI64Equal(&stat.st_size, &xsize));
XDEBUG_EXIT_POINT
	return ret;
}
/*---------------------------------------------------------------------------*/
#ifdef DEBUG
static void AnalizeGetFreeContiguousBlocksResults(int ppartno, XTVFSSTATUS ret,  
												  XSECTOR lba, int context)
/*!<
  \Description: Analize the result and errors from GetFreeContiguousBlocks.
                USED ONLY FOR DEBUG PORPUSES !.
   \Parameters:  
      \- ret      : in, Status from checking the new disk space by seek
	  \- lba      : in, LBA start address of the new contiguous disk space allocated 
	  \- context  : in, Context handle.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(AnalizeGetFreeContiguousBlocksResults) /* automatically added */ 

	if(XTVFS_SUCCEED != ret) {
		/* If the new disk space check by seek failed, get the error and print it */
		int err = get_errno(context);
		XDEBUG_ERROR_1(0u," !!!!! XTVFS: XTVFS_GetFreeContiguousBlocks FAILED, ret = 0x%x !!!!!", ret);
		if( err == PENOSPC) {
			/* Probably there is no sufficient free space on disk */
			XDEBUG_ERROR_0(0u," !!!!! XTVFS: No sufficient space on disk !!!!!");
			ret = XTVFS_E_NOSPC;
		} else {
			XDEBUG_ERROR_1(0u," !!!!! XTVFS: error = 0x%x !!!!!", err);
			po_flush_partition(ppartno);
/*			XTVFS_CheckFileSystem();*/
		}
	}
	else
		XDBG_Printf(" XTVFS: XTVFS_GetFreeContiguousBlocks return lba "XSECTOR_FORMAT_STRING"\n", lba);

}
#endif /* DEBUG */
/*---------------------------------------------------------------------------*/
static unsigned long CalculateClusterOffset(PC_FILE *pfile, XI64* ptempnumbytes)
/*!<
  \Description: Calculate the Cluster offset = the number of sectors used by the file in the 
                last cluster used from the allocated clusters. 
				It is assumed that the function is not called if size = allocated_size.
   \Parameters:  
      \- pfile         : in,  File structure pointer. 
	  \- ptempnumbytes : out, The left free disk space between the allocated disk space for
	                           the file and the used disk space (the size of the file). 
  \Returns: Cluster offset (in sectors).
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CalculateClusterOffset) /* automatically added */ 
	signed long		high;
	unsigned long	low, cluster_offset;

	/* Calculate (File_Allocated_Size - File_Size) */
	XI64Set(ptempnumbytes, &pfile->pobj->finode->alloced_size);
	XI64Sub(ptempnumbytes, ptempnumbytes, &pfile->pobj->finode->fsize);
	/* We assume that the difference is not huge (can save in low variable) */
	XI64GetLong(ptempnumbytes, &high, &low);
	/* Get the remainder of cluster from the difference */
	low %= pfile->pobj->plpart->bytespcluster;
	/* Calculate the cluster offset = the offset in the cluster that used by the file */
	/* sbagon added condition here, since for the case that size = allocated_size this function is not called */
	cluster_offset = (low) ? (pfile->pobj->plpart->bytespcluster - low) : 0 ; 
	if(cluster_offset > pfile->pobj->plpart->bytespcluster) {
		XDEBUG_WARNING_1(0u,"SZ@NDS!!! XTVFS: GetContiguousAllocatedBlocks: cluster_offset = %lu !!! ", cluster_offset);
	}
	/* Translate the cluster offset in bytes to offset in sectors */
	cluster_offset /= GET_LPART_BYTESPSECTOR(pfile->pobj->plpart);
#ifdef DEBUG
	XDBG_Printf(" XTVFS: GetContiguousAllocatedBlocks: Not on cluster boundary: \n");
	XDBG_Printf("  cluster_offset = %d\n",  cluster_offset);
	XDBG_Printf(" alloced_size = %s \n", XI64ToChar(&pfile->pobj->finode->alloced_size));
	XDBG_Printf(" fsize = %s \n", XI64ToChar(&pfile->pobj->finode->fsize));
#endif

	return cluster_offset;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS UpdateRangePointer(xtvfsFile handle,XI64* RangeNumbytes)
/*!<
  \Description: Updates PC_FILE with RangeNumbytes.
   \Parameters:  
      \- handle         : in,  handle of File . 
      \- RangeNumbytes : in, number of bytes designating the last operation range. 
         These values can be:
         RangeNumbytes = -1 : XTVFS_Cut is allowed everywhere.
         0  : XTVFS_Cut is not allowed to cut current cluster.
         >0 : XTVFS_Cut is not allowed to cut the range (fptr,fptr-RangeNumbytes)
  \Returns: XTVFS_Succeed for success otherwise....
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateRangePointer) /* automatically added */ 
PC_FILE *pfile = 0;
    unsigned long low;
    XLONG         high;
XTVFSSTATUS stat = XTVFS_SUCCEED;
XI64 x_minus,xzero,xtemp;

    pfile = pc_fd2file(handle,0);
	if (!pfile ) {
		stat = XTVFS_E_ARGUMENT;
		set_errno(stat);
		return stat;
	}
	/*set values of 0 and -1 for later use */
    XI64SetLong(&xzero,0L,0L);
    XI64SetLong(&x_minus,0L,1);
    XI64Sub(&x_minus,&xzero,&x_minus);

    /*get the signed value*
    i_low = (int)low;*/
#ifdef DEBUG
	XDBG_Printf ("XTVFS::UpdateRangePointer : RangeNumbytes = %s  \n",XI64ToChar(RangeNumbytes));
#endif

    /*Check if new range is positive and act accordingly*/
    if(!XI64GE(&xzero,RangeNumbytes)){
		XI64Set(&xtemp,RangeNumbytes);
		/*convert to sectors*/
		XI64ShiftR(&xtemp,&xtemp,LOG_SECTOR_SIZE);
	    XI64GetLong(&xtemp,&high,&low);
        /*set the number of in file structure */
        pfile->fptr_range = (int) low;
    }
    else{/*The value is zero or -1 */
		if(XI64Equal(&xzero,RangeNumbytes)){
			pfile->fptr_range = 0;
		}
		else{
			/*If it's negative and smaller than -1 set it also to -1*/
			pfile->fptr_range = -1;
			if(!XI64Equal(&x_minus,RangeNumbytes)){
		    XDEBUG_ERROR_1(0u,"XTVFS::UpdateRangePointer : invalid fptr_range was sent as a parameter (pfile->fptr_range=%d) !!!!!",
				pfile->fptr_range);
        }
    }
	}

    return stat;

}
/*---------------------------------------------------------------------------*/
static int CheckFptrRange(PC_FILE *pfile, XULONG ChopSectors)
/*!<
  \Description: Check if the cut/divide is going to cut/divide a currently used range.
   \Parameters:  
      \- pfile       : in, File Structure . 
	  \- ChopSectors : in, Number of actual sectors to be cut/divide. 
      
		Make  check according to fptr_range value:
         fptr_range = -1 : this function won't be called.
         0  : check cut/divide not made on current cluster.
         >0 : check cut/divide not made on the range (fptr,fptr-range_fptr)
  \Returns: TRUE if the cut point is valid otherwise FALSE.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckFptrRange) /* automatically added */ 
    int		       result = TRUE;
    unsigned long  offset_block;
    XLONG          high;
    XI64           xoffset;

    /*convert fptr to block offset */
    XI64Set(&xoffset,&pfile->fptr);
    XI64ShiftR(&xoffset, &xoffset, LOG_SECTOR_SIZE);
    XI64GetLong(&xoffset,&high,&offset_block);

    if( (pfile->fptr_range >= 0) && (ChopSectors > (offset_block - pfile->fptr_range)) ){
		result = FALSE;
		XDEBUG_ERROR_2(0u," XTVFS::CheckFptrRange: current offset = %lu , fptr_range = %d , result = FALSE !!!!!",offset_block,pfile->fptr_range);
	}

    return result;
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS CheckHandlesPositions(xtvfsFile handle, XI64 *new_size)
/*!<
  \Description: This function checks if there's sharing violation regarding XTVFS_SetSize.
                This might happen if there are file pointers which point to a place bigger than XTVFS_SetSize
                i.e. the set size will kick them out of file.
                assumes FS is already locked (In() taken...)

  \Parameters:
	\- handle       : in, file handle index of the stream file.
	\- new_size     : in,  For data file: new file size in bytes.
	                       For stream file: new maximum offset in bytes
  \Note: currently check only for stream file		                       
  \Returns: XTVFS_SUCCEED if OK, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckHandlesPositions) /* automatically added */ 
	PC_FILE      *pfile = 0, *porig_file = 0;
	XTVFSSTATUS  stat = XTVFS_SUCCEED;
	int          context, i = 0, found = 0;
	FINODE*      finode;
	XI64         x_min_offset, x_rel_new_size;
	XULONG       min_offset;

#ifdef DEBUG
	XDBG_Printf ("XTVFS::CheckHandlesPositions started, handle = %d, new_size = %s\n", handle, XI64ToChar(new_size));
#endif

    /*** argument check ***/
	porig_file = pc_fd2file(handle, 0);
	if (!porig_file) {
		XDEBUG_ERROR_1(0u,"XTVFS::CheckHandlesPositions: wrong handle = %d, OrigPfile == 0 !!!!!", handle);
		set_errno(XTVFS_E_HANDLE);
		return XTVFS_E_HANDLE;
	}
	context = GetUserContext();
	finode = porig_file->pobj->finode;

	XERR_CHECK_RAISE(new_size, stat, XTVFS_E_ARGUMENT); /* new_size must be greater than 0 */

	if (porig_file->ext_file_mem_handle) {
		/* Stream file - get minimum offset from extent */
		min_offset = ExtentGetMinOffset(porig_file->ext_file_mem_handle);
		XI64SetLong (&x_min_offset, 0, min_offset * GET_LPART_BYTESPSECTOR(porig_file->pobj->plpart));
	}
	else {
		/* Data file. Min offset is zero */
		XI64SetLong (&x_min_offset, 0, 0);
		goto func_exit;		/* currently check only for stream file */
		/* NSV: goto function NOT associated with error condition - should be fixed */
	}
	/* Calculate relative new_size */
	XI64Sub (&x_rel_new_size, new_size, &x_min_offset);
#ifdef DEBUG
	XDBG_Printf("XTVFS::CheckHandlesPositions: new_size = %s\n", XI64ToChar (new_size));
	XDBG_Printf("XTVFS::CheckHandlesPositions: x_min_offset = %s\n", XI64ToChar (&x_min_offset));
	XDBG_Printf("XTVFS::CheckHandlesPositions: x_rel_new_size = %s\n", XI64ToChar (&x_rel_new_size));
#endif

    /*move over all handles opend the given file and check their file pointers*/
	for ( i = 0, found = 0 ; (i < pc_nuserfiles()) && (found < finode->opencount) ; i++ ) {
		pfile = pc_fd2file(i, 0);
		OS_CLAIM_FSCRITICAL()
		if ((!pfile) || (pfile->is_free) || (!pfile->pobj) ||  (pfile->pobj->finode != finode) ) {
			OS_RELEASE_FSCRITICAL()
			continue;
		}
		OS_RELEASE_FSCRITICAL()
		found++;
		if(pfile != porig_file) {
			if (!XI64GE(&x_rel_new_size, &pfile->fptr) ) {
				XDBG_Printf("XTVFS::CheckHandlesPositions: sharing violation! handle (%d) points into truncated area",i);
				XDBG_Printf(" fptr = %s, ", XI64ToChar(&pfile->fptr));
				XDBG_Printf(" new_size = %s, ", XI64ToChar (new_size));
				XDBG_Printf(" x_min_offset = %s, ", XI64ToChar (&x_min_offset));
				XDEBUG_ERROR_1(0u," truncated point = %s!!!!!", XI64ToChar(&x_rel_new_size));
				XERR_CHECK_RAISE_S(0, stat, XTVFS_E_ARGUMENT);
			}
		}
    }
	 
	if (found < finode->opencount){
		XDEBUG_ERROR_2(0u,"XTVFS::CheckHandlesPositions : found (= %d) < opencount = (%d) !!!!!",found,finode->opencount);
		stat = XTVFS_ERROR;
	}

	/* only way out */
XDEBUG_EXIT_POINT
 func_exit:
#ifdef DEBUG
	XDBG_Printf ("XTVFS::CheckHandlesPositions ended, handle = %d, new_size = %s, stat = %d\n", handle, XI64ToChar(new_size),stat);
#endif

	SetContextErr(context, stat);
	return stat;  
}



/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XtvfsSetSizeBeforeClose(int handle)
/*!<
  \Description: sometimes stream files have an extra clusters allocated for them which is 
   completely unused. Allocated size is kept directly in extent file and indirectly in
   FAT chain(It's not saved in disk as part of the finode).The actual size(fsize) is kept in disk as part
   of finode.This function is called when closing the file.
   It adjusts these three values by caling set size.
   Size in Extent Should be absolute real file size.
   Size in finode should be real file size.
   Size according to FAT chain should be allocated size(round up to cluster boundaries of finode's real size)

  > Get file size.
  > round file size up.
  > Compare file size to allocated size and call set size if they're different.
  \Parameters:  
  \- int : in, file handle.
  \Returns: XTVFS_SUCCEED, or other if failed. 
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XtvfsSetSizeBeforeClose) /* automatically added */ 
	PC_FILE			*pfile;
    XTVFSSTATUS		stat = XTVFS_SUCCEED;
    int				ext_file_mem_handle, current_extent;
	unsigned long	max_offset, real_size, reduced_offset, size;
	CLUSTERTYPE		clno, next_cluster;
	XI64			alloced_size;

    /* Get file structure out of file descriptor */
	pfile = pc_fd2file(handle, 0);
	/* If didn't succeed, exit with error */
	if(!pfile) {
		set_errno(XTVFS_E_HANDLE);
		return XTVFS_E_HANDLE;
	}
	/*return success for data file */
	if(!(pfile->flag & AVFS)){
		return XTVFS_SUCCEED;
	}
	
	/* Get the extent file handle */
	stat = GetExtHandle(handle, &ext_file_mem_handle);
	if(XTVFS_SUCCEED != stat){
		XDEBUG_ERROR_3(0u,"XTVFS::XtvfsSetSizeBeforeClose failed to retrieve extent handle failed, handle = %d, ext_file_mem_handle = %d, stat = %d !!!!!",
			handle, ext_file_mem_handle,stat);
		return stat;
	}

	if(pfile->pobj->finode->openflags & OF_PREALLOCATE){
		XI64Sub(&alloced_size, &pfile->pobj->finode->alloced_size, &pfile->pobj->plpart->xbytespcluster);
		SetAlSize(pfile->pobj, &alloced_size);
		pfile->pobj->finode->openflags &= ~OF_PREALLOCATE;
		max_offset = ExtentClGetMaxOffset(ext_file_mem_handle);
		reduced_offset = max_offset - 1;
		real_size = ExtentClSetSize(ext_file_mem_handle, reduced_offset);
		if(((unsigned long)(-1)) == real_size){
			XDEBUG_ERROR_4(0u,"XTVFS::XtvfsSetSizeBeforeClose, handle = %d, max_offset = %lu, real_size=%lu !!!!!, reduced_offset = %lu ", handle, max_offset, real_size, reduced_offset); 
		}
		stat = ExtentGetWithoutLock(pfile->ext_file_mem_handle, reduced_offset - 1, &size,  
								&current_extent, &clno, &next_cluster, -1);

		next_cluster = pc_clnext(pfile->pobj->plpart, clno);
		pc_pfaxxterm(pfile->pobj->plpart, clno);
		pc_clrelease(pfile->pobj->plpart, next_cluster);
		FreeSpaceAdd(pfile->pobj->plpart->phpart->ppart_number, next_cluster, 1);
#ifdef DEBUG
		XDBG_Printf ("XTVFS::XtvfsSetSizeBeforeClose, handle = %d, max_offset = %lu, real_size=%lu, next_cluster = %lu \n", handle, max_offset, real_size, next_cluster); 
#endif
	}

	return stat;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS SetSizeWithoutLock(xtvfsFile handle,XI64* size)
/*!<
  \Description: Set the extent with the real given size.
                Truncate the FAT (if there's completely unused cluster)to given size rounded up.
				Set the file size(real) in finode to the given size.
  \Parameters:  
  \- int : in, file handle.
  \- XI64: in, size (real absolute size, in bytes). 
  \Returns: XTVFS_SUCCEED, or other if failed. 
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SetSizeWithoutLock) /* automatically added */ 
    int				res;
    XI64			xsize;
	long			high;
	unsigned long	usize;
	int				ext_file_mem_handle;
	XTVFSSTATUS		stat;
	XI64			real_size;
	XI64			maxoffset, delta;
    XI64            fptr_range;
    PC_FILE         *pfile = 0;

#ifdef DEBUG
	XDBG_Printf("XTVFS::SetSizeWithoutLock: handle = %d, size = %s \n",handle, XI64ToChar(size));
#endif

	/* If XTVFS is not initialized yet, exit with error */
	if(!XtvFsInitialised()) {
		set_errno(XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}
	/* Validate file handle */
	if(handle < 0) {
		XDEBUG_WARNING_1(0u," XTVFS::SetSizeWithoutLock: wrong handle = %d !!!",handle);
		set_errno(XTVFS_E_HANDLE);
		return XTVFS_E_HANDLE;
	}

	/* Translate size in bytes to size in sectors (round up) . 
	   We assume that an unsigned long type is enough for it */
	XI64SetLong(&xsize,	0, SECTOR_ALIGN);
	XI64Add(&xsize, &xsize, size);
	XI64ShiftR(&xsize, &xsize, LOG_SECTOR_SIZE);
	XI64GetLong(&xsize,	&high, &usize);
    /*Check for sharing violation:
      Check that size is bigger than file pointers of other handles using this file*/
    stat = CheckHandlesPositions(handle,size);
	if(XTVFS_SUCCEED != stat) {
		XDEBUG_ERROR_2(0u,"XTVFS::SetSizeWithoutLock: encountered sharing violation (stat = 0x%x),size = %s!!!!!", stat,XI64ToChar(size));
		set_errno(stat);
		return stat;
	}
	/* Get the related extent file handle */
	stat = GetExtHandle(handle, &ext_file_mem_handle);
	if(XTVFS_SUCCEED != stat) {
		XDEBUG_ERROR_2(0u,"XTVFS::SetSizeWithoutLock: GetExtHandle failed, handle = %d, stat = 0x%x !!!!!",
			handle, stat); 
		set_errno(stat);
		return stat;
	}
	/* Is there extent file handle ? */
	if(ext_file_mem_handle) {
		/* Yes (the file is a Stream file). 
		   Check that the size parameter is less or equal to the current file size*/

		/* Get the size of the file , in order to compare it to the size we want to set */
		stat = GetSizeWithoutLoc(handle, &xsize);
		if(XTVFS_SUCCEED != stat) {
			XDEBUG_ERROR_2(0u,"XTVFS::SetSizeWithoutLock: GetSizeWithoutLoc failed, handle = %d, stat = 0x%x !!!!!",
				handle, stat); 
			set_errno(stat);
			return stat;
		}
		pfile = pc_fd2file(handle, 0);
		if (!pfile) {
			XDEBUG_ERROR_1(0u,"XTVFS::SetSizeWithoutLock: wrong handle = %d, pfile == 0 !!!!!", handle);
			set_errno(XTVFS_E_HANDLE);
			return XTVFS_E_HANDLE;
		}
		FinodeGetMaxOffset(pfile->pobj, &maxoffset);
		if(XI64GR(size, &maxoffset)){
			XDEBUG_ERROR_1(0u," !!!!XTVFS::SetSizeWithoutLock: maxoffset = %s ", XI64ToChar(&maxoffset));
			XDEBUG_ERROR_1(0u," < size = %s !!!!!", XI64ToChar(size));
			ASSERT_OR_PRINT_NO_DISK(XI64GE(&maxoffset, size));
		    set_errno(XTVFS_E_ARGUMENT);
			return XTVFS_E_ARGUMENT;
		}
		XI64Sub(&delta, &maxoffset, size);
		XI64Sub(&real_size, &xsize, &delta);
		
		/* Set the real size of the file through the Extent mechanism */
		usize = ExtentSetSize(ext_file_mem_handle, usize); 
		if(usize == (XULONG) -1) {
			XDEBUG_ERROR_0(0u,"!!!!XTVFS::SetSizeWithoutLock: Stream file increase prohibited !!!!!");
		    set_errno(XTVFS_SUCCEED);
			return (XTVFS_SUCCEED);  /* to make record driver happy, (it is wrong) */
		}
		/* Truncate the file beyond the new size and free this disk space */
		res = po_truncate(handle, &real_size);
		if (!res) {
			/*After successful truncation, the real size in extent(returned by ExtentSetSize)must be equal to finode's file size.
			   Let's confirm it */
			/* Translate the file size (from extent) in sectors to size in bytes */
			XI64SetLong(&xsize,	0L, usize);
			XI64ShiftL(&xsize, &xsize, LOG_SECTOR_SIZE);
			/* Get the size of the file after changing it, in order to compare it to the size we got from ExtentSetSize */

			/* The size in extent should be not less then the REAL size */
			if(!XI64GE(&xsize, &pfile->pobj->finode->fsize)) {
				XDEBUG_ERROR_1(0u," !!!!XTVFS::SetSizeWithoutLock: actual size = %s ", XI64ToChar(&pfile->pobj->finode->fsize));
				XDEBUG_ERROR_1(0u," < xsize(size in extent) = %s !!!!!", XI64ToChar(&xsize));
				assert(XI64GE(&xsize, &pfile->pobj->finode->fsize));
				set_errno(XTVFS_ERROR);
				return XTVFS_ERROR;
			}
		}
	} 
	else {
		/* No (the file is data file). Just set the file size to the new value (and if needed 
		   truncate the file or expand it) */
		res = po_chsize(handle, size);
	}
	
	if(res) {
		XDEBUG_ERROR_2(0u,"XTVFS::SetSizeWithoutLock: failed, handle = %d, error = 0x%x!!!!!",handle, res);
		stat = XTVFS_ERROR;
	}
	else {
		stat = XTVFS_SUCCEED;
	}

    /*Set fptr_range to 0 for indicating that the cluster that file pointer points to ,cannot be cut*/
    if(XTVFS_SUCCEED == stat){
        /*set low field to 0 indicating cut is allowed except current cluster fptr points to*/
        XI64SetLong(&fptr_range,0L,0L);
        stat = UpdateRangePointer(handle,&fptr_range);
		if(XTVFS_SUCCEED != stat) {
			XDEBUG_ERROR_3(0u,"XTVFS::SetSizeWithoutLock: UpdateRangePointer failed, handle = %d, fptr_range = %s, stat = 0x%x !!!!!",
				handle, XI64ToChar (&fptr_range), stat); 
		}
    }


#ifdef DEBUG
	if (XTVFS_SUCCEED == stat)
		XDBG_Printf("XTVFS::SetSizeWithoutLock: succeded \n");
#endif

    set_errno(stat);
	return (stat);
}

/*---------------------------------------------------------------------------*/

void SetMinOffsetForEmptyFile(PC_FILE *pfile)
/*!<
  \Description: 	This is the case of seeking after EOF without need to allocate the space in the hole between EOF 
  				and the seek offset.
  				The minOffset to set is pfile->seek_after_eof_fptr which is kept while seeking with 
  				XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC mode.
				This is used for copy choped & saved file from internal to external disk.
				In this case the file on the external disk should start from the choped offset in order to be  
				synchronized with the offset in MDI files.
				Assumption: The file must be empty and no other instnaces of the file can be opened.
  \Parameters:	
  \- PC_FILE* : in, pfile.
  \Returns: void. 
  \*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS   status=XTVFS_ERROR;
	FINODE* 	  pinode = pfile->pobj->finode;
	XI64		  xmin_offset_in_clusters;
	XULONG		  umin_offset;
	XLONG		  high;

	assert(pfile->pobj->finode->opencount <= 1);

	status = ExtentSetMinOffsetForEmptyFile(pfile->ext_file_mem_handle, &pfile->seek_after_eof_fptr);
	if (XTVFS_SUCCEED == status){
		/* Convert the offset from bytes to clusters */
		XI64ShiftR(&xmin_offset_in_clusters,&pfile->seek_after_eof_fptr,9);
		XI64GetLong(&xmin_offset_in_clusters,&high,&umin_offset);
		assert(high==0);
		umin_offset /= pfile->pobj->plpart->secpalloc;
		/* update  DeletedClusters*/
		pinode->DeletedClusters += umin_offset;
	} 
	/* From now on, we want to write in fptr 0 (which is relative offset) */
	XI64SetLong(&pfile->seek_after_eof_fptr, 0, 0);
	pfile->do_not_allocate_hole = 0;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XTVFS_GetFormattedDiskAlignSize(char *pPartPath, int *pAlignSize)
{
	XTVFSSTATUS   status=XTVFS_ERROR;
    int           ppartno = MAX_NUM_PHYS_PARTS;
 	int	        context;
	PHPARTITION  *phpart; 

    XDEBUG_DEFINE_FUNC(XTVFS_GetFormattedDiskAlignSize);

	context = -1;

	XDEBUG_EAPIENTER_1(0u,"PartPath=%s", pPartPath);
	/*Checks that XTVFS is initialized.If not ,prints and set the error and jump to exit */
	IS_XTVFS_INIT("XTVFS_GetFormattedDiskAlignSize",status); 

    /*Get ppartno from path and check validation.Print,set error and jump to exit if error occured */
    GET_PPART_NUMBER_BY_NAME(ppartno,pPartPath,"XTVFS_GetFormattedDiskAlignSize",context,status) ;
	phpart = pc_getpprt(ppartno,TRUE); 
	XERR_CHECK_RAISE_S(0 != phpart,status,XTVFS_ERROR); 

	*pAlignSize = phpart->isFourKLayout ? 4096 : 512 ;
	status = XTVFS_SUCCEED; 

exit:
XDEBUG_EXIT_POINT
	XDEBUG_EAPIEXIT_2(0u,"status=0x%x,*pAlignSize=%d",status,*pAlignSize); 
	return status;
}

/*---------------------------------------------------------------------------*/
static int IsLastWriteHandle(xtvfsFile handle)
/*!<
  \Description: Checks if the given handle is the last write handle 
                opened for this file. 
	Note: write means not read only, as there are drivers which open
	      file for write with looping mode.  

  \Parameters:  
  \- int : in, file handle.
    \Returns: 1 if it's the last write handle,0 otherwise.
  \*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(IsLastWriteHandle) /* automatically added */ 
	PC_FILE  *pfile = 0;
	int      i = 0;
    int      max_num_files = 0;
    int      found = 0;
	int      is_last_for_write = 0;
	FINODE   *finode = 0;
    PC_FILE  pc_file;
#ifdef DEBUG
	XDBG_Printf ("XTVFS::IsLastWriteHandle Started, handle = %d, \n", handle);
#endif

	pfile = pc_fd2file(handle, 0);
	if (!pfile) {
		XDEBUG_ERROR_1(0u,"XTVFS::IsLastWriteHandle: wrong handle = %d, pfile == 0 !!!!!", handle);
		set_errno(XTVFS_E_HANDLE);
		return 0;
	}
	/*If it's handle of read only. PO_READ_ONLY is 0, so we check if all other flags except AVFS are 0*/
    if (!(pfile->flag & (PO_WRONLY | PO_RDWR))){
		return 0;
	}
	/*save the file inode*/
	finode = pfile->pobj->finode;

    max_num_files = pc_nuserfiles();
    /*Move over all pc_files or until we found 2 handles opened because that enough
	  to tell us it's not the last opened */
	for ( i = 0,found = 0 ; (i < max_num_files) && (found < 2) ; i++ ) {
		 pfile = pc_fd2file(i, 0);
		 OS_CLAIM_FSCRITICAL()
		 if(pfile) {
			 pc_file = *pfile;
		 }
		/*Count only opened fd for write and for this file*/
		if (!pfile || pc_file.is_free || !pc_file.pobj || pc_file.pobj->finode != finode || (!(pc_file.flag & (PO_WRONLY | PO_RDWR)))) {
			OS_RELEASE_FSCRITICAL()
			continue;
		}
		OS_RELEASE_FSCRITICAL()
		/*increment the found counter*/
		found++;
		
	}
    /*set to 1 only if it's the last for write */
	is_last_for_write = (1 == found) ;
#ifdef DEBUG
	XDBG_Printf ("XTVFS::IsLastWriteHandle Ended, handle = %d,is_last_for_write = %d \n", handle,is_last_for_write);
#endif

    return is_last_for_write;
}

// check that the first cluster is the same as in finode, if the first table is in the RAM  
static XTVFSSTATUS CheckExtentFileConsistency(PC_FILE *	pfile)
{
	XTVFSSTATUS		status = XTVFS_SUCCEED;
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*  pwindow;
	CLUSTERTYPE 	clno, clnoex; 
	FINODE*			finode = pfile->pobj->finode;
	unsigned char*	table = NULL;
	XDEBUG_DEFINE_FUNC(CheckExtentFileConsistency) 

    table = table;  /* To avoid compilation warning/errors */
	clno = ((CLUSTERTYPE)finode->fcluster) | (((CLUSTERTYPE)finode->fclusterhi) << 16);
	XJMP_GO(clno);	// Empty file, special case, not relevant for CQ1591400
	pextent_file = GetExtentFile(pfile->ext_file_mem_handle);
	pwindow = pextent_file->pExtentWindow;	
	if(pwindow->TableNumber == 0){
		clnoex = pwindow->ExtentTable[0].cl_start;
		if(clnoex != clno){
			table = (unsigned char*)pwindow->ExtentTable;
			XDEBUG_ERROR_8(0u,"Inconsistent Extent Table= %x %x %x %x : %x %x %x %x",
				table[0], table[1], table[2], table[3], table[4], table[5], table[6], table[7]);
			XERR_CHECK_RAISE_P(clnoex, clno, status, XTVFS_ERROR);
		}
	}

XDEBUG_EXIT_POINT
	return status;	
}



XTVFSSTATUS XtvfsGetSpecificFreeContiguousBlocks(xtvfsFile handle, long start_cluster, long clusters_to_allocate,
												  LBA *lba, unsigned long *number_of_allocated_blocks)
{
    XTVFSSTATUS     status;
	unsigned long  FTIME_;
	PC_FILE        *pfile;
    int            ppartno;
	XI64			temp_numbytes ; 
	XI64			sectors_per_cluster ; 
	XI64			numbytes ; 

	/*Check XTVFS is initialized*/
	CHECK_XTVFS_INIT("XTVFS_GetFreeContiguousBlocks")
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"XTVFS_GetSpecificFreeContiguousBlocks")

#ifdef DEBUG
	XDBG_Printf("SZ@NDS: XTVFS_GetSpecificFreeContiguousBlocks handle = %d numbytes=%s, lba="XSECTOR_FORMAT_STRING" start \n ", handle,XI64ToChar(&numbytes),*lba);
#endif
	In(ppartno);

	XI64SetLong(&numbytes,0,(unsigned long)clusters_to_allocate);
	XI64ShiftL(&temp_numbytes,&numbytes,9) ; 
	XI64SetLong(&sectors_per_cluster,0,g_StreamAllocationUnit) ; 
	XI64Mul(&numbytes,&temp_numbytes,&sectors_per_cluster) ; 

	*number_of_allocated_blocks = (unsigned long) (g_StreamAllocationUnit * clusters_to_allocate) ;  

    status = GetFreeBlocksWithoutLock(handle, &numbytes, lba, start_cluster, PC_FIXED_FIT );
    /*Set numbytes to fptr_range for indicating that this range might be used by drivers*/
    if(XTVFS_SUCCEED == status){
        status = UpdateRangePointer(handle,&numbytes);
    }
	
	Out(ppartno,FNAME_,  FTIME_);
    /* GetFreeBlocksWithoutLock will take care of the context error */
	return status;
}

#ifdef XTVSER_FEATURE_PMON_ON

PRVFUNC inline double Timeval_Subtract(struct timeval *x, struct timeval *y)
{
	if (x->tv_usec < y->tv_usec) {
		x->tv_sec--;
		x->tv_usec += 1000000;
	}

	return ((double) x->tv_sec - (double) y->tv_sec) + (((double) x->tv_usec - (double) y->tv_usec) / 1000000.);
}


PRVFUNC inline void InWithPmon(int ppartno,struct timeval *ptv1, struct timeval *ptv2, double *pwait_time)
{
	struct timezone tz;

	/* 
		  PLOG:first time stamp 
		  tcount_1 = XtvCurrentTime(); 
	*/
	gettimeofday(ptv1, &tz);
		
	In(ppartno)
	
	/* 
		  PLOG:second time stamp
		  tcount_2 = XtvCurrentTime();
		  wait_time = tcount_2-tcount_1;
	*/
	gettimeofday(ptv2, &tz);
	*pwait_time = Timeval_Subtract(ptv2, ptv1); 	

}

PRVFUNC inline void OutWithPmon(int ppartno,char *FNAME_,unsigned long FTIME_,struct timeval *ptv2, struct timeval *ptv3, 
										double *pwait_time,int* pbytesWritten)
{
	struct timezone tz;
	double access_time;		

	/*
		 PLOG third time stamp
		access_time = XtvCurrentTime()- tcount_2;
	*/
	gettimeofday(ptv3, &tz);
	access_time = Timeval_Subtract(ptv3, ptv2); 	
	PMON_PERF_XTVFSMON_WRITE_TRACE(handle, *pwait_time*1000, access_time*1000, *pbytesWritten)

	Out(ppartno,FNAME_,  FTIME_);
}
#endif


