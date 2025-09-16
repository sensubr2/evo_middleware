/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: MSFiletoXTVFSTest.c $    $Revision: 1 $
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
#define BUFFER_SIZE 32768

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/**
 @brief  Tests the functions for test support for extracting a file 
		 from the xtvfs disk emulation to ms, and back. Defined for the PC only.  
 @return  Always 1
 @ingroup General_Tests
*/
int MSFiletoXTVFSTest(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle; 
	char			buffer[BUFFER_SIZE]; 
	int				bytesWritten, bytesRead, i, msStat;
	int				csv_handle; 

	
	stat = XTVFS_Open("str.str" ,XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, NULL, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	for (i = 0; i<10; i++)
	{
		buffer[i] = (char)i;
	}
	stat = XTVFS_WriteEx(handle, buffer, BUFFER_SIZE, &bytesWritten);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	XTVFS_Close(handle);
	//convert the file to MS
	stat = ConvertXTVFSFileToMS("str.str", "c:\\tp.txt");
	CU_ASSERT(stat == XTVFS_SUCCEED);

	for (i = 0; i<10; i++)
	{
		buffer[i] = (char)0;
	}
	
	//read the file in MS and see that its what we wrote
	stat = ConvertMSToXTVFSFile("c:\\tp.txt", "str1.str");
	CU_ASSERT(stat == XTVFS_SUCCEED);
	
	stat = XTVFS_Open("str1.str" ,XFS_MODE_RDWR | XFS_MODE_DFS | XFS_MODE_WRITE , NULL, &handle);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	stat = XTVFS_ReadEx(handle, &buffer, bytesWritten, &bytesRead);
	
	for (i=0; i<10; i++)
	{
		CU_ASSERT(buffer[i] == (char)i);
	}

	//convert the file back to xtvfs
	XTVFS_Close(handle);
	//read the file and see that it's correct
	return 1 ; 
}


