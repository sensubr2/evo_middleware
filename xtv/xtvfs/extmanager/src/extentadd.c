/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: ExtentAdd.c $    $Revision: 12 $
  VSS last change:    $Author: Szak $    $Date: 1/20/04 14:16 $    $Modtime: 1/13/04 17:59 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#endif /*ndef __KERNEL__*/

/* project include files */
#include "xtvfs.h"
#include "extent.h"
#include "extmanager.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("extentadd.c",XFS)


/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/* Internal functions */
static XTVFSSTATUS ExtentAddStep(EXTENT_FILE* pextent_file, unsigned long index, 
								 CLUSTERTYPE clOffset, unsigned long lbaStart);
static XTVFSSTATUS ExtentCheckStart(EXTENT_FILE* pextent_file, CLUSTERTYPE clOffset, 
									unsigned long lbaStart);
static XTVFSSTATUS ExtentAddNew(int ExtFileMemHandle , CLUSTERTYPE clOffset,
								CLUSTERTYPE clStart, int context);
static void UpdateLinkedFilesSize(int ExtFileMemHandle);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XTVFSSTATUS ExtentAddWithoutLoc(unsigned int ExtFileMemHandle, CLUSTERTYPE clOffset,
								CLUSTERTYPE clStart, CLUSTERTYPE size, int context)
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	CLUSTERTYPE		next_offset;
	XTVFSSTATUS		ret = XTVFS_SUCCEED;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtentAddWithoutLoc started, ExtFileMemHandle = %d, clOffset = %u, clStart = %u, size = %u, context = %d\n",
		ExtFileMemHandle, clOffset, clStart, size, context);
#endif   
    /* Validate function argument */
	if (WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert (!WrongExtFileMemHandle(ExtFileMemHandle));
		SetContextErr (context,XTVFS_E_ARGUMENT);
		return XTVFS_E_ARGUMENT;
	}
    /* Get pointer to extent file entry in extent files pool */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	/* Get pointer to extent window entry in extent windows pool */
	pextent_window	= pextent_file->pExtentWindow;
	if (!pextent_window || (pextent_window == (EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert(pextent_window && (pextent_window!= (EXTENT_WINDOW*)ENTRY_ALLOCATED));
		SetContextErr (context,XTVFS_ERROR);
		return XTVFS_ERROR;
	}
	/* The validation that last Stream file offset is equal to clOffset (offset of the new allocated block) 
	   was removed because clOffset is calculated, and there could be difference between them.
	   It is not a problem because we don't use it (just when init first table) */
/*	if (pextent_window->ExtentLast > 0) 
		assert(pextent_window->ExtentTable[pextent_window->ExtentLast].lba_offset == clOffset); */

    /* If it is the first extent element in the first table, and in case the first element
	   offset is != 0, initialize the extent table (write the extent element in table[0] and 
	    table[1] */
	ExtentCheckStart(pextent_file, clOffset, clStart); 
    /* Calculate the new end offset of the Stream file */
	next_offset = pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset + size;
	/* Check if the current extent starts exactly in the end of the last extent.
	   If yes, the new block is contiguous with the previous, and we can just increase the extent.
	   If not, the new block is not contiguous with the previous, we need a new extent element */
	if(clStart != pextent_window->ExtentTable[pextent_window->ExtentLast].cl_start){
		/* Not contiguous. Add new extent element to table */
		ExtentAddNew(ExtFileMemHandle, pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset, 
			clStart, context);
		/* Update the extent window pointer (might changes in the previous function */
		pextent_window	= pextent_file->pExtentWindow;
	}
	/* We got here in 2 possible cases :
	   1. We have a new extent element which was written.
	   2. We just need to expand the current last extent (because it contiguous).
	   In both cases, we need to update the last extent, which is the EOF extent elements 
	    (which contains the file size in the offset filed, and the last block lba in the lba_start
	     filed) */
	/* Fill in the current EOF extent */
	ExtentAddStep(pextent_file, pextent_window->ExtentLast, next_offset, clStart + size);
	/* Set the new file size in the window */
	FileSizeSet(pextent_window, pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset);
	/* If there are linked files, Update there files size */
	if(pextent_file->LinkedNumber > 0) {
		UpdateLinkedFilesSize(ExtFileMemHandle);
	}
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS : ExtentAddWithoutLoc finished :ExtFileMemHandle = %d, pextent_window->ExtentLast = %d, lba = %d, next_offset = %u\n",
				ExtFileMemHandle,pextent_window->ExtentLast, clStart + size, next_offset);
#endif
	SetContextErr (context, ret);
	return ret;
}
/*===========================================================================*/


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ExtentAddNew(int ExtFileMemHandle , CLUSTERTYPE clOffset,
								CLUSTERTYPE clStart, int context)

