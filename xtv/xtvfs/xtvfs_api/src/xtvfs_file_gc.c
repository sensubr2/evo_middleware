/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================

	Module:			XTVFS
	File:			xtvfs_file_gc.c
	Description:	
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#include <limits.h>
#else
#include <linux/string.h>
#include <linux/kernel.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvtypes.h"
#include "xtvdisk.h"
#include "extent.h"
#include "extmanager.h"
#include "xtvfs_gc_info.h"
/*
#include "freespace.h"
*/
#include "inout.h"
#include "xtvfstest.h"

#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("xtvfs_file_gc.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int  g_StreamAllocationUnit; /* Stream cluster size (in sectors) */
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XTVFSSTATUS GenericFreeRange( GCINFO* gcInfo);
static XTVFSSTATUS XTVFS_CheckFreeRange(GCINFO* gcInfo);
static XTVFSSTATUS CheckChainCalculateActualNumbytes( GCINFO* gcInfo);
static void UpdateDeletedClusters(GCINFO* gcInfo, unsigned long reallyTruncatedClusters);
static void DumpRange( GCINFO* gcInfo);
static XBOOL IsAbrVodDldFile(DROBJ *pobj);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static XBOOL IsAbrVodDldFile(DROBJ *pobj)
{
       XBOOL ret_val = XFALSE;
       char file_name[15];
       XDEBUG_DEFINE_FUNC(IsAbrVodDldFile);

       pc_mfile(file_name, pobj->finode->fname, pobj->finode->fext);

       if ((strcmp (file_name, "VIDEODAT.STR") == 0) ||
           (strcmp (file_name, "AUDIODAT.STR") == 0) ||
           (strcmp (file_name, "SUBSDAT.STR") == 0))
       {
           ret_val = XTRUE;
       }

       return (ret_val);
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS GcPrepare(xtvfsFile	handle, GCINFO *gcInfo)
/*!<
  \Description: Prepare to free the range: chsck parameters and initialize Garbage collection information:
				set plpart and Handle fildes
  \Parameters:		
      \- handle : in: The file handle 
      \- gcInfo : out:Initialized Garbage collection information
  \Returns: XTVFS_SUCCEED on success,
			XTVFS_E_HANDLE - Invalid file handle
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS stat = XTVFS_E_HANDLE;
	XDEBUG_DEFINE_FUNC(GcPrepare);
 /*CHECK #2: Check handle validity*/
 	XERR_GO(handle >= 0);

	memset(gcInfo, 0, sizeof(GCINFO));		/* all not setted are 0s */
   /*get the file pointer and extent file */
	gcInfo->pfile = pc_fd2file(handle, 0);
	XERR_GO(NULL != gcInfo->pfile);
	gcInfo->plpart	= gcInfo->pfile->pobj->plpart;
	gcInfo->Handle	= handle;	
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return stat;
}

static void RoundHoleEx(
			   LPARTITION*		pdr, 
			   const XI64*	offset,
			   const XI64*	numbytes,
			   XI64*		roundedOffset,
			   XI64*		roundedNumbytes,
			   XI64*		roundedEnd,
			   int			offsetRoundDirection,
			   int			endRoundDirection
			   )

{
	XI64Add(roundedEnd, offset, numbytes);
	RoundBytesToClusterSize(pdr, roundedOffset, offset, offsetRoundDirection);	
	RoundBytesToClusterSize(pdr, roundedEnd, roundedEnd, endRoundDirection);
	XI64Sub(roundedNumbytes, roundedEnd, roundedOffset);
	if(XI64Negative(roundedNumbytes)){
		XI64SetLong(roundedNumbytes, 0, 0);
		*roundedEnd = *roundedOffset;
	}
}

static void CurrentHoleCalc(
	GCINFO		*gc_info,
	const XI64*	curOffset,
	const XI64*	curNumbytes,
	const XI64*	totalEnd
	)
{
	XI64 cur_end;
	XDEBUG_DEFINE_FUNC(CurrentHoleCalc);
	
	if(XI64Equal0(curNumbytes)){	/* repetitive GC */
        XDEBUG_WARNING_1(0U,"repetitive GC, CurOffset = %s",
						XI64ToChar(&gc_info->TotalOffset));
		gc_info->Flags |= GCINFO_RECLAIM_FLAG;
		XI64Set(&gc_info->CurNumbytes, curNumbytes);
		XI64Set(&gc_info->CurOffset, &gc_info->TotalOffset);
	} else {	/* round current hole in the direction of rounded total hole*/
		XI64Add(&cur_end, curOffset, curNumbytes);
		RoundHoleEx(gc_info->plpart, curOffset, curNumbytes, &gc_info->CurOffset, &gc_info->CurNumbytes, &cur_end,
					XI64GE(&gc_info->TotalOffset, curOffset), XI64GE(totalEnd, &cur_end));
        XDEBUG_LOW_REPORT_1(0U,"Truncation or GC, CurOffset = %s", 
							XI64ToChar(&gc_info->CurOffset));
        XDEBUG_LOW_REPORT_1(0U,"Truncation or GC, curNumbytes = %s", 
							XI64ToChar(&gc_info->CurNumbytes));
	}
}

static void RoundHole(
			   LPARTITION*		pdr, 
			   const XI64*	offset,
			   const XI64*	numbytes,
			   XI64*		roundedOffset,
			   XI64*		roundedNumbytes,
			   XI64*		roundedEnd
			   )
{
	RoundHoleEx(pdr, offset, numbytes, roundedOffset, roundedNumbytes, roundedEnd, 1, 0);
}


#undef FNAME_
#define FNAME_ "XTVFS_FreeRange"
#undef FTIME_
#define FTIME_  XTVFS_FreeRange_Time_

