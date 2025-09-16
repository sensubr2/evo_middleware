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
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define MAX_NUMBER 	200
#define	DELETED		100

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  testing creating and deleting of many directories
 @return  Always 1
 @ingroup General_Tests
*/
/*	steps:
	1. create MAX_NUMBER dirs
	2. delete DELETED dirs
	3. check that DELETED dirs were deleted by failure of XTVFS_GFirst
    4. check that MAX_NUMBER - DELETED directories weren't deleted
*/
int ManyRmDirTest(void)
{
	int i;
	char 				name[16], name2delete[16];
	XTVFSSTATUS			stat = 0;
	xtvfsStatusObject 	statobj;

	/* create MAX_NUMBER dirs */
	stat = XTVFS_MkDir("A");
	XDEBUG_ASSERT(!stat);
	for(i = 0; i < MAX_NUMBER; i++){
		sprintf(name, "A\\%d", i);
		stat = XTVFS_MkDir(name);
		XDEBUG_ASSERT(!stat);
	}

	stat = XTVFS_GFirst(&statobj, "A\\*");
	/* delete DELETED dirs */
	for(i = 0; (!stat) && (i < DELETED); i++){
		if(statobj.filename[0] == '.'){
			i--;
		} else {
			strcpy(name2delete, "A\\");
			strcat(name2delete, statobj.filename);
			stat = XTVFS_RmDir(name2delete);
			XDEBUG_ASSERT(!stat);
		}
		stat = XTVFS_GNext(&statobj);
	}
	XDEBUG_ASSERT(i == DELETED);
	stat = XTVFS_GDone(&statobj);

	/* check that DELETED dirs were deleted*/
	for(i = 0; (i < DELETED); i++){
		sprintf(name, "A\\%d", i);
		stat = XTVFS_GFirst(&statobj, name);
		XDEBUG_ASSERT(stat);
	}

	/* check that MAX_NUMBER - DELETED dirs weren't deleted*/
	for(; i < MAX_NUMBER; i++){
		sprintf(name, "A\\%d", i);
		stat = XTVFS_GFirst(&statobj, name);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_GDone(&statobj);
	}
	
	return 1 ; 
}


