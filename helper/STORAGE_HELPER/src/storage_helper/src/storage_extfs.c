//#include <stdio.h>
//#include <stdint.h>

/* private include */
#include <storage_priv.h>
#include <errno.h>
//#define _LARGEFILE64_SOURCE
#include <sys/types.h>
#include <unistd.h>	
#include <sys/ioctl.h>
/*
Return number of blocks per group.This is fixed based on the block size
*/
#define BLOCKS_PER_GROUP(x) (x * BITS_PER_BYTE)

struct ext2_group_desc {
        unsigned int block_bitmap;        /* Blocks bitmap block */
        unsigned int inode_bitmap;        /* Inodes bitmap block */
        unsigned int inode_table;         /* Inodes table block */
        unsigned short free_blocks_count;   /* Free blocks count */
        unsigned short free_inodes_count;   /* Free inodes count */
        unsigned short used_dirs_count;     /* Directories count */
        unsigned short pad;
        unsigned int bg_reserved[3];
};

struct identify_device_info
{
	unsigned short w0_105[106];
	unsigned short w106;
	unsigned short w107_116[10];	
	unsigned short w117_118[2];	
	unsigned short w119_208[90];
	unsigned short w209;
	unsigned short w210_255[46];
}__attribute__((packed));

/*
Enable this macro if we want to copy backup GDT from alternate group to primary group.
"e2fsck" we will do the same. SO we don't need to do this. That's why it is commented.
#ifdef COPY_EXT2_STRUCTURES
*/

uint32_t storage_get_hdd_phy_sector_size(XStoreDeviceInfo * pXStoreDeviceInfo);
static int32_t storage_extfs_get_sb(const char *dev_name, uint64_t sb_start_offset64,storage_extfs_sb *buf);

uint32_t storage_extfs_get_valid_sb_block_size(const char *dev_name, uint64_t sb_start_offset64);
uint64_t storage_extfs_get_block_group_with_valid_sb(const char *dev, uint32_t blk_size);
uint64_t storage_extfs_get_alt_sb_block_num(const char *dev, uint32_t *output_blk_size);
int get_extfs_block_size(void);
int fix_blocks(DeviceName  device,uint32_t startBlock,uint32_t numBlocks);
int storage_extfs_copy_superblock(char *partition_name,xuint64_t altSuperBlockNum, uint32_t extfs_block_size); 

XStoreDeviceInfo * listXStoreDeviceInfo_findElemByPartitionName(listXStoreDeviceInfo * list, DeviceName device);
int storage_disk_recovery_pase1(const XStorePartitionInfo    * const partition);

uint32_t storage_extfs_get_block_size_by_block_group(uint32_t blocks_per_group);

static int32_t storage_extfs_get_corrupted_sector(
            uint32_t *pCorrupted_sector,XStoreDeviceInfo * pXStoreDeviceInfo, uint32_t sector_addr, uint32_t num_of_sectors);

static int32_t storage_extfs_get_corrupted_sector(
            uint32_t *pCorrupted_sector,XStoreDeviceInfo * pXStoreDeviceInfo, uint32_t sector_addr, uint32_t num_of_sectors);

static int32_t storage_extfs_check_and_fix_corrupted_blocks(
            XStoreDeviceInfo  *pXStoreDeviceInfo, uint32_t startBlock,uint32_t numBlocks,
                uint32_t hdd_phy_sector_size, uint32_t extfs_block_size, uint32_t partition_start_sector);

static int32_t storage_extfs_wipe_corrupted_sector(XStoreDeviceInfo * pXStoreDeviceInfo, uint32_t sector_addr, uint32_t sect_size);

extern pthread_mutex_t * g_storageGlobalMutexLock ;
extern listXStoreDeviceInfo * myListXStoreDeviceInfo;

#define SECTOR_SIZE_512 512U
#define SECTOR_SIZE_4096 4096U
#define BLOCKS_FOR_INODE_BITMAP 1
#define BLOCKS_FOR_BLOCK_BITMAP 1
#define BLOCKS_FOR_SUPERBLOCK   1
#define SELECT_LBA_ADDRESSING_MODE  (1<<6) /*Set 6th bit in dev reg to select LBA addressing.*/
#define PRIMARY_SB_OFFSET 1024U
#define SUPERBLOCK_SIZE 1024

/**
 ******************************************************************
 *
 * @brief Get the hard disk physical size
 * This function uses identify device data for hard disk physical size.
 * Please see the storage helper psec for the algorithm to get HDD physical size.
 *
 * @param[in] pXStoreDeviceInfo - Device info 
 *
 * @return HDD sector size(either 512bytes or 4k)
 *
 *******************************************************************
 */
uint32_t storage_get_hdd_phy_sector_size(XStoreDeviceInfo * pXStoreDeviceInfo)
{
	uint8_t 		  ui8Status = 0U; 
	XStoreATAInRegisters myXStoreATAInRegisters;
	XStoreATAOutRegisters myXStoreATAOutRegisters;
	XStoreATADeviceCommand myXStoreATADeviceCommand;
	struct identify_device_info *pIdentify_device_info = NULL;	
	uint32_t logical_sect_size = 512, phy_sect_size = 512, align = 0;

	DBUG_ENTER("storage_get_hdd_phy_sector_size");

	do
	{
		memset(&myXStoreATAInRegisters, 0, sizeof(XStoreATAInRegisters));
		memset(&myXStoreATAOutRegisters, 0, sizeof(XStoreATAOutRegisters));
		memset(&myXStoreATADeviceCommand, 0, sizeof(XStoreATADeviceCommand));
		myXStoreATADeviceCommand.inAtaRegs = &myXStoreATAInRegisters;
		myXStoreATADeviceCommand.outAtaRegs = &myXStoreATAOutRegisters;

		pIdentify_device_info = sh_malloc(sizeof(struct identify_device_info));
		if(NULL == pIdentify_device_info)
		{
		   DBUG_PRINT("storage_get_hdd_phy_sector_size", ("malloc for %d bytes failed, errno:%d.",sizeof(struct identify_device_info), errno));
		   ui8Status = 1U;
		   break;
		}			
		memset(pIdentify_device_info, 0, sizeof(struct identify_device_info));
		
		myXStoreATAInRegisters.commandReg = (uint8_t )XSTORE_ATA_IDENTIFY_DEVICE;
		myXStoreATADeviceCommand.outBuffer = (uint8_t *)pIdentify_device_info;
		myXStoreATADeviceCommand.dataLength = sizeof(struct identify_device_info);			

		if(storage_drive_taskfile(pXStoreDeviceInfo,	&myXStoreATADeviceCommand) < 0)
		{
			DBUG_PRINT("storage_get_hdd_phy_sector_size", ("storage_drive_taskfile failed."));
			ui8Status = 1U;
			break;		
		}

		/*Please check the description of the algorithm in storage helper spec.*/
		/*
		word 106 - Physical sector size / logical sector size
			bit 15 Shall be cleared to zero
			bit 14 Shall be set to one
			bit 13 1 = Device has multiple logical sectors per physical sector.
			bit 12 1 = Device Logical Sector longer than 256 Words
			bits 11:4 Reserved
			bits 3:0 2X	logical sectors per physical sector

		word 117-118 -  Logical sector size (DWord)			
		*/
		if ((pIdentify_device_info->w106 & 0xd000) == 0x5000)
			logical_sect_size = (((pIdentify_device_info->w117_118[1] << 16)
				 + pIdentify_device_info->w117_118[0]) * sizeof(uint16_t)) ;

		if ((pIdentify_device_info->w106 & 0xe000) == 0x6000)
			phy_sect_size = logical_sect_size * (1 << (pIdentify_device_info->w106 & 0xf));

		if((pIdentify_device_info->w106 & (1<<13)) &&
			(pIdentify_device_info->w209 & 0xc000) == 0x4000)	
				align = pIdentify_device_info->w209 & 0x3fff;	
		
	}while(0);
	
	if(pIdentify_device_info)
		sh_free(pIdentify_device_info);
	
	DBUG_RETURN( phy_sect_size);	
}