XTVFSSTATUS XTVFS_FreeRange(				/* Stream file garbage collection */
				xtvfsFile	handle,			/* in, The file handle */
				const XI64*	curOffset,		/* in, offset of the current Range */
				const XI64*	curNumbytes,	/* in, number of bytes to delete */
				const XI64*	totalOffset,	/* in, offset of the known so far (including current)Range to delete */
				const XI64*	totalNumbytes	/* in, known so far (including current)number of bytes to delete  */
				)
{
	XTVFSSTATUS		status;
	unsigned long	FTIME_;
	int				ppartno;
	PC_FILE       *pfile = 0;
	XDEBUG_DEFINE_FUNC(XTVFS_FreeRange); 
	XDEBUG_APIENTER_5(0u,"handle=%d,curOffset=%s,curNumbytes=%s,totalOffset=%s,totalNumbytes=%s",
						handle, XI64ToChar(curOffset), XI64ToChar1(curNumbytes),
						XI64ToChar2(totalOffset),XI64ToChar3(totalNumbytes)); 
	CHECK_PPART_NUMBER_BY_HANDLE(pfile, handle, 0, ppartno, "XTVFS_FreeRange")

	In(ppartno);
	status = XTVFS_FreeRangeWithoutLock(handle, curOffset, curNumbytes, totalOffset, totalNumbytes);
	Out(ppartno, FNAME_,  FTIME_);
	XDEBUG_APIEXIT_1(0u,"status=0x%x",status); 
	return status;
}


XTVFSSTATUS XTVFS_FreeRangeWithoutLock(
							xtvfsFile	handle,
							const XI64*	curOffset,
							const XI64*	curNumbytes,
							const XI64*	totalOffset,
							const XI64*	totalNumbytes
				)
{
	XDEBUG_DEFINE_FUNC(XTVFS_FreeRangeWithoutLock)
	GCINFO			gc_info;	/* Garbage collection information */
	XTVFSSTATUS		stat;
	XI64		total_end;
	
	/* set GCINFO */
	stat = GcPrepare(handle, &gc_info);
		if(stat){ return stat;}
		if(!gc_info.plpart->phpart){
			XDEBUG_ERROR_0(0u,"XTVFS::XTVFS_FreeRange wrong gc_info.plpart->phpart = 0!!!!!");
			return XTVFS_ERROR;
		}
	RoundHole(gc_info.plpart, totalOffset, totalNumbytes, &gc_info.TotalOffset, &gc_info.TotalNumbytes, &total_end);
	CurrentHoleCalc(&gc_info, curOffset, curNumbytes, &total_end);
	gc_info.Flags |= GCINFO_GC_FLAG;
	stat = GenericFreeRange(&gc_info);
	return stat;	

}



#undef FNAME_
#define FNAME_ "XTVFS_SetMaxOffset"
#undef FTIME_
#define FTIME_  XTVFS_SetMaxOffset_Time_

XTVFSSTATUS XTVFS_SetMaxOffset (			/* truncate file (stream) */
				xtvfsFile	handle,			/* in, The file handle */
				const XI64*	maxOffset		/* in, new max offset */ 		
				)
{
	GCINFO			gc_info;	/* Garbage collection information */
	unsigned long	FTIME_ = 0;
	int				ppartno = 0, b_sem_taken = 0;
	XI64			max_offset_rounded_up,	/* maxOffset rounded up to sector (to be used in GenericFreeRange) */
					delta, fsize;
	XTVFSSTATUS 	status = XTVFS_ERROR;
	PC_FILE 		*pfile = pc_fd2file(handle, 0);
	XDEBUG_DEFINE_FUNC(XTVFS_SetMaxOffset);
	XDEBUG_APIENTER_2(0u, "handle=%d,maxOffset=%s", handle,XI64ToChar(maxOffset)); 
	XERR_CHECK_RAISE((pfile && pfile->pobj && pfile->pobj->finode), status ,XTVFS_E_HANDLE);
	if (XI64Equal0(maxOffset) || !(pfile->pobj->finode->fattribute & AVFS)){
		max_offset_rounded_up = *maxOffset;         /* maxOffset is const, while XTVFS_SetDataSize parameter is not */
		status= XTVFS_SetDataSize(handle, &max_offset_rounded_up);
		XERR_GO(XTVFS_SUCCEED == status);
	} else {
		/* set GCINFO */
		status = GcPrepare(handle, &gc_info);
		XERR_GO(XTVFS_SUCCEED == status); 
		XERR_CHECK_RAISE(gc_info.plpart->phpart != 0, status, XTVFS_ERROR);
		/* GC requests sector alignment of all parameters
		so we give it max_offset_rounded_up in place of maxOffset */
		XI64SetLong(&max_offset_rounded_up, 0L, 511UL);
		XI64Add(&max_offset_rounded_up, maxOffset, &max_offset_rounded_up);
		XI64ShiftR(&max_offset_rounded_up, &max_offset_rounded_up, 9);
		XI64ShiftL(&max_offset_rounded_up, &max_offset_rounded_up, 9);
		ppartno = gc_info.plpart->phpart->ppart_number;
		RoundBytesToClusterSize(gc_info.plpart, &gc_info.TotalOffset, &max_offset_rounded_up, 1);
		gc_info.CurOffset = max_offset_rounded_up;
		In(ppartno)
		b_sem_taken	= 1;
		status = GenericFreeRange(&gc_info);
		XERR_GO(XTVFS_SUCCEED == status);
		/* update fsize and the file pointer */
		/* after GenericFreeRange, fsize corresponds to max_offset_rounded_up
			make it correspond to maxOffset */
		XI64Sub(&delta, &max_offset_rounded_up, maxOffset);
		XI64Sub(&fsize, &gc_info.pfile->pobj->finode->fsize, &delta);
		SetFsize(gc_info.pfile->pobj, &fsize);

		if(XI64GR(&gc_info.pfile->fptr, maxOffset)){
			gc_info.pfile->fptr			= *maxOffset;
			gc_info.pfile->fptr_cluster	= gc_info.ClnoBefore;
			gc_info.pfile->fptr_block	= pc_cl2sector(gc_info.plpart, gc_info.pfile->fptr_cluster);
		}
		gc_info.pfile->at_eof = XI64Equal(&gc_info.pfile->fptr, &gc_info.CurOffset);
		/* If seek after EOF been done before XTVFS_SetMaxOffset we want to reset it since it is meaningless now. 
		    Anyway, fptr will point to maxoffset now. */
		XI64SetLong(&gc_info.pfile->seek_after_eof_fptr, 0L, 0L);
	}
	status= XTVFS_SUCCEED;
	XDEBUG_EXIT_POINT
	if(b_sem_taken){	
		Out(ppartno, FNAME_,  FTIME_);
	}
	XDEBUG_APIEXIT_1(0u, "status=0x%x", status); 
	return status ; 
}

