/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  =========================================================================== 
  File: xtvfs_Isuperblock.c
  Author: S Zak (first put in ClearCase)
  Module: XTVFS
  Description: functions associated with superblock, including mount & bind.

  \Implementation details: Isuperblock interface implementation 
 
  Inode number is packed: 
  28 minor bits - parent directory sector number 
  4  major mits - numer DOSINODE of the file in the sector. 
  root Inode number is 0. 
  If mounting disk > 2 Terabytes, automatically use cluster-based.
 
\*****************************************************************************/
/*****************************************************************************\
  \Include files 
\*****************************************************************************/
/* system include files */

#include <linux/fs.h>
#include <linux/dcache.h>
#include <linux/buffer_head.h>
#include <asm/string.h>
#include <linux/version.h>
#include <linux/genhd.h>
#include <linux/slab.h>
#include <linux/statfs.h>
#include <linux/mm.h>

/* project include files */
#include "xtvfs.h"
#define stat _stat
#include "xtvdisk.h"
#undef stat
#include "dosinode.h"
#include "xtvfs_Isuperblock.h"
#include "internalapi.h"
#include "xtvfs_ifile.h"
#include "xtvfs_iinode.h"
#include "xtvfs_cma_wrap.h"
#include "bda.h"
#include "xtvfs_ioctl.h"
#include "xi64ll.h"
#include "xtvfs_isuper.h"
#include "xtvfs_xdebug.h"

#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,39)
#include <linux/smp_lock.h>
#endif

/*****************************************************************************\
  \Definitions 
\*****************************************************************************/
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,18)
#define STATFS_DENTRY
#endif
#define FREE_SLOT  (struct super_block *)NULL
#define END_DIR -1LL
/*****************************************************************************\
  \Constants 
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
extern struct inode_operations xtvfs_inode_operations;
extern struct address_space_operations xtvfs_aops;
/* Linear day numbers of the respective 1sts in non-leap years. */
XDEBUG_DEFINE_FILE("xtvfs_Isuperblock.c",XFS) 

/*****************************************************************************\
  \Variables 
\*****************************************************************************/
/* slab cache for xtvfs_inode_info objects */
static struct kmem_cache *xtvfs_inode_cachep;

/*****************************************************************************\
  \Functions prototypes 
\*****************************************************************************/
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,6,0)
static void xtvfs_write_super(struct super_block *s);
#endif
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,11,0)
static int xtvfs_iterate(struct file *filp, struct dir_context *pdirContext);
#else
static int xtvfs_readdir(struct file *filp, void *dirent, filldir_t filldir);
#endif
static void xtvfs_put_super(struct super_block *s);
static struct inode *xtvfs_alloc_inode(struct super_block *sb);
static void xtvfs_destroy_inode(struct inode *inode);
#if LINUX_VERSION_CODE > KERNEL_VERSION(2,6,33)
static int xtvfs_write_inode(struct inode *pinode, struct writeback_control *wbc);
#else
static int xtvfs_write_inode(struct inode *pinode, int flag);
#endif



#ifdef STATFS_DENTRY	
static int xtvfs_statfs(struct dentry *pdentry, struct kstatfs *pstat);
#else
static int xtvfs_statfs(struct super_block *psb, struct kstatfs *pstat);
#endif

static struct super_operations xtvfs_sops = {
        write_inode:
            xtvfs_write_inode,
        put_super:
            xtvfs_put_super,
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,6,0)
        write_super:
            xtvfs_write_super,
#endif
        statfs:
            xtvfs_statfs,
        alloc_inode:
            xtvfs_alloc_inode,
        destroy_inode:
            xtvfs_destroy_inode,
        };

struct file_operations xtvfs_dir_operations = {
        read:
            generic_read_dir,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,11,0)
        iterate:
        	xtvfs_iterate,
#else
        readdir:
            xtvfs_readdir,
#endif
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
		ioctl:
#else
		unlocked_ioctl:
#endif
            xtvfs_ioctl,
        fsync:
            xtvfs_fsync
        };

/*****************************************************************************\
  \Functions bodies 
\*****************************************************************************/

