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
	Module:			XTVFS
	File:			xtvfs_ifile_user.c
	Description:    IOCTL implementation
\*****************************************************************************/
  
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/fs.h>
#include <linux/mm.h>
#include <linux/dcache.h>
#include <linux/ioctl.h>
#include <linux/slab.h>
#include <linux/buffer_head.h>
#include <asm/processor.h>
#include <asm/uaccess.h>

/* project include files */
#include "xtvfs_ifile.h"
#include "xtvfs_iinode.h"
#include "xtvfs_cma_wrap.h"
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvfs_ioctl.h"
#define stat _stat
#include "xtvfstest.h"
#undef stat
#include "xtvhd.h"
#include "xi64ll.h"
#include "xtvfs_iinode.h"
#include "xtvfsdeltask.h"
#include "xtvfstask.h"
#include "xtvfs_xdebug.h"
#include "bda.h"
#include "inout.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef XSTATUS (*XHddLowDo)(int driveno, XSECTOR lba, void *buffer, XUSHORT count);
XTVFSSTATUS XTVFS_GetMaxOffset(xtvfsFile handle, XI64* pnumbytes);
/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
XDEBUG_DEFINE_FILE("xtvfs_ifile_user.c",XFS) 

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XtvfsIoctlCut(struct inode *pinode, unsigned long numSectors2Cut, unsigned long	handle)
/*!<
  \Description: 	cut from head of file.
  \Parameters:
      \- pinode			: in : file inode
      \- numSectors2Cut : in : number of sectors to cut
      \- handle			: in : file handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
    loff_t        				size_bytes, minoffset;
    XI64	        			numbytes;
    XTVFSSTATUS					stat = 0;
    struct xtvfs_inode_info*	pinfo;
    #ifdef DEBUG
    printk("\n xtvfs_ioctl: cmd = cut");
    #endif/* DEBUG*/

    size_bytes = 512ULL * numSectors2Cut;
    stat = XTVFS_GetMinOffset(handle, &numbytes);
    XI642loff_t(&minoffset, &numbytes);
    #ifdef DEBUG
    printk("\n XtvfsIoctlCut:size_bytes %llu;  minoffset :%llu",size_bytes, minoffset );
    printk("\n XtvfsIoctlCut:numSectors2Cut %lu;  numbytes :%s",numSectors2Cut, XI64ToChar(&numbytes) );
    #endif /*DEBUG*/
    if(size_bytes < minoffset ) {
        #ifdef DEBUG
        printk("\n XtvfsIoctlCut:size_bytes %llu < minoffset :%llu !!!",size_bytes, minoffset );
        #endif/* DEBUG*/
        stat = -EINVAL;
        return stat;
    }

    stat = XTVFS_CutFromHead(handle, numSectors2Cut);
    if(!stat) {
        pinfo = InodeGetXtvfsInfo(pinode);
        if(!pinfo->i_bstream) {	/* in new version i_size is max_offset*/
            XtvfsInodeLock(pinode);
			pinode->i_blocks = GetAllocatedBlocksByHandle(handle);
            XtvfsInodeUnLock(pinode);
            mark_inode_dirty(pinode);
        }

        #ifdef DEBUG
        printk("\n XtvfsIoctlCut:size after cut :%llu", i_size_read(pinode) );
        #endif/* DEBUG*/

    }
    return stat;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XtvfsIoctlSeek(struct inode *pinode,  struct file *pfile, unsigned long arg)
