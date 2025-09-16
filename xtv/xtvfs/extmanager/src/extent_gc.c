/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Extent manager support for GC

  ===========================================================================
  
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "extent.h"
#include "extmanager.h"
#include "xtvfs_gc_info.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("extent_gc.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS ExtentPrepareGC(GCINFO* gcInfo)
/*!<
  \Description: Calculate some gcInfo fields: ClnoBefore, ExtentNumberBefore, TableBefore, 
				TablesCount, LbaAfter, ClnoAfter, TableAfter, ClusterOffsetAfter

  \Parameters: 
      \- gcInfo : in/out : Garbage collection information
	  \in: TotalOffset;TotalNumbytes;Handle, pfile, Flags
	  \out:	ClnoBefore, ClnoAfter, TablesCount; TableBefore; TableAfter, ExtentNumberBefore,
			LbaAfter, ClusterOffsetAfter;	
  \Returns: XTVFS_SUCCEED on success
			XTVFS_ERROR, on failure
\*---------------------------------------------------------------------------*/
{
	XI64			offset, one, x_sector_offset;
	XTVFSSTATUS		stat;
	EXTENT_WINDOW*	pextent_window = 0;
	int				extent_last;
	long			high;
	unsigned long	sector_offset;
	XDEBUG_DEFINE_FUNC(ExtentPrepareGC);

	XI64SetLong(&one, 0, 1);
	XI64SetLong(&offset, 0, 0);
	pextent_window		= gcInfo->pExtentFile->pExtentWindow;
	gcInfo->TablesCount = pextent_window->TablesCount;
	offset = (gcInfo->Flags & GCINFO_GC_FLAG) ? gcInfo->TotalOffset : gcInfo->CurOffset;

	if(XI64GE(&offset, &one)){
		XI64Sub(&offset, &offset, &one);
		stat = GetClusterByOffset(&offset, gcInfo->pfile, &gcInfo->ClnoBefore, &gcInfo->ExtentNumberBefore);
		if(stat){
			XDEBUG_ERROR_1(0u, " GetClusterByOffset failed for before, stat = 0x%x", stat);
			return stat;
		}
		pextent_window = gcInfo->pExtentFile->pExtentWindow;
		extent_last = (int)pextent_window->ExtentLast;
		if(extent_last <= gcInfo->ExtentNumberBefore){
			XDEBUG_ERROR_2(0u, "GetClusterByOffset return ExtentNumberBefore = %d >= ExtentLast = %d ", 
							gcInfo->ExtentNumberBefore, extent_last);
			XDEBUG_ERROR_2(0u, "pextent_window = 0x%p, pExtentFile->pExtentWindow = 0x%p",
							pextent_window, gcInfo->pExtentFile->pExtentWindow);
			XI64ShiftR(&x_sector_offset, &offset, 9);
			XI64GetLong(&x_sector_offset, &high, &sector_offset);
			XDEBUG_ERROR_3(0u, "FileSize = %lu, sector_offset = %lu, GC=%d",
							pextent_window->FileSizeCl, sector_offset, (gcInfo->Flags & GCINFO_GC_FLAG));
			return XTVFS_ERROR;
		}

		/* Get pointer to extent window entry in the exttent windows pool */
		gcInfo->TableBefore = pextent_window->TableNumber;
	} else {	/* beginning of the file */
		gcInfo->TableBefore			= -1;
		gcInfo->ClnoBefore			= 0;
		gcInfo->ExtentNumberBefore	= -1;
	}
	if(gcInfo->Flags & GCINFO_GC_FLAG){
		XI64Add(&offset, &gcInfo->TotalOffset, &gcInfo->TotalNumbytes);
		stat = GetClusterByOffset(&offset, gcInfo->pfile, &gcInfo->ClnoAfter, &gcInfo->ExtentNumberAfter);
		pextent_window	= gcInfo->pExtentFile->pExtentWindow;
		gcInfo->TableAfter = pextent_window->TableNumber;
		gcInfo->ClusterOffsetAfterTable0 = pextent_window->ExtentTable[0].cl_offset;
		gcInfo->ClnoAfterTable0 		 = pextent_window->ExtentTable[0].cl_start;
		if(stat){
			if(XTVFS_E_EOF == stat){
				/* we don't change ->TableAfter, living it to be equal to 
					->TableNumber to avoid GC of the last extent table    */
				gcInfo->ClnoAfter	= 0;
			} else {
				XDEBUG_ERROR_1(0u, "GetClusterByOffset failed for after, stat = 0x%x", stat);
				return stat;
			}
		}
	} else { /* Truncate */
		gcInfo->TableAfter = gcInfo->TablesCount;
		Cluster2BytesClusterStreamOfset(pextent_window->FileSizeCl, &offset);
		XI64Sub(&gcInfo->CurNumbytes, &offset, &gcInfo->CurOffset);
	}
	XI64Add(&offset, &gcInfo->TotalNumbytes, &gcInfo->TotalOffset);
	gcInfo->ClusterOffsetAfter = Bytes2ClusterStreamOfset(&offset);
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ExtentBeforeAndAfterUpdate(GCINFO* gcInfo)
/*!<
  \Description: Update extent tables before and after hole to prevent endless loop.
				Keep true invariant after extent file compression: the last extent in 
				previous table is equal to the first extent in the next table
  \Parameters: 
      \- gcInfo : in : Garbage collection information
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	EXTENT_WINDOW*	pextent_window;
	unsigned long	last_extent;
	XTVFSSTATUS		stat;

	if((!gcInfo->ClnoAfter) || (!gcInfo->ClnoBefore)){
#ifdef DEBUG
		XDBG_Printf("XTVFS::ExtentBeforeAndAfterUpdate ClnoAfter = %d, ClnoBefore = %d, skip\n", 
			gcInfo->ClnoAfter, gcInfo->ClnoBefore);
#endif
		return XTVFS_SUCCEED;
	}

	stat = ExtentGetTable(gcInfo->pfile->ext_file_mem_handle, (int)gcInfo->TableBefore, -1);
	if(stat){
		XDBG_Printf("XTVFS::ExtentBeforeAndAfterUpdate ExtentGetTable failed for before, stat = 0x%x\n", stat);
		return stat;
	}
	pextent_window	= gcInfo->pExtentFile->pExtentWindow;
	last_extent		= pextent_window->ExtentLast;
	pextent_window->ExtentTable[last_extent].cl_offset		= gcInfo->ClusterOffsetAfterTable0;
	pextent_window->ExtentTable[last_extent].cl_start		= gcInfo->ClnoAfterTable0;
#ifdef DEBUG
	XDBG_Printf("XTVFS::ExtentBeforeAndAfterUpdate cl_offset = %lu, cl_start = %lu, last_extent = %d\n", 
			pextent_window->ExtentTable[last_extent].cl_offset,		
			pextent_window->ExtentTable[last_extent].cl_start, last_extent);		
#endif
	return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS UpdateWindowGC(
					EXTENT_WINDOW *pextentWindow,
					unsigned long firstDeletedTable, 
					unsigned long deletedTablesCount,
					unsigned long totalTablesCount,		/* new total Tables Count (after GC) */
					CLUSTERTYPE   fileSize				/* stream file size */
					)