XSECTOR PartitionStartGet(int diskno)
{
	struct super_block *sb; 
	XSECTOR		ret = DEFAULT_PARTITION_START;
	XDEBUG_DEFINE_FUNC(PartitionStartGet);
	sb = BdaGetSbByIndex(diskno);
	if(sb && sb->s_bdev && sb->s_bdev->bd_part){
		ret = sb->s_bdev->bd_part->start_sect;
	} else {
		assert(sb && sb->s_bdev && sb->s_bdev->bd_part);
	}
	XDEBUG_LOW_REPORT_2(0, "PartitionStartGet for diskno = %d: " XSECTOR_FORMAT_STRING "", diskno, ret);
	return ret;

}

void XtvfsInodeRead(struct inode *pinode, char* fullPath)
{
    int			 			sbno = -1, b_is_dir,  b_is_stream = 0;
	unsigned int 			type;
    XTVFSSTATUS 			stat;
	struct xtvfs_inode_info* pinfo;
	unsigned long 			allocated_size_sectors;
	loff_t				    i_size;
	XDEBUG_DEFINE_FUNC(XtvfsInodeRead)

#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "XtvfsInodeRead: start inode =0x%p, ino=%lu, path=%s", pinode, pinode->i_ino, fullPath);
#endif
    if(!pinode) {
        printk("\n XtvfsInodeRead: pinode = 0x%p !!!!!", pinode);
        return;
    }
    #ifdef DEBUG
	else {
		printk("\n XtvfsInodeRead: pinode = 0x%p", pinode);
	}
    #endif/* DEBUG*/
	pinfo = InodeGetXtvfsInfo(pinode);
    if(!pinfo) {
        printk("\n XtvfsInodeRead: pinode = 0x%p, pinfo  = 0x%p !!!!!", pinode, pinfo);
        make_bad_inode(pinode);
        return;
    }
    #ifdef DEBUG
	else {
		printk("\n XtvfsInodeRead: pinode = 0x%p, pinfo  = 0x%p", pinode, pinfo);
	}
    #endif/* DEBUG*/
	/* fill inode structure */
    if(pinode->i_ino == 0) {	/*root*/
        #ifdef DEBUGs
        printk("Root ");
        #endif/* DEBUG*/
        b_is_dir = 1;
        i_size = 512;		/* really I don't know*/
        pinode->i_blocks = 1;
        pinfo->i_name[0] = 0;
        pinfo->i_bstream = 0;
    } else {			/* not root, get info from XTVFS */
    	sbno = BDAGetIndexBySb(pinode->i_sb);
		if(sbno < 0){
			printk("\n xtvfs_read_inode: Superblock not found, pinode = %p !!!!!", pinode);
			return;
		}
        stat = XTVFS_InodeRead(sbno, SECTOR(pinode->i_ino), NUM(pinode->i_ino), fullPath,
               &pinode->i_atime.tv_sec, &type,&i_size, &allocated_size_sectors, &pinfo->i_name[0]);
		pinode->i_blocks = allocated_size_sectors;
        if(stat) {
            XDEBUG_WARNING_1(01u, "XTVFS_InodeRead failed make bad inode 0x%p\n", pinode);
            make_bad_inode(pinode);
            return;
        }
		pinfo->i_current_size = i_size;
        b_is_dir = type & ADIRENT;
        b_is_stream   = type & AVFS;
        pinode->i_mtime = pinode->i_atime;
        pinode->i_ctime = pinode->i_atime;
    }
	/* we should be locked in the caller */
	i_size_write(pinode, i_size);	
    if (b_is_dir) {
        #ifdef DEBUG
        printk("Directory ");
        #endif/* DEBUG*/
        pinode->i_mode = S_IFDIR | S_IRWXUGO;
        pinode->i_op = &xtvfs_inode_operations;
        pinode->i_fop = &xtvfs_dir_operations;
        pinfo->i_bstream = 0;
    } else {
        pinode->i_mode = S_IFREG | S_IRWXUGO;
        pinode->i_op = &xtvfs_inode_operations;
        pinfo->i_bstream = b_is_stream;
        memset(pinfo->i_pfile_array, 0, sizeof(pinfo->i_pfile_array));
        if(b_is_stream) {
            #ifdef NO_ADR_SPACE
            pinode->i_fop = &xtvfs_file_operations;
            #else
            pinode->i_fop = &xtvfs_stream_file_operations;
            if(pinode->i_mapping)
                pinode->i_mapping->a_ops = &xtvfs_aops;
            else
                printk("\nXtvfsInodeRead :pinode->i_mapping  = 0");
            #endif /*NO_ADR_SPACE*/
        } else {	/* regular file */
            pinode->i_fop = &xtvfs_file_operations;
        }
    }
	if (!b_is_dir) {
		/* create new cluster stat list */
		INIT_LIST_HEAD(&(pinfo->new_clusters_list));
		NewCluster_BuildFromExist(pinode);
#ifdef DEBUG_NEW_BUF
		NewCluster_Print(pinode);
#endif
	}
    #ifdef DEBUG
    printk("\n XtvfsInodeRead: OK, inode = %ld, 0x%p ", pinode->i_ino, pinode );
    #endif
}

