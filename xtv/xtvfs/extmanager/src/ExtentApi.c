/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Extent subsystem implementation.
   The file is actually divided into several parts, as follows :

  1. Extent Manager API functions (Prototypes are in extent.h header file).
    
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#include <string.h>
#include <stdio.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfs.h"
#include "xtvdisk.h"
#include "extent.h"
#include "xtvporting.h"
#include "xtvfsutil.h"
#include "freespace.h"
#include "extmanager.h"
#include "exttab_io.h"
#include "xtvfstest.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ExtentApi.c",XFS)  

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static XTVFSSTATUS    ExtentCutUpdateLinkedWindows(unsigned int ExtFileMemHandle, unsigned long CutTablesNumber);
static int            ExtentWindowIsUpdated (EXTENT_WINDOW* pwindow);
static void           ExtentWindowSetNotUpdated(EXTENT_WINDOW* pwindow);
static void           ExtentWindowSetUpdated(EXTENT_WINDOW* pwindow);

/*===========================================================================*/
CLUSTERTYPE FileSizeGet(EXTENT_WINDOW *pwindow)
/*!<
  \Description: Gets the file size (in sectors) from the FileSize field in the extent window.
                (Absolute Size, before any cut or divide).
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: File size (in clusters) if ok, 0xFF..FF if error.
\*---------------------------------------------------------------------------*/
{
	EXTENT*			extent_table;
	unsigned long	extent_last;
	XDEBUG_DEFINE_FUNC(FileSizeGet); 
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return ((unsigned long)(-1)) ;
	}
	else {
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf("SZ@NDS FileSizeGet: window = %d, size = %u \n",(int)(pwindow - s_ExtentWindowPoolMem) + 1, pwindow->FileSizeCl);
#endif
		/* Validate the size. This validation is correct if the window contains the last extent table.
		If it is not, the validation is not 100% reliable, but worth to do anyway */
		extent_table = pwindow->ExtentTable;
		extent_last	 = pwindow->ExtentLast;
		if(extent_table[extent_last].cl_offset > pwindow->FileSizeCl) {
			XDEBUG_WARNING_6(01U, " ExtentLast = %lu, cl_offset = %lu TableNumber = %lu, TablesCount = %lu"
				"extent_table[extent_last].cl_offset = %lu > pwindow->FileSizeCl = %lu !!!!!",
					extent_last, extent_table[extent_last].cl_offset,
					pwindow->TableNumber, pwindow->TablesCount,
					extent_table[extent_last].cl_offset, pwindow->FileSizeCl);
			ASSERT_OR_PRINT_NO_DISK(extent_table[extent_last].cl_offset <= pwindow->FileSizeCl);
		}
		return pwindow->FileSizeCl;
	}
}

