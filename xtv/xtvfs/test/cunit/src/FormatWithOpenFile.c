/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: TruncateTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/

/*!
\feature Xtvfs_tests
\testtopic General
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("FormatWithOpenFile.c", XFS)

#define OVERHEAD	2

#define LOOPS_COUNT (MAX_EXTENTS_COUNT + OVERHEAD)
#define FILES_COUNT  2


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
\testscenario FormatWithOpenFile
Description: Format disk while there is an open file, reproduce of CQ 53575.
Note: Always return 1
*/
 int FormatWithOpenFile(void)
{
	XDEBUG_DEFINE_FUNC(FormatWithOpenFile)

	XSTATUS		stat;
	xtvfsFile	handle;
	xtvfsStatusObject  statobj;

    XDEBUG_LOW_REPORT_0(0U, " : FormatWithOpenFile started ");
	
	/*!
	\testcase - step 0
	Description: Create file inside a directory
	\trigger XTVFS_Open
	\result Status OK
	*/
	stat = XTVFS_MkDir("\\DIR1");
	assert(!stat);
	stat = XTVFS_Open("\\DIR1\\File1.str", XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE, 0, &handle);
	assert(!stat);

	/*!
	\testcase - step 1
	Description: Format the disk
	\trigger XTVFS_Format
	\result Status OK
	*/
	stat = XTVFS_Format("A:");
	assert(!stat);

	/*!
	\testcase - step 2
	Description: Try to open the file
	\trigger XTVFS_Open
	\result Status not OK
	*/
	stat = XTVFS_Open("\\DIR1\\File1.str", XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE, 0, &handle);
	assert(stat);


	return 1;
}


/*===========================================================================*/
 int FormatWithOpenFile_Ex(void)
/*!<
  \Description: FormatWithOpenFile reproduce of CQ 53575. 
  \Format disk while there is an open file over extended disk
  \Parameters: None.
  \Returns: 1 on success; 0 on error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FormatWithOpenFile_Ex)

	XSTATUS		stat;
	xtvfsFile	handle;
	xtvfsStatusObject  statobj;

    XDEBUG_LOW_REPORT_0(0U, " : FormatWithOpenFile_Ex started ");
	
	stat = XTVFS_MkDir("B:\\DIR2");
	stat = XTVFS_Open("B:\\DIR2\\MyTest1.str", XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE, 0, &handle);
	assert(!stat);
	stat = XTVFS_GFirst( &statobj, "*");
	while(!stat){
		stat = XTVFS_GNext(&statobj);
		assert(!strcmp(statobj.filename, statobj.lfname));
	}
	stat = XTVFS_GDone(&statobj);
	stat = XTVFS_Format("B:");
	stat = XTVFS_GFirst( &statobj, "*");
	assert(stat);


	return 1;
}
