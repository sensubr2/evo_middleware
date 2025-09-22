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
#include "pcdisk.h"


static XULONG	sVolumeStart[N_TRUE_IDE_ATA_UNITS] = {0},
sVolumeEnd[N_TRUE_IDE_ATA_UNITS] = {0};


XSTATUS XTVHDSetPartition(int driveno, XULONG volumeStart, XULONG volumeEnd)
{
/* One disk one partition is trivial
    PIDE_CONTROLLER pc;
    int phys_drive;

    pc = drno_to_controller(drive_lun);
    phys_drive = drno_to_phys(drive_lun);
    if (!pc || !pc->opencount)
        return(X_ERROR);
    if(pc->drive[phys_drive].enable_mapping == TRUE){
		pc->drive[phys_drive].volume_start = volumeStart;
		pc->drive[phys_drive].volume_end   = volumeEnd;
	}
*/
	sVolumeStart[driveno] = volumeStart;
	sVolumeEnd[driveno]   = volumeEnd;
	sVolumeStart[driveno+1] = volumeStart;
	sVolumeEnd[driveno+1]   = volumeEnd;
	return X_OK;
}


XSTATUS MapLba(int driveno, XULONG* plba, XUSHORT count)
{
	XULONG lba;
	lba = *plba + sVolumeStart[driveno];
    if ((lba+count) > sVolumeEnd[driveno])
		return(X_ERROR);
	*plba = lba;
	return X_OK;
}

