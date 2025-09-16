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
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvfs.h"
#include "TestXtvfs.h" 
#include "format_auxiliaries.h" 

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define FILES_NUM 400
XDEBUG_DEFINE_FILE("MorMountPerformaceTest.c",XFS)

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

 /**
 @brief  Test how long it takes to do a mount operation (includes xtvfs_init).  
 		For Mor platform only. This test must run with release version
 @return  Always 1
 @ingroup General_Tests
*/
/*===========================================================================*/
 int MorMountPerformaceTest(void)
{
	XDEBUG_DEFINE_FUNC(MorMountPerformaceTest)

	XTVFSSTATUS		status;
	unsigned long start_time, end_time; 


    XDEBUG_LOW_REPORT_0(0U, " : started ");

	/* assuming init_tests_no_format was runing */
	/* Drive A: is binded.  */

	/* invalidate cache, so all data will be read from disk 
		command does not valid with old kernel.
		Use the  definition to identify new kernel which also chnaged the internal disk name */
#ifdef XTVSER_CONFIG_INTERNAL_DRIVE_DEVICE_NAME
	TSTAUX_invalidate_Linux_cache();
#endif
	start_time = XtvCurrentTime(); 
	status = XTVFS_Mount ("A:");
	end_time = XtvCurrentTime(); 
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	printf(" Mount time of drive A is %lu msec\n", end_time - start_time);

	XDEBUG_LOW_REPORT_0(0U, " finished ");

	return 1;
}