static void DumpRange( GCINFO* gcInfo)
{
	XDEBUG_DEFINE_FUNC(DumpRange);
	ARGSUSED_PVOID((PFVOID)gcInfo);
	
	XDEBUG_WARNING_2(0u, "Starting. handle = %d Current Delete Offset: %s, ",
		gcInfo->Handle, XI64ToChar(&gcInfo->CurOffset));
	XDEBUG_WARNING_1(0u, "        Current Delete Size: %s, ",XI64ToChar(&gcInfo->CurNumbytes));
	XDEBUG_WARNING_1(0u, "        Total Delete Offset: %s, ",XI64ToChar(&gcInfo->TotalOffset));
	XDEBUG_WARNING_1(0u, "        Total Delete Size  %s ",XI64ToChar(&gcInfo->TotalNumbytes));
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS GenericFreeRange( GCINFO* gcInfo)
/*!<
  \Description: Common GC / Truncate functionality
  \Parameters: 
      \- gcInfo : in : Garbage collection information
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GenericFreeRange) /* automatically added */ 
	XTVFSSTATUS		stat;
	int				res = 1, b_calculate_actual_numbytes = 0;
	XI64			xtmp, bytes2subtruct, fsize, alloc_size;
	unsigned long   clusters2subtruct, next_cluster;
	FINODE*         pinode;
	long            high;
	
	XDEBUG_LOW_REPORT_2(0u, "Starting. handle = %d \n        Current Delete Offset: %s, ",
		gcInfo->Handle, XI64ToChar(&gcInfo->CurOffset));
	XDEBUG_LOW_REPORT_1(0u, "        Current Delete Size: %s, ",XI64ToChar(&gcInfo->CurNumbytes));
	XDEBUG_LOW_REPORT_1(0u, "        Total Delete Offset: %s, ",XI64ToChar(&gcInfo->TotalOffset));
	XDEBUG_LOW_REPORT_1(0u, "        Total Delete Size  %s ",XI64ToChar(&gcInfo->TotalNumbytes));
	stat = XTVFS_CheckFreeRange(gcInfo);
	if(XTVFS_SUCCEED != stat){
		DumpRange(gcInfo);
		if(XTVFS_W_NO_OP == stat){
			XDEBUG_WARNING_0(0u, " Nothing todo ");
			return XTVFS_SUCCEED;
		}
		XDEBUG_ERROR_0(0u, " Error in Parameters ");
		return stat;
	}
	/*	Calculate some gcInfo fields: ClnoBefore, ExtentNumberBefore, TableBefore,
		TablesCount, ClnoAfter, TableAfter */
	stat = ExtentPrepareGC(gcInfo);
	if(XTVFS_SUCCEED != stat){
	  	XDEBUG_ERROR_1(0u, "ExtentPrepareGC failed stat = 0x%x ", stat);
		DumpRange(gcInfo);
	  	return stat;
	}
	pinode = gcInfo->pfile->pobj->finode;
	if(gcInfo->Flags & GCINFO_GC_FLAG){	/* check if it is GC repetition or reclaim */
		if(gcInfo->ClnoBefore != 0){
			next_cluster = pc_clnext(gcInfo->plpart, gcInfo->ClnoBefore);
		} else {
			next_cluster = pc_finode_cluster(gcInfo->plpart, pinode);
		}
		if(next_cluster == gcInfo->ClnoAfter){	
			DumpRange(gcInfo);
			if(gcInfo->Flags & GCINFO_RECLAIM_FLAG){
				XDEBUG_WARNING_0(0u, "False reclaim: The hole was done previously ");
				return XTVFS_SUCCEED;
			} else {
				XDEBUG_WARNING_0(0u, "Nothing todo after rounding and and file boundaries application ");
				return XTVFS_W_NO_OP;
			}
		}
	}

	if(!XI64Equal0(&gcInfo->TotalNumbytes)){
		/* calculate ClnoStart */
		if(gcInfo->ClnoBefore){	/* after BOF */
			gcInfo->ClnoStart = pc_clnext(gcInfo->plpart , gcInfo->ClnoBefore);
		} else { /* BOF */
			gcInfo->ClnoStart = pc_finode_cluster(gcInfo->plpart, gcInfo->pfile->pobj->finode);
		}
		if(gcInfo->ClnoStart){	/* There are clusters to be freed - free them */
			/* 
				1. Check parameters corespondence to FAT Chain
				2. Calculate Actual Numbytes (CurNumbytes) for Truncate 
					and repetetive GC (CurNumbytes = 0)
			*/		
			b_calculate_actual_numbytes = (!(gcInfo->Flags & GCINFO_GC_FLAG)) || 
											XI64Equal0(&gcInfo->CurNumbytes);
			if(b_calculate_actual_numbytes){
				stat = CheckChainCalculateActualNumbytes(gcInfo);
				if(XTVFS_SUCCEED != stat){
					XDEBUG_ERROR_1(0u, " CheckCalculateChain failed stat = 0x%x ", stat);
					DumpRange(gcInfo);
					return stat;
				}
			}
			/* remove freed range from th efile FAT chain */
			if(gcInfo->ClnoBefore){	/* after BOF */
				if(gcInfo->ClnoAfter){			/* before EOF */
					res = pc_pfaxx(gcInfo->plpart, gcInfo->ClnoBefore, gcInfo->ClnoAfter);
				} else {				/* EOF */
					res = pc_pfaxxterm(gcInfo->plpart, gcInfo->ClnoBefore);
				}
			} else {			/* BOF */
				pc_pfinode_cluster(gcInfo->plpart, pinode, gcInfo->ClnoAfter);
			}
			if(!res){
				XDEBUG_ERROR_0(0u, "pc_pfaxx or pc_pfaxxterm failed \n");
				DumpRange(gcInfo);
				return XTVFS_ERROR;
			}
			/* Free in FAT the clusters of the freed range */
			FreeChain(gcInfo->plpart, gcInfo->ClnoStart, gcInfo->ClnoAfter, &gcInfo->CurNumbytes);
		} else {
			if(!(gcInfo->Flags & GCINFO_GC_FLAG)){
				UpdateDeletedClusters(gcInfo, 0);
			}
		}
	}
	else
	{
              /* Problem: We were not deleting the clusters from the fat chain but were still going and updating the allocated file size
                 and extent file. Update of allocated file size would result into allocation of extra clusters even before utitlizing
                 the previously allocated clusters. This was causing the problem in further truncate calls as number of clusters
                 in FAT chain were not matching with actual clusters to be deleted.

                 Solution: Fixed the issue by avoiding updating the allocated size and extent file and only updating the file size.

                 NOTE - Fix is only applicable for abr vod download stream files and truncate use-case (I.e not GC use-case).
             */

              if ((!(gcInfo->Flags & GCINFO_GC_FLAG)) && (IsAbrVodDldFile(gcInfo->pfile->pobj))) {

                  /* only update the file size and return */
                  clusters2subtruct = pinode->DeletedClusters;
                  XI64SetLong(&bytes2subtruct, 0, clusters2subtruct * g_StreamAllocationUnit);
                  XI64ShiftL(&bytes2subtruct, &bytes2subtruct, 9);
                  XI64Sub(&fsize, &gcInfo->CurOffset, &bytes2subtruct);
                  SetFsize(gcInfo->pfile->pobj, &fsize);

                  /* flush inode to disk */
                  stat = pc_update_inode(gcInfo->pfile->pobj, 0, 1);
                  return stat;
              }
       }

	/* update file size */
	if(gcInfo->Flags & GCINFO_GC_FLAG){
		XI64ShiftR(&xtmp, &gcInfo->CurNumbytes, 9);
		XI64GetLong(&xtmp, &high, &clusters2subtruct);
		clusters2subtruct /= g_StreamAllocationUnit;
		assert(!high);
		pinode->DeletedClusters += clusters2subtruct;
		XI64Sub(&fsize, &pinode->fsize, &gcInfo->CurNumbytes);
		XI64Sub(&alloc_size, &pinode->alloced_size, &gcInfo->CurNumbytes);
	} else {	
		clusters2subtruct = pinode->DeletedClusters;
		XI64SetLong(&bytes2subtruct, 0, clusters2subtruct * g_StreamAllocationUnit);
		XI64ShiftL(&bytes2subtruct, &bytes2subtruct, 9);
		XI64Sub(&fsize, &gcInfo->CurOffset, &bytes2subtruct);
		XI64Sub(&alloc_size, &gcInfo->TotalOffset, &bytes2subtruct);
	}
	XDEBUG_WARNING_4(0u, " clusters2subtruct = %lu DeletedClusters = %lu fsize = %s, pinode = 0x%p", 
				clusters2subtruct, pinode->DeletedClusters, XI64ToChar(&fsize), pinode);
	SetAlSize(gcInfo->pfile->pobj, &alloc_size);
	SetFsize(gcInfo->pfile->pobj, &fsize);

	stat = pc_update_inode(gcInfo->pfile->pobj, 0, 1);
	if(XTVFS_SUCCEED != stat){
		XDEBUG_ERROR_1(0u, "pc_update_inode failed stat = 0x%x ", stat);
		DumpRange(gcInfo);
		return stat;
	}
	/* Decrease extent file if minimum one table could be freed */
	stat = ExtentFreeRange(gcInfo);
	if(XTVFS_SUCCEED != stat){
		XDEBUG_ERROR_1(0u, " ExtentFreeRange failed stat = 0x%x ", stat);
		DumpRange(gcInfo);
		XDEBUG_WARNING_3(0u, " clusters2subtruct = %lu DeletedClusters = %lu fsize = %s", 
					clusters2subtruct, pinode->DeletedClusters, XI64ToChar(&fsize));
	}

	XDEBUG_LOW_REPORT_1(0u,"Ended. stat = 0x%x \n", stat);
   	return stat;
}

