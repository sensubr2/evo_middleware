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
#include <fcntl.h>
#include <sys/types.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

#include "TestXtvfs.h"
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define IN_CLUSTER_BOUNDARY 1    
#define START_FROM_EMPTY_FILE 1    
#define DO_MOUNT_UNMOUNT 1    
typedef struct seek_and_write_params
{
	XFS_SEEK_MODE 	SeekMode;			  			/* Current Seek Mode */
	XI64			xRelativeOffset;	  			/* Offset to seek, depend on seek mode*/
	XI64			xAbsoluteOffset;	  			/* Absolute offset to seek, (with XFS_SEEK_MODE_SET mode)*/
	int				NumBytes2Write;		  			/* Number of bytes to write */
	int 			ShouldSeekFailedIfNotSupported;	/* Is current seek suppose to failed if Seek After EOF is not supported*/
	XI64			xExpectedSize;         			/* The file expected size after current seek and write */
}
SEEK_AND_WRITE_PARAMS;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char buff[6 * 512];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void WriteAfterEOFSetMode(char *fileName, int flags, int cluster_size, int in_cluster_boundary, 
										int start_from_empty_file, int do_mount_unmount);
static void WriteAfterEOFEndMode(char *fileName, int flags, int cluster_size, 
										int start_from_empty_file,int do_mount_unmount);
static void WriteAfterEOFCurMode(char *fileName, int flags, int cluster_size, 
										int start_from_empty_file, int do_mount_unmount);
static void WriteToHole(char *fileName, int flags, int cluster_size);
static void SeekAfterSeek(char *fileName, int flags, int cluster_size);
static void SeekAfterEOFFileAppendMode(char *fileName, int flags, int cluster_size);
static void SeekAfterEOFFileReadMode(char *fileName, int flags, int cluster_size);
static void SeekAfterEOFWithCut(char *fileName, int flags, int cluster_size);
static void WriteInOffset(xtvfsFile	handle, XI64* offset, char* buff_write, int num_bytes, int flags, XFS_SEEK_MODE seek_mode, int shouldSeekFailIfNotSupported, XI64 *pexpectedAbsoluteOffset);
static void CheckFileSize(char *fileName, XI64* pexpectedSize, int flags);
static void CheckFileSizeByHandle(xtvfsFile	handle, XI64* pexpectedSize);
static void UnmountMountAndCheckByRead(char *fileName, XI64* pseekOffset, int numBytesToRead, int flags, int factor);
static void CheckByRead(xtvfsFile handle, XI64* pseekOffset, int numBytesToRead, int flags, int factor);
static void prepare_aligned_buffer(char *aligned_buffer, int factor);
static void FillSeekAndWriteParams(SEEK_AND_WRITE_PARAMS* struct2Fill, XFS_SEEK_MODE seekMode, int relativeOffset, int absoluteOffset, 
				int numBytes2Write, int shouldSeekFailedIfNotSupported, long expectedSize);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/* 
	test: WriteAfterEOFTest

	The test checks both stream and data files.
	The test checks empty and non empty files.
	The test checks:
	1. All seek modes: SET, END and CUR
       2. Seek after 'seek After EOF' functionality
       3. Seek after EOF in file that been opened in append mode
       4. Read after 'seek after EOF'
       5. 'Seek after EOF' after the file head been cut (stream file only)
	The test runs in all platforms.
	The test has special handling for data file in MOR, which 'Seek after EOF' is not supported.

*/
/**
 @brief  Check write after end-of-file for stream and data file, both empty and not.
 @return  Always 1
 @ingroup EOF_Tests
*/
int WriteAfterEOFTest(void)
{
	/* Check writing after EOF when seeking with XFS_SEEK_MODE_SET seek mode. Check empty and non emty file.
	    We do mount & unmount in some of the cases (randomly) in order to not have too long test*/
	WriteAfterEOFSetMode("STREAM.STR", XFS_MODE_VFS, 3008,IN_CLUSTER_BOUNDARY, START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);
	WriteAfterEOFSetMode("STREAM.STR", XFS_MODE_VFS, 3008,!IN_CLUSTER_BOUNDARY, START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);
 	WriteAfterEOFSetMode("DATA", 0, 64 ,IN_CLUSTER_BOUNDARY, START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);
	WriteAfterEOFSetMode("DATA", 0, 64 ,!IN_CLUSTER_BOUNDARY, START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);
	WriteAfterEOFSetMode("STREAM.STR", XFS_MODE_VFS, 3008,IN_CLUSTER_BOUNDARY, !START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);
	WriteAfterEOFSetMode("STREAM.STR", XFS_MODE_VFS, 3008,!IN_CLUSTER_BOUNDARY, !START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);
 	WriteAfterEOFSetMode("DATA", 0, 64 ,IN_CLUSTER_BOUNDARY, !START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);
	WriteAfterEOFSetMode("DATA", 0, 64 ,!IN_CLUSTER_BOUNDARY, !START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);

	/* Check writing after EOF when seeking with XFS_SEEK_MODE_END seek mode. Check empty and non emty file.
	    We do mount & unmount in some of the cases (randomly) in order to not have too long test*/
	WriteAfterEOFEndMode("STREAM.STR", XFS_MODE_VFS, 3008, START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);
	WriteAfterEOFEndMode("DATA", 0, 64, START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);
	WriteAfterEOFEndMode("STREAM.STR", XFS_MODE_VFS, 3008, !START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);
	WriteAfterEOFEndMode("DATA", 0, 64, !START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);

	/* Check writing after EOF when seeking with XFS_SEEK_MODE_CUR seek mode. Check empty and non emty file.
	    We do mount & unmount in some of the cases (randomly) in order to not have too long test*/
	WriteAfterEOFCurMode("STREAM.STR", XFS_MODE_VFS, 3008, START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);
	WriteAfterEOFCurMode("DATA", 0, 64, START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);
	WriteAfterEOFCurMode("STREAM.STR", XFS_MODE_VFS, 3008, !START_FROM_EMPTY_FILE, !DO_MOUNT_UNMOUNT);
	WriteAfterEOFCurMode("DATA", 0, 64, !START_FROM_EMPTY_FILE, DO_MOUNT_UNMOUNT);

	/* Check seek after 'seek after EOF' for XFS_SEEK_MODE_CUR seek mode */
	SeekAfterSeek("STREAM.STR", XFS_MODE_VFS, 3008);
	SeekAfterSeek("DATA", 0, 64);

	/* Check 'seek after EOF' for file that been opend with append mode */
	SeekAfterEOFFileAppendMode("STREAM.STR", XFS_MODE_VFS, 3008);
	SeekAfterEOFFileAppendMode("DATA", 0, 64);
	
	/* Check read after 'seek after EOF' and then write*/
	SeekAfterEOFFileReadMode("STREAM.STR", XFS_MODE_VFS, 3008);	
	SeekAfterEOFFileReadMode("DATA", 0, 64);

	/* Check 'seek after EOF' after cut*/
	SeekAfterEOFWithCut("STREAM.STR", XFS_MODE_VFS, 3008);

	return 1;
}

