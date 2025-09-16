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
#include "../../test_support/xtvfs_internal_test_support.h"
#include <sys/time.h>

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define ONE_GIGA (1024UL * 1024UL *1024UL)

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char buff[6 * 512];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void FormatAndFragTheDisk(void);
inline void TimevalSubtract(struct timeval *x, struct timeval *y, time_t *sec_diff,  suseconds_t* usec_diff);
static void WriteAfterEOF(char *fileName, int flags, unsigned long hole_size_in_bytes);
static void ReadAndCheck(xtvfsFile handle, XI64* pseekOffset, int numBytesToRead, int flags);
/*===========================================================================*/
/**
 @brief  This test prints time stats for how long it takes to write when the disk
 		is 98% full and very fragmented.  For Fusion.
 @return  Always 1
 @ingroup EOF_Tests 
*/
/*
Create 2 stream files and 1 data files, seek after EOF, write and check size and content by read.
Measure the write operation and prints the results.
The tests fragment the disk for testing a worst case.
The stream files sizes: 2G and 1G
The data file size: 50K
*/
int SeekAfterEOFPerformanceTest(void)
{
	XTVFSSTATUS 	status ; 
	char 			*PpartPath = "A:";

	FormatAndFragTheDisk();
	
	WriteAfterEOF("STREAM2.STR", XFS_MODE_VFS, 2*ONE_GIGA);
	WriteAfterEOF("STREAM1.STR", XFS_MODE_VFS, ONE_GIGA);
#ifdef FUSION 
	/* Seek after EOF for data file is supported only for fusion*/
 	WriteAfterEOF("DATA", 0, 50*1024); /* 50K */
#endif

	/* Leave a formatted disk after us */
	status = XTVFS_Format(PpartPath);
	CU_ASSERT(XTVFS_SUCCEED == status);

	return 1 ; 
}

/*
	format the disk
	fill 98% of the disk
	frag the remaining 2% with 33% density
*/
static void FormatAndFragTheDisk(void)
{
	char 			*PpartPath = "A:";
	XTVFSSTATUS 	status ; 
	int				percentFilled = 98;
	int				allocOrder = RANDOM;

	/* For non fusion, we can format the disk here, before fragment it*/
	status = XTVFS_Format(PpartPath);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
	status = XITS_FillFragPartition(PpartPath, percentFilled , 33, allocOrder);
	CU_ASSERT(XTVFS_SUCCEED == status);
	
}

static void WriteAfterEOF(char *fileName, int flags, unsigned long hole_size_in_bytes)
{
	XTVFSSTATUS 	status ; 
	xtvfsFile		handle ;
	int 			num_bytes, num_written, i;
	XI64			xoffset, xactual_offset, xexpected_size, xsize;
	long			tmp;
	char			*aligned_buffer;
	struct timeval 	tvStart, tvEnd;
	time_t			sec_diff = 0;
	suseconds_t 	usec_diff;

	
	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	for(i = 0; i < 5; i++){
		aligned_buffer[i*512] = i + 1 ;
	}

	/* open file */ 
	status = XTVFS_Open( fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | flags, 0 , &handle) ; 
	CU_ASSERT(status == XTVFS_SUCCEED); 

	num_bytes = 5 * 512;
	XI64SetLong(&xoffset, 0, hole_size_in_bytes);

	/* Seek to offset */
	status = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, &xactual_offset);
	CU_ASSERT(status == 0);
	CU_ASSERT(XI64Equal(&xactual_offset, &xoffset));

	/* Take time before write*/
	if (gettimeofday(&tvStart, NULL)){		
		printf("gettimeofday before writing failed\n");	
	}

	/* Write after EOF - should allocate the hole */	
	status = XTVFS_WriteEx(handle, aligned_buffer, num_bytes, &num_written);
	CU_ASSERT(status == XTVFS_SUCCEED);	
	CU_ASSERT(num_bytes == num_written);	

	/* Take time after write*/
	if (gettimeofday(&tvEnd, NULL)) {		
		printf("\ngettimeofday after writing failed\n");	
	}	

	/* Calculate and prints duration */
	TimevalSubtract(&tvEnd, &tvStart, &sec_diff, &usec_diff);
	printf("\nfile size is %lu\n", hole_size_in_bytes);	
	printf("----%s: Allocating %lu bytes [=~%luG, %luMB, %luK] tooks %lu sec and %lu usec\n", 
		fileName, hole_size_in_bytes, hole_size_in_bytes/(1024*1024*1024), hole_size_in_bytes/(1024*1024), hole_size_in_bytes/(1024), sec_diff, usec_diff); 	

	/* Checking size and content*/
	XI64SetLong(&xexpected_size, 0, hole_size_in_bytes + num_bytes);	
	status = XTVFS_GetSize(handle, &xsize);
	CU_ASSERT (status == XTVFS_SUCCEED);
	CU_ASSERT(XI64Equal(&xsize, &xexpected_size));
	ReadAndCheck(handle, &xoffset, num_bytes, flags);

	/* clean up */
	status = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;
	
	status = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == status) ;
	
	/* Wait for deletion task in order to not influence the next case */
	WaitFreeSpaceTaskEnd("A:");
	
}

inline void TimevalSubtract(struct timeval *x, struct timeval *y, time_t *sec_diff, suseconds_t* usec_diff)
{
	if (x->tv_usec < y->tv_usec) {
		x->tv_sec--;
		x->tv_usec += 1000000;
	}

	*sec_diff = x->tv_sec - y->tv_sec;
	*usec_diff = x->tv_usec - y->tv_usec;
}

/* Seek pseekOffset, Read numBytesToRead into buffer and verify that the first byte in each sector is equal to the one we wrote */
static void ReadAndCheck(xtvfsFile handle, XI64* pseekOffset, int numBytesToRead, int flags)
{
	XTVFSSTATUS status;
	int 		num_bytes_been_read = 0, i = 0;
	char		*aligned_buffer;
	long		tmp;

	/* init buffer */
	tmp = (long)buff;
	aligned_buffer = buff + (512-(tmp%512));
	for(i = 0; i < 5; i++){
		aligned_buffer[i*512] = 0;
	}

	status = XTVFS_Seek(handle, pseekOffset, XFS_SEEK_MODE_SET, 0);
    CU_ASSERT(status == XTVFS_SUCCEED);
		
	num_bytes_been_read = XTVFS_Read(handle, aligned_buffer, numBytesToRead);
	CU_ASSERT(num_bytes_been_read == numBytesToRead);	
	for(i = 0; i < 5; i++){
		CU_ASSERT(aligned_buffer[i*512] == i + 1);
	}
}



