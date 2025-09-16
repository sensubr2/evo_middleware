/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: xtvfs_fragmentation_util.c $    $Revision: 1 $
  VSS last change:    $Author: eDinur $    $Date: 18/11/08 14:33 $    
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvdisk.h"
#include "xtvhdwrap.h"
#include "extent.h"
#include "extmanager.h"
#include "freespace.h"
#include "inout.h"
#include "xtvfspower.h"
#include "xtvfsfreespace.h"
#include "xtvfs_gc_info.h"
#include "xtvfs_test_support.h"

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
#undef FNAME_
#define FNAME_ "XTVFS_GetSpecificFreeContiguousBlocks"
#undef FTIME_
#define FTIME_ XTVFS_GetSpecificFreeContiguousBlocks##_Time_


XTVFSSTATUS XTVFS_GetSpecificFreeContiguousBlocks(xtvfsFile handle, long start_cluster, long clusters_to_allocate,
												  LBA *lba, unsigned long *number_of_allocated_blocks)
{
	return XtvfsGetSpecificFreeContiguousBlocks(handle,start_cluster, clusters_to_allocate, lba, number_of_allocated_blocks) ; 
}

XTVFSSTATUS XTVFS_FinalizeDiskFragmentation(char * PpartPath) 
{
	XTVFSSTATUS stat;
    int			partno;

    stat = XTVFS_ERROR;

    if (pc_parseppart(&partno, PpartPath, ILLEGAL_CONTEXT)) {
		LinkFreeSpace(partno);
		stat = XTVFS_SUCCEED;
    }
	
    return stat;
}
