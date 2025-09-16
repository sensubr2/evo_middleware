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

/*!
 feature Xtvfs_tests
 testtopic General
*/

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
#include "test_auxiliaries.h"
#ifdef MOR_TEST
#include "multi_threads_auxiliaries.h"
#endif /* MOR_TEST */
#include "xtvfstest.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef void (*EXPANSION_DISK_TEST_FUNCTION)(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char		*sInternalDriveLetter = "A:";
static char		*sExternalDriveLetter = "B:";
static char 	sbuf1[2048];
static char 	sbuf2[2048];
static char 	sbuf3[2048];

static void 	*EndSemaphore = 0;										

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int expansionDiskTemplateTest(EXPANSION_DISK_TEST_FUNCTION functions[], int numOfFunctions);
void simpleCopyAndPlay(void);
void failCopyAndPlayFromOrig(void);
void createStreamFileEx(char* filename, int sizeInCluster, char* aligned_buf);
void createStreamFile(char* filename, int sizeInCluster);
void copyFile(char *orig_filename, char* dst_filename);
void compareFilesContent(char* fileName1, char* fileName2, int sectorOfset);
void deleteFileAndReadFromOtherFile(char* fileName2delete, char* fileName2read, int sectorOfset);
void rebindAndReadExternalFile(char* fileName, int sectorOfset);
void unbindInternalAndReadExternalFile(char* fileName, int sectorOfset);
void readFromFileInOffset(char* fileName2read, int sectorOfset, char *aligned_buf);
void copyChopedAndSavedFile(void);
void chopedAndSaveFile(char *filename, char *newFileName, XULONG minOffset2Cut, XULONG maxOffset2Cut);
void writeInFile(char* fileName, XULONG offset2Write, char char2Write);
void writeInFileEx(char* fileName, XULONG offset2Write, char char2Write, char* aligned_buf);
void write1k(XULONG offset2Write, char* aligned_buf, xtvfsFile handle);
void write1kEx(XULONG offset2Write, xtvfsFile handle);
static void powerStateOn2DiskTest(void);
static void SetAndCheckPowerState(XTV_POWER_STATE powerState[]);
void DefaultPpartnoTest(void);
void createFileAndCheckDelete(char* relativefileName2Create, char* fullFileName2Delete, char* fullFileName2Try2Delete);
void flushDiskTest(void);
void parallelDeletionTest(void);
void cemeteryOnExternalDiskTest(void);
static void ghostCleanupTest(void);
void createDirsAndFiles(char *driveLetter, char* str_template, int numOfDirs);
void deleteDirs(char *driveLetter, int numOfDirs);
void deleteFiles(char *driveLetter, int numOfFiles);
void deleteDirsOrFiles(char *driveLetter, int numOfDirs, int delete_dirs);
#ifdef MOR_TEST
static void multiThreadsTests(void);
static void multiThreadsTest(X_NDS_OS_MAIN_FUNCTION  *task_main_function);
static void simpleCopyAndPlayInParallel(void);
static void copyChopedAndSavedFileInParallel(void);
static void recordAndPlay(void);
#endif
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
 
