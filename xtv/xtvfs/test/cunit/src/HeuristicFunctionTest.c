/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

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

#include <sys/types.h>
#include <sys/stat.h>
//#define _XOPEN_SOURCE 600 /* necessary to get posix_fadvise() */
#include <fcntl.h>



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XTVFS_INODE_FIND_FILE_PROC_NAME_FULL_PATH "/proc/xtvfs/inode_find_file"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char buff[100 * 1024];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void read_from_proc(int *phandle, int *prate);
void clean_cache(void);
int check_heuristic_function(char* file_name, int flags);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/*
This test check the heuristic function InodeFindFile().
InodeFindFile() is a function that get inode and should return the proper File*.
It doing this by searching the file that has the correct permissions for the operation (Read/Write) and also try to chose the 
one that its request range (f_request_offset_start and f_request_offset_end) includes the given offset.
The way to check it is by writing the results of the heuristic function into /proc/inode_find_file and to read it from the test.
The results that are saved in the /proc/inode_find_file are the xtvfs handle of the chosen file and the rate of the selection (for file with proper
permission and proper request range - the rate should be 3).
Please Note: The writing to the /proc/inode_find_file is depened on #define XTVFS_PROC_FEATURE, which is enabled in debug nad release_dbg mode, 
			so the test suppose to fail for xtvfs.ko that been compiled without this define!!
The test checks stream files as well as data files.
The test stages:
1. Open a file for read+write, write to it and close it.
2. Open file for read, seek to offset1, read 1 sector, read from proc the xtvfs handle (and save it as proc_read_handle) and the rate (ensure it 3).
3. Open file for write, seek to offset3, write 1 sector, read from proc the xtvfs handle (and save it as proc_write_handle) and the rate (ensure it 3).
4. Open file for read+write, seek to offset2, write 1 sector, read from proc the xtvfs handle (and save it as proc_rw_handle) and the rate (ensure it 3).
Ensure that proc_read_handle != proc_write_handle != proc_rw_handle (i.e. the heuristic file chose different Files for each operation).
Clean the cache
5. With the read handle, seek to offset1, read 1 sector, read from proc the xtvfs handle, compare it to the saved proc_read_handle and ensure rate is 3.
6. With the Write handle, seek to offset3, write 1 sector, read from proc the xtvfs handle, compare it to the saved proc_write_handle and ensure rate is 3.
7.1 With the read+write handle, seek to offset2, read 1 sector, read from proc the xtvfs handle, compare it to the saved proc_read_handle (and not proc_rw_handle) and ensure rate is 2 (due to the bug in the heuristic funcion).
7.2 With the read+write handle, write 1 sector, read from proc the xtvfs handle, compare it to the saved proc_rw_handle and ensure rate is 3.
Clean the cache
7.3 With the read+write handle, seek to offset1 (where the read handle is), write 1 sector, read from proc the xtvfs handle, compare it to the saved proc_rw_handle and ensure rate is 3.
7.4 With the read+write handle, seek to offset3 (where the write handle is), read 1 sector, read from proc the xtvfs handle, compare it to the saved proc_rw_handle and ensure rate is 3.
Close the handles and delte the file.

Curently we have a bug in the heuristic function which select for read with RW handle other Read handle (if exist) with rate = 2 or the RW handle (if there is no other Read handle) with rate = 0.
The reason is that it's not checking if we asked for read and the RW file has read permission. We tried to fix it but then we encounterd with problem that for read the Read handle as well as the RW
handle might be selected and if both request ranges are fit the wrong handle might be selected. This is a problem if the RW handle been selected and the Read handle stay stuck in other offset and
after that a GC on the offset that the Read handle is stuck on will fail although there is not a reall read from there.

This test is for Fusion only
*/
/**
 @brief  Check the heuristic function InodeFindFile(), that gets the inode and should return the 
 proper File*.  The results of the heuristic function are written into /proc/inode_find_file,
 the xtvfs handle of the chosen file and the rate of the selection (for file with proper
 permission and proper request range - the rate should be 3).
 The writing to the /proc/inode_find_file is depened on #define XTVFS_PROC_FEATURE, 
 which is enabled in debug nad release_dbg mode.  Test will fail otherwise.
 The test checks stream files as well as data files. for Fusion only.
 @return  Always 1
 @ingroup General_Tests
*/
int HeuristicFunctionTest(void)
{
	check_heuristic_function("DATA.DAT", XFS_MODE_DFS);
	check_heuristic_function("STR.STR", XFS_MODE_VFS);
	return 1;
}


