/****************************************************************************
	(C) NDS Technologies Israel, Ltd., 2000
	All rights reserved

	Project:		XTV
	Module:			XTVFS
	File:			bda64.c
	Author:			Semion Zak
	Date:			29/05/2000

	Description:	Low level HD interface(XTT - 042) implementation using Linux Kernel Services
	History:

****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/fs.h>
#include <linux/buffer_head.h>
#include <linux/genhd.h>
#include <linux/slab.h>
#include <linux/version.h>
#include <linux/kernel.h>
/* project include files */
#include "xtvtypes.h"
#include "xtvfsconf.h"
#include "xtvhd.h"
#include "xtvfs.h"
#include "bda.h"
#include "multiple_storage_device.h"
#include "msd_internal.h"
#include "xtvfs_driver.h"
#include "xtvfs_xdebug.h"
#include "xtvdisk.h"
#include "XtvfsProcInternal.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#undef DEBUG

/*
	CRITICAL ERROR HANDLER function is provided by File system to report disk problems
	if media_status == XHddLow_CARD_FAILURE) call card_failed_handler
	if ((ret_val == CRITICAL_ERROR_ABORT) && (pdr->opencount > 0) call pc_dskfree before return.
*/
#define SECTOR_SIZE  512
XDEBUG_DEFINE_FILE("bda64.c",XFS)


typedef struct _BDA_DEVICE {
	MSD_DEVICE_ID       deviceId;				/* MSD deviceId */
	struct super_block *pSuperBlock ;	/* The device super block*/
} BDA_DEVICE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/
static const char SERIALNO[] = "Serial Number 007";

/*****************************************************************************\
  \Variables
\*****************************************************************************/
XHddLow_CRITICAL_ERROR_HANDLER	g_XtvHdErrorHandler = XNULL;

static BDA_DEVICE BdaDevices[MAX_NUM_PHYS_PARTS];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XSTATUS XHddLowIO(int driveno, XSECTOR lba, void *buffer, XUSHORT count, int operation);
static XSTATUS BH_ArrayXHddLowIO(struct super_block *sb, XSECTOR lba, void *buffer, XUSHORT count, int operation,
								  struct	buffer_head **bh_array, int array_size_alloc);
static int CheckAlignment(XSECTOR lba, XUSHORT count, int blocksize,int *start_offset_in_block,
							  int *start_num_bytes, int *end_offset_in_block);
static void CopyBuffers(int operation, struct buffer_head *bh, char *buf, XSECTOR start_block,
						   int start_offset_in_block, int start_num_bytes, int end_num_bytes);

static XSTATUS BDA_FindDeviceByID(MSD_DEVICE_ID deviceId, BDA_DEVICE **ppDevice, int *pIndex);
static XSTATUS BDA_GetDevice(MSD_DEVICE_ID deviceId, BDA_DEVICE **ppDevice);
static struct buffer_head* BDA_ReadAdditionalData( struct super_block  *sb);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

XHddLow_CRITICAL_ERROR_HANDLER GetXtvHdErrorHandler(void)
{
	return g_XtvHdErrorHandler;
}

				/* LowLevel HD layer initialization */
XSTATUS XHddLowInit(XHddLow_CRITICAL_ERROR_HANDLER errorHandler)
{
	int idx ; 
	g_XtvHdErrorHandler = errorHandler;
	for (idx = 0 ; idx < MAX_NUM_PHYS_PARTS; ++idx) {
		BdaDevices[idx].deviceId = INVALID_DEVICE_ID; 
		BdaDevices[idx].pSuperBlock = NULL;
	}
	return XSTATUS_OK;
}


