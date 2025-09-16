/*****************************************************************************\
  Copyright (C) 2014  : Cisco.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  
\*****************************************************************************/

/*!
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#ifndef __KERNEL__
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#else
#include <linux/kernel.h>
#include <linux/string.h>
#endif /*__KERNEL__*/


/* project include files */
#include "xtvfsapi.h"
#include "xtvfs_xdebug.h"
#include "xtvdisk.h"

#define NO_DEVICES
#include "extent.h"
#include "extmanager.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
	XDEBUG_DEFINE_FILE("FatChainExtentCompare.c",XFS)
#define OFFSET0 		s_OldOffsetLba[0]
#define LBA0 			s_OldOffsetLba[1]
#define OFFSET_PREVIOUS s_OldOffsetLba[2]
#define LBA_PREVIOUS 	s_OldOffsetLba[3]
#define OFFSET_NEXT 	s_OldOffsetLba[4]
#define LBA_NEXT 		s_OldOffsetLba[5]

//In utils we should print in release mode, in Fusion and mor - according to debug level
#ifdef XTVSER_FEATURE_XTVFS_TEST_SUPPORT
#define PRINT0 	printf
#define PRINT1 	printf
#define PRINT2 	printf
#define PRINT3 	printf
#define PRINT10	printf
#else
#define PRINT0(fmt) 	XDEBUG_WARNING_0(0U,fmt)
#define PRINT1(fmt, p1) XDEBUG_WARNING_1(0U,fmt,p1)
#define PRINT2(fmt, p1, p2) XDEBUG_WARNING_2(0U,fmt,p1,p2)
#define PRINT3(fmt, p1, p2, p3) XDEBUG_WARNING_3(0U,fmt,p1,p2,p3)
#define PRINT10(fmt, p1,p2,p3,p4,p5,p6,p7,p8,p9,p10) XDEBUG_WARNING_10(0U,fmt,p1,p2,p3,p4,p5,p6,p7,p8,p9,p10)
#endif /*__KERNEL__*/


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* 	buffer for the extent file read
	For check the first 6 elements are used, see  \Definitions
	for dump the whole array is used
*/
static unsigned long s_OldOffsetLba[20];

/* 	The first and last clusters of contiguous chunk, defined by current extent, 
	0 means the extent has not been read  
*/
static unsigned long s_ClnoFirst, s_ClnoLast; 
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

