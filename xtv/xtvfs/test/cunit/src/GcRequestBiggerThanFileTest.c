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
  File: GcRequestBiggerThanFileTest.c
  Module: XTVFS Testing
  
  Description: Check that no GC done for max offset bigger than max offset for read
  Not for Fusion
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CLUSTER_SIZE (3008*1024)
#define SECTOR_SIZE  512
#define SECTOR_SIZE1  (SECTOR_SIZE - 1)


/*===========================================================================*/
/*!
  @brief The test to check CQ1605109: Negative fsize after GC
  @return Always 1
  @ingroup Garbage_Collection_Tests
*/
/*  1. Write 1 sector
	2. Try to GC 8 clusters
	3. Check that nothing was changed
	GC stands for Garbage Collection.
*/
int GcRequestBiggerThanFileTest(void)
{ 
	xtvfsFile 		handle;
	XTVFSSTATUS		stat;
	static char		buf1[1024]; 				 
	static char		*buf;
	static char		name[16] = "STREAM.STR";
	int 			ret;
	XI64			cur_offset,	cur_numbytes, total_offset, total_numbytes, size, shouldbe;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	buf = (char*)((((int)buf1) + SECTOR_SIZE1) & ~SECTOR_SIZE1);
	
	/*	1. Write 1 sector */
	ret = XTVFS_Write (handle, buf, SECTOR_SIZE, 0);
	assert(ret = SECTOR_SIZE);
	/* 	2. Try to GC 8 clusters */
	XI64SetLong(&total_offset, 0, 0);
	cur_offset = total_offset;
	XI64SetLong(&total_numbytes, 0, 8 * CLUSTER_SIZE);
	cur_numbytes = total_numbytes;
	stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, 
							&total_offset, &total_numbytes);
	/* 	3. Check that nothing was changed */
	assert(	stat == XTVFS_W_NO_OP);
	XTVFS_GetSize(handle, &size);
	XI64SetLong(&shouldbe, 0, SECTOR_SIZE);
	assert(XI64Equal(&size, &shouldbe));
	XTVFS_Close(handle);

	XTVFS_Delete(name);
	return 1; 	
}
