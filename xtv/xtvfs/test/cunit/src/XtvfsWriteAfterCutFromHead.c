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
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char buffer[130000]; 
static char* buf;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int AllocateTwoClusters(xtvfsFile handle) ;
int AllocatePartialBeforeCut(xtvfsFile handle) ;
int AllocatePartialAfterCutBeforeClose(xtvfsFile handle) ;
void SetValuesForFreeRange(XI64 *zero,XI64 *five_clusters, XI64 *zero_total, XI64 *five_clusters_total);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Test Xtvfs Write After Cut From Head.
 @return  Always 1
 @ingroup General_Tests
*/
/*  Description: 
	1. Write 40 clusters
	2. write a partial cluster
	3. cut from head with another handle.
	4. Continue writing with the original handle
*/
int TestXtvfsWriteAfterCutFromHead(void)
{
	XTVFSSTATUS stat ; 
	xtvfsFile handle ; 
	xtvfsFile handle_two ; 
	int i, numBytes ; 
	XI64 zero,five_clusters, zero_total,five_clusters_total; 
	int num = (((long)buffer + 511)/512)*512;

	buf = (char *)num;
	stat = XTVFS_Open("FILO.STR", XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING | XFS_MODE_TRUNCATE | XFS_MODE_CREATE, 0 , &handle) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	for (i = 0 ; i < 20 ; ++i) {
		numBytes = AllocateTwoClusters(handle); 
		CU_ASSERT(numBytes > 0);
	}

	numBytes = AllocatePartialBeforeCut(handle); 
	CU_ASSERT(numBytes > 0);

	stat = XTVFS_Open("FILO.STR", XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING, 0 , &handle_two) ; 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ;

	SetValuesForFreeRange(&zero,&five_clusters, &zero_total,&five_clusters_total); 

	stat = XTVFS_FreeRange(handle_two, &zero,&five_clusters,&zero_total,&five_clusters_total) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	numBytes = AllocatePartialAfterCutBeforeClose(handle);
	CU_ASSERT(numBytes > 0); 

	stat = XTVFS_Close(handle_two); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	for (i = 0 ; i < 20 ; ++i) {
		numBytes = AllocateTwoClusters(handle);
		CU_ASSERT(numBytes > 0);
	}

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	/* clean up */
	stat = XTVFS_Delete("FILO.STR"); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	return 1 ; 
}

int AllocateTwoClusters(xtvfsFile handle) 
{
	int bytesWritten;
	int i ; 

	for (i = 0 ; i < 24; ++i) {
		XTVFS_WriteEx(handle, buf, 96256,&bytesWritten) ; 
		CU_ASSERT(bytesWritten > 0);
	}

	for (i = 0 ; i < 8; ++i) {
		XTVFS_WriteEx(handle, buf, 72192,&bytesWritten) ; 
		CU_ASSERT(bytesWritten > 0);
	}

	for (i = 0 ; i < 2; ++i) {
		XTVFS_WriteEx(handle, buf, 120320,&bytesWritten) ; 
		CU_ASSERT(bytesWritten > 0);
	}
	
	return bytesWritten;
}



int AllocatePartialBeforeCut(xtvfsFile handle) 
{
	int bytesWritten;
	int i ; 

	for (i = 0 ; i < 8; ++i) {
		bytesWritten  = XTVFS_Write(handle, buf, 96256,-1) ; 
		CU_ASSERT(bytesWritten > 0);
	}
	for (i = 0 ; i < 5; ++i) {
		bytesWritten  = XTVFS_Write(handle, buf, 72192,-1) ; 
		CU_ASSERT(bytesWritten > 0);
	}
	for (i = 0 ; i < 2; ++i) {
		bytesWritten  = XTVFS_Write(handle, buf, 120320,-1) ; 
		CU_ASSERT(bytesWritten > 0);
	}
	return bytesWritten;
}


int AllocatePartialAfterCutBeforeClose(xtvfsFile handle) 
{
	int bytesWritten;
	int i ; 
	int j ; 
	XI64 zero,pos,temp ; 

	XI64SetLong(&zero,0,0); 

	for (j = 0 ; j<96256; ++j) {
		buf[j] = ((j) % 128) ; 
	}

	XTVFS_Seek(handle, &zero, XFS_SEEK_MODE_END, &pos);
	bytesWritten  = XTVFS_Write(handle, buf, 96256,-1) ; 
	CU_ASSERT(bytesWritten > 0);

	for (j = 0 ; j<96256; ++j) {
		buf[j] = ((j+7) % 128) ; 
	}
	
	bytesWritten  = XTVFS_Write(handle, buf, 96256,-1) ; 
	CU_ASSERT(bytesWritten > 0);
	XTVFS_Seek(handle, &pos, XFS_SEEK_MODE_SET, &temp);
	XTVFS_Read(handle, buf,96256); 
	for (j = 0 ; j<96256; ++j) {
		CU_ASSERT_FATAL(buf[j] == (j) % 128) ; 
	}


	XTVFS_Seek(handle, &zero, XFS_SEEK_MODE_END, &pos);

	bytesWritten  = XTVFS_Write(handle, buf, 96256,-1) ; 
	CU_ASSERT(bytesWritten > 0);
	bytesWritten  = XTVFS_Write(handle, buf, 96256,-1) ; 
	CU_ASSERT(bytesWritten > 0);

	for (i = 0 ; i < 2; ++i) {
		bytesWritten  = XTVFS_Write(handle, buf, 72192,-1) ; 
		CU_ASSERT(bytesWritten > 0);
	}

	for (i = 0 ; i < 1; ++i) {
		bytesWritten  = XTVFS_Write(handle, buf, 120320,-1) ; 
		CU_ASSERT(bytesWritten > 0);
	}
	return bytesWritten;
}

void SetValuesForFreeRange(XI64 *zero,XI64 *five_clusters, XI64 *zero_total, XI64 *five_clusters_total)
{
	XI64SetLong(zero,0,0); 
	XI64SetLong(zero_total,0,0); 
	XI64SetLong(five_clusters,0,5*3008*512); 
	XI64SetLong(five_clusters_total,0,5*3008*512); 
}