/*!<
  \Description: Seek in the file
  \Parameters:
      \- pinode : in : file inode
      \- pfile	: in :
      \- arg	: in :user memory space pointer to XTVFS_IOCTL_SeekParams
  \Returns:
\*---------------------------------------------------------------------------*/
{
    XTVFS_IOCTL_SeekParams    *pseek_param;
    XTVFSSTATUS	            stat = 0;
    unsigned long		    size, result;
    struct xtvfs_inode_info*  pinfo;

    #ifdef DEBUG
    printk("\n XtvfsIoctlSeek: cmd = seek");
    #endif/* DEBUG*/

    pseek_param = (XTVFS_IOCTL_SeekParams*) kmalloc(sizeof(XTVFS_IOCTL_SeekParams), GFP_USER);
    size = copy_from_user(pseek_param, (void *)arg, sizeof(XTVFS_IOCTL_SeekParams));
    if(size != 0) {
        printk("\n XtvfsIoctlSeek:SEEK copy_from_user returned %lu != 0", size);
    }
    #ifdef DEBUG
    printk("\n XtvfsIoctlSeek:SEEK seekparam: %lld, %d",
           pseek_param->Offset,pseek_param->Origin);
    #endif/* DEBUG*/

    pinfo = InodeGetXtvfsInfo(pinode);
    if(pinfo->i_bstream) {
        stat = xtvfs_stream_seek_ex(pfile, pseek_param->Offset,
                                    pseek_param->Origin, &pseek_param->ResultingOffset);
    } else {
        stat = xtvfs_data_seek_ex(pfile, pseek_param->Offset,
                                  pseek_param->Origin, &pseek_param->ResultingOffset);
    }
    #ifdef DEBUG
    printk("\n XtvfsIoctlSeek:SEEK result: %lld, 0x%x",
           pseek_param->ResultingOffset,stat);
    #endif/* DEBUG*/

    result = copy_to_user((void *)arg, pseek_param, sizeof(XTVFS_IOCTL_SeekParams));
    if(result != 0) {
        printk("\n XtvfsIoctlSeek:SEEK copy_to_user: result = %lu != 0, sizeof(XTVFS_IOCTL_SeekParams) =: %u,!!!!! ",
               result, sizeof(XTVFS_IOCTL_SeekParams));
    }
    kfree(pseek_param);
    return stat;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XtvfsIoctlDivide(struct inode *pinode, unsigned long arg, unsigned long handle)
/*!<
  \Description: file devide.	In parameter arg - :
  \Parameters:
      \- pinode : in : file inode
      \- arg	: in : user memory space pointer to  XTVFS_IOCTL_DivideParams
      \- handle : in : file handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
    unsigned long				size;
    loff_t        				size_bytes = 512, minoffset, i_size;
    XI64	        			numbytes;
    XTVFSSTATUS					stat = 0;
    XTVFS_IOCTL_DivideParams	*pdivideparam;
    char*						p_head_name;
    struct xtvfs_inode_info*	pinfo;

    #ifdef DEBUG
    printk("\n xtvfs_ioctl: cmd = divide");
    #endif/* DEBUG*/

    pdivideparam = (XTVFS_IOCTL_DivideParams*) kmalloc(sizeof(XTVFS_IOCTL_DivideParams), GFP_USER);
    size = copy_from_user(pdivideparam, (void *)arg, sizeof(XTVFS_IOCTL_DivideParams));
    if(size != 0) {
        printk("\n xtvfs_ioctl: divide: copy_from_user returned %lu != 0", size);
    }
    p_head_name = (char*)kmalloc(EMAXPATH, GFP_USER);
    size = copy_from_user(p_head_name, pdivideparam->NewFileName, EMAXPATH);
    if(size != 0) {
        printk("\n xtvfs_ioctl: divide: copy_from_user(NewFileName) returned %lu != 0", size);
    }
    pdivideparam->NewFileName = p_head_name;
    #ifdef DEBUG
    printk("\n xtvfs_ioctl:DIVIDE divideparam: %lu, %s",
           pdivideparam->Size, pdivideparam->NewFileName);
    #endif/* DEBUG*/

    size_bytes *= pdivideparam->Size;
	i_size = i_size_read(pinode);
    #ifdef DEBUG
    printk("\n xtvfs_ioctl:DIVIDE file size before:%llu, divide %llu", i_size, size_bytes );
    #endif/* DEBUG*/

    stat = XTVFS_GetMinOffset(handle, &numbytes);
    XI642loff_t(&minoffset, &numbytes);
    if(size_bytes >= i_size - minoffset) {
        stat = -EINVAL;
        kfree(p_head_name);
        kfree(pdivideparam);
        return stat;
    }
    stat = XTVFS_FileDivide(handle, pdivideparam->Size, pdivideparam->NewFileName);
    kfree(p_head_name);
    kfree(pdivideparam);

    if(!stat) {
        pinfo = InodeGetXtvfsInfo(pinode);
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: DIVIDE pinfo->i_bstream = %d", pinfo->i_bstream);
        #endif/* DEBUG*/

        if(!pinfo->i_bstream) {	/* in new version i_size is max_offset*/
            XtvfsInodeLock(pinode);
			pinode->i_blocks = GetAllocatedBlocksByHandle(handle);
            XtvfsInodeUnLock(pinode);
            mark_inode_dirty(pinode);
            #ifdef DEBUG
            printk("\n xtvfs_ioctl:size after DIVIDE decreased by :%llu", size_bytes);
            #endif/* DEBUG*/

        }
        #ifdef DEBUG
        printk("\n xtvfs_ioctl:size after DIVIDE :%llu",i_size );
        #endif/* DEBUG*/

    }
    return stat;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XtvfsIoctlFreeRange(struct inode *pinode, unsigned long arg, unsigned long handle)
/*!<
  \Description: Garbage Collection (of stream files).
  \Parameters:
      \- pinode : in : file inode
      \- arg    : in : user memory space pointer to XTVFS_IOCTL_FreeRangeParams
      \- handle : in : file handle
  \Returns:
\*---------------------------------------------------------------------------*/
{
    unsigned long               size;
    XI64                        XI64_curOffset;
    XI64                        XI64_curNumbytes;
    XI64                        XI64_totalOffset;
    XI64                        XI64_totalNumBytes;
    XTVFSSTATUS                 stat = XTVFS_SUCCEED;
    XTVFS_IOCTL_FreeRangeParams *pFreeRangeParams;
	XDEBUG_DEFINE_FUNC(XtvfsIoctlFreeRange)

  
  #ifdef DEBUG
    printk("\n XtvfsIoctlFreeRange: cmd = Free Range (Garbage Collection)");
  #endif  /* DEBUG */

    pFreeRangeParams = (XTVFS_IOCTL_FreeRangeParams*) kmalloc(sizeof(XTVFS_IOCTL_FreeRangeParams), GFP_USER);
    size = copy_from_user(pFreeRangeParams, (void *)arg, sizeof(XTVFS_IOCTL_FreeRangeParams));
	XERR_CHECK_RAISE_P(size, 0, stat, XTVFS_ERROR);

  #ifdef DEBUG
    printk("\n XtvfsIoctlFreeRange: FreeRangeParams: %lld, %lld, %lld, %lld",
           pFreeRangeParams->curOffset, pFreeRangeParams->curNumBytes,
           pFreeRangeParams->totalOffset, pFreeRangeParams->totalNumBytes);
  #endif  /* DEBUG */

    loff_t2XI64(&XI64_curOffset, &pFreeRangeParams->curOffset);
    loff_t2XI64(&XI64_curNumbytes, &pFreeRangeParams->curNumBytes);
    loff_t2XI64(&XI64_totalOffset, &pFreeRangeParams->totalOffset);
    loff_t2XI64(&XI64_totalNumBytes, &pFreeRangeParams->totalNumBytes);

    stat = XTVFS_FreeRange(handle, &XI64_curOffset, &XI64_curNumbytes, &XI64_totalOffset, &XI64_totalNumBytes);
	if(stat){
		printk("\n XtvfsIoctlFreeRange: FreeRange failed, stat = 0x%x", stat);
	} else {
        XtvfsInodeLock(pinode);
		pinode->i_blocks = GetAllocatedBlocksByHandle(handle);
        XtvfsInodeUnLock(pinode);
        mark_inode_dirty(pinode);
	}
XDEBUG_EXIT_POINT
    kfree(pFreeRangeParams);
    return stat;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS XtvfsIoctlPrint(unsigned long arg)
/*!<
  \Description: print string.	In parameter arg - :
  \Parameters:
      \- arg	: in : user memory space pointer to  XTVFS_IOCTL_DivideParams
  \Returns:
\*---------------------------------------------------------------------------*/
{
    unsigned long				size;
    XTVFSSTATUS					stat = XTVFS_SUCCEED;
    XTVFS_IOCTL_PrintParams	    printParam;
    char*						string;
	XDEBUG_DEFINE_FUNC(XtvfsIoctlPrint)

    size = copy_from_user(&printParam, (void *)arg, sizeof(XTVFS_IOCTL_PrintParams));
    if(size != 0) {
        printk("\n xtvfs_ioctl: print: copy_from_user returned %lu != 0", size);
    }
    string = (char*)kmalloc(printParam.Size, GFP_USER);
    size = copy_from_user(string, printParam.String, printParam.Size);
    if(size != 0) {
        printk("\n xtvfs_ioctl: print: copy_from_user(string) returned %lu != 0", size);
    }
	printParam.String = string;

    XDEBUG_WARNING_1(0u,"%s", printParam.String);

    kfree(string);

    return stat;
}

#undef FNAME_
#define FNAME_ "xtvfs_ioctl"
#undef FTIME_
#define FTIME_ xtvfs_ioctl_
/*---------------------------------------------------------------------------*/
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
int xtvfs_ioctl(struct inode *pinode, struct file *pfile,
						unsigned int cmd, unsigned long arg)
#else
long xtvfs_ioctl(struct file *pfile,
						unsigned int cmd, unsigned long arg)
#endif



/*!<
  \Description: Executes auxiliary function, defined by parameter cmd.
  \Parameters:
      \- pinode : in : file inode
      \- pfile	: in : file info structrure
      \- cmd	: in : function, to be executed, the same as parameter of ioctl system call
      \- arg	: in : function argument.
Possible values of cmd:
	XTVFS_IOCTL_CUT	- cut from head of file. In parameter arg - number of sectors to cut
	XTVFS_IOCTL_DIVIDE	- file devide.	In parameter arg - pointer to  XTVFS_DIVIDE_PARAM:
	XTVFS_IOCTL_MIN_OFFSET_GET	returnes in arg pointer (loff_t*) to minimal file read position.
  \Returns: 0 on success -error code on error
\*---------------------------------------------------------------------------*/
{
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,36)
	struct inode *pinode;
#endif
	unsigned long 	FTIME_;
	unsigned long	size;
    unsigned long	handle;
    XTVFSSTATUS		stat = 0;
    XI64			numbytes;
    loff_t			ltmp, lnumbytes = 0;
    long long*      pll;
    struct xtvfs_inode_info*	pinfo;
	char            part_name[8]= "A:";
	struct super_block * sb;
	int err;
	int       		ppartno;
	int       		status = XTVFS_SUCCEED; /* needed for In */


#ifdef MULTIPLE_DISK
error: multiple disks are not supported yet: part_name is not determined correctly
#endif

    #ifdef DEBUG
    printk("\n xtvfs_ioctl: cmd = 0x%x", cmd);
    #endif/* DEBUG*/

    if(NULL == pfile) {
        printk("\n xtvfs_ioctl: pfile = NULL !!!!!");
        return -EFAULT;
    }
    if(NULL == pfile->private_data) {
        printk("\n xtvfs_ioctl: pfile->private_data = NULL !!!!!");
        return -EFAULT;
    }
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,36)
	pinode = pfile->f_dentry->d_inode;
#endif
    handle = ((struct xtvfs_file_info *)(pfile->private_data))->f_handle;
    switch (cmd) {

    case XTVFS_IOCTL_CUT			:	/*	- cut from head of file. In parameter arg - number of sectors to cut*/
        stat = XtvfsIoctlCut(pinode, arg, handle);
        break;

    case XTVFS_IOCTL_SEEK:	/*	- file seek.	In parameter arg - pointer to  XTVFS_IOCTL_SeekParams:*/
        stat = XtvfsIoctlSeek(pinode, pfile, arg);
        return stat;

    case XTVFS_IOCTL_SET_MAX_OFFSET:    /*  - set file size.    In parameter arg - pointer to off_t */
        size = copy_from_user(&lnumbytes, (void *)arg, sizeof(lnumbytes));
        if( size ) {
            stat = XTVFS_ERROR;
            printk("\n xtvfs_ioctl: cmd = SET_MAX_OFFSET: copy_from_user returnd %lu !!!!!", size);
            break;
        }
      #ifdef DEBUG
        printk("\n xtvfs_ioctl: cmd = SET_MAX_OFFSET (%llu)", lnumbytes);
      #endif  /* DEBUG */

        loff_t2XI64(&numbytes, &lnumbytes);

        stat = XTVFS_SetMaxOffset(handle, &numbytes);
        if( XTVFS_SUCCEED == stat ) {
            XtvfsInodeLock(pinode);
			pinfo = InodeGetXtvfsInfo(pinode);
			pinode->i_blocks = GetAllocatedBlocksByHandle(handle);
			ltmp = i_size_read(pinode);
			i_size_write(pinode, lnumbytes);
			pinfo->i_current_size = lnumbytes ;
			if ((!pinfo->i_bstream) && (ltmp > lnumbytes)) {
				/* if decreasing data file, update new buffer information */
				NewCluster_AdjustList(pinode);    /* pinode->i_size is updated and will be used for adjustment */
			}
            XtvfsInodeUnLock(pinode);
            mark_inode_dirty(pinode);
			XtvfsInodeUpdateSizeInFiles(pinode);
          #ifdef DEBUG
            printk("\n xtvfs_ioctl: size after SET_MAX_OFFSET: %llu", lnumbytes);
          #endif  /* DEBUG */
        }
        break;

/*	XTVFS_IOCTL_DIVIDE*/
    case XTVFS_IOCTL_DIVIDE 		:	/*	- file devide.	In parameter arg - pointer to  XTVFS_IOCTL_DivideParams:*/
        stat = XtvfsIoctlDivide(pinode, arg, handle);
        break;

/*	XTVFS_IOCTL_MIN_OFFSET_GET*/
    case XTVFS_IOCTL_MIN_OFFSET_GET :	/*	- returnes in arg pointer (loff_t*) to minimal file read position.*/
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: cmd = MIN_OFFSET_GET");
        #endif/* DEBUG*/
	    XI64SetLong(&numbytes, 0, 0);
        stat = XTVFS_GetMinOffset(handle, &numbytes);
        if(stat)
            break;
        XI642loff_t(&lnumbytes, &numbytes);
        pll = (long long*)arg;
        put_user(lnumbytes, pll);
/*	copy_to_user(pll, &lnumbytes, sizeof(long long));*/
        break;

    case XTVFS_IOCTL_GET_SIZE :	/*	- returnes in arg pointer (loff_t*) to minimal file read position.*/		
		
		ppartno = BDAGetIndexBySb(pinode->i_sb);
		if(ppartno < 0){
			printk("\n XTVFS_IOCTL_GET_SIZE: Superblock not found, pinode = %p !!!!!", pinode);
			return -EFAULT;
		}
		In(ppartno)	
		ltmp = i_size_read(pinode);
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: cmd = IOCTL_GET_SIZE, i_size = %lld", ltmp );
        #endif/* DEBUG*/
		lnumbytes = ltmp - XtvfsGetBytes2Subtruct(handle);
		Out(ppartno, FNAME_, FTIME_);
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: cmd = IOCTL_GET_SIZE, size = %lld", lnumbytes );
        #endif/* DEBUG*/
        pll = (long long*)arg;
        put_user(lnumbytes, pll);
        break;

    case XTVFS_IOCTL_MAX_OFFSET_GET :	/*	- returnes in arg pointer (loff_t*) to mAXIMUM file read position.*/
		ltmp = i_size_read(pinode);
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: cmd = MAX_OFFSET_GET");
        #endif/* DEBUG*/
        pll = (long long*)arg;
        /* new version, i_size is a max offset */
        put_user(ltmp, pll);
        break;

/*	XTVFS_IOCTL_CLUSTER_SIZE*/
    case XTVFS_IOCTL_CLUSTER_SIZE:      /* arg:out: unsigned long* psize - cluster size in bytes*/
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: cmd = CLUSTER_SIZE");
        #endif/* DEBUG*/
        pinfo = InodeGetXtvfsInfo(pinode);
        if(pinfo->i_bstream)
            size = 512 * g_StreamAllocationUnit;
        else
            size = 32 * 1024;
        put_user(size, (unsigned long*)arg);
/*copy_to_user((unsigned long*)arg, &size, sizeof(long));*/
        break;

/*	XTVFS_IOCTL_WAIT_FREE_SPACE_TASK_END*/
    case XTVFS_IOCTL_WAIT_FREE_SPACE_TASK_END :
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: cmd = _WAIT_FREE_SPACE_TASK_END");
        #endif/* DEBUG*/
		XTVFS_TASK_AccelerateDeletionTask();
        stat = !WaitFreeSpaceTaskEnd(part_name);
        break;

    case XTVFS_IOCTL_FREE_RANGE:  /* Garbage Collection. In parameter arg - pointer to XTVFS_IOCTL_FreeRangeParams */
        stat = XtvfsIoctlFreeRange(pinode, arg, handle);
        break;

	/* print a user string */
	case XTVFS_IOCTL_PRINT:
		stat = XtvfsIoctlPrint(arg);
		break;
		
    default :
        #ifdef DEBUG
        printk("\n xtvfs_ioctl: Wrong CMD = 0x%x !!!!! ", cmd);
        #endif/* DEBUG*/

        return -ENOTTY;
    }
    #ifdef DEBUG
    printk("\n xtvfs_ioctl: stat = 0x%x", stat);
    #endif/* DEBUG*/

    if(stat)
        return -EFAULT;

	/* now flush xtvfs inode and fat to sync with stream data */
	sb = pinode->i_sb;
	err = sync_blockdev(sb->s_bdev);
#ifdef DEBUG
	if (err != 0) {
	        printk("\n" KERN_ERR "xtvfs_ioctl: sync_blockdev, err = %d !!!!!",err);
	}
#endif
   return 0;
}