XSTATUS XHddLowFlush(int deviceId)
{
	return XSTATUS_OK;
}

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowOpen(int deviceId, XHddLow_DRIVE_INFO* pinfo)
/*!<
  \Description: Prepare to work
  \Parameters: 
      \- deviceId : In,	MSD DeviceId
      \- pinfo	  : Out: Disk info, the most important field is total Disk size
  \Returns: XSTATUS_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
{
	struct super_block  *sb;
	struct block_device *bd;
	struct inode *		bd_inode;
	struct hd_struct *  bd_part;
	XSECTOR             total_lba = 0;
	unsigned long       sector_p_track = 64;
	int					res, is_4k_layout;	
	XSTATUS             status = X_ERROR;
	sector_t            partition_start;
	struct buffer_head * bh;
	XDEBUG_DEFINE_FUNC(XHddLowOpen);
	XDEBUG_LOW_REPORT_1(0u, "Enter: deviceId=%d", deviceId); 

	sb = BdaGetSbByDevId(deviceId);
	XERR_GO(NULL != sb);
	bd = sb->s_bdev;
	XERR_GO(NULL != bd);
	bd_inode = bd->bd_inode;
	XERR_GO(NULL != bd_inode);
	total_lba = (XSECTOR)(bd_inode->i_size >> 9);
	XERR_GO(total_lba > 0);
	
	/* set defaulte blocksize  */
	res = sb_set_blocksize(sb, 512);
	XERR_GO_P(res, 512);

	/* read additional data */
	bh = BDA_ReadAdditionalData(sb);
	if (bh == NULL){
		XDEBUG_WARNING_0(0, "can't read additinal data. use default block size (512)");
	}else{
        is_4k_layout = pc_is_4k_layout(bh->b_data);
        brelse(bh);
		if (is_4k_layout){
			XDEBUG_WARNING_0(0, " the partition is 4k layout. set block size to 4k");
			res = sb_set_blocksize(sb, 4096); 
			XERR_GO_P(res, 4096);  
		}
	}
	bd_part = bd->bd_part;
	XERR_GO(NULL != bd_part);
	partition_start = bd_part->start_sect;
	XERR_GO(partition_start);

	pinfo->NumHeads			= 16;
	/* not used ? MSCQ1587790*/
	pinfo->SecPTrack		= sector_p_track;
	/* right shift 10: divide by 64 and by 16 */
    /* not used ? MSCQ1587790*/
	pinfo->NumCylinders		= (XUSHORT)(total_lba>>10);
	pinfo->TotalLba			= total_lba;
	pinfo->SectorSize		= SECTOR_SIZE;
	pinfo->MediaDescriptor	= 0xf8;
	pinfo->AllocationUnit	= 1;
	/* 
	    Reserved[0] is the physical sector size used during format only in case 
	    of HDI platform in which ATA passthrough is not supported.
	    Format is done by the format utility and not by the kernel module so no
	    need to set the physical sector size.
	  */
	memset(pinfo->Reserved, 0, sizeof(pinfo->Reserved));
	status = XSTATUS_OK;
XDEBUG_EXIT_POINT
	XDEBUG_LOW_REPORT_3(0, "status = %d, total_lba = " XSECTOR_FORMAT_STRING ",  sector_p_track = %lu", status, total_lba, sector_p_track);
	return status;
}


/*---------------------------------------------------------------------------*/
XSTATUS XHddLowClose(int driveno)
/*!<
  \Description: Close the driver
  \Parameters: 
      \- driveno : In, Disk drive number, isn't used
  \Returns: XSTATUS_OK
\*---------------------------------------------------------------------------*/
{
	return XSTATUS_OK;
}

				/* IO operations are raw - lba is physical address without partition account */
/*---------------------------------------------------------------------------*/
XSTATUS XHddLowRead(int deviceId, XSECTOR lba, void *buffer, XUSHORT count)
/*!<
  \Description: Read sectors from disk
  \Parameters: 
      \- deviceId: In,  MSD deviceId 
      \- lba	 : In:	Sector number
      \- buffer  : out: were to read 
      \- count	 : In:  number of sectors to read 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
  XSTATUS stat;
  
	stat = XHddLowIO( deviceId, lba, buffer, count, READ);
#ifdef XTVFS_FULL_DEBUG
	printk("\n XHddLowRead: call XHddLowIO lba = " XSECTOR_FORMAT_STRING ", buffer = 0x%lx, count = %u operation = %d, stat = 0x%x ",
	 lba, *((long*)buffer), count, READ, stat);
#endif
	return stat;
}

/*---------------------------------------------------------------------------*/
XSTATUS XHddLowWrite(int deviceId, XSECTOR lba, void *buffer, XUSHORT count)
/*!<
  \Description: Write sectors to disk
  \Parameters: 
      \- driveno : In, Disk drive number, isn't used
      \- lba	 : In: Sector number
      \- buffer  : In: were from to write 
      \- count   : In: number of sectors to read 
  \Returns: XSTATUS_OK on success, X_ERROR on failure
\*---------------------------------------------------------------------------*/
{
  XSTATUS stat;
  
	stat = XHddLowIO( deviceId, lba, buffer, count, WRITE);
#ifdef XTVFS_FULL_DEBUG
	printk("\n XHddLowWrite: call XHddLowIO lba = " XSECTOR_FORMAT_STRING ", buffer = 0x%lx, count = %u operation = %d, stat = 0x%x ",
		lba,*((long*)buffer) , count, WRITE, stat);
#endif
	return stat;
}

