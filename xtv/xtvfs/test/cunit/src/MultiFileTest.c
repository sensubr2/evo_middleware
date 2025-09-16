/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* project include files */
#include "xtvfsapi.h"
#include "TestXtvfs.h"

XDEBUG_DEFINE_FILE("MultiFileTest.c", XFS)
#define COUNT 2048
static char s_buf[COUNT];

/*===========================================================================*/
/**
 @brief  open, write and close COUNT(2048) files.
 @return  Always 1
 @ingroup General_Tests
*/
int MultiFileTest(void)
{
	XSTATUS stat;
	int			i, n;
	char		name[16]; 
	xtvfsFile	handle;
	for(i = 0; i < COUNT;i++){

		/* Step 1: Open file */
		sprintf(name, "FILE%d", i);
		stat = XTVFS_Open(name, XFS_MODE_CREATE | XFS_MODE_RDWR | XFS_MODE_TRUNCATE, 0, &handle);
		assert(!stat);

		/* Step 2: Write to the file */
		n = XTVFS_Write(handle, s_buf, i + 1, 0);
		assert(n == (i + 1));

		/* Step 3: Close the file */
		XTVFS_Close(handle);

		/* Step 3: Go to step 0 for ~2000 times */
	}

	/* Cleanup: Delete all files */
	for(i = 0; i < COUNT;i++){
		sprintf(name, "FILE%d", i);
		stat = XTVFS_Delete(name);
		assert(!stat);
	}
	return 1;
}

