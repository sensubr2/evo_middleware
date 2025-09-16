/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: ExtentCpyTab.c $    $Revision: 1 $
  VSS last change:    $Author: Szak $    $Date: 3/22/04 10:00 $    $Modtime: 3/18/04 11:05 $
  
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
#include "xtvfs.h"
#include "extent.h"
#include "extmanager.h"
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("extnetcpytab.c",XFS)

typedef enum CopyTablesResult{
	COPY_TABLES_ERROR = 0,
	COPY_TABLES_IN_PROGRESS,	/* NOT all is copied (division point is NOT achieved) */
	COPY_TABLES_COMPLETE				/* all IS copied (division point IS achieved) */
} COPY_TABLES_RESULT;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static EXTENT_FILE* CheckAndGetExtentFile(int ExtFileMemHandle, unsigned int newExtFileMemHandle, int	context);
/*---------------------------------------------------------------------------*/
/*!<
  \Description: Copy  the full tables
  \Returns:		COPY_TABLES_RESULT
\*---------------------------------------------------------------------------*/
static COPY_TABLES_RESULT ExtentCopyFullTables(
				int				ExtFileMemHandle,						/* in,  Extent file memory handle (index to extent files pool) */
				unsigned int	newExtFileMemHandle,					/* in,  New Extent file memory handle (index to extent files pool) */
				unsigned long	next_cut_cluster_offset,						/* in,  division offset */
				int*			pfirstExtent,							/* in/out. in: the number of the first extent to be copied; out - the last copied extent */
				int				context,									/* in,  Context handle	*/
				unsigned long	*plastCopiedClusterNumber				/* out, last copied Cluster number, valid only on return with COPY_TABLES_COMPLETE */
				);
/*---------------------------------------------------------------------------*/
/*!<
  \Description: One extent Table Copy, from a specified first extent element to a specified last element.
  \Returns: 1 on success, 0 on error
\*---------------------------------------------------------------------------*/
static COPY_TABLES_RESULT OneTableCopy(
				EXTENT_FILE*	pextent_file,							/* in,  file to be divided */
				unsigned int	newExtFileMemHandle,					/* in,  New Extent file memory handle (index to extent files pool) */
				int				firstExtent,							/* in,	the first Extent to be copied */ 
				int				lastExtent,								/* in,	the last Extent to be copied */ 
				unsigned long	next_cut_cluster_offset,						/* in,  division offset */
				unsigned long	*plastCopiedClusterNumber				/* out, last copied Cluster number, valid only on return with COPY_TABLES_COMPLETE */
			 );
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
unsigned long ExtentCopyTables(int ExtFileMemHandle, unsigned long size, unsigned int	newExtFileMemHandle, 
									 int context)
