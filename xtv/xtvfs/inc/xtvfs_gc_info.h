/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


#ifndef _XTVFS_GC_INFO_H_
#define _XTVFS_GC_INFO_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xsector.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Garbage collection information */
typedef struct GcInfo {
	XI64			CurOffset;			/*	GC: offset of the current Range, Truncate: exact max offset */
	XI64			CurNumbytes;		/*	number of bytes to delete */
	XI64			TotalOffset;		/*	GC:offset of the known so far (including current)Range to delete
											Truncate: rounded up max offset*/
	XI64			TotalNumbytes;		/*	known so far (including current)number of bytes to delete  */
	CLUSTERTYPE		ClnoBefore;			/*	The last cluster number in the FAT file chain before the 
												freed range, 0 if at the beginning of the file */
	CLUSTERTYPE		ClnoAfter;			/*	The first cluster number in the FAT file chain after the freed range */
	CLUSTERTYPE		ClnoStart;			/*	The first freed range cluster number in the FAT file chain */
	xtvfsFile		Handle;				/*	The file handle */
	LPARTITION*		plpart;				/*	The stream virtual partition LPARTITION* */ 
	PC_FILE*		pfile;				/*	The stream file PC_FILE* */
    EXTENT_FILE*	pExtentFile;		/*	The extent file EXTENT_FILE* */
	long			TablesCount;		/*	Number of extent tables for the related stream file. */
	long			TableBefore;		/*	Number of table for ClnoBefore, -1 if TotalOffset = 0 */
	long			TableAfter;			/*	Number of table for ClnoAfter, TablesCount if hole is at EOF */
	unsigned long	ClusterOffsetAfter;	/*	The offset of the first sector after the hole */
	unsigned long	ClnoAfterTable0;		/*	The first sector in the table after the hole */
	unsigned long	ClusterOffsetAfterTable0;	/*	The offset of the first sector in the table after the hole */
	int				Flags;				/*	bitmap. see later GCINFO_GC_FLAG and GCINFO_RECLAIM_FLAG*/
	int				ExtentNumberBefore;	/*	extent number */
	int				ExtentNumberAfter;	/*	extent number */
} GCINFO;

/* GcInfo flags */
#define GCINFO_GC_FLAG		0x1	 /*	 if it is GC - Set, if Truncate - not set */
#define GCINFO_RECLAIM_FLAG	0x2	 /* set on reclaim */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
XTVFSSTATUS FreeDataRange(PC_FILE *	pfile, XULONG offset, XULONG size, long clusters2Free);
XTVFSSTATUS ExtentPrepareGC(GCINFO* gcInfo);
XTVFSSTATUS ExtentFreeRange(GCINFO* gcInfo);
XTVFSSTATUS GetClusterByOffset(const XI64 *offset, PC_FILE *pfile, CLUSTERTYPE *clno, 
									  int* currentExtent);
XTVFSSTATUS GetClusterBySectorOffset(PC_FILE *pfile, unsigned long sector_offset, CLUSTERTYPE *clno, 
									 int* currentExtent, XSECTOR* pactualLba);


/*	Same as XTVFS_FreeRange but without taking a semaphore. Used by internal components already locked.
*/
XTVFSSTATUS XTVFS_FreeRangeWithoutLock(
							xtvfsFile	handle,
							const XI64*	curOffset,
							const XI64*	curNumbytes,
							const XI64*	totalOffset,
							const XI64*	totalNumbytes);


#endif /* _XTVFS_GC_INFO_H_ */