/**
 ******************************************************************
  * @brief This function reads the superblock present at the given offset
 * and returns this to its client.
 *
 * @param[in] dev_name - partition name 
  * @param[in] sb_start_offset64 - superblock start offset 
 * @param[out] buf - Buffer to return superblock   
 *
 * @return -1/0 on fail or success.
  *******************************************************************
 */
int32_t storage_extfs_get_sb(const char *dev_name, uint64_t sb_start_offset64,storage_extfs_sb *buf)
{
	int32_t fd = -1,  ret = -1;

	DBUG_ENTER("storage_extfs_get_sb");
	DBUG_PRINT("storage_extfs_get_sb", ("  start offset provided to read sb = %llu", sb_start_offset64));

	do
	{
		memset(buf,0,sizeof(storage_extfs_sb));

		/*open the partition*/
		fd = open(dev_name, O_RDONLY);
		if(fd < 0)
		{
			DBUG_PRINT("storage_extfs_get_valid_sb_block_size", ("Error opening %s, errno = %d", dev_name, errno));
			break;
		}

		/*lseek to Superblock location*/
		if(sb_start_offset64 != lseek64(fd, sb_start_offset64, SEEK_SET))
		{
			DBUG_PRINT("storage_extfs_get_valid_sb_block_size",("lseek64 to %llu failed, errno:%d",sb_start_offset64,errno));
			break;
		}

		/*read the filesystem  superblock to EXT superblock structure*/
		if(read(fd, buf, sizeof(storage_extfs_sb)) < 0)
		{
			DBUG_PRINT("storage_extfs_get_valid_sb_block_size",("read() error, errno = %d", errno));
			break;
		}
		ret = 0;
	}while(0);

	if(fd>0) 
	{
		close(fd);
	}

	DBUG_RETURN(ret);
}

/**
 ******************************************************************
 * @brief This function finds the block number where alternate super block is stored.
 * It also outputs the extfs block size.
 *
 * @param[in] dev_name - partition name 
 * @param[out] output_blk_size - extfs block size   
 *
 * @return  extfs block number where alternate superblock is stored
  *******************************************************************
 */
uint64_t storage_extfs_get_alt_sb_block_num(const char *dev, uint32_t *output_blk_size)
{
	uint32_t blk_size;
	uint64_t group_block_num=0U;

	DBUG_ENTER("storage_extfs_get_alt_sb_block_num");
	DBUG_PRINT("storage_extfs_get_alt_sb_block_num", ("  partition name = %s", dev));

	/*
	To get the alternate backup superblock, we should know the file system block size
	previously used for formatting the partition.

	If the block value stored in primary superblock is not corrupted, use that in finding the
	alternate superblock. Otherwise try with 1024, 2048 and 4098 block sizes sequentially
	until we find the alternat superblock block number.
	*/

	/*
	Read the block value stored in primary superblock. If valid we use it
	to get alternate superblock.
	*/
	blk_size = storage_extfs_get_valid_sb_block_size(dev,  1024);
	if(blk_size == 0) /*block value in primary superblock is corrupted.*/
	{
		DBUG_PRINT("storage_extfs_get_alt_sb_block_num",("Primary SB is not valid. Trying other approaches."));

		/*try with 1024, 2048 and 4098 block sizes sequentially
		until we find the block group with valid alternate superblock block number.*/
		blk_size = EXT_DEF_LOG_BLK_SIZE; 
		while(blk_size <= BLOCK_SIZE_4096)
		{
			DBUG_PRINT("storage_extfs_get_alt_sb_block_num",("Tring with block size:%u ",blk_size));	

			group_block_num = storage_extfs_get_block_group_with_valid_sb(dev,blk_size);
			if(xuint64_t_cmp(&group_block_num,&u64zero) != 0)
			{
				break;   /*Got valid group with alternate superblock*/
			}
			blk_size *= 2;			
		}
	}
	else /*block value in primary superblock is valid.*/
	{
		DBUG_PRINT("storage_extfs_get_alt_sb_block_num",("Primary SB is valid. block size:%u ",blk_size));		

		/*Get the block number of the block in the block group with valid alternate superblock*/
		group_block_num = storage_extfs_get_block_group_with_valid_sb(dev, blk_size);
	}
	*output_blk_size = blk_size;

	DBUG_RETURN( group_block_num);
}

/**
 ******************************************************************
  * @brief This function copies super block present in the provided alternate block number
  * to primary superblock location(i.e byte 1024 starting from the partition).
 *
 * @param[in] partition_name - partition name 
  * @param[in] altSuperBlockNum - block number of alternate superblock
 * @param[out] extfs_block_size - extfs block size
 *
 * @return -1/0 on fail or success.
  *******************************************************************
 */
