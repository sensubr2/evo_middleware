/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: A test for the creation of a huge file

  ===========================================================================
  VSS file:    $Workfile: HugeFileTest.c$    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 9/11/2008 17:42 $    
  
  \*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>
#include <string.h>
#include <stdlib.h>
#ifdef _MSC_VER
#include <windows.h>
#endif
/* project include files */

#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("HugeFileTest.c", XFS)

#define STREAM_CLUSTER_IN_BYTES 3080192
#define LOOP_MAX 240
#define CLUSTERS_ALLOCATE 1000

/*****************************************************************************\
  \Variables
\*****************************************************************************/
	
static char s_buf[STREAM_CLUSTER_IN_BYTES] ;
static char ver_buf[STREAM_CLUSTER_IN_BYTES] ;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void createHugeFile(unsigned int numberOfAllocations, char * filename, unsigned int clustersAllocated, char * profileName);
void writeAndVerifyInFile(char * name, xtvfsMode mode) ;
static XTVFSSTATUS create30MBFile(unsigned int num);
static XTVFSSTATUS delete30MBFile (unsigned int num) ;
static void VerifyInFile(char * name, xtvfsMode mode) ;
static void WriteInFile(char * name, xtvfsMode mode) ;
static void createFragmentation(char * name , xtvfsMode mode,unsigned long number_of_frags, unsigned long spacing, unsigned long p_size ) ;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
/**
 @brief  Tests the presence of a file larger than 450GB. for PC Only. why?
 @return  Always 1
 @ingroup Huge_File_Tests
*/
int HugeFileTest(void)
{
	XTVFSSTATUS stat ; 
	int i ; 

	/* Step 0: Create a file of size 240 * 3GB */
	createHugeFile( (unsigned int) (LOOP_MAX) , "RECW.STR" , CLUSTERS_ALLOCATE, "chf.prf"); 

	/* Step 1: Create 50 files of size 30MB, and delete the last 25 of them. */
	for (i = 0 ; i < 50 ; ++i) {
		create30MBFile(i) ;
	}
	for (i = 25 ; i < 50 ; ++i) {
		delete30MBFile(i*2); 
	} 
	/* Step 2: Create a file of size 120 * 3GB	*/
	createHugeFile( (unsigned int) (LOOP_MAX/2) , "RECE.STR" , CLUSTERS_ALLOCATE, "chf.prf"); 

	/* Step 3: Create 100 files of size 30MB. */
	for (i = 1000 ; i < 1100 ; ++i) {
		create30MBFile(i) ;
	}
	/* Step 4: Write 100 times, a cluster size of data in a data file,  and verify the write. */
	for (i = 0 ; i < 100 ; ++i) {
		writeAndVerifyInFile("AAA.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE) ; 
	}
	/* Step 5: Write a 1000 times, a cluster size of data in a stream file,  and verify the write. */
	for (i = 0 ; i < 1000 ; ++i) {
		writeAndVerifyInFile("AAA.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	} 

	/* Step 6: A few write and verify (cluster size of data) */
	writeAndVerifyInFile("AAA.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE) ; 
	writeAndVerifyInFile("AAA.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("AAA.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("BBB.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("CCC.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("CCC.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("RECE.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("RECE.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 

	/* Step 7: Description:Delete a file, and than try to write and verify */
	stat = XTVFS_Delete("AAA.TXT"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	writeAndVerifyInFile("AAA.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE) ; 

	/* Step 8: Delete a few files */
	stat = XTVFS_Delete("AAA.STR"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Delete("BBB.STR"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Delete("CCC.STR"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	/* Step 9: A few write and verify (cluster size of data) */
	writeAndVerifyInFile("BBB.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("BBB.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("BBB.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("BBB.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	writeAndVerifyInFile("BBB.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	return 1 ; 
}
/**
 @brief   Tests the creation and write and verify of files with random dense fragmentation 
 		  of the disk. For PC Only. 
 @return  Always 1
 @ingroup Huge_File_Tests
*/
int FragTest(void) 
{
	XTVFS_Format("A:"); 
	createFragmentation("FRAG.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 450, 100, 5); 

	WriteInFile("DIF.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	WriteInFile("FID.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE) ; 

	createHugeFile( (unsigned int) (LOOP_MAX) , "RECW.STR" , CLUSTERS_ALLOCATE, "chf.prf"); 

	VerifyInFile("DIF.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	VerifyInFile("FID.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE) ; 

	return 1; 
}
/**
 @brief   Tests the creation and "write and verify" of files with random sparse fragmentation of
          the disk. Currently not defined or used anywhere. 
 @return  Always 1
 @ingroup Huge_File_Tests
*/
int frag_test_sparse(void) 
{
	XTVFS_Format("A:"); 

	createFragmentation("FRAG.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 45, 1000 , 50); 

	WriteInFile("DIF.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	WriteInFile("FID.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE) ; 

	createHugeFile( (unsigned int) (LOOP_MAX) , "RECW.STR" , CLUSTERS_ALLOCATE, "chf.prf"); 

	VerifyInFile("DIF.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS) ; 
	VerifyInFile("FID.TXT", XFS_MODE_RDWR | XFS_MODE_CREATE) ; 

	return 1; 
}

static XTVFSSTATUS create30MBFile(unsigned int num)
{
	char filename[20] ;
	XTVFSSTATUS stat ; 
	xtvfsFile handle ; 
	XI64 size ; 
	LBA lba ; 
	long high ; 
	unsigned long low ; 
	unsigned int i ; 

	sprintf(filename,"E%u.str",num) ; 
   	stat = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	high = 0 ; 
	low = STREAM_CLUSTER_IN_BYTES ; 
	XI64SetLong(&size, high, low) ; 
	for (i=0; i < 10; ++i) {
		stat = XTVFS_GetFreeContiguousBlocks(handle, &size ,&lba, (XTVFSDMACB) -1) ; 
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	}

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	return stat ;
	
}

static XTVFSSTATUS delete30MBFile (unsigned int num) 
{
	char filename[20] ;

	sprintf(filename,"E%u.str",num) ; 
	return XTVFS_Delete(filename); 
}

static void createHugeFile(unsigned int numberOfClusters, char * filename, unsigned int clustersAllocated, char * profileName)
{

	XTVFSSTATUS stat ; 
	xtvfsFile handle ; 
	XTVFSFileStatus info ; 
	LBA lba ; 
	long high;
	unsigned long low ; 
	XI64 size ; 
	XI64 total_file_size  ; 
	XI64 multiplier ; 
	unsigned int idx ; 
	unsigned long start ; 
	unsigned long end ; 
	unsigned long total = 0 ; 


	stat = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	high = 0 ; 
	low = STREAM_CLUSTER_IN_BYTES*clustersAllocated ; 
	XI64SetLong(&size, high, low) ; 

	for (idx = 0 ; idx < numberOfClusters  ; ++idx) {
		stat = XTVFS_GetFreeContiguousBlocks(handle, &size ,&lba, (XTVFSDMACB) -1) ; 
		CU_ASSERT(XTVFS_SUCCEED == stat) ;
		if (XTVFS_SUCCEED != stat) {
			lba = 0 ;
		}
		total = total + (end-start);  
	}

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	high = 0 ; 
	low =  idx; 
	XI64SetLong(&multiplier, high,low) ; 
	XI64Mul(&total_file_size,&size,&multiplier) ;

	stat = XTVFS_stat(filename,&info) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;
	CU_ASSERT(XI64Equal(&info.st_size, &total_file_size)==TRUE)  ;
}

void writeAndVerifyInFile(char * name, xtvfsMode mode) 
{
	long		high;

	xtvfsFile handle ; 
	XI64 cur_offset ; 
	int bytesWritten ;
	XTVFSSTATUS stat ; 
	int bytesRead ; 
	int i ; 
	XI64 target_offset; 
	int read_ok = TRUE  ; 

	for (i = 0; i < STREAM_CLUSTER_IN_BYTES; ++i) {
		s_buf[i] = (name[ i % strlen(name)] + i) % 255 ; 
	}


	stat = XTVFS_Open(name, mode, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	XI64SetLong(&target_offset, 0, 0) ;
	stat = XTVFS_Seek(handle, &target_offset , XFS_SEEK_MODE_END, &cur_offset ); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_WriteEx(handle, s_buf, STREAM_CLUSTER_IN_BYTES, &bytesWritten ) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Seek(handle, &cur_offset , XFS_SEEK_MODE_SET, &cur_offset ); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_ReadEx(handle, ver_buf,STREAM_CLUSTER_IN_BYTES, &bytesRead ) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

   	for (i = 0; i < STREAM_CLUSTER_IN_BYTES; ++i) {
		if (s_buf[i] != ver_buf[i])  {
			read_ok = FALSE ; 
		}
	}
	CU_ASSERT(TRUE == read_ok) ; 

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
}

static void WriteInFile(char * name, xtvfsMode mode) 
{
	long		high;
	
	xtvfsFile handle ; 
	int bytesWritten ;
	XTVFSSTATUS stat ; 
	int i ; 
	int read_ok = TRUE  ; 

	for (i = 0; i < STREAM_CLUSTER_IN_BYTES; ++i) {
		s_buf[i] = (name[ i % strlen(name)] + i) % 255 ; 
	}

	stat = XTVFS_Open(name, mode, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_WriteEx(handle, s_buf, STREAM_CLUSTER_IN_BYTES, &bytesWritten ) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
}

static void VerifyInFile(char * name, xtvfsMode mode) 
{
	long		high;

	xtvfsFile handle ; 
	XTVFSSTATUS stat ; 
	int bytesRead ; 
	int i ; 
	int read_ok = TRUE  ;
	XI64 target ; 
	XI64 end_offset ; 

	for (i = 0; i < STREAM_CLUSTER_IN_BYTES; ++i) {
		s_buf[i] = (name[ i % strlen(name)] + i) % 255 ; 
	}

	stat = XTVFS_Open(name, mode, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	XI64SetLong(&target,0,0) ; 
	XTVFS_Seek(handle,&target,XFS_SEEK_MODE_SET, &end_offset ) ;
	stat = XTVFS_ReadEx(handle, ver_buf,STREAM_CLUSTER_IN_BYTES, &bytesRead ) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

   	for (i = 0; i < STREAM_CLUSTER_IN_BYTES; ++i) {
		if (s_buf[i] != ver_buf[i])  {
			read_ok = FALSE ; 
		}
	}
	CU_ASSERT(TRUE == read_ok) ; 

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
}


static void createFragmentation(char * name , xtvfsMode mode,unsigned long number_of_frags, unsigned long spacing, unsigned long a_size ) 
{
	xtvfsFile handle ; 
	LBA lba ; 
	long high;
	unsigned long low ; 
	XI64 size ;
	long cluster_number ; 
	unsigned long i ; 
	XTVFSSTATUS stat ; 
	unsigned long num_of_allocated_blocks;

	srand(100) ; 
	high = 0 ; 

	low = STREAM_CLUSTER_IN_BYTES*a_size  ; 
	XI64SetLong(&size, high, low) ; 
	stat = XTVFS_Open(name, mode, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	cluster_number = spacing+1 ;
	for ( i = 0 ; i < number_of_frags ; i++)  {

		if (spacing != 0 ) {
			while (cluster_number > spacing ) {
				cluster_number = rand() ;
			}
		}

		stat = XTVFS_GetSpecificFreeContiguousBlocks(handle, (spacing >0)?( 1000 +  i*spacing + cluster_number):(i*a_size) ,a_size ,&lba, &num_of_allocated_blocks ) ;
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	}

	stat = XTVFS_Close(handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	XTVFS_FinalizeDiskFragmentation("A:"); 
}

