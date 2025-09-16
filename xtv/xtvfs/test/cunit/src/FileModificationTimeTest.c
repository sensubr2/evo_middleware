/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: A test for file modification timestampes

  ===========================================================================
  VSS file:    $Workfile: FileModificationTimeTest.c $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 28/10/2008 17:42 $    
  
  \*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>
/* project include files */

#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("FileModificationTimeTest.c", XFS)

#define DATA_BUFFER_SIZE 10 
#define STREAM_BUFFER_SIZE 1024*16  

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
char *DATESTR2Char(DATESTR *date);
int DATESTR_Equal(DATESTR * date_one, DATESTR * date_two)  ;

static void	check_data_open(void) ;
static void check_data_write(void) ;
static void check_data_truncate(void) ;
static void check_data_set_size(void) ;
static void	check_data_do_not_change(void) ;

static void	check_stream_open(void) ;
static void check_stream_write(void) ;
static void check_stream_truncate(void) ;
static void check_stream_set_size(void) ;

void basic_stream_file_check() ; 

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/**
 @brief  Tests that the XTVFS API functions alter the modification timestamp 
         of XTVFS files in the correct manner as described by the API. 
 @return  Always 1
 @ingroup General_Tests
*/
/*===========================================================================*/
int FileModificationTimeTest(void)

/*!<
  \Description: Test the modification timestamps in data file and stream files.
  \Parameters: None.
  \Returns: 1 always
\*---------------------------------------------------------------------------*/
{
	/*
	\testcase - Precondition 
	Description: change the system time modification state to user
	*/
	sys_date_set_mode(SYS_DATE_USER_DEFINED) ; 

	/*
	\testcase - Step 0 
	Description: Checks the XTVFS API function XTVFS_Open to modifies correctly 
	the timestamp of data files. Also creates a file "temp.tmp" with timestamp 
	1/1/1985 10:10:10. Exit time is 1/1/1986 10:10:10.
	*/
	check_data_open() ;

	/*
	\testcase - Step 1 
	Description: Checks the XTVFS API function XTVFS_Write modifies correctly 
	the timestamp of data files. Exit time is 1/3/1987 10:10:10.
	*/
	check_data_write() ;

	/*
	\testcase - Step 2 
	Description: Checks the XTVFS API functions XTVFS_Truncate, XTVFS_CutFromHead,
	XTVFS_FileDivide modify correctly the timestamp of data files .Exit time is
	1/1/1989 10:10:10 . 
	*/
	check_data_truncate() ;

	/*
	\testcase - Step 3 
	Description: Checks the XTVFS API function XTVFS_SetSize modifies correctly 
	the timestamp of data files. Exit time is 10/1/1989 10:10:10
	*/
	check_data_set_size() ;

	/*
	\testcase - Step 4
	Description: Checks the XTVFS API functions that should not change the timestamp, modifies correctly 
	the timestamp of data files
	*/
	check_data_do_not_change() ;

	sys_date_set_mode(SYS_DATE_USER_DEFINED) ; 
	sys_date_set_user_defined_time(1985,1,1,10,10,10) ; 		
	
	/*
	\testcase - Step 5 
	Description: Checks that XTVFS_Open function modify correctly 
	the timestamp of stream files
	*/
	check_stream_open(); 

	/*
	\testcase - Step 6 
	Description: Checks the XTVFS API function XTVFS_Write modifies correctly 
	the timestamp of stream files. 
	*/
	check_stream_write() ;

	/*
	\testcase - Step 7 
	Description: Checks the XTVFS API functions XTVFS_Truncate, XTVFS_CutFromHead,
	XTVFS_FileDivide modify correctly the timestamp of stream files.
	*/
	check_stream_truncate() ;

	/*
	\testcase - Step 8 
	Description: Checks the XTVFS API function XTVFS_SetSize, XTVFS_SetMaxOffset modifies correctly 
	the timestamp of stream files. 
	*/
	check_stream_set_size() ;
	

	sys_date_set_mode(SYS_DATE_SYSTEM) ;
	return 1;
}
static void check_data_open(void) 
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	int writtenBytes ; 
	DATESTR current_time ; 

	/* Setup */
	char filename[15] = "temp.tmp" ; 
	char buf[DATA_BUFFER_SIZE] = { 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, };
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE ; 

	sys_date_set_user_defined_time(1985,1,1,10,10,10) ; 		
	pc_getsysdate(&current_time) ; 

	/*Create a file of size 10 bytes */
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 

	/* Check that the created file has the correct stat*/
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 

	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ; 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));
	/* End of Setup */

	/* check open with truncate flag*/
	sys_date_set_user_defined_time(1985,5,5,10,10,10) ;
	pc_getsysdate(&current_time) ;
	mode = XFS_MODE_RDWR | XFS_MODE_TRUNCATE ; 
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));

	mode =  XFS_MODE_RDWR | XFS_MODE_CREATE ; 

	sys_date_set_user_defined_time(1986,1,1,10,10,10) ; 		
	pc_getsysdate(&current_time) ; 
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));
	
}


