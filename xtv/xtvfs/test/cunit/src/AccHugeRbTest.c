/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: GCTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/

/*!
  feature Xtvfs_tests
  testtopic Garbage_Collection
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>
/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("AccHugeRbTest.c", XFS)

#define MAX_OFFSET_GB			(600) // GB



/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XI64			    s_offset;
static int              *s_buf;                  /* buffer size = 128 integers = 512 bytes = 1 sector size */
static xtvfsFile		s_whandle;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int AccHugeRbTest(void);
static void Write2clusters(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void Write2clusters(void)
{
	XTVFSSTATUS		stat;
	stat = XTVFS_Seek(s_whandle, &s_offset, XFS_SEEK_MODE_END, 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Write (s_whandle,(char *) s_buf, 512, 0);
	assert(stat == 512);
}

/*!
  @brief Testing the GC of More then 4 GB.
  @return  Always 1
  @ingroup Garbage_Collection_Tests
*/
/*---------------------------------------------------------------------------*/
int AccHugeRbTest(void)
/*!<
  \Description: GCTestInit : Initialize the test :
   1. Open  new (truncated) stream file named 0.STR  
   2. Write  2 clusters
   3. LOOP while max offset < MAX_OFFSET_GB
   3.1 Write 2 * 1024 clusters 
   3.2 Cut 2 * 1024 clusters
  \Parameters: None.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	int             j;
	XTVFSSTATUS		stat;
	unsigned long	sectors_in_cluster, sectors_in_max_offset, cut_offset,
		clusters_in_max_offset, i, sectors_in2clusters;
	char			name[] = "0.STR";
	xtvfsFile		chandle;
	XI64			two_clusters;
	XTVFSFileStatus info;

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &s_whandle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &chandle);
	XDEBUG_ASSERT(!stat);

	XTVFS_stat(name, &info);
	XI64SetLong(&s_offset, 0, info.st_blksize * 2 - 512);
	/* Cut size = 2048 clusters */
	XI64SetLong(&two_clusters, 0, info.st_blksize * 2 );
	sectors_in_cluster = info.st_blksize / 512;
	sectors_in2clusters = info.st_blksize / 256;
	cut_offset = 0;
	s_buf = XtvfsUnitGetSectorAllignedBuffer();
	Write2clusters();
	
	 /*  3. while max offset < MAX_OFFSET_GB */
	sectors_in_max_offset =  MAX_OFFSET_GB * 1024 * 1024 * 2;
	clusters_in_max_offset = sectors_in_max_offset / sectors_in_cluster;
	for(i = 0; i < clusters_in_max_offset; i+=2048){
		/* write 2048 clusters */
		for(j = 0; j < 1024; j++){
		Write2clusters();
			cut_offset += sectors_in2clusters;
		}
		stat = XTVFS_CutFromHead(chandle, cut_offset);
		XDEBUG_ASSERT(!stat);
	}
	stat = XTVFS_Close(s_whandle);
	stat = XTVFS_Close(chandle);
	XTVFS_Delete(name);
	return 1;
}