/*---------------------------------------------------------------------------*/
#if LINUX_VERSION_CODE > KERNEL_VERSION(2,6,33)
static int xtvfs_write_inode(struct inode *pinode, struct writeback_control *wbc)
#else
static int xtvfs_write_inode(struct inode *pinode, int flag)
#endif

/*!<
  \Description: Updates a file system inode with the contents of the inode object passed as the parameter 
  \Parameters:  
      \- pinode : in : inode to be written to disk 
      one of the two (both are not used):
      \- flag	: in : if equal to 1 - synchronous; 0 - could be written later:  
      \- wbc    : in :a control structure which tells the writeback code what to do
  \Returns: 0 on success -error code on failure
\*---------------------------------------------------------------------------*/ 
{
	int ret;


#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "xtvfs_write_inode: start inode =0x%p,ino=%lu", pinode, pinode->i_ino);
#endif
    #ifdef DEBUG
    printk("\n xtvfs_write_inode: pinode = 0x%p", pinode);
    #endif/* DEBUG*/
    if(!pinode->i_ino) {
        #ifdef DEBUG
        printk("\n xtvfs_write_inode: root - nothing to do");
        #endif/* DEBUG*/
        return -EFAULT;
    }
	ret = XTVFS_InodeWrite(pinode);
    if(ret) {
        make_bad_inode(pinode);
        printk("\n xtvfs_write_inode: XtvfsWriteInodeNoLock failed");
        return ret;
    }
    return 0;
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: Implements fstatfs(2)/statfs(2) system calls 
  \Parameters:  
      \- psb   : in  : pointer to superblock, ;  
      \- pstat : out : pointer to struct statfs, .  
	  pstat is a kernel pointer, not a user pointer so we don't need to do any I/O to userspace. 
  \Returns: 0 on success -error code on failure
\*---------------------------------------------------------------------------*/
#ifdef STATFS_DENTRY	
static int xtvfs_statfs(struct dentry *pdentry,
#else
static int xtvfs_statfs(struct super_block *psb,
#endif	
						struct kstatfs *pstat)
{
    XTVFSSpaceInfo info;
    XI64			x_free_sectors, x_total_sectors;
    unsigned long   u_free_sectors, u_total_sectors;
    long			l;
    XTVFSSTATUS		stat;
	int sbno;
	char name[] = "a:";
#ifdef STATFS_DENTRY
	struct super_block *psb = pdentry->d_sb;
#endif	
	sbno = BDAGetIndexBySb(psb);
	if(sbno < 0){
		printk("\n xtvfs_write_inode: Superblock not found, psb = %p !!!!!", psb);
        return -EFAULT;
	}
	name[0] += sbno;
	stat = XTVFS_DiskFreeSpace(name, &info);
    #ifdef DEBUG
    printk("\n xtvfs_statfs: stat = 0x%x", stat);
    #endif/* DEBUG*/
    if(stat)
        return -EFAULT;
    pstat->f_bsize	= 512;
    XI64ShiftR(&x_free_sectors, &info.diskfreespace, 9);
    XI64GetLong(&x_free_sectors, &l, &u_free_sectors);
    pstat->f_bfree  = u_free_sectors;
    pstat->f_bavail = u_free_sectors;
    XI64ShiftR(&x_total_sectors, &info.disktotalspace, 9);
    XI64GetLong(&x_total_sectors, &l, &u_total_sectors);
    pstat->f_blocks  = u_total_sectors;
    pstat->f_type = psb->s_magic;
    pstat->f_namelen = 12;
    #ifdef DEBUG
    printk("\n xtvfs_statfs: u_free_sectors = %lu, u_total_sectors = %lu", u_free_sectors, u_total_sectors );
    #endif/* DEBUG*/
    return 0;
}

static XTVFSSTATUS BindAndMount(struct super_block *sb, void *data)
{
	int sbno;
	XTVFSSTATUS ret = XTVFS_SUCCEED,	/* return status */
				stat;					/* internal status, only for debug output */
	char PhysicalDeviceName[4], PartitionName[16], PpartPath[4];
	int ppart_info_bag_handle = -1;
	char * token;
	char * data_str, * data_str_orig;
	int data_length;
	EXTENT_FILE_BASE extent_file_base = EXTENT_FILE_BASED_PARTITION;
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
	XSECTOR sectors_in_partition;
#endif
  	XDEBUG_DEFINE_FUNC(BindAndMount) ;
	
	if (data != NULL){
		data_length = strlen((char *)data);
		data_str = kmalloc(data_length + 1, GFP_KERNEL);
		data_str_orig = data_str;
		memcpy(data_str, data, data_length + 1);
		token = strsep(&data_str, " ,");
		while(token != NULL){
			if(strnicmp(token, "fast", 4) == 0){
				printk("\nCalling XTVFS_SetFastMount\n");
				XTVFS_SetFastMount(XTRUE);
			} else if(strcmp(token, "cluster") == 0){
				printk("\n BindAndMount: token = %s", token);
				extent_file_base = EXTENT_FILE_BASED_CLUSTER;
			}
			token = strsep(&data_str, " ,");
		}
		kfree(data_str_orig);
	}

	/* 
	   Allocation is done in two phases.
	   Phase1: BdaAllocDevice - calls BDA, super block field is set
	   Phase2: XTVFS_Bind which calls XtvfsDrivers_ConnectDeviceDefault (in BDA)
	   which sets the device ID field
	 */
	if (BdaAllocDevice(sb, &sbno) != X_OK){
        printk("\n BindAndMount: no free entries in the superblock table\n");
		return XTVFS_E_NO_MEM;
	}
	PpartPath[0] = 'A' + sbno;
	PpartPath[1] = ':' ;
	PpartPath[2] = 0 ;
	ret = XTVFS_CreatePpartInfoBag( PpartPath, &ppart_info_bag_handle);
	if(XTVFS_SUCCEED != ret){
		BdaFreeDevice(sbno);
        printk("\n BindAndMount: XTVFS_CreatePpartInfoBag failed, ret = 0x%x\n", ret);
		return ret;
	}
#ifdef XTVSER_FEATURE_SUPPORT_DISK_BIGGER_THAN_2TB
	if(sb->s_bdev && sb->s_bdev->bd_part){  /* check for disk size > 2 Terabytes */
		sectors_in_partition = sb->s_bdev->bd_part->nr_sects;
        if((sectors_in_partition >> 32) != 0){  /* this gives compilation warning when sizeof(sectors_in_partition) is only 32 */
              extent_file_base = EXTENT_FILE_BASED_CLUSTER;
       }
	}
#endif
	ret = BindInfoSetManageVolume(ppart_info_bag_handle, extent_file_base);
 	if(XTVFS_SUCCEED != ret){
		BdaFreeDevice(sbno);
        printk("\n BindAndMount: XTVFS_BindInfoSetManageVolumeAsPartition failed, ret = 0x%x\n", ret);
		stat = XTVFS_DestroyPpartInfoBag(ppart_info_bag_handle);
 		if(XTVFS_SUCCEED != stat){
			printk("\n BindAndMount: XTVFS_DestroyPpartInfoBag failed, ret = 0x%x\n", stat);
		}
		return ret;
	}

	/* Bind And Mount the new partition */
	sprintf(PhysicalDeviceName, "%d", sbno);
	sprintf(PartitionName, "%d", sbno);
	ret = XTVFS_Bind(PhysicalDeviceName,PartitionName,PpartPath, ppart_info_bag_handle);
	stat = XTVFS_DestroyPpartInfoBag(ppart_info_bag_handle);
	if(XTVFS_SUCCEED != stat){
		printk("\n BindAndMount: XTVFS_DestroyPpartInfoBag failed, stat = 0x%x\n", stat);
	}
	if(XTVFS_SUCCEED == ret){
		ret = XTVFS_Mount(PpartPath);
		if(XTVFS_SUCCEED != ret){
			XDBG_Printf("XTVFS::BindAndMount. XTVFS_Mount failed. PpartPath = %s, ret = 0x%x  !!!!!\n",PpartPath, ret);
			stat = XTVFS_UnBind(PpartPath);
			if(XTVFS_SUCCEED != stat){
				XDBG_Printf("XTVFS::BindAndMount. XTVFS_UnBind failed. PpartPath = %s, stat = 0x%x  !!!!!\n",PpartPath, stat);
			}
			/* 
			  Must be after XTVFS_UnBind. XTVFS_UnBind should have freed but it is
 			  done in order to be on the safe side 
			*/
			BdaFreeDevice(sbno);
		}
	}else{
		BdaFreeDevice(sbno);
		XDBG_Printf("XTVFS::BindAndMount. XTVFS_Bind failed. sbno = %d, PpartPath = %s !!!!!\n",sbno,PpartPath);
	}
	return ret;
}

static void UnmountAndUnbind(struct super_block *s)
{
	int sbno;
	XTVFSSTATUS ret = XTVFS_SUCCEED;
	char   PpartPath[4] = "A:";
	int ppartno = -1;
	/* find slot  s_pSuperBlock == s (super_block) number sbno */
	sbno = BDAGetIndexBySb(s);
	if(sbno < 0){
		printk("\n UnmountAndUnbind: unknown superblock %p \n", s);
		return;
	}
	/* flush xtvfs data and block dev */	
	ppartno = FindLetterInPpartMap(PpartPath[0]); 
	po_flush_partition(ppartno);
	sync_blockdev(s->s_bdev);

	/*Unmount And Unbind the partition */
	PpartPath[0] += sbno;
	ret = XTVFS_UnMount(PpartPath, 0);
	if(XTVFS_SUCCEED != ret){
		XDBG_Printf("XTVFS::UnmountAndUnbind. XTVFS_UnMount failed. PpartPath = %s, ret = 0x%x !!!!!\n",PpartPath, ret);
	}
	ret = XTVFS_UnBind(PpartPath);
	if(XTVFS_SUCCEED != ret){
		XDBG_Printf("XTVFS::UnmountAndUnbind. XTVFS_UnBind failed. PpartPath = %s, ret = 0x%x  !!!!!\n",PpartPath, ret);
	}
	/* 
	  Must be after XTVFS_UnBind. XTVFS_UnBind should have freed but it is
	  done in order to be on the safe side 
	*/
	BdaFreeDevice(sbno);
}

/*---------------------------------------------------------------------------*/
struct super_block * xtvfs_read_super(struct super_block *sb, void *data,	int silent)
/*!<
  \Description: Reads superblock from disk and fills super_block structure 
  \Parameters:  
      \- sb		: in/out, pointer to superblock structure. On entry fields defined are: s_dev - device number    
      \- data	: in :mount options, option "cluster" means, to mount cluster based.  
      \- silent : in :if not equal to 0, don't output debug/error messages via printk.  
  \Returns:  0 on failure, filled sb on success
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS	    stat;
    struct inode *	    pinode;
    XTVFSSpaceInfo	    diskInfo;
    sb->s_op			 = &xtvfs_sops;
    /* s_blocksize and s_blocksize_bits are set in BindAndMount --> XHddLowOpen of bda */ 

    stat = BindAndMount(sb, data);
		#ifdef DEBUG
		printk("\n xtvfs_read_super: stat = 0x%x", stat);
		#endif/* DEBUG*/
    if(stat) {
        printk("\n xtvfs_read_super:XTVFS_Init stat = 0x%x", stat);
        return 0;
    }
		#ifdef DEBUG
		printk("\n xtvfs_read_super:calculate pinode 0x%u\n", 0);
		#endif/* DEBUG*/
		pinode = MyIget(sb, 0, "\\");
    if(!pinode) {
        printk("\n xtvfs_read_super:pinode = 0x%p\n", pinode);
        return 0;
    }
#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "xtvfs_read_super: start sb=0x%p, pinode=0x%p", sb, pinode);
#endif
		#ifdef DEBUG
		printk("\n xtvfs_read_super:calculate sb->s_root \n");
		#endif/* DEBUG*/

#if LINUX_VERSION_CODE < KERNEL_VERSION(3,3,0)
    sb->s_root = d_alloc_root(pinode);
#else
    sb->s_root = d_make_root(pinode);
#endif
    if (!sb->s_root) {
        printk("\n xtvfs_read_super:sb->s_root = 0x%p\n", sb->s_root);
        iput(pinode);
        return 0;
    }
    XtvfsInodeRead(pinode, "\\");
    stat = XTVFS_DiskFreeSpace("A", &diskInfo);
    sb->s_maxbytes = 0x7FFFFFFFFFFFFFFFULL; /* XTVFS actual max offset is 2TB */

    #ifdef DEBUG
    printk("\n xtvfs_read_super: OK,s_maxbytes = %llu \n",sb->s_maxbytes );
    #endif/* DEBUG*/

    return sb;
}

/*---------------------------------------------------------------------------*/
static void xtvfs_put_super(struct super_block *s)
/*!<
  \Description: Unmount implementation
  \Parameters: 
      \- s : in : superblock
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
    #ifdef DEBUG
    printk("\n xtvfs_put_super started \n");
    #endif/* DEBUG*/
#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "xtvfs_put_super: start sb =0x%p", s);
#endif

    UnmountAndUnbind(s);
    #ifdef DEBUG
    printk("\n xtvfs_put_super finished \n");
    #endif/* DEBUG*/
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(3,6,0)
/*---------------------------------------------------------------------------*/
static void xtvfs_write_super(struct super_block *s)
/*!<
  \Description: Write filesystem metadata to disk
  the  method is used for
>  (1) called back by flush service (pdflush, flush8) periodically to write back the superblock
>  (2) called just before ->sync_fs for data integerity syncs
>  (3) just before ->put_super
  \Parameters: 
      \- s : in : superblock
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
    #ifdef DEBUG
    printk ("SZ@NDS XTVFS:xtvfs_write_super  started\n");
    #endif/* DEBUG*/

#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "xtvfs_write_super: start sb =0x%p", s);
#endif

    XTVFS_Flush(-1);

    #ifdef DEBUG
    printk ("SZ@NDS XTVFS:xtvfs_write_super  finished\n");
    #endif/* DEBUG*/
}
#endif