/*---------------------------------------------------------------------------*/
static XSTATUS XHddLowIO(int deviceId, XSECTOR lba, void *buffer, XUSHORT count, int operation)
/*!<
  \Description: Do Sector IO with disk
  \Parameters: 
      \- driveno : In,  Disk drive number, isn't used
      \- lba	 : In,	Sector number
      \- buffer  : out: were to read 
      \- count   : In:  number of sectors to read 
  \Returns: XSTATUS_OK on success, X_ERROR on failure
\*---------------------------------------------------------------------------*/
{
	int					array_size;
	struct buffer_head 	**bh_array = 0;
	XSTATUS 			stat;
	struct super_block 	*sb;
	int					block_size_in_sec;

	/* get superblock */
	sb = BdaGetSbByDevId(deviceId);
	if(!sb){
		printk("\n XHddLowIO: sb = 0 !!!!!");
		return X_ERROR;
	}
	block_size_in_sec = sb->s_blocksize / 512;
	/* +1 is for the worse case when the requested IO is not aligned to block size */
	array_size = ((count + block_size_in_sec -1)/ block_size_in_sec) + 1; 
	/* allocate bh_array */
	do{
		bh_array 	= kmalloc(array_size * sizeof(void *), GFP_USER);
		if(!bh_array){
			printk("\n bh_array allocation failed array_size = %d, TRY TO DECREASE!!!", array_size);
			array_size 	= array_size / 2;
		}
	} while((!bh_array) && (array_size > 1));
	if(!bh_array){
			printk("\n bh_array allocation failed array_size = %d!!!!!", array_size);
			return X_ERROR;
	}
#ifdef DEBUG
	printk("\n bh_array allocation  count = %u, array_size = %d", count, array_size); 
#endif
	stat = BH_ArrayXHddLowIO(sb, lba, buffer, count, operation, bh_array, array_size);
	kfree(bh_array);
	return stat;
}


/*---------------------------------------------------------------------------*/
static XSTATUS BH_ArrayXHddLowIO(struct super_block *sb, XSECTOR lba, void *buffer, XUSHORT count, int operation,
								  struct	buffer_head **bh_array, int array_size_alloc)
