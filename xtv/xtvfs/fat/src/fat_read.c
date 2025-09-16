/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Read FAT sector, on error use duplicate

  ===========================================================================
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
/*#include <limits.h>*/

/* project include files */
#include "xporting.h"
#include "xtvdisk.h"
#include "fat.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("fat_read.c",XFS)
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Number of read retires from 1st copy and 2nd copy alternatively */
#ifndef MAX_RETRIES
#define MAX_RETRIES (XFS_USE_2nd_FAT_COPY >= XFS_USE_2nd_FAT_COPY_ALWAYS)   
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static int s_MaxRetries = MAX_RETRIES;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
void SetFatReadMaxRetries(int maxRetries)
/*!<
  \Description: Set s_MaxRetries value
  \Parameters: 
      \- maxRetries :in: if maxRetries, set s_MaxRetries to default value MAX_RETRIES,
						else, set s_MaxRetries equal to maxRetries
\*---------------------------------------------------------------------------*/
{
	if(maxRetries < 0) {
		s_MaxRetries = MAX_RETRIES;
	} else {
		s_MaxRetries = maxRetries;
	}
}
/*---------------------------------------------------------------------------*/
int GetFatReadMaxRetries(void)
/*!<
  \Description: Returns s_MaxRetries value      
\*---------------------------------------------------------------------------*/
{
	return (s_MaxRetries);	
}

/*---------------------------------------------------------------------------*/
int fat_read(LPARTITION *plpart, XSECTOR blockno, byte * buf)
/*!<
  \Description: Read FAT 8 sectors till success or timeout:
	1.	Read the first FAT 8 sectors.
	2.	LOOP (MAX_RETRIES / 2) times
		i.	Read the second FAT sector during MRT
		ii.	Read the first FAT sector during MRT
	It is the caller responsibilty to align blockno to 4k
  \Parameters: 
      \- plpart  : Logical partition structure
      \- blockno : Sector to read
      \- buf : Buffer to read to
  \Returns: 1 on success, 0 on failure
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(fat_read) /* automatically added */ 
	int ret, i;

	/* In 512 layout, plpart->fatblock is not aligned for 4k, so we checked only that the offset in the FAT is aligned for 4k*/
	assert(((blockno-plpart->fatblock)>>3)<<3 == (blockno-plpart->fatblock));

	ret = fat_read_ex(plpart, blockno, buf, 8);

	if (!ret && !plpart->phpart->isFourKLayout){
		/* For 512 disk, try to read sector by sector
		    We reach here only if we have bad sector in both 8 sectors: in the first FAT and the 2nd FAT.
		*/
		XDEBUG_LOW_REPORT_0(0u,"Failed to read. Try to read the 8 sectors one by one");
		for (i=0; i<8; i++){
			if (!fat_read_ex(plpart, blockno+i, buf, 1)){
				XDEBUG_ERROR_2(0u,"Failed to read sector number %d at blockno=" XSECTOR_FORMAT_STRING, i, blockno+i);
				/* Although we failed to read sector i, keep reading the other sectors */
			} else {
				ret++;
			}
		}
		if (ret == 8){
			/* read succeeded. */
			ret = 1;
		} else {
			ret = 0;
		}
	}
	return ret;
}

int fat_read_ex(LPARTITION *plpart, XSECTOR blockno, byte * buf, int n_to_read)
/*!<
  \Description: Read FAT Sectors till success or timeout:
	1.	Read the first FAT sector.
	2.	LOOP (s_MaxRetries) times
		i.	Read the sector from the second FAT 
		ii.	If no success switch to retries on first FAT and so on
	3.  Fix by rewriting erroneus (problematic) FAT copies
  \Parameters: 
      \- plpart  :in: pointer to logical partition
      \- blockno : Sector to read
      \- buf     : Buffer to read to
      \- n_to_read : number of sectors to read
  \Returns: 1 on success, 0 on failure
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(fat_read_ex) /* automatically added */ 
	int	ret, i, b_second_fat = 1, b_fix_second = 0;
    int ppartno;

	ppartno = LPART_TO_PPART_NUMBER(plpart);
	ret = devio_read(ppartno, blockno , buf, n_to_read, FALSE);
	if(ret) {
		/* Success reading */
		return ret;
	}
	XDEBUG_ERROR_4(0u,"Physical partition number = %d, Logical Partition type = %s. Reading from the first FAT sector = "XSECTOR_FORMAT_STRING" failed. (corresponding sector in 2nd copy = "XSECTOR_FORMAT_STRING") ",
		ppartno,GetPartitionString(LPART_TYPE(plpart)), blockno, (blockno+plpart->secpfat));
	/* Loop of polling mechanism. Done until read succeeded or reached to maximum number of retires 
	    We use s_MaxRetries!=1 only for special case or debugging.
	*/
	for(i = 0; (!ret) && (i < s_MaxRetries); i++){
		XDEBUG_WARNING_1(0u, "retry reading sector " XSECTOR_FORMAT_STRING ", \n",
				(blockno + b_second_fat * plpart->secpfat));
		ret = devio_read(ppartno, blockno + b_second_fat * plpart->secpfat, buf, n_to_read, FALSE);
		/* Didn't succeed to read from 2nd FAT. Try retry reading from the first copy again and so on */
		if(!ret){
			b_fix_second = 1; /* Mark to re-write 2nd copy also */
			XDEBUG_ERROR_4(0u, "Physical partition number = %d, Logical Partition type = %s, FAT sector read failed, b_second_fat = %d, switch FAT for next retires (if exist. s_MaxRetries=%d) ", 
				ppartno,GetPartitionString(LPART_TYPE(plpart)),b_second_fat, s_MaxRetries);
		}
		b_second_fat = !b_second_fat;
	}
	if( XFS_RECOVERY_LEVEL & XFS_RECOVERY_LEVEL_FATs){
		if(ret){	
			/* Succeeded reading the sector */
			devio_write(ppartno, blockno, buf, n_to_read, FALSE);
			if(b_fix_second) {
				devio_write(ppartno, blockno + plpart->secpfat, buf, n_to_read, FALSE);
			}
			XDEBUG_LOW_REPORT_3(0u,"Physical partition number = %d,Logical Partition type = %s,  fix bad FAT sector, b_fix_second = %d ",
				ppartno,GetPartitionString(LPART_TYPE(plpart)),b_fix_second);
		}
	}
	return ret;
}