/*---------------------------------------------------------------------------*/
static int IterateDir(struct file *filp, void *dirent, filldir_t filldir, loff_t *ppos)
/*!<
  \Description: This function implements the readdir() system call: 
  \implementation : uses kernel function filldir to fill number of next 
				directory entries on every call. filldir could return error, if its
				buffer is full. In this case the next call to xtvfs_readdir, will continue enumeration.
				Currently filldir buffer has 21 entries. 
				The inode number of the inode, which overflowed the filldir buffer is saved in filp->f_pos
				to be used to continue enumeration
  \Assumption : Kernel will call xtvfs_readdir till error	
  \Parameters: 
      \- filp	: in : directory file
      \- dirent : in : GIGO fo filldir
      \- filldir: in : generic kernel function to copy the entry to the users address space.
  \Returns: 0 on success -error on error
\*---------------------------------------------------------------------------*/ 
{
	unsigned long	ino_num,	/* directory inode number*/
					fino_num;	/* file inode number*/
	DROBJ*			pobj = 0;	/* directory entry object*/
	DROBJ*			pmom = 0;	/* directory object*/
	int 			ret = 1;
	char			name[16];	/* directory entry name*/
	unsigned int	d_type; 	/* directory entry type*/
	int 			 len, sbno;
	XDEBUG_DEFINE_FUNC(xtvfs_readdir)
	
	ino_num = filp->f_dentry->d_inode->i_ino;
	sbno = BDAGetIndexBySb(filp->f_dentry->d_inode->i_sb);
	XDEBUG_API_5(0u, "Entry: inode =0x%p, name=%s, ino_num = %ld, start = 0x%llx, sbno = %d ", 
					filp->f_dentry->d_inode, filp->f_dentry->d_name.name, ino_num, *ppos, sbno);
	
	XERR_GO(sbno >= 0);
	XERR_CHECK_RAISE_S(*ppos != END_DIR, ret, 0); /* handle call from kernel when all entries were already read.*/

	ret = XTVFS_ReadDir(sbno, SECTOR(ino_num), NUM(ino_num), &pmom, &pobj, &name[0], &d_type, &fino_num);
	XERR_GO(ret == 0 || *ppos == 0); /* if returned error and pos is 0, it's OK because it is an empty directory. */

	if (ret != 0){ /* if we got this far and the ret is bad, then we got an empty directory*/
		*ppos = END_DIR;
		XERR_CHECK_RAISE_S(ret == 0, ret, 0); 
	}		
	if(*ppos != 0){ /* not first time*/
		pc_free_buf(pobj->pblkbuff, FALSE);
		pc_freeobj(pobj);
		pobj = DrobjGetByAddress(sbno, SECTOR(*ppos), NUM(*ppos)); /* start from the inode, saved in *ppos */
		XERR_GO(pobj != NULL);
		XTVFS_GetDataFromPobj(pobj, name, &fino_num, &d_type); 
	}
	/* From now on we don't care if it's the first time or not. 
	At this point pobj is at the first relevant file, pmom points to directory. name, fino_num and d_type are set correctly. */
	LOCK_KERNEL_IF_NEED
	while(!ret) {/* loop on directory entries */
		len = strlen(&name[0]);
		XDEBUG_LOW_REPORT_4(0u, "file %s, ino = %ld, d_type = %d , pobj = 0x%p ", name, fino_num, d_type, pobj);
		ret = filldir(dirent, &name[0], len, fino_num, fino_num, d_type);
		if(0 != ret) {/* filldir failed (buffer overflow) close XTVFS_ReadDir, to end the directory exploration */				
			XTVFS_ReadDir(sbno, SECTOR(ino_num), NUM(ino_num), &pmom, &pobj, 0, &d_type, &fino_num);  /* close enumeration*/
		} else {/*	read next entry */				
			ret = XTVFS_ReadDir(sbno, SECTOR(ino_num), NUM(ino_num), &pmom, &pobj, &name[0], &d_type, &fino_num);
			*ppos = ret ? END_DIR : fino_num;
		}
	}
	UNLOCK_KERNEL_IF_NEED
	
	ret = 0;
XDEBUG_EXIT_POINT
	XDEBUG_API_3(0U, "Exit, ret = 0x%x, f_pos = 0x%llx pobj = %p\n", ret, *ppos, pobj);
	return ret;
}
	