/*!<
  \Description: Do Sector IO with disk, using bh_array
  \Parameters: 
      \- sb		: In, the super block
      \- lba		: In Sector number
      \- buffer		: out: were to read 
      \- count		: In: number of sectors for IO 
      \- bh_array	: in: array for buffer heads
      \- array_size : in: count of entries in bh_array 
  \Returns: XSTATUS_OK on success, X_ERROR on failure
  \Notes: 1.Read is synchronous but WRITE is not because of performance. It means that the function
			return before real write finish. So error check of write has no sense.
			In addition the probability of write to fail is very small and the probability to 
			discover immediately the write failure is much less. 
  \TBD		May be it is possible to use READ_SYNC in place of READ and avoid wait_on_buffer
\*---------------------------------------------------------------------------*/
{
	int					i;
	char*				buf;
	XSECTOR				block, start_block, end_block;
	XSTATUS 			stat = XSTATUS_OK;
	XSECTOR				start_sector;
	int 				is_not_block_aligned = 0;
	int	 				block_size_in_sec;
	int					array_size_needed, array_size_use;
	int 				start_offset_in_block=0, start_num_bytes=0, end_num_bytes=0; 
#ifdef FUSION_CONFIG_DRX780
		struct page *prev_page = NULL;
#endif

#ifdef XTVFS_FULL_DEBUG
	printk("\n	BH_ArrayXHddLowIO lba = " XSECTOR_FORMAT_STRING ", buffer = 0x%lx, count = %u operation = %d ",lba, *((long*)buffer), count, operation);
#endif

	/* prepare */
	block_size_in_sec = sb->s_blocksize / 512;
	start_block = DIV_LBA_BY_BLOCK_SIZE(lba, block_size_in_sec); /* start block for IO */
	end_block = DIV_LBA_BY_BLOCK_SIZE ((lba + count -1),block_size_in_sec);
	block = start_block; /* for loop */
	buf = (char*)buffer;
	/* casting to int  since  (end_block - start_block) is based on count which is XUSHORT less than int*/
	array_size_needed = (int)(end_block - start_block) + 1; 

	/* handle case of requested IO is not block size aligned */
	is_not_block_aligned = CheckAlignment(lba, count, sb->s_blocksize, &start_offset_in_block, 
										  &start_num_bytes, &end_num_bytes);
	/* perform IO in loop - under possible limitation of array_size_alloc */
	for( ;array_size_needed > 0; array_size_needed -= array_size_use ){	

		array_size_use = array_size_needed > array_size_alloc ? array_size_alloc : array_size_needed;
		
		/* allocate sector buffers */
		for(i = 0; i < array_size_use; i++){
			if (ProcGetDisableBhCache()){ /* for tests only !!! */
			#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,22)
				invalidate_bdev(sb->s_bdev);
			#else
				invalidate_bdev(sb->s_bdev, 0);
			#endif
			}
			bh_array[i] = sb_getblk(sb, block++);
			if(!bh_array[i]){ /* no sufficient buffers */
				printk("\n BH_ArrayXHddLowIO: bh = 0, i = %d !!!!!", i);
				if(0 == i){	/* no at all */
					return X_ERROR;
				}
				/* use what we have */
				array_size_use = i;
			}
			#ifdef FUSION_CONFIG_DRX780
			/* the call to flush_dcache_page was added compensate for a ARM cpu issue identified with the DRX780 STB. 
			    it should be called only for DRX780 STB. See MSCQ 1067184 */
			else if ((WRITE != operation) && (bh_array[i]->b_page != prev_page)) {
				flush_dcache_page(bh_array[i]->b_page);
				prev_page = bh_array[i]->b_page;
			}
			#endif
		}
		
		if( WRITE == operation ){
			for(i = 0; i < array_size_use; i++){
				
				/* not block aligned - copy only the specific sectors  */ 
				if ((is_not_block_aligned)&&
					((bh_array[i]->b_blocknr == start_block)
				   ||(bh_array[i]->b_blocknr == end_block))){ 
					CopyBuffers(operation, bh_array[i], buf, start_block, 
							    start_offset_in_block, start_num_bytes, end_num_bytes);
				}else{ /* only write to bh */
					memcpy(bh_array[i]->b_data, buf, sb->s_blocksize);
				}				
				#ifdef FUSION_CONFIG_DRX780 
				 /* the call to flush_dcache_page was added compensate for a ARM cpu issue identified with the DRX780 STB. 
				       it should be called only for DRX780 STB. See MSCQ 1067184 */
				if (bh_array[i]->b_page != prev_page) {
					flush_dcache_page(bh_array[i]->b_page);
					prev_page = bh_array[i]->b_page;
				}
				#endif
				if (!is_not_block_aligned || buffer_uptodate(bh_array[i])){/* avoid case of pre-read failure */
					set_buffer_uptodate(bh_array[i]);
					mark_buffer_dirty(bh_array[i]);
				}
				buf += sb->s_blocksize;
			}
		}else {/* read operation */
			ll_rw_block(operation, array_size_use, bh_array);/* IO block buffers- disk */
			for(i = 0; i < array_size_use; i++){/* read from sector buffers */
				wait_on_buffer(bh_array[i]);
				/* not block aligned - copy only the specific sectors  */ 
				if ((is_not_block_aligned)&&
					((bh_array[i]->b_blocknr == start_block)
				   ||(bh_array[i]->b_blocknr == end_block))){ 
					CopyBuffers(operation, bh_array[i], buf, start_block, 
							    start_offset_in_block, start_num_bytes, end_num_bytes);
				}else{ /* copy whole block */
					memcpy( buf, bh_array[i]->b_data, sb->s_blocksize);
				}				
				buf += sb->s_blocksize;
			}
		}
		/* release sector buffers and array */
		for(i = 0; i < array_size_use; i++){
			if((WRITE != operation ) || (is_not_block_aligned)){
				if(!buffer_uptodate(bh_array[i])){
					start_sector = (unsigned long long)(bh_array[i]->b_blocknr)* block_size_in_sec;
					printk("\n BH_ArrayXHddLowIO: operation = %d .read error in 1 or more sectors, start sector = " 
						XSECTOR_FORMAT_STRING ", count = %u !!!!!",
						operation, start_sector, bh_array[i]->b_size >> 9);
					stat = X_ERROR;
				}
			}
			brelse(bh_array[i]);
		}
	}
    return stat;
}

