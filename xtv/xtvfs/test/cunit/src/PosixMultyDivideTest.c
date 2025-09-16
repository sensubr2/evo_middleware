/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: MultyDivideTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixMultyDivideTest.c", XFS)


#define LOOPS_COUNT 10
#define FILES_COUNT  7


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XI64			    size;
static unsigned long	s_StreamAllocationUnit =0;
static int              buf1[2048];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int MultyDivideTest(void);
static int MultyDivideTestInit(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**	@brief 	Testing the divide action being done several times on several stream files.
	@return  Always 1
	@ingroup General_Tests
*/
 int MultyDivideTest(void)
/* The testing procedure :
   1. Initiate the test (by internal routine MultyDivideTestInit) : prepare (FILES_COUNT-1)
      new (truncated) stream files,write (LOOPS_COUNT+1) clusterse.
   2. Open all the files in loop mode.
   3. On all the files :
       a. Divide each time 1 cluster (beside the last cluster of the files).
	   b. Check the diving action : Read and compare
   4. Close and delete of files.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MultyDivideTest)
	XTVFSSTATUS		stat;
	xtvfsFile		handle[FILES_COUNT - 1], rhandle;
	long			j, k;
	unsigned long	uoffset;
	XI64			xoffset;
	char			name[16];

    XDEBUG_LOW_REPORT_0(0U, " : MutliDivideTest started ");

	stat = MultyDivideTestInit();
	uoffset = s_StreamAllocationUnit;
	/* Open all the files */
	for(k = 0; k < FILES_COUNT - 1; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING | XFS_MODE_CREATE, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
	}
	for(k = 0; k < FILES_COUNT - 1; k++){  /*loop on all the files*/
		for(j = 0; j < LOOPS_COUNT; j++){  /*loop on all the clusters (beside the last one) in each file*/
			/* Divide 1 cluster from the file */
#if 1
			stat = XTVFS_FileDivide(handle[k], uoffset, "HEAD.STR");
			XDEBUG_ASSERT(!stat);
#endif
			/* Open the file in read-only mode, and validate its lba by calculate the offset from
			   the original begining of the file to the begining of the file after j dividings.
			   Then get the lba of this offset (actually the lba of the begining of the file after
			   dividing, and compare it to a refferenced lba */
			sprintf(name, "%d.STR", k);
			stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle);
			XDEBUG_ASSERT(!stat);
			XI64SetLong(&xoffset, 0, uoffset * (j + 1));
			XI64ShiftL(&xoffset,&xoffset, 9);
			stat = XTVFS_Seek (rhandle,&xoffset, XFS_SEEK_MODE_SET, 0);
			stat = XTVFS_Read (rhandle,(char *) buf, 4096);
			if(!((stat == 4096) && (buf[0] == k) && (buf[1] == j+1)))
			{
			    XDEBUG_ERROR_6(0U, "stat = %d != 4096 || buf[0] = %d != k = %d || buf[1] = %d != j+1 = %d xoffset = %s",
					  stat, buf[0], k, buf[1], j+1, XI64ToChar(&xoffset));
			    XDEBUG_ASSERT((stat == 4096) && (buf[0] == k) && (buf[1] == j+1));
			}
			/* close the file */
			stat = XTVFS_Close(rhandle);
			/* Check the file created by the divide action. Open it, calculate its start lba, and compare
			   it to refferenced lba, and then close the file */
			stat = XTVFS_Open("HEAD.STR", XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle);
			XDEBUG_ASSERT(!stat);
			stat = XTVFS_Close(rhandle);
			stat = XTVFS_Open("HEAD.STR", XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle);
			XDEBUG_ASSERT(!stat);
			stat = XTVFS_Close(rhandle);
		}
	}
	/* Close and delete the files */
	for(k = 0; k < FILES_COUNT - 1; k++){
		stat = XTVFS_Close(handle[k]);
		XDEBUG_ASSERT(!stat);
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Delete (name);
		XDEBUG_ASSERT(!stat);
	}
/*stat = XTVFS_Delete ("HEAD.STR");*/
/*XDEBUG_ASSERT(!stat);*/
	XDEBUG_LOW_REPORT_0(0U, " MutliDivideTest finished ");

	return 1;
}

/*---------------------------------------------------------------------------*/
static int MultyDivideTestInit(void)
/*!<
  \Description: MultyDivideTestInit : Initialize the test :
   1. Open (FILES_COUNT-1) new (truncated) stream files (named 0.STR, 1.STR, .. (FILES_COUNT-2).STR).
   2. For each file allocate (LOOPS_COUNT+1) clusters, and save the lba of start of each cluster
      of the file (in the lba array, lba[x][y], x - file index, y - cluster index).
   3. Close the files.

  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle[FILES_COUNT];
	long			i, j, k;
	char			name[16];
	XTVFSFileStatus info;

/*alignment*/
	i = (int)buf1;
	j = (i + 4095) & ~4095;
	buf = (int*)j;
	for(k = 0; k < FILES_COUNT - 1; k++){
		sprintf(name, "%d.STR", k);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[k]);
		XDEBUG_ASSERT(!stat);
		XTVFS_stat(name, &info);
		s_StreamAllocationUnit = info.st_blksize >> 9;
		XI64SetLong(&size, 0, info.st_blksize);
		buf[0] = k;
		for(j = 0; j < (LOOPS_COUNT + 1); j++){
		  buf[1] = j;
		  for(i = 0; i < s_StreamAllocationUnit; i+=8){
			stat = XTVFS_Write (handle[k],(char *) buf, 4096, 0);
		  }
		}
		stat = XTVFS_Close(handle[k]);
	}
	return 1;
}