int storage_extfs_copy_superblock(char *partition_name,xuint64_t altSuperBlockNum, uint32_t extfs_block_size) 
{
	uint8_t *buf;
	int fd = -1, ret = -1;
	xuint64_t altSuperBlockOffset = 0;
	DBUG_ENTER("storage_extfs_copy_superblock");

	xuint64_t extfs_block_size64;

	
	extfs_block_size64 = u32_to_xuint64_t(0, extfs_block_size);	
	altSuperBlockOffset = xuint64_t_mult(&altSuperBlockNum, &extfs_block_size64);

	buf = sh_malloc(SUPERBLOCK_SIZE);
	if(buf == NULL)
	{
		DBUG_PRINT("storage_extfs_copy_superblock", ("malloc for %d bytes failed ,errno:%d",SUPERBLOCK_SIZE, errno));
		DBUG_RETURN( -1);	
	}
	
	do
	{
		memset(buf,0,SUPERBLOCK_SIZE);

		/*open the partition*/
		fd = open(partition_name, O_RDWR);
		if(fd < 0)
		{
			DBUG_PRINT("storage_extfs_copy_superblock", ("Error opening %s, errno = %d", partition_name, errno));
			break;
		}

		/*lseek to alternate Superblock location*/
		if(altSuperBlockOffset != lseek64(fd, altSuperBlockOffset, SEEK_SET))
		{
			DBUG_PRINT("storage_extfs_copy_superblock",("lseek64 to %llu failed, errno:%d",altSuperBlockOffset,errno));
			break;
		}
		


		/*read the filesystem  superblock to EXT superblock structure*/
		if(read(fd, buf, SUPERBLOCK_SIZE) < 0)
		{
			DBUG_PRINT("storage_extfs_copy_superblock",("read() error, errno = %d", errno));
			break;
		}

		/*lseek to primary Superblock location*/
		if(PRIMARY_SB_OFFSET != lseek(fd, PRIMARY_SB_OFFSET, SEEK_SET))
		{
			DBUG_PRINT("storage_extfs_copy_superblock",("lseek to %lu failed, errno:%d",PRIMARY_SB_OFFSET,errno));
			break;
		}

		/*Copy that to primery superblock location*/
		if(write(fd, buf, SUPERBLOCK_SIZE) < 0)
		{
			DBUG_PRINT("storage_extfs_copy_superblock",("write() error, errno = %d", errno));
			break;
		}

		ret = 0;
	}while(0);

	if(fd>0) 
	{
		close(fd);
	}
	sh_free(buf);
	DBUG_RETURN( ret);	
}
/**
 ******************************************************************
 * @brief This function checks whether the sector is corrupted or not within the given range
 *  It uses READ_VERIFY_SECTOR(i.e 0x40U) ATA command to finding the corrupted sector
 *
 * @param[in] pXStoreDeviceInfo - device info 
 * @param[in] sector_addr - start sector number from where to begin the search for finding 
 				the corrupted sector 
 * @param[in] num_of_sectors - how many sectors to search 
 * @param[out] pCorrupted_sector - Corrputed sector LBA if found, 0 otherwise
 *
 * @return -1/0 on fail/success.
  *******************************************************************
 */
int32_t storage_extfs_get_corrupted_sector(
	uint32_t *pCorrupted_sector,XStoreDeviceInfo * pXStoreDeviceInfo, uint32_t sector_addr, uint32_t num_of_sectors)
{
	XStoreATAInRegisters myXStoreATAInRegisters;
	XStoreATAOutRegisters myXStoreATAOutRegisters;
	XStoreATADeviceCommand myXStoreATADeviceCommand;

	memset(&myXStoreATAInRegisters, 0, sizeof(XStoreATAInRegisters));
	memset(&myXStoreATAOutRegisters, 0, sizeof(XStoreATAOutRegisters));
	memset(&myXStoreATADeviceCommand, 0, sizeof(XStoreATADeviceCommand));
	myXStoreATADeviceCommand.inAtaRegs = &myXStoreATAInRegisters;
	myXStoreATADeviceCommand.outAtaRegs = &myXStoreATAOutRegisters;
	
	myXStoreATAInRegisters.commandReg = (uint8_t )STORAGE_ATA_READ_VERIFY_SECTOR;		
	myXStoreATAInRegisters.sectorCountReg = (uint16_t )(num_of_sectors&0x00ff);;

	/* Fill start sector LBA address*/
	myXStoreATAInRegisters.sectorNumberReg = (uint16_t )(sector_addr&0x00ff);	 // LBA low - sector address (0)
	myXStoreATAInRegisters.cylLowReg = (uint16_t )((sector_addr>>8) & 0x00ff);  // LBA mid - sector address (0)
	myXStoreATAInRegisters.cylHighReg = (uint16_t )((sector_addr>>16)&0x00ff); // LBA high - sector address (0)
	myXStoreATAInRegisters.devHeadReg = (uint8_t ) (SELECT_LBA_ADDRESSING_MODE | ((sector_addr>>24)&0x0f));

	if(storage_drive_taskfile(pXStoreDeviceInfo,	&myXStoreATADeviceCommand) < 0)
	{
		/*Use debug macros here only to avoid unncessary logging. */
		DBUG_ENTER("storage_extfs_get_corrupted_sector");			
		DBUG_PRINT("storage_extfs_get_corrupted_sector", ("storage_drive_taskfile failed."));
		DBUG_RETURN( -1);
	}
	sector_addr = 0;
	
	/* If corrupted sector found, status reg is updated and the corrpted sector LBA address is copied by the device
	into the below registers*/
	if((myXStoreATAOutRegisters.statusReg & 0x51) == 0x51)
	{
		sector_addr = (myXStoreATAOutRegisters.sectorNumberReg & 0x00ff) | \
			((myXStoreATAOutRegisters.cylLowReg & 0x00ff) << 8)  |  \
			((myXStoreATAOutRegisters.cylHighReg & 0x00ff) << 16)  |  \
			((myXStoreATAOutRegisters.devHeadReg & 0x0f) << 24);
		/*Use debug macros here only to avoid unncessary logging. */		
		DBUG_ENTER("storage_extfs_get_corrupted_sector");		
		DBUG_PRINT("storage_extfs_get_corrupted_sector", ("corrupted sector num: %u(0x%x).",sector_addr,sector_addr));
		*pCorrupted_sector = sector_addr;		
		DBUG_RETURN( 0);	
	}
	else
	{
		*pCorrupted_sector = sector_addr;
		return 0;
	}
}

/**
 ******************************************************************
 * @brief This function  wipes(i.e writes "zeroes" in O_DIRECT mode) 
 * the corrpted  sector. This is how corrputed sector is made again usable.
 *
 * @param[in] pXStoreDeviceInfo - device info 
 * @param[in] sector_addr - sector number to be wiped
 * @param[in] sect_size - sector size 
 *
 * @return -1/0 on fail/success.
  *******************************************************************
 */