#if LINUX_VERSION_CODE >= KERNEL_VERSION(3,11,0)
int FillDir(void *pdirContext, const char *name, int namlen, loff_t offset, u64 ino, unsigned int d_type){
	return !dir_emit(pdirContext, name, namlen, ino, d_type);
}
static int xtvfs_iterate(struct file *filp, struct dir_context *pdirContext)
{
	return IterateDir(filp, pdirContext, FillDir, &pdirContext->pos);
}

#else
static int xtvfs_readdir(struct file *filp, void *dirent, filldir_t filldir)
/*!<
  \Description: This function implements the readdir() system call:
  \implementation : uses kernel function filldir to fill number of next
				directory entries on every call. filldir could return error, if its
				buffer is full. In this case the next call to xtvfs_readdir, will continue enumeration.
				Currently filldir buffer has 21 entries.
				The inode number of the inode, which overflowed the filldir buffer is saved in filp->f_pos
				to be used to continue enumeration
  \Assumption : Kernel will call xtvfs_readdir till error
  \Parameters:
      \- filp	: in : directory file
      \- dirent : in : GIGO fo filldir
      \- filldir: in : generic kernel function to copy the entry to the users address space.
  \Returns: 0 on success -error on error
\*---------------------------------------------------------------------------*/
{
	return IterateDir(filp, dirent, filldir, &filp->f_pos);
}
#endif