// check that FAT cluster clnoFat is part of extent table
// return XTVFS_SUCCEED if yes and XTVFS_ERROR if no
// TBD: to be updated for > 2 TB support
static XTVFSSTATUS CheckCluster(
			LPARTITION *plpart, // in, stream logical partition
			xtvfsFile handle, 	// in, extent file handle
			CLUSTERTYPE clnoFat	// in, FAT cluster
			)
{
	unsigned long	offset_lba[2], last_lba; 
	const int		size = sizeof(offset_lba);
	int				count_have_been_read;
	XTVFSSTATUS 	status, ret = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(NextExtCluster); 

	if(s_ClnoFirst == 0){	
		/* the first time call to function */
		po_lseek(handle, 0, XFS_SEEK_MODE_SET, 0);		// To be sure we are at the beginning
		status = po_read(handle,(byte *)(&OFFSET0), size, &count_have_been_read);	//read offset and LBA
		XERR_GO_P(status, XTVFS_SUCCEED);
		XERR_GO_P(count_have_been_read, size);		
		XERR_GO(LBA0 >= plpart->firstclblock);
		s_ClnoFirst = pc_sec2cluster(plpart, LBA0 - LPART_TO_PPART_BASE(plpart));
		XERR_GO(s_ClnoFirst > 1);
		status = po_read(handle,(byte *)(&OFFSET_NEXT), size, &count_have_been_read);
		XERR_GO_P(status, XTVFS_SUCCEED);
		XERR_GO_P(count_have_been_read, size);
		XERR_GO(LBA_NEXT >= plpart->firstclblock);

		memcpy(&OFFSET_PREVIOUS, &OFFSET0, size);	//copy offset and LBA
		
		while(OFFSET0 >= OFFSET_NEXT){	//skip head have been cut 
			PRINT2(" skip: OFFSET0=%lu >= OFFSET_NEXT=%lu\n", OFFSET0, OFFSET_NEXT);
			status = po_read(handle,(byte *)(&OFFSET_NEXT), size, &count_have_been_read);	//read offset and LBA
			XERR_GO_P(status, XTVFS_SUCCEED);
			XERR_GO_P(count_have_been_read, size);
			XERR_GO(LBA_NEXT >= plpart->firstclblock);
			
		}
		last_lba = LBA_PREVIOUS + OFFSET_NEXT - OFFSET_PREVIOUS - 1;
//		PRINT3("LBA_PREVIOUS=%lu OFFSET_NEXT=%lu OFFSET_PREVIOUS=%lu", LBA_PREVIOUS, OFFSET_NEXT, OFFSET_PREVIOUS);
		s_ClnoLast = pc_sec2cluster(plpart, last_lba - LPART_TO_PPART_BASE(plpart));
//		PRINT2("last_lba=%lu, s_ClnoLast=%lu \n", last_lba, s_ClnoLast);
	}
	while((clnoFat < s_ClnoFirst) || (s_ClnoLast < clnoFat)){
		//clnoFat is not in contiguous chunk, defined by current extent
//		PRINT3(" clnoFat=%lu !in [s_ClnoFirst=%lu, s_ClnoLast=%lu]\n", clnoFat, s_ClnoFirst, s_ClnoLast);
		memcpy(&OFFSET_PREVIOUS, &OFFSET_NEXT, size);	//copy offset and LBA next to previous
		s_ClnoFirst = pc_sec2cluster(plpart, LBA_NEXT - LPART_TO_PPART_BASE(plpart));
//		PRINT1(" s_ClnoFirst=%lu]\n", s_ClnoFirst);
		XERR_GO(s_ClnoFirst > 1);
		status = po_read(handle,(byte *)(&OFFSET_NEXT), size, &count_have_been_read);	//read offset and LBA
		XERR_GO_P(status, XTVFS_SUCCEED);
		XERR_GO_P(count_have_been_read, size);
		XERR_GO(LBA_NEXT >= plpart->firstclblock);
		XERR_GO(OFFSET_NEXT >= OFFSET_PREVIOUS);
		last_lba = LBA_PREVIOUS + OFFSET_NEXT - OFFSET_PREVIOUS - 1;
//		PRINT3("LBA_PREVIOUS=%lu OFFSET_NEXT=%lu OFFSET_PREVIOUS=%lu", LBA_PREVIOUS, OFFSET_NEXT, OFFSET_PREVIOUS);
		s_ClnoLast = pc_sec2cluster(plpart, last_lba - LPART_TO_PPART_BASE(plpart));
//		PRINT2("last_lba=%lu, s_ClnoLast=%lu \n", last_lba, s_ClnoLast);
	}
	//clnoFat is in contiguous chunk, defined by current extent
	ret = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return ret; 	
}

