/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  Copyright © 2014 - 2014 by Cisco Systems, Inc. All rights reserved.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ALLOCATIONS_COUNT  4100		/* should be more than 4094 to check on extent table boundary */
/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/* Check that lba is from the first cluster of the file defined by handle*/
static void CheckCLuster(xtvfsFile	handle, LBA lba)
{
	PC_FILE *	pfile;
	LPARTITION  *plpart;
	CLUSTERTYPE	clno, cluster;

	pfile = pc_fd2file(handle, 0);	
	plpart = pfile->pobj->plpart;
	clno	= pc_sec2cluster(plpart, lba - GET_PPART_BASE(plpart->phpart));					
	cluster = pc_finode_cluster(plpart, pfile->pobj->finode);
	CU_ASSERT_FATAL(clno == cluster);
}

/**
 @brief   Check the XTVFS_FileDivide function.
 		  For the PC/MOR environment only.
 @return  Always 1
 @ingroup General_Tests
*/
int DivideTest(void)
{ 
	XTVFSSTATUS	status;
	xtvfsFile	handle[2];
	XI64		xoffset, numbytes;
	LBA  		lba[ALLOCATIONS_COUNT + 1], lbar;
	int			i;
	const unsigned long allocation_unit_sectors = 2 * g_StreamAllocationUnit;
	const unsigned long allocation_unit = allocation_unit_sectors * 512;
/* allocate 2 Interleaved streams, with extents of 2 cluster sizes. Only the first file is used*/
	status = XTVFS_Open("0.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[0]);
	status = XTVFS_Open("1.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[1]);
	XI64SetLong(&numbytes, 0, allocation_unit);
	XI64SetLong(&xoffset, 0, 0);
	status = XTVFS_GetFreeContiguousBlocks(handle[0], &numbytes, &lba[0], 0);
	CU_ASSERT_FATAL(!status);
	for(i = 0; i < ALLOCATIONS_COUNT; i++){
		status = XTVFS_GetFreeContiguousBlocks(handle[1], &numbytes, &lba[i + 1], 0);
		CU_ASSERT_FATAL(!status);
		status = XTVFS_GetFreeContiguousBlocks(handle[0], &numbytes, &lba[i + 1], 0);
		CU_ASSERT_FATAL(!status);
		CU_ASSERT_FATAL((lba[i + 1] - lba[i]) != allocation_unit);
	}
	XTVFS_Close(handle[1]);
	XTVFS_Delete("1.STR");
/* divide 2 clusters in the loop. At i = 4094 the division point will be between extent tables */	
	for(i = 0; i < ALLOCATIONS_COUNT; i++){
		status = XTVFS_FileDivide(handle[0], allocation_unit_sectors, "3.STR");
		CU_ASSERT_FATAL(!status);
		/* check the new file */
		status = XTVFS_Open("3.STR", XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle[1]);
		CU_ASSERT_FATAL(!status);
		status = XTVFS_GetContiguousAllocatedBlocks(handle[1], &xoffset, &numbytes, &lbar, 0);
		CU_ASSERT_FATAL(!status);
		CU_ASSERT_FATAL(lba[i] == lbar);
		CheckCLuster(handle[1], lbar);
		XTVFS_Close(handle[1]);
		
		/* check the old (divided) file */
		XI64Add(&xoffset, &xoffset, &numbytes);
		status = XTVFS_GetContiguousAllocatedBlocks(handle[0], &xoffset, &numbytes, &lbar, 0);
		CU_ASSERT_FATAL(!status);
		CU_ASSERT_FATAL(lba[i + 1] == lbar);
		CheckCLuster(handle[0], lbar);

	}
	XTVFS_Close(handle[0]);
	XTVFS_Delete("0.STR");
	XTVFS_Delete("3.STR");
	return 1; 	
}

