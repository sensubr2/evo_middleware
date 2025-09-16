/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: ExtentUpdate.c $    $Revision: 8 $
  VSS last change:    $Author: Obeneliy $    $Date: 26/03/04 11:00 $    $Modtime: 26/03/04 11:00 $
  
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

XDEBUG_DEFINE_FILE("extentupdate.c",XFS)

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
XTVFSSTATUS ExtentUpdate(int ExtFileMemHandle, unsigned long CutTablesNumber) 
/*!<
  \Description: Updates PC_FILE structures of cut and linked extent files.
				The function assumes :
				1. The cut handle is point at the cluster after the cut point (i.e., the fields 
				    fptr, fptr_cluster and fptr_block are set to after the cut point).
  \Parameters:
	\- ExtFileMemHandle : in, Extent file memory handle (index to extent files pool)
	\- CutTablesNumber  : in, Number of cut tables
  \Returns: XTVFS_SUCCEED on success, other on error
\*---------------------------------------------------------------------------*/
{
	EXTENT_FILE		*pextent_file, *plinked_extent_file;
	int				next_linked;
	PC_FILE			*pfile, *plinked_file;
	XI64			cut_bytes;
	XTVFSSTATUS		ret = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(ExtentUpdate);

	XDEBUG_LOW_REPORT_2(0u, "ExtentUpdate started, ExtFileMemHandle = %d, CutTablesNumber = %lu",
		ExtFileMemHandle, CutTablesNumber);

	XERR_CHECK_RAISE(!WrongExtFileMemHandle(ExtFileMemHandle), ret, XTVFS_E_ARGUMENT);
	XERR_CHECK_RAISE(CutTablesNumber, ret, XTVFS_E_ARGUMENT);

    /* Calculate the cut part in bytes */
	XI64SetLong(&cut_bytes, 0, CutTablesNumber*EXT_TABLE_SIZE);

	/* 1. Update the current file PC_FILE fields */
	/* Get pointer to divided extent file entry */
	pextent_file = GetExtentFile(ExtFileMemHandle);
	assert(pextent_file);
	pfile = pc_fd2file(pextent_file->Handle, 0);
	assert(pfile);
	/* Validate that the file offset filed in the PC_FILE is pointed to after the cut point */
	assert(XI64GE(&pfile->fptr, &cut_bytes));
	/* Update the file offset */
	XI64Sub(&pfile->fptr, &pfile->fptr, &cut_bytes);

	/* 2. Update the linked extent files (if there are any) */
	/* Check if there are linked files */
	next_linked = pextent_file->LinkedNumber;
	if(next_linked != 0){
		/* There are linked files, update them */
		while ((next_linked!= ExtFileMemHandle)){
			/* Validate linked file handle number */
			XERR_GO(!WrongExtFileMemHandle(next_linked));
			/* Get pointer to linked file's PC_FILE structure */
			plinked_extent_file = GetExtentFile (next_linked);
			assert(plinked_extent_file);
			plinked_file = pc_fd2file(plinked_extent_file->Handle, 0);
			assert(plinked_file);
			/* Is the linked file's file pointer is within the cut region ? */
			if(!XI64GE(&plinked_file->fptr, &cut_bytes)){ 
				/* Yes */
				/* Print a warning message. and correct the file pointer fields to after the cut point */
					XDEBUG_WARNING_2(0u, " ExtentUpdate : linked file within the cut region !!!, ExtFileMemHandle = %d, next_linked = %d",
					ExtFileMemHandle,next_linked);
				XI64SetLong(&pfile->fptr, 0, 0);
				XI64SetLong(&pfile->seek_after_eof_fptr, 0, 0);
				plinked_file->fptr_cluster	= pfile->fptr_cluster;
				plinked_file->fptr_block	= pfile->fptr_block;
			} 
			else {
				/* No, just update the file offset field */
				XI64Sub(&plinked_file->fptr, &plinked_file->fptr, &cut_bytes);
			}
			/* Get the next linked file */
			next_linked = plinked_extent_file->LinkedNumber;
		}
	}
	ret = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return ret;
}


