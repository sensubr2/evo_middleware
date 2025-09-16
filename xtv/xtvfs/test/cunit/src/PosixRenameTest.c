/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: RenameTest.c $    $Revision: 7 $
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
XDEBUG_DEFINE_FILE("PosixRenameTest.c", XFS)

#define FILENAME	"Name.STR"

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	XI64	size;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int RenameTest(void);
static void Check(char* name);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
XTVFSSTATUS My_Rename(char *oldFileName,char *newFileName)
{
	XTVFSSTATUS 		stat, ret;
	Nboolean			b_dir;
	xtvfsStatusObject	statobj;

	
	stat = XTVFS_Rename(oldFileName, newFileName);
	XDEBUG_ASSERT(!stat);
	ret = XTVFS_GFirst(&statobj, oldFileName);
	XDEBUG_ASSERT(ret);
	ret = XFS_IsDir(oldFileName, &b_dir);
	XDEBUG_ASSERT (ret);
	return stat;
}

/*===========================================================================*/

/**
	@brief Testing XTVFS_Rename function on file and directory.
	@return Always return 1.
	@ingroup General_Tests
*/
int RenameTest()
/*   The testing procedure :
   1. Under root directory, we create 2 sub-directories : "old", "newest".
   2. Set CWD to "old" sub-directory.
   3. Create a stream file in the CWD. and write twice data to the file.
   4. Create a data file in the CWD, and write twice data to the file.
   5. Check validation of stream file (by reading the data from the file and check that this was the
	  data which was written to the file..
      Check validation of data file (by reading the data from the file and check that this was the
	  data which was written to the file.
   6. Do a loop (in order to check that the operation of rename is working well and consistently):
      a. Rename sub-directory name from "old" to "new".
	  b. Rename the 2 files.
	  c. Check we can get to files not only from their sub-directory (but from root directory as well).
	  d. Check the sub-directory "new" and its content (using internal routine "Check").
	  e. Check again the stream file and data file.
	  f. Rename (and move) the files from "new" sub-directory to "newest" sub-directory.
	  g. Create a new sub-directory named "old".
	  h. Rename (and move back) the files from "newest" sub-directory to "old" sub-directory.
	  i. Remove sub-directory "new".
   7. Close the files.
   8. Delete the files and the sub-directories.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RenameTest)
	xtvfsFile 		handle, handle1;
	XTVFSSTATUS		stat;
	int				buf1[2048], i, j, *buf;
	XI64			offset;
	XTVFSFileStatus info;
	Nboolean	    b_dir;

	/* Precondition: Alignment the buffers */
	i = (int)buf1;
	j = (i + 4095) & ~4095;
	buf = (int*)j;
	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : RenameTest started ");
	XI64SetLong(&offset, 0, 0);
	for(i = 0; i < 128; i++)
		buf[i] = i;

	/* Precondition: Create 2 sub-directories under root */
	XTVFS_setCWD("\\");
	stat = XTVFS_MkDir("old");
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_MkDir("newest");
	XDEBUG_ASSERT(!stat);

	/*Precondition: Set CWD to old */
	stat = XTVFS_setCWD("old");

	/* Step 0: Create a new (truncated) stream file	*/
	stat = XTVFS_Open("stream.str", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle1);
	XDEBUG_ASSERT(!stat);
	XTVFS_stat("stream.str", &info);
	XI64SetLong(&size, 0, info.st_blksize);

	/* Step 1: Write data to the file */
	stat = XTVFS_Write(handle1, (char *)buf, 4096, 0);
	XDEBUG_ASSERT(stat == 4096);

	/* Step 2: Create a new (truncated) data file */
	stat = XTVFS_Open("date.dat", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0, &handle);
	XDEBUG_ASSERT(!stat);

	/* Step 3: Write data to the file */
	stat = XTVFS_Write(handle, (char *)buf, 512, 0);
	XDEBUG_ASSERT(stat == 512);

	/* Step 4: Write additional data to both files */
	for(i = 0; i < 128; i++)
		buf[i] = 128 + i;
	stat = XTVFS_Write(handle, (char *)buf, 512, 0);
	XDEBUG_ASSERT(stat == 512);
	stat = XTVFS_Write(handle1, (char *)buf, 4096, 0);
	XDEBUG_ASSERT(stat == 4096);

	/* Step 5: Close the files */
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle1);
	XDEBUG_ASSERT(!stat);

	for(j = 0; j < 5; j++)
	{

		/* step 6: Change CWD to root "\\" */
		XTVFS_setCWD("\\");

		stat = My_Rename("old\\date.dat", "old\\date.da");
		XDEBUG_ASSERT(!stat);
		stat = My_Rename("old\\date.da", "old\\date.dat");
		XDEBUG_ASSERT(!stat);
		stat = My_Rename("old\\stream.str", "old\\str.str");
		XDEBUG_ASSERT(!stat);
		stat = My_Rename("old\\str.str", "old\\stream.str");
		XDEBUG_ASSERT(!stat);

		stat = My_Rename("old\\date.dat", "newest\\date.da");
		XDEBUG_ASSERT(!stat);
		stat = My_Rename("newest\\date.da", "old\\date.dat");
		XDEBUG_ASSERT(!stat);
		stat = My_Rename("old\\stream.str", "newest\\str.str");
		XDEBUG_ASSERT(!stat);
		stat = My_Rename("newest\\str.str", "old\\stream.str");
		XDEBUG_ASSERT(!stat);

		/* step 7: Rename sub-directory name "old to new"	*/
		stat = My_Rename("old", "new");
		XDEBUG_ASSERT(!stat);

		stat = My_Rename("new", "old");
		XDEBUG_ASSERT(!stat);
		/* step 9: Remove new sub-directory */
		stat = XTVFS_RmDir("\\new");
		XDEBUG_ASSERT(!stat);

		/* step 10: Go to step 6 for 400 times */
	}

	
	/* Cleanup: delete directories "old" and "new" */
	stat=XTVFS_RmDir ("\\old");
	XDEBUG_ASSERT(!stat);
	stat=XTVFS_RmDir ("\\newest");
	XDEBUG_ASSERT(!stat);

	XDEBUG_LOW_REPORT_0(0U, "XTVFS_TestApp : RenameTest finished ");
	return 1;
}