/*!<
  \Description: Copies beginning of the current extent file to a new extent file.
                Returnes number of the last copied cluster.
				Updated Blade of original file, and element 0 of original file in the last 
				 current table (which will be the first table later).


  \Parameters:
	\- ExtFileMemHandle    : in,  Extent file memory handle (index to extent files pool)
	\- size                : in   Relative size to be divided (in clusters) (starting from current 
	                               beginning of the file)
    \- newExtFileMemHandle : in,  New Extent file memory handle (index to extent files pool)
	\- context             : in,  Context handle 
  \Returns: Number of last copied cluster (of Stream file), 0 on error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ExtentCopyTables) /* automatically added */ 
	EXTENT_FILE		*pextent_file;
	unsigned long	next_cut_cluster_offset, res, next_cut_cluster;
	int				extent_number, copy_start, copy_start_from_extent_table,
					extent_including_or_starting_from_division, extent_starting_from_or_after_division;
	EXTENT_WINDOW*	pextent_window;
	EXTENT*			pextent;
	EXTENT*         ptable;
	XTVFSSTATUS		status;
	COPY_TABLES_RESULT	ret = COPY_TABLES_ERROR;
	unsigned long	clno, unused_next_clno, last_copied_cluster_number = 0;
	int				b_divide_in_the_middle_of_the_extent = 0;

	/* Get the pointer to 0'th extent table */
	pextent_file = CheckAndGetExtentFile(ExtFileMemHandle, newExtFileMemHandle, context);
	XERR_GO(pextent_file);
	pextent_window	= pextent_file->pExtentWindow;
	ptable = pextent_window->ExtentTable;
	/* Find the current cut point (minimum offset) - after all past cut or divide, and beofre
	   the current divide */
	copy_start = pextent_file->pCuttingEdge->ExtentNumber;
	if((copy_start<0) || ( ((unsigned int) copy_start) >= MAX_EXTENTS_COUNT)) {
		XDEBUG_ERROR_1(0u," SZ@NDS !!!!! ExtentCopyTables: copy_start = %d", copy_start);
		XERR_GO(0);
	}
	/* Get pointer to first real extent element of the current file */
	pextent = &ptable[copy_start]; 
	/* and validate it */
	if((pextent->cl_offset > pextent_file->pCuttingEdge->FileOffsetCl) || (copy_start >= (int)pextent_window->ExtentLast)) {
		/* copy_start seems to be wrong, try to find correct */
		status = ExtentGetWithoutLock(ExtFileMemHandle, pextent_file->pCuttingEdge->FileOffsetCl, 
					   &res, &copy_start_from_extent_table, &clno, &unused_next_clno, context);
		pextent_window	= pextent_file->pExtentWindow;
		SetContextErr (context, status);
		XERR_GO(XTVFS_SUCCEED == status);
		if(copy_start_from_extent_table != copy_start) {		
			/* copy_start is not correct. Report and fix */
			XDEBUG_ERROR_2(0u," SZ@NDS !!!!! ExtentCopyTables: copy_start_from_extent_table = %d != copy_start = %d", 
							copy_start_from_extent_table, copy_start);
			copy_start = copy_start_from_extent_table;
		}
		/* Refresh the pointers */
		ptable = pextent_window->ExtentTable;
		pextent	= &ptable[copy_start]; 
	}
	/* Update the first real extent element of the original file (for case that minimum offset 
	    is in the middle of extent) 
	  cl_start  = cl_start + (MinOffset-cl_offset) 
	  cl_offset = MinOffset  */
	pextent->cl_start += FileOffsetGet(pextent_file) - pextent->cl_offset; /* we don"t use before */
	pextent->cl_offset = FileOffsetGet(pextent_file);
	/* If now there is no difference between the current extent and the next extent, pass to the
	    next extent. This is for case that the MinOffset is exactly in the end of the current extent. */
	if((ptable[copy_start + 1].cl_offset - ptable[copy_start].cl_offset) == 0) {
		copy_start++;
	}
	/* Calculate the original file's next cut point */
	next_cut_cluster_offset = FileOffsetGet(pextent_file) + size;

	/* copy tables before table with devision point */
	ret = ExtentCopyFullTables(ExtFileMemHandle, newExtFileMemHandle, next_cut_cluster_offset,
		&copy_start, context, &last_copied_cluster_number); 
	XERR_GO(ret != COPY_TABLES_ERROR);

	/* Refresh pointers */
	pextent_window = pextent_file->pExtentWindow;
	ptable = pextent_window->ExtentTable;
	/* Not related Validation check : If last table of original file, check table consistency */
	if(pextent_window->TableNumber == (pextent_window->TablesCount - 1)) {
		unsigned long cl_offset = pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset;
		unsigned long file_size	= FileSizeGet(pextent_window);
		if(cl_offset != file_size) {
			XDEBUG_ERROR_3(0u," SZ@NDS !!!!! ExtentCopyTables: ExtentLast = %lu, cl_offset = %lu != file_size =%lu",
						pextent_window->ExtentLast, cl_offset, file_size);
			assert(cl_offset == file_size);
		}
	}
 	if(ret == COPY_TABLES_IN_PROGRESS){
	/* Now copy from the table within the divide point is */
	if (pextent_window->ExtentLast >= MAX_EXTENTS_COUNT) {
			SetContextErr (context,XTVFS_ERROR);
			ASSERT_ERROR(pextent_window->ExtentLast < MAX_EXTENTS_COUNT);
	}

	/* find the last element to copy */
		for(extent_number = copy_start; 
			(ptable[extent_number+1].cl_offset < next_cut_cluster_offset) &&
				(extent_number < (int)pextent_window->ExtentLast) ; 
			extent_number++); 
		assert((extent_number < (int)pextent_window->ExtentLast));

		extent_starting_from_or_after_division = extent_number+1;			/* extent, starting from or after cut point*/

		b_divide_in_the_middle_of_the_extent = 
			(ptable[extent_starting_from_or_after_division].cl_offset > next_cut_cluster_offset);

		/* copy part [copy_start ... extent_starting_from_or_after_division] of the extent table */
		ret = OneTableCopy(pextent_file, newExtFileMemHandle, copy_start, 
							extent_starting_from_or_after_division, 
							next_cut_cluster_offset, &last_copied_cluster_number);
 	} else{	/* COPY_TABLES_COMPLETE */
		extent_starting_from_or_after_division = copy_start;
 	}
 	
	
	XERR_GO(ret == COPY_TABLES_COMPLETE);
	/* Finished copy the extent elements to the new extent file.
	   Now update original file */
	/* Calculate the new cl_start of the original file and Set the Blade*/
	if(b_divide_in_the_middle_of_the_extent){		/* cut point in the middle of the extent extent_number-1 */
		next_cut_cluster = last_copied_cluster_number + 1;

		extent_including_or_starting_from_division = extent_starting_from_or_after_division - 1;
 	} else {		/* extent_starting_from_or_after_division starts from division */
		next_cut_cluster = ptable[extent_starting_from_or_after_division].cl_start;
		if(extent_starting_from_or_after_division == LAST_EXTENT_NUMBER){ /* the new file will start from the next table */
			status = ExtentGetTable (ExtFileMemHandle, (int)(pextent_window->TableNumber + 1),context);
			if (XTVFS_SUCCEED != status) {
				XDEBUG_ERROR_2(0u,"SZ@NDS : ExtentCopyTables : Fail to get next table, file = %d, next_table = %lu !!!!!",
					ExtFileMemHandle, (pextent_window->TableNumber + 1));
				SetContextErr(context, status);
				XERR_GO (XTVFS_SUCCEED == status);
			}
			extent_starting_from_or_after_division = 0;
			/* Refresh pointers */
			pextent_window = pextent_file->pExtentWindow;
			ptable = pextent_window->ExtentTable;
		}	
		extent_including_or_starting_from_division = extent_starting_from_or_after_division;
	}
    /* Set the Blade */
	FileOffsetSet(pextent_file, next_cut_cluster_offset, extent_including_or_starting_from_division);


	/* Set element 0 in the current table (which will be table 0 after delete previous tables later */
	ptable[0].cl_start = next_cut_cluster;
	ptable[0].cl_offset= next_cut_cluster_offset;
	
	SetContextErr(context,XTVFS_SUCCEED);
