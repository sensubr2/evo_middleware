/**
 * @file storage_partition_format_usage_lnx.c
 *
 * @verbatim
 *
 * Copyright (c) NDS Limited 2007
 *
 * P R O P R I E T A R Y  & C O N F I D E N T I A L
 *
 * The copyright of this code and related documentation together with
 * any other associated intellectual property rights are vested in
 * NDS Limited and may not be used except in accordance with the terms
 * of the licence that you have entered into with NDS Limited.
 * Use of this material without an express licence from NDS Limited
 * shall be an infringement of copyright and any other intellectual
 * property rights that may be incorporated with this material.
 *
 * @endverbatim
 *
 * @project    $project $
 * @component     $component $
 * @interface     $filename$
 * @identifier    $id   $
 * @creation      $date $
 * @author     $author $
 * @version    $revision $
 * @modification  $author:$$date:$$modtime:$
 *
 * @brief   Convert request/response objects into byte array buffer
 *    Convert byte array buffer into request/response objects
 */

/*****************************************************************************/
/*** I N C L U D E S *********************************************************/
/*****************************************************************************/
#include <fcntl.h>
#include <sys/mount.h>
#include <unistd.h>
#include <sys/wait.h>
#include <errno.h>
#include <sys/stat.h>
#if defined (_STORAGE_LINUX_STB)
#include <rpc/rpc.h>
#include <rpc/pmap_prot.h>
#include <rpc/pmap_clnt.h>
#include <sys/socket.h>
#define  _LINUX_IN_H
#include <linux/nfs_mount.h>
#undef  _LINUX_IN_H
#include <sys/types.h>
#include <sys/utsname.h>
#include <arpa/inet.h>
#endif

/* private include */
#include <storage_priv.h>

int storage_find_and_execute_utility(char * ,char **);
int storage_process_child_exit_status(int32_t status,char * execName);
#if defined (_STORAGE_LINUX_FLASH)
int storage_get_mtd_name(char *,char *);
#endif

#define STORAGE_FORMAT_UTIL_FLASH "flash_eraseall"
#define STORAGE_FORMAT_UTIL_EXT2 "mke2fs"
#define STORAGE_FORMAT_UTIL_EXT_UPGRADE "tune2fs"
#define STORAGE_FORMAT_UTIL_EXT3 "mkfs.ext3"
#define STORAGE_FORMAT_UTIL_XTV "xtvfs_format"
#define STORAGE_FORMAT_UTIL_MHSBFS "MkMhwSbfs"
#define STORAGE_FSCHECK_UTIL_EXT "e2fsck"
#define STORAGE_FSCHECK_UTIL_MHSBFS "MhwSbfsCk"
#define STORAGE_FORMAT_UTIL_UBIFS "ubiupdatevol"   

#if defined (_STORAGE_LINUX_STB)
/**
 * @brief length of NFS Root Directory name 
 */
#define ROOTHANDLESIZE     32U
#ifndef NFS_FHSIZE
/**
 * @brief NFS Root FileHandle name size  
 */
#define NFS_FHSIZE   32U
#endif

/**
 * @brief NFS Root FileHandle.
 */
typedef char roothandle[ROOTHANDLESIZE];

/**
 * @brief output of callrpc is stored into this structure
 */
struct mountoutput {
   uint32_t mount_error;
   roothandle rootfilehandle;

};
/**
 * @brief output of callrpc is stored into this structure
 */
typedef struct mountoutput mountoutput;

#endif

/** @name NFS Mount Flags
 *
 */
/*@{*/
#define MOUNT_VERSION         2
#define MOUNT_TIME               7
#define MOUNT_RETRANS         3
#define MOUNT_ACREGMIN       3
#define MOUNT_ACREGMAX     60
#define MOUNT_ACDIRMIN      30
#define MOUNT_ACDIRMAX      60
#define MOUNT_NAMLEN        256
/*@}*/
int32_t _storage_dbug_level = 0;

extern size_t nvramfs_sbsize;
extern off_t nvramfs_sboffset;
extern unsigned char * nvramfs_sb;

/** @name MHSBFS file system block information
 *
 */
/*@{*/
#define N_BLOCKS_PER_CLUSTER_BIT    "12"
#define N_BLOCKS                    "0"
/*@}*/

/**
 * @brief length of the command arguments used in execve() system call.
 */
#define CMD_ARGS_NB                 10

#define MAKE_VERSION(p,q,r)     (65536*(p) + 256*(q) + (r))

/** @name Macros defining NFS Mount demon
 *
 */
/*@{*/
#define MNTVERSION               1U
#define MNTDEMON               100005U
#define MNTPROCESS           1U
#define DIR_SIZE              1024U


#if defined (_STORAGE_LINUX)
/**
 *EXT fs superblock structure
 */
typedef struct {
unsigned char dummy_0_3[4];
unsigned int	blocks_count;		/* blocks_count_4_7*/	
unsigned char dummy_8_19[12];	
unsigned int	first_data_block;	/* First Data Block first_data_block_20_23 */
unsigned int	logical_block_size;	/* Block size  log_block_size_24_27*/
unsigned char dummy_28_31[4];	
unsigned int	blocks_per_group;	/* # Blocks per group s_blocks_per_group_32_35*/
unsigned char dummy_36_55[20];		
unsigned short	magic;		/* Magic signature s_magic_56_57*/
unsigned short	state;		/* File system state s_state_58_59*/	
unsigned char dummy_60_89[30];	
unsigned short	block_group_nr; 	/* block group # of this superblock s_block_group_nr_90_91*/
unsigned int	feature; 	/* compatible feature set s_feature_compat_92_95*/
unsigned char dummy_96_1023[928];	
}__attribute__((packed)) storage_extfs_sb;

#endif
#define BLOCKS_PER_GROUP_FOR_1024_BLOCK 8192U
#define BLOCKS_PER_GROUP_FOR_2048_BLOCK 16384U
#define BLOCKS_PER_GROUP_FOR_4096_BLOCK 32768U

#define BLOCK_SIZE_1024  1024U
#define BLOCK_SIZE_2048  2048U
#define BLOCK_SIZE_4096  4096U
#define BITS_PER_BYTE 8
#define MIN_BLOCK_SIZE 1
#define MAX_BLOCK_SIZE 4
#define EXT_DEF_LOG_BLK_SIZE 1024

#if defined (_STORAGE_LINUX)
extern int32_t do_blkgetsize (int fd, uint32_t uBlkSectorSize, __storage_uint64_t * puBlkSize64);
uint64_t storage_extfs_get_first_data_block(uint32_t blk_size);
uint32_t storage_extfs_get_block_size_by_block_group(uint32_t blocks_per_group);
uint32_t storage_extfs_get_num_block_groups(char *dev,uint32_t blk_size);
static int storage_extfs_check_root(int a, int b);
int storage_extfs_check_block_group_for_super(int group_block);
uint32_t storage_extfs_get_num_blocks_per_group(uint32_t blk_size);
uint32_t storage_extfs_get_valid_sb_block_size(char *dev_name, uint64_t sb_start_offset64);
uint64_t storage_extfs_get_block_group_with_valid_sb(char *dev, uint32_t blk_size);
uint64_t storage_extfs_get_alt_sb_block_num(char *dev);
#endif

/*@}*/
/*****************************************************************************/
/*** S T A T I C *************************************************************/
/*****************************************************************************/

#if defined (_STORAGE_LINUX)
/*
The superblock is always located at byte offset 1024 from the start of the disk or partition. 
In a 1KiB block-size formatted file system, this is block 1,
but it will always be block 0 (at 1024 bytes within block 0) in larger block size file systems.
*/
uint64_t storage_extfs_get_first_data_block(uint32_t blk_size)
{  
	if(blk_size == BLOCK_SIZE_1024)
		return (1U) ;
	else
		return (0U);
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
	}
	return blk_size;
}


/*
This function returns the number of ext2/3 block groups present in the ext2/3 partition.
*/
uint32_t storage_extfs_get_num_block_groups(char *dev,uint32_t blk_size)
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

		u64_blocks_per_group =(xuint64_t) storage_extfs_get_num_blocks_per_group(blk_size); /*Total num of blocks present in each block group.*/

		groups = (uint32_t)xuint64_t_div(&u64_total_extfs_blocks, &u64_blocks_per_group); /*Total num of extfs block groups present in the partition.*/
		groups++; /*The above count will not include group 0, so incrementing here, to include group 0 also.*/
	}while(0);

	if(fd>0) close(fd);
	
	DBUG_PRINT("storage_extfs_get_num_block_groups",("Total extfs block groups present in the partition: %u",groups));
	DBUG_RETURN(groups) ;
}


/*
Check whether this block group has superblock?
*/
int storage_extfs_check_root(int a, int b)
{
	if (a == 0)
		return 1;

	while (1) 
	{
		if (a == 1)
			return 1;
		if (a % b)
			return 0;
		a = a / b;
	}
}