/*!<
  \Description: Update extent window after GC / Truncate
  \Returns: XTVFS_SUCCEED on success
			XTVFS_ERROR, if the current table was deleted
\*---------------------------------------------------------------------------*/
{
	unsigned long	last_deleted_table = firstDeletedTable + deletedTablesCount - 1;
	XTVFSSTATUS		stat = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(UpdateWindowGC);

	pextentWindow->FileSizeCl	  = fileSize;
	if(pextentWindow->TablesCount == totalTablesCount){
		return XTVFS_SUCCEED;	/* window was updated */
	}
	pextentWindow->TablesCount = totalTablesCount;
	if( (pextentWindow->TableNumber > last_deleted_table) || 	/* Could be both on GC and truncate */
		( (pextentWindow->TableNumber == last_deleted_table) && /* Should be only on truncate */
		  (last_deleted_table == totalTablesCount)				/* Could be only on truncate */
		)){
		pextentWindow->TableNumber -= deletedTablesCount;
	} else {
		XERR_GO(pextentWindow->TableNumber < firstDeletedTable);
	}
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return stat;
}
/*---------------------------------------------------------------------------*/
XTVFSSTATUS ExtentFreeRange(GCINFO* gcInfo)
/*!<
  \Description: Decrease extent file if minimum one table could be freed
  \Parameters: 
      \- gcInfo : in :Garbage collection information
  \Returns: XTVFS_SUCCEED on success
			XTVFS_ERROR, on failure
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentFreeRange) /* automatically added */ 
	long			start;			/* the number of the first table to be freed */
	long			tables2free;	/* count of tables to be freed */
	LPARTITION*		plpart;
	PC_FILE*		pextent_pc_file;
	XTVFSSTATUS		stat = XTVFS_ERROR;
	EXTENT_WINDOW*	pextent_window;
	int				ext_file_mem_handle;
	unsigned long	total_tables_count;
	CLUSTERTYPE		file_size, max_offset_in_clusters, last_extent_size;
	XI64			xmax_offset_rolled_up_to_cluster, x1;

	start = gcInfo->TableBefore + 1;
	tables2free = gcInfo->TableAfter - start;
	if(tables2free < 0){
		tables2free = 0;
	}
	pextent_pc_file = pc_fd2file(gcInfo->pExtentFile->Handle, PO_WRONLY|PO_RDWR);
	XERR_GO(pextent_pc_file);
	XERR_GO(pextent_pc_file->pobj);
	
	if(tables2free > 0){
		if(gcInfo->Flags & GCINFO_GC_FLAG){	
			stat = ExtentBeforeAndAfterUpdate(gcInfo);
			XERR_GO(XTVFS_SUCCEED == stat);
		}
		plpart = pextent_pc_file->pobj->plpart;
		stat = FreeDataRange(pextent_pc_file, start * plpart->bytespcluster,
					 tables2free * plpart->bytespcluster, tables2free);
		XERR_GO(XTVFS_SUCCEED == stat);
	}

	ext_file_mem_handle = gcInfo->pfile->ext_file_mem_handle;
	pextent_window = gcInfo->pExtentFile->pExtentWindow;
	file_size = pextent_window->FileSizeCl;
	if(!(gcInfo->Flags & GCINFO_GC_FLAG)){	/* truncate requests change of the last extent, round max_offset_in_sectors up cluster size */
		XI64SetLong(&x1, 0, 1);
		XI64Add(&xmax_offset_rolled_up_to_cluster, &gcInfo->CurOffset, &gcInfo->plpart->xbytespcluster);
		XI64Sub(&xmax_offset_rolled_up_to_cluster, &xmax_offset_rolled_up_to_cluster, &x1);
		max_offset_in_clusters = Bytes2ClusterStreamOfset(&xmax_offset_rolled_up_to_cluster);
		pextent_window->ExtentLast	= ((unsigned long) gcInfo->ExtentNumberBefore) + 1;
		file_size					= max_offset_in_clusters;
		last_extent_size			= max_offset_in_clusters - pextent_window->ExtentTable[pextent_window->ExtentLast - 1].cl_offset;
		pextent_window->ExtentTable[pextent_window->ExtentLast].cl_start = 
			pextent_window->ExtentTable[pextent_window->ExtentLast - 1].cl_start + last_extent_size;
		pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset = max_offset_in_clusters;
	}
	/* update window parameters of the file and linked files */
	total_tables_count = pextent_window->TablesCount - tables2free;
	stat = UpdateWindowGC(pextent_window, start, tables2free, total_tables_count, file_size);
	XERR_GO(XTVFS_SUCCEED == stat);
		/*	if the total offset is 0, we update the the extent file that the head of the file was cut. */
		if((gcInfo->Flags & GCINFO_GC_FLAG) && XI64Equal0(&gcInfo->TotalOffset)){
			/* Update element 0 in first table */
		pextent_window->ExtentTable[0].cl_offset = gcInfo->ClusterOffsetAfter;
		pextent_window->ExtentTable[0].cl_start = gcInfo->ClnoAfter;
			/* Update Blade */
		FileOffsetSet(gcInfo->pExtentFile, gcInfo->ClusterOffsetAfter, gcInfo->ExtentNumberAfter);
		}	
		stat = UpdateLinkedTables(ext_file_mem_handle, start, tables2free, total_tables_count, file_size);
	XERR_GO(XTVFS_SUCCEED == stat);
			stat = ExtentWriteTableToDisk(ext_file_mem_handle);
			/* for the last table the previous ext. file siaze calculations were wrong, fix it */
	XERR_GO(XTVFS_SUCCEED == stat);
				if((pextent_window->TablesCount - pextent_window->TableNumber) == 1){
					stat = po_truncate(gcInfo->pExtentFile->Handle, &pextent_pc_file->fptr);
					if(XTVFS_SUCCEED != stat){
						XDEBUG_ERROR_1(0u,"SZ@NDS:ExtentFreeRange:po_truncate failed, stat = 0x%x!!!!!", stat);
					}
				}