/*
    Checks write After EOF functionality with XFS_SEEK_MODE_SET seeek mode.
	  1. create file (DATA or STREAM)
	  2. If !start_from_empty_file, write 5 sector
	  3. seek to some offset after EOF and write 5 sector.
		 check two cases of write:
		 a. in cluster boundary so the write starts and end in the cluster 
		    boundary. (offset = 2 clusters - 10 sectors)
		 b. over cluster boundary so the write starts before cluster boundary
		    and ends after it. (offset = 2 clusters - 2 sectors)	   
 	  4. Check file size
 	  5. Seek to EOF with XFS_SEEK_MODE_SET seek mode and write 5 sectors
	  6. close the file.
	  7. IF do_mount_unmount: remount - in Fusion - clean VFS cache so it will call us in read call
	  8. open the file for read
	  9. check file size
	  10. read and check written sectors.
	
	The stages:
	num_bytes = 5 * 512;
	Empty file.
	If !start_from_empty_file, write numbytes.
	Seek with XFS_SEEK_MODE_SET to offset. Write numbytes. size after write = offset + numbytes
	Seek with XFS_SEEK_MODE_SET to offset + numbytes (i.e. EOF). Write numbytes. size after write = offset + numbytes + numbytes
*/
static void WriteAfterEOFSetMode(char *fileName, int flags, int cluster_size, int in_cluster_boundary, 
										int start_from_empty_file, int do_mount_unmount)
{
	char		*aligned_buffer;
	XTVFSSTATUS status ; 
	xtvfsFile	handle ;
	int			num_bytes , offset, num_written; 
	long		tmp;
	XI64		xexpected_size, xoffset[2], xnumbytes ;
	int 		seek_after_eof_is_supported = 1, should_seek_fail_if_not_supported;
	int			factor = 10;
	
#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		seek_after_eof_is_supported = 0; 
	}
#endif

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	prepare_aligned_buffer(aligned_buffer,factor);

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	num_bytes = 5 * 512;
	if (in_cluster_boundary){
		/*When the file is not empty, writing after this offset will not require new allocation */
		offset = 512 * (cluster_size * 2 - 10);
	}else{
		/*Writing after this offset will require new allocation */
		offset = 512 * (cluster_size * 2 - 2);
	}

	if (!start_from_empty_file) {
		/* Write num_bytes in order to have non empty file*/
		status = XTVFS_WriteEx(handle, aligned_buffer, num_bytes, &num_written);
		CU_ASSERT(num_bytes == num_written);
	}

	/* seek and write after EOF */
	should_seek_fail_if_not_supported = 1;
	XI64SetLong(&xoffset[0], 0, offset);
	WriteInOffset(handle, &xoffset[0], aligned_buffer, num_bytes, flags, XFS_SEEK_MODE_SET, should_seek_fail_if_not_supported, &xoffset[0]);
	XI64SetLong(&xexpected_size, 0, offset + num_bytes);
	if (!seek_after_eof_is_supported) {
		/* If seek after EOF is not supported, we expect the size to be only what we've wrote.*/
		if (start_from_empty_file){
			XI64SetLong(&xexpected_size, 0, num_bytes); 
		} else {
			XI64SetLong(&xexpected_size, 0, num_bytes + num_bytes); 
		}
	}
	
	/* check current size */
	CheckFileSizeByHandle(handle, &xexpected_size);

	/* init buffer */
	prepare_aligned_buffer(aligned_buffer,factor*2);
	should_seek_fail_if_not_supported = 0;
	/* seek and write to EOF */
	XI64Set(&xoffset[1], &xexpected_size);
	WriteInOffset(handle, &xoffset[1], aligned_buffer, num_bytes, flags, XFS_SEEK_MODE_SET, should_seek_fail_if_not_supported, &xoffset[1]);
	XI64SetLong(&xnumbytes, 0, num_bytes);
	XI64Add(&xexpected_size,&xoffset[1],&xnumbytes);

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Validation */	
	if (seek_after_eof_is_supported) {	
		if (do_mount_unmount) {
		/* clean VFS cache so it will call us in read call */
#ifdef FUSION 
			MountUmount("/NDS"); 
#else
			status = XTVFS_UnMount("A:",0); 
			CU_ASSERT(status == XTVFS_SUCCEED); 
			status = XTVFS_Mount("A:");
			CU_ASSERT(status == XTVFS_SUCCEED); 
#endif
		}
	
		/* open file, check size and read the written sectors */
		status = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | flags, 0 , &handle) ; 
		CU_ASSERT(status == XTVFS_SUCCEED); 
	
		CheckFileSizeByHandle(handle, &xexpected_size);
		CheckByRead(handle, &xoffset[0], num_bytes, flags, factor);
		CheckByRead(handle, &xoffset[1], num_bytes, flags, factor*2);
	
		/* clean up */
		status = XTVFS_Close(handle); 
		CU_ASSERT(XTVFS_SUCCEED == status) ;
	}
	
	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

}