static void ExtentFileDump(xtvfsFile  handle)
{
	const int		size = sizeof(s_OldOffsetLba);
	int				count_have_been_read = size, extents_count, extent_no;
	XTVFSSTATUS 	status;
	XDEBUG_DEFINE_FUNC(ExtentFileDump); 
	po_lseek(handle, 0, XFS_SEEK_MODE_SET, 0);	
	for (extent_no = 0; size  == count_have_been_read; extent_no += 10){
		memset(s_OldOffsetLba, 0, size);
		status = po_read(handle,(byte *)s_OldOffsetLba, size, &count_have_been_read); //read offset and LBA
		XERR_GO_P(status, XTVFS_SUCCEED);
		extents_count = count_have_been_read / sizeof(EXTENT);
		PRINT2("extent_no = %d, extents_count = %d \n", extent_no, extents_count);
		PRINT10("offset: %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu \n",
			s_OldOffsetLba[0], s_OldOffsetLba[2], s_OldOffsetLba[4], s_OldOffsetLba[6], s_OldOffsetLba[8],
			s_OldOffsetLba[10], s_OldOffsetLba[12], s_OldOffsetLba[14], s_OldOffsetLba[16], s_OldOffsetLba[18]);
		PRINT10(" LBA  : %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu \n",
			s_OldOffsetLba[1], s_OldOffsetLba[3], s_OldOffsetLba[5], s_OldOffsetLba[7], s_OldOffsetLba[9 ],
			s_OldOffsetLba[11], s_OldOffsetLba[13], s_OldOffsetLba[15], s_OldOffsetLba[17], s_OldOffsetLba[19]);
	}
XDEBUG_EXIT_POINT
	return; 	
}

/*
	Compare stream file FAT chain and extent file conformity
	If yes,  XTVFS_SUCCEED.
	If no,  XTVFS_ERROR
*/
XTVFSSTATUS FatChainExtentCompare(
			xtvfsFile  	handle, // in, stream file handle
			int 		bprint	// in, 0 - no print, 1 - to print FAT chain and extent file
			)
{ 
	XTVFSSTATUS 	status, ret = XTVFS_ERROR;
	xtvfsFile  		ext_handle;
	CLUSTERTYPE 	clno, 		// current FAT cluster number
					clno10[10];	// array of FAT cluster numbers for print
	PC_FILE			*pfile;	
	FINODE*			finode;
	LPARTITION 		*plpart;
	int				i, cluster_offset;
	unsigned long	start_time, end_time, elapsed_time;
	XDEBUG_DEFINE_FUNC(FatChainExtentCompare); 

	start_time = XtvCurrentTime();	
	pfile = pc_fd2file(handle, 0);
	XERR_GO(pfile);
	plpart = pfile->pobj->plpart;
	XERR_GO(plpart);
	finode = pfile->pobj->finode;
	XERR_GO(finode);
	status = GetExtFileHandle(handle, &ext_handle);
	XERR_GO(!status);
	clno = ((CLUSTERTYPE)finode->fcluster) | (((CLUSTERTYPE)finode->fclusterhi) << 16);
	memset(s_OldOffsetLba, 0, sizeof(s_OldOffsetLba));
	s_ClnoFirst = s_ClnoLast = 0;
	/* the FAT chain is divided on chunks of 10 for nice print */
	for(status = XTVFS_SUCCEED, cluster_offset = 0; clno; cluster_offset += 10){
		memset(clno10, 0, sizeof(clno10));
		for(i = 0; (clno > 0) && (i < 10); i++){ //clno == 0 means EOF
			clno10[i] = clno;
			if(status == XTVFS_SUCCEED){
			status = CheckCluster(plpart, ext_handle, clno);
				XERR_GO(bprint || (status == XTVFS_SUCCEED));
			}
			clno = pc_clnext(plpart, clno);
		}
		if(bprint){
			PRINT1("cluster_offset = %d:\n",  cluster_offset);
			PRINT10(" %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu, %lu\n",
				clno10[0], clno10[1], clno10[2], clno10[3], clno10[4],
				clno10[5], clno10[6], clno10[7], clno10[8], clno10[9]);
		}
	}	
	XERR_GO(status == XTVFS_SUCCEED);
	PRINT0("\n OK \n");
	ret = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if(bprint && (ret != XTVFS_SUCCEED)){
		PRINT0("\n BAD \n");
		ExtentFileDump(ext_handle);
	}
	end_time = XtvCurrentTime();	
	if(end_time >= start_time){
		elapsed_time = end_time - start_time;
	} else {
		elapsed_time = ULONG_MAX - start_time + end_time;  
	}
	PRINT1( "Elapsed elapsed_time = %lu \n", elapsed_time);
	return ret; 	
}
