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
#include "xtvdisk.h"
#include "xtvfs_test_support.h"
#include "extent.h"
#include "extmanager.h"
#include "ExtentClusterApi.h"
#include "PFR_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define TABLE_SIZE	(32 * 1024 / 8)
#define MIN_CLUSTER  2
#define MAX_CLUSTER ((XSECTOR)(1LU << 28))
#define COUNT  (TABLE_SIZE * 3)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
	extern const int g_StreamAllocationUnit;
	static const unsigned long sClusterDelta = (MAX_CLUSTER - MIN_CLUSTER)/COUNT;
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
static void Check(int handle, unsigned long clOffset)
{
	XSTATUS 		status;
	int 			currentExtent;
	unsigned long 	size, old_offset = 1, extent2be,
					size2be, extent_number, next_cl_number;
	unsigned long 	cl_start, cluster2be, residual;

	size = 2;
	status = ExtentClGet(handle, clOffset, &size, &currentExtent, &cl_start, &next_cl_number, -1);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	residual = (clOffset % 2);
	size2be = 2 - residual;
	CU_ASSERT_FATAL(size2be == size); 
	extent_number = clOffset/2;
	cluster2be = MIN_CLUSTER + (extent_number * sClusterDelta) + residual;
	CU_ASSERT_FATAL(cluster2be == cl_start); 
	extent2be = (extent_number )%(TABLE_SIZE - 1);
	CU_ASSERT_FATAL(extent2be == currentExtent); 
}
/**
 @brief   Test Cluster-based Extent File.  PC/MOR only (does bind&mount).
          Looks like an older verstion of ExtentOnlyTest().
 @return  Always 1
 @ingroup General_Tests
*/
int ExtentClusterTest()
{
	XSTATUS 		status;
	char* 			str_file_name="A.STR";
	int 			handle, i, j;
	unsigned long 	size, old_offset = 1, max_offset, new_offset, 
					cl_offset, cl_start;

	status = PFRAUX_Rebind(EXTENT_FILE_BASED_CLUSTER, 1);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	status = ExtentFileOpen(str_file_name, WFOF_Truncate, &handle, -1);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	size = 2;
	for(cl_start = MIN_CLUSTER, cl_offset = 0; 
		cl_start < MAX_CLUSTER; 
		cl_start += sClusterDelta, cl_offset += size)
	{
		status = ExtentClAdd(handle, cl_offset, cl_start, size, -1);
		CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	}
	max_offset = cl_offset;
	status = ExtentFileClose(handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	status = ExtentFileOpen(str_file_name, WFOF_ReadOnly, &handle, -1);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	for( cl_offset = 1; cl_offset < max_offset; cl_offset = new_offset){
		Check(handle, cl_offset);
		new_offset = cl_offset + old_offset; // Fibonacci
		old_offset = cl_offset;
	}

	for(i = 1; i < 3; i++){
		for (j = -2; j < 3; j++){
			cl_offset = (i * TABLE_SIZE) + j;
			Check(handle, cl_offset);
			cl_offset = ((3 - i) * TABLE_SIZE) - j;
			Check(handle, cl_offset);
		}
	}

	for(i = 0; i < 30; i++){
		cl_offset = rand() * (max_offset - 2LL)/RAND_MAX;
		Check(handle, cl_offset);
	}
	
	status = ExtentFileClose(handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);

	status = PFRAUX_Rebind(EXTENT_FILE_BASED_DISC, 1);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	return 1;
}