/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
XTVFSSTATUS FreeDataRange(PC_FILE *	pfile, XULONG offset, XULONG size, long clusters2Free)
/*!<
\*---------------------------------------------------------------------------*/
/*!<
  \Description: Free range of bytes from a specified data file.
   1. Check that the file has a write access privilege.
   2. if offset > 0, Get the number of the last cluster before deleted  
   3. Get the number of the first cluster to delete 
   4. Release the clusters in FAT and calculate the first cluster after freed ragion
   5. if offset == 0, Set the first cluster of the file to the first cluster after the cut block or .
   5. if offset > 0, connect the last cluster before the hole to the first cluster after the hole .
   6. Calculate the new size and the new allocated size and set them
   7. Flush the file indoe to disk.
   8. Flush the file to disk.
  \Parameters:  
      \- pfile :  in : data file PC_FILE*	
      \- offset : in : start byte offset
      \- size :	 in	 : byte size of freed range
      \- clusters2Free : in : clount of clusters to be freed
  \Returns: 1 if ok, XTVFS_ERROR if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeDataRange) /* automatically added */ 
	CLUSTERTYPE		cluster, nextcluster, first_freed_cluster,
					cluster_before = 0;	/* the number of the last cluster before freed range */
	LPARTITION *	plpart;
	long			n;
	XI64			xsize,		/* (XI64)(size) */
					xoffset,	/* (XI64)(offset - 1) */
					xtmp;
	XTVFSSTATUS		ret;

