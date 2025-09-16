
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"


static char buff[1024];
#define INITIAL_LOOP_COUNT 1000
#define CHECK_LOOP_COUNT 500
/*---------------------------------------------------------------------------*/
/**
 @brief  Checks read After Eof functionality.  Fusion only.
 @return  Always 1
 @ingroup General_Tests
*/
int Check1001Test(void)
/*
  \Description: Checks read After Eof functionality
  1. create 1000 directories with stream file
  2. Do 500 times
  2.1 Create directory
  2.2 Check that all extent files are OK
    \Returns: always 1
\*---------------------------------------------------------------------------*/
{
	xtvfsFile 	handle;
	char		dirname[] = "12345678.123", dirformat[] = "%d";
	char		name[] = "12345678.123\\12345678.123", strformat[] = "%d\\%d.STR",
				extformat[] = "%d\\%d.EXN";
	char		*aligned_buffer;
	int			i, loop_count, numbytes = 512;
	long		tmp;
	int			*pbuf;
	XTVFSSTATUS	stat;


	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	pbuf = (long*)aligned_buffer;
	loop_count = INITIAL_LOOP_COUNT + CHECK_LOOP_COUNT;
	numbytes = 16;
	for(i = 0; i < loop_count; i++){
//		sprintf(name, strformat, i, i);
		sprintf(name, extformat, i, i);
//		stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle);
		stat = XTVFS_Open(name, XFS_MODE_RD_ONLY, 0, &handle);
		CU_ASSERT_FATAL(!stat);
		
		stat = XTVFS_Read(handle, aligned_buffer, numbytes);
		CU_ASSERT_FATAL(stat == numbytes);
		CU_ASSERT_FATAL(0 == *pbuf);
		CU_ASSERT_FATAL((pbuf[2] - pbuf[0]) == (pbuf[3] - pbuf[1]));
		
//		CU_ASSERT_FATAL(i == *pbuf);

		XTVFS_Close(handle);
	}
/*
	for(i = 0; i < loop_count; i++){
		sprintf(dirname, dirformat, i);
		XTVFS_RmDir(dirname);
	}
*/
	return 1;
}
