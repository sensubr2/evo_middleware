/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DataOnlyExtensiveTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/

/*!
 feature Xtvfs_tests
 testtopic General
*/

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
#include "msd_high.h"
#include "format_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define DEVICE_NAME_BUFFER_SIZE 20   
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void FormatAsDifferentType(XPARTITON_TYPE partition_type, char	*device_name);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
#define BUFFER_SIZE 512
/*!
  @brief testing a data only partition on an emulated disk for different scenarios.
  		Not for Fusion.
  @return Always 1
  @ingroup General_Tests
*/
/*
\testscenario DataOnlyExtensiveTest
      This is for testing a data only partition on an emulated disk for different scenarios:
          1. mounting a not formated disk
          2. formating disk as Data Only
          3. writing a file to data partition of type *.str
          4. mounting a data only disk that is already formated
          5. reading a file from a mounted data only partition
  
Note: Return always 1
*/
int DataOnlyExtensiveTest(void)
{
	XTVFSSTATUS stat = XTVFS_ERROR ;
	int 		handle, i;
	int			bytesWritten, bytesRead;
	char 		buffer[512];
	char		device_name_buffer[DEVICE_NAME_BUFFER_SIZE]; 

	MSD_HIGH_GetInternalDeviceName(device_name_buffer, DEVICE_NAME_BUFFER_SIZE); 

	TSTAUX_init_buffers();

	stat = XTVFS_UnMount("A:",0); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat); 

	/* make sure disk is not formatted */
	TSTAUX_wipe_sectors(device_name_buffer, 0, 128);
	stat = XTVFS_Mount("A:");
	/*Since A was not formatted, Mount should fail*/
	CU_ASSERT(stat != XTVFS_SUCCEED);	

	/* format the partition as Data Only */
	FormatAsDifferentType(E_XPARTITION_TYPE_DATA_ONLY, device_name_buffer);

	/*open & write to file*/
	stat = XTVFS_Open("STR.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0,  &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	for (i = 0; i<10; i++)
	{
		buffer[i] = (char)i;
	}
	/*we are writing, but later on we will want to see that it will be overwritten*/
	stat = XTVFS_WriteEx(handle, buffer, BUFFER_SIZE, &bytesWritten);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_Close(handle);
	
	stat = XTVFS_Open("STR.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0,  &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_WriteEx(handle, buffer, BUFFER_SIZE, &bytesWritten);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	/*unmount and mount partition*/
	stat = XTVFS_UnMount("A:", 1);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_UnBind("A:");
	CU_ASSERT(stat == XTVFS_SUCCEED);

	
	stat =TSTAUX_Rebind_format_by_config(WITH_NO_FORMAT);
	
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	stat = XTVFS_Open("STR.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0,  &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/*confirm data*/
	stat = XTVFS_ReadEx(handle, buffer, bytesWritten, &bytesRead);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	for (i = 0; i<10; i++)
	{
		CU_ASSERT(buffer[i] == (char)i);
		buffer[i] = (char)i;
	}
	stat = XTVFS_Close(handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	/* format the partition as regular partition - for letting other tests run */
	stat = XTVFS_UnMount("A:", 1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	FormatAsDifferentType(E_XPARTITION_TYPE_STREAM_AND_DATA, device_name_buffer);

	return 1 ; 
}

static void FormatAsDifferentType(XPARTITON_TYPE partition_type, char	*device_name) 
{
	XTVFSSTATUS stat = XTVFS_ERROR ;
	int handle, i;

	stat = XTVFS_UnBind ("A:");
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat); 


	stat = XTVFS_SetPpartInfoPartitionType(handle, partition_type); //should some how be able to use macro instead of 1
	stat =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT(stat == XTVFS_SUCCEED);

}