/*---------------------------------------------------------------------------*/

static int CheckAlignment(XSECTOR lba, XUSHORT count, int blocksize,int *start_offset_in_block,
							  int *start_num_bytes, int *end_num_bytes){
/*!<
  \Description: check if requested IO is aligned to block size and set parameters if not.
  \Parameters: 
      \- lba		: In Sector number
      \- count		: In: number of sectors for IO 
      \- blocksize	: in: block size as define in sb
      \- start_offset_in_block : out: firet block offset for IO. (relevant only if no aligned)
      \- start_num_bytes : out: num bytes to read in first block. (relevant only if no aligned)
      \- end_num_bytes : out: num bytes to read in last block. (relevant only if no aligned)
  \Returns: 0 if IO aligned, else 1.
\*---------------------------------------------------------------------------*/

	int is_not_aligned = 0;
	int block_size_in_sec;

	block_size_in_sec = blocksize/512;
	if ((count % block_size_in_sec != 0) ||((MODULO_64BIT(lba, (XSECTOR)block_size_in_sec)) != 0)){
		is_not_aligned = 1;
		/* calc start block offset and num bytes */
		/* casting from XSECTOR to unsigned int because offset is int*/
		*start_offset_in_block = (unsigned int)MODULO_64BIT(lba*512,(XSECTOR)blocksize); /* in bytes (including)*/
		*start_num_bytes = blocksize - (*start_offset_in_block); /* num byets till end of the block */
		if (count*512 <= (*start_num_bytes)){ /* if num bytes we ask is up to end of block */
			*start_num_bytes = count*512;
		}else{ /* if we ask for more - calc num bytes of end block */
			/* casting from XSECTOR to unsigned int because offset is int*/
			*end_num_bytes = (unsigned int)MODULO_64BIT((lba + count)*512,(XSECTOR)blocksize); /* in bytes */
			if (*end_num_bytes == 0){ /* is aligned */
				*end_num_bytes = blocksize;
			}
		}
	}
	return is_not_aligned;
}


/*---------------------------------------------------------------------------*/
static void CopyBuffers(int operation, struct buffer_head *bh, char *buf, XSECTOR start_block,
						   int start_offset_in_block, int start_num_bytes, int end_num_bytes){
/*!<
  \Description: copy part of the block according to the parameters
  			 used for start and end blocks when IO is not block aligned .
\*---------------------------------------------------------------------------*/

	char* buff_from, *buff_to;
	int offset_in_block, num_bytes;

    /* prepare offset and num bytes */
	if (bh->b_blocknr == start_block){ /* start block */
		offset_in_block = start_offset_in_block;
		num_bytes = start_num_bytes;
	}else{ /* end block */
		offset_in_block = 0;
		num_bytes = end_num_bytes;
	}
    /* prepare buffers */
	if (WRITE == operation){ /* write to bh */
		buff_from = buf;
		buff_to = bh->b_data + offset_in_block;
		/* if we write is less than block size - read before write to bh */
        if (num_bytes < bh->b_size){
			ll_rw_block(0, 1, &bh); 
			wait_on_buffer(bh);
		}
	}else{/* read from bh */
		buff_from = bh->b_data + offset_in_block;
		buff_to = buf;
	}
	memcpy( buff_to, buff_from, num_bytes); 
}