/*
	Test stages:
	num_bytes = 5 * 512;
	Empty file.
	If !start_from_empty_file, write numbytes.
	Seek End + offset. Write numbytes. size after write = offset + numbytes [+numbytes if !start_from_empty_file]
	Seek End + offset. Write numbytes. size after write = offset + numbytes + offset + numbytes  [+numbytes if !start_from_empty_file]
	Seek End - (offset+512). Write numbytes. size after write = offset + numbytes + offset + numbytes  [+numbytes if !start_from_empty_file]
	Seek End. Write numbytes. size after write = offset + numbytes + offset + numbytes + numbytes  [+numbytes if !start_from_empty_file]
*/
static void WriteAfterEOFEndMode(char *fileName, int flags, int cluster_size, int start_from_empty_file, int do_mount_unmount)
{
	char*					aligned_buffer;
	XTVFSSTATUS 			status ; 
	xtvfsFile				handle ;
	int						num_bytes , offset, absolute_offset=0, num_written; 
	long					tmp, expected_size_after_write=0;
	int 					seek_after_eof_is_supported = 1;
	int						factor = 10;
	SEEK_AND_WRITE_PARAMS 	params[4];
	int 					i, stages = 4;
	
#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		seek_after_eof_is_supported = 0; 
	}
#endif

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	num_bytes = 5 * 512;
	offset = 512 * (cluster_size * 2 - 10);

	if (!start_from_empty_file) {
		/* Write num_bytes in order to have non empty file*/
		status = XTVFS_WriteEx(handle, aligned_buffer, num_bytes, &num_written);
		CU_ASSERT(num_bytes == num_written);
		absolute_offset = num_bytes;
		expected_size_after_write = num_bytes;
	} 

	/* FillSeekAndWriteParams(struct2Fill, seekMode, relativeOffset, absoluteOffset, numBytes2Write, shouldSeekFailedIfNotSupported, expectedSize) */
	/* Seek after EOF for empty file*/
	absolute_offset += offset;
	expected_size_after_write += (offset + num_bytes);
	FillSeekAndWriteParams(&params[0], XFS_SEEK_MODE_END, offset, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* Seek after EOF */
	absolute_offset += (num_bytes + offset);
	expected_size_after_write += (offset + num_bytes);
	FillSeekAndWriteParams(&params[1], XFS_SEEK_MODE_END, offset, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* Seek before EOF */
	absolute_offset += (num_bytes - offset);
	FillSeekAndWriteParams(&params[2], XFS_SEEK_MODE_END, (-1)*offset, absolute_offset, num_bytes, 1, 
			expected_size_after_write); /* If seek after EOF is not supported, seek should fail because it before the start of the file*/
	/* Seek to EOF */
	absolute_offset += offset;
	expected_size_after_write += num_bytes;
	FillSeekAndWriteParams(&params[3], XFS_SEEK_MODE_END, 0, absolute_offset, num_bytes, 0, expected_size_after_write); 

	for (i=0; i<stages; i++)
	{
		prepare_aligned_buffer(aligned_buffer,factor*i);
		WriteInOffset(handle, &params[i].xRelativeOffset, aligned_buffer, params[i].NumBytes2Write, flags, params[i].SeekMode, 
			params[i].ShouldSeekFailedIfNotSupported, &params[i].xAbsoluteOffset);
		/* check current size */
		if (seek_after_eof_is_supported) {
			CheckFileSizeByHandle(handle, &params[i].xExpectedSize);
			CheckByRead(handle,&params[i].xAbsoluteOffset, params[i].NumBytes2Write, flags, factor*i);
		}
	}

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Validation after last stage (reopen the file) */
	if (seek_after_eof_is_supported) {
		if (do_mount_unmount) {
			UnmountMountAndCheckByRead(fileName, &params[stages-1].xAbsoluteOffset, params[stages-1].NumBytes2Write, flags, factor*(stages-1));
			CheckFileSize(fileName, &params[stages-1].xExpectedSize, flags); 
		} else {
			/* open file, check size and read the written sectors */
			status = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | flags, 0 , &handle) ; 
			CU_ASSERT(status == XTVFS_SUCCEED); 
			
			CheckByRead(handle, &params[stages-1].xAbsoluteOffset, params[stages-1].NumBytes2Write, flags, factor*(stages-1));
			CheckFileSizeByHandle(handle, &params[stages-1].xExpectedSize);
			
			/* clean up */
			status = XTVFS_Close(handle); 
			CU_ASSERT(XTVFS_SUCCEED == status) ;
		}
	}

	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

}

