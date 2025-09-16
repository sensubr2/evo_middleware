/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			Partition.c
	Author:			Semion Zak
	Date:			04/06/2000

	Description:	Low level HD interface
	History:

****************************************************************************/
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("partition.c",XFS) 


XSTATUS MapLba(int ppartno, XSECTOR* plba, XULONG count)
{
	XDEBUG_DEFINE_FUNC(MapLba) /* automatically added */ 
	XSECTOR      lba;
	PHPARTITION *phpart = 0;

	/* Get physical partition structure.ppartno range is also checked there */
	
	phpart = pc_getpprt(ppartno, 0);	/* The 2nd parameter = 0 means: Don't check that the partition is mounted, because MapLba could be
										called by format, when partition is only bound, but not mounted */
	if(!phpart ) {
		XDEBUG_ERROR_1(0u,"XTVFS::MapLba. Physical partition(= %d) is not supported !!!!!",ppartno);
		return X_ERROR;
	}

	lba = *plba + phpart->physical_partition_base;
    if ((lba+count) > phpart->physical_partition_end) {
		return(X_ERROR);
    }
	*plba = lba;
	return X_OK;
}

