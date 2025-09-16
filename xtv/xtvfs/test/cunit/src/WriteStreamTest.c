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
XDEBUG_DEFINE_FILE("WriteStreamTest.c", XFS)

#define LOOPS_COUNT 10
/*****************************************************************************\
  \Constants
\*****************************************************************************/
static 	char			name[] = "NAME.STR";

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int             *buf, s_Iteration = 0, s_ReadIteration;      
static unsigned long	s_offset = 0;
static const unsigned long	s_Numbytes = 1 << 20;   /* 1MB */

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static void CheckSize(xtvfsFile handle)
{
	XTVFSSTATUS		stat;
	long			high;
	XI64			xnumbytes;
	unsigned long	numbytes;
	stat = XTVFS_GetSize(handle, &xnumbytes);
	assert(!stat);
	XI64GetLong(&xnumbytes, &high, &numbytes);
	assert(s_offset == numbytes);
}

static xtvfsFile Open()
{
	XTVFSSTATUS		stat;
	xtvfsFile handle;
	XDEBUG_DEFINE_FUNC(Open)

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS | XFS_MODE_APPEND, 0, &handle);
	assert(!stat);
	CheckSize(handle);

	return handle;
}


static void Write(xtvfsFile handle)
{
	XTVFSSTATUS		stat;
	XDEBUG_DEFINE_FUNC(Write)

	buf[0] = s_Iteration;
	stat = XTVFS_Write (handle,(char *) buf, s_Numbytes, 0);
	assert(stat == s_Numbytes);
	buf[0] = -s_Iteration;
	stat = XTVFS_Write (handle,(char *) buf, s_Numbytes, 0);
	assert(stat == s_Numbytes);
	s_offset += 2 * s_Numbytes ;
	CheckSize(handle);
}


static void Read1(xtvfsFile handle, unsigned long offset, int value)
{
	XI64			xoffset, xnew_offset;
	XDEBUG_DEFINE_FUNC(Read1)
	XTVFSSTATUS		stat;

	XI64SetLong(&xoffset, 0, offset);
	stat = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, &xnew_offset);
	stat = XTVFS_Read (handle,(char *) buf, 512);
	assert(stat == 512);
	assert(buf[0] == value);
}

static void Read(xtvfsFile handle)
{
	XDEBUG_DEFINE_FUNC(Read)
	Read1(handle, 2 * s_ReadIteration * s_Numbytes, s_ReadIteration);
	Read1(handle, (2 * s_ReadIteration + 1) * s_Numbytes, -s_ReadIteration);
}

/*---------------------------------------------------------------------------*/
/**
 @brief  Test read and write to a stream file.
 @return  Always 1
 @ingroup General_Tests
*/
int WriteStreamTest(void)
{
	XDEBUG_DEFINE_FUNC(WriteStreamTest)
	xtvfsFile 		handle;
	XTVFSFileStatus info;
	unsigned long	i, j;

	/* Precondition : alignment	*/
	buf = XtvfsUnitGetSectorAllignedBuffer();
	for(i = 1; i <= LOOPS_COUNT; i++){

		/* step 0: open stream file	*/
		handle = Open();
		for(j = 0; j < i; j++){

			/*step 1: Write and read several times. read is similar to the write */
			Write(handle);
			for(s_ReadIteration = s_Iteration; s_ReadIteration >= 0; s_ReadIteration--){
				Read(handle);
			}
			s_Iteration++;
		}

		/* step 2: close the file */
		XTVFS_Close(handle);

		/* step 3: return to step 0 for 10 times */
	}
	return 1;
}






