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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEVICE_NAME_BUFFER_SIZE 20   

/*===========================================================================*/
/**
 @brief  Do Init without bind and mount and ensure the disk status is uninitalised.
 		No test can run before this test nor after it, don't call init_tests before it.
 		 For PC/MOR only.
 @return  Always 1
 @ingroup General_Tests
*/
/* PLEASE NOTE:
	1. This test is standalone: No test can run before this test nor after it.
	2. Do not call this test after init_tests
	3. The disk_file should be not formated or not be exist when running this test
	4. No other tests can be run after this test since the Format will fail after this test.
*/
int InitWithoutBindAndMountTest(void)
{
	XTVFSSTATUS stat ;
	char		device_name_buffer[DEVICE_NAME_BUFFER_SIZE]; 

	/* Ensure that FS is not initalised yet.*/
	CU_ASSERT(!XtvFsInitialised()) ; 

	/* Do Init. The bind and mount should fail since the disk is not formatted. 
	    The status should be uninitialised */
	stat = XTVFS_Init();
	CU_ASSERT(stat) ; 
	CU_ASSERT(!XtvFsInitialised()) ; 

	MSD_HIGH_GetInternalDeviceName(device_name_buffer, DEVICE_NAME_BUFFER_SIZE); 
	stat = XTVFS_Bind(device_name_buffer,device_name_buffer,"A:", -1);
	CU_ASSERT(stat) ; 
	CU_ASSERT(!XtvFsInitialised()) ; 

	return 1 ; 
}