/*---------------------------------------------------------------------------*/
static struct inode *xtvfs_alloc_inode(struct super_block *sb)
/*!<
  \Description: Allocate xtvfs_inode (allocated for private and standard)
				see xtvfs_iinode.h
  \Parameters: 
      \- sb : in : superblock
  \Returns: allocated empty inode, NULL on failure
\*---------------------------------------------------------------------------*/ 
{
    struct xtvfs_inode * xinode;

    xinode = (struct xtvfs_inode *)kmem_cache_alloc(xtvfs_inode_cachep, GFP_KERNEL);
#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "xtvfs_alloc_inode: start sb=0x%p, new inode=0x%p",sb,&xinode->vfs_inode);
#endif
    if(xinode) {
        return &xinode->vfs_inode;
    }
#ifdef DEBUG
    printk ("\n" KERN_ERR "xtvfs_alloc_inode:   kmem_cache_alloc failed !!!!!");
#endif
    return NULL;
}

/*---------------------------------------------------------------------------*/
static void xtvfs_destroy_inode(struct inode *inode)
/*!<
  \Description: free xtvfs_inode memory
  \Parameters: 
      \- inode : inode to free
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	XDEBUG_DEFINE_FUNC(xtvfs_destroy_inode)
	/* free New clusters list objects */
	/* TBD need also to write zeros to all newly allocatted blocks */
