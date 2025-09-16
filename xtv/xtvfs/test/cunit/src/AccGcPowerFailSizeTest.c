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
 
    Project:		XTV 
	Module:			XTVFS
	File:			AccGcPowerFailSizeTest.c
	Author:			szak
	
 Description:  On a Stream File, test the Max Offset after cutting clusters from the
     the middle of the file.  In non-Fusion case: test also after remount.

     This test simulates a Power Failure by doing unmount & mount of the hard disk
     (MOR only) - no reformat.
     Gc = garbage collection, needed anytime you delete from the disk.
     This test only looks at the Max Offset characteristic of the file after deleting,
     it does not check the second phase, where the deleted space is returned to the 
     free-space list.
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
#ifdef _MSC_VER 
#include "windows.h"
#endif
/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("AccPosPowrFailureAfterGcSizeTst.c", XFS)


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XI64			    s_MaxOffset;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief On a Stream File, test the Max Offset after cutting clusters from the
         the middle of the file.  In non-Fusion case: test also after remount.
  @return Always returns 1
  @ingroup Garbage_Collection_Tests 
*/
/*!
@details
   1. Open new (truncated) stream file named 0.STR.<br>
   2. Write  4 clusters<br>
   3. Check Max offset using handle<br>
   4. Cut(using GC)  2 clusters in the middle<br>
   5. Check Max offset using handle<br>
   6. Close the file<br>
   7. Check Max offset using name<br>
   8. Unmount/mount disc  (in NOT fusion case only)<br>
   9. Check Max offset using name
 */
int AccGcPowerFailSizeTest(void)
{
	XTVFSSTATUS		stat;
	char			name[] = "0.STR";
	xtvfsFile		handle;
	unsigned long	stream_allocation_unit =0;
	XI64			cur_offset, size, offset;	
	XI64			cur_numbytes;
	XI64			total_offset;
	XI64			total_numbytes;
	XTVFSFileStatus info;
	unsigned long	write_size;
	char*			buf;

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	XDEBUG_ASSERT(!stat);
	/* alignment */
	XTVFS_stat(name, &info);
	write_size = info.st_blksize * 4;
	stream_allocation_unit = info.st_blksize >> 9;
	XI64SetLong(&size, 0, info.st_blksize);
#ifdef _MSC_VER
	buf = VirtualAlloc( NULL, write_size, MEM_COMMIT, PAGE_READWRITE);
	if(!buf){
		XDEBUG_ASSERT(NULL != buf);
		return 0;
	}
#else
	buf = XtvfsUnitGetSectorAllignedBuffer();
#endif
	/*       2. Write  4 clusters */
	stat = XTVFS_Write (handle,(char *) buf, write_size, 0);
	assert(stat == write_size);
		/* 5. Check Max offset using handle and name*/
	stat = XTVFS_GetMaxOffset( handle, &s_MaxOffset);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_stat( name, &info);
	XDEBUG_ASSERT(!stat);
	XDEBUG_ASSERT(XI64Equal(&s_MaxOffset, &info.st_size));
	/* 4. Cut(using GC)  2 clusters in the middle */
	cur_offset = size;	
	XI64Add(&cur_numbytes, &cur_offset,	&cur_offset);	
	total_offset = cur_offset;
	total_numbytes = cur_numbytes;
	stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	XDEBUG_ASSERT(!stat);
		/* 5. Check Max offset using handle and name*/
	stat = XTVFS_GetMaxOffset( handle, &offset);
	XDEBUG_ASSERT(!stat);
	XDEBUG_ASSERT(XI64Equal(&s_MaxOffset, &offset));
	stat = XTVFS_stat( name, &info);
	XDEBUG_ASSERT(!stat);
	XDEBUG_ASSERT(XI64Equal(&s_MaxOffset, &info.st_size));
		/* 6. Close the file */
	stat = XTVFS_Close(handle);
		/* 7. Check Max offset using name	*/
	stat = XTVFS_stat( name, &info);
	XDEBUG_ASSERT(!stat);
	XDEBUG_ASSERT(XI64Equal(&s_MaxOffset, &info.st_size));
#ifndef FUSION   /* in FUSION check next manually */
		/* 8. Unmount/mount disc	*/
	stat = UnmountInternalDisc ("A:", 0);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Mount ("A:");
	XDEBUG_ASSERT(!stat);
		/* 9. Check Max offset using name	*/
	stat = XTVFS_stat( name, &info);
	XDEBUG_ASSERT(!stat);
	XDEBUG_ASSERT(XI64Equal(&s_MaxOffset, &info.st_size));

	XTVFS_Delete(name);

#endif

	return 1;
}