/*-------------------------------------------------------------*/
/* Internal functions              */
/*-------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
XTVFSSTATUS LinkedFilesSizeSet (EXTENT_FILE* pextent_file, unsigned long size)
/*!<
  \Description: Update file size in all the linked files windows. 
  \Parameters:
	\- pextentFile : in, Pointer to the extent file entry in the extent files pool
	\- size        : in, New stream file size (in sectors)
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LinkedFilesSizeSet) /* automatically added */ 
    EXTENT_FILE*	plinked_file;
	int             i=1;

	/* Is there linked files ? */
	if(pextent_file->LinkedNumber) {
		/* Yes, pass through all the extent windows and update the file size */
		plinked_file = GetExtentFile(pextent_file->LinkedNumber);
		while ((plinked_file != pextent_file) && (i<=MAX_LINKED) ) {
			FileSizeSet(plinked_file->pExtentWindow, size);
            plinked_file = GetExtentFile(plinked_file->LinkedNumber);
			i++;
		}
		if (plinked_file != pextent_file) {
/*			XDEBUG_ERROR_1(0u,"OB@NDS : LinkedFilesSizeSet : Linkes are not closed loop, file %d !!!!!",ExtFileMemHandle);*/
			return XTVFS_ERROR;
		}
	}
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
/*-------------------------------------------------------------*/
/* Internal functions for Extent Cut & Divide functions        */
/*-------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ExtentCutUpdateLinkedWindows(unsigned int ExtFileMemHandle, unsigned long CutTablesNumber)
/*!<
  \Description: Updates Linked file TablesCount and TableNumber according to number of cut
                 tables.
				If linked files' window are with extent table that was erased, we delete the window
				 and link the file to the given file window.

  \Parameters:
	\- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
	\- CutTablesNumber  : in,  Number of cut tables. 
  \Returns: XTVFS_SUCCEED if OK, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentCutUpdateLinkedWindows) /* automatically added */ 
	EXTENT_FILE   *pextent_file, *plinked_file;
	EXTENT_WINDOW *pextent_window, *plinked_window;
	EXTENT_WINDOW * pwindow[MAX_LINKED];
	XTVFSSTATUS   ret = XTVFS_SUCCEED;
	unsigned int  linked_num;
	int           i=1, j=0;

	/* Validate function arguments */
	if (WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert (!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}
    /* Get cut file pointers */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	pextent_window = pextent_file->pExtentWindow;
	if (!pextent_window || (pextent_window==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pextent_window && (pextent_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return XTVFS_ERROR;
	}
	/* Check if there are linked files */
	linked_num = pextent_file->LinkedNumber;
	if (!linked_num) {
		/* No linked file */
		return ret;
	}
	/* There are linked files */
	/* Mark cut file's window as updated */
    ExtentWindowSetUpdated(pextent_window);
	/* Loop on all the linked files, and update */
    while ( (linked_num!=ExtFileMemHandle) && (i<=MAX_LINKED) ){
		plinked_file = GetExtentFile (linked_num);
		plinked_window = plinked_file->pExtentWindow;
		if (!plinked_window || (plinked_window==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
			assert (plinked_window && (plinked_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
			return XTVFS_ERROR;
		}
	    /* If linked file's table number is equal or after the cut tables, and the window was not
		   already updated, just update the table number and the TablesCount. */
		if (plinked_window->TableNumber >= CutTablesNumber) {
			if (!ExtentWindowIsUpdated(plinked_window)) {
				/* Just update the TableNumber and TablesCount fields, and mark the window as updated */
				plinked_window->TableNumber -= CutTablesNumber;
				plinked_window->TablesCount -= CutTablesNumber;
				ExtentWindowSetUpdated(plinked_window);
			}
		}
		else {
			/* No, table is one of the deleted tables. Keep the pointer to that window (in order 
			   to free it later) if it wasn't already kept, and linked the file to the window of 
			   the cut file */
			if (!ExtentWindowIsUpdated(plinked_window)) {
				pwindow[j] = plinked_window;
				j++;
				/* Mark the window us updated */
				ExtentWindowSetUpdated(plinked_window);
			}
            /* Link the file to the cut file window */
			plinked_file->pExtentWindow = pextent_window;
		}
		/* Move to next linked file */
		i++;
		linked_num = plinked_file->LinkedNumber;
	}
	/* Check that all gattered windows are not is use, and free them */
	if (j>0) {
		/* There were window with tables that were deleted */
		for (i=0; i<j; i++) {
			/* Check that the window not used by other linked file (shouldn't be used !) */
			FreeExtentWindow(pwindow[i]);

		}
	}
    
	/* Reset Window Updated Flag */
	i=1;
	linked_num = pextent_file->LinkedNumber;
	while ( (linked_num!=ExtFileMemHandle) && (i<=MAX_LINKED) ){
		plinked_file = GetExtentFile (linked_num);
		plinked_window = plinked_file->pExtentWindow;
		if (!plinked_window || (plinked_window==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
			assert (plinked_window && (plinked_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
			return XTVFS_ERROR;
		}
		ExtentWindowSetNotUpdated(plinked_window);
		i++;
		linked_num = plinked_file->LinkedNumber;
	}

	/* Validate full loop linked */
	if (linked_num != ExtFileMemHandle) {
		XDEBUG_ERROR_1(0u,"OB@NDS : ExtentCutUpdateLinkedWindows : Linked files not closed the loop, file %d !!!!!",
			ExtFileMemHandle);
		return (XTVFS_ERROR);
	}
	return (ret);
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS ExtentFileCutTables(unsigned int ExtFileMemHandle, unsigned long CutTablesNumber)
/*!<
  \Description: Removes CutTablesNumber number of tables from the beginning of the extent file on
                 the disk. Update TablesCount and TableNumber of current file and linked files
				 (if there are), and there PC_FILE structures.
				If linked files, window are with extent table that was erased, we delete the window
				 and link the file to the given file window.

  \Parameters:
	\- ExtFileMemHandle : in,  Extent file memory handle (index to extent files pool)
	\- CutTablesNumber  : in,  Number of cut tables. 
  \Returns: XTVFS_SUCCEED if OK, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentFileCutTables) /* automatically added */ 

    EXTENT_FILE    *pextent_file;
	EXTENT_WINDOW  *pextent_window;
	XTVFSSTATUS    ret;
	/* Declare variables, to validate the extent file size before and after the cut */
	XI64	       xsize;
	XULONG	       low_before, low_after, cut_size;
	long	       high;
	unsigned int   linked_file,writeExtFileMemHandle = 0;
	unsigned long  table_number;

	/* Validate function arguments */
	if (WrongExtFileMemHandle(ExtFileMemHandle)) {
		assert (!WrongExtFileMemHandle(ExtFileMemHandle));
		return XTVFS_ERROR;
	}
    /* Get cut file pointers */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	pextent_window = pextent_file->pExtentWindow;
	if (!pextent_window || (pextent_window==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pextent_window && (pextent_window!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return XTVFS_ERROR;
	}
	/* Validate that table size is an integer number of clusters */
	assert ( !(EXTENT_TABLE_SIZE%(64*512)) );
	/* Validate CutTablesNumber is less than TablesCount */
	if (CutTablesNumber >= pextent_window->TablesCount) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ExtentFileCutTables: too many tables to cut (=%lu), TablesCount = %lu !!!!!", 
			CutTablesNumber,pextent_window->TablesCount);
		assert (CutTablesNumber < pextent_window->TablesCount);
		return XTVFS_ERROR;
	}
	/* If we are going to cut all tables except the last one (which has not yey been written to
	   the disk, we must write it now, because after the cut this will be the only data in the file */
	if (CutTablesNumber == (pextent_window->TablesCount - 1)) { 
		/* Yes, cut all tables till The last table   
		   In order to keep the write handle updated, get it and write the last table by using
		    this handle */
		linked_file = pextent_file->LinkedNumber;
		if (!linked_file) {
			/* No linked file, write the last table using the chop handle */
			writeExtFileMemHandle = ExtFileMemHandle;
		}
		else {
			/* There are linked file. Search for write type handle */
			while (linked_file != ExtFileMemHandle) {
				if ( GetExtentFile(linked_file)->bWrite ) {
					if (!writeExtFileMemHandle) {
						writeExtFileMemHandle = linked_file;
					} else{			/* possibly play driver used XFS_MODE_RDWR in place of XFS_MODE_RD_ONLY */
						/* write handle is the most adwanced */
						table_number = GetExtentFile(linked_file)->pExtentWindow->TableNumber;
						if( table_number > GetExtentFile(writeExtFileMemHandle)->pExtentWindow->TableNumber){			
								writeExtFileMemHandle = linked_file;
						}
						XDEBUG_WARNING_1(0u,"OB@NDS : ExtentFileCutTables : too many write handles linked_file = %d",	linked_file);								/* we are OK but better to request to change */ 
					}
				}
				linked_file = GetExtentFile(linked_file)->LinkedNumber;
			}
		}
		/* Write the last table to the disk (if needed. Not needed when only Read & Chop handles exists, and
		    in this case writeExtFileMemHandle = 0 ) */
		if (writeExtFileMemHandle) {
			/* Write handle exists. Write the table to disk */
			ret = ExtentWriteTableToDisk(writeExtFileMemHandle);
			assert(!ret);
		}
	}

    /* Get size of extent file before the cut */
	GetSizeWithoutLoc(pextent_file->Handle, &xsize);
	XI64GetLong(&xsize, &high, &low_before);
	cut_size = (CutTablesNumber*EXT_TABLE_SIZE);
	/* Set current file pointer after the cut point (first bring the pointer to the start of the
	   file to cause the seek to work even if the current offset is in place */
	XI64SetLong(&xsize, 0, 0);
	ret = po_lseek(pextent_file->Handle, &xsize , XFS_SEEK_MODE_SET, 0);
	assert(!ret);
	XI64SetLong(&xsize, 0, cut_size);
	ret = po_lseek(pextent_file->Handle, &xsize , XFS_SEEK_MODE_SET, 0);
	assert(!ret);
	/* Cut the unnecessary tables */
	ret = CutDataHead(pextent_file->Handle, cut_size);
	if(ret) {
		XDEBUG_ERROR_1(0u,"OB@NDS : ExtentFileCutTables: CutDataHead failed ret = 0x%x !!!!!", ret);
		assert(!ret);
		return ret;
	}

	ret = ExtentUpdate(ExtFileMemHandle, CutTablesNumber);
	if(ret) {
		XDEBUG_ERROR_1(0u,"SZ@NDS : ExtentFileCutTables: ExtentUpdate failed, ret = 0x%x !!!!!", ret );
		assert(!ret);
		return ret;
	}

	/* Get size of extent file after the cut */
	GetSizeWithoutLoc(pextent_file->Handle, &xsize);
	XI64GetLong(&xsize, &high, &low_after);
	/* Validate the difference between the sizes */
	if ((low_before - low_after) != (CutTablesNumber*EXT_TABLE_SIZE)) {
		assert((low_before - low_after) == (CutTablesNumber*EXT_TABLE_SIZE));
		return XTVFS_ERROR;
	}
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS: ExtentFileCutTables: ext filesize = %d\n", low_after);
#endif
	/* Update TableNumber and TablesCount fields */
	pextent_window->TableNumber -= CutTablesNumber;
	pextent_window->TablesCount -= CutTablesNumber;
	/* If there are linked files, needs to update them also.
	   Note that if they hould in their window a table which just been deleted, we delete this
	    window, and linked them to the cut file window */
	if(pextent_file->LinkedNumber) {
		ret = ExtentCutUpdateLinkedWindows(ExtFileMemHandle,CutTablesNumber);
		if (XTVFS_SUCCEED !=ret ) {
		XDEBUG_ERROR_3(0u,"OB@NDS : ExtentFileCutTables : Failed to update Linked files , file=%d, CutTablesNumber = %lu status = %d !!!!!",
				ExtFileMemHandle,CutTablesNumber,ret);

		}
	}
	return ret;
}

/*---------------------------------------------------------------------------*/
static int ExtentWindowIsUpdated (EXTENT_WINDOW* pwindow)
/*!<
  \Description: Returns window's Updated indication  
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: 0 - if not Updated, other - if Updated
\*---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
		return 0;
	}
	else{
		return (int)(pwindow->Flags & WINDOW_UPDATED_FLAG);
	}
}
/*---------------------------------------------------------------------------*/
static void ExtentWindowSetUpdated(EXTENT_WINDOW* pwindow)
/*!<
  \Description: Sets window's Updated indication to TRUE.
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
	} else {
		pwindow->Flags |= WINDOW_UPDATED_FLAG;
	}
	return;
}
/*---------------------------------------------------------------------------*/
static void ExtentWindowSetNotUpdated(EXTENT_WINDOW* pwindow)
/*!<
  \Description: Sets window's Updated indication to not Updated.
  \Parameters:  
	\- pwindow : in, Pointer to extent window entry in the extent windows pool
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	if (!pwindow || (pwindow==(EXTENT_WINDOW*)ENTRY_ALLOCATED)) {
		assert (pwindow && (pwindow!=(EXTENT_WINDOW*)ENTRY_ALLOCATED));
	} else {
		pwindow->Flags &= ~WINDOW_UPDATED_FLAG;
	}
	return;
}

