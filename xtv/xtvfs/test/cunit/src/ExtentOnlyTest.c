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
#include "PFR_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define TABLE_SIZE	(32 * 1024 / 8)
#define MIN_CLUSTER  2
#define COUNT  (TABLE_SIZE * 3)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
static unsigned long s_MaxCluster; 
static unsigned long sClusterDelta;
static LPARTITION      *spLpart;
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
	unsigned long 	lba_offset, size, old_offset = 1, extent2be,
					size2be, extent_number, next_cl_number;
	unsigned long 	cl_start, cluster2be, residual;
	XSECTOR			lba_start, next_lba;

	/* Get pointer to Stream partition LPARTITION data structure */
	size = 2 * g_StreamAllocationUnit;
	lba_offset = clOffset * g_StreamAllocationUnit;
	status = ExtentGet(handle, lba_offset, &size, &currentExtent, &lba_start, &next_lba, -1);
	cl_start = pc_lba2cl(spLpart, lba_start);
	next_cl_number = pc_lba2cl(spLpart, next_lba);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	residual = (clOffset % 2);
	size2be = (2 - residual) * g_StreamAllocationUnit;
	CU_ASSERT_FATAL(size2be == size); 
	extent_number = clOffset/2;
	cluster2be = MIN_CLUSTER + (extent_number * sClusterDelta) + residual;
	CU_ASSERT_FATAL(cluster2be == cl_start); 
	extent2be = (extent_number )%(TABLE_SIZE - 1);
	CU_ASSERT_FATAL(extent2be == currentExtent); 
}
/**
 @brief   Test the Extent File.  PC/MOR only (does bind & mount).  
          But the bind & mount part is currently commented out, so run on Fusion too?
 @return  Always 1
 @ingroup General_Tests
*/
int ExtentOnlyTest()
{
	XSTATUS 		status;
	char* 			str_file_name="A.STR";
	int 			handle, i, j;
	unsigned long 	size, old_offset = 1, max_offset, new_offset, 
					lba_offset, cl_offset, cl_start;
	XSECTOR			lba_start;
	
//	status = PFRAUX_Rebind(EXTENT_FILE_BASED_CLUSTER, 1);
//	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	status = ExtentFileOpen(str_file_name, WFOF_Truncate, &handle, -1);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	spLpart = pc_prtno2prt(0, STREAM_PARTITION, TRUE);
	s_MaxCluster = spLpart->maxfindex;
	sClusterDelta = (s_MaxCluster - MIN_CLUSTER)/COUNT;
	size = 2 * g_StreamAllocationUnit;
	for(cl_start = MIN_CLUSTER, cl_offset = 0; 
		cl_start < s_MaxCluster; 
		cl_start += sClusterDelta, cl_offset += 2)
	{
		lba_offset = cl_offset * g_StreamAllocationUnit;
		lba_start = pc_cl2lba( spLpart, cl_start);
		status = ExtentAdd(handle, lba_offset, lba_start, size, -1);
		CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	}
	max_offset = cl_offset - 2;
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

//	status = PFRAUX_Rebind(EXTENT_FILE_BASED_DISC, 1);
//	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	return 1;
}