/*
	Check XFS_SEEK_MODE_CUR seek mode.
	Test stages:
	num_bytes = 5 * 512;
	Start from empty file.
	If !start_from_empty_file, write numbytes. [from now on, add numbytes to 'size after write' if !start_from_empty_file]
	1. 0-->offset: [or num_bytes-->offset if !start_from_empty_file]
	Cur = 0 [i.e. EOF]. Seek Cur + offset. Write num_bytes . size after write = offset + num_bytes
	2. EOF-->After EOF
	Cur = offset + num_bytes [i.e. EOF]. Seek Cur + offset. Write num_bytes. size after write = offset + num_bytes + offset + num_bytes [+num_bytes if !start_from_empty_file]
	3. EOF --> before EOF
	Cur = offset + num_bytes + offset + num_bytes [i.e. EOF]. Seek Cur - (offset+512). Write num_bytes. size after write = offset + num_bytes + offset + num_bytes. 
	4. Before EOF-->seek cur+0, i.e before EOF
	Cur = offset + num_bytes + offset + num_bytes - offset - 512 + num_bytes [i.e. before EOF]. Seek Cur + 0. Write num_bytes. size after write = offset + num_bytes + offset + num_bytes
	5. Before EOF-->Before EOF but closer to EOF
	Cur = offset + num_bytes + offset + num_bytes - offset - 512 + num_bytes + num_bytes [i.e. before EOF]. Seek Cur + offset-5*num_bytes [i.e. still before EOF]. Write num_bytes. size after write = offset + num_bytes + offset + num_bytes
	6. Before EOF-->EOF
	Cur = offset + num_bytes + offset + num_bytes - 512 + num_bytes + num_bytes - 5*num_bytes + num_bytes [i.e. before EOF]. Seek Cur +2*num_bytes + 512 [i.e. exactly EOF]. Write num_bytes. size after write = offset + num_bytes + offset + num_bytes + num_bytes
	7. EOF-->EOF
	Cur = offset + num_bytes + offset + num_bytes + num_bytes + num_bytes [i.e. EOF]. Seek Cur + 0 [i.e. still EOF]. Write num_bytes. size after write = offset + num_bytes + offset + num_bytes + num_bytes + num_bytes + num_bytes
	8. EOF-->Before EOF
	Cur = offset + num_bytes + offset + num_bytes + num_bytes + num_bytes + num_bytes. Seek Cur - (3*num_bytes + 512) [i.e. before EOF]. Write num_bytes. size after write = offset + num_bytes + offset + num_bytes + num_bytes
	9. Before EOF-->After EOF
	Cur = offset + num_bytes + offset + num_bytes + num_bytes + num_bytes + num_bytes - 3*num_bytes - 512 + num_bytes. Seek Cur +offset [i.e. after EOF]. Write num_bytes. size after write = offset + num_bytes + offset + num_bytes + num_bytes + num_bytes + num_bytes - 3*num_bytes - 512 + num_bytes + offset + num_bytes.
*/
static void WriteAfterEOFCurMode(char *fileName, int flags, int cluster_size, int start_from_empty_file, int do_mount_unmount)
{
	char*					aligned_buffer;
	XTVFSSTATUS 			status ; 
	xtvfsFile				handle ;
	int						num_bytes , offset, num_written; 
	long					tmp, expected_size_after_write=0;
	int 					seek_after_eof_is_supported = 1;
	int						factor = 10;
	SEEK_AND_WRITE_PARAMS 	params[9];
	int 					i, stages = 9, absolute_offset=0;
	
#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		seek_after_eof_is_supported = 0; 
	}
