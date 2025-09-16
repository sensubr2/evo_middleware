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
#define BUFF_SIZE 512*3008*2+512

/*****************************************************************************\
  \Variables
\*****************************************************************************/
	static char s_buff[BUFF_SIZE];
	static char *s_buff_rw;
/*===========================================================================*/
/**
 @brief  Check the XTVFS_FreeRange function, free a chunk that includes a cluster
 		that was already freed.  Make sure you can read only from the clusters that
 		were not freed.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/* reclaim GC -
     in case of power cut in GC, the GC caller perform repeated GC to insure 
     all area to delete was deleted. the repeated GC indicator is that cur_numbytes = 0
     (while total_numbytes != 0). the GC is performed according to total offset and numbytes
 
     test steps:
     1. create file - open stream file and write 3 clusters 
     2. GC -  GC of the first cluster
     3. reclaim  GC - do GC of the first 2 clusters
     4. check 
     5. close and delete file 
*/
int ReclaimTest(void)
{
	xtvfsFile		handle;
	XTVFSSTATUS		stat;
	XI64			cur_offset;	
	XI64			cur_numbytes;
	XI64			total_offset;
	XI64			total_numbytes;
	XI64			expected_size, new_size;	
	long			tmp;
	int			    numbytes , i;
	
	tmp = (long)s_buff;
	s_buff_rw = s_buff + (512-(tmp%512));

	/* 1. create file - open stream file and write 2 clusters */
	stat = XTVFS_Open("STREM.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | 
					  XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ;
	for (i = 0 ; i < 3 ; i++){
		s_buff_rw[0] = i;
		stat = XTVFS_WriteEx(handle,s_buff_rw, 3008*512, &numbytes);
		CU_ASSERT_FATAL(!stat);
		CU_ASSERT_FATAL(numbytes == 3008*512);
	}

	/* 2.  GC of one cluster */
	XI64SetLong(&cur_offset, 0,0);
	total_offset = cur_offset;
	XI64SetLong(&total_numbytes, 0, 3008*512);
	cur_numbytes = total_numbytes;
	stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, 
						&total_offset, &total_numbytes);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ;
	XI64SetLong(&expected_size, 0, 2 * 3008*512);
	XTVFS_GetSize(handle, &new_size);
	CU_ASSERT_FATAL(XI64Equal(&expected_size, &new_size));
	
//	3. reclaim	GC - do GC of the first 2 clusters
	XI64ShiftL(&total_numbytes, &total_numbytes, 1);	
	XI64SetLong(&cur_numbytes, 0,0); /* repeated GC indicator */
	stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, 
						&total_offset, &total_numbytes);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ;
	XI64SetLong(&expected_size, 0, 3008*512);
	XTVFS_GetSize(handle, &new_size);
	CU_ASSERT_FATAL(XI64Equal(&expected_size, &new_size));
	for (i = 0 ; i < 3 ; i++){
		s_buff_rw[0] = 7;
		stat = XTVFS_Seek(handle,&total_offset,XFS_SEEK_MODE_SET, NULL);
		if(!stat){
			stat = XTVFS_ReadEx(handle,s_buff_rw, 3008*512, &numbytes);
		}
		if(i<2){
			CU_ASSERT_FATAL(stat);
		} else {
			CU_ASSERT_FATAL(!stat);
			CU_ASSERT_FATAL(numbytes == 3008*512);
			CU_ASSERT_FATAL(s_buff_rw[0] == 2);
		}
		XI64Add(&total_offset,&total_offset,&expected_size);
	}
	
	/* 4. close and delete file */
    stat = XTVFS_Close(handle);
    CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ;
	stat = XTVFS_Delete("STREM.STR");
    CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ;
	
	return 1 ; 
}
