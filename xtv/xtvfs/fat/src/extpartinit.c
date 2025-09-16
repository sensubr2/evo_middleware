#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/
#include "xtvdisk.h"
#include "xtvfsutil.h"
#include "xtvfs.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("extpartinit.c",XFS)

/******************************************************************************
    EXT_PARTITION_INIT -  Partition table interpretor
 
 Description
    Read the partition table from given disk into the given buffer 
    Note: The physical disk must be in a raw state so no partition mapping
            takes place.
  \Parameters: 
      \- diskno      : in, disk number. 
      \- ptable      : in, pointer to partition table. 

 Returns
    XTVFS_SUCCEED for success,XTVFS_ERROR on error.
 
****************************************************************************/

XTVFSSTATUS ext_partition_init(int diskno,PTABLE *ptable)
{
	XDEBUG_DEFINE_FUNC(ext_partition_init) /* automatically added */ 
	BLKBUFF		*buf;
	XDRIVE		*pdisk;
	XTVFSSTATUS ret = XTVFS_SUCCEED;

	pdisk = pc_dskno2disk(diskno,FALSE);
	if (!pdisk) {
		set_errno(XTVFS_ERROR);
		return(XTVFS_ERROR);
	}
    /*Reset data on PTABLE structure */
    memset(ptable,0,sizeof(PTABLE));
    /*Read table from disk */
	ret = GetPtable(diskno, &buf, ptable, 0, 0); /* as shouldSucceed = 0, isInvisible is not used */
	/*Check validity*/
	if ((to_WORD((byte *) &ptable->signature) !=  MBR_SIGNATURE ) &&
			(to_WORD((byte *) &ptable->signature)  != INVISIBLE_MBR_SIGNATURE)) {  
		XDEBUG_WARNING_1(0u," !!! ext_partition_init: Wrong signature after GetPtable diskno = %d",diskno);
		ret = XTVFS_ERROR;
	}

	pc_free_buf(buf, TRUE);
	set_errno(ret);
	return ret;
}