int32_t storage_extfs_wipe_corrupted_sector(XStoreDeviceInfo * pXStoreDeviceInfo, uint32_t sector_addr, uint32_t sect_size)
{
	XStoreATAInRegisters myXStoreATAInRegisters;
	XStoreATAOutRegisters myXStoreATAOutRegisters;
	XStoreATADeviceCommand myXStoreATADeviceCommand;
	uint8_t *buf;
	
	DBUG_ENTER("storage_extfs_wipe_corrupted_sector");
	
	memset(&myXStoreATAInRegisters, 0, sizeof(XStoreATAInRegisters));
	memset(&myXStoreATAOutRegisters, 0, sizeof(XStoreATAOutRegisters));
	memset(&myXStoreATADeviceCommand, 0, sizeof(XStoreATADeviceCommand));
	myXStoreATADeviceCommand.inAtaRegs = &myXStoreATAInRegisters;
	myXStoreATADeviceCommand.outAtaRegs = &myXStoreATAOutRegisters;

	buf = sh_malloc(sect_size);
	if(buf == NULL)
	{
		DBUG_PRINT("storage_extfs_wipe_corrupted_sector", ("malloc failed, errno:%d.",errno));
		DBUG_RETURN( -1);	
	}
	memset(buf, 0 , sect_size);
	
	myXStoreATAInRegisters.commandReg = (uint8_t )XSTORE_ATA_WRITE_SECTOR;
	myXStoreATADeviceCommand.inBuffer= buf;
	myXStoreATAInRegisters.sectorCountReg = 1;	
	myXStoreATAInRegisters.sectorNumberReg = (uint16_t )(sector_addr&0x00ff);	 // LBA low - sector address (0)
	myXStoreATAInRegisters.cylLowReg = (uint16_t )((sector_addr>>8) & 0x00ff);  // LBA mid - sector address (0)
	myXStoreATAInRegisters.cylHighReg = (uint16_t )((sector_addr>>16)&0x00ff); // LBA high - sector address (0)
	myXStoreATAInRegisters.devHeadReg = (uint8_t ) (SELECT_LBA_ADDRESSING_MODE | ((sector_addr>>24)&0x0f));

	if(storage_drive_taskfile(pXStoreDeviceInfo,	&myXStoreATADeviceCommand) < 0)
	{
		DBUG_PRINT("storage_extfs_wipe_corrupted_sector", ("storage_drive_taskfile failed."));
		sh_free(buf);		
		DBUG_RETURN(-1);
	}
	sh_free(buf);
	DBUG_RETURN(0);

}


/**
 ******************************************************************
 * @brief This function  maps ext2/3 file system blocks to corresponding sectors.
 * Then identifies and fixes the corresonding corrputed sectors.
 *
 * @param[in] pXStoreDeviceInfo - device info 
 * @param[in] startBlock - starting block to verify 
 * @param[in] numBlocks - number of blocks to verify  
 * @param[in] hdd_phy_sector_size - HDD sector size 
 * @param[in] extfs_block_size - ext2/3 file system block size
 * @param[in] partition_start_sector - sector at which partition starts 
 *
 * @return -1 fail. If success, returns Status i.e whether found and fixed corrupted sectors
 *              or not	
  *******************************************************************
 */
/*
 #ifdef COPY_EXT2_STRUCTURES
#define BLOCK_GDT 1 
 int32_t storage_extfs_check_and_fix_corrupted_blocks(
	XStoreDeviceInfo  *pXStoreDeviceInfo,int block_type, uint32_t startBlock,uint32_t numBlocks,
	uint32_t hdd_phy_sector_size, uint32_t extfs_block_size, uint32_t partition_start_sector, xuint64_t altblknum64)
#endif	
*/
int32_t storage_extfs_check_and_fix_corrupted_blocks(
	XStoreDeviceInfo  *pXStoreDeviceInfo, uint32_t startBlock,uint32_t numBlocks,
	uint32_t hdd_phy_sector_size, uint32_t extfs_block_size, uint32_t partition_start_sector)
{
	int32_t ret;		
	uint32_t totSectors, startSector;
	uint32_t corrupted_sector = 0;
	uint32_t status = NO_CORRUPTED_SECTORS;
/*
#ifdef COPY_EXT2_STRUCTURES
	uint32_t primary_gdt_start_sector, numSect;
	xuint64_t numSect64,tempVar64,altSectnum64,alt_gdt_start_sect64;
#endif
*/
	/* Conver total blocks to sectors */
	totSectors = (numBlocks * extfs_block_size)/hdd_phy_sector_size;
	/* Convert start block to start sector */
	startSector = (startBlock * extfs_block_size)/hdd_phy_sector_size;
	if(totSectors == 0) totSectors++;

 #if 0
 #ifdef COPY_EXT2_STRUCTURES	
	if(block_type == BLOCK_GDT)
	{
		
		if(extfs_block_size == 1024)
		{
			primary_gdt_start_sector = partition_start_sector + ((2*extfs_block_size)/hdd_phy_sector_size);
		}	
		else
		{
			primary_gdt_start_sector = partition_start_sector + (extfs_block_size/hdd_phy_sector_size);
		}
	}
#endif	
#endif


	/* As ATA commands work on the device and not on the partition, we have to convert partition's start sector number
	to the sector number from the starting of the device */
	startSector = startSector + partition_start_sector; 

    ret = -1;
	while(totSectors > 0)
	{
		/* One time only 255 sectors can be verified. Limitation in ATA command */
		if(totSectors > 255)
		{
			/* Check for the corrupted sector */
			ret = storage_extfs_get_corrupted_sector(&corrupted_sector,pXStoreDeviceInfo,  startSector, 255);	
			if(ret<0)
			{
#ifdef _STORAGE_HELPER_DEBUG
				printf("storage_extfs_check_and_fix_corrupted_blocks : storage_extfs_get_corrupted_sector failed.\n");
#endif		
			}
			else
			{				
				if(corrupted_sector != 0)			
				{
					/* Corrupted sector found. */	
#ifdef _STORAGE_HELPER_DEBUG
					printf("storage_extfs_check_and_fix_corrupted_blocks : corrupted sector num: %u(0x%x).\n",corrupted_sector,corrupted_sector);
#endif		
					/* Fix the corrupted sector */
					ret = storage_extfs_wipe_corrupted_sector(pXStoreDeviceInfo, corrupted_sector, hdd_phy_sector_size);
#if 0
#ifdef COPY_EXT2_STRUCTURES    
if(block_type == BLOCK_GDT)
{
numSect =  (corrupted_sector - primary_gdt_start_sector) + partition_start_sector + (extfs_block_size/hdd_phy_sector_size);
numSect64 = u32_to_xuint64_t(0, numSect);
printf("corrupted_sector:%d, primary_gdt_start_sector:%d, (extfs_block_size/hdd_phy_sector_size):%d\n",
	corrupted_sector,primary_gdt_start_sector,(extfs_block_size/hdd_phy_sector_size));
printf("numSect:%lu numSect64:%llu\n",numSect,numSect64);

tempVar64 = u32_to_xuint64_t(0, (extfs_block_size/hdd_phy_sector_size));
altSectnum64 = xuint64_t_mult(&altblknum64, &tempVar64);
printf("storage_extfs_check_and_fix_corrupted_blocks : corrupted sector num: %u altSecnum64:%llu.\n", \
	corrupted_sector,altSectnum64);

alt_gdt_start_sect64 = xuint64_t_add(&altSectnum64, &numSect64);
ret = copy_sector(pXStoreDeviceInfo->device.name,corrupted_sector,alt_gdt_start_sect64 ) ;
}
#endif
#endif	
					/* We change the satus to inform this to calling function */
					status = FIXED_CORRUPTED_SECTORS;
					totSectors = totSectors - (corrupted_sector - startSector);
					startSector = corrupted_sector;
				}
				else
				{
					startSector = startSector + 255;
					totSectors = totSectors - 255;
				}
			}
			
		}
		else
		{
			/* Check for the corrupted sector */
			ret = storage_extfs_get_corrupted_sector(&corrupted_sector,pXStoreDeviceInfo,  startSector, totSectors);	
			if(ret<0)
			{
#ifdef _STORAGE_HELPER_DEBUG
				printf("storage_extfs_check_and_fix_corrupted_blocks : storage_extfs_get_corrupted_sector failed.\n");
#endif		
			}
			else
			{
				/* Corrupted sector found. */
				if(corrupted_sector != 0)
				{
#ifdef _STORAGE_HELPER_DEBUG				
					printf("storage_extfs_check_and_fix_corrupted_blocks : corrupted sector num: %u(0x%x).\n",corrupted_sector,corrupted_sector);
#endif				
					/* Fix the corrupted sector */
					ret = storage_extfs_wipe_corrupted_sector(pXStoreDeviceInfo, corrupted_sector, hdd_phy_sector_size);
#if 0
#ifdef COPY_EXT2_STRUCTURES
					numSect = (extfs_block_size/hdd_phy_sector_size) + (corrupted_sector - primary_gdt_start_sector);
					numSect64 = u32_to_xuint64_t(0, numSect);
					
					tempVar64 = u32_to_xuint64_t(0, 2);
					altSectnum64 = xuint64_t_mult(&altblknum64, &tempVar64);
					
					alt_gdt_start_sect64 = xuint64_t_add(&altSectnum64, &numSect64);
					ret = copy_sector(pXStoreDeviceInfo->device.name,corrupted_sector,alt_gdt_start_sect64) ;
#endif
#endif					
					/* We change the satus to inform this to calling function */
					status = FIXED_CORRUPTED_SECTORS;
					totSectors = totSectors - (corrupted_sector - startSector);
					startSector = corrupted_sector;
				}
				else
				{
					totSectors = 0;
				}
			}
		}
	}

	if(ret<0)  /* storage_extfs_get_corrupted_sector failed */
	{
		return ret;
	}
	else
	{
		return status; /* No corrupted sectors found (or) fixed corrupted sectors */
	}
}