/*
Check this block group has alternate backup superblock
*/
int storage_extfs_check_block_group_for_super(int group_block)
{
	if (storage_extfs_check_root(group_block, 3) || (storage_extfs_check_root(group_block, 5)) ||  \
	    storage_extfs_check_root(group_block, 7))
		return 1;

	return 0;
}

/*
Return number of blocks per group.This is fixed based on the block size
*/
uint32_t storage_extfs_get_num_blocks_per_group(uint32_t blk_size)
{
	uint32_t bipmap_size;

	bipmap_size = blk_size * BITS_PER_BYTE;
	return bipmap_size;
}

/*
Check the validity of the alternate super block.
We read the alternate superblock from the provided offset and then check its validity.
Superblock is valid if its "magic" and "blocks_per_group" fields are valid.

Returns extfs block size if it is valid, otherwise returns 0.
*/
uint32_t storage_extfs_get_valid_sb_block_size(char *dev_name, uint64_t sb_start_offset64)
{
	int32_t fd = 0;
	uint32_t blk_size=0U;
	storage_extfs_sb *buf;

	DBUG_ENTER("storage_extfs_get_valid_sb_block_size");
	DBUG_PRINT("storage_extfs_get_valid_sb_block_size", ("  start offset provided to read sb = %llu", sb_start_offset64));

	do
	{
		buf = malloc(sizeof(storage_extfs_sb));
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

	if(fd>0) close(fd);
	if(buf) free(buf);

	DBUG_RETURN(blk_size);
}

/*
This function finds the block number of the first "block group" which has
valid alternate superblock. 

Returns valid block number if superblock at this block is valid, otherwise returns 0.
*/
uint64_t storage_extfs_get_block_group_with_valid_sb(char *dev, uint32_t blk_size)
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
		blocks_per_group =  storage_extfs_get_num_blocks_per_group(blk_size);
		blocks_per_group64 = u32_to_xuint64_t(0,blocks_per_group);		
		group_block_num = xuint64_t_add(&group_block_num, &blocks_per_group64);

		/*
		Does this block in the group contain superblock? 
		Only some groups contain alternate superblock
		*/
		if (!storage_extfs_check_block_group_for_super(group_index))
			continue;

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

/*
This function finds the block number of the alternate super block.
*/
uint64_t storage_extfs_get_alt_sb_block_num(char *dev)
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
				break;   /*Got valid group with alternate superblock*/
			blk_size *= 2;			
		}
	}
	else /*block value in primary superblock is valid.*/
	{
		DBUG_PRINT("storage_extfs_get_alt_sb_block_num",("Primary SB is valid. block size:%u ",blk_size));		

		/*Get the block number of the block in the block group with valid alternate superblock*/
		group_block_num = storage_extfs_get_block_group_with_valid_sb(dev, blk_size);
	}

	DBUG_RETURN( group_block_num);
}
#endif

#if defined (_STORAGE_LINUX_STB)

/**
 * @brief To encode the parameters passing to remote procedure
 *
 * @param[in]   servermntlocation - is  the  address of the procedures argument
 * @param[out] xdr - encoded input parameter
 * 
 * @return  TRUE/FALSE
 */
static bool_t storage_servermntlocation (XDR *xdr, char **servermntlocation)
{
   if (!xdr_string (xdr, servermntlocation, DIR_SIZE))    return FALSE;

   return TRUE;
}

/**
 * @brief To decode  the results from the  remote procedure
 *
 * @param[in] xdr - encoded result
 * @param[out] objp - root file handle after parsing encoded result
 *
 * @return  TRUE/FALSE
 */
static bool_t storage_getmountoutput (XDR *xdr, mountoutput *objp)
{
   if (!xdr_u_int (xdr, &objp->mount_error))   return FALSE;

   if(objp->mount_error == 0)
   {
      if (!xdr_opaque (xdr, objp->rootfilehandle,ROOTHANDLESIZE))   return FALSE;
   }

   return TRUE;
}

#endif

static int ValidateUBIFSPartitionStatus(char *deviceName, int *isUSBFSCorrupted)
{
#define MAX_SYSFS_ENTRY_SIZE 	100
#define MAX_BUFFER_SIZE	 10

     int ret, fd, UBIDevice, UBIVolume;
     char *sysfsEntry;	 
     char buffer[MAX_BUFFER_SIZE]="";	 

     *isUSBFSCorrupted=0;	 
     ret=sscanf(deviceName,"/dev/ubi%d_%d",&UBIDevice,&UBIVolume);
     if (ret!=2)     
     { 
           DBUG_PRINT("ValidateUBIFSPartitionStatus",("DeviceName [%s] is Invalid \n",deviceName));
           return -1;   
      }				 

	  sysfsEntry=STORAGE_MALLOC(MAX_SYSFS_ENTRY_SIZE);
	  if (sysfsEntry == NULL)
	  {
           DBUG_PRINT("ValidateUBIFSPartitionStatus",("Failed to allocate memory of size %d bytes. errno = %d \n",MAX_SYSFS_ENTRY_SIZE,errno));
           return -1;   
      }
	  
      sprintf(sysfsEntry,"/sys/devices/virtual/ubi/ubi%d/ubi%d_%d/corrupted",UBIDevice,UBIDevice,UBIVolume);
      fd=open(sysfsEntry,O_RDONLY);    
      if (fd == -1)    
      {        
             DBUG_PRINT("ValidateUBIFSPartitionStatus",("Opening the sysfs entry [%s] failed with errno = %d \n",sysfsEntry,errno));        
	      STORAGE_FREE(sysfsEntry);
		  return -1;  
      }    

      ret = read(fd,buffer,MAX_BUFFER_SIZE);    
      if (ret > 0)    
      {        
            if (buffer[0] == '0')        
	     {            
	         DBUG_PRINT("ValidateUBIFSPartitionStatus",("UBIFS volume is not corrupted. \n"));
	         *isUSBFSCorrupted=0;        
	      }
	      else if (buffer[0] == '1')
	      {  
	          DBUG_PRINT("ValidateUBIFSPartitionStatus",("UBIFS volume is corrupted. \n"));
		   *isUSBFSCorrupted=1;
	      }
	      else 
	      { 
	          DBUG_PRINT("ValidateUBIFSPartitionStatus",("The sysfs value for [%s] does not match with standard values. Value = %s \n",sysfsEntry,buffer));
	       } 
       }
	else
	{ 
	     DBUG_PRINT("ValidateUBIFSPartitionStatus",("Reading the sysfs entry [%s] failed with errno = %d \n",sysfsEntry,errno));
       } 
	close(fd);    
    STORAGE_FREE(sysfsEntry);	
	return 0;
}


/*****************************************************************************/
/*** P U B L I C  I N T E R F A C E ******************************************/
/*****************************************************************************/
/**
 ******************************************************************
 *
 *  @brief Mounts the specified partition at the specified mount point.
 *  Internally calls the mount system call.
 *
 * @param[in] mountPoint - mount point
 * @param[in] partitionInfo - partition name and file system type
 * @param[in] mountFlags - (read-only/read-write)
 * @param[in] mountData - specific to file system
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_mount_partition(
      const XStoreMountPoint mountPoint,
      const XStorePartitionInfo * const partitionInfo,
      const uint32_t mountFlags,
      const void * const mountData)
{
   char * fstype = NULL;
   void * data;
   int ret = 0;
#if defined (_STORAGE_LINUX_STB)
   uint32_t ui32Flag = 0U;
   struct nfs_mount_data * p_nfs_mount_data = NULL;
   XStoreFSNFSMount * pXStoreFSNFSMount = NULL;
   char *host, *servermntlocation;
   enum clnt_stat clntstat;
   struct sockaddr_in nfs_server_addr;
   static struct pmap pmap_mountdata = {MNTDEMON, 2U, IPPROTO_UDP, 0U};
   int32_t  nfsclientsock;
   struct mountoutput mount_output;
   uint16_t nfsport = 0U;
   long unsigned nfsvers = 0U;
   void *         addr = NULL;
#else
   char * p_nfs_mount_data = NULL; 
#endif
   uint8_t     ui8Status = 0U;
   struct pmaplist * pmapl;
   XStoreFSEXTMount *pXStoreFSEXTMount;
   struct stat statbuf;

   DBUG_ENTER("xstore_mount_partition");
   DBUG_PRINT("xstore_mount_partition", ("  mountPoint  = %s", mountPoint));

#if defined (_STORAGE_LINUX_STB)
   mount_output.mount_error = 0U; /* Initialise to avoid MISRA*/