#endif

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	num_bytes = 5 * 512;
	offset = 512 * (cluster_size * 2 - 10);
	
	if (!start_from_empty_file) {
		/* Write num_bytes in order to have non empty file*/
		status = XTVFS_WriteEx(handle, aligned_buffer, num_bytes, &num_written);
		CU_ASSERT(num_bytes == num_written);
		absolute_offset = num_bytes;
		expected_size_after_write = num_bytes;
	} 

	/* FillSeekAndWriteParams(struct2Fill, seekMode, relativeOffset, absoluteOffset, numBytes2Write, shouldSeekFailedIfNotSupported, expectedSize) */
	/*1. 0-->offset:*/
	absolute_offset += offset;
	expected_size_after_write += offset + num_bytes;
	FillSeekAndWriteParams(&params[0], XFS_SEEK_MODE_CUR, offset, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 2. EOF-->After EOF */
	absolute_offset += (num_bytes+offset);
	expected_size_after_write += (offset + num_bytes);
	FillSeekAndWriteParams(&params[1], XFS_SEEK_MODE_CUR, offset, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 3. EOF --> before EOF */
	absolute_offset += (num_bytes-offset);
	/* If seek after EOF is not supported, seek should fail because it before the start of the file*/
	FillSeekAndWriteParams(&params[2], XFS_SEEK_MODE_CUR, (-1)*offset, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 4. Before EOF-->seek cur+0, i.e before EOF */
	absolute_offset += num_bytes;
	FillSeekAndWriteParams(&params[3], XFS_SEEK_MODE_CUR, 0, absolute_offset, num_bytes, 0, expected_size_after_write);
	/* 5. Before EOF-->Before EOF but closer to EOF */
	absolute_offset += (num_bytes+offset-5*num_bytes);
	/* If seek after EOF is not supported, file size is small now (4*num_bytes) so it like trying to seek after EOF and should fail */
	FillSeekAndWriteParams(&params[4], XFS_SEEK_MODE_CUR,  offset-5*num_bytes, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 6. Before EOF-->EOF*/
	absolute_offset += (num_bytes+2*num_bytes);
	expected_size_after_write += num_bytes;
	/* If seek after EOF is not supported, file size is small now (5*num_bytes) so it like trying to seek after EOF and should fail */
	FillSeekAndWriteParams(&params[5], XFS_SEEK_MODE_CUR,  2*num_bytes, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 7. EOF-->EOF */
	absolute_offset += num_bytes;
	expected_size_after_write += num_bytes;
	FillSeekAndWriteParams(&params[6], XFS_SEEK_MODE_CUR,  0, absolute_offset, num_bytes, 0, expected_size_after_write);
	/* 8. EOF-->Before EOF */
	absolute_offset += (num_bytes-3*num_bytes);
	FillSeekAndWriteParams(&params[7], XFS_SEEK_MODE_CUR,  (-1)*3*num_bytes, absolute_offset, num_bytes, 0, expected_size_after_write);
	/* 9. Before EOF-->After EOF */
	absolute_offset += (num_bytes+offset);
	expected_size_after_write += (offset-num_bytes);
	CU_ASSERT(expected_size_after_write == absolute_offset+num_bytes);
	FillSeekAndWriteParams(&params[8], XFS_SEEK_MODE_CUR,  offset, absolute_offset, num_bytes, 1, expected_size_after_write); 

	for (i=0; i<stages; i++)
	{
		prepare_aligned_buffer(aligned_buffer,factor*i);
		WriteInOffset(handle, &params[i].xRelativeOffset, aligned_buffer, params[i].NumBytes2Write, flags, params[i].SeekMode, 
			params[i].ShouldSeekFailedIfNotSupported, &params[i].xAbsoluteOffset);
		/* check current size */
		if (seek_after_eof_is_supported) {
			CheckFileSizeByHandle(handle, &params[i].xExpectedSize);
			CheckByRead(handle,&params[i].xAbsoluteOffset, params[i].NumBytes2Write, flags, factor*i);
		}
	}

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Validation after last stage (reopen the file) */
	if (seek_after_eof_is_supported) {
		if (do_mount_unmount) {
			UnmountMountAndCheckByRead(fileName, &params[stages-1].xAbsoluteOffset, params[stages-1].NumBytes2Write, flags, factor*(stages-1));
			CheckFileSize(fileName, &params[stages-1].xExpectedSize, flags); /* The expected size is the size after the last stage*/
		} else {
			/* open file, check size and read the written sectors */
			status = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | flags, 0 , &handle) ; 
			CU_ASSERT(status == XTVFS_SUCCEED); 
			
			CheckByRead(handle, &params[stages-1].xAbsoluteOffset, params[stages-1].NumBytes2Write, flags, factor*(stages-1));
			CheckFileSizeByHandle(handle, &params[stages-1].xExpectedSize);
			
			/* clean up */
			status = XTVFS_Close(handle); 
			CU_ASSERT(XTVFS_SUCCEED == status) ;
		}
	}

	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

}

/**
 @brief  Checks write to hole that was created in write After EOF on data and stream files.
 @return  Always 1
 @ingroup EOF_Tests
*/
/* 
	test: WriteToHoleTest

    Checks write to hole that was created in write After EOF.
	  1. create file (DATA or STREAM)
	  2. do write After EOF with offset of 2 clusters.
	  3. close the file.
	  4. open the file and write to the hole 5 sectors:
			a. at the start
			b. at the middle
			c. at the end
	  5. check file size and close it
	  6. remount - in Fusion - clean VFS cache so it will call us in read call
	  7. open file
	  8. check size
	  9. read and check written sectors.
	
	the test checks both stream and data files
	the test runs in all platforms.

*/
int WriteToHoleTest(void)
{
	WriteToHole("STREAM.STR", XFS_MODE_VFS, 3008);
	WriteToHole("DATA", 0, 64);

	return 1;
}

static void WriteToHole(char *fileName, int flags, int cluster_size)
{
	char		*aligned_buffer;
	XTVFSSTATUS status ; 
	xtvfsFile	handle ;
	int			i, num_bytes1, num_bytes2, offset; 
	long		tmp;
	XI64		xexpected_size;
	XI64		xoffset ;
	int			where_to[3], should_seek_fail_if_not_supported[3];
	int			seek_after_eof_is_supported = 1, factor = 25;

#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		seek_after_eof_is_supported = 0; 
	}
#endif

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	prepare_aligned_buffer(aligned_buffer, 0);

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	/* seek and write after EOF */
	num_bytes1 = 512;
	offset = 512 * (cluster_size * 2);

	XI64SetLong(&xoffset, 0, offset);
	WriteInOffset(handle, &xoffset, aligned_buffer, num_bytes1, flags, XFS_SEEK_MODE_SET, 1, &xoffset);

	/* write to the hole */
	num_bytes2 = 5 * 512;
	where_to[0] = 0; /* at the start */
	where_to[1] = 512 * (cluster_size - 2); /* at the middle */
	where_to[2] = 512 * (2*cluster_size - 5); /* at the end */

	/* When seek after EOF is not supported, we have 512 written bytes from the first seek and we'll override it and write num_bytes2 (= 5*512) 3 times*/
	should_seek_fail_if_not_supported[0] = 0;	/* So offset 0 is in the file after the first 512 bytes write*/
	should_seek_fail_if_not_supported[1] = 1;  /* Offset 512 * (cluster_size - 2) is after EOF, after 2 wrties*/
	should_seek_fail_if_not_supported[2] = 1;  /* Offset 2 * 512 * (cluster_size - 5) is after EOF, after 3 wrties*/
	
	for(i = 0; i < 3; i++){
		XI64SetLong(&xoffset, 0, where_to[i]);
		prepare_aligned_buffer(aligned_buffer,factor*i);
		WriteInOffset(handle, &xoffset, aligned_buffer, num_bytes2, flags, XFS_SEEK_MODE_SET, should_seek_fail_if_not_supported[i], &xoffset);
		if (seek_after_eof_is_supported) {
			CheckByRead(handle, &xoffset, num_bytes2, flags, factor*i);
		}
	}

	if (!seek_after_eof_is_supported) {
		/* If seek after EOF is not supported, we expect the size is only what we've wrote.*/
		XI64SetLong(&xexpected_size, 0, num_bytes2*3); 
	} else {
		/* The size is the hole + the numbytes that been written after the hole*/
		XI64SetLong(&xexpected_size, 0, offset + num_bytes1); 
	}
	/* check size */
	CheckFileSizeByHandle(handle, &xexpected_size);

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Validation */
	/* clean VFS cache so it will call us in read call */
#ifdef FUSION 
	MountUmount("/NDS"); 
#else
	status = XTVFS_UnMount("A:",0); 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	status = XTVFS_Mount("A:");
	CU_ASSERT(status == XTVFS_SUCCEED); 
#endif

	/* open file, check size and read the written sectors */
	status = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 

	CheckFileSizeByHandle(handle, &xexpected_size);
	
	if (seek_after_eof_is_supported) {
		for(i = 0; i < 3; i++){
			XI64SetLong(&xoffset, 0, where_to[i]);
			CheckByRead(handle, &xoffset, num_bytes2, flags, factor*i);
		}
	}
	/* clean up */
	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;
}

/*
	Test Seek with XFS_SEEK_MODE_CUR mode after "Seek after EOF"
	The first seek is XFS_SEEK_MODE_END + offset.
	The second seek is: 
	1.	XFS_SEEK_MODE_CUR  + small negative offset for stay after EOF.
	2.	XFS_SEEK_MODE_CUR  + medium negative offset for seek exactly to EOF
	3.	XFS_SEEK_MODE_CUR  + big negative offset for seek before EOF
	4.	XFS_SEEK_MODE_CUR  + positive offset for seek far after EOF
	We check here second seek only for XFS_SEEK_MODE_CUR since only in 
	this mode we look at the current seek_after_eof_fptr (in pc_file).
*/
static void SeekAfterSeek(char *fileName, int flags, int cluster_size)
{
	char*					aligned_buffer;
	XTVFSSTATUS 			status ; 
	xtvfsFile				handle ;
	int 					num_bytes , offset; 
	long					tmp, expected_size_after_write;
	XI64					xoffset;
	int 					seek_after_eof_is_supported = 1;
	int 					factor = 16, absolute_offset;
	SEEK_AND_WRITE_PARAMS	params[4];
	int 					i, stages = 4;
	
#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		seek_after_eof_is_supported = 0; 
	}
#endif

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	num_bytes = 5 * 512;
	offset = 512 * (cluster_size * 2 - 2);

	XI64SetLong(&xoffset, 0, offset);

	/*1. After EOF-->After EOF but closer to EOF:
	        0-->offset-->offset-512: Write num_bytes. Size after write: offset-512 + num_bytes*/
	absolute_offset = offset-512;
	expected_size_after_write = offset-512 + num_bytes;
	FillSeekAndWriteParams(&params[0], XFS_SEEK_MODE_CUR, -512, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 2. After EOF-->EOF 
		offset-512 + num_bytes-->+offset-->-offset (i.e. EOF): Write num_bytes. Size after write: offset-512 + num_bytes + num_bytes*/
	absolute_offset += num_bytes;/*+offset-offset */
	expected_size_after_write += num_bytes;
	FillSeekAndWriteParams(&params[1], XFS_SEEK_MODE_CUR, -offset, absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 3. After EOF -->before EOF 
	offset-512 + num_bytes + num_bytes-->+offset-->-offset-512 (i.e. Before EOF): Write num_bytes. Size after write:offset-512 + num_bytes + num_bytes - 512 + num_bytes*/
	absolute_offset += num_bytes/*+offset-offset*/-512;
	expected_size_after_write = absolute_offset+num_bytes;
	FillSeekAndWriteParams(&params[2], XFS_SEEK_MODE_CUR, (-1)*(offset+512), absolute_offset, num_bytes, 1, expected_size_after_write);
	/* 4. After EOF-->Far After EOF 
		offset-512 + num_bytes + num_bytes - 512 + num_bytes-->+offset-->+offset: Write num_bytes. Size after write:offset-512 + num_bytes + num_bytes - 512 + num_bytes + 2*offset + num_bytes*/
	absolute_offset += num_bytes+offset+offset;
	expected_size_after_write = absolute_offset+num_bytes;
	FillSeekAndWriteParams(&params[3], XFS_SEEK_MODE_CUR, offset, absolute_offset, num_bytes, 1, expected_size_after_write);

	for (i=0; i<stages; i++)
	{
		prepare_aligned_buffer(aligned_buffer,factor*i);
		/* first Seek after EOF */
		status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_END, 0);
		if (seek_after_eof_is_supported) {
			CU_ASSERT(XTVFS_SUCCEED == status) ;
		} else {
			CU_ASSERT(XTVFS_SUCCEED != status) ;
		}
		WriteInOffset(handle, &params[i].xRelativeOffset, aligned_buffer, params[i].NumBytes2Write, flags, params[i].SeekMode, 
			params[i].ShouldSeekFailedIfNotSupported, &params[i].xAbsoluteOffset);
		/* check current size */
		if (seek_after_eof_is_supported) {
			CheckFileSizeByHandle(handle, &params[i].xExpectedSize);
			CheckByRead(handle,&params[i].xAbsoluteOffset, params[i].NumBytes2Write, flags, factor*i);
		}
	}

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Validation after last stage (reopen the file) */
	if (seek_after_eof_is_supported) {
		UnmountMountAndCheckByRead(fileName, &params[stages-1].xAbsoluteOffset, params[stages-1].NumBytes2Write, flags, factor*(stages-1));
		CheckFileSize(fileName, &params[stages-1].xExpectedSize, flags); /* The expected size is the size after the last stage*/
	}

	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

}

/*
	This test validates that for file that been opened with appened mode, seek after EOF have no effect and writing is always in the end
*/
static void SeekAfterEOFFileAppendMode(char *fileName, int flags, int cluster_size)
{
	char		*aligned_buffer;
	XTVFSSTATUS status ; 
	xtvfsFile	handle ;
	int 		num_bytes , offset; 
	long		tmp;
	XI64		xexpected_size, xoffset ;
	int 		should_seek_fail_if_not_supported;
	int 		factor = 34;
	

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	prepare_aligned_buffer(aligned_buffer,factor);

	/* open file in append mode*/ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | XFS_MODE_APPEND | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	num_bytes = 5 * 512;
	offset = 512 * (cluster_size * 2 - 10);

	/* seek and write after EOF */
	should_seek_fail_if_not_supported = 1;
	XI64SetLong(&xoffset, 0, offset);
	WriteInOffset(handle, &xoffset, aligned_buffer, num_bytes, flags, XFS_SEEK_MODE_SET, should_seek_fail_if_not_supported, &xoffset);
	/* Although we seek after EOF and writing, ensure that no hole been allocated since it append mode, so the size is only what we've wrote  */
	XI64SetLong(&xexpected_size, 0, num_bytes);
	CheckFileSizeByHandle(handle, &xexpected_size);

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;
		
}

/*
	This test validates that read after seeking after EOF fails but the position stay after EOF 
	The test does: write -> seek after EOF -> read (EOF should be returned) -> write (should be written after EOF)
*/
static void SeekAfterEOFFileReadMode(char *fileName, int flags, int cluster_size)
{
	char		*aligned_buffer;
	XTVFSSTATUS status ; 
	xtvfsFile	handle ;
	int 		num_bytes , offset; 
	long		tmp;
	XI64		xexpected_size, xoffset, xactual_offset, xexpected_absolute_offset;
	int 		seek_after_eof_is_supported=1, num_written, num_bytes_been_read;
	int 		factor = 23;

#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		seek_after_eof_is_supported = 0; 
	}
#endif

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	prepare_aligned_buffer(aligned_buffer,factor);

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	num_bytes = 5 * 512;
	/* This checks seek after EOF when no new allocation is needed (i.e - seek to an allocated unread offset */
	offset = 512 * (cluster_size * 2 - 10);

	/* Write numbytes in the start of the file*/
	status = XTVFS_WriteEx(handle, aligned_buffer, num_bytes, &num_written);
	CU_ASSERT(num_bytes == num_written);
	XI64SetLong(&xexpected_size, 0, num_bytes);
	CheckFileSizeByHandle(handle, &xexpected_size);

	/* seek after EOF*/
	XI64SetLong(&xoffset, 0, offset);
	status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_END, &xactual_offset);
	if (!seek_after_eof_is_supported)
	{
		CU_ASSERT(status != 0);
	} else {
		CU_ASSERT(status == 0);
		XI64SetLong(&xexpected_absolute_offset, 0, num_bytes+offset);
		CU_ASSERT(XI64Equal(&xactual_offset, &xexpected_absolute_offset));
	}

	/* Try to read. Ensure XTVFS_E_EOF is returned*/
	status = XTVFS_ReadEx(handle, aligned_buffer, num_bytes, &num_bytes_been_read);
	if (!seek_after_eof_is_supported){
		CU_ASSERT(XTVFS_SUCCEED == status) ;
	}else {
		CU_ASSERT(XTVFS_E_EOF == status);
	}
		
	/* Write num_bytes without seek before, in order to check our position after read */
	prepare_aligned_buffer(aligned_buffer,2*factor);
	status = XTVFS_WriteEx(handle, aligned_buffer, num_bytes, &num_written);
	CU_ASSERT(num_bytes == num_written);
	if (!seek_after_eof_is_supported){
		/* if Seek after EOF is not supported, the expected size is only what we've wrote, without hole*/
		XI64SetLong(&xexpected_size, 0, num_bytes+num_bytes);
	}else{
		/* the expected size is what we've wrote nd the hole*/
		XI64SetLong(&xexpected_size, 0, num_bytes+offset+num_bytes);
	}
	CheckFileSizeByHandle(handle, &xexpected_size);

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Check the content of the last num_bytes we have wrote */
	if (!seek_after_eof_is_supported){
		XI64SetLong(&xoffset, 0, num_bytes);
	} else {
		XI64SetLong(&xoffset, 0, num_bytes+offset);
	}
	UnmountMountAndCheckByRead(fileName, &xoffset, num_bytes, flags, 2*factor);

	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

				
}