/*
@brief Detect and recover bad blcoks present in Ext2/3 metadata

 Each ext2/3 partition is divided into groups. Initial blocks of the group will have inode and block bitmaps and inode table. 
 Some groups will also have backup of superblock and GDT(group descriptor table).

This function detects and fixes badblocks in each group's metadata(i.e SB, GDT, inode and block bitmaps,inode tables) blocks.

Ext2/3 file systems have their own block size i.e 1k,2k,4k or 8k. Hard disk sector size will be 512 bytes or 4k.
These extfs blocks should be correctly mapped to their respective sectors. Then these sectors are checked to vefiy whether
corrputed or not. Once corrputed  sector is identified, we will write "zeroes" into that sector, which will recover the 
sector from corrpution. Then this sector can be used to store Ext2/3 metadata again through "e2fsck".

"e2fsck" can repair SB,GDT table,inode abd block bitmap blocks once they are wiped by us. 
If inode table in any group is wiped, then the files present in that group can't be recoverd( even using "e2fsck").
If inode table in primary group(which hosts "root" directoy) is corrpted, root directory can't be recoverd, hence the
whole file system in that partition can't be repaired. In this case we inform PDM that it has to format the partition again.

This function will be called twice from xstore_check_partition.
1)When it is called with IGNORE_FIRST_GROUP_INODE_TABLE flag, it recovers 
	-superblock, group descriptor table, inode and block bitmaps  present in the primary group
	-superblock, group descriptor table, inode and block bitmaps, inode tables present in other groups
2)When it is called with FIX_FIRST_GROUP_INODE_TABLE flag, it "zeros"(i.e recover from corruption)
	- inode table present in the primary group and request PDM to format the partition by returing -1

 * @param[in] partition - partition name
 * @param[in] fix_first_grp_inode_tab - flag whether to fix primary group inode table or not.
 *
 * @return 0/-1 on success/fail	
*/
int32_t storage_recover_corrupted_extfs_metadata_blocks(const XStorePartitionInfo    * const partition,const int fix_first_grp_inode_tab)
{
	XStoreDeviceInfo * pXStoreDeviceInfo = NULL;
	uint32_t	extfs_block_size = 0;
	int hdd_phy_sector_size = 0;
	int fix_sb =0;
	storage_extfs_sb *sb;
	uint32_t total_groups, blk_size, startBlock, numBlocks;
	int ret;
	xuint64_t altSuperBlockOffset;
	uint32_t block_size, num_group_desc_per_block, num_inode_blocks_per_group;
	uint32_t gdt_start_block, total_blocks_occupied_by_group_desc;
	uint32_t blocks_to_check, blocks_to_check_in_sb_group, grp_index, starting_block_of_group;
	xuint64_t sb_start_offset64;
	XStorePartitionInfo   *pXStorePartitionInfo;
	uint32_t partition_start_sector = 0;
	uint32_t inode_tab_start_block;
	xuint64_t extfs_block_size64;
		
	DBUG_ENTER("storage_recover_corrupted_extfs_metadata_blocks");

	/* Get the device info of the device on which partition exists */
	ret = storage_mutex_lock(g_storageGlobalMutexLock);  

	pXStoreDeviceInfo = listXStoreDeviceInfo_findElemByPartitionName(myListXStoreDeviceInfo, partition->device);
	if (pXStoreDeviceInfo == NULL)
	{
	    DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", ("no such device"));
        set_errno(ENODEV);
        
		ret = storage_mutex_unlock(g_storageGlobalMutexLock);	   
	    DBUG_RETURN(-1);
	}

	/* Get the parition info of this parition. We need partition's start sector. */
	pXStorePartitionInfo = listXStorePartitionInfo_findElemByPartitionName(myListXStoreDeviceInfo, pXStoreDeviceInfo, partition->device.name);
	if (pXStorePartitionInfo == NULL)
	{
	   DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", ("partition is invalid"));
       set_errno(ENODEV);
	   ret = storage_mutex_unlock(g_storageGlobalMutexLock);
		DBUG_RETURN(-1);
	}	
	
	ret = storage_mutex_unlock(g_storageGlobalMutexLock);
	
	partition_start_sector = pXStorePartitionInfo->startSector;

#ifdef _STORAGE_SD_MMC_DEVICE_SUPPORTED
    /* 
     * This reover partition code might not work for MMC/SD block partition devies 
     * Since the logic works based on ATA/SCSI commands and these commands are
     * not supported by MMC/SD block subsystem.
     */
    if(strstr(partition->device.name, "mmc"))
	{
        DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", ("Ignoring for MMC/SD device and partition"));
        DBUG_RETURN(0);
	}
#endif /* _STORAGE_SD_MMC_DEVICE_SUPPORTED */

	/* Physical sector size */
	hdd_phy_sector_size = storage_get_hdd_phy_sector_size(pXStoreDeviceInfo);

	DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", ("Physical sector size: %d",hdd_phy_sector_size));

	/* Allocate  memory to store superblock */
	sb = sh_malloc(sizeof(storage_extfs_sb)); 
	if(sb==NULL)
	{
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("malloc for %d bytes failed, errno:%d.",sizeof(storage_extfs_sb),errno));
		DBUG_RETURN(-1);
	}
	memset(sb, 0, sizeof(storage_extfs_sb));

	/* Check the validity of the primary superblock */
	sb_start_offset64 = u32_to_xuint64_t(0,1024); /* Convert into 64-bit */

	ret = storage_extfs_get_sb(partition->device.name, sb_start_offset64,sb);
	if(ret<0)
	{
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("Primary SB is not valid."));
		fix_sb = 1;		
	}
	else
	{
		/*Superblock is valid if its "magic" and "blocks_per_group" fields are valid.  */
		blk_size = storage_extfs_get_block_size_by_block_group(sb->blocks_per_group);
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("SB blocks_per_group:%d magic: 0x%x blk_size:%d.",sb->blocks_per_group,(uint16_t)sb->magic,blk_size ));		
		if((sb->magic != STORAGE_EXT_SB_MAGIC) || (blk_size == 0))		
		{
			DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("superblock in this location is not valid."));
			fix_sb = 1;			
		}
		else
		{
			extfs_block_size = blk_size;
		}
	}

	/* If primary superblock is corrupted, fill that with alternate superblock */
	if(fix_sb)
	{	
		altSuperBlockOffset = storage_extfs_get_alt_sb_block_num(partition->device.name, &extfs_block_size);
		if(xuint64_t_cmp(&altSuperBlockOffset,&u64zero) == 0)
		{
		    DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", ("	storage_extfs_get_alt_sb_block_num failed"));
            set_errno(EIO);               
			sh_free(sb);
			DBUG_RETURN(-1);
		}
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("extfs_block_size:%d.",extfs_block_size));

		/* Check and fix(i.e write zeros) Primary Superblock */
		if(extfs_block_size == 1024)
		{
			startBlock = 0;numBlocks = 2;
#if 0			
#ifdef COPY_EXT2_STRUCTURES			
			ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,0,startBlock, numBlocks,
				hdd_phy_sector_size,extfs_block_size,partition_start_sector,0);			