XDEBUG_EXIT_POINT	
	return last_copied_cluster_number;
}



/*---------------------------------------------------------------------------*/
/*!<
  \Description: 
	   Copy  the full tables. 
  \Returns:		COPY_TABLES_RESULT
\*---------------------------------------------------------------------------*/
COPY_TABLES_RESULT ExtentCopyFullTables(
				int				ExtFileMemHandle,						/* in,  Extent file memory handle (index to extent files pool) */
				unsigned int	newExtFileMemHandle,					/* in,  New Extent file memory handle (index to extent files pool) */
				unsigned long	next_cut_cluster_offset,						/* in,  division offset */
				int*			pfirstExtent,							/* in/out. in: the number of the first extent to be copied; out - the last copied extent */
				int				context,								/* in,  Context handle	*/
				unsigned long	*plastCopiedClusterNumber				/* out, last copied Cluster number, valid only on return with COPY_TABLES_COMPLETE */
				)
{
	XDEBUG_DEFINE_FUNC(ExtentCopyFullTables)
	COPY_TABLES_RESULT	ret = COPY_TABLES_IN_PROGRESS;
	EXTENT_FILE*	pextent_file;
	EXTENT_WINDOW*	pextent_window;
	EXTENT*         ptable;
	unsigned long	last_cl_offset, last_cl_start ;
	unsigned long   next_table;
	long			delta;
	XTVFSSTATUS		stat ; 

    /* Get pointer to divided extent file entry */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	pextent_window	= pextent_file->pExtentWindow;
	ptable = pextent_window->ExtentTable;
	/* Outer loop on all the tables : Entering the while loop meaning :
	   1. There is more than one extent table.
	   2. The divide point is not on the current table (Note : If the divide point is in the last
	       extent element and we are not in the last table, we move to next table  
	*/
	while((next_cut_cluster_offset >= pextent_window->ExtentTable[pextent_window->ExtentLast].cl_offset)
			&& (pextent_window->TableNumber < (pextent_window->TablesCount - 1))) { 
		if (pextent_window->ExtentLast >= MAX_EXTENTS_COUNT) {
			SetContextErr (context,XTVFS_ERROR);
			ASSERT_ERROR(pextent_window->ExtentLast < MAX_EXTENTS_COUNT);
		}

		/* copy all relevant elements from current table. */
		ret = OneTableCopy(pextent_file, newExtFileMemHandle, *pfirstExtent, 
				(int)pextent_window->ExtentLast, next_cut_cluster_offset, plastCopiedClusterNumber);
		XERR_GO(ret != COPY_TABLES_ERROR);
 		last_cl_offset	= ptable[pextent_window->ExtentLast].cl_offset; 
		last_cl_start	= ptable[pextent_window->ExtentLast].cl_start;
		/* Check if we are in the last table. If yes - exit from the outer loop */
		if((pextent_window->TablesCount - pextent_window->TableNumber) <= 1) {
			break;
		}
		/* We are not in the last table. Prepare the next table */
		next_table = pextent_window->TableNumber+1;
		stat = ExtentGetTable (ExtFileMemHandle, (int)next_table,context);
        if (XTVFS_SUCCEED != stat) {
			XDEBUG_ERROR_2(0u,"SZ@NDS : ExtentCopyTables : Fail to get next table, file = %d, next_table = %lu !!!!!",
				ExtFileMemHandle, next_table);
			SetContextErr(context,stat);
			XERR_GO_P(XTVFS_SUCCEED, stat);
		}
		/* Refresh pointers */
		pextent_window = pextent_file->pExtentWindow;
		ptable = pextent_window->ExtentTable;
		/* Check not supposed to happen situation : divide point is between extent tables or tables
		   are not contiguous. If this occures, add it as new extent */
		if(ptable[0].cl_offset > next_cut_cluster_offset){
			delta = next_cut_cluster_offset;
		} else {
			delta = ptable[0].cl_offset;
		}
		delta -= last_cl_offset;
		if(delta > 0) {
			/* correct solusion in case of error is free allocated space and return error 
			but leaved without check not to change current behavior*/
			ExtentAddWithoutLoc(newExtFileMemHandle, last_cl_offset, last_cl_start, delta, context); 
        }
		*pfirstExtent = 0;
    }
			
XDEBUG_EXIT_POINT	
	return ret;
}