/* Check Seek after EOF on stream file that its head been cut (there is no cut for data file)
    The test does: Seek after EOF for 2 clusters -> write  5 sectors -> cut 1 cluster from the head
    				-> Seek after EOF for 2 clusters -> write  5 sectors  -> unmount + mount -> check by read the last writing*/
static void SeekAfterEOFWithCut(char *fileName, int flags, int cluster_size)
{
	char		*aligned_buffer;
	XTVFSSTATUS status ; 
	xtvfsFile	handle ;
	int 		num_bytes, num_bytes_to_cut, offset; 
	long		tmp;
	XI64		xexpected_size, xoffset, xexpected_offset;
	int 		should_seek_fail_if_not_supported;
	int 		factor = 45;
	
#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		return;
	}
#endif

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	prepare_aligned_buffer(aligned_buffer,factor);

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 
	
	num_bytes = 5 * 512;
	num_bytes_to_cut = cluster_size*512;
	offset = 512*2*cluster_size;
	XI64SetLong(&xoffset, 0, offset);

	
	/* seek and write after EOF*/
	should_seek_fail_if_not_supported = 1;
	WriteInOffset(handle, &xoffset, aligned_buffer, num_bytes, flags, XFS_SEEK_MODE_SET, should_seek_fail_if_not_supported, &xoffset);
	XI64SetLong(&xexpected_size, 0, offset+num_bytes);
	CheckFileSizeByHandle(handle, &xexpected_size);

	/* Cut the head */
	status = XTVFS_CutFromHead(handle, cluster_size);
	CU_ASSERT(status == XTVFS_SUCCEED); 
	

	/* seek and write after EOF */
	should_seek_fail_if_not_supported = 1;
	prepare_aligned_buffer(aligned_buffer,2*factor);
	XI64SetLong(&xexpected_offset, 0, offset+num_bytes+offset); /* Expected offset is absolute (including the area that been cut) */
	WriteInOffset(handle, &xoffset, aligned_buffer, num_bytes, flags, XFS_SEEK_MODE_END, should_seek_fail_if_not_supported, &xexpected_offset);
	XI64SetLong(&xexpected_size, 0, offset+num_bytes-num_bytes_to_cut+offset+num_bytes);
	CheckFileSizeByHandle(handle, &xexpected_size);

	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

	/* Check the content of the last num_bytes we have wrote.The offset is absolute, including the area that been cut */
	XI64SetLong(&xoffset, 0, offset+num_bytes+offset);
	UnmountMountAndCheckByRead(fileName, &xoffset, num_bytes, flags, 2*factor);

	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;
		
}