#endif

   do
   {
      if (partitionInfo->type != XSTORE_FS_NFS)
      {
         DBUG_PRINT("xstore_mount_partition", ("  device name = %s", partitionInfo->device.name));
      }
      DBUG_PRINT("xstore_mount_partition", ("  type        = %d", partitionInfo->type));
      DBUG_PRINT("xstore_mount_partition", ("  mountflags = %u", mountFlags));

      data = (void *)mountData;

      switch(partitionInfo->type)
      {
         case XSTORE_FS_NFS:
            {
               fstype = "nfs";
#if defined (_STORAGE_LINUX_STB)
               pXStoreFSNFSMount = (XStoreFSNFSMount *)mountData;
               p_nfs_mount_data = (struct nfs_mount_data *)STORAGE_MALLOC(sizeof(struct nfs_mount_data));
               if (p_nfs_mount_data == NULL)
               {
                  DBUG_PRINT("xstore_mount_partition", ("malloc() failed, errno = %d", errno));
                  /*Added errno for WP212*/
                  errno = ENOMEM;
                  ui8Status = 1U;
                  break;
               }
               DBUG_PRINT_MEM("xstore_mount_partition", p_nfs_mount_data);
               memset(p_nfs_mount_data, 0, sizeof(struct nfs_mount_data));
               servermntlocation = pXStoreFSNFSMount->serverMountPoint;

               ui32Flag = ((uint32_t)p_nfs_mount_data->flags) | 0U /*NFS_MOUNT_UDP*/;
               p_nfs_mount_data->flags = (int32_t)ui32Flag ;
               ui32Flag = ((uint32_t)p_nfs_mount_data->flags) | ((uint32_t)NFS_MOUNT_NONLM);
               p_nfs_mount_data->flags  = (int32_t)ui32Flag;

               p_nfs_mount_data->version  = MOUNT_VERSION;
               p_nfs_mount_data->timeo    = MOUNT_TIME;
               p_nfs_mount_data->retrans  = MOUNT_RETRANS;
               p_nfs_mount_data->acregmin = MOUNT_ACREGMIN;
               p_nfs_mount_data->acregmax = MOUNT_ACREGMAX;
               p_nfs_mount_data->acdirmin = MOUNT_ACDIRMIN;
               p_nfs_mount_data->acdirmax = MOUNT_ACDIRMAX;
               p_nfs_mount_data->namlen   = MOUNT_NAMLEN;

               /*
               MOUNT protocol :
               MOUNT protocol is to get initial filehandle for the root of the exported filesystem. 
               PROTOCOL : UDP is used in preference to TCP for the MOUNT call since it requires 
               only a single RPC taht conveys a small amount of data. The overhead in setting up a 
               TCP connection cannot justify such a brief exchange.

               AUTHENTICATION : Since the MOUNT protocol cannot be used to change state on the server, 
               client authentication is not particularly important. Since MOUNT requests generally originate 
               from a system mount process using superuser (UID = 0) credentials, there is no need to 
               identify a particular user. Servers generaaly ignore the credential permitting either 
               AUTH_NONE or AUTH_SYS credentials.*/

               /*get the mount version from mount demon */
               nfs_server_addr.sin_family = (uint16_t)AF_INET;
               nfs_server_addr.sin_addr.s_addr = pXStoreFSNFSMount->serverIpAddress;
               nfs_server_addr.sin_port = PMAPPORT;

               pmapl = (struct pmaplist *)pmap_getmaps(&nfs_server_addr);

               for(;pmapl;pmapl = pmapl->pml_next)
               {
                  if ((pmapl->pml_map.pm_prog != pmap_mountdata.pm_prog)  )
                     continue;

                  if ( pmapl->pml_map.pm_vers > 2U ||pmapl->pml_map.pm_vers <=0)
                     continue;

                  if (  ( pmap_mountdata.pm_prot && ( pmapl->pml_map.pm_prot != pmap_mountdata.pm_prot )) ||
                        (pmap_mountdata.pm_port && ( pmapl->pml_map.pm_port != pmap_mountdata.pm_port )))
                     continue;

                  memcpy(&pmap_mountdata, &pmapl->pml_map, sizeof(pmap_mountdata));
               }

               host = inet_ntoa(nfs_server_addr.sin_addr);

               /* callrpc: get initial filehandle for the root of the exported filesystem using MOUNT protocol. 
               inputs: server name, mount demon number, version, and mount procedure running on server.
               Mount demon has only one procedure. 
               outputs:  filehandle for the root of the exported filesystem */

               clntstat = callrpc ( host, MNTDEMON,  pmap_mountdata.pm_vers, 
                MNTPROCESS, 
                (xdrproc_t) storage_servermntlocation, 
                (char *)&servermntlocation, 
                (xdrproc_t) storage_getmountoutput, 
                (char *) &mount_output);

               if (clntstat != 0) clnt_perrno (clntstat);

               if (mount_output.mount_error != 0U)
               {
                  DBUG_PRINT("xstore_mount_partition",    \
                        ("clnt_call() %s:%s failed, reason given by server: %d",  \
                         host, servermntlocation, mount_output.mount_error));
                  ui8Status = 1U;
                  break;
               }

               nfsvers = ( ( pmap_mountdata.pm_vers < 2U) ? (2U) : ( pmap_mountdata.pm_vers) );
               if (nfsvers == 2U)
               {
                  /* Pass root file handle to client nfs filesystem */
                  memcpy(p_nfs_mount_data->root.data,  \
                        (char *) mount_output.rootfilehandle,   \
                        (size_t)NFS_FHSIZE);

                  p_nfs_mount_data->root.size = (unsigned short)NFS_FHSIZE;
                  memcpy(p_nfs_mount_data->old_root.data,  \
                        (char *) mount_output.rootfilehandle,   \
                        (size_t)NFS_FHSIZE);
               }
               else
               {
                  DBUG_PRINT("xstore_mount_partition", \
                     ("Currently storage helper has support for only nfs version 2. nfsvers = %d ", nfsvers));
                  break;
               }

               /* nfs server and client communicate through socket.
                  So create client socket and connect it to nfs server demon */

               nfsclientsock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
               if (nfsclientsock < 0)
               {
                  DBUG_PRINT("xstore_mount_partition", ("socket() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }

               nfs_server_addr.sin_family = (uint16_t)AF_INET;
               nfs_server_addr.sin_addr.s_addr = pXStoreFSNFSMount->serverIpAddress;
               nfs_server_addr.sin_port = 111U /*PMAPPORT*/;
               nfsport = pmap_getport(&nfs_server_addr, 100003U/*NFS_PROGRAM*/, 2U, (uint32_t)IPPROTO_UDP);
               if (nfsport != 0U)
               {
                  nfs_server_addr.sin_port = htons((uint16_t)nfsport);
               }

               if (bindresvport(nfsclientsock, 0) < 0)
               {
                  DBUG_PRINT("xstore_mount_partition", ("bindresvport() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }

               memcpy(&p_nfs_mount_data->addr, &nfs_server_addr, sizeof(struct sockaddr_in));
               addr = (void*)&p_nfs_mount_data->addr;
               ret = connect(nfsclientsock, (struct sockaddr *)addr , sizeof(struct sockaddr_in));
               if (ret < 0)
               {
                  DBUG_PRINT("xstore_mount_partition", ("connect() failed, errno = %d", errno));
                  ui8Status = 1U;
                  break;
               }

               /*pass client socket to client nfs filesystem */
               p_nfs_mount_data->fd = nfsclientsock;
               data = (void *)p_nfs_mount_data;
#endif
               break;
            }
            /*
            For EXT2/3 filesystem mount use case is like this.
            1)If mountdata is NULL or flags (in mountdata) is  XSTORE_MOUNT_EXT_NONE(i.e no jounalling), mount EXT2 filesystem
            2)If flags (in mountdata) is  WRITEBACK and partition contains EXT3 filesystem, mount EXT3 filesystem in WRITEBACK journalling mode.
            3)If flags (in mountdata) is  ORDERED and partition contains EXT3 filesystem, mount EXT3 filesystem in ORDERED journalling mode.
            4)If flags (in mountdata) is  JOURNALED and partition contains EXT3 filesystem, mount EXT3 filesystem in JOURNALED mode.
            */
            case XSTORE_FS_EXT_GENERIC:
                {
                    if(mountData == NULL)
                    {
                        fstype = "ext2";
                        DBUG_PRINT("xstore_mount_partition", ("mounting EXT2 fs as mountData is NULL."));                       
                    }
                    else
                    {
                        pXStoreFSEXTMount = (XStoreFSEXTMount *)mountData;
                        DBUG_PRINT("xstore_mount_partition", ("EXT Mount flags = (0x%x)",pXStoreFSEXTMount->flags));
                        if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_NONE)
                        {
                            fstype = "ext2";
                            DBUG_PRINT("xstore_mount_partition", ("mounting EXT2 fs as flag is 0."));
                        }
                        else if((partitionInfo->features &  XSTORE_PARTITION_FEATURE_EXT3) == XSTORE_PARTITION_FEATURE_EXT3)
                        {
                            if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_WRITEBACK)
                            {
                                fstype = "ext3";
                                data = (void *)"data=writeback";
                                DBUG_PRINT("xstore_mount_partition", ("mounting in writeback journalling mode."));
                            }
                            else if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_ORDERED)
                            {
                                fstype = "ext3";
                                data = (void *) "data=ordered";
                                DBUG_PRINT("xstore_mount_partition", ("mounting in ordered journalling mode."));
                            }
                            else if(pXStoreFSEXTMount->flags  == XSTORE_MOUNT_EXT_JOURNALED)
                            {
                                fstype = "ext3";
                                data = (void *) "data=journal";
                                DBUG_PRINT("xstore_mount_partition", ("mounting in  journalling mode."));
                            }
                            else
                            {
                                DBUG_PRINT("xstore_mount_partition", ("invalid paramater XStoreFSEXTMount->flags = (0x%x)",pXStoreFSEXTMount->flags));
                                errno = EINVAL;
                                ui8Status = 1U;
                                DEBUG_ASSERT();
                                
                            }
                        }
                        else
                        {
                           DBUG_PRINT("xstore_mount_partition",("XSTORE_PARTITION_FEATURE_EXT3 flag  \
                                                                  is not set in partitionInfo->features. \n \
                                                                  call xstore_get_num_partitions and xstore_get_partition_info \
                                                                  after xstore_format_parttion."));
                        
                           
                            DBUG_PRINT("xstore_mount_partition", ("invalid paramater. flags = 0x%x features = 0x%x",pXStoreFSEXTMount->flags,partitionInfo->features));
                            errno = EINVAL;
                            ui8Status = 1U;
                            DEBUG_ASSERT();
                        }
                    }
                }
                break;
         case XSTORE_FS_XTV:
            {
               fstype = "xtvfs";
               break;
            }
         case XSTORE_FS_MHSBFS:
            {
               fstype = "MHSBFS";
               break;
            }
         case XSTORE_FS_MHFFS:
            {
               fstype = "MHFFS";
               break;
            }
#if defined (_STORAGE_LINUX_FLASH)                         
         case XSTORE_FS_JFFS2:
            {
               fstype = "jffs2";
               break;
            }
         case XSTORE_FS_YAFFS:
            {
               fstype = "yaffs";
               break;
            }		 
         case XSTORE_FS_UBIFS:   
            {
               int isUBIFSCorrupted;
               ValidateUBIFSPartitionStatus(partitionInfo->device.name,&isUBIFSCorrupted);
               if (isUBIFSCorrupted)
               {
	               errno = ENODATA;
	               ui8Status = 1U;
	               break;
		       }
               fstype = "ubifs";
               break;
            }		 
#endif           
         case XSTORE_FS_MHNVRAMFS:
            {
               fstype = "MHNVRAMFS";
               data = &nvramfs_sboffset;
               break;
            }
         case XSTORE_FS_MHPLUGFS:
            {
               fstype = "MHPLUGFS";
               break;
            }
         default:
            {
               DBUG_PRINT("xstore_mount_partition", ("invalid paramater"));
               errno = EINVAL;
               ui8Status = 1U;
               break;
            }
      }

      if ( ui8Status )
      {
         break;
      }

      /*
        Mountpoint(i.e user,group and permissions of mountpoint) on exit from the storage helper should be same as
        mountpoint(i.e user,group and permissions of mountpoint) on entry to storage helper.
        For this, cache the directory info before mount operation and 
        modify the mount point permissions back to the original cached info after mounting
      */
      memset(&statbuf,0,sizeof(struct stat));
      ret = stat(mountPoint, &statbuf);
       if (ret < 0)
       {
          DBUG_PRINT("xstore_mount_partition", ("stat(%s) failed, errno = %d",mountPoint, errno));
          ui8Status = 1U;
          break;
       }	  
      DBUG_PRINT("xstore_mount_partition", ("uid:%d gid:%d mode:%o\n",statbuf.st_uid,statbuf.st_gid,statbuf.st_mode));
	  
      /*Call the mount System call.*/
      if (partitionInfo->type == XSTORE_FS_NFS)
      {
         ret = mount(NULL, mountPoint, fstype, (unsigned long)mountFlags, data);
      }
      else
      {
         ret = mount(partitionInfo->device.name, mountPoint, fstype, (unsigned long)mountFlags, data);
      }
      if (ret != 0)
      {
         DBUG_PRINT("xstore_mount_partition", ("mount() failed, ret = %d, errno = %d", ret, errno));
         ui8Status = 1U;
         break;
      }
      else
      {
#ifdef __linux__
         if(getuid() != 0)
         {
            if(-1 == chown(mountPoint, statbuf.st_uid, statbuf.st_gid))
            {   
               DBUG_PRINT("xstore_mount_partition", ("chown(%s) for uid:%d gid:%d failed. errno = %d\n",mountPoint,statbuf.st_uid,statbuf.st_gid,errno));
            }
			
            if(-1 == chmod(mountPoint, statbuf.st_mode))
            {
               DBUG_PRINT("xstore_mount_partition",("chmod(%s) to mode:%o failed. errno =%d\n",mountPoint,statbuf.st_mode,errno));
            }				
         }
#endif
      }

      if (p_nfs_mount_data != NULL) {STORAGE_FREE(p_nfs_mount_data);}
   }while (0);

   if ( ui8Status)
   {
      if (p_nfs_mount_data != NULL) {STORAGE_FREE(p_nfs_mount_data);}
      DBUG_RETURN(-1);
   }
   else
   {
      DBUG_RETURN(0);
   }
}

/**
 ******************************************************************
 *
 * @brief Unmount the specified partition from the file system
 *
 * @param mountPoint - mount point for unmounting
 * @param unmountFlags - flags for unmounting
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_unmount_partition(
      const XStoreMountPoint mountPoint,
      const uint32_t unmountFlags)
{
   int32_t ret;

   DBUG_ENTER("xstore_unmount_partition");
   DBUG_PRINT("xstore_unmount_partition", ("  mountPoint   = %s", mountPoint));
   DBUG_PRINT("xstore_unmount_partition", ("  unmountFlags = %d", unmountFlags));

   if (unmountFlags == 0)
   {
      ret = umount(mountPoint);
      if (ret != 0)
      {
         DBUG_PRINT("xstore_unmount_partition", ("umount failed, ret = %d, errno = %d", ret, errno));
         DBUG_RETURN(-1);
      }
   }
   else if (unmountFlags & XSTORE_UNMOUNT_FORCE)
   {
      ret = umount2(mountPoint,MNT_FORCE|0x02);
      if (ret != 0)
      {
         DBUG_PRINT("xstore_unmount_partition", ("umount2 failed, ret = %d, errno = %d", ret, errno));
         DBUG_RETURN(-1);
      }    
   }

   DBUG_RETURN(0);
}


#ifdef _STORAGE_NVRAMFS_V2 

extern unsigned int nvramfs_pagesize;
extern unsigned int nvramfs_pagestart;

#define SUCCESS 0
#define FAILURE -1

int get_NVRAMDeviceSize(char *device);
int format_NVRAMDevice(char *device, unsigned char *buf,unsigned int l_NvramSize);
unsigned int get_numpages(unsigned int    l_NvramSize);
unsigned int get_secondary_sb_offset(unsigned int  l_NvramSize);

/**
 **********************************************************************
 * @brief return nvram device size by opening device and lseeking to end
 *
 * @param[in] device - nvram device name
 *   
 * @return SUCCESS/FAILURE, or nvram size
 **********************************************************************
 */
int get_NVRAMDeviceSize(char *device) /*get device size by opening device and lseeking to end*/
{
   int   l_fd,l_status;
   unsigned int l_NvramSize;
   off_t    l_pos;

   DBUG_PRINT("get_NVRAMDeviceSize",(" open NVRAM device = %s for finding size of NVRAM \n", device));

   l_fd = open(device,O_RDWR);
   if(l_fd < 0)
   {
      DBUG_PRINT("get_NVRAMDeviceSize", \
          ("ERROR: opening NVRAM device %s failed  ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
      return FAILURE;
   }

   DBUG_PRINT("get_NVRAMDeviceSize",("NVRAM device %s opened successfully \n",device));

   DBUG_PRINT("get_NVRAMDeviceSize",("lseek to end to find nvram size\n"));      

   /*lseek to end of device*/
   l_pos = lseek(l_fd,(loff_t)0,SEEK_END);
   if(-1 == l_pos)
   {
      close(l_fd);
      DBUG_PRINT("get_NVRAMDeviceSize", \
        (" ERROR: lseek failed to find the size of nvram0 ERRMSG : '%s', errno=%d \n", strerror(errno), errno ));
      return FAILURE;   
   }

   /*size of the device is lseeked position*/
   l_NvramSize = (unsigned int)l_pos;

   DBUG_PRINT("get_NVRAMDeviceSize",("lseek sucess: Nvram size = %d\n", l_NvramSize)); 

   /* close the device */
   l_status = close(l_fd);
   if(l_status < 0)
   {
      DBUG_PRINT("get_NVRAMDeviceSize",(" nvram device close failed ERRMSG: %s\n",strerror(errno)));
      return FAILURE;   
   }

   DBUG_PRINT("get_NVRAMDeviceSize",("nvram device is closed successfully\n"));
   return l_NvramSize;
}

/**
 **********************************************************************
 * This API will format NVRAM device by taking data from cache.
 * Write the data from cache to the device. Cache contain superblock data
 * and 0xff as remaining data.
 *
 * @brief This API will format NVRAM device by taking data from cache.
 *
 * @param[in] device - nvram device name
 * @param[in] buf - cache containing data to be written to device
 * @param[in] l_NvramSize - size of nvram device
 *
 * @return  SUCCESS/FAILURE
 **********************************************************************
 */
int format_NVRAMDevice(char *device, unsigned char *buf,unsigned int l_NvramSize)
{
   int   l_fd,l_status=0;
   unsigned int bytesWritten,totalbytesWritten=0;
   off_t    l_pos=0;
   unsigned char * l_cache=buf;


   DBUG_PRINT("format_NVRAMDevice",(" open NVRAM device = %s for formatting \n", device));
   l_fd = open(device,O_RDWR);
   if(l_fd < 0)
   {
      DBUG_PRINT("format_NVRAMDevice", \
          ("ERROR: opening NVRAM device %s failed  ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
      return FAILURE;
   }

   DBUG_PRINT("format_NVRAMDevice",("NVRAM device %s opened successfully \n",device));

   /*lseek to begining of nvram device to write the data*/
   DBUG_PRINT("format_NVRAMDevice",("lseek to begining of nvram device for formatting \n"));    
   l_pos = lseek(l_fd,(loff_t)0,SEEK_SET);
   if(-1 == l_pos)
   {
      close(l_fd);
      DBUG_PRINT("format_NVRAMDevice", \
         ("ERROR: lseek to NVRAM device %s failed  ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
      return FAILURE;
   }

   DBUG_PRINT("format_NVRAMDevice",("lseek sucess \n"));

   /* write in loop until all data is written to nvram device*/   
   DBUG_PRINT("format_NVRAMDevice",("write in loop until all data is written to nvram device\n"));
   do
   {
      bytesWritten = write(l_fd, l_cache, l_NvramSize - totalbytesWritten);
      if( bytesWritten == -1) 
      {
         DBUG_PRINT("format_NVRAMDevice", \
            ("ERROR: nvram SB device %s write failed ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
         close(l_fd);
         return FAILURE;
      }
      totalbytesWritten += bytesWritten;
      l_cache = &(buf[totalbytesWritten]);

   }while (totalbytesWritten < l_NvramSize);

   DBUG_PRINT("format_NVRAMDevice",("write in loop  to nvram device is DONE\n"));
   l_status = close(l_fd);
   if(l_status < 0)
   {
      DBUG_PRINT("format_NVRAMDevice", \
         ("ERROR: closing NVRAM device %s failed  ERRMSG : '%s', errno=%d \n", device,strerror(errno), errno ));
      return FAILURE;   
   }

   DBUG_PRINT("format_NVRAMDevice",("written Super Block to nvram device \n"));
   return SUCCESS;
}

/**
 **********************************************************************
 * @brief  Returns the number of pages in the nvram device
 *
 * @param[in] l_NvramSize - nvram size
 * 
 * @return -1/number of pages
 **********************************************************************
 */
unsigned int get_numpages(unsigned int    l_NvramSize){
   static unsigned int num_pages = -1;
   if(num_pages == -1)num_pages = ( l_NvramSize - nvramfs_pagestart)/nvramfs_pagesize;
   return num_pages;
}

/**
 **********************************************************************
 * @brief Returns the nvram Secondary superblock offset.
 * Secondary superblock offset is calculted from nvram device size.
 *
 * @param[in] l_NvramSize - nvram size
 * 
 * @return Secondary Superblock offset
 **********************************************************************
 */
unsigned int get_secondary_sb_offset(unsigned int  l_NvramSize){
   unsigned int uiRequiredPagesForSB;
   unsigned int uiSecondarySBOffset;

   uiRequiredPagesForSB = (nvramfs_sbsize/nvramfs_pagesize)+1;
   uiSecondarySBOffset = ((get_numpages(l_NvramSize) - uiRequiredPagesForSB) * nvramfs_pagesize) + nvramfs_pagestart;

   return uiSecondarySBOffset;
}
#endif

#if defined (_STORAGE_LINUX_FLASH)
/**
 ******************************************************************
 * @brief Get MTD char device name from MTD
 * block device name. For example, /dev/mtd8 will be retreived
 * from /dev/mtblock8
 *
 *
 * @input[in] name - (MTD Block Device name)
 * @input[out] pMtd_name - (MTD char Device name)
 *
 * @return 0/-1 on success/fail
 *******************************************************************
 */
int storage_get_mtd_name(char *name,char *pMtd_name)
{
   int mtd_num = -1;

   DBUG_ENTER("get_mtd_name"); 
   DBUG_PRINT("get_mtd_name", ("Input MTD Block Device name for formatting is %s.",name));

   memset(pMtd_name,0,MTD_DEVICE_NAME_SIZE);
   if(0 == strncmp(name, DEV_MTD, strlen(DEV_MTD)))
   {
      /*Get MTD number from MTD block device name
      For example, 8 from /dev/mtdblock8*/
      mtd_num = atoi(name + strlen(DEV_MTD_BLOCK));
      if ((mtd_num >=0) && (mtd_num < 10))
      {
         DBUG_PRINT("get_mtd_name", ("MTD number = %d.",mtd_num));   
         /*Append MTD number to MTD char device name
         For example,add 8 to /dev/mtd to get /dev/mtd8*/
         sprintf(pMtd_name, "%s%d", DEV_MTD,mtd_num);
         DBUG_PRINT("get_mtd_name", ("MTD name derived for formatting is %s.",pMtd_name));
         DBUG_RETURN(0);
      }
   }

   DBUG_PRINT("get_mtd_name", ("First %d characters of MTD device name should be %s",strlen(DEV_MTD),DEV_MTD));
   DBUG_PRINT("get_mtd_name", ("Invalid Input MTD Block device name = %s",name));
   DBUG_RETURN(-1);
}
#endif

#ifdef _STORAGE_CLONE_EXEC
/**
 ******************************************************************
 * @brief Execute the utility in child process clone function.
 * This is the clone function which runs in child process.
 * This function retreives the path of the executable file
 * and executes it with execve system call.
 *
 *
 * @input[in] args - array containg execuable name and 
 *                  parameters to the executable
 *
 * @return 0/-1 on success/fail
 *******************************************************************
 */
int storage_clone_exec(void *args)
{
   int ret;
   char **cmd = (char **)args;
   char *path = NULL, *execName = NULL;

   DBUG_ENTER("storage_clone_exec");
   
   
   execName = cmd[0];
   if(execName == NULL)
   {
      DBUG_PRINT("storage_clone_exec", ("Executable name is NULL"));
      _exit(-1);
   }
   
   /*Get the path of the executable.*/
   DBUG_PRINT("storage_clone_exec", ("Get the path for the executable(%s)", execName));
   path = (char *)storage_tool_research(execName, NULL /*fileExt*/, strlen(execName));
   if (path == NULL)
   {
      DBUG_PRINT("storage_clone_exec", ("%s not found", execName));
      _exit(-1);
   }
   DBUG_PRINT("storage_clone_exec", ("Successfully found path (%s) for executable (%s)",path, execName));

   /*Run the executable through execve as seperate process. */
   DBUG_PRINT("storage_clone_exec", ("Running the Executable(%s) through execve", execName));
   ret = execve(path,cmd,NULL);
   if(ret == -1)
   {
      DBUG_PRINT("storage_clone_exec", ("execve failed. errno = %d", errno));
   }
   else
   {
      DBUG_PRINT("storage_clone_exec", ("execve success."));
   }

   /*Return from child process.*/
   _exit(ret);
}
#endif

/**
 ******************************************************************
 * @brief Decode and Print the exit status of child process.
 *
 * @param[in] status - exist status of child process.
 *
 * @return 0 if child status indicates command execution in child was success
 * otherwise -1
 *******************************************************************
 */
int storage_process_child_exit_status(int32_t status,char * execName)
{
   DBUG_ENTER("storage_process_child_exit_status");
   
   /*WIFEXITED - If the child process for which status was returned by the wait or waitpid function exited normally,
   the WIFEXITED macro evaluates to TRUE and the WEXITSTATUS macro is used to query the exit code of the child process.
   Otherwise, the WIFEXITED macro evaluates to FALSE*/
   
   if (WIFEXITED(status))                 /*child process exited normally*/
   {
      DBUG_PRINT("storage_process_child_exit_status", ("child exited normally, status = %d", WEXITSTATUS(status)));
      
      /*WEXITSTATUS - This macro queries the child termination status provided by the wait and waitpid functions.
      If the WIFEXITED macro indicates that the child process exited normally, 
      the WEXITSTATUS macro returns the exit code specified by the child process.
      */

      if (WEXITSTATUS(status) != 0)       
      {
         if(0 == strncmp(execName,STORAGE_FSCHECK_UTIL_EXT,strlen(STORAGE_FSCHECK_UTIL_EXT))) /*man e2fsck, to know the exit codes of e2fsck utility*/
         {
            if((WEXITSTATUS(status) >= 1) && (WEXITSTATUS(status) <= 3))
            {
               DBUG_PRINT("storage_process_child_exit_status", \
                  ("e2fsck is success, e2fsck exit code = %d", WEXITSTATUS(status)));
               DBUG_RETURN(0);
            }
         }
      
         DBUG_PRINT("storage_process_child_exit_status", \
               ("Child process execution status or utility exit code = %d", WEXITSTATUS(status)));
         DBUG_RETURN(-1); 
      }
      DBUG_RETURN(0); /*utility execution in the child process is success(i.e status == 0).*/  
   }
   else if (WIFSIGNALED(status))          /*child process killed*/
   {
      DBUG_PRINT("storage_process_child_exit_status", ("child killed (signal %d)", WTERMSIG(status)));
   }
   else if (WIFSTOPPED(status))           /*child process stopped*/
   {
      DBUG_PRINT("storage_process_child_exit_status", ("child stopped (signal %d)", WSTOPSIG(status)));
   }
   else
   {
      DBUG_PRINT("storage_process_child_exit_status", ("Unexpected status (0x%x)", status));
   }
   DBUG_RETURN(-1);
}
/**
 ******************************************************************
 *
 * @brief Format the partition with xtvfs format utility.
 * This function is called when fomratting with "p4k" i.e
 * 4k sector size aligned formatting is required.
 *
 * @param[in] execName - xtvfs format utility name
 * @param[in] cmd - arguments to be passed to the format utility
 *
 * @return 0 on successfully formatting the device, otherwise -1 
 *
 *******************************************************************
 */
int storage_find_and_execute_utility(char * execName,char * cmd[CMD_ARGS_NB])
{
   char * path;
   pid_t pid,Retpid;
   int32_t fd,ret,status;

   DBUG_ENTER("storage_find_and_execute_utility");
   /*fork the parent process and run the utility in child process*/

   /*Search for the path of the utility.  No file extension for linux */
   path = (char *)storage_tool_research(execName, NULL /*fileExt*/, strlen(execName));
   if (path == NULL)
   {
      DBUG_PRINT("storage_find_and_execute_utility", ("%s not found", execName));
      DBUG_RETURN(-1);
   }

   /*fork the parent process and run the utility in child process*/
   pid = fork();

   switch(pid)
   {
      case -1:
         /* fork() failed */
         DBUG_PRINT("storage_find_and_execute_utility", ("fork() failed, errno = %d", errno));
         STORAGE_FREE(path);
         DBUG_RETURN(-1);
      case 0:
         /* Child executes the utility */

         /*When forked, all the opened file descriptors will be inherited by child, it means
           child process will have their own copy of file descriptors opened by the parent process.
           CDI devices are accessed as files. Middleware parent process might have opened these devices.
           When forked, child will have their own copy of these file descriptors.
           CDI devices maintain the count of how many file descriptors are opened on the device.
           So child has to close the file descriptors which it obtained because of forking. Otherwise,
           CDI device closing fails as it finds open file descriptos on the device.*/

         for (fd = 3; fd < getdtablesize(); fd++) 
            close(fd);

         DBUG_PRINT("storage_find_and_execute_utility", ("child process executes %s", cmd[0]));
         /*
            Here, two things to note:
            Command can return success/fail
            execv can return success/fail

            if execv is success, that means, command is executed. Command can return success/fail. 
            Control is passed to command from execv. So after command execution,
            command will directly send success/fail status to parent.
            That means, there is no meaning for "ret", which is there to hold the return value of execv.
            And next command (i.e exit(ret))is also not executed, as already control (with status) passed from
            command to parent process.

            if execv is failed,that means,command "invocation" failed.
            Now "ret" variable has valid return value. And exit(ret) is meaningful, which tells parent
            that execv failed.Parent will know that child exited unsuccessfully(status != 0).
            If exit(ret) is not present and if execv is failed, then parent gets a status equal to 0.
            So exit(ret) is must if execv is failed.
          */       
         ret = execv(path, cmd);
         if(ret == -1)
         {
            DBUG_PRINT("storage_find_and_execute_utility", ("execv failed, errno = %d", errno));
         }
         exit(ret);

      default:
         /* This is the parent */
         /* Parent waits till child exits or terminated. Status of child execution
            is obtained and processed */         

         Retpid = wait(&status);
         
         STORAGE_FREE(path);
         ret = storage_process_child_exit_status(status,execName);
         if(ret == 0)
         {
            DBUG_RETURN(0);
         }
         else
         {
            DBUG_RETURN(-1);
         }
   }

}

/**
 ******************************************************************
 *
 * @brief Format a partition ready to use.
 * Runs the file system specific formatting utility with 
 * corresponding arguments. This function prepares arguments for the utility.
 * Runs the utility using execve() in child process by forking parent process.
 * This function also searches for the utility path which has to be passed
 * to execve() system call.
 *
 *
 * @param[in] partition - device name, file system type
 * @param[in] fsData - file system specific data
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_format_partition(
      const XStorePartitionInfo   * const partition,
      const void * const fsData)
{
   int32_t  ret, iter;
#ifndef _STORAGE_NVRAMFS_V2 
    int32_t  fd;
#endif
   char cmdBlockSize[5];
   char  * execName = NULL;
   char * cmd[CMD_ARGS_NB];
   #if defined (_STORAGE_LINUX_FLASH)   
   char mtd_name[MTD_DEVICE_NAME_SIZE]=""; 
   #endif
   #ifdef _STORAGE_CLONE_EXEC
   int32_t  status;
   pid_t pid,Retpid;
   char *path;
   char child_stack[CHILD_STACK_SIZE] = "";
   #endif
   uint32_t xtvfs_sector_size;

   DBUG_ENTER("xstore_format_partition");
   DBUG_PRINT("xstore_format_partition", ("  device name = %s", partition->device.name));
   DBUG_PRINT("xstore_format_partition", ("  type        = 0x%x", partition->type));

   for (iter = 0 ; iter < CMD_ARGS_NB ; iter++)
   {
      cmd[iter] = (char *)0;
   }
   
   /*Each file system use their own format utility. So arguments to their
     utility also depend on the file system.*/
     
   /*prepare the command to be passed to execve() system call.
    Command conatin utility name and its arguments */
    
   switch(partition->type)
   {
#if defined (_STORAGE_LINUX_FLASH)                  
      case XSTORE_FS_JFFS2:
	  	cmd[2] = "-j"; /*for jffs file system formatting*/
		/*break statement is purposefully skipped here.cmd[0-1] is needed for both yaffs and jffs2.*/
      case XSTORE_FS_YAFFS:	  	
         {
            ret = storage_get_mtd_name(partition->device.name,mtd_name);
            if(ret == -1)
            {
               DBUG_PRINT("xstore_format_partition", ("storage_get_mtd_name is failed"));
               DBUG_RETURN(-1);                 
            }                   
            /* set the execv() paramaters */
            execName = STORAGE_FORMAT_UTIL_FLASH;
            cmd[0]   = STORAGE_FORMAT_UTIL_FLASH;
            cmd[1]   = mtd_name;         
            break;
         }
      case XSTORE_FS_UBIFS:
	  {
            /* set the execv() paramaters */
            execName = STORAGE_FORMAT_UTIL_UBIFS;
            cmd[0]   = STORAGE_FORMAT_UTIL_UBIFS;
            cmd[1]   = partition->device.name;         
            cmd[2] = "-t"; /* to wipe the UBI Volume*/
            break;
      	}
#endif        
      case XSTORE_FS_MHFFS:
      case XSTORE_FS_MHPLUGFS:
         DBUG_RETURN(0);
      case XSTORE_FS_MHNVRAMFS:
         {

#ifdef _STORAGE_NVRAMFS_V2 
            /*Implementation according to CR1070. This is implemented for all Darwin
              platforms.This implementation includes writing two superblocks to nvram
              device. Remaining bytes of the devices is filled with 0xff.
              The data is first written to cache and then to device.*/
            {
               unsigned int   l_NvramSize;
               unsigned char *l_cache = NULL;
               unsigned char *sb_cache = NULL;
               unsigned int sb_offset2 = 0; /* fixed in nvramfs */

               l_NvramSize = get_NVRAMDeviceSize(partition->device.name);
               if (l_NvramSize == FAILURE)
               {
                  DBUG_PRINT("xstore_format_partition", ("get_NVRAMDeviceSize is failed"));
                  DBUG_RETURN(-1);                 
               }

               /* Write NVRAM/Superblock information to cache before writing to device or output file. 
                  Later this cache data is written to Nvram */
               l_cache = (void *)malloc(l_NvramSize);
               if ( l_cache == NULL )
               {
                  DBUG_PRINT("xstore_format_partition", \
                     ("ERROR: malloc failed for NCRAM cache of size = %lu: no memory",l_NvramSize));
                  errno = ENOMEM;
                  DBUG_RETURN(-1);
               }

               /* reset cache with 1s */
               memset( l_cache,0xff, l_NvramSize);

               if((nvramfs_sb != NULL) &&  
                     (nvramfs_sbsize > 0U) && (nvramfs_sbsize < l_NvramSize) &&
                     (nvramfs_sboffset >= 0) && (nvramfs_sboffset < (l_NvramSize -nvramfs_sbsize)))
               {
                  /*copy SB data into cache */
                  sb_cache = &(l_cache[nvramfs_sboffset]);
                  memcpy(sb_cache,nvramfs_sb,nvramfs_sbsize);

                  sb_offset2 = get_secondary_sb_offset(l_NvramSize);

                  /*copy secondary SB data into cache */
                  if( sb_offset2 < (l_NvramSize - nvramfs_sbsize))
                  {
                     sb_cache = &(l_cache[sb_offset2]);
                     memcpy(sb_cache,nvramfs_sb,nvramfs_sbsize);
                  }

                  /*copy cache data to device */         
                  if(FAILURE == format_NVRAMDevice(partition->device.name ,  l_cache,l_NvramSize))
                  {
                     DBUG_PRINT("xstore_format_partition", ("ERROR: formatting NVRAM Device failed \n"));
                     free(l_cache);
                     DBUG_RETURN(-1);                 
                  }
               }
               free(l_cache);

            }
#else

            /*write nvram superblock data from array to nvram device 
               at specified offset.*/
            if ((nvramfs_sb != NULL) &&
                  (nvramfs_sbsize > 0U) && (nvramfs_sbsize < 1024U) &&
                  (nvramfs_sboffset >= 0) && (nvramfs_sboffset < 32708))
            {
               fd = open(partition->device.name, O_RDWR);
               if (fd < 0)
               {
                  DBUG_PRINT("xstore_format_partition", ("open %s failed, errno = %d", partition->device.name, errno));
                  DBUG_RETURN(-1);
               }
               else
               {
                  ret = lseek(fd, nvramfs_sboffset, SEEK_SET);
                  if (ret != nvramfs_sboffset)
                  {
                     DBUG_PRINT("xstore_format_partition", ("lseek failed, errno = %d", errno));
                     close(fd);
                     DBUG_RETURN(-1);
                  }
                  else
                  {
                     ret = write(fd, nvramfs_sb, nvramfs_sbsize);
                     if ( (ret < 0 ) || ((size_t)ret != nvramfs_sbsize) )
                     {
                        DBUG_PRINT("xstore_format_partition", ("write failed, errno = %d", errno));
                        close(fd);
                        DBUG_RETURN(-1);
                     }
                     close(fd);
                  }
               }
            }

#endif
            DBUG_RETURN(0);
         }
      
        /*
        For EXT2/3 filsysytems format use case is like this.
        For EXT2/3, client passes flags as arguments to decide to format with EXT2, EXT3
          or upgrade from EXT2 to EXT3.
        1)If client specifies to upgrade EXT2 to EXT3 filesystem
          through flags(fmtFlags & fsFlags),call tune2fs(add journalling support to ext2)
          instead of formatting the disk.
        2)If client specifies to format with  EXT2 fs along with FMT_DESTRUCTIVE flag,
          call mke2fs (i.e format with EXT2).
        3)If client specifies to format with  EXT3 fs along with FMT_DESTRUCTIVE flag,
          call mkfs.ext3 (i.e format with EXT3).
        */
        case XSTORE_FS_EXT_GENERIC:
            {
                XStoreFSEXTFormat * pXStoreFSEXTFormat;
                /* set the execv() paramaters */
                if (fsData != NULL)
                {
                    pXStoreFSEXTFormat = (XStoreFSEXTFormat *)fsData;

                    DBUG_PRINT("xstore_format_partition", (" blockSize = %d fmtFlags = (0x%x) fsFlags = (0x%x)", \
                               pXStoreFSEXTFormat->blockSize,pXStoreFSEXTFormat->fmtFlags,pXStoreFSEXTFormat->fsFlags));               
                    if((pXStoreFSEXTFormat->fmtFlags == XSTORE_FORMAT_EXT_FMT_UPGRADE)
                    &&(pXStoreFSEXTFormat->fsFlags  == XSTORE_FORMAT_EXT_FS_EXT3))
                    {
                        /* Request to upgrade an EXT2 partition as EXT3 without losing the existing contents */
                        execName = STORAGE_FORMAT_UTIL_EXT_UPGRADE;
                        cmd[0]   = STORAGE_FORMAT_UTIL_EXT_UPGRADE;
                        cmd[2] = "-j";
                        DBUG_PRINT("xstore_format_partition", ("upgrade an EXT2 partition as EXT3 without losing \n \
                                    the existing contents using tune2fs utility."));
                    }
                    else if(pXStoreFSEXTFormat->fmtFlags  == XSTORE_FORMAT_EXT_FMT_DESTRUCTIVE)         
                    {
                        if(pXStoreFSEXTFormat->fsFlags  == XSTORE_FORMAT_EXT_FS_EXT2)
                        {
                            /* Request to format a disk with EXT2 filesystem */
                            execName = STORAGE_FORMAT_UTIL_EXT2;
                            cmd[0]   = STORAGE_FORMAT_UTIL_EXT2;
                            DBUG_PRINT("xstore_format_partition", ("EXT2 formatting with mke2fs utility."));
                        }
                        else if(pXStoreFSEXTFormat->fsFlags  == XSTORE_FORMAT_EXT_FS_EXT3)
                        {
                            /* Request to format a disk with EXT3 filesystem */
                            execName = STORAGE_FORMAT_UTIL_EXT3;
                            cmd[0]   = STORAGE_FORMAT_UTIL_EXT3;
                            DBUG_PRINT("xstore_format_partition", ("EXT3 formatting with mkfs.ext3 utility."));
                        }
                        else
                        {
                            DBUG_PRINT("xstore_format_partition", ("Invalid fsFlags (0x%x)",pXStoreFSEXTFormat->fsFlags));
                            errno = EINVAL;
                            DEBUG_ASSERT();
                            DBUG_RETURN(-1);
                        }

                        if ((pXStoreFSEXTFormat->blockSize == 1024U) || 
                            (pXStoreFSEXTFormat->blockSize == 2048U) || 
                            (pXStoreFSEXTFormat->blockSize == 4096U))
                        {
                            cmd[2] = "-b";
                            sprintf(cmdBlockSize, "%d", pXStoreFSEXTFormat->blockSize);
                            cmd[3] = cmdBlockSize;
                            DBUG_PRINT("xstore_format_partition", ("blockSize = %d ",pXStoreFSEXTFormat->blockSize));
                        }
                        else
                        {
                            DBUG_PRINT("xstore_format_partition", ("blockSize (= %d) value unknown for EXT2/3 filesystem.", \
                                       pXStoreFSEXTFormat->blockSize));
                            errno = EINVAL;
                            DEBUG_ASSERT();
                            DBUG_RETURN(-1);
                        }
                    }
                    else
                    {
                        DBUG_PRINT("xstore_format_partition", ("Invalid combination. fmtFlags = (0x%x) fsFlags = (0x%x)", \
                                   pXStoreFSEXTFormat->fmtFlags,pXStoreFSEXTFormat->fsFlags));
                        errno = EINVAL;
                        DEBUG_ASSERT();
                        DBUG_RETURN(-1);
                    }
                }
                cmd[1]   = partition->device.name;
            }
            break;      
        case XSTORE_FS_XTV:
        {
            /* set the execv() paramaters */
            execName = STORAGE_FORMAT_UTIL_XTV;
            cmd[0]   = STORAGE_FORMAT_UTIL_XTV;
            cmd[1]   = partition->device.name;
            /*
               Backward Compatibility(From FOS-ICD-022):
               Two steps are taken to ensure backward compatibility.
               1)The fsData parameter may be NULL (that is (void*)0 ). In this case, the default value of 512 byte 
               sectors is used. By this means, the Storage API library implementation emulates the behaviour of 
               previous versions.
               2)The fsData parameter may point to a uint32_t which has one of two possible values to select 512 
               byte formatting, or 4K byte formatting.The Storage API library implementation should expect either 
               of these cases and behave appropriately.

               Implemenation:
               1) If fsData == NULL, PDM is of previous version. fomat with "p" option.
               2) a) If fsData points to 4k(i.e XSTORE_FS_XTVFS_SECTOR_4K) formatting, we try formatting with p4k option. 
                     If format fails(because, previous version of xtvfs_format utlity),we asserts.
                  b) If fsData points to 512(i.e XSTORE_FS_XTVFS_SECTOR_DEFAULT) byte formatting, we format with "p" option.
             */

            if (fsData == NULL)
            {
               cmd[2]   = "p";           
            }
            else
            {
                xtvfs_sector_size = *(uint32_t *)fsData;
                if(xtvfs_sector_size == XSTORE_FS_XTVFS_SECTOR_DEFAULT)
                {
                    cmd[2] = "p"; 
                }               
                else if(xtvfs_sector_size == XSTORE_FS_XTVFS_SECTOR_4K)
                {
                    cmd[2] = "p4k";
                }
                else
                {
                    DBUG_PRINT("xstore_format_partition", (" Invalid fsData(%d) for XTV formatting.",xtvfs_sector_size));
                    DBUG_RETURN(-1);
                }
                ret = storage_find_and_execute_utility(execName,cmd);
                if(ret == 0) /*Command executed succesfully.*/
                {
                    DBUG_PRINT("xstore_format_partition", (" disk is  formatted with %d  sector size(option = %s).",xtvfs_sector_size,cmd[2]));
                    DBUG_RETURN(0);
                }
                else 
                {
                    DBUG_PRINT("xstore_format_partition", (" disk formatting with %d sector size(option = %s) failed.",xtvfs_sector_size,cmd[2]));
                    if(xtvfs_sector_size == XSTORE_FS_XTVFS_SECTOR_4K)                            
                    {
                        DBUG_PRINT("xstore_format_partition", (" xtvfs_format is not supporting 4k sector size \n" \
                            "(p4k option is not supported.)."));
                    
                        DEBUG_ASSERT();
                    }
                    DBUG_RETURN(-1);
                }               
            }
         }
         break;
      case XSTORE_FS_MHSBFS:
         {
            /* set the execv() paramaters */
            execName = STORAGE_FORMAT_UTIL_MHSBFS;
            cmd[0]   = STORAGE_FORMAT_UTIL_MHSBFS;
            cmd[1]   = partition->device.name;
            cmd[2]   = N_BLOCKS_PER_CLUSTER_BIT;
            cmd[3]   = N_BLOCKS;
         }
         break;
      default:
         DBUG_RETURN(-1);
   }

#ifdef _STORAGE_CLONE_EXEC
   /*This is implemented for telecolumbus project.In this, when forking the middleware process,
     fork() is failing with NOMEM. So instead of fork, clone is used which shares parent process
     address space.A seperate stack is passed to child process for its use. Child process uses
     child stack and parent process adress space till it calls execve(). In this function,
     seperate stack and address space is allocated for the child process and child will 
     no more use parent address space.

     Format utility is run with execve() system call in cloned child process's clone function.
   */
   pid = clone(storage_clone_exec,(((char *)child_stack)+CHILD_STACK_SIZE-4), CLONE_VM | SIGCHLD,&cmd[0]);
   switch(pid)
   {
      case -1:
         /* clone() failed */
         DBUG_PRINT("xstore_format_partition", (" clone() failed, errno = %d", errno));
         STORAGE_FREE(path);
         DBUG_RETURN(-1);
      default:
      /* This is the parent.
         Parent waits till child exits or terminated. Status of child execution
         is obtained and processed.*/
         Retpid = wait(&status);

         STORAGE_FREE(path);
         ret = storage_process_child_exit_status(status,execName);
         if(ret == 0)
         {
            DBUG_PRINT("xstore_format_partition", (" format is success."));
            DBUG_RETURN(0);
         }
         else
         {
            DBUG_PRINT("xstore_format_partition", ("format failed."));
            DBUG_RETURN(-1);
         }
   } 

#else       

   ret = storage_find_and_execute_utility(execName,cmd);
   if(ret == 0) 
   {
      DBUG_PRINT("xstore_format_partition", (" format is success."));
      DBUG_RETURN(0);
   }
   else
   {
      DBUG_PRINT("xstore_format_partition", ("format failed."));
      DBUG_RETURN(-1);
   }

#endif
}
/**
 ******************************************************************
 *
 * @brief Check the filesystem held on a partition for inconsistencies.
 * Runs the file system specific check consistency utility with 
 * corresponding arguments. This function prepares arguments for the utility.
 * Runs the utility using execve() in child process by forking parent process.
 * This function also searches for the utility path which has to be passed
 * to execve() system call.
 *
 *
 * @param[in] partition - file system type and deive name
 * @param[in] checkFlags - file system consistency check flags
 *
 *
 * @return 0/-1 on success/fail
 *
 *******************************************************************
 */
int32_t xstore_check_partition(
      const XStorePartitionInfo    * const partition,
      const uint32_t               checkFlags)
{

   int32_t  ret, iter;
   char  *execName;
   char * cmd[CMD_ARGS_NB];
   char s_altSuperBlockOffset[64] = {0};
   uint64_t altSuperBlockOffset=0U;
	
   DBUG_ENTER("xstore_check_partition");
   DBUG_PRINT("xstore_check_partition", ("  device name = %s", partition->device.name));
   DBUG_PRINT("xstore_check_partition", ("  type        = %d", partition->type));
   DBUG_PRINT("xstore_check_partition", ("  checkFlags  = %d", checkFlags));

   for (iter = 0 ; iter < CMD_ARGS_NB ; iter++)
   {
      cmd[iter] = (char *)0;
   }

   /*Each file system use their own check consistency utility. So arguments to their
     utility also depend on the file system.*/
     
   /*prepare the command to be passed to execve() system call.
    Command conatin utility name and its arguments */
    
   switch(partition->type)
   {
#if defined (_STORAGE_LINUX_FLASH)                  
      case XSTORE_FS_JFFS2:
      case XSTORE_FS_YAFFS:	  	
      case XSTORE_FS_UBIFS:  	  		  	
#endif         
      case XSTORE_FS_XTV:
      case XSTORE_FS_MHFFS:
      case XSTORE_FS_MHNVRAMFS:
      case XSTORE_FS_MHPLUGFS:
         DBUG_RETURN(0);
        case XSTORE_FS_EXT_GENERIC:
        {
                /*
                Normally it is expected that Storage Helper should read the filesystem headers to 
                realise if the partition is EXT2/EXT3 when the partition type is EXT_GENERIC.
                Since the utility to check the file system consistency is the same for EXT2/3 filesystems,
                we are presently not doing it. If required this has to be done as shown below.

                if(storage_get_extfs_type(partition->device.name) == STORAGE_FS_EXT3)
                {
                    execName = "e2fsck";
                    cmd[0]   = "e2fsck";
                }
                else
                {
                    execName = "e2fsck";
                    cmd[0]   = "e2fsck";
                }
                */
                /* It is important to check the flag from the smaller value to the biggest */                
                execName = STORAGE_FSCHECK_UTIL_EXT;
                cmd[0]   = STORAGE_FSCHECK_UTIL_EXT;
                cmd[1]   = partition->device.name;
                iter = 2;
              
                if ((checkFlags & XSTORE_CHECK_VERBOSE) == XSTORE_CHECK_VERBOSE)
                {
                    cmd[iter] = "-v";
                    iter++;
                }
                if ((checkFlags & XSTORE_CHECK_AUTO_REPAIR) == XSTORE_CHECK_AUTO_REPAIR)
                {
                    cmd[iter] = "-p";
                    iter++;
                }
                if ((checkFlags & XSTORE_CHECK_FORCE_CHECK) == XSTORE_CHECK_FORCE_CHECK)
                {
                    cmd[iter] = "-f";
                    iter++;
                }
	
                if ((checkFlags & XSTORE_CHECK_REPAIR_USE_ALT_SUPERBLOCK) == XSTORE_CHECK_REPAIR_USE_ALT_SUPERBLOCK)
                {
                    cmd[iter] = "-b";
                    iter++;
                    altSuperBlockOffset = storage_extfs_get_alt_sb_block_num(partition->device.name);
			if(xuint64_t_cmp(&altSuperBlockOffset,&u64zero) == 0)
			{
				   DBUG_PRINT("xstore_check_partition", ("  storage_extfs_get_alt_sb_block_num failed"));
				   errno = EIO;
			         DBUG_RETURN(-1);
			}
                    sprintf(s_altSuperBlockOffset, "%llu", altSuperBlockOffset);
                    cmd[iter] = s_altSuperBlockOffset;
                    DBUG_PRINT("xstore_check_partition", ("alter superblock offset = %llu in string %s",altSuperBlockOffset,cmd[iter] ));	
                    iter++;
                    cmd[iter] = "-y";
                }		
            }
            break;
      case XSTORE_FS_MHSBFS:
         {
            execName = STORAGE_FSCHECK_UTIL_MHSBFS;
            cmd[0]   = STORAGE_FSCHECK_UTIL_MHSBFS;
            cmd[1]   = partition->device.name;
            if ((checkFlags & XSTORE_CHECK_FORCE_CHECK) == XSTORE_CHECK_FORCE_CHECK)
            {
               cmd[2] = "-f";
            }
         }
         break;
      default:
         DBUG_RETURN(-1);
   }

   ret = storage_find_and_execute_utility(execName,cmd);
   if(ret == 0) 
   {
      DBUG_PRINT("xstore_check_partition", (" check partition is success."));
      DBUG_RETURN(0);
   }
   else
   {
      DBUG_PRINT("xstore_check_partition", ("check partition failed. "));
      DBUG_RETURN(-1);
   }
}