#ifdef DEBUG
	XDBG_Printf("SZ@NDS FreeDataRange: pfile = 0x%x, size = %u \n", pfile, size);
#endif

	/* Check that the file has a write access privilege */
	if (!pfile || !pfile->pobj) {
		set_errno(XTVFS_ERROR);
		return (XTVFS_ERROR);
	}
	plpart	= pfile->pobj->plpart;
	if(clusters2Free <= 0){
		XDEBUG_ERROR_1(0u,"SZ@NDS FreeDataRange: clusters2Free = %ld  <= 0 !!!!! ", clusters2Free);
		return (XTVFS_ERROR);
	}
	/* If the file is opened more than once, a problem of synchronization may occur, because we 
	    don't update the file offset and pointers (PC_FILE fptr, fptr_cluster and fptr_block fields) of
		all the open instances of the file. We solve this problem internally for the extent files */
	if( (pfile->pobj->finode->opencount > 1) && (!IsFileExtent(pfile->pobj)) ){
			XDEBUG_ERROR_1(0u,"SZ@NDS !!!!! CutDataHead: opencount = %d !!!!! ", pfile->pobj->finode->opencount);
	}
	if(offset){		/* 2. Get the number of the last cluster before deleted */
		XI64SetLong(&xoffset, 0, offset - 1);
		ret = _po_lseek(pfile, &xoffset, PSEEK_SET, 0);
		_synch_file_ptrs(pfile);
		cluster_before = pfile->fptr_cluster;
		if(!cluster_before){
			XDEBUG_ERROR_1(0u,"SZ@NDS FreeDataRange: cluster_before = 0 !!!!! offset = %lu ", 			 offset);
			return (XTVFS_ERROR);
		}
		/* 3. Get the number of the first cluster to delete  */
		first_freed_cluster = pc_clnext(plpart, cluster_before);
		if(!first_freed_cluster){
			XDEBUG_ERROR_1(0u,"SZ@NDS FreeDataRange: first_freed_cluster = 0 !!!!! offset = %lu ", 
				 offset);
			return (XTVFS_ERROR);
		}
	} else {
		/* 3. Get the number of the first cluster of the file */
		first_freed_cluster = pc_finode_cluster(plpart, pfile->pobj->finode); /* FAT32 */
	}
	OS_CLAIM_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
	/* 4. Release the clusters in FAT and calculate the first cluster after freed ragion */
	cluster = first_freed_cluster;
	for(n = clusters2Free ; n > 0; n--){
		if(!cluster){
			XDEBUG_ERROR_1(0u,"OB@NDS : FreeDataRange : Error, cluster = 0, but n (=%ld) > 0 !!!!!",n);
		}
		XERR_CHECK_RAISE_S(cluster, ret, XTVFS_ERROR);
		nextcluster = pc_clnext(plpart , cluster);
		pc_clrelease(plpart , cluster);
		cluster = nextcluster;
	}
	/* nextcluster now is  the number of the first cluster after freed range */
	if(offset){ /* hole not at the BOF */
		if(cluster){ /* 5. connect the last cluster before the hole to the first cluster after the hole  */
			pc_pfaxx(plpart, cluster_before, cluster);
		} else {	/* hole is at the end - terminate chain */
			pc_pfaxxterm(plpart, cluster_before);
		}
	} else {	/* hole at the BOF */
		/* 5.Set the first cluster of the file to the first cluster after the cut block */
		pc_pfinode_cluster(plpart, pfile->pobj->finode, cluster);
	}
	/* 6. Calculate the new size and the new allocated size and set them */
	XI64SetLong(&xsize, 0, size);
	XI64Sub(&xtmp, &pfile->pobj->finode->alloced_size, &xsize);
	SetAlSize(pfile->pobj, &xtmp);
	XI64Sub(&xtmp, &pfile->pobj->finode->fsize, &xsize);
	SetFsize(pfile->pobj, &xtmp);
	/* 7. Flush the file indoe to disk */
	pc_update_inode(pfile->pobj, TRUE, TRUE);
	/* 8. Flush the file to disk */
	ret = _po_flush(pfile);
	_synch_file_ptrs(pfile);

XDEBUG_EXIT_POINT
	OS_RELEASE_LOG_LPART(SEM_INDEX(LPART_TO_PPART_NUMBER(plpart),LPART_TYPE(plpart)));
#ifdef DEBUG
	XDBG_Printf("SZ@NDS FreeDataRange: succeed \n");
#endif
	set_errno(ret);
	return ret;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XTVFS_CheckGcFreeRange(GCINFO* gcInfo, XI64 xmin_offset, XI64 xmax_offset)
