/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: NoDiskInitTest.c $    $Revision: 1 $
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


/*===========================================================================*/
/**
 @brief  In OTV when the STB is rebooted in diskless mode the mount fails
			 but still InitialiseFsMap is called. InitialiseFsMap calls
			 eventually to XTVFS_GetXtvfsInitDuration. This function should not
			 crash even if mount has failed. 
			 See CQMSCQ532846: CLONE of 530564: (Case 3894) STU Without HDD won't Boot Up
			 for further details.  In not-Fusion section of xtvfs_tests_all.h - not
			 sure why that is.
 @return  Always 1
 @ingroup General_Tests
*/
int NoDiskInitTest(void)
{	
	XTVFSSTATUS stat;
	XULONG		duration = 0;

	stat = XTVFS_InitOnly();
	CU_ASSERT(stat == XTVFS_SUCCEED); 
	duration = XTVFS_GetXtvfsInitDuration ("A:");
	CU_ASSERT(duration > 0) ; 
	XtvFsUnInit();
	return 1 ; 
}