/*
\testscenario expansionDiskTemplateTest
Description:  Template for test behaviour of expasion disk feature.
			In this feature, records can be copy to external disk and be played from there. 
			The records are deleted from internal disk after the copy.
			The template is used by several tests funstions that should bind & format
			the external disk before in teh start and unmount + unbind the external
			disk in the end.
@param[in] functions Array of pointers to the test functions to run
@param[in] size of array
Note: Always 1
*/
int expansionDiskTemplateTest(EXPANSION_DISK_TEST_FUNCTION functions[], int numOfFunctions)
{
	XTVFSSTATUS status ; 
	char *		DeviceName2;
	int i=0;
	
	TSTAUX_init_buffers();

	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();


	/* Bind & format the external disk */
	status = XTVFS_Bind(DeviceName2,DeviceName2,sExternalDriveLetter,-1); 
	CU_ASSERT(XTVFS_SUCCEED == status) ; 
	status = XTVFS_Format(sExternalDriveLetter); 
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	for (i=0; i<numOfFunctions; i++)
	{
		functions[i]();
	}
	
	while (XTVFS_TASK_AccelerateDeletionTask() == XTVFS_ERROR);
	/* Unmount & Unbind the external disk */
	status = XTVFS_UnMount (sExternalDriveLetter,1);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 
	status = XTVFS_UnBind(sExternalDriveLetter);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	return 1;
}
/**
 @brief   Copy a file to the expansion disk and play it from there.
 		  Check than if the copy fails, you can still play it from the internal disk.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskCopyAndPlayTest(void)
{
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {simpleCopyAndPlay, failCopyAndPlayFromOrig, copyChopedAndSavedFile};

	expansionDiskTemplateTest(tests_functions_array, 3);
	
	return 1;
}

/**
 @brief   Check the default ppartno functionality:
	change default ppartno to external and create a file with relative path.
	Then try to delete the file on the internal disk (with full path) - should fail,
	and try to delete the file on the external disk (full path0 - should succeed.
	Change again the default pparno to internal and repeat the operation.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskDefaultPpartnoTest(void)
{
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {DefaultPpartnoTest};

	expansionDiskTemplateTest(tests_functions_array, 1);

	return 1;
}
/**
 @brief   Check XTVFS_Flush(-1) which is supposed to flush all opened disks.
	Check po_flush_partition which is supposed to flush only a specific partition.
	This test is verified only via the log.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskFlushDisksTest(void)
{
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {flushDiskTest};

	expansionDiskTemplateTest(tests_functions_array, 1);

	return 1;
}
/**
 @brief   checks parallel deletion from internal disk and external disk.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskParallelDeletionTest(void)
{
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {parallelDeletionTest};

	expansionDiskTemplateTest(tests_functions_array, 1);

	return 1;
}
/**
 @brief   Check cemetary works for internal and external disk.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskCemeteryTest(void)
{
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {cemeteryOnExternalDiskTest};

	expansionDiskTemplateTest(tests_functions_array, 1);

	return 1;
}
/**
 @brief   check deletion of files and directories.  
          Maybe a ghost is a file whose directory was deleted?
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskGhostCleanupTest(void)
{
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {ghostCleanupTest};

	expansionDiskTemplateTest(tests_functions_array, 1);

	return 1;
}

#ifdef MOR_TEST
/**
 @brief   Set and check power-state in 2 disk configuration.  Only for MOR.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskPowerStateTest(void)
{
	/* This test is only for MOR since Power state is not fully implemented for PC */
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {powerStateOn2DiskTest};

	expansionDiskTemplateTest(tests_functions_array, 1);

	return 1;
}
/**
 @brief   Do read/write/play in parallel. Only for MOR.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int ExpansionDiskMultiThreadsTest(void)
{
	/* This test is only for MOR since it use threads mechanism that it use functions
	     from multi_threads_auxiliaries.c which use linux threads mechanism*/
	EXPANSION_DISK_TEST_FUNCTION tests_functions_array[] = {multiThreadsTests};
	
	expansionDiskTemplateTest(tests_functions_array, 1);

	return 1;
}
#endif /* MOR_TEST */
/* When running on PC - file disk, if the file disk should be extended and then unbind + bind, 
     the size of the file is set again to the original size upon bind (by SetEndOfFile), 
     So read the file in offset outside the file disk will fail.
     We encountered this problem on the second disk since it's file size defined to 500MB at the configuration file.
     For solving the problem we defined the disk size to a smaller disk (20G) in the configuration file  such as the 
     start of the stream file will be in the 500MB file disk boundaries.*/
void simpleCopyAndPlay(void)
{
	XTVFSSTATUS status; 

	char orig_filename[] = "A:\\stream1.STR";
	char dst_filename[] = "B:\\stream1.STR";
	int size_in_clusters = 4;

	createStreamFile(orig_filename, size_in_clusters);
	copyFile(orig_filename, dst_filename);

	/*Compare the files' content: Compare the last 1k in the files */
	compareFilesContent(orig_filename, dst_filename, size_in_clusters*3008 - 2);

	/* Delete the file from internal and play it from external */
	deleteFileAndReadFromOtherFile(orig_filename, dst_filename, size_in_clusters*3008 - 2);

	/* Unbind & bind external disk and play the file */
	rebindAndReadExternalFile(dst_filename, size_in_clusters*3008 - 2);

	/* Unbind the internal disk and play the file from external*/
	unbindInternalAndReadExternalFile(dst_filename, size_in_clusters*3008 - 2);
	
	/* Clean Up */
	status = XTVFS_Delete(dst_filename);
	CU_ASSERT(XTVFS_SUCCEED == status); 

}

/*
	Simulate copy that failed. Ensure the origin file can be played
*/
void failCopyAndPlayFromOrig(void)
{
	XTVFSSTATUS status; 

	char orig_filename[] = "A:\\stream1.STR";
	char dst_filename[] = "B:\\stream1.STR";
	int size_in_clusters = 4;
	
	createStreamFile(orig_filename, size_in_clusters);
	copyFile(orig_filename, dst_filename);

	/* Delete the copied file from external and play it from internal */
	deleteFileAndReadFromOtherFile(dst_filename, orig_filename, size_in_clusters*3008 - 2);
	
	/* Clean Up */
	status = XTVFS_Delete(orig_filename);
	CU_ASSERT(XTVFS_SUCCEED == status); 
}