/*!<
  \Description: Checks related only to GC, not Truncate
  \Parameters: 
      \- gcInfo : : in : Garbage collection information
      \- xmin_offset : in : minimal file offset
      \- xmax_offset : in : maximal file offset
  \Returns: XTVFS_SUCCEED on success
			XTVFS_E_ARGUMENT if free range parameters are wrong
			XTVFS_W_NO_OP if the hole totally after EOF
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XTVFS_CheckGcFreeRange) /* automatically added */ 
	XI64	max_offset_request,		/* max offset of the total freed Range */
			xzero;					/* (XI64) 0 */

	XI64SetLong(&xzero, 0,0);
	
	/*CHECK #3:check numbers of bytes to delete is bigger than 0. 
				if GCINFO_RECLAIM_FLAG is set we'll repeated GC (case of power cut in GC) */
	if((XI64GR(&xzero, &gcInfo->CurNumbytes))||(XI64GE(&xzero, &gcInfo->TotalNumbytes))
		||((XI64Equal0(&gcInfo->CurNumbytes))&&(!(gcInfo->Flags & GCINFO_RECLAIM_FLAG)))){
  		XDBG_Printf("XTVFS::XTVFS_CheckGcFreeRange: Invalid Size to delete. Current Request Size = %s, Total Request Size = %s!!!!! \n",
			XI64ToChar(&gcInfo->CurNumbytes),XI64ToChar1(&gcInfo->TotalNumbytes));
		SetContextErr(-1, XTVFS_E_ARGUMENT);
		return XTVFS_W_NO_OP;
	}

	/*CHECK #4 Check that the offset of the new area to delete is bigger than the min offset */

	/*compare sizes */
	if(!XI64GE(&gcInfo->CurOffset, &xmin_offset)) {
		if(gcInfo->Flags & GCINFO_RECLAIM_FLAG){
			XDEBUG_WARNING_2(0u,"min offset = %s > offset of region to be deleted = %s",
							XI64ToChar(&xmin_offset), XI64ToChar1(&gcInfo->CurOffset));
			if(XI64Equal0(&gcInfo->TotalOffset) && XI64Equal(&gcInfo->TotalNumbytes, &xmin_offset)){
				XDEBUG_WARNING_0(0u, "Trying to Reclaim GCed space - nothing to do");
				return XTVFS_W_NO_OP;
			}
			XDEBUG_WARNING_2(0u, "Wrong Reclaim parameters: TotalNumbytes = %s TotalOffset = %s",
				XI64ToChar(&gcInfo->TotalNumbytes), XI64ToChar1(&gcInfo->TotalOffset));
			gcInfo->CurOffset = xmin_offset;
			XDEBUG_WARNING_1(0u," CurOffset set to %s", XI64ToChar(&gcInfo->CurOffset));
		} else {
			XDEBUG_ERROR_1(0u,"min offset = %s > offset of region to be deleted = ",
			      			XI64ToChar(&xmin_offset));
			XDEBUG_ERROR_1(0u,"%s ",XI64ToChar(&gcInfo->CurOffset));
			SetContextErr(-1, XTVFS_E_ARGUMENT);
			return XTVFS_E_ARGUMENT;
		}
	}
	/*CHECK #6 - Check that start offset of total continuous area  is not bigger than the new area to delete*/
	if(!XI64GE(&gcInfo->CurOffset, &gcInfo->TotalOffset)) {
		XDBG_Printf("\n XTVFS::XTVFS_CheckGcFreeRange: offset of new region to delete = %s > offset of total region ",
						 XI64ToChar(&gcInfo->CurOffset));
		XDEBUG_ERROR_1(0u,"gcInfo->TotalOffset %s",XI64ToChar(&gcInfo->TotalOffset));
		assert(XI64GE(&gcInfo->CurOffset, &gcInfo->TotalOffset));
		SetContextErr(-1, XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}
	/* CHECK #7 - Check that number of current bytes to delete is not bigger than the number of total region bytes*/
	if(!XI64GE(&gcInfo->TotalNumbytes, &gcInfo->CurNumbytes)){
		XDBG_Printf("\n XTVFS::XTVFS_CheckGcFreeRange: current numbytes = %s > total numbytes ",
						 XI64ToChar(&gcInfo->CurNumbytes));
		XDEBUG_ERROR_1(0u,"gcInfo->TotalNumbytes %s",XI64ToChar(&gcInfo->TotalNumbytes));
		SetContextErr(-1,XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}
	/*CHECK #8 - Check the region to delete does not exceed file size - According to Extent*/

	XI64Set(&max_offset_request, &gcInfo->CurOffset);
	XI64Add(&max_offset_request,&max_offset_request, &gcInfo->CurNumbytes);
	/* If region to delete exceeds the file size, fix it, if the hole totally after EOF- return XTVFS_W_NO_OP */
	if(!XI64GE(&xmax_offset, &max_offset_request)) {
		XDEBUG_WARNING_3(0u, "region to delete exceeds file size: Offset To Delete = %s"
							" Size to Delete = %s" " File Size = %s \n"
					  ,XI64ToChar(&gcInfo->CurOffset), XI64ToChar1(&gcInfo->CurNumbytes),
					  XI64ToChar2(&xmax_offset));
		if(XI64GE(&xmax_offset, &gcInfo->CurOffset)) {
			XI64Sub(&gcInfo->CurNumbytes, &xmax_offset, &gcInfo->CurOffset);
			XI64Sub(&gcInfo->TotalNumbytes, &xmax_offset, &gcInfo->TotalOffset);
			XDEBUG_WARNING_2(0u,"\nSize to Delete decreased to  %s"
				" Total Size to Delete decreased to  %s\n"
				,XI64ToChar(&gcInfo->CurNumbytes)
				,XI64ToChar1(&gcInfo->TotalNumbytes));
		} else {
			return XTVFS_W_NO_OP;
		}
	}
	/*CHECK #9 - Check the total continuous region that is going to be created do not exceeds file size*/
	/* If total region exceeds the file size, fix it */
	XI64Set(&max_offset_request, &gcInfo->TotalOffset);
	XI64Add(&max_offset_request, &max_offset_request, &gcInfo->TotalNumbytes);
	/* If region to delete exceeds the file size, fix it */
	if(!XI64GE(&xmax_offset, &max_offset_request)) {
		XDEBUG_ERROR_1(0u,"Total region to delete exceeds file size Offset To Delete = %s",
					  XI64ToChar(&gcInfo->TotalOffset));
		XDBG_Printf("Size to Delete = %s,", XI64ToChar(&gcInfo->TotalNumbytes));
		XDEBUG_ERROR_1(0u,"File Size = %s", XI64ToChar(&xmax_offset));
		XI64Sub(&gcInfo->TotalNumbytes, &xmax_offset, &gcInfo->TotalOffset);
		XDBG_Printf(" Total Size to Delete decreased to  %s\n",XI64ToChar(&gcInfo->TotalNumbytes));
	}
	return XTVFS_SUCCEED;
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XTVFS_CheckFreeRange(GCINFO* gcInfo)
/*!<
  \Description: Make the needed checks for XTVFS_FreeRange and Truncate
	  \Parameters: 
      \- gcInfo : in/out :Garbage collection information	
	\- In:	
	\- CurOffset :     IN, current(delta)region offset from the beginning of the file
	\- CurNumbytes :   IN, the number of deleted bytes
	\- TotalOffset :   IN, offset of the known so far(including delta) continuous free region.
	\- TotalNumbytes : IN for GC, Number of bytese of known so far(including delta)continuous free region.
	  \out:	pExtentFile, pfile,
			TotalNumbytes - OUT for truncate
  \Returns: XTVFS_SUCCEED if ok, other if error.
  \Detailed Description
     Checks:
       0. XTVFS is initialized          
       2. handle >= 0  - valid handle   
	   for GC:
       3. gcInfo->CurNumbytes & known_numbytes > 0              
       4. gcInfo->CurOffset > min_offset       
       5. known_offset > min_offset       
       6. known_offset <= gcInfo->CurOffset    
       7. known_numbytes >= gcInfo->CurNumbytes 
       8. gcInfo->CurOffset + gcInfo->CurNumbytes <= FileSize 
       9. known_offset + known_numbytes <= FileSize 
       10. The current region is not already free
\*---------------------------------------------------------------------------*/
{  
	XI64            xmin_offset, xmax_offset, max_offset_for_read;
	unsigned long	min_offset;
	XTVFSSTATUS		stat = XTVFS_SUCCEED;
	int				context = GetUserContext();
   
   /*CHECK #0 :  If XTVFS is not initizlied yet, exit with error */
	if(!XtvFsInitialised()) {
		SetContextErr(context, XTVFS_E_INIT);
		return XTVFS_E_INIT;
	}

  	gcInfo->pExtentFile = GetExtentFile(gcInfo->pfile->ext_file_mem_handle);
	   /*get min offset */
    min_offset = ExtentGetMinOffset(gcInfo->pfile->ext_file_mem_handle);
	/*convert min_offset of sectors to bytes*/
	XI64SetLong(&xmin_offset,0L,min_offset);
	XI64ShiftL(&xmin_offset, &xmin_offset, SECTOR_SIZE_LOG);


	/*xmax_offset := Max offset for read, round down to cluster size*/
	FinodeGetMaxOffset(gcInfo->pfile->pobj, &max_offset_for_read);
	RoundBytesToClusterSize(gcInfo->plpart, &xmax_offset, &max_offset_for_read, 0);

	if(gcInfo->Flags & GCINFO_GC_FLAG){
		stat = XTVFS_CheckGcFreeRange(gcInfo, xmin_offset, xmax_offset);   
		if(XTVFS_SUCCEED != stat){
			XDBG_Printf("\n XTVFS::XTVFS_CheckFreeRange : XTVFS_CheckGcFreeRange failed, stat = 0x%x \n", stat);
			return stat;
		}
	}else {		/* Truncate */
	   if(XI64GE(&gcInfo->TotalOffset, &xmax_offset)){
#ifdef DEBUG
			XDBG_Printf("\n XTVFS::XTVFS_CheckFreeRange for truncate: offset of new region to delete = %s > Max File offset ",
							 XI64ToChar(&gcInfo->TotalOffset));
			XDBG_Printf("%s no GC \n", XI64ToChar(&xmax_offset));
#endif
			XI64SetLong(&gcInfo->TotalNumbytes, 0, 0);
	   } else {
		   /* calculate total bytes */
		   XI64Sub(&gcInfo->TotalNumbytes, &xmax_offset, &gcInfo->TotalOffset);
	   }
   }
   
   return stat;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS CheckChainCalculateActualNumbytes( GCINFO* gcInfo)
/*!<
  \Description: Check parameters corespondence to FAT Chain and Calculate Actual Numbytes. Used only for Truncate.
  
  \Parameters: 
      \- gcInfo : in/out : Garbage collection information
	  \in: TotalOffset; pfile, bGC, ClnoStart
	  \in clnoAfter = 0
	  \in : CurNumbytes - Max offset change (difference between the current and requested max offsets)
	  \out:	CurNumbytes - Number of bytes really to be deleted. 	
  \Returns: XTVFS_SUCCEED on success,
			XTVFS_ERROR on failure

\*---------------------------------------------------------------------------*/
{
	unsigned long	cl_count = 0, max_clusters_boundary = 0;		/* upper boundary of clusters to truncate (including GCed clusters) only used for sanity check */ 
	CLUSTERTYPE		clno = 0, cluster = 0;
	XTVFSSTATUS		stat = XTVFS_ERROR;
	long			high;
	XI64			xnum_sectors;		

	XDEBUG_DEFINE_FUNC(CheckChainCalculateActualNumbytes);
	if(gcInfo->Flags & GCINFO_GC_FLAG){  /* repeated GC */
		XI64ShiftR(&xnum_sectors, &gcInfo->TotalNumbytes, 9);
	} else {
		XI64ShiftR(&xnum_sectors, &gcInfo->CurNumbytes, 9);
	}
	XI64GetLong(&xnum_sectors, &high,&max_clusters_boundary);
	max_clusters_boundary /= gcInfo->plpart->secpalloc;
	if(max_clusters_boundary > 0){
		cluster = gcInfo->ClnoStart;
		XERR_CHECK_RAISE(!IsFree(cluster), stat, XTVFS_ERROR);
		/* run over clusters to be deleted until last one */
		for(cl_count = 0, clno = 1; clno != gcInfo->ClnoAfter; cl_count++){		
			XERR_CHECK_RAISE(cl_count<max_clusters_boundary, stat, XTVFS_ERROR);
			clno = pc_clnext(gcInfo->plpart , cluster);
			cluster = clno;
		}
		XERR_CHECK_RAISE_P(cluster, gcInfo->ClnoAfter, stat, XTVFS_ERROR);
		Clusters2Bytes(gcInfo->plpart, cl_count, &gcInfo->CurNumbytes);
		if(!(gcInfo->Flags & GCINFO_GC_FLAG)){	/* if truncate. for GC will be done in caller */
			UpdateDeletedClusters(gcInfo, cl_count);
		}
	}
	stat =  XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if(stat ==  XTVFS_SUCCEED){
		XDEBUG_LOW_REPORT_2(0u," max_clusters_boundary = %lu CurNumbytes = %s\n", 
			max_clusters_boundary, XI64ToChar(&gcInfo->CurNumbytes));
	} else {
		XDEBUG_FATAL_7(0U, " cluster = %lu,  gcInfo->ClnoStart=%lu," 
			"cl_count = %lu, max_clusters_boundary = %lu, ClnoAfter=%lu," 
			"clno = %lu CurNumbytes = %s \n", 
			cluster, gcInfo->ClnoStart, cl_count, max_clusters_boundary, 
			gcInfo->ClnoAfter, clno, XI64ToChar(&gcInfo->CurNumbytes));
	}
	return stat;
}


static void UpdateDeletedClusters(GCINFO* gcInfo, unsigned long reallyTruncatedClusters)
{
	unsigned long offset_clusters_change, max_offset_clusters, 
				 truncated_deleted_clusters, truncate_offset_clusters;
	
	truncate_offset_clusters = Bytes2ClusterStreamOfset(&gcInfo->TotalOffset);
	max_offset_clusters = FileSizeGet(gcInfo->pExtentFile->pExtentWindow);
	assert(max_offset_clusters >= truncate_offset_clusters);
	offset_clusters_change = max_offset_clusters - truncate_offset_clusters;
	assert(offset_clusters_change >= reallyTruncatedClusters);
	truncated_deleted_clusters = offset_clusters_change - reallyTruncatedClusters;
	assert(gcInfo->pfile->pobj->finode->DeletedClusters >= truncated_deleted_clusters);
	gcInfo->pfile->pobj->finode->DeletedClusters -= truncated_deleted_clusters;
	gcInfo->pfile->pobj->finode->openflags &= ~OF_PREALLOCATE;
}

/*---------------------------------------------------------------------------*/
int ChainExtentCheck(xtvfsFile handle)
/*!<
  \Description: Compares stream FAT cluster chain with extent table
				Currently is used only in test, could be used on Init (checkdisk).
  \Parameters: 
      \- handle : in : file handle
  \Returns: 1 if clusters match. 0 - if not.
\*---------------------------------------------------------------------------*/
{
	PC_FILE *		pfile;
	int				i, currentExtent;	
	CLUSTERTYPE		clno,		/* cluster number from extent file */
					cluster;	/* cluster number from FAT chain */
	XTVFSSTATUS		stat;
	XI64			offset;
	XDEBUG_DEFINE_FUNC(ChainExtentCheck)

	XI64SetLong(&offset, 0, 0);
	pfile	= pc_fd2file(handle, 0);
	cluster = pc_finode_cluster(pfile->pobj->plpart, pfile->pobj->finode);
	for(i = 0; XI64GR(&pfile->pobj->finode->fsize, &offset); i++){
		stat	= GetClusterByOffset(&offset, pfile, &clno, &currentExtent);
		if(stat || (cluster != clno)){
			XDBG_Printf("\n XTVFS@NDS:ChainExtentCheck stat = 0x%x, cluster = %lu != clno = %lu\n", 
							stat, cluster, clno);
			ASSERT_OR_PRINT_NO_DISK(!stat);
			ASSERT_OR_PRINT_NO_DISK(cluster == clno);
			return 0;
		}
		XI64Add(&offset, &offset, &pfile->pobj->plpart->xbytespcluster);
		cluster = pc_clnext(pfile->pobj->plpart , cluster);
	}
	return 1;
}

void XTVFS_RoundHole(
			   const XI64*	offset,
			   const XI64*	numbytes,
			   XI64*		roundedOffset,
			   XI64*		roundedNumbytes
			   )
{
	XDEBUG_DEFINE_FUNC(XTVFS_RoundHole)
	LPARTITION  *plpart = pc_prtno2prt(0, STREAM_PARTITION, 1);
	XI64	end;

	if(plpart){
		RoundHole(plpart, offset, numbytes, roundedOffset, roundedNumbytes, &end);
	} else {
		XDEBUG_ERROR_0(0u," XTVFS::XTVFS_RoundHole: plpart = 0!!!!! ");
		assert(plpart);
	}
}