XDEBUG_EXIT_POINT
	return stat;
}

/*===========================================================================*/
XTVFSSTATUS UpdateLinkedTables(
					   int				extFileMemHandle,	/* Extent file memory handle (index to extent files pool) */
					   unsigned long	firstDeletedTable, 
					   unsigned long	tablesCount,		/* number of tables to decrease TablesCount field */
					   unsigned long	totalTablesCount,
					   CLUSTERTYPE		fileSize
					   )
/*!<
  \Description: Updates linked windows . 
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(UpdateLinkedTables)
	int            linked_num, i=1; 
	EXTENT_FILE    *plinked_file, *pextent_file;
	XTVFSSTATUS    ret=XTVFS_SUCCEED;

	/* Check functions arguments */
 	if(WrongExtFileMemHandle(extFileMemHandle)) {
		assert(!WrongExtFileMemHandle(extFileMemHandle));
		return XTVFS_ERROR;
	}
	/* Get pointer to extent file entry in extent files pool */
	pextent_file = GetExtentFile (extFileMemHandle);
    /* Check if there are linked files */
	if ( !pextent_file->LinkedNumber ) {
		/* No linked files, just exit */
		return ret;
	}
	/* There are linked files */
    linked_num = pextent_file->LinkedNumber;
	if (WrongExtFileMemHandle(linked_num)) {
		assert (!WrongExtFileMemHandle(linked_num));
		return XTVFS_ERROR;
	}
    while ( (linked_num != extFileMemHandle) && (i<=MAX_LINKED) ){
		/* Update the TablesCount of the linked file */
		plinked_file = GetExtentFile(linked_num);
		ret = UpdateWindowGC(plinked_file->pExtentWindow, firstDeletedTable, tablesCount, totalTablesCount, fileSize);
		if(ret){
			FreeExtentWindow(plinked_file->pExtentWindow);
			plinked_file->pExtentWindow = pextent_file->pExtentWindow;
			XDEBUG_ERROR_0(0u,"XTVFS::UpdateLinkedTables : window was freed, using from GC !!!!!");
		}
		/* Get the next linked number */
		linked_num = plinked_file->LinkedNumber;
		if (WrongExtFileMemHandle(linked_num)) {
			assert (!WrongExtFileMemHandle(linked_num));
			return XTVFS_ERROR;
		}
		i++;
	}
	/* Check that linked files loop is closed */
	if ( linked_num != extFileMemHandle ){
		XDEBUG_ERROR_1(0u,"OB@NDS : UpdateLinkedTablesCount : Linkes are not closed loop, file %d !!!!!",extFileMemHandle); 
		ret = XTVFS_ERROR;
	}
	return ret;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS GetClusterByOffset(const XI64 *offset, PC_FILE *pfile, CLUSTERTYPE *clno, 
									  int* currentExtent)
/*!<
  \Description: find  the value of cluster corresponding to the given  offset
  \Parameters: 
      \- offset : in : file byte offset
      \- pfile :  in : stream file PC_FILE *
      \- clno :  out : cluster number corresponding to the given  offset
      \- currentExtent : out : the number of the extent, including the offset
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	CLUSTERTYPE size;
	CLUSTERTYPE	next_cluster, cluster_offset;
	cluster_offset = Bytes2ClusterStreamOfset(offset);

	return  ExtentGetWithoutLock(pfile->ext_file_mem_handle, cluster_offset, &size,  
								currentExtent, clno, &next_cluster, -1);
}