/* Verify that InodeFindFile() return the proper file.
    We do this by reading the last chosen handle and the rate from /proc. */
int check_heuristic_function(char* file_name, int flags)
{
	XTVFSSTATUS 	status ; 
	xtvfsFile 		write_handle, read_handle, rw_handle;
	int 			proc_write_handle, proc_read_handle, proc_rw_handle, tmp_proc_handle;
	int 			rate, tmp, res;
	XI64 			xoffset1, xoffset2, xoffset3;
	char*			aligned_buffer;	

	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));

	/* The offsets must be the last sector of 4K bytes 
	since for data file read, VFS calls xtvfs for each sector of the 8 sectors in the block and 
	we want that the last call will be with the our offset in order to check the result of the 
	heristic function for this offset and handle*/
	XI64SetLong(&xoffset1, 0, 512*7);		/* In the first cluster */
	XI64SetLong(&xoffset2, 0, 512*63);		/* In the second chunk */
	XI64SetLong(&xoffset3, 0, 512*103);		/* In the third chunk */


	/* 1
	open the file for read + write*/ 
	status = XTVFS_Open( file_name, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &rw_handle); 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	/* allocate and write */
	status = XTVFS_WriteEx(rw_handle, aligned_buffer, 100 * 1024, &tmp);
	CU_ASSERT(100 * 1024 == tmp);
	res = posix_fadvise64(rw_handle, 0, 0,POSIX_FADV_RANDOM);	
	CU_ASSERT(0 == res); 	
	if (res != 0) {
		printf("posix_fadvise failed. errno=%d, %s. res = %d \n", errno, strerror(errno), res);
	}

	/* Close the RW handle */
	status = XTVFS_Close(rw_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	clean_cache();

	/* 2 */
	/* open the file for read*/ 
	status = XTVFS_Open( file_name, XFS_MODE_RD_ONLY | XFS_MODE_CREATE | flags, 0 , &read_handle); 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	res = posix_fadvise64(read_handle, 0,100 * 1024,POSIX_FADV_RANDOM);
	CU_ASSERT(0 == res); 
	if (res != 0) {
		printf("posix_fadvise failed. errno=%d, %s \n", errno, strerror(errno));
	}

	/* Seek, read 1 sector, check /proc and save the xtvfs read handle*/
	status = XTVFS_Seek(read_handle, &xoffset1, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);
	tmp = XTVFS_Read(read_handle, aligned_buffer, 512);
	CU_ASSERT(tmp == 512);
	read_from_proc(&proc_read_handle, &rate);
	CU_ASSERT(3 == rate);
	printf("Read with read_handle from offset %s. proc_read_handle = %d, rate = %d\n", XI64ToChar(&xoffset1), proc_read_handle, rate);


	/* 3 */
	/* open the file for write*/ 	
	status = XTVFS_Open( file_name, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | flags, 0 , &write_handle); 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	res = posix_fadvise64(write_handle, 0,0,POSIX_FADV_RANDOM);
	CU_ASSERT(0 == res); 
	if (res != 0) {
		printf("posix_fadvise failed. errno=%d, %s \n", errno, strerror(errno));
	}


	/* Seek, write 1 sector, check /proc and save the handle*/
	status = XTVFS_Seek(write_handle, &xoffset3, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);	
	status = XTVFS_WriteEx(write_handle, aligned_buffer, 512, &tmp);
	CU_ASSERT(512 == tmp);
	CU_ASSERT(XTVFS_SUCCEED == status);
	read_from_proc(&proc_write_handle, &rate);
	CU_ASSERT(3 == rate);
	printf("Write with write_handle to offset %s. proc_write_handle = %d, rate = %d\n", XI64ToChar(&xoffset3), proc_write_handle, rate);


	/* 4 */
	/* open the file for read+write*/ 	
	status = XTVFS_Open( file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | flags, 0 , &rw_handle); 	
	CU_ASSERT(status == XTVFS_SUCCEED); 
	res = posix_fadvise64(rw_handle, 0,0,POSIX_FADV_RANDOM);
	CU_ASSERT(0 == res); 
	if (res != 0) {
		printf("posix_fadvise failed. errno=%d, %s \n", errno, strerror(errno));
	}

	/* Seek, write 1 sector, check /proc and save the handle*/
	status = XTVFS_Seek(rw_handle, &xoffset2, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_WriteEx(rw_handle, aligned_buffer, 512, &tmp);
	CU_ASSERT(512 == tmp);
	CU_ASSERT(XTVFS_SUCCEED == status);
	read_from_proc(&proc_rw_handle, &rate);
	CU_ASSERT(3 == rate);
	printf("Write with rw_handle to offset %s. proc_rw_handle = %d, rate = %d\n", XI64ToChar(&xoffset2), proc_rw_handle, rate);
	CU_ASSERT(status == XTVFS_SUCCEED); 

	/* Now we have the xtvfs handles of the 3 linux handles. Ensure they are different */
	CU_ASSERT(proc_read_handle != proc_write_handle);
	CU_ASSERT(proc_write_handle != proc_rw_handle);
	CU_ASSERT(proc_read_handle != proc_rw_handle);
	
	/* Now perform operation and ensure that the correct VFS handle is used */
	printf("Repeat last actions whith each handle\n");
	
	/* Clean linux cache in order to let VFS call XTVFS for the translation*/
	clean_cache();
	
	/* 5 
	read from offset1 with read handle
	*/
	status = XTVFS_Seek(read_handle, &xoffset1, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);	
	tmp = XTVFS_Read(read_handle, aligned_buffer, 512);
	CU_ASSERT(tmp == 512);
	read_from_proc(&tmp_proc_handle, &rate);
	CU_ASSERT(3 == rate);
	CU_ASSERT(tmp_proc_handle == proc_read_handle);
	printf("Read with read_handle from offset %s. proc_read_handle = %d, rate = %d\n", XI64ToChar(&xoffset1), tmp_proc_handle, rate);

	/* 6 
	write to offset3 with write handle.
	*/
	status = XTVFS_Seek(write_handle, &xoffset3, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);	
	status = XTVFS_WriteEx(write_handle, aligned_buffer, 512, &tmp);
	CU_ASSERT(512 == tmp);
	CU_ASSERT(XTVFS_SUCCEED == status);
	read_from_proc(&tmp_proc_handle, &rate);
	CU_ASSERT(3 == rate);
	CU_ASSERT(tmp_proc_handle == proc_write_handle);
	printf("Write with write_handle to offset %s. proc_write_handle = %d, rate = %d\n", XI64ToChar(&xoffset3), tmp_proc_handle, rate);

	/* 7.1 
	Read from offset2 with rw handle 
	*/
	status = XTVFS_Seek(rw_handle, &xoffset2, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);
	tmp = XTVFS_Read(rw_handle, aligned_buffer, 512);
	CU_ASSERT(tmp == 512);
	read_from_proc(&tmp_proc_handle, &rate);
	/* Currently the Heuristic function has a bug which select for reading the Read handle if exist, with rate=2, although the RW handle request range is fitting */
	CU_ASSERT(2 == rate);
	CU_ASSERT(tmp_proc_handle == proc_read_handle);
	printf("Read with rw_handle from offset %s. proc_rw_handle = %d, rate = %d\n", XI64ToChar(&xoffset2), tmp_proc_handle, rate);	

	
	/* 7.2 
	Write to offset2 with rw handle 
	*/
	status = XTVFS_WriteEx(rw_handle, aligned_buffer, 512, &tmp);
	CU_ASSERT(512 == tmp);
	CU_ASSERT(XTVFS_SUCCEED == status);
	read_from_proc(&tmp_proc_handle, &rate);
	CU_ASSERT(3 == rate);
	CU_ASSERT(tmp_proc_handle == proc_rw_handle);
	printf("Write with rw_handle to offset %s+512. proc_rw_handle = %d, rate = %d\n", XI64ToChar(&xoffset2), tmp_proc_handle, rate);

	clean_cache();

	/* 7.3
	write to the same position as the read_handle but with the rw handle 
	*/
	status = XTVFS_Seek(rw_handle, &xoffset1, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);	
	status = XTVFS_WriteEx(rw_handle, aligned_buffer, 512, &tmp);
	CU_ASSERT(512 == tmp);
	read_from_proc(&tmp_proc_handle, &rate);
	CU_ASSERT(3 == rate);
	CU_ASSERT(tmp_proc_handle == proc_rw_handle);
	printf("Write with rw_handle to offset %s. proc_rw_handle = %d, rate = %d\n", XI64ToChar(&xoffset1), tmp_proc_handle, rate);

	/* 7.4
	read from the same position as the write_handle but with the rw handle 
	*/
	status = XTVFS_Seek(rw_handle, &xoffset3, XFS_SEEK_MODE_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);	
	tmp = XTVFS_Read(rw_handle, aligned_buffer, 512);
	CU_ASSERT(tmp == 512);
	read_from_proc(&tmp_proc_handle, &rate);	
	/* Currently the Heuristic function has a bug which select for reading the Read handle if exist, with rate=2, although the RW handle request range is fitting */
	CU_ASSERT(2 == rate);
	CU_ASSERT(tmp_proc_handle == proc_read_handle);
	printf("Read with rw_handle from offset %s. proc_rw_handle = %d, rate = %d\n", XI64ToChar(&xoffset3), tmp_proc_handle, rate);

	/* clean up */
	status = XTVFS_Close(write_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	status = XTVFS_Close(read_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status);

	status = XTVFS_Close(rw_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XTVFS_Delete(file_name); 
	CU_ASSERT(XTVFS_SUCCEED == status);

	return 1 ; 
}


void read_from_proc(int *phandle, int *prate)
{
	int			tmp;
	FILE  		*pFile;
	int 		handle=0, rate=0;

	/* If the following open failes, check if xtvfs.ko is compiled on non debug. 
	In this case, we do not write to XTVFS_INODE_FIND_FILE_PROC_NAME_FULL_PATH  */
	pFile = fopen(XTVFS_INODE_FIND_FILE_PROC_NAME_FULL_PATH, "r");
	CU_ASSERT_FATAL(NULL != pFile);

	tmp = fscanf(pFile, "%d %d\n", &handle, &rate);
	CU_ASSERT(2 == tmp);
	
	*phandle = handle;
	*prate = rate;

	tmp = fclose(pFile);
	CU_ASSERT(0 == tmp);
}

void clean_cache(void)
{
	int res;

	/* First, sync the linux cache to the disk (to avoid from write operation
	that didn't finished yet to stay in the cache even though we clean it */
	res = system("sync");
	if (res == -1) {
		printf("errno=%d, %s \n", errno, strerror(errno));
	}
	CU_ASSERT(res != -1);

	/* Now clean linux cache*/
	system("echo 1 > /proc/sys/vm/drop_caches");

}

