/* File: Stream1001Test.c
 * Module: XTVFS testing
 */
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

static int s_DoDirectoryCreateDel = 1;
static int 		s_d = 0;


static void DirectoryCreateDel(void* v)
{
	char		dirname[] = "12345678.123", dirformat1[] = "D%d", dirformat[] = "D%d\\D%d";
	char		name[] = "12345678.123\\12345678.123", format[] = "D%d\\D%d\\%d";
	xtvfsFile 	handle;
	XTVFSSTATUS	stat;
	
	for( ; s_DoDirectoryCreateDel && s_d < 9999999; s_d++){
		sprintf(dirname, dirformat1, s_d);
		XTVFS_MkDir(dirname);
		sprintf(dirname, dirformat, s_d, s_d);
		XTVFS_MkDir(dirname);
		sprintf(name, format, s_d, s_d, s_d);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle);
		CU_ASSERT_FATAL(!stat);
		stat = XTVFS_Write(handle, (char*)&s_d, 4, 0);
		CU_ASSERT_FATAL(stat == 4);
		if(s_d & 1){
			stat = XTVFS_Delete(name);
			XTVFS_RmDir(dirname);
		}		
		stat = XTVFS_Write(handle, (char*)&s_d, 4, 0);
		CU_ASSERT_FATAL(stat == 4);
		sleep(1);
		XTVFS_Close(handle);
	}
	printf("\n DirectoryCreateDel finished, s_d = %d, s_DoDirectoryCreateDel = %d");
}


/*---------------------------------------------------------------------------*/
/**
 @brief   Checks making of 1000 directories, with files, and deleting them
 		  from different tasks.  Stress test on mkdir, rmdir.  Defined for 
 		  Fusion only.
 @return  Always 1
 @ingroup General_Tests
*/
int Stream1001Test(void)
/*1. create 1000 directories with stream file
  2. Do 500 times
  2.1 Create directory
  2.2 Check that all extent files are OK
\*---------------------------------------------------------------------------*/
{
	xtvfsFile 	handle;
	char		dirname[] = "12345678.123", dirformat1[] = "%d", dirformat[] = "%d\\%d";
	char		name[] = "12345678.123\\12345678.123", strformat[] = "%d\\%d\\%d.STR",
				extformat[] = "%d\\%d\\%d.EXN";
	char		*aligned_buffer;
	int			i, j, loop_count, numbytes, res, loop_end, loop_delta;
	long		tmp;
	int			*pbuf;
	unsigned long dir_delhandle;
	XTVFSSTATUS	stat;


	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	pbuf = (int*)aligned_buffer;
	loop_count = INITIAL_LOOP_COUNT + CHECK_LOOP_COUNT;
	loop_delta = loop_count / 10;
	while(1)
	{
		i = 0;
		for(loop_end = loop_delta; loop_end <= loop_count; loop_end += loop_delta){
			numbytes = 512;
			s_DoDirectoryCreateDel = 1;
			res = MTTSTAUX_CreateProcess("dirdel", DirectoryCreateDel, 4, 6000, 1, 1, &dir_delhandle);
			for(; i < loop_end; i++){
				sprintf(dirname, dirformat1, i);
				XTVFS_MkDir(dirname);
				sprintf(dirname, dirformat, i, i);
				XTVFS_MkDir(dirname);
				
				sprintf(name, strformat, i, i, i);
				stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
				CU_ASSERT_FATAL(!stat);
				*pbuf = i;
				stat = XTVFS_Write(handle, aligned_buffer, numbytes, 0);
				CU_ASSERT_FATAL(stat == numbytes);

				XTVFS_Close(handle);
			}
			
			s_DoDirectoryCreateDel = 0;
			sleep(2);

			MountUmount("/NDS"); 
			numbytes = 16;
			for(j = 0; j < loop_end; j++){
				sprintf(name, extformat, j, j, j);
				stat = XTVFS_Open(name, XFS_MODE_RD_ONLY, 0, &handle);
				CU_ASSERT_FATAL(!stat);
				
				stat = XTVFS_Read(handle, aligned_buffer, numbytes);
				CU_ASSERT_FATAL(stat == numbytes);
				CU_ASSERT_FATAL(0 == *pbuf);
				CU_ASSERT_FATAL((pbuf[2] - pbuf[0]) == (pbuf[3] - pbuf[1]));	

				XTVFS_Close(handle);
			}
		}
		i = 0;
		for(loop_end = loop_delta; loop_end <= loop_count; loop_end += loop_delta){
			for(; i < loop_end; i++){
				sprintf(name, strformat, i, i, i);
				XTVFS_Delete(name);
				sprintf(dirname, dirformat, i, i);
				XTVFS_RmDir(dirname);
				sprintf(dirname, dirformat1, i);
				XTVFS_RmDir(dirname);
			}
			WaitFreeSpaceTaskEnd("A:");
		}
	}
	return 1;
}