static void check_data_write(void) 
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	int writtenBytes ; 
	DATESTR current_time ; 

	/* Setup */
	char filename[15] = "temp.tmp" ; 
	char buf[DATA_BUFFER_SIZE] = { 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, };
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE ; 

	pc_getsysdate(&current_time) ; 

	/* Check that the write that makes the file grow changes the time */
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ; 
	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ; 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));

	/*check that write that does not make the file grow changes the date*/
	sys_date_set_user_defined_time(1987,1,2,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	writtenBytes = XTVFS_Write(handle, buf, DATA_BUFFER_SIZE, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE == writtenBytes) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	sys_date_set_user_defined_time(1987,1,3,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));
}

static void check_data_truncate(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	XI64 size; 
	int writtenBytes ; 
	DATESTR current_time ; 

	/* Setup */
	char filename[15] = "temp.tmp" ; 
	char buf[DATA_BUFFER_SIZE] = { 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, };
	char buf2[DATA_BUFFER_SIZE*14*512] ; 
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE ; 

	/* Check that truncate changes the time */
	sys_date_set_user_defined_time(1987,1,1,10,10,10) ;
	pc_getsysdate(&current_time) ;
	XI64SetLong(&size, 0,15) ; 
	stat = XTVFS_Truncate(filename,&size); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));

	/* Check that truncate changes the time even if it does not truncate*/
	sys_date_set_user_defined_time(1988,1,1,10,10,10) ;
	pc_getsysdate(&current_time) ;
	XI64SetLong(&size, 0,15) ; 
	stat = XTVFS_Truncate(filename,&size); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));
	printf(" ========##########===== The current time is : %s\n", DATESTR2Char(&current_time));

	/*Create a file of size 140*512 bytes */
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	writtenBytes = XTVFS_Write(handle, buf2, DATA_BUFFER_SIZE*14*512, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE*14*512 == writtenBytes) ; 
	
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 

	/* Check that cut from head changes date*/
	sys_date_set_user_defined_time(1988,1,5,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_CutFromHead(handle,64);
	CU_ASSERT(XTVFS_SUCCEED == stat) ;
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;


	/*Create a file of size 140*512*2 bytes */
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	writtenBytes = XTVFS_Write(handle, buf2, DATA_BUFFER_SIZE*14*512, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE*14*512 == writtenBytes) ; 
	writtenBytes = XTVFS_Write(handle, buf2, DATA_BUFFER_SIZE*14*512, -1) ; 
	CU_ASSERT( DATA_BUFFER_SIZE*14*512 == writtenBytes) ; 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 

	/* Check File Divide */
	sys_date_set_user_defined_time(1989,1,1,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_FileDivide(handle, 64,"file2.tmp") ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_stat("file2.tmp", &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;
}



static void check_data_set_size(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	XI64 size; 
	DATESTR current_time ; 

	/* Setup */
	char filename[15] = "temp.tmp" ; 
	char buf[DATA_BUFFER_SIZE] = { 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, };
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE ; 

	/* Check that set size changes the modification time of the file */
	sys_date_set_user_defined_time(1989,1,7,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	XI64SetLong(&size, 0, 100) ; 
	XTVFS_SetSize(handle, &size) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;

	/* Check that set size changes the modification time of the file upon growth of a file  */
	sys_date_set_user_defined_time(1989,1,8,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	XI64SetLong(&size, 0, 1000) ; 
	XTVFS_SetSize(handle, &size) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	sys_date_set_user_defined_time(1989,1,9,10,10,10) ;
	pc_getsysdate(&current_time) ;
	XI64SetLong(&size, 0, 10) ; 
	XTVFS_SetSize(handle, &size) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;

	/* Check that set size changes the modification time of the file, filesize unchanged  */
	sys_date_set_user_defined_time(1989,1,10,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	XTVFS_SetSize(handle, &info.st_size) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;
}
/*===========================================================================*/
static void check_data_do_not_change(void) 
/*!<
  \Description: Test the modification timestamps in data file.
  \Parameters: None.
  \Returns: 1 always
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	int writtenBytes ; 
	int readBytes ; 
	DATESTR current_time ; 

	/* Setup */
	char filename[15] = "temp.tmp" ; 
	char buf[DATA_BUFFER_SIZE] = { 0, 0, 0, 0, 0,
		0, 0, 0, 0, 0, };
	char buf2[DATA_BUFFER_SIZE*14*512] ; 
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE ; 

	/* Check for selected function that they do NOT change the file timestamp*/
	sys_date_set_user_defined_time(1990,1,1,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	readBytes = XTVFS_Read(handle,buf,10) ; 
	CU_ASSERT(10 == readBytes); 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	stat = XTVFS_ReadEx(handle,buf,10,&readBytes) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	stat = XTVFS_Rename(filename,"ttt.tmp") ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat("ttt.tmp", &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	stat = XTVFS_Rename("ttt.tmp",filename) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;

	/* Check that the timestamps update correctly even in read (and read only) mode. */
	/* Check the time does not change when write is failing */
	mode = XFS_MODE_RD_ONLY | XFS_MODE_CREATE ; 
	sys_date_set_user_defined_time(1991,1,1,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	writtenBytes = XTVFS_Write(handle, buf2, DATA_BUFFER_SIZE*14*512, -1) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;




}

/*===========================================================================*/

static void check_stream_open(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	XI64 size; 
	int writtenBytes ; 
	int i ; 
	DATESTR current_time ; 
	int number_of_buffer_writes = 564 ; 
	char filename[15] = "temp.str" ;

	/* Setup */

	char buf[STREAM_BUFFER_SIZE];
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS ; 

	for (i =0 ; i < STREAM_BUFFER_SIZE ; ++i) {
		buf[i] = 48 ; 
	}

	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	/* create a file of size two clusters */
	for (i = 0 ; i < number_of_buffer_writes; ++i) {
		writtenBytes = XTVFS_Write(handle, buf, STREAM_BUFFER_SIZE, -1) ; 
		CU_ASSERT( STREAM_BUFFER_SIZE == writtenBytes) ; 
	}
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));
	sys_date_set_user_defined_time(1986,1,1,10,10,10) ; 		
	pc_getsysdate(&current_time) ; 
	/* End of Setup */

	/* Check time does not change upon open and close */
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));

}


static void check_stream_write(void) 
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	XI64 size; 
	int writtenBytes ; 
	int i ; 
	DATESTR current_time ; 
	int number_of_buffer_writes = 564 ; 
	char filename[15] = "temp.str" ;

	/* Setup */

	char buf[STREAM_BUFFER_SIZE];
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS ; 

	for (i =0 ; i < STREAM_BUFFER_SIZE ; ++i) {
		buf[i] = 48 ; 
	}

	/* Check that the write that makes the file grow changes the time */
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	XI64SetLong(&size,0U,0U) ; 
	stat = XTVFS_Seek(handle,&size,XFS_SEEK_MODE_END,NULL); 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	writtenBytes = XTVFS_Write(handle, buf, STREAM_BUFFER_SIZE, -1) ; 
	CU_ASSERT( STREAM_BUFFER_SIZE == writtenBytes) ; 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));

	/*check that write that does not make the file grow changes the date*/
	sys_date_set_user_defined_time(1987,1,2,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	writtenBytes = XTVFS_Write(handle, buf, STREAM_BUFFER_SIZE, -1) ; 
	CU_ASSERT( STREAM_BUFFER_SIZE == writtenBytes) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	sys_date_set_user_defined_time(1987,1,3,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == FALSE); 
	printf(" ========##########===== The last modification time of the file is : %s\n", DATESTR2Char(&info.st_x_mtime));

}

static void check_stream_truncate(void) 
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	XI64 size; 
	int writtenBytes ; 
	int i ; 
	DATESTR current_time ; 
	int number_of_buffer_writes = 564 ; 
	char filename[15] = "temp.str" ;

	/* Setup */

	char buf[STREAM_BUFFER_SIZE];
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS ; 

	for (i =0 ; i < STREAM_BUFFER_SIZE ; ++i) {
		buf[i] = 48 ; 
	}

	/* Check that truncate changes the time */
	sys_date_set_user_defined_time(1987,1,5,10,10,10) ;
	pc_getsysdate(&current_time) ;
	XI64SetLong(&size, 0,1540096*4) ; 
	stat = XTVFS_Truncate(filename,&size); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 

	/* Check that cut from head changes date*/
	sys_date_set_user_defined_time(1988,1,2,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, XFS_MODE_LOOPING | mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_CutFromHead(handle,3008);
	CU_ASSERT(XTVFS_SUCCEED == stat) ;
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 

	/* Check that file divide changes date */
	sys_date_set_user_defined_time(1988,1,3,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open(filename, XFS_MODE_LOOPING | mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_FileDivide(handle,3008,"temp2.str");
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat(filename, &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_stat("temp2.str", &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 

}
static void check_stream_set_size(void) 
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	XI64 size; 
	int writtenBytes ; 
	int i ; 
	DATESTR current_time ; 
	int number_of_buffer_writes = 564 ; 
	char filename[15] = "temp.str" ;

	/* Setup */

	char buf[STREAM_BUFFER_SIZE];
	xtvfsMode mode = XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS ; 

	for (i =0 ; i < STREAM_BUFFER_SIZE ; ++i) {
		buf[i] = 48 ; 
	}

	
	stat = XTVFS_Open("setsize.str", XFS_MODE_LOOPING | mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	/* create a file of size two clusters */
	for (i = 0 ; i < number_of_buffer_writes; ++i) {
		writtenBytes = XTVFS_Write(handle, buf, STREAM_BUFFER_SIZE, -1) ; 
		CU_ASSERT( STREAM_BUFFER_SIZE == writtenBytes) ; 
	}
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 

	/* Check that set size changes the modification time of the file */
	sys_date_set_user_defined_time(1989,1,7,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open("setsize.str", mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	XI64SetLong(&size, 0, 1540096) ; 
	XTVFS_SetSize(handle, &size) ; 
	stat = XTVFS_stat("setsize.str", &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;

	/* Check that setMaxOffset updates the modification time correctly*/
	sys_date_set_user_defined_time(1990,1,1,10,10,10) ;
	pc_getsysdate(&current_time) ;
	stat = XTVFS_Open("setsize.str", mode, 0, &handle);	
	CU_ASSERT( XTVFS_SUCCEED == stat) ; 
	XI64SetLong(&size, 0, 19) ; 
	XTVFS_SetMaxOffset(handle, &size) ; 
	stat = XTVFS_stat("setsize.str", &info) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	CU_ASSERT(DATESTR_Equal(&info.st_x_mtime,&current_time ) == TRUE); 
	stat = XTVFS_Close(handle) ; 
	CU_ASSERT( XTVFS_SUCCEED == stat) ;
}





int DATESTR_Equal(DATESTR * date_one, DATESTR * date_two)  
{
	if ( (date_one->date == date_two->date) && (date_one->time == date_two->time) )
	{
		return TRUE ; 
	}
	return FALSE ; 
}

char *DATESTR2Char(DATESTR *date) 
{
	static char output_string[50] ;
	int year ;
	int month ;
	int day ; 
	int hour; 
	int minute ; 
	int second ; 
		

	year = (((unsigned short) date->date) >> 9U) + 1980 ; 
	month = (((unsigned short) date->date) & 480U) >> 5;
	day = ((unsigned short) date->date) & 31U ; 
	hour = ((unsigned short) date->time) >> 11 ; 
	minute = (((unsigned short) date->time) & 2016U) >> 5;
	second = (((unsigned short) date->time) &31U) ; 

	sprintf (output_string,"%d/%d/%d, %d:%d:%d",day,month,year,hour,minute,second); 
	return output_string ; 

}