#endif
#endif 
		ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,startBlock, numBlocks,
			hdd_phy_sector_size,extfs_block_size,partition_start_sector); 		

		}
		else
		{
			startBlock = 0;numBlocks = 1;		
			ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,startBlock, numBlocks,
				hdd_phy_sector_size,extfs_block_size,partition_start_sector);
		}			
		if(ret<0)
		{
            DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", (" Detecting and wiping the block failed."));
            set_errno(EIO);
			sh_free(sb);
			DBUG_RETURN(-1);
		}

		/* Copy superblock from alternate location to primary group */
		ret = storage_extfs_copy_superblock(partition->device.name,altSuperBlockOffset, extfs_block_size);	
		if(ret<0)
		{
			   DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", (" Copying superblock from alternate location failed."));
		}

		DBUG_PRINT("storage_extfs_get_sb", ("   altSuperBlockOffset:%llu", altSuperBlockOffset));

		/* Issue with first group blocks. So use alternate superblock for meta data structures */
		extfs_block_size64 = u32_to_xuint64_t(0, extfs_block_size);	
		sb_start_offset64 = xuint64_t_mult(&altSuperBlockOffset, &extfs_block_size64);

		DBUG_PRINT("storage_extfs_get_sb", ("  calling storage_extfs_get_sb sb_start_offset64 = %llu altSuperBlockOffset:%llu", sb_start_offset64,altSuperBlockOffset));

		ret = storage_extfs_get_sb(partition->device.name, sb_start_offset64,sb);
		if(ret<0)
		{
			DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", (" Reading alternate superblock failed."));
			set_errno(EIO);
			sh_free(sb);
			DBUG_RETURN(-1);	   
		}		
	
	}	

	block_size = 1024 << sb->logical_block_size;
	DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("Succesfully read superblock. block_size:%d",block_size));	
	if(extfs_block_size != block_size)
	{
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("Mismatch between block sizes read earlier and now. block_size:%d extfs_block_size:%d",block_size,extfs_block_size));	
	    sh_free(sb);
		DBUG_RETURN(-1);		
	}
	
	DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("blocks_count:%d first_data_block:%d blocks_per_group:%d ",sb->blocks_count,sb->first_data_block,sb->blocks_per_group));	
	DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("extfs_block_size:%d sizeof (struct ext2_group_desc):%d",block_size,sizeof (struct ext2_group_desc)));
	DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("inodes_per_group:%d inode_size:%d",sb->inodes_per_group,sb->inode_size));


	/* Calculate the necessary data structer values */
	total_groups = (sb->blocks_count - sb->first_data_block + sb->blocks_per_group - 1);
	if(total_groups == 0 || sb->blocks_per_group == 0)
	{
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("Invalid total_groups:%d sb->blocks_per_group:%d\n",total_groups, sb->blocks_per_group));		
        DBUG_RETURN(-1);		
	}
	total_groups = total_groups/sb->blocks_per_group;

	if(block_size == 0)
	{
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("Invalid block_size:%d\n",block_size)); 	
		DBUG_RETURN(-1);		
	}		
	num_group_desc_per_block = block_size/sizeof (struct ext2_group_desc);
	
	total_blocks_occupied_by_group_desc = (total_groups + num_group_desc_per_block - 1);
	if(total_blocks_occupied_by_group_desc == 0 || num_group_desc_per_block==0)
	{
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("Invalid total_blocks_occupied_by_group_desc:%d num_group_desc_per_block:%d\n", \
			total_blocks_occupied_by_group_desc, num_group_desc_per_block)); 	
		DBUG_RETURN(-1);		
	}
	total_blocks_occupied_by_group_desc = total_blocks_occupied_by_group_desc/num_group_desc_per_block;

	DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("total_blocks_occupied_by_group_desc:%d ",total_blocks_occupied_by_group_desc));

	num_inode_blocks_per_group = ((sb->inodes_per_group * sb->inode_size) + block_size - 1);
	if(num_inode_blocks_per_group == 0)
	{
		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("Invalid num_inode_blocks_per_group:%d\n",num_inode_blocks_per_group));	
		DBUG_RETURN(-1);		
	}	
	num_inode_blocks_per_group = num_inode_blocks_per_group/block_size;
	DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("num_inode_blocks_per_group:%d ",num_inode_blocks_per_group));

	/* First data block varies according to block size */
	if(sb->first_data_block == 0)
	{
		gdt_start_block = 1;
	}
	else
	{
		gdt_start_block = 2;
	}

	/* Fix superblock, group descriptor table, inode and block bitmaps  present in the primary group
	     Also fix superblock, group descriptor table, inode and block bitmaps, inode tables present in other groups
	*/
	if(fix_first_grp_inode_tab == IGNORE_FIRST_GROUP_INODE_TABLE)
	{
#if 0			
#ifdef COPY_EXT2_STRUCTURES					
		ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,BLOCK_GDT,gdt_start_block, \
		total_blocks_occupied_by_group_desc,hdd_phy_sector_size,block_size,partition_start_sector,altSuperBlockOffset);	
		/*TODO: also call above function for inode and block bitmaps*/