XSTATUS XHddLowErase(int deviceId, XSECTOR lba,  XUSHORT count)
{
	return X_ERROR;
}

XSTATUS XHddLowGetSerialNumber(int deviceId, char* pserialno)
{
	/* sizeof(*pserialno) should be more than 61 */
	strcpy(pserialno,SERIALNO);
	return XSTATUS_OK;
}

XHddLow_Status XHddLowGetStatus(int deviceId)
{
	XHddLow_Status	res = XHddLow_OK;
	if(!XtvHDPowerReady(deviceId))
		res = 11;										/* XHddLow_POWER_STATE_NOT_READY */
	return res;
}

/* check, if Disk was replaced (currently it is always XFALSE*/
XBOOL64 XHddLowChkMediaChange(int deviceId)
{
    return(XFALSE);
}

/*---------------------------------------------------------------------------*/
XSTATUS BdaAllocDevice(struct super_block *pSuperBlock, int *pIndex)
{
	XSTATUS 	status = X_ERROR; 
	BDA_DEVICE *pDevice;

	XDEBUG_DEFINE_FUNC(BdaAllocDevice);

	status = BDA_FindDeviceByID(INVALID_DEVICE_ID, &pDevice, pIndex);
	XERR_GO_P(status,X_OK);
	XERR_GO_P(pDevice->pSuperBlock, NULL);

	pDevice->pSuperBlock = pSuperBlock;

	status = X_OK; 
XDEBUG_EXIT_POINT
	return status; 
}

/*---------------------------------------------------------------------------*/
XSTATUS BdaFreeDevice(int index)
{
	XSTATUS 	status = X_ERROR; 
	BDA_DEVICE *pDevice;

	XDEBUG_DEFINE_FUNC(BdaFreeDevice);

	XERR_GO((index >= 0) && (index < MAX_NUM_PHYS_PARTS));

	pDevice = &BdaDevices[index];

	if (pDevice->pSuperBlock == NULL) {
		XDEBUG_LOW_REPORT_1(0u, "pSuperBlock is NULL for index %d",
				  			index);
	}
	/* 
	   DeviceId MUST be INVALID_DEVICE_ID in this stage since it is set
	   in XtvfsDrivers_ConnectDeviceDefault (XTVFS_Bind) which is called
	   after BdaAllocDevice
	 */  
	if (pDevice->deviceId != INVALID_DEVICE_ID) { 
		XDEBUG_WARNING_1(0u, "pDevice->deviceId (=%lu) != INVALID_DEVICE_ID",
			  			 pDevice->deviceId);
	}
	pDevice->deviceId 	 = INVALID_DEVICE_ID;
	pDevice->pSuperBlock = NULL;

	status = X_OK;
	
XDEBUG_EXIT_POINT	

	return status; 
}

/*---------------------------------------------------------------------------*/
int BDAGetIndexBySb(struct super_block *pSb)
{
	int sbno;
	
	XDEBUG_DEFINE_FUNC(BDAGetIndexBySb);
	
	for(sbno = 0; sbno < MAX_NUM_PHYS_PARTS; ++sbno){
		if (pSb == BdaDevices[sbno].pSuperBlock) {
			break;
		}
	}

	XERR_CHECK_RAISE(sbno < MAX_NUM_PHYS_PARTS, sbno, -1);

XDEBUG_EXIT_POINT	
	return sbno;
}


/*---------------------------------------------------------------------------*/
struct super_block * BdaGetSbByIndex(int index)
{
	BDA_DEVICE 			*pDevice; 
	struct super_block  *pSuperBlock = NULL; 
	
	XDEBUG_DEFINE_FUNC(BdaGetSbByIndex); 

	XERR_GO(index < MAX_NUM_PHYS_PARTS);

	pDevice = &BdaDevices[index];
	
