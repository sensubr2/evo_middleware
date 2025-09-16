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

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char	s_buf[1024];

/*===========================================================================*/
/**
 @brief  Testing inode deleting after rmdir (see CQ 1070593), 
 			testing rename of file (see CQ 1072221).  For Fusion only.
 @return  Always 1
 @ingroup General_Tests
*/
/*  Description: 
1.	testing inode deleting after rmdir (see CQ 1070593)
	if vfs inode is not properly deleted and we create new file,
	xtvfs_write_inode function (that is trigged by sync)
	might cause data overwrite (zero fsize of the file).
	
2.   testing rename of file (see CQ 1072221).
      if pinfo is not updated in xtvfs_rename,
      xtvfs_write_inode function (that is trigged by linux)
      will fail when comparing pinfo and finode. (the compare was added in CQ 1070593) 
	
    test steps:
    1. mk dir and remove it
    2. create file and write to it
    3. check expected size
    4. rename file  (for CQ 1072221).
    5. do sync so linux will trigger xtvfs_write_inode
    6. open file and check file size is ok
*/
int RmDirInodeDelTest(void)
{
	XTVFSSTATUS 	status;
	xtvfsFile		handle;
    char 			file_name1[] = "stream1.str";
	 char 			file_name2[] = "stream2.str";
	int			    numbytes;
	char			*pbuff;
	XI64 			size, expected_size;

	XTVFS_Delete(file_name1);
	XTVFS_Delete(file_name2);/* insure we create new file at the same entry of the dir 
	                                             so they both will have same inode number */

	/* 1. mk dir and remove it */
	status = XTVFS_MkDir("dir1");
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = XTVFS_RmDir("dir1");
	CU_ASSERT(status == XTVFS_SUCCEED);

	/* 2. create file and write to it */
	status = XTVFS_Open(file_name1, XFS_MODE_RDWR | XFS_MODE_CREATE | 
					  XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(status == XTVFS_SUCCEED);
	pbuff  =(char*)((((long)s_buf + 511)/512)*512);
	status = XTVFS_WriteEx(handle, pbuff, 512, &numbytes);
	CU_ASSERT(numbytes == 512);

	/* 3. check expected size */
	XI64SetLong(&expected_size, 0, 512);
	XTVFS_GetSize(handle, &size);
	CU_ASSERT(XI64Equal(&expected_size, &size));
	status = XTVFS_Close(handle);
	CU_ASSERT(status == XTVFS_SUCCEED);

	/*  4. rename file (for CQ 1072221). */
	status = XTVFS_Rename(file_name1, file_name2);
	CU_ASSERT(status == XTVFS_SUCCEED);

	/* 5. trigger xtvfs_write_inode  */
	printf("sync\n");
	system("sync");
	
	/* 6. open file and check file size is ok */
	status = XTVFS_Open(file_name2, XFS_MODE_RDWR | XFS_MODE_APPEND | 
						 XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(status == XTVFS_SUCCEED);
	
	XTVFS_GetSize(handle, &size);
	CU_ASSERT(XI64Equal(&expected_size, &size));

	status = XTVFS_Close(handle);
	CU_ASSERT(status == XTVFS_SUCCEED);
	
	/* clean up */
	status = XTVFS_Delete(file_name2);
	CU_ASSERT(status == XTVFS_SUCCEED);	
	
	return 1 ; 
}

