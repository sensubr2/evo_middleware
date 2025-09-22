#define PC_COMPATIBILITY_MODE 1

/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* Portable IDE Device driver.
*
*
*/
 
  
#include <pcdisk.h>

XSTATUS XTVHDSetPartition(int driveno, XULONG volumeStart, XULONG volumeEnd);

int IdePartitionInit(int driveno)                         /*__fn__*/
{
    int i;
	XULONG volume_start, volume_end;
    int drive_lun;
    
    drive_lun = drno_to_devlun(driveno);
    /* Call partition init function. Ask for only the first partition */
	/* partition 1 is the same as 0 */
    i = ext_partition_init(0, &volume_start, &volume_end);
	if(i)
		XTVHDSetPartition(driveno, volume_start, volume_end);
    return ((int) (i));

}


