/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: OpenConcurrentStreamFiles.c $    $Revision: 3 $
  VSS last change:    $Author: Obeneliy $    $Date: 29/09/03 12:16 $    $Modtime: 29/09/03 12:15 $
  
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
XDEBUG_DEFINE_FILE("OpenConcStreamFiles.c", XFS)

/* Just a big number, the real number should be less */
#define MAX_OPENED 40

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Check that the XTVFS limit on number of open stream files in a given
 		time is observed correctly.
 @return  Always 1
 @ingroup General_Tests
*/
int OpenConcurrentStreamFiles(void)
/* The testing procedure :
   1. Open MAX_OPENED new (truncated) stream files.
   2. A trial to open an additional file should fail.
 *---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	stat;
	xtvfsFile 	handle[MAX_OPENED + 1];
	int			i = 0, max_opened_streams;
	char		name[30];


#ifndef FUSION 
	max_opened_streams = GetMaxOpenedStreams();
#else
	max_opened_streams = 19;
	XDBG_Printf("OpenConcurrentStreamFiles: a hack for fusion, using hard coded %d open files\n", max_opened_streams);

#endif
	if(max_opened_streams > MAX_OPENED){
		XDBG_Printf("OpenConcurrentStreamFiles max_opened_streams =%d > MAX_OPENED=%d !!!!!\n",
			max_opened_streams, MAX_OPENED);
		assert(max_opened_streams <= MAX_OPENED);
	}
    /* Open MAX_OPENED new (truncated) stream files (named file0.str, file1.str, .. file<MAX_OPENED-1>.str */
	for(i = 0; i < max_opened_streams; i++){
		sprintf(name, "file%d.str", i);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[i]);
		assert(!stat);
	}
	sprintf(name, "file%d.str", i);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle[i]);
	assert(stat != XTVFS_SUCCEED);

    /* loop to close handles of files */
	for(i = 0; i < max_opened_streams; i++){
		sprintf(name, "file%d.str", i);
		stat = XTVFS_Close(handle[i]);
		assert(!stat);
		stat = XTVFS_Delete(name);
		assert(!stat);
	}

	return 1;
}

