/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamFileTest.c $    $Revision: 9 $
  VSS last change:    $Author: Obeneliy $    $Date: 24/09/03 14:36 $    $Modtime: 24/09/03 14:36 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#ifdef _MSC_VER 
#include "windows.h"
#endif

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("SetSize0StreamTest.c", XFS)

/*---------------------------------------------------------------------------*/
/**
 @brief  Write to stream file using seek, test you can read what you wrote.
 @return  Always 1
 @ingroup General_Tests
*/
int WriteMiddleStreamTest(void)
/* The testing procedure :
   1. Open new stream file 
   2. Write 10KB with zeros.
   3. Close the handle to file. 
   4. Open the file back for write
   5. Write every even sector
   6. Close the file
   7. Open the file back for read
   8. Read every sector and check that every odd sector is 0 and even sector is correct
   9. Check the file size
   10. Close the file
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle;
	char			name[] = "NAME.STR";
	XI64			offset, newOffset, size , expected_size;
	XTVFSFileStatus info;
	int             *buf;                  
	unsigned long	i, numbytes;

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	XTVFS_stat(name, &info);
	numbytes = 10 * 1024;
	buf = XtvfsUnitGetSectorAllignedBuffer();
	memset(buf, 0, numbytes);
	stat = XTVFS_Write (handle,(char *) buf, numbytes, 0);
	assert(stat == numbytes);
	stat = XTVFS_Close(handle);
	assert(!stat);

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	for(i = 0; i< numbytes; i+=1024){
		XI64SetLong(&offset, 0, i);
		buf[0] = i;
		stat = XTVFS_Seek(handle, &offset, XFS_SEEK_MODE_SET, &newOffset);
		assert(!stat);
		stat = XTVFS_Write (handle,(char *) buf, 512, 0);
		assert(stat == 512);
	}
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	for(i = 0; i< numbytes; i+=512){
		XI64SetLong(&offset, 0, i);
		stat = XTVFS_Seek(handle, &offset, XFS_SEEK_MODE_SET, &newOffset);
		assert(!stat);
		stat = XTVFS_Read(handle,(char *) buf, 512);
		assert(stat == 512);
		if(i & 512){
			assert(!buf[0]);
		} else {
			assert(buf[0] == i);
		}
	}
	
	XI64SetLong(&expected_size, 0, numbytes);
	stat = XTVFS_GetSize(handle, &size);
	assert(!stat);
	assert(XI64Equal(&size, &expected_size));
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Delete(name);
	
	return 1;
}