/*===========================================================================*/
static void Check(char* name)
/*
  \Description: Check :
  Check the files in the sub-directory :
   1. Check that the files are not in the root directory.
   2. Set CWD to the sub-directory, which its name is passing as an in parameter.
   3. Validate the 2 files are in this sub-directory (with their new name).
   4. Validate the stream file (by open it, and compare lba's).
   5. Validate the data file (by open it, and check its data content)
   6. Set CWD back to root.
  \Parameters: name - sub-directory name to check.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	int				buf1[2048], i, j, *buf;
	xtvfsFile 			handle;
	XTVFSFileStatus		info;
	XTVFSSTATUS			stat;
	XI64				offset;

	i = (int)buf1;
	j = (i + 4095) & ~4095;
	buf = (int*)j;
	/* before calling Check, the CWD is set to root */
	/* Check that the files are not in root. */
	XI64SetLong(&offset, 0, 0);
	stat = XTVFS_stat("STREAM.STR", &info);
	XDEBUG_ASSERT(stat);
	stat = XTVFS_stat("DATE.DAT", &info);
	XDEBUG_ASSERT(stat);
	/* Set CWD to the in paramter directory name */
	stat = XTVFS_setCWD(name);
	/* The 2 files should be there (with their new name */
	stat = XTVFS_stat("NEWSTR.STR", &info);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_stat("DATE.NEW", &info);
	XDEBUG_ASSERT(!stat);
    /* Open the stream file, and validate it by compare lba's */
	stat = XTVFS_Open("NEWSTR.STR", XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Read(handle, (char *)buf, 4096);
	XDEBUG_ASSERT(stat == 4096);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	for(i = 0; (i < 128) && (buf[i] == i); i++);
	XDEBUG_ASSERT(i == 128);
	/* Open the data file, and validate it by reading data and check it */
	stat = XTVFS_Open("DATE.NEW", XFS_MODE_RD_ONLY , 0, &handle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Read(handle, (char *)buf, 512);
	XDEBUG_ASSERT(stat == 512);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	for(i = 0; (i < 128) && (buf[i] == i); i++);
	XDEBUG_ASSERT(i == 128);
	/* Set CWD back to root */
	XTVFS_setCWD("\\");
}



