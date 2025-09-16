/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: CutTest.c $    $Revision: 12 $
  VSS last change:    $Author: Obeneliy $    $Date: 3/12/03 17:24 $    $Modtime: 3/12/03 17:23 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>

/* project include files */
#include "XtvTypes.h"
#include "XTVFSAPI.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("CutTest.c", XFS)

static char FileName[] =  "file.str";
static char ExtName[]  =  "file.ext";

#define LOG_SECTOR_SIZE	(9)
#define FILE_SIZE        2  /* 2 clusters*/
#define CUT_SIZE         1  /* 1 cluster*/

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*holds the partition we test*/
/*extern char PpartName[];*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int CutTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
int CutTest(void)
/*!<
  \Description: CutTest : Testing the XTVFS_CutFromHead operation .
   The testing procedure :
   1.  Open new stream file.
   2.  Request disk space, which equal to FILE_SIZE*BytesPerCluster bytes.
       (this action is also create the extent file)
   3.  Check both the stream file and extent file are created and OK.
   4.  Open the file again as cyclic file.
   5.  Try to cut size of (CUT_SIZE*SectorsPerCluster) sectors from the head of the file.
   6.  Check that the difference between the original size and size after the cut is equal 
       to the size of the cutable part. 
   7.  Check the consistently in the cutable file size 
   8.  Close the file (close its 2 instances).
   9.  Get the file descriptor through FAT, and check its size remained the size after the cut
   10. Delete the file(s) from disk.
   
  \Parameters: None.      
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{ 
	XTVFSFileStatus info;
	XI64			SizeAfter, SizeBefore, xdelta, size;
	unsigned long   BytesPerCluster, SectorsPerCluster;
	XTVFSSTATUS		stat;
	xtvfsFile		cut_handle, write_handle;
	unsigned long	delta;
	long			tmp;
	xtvfsStatusObject	statobj;

	XDBG_Printf("\nXTVFS_TestApp : CutTest started ");
	stat = XTVFS_setCWD(GetPpartName(FALSE));
	assert(!stat);

	stat = XTVFS_Open(FileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &write_handle);
	assert(!stat);
	XTVFS_stat(FileName, &info);
	XDBG_Printf("XTVFS_TestApp : CutTest: st_blksize = %d \n", info.st_blksize);
	/* Calculate requested disk space size (=FILE_SIZE * cluster size) (bytes) */
	BytesPerCluster = info.st_blksize;
	SectorsPerCluster = BytesPerCluster >> LOG_SECTOR_SIZE;
	XI64SetLong(&size, 0, FILE_SIZE*BytesPerCluster);
	stat = XTVFS_GetFreeContiguousBlocks (write_handle, &size, &delta, 0);
	assert(!stat);

	stat = XTVFS_GetFreeContiguousBlocks (write_handle, &size, &delta, 0);
	assert(!stat);

	XI64SetLong(&SizeBefore, 0, 0);
	/* Check both the stream file and extent file are created and OK */
	stat = XTVFS_stat(FileName,&info);
	assert (!stat);
	stat = XTVFS_stat(ExtName,&info);
	assert (!stat);

	/* Additional check : compare between the extent file and the VFAT */
	stat = CompareExtFileWithFAT (GetPpartName(FALSE),FileName, 10);
	assert (!stat);

	XTVFS_GetSize(write_handle, &SizeBefore); 
	/* Open the file again as cyclic file */
	stat = XTVFS_Open(FileName, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &cut_handle);
	assert(!stat);
	/* Try to CutFromHead CUT_SIZE number of clusters */
	stat = XTVFS_CutFromHead(cut_handle,CUT_SIZE*SectorsPerCluster); 
	if (stat != XTVFS_SUCCEED){                /* Cut failed*/
		XDBG_Printf("XTVFS_TestApp : CutTest: XTVFS_CutFromHead failed.\n");
		assert(stat == XTVFS_SUCCEED);
		return 0;
	}
	/* Cut succeeded. */
	XDBG_Printf("XTVFS_TestApp : Cut_Task: CutFromHead succeeded.\n");
	/* Check that the difference between the size of the file before and after the cut,
	   is equal to the size of the cutable part.                                         */
	XTVFS_GetSize(write_handle, &SizeAfter); 
	XI64Sub(&xdelta, &SizeBefore, &SizeAfter);
	XI64GetLong(&xdelta, &tmp, &delta);
	if (delta == (CUT_SIZE*BytesPerCluster)){              
		/* difference is OK  */
		XDBG_Printf("XTVFS_TestApp : Cut_Task: Succeeded. Size before cut: %s. Size to cut: %u sectors.\n",
			XI64ToChar(&SizeBefore),CUT_SIZE*SectorsPerCluster);
		XDBG_Printf("XTVFS_TestApp : Size after cut: %s.\n",XI64ToChar(&SizeAfter));
	}else{                    
		/* difference is not OK */
		XDBG_Printf("XTVFS_TestApp : Cut_Task: FAILED. Size before cut: %s. Size to cut: %u sectors. \n",
			XI64ToChar(&SizeBefore),CUT_SIZE*SectorsPerCluster);
		XDBG_Printf("XTVFS_TestApp :  Size after cut: %s\n",XI64ToChar(&SizeAfter));
		assert(delta == (CUT_SIZE*BytesPerCluster));
		return 0;
	}

	/* Check consistently in the cutable file size */
	XTVFS_GetSize(cut_handle, &SizeBefore); 
	assert(XI64Equal(&SizeBefore, &SizeAfter));

	/* Close the files */
	stat = XTVFS_Close(cut_handle);
	stat = XTVFS_Close(write_handle);
	/* Additional check : compare between the extent file and the VFAT */
	stat = CompareExtFileWithFAT (GetPpartName(FALSE),FileName, 10);
	assert (!stat);

	/* Get the file descriptor through FAT, and check its size remained the size after the cut */
	stat = XTVFS_GFirst(&statobj, FileName);
	assert(!stat);
	assert(XI64Equal(&SizeBefore, &statobj.fsize));
	XTVFS_GDone(&statobj);
	
	/* Delete the file from disk */
	XTVFS_Delete(FileName);
	XDBG_Printf("\nXTVFS_TestApp : CutTest finished ");
	return 1;
}