/*---------------------------------------------------------------------------*/
/*!<
  \Description: One extent Table Copy, from a specified first extent element to a specified last element.
  \Returns: COPY_TABLES_RESULT
\*---------------------------------------------------------------------------*/
static COPY_TABLES_RESULT OneTableCopy(
				EXTENT_FILE*	pextent_file,							/* in,  file to be divided */
				unsigned int	newExtFileMemHandle,					/* in,  New Extent file memory handle (index to extent files pool) */
				int				firstExtent,							/* in,	the first Extent to be copied */ 
				int				lastExtent,								/* in,	the last Extent to be copied */ 
				unsigned long	next_cut_cluster_offset, 				/* in,	division offset */
				unsigned long	*plastCopiedClusterNumber				/* out, last copied Cluster number, valid only on return with COPY_TABLES_COMPLETE */
			 )
{
	EXTENT_FILE*	pnew_extent_file;
	EXTENT_WINDOW	*pextent_window, *pnew_extent_window;
	EXTENT			*ptable, *pnew_table;
	int				extent_before_last, n_copy, ntarget, written, last_extent_number;
	int				extent_number2start_copy = firstExtent;
	unsigned long   ret;
	COPY_TABLES_RESULT res = COPY_TABLES_ERROR;
	XDEBUG_DEFINE_FUNC(OneTableCopy);

	*plastCopiedClusterNumber = 0;
	pextent_window	= pextent_file->pExtentWindow;
	ptable = pextent_window->ExtentTable;
    /* Get pointer to extent file entry in extent files pool */
	pnew_extent_file = GetExtentFile(newExtFileMemHandle);
	/* Get pointer to extent window entry in extent windows pool */
	pnew_extent_window	= pnew_extent_file->pExtentWindow;
	pnew_table = pnew_extent_window->ExtentTable;
	n_copy = lastExtent - firstExtent + 1;										/* number of extents to be copied */

	ntarget = ((int) LAST_EXTENT_NUMBER - ((int)pnew_extent_window->ExtentLast) + 1);	/* number of free extents in the target current table */ 
	if(n_copy > ntarget){												/* fill the target current table */ 
		memcpy(&pnew_table[pnew_extent_window->ExtentLast], 
				&ptable[firstExtent], ntarget * EXTENT_SIZE);
		ret = ExtentTableWrite(pnew_extent_file, &pnew_table[0].cl_offset,
						   EXTENT_TABLE_SIZE, EXTENT_TABLE_SIZE, &written);
		ASSERT_OR_PRINT_NO_DISK(!ret && (written == EXTENT_TABLE_SIZE));
		XERR_GO(!ret && (written == EXTENT_TABLE_SIZE));
		/* the first element in the next table should be equal the last element of the current table */
		extent_number2start_copy = firstExtent + ntarget - 1;
		n_copy -= (ntarget - 1);			
		/* update the target extent window parameters */
		pnew_extent_window->ExtentLast = 0;
		pnew_extent_window->TablesCount++;
		pnew_extent_window->TableNumber++;
	}
	/* copy the rest to the new target table */
	memcpy(&pnew_table[pnew_extent_window->ExtentLast], 
			&ptable[extent_number2start_copy], n_copy * EXTENT_SIZE);
	pnew_extent_window->ExtentLast += ((unsigned long) n_copy) -  1;
	
	if(next_cut_cluster_offset <= pnew_table[pnew_extent_window->ExtentLast].cl_offset){
		last_extent_number = pnew_extent_window->ExtentLast;
		extent_before_last = last_extent_number - 1;
		XERR_GO(extent_before_last >= 0);
		XERR_GO(next_cut_cluster_offset > pnew_table[extent_before_last].cl_offset);
		/* make it EOF extent for new file */
		pnew_table[last_extent_number].cl_offset = next_cut_cluster_offset;
		pnew_table[last_extent_number].cl_start = pnew_table[extent_before_last].cl_start +
							 next_cut_cluster_offset - pnew_table[extent_before_last].cl_offset;
		/* Calculate return parameter : Number of last copied cluster of Stream file. */
		*plastCopiedClusterNumber = pnew_table[last_extent_number].cl_start - 1;
		res = COPY_TABLES_COMPLETE;
	} else {
		res = COPY_TABLES_IN_PROGRESS;
	}
XDEBUG_EXIT_POINT
	return res;
}