	pSuperBlock = pDevice->pSuperBlock;
	
XDEBUG_EXIT_POINT
	return pSuperBlock; 
}
/*---------------------------------------------------------------------------*/
/*!<
	\Description: Gets the device object which is pointed to by deviceId

	Assumption: only one bind and mount process at a time. 
	No need to acquire a semaphore.

	\Parameters: 
		\- deviceId 	: in : deviceID
		\- ppDevice	: out: the device object
		\- pIndex	: out: if not NULL, the offset in the array of devices

	\Returns: XSTATUS X_OK if and only if the operation succeeded.
*/	
/*---------------------------------------------------------------------------*/
static XSTATUS BDA_FindDeviceByID(MSD_DEVICE_ID deviceId, BDA_DEVICE **ppDevice, int *pIndex)
{
	int 	idx;
	XSTATUS stat = X_ERROR; 
	
	XDEBUG_DEFINE_FUNC(BDA_FindDeviceByID);

	for (idx = 0; idx < MAX_NUM_PHYS_PARTS; ++idx) {
		if (BdaDevices[idx].deviceId == deviceId) {
			*ppDevice = &BdaDevices[idx];
			if (pIndex != NULL) {
				*pIndex = idx;
			}
			break  ;
		}
	}

	XERR_GO(idx < MAX_NUM_PHYS_PARTS);
	stat = X_OK; 
XDEBUG_EXIT_POINT
	if(stat != X_OK){
		XDEBUG_ERROR_3(0U,"deviceId = %lu, BdaDevices[0].deviceId = %lu =0x%lx", deviceId, BdaDevices[0].deviceId, BdaDevices[0].deviceId);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
/*!<
	\Description: Gets the super block pointer which is pointed to by deviceId

	\Parameters: 
		\- deviceId : in : the MSD Device ID.

	\Returns: the super block pointer, or NULL upon error.
*/	
/*---------------------------------------------------------------------------*/
struct super_block * BdaGetSbByDevId(MSD_DEVICE_ID deviceId)
{
	XSTATUS 			ret; 
	BDA_DEVICE 		   *pDevice; 
	struct super_block *pSuperBlock = NULL; 
	
	XDEBUG_DEFINE_FUNC(BdaGetSbByDevId); 
	
	ret = BDA_GetDevice(deviceId, &pDevice);
	XERR_GO_P(ret,X_OK);
	
	pSuperBlock = pDevice->pSuperBlock;
	
XDEBUG_EXIT_POINT
	return pSuperBlock; 
}

/*---------------------------------------------------------------------------*/
/*!
	\Description: Gets the device object which is pointed to by deviceId. If the deviceId is not found,
					pDevice can not be trusted. deviceId must not be INVALID_DEVICE_ID.

	\Parameters: 
	\- deviceId 	: in : deviceID must not be INVALID_DEVICE_ID
	\- ppDevice	: out: the device object

	\Returns: XSTATUS X_OK if and only if the operation succeeded.
*/	
/*---------------------------------------------------------------------------*/
static XSTATUS BDA_GetDevice(MSD_DEVICE_ID deviceId, BDA_DEVICE **ppDevice) 
{
	XSTATUS status = X_ERROR; 
	XDEBUG_DEFINE_FUNC(BDA_GetDevice);
	
	XERR_GO(INVALID_DEVICE_ID != deviceId);
	status = BDA_FindDeviceByID(deviceId, ppDevice, NULL);

XDEBUG_EXIT_POINT 
	return status;
}

/*---------------------------------------------------------------------------*/
/*!
	\Description: read the three additional data sectors and return the best one.
	\Parameters: 
	\- sb 	: in : the super block

	\Returns: the buffer_head pointer (with the data), or NULL if fails to read.
*/	
/*---------------------------------------------------------------------------*/
static struct buffer_head* BDA_ReadAdditionalData( struct super_block  *sb){

	struct buffer_head 		*bh[3] , *bh_return;
	BLKBUFF 				*pblk_arr[3];
	BLKBUFF 				blk_array[3];
	BLKBUFF					*pblk_correct;
	int 					is_need_recovery, i;
	
	XDEBUG_DEFINE_FUNC(BDA_ReadAdditionalData);

    /* read additional data sectors */
	bh[0] = sb_bread(sb, XTVFS_ADDITIONAL_DATA_SECTOR);
	bh[1] = sb_bread(sb, XTVFS_ADDITIONAL_DATA_SECTOR_BACKUP);
	bh[2] = sb_bread(sb, XTVFS_ADDITIONAL_DATA_SECTOR_4K_LAYOUT_BACKUP);

	/* convert bh to blk */
	for (i = 0 ; i< 3 ; i++){
		if (bh[i]){ /* read succeeded - update pblk with struct and data */
			pblk_arr[i] = &blk_array[i];
			pblk_arr[i]->data = bh[i]->b_data;
		}else{ /* read failed - pblk is NULL */
			pblk_arr[i] = NULL;
		}
	}
	/*  
        get best additional data out of the three.
        if they are all bad pblk_correct = NULL 
	    note: At this point we just want to read (we don't care of recoevry -
	    ReadAdditionalDataSectors will later handle it) 
	*/
	pc_get_best_additionaldata(pblk_arr, &pblk_correct, &is_need_recovery);

	/* convert blk to bh */
    bh_return = NULL; 
	for (i = 0 ; i< 3 ; i++){
		if (pblk_arr[i] == pblk_correct){ 
			bh_return = bh[i];
		}else{
			brelse(bh[i]); /* p.s. brelse can handle NULL */
		}
	}	
	return bh_return;		
}


/*---------------------------------------------------------------------------*/
/*!
	\Description: connects device ID to super block, called from primary driver stub

	\Parameters: 
	\- deviceName 	: in : index to the array of devices (BdaDevices) in ASCII

	\Returns: XSTATUS X_OK if and only if the operation succeeded.
*/	
/*---------------------------------------------------------------------------*/
XSTATUS XtvfsDrivers_ConnectDeviceDefault(char *deviceName) 
{
	XSTATUS 		stat = X_ERROR; 
	int	 			index; 
	MSD_DEVICE_ID 	deviceId; 
	BDA_DEVICE 	   *pDevice;
	char 		   *unused_endp ; 

	XDEBUG_DEFINE_FUNC(XtvfsDrivers_ConnectDevice);
	
	XDEBUG_LOW_REPORT_1(0u,"Enter: device name=%s",deviceName);
	
	stat = MSD_DeviceConnectedByName(XtvfsDrivers_GetPrimaryDriverId(),deviceName, &deviceId);
	XERR_GO_P(X_OK,stat);

	/* 
	   When binding the partition in CMA wrapper device name is set to the index
	   in the device array (BdaDevices) this is done since we have only the device
	   name that can be passed to this (XtvfsDrivers_ConnectDeviceDefault) function.
	 */
	index = simple_strtoul(deviceName, &unused_endp ,10); 

	pDevice = &BdaDevices[index];
	/* 
	   DeviceId MUST be INVALID_DEVICE_ID in this stage and super block must
	   be initialized as only BdaAllocDevice should have been called
	 */  
	XERR_GO(pDevice->deviceId == INVALID_DEVICE_ID); 
	XERR_GO(pDevice->pSuperBlock != NULL); 

	pDevice->deviceId = deviceId; 
	XDEBUG_LOW_REPORT_2(0u,"index=%d deviceId=%lu",index, pDevice->deviceId);


	stat = X_OK; 
XDEBUG_EXIT_POINT
	return stat ; 
}

/*---------------------------------------------------------------------------*/
/*!
	\Description: Disconnects a device

	\Parameters: 
	\- deviceId 	: in : deviceID must not be INVALID_DEVICE_ID

	\Returns: XSTATUS X_OK if and only if the operation succeeded.
*/	
/*---------------------------------------------------------------------------*/
XSTATUS XtvfsDrivers_DisconnectDeviceDefault(MSD_DEVICE_ID devId)
{
	XSTATUS 	stat ; 
	BDA_DEVICE *pDevice;
	
	XDEBUG_DEFINE_FUNC(XtvfsDrivers_DisconnectDevice);

	stat = BDA_GetDevice(devId, &pDevice);
	XERR_GO_P(stat,X_OK);
	pDevice->deviceId 		= INVALID_DEVICE_ID; 
	pDevice->pSuperBlock 	= NULL;

	stat = MSD_DeviceDisconnected(devId);
	XERR_GO_P(stat,X_OK);

	stat = X_OK; 
XDEBUG_EXIT_POINT
	return stat ; 
}

