/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV 
	Module:			XTVFS
	File:			ChkFat.c
	Author:			Semion Zak
	Date:			29/06/2000 - 24/07/2000

	Description:	Check of Fat identity
					if(bfix) - fix erroneous FAT.
					readeble FAT with minimal number consedered to be correct.
	History:

****************************************************************************/
#include "pcdisk.h"
#include "XtvFsUtil.h"

static XSTATUS ErrorReaction(short drive_number, dword sector_namber, BLKBUFF* buf, int bfix)
{
	if(!bfix)
		return X_ERROR;
    /* WRITE FAT0   */
    if(!devio_write(drive_number,sector_namber, buf->data,1, FALSE)){
		return X_ERROR;
    }
	return X_OK;
}


XSTATUS XtvfsChkFat(char *drive_id, int bfix)
{
    short drive_number;
    char drive_to_check[8];
    BLKBUFF* buf[2];
	DDRIVE* pdrive;
	dword fat_number, fat_number1, block_number;
	int i;
	XSTATUS res = X_OK;

    pc_str2upper(drive_to_check, drive_id);
    /* "Mount" the disk */
    drive_number = (short) check_drive(drive_to_check);
    if (drive_number < 0)
		return X_ERROR;
	pdrive = pc_drno2dr(drive_number);

	if((!pdrive) || (pdrive->numfats != 2))
		return X_ERROR;
	    /* Grab some working space   */
	for(fat_number = 0; fat_number < pdrive->numfats; fat_number++){
		buf[fat_number] = pc_scratch_blk();
		if (!buf[fat_number])
			res = X_ERROR;
	}
	for(block_number = 0; (res == X_OK) && (block_number < pdrive->secpfat); block_number++){
		for(fat_number = 0; (res == X_OK) && (fat_number < pdrive->numfats); fat_number++){
			dword sector_namber = block_number + pdrive->fatblock + pdrive->secpfat*fat_number;
			int b_ok = devio_read(drive_number,sector_namber, buf[fat_number]->data,1, FALSE);
			if (!b_ok){ /* Error */
				if(fat_number == 0){
					for(fat_number1 = 1; !b_ok && (fat_number1 < pdrive->numfats); fat_number1++){
						dword sector_namber1 = block_number + pdrive->fatblock + pdrive->secpfat*fat_number1;
						b_ok = devio_read(drive_number,sector_namber1, buf[fat_number]->data,1, FALSE);
					}
					if(!b_ok)
						res = X_ERROR;
				}
				res = ErrorReaction(drive_number, sector_namber, buf[fat_number], bfix);
			}
			/* check it */
			for(fat_number1 = 0; (res == X_OK) && (fat_number1 < fat_number); fat_number1++){
				for( i = 511; (res == X_OK) && (i >= 0); i--){ 
					if(buf[fat_number]->data[i] != buf[fat_number1]->data[i]){
						res = ErrorReaction(drive_number, sector_namber, buf[fat_number], bfix);
						break;
					}
				}
			}
        }

	}	
	/* Return memory */
	for(fat_number = 0; fat_number < pdrive->numfats; fat_number++){
		pc_free_buf(buf[fat_number], TRUE);
	}

	return res;
}                                   