void copyChopedAndSavedFile(void)
{
	XTVFSSTATUS status; 

	char 	orig_filename[] = "A:\\stream2.STR";
	char 	choped_and_saved_file_name[] = "A:\\stream3.STR";
	char 	dst_filename[] = "B:\\stream3.STR";
	int 	size_in_clusters = 4;
	XULONG	cut_point_in_sectors = 3008, absolute_divide_point_in_sectors = 2*3008, relative_divide_point_in_sectors = -1;
	
	createStreamFile(orig_filename, size_in_clusters);

	/* Write content */
	writeInFile(orig_filename, cut_point_in_sectors, 'B');
	writeInFile(orig_filename, absolute_divide_point_in_sectors-2, 'C');

	/* choped & Saved */
	relative_divide_point_in_sectors = absolute_divide_point_in_sectors-cut_point_in_sectors;
	chopedAndSaveFile(orig_filename, choped_and_saved_file_name, cut_point_in_sectors, relative_divide_point_in_sectors);
	status = XTVFS_Delete(orig_filename);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	copyFile(choped_and_saved_file_name, dst_filename);
	
	/*Compare the files' content */
	compareFilesContent(choped_and_saved_file_name, dst_filename, cut_point_in_sectors);
	compareFilesContent(choped_and_saved_file_name, dst_filename, absolute_divide_point_in_sectors-2);

	/* Delete the file from internal and play it from external */
	deleteFileAndReadFromOtherFile(choped_and_saved_file_name, dst_filename, cut_point_in_sectors);

	/* Unbind & bind external disk and play the file */
	rebindAndReadExternalFile(dst_filename, cut_point_in_sectors);

	/* Clean Up */
	status = XTVFS_Delete(dst_filename);
	CU_ASSERT(XTVFS_SUCCEED == status); 

}

