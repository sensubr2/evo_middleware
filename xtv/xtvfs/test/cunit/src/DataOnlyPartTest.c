/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  Copyright © 2014 - 2014 by Cisco Systems, Inc. All rights reserved.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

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
 @brief  Does open_file/close_file/make_directory, after init of Connection Manager
 		 All under #ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
 		 Test for the PC only.
 @return  Always 1
 @ingroup General_Tests
*/
int DataOnlyPartTest(void)
{
	XTVFSSTATUS stat ; 
	xtvfsFile handle ; 

	XTVFS_InitOnly(); 

#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	stat = XMW_CONMGR_Init() ;
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Open("B:\\A.AAA", XFS_MODE_RDWR | XFS_MODE_CREATE, 0, &handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Close(handle) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_MkDir("B:\\RRR") ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
#endif

	return 1 ; 
}