#endif
#endif		
		/*Fix GDT, block and inode bitmaps in the first group*/	
		ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,gdt_start_block, \
		(total_blocks_occupied_by_group_desc+BLOCKS_FOR_BLOCK_BITMAP+BLOCKS_FOR_INODE_BITMAP),hdd_phy_sector_size,block_size,partition_start_sector);	
		if(ret<0)
		{
			DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", (" Detecting and wiping the bad block failed."));
            set_errno(EIO);
            sh_free(sb);
			DBUG_RETURN(-1);
		}					

		/* Fix all groups
		We use the  group descriptor table to know where the group is starting */
		blocks_to_check = BLOCKS_FOR_INODE_BITMAP + BLOCKS_FOR_BLOCK_BITMAP + num_inode_blocks_per_group;
		blocks_to_check_in_sb_group = BLOCKS_FOR_SUPERBLOCK + blocks_to_check  + total_blocks_occupied_by_group_desc;

		DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks",("blocks_to_check:%d, blocks_to_check_in_sb_group: %d\n",blocks_to_check,blocks_to_check_in_sb_group));


		for(grp_index=1;grp_index<total_groups;grp_index++) /*Skip first group*/
		{
			starting_block_of_group = (sb->blocks_per_group * grp_index)+sb->first_data_block;
			
	        if (storage_extfs_check_block_group_for_super(grp_index))
	        {
	                /*This group has backup superblock and GDT*/
	                ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,starting_block_of_group,
	                	blocks_to_check_in_sb_group,hdd_phy_sector_size,block_size,partition_start_sector);
					if(ret<0)
					{
						   DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", (" Detecting and wiping the bad block failed."));
						   set_errno(EIO);
						   sh_free(sb);
							 DBUG_RETURN(-1);
					}					
	        }
	        else
	        {
	                ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,starting_block_of_group,
						blocks_to_check,hdd_phy_sector_size,block_size,partition_start_sector);
					if(ret<0)
					{
						DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", (" Detecting and wiping the bad block failed."));
						set_errno(EIO);
						sh_free(sb);
						DBUG_RETURN(-1);
					}					
	        }
		}
	}
	else
	{
		/*fix first group inode table*/
			inode_tab_start_block = gdt_start_block + (total_blocks_occupied_by_group_desc+BLOCKS_FOR_BLOCK_BITMAP+BLOCKS_FOR_INODE_BITMAP);
		
			ret = storage_extfs_check_and_fix_corrupted_blocks(pXStoreDeviceInfo,inode_tab_start_block,
				num_inode_blocks_per_group, hdd_phy_sector_size,block_size,partition_start_sector); 
			if(ret<0)
			{
				DBUG_PRINT("storage_recover_corrupted_extfs_metadata_blocks", (" Detecting and wiping the bad block failed."));
			    set_errno(EIO);
				sh_free(sb);
				DBUG_RETURN(-1);
			}			
			/* Otherwise the status will be returned from the above call. We pass this to the calling function. */
		
	}
	sh_free(sb);
	return ret;
}

#if defined (_STORAGE_LINUX)
/*
The superblock is always located at byte offset 1024 from the start of the disk or partition. 
In a 1KiB block-size formatted file system, this is block 1,
but it will always be block 0 (at 1024 bytes within block 0) in larger block size file systems.
*/
static uint64_t storage_extfs_get_first_data_block(uint32_t blk_size)
{  
	if(blk_size == BLOCK_SIZE_1024)
	{
		return (1U) ;
	}
	else
	{
		return (0U);
	}
} 

/*
This function determines whether the group size(which we got from superblock) provided as input, is corrupted or not.
If this is valid, it gives the corresponding block size as output.

Blocks per group is fixed according to block size.
Valid block sizes are 1k,2k and 4k.  
8192, 16384 and 32768 are their corresponding group sizes( in blocks).

If the "blocks_per_group" input field is valid, its value must be one of the above group sizes.
So, if the above group size is valid, the alternate sperblock is valid and
we provide block size as output.

return 0 if group size is valid/ -1 for invalid group size
*/
uint32_t storage_extfs_get_block_size_by_block_group(uint32_t blocks_per_group)
{
	uint32_t blk_size = 0;

	switch(blocks_per_group)	
	{
		case BLOCKS_PER_GROUP_FOR_1024_BLOCK:
			blk_size = BLOCK_SIZE_1024;
			break;
		case BLOCKS_PER_GROUP_FOR_2048_BLOCK:
			blk_size = BLOCK_SIZE_2048;
			break;
		case BLOCKS_PER_GROUP_FOR_4096_BLOCK:
			blk_size = BLOCK_SIZE_4096;
			break;
		default:
			blk_size = 0U;
			break;
	}
	return blk_size;
}


/*
This function returns the number of ext2/3 block groups present in the ext2/3 partition.
*/
static uint32_t storage_extfs_get_num_block_groups(const char *dev,uint32_t blk_size)
{
	int fd=-1,ret;
	uint32_t uBlkSectorSize=0,sectors_per_block;
	xuint64_t u64_sector_count,u64_sectors_per_block,u64_total_extfs_blocks,u64_blocks_per_group;
	uint32_t groups=0;

	DBUG_ENTER("storage_extfs_get_num_block_groups");
	do
	{
		fd = open(dev,O_RDWR);
		if(fd<0)
		{
			DBUG_PRINT("storage_extfs_get_num_block_groups",("open %s failed, errno:%d",dev,errno));
			break;
		}
		else
		{
			/* Get the sector size of device */
			ret = ioctl(fd, BLKSSZGET, &uBlkSectorSize);
			if (ret < 0)
			{
				DBUG_PRINT("storage_extfs_get_num_block_groups", ("BLKSSZGET failed"));
				break;
			}
			else
			{
				/* Get the sector count */
				ret = do_blkgetsize(fd, uBlkSectorSize, &u64_sector_count);
				if (ret < 0)
				{
					DBUG_PRINT("storage_extfs_get_num_block_groups", ("do_blkgetsize() failed"));
					break;
				}
			}
		}
		
		/*We calcute total blocks present in the partition, then total blocks per each group(This is fixed and dependent on file size).
		Division of the above two gives the total block groups.
		*/

		sectors_per_block = blk_size/uBlkSectorSize; /*Total sectors per block*/
		u64_sectors_per_block = u32_to_xuint64_t(0,sectors_per_block); 	/*Convert into 64-bit integer*/	
		u64_total_extfs_blocks = xuint64_t_div(&u64_sector_count,&u64_sectors_per_block); /*Total extfs blocks present in the partition.*/

		u64_blocks_per_group =(xuint64_t) BLOCKS_PER_GROUP(blk_size); /*Total num of blocks present in each block group.*/

		groups = (uint32_t)xuint64_t_div(&u64_total_extfs_blocks, &u64_blocks_per_group); /*Total num of extfs block groups present in the partition.*/
		groups++; /*The above count will not include group 0, so incrementing here, to include group 0 also.*/
	}while(0);

	if(fd>0)
	{
		close(fd);
	}
	
	DBUG_PRINT("storage_extfs_get_num_block_groups",("Total extfs block groups present in the partition: %u",groups));
	DBUG_RETURN(groups) ;
}