/*!<
  \Description: Add new extent element to the end of the current extent table (in the current
                extent window). This table must be the last table in the extent file. 
				Note : 
				1. If the table is full (ExtentLast>=LAST_EXTENT_NUMBER), we need to open a new 
				    table, and copy the last extent to the new table. 
				2. The Last Extent is EOF Extent (i.e, it contains the size of the file
				    as offset, and the lba address of the end of the file).
					Therefore each time we write a new extent, we actually overwrites it, and
					than write a new extent with updated data on the end of the file.
  \Parameters: 
	\- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool)
	\- clOffset        : in, Offset in file in sectors
	\- clStart         : in, LBA on disk
	\- context          : in, Context handle
  \Returns: XTVFS_SUCCEED if OK, other if error
\*---------------------------------------------------------------------------*/
{ 
	XDEBUG_DEFINE_FUNC(ExtentAddNew) /* automatically added */ 
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	EXTENT_FILE*    pextent_file;
	EXTENT_WINDOW*	pextent_window;
	unsigned long	last_extent;

	pextent_file = GetExtentFile (ExtFileMemHandle);
	pextent_window = pextent_file->pExtentWindow;
	last_extent = pextent_window->ExtentLast;

	/* If it is not the last table, exit with error */
	if (pextent_window->TableNumber != (pextent_window->TablesCount-1)){
		XDEBUG_ERROR_3(0u,"OB@NDS : ExtentAddNew : Not last table , file %d, TableNumber %lu, TablesCount %lu !!!!!",
			ExtFileMemHandle, pextent_window->TableNumber, pextent_window->TablesCount);
		SetContextErr (context, XTVFS_ERROR);
		return XTVFS_ERROR;
	}
    /* Write the new extent data (overwrite the previous EOF extent, which will be written again
	   later).
	   Note : ExtentAddStep will take care of writing the new/updated extent elements/tables to 
	            the disk.  
	   correct solusion in case of error is return error 
	   but leaved without check not to change current behavior */
	ExtentAddStep(pextent_file, pextent_window->ExtentLast, clOffset, clStart);
	/* If we just written the last entry in the extent file, it means that we need to open a new
	    table, and copy this extent element to the new table.    */
	if(last_extent >= LAST_EXTENT_NUMBER) {
		/* Yes, table is full. 
		   If window is shared with linked file, we need a new window */
		if(SameWindow(ExtFileMemHandle)) {	
			/* Yes, the window is shared. Open new window */
			ret = OpenNewWindow(pextent_file, &pextent_window, context);
			if(ret) {
				XDEBUG_ERROR_2(0u,"OB@NDS : ExtentAddNew : failed to open a new window, file %d, ret = %d !!!!!",
					ExtFileMemHandle, ret);
				SetContextErr (context,ret);
				return ret;
			}
			ExtentWindowSetInitialised(pextent_window);
		}

		/* we write the extent to disk right after we add it to ram.
           We use TableNumber for calculating the offset of this extent in extent file.
           since we add now the first extent of the new table we also need TableNumber to be updated */
		pextent_window->TableNumber = pextent_window->TablesCount;
		pextent_window->TablesCount++;

		/* Repeat writing the last extent to the new table, and update window parameters */
		ExtentAddStep(pextent_file, 0U, clOffset,clStart);
		last_extent = 0;
		/* Update Linked windows TablesCount Field */
		ret=UpdateLinkedTablesCount(ExtFileMemHandle, pextent_window->TablesCount);
	} 
	/* Update ExtentLast filed (to prepare it to write the EOF extent) */
	ExtentLastSet(pextent_window, last_extent + 1);
	SetContextErr (context,ret);
	return ret;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ExtentAddStep(EXTENT_FILE* pextent_file, unsigned long index,
								 CLUSTERTYPE clOffset, unsigned long lbaStart)
/*!<
  \Description: Set the specified extent element in the current extent table (in the
                current extent window).
				Flush the extent table to the disk .
  \Parameters:
      \- pextent_file   : in, Pointer to extent file entry in the extent files pool.
	  \- index          : in, Index to the the extent table to add the element.
 
	  \- clOffset      : in, Offset in file in sectors
	  \- lbaStart       : in, LBA on disk.
  \Returns: XTVFS_SUCCEED if OK, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	int             written, count_for_fsize, count_for_write;
	EXTENT_WINDOW*	pextent_window = pextent_file->pExtentWindow;
	XI64			offset;
	unsigned long	start_index;
	XDEBUG_DEFINE_FUNC(ExtentAddStep);

	/* Check that the extent element index within the table in within the limit */
	if (index >=MAX_EXTENTS_COUNT) {
		assert(index < MAX_EXTENTS_COUNT);
		return XTVFS_ERROR;
	}
    /* Validate that clOffset is bigger than the (index-1) extent element clOffset */
	if(index > 0) {
		assert(pextent_window->ExtentTable[index -1].cl_offset <= clOffset);
	}
	/* Set the extent elements values */
	pextent_window->ExtentTable[index].cl_offset	= clOffset;
	pextent_window->ExtentTable[index].cl_start	= lbaStart;
	/* If we need to write the extent table to disk, do it */

	start_index = (((index * EXTENT_SIZE) / 4096) * 4096)/EXTENT_SIZE ;	/* address for write should be 4k aligned */
	count_for_write = 4096; 											/* Extent write should be 4k aligned */
	count_for_fsize  = (int)(EXTENT_SIZE + (index - start_index)*EXTENT_SIZE);

	XI64SetLong(&offset, 0, pextent_window->TableNumber * EXTENT_TABLE_SIZE + start_index * EXTENT_SIZE);
	ret = po_lseek(pextent_file->Handle, &offset, XFS_SEEK_MODE_SET, 0);
	XERR_GO(XTVFS_SUCCEED == ret);
	ret = ExtentTableCheck(pextent_window);
	XERR_GO(XTVFS_SUCCEED == ret);
	ret = ExtentTableWrite(pextent_file, &pextent_window->ExtentTable[start_index].cl_offset,
						   count_for_write, count_for_fsize, &written);
    XDEBUG_LOW_REPORT_6(0u, " SZ@NDS: ExtentAdd writes to disk. start index = %lu (4k aligned), Num Written Extents = %d \n Last extent in File. Table: %lu ,Extent: %lu: \n Last Updated extent: last lba_offset = %lu, last lba_start = %lu",
		    		start_index,count_for_fsize/EXTENT_SIZE,pextent_window->TablesCount, pextent_window->ExtentLast,
				pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset,
				pextent_window->ExtentTable[pextent_window->ExtentLast].cl_start);
    

XDEBUG_EXIT_POINT
	return ret;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ExtentCheckStart(EXTENT_FILE* pextent_file, CLUSTERTYPE clOffset, 
									CLUSTERTYPE clStart)
/*!<
  \Description: If it is the first extent element in the first table, and clOffset != from
                 the table, initialize the extent table.
                Number of Extent Tables       = 1
				Extent Last                   = 0
				Add the first Extent Element  = {clOffset,clStart} (table index=0)
				Add the second Extent Element = {clOffset,clStart} (table index=1)
				Extent Last                   = 1
  \Parameters: 
	\- pextent_file : in, Pointer to extent file entry in extent files pool.
	\- clOffset    : in, Offset in file in sectors
	\- clStart     : in, LBA on disk
  \Returns: XTVFS_SUCCEED if OK, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	EXTENT_WINDOW*	pextent_window = pextent_file->pExtentWindow;

		if((pextent_window->ExtentLast == 0) && (pextent_window->TablesCount == 1)) {
		ret = ExtentAddStep(pextent_file, 0U, clOffset, clStart);
		ret = ExtentAddStep(pextent_file, 1U, clOffset, clStart);
			ExtentLastSet(pextent_window, 1);
		}

	return ret;
}
/*---------------------------------------------------------------------------*/
static void UpdateLinkedFilesSize(int ExtFileMemHandle)
/*!<
  \Description: Updates linked files size.
  \Parameters: 
	\- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool).
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window; 
	EXTENT_FILE*	plinked_file; 
	EXTENT_WINDOW*	plinked_window;
	int             i=1;
	int   linked_num;

	/* Validate function argument */
	if (WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert (!WrongExtFileMemHandle(ExtFileMemHandle));
		return;
	}
    /* Get pointers to extent file entry and window entry */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	pextent_window = pextent_file->pExtentWindow;
	linked_num = pextent_file->LinkedNumber;
	/* Is there are linked files ? */
	if (linked_num) {
		/* Yes */
		while ((linked_num!=ExtFileMemHandle) && (i<=MAX_LINKED)) {
			plinked_file = GetExtentFile (linked_num);
			plinked_window = plinked_file->pExtentWindow;
			if (!plinked_window || (plinked_window == (EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
				assert (plinked_window && (plinked_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
			}
			else {
				FileSizeSet(plinked_window, FileSizeGet(pextent_window));
				linked_num = plinked_file->LinkedNumber;
			}
			i++;
		}
		assert (linked_num==ExtFileMemHandle);
	}
	return;
}
/*---------------------------------------------------------------------------*/


	
	
