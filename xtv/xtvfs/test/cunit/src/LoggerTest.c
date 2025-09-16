/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: A test for the Logger

  ===========================================================================
  VSS file:    $Workfile: LoggerTest.c $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 18/11/2008 17:42 $    
  
  \*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>
#include <string.h>

/* project include files */

#include "logger.h"
#include "FileDiskToMS.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("LoggerTest.c", XFS)


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief Tests the profiler, for PC environment only. 
 @return  Always 1
 @ingroup General_Tests
*/
int LoggerTest(void)
{
	XTVFSSTATUS stat ; 
	xtvfsFile handle ; 
	char buf[4] = {'e','l','a','d'};

	/* Step 0: Check the initialization mechanism. */

	stat = logger_init(500, 400) ;
	CU_ASSERT(XTVFS_SUCCEED != stat) ;

	stat = 	logger_start_logging() ; 	
	CU_ASSERT(XTVFS_SUCCEED != stat) ;

	stat = logger_stop_logging() ; 
	CU_ASSERT(XTVFS_SUCCEED != stat) ;

	stat = logger_flush_log_to_disk("log.csv");
	CU_ASSERT(XTVFS_SUCCEED != stat) ; 

	stat = logger_init(0, 4294967296-100) ;
	CU_ASSERT(XTVFS_SUCCEED != stat) ;

	/* Step 1: Initializes the profiler	*/
	stat = logger_init(0, 0x100000-1) ;
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	/* Step 2: perform a logging full loop */

	stat = XTVFS_Open("test.txt",XFS_MODE_RDWR | XFS_MODE_CREATE, NULL, &handle) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = 	logger_start_logging() ; 	
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	XTVFS_Write(handle, buf, 4,(XTVFS_Trans)-1);
	stat = logger_stop_logging() ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	stat = XTVFS_Close(handle) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = logger_flush_log_to_disk("log.csv");
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = ConvertXTVFSFileToMS("log.csv", "mslog.csv") ; 
	
	return 1;
}