void chopedAndSaveFile(char *filename, char *newFileName, XULONG minOffset2Cut, XULONG maxOffset2Cut)
{
	XTVFSSTATUS status ; 
	xtvfsFile 	handle;

	status = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_CutFromHead(handle, minOffset2Cut);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	status = XTVFS_FileDivide(handle, maxOffset2Cut, newFileName);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	status = XTVFS_Close(handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
}

void createStreamFile(char* filename, int sizeInCluster)
{
	char		*aligned_buf;

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	createStreamFileEx(filename, sizeInCluster, aligned_buf);
}

void createStreamFileEx(char* filename, int sizeInCluster, char* aligned_buf)
{
	XTVFSSTATUS status ; 
	xtvfsFile 	handle;
	XI64		xoffset, newOffset;
	int			write_size = 1024, written_size = -1;

	memset(aligned_buf,'A', 1024);

	status = XTVFS_Open(filename, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Allocate by seek after EOF + write in the end */
	XI64SetLong(&xoffset, 0,sizeInCluster*3008*512-write_size);
	status = XTVFS_Seek(handle,&xoffset,XFS_SEEK_MODE_SET,&newOffset);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	
	status = XTVFS_WriteEx (handle,(char *) aligned_buf, write_size, &written_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(written_size == write_size);

	status = XTVFS_Close(handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
}

void copyFile(char *orig_filename, char* dst_filename)
{
	XTVFSSTATUS status ; 
	xtvfsFile 	orig_handle, dst_handle;
	XI64		xorig_size, xdst_size, xmin_offset, xnewOffset;
	char		*aligned_buf;
	XULONG		size_in_bytes=-1;
	long		high=-1;
	int			i, size_2_read_and_write = 1024, actual_size;

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	memset(aligned_buf,0,1024);

	/* Open the original file to read*/
	status = XTVFS_Open(orig_filename, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &orig_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Open + create the destination file for write */
	status = XTVFS_Open(dst_filename, XFS_MODE_RDWR | XFS_MODE_CREATE |  XFS_MODE_VFS, 0, &dst_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Check Min Offset & seek if needed */
	status = XTVFS_GetMinOffset(orig_handle,&xmin_offset);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (!XI64Equal0(&xmin_offset)){
		/* The origin file been cut in the head. Jump to the correct location in origin and dest */
		status = XTVFS_Seek(orig_handle,&xmin_offset,XFS_SEEK_MODE_SET,&xnewOffset);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		/* In destination we use special seek mode in orer to seek after EOF without allocation */
		status = XTVFS_Seek(dst_handle,&xmin_offset,XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC,&xnewOffset);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	/* Get file size */
	status = XTVFS_GetSize(orig_handle,&xorig_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	XI64GetLong(&xorig_size, &high, &size_in_bytes);
	CU_ASSERT(0 == high) ; 
	

	/* Read & Write */
	for (i = 0; i<(int)size_in_bytes; i+=size_2_read_and_write) {
		status = XTVFS_ReadEx(orig_handle, aligned_buf, size_2_read_and_write, &actual_size);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		CU_ASSERT(size_2_read_and_write == actual_size); 
	
		status = XTVFS_WriteEx (dst_handle,(char *) aligned_buf, size_2_read_and_write, &actual_size);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		CU_ASSERT(size_2_read_and_write == actual_size); 
	}		

	/* Compare the file size */		
	status = XTVFS_GetSize(dst_handle,&xdst_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(XI64Equal(&xdst_size,&xorig_size)); 

	/* Close the files */
	status = XTVFS_Close(orig_handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_Close(dst_handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
}

/* Compare 1k at sectorOfset, in the 2 given files*/
void compareFilesContent(char* fileName1, char* fileName2, int sectorOfset)
{
	char		*aligned_buf1, *aligned_buf2;

	/* Read 1k from both files */
	aligned_buf1 = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	memset(aligned_buf1,0,1024);
	aligned_buf2 = (char*)(((int)(sbuf2 + 511) / 512) * 512);
	memset(aligned_buf2,0,1024);

	readFromFileInOffset( fileName1, sectorOfset, aligned_buf1);
	readFromFileInOffset( fileName2, sectorOfset, aligned_buf2);

	/* Compare the content */
	CU_ASSERT(strncmp(aligned_buf1, aligned_buf2, 512)==0);
}

/* Delete 1 file and read 1k at sectorOfset from the second file*/
void deleteFileAndReadFromOtherFile(char* fileName2delete, char* fileName2read, int sectorOfset)
{
	XTVFSSTATUS status; 
	xtvfsFile 	handle;
	char		*aligned_buf;

	status = XTVFS_Delete(fileName2delete);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	readFromFileInOffset( fileName2read, sectorOfset, aligned_buf);
}

void rebindAndReadExternalFile(char* fileName, int sectorOfset)
{
	XTVFSSTATUS status ; 
	char		*aligned_buf;
	char *		DeviceName2;

	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();

	status = XTVFS_UnMount(sExternalDriveLetter, 0);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_UnBind(sExternalDriveLetter);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Bind(DeviceName2,DeviceName2,sExternalDriveLetter,-1); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Mount(sExternalDriveLetter);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	readFromFileInOffset( fileName, sectorOfset, aligned_buf);
}

void unbindInternalAndReadExternalFile(char* fileName, int sectorOfset)
{
	XTVFSSTATUS status ; 
	char		*aligned_buf;
	char		path[10];
	char *		DeviceName1;

	DeviceName1 = TSTAUX_GetDeviceName_by_config();


	status = XTVFS_UnMount(sInternalDriveLetter, 0);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_UnBind(sInternalDriveLetter);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	readFromFileInOffset( fileName, sectorOfset, aligned_buf);
	
	/* Ensure the default ppartno is A: */
	status = XTVFS_getCWD(path);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 
	CU_ASSERT(strcmp(path, "A:\\")==0);

	status = XTVFS_Bind(DeviceName1,DeviceName1,sInternalDriveLetter,-1); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Mount(sInternalDriveLetter);
	CU_ASSERT(XTVFS_SUCCEED == status); 

}

void readFromFileInOffset(char* fileName2read, int sectorOfset, char *aligned_buf)
{
	XTVFSSTATUS status; 
	xtvfsFile 	handle;
	XI64	  	xoffset, xnewOffset;
	int			size_2_read = 512 * 2, actual_size;

	/* Open the file to read*/
	status = XTVFS_Open(fileName2read, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Seek to sectorOfset, in bytes */
	XI64SetLong(&xoffset, 0, sectorOfset*512);
	status = XTVFS_Seek(handle,&xoffset,XFS_SEEK_MODE_SET,&xnewOffset);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Read */
	status = XTVFS_ReadEx(handle, aligned_buf, size_2_read, &actual_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(size_2_read == actual_size); 

	/* Close the files */
	status = XTVFS_Close(handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
}

/*	Write 1k in a file:
	start writnig from offset2Write minus 1k.
	Fill it with the char char2Write
*/
void writeInFile(char* fileName, XULONG offset2Write, char char2Write)
{
	char		*aligned_buf;

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	writeInFileEx(fileName, offset2Write, char2Write, aligned_buf);
}

void writeInFileEx(char* fileName, XULONG offset2Write, char char2Write, char* aligned_buf)
{
	XTVFSSTATUS status ; 
	xtvfsFile 	handle;

	memset(aligned_buf, char2Write, 1024);

	status = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	write1kEx(offset2Write, handle);

	status = XTVFS_Close(handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 

}

void write1kEx(XULONG offset2Write, xtvfsFile handle)
{
	char		*aligned_buf;

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	write1k(offset2Write, aligned_buf, handle);
}

void write1k(XULONG offset2Write, char* aligned_buf, xtvfsFile handle)
{
	XI64	  	xoffset, xnewOffset;
	XTVFSSTATUS status ; 
	int			size_2_write = 1024, actual_size=-1;

	XI64SetLong(&xoffset, 0, offset2Write*512);
	status = XTVFS_Seek(handle,&xoffset,XFS_SEEK_MODE_SET,&xnewOffset);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_WriteEx (handle,(char *) aligned_buf, size_2_write, &actual_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(size_2_write == actual_size); 
}

/* 
  powerStateOn2DiskTest:
	check power state change is supported for 2 disks:
	a. set different power state to disks 
	b. verify each disk state is correct

  note: assuming both devices are already mounted.

*/
static void powerStateOn2DiskTest(void){

	XTV_POWER_STATE powerState[2];
	XTVFSSTATUS 	status;
	char *		DeviceName2;

	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();


	/* reconnect external disk so driveno (msd_dev_id) != diskno.
	    it is a harder case - this way we check there is no assumsion of diskno = driveno.
	*/
	status = XTVFS_UnMount(sExternalDriveLetter, 0);
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_UnBind(sExternalDriveLetter);
	CU_ASSERT(status == XTVFS_SUCCEED);
	
	status = XTVFS_Bind(DeviceName2,DeviceName2,sExternalDriveLetter,-1);
	CU_ASSERT(status== XTVFS_SUCCEED);
	status = XTVFS_Mount(sExternalDriveLetter);
	CU_ASSERT(status == XTVFS_SUCCEED);
	

	/* 1.  	A:  E_XTV_POWER_STATE_ON
	         	B:  E_XTV_POWER_STATE_ON 
	 */
	powerState[0] = powerState[1] = E_XTV_POWER_STATE_ON;
	SetAndCheckPowerState(powerState);

	/* 2.  	A:  E_XTV_POWER_STATE_OFF
	         	B:  E_XTV_POWER_STATE_ON 
	 */
	powerState[0] = E_XTV_POWER_STATE_OFF;
	powerState[1] = E_XTV_POWER_STATE_ON;
	SetAndCheckPowerState(powerState);

	/* 3.  	A:  E_XTV_POWER_STATE_OFF
	         	B:  E_XTV_POWER_STATE_STAND_BY 
	 */
	powerState[0] = E_XTV_POWER_STATE_OFF;
	powerState[1] = E_XTV_POWER_STATE_STAND_BY;
	SetAndCheckPowerState(powerState);

	/* 4.  	A:  E_XTV_POWER_STATE_ON
	         	B:  E_XTV_POWER_STATE_STAND_BY 
	 */
	powerState[0] = E_XTV_POWER_STATE_ON;
	powerState[1] = E_XTV_POWER_STATE_STAND_BY;
	SetAndCheckPowerState(powerState);

	/* 5.  	A:  E_XTV_POWER_STATE_ON
	         	B:  E_XTV_POWER_STATE_ON 
	 */
	powerState[0] = E_XTV_POWER_STATE_ON;
	powerState[1] = E_XTV_POWER_STATE_ON;
	SetAndCheckPowerState(powerState);

}


/* 
  SetAndCheckPowerState:
	1. set power state to A: and B: as requested
	2. get power state of A: and B: and verify if it as expected
  parameters:
	in - powerState  - assuming array of 2. [0] - the requested power state for A:
								         [1] - the requested power state for B:

*/
static void SetAndCheckPowerState(XTV_POWER_STATE powerState[]){

	XTVFSSTATUS 	status;
	XTV_POWER_STATE power_state;
	char			drive_letter[] = "A:";
	int 			i;

	/* 1. set power state to A: and B: as requiesred */
	for (i = 0; i < 2 ; i++){
		status = XTVFS_SetPowerState(drive_letter, powerState[i]);
		CU_ASSERT(status == XTVFS_SUCCEED);
		drive_letter[0] = 'B';
	}

	/* 2. get power state of A: and B: and verify if it as expected */

	drive_letter[0] = 'A'; /* init */
	for (i = 0; i < 2 ; i++){
		status = XTVFS_GetPowerState(drive_letter, &power_state);
		CU_ASSERT(status == XTVFS_SUCCEED);
		CU_ASSERT(power_state == powerState[i]);
		drive_letter[0] = 'B';
	}
}

/*	Check XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC seek mode.
	This mode is used for copy file that been cut in the head.
	In this case, we want the new file to start from cut point (in order 
	to be synchronized with offsets in MDI files) but we don't want to allocate 
	the hole from 0 to cut point when starting to write.
	So XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC allows to seek to
	the cut point without allocate it on write.
	1. Check it for empty file - should succeed
	2. Check it for non empty file - should failed
*/
int SeekAfterEofWithoutAllocationTest(void)
{
	char fileName[] = "file.str";
	XI64 xmin_offset, xnewOffset;
	XTVFSSTATUS 	status;
	xtvfsFile		handle;
	
	XI64SetLong(&xmin_offset, 0, 3008*512);
	
	status = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Check for empty file */
	status = XTVFS_Seek(handle,&xmin_offset,XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC,&xnewOffset);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Check it for non empty file - should fail */
	write1kEx(3006, handle);	
	status = XTVFS_Seek(handle,&xmin_offset,XFS_SEEK_MODE_SET_AFTER_END_NO_ALLOC,&xnewOffset);
	CU_ASSERT(XTVFS_SUCCEED != status); 

	status = XTVFS_Close(handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = status = XTVFS_Delete(fileName);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return 1;
}

/*
	Check the default ppartno functionaliy:
	change default ppartno to external and create a file with relative path.
	Then try to delete the file on the internal disk (with full path) - should fail,
	and try to delete the file on the external disk (full path0 - should succeed.
	Change again the default pparno to internal and repeat the operation.
*/
void DefaultPpartnoTest(void)
{
	XTVFSSTATUS 	status;
	char fileName1[] = "file1.str", fileName2[] = "file2.str";
	char fullExFileName1[] = "B:\\file1.str", fullExFileName2[] = "B:\\file2.str";
	char fullInFileName1[] = "A:\\file1.str", fullInFileName2[] = "A:\\file2.str";
	char path[10];
	xtvfsFile		handle;

	/* Ensure the default ppartno is A: */
	status = XTVFS_getCWD(path);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 
	CU_ASSERT(strcmp(path, "A:\\")==0);

	/* Change current directory to external disk */
	status = XTVFS_setCWD(sExternalDriveLetter);	
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	/* Ensure the default ppartno is B: */
	status = XTVFS_getCWD(path);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 
	CU_ASSERT(strcmp(path, "B:\\")==0);

	createFileAndCheckDelete(fileName1, fullExFileName1, fullInFileName1);
	
	/* Change again the default ppartno to internal */
	status = XTVFS_setCWD(sInternalDriveLetter);	
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	createFileAndCheckDelete(fileName2, fullInFileName2, fullExFileName2);
	
}

void createFileAndCheckDelete(char* relativefileName2Create, char* fullFileName2Delete, char* fullFileName2Try2Delete)
{
	XTVFSSTATUS 	status;
	xtvfsFile		handle;

	/* Create file with relative path. Should be created on current defaultl disk (default ppartno)*/
	status = XTVFS_Open(relativefileName2Create, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Close(handle);	
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Try to delete the wrong file  should fail */
	status = XTVFS_Delete(fullFileName2Try2Delete);
	CU_ASSERT(XTVFS_SUCCEED != status); 
	
	/* Try to delete the correct file - sholud succeed */
	status = XTVFS_Delete(fullFileName2Delete);
	CU_ASSERT(XTVFS_SUCCEED == status); 
}

/*
	Check XTVFS_Flush(-1) which suppose to flush all opened disks
	and check po_flush_partition which suppose to flush only specific partition.
	This test is verified only via log...
*/
void flushDiskTest(void)
{
	XTVFSSTATUS status ; 
	xtvfsFile handles[3] ; 
	char *stream_names[] = {"str1.str", "B:\\str2.str", "str3.str"};
	int i;	
	int 	write_size = 1024, writen_size;
	char	*aligned_buf;
	int 	ppartno_internal = -1, ppartno_external = -1;

	CU_ASSERT (NULL != pc_parseppart(&ppartno_internal, sInternalDriveLetter,ILLEGAL_CONTEXT));
	CU_ASSERT (NULL != pc_parseppart(&ppartno_external, sExternalDriveLetter,ILLEGAL_CONTEXT));

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);

	for (i=0; i<3; i++){
		status = XTVFS_Open(stream_names[i], XFS_MODE_RDWR | XFS_MODE_CREATE |  XFS_MODE_VFS, 0, &handles[i]); 
		CU_ASSERT(XTVFS_SUCCEED == status) ;
		
		writen_size = XTVFS_Write (handles[i], (char *) aligned_buf, write_size, 0);
		CU_ASSERT(writen_size == write_size);
	}

	printf("Call XTVFS_Flush(-1). Both disks should be flushed (A:, B:)\n");
	status = XTVFS_Flush(-1);
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Now write again to all files */
	for (i=0; i<3; i++){
		writen_size = XTVFS_Write (handles[i], (char *) aligned_buf, write_size, 0);
		CU_ASSERT(writen_size == write_size);
	}

	printf ("Call XTVFS_Flush(<external disk handle>). Only external disk should be flushed (B:)\n");
	status = XTVFS_Flush(handles[1]);
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Now write again to all files */
	for (i=0; i<3; i++){
		writen_size = XTVFS_Write (handles[i], (char *) aligned_buf, write_size, 0);
		CU_ASSERT(writen_size == write_size);
	}

	printf("Call po_flush_partition(internal ppartno)\n");
	status = po_flush_partition(ppartno_internal);
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	printf("Call po_flush_partition(external ppartno)\n");
	status = po_flush_partition(ppartno_external);
	CU_ASSERT(XTVFS_SUCCEED == status) ;


	for (i=0; i<3; i++){
		status = XTVFS_Close(handles[i]); 
		CU_ASSERT(XTVFS_SUCCEED == status) ;
		
		status = XTVFS_Delete (stream_names[i]);
		CU_ASSERT(XTVFS_SUCCEED == status) ;
	}
}

/*	This test checks parallel deletion from internal disk and external disk.
	Deletion from internal disk and external are in backgroud, by deletion task, but in 2 different stacks.
	The deletion from both stacks should be done in parallel.
	In the test we delete big fragmented file from internal disk and then delete big fragemented file from external disk.
	since it's a big file we can assume that the deletion is on parallel.
*/
void parallelDeletionTest(void)
{
	XTVFSSTATUS 	status ; 
	char 			internal_file_name[] = "A:\\in.str";
	char 			external_file_name[] = "B:\\ex.str";
					/* Known name that created by  PFRAUX_CreateXtvfsTestFileVarSizeFragmented*/
	char 			internal_frag_file_name[] = "A:\\inFRG.str";
	char 			external_frag_file_name[] = "B:\\exFRG.str";
	unsigned long	file_size_in_clusters = 3485; /*~5G in clusters*/
	XTVFSSpaceInfo	internalDiskInfo, externalDiskInfo;

	/* Create big fragmented files on internal and external disks */
	PFRAUX_CreateXtvfsTestFileVarSizeFragmented(internal_file_name, file_size_in_clusters);
	PFRAUX_CreateXtvfsTestFileVarSizeFragmented(external_file_name, file_size_in_clusters);

	/* Now delete the internal file in background */
	status = XTVFS_Delete(internal_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status);

	/* Now delete the external file in background */
	status = XTVFS_Delete(external_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status);

	/* Delete the files that been created by PFRAUX_CreateXtvfsTestFileVarSizeFragmented */
	status = XTVFS_Delete(internal_frag_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_Delete(external_frag_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	/* Ensure free space is equal to total space in both disks */
	while (XTVFS_TASK_AccelerateDeletionTask() == XTVFS_ERROR);
	status = XTVFS_DiskFreeSpace(sInternalDriveLetter, &internalDiskInfo);
	CU_ASSERT(XTVFS_SUCCEED == status);
	CU_ASSERT(XI64Equal(&internalDiskInfo.diskfreespace,&internalDiskInfo.disktotalspace));

	while (XTVFS_TASK_AccelerateDeletionTask() == XTVFS_ERROR);
	status = XTVFS_DiskFreeSpace(sExternalDriveLetter, &externalDiskInfo);
	CU_ASSERT(XTVFS_SUCCEED == status);
	CU_ASSERT(XI64Equal(&externalDiskInfo.diskfreespace,&externalDiskInfo.disktotalspace));

	printf ("Test finished\n");
}

/* 	Open 2 files - on internal and external disks and write to the files.
	Then delete the files while they are open. this should move the file to the 
	2 cemeteries - on internal and on external disks.
	Keep writing to the opened files and then close it.
*/
void cemeteryOnExternalDiskTest(void)
{
	XTVFSSTATUS status ; 
	xtvfsFile 	handle1, handle2;
	XI64		xoffset, newOffset;
	char		*aligned_buf;
	int			write_size = 1024, written_size = -1;
	char		internal_file_name[] = "A:\\int.str", external_file_name[] = "B:\\ext.str";

	aligned_buf = (char*)(((int)(sbuf1 + 511) / 512) * 512);
	memset(aligned_buf, 'A', 1024);

	/* Open 2 files - on internal and external disk */
	status = XTVFS_Open(internal_file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle1); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_Open(external_file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle2); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Write on both files */
	status = XTVFS_WriteEx (handle1,(char *) aligned_buf, write_size, &written_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(written_size == write_size);
	status = XTVFS_WriteEx (handle2,(char *) aligned_buf, write_size, &written_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(written_size == write_size);

	/* Delete both files while its still open (shoudl be moved to the cemetery */
	status = XTVFS_Delete(internal_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_Delete(external_file_name);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* keep seek and write in both files: Allocate by seek after EOF + write in the end - should suceed */
	XI64SetLong(&xoffset, 0,3*3008*512);
	status = XTVFS_Seek(handle1,&xoffset,XFS_SEEK_MODE_SET,&newOffset);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_Seek(handle2,&xoffset,XFS_SEEK_MODE_SET,&newOffset);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_WriteEx (handle1,(char *) aligned_buf, write_size, &written_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(written_size == write_size);
	status = XTVFS_WriteEx (handle2,(char *) aligned_buf, write_size, &written_size);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	CU_ASSERT(written_size == write_size);
	
	/* Close the files. In this stage the files should be totaly removed */
	status = XTVFS_Close(handle1);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_Close(handle2);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	

}


/* Create on each disk 10 files and 10 sub dirs with files inside.
     Enumarate on each disk and delete the dirs.
     Then enumarate on each dirs and delete the files.
*/
static void ghostCleanupTest(void)
{
    XTVFSSTATUS	status;
	int			num_of_dirs = 10;
	char		disk1_pattern[] = "a.str", disk2_pattern[] = "b.str";

	createDirsAndFiles("A:\\", disk1_pattern, num_of_dirs);
	createDirsAndFiles("B:\\", disk2_pattern, num_of_dirs);
	deleteDirs("A:\\", num_of_dirs);	
	deleteDirs("B:\\", num_of_dirs);
	deleteFiles("A:\\", num_of_dirs);
	deleteFiles("B:\\", num_of_dirs);
}
void createDirsAndFiles(char *driveLetter, char* str_template, int numOfDirs)
{
	int 		idx = 0;
	char 		dir_name_template[] = "dir";
	char		dir_name[10], str_name1[20], str_name2[20], str_name3[20];
    XTVFSSTATUS	status;
	xtvfsFile 	handle;
	int			size_in_cluster = 1;

	for (idx=0; idx<numOfDirs; idx++)
	{
		/* Create a directory */
		sprintf(dir_name, "%s%s%d",driveLetter,dir_name_template,idx);
		status = XTVFS_MkDir(dir_name);
		CU_ASSERT(XTVFS_SUCCEED == status);

		/* Create a stream file under the directory */
		sprintf(str_name1, "%s\\1%s",dir_name,str_template);
		sprintf(str_name2, "%s\\2%s",dir_name,str_template);
		createStreamFile(str_name1, size_in_cluster);
		createStreamFile(str_name2, size_in_cluster);

		/* Create stream file near the directory (as a brother) */
		sprintf(str_name3, "%s%d%s",driveLetter,idx,str_template);
		createStreamFile(str_name3, size_in_cluster);
		
	}
}

void deleteDirs(char *driveLetter, int numOfDirs)
{
	deleteDirsOrFiles(driveLetter, numOfDirs, 1);
}

void deleteFiles(char *driveLetter, int numOfFiles)
{
	deleteDirsOrFiles(driveLetter, numOfFiles, 0);
}

void deleteDirsOrFiles(char *driveLetter, int numOfDirs, int delete_dirs)
{
	xtvfsStatusObject  statobj;
	char pattern[] = "A:\\*";
	int context = -1;
    XTVFSSTATUS	status;
	char name_to_remove[20];
	int		deleted_dirs = 0;

	status = XTVFS_OpenContext(&context);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	/* Enumerate */
	pattern[0] = driveLetter[0];
	status = XTVFS_GFirstEx(&statobj, pattern, context);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 
	
	while(!status){
		if (delete_dirs) {
			/* Delete dirs */
			if (statobj.fattribute & ADIRENT)
			{
				/* This is a dir. Delete it */
				sprintf(name_to_remove, "%s%s",driveLetter,statobj.filename);
				status = XTVFS_RmDir(name_to_remove);
				CU_ASSERT(XTVFS_SUCCEED == status) ;
				deleted_dirs++;
			}
		} else {
			/* Delete files */
			if (!(statobj.fattribute & ADIRENT) &&
				strcmp("ROOT_DIR.CP0", statobj.filename) != 0) /* Don't remove this file */
			{
				/* This is a file. Delete it */
				sprintf(name_to_remove, "%s%s",driveLetter,statobj.filename);
				status = XTVFS_Delete(name_to_remove);
				CU_ASSERT(XTVFS_SUCCEED == status) ;
				deleted_dirs++;
			}
		}
		status = XTVFS_GNext(&statobj);
	}
	status = XTVFS_GDone(&statobj);
	CU_ASSERT(XTVFS_SUCCEED == status) ; 

	/* Ensure we deleted all sub dirs */
	CU_ASSERT(numOfDirs == deleted_dirs) ; 
}


#ifdef MOR_TEST
/* 
	This test write & read files in parallel to copy file on external disk
*/
static void multiThreadsTests(void)
{
	multiThreadsTest(simpleCopyAndPlayInParallel);
	multiThreadsTest(copyChopedAndSavedFileInParallel);	
	while (XTVFS_TASK_AccelerateDeletionTask() == XTVFS_ERROR);
}

/*
	Get an external disk function and run it in parallel to open & close file, write & read from file
*/
static void multiThreadsTest(X_NDS_OS_MAIN_FUNCTION  *task_main_function)
{
	char			buf[16];
	int				res;
	unsigned long	thandle1, thandle2;	

	if(!EndSemaphore){
		res = X_NDS_OS_CreateSemaphore (&EndSemaphore, 0);
		CU_ASSERT(!res);
	}

	res = MTTSTAUX_CreateProcess(buf, task_main_function, 4, 6000, 1, 1, &thandle2);
	CU_ASSERT(!res);

	res = MTTSTAUX_CreateProcess(buf, recordAndPlay, 4, 6000, 1, 1, &thandle1);
	CU_ASSERT(!res);

	printf("Waiting for tests to end...\n");
	MTTSTAUX_RequestSemaphore(EndSemaphore);
	MTTSTAUX_RequestSemaphore(EndSemaphore);

	printf("multiThreadsTest end\n");
	
}
static void simpleCopyAndPlayInParallel(void)
{
	printf("simpleCopyAndPlayInParallel() start\n");
	simpleCopyAndPlay();	
	printf("simpleCopyAndPlayInParallel() end\n");
	MTTSTAUX_ReleaseSemaphore(EndSemaphore);										\
}

static void copyChopedAndSavedFileInParallel(void)
{
	printf("copyChopedAndSavedFileInParallel() start\n");
	copyChopedAndSavedFile();	
	printf("copyChopedAndSavedFileInParallel() end\n");
	MTTSTAUX_ReleaseSemaphore(EndSemaphore);										\
}

/* This function record and play. It is used for simulate work in the background, in parallel to copy to external disk */
static void recordAndPlay(void)
{
	char 	file_name[] = "file1.str";
	int 	i;
	char	*aligned_buf;
	XULONG	offset2Write = 10*3008; /* 10 clusters */
	int		offset2Read = 0;
    XTVFSSTATUS	status;

	printf("recordAndPlay() start\n");
	aligned_buf = (char*)(((int)(sbuf3 + 511) / 512) * 512);
	createStreamFileEx(file_name,10, aligned_buf);

	for (i=0; i<100; i++){
		writeInFileEx(file_name, offset2Write-2, 'A', aligned_buf);
		readFromFileInOffset(file_name, offset2Read, aligned_buf);
	}

	status = XTVFS_Delete(file_name);
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	printf("recordAndPlay() end\n");
	
	MTTSTAUX_ReleaseSemaphore(EndSemaphore);										\
}

#endif /* MOR_TEST */