#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "xtvfs_destroy_inode: start remove all, inode=0x%p",inode);
#endif
	if(is_bad_inode(inode)){
		XDEBUG_WARNING_1(01U,"bad inode 0x%p",inode);
	} else if(inode->i_ino && !(inode->i_mode & S_IFDIR)) {	/* not root*/
		NewCluster_FindRemoveAll(inode);
	}
    kmem_cache_free(xtvfs_inode_cachep, InodeGetXtvfsInfo(inode));
}

/*---------------------------------------------------------------------------*/
#if     LINUX_VERSION_CODE < KERNEL_VERSION(2,6,24)
static  void    init_once(void * xtvfsInode,
                          struct kmem_cache *cachep,
                          unsigned long flags)
#elif   LINUX_VERSION_CODE < KERNEL_VERSION(2,6,27)
static  void    init_once(struct kmem_cache *cachep, void *xtvfsInode)
#else
static  void    init_once(void * xtvfsInode)
#endif /* LINUX_VERSION_CODE < KERNEL_VERSION(2,6,27) */
/*!<
  \Description: VFS inode part of XTVFS inode initialization
  \Parameters: 
      \- xtvfsInode : xtvfs_inode *
      \- cachep : Not used
      \- flags : 
\*---------------------------------------------------------------------------*/ 
{
    struct xtvfs_inode *bi = (struct xtvfs_inode *) xtvfsInode;
#if	LINUX_VERSION_CODE < KERNEL_VERSION(2,6,22)
    if ((flags & (SLAB_CTOR_VERIFY|SLAB_CTOR_CONSTRUCTOR)) ==
            SLAB_CTOR_CONSTRUCTOR) 
#endif
	{
        inode_init_once(&bi->vfs_inode);
    }
}


/*---------------------------------------------------------------------------*/
int xtvfs_init_inodecache(void) 
/*!<
  \Description: Initialize the inode cache. Called at fs setup
				Taken from NFS implementation by Al Viro
  \Returns: 0 on success, -error code on failure
\*---------------------------------------------------------------------------*/
{
    xtvfs_inode_cachep = kmem_cache_create("xtvfs_inode_cache",
                                           sizeof (struct xtvfs_inode),
                                           0, SLAB_RECLAIM_ACCOUNT,
                                           init_once 
#if	LINUX_VERSION_CODE < KERNEL_VERSION(2,6,22)
										   ,NULL
#endif
		);
    if (xtvfs_inode_cachep == NULL) {
        printk(KERN_ERR "xtvfs_init_inodecache: "
               "Couldn't initalize inode slabcache\n");
        return -ENOMEM;
    }

    return 0;
}

/*---------------------------------------------------------------------------*/
void xtvfs_destroy_inodecache(void) 
/*!<
  \Description: Called at fs teardown
				Taken from NFS implementation by Al Viro.
\*---------------------------------------------------------------------------*/
{
    kmem_cache_destroy(xtvfs_inode_cachep);
}
