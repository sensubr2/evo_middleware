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
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("MultiDirTest.c", XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
//#define COUNT 2048
#define COUNT 20

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*---------------------------------------------------------------------------*/
/**
 @brief  Create 2048 directories and delete them.
 @return  Always 1
 @ingroup General_Tests
*/
int MultiDirTest(void)
{
	XSTATUS stat;
	int i;
	char name[16], root[] = "\\"; 
	XTVFSFileStatus info;

	/* step 1: make count(2048) number of directories */
	for(i = 0; i < COUNT;i++){
		sprintf(name, "dir%d", i);
		stat = XTVFS_MkDir(name);
		assert(!stat);
	}
	/* Step 2: Delete count(2048) number of directories */
	for(i = 0; i < COUNT;i++){
		sprintf(name, "dir%d", i);
		stat = XTVFS_RmDir(name);
		assert(!stat);
	}
	return 1;
}

