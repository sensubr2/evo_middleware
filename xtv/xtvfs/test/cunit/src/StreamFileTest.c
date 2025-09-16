/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamFileTest.c $    $Revision: 12 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("StreamFileTest.c", XFS)


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/
static char FILENAME[] = "Name.STR";

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int StreamFileTest(void);
int StreamFileTest1(char* fileName);
int MultipleStreamFileTest(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Checking the openning action of a stream file, with APPEND or TRUNCATE mode.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamFileTest(void)
{
	XDEBUG_DEFINE_FUNC(StreamFileTest)
    XTVFSSTATUS			stat;

	XDEBUG_LOW_REPORT_0(0U, "StreamFileTest started ");

	/* step 0:	1. Open new stream files (choose in code if with APPEND mode or with TRUNCATE mode)
				2. Close the handle to file. */
	stat = StreamFileTest1(FILENAME);
	stat = XTVFS_Delete (FILENAME);
	XDEBUG_ASSERT(!stat);

	XDEBUG_LOW_REPORT_0(0U, "StreamFileTest finished ");

	return (!stat);
}

/*---------------------------------------------------------------------------*/
int StreamFileTest1(char* fileName)
/*
  \Description: StreamFileTest :
   The testing procedure :
   1. Open new stream files (choose in code if with APPEND mode or with TRUNCATE mode)
   2. Close the handle to file.
  \Parameters: _in_ filename : name of a stream file.
  \Returns: Always 1.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			stat;
	xtvfsFile 			handle;

	stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	return 1;
}

/*===========================================================================*/
/**
 @brief  Testing a creation of multiple stream files in different
   sub-directories (simulate the STB recorded programs saving on disk).
 @return  Always 1
 @ingroup General_Tests
*/
int MultipleStreamFileTest(void)
/*   The testing procedure : do many times :
   1. Create sub-directories and files in 2 ways :
      a. Create first the sub-diredctory, then set CWD to it, and then create the file.
	  b. Create both sub-directory and file in one command from root.
   2. Validate the files and sub-directories were created successfully.
   3. Delete the files, also in 2 ways :
      a. Delete the files, and after that the sub-directory.
	  b. Delete the sub-directory and the files under it in one command.
   4. Validate that there isn't any access to the files or sub-directories after the deletion.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(MultipleStreamFileTest)
	static int outerCount = 10, innerCount =128;
	XTVFSSTATUS	stat;
	int			i, j, res = 1;
	char		buf[80];
	xtvfsFile 	handle;
	Nboolean	b_dir;

	XDEBUG_LOW_REPORT_0(0U, "MultipleStreamFileTest started ");

	stat = XTVFS_setCWD("\\");
	for(j = 0; j < outerCount; j++){
		for (i = 0; res && (i < innerCount); i++){
			/* Create sub-directory name = i loop counter */
			sprintf(buf, "%d",i);
			stat = XTVFS_MkDir(buf);
			XDEBUG_ASSERT(!stat);
			/* Validate the sub-directory was really created */
			stat = XFS_IsDir(buf, &b_dir);
			XDEBUG_ASSERT(!stat);
			XDEBUG_ASSERT(b_dir);
			if((i + j) & 1){
				/* (i+j) is odd */
				/* 1. Set CWD to sub-directory.
				   2. Create the file.
				   3. Set CWD to root.  */
				stat = XTVFS_setCWD(buf);
				XDEBUG_ASSERT(!stat);
				sprintf(buf, "%d.STR",i);
				res = StreamFileTest1(buf);
				stat = XFS_IsDir(buf, &b_dir);
				XDEBUG_ASSERT(!stat);
				XDEBUG_ASSERT(!b_dir);
				XTVFS_setCWD("\\");
			} else {
				/* (i+j) is even */
				/* Create both sub-directory & file from the root directory */
				sprintf(buf, "%d\\%d.STR",i,i);
				res = StreamFileTest1(buf);
				stat = XFS_IsDir(buf, &b_dir);
				XDEBUG_ASSERT(!stat);
				XDEBUG_ASSERT(!b_dir);
			}
		}
/*		dir("\\", "*");*/
		if(!res)
			return res;
		/* Delete : Do loops to delete :
		 1. Files with odd number name of file - delete them, and validate we can't
		     open them after the deletion.
		 2. Remove sub-directories. Sub-Directories with even numbered name will
		     delete with the files under them. Validate we can't set CWD to a deleted
			 sub-directory, and validate we can't open the files were deleted.    */
		for (i = 0; res && (i < innerCount); i++){
			if((i + j) & 1){
				sprintf(buf, "%d\\%d.STR",i,i);
				stat = XTVFS_Delete(buf);
				XDEBUG_ASSERT(!stat);
				stat = XTVFS_Open(buf, XFS_MODE_RDWR , 0, &handle);
				XDEBUG_ASSERT(stat);
			}
			sprintf(buf, "%d",i);
			stat = XTVFS_RmDir(buf);
			XDEBUG_ASSERT(!stat);
			stat = XTVFS_setCWD(buf);
			XDEBUG_ASSERT(stat);
			sprintf(buf, "%d\\%d.STR",i,i);
			stat = XTVFS_Open(buf, XFS_MODE_RDWR , 0, &handle);
			XDEBUG_ASSERT(stat);
		}
	XDEBUG_ERROR_1(0U, " MultipleStreamFileTest[%d] finished ", j);
	}

/*	dir ("\\","*");*/
	XDEBUG_LOW_REPORT_0(0U, "\nXTVFS_TestApp : MultipleStreamFileTest finished ");
	return res;
}