static EXTENT_FILE* CheckAndGetExtentFile(int ExtFileMemHandle,  
										  unsigned int newExtFileMemHandle, int	context)
{
	EXTENT_FILE		*pextent_file;
	EXTENT_WINDOW*	pextent_window;
	XTVFSSTATUS		ret = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(CheckAndGetExtentFile);
	
   /* Validate functions arguments */
    if (WrongExtFileMemHandle(ExtFileMemHandle)) {
	    assert (!WrongExtFileMemHandle(ExtFileMemHandle));
		SetContextErr(context,XTVFS_E_ARGUMENT);
		return 0;
	}
    if (WrongExtFileMemHandle(newExtFileMemHandle)) {
	    assert (!WrongExtFileMemHandle(newExtFileMemHandle));
		SetContextErr(context,XTVFS_E_ARGUMENT);
		return 0;
	}

    /* Get pointer to divided extent file entry */
	pextent_file = GetExtentFile(ExtFileMemHandle);
    /* Validate that divided file has a Blade */
	XERR_GO(pextent_file->pCuttingEdge);
	/* Get pointer to extent window entry */
	pextent_window	= pextent_file->pExtentWindow;
	XERR_GO(pextent_window && (pextent_window != (EXTENT_WINDOW*)ENTRY_ALLOCATED));
	/* Make sure we are on Extent table 0 */
    if (pextent_window->TableNumber != 0) {
		/* No, we not on table 0, so get it */
		ret = ExtentGetTable (ExtFileMemHandle,0,context);
		XERR_GO(XTVFS_SUCCEED == ret);
	}
	ret = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	if(ret){
			SetContextErr (context,ret);
			return 0;
		}
	return pextent_file;
}