static void prepare_aligned_buffer(char *aligned_buffer, int factor)
{
	int 	i;
	
	/* init buffer */
	for(i = 0; i < 5; i++){
		aligned_buffer[i*512] = i + 1 + factor;
	}
}

static void WriteInOffset(xtvfsFile	handle, XI64* offset, char* buff_write, int num_bytes, int flags, XFS_SEEK_MODE seek_mode, int shouldSeekFailIfNotSupported, XI64 *pexpectedAbsoluteOffset)
{
	int num_written;
	XTVFSSTATUS status;
	int seek_after_eof_is_supported = 1;
	XI64 xactual_offset;

#ifndef FUSION 
	if (!(flags & XFS_MODE_VFS)) {
		/* For data file in MOR, seek after EOF is not supported.*/
		seek_after_eof_is_supported = 0; 
	}
#endif
	
	status = XTVFS_Seek(handle, offset, seek_mode, &xactual_offset);
	if (shouldSeekFailIfNotSupported && !seek_after_eof_is_supported)
	{
		CU_ASSERT(status != 0);
	} else {
		CU_ASSERT(status == 0);
		if (seek_after_eof_is_supported) {
			CU_ASSERT(XI64Equal(&xactual_offset, pexpectedAbsoluteOffset));
		}
	}
	
	status = XTVFS_WriteEx(handle, buff_write, num_bytes, &num_written);
	CU_ASSERT(num_bytes == num_written);
}