/*
Check whether this block group has superblock?
*/
static int storage_extfs_check_root(int a, int b)
{
	if (a == 0)
	{
		return 1;
	}

	while (1) 
	{
		if (a == 1)
		{
			return 1;
		}
		if (a % b)
		{
			return 0;
		}
		a = a / b;
	}
}

/*
Check this block group has alternate backup superblock
*/
int storage_extfs_check_block_group_for_super(int group_block)
{
#if 0
	if ((storage_extfs_check_root(group_block, 3) || (storage_extfs_check_root(group_block, 5))) || (storage_extfs_check_root(group_block, 7)))

	{
		return 1;
	}
	else
	{
		return 0;
	}
#else
    if((storage_extfs_check_root(group_block, 3)))
    {
        return 1;
    }
    else if((storage_extfs_check_root(group_block,5)))
    {
        return 1;
    }
    else if((storage_extfs_check_root(group_block,7)))
    {
        return 1;
    }
    else
    {
        return 0;
    }
#endif
}

/*
Check the validity of the alternate super block.
We read the alternate superblock from the provided offset and then check its validity.
Superblock is valid if its "magic" and "blocks_per_group" fields are valid.

Returns extfs block size if it is valid, otherwise returns 0.
*/
uint32_t storage_extfs_get_valid_sb_block_size(const char *dev_name, uint64_t sb_start_offset64)
{
	int32_t fd = 0;
	uint32_t blk_size=0U;
	storage_extfs_sb *buf;

	DBUG_ENTER("storage_extfs_get_valid_sb_block_size");
	DBUG_PRINT("storage_extfs_get_valid_sb_block_size", ("  start offset provided to read sb = %llu", sb_start_offset64));

	do
	{
		buf = sh_malloc(sizeof(storage_extfs_sb));
		if(!buf)
		{
			DBUG_PRINT("storage_extfs_get_valid_sb_block_size",("Error allocating memory. errno = %d",errno));
			break;
		}
		memset(buf,0,sizeof(storage_extfs_sb));

		/*open the partition*/
		fd = open(dev_name, O_RDONLY);
		if(fd < 0)
		{
			DBUG_PRINT("storage_extfs_get_valid_sb_block_size", ("Error opening %s, errno = %d", dev_name, errno));
			break;
		}

		/*lseek to Superblock location*/
		if(sb_start_offset64 != lseek64(fd, sb_start_offset64, SEEK_SET))
		{
			DBUG_PRINT("storage_extfs_get_valid_sb_block_size",("lseek64 to %llu failed, errno:%d",sb_start_offset64,errno));
			break;
		}

		/*read the filesystem  superblock to EXT superblock structure*/
		if(read(fd, buf, sizeof(*buf)) < 0)
		{
			DBUG_PRINT("storage_extfs_get_valid_sb_block_size",("read() error, errno = %d", errno));
			break;
		}

		DBUG_PRINT("storage_extfs_get_valid_sb_block_size",("logical_block_size:%u blocks_per_group:%u magic:0x%x",  \
						buf->logical_block_size,buf->blocks_per_group,(unsigned short)buf->magic));

		/*Superblock is valid if its "magic" and "blocks_per_group" fields are valid.  */
		blk_size = storage_extfs_get_block_size_by_block_group(buf->blocks_per_group);
		if((buf->magic != STORAGE_EXT_SB_MAGIC) || (blk_size == 0))		
		{
			DBUG_PRINT("xstore_check_partition",("superblock in this location is not valid."));
			blk_size = 0; /*If the superblock is not valid, we have to return 0 as block size.*/
		}
	}while(0);

	if(fd>0) 
	{
		close(fd);
	}
	if(buf)
	{
		sh_free(buf);
	}

	DBUG_RETURN(blk_size);
}

/*
This function finds the block number of the first "block group" which has
valid alternate superblock. 

Returns valid block number if superblock at this block is valid, otherwise returns 0.
*/
uint64_t storage_extfs_get_block_group_with_valid_sb(const char *dev, uint32_t blk_size)
{
	uint32_t group_index,groups,ret,blocks_per_group;
	uint64_t group_block_num=0U,blocks_per_group64=0U,sb_start_offset64=0U;
	uint64_t blk_size64 = 0U,valid_group_block_num = 0U;

	DBUG_ENTER("storage_extfs_get_block_group_with_valid_sb");

	/*
	All the blocks in ext2 will be arraged into groups.
	Alternate superblocks will be present in only few groups.
	If a group is having alternate superblock, then the superblock will be 
	present in the first block in that group.
	*/

	/*
	Get  primary superblock block number. This will be the first block in the partition.
	It depends on block size.
	*/
	group_block_num = storage_extfs_get_first_data_block(blk_size); /*Very imp*/

	/*Get the number of groups present in the partition. */		
	groups =  storage_extfs_get_num_block_groups(dev, blk_size);

	/*Search for alternate superblock in each group*/	
	for (group_index = 1; group_index < groups; group_index++) 
	{
		/*Ge the first block in this  group*/
		blocks_per_group =  BLOCKS_PER_GROUP(blk_size);
		blocks_per_group64 = u32_to_xuint64_t(0,blocks_per_group);		
		group_block_num = xuint64_t_add(&group_block_num, &blocks_per_group64);

		/*
		Does this block in the group contain superblock? 
		Only some groups contain alternate superblock
		*/
		if (!storage_extfs_check_block_group_for_super(group_index))
		{
			continue;
		}

		/*
		Check the validity of the alternate super block.
		We pass the offset of the block in the group where superblock is present,
		this function reads the superblock present at the given input offset,
		if superblock valid, returns its block size.
		*/
		blk_size64 = u32_to_xuint64_t(0,blk_size);
		sb_start_offset64 = xuint64_t_mult(&group_block_num,&blk_size64);
		ret = storage_extfs_get_valid_sb_block_size(dev,  sb_start_offset64);
		if(ret == 0)
		{
			DBUG_PRINT("storage_extfs_get_block_group_with_valid_sb", \
							("This group: %u has not valid sb. i.e SB at block: %u is not valid",group_index,group_block_num));

			/*Check next group*/
		}
		else
		{
			/*Got valid alternate superblock, breaking to return superblock block number */
			valid_group_block_num = group_block_num;
			DBUG_PRINT("storage_extfs_get_block_group_with_valid_sb",("This block:%llu has valid sb.",valid_group_block_num));			
			break;
		}
	}

	DBUG_RETURN(valid_group_block_num);
}


#endif



