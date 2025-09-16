/*****************************************************************************
  Copyright (C) 2003  : NDS Ltd

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: A test for file modification timestamp

  ===========================================================================
  VSS file:    $Workfile: FileModificationTimeTest.c $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 28/10/2008 17:42 $    
  
  \*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

/* project include files */

#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixModFileTimeStampTest.c", XFS)

#define DATA_BUFFER_SIZE 10 
#define STREAM_BUFFER_SIZE 1024*16  

/*===========================================================================*/
/**	@brief 	Test the modification timestamps in data file.  Uses stat() and fstat()
			functions.  For Fusion environment only.  Same test name appears in
			another file, FileModificationTimeTest.c, with a more comprehensive
			test used on the PC.
	@return  Always 1
	@ingroup General_Tests
*/
int FileModificationTimeTest(void)
{
	XTVFSSTATUS		status;
	int ret ; 
	xtvfsFile		handle;
	int writtenBytes ; 
	struct stat file_stat ; 
	time_t cur_stat_time = 0 ; 
	time_t prev_stat_time = 0 ; 
	time_t temp_stat_time = 0; 

	char filename[15] = "TEMP.TMP" ; 
	char full_filename[30] = "/NDS/TEMP.TMP" ; 
	char buf[DATA_BUFFER_SIZE] = { 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, };
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE ; 

	/*Create a file of size 10 bytes */
	status = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == status) ; 

	/* Check that the created file has the correct stat*/
	ret = fstat(handle,&file_stat) ; 
	CU_ASSERT(0 == ret) ; 
 
	prev_stat_time = file_stat.st_mtime ;
	XDBG_Printf("time after creation %d\n",prev_stat_time ) ; 
	sleep (2) ; 
	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ; 
	ret = fstat(handle,&file_stat) ; 
	CU_ASSERT(0 == ret) ;
	XDBG_Printf("time after first write %d\n",file_stat.st_mtime) ; 
	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ;

	ret = stat(full_filename,&file_stat) ; 
	CU_ASSERT(0 == ret) ; 
	cur_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the old time is : %d\n",prev_stat_time) ;
	XDBG_Printf("the time is : %d\n",cur_stat_time) ; 

	ret = fstat(handle,&file_stat) ; 
	CU_ASSERT(0 == ret) ; 

	temp_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the last modification time is (stat): %d\n",cur_stat_time) ; 

	sleep (2) ; 

	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ;

	ret = stat(full_filename,&file_stat) ; 
	CU_ASSERT(0 == ret) ; 
	cur_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the time is after second write : %d\n",cur_stat_time) ; 

	sleep(2) ; 

	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ;

	ret = stat(full_filename,&file_stat) ; 
	CU_ASSERT(0 == ret) ; 
	cur_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the time is after third write : %d\n",cur_stat_time) ; 

	sleep(2) ; 
	ret = ftruncate(handle,10) ; 
	CU_ASSERT(0 == ret) ; 
	
	ret = fstat(handle, &file_stat) ; 
	CU_ASSERT(0 == ret) ; 
	cur_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the time is after truncate to size 10 (fstat): %d\n",cur_stat_time) ; 

	ret = stat(full_filename,&file_stat) ; 
	CU_ASSERT(0 == ret) ; 
	cur_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the time is after truncate to size 10 (stat): %d\n",cur_stat_time) ; 

	sleep(6) ;
	ret = ftruncate(handle,10) ; 
	CU_ASSERT(0 == ret) ; 
	
	ret = fstat(handle, &file_stat) ; 
	CU_ASSERT(0 == ret) ; 
	cur_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the time is after truncate to size 10 : %d\n",cur_stat_time) ; 
	ret = stat(full_filename,&file_stat) ; 
	CU_ASSERT(0 == ret) ; 
	cur_stat_time = file_stat.st_mtime; 
	XDBG_Printf("the time is after truncate to size 10 (stat): %d\n",cur_stat_time) ; 
	status = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == status) ; 
	return 1;
}