static void CheckFileSize(char *fileName, XI64* pexpectedSize, int flags)
{
	xtvfsFile	handle;
	XTVFSSTATUS status;

	/* open file, check size and read the written sectors */
	status = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 

	CheckFileSizeByHandle(handle, pexpectedSize);

	/* clean up */
	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

}

static void CheckFileSizeByHandle(xtvfsFile	handle, XI64* pexpectedSize)
{
	XTVFSSTATUS status;
	XI64		size;

	status = XTVFS_GetSize(handle, &size);
	CU_ASSERT (status == XTVFS_SUCCEED);
	CU_ASSERT(XI64Equal(&size, pexpectedSize));
}


static void UnmountMountAndCheckByRead(char *fileName, XI64* pseekOffset, int numBytesToRead, int flags, int factor)
{
	xtvfsFile	handle;
	XTVFSSTATUS status;

	/* clean VFS cache so it will call us in read call */
#ifdef FUSION 
	MountUmount("/NDS"); 
#else
	status = XTVFS_UnMount("A:",0); 
	CU_ASSERT(status == XTVFS_SUCCEED);	
	status = XTVFS_Mount("A:");
	CU_ASSERT(status == XTVFS_SUCCEED);	
#endif

	/* open file, check size and read the written sectors */
	status = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 

	CheckByRead(handle, pseekOffset, numBytesToRead, flags, factor);

	/* clean up */
	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;

}

/* Seek pseekOffset, Read numBytesToRead into buffer and verify that the first byte in each sector is equal to the one we wrote */
static void CheckByRead(xtvfsFile handle, XI64* pseekOffset, int numBytesToRead, int flags, int factor)
{
	XTVFSSTATUS status;
	int 		num_bytes_been_read = 0, i = 0;
	char		*aligned_buffer;
	long		tmp;

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	for(i = 0; i < 5; i++){
		aligned_buffer[i*512] = 0;
	}

	status = XTVFS_Seek(handle, pseekOffset, XFS_SEEK_MODE_SET, 0);
    CU_ASSERT(status == XTVFS_SUCCEED);
		
	num_bytes_been_read = XTVFS_Read(handle, aligned_buffer, numBytesToRead);
	CU_ASSERT(num_bytes_been_read == numBytesToRead);	
	for(i = 0; i < 5; i++){
		CU_ASSERT(aligned_buffer[i*512] == i + 1 + factor);
	}
}

static void FillSeekAndWriteParams(SEEK_AND_WRITE_PARAMS* pstruct2Fill, XFS_SEEK_MODE seekMode, int relativeOffset, 
				int absoluteOffset, int numBytes2Write, int shouldSeekFailedIfNotSupported, long expectedSize)
{
	XI64 zero;
	
	pstruct2Fill->SeekMode = seekMode;
	if (relativeOffset >= 0){
		XI64SetLong(&pstruct2Fill->xRelativeOffset, 0, relativeOffset);
	} else {
		/* sometime we need it negative*/ 		
		XI64SetLong(&zero,0,0);
		XI64SetLong(&pstruct2Fill->xRelativeOffset, 0, (-1)*relativeOffset);
		XI64Sub(&pstruct2Fill->xRelativeOffset,&zero,&pstruct2Fill->xRelativeOffset);
	}
	XI64SetLong(&pstruct2Fill->xAbsoluteOffset, 0, absoluteOffset);
	pstruct2Fill->NumBytes2Write = numBytes2Write;
	pstruct2Fill->ShouldSeekFailedIfNotSupported = shouldSeekFailedIfNotSupported;
	XI64SetLong(&pstruct2Fill->xExpectedSize, 0, expectedSize);
}


