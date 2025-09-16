/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 
	Ifile interface implementation (excluding IOCTL)
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/fs.h>
#include <linux/buffer_head.h>
#include <linux/mm.h>
#include <linux/dcache.h>
#include <linux/ioctl.h>
#include <asm/uaccess.h>
#include <linux/slab.h>
#include <asm/processor.h>
#include <asm/cacheflush.h>
#include <linux/aio.h>
#include <linux/sched.h>
#include <linux/jiffies.h>
#include <linux/version.h>


/* project include files */
#include "xtvfs_ifile.h"
#include "xtvfs_iinode.h"
#include "xtvfs_cma_wrap.h"
#include "xtvfs_Isuperblock.h"
#include "bda.h"
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvfs_ioctl.h"
#define stat _stat
#include "xtvfstest.h"
#undef stat
#include "xtvhd.h"
#include "xi64ll.h"
#include "inout.h"
#include "xtvfs_xdebug.h"
#include "XtvfsProcInternal.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef XSTATUS (*XHddLowDo)(int driveno, XSECTOR lba, void *buffer, XUSHORT count);
XTVFSSTATUS XTVFS_GetMaxOffset(xtvfsFile handle, XI64* pnumbytes);
#define SECTOR_ALIGN 511
#define XTVFS_IFILE_LEVEL "\n" KERN_NOTICE
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,19)
/* generic_file_write/read is do_sync_write/read, which calls asynchrous IO and
	waits its end. */
#define generic_file_write do_sync_write
#define generic_file_read do_sync_read
#endif
/* Value of the block device sync period in thenth of a second. Meaning value of 10 => 1 second 
     Value of zero means sync block device every allocation of stream cluster */
XDEBUG_DEFINE_FILE("xtvfs_ifile.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
extern struct address_space_operations xtvfs_aops;
extern struct address_space_operations xtvfs_generic_aops;
static const XFS_SEEK_MODE s_XSeekModes[3] = {
            XFS_SEEK_MODE_SET, XFS_SEEK_MODE_CUR, XFS_SEEK_MODE_END
        };

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static struct kmem_cache *xtvfs_file_cachep;

/*****************************************************************************\
  \Functions
\*****************************************************************************/
	static int IsBdevSyncTime(void);
static ssize_t xtvfs_generic_file_write(struct file *file, const char __user *buf,
                           size_t count, loff_t *ppos);
static ssize_t xtvfs_generic_file_read(struct file *file, char __user *buf,
                           size_t count, loff_t *ppos);
static int UpdateDataFileSize(struct inode * inode, unsigned long handle);
static loff_t xtvfs_data_seek_check (struct file *pfile, loff_t offset, int origin );
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,19)
static ssize_t xtvfs_generic_file_aio_write(struct 	kiocb *iocb, 
		const struct iovec *iov, unsigned long nr_segs, loff_t pos);
#endif		
int isHugeFileAndGrowing(loff_t oldSize, loff_t newSize);
int isHugeFile(loff_t size);

/*****************************************************************************\
  \Functions body
\*****************************************************************************/
/* directory operations: read, write and llseek should not be used (this was not checked yet) */
struct file_operations xtvfs_file_operations = {
        read:
            xtvfs_read,
        write:
            xtvfs_write,
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
		ioctl:
#else
		unlocked_ioctl:
#endif
            xtvfs_ioctl,
        open:
            xtvfs_open,
        flush:
            xtvfs_flush,
        release:
            xtvfs_release,
        fsync:
            xtvfs_fsync,
        llseek:
            xtvfs_data_seek
        };

/* data file operations */
struct file_operations xtvfs_generic_file_operations = {
		read:
            xtvfs_generic_file_read,
        write:
            xtvfs_generic_file_write,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,19)
		/* for kernel version >= 2.6.19 generic_file_write/read are defined as do_sync_write/read, 
			which call asynchrous IO and wait its end. Because of this 
			aio_read/aio_write should be implemented. It opens possibility for user 
			to do async IO. Currently it is not used, so it is OK to have less debug output for it. */
        aio_read:
            generic_file_aio_read,
        aio_write:
            xtvfs_generic_file_aio_write,
#endif	
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
		ioctl:
#else
		unlocked_ioctl:
#endif
            xtvfs_ioctl,
        open:
            xtvfs_open,
        flush:
            xtvfs_flush,
        release:
            xtvfs_release,
        fsync:
            xtvfs_fsync,
		mmap:
			generic_file_mmap,
        llseek:
            xtvfs_data_seek_check
        };

/* stream file operations */
struct file_operations xtvfs_stream_file_operations = {
        read:
            xtvfs_stream_read,
        write:
            xtvfs_stream_write,
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,19)
			/* for kernel version >= 2.6.19 generic_file_write/read are defined as do_sync_write/read, 
				which call asynchrous IO and wait its end. Because of this 
				aio_read/aio_write should be implemented. It opens possibility for user 
				to do async IO. Currently it is not used, so it is OK to have less debug output for it */
        aio_read:
            generic_file_aio_read,
        aio_write:
            generic_file_aio_write,	
#endif
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
		ioctl:
#else
		unlocked_ioctl:
#endif
      		xtvfs_ioctl,
       open:
            xtvfs_open,
        flush:
            xtvfs_flush,
        release:
            xtvfs_release,
        fsync:
            xtvfs_fsync,
        llseek:
            default_llseek,
#if LINUX_VERSION_CODE > KERNEL_VERSION(2,6,37)
        fallocate:
           	xtvfs_fallocate,
#endif
       };



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
#define LOG_STREAM_FLAG 1
#define LOG_WRITE_FLAG	2


static void LogFileWriteFinish(char* func, void* pfile, size_t count, loff_t pos, 
							   unsigned long flags, unsigned long startTime)
{
	if(DoPrintIO(-1)){
		printk("\n, %s: %p, %u, %lld, %lu, %lu, %c, %c", 
			   func, pfile,  count >> 9,  pos >> 9, startTime, jiffies_to_msecs(jiffies) - startTime, 
			   flags & LOG_STREAM_FLAG?'s' : 'd', flags & LOG_WRITE_FLAG ? 'w' : 'r');
	}
}

static ssize_t xtvfs_generic_file_write(struct file *file, const char __user *buf,
                           size_t count, loff_t *ppos)
{
	ssize_t size;
	struct inode    *pinode;
    struct xtvfs_inode_info* pinfo;
	loff_t	start_pos, i_size;
	struct xtvfs_file_info*  	finfo;
	unsigned long time;
	XDEBUG_DEFINE_FUNC(xtvfs_generic_file_write);

	time = jiffies_to_msecs(jiffies); 
	start_pos = *ppos;
	finfo = (struct xtvfs_file_info*)file->private_data;
	finfo->f_request_offset_start = start_pos >>	9;
	finfo->f_request_offset_end = (start_pos + count) >>	9;

	size = generic_file_write(file, buf, count, ppos);
	XERR_GO(size >= 0);
	
	pinode = file->f_dentry->d_inode;
	pinfo = InodeGetXtvfsInfo(pinode);
	i_size = i_size_read(pinode);
	if (isHugeFileAndGrowing(pinfo->i_current_size, i_size)) {
		XDEBUG_WARNING_3(0u, " file %s, new size =  %lld,  old size =  %lld",  file->f_dentry->d_name.name, i_size,  pinfo->i_current_size);
	}
	pinfo->i_current_size = i_size;
	XERR_GO_P(size, count); 
XDEBUG_EXIT_POINT
	LogFileWriteFinish("xtvfs_generic_file_write", file, count, start_pos, LOG_WRITE_FLAG, time); 
	return size;
}

#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,19)
/* for kernel version >= 2.6.19 generic_file_write/read are defined as do_sync_write/read, 
	which call asynchrous IO and wait its end. Because of this 
	aio_read/aio_write should be implemented. It opens possibility for user 
	to do async IO. Currently it is not used, so it is OK to have less debug output for it */
ssize_t xtvfs_generic_file_aio_write(
		struct 	kiocb 		*iocb, 
		const struct iovec *iov,
        unsigned long 		nr_segs,
		loff_t pos
	)
{							   
 	ssize_t 				size;
	struct inode    		*pinode;
    struct xtvfs_inode_info* pinfo;
	struct file 			*file = iocb->ki_filp;
	XDEBUG_DEFINE_FUNC(xtvfs_generic_file_aio_write);
	
	size = generic_file_aio_write(iocb, iov, nr_segs, pos);
	XERR_GO(size >= 0);
	pinode = file->f_mapping->host;
	pinfo = InodeGetXtvfsInfo(pinode);
	pinfo->i_current_size = i_size_read(pinode);
XDEBUG_EXIT_POINT
	return size;
}
#endif		

static ssize_t xtvfs_generic_file_read(struct file *file, char __user *buf,
                           size_t count, loff_t *ppos)
{
	ssize_t size;
	loff_t start_pos, i_size ;
	struct xtvfs_file_info*  	finfo;
	unsigned long time;
	XDEBUG_DEFINE_FUNC(xtvfs_generic_file_read);
	
	time = jiffies_to_msecs(jiffies); 
	start_pos = *ppos;
	i_size = i_size_read(file->f_dentry->d_inode);
	if (start_pos > i_size) {
#ifdef DEBUG
		printk("\n" KERN_WARNING " xtvfs_generic_file_read: start_pos > inode->i_size: file size=%lld, count=%u, pos=%lld, file=0x%p!!!",
			i_size, count, start_pos, file);
#endif
		return 0;
	}

	finfo = (struct xtvfs_file_info*)file->private_data;
	finfo->f_request_offset_start = start_pos >>	9;
	finfo->f_request_offset_end = (start_pos + count) >>	9;
	
	size = generic_file_read(file, buf, count, ppos);
	if (size < 0) {
#ifdef DEBUG
		printk("\n" KERN_ERR " xtvfs_generic_file_read failed size=%d, count=%u, pos=%lld, file=0x%p!!!!!", size, count, *ppos, file);
#endif
		return size;
	}
	if (size != count) {
#ifdef DEBUG
		printk("\n" KERN_WARNING " xtvfs_generic_file_read: size=%d, count=%u, pos=%lld, file=0x%p!!!", size, count, *ppos, file);
#endif
	}
	/* check if size above warning threshold */
	if (isHugeFile(i_size)) {
		XDEBUG_WARNING_2(0u, " file %s, size is greater than threshold, = %lld",
			  file->f_dentry->d_name.name,  i_size);
	}
	/* check if reading above warning threshold */
	if (isHugeFile(*ppos)) {
		XDEBUG_WARNING_2(0u, " file %s, offset is greater than threshold, = %lld",
								  file->f_dentry->d_name.name,  *ppos);
	}
	LogFileWriteFinish("xtvfs_generic_file_read", file, count, start_pos, 0, time);
	return size;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS DoOnAllocated(
	int				driveno,	/* in, drive number */
    unsigned long	handle,		/*handle of file*/
    char**			buf,		/*in/out pointer to buffer in: to read/write, out - to the first byte after read/written*/
    XI64*			count,      /*in/out count of sectors, in: to be read/write, out - rest*/
    XI64*			offset,     /*in/out offset: in: were to/from; out: first byte after*/
    XHddLowDo		lowDo		/*in:	XHddLowRead or XHddLowWrite: function to be called for IO.*/
)
/*!<
  \Description: Do low level (partial) read or write to contiguous chunk of the file, defined by handle  
  \Parameters: see parameters list. 
  \Returns: XTVFSSTATUS
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS stat = XTVFS_SUCCEED;
    XI64		xcount, xcount0;
    XSECTOR lba;
    unsigned long sectors;
    long high;

    #ifdef DEBUG
    printk("\n DoOnAllocated:handle = %lu, count = %s 0x%p", handle, XI64ToChar(count), count);
    #endif/* DEBUG*/

    xcount0 = *count;
    while(!XI64Equal0(count)) {
        xcount = *count;
        #ifdef DEBUG
        printk("\n DoOnAllocated:xcount = %s ", XI64ToChar(&xcount));
        #endif/* DEBUG*/
		/* pdmacompletecb = &lba means "don't stop on file size till allocated size */
        stat = XTVFS_GetContiguousAllocatedBlocks(handle, offset, &xcount, &lba, (XTVFSDMACB)&lba);
        if((XTVFS_SUCCEED !=stat) || XI64Equal0(&xcount)){
            break;
		}
		XI64ShiftR(&xcount, &xcount, 9);
        XI64GetLong(&xcount, &high, &sectors);
        stat = lowDo(driveno ,lba, *buf, sectors);
		if(XTVFS_SUCCEED !=stat){
			break;
		}
        *buf += (sectors << 9);
        XI64Sub(count, count, &xcount);
        XI64Add(offset, offset, &xcount);
    }
#ifdef DEBUG
	if(!XI64Equal0(count)){
		printk("\n DoOnAllocated:handle = %lu, didn't succeeded all IO : asked for: %s", handle, XI64ToChar(&xcount0));
		printk("\n DoOnAllocated:rest: count = %s ", XI64ToChar(count));
	}
#endif
	if(!XI64Equal(count, &xcount0)){
		stat = 0; /* some IO succeeded */
	}
    return stat;
}



#ifdef VM_IO_OFF
/* In Broadcom Buffer pages have IoFlag set, which prevents Direct IO.
	Workaround: switch off the flag temporary */
/*---------------------------------------------------------------------------*/
unsigned int IoFlagOff(const char * buf,  size_t count)
/*!<
  \Description: Switch off IoFlag for buffer
  \Parameters: 
      \- buf	: in, buffer
      \- count	: in, buffer size
  \Returns: original value of IoFlag 
\*---------------------------------------------------------------------------*/ 
{
    struct mm_struct		*mm = current->mm;
    struct vm_area_struct	*vma;
    unsigned int			flag, n;
    const char*             page = buf;

    vma = find_vma(mm, buf);
    if(!vma) {
        #ifdef DEBUG
        printk("\n IoFlagOff: count = %d, buf = ox%x, vma = 0!!!!!", (int)count, buf);
        #endif /*DEBUG*/
        return 0;
    };
    flag = vma->vm_flags & VM_IO;
    if(flag) {
        vma->vm_flags &= ~VM_IO;
        #ifdef DEBUG
        printk("\n IoFlagOff: count = %d, buf = ox%x, set VM_IO flag off", (int)count, buf);
        #endif
    } else {
        return 0;
    }

    for(n = count/PAGE_SIZE; n > 1; n--) {
		page += PAGE_SIZE;
        vma = find_vma(mm, page);
        if(!vma) {
            printk("\n IoFlagOff: count = %d, buf = ox%p, page = 0x%p vma = 0!!!!!", (int)count, buf, page);
            break;
        }
        if(flag != (vma->vm_flags & VM_IO)){
            printk("\n IoFlagOff: count = %d, buf = ox%p, page = 0x%p flag = 0x%x != (vma->vm_flags & VM_IO) = 0x%x!!!!!", (int)count, buf, page, flag, (vma->vm_flags & VM_IO));
		}
        vma->vm_flags &= ~VM_IO;
    }
    return flag;
}

/*---------------------------------------------------------------------------*/
void IoFlagON(const char * buf,  size_t count)
/*!<
  \Description: Switch On IoFlag for buffer
  \Parameters: 
      \- buf	: in, buffer
      \- count	: in, buffer size
\*---------------------------------------------------------------------------*/ 
{
    struct mm_struct *	 mm = current->mm;
    struct vm_area_struct *vma;
    unsigned int           n;
    const char*                 page = buf;
    page = buf;
    for(n = count/PAGE_SIZE; n > 0; n--) {
        vma = find_vma(mm, page);
        if(!vma) {
            printk("\n IoFlagOn: count = %d, buf = ox%p, page = 0x%p vma = 0!!!!!", (int)count, buf, page);
            break;
        }
        vma->vm_flags |= VM_IO;
		page += PAGE_SIZE;
    }
}

#endif /* VM_IO_OFF*/

/*---------------------------------------------------------------------------*/
ssize_t xtvfs_stream_read (struct file * filp, char * buf, size_t count, loff_t *ppos)
/*!<
  \Description: 
	Reads count bytes from a stream file opened with O_DIRECT flag.
	Starting at position *ppos; 
	the value *ppos (which usually corresponds to the file pointer) 
	is then incremented. 
	Using generic_file_read. Fix file size.
  \Parameters: 
      \- filp	: in,	file to read
      \- buf	: out	buffer, to read to
      \- count	: in,	number of bytes to read 
      \- ppos	: In/out: in : offset to read; out: resulting offset 
  \Returns: number of read bytes
\*---------------------------------------------------------------------------*/ 
{
    ssize_t                  ret = 0;
	struct inode    		*pinode;
	unsigned long time;
	loff_t        pos = *ppos;
#ifdef VM_IO_OFF
    unsigned int             vm_io_flag;

    vm_io_flag = IoFlagOff(buf, count);
#endif/* VM_IO_OFF*/
	time = jiffies_to_msecs(jiffies); 
	pinode = filp->f_mapping->host;
	if(i_size_read(pinode) > *ppos){
		#ifdef FUSION_CONFIG_DRX780
		/* The call to flush_cache_all was added at the time to compensate for a known mips CPU issue. 
			 It turn out that the issue is compenstaed now in Storage helper (calling user space function cacheflush()).
			 So it needs to be omited. However, it is still needed for ARM cpu issue identified with the DRX780 STB.
			 So now it should be called only for DRX780 STB. See MSCQ 1067184
		 */
    	flush_cache_all();  
		#endif
	    ret = generic_file_read(filp, buf, count, ppos);
	}
#ifdef VM_IO_OFF
    if(vm_io_flag){
        IoFlagON(buf, count);
	}
#endif/* VM_IO_OFF*/

#ifdef DEBUG
    printk("\n xtvfs_stream_read: count = %d, *ppos = %lld, ret = %d",
           (int)count, *ppos, (int)ret);
#endif/* DEBUG*/
	LogFileWriteFinish("xtvfs_stream_read", filp, count, pos, LOG_STREAM_FLAG, time); 
    return ret;
}

/*---------------------------------------------------------------------------*/
static int XtvfsIoCheckParams(
				struct file			 *pfile,
				unsigned long		 *handle, 
				struct address_space **mapping,
				struct inode		 **inode
				)
/*!<
  \Description: check parameters for IO
  \Parameters: 
      \- pfile	: in  : file 
      \- handle : out : file handle
      \- mapping: out :	address space
      \- inode	: out : file inode
  \Returns: 
	0 on success, error code on failure
\*---------------------------------------------------------------------------*/
{
	*handle = FileGetHandle(pfile);
	if(INVALID_HANDLE == *handle){
		printk("\n XtvfsIoCheckParams: FileGetHandle failed, pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    if(!pfile->f_dentry) {
        printk("\n XtvfsIoCheckParams: pfile->f_dentry = 0 , pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    if(!pfile->f_dentry->d_inode) {
        printk("\n XtvfsIoCheckParams: pfile->f_dentry->d_inode = 0 , pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    *mapping = pfile->f_dentry->d_inode->i_mapping;
    if(!*mapping) {
        printk("\n XtvfsIoCheckParams: mapping = 0 , pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    *inode = (*mapping)->host;
    if(!*inode) {
        printk("\n XtvfsIoCheckParams: inode = 0 , pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
	return 0;
}

/*---------------------------------------------------------------------------*/
ssize_t xtvfs_read (struct file * pfile, char * buf,  size_t count,loff_t * offset)
/*!<
  \Description: 
	Reads count bytes from a data or stream file opened without O_DIRECT flag.
	Starting at position *offset; 
	the value *offset (which usually corresponds to the file pointer) 
	is then incremented. 
  \Parameters: 
      \- filp	: in,	file to read
      \- buf	: out	buffer, to read to
      \- count	: in,	number of bytes to read 
      \- offset : In/out: in : offset to read; out: resulting offset 
  \Returns: Number of read bytes.
\*---------------------------------------------------------------------------*/ 
{
    long						high;
    unsigned long				count1;
    unsigned long				handle;
    size_t						m, mm;
    XTVFSSTATUS					stat;
    char						*llbuf, *lbuf;
    XI64						xoffset, xcount;
    XI64						new_offset;
    struct address_space *		mapping ;
    struct inode	*			inode ;
    struct xtvfs_inode_info*	pinfo;
	int							ret, driveno = -1;
	XDEBUG_DEFINE_FUNC(xtvfs_read);

	m = 0;
	ret = XtvfsIoCheckParams(pfile, &handle, &mapping, &inode);
	if(0 != ret){
		printk("\n xtvfs_read: XtvfsIoCheckParams failed, pfile = 0x%p !!!!!", pfile);
		return 0;
	}
    pinfo = InodeGetXtvfsInfo(inode);
    if(NULL == pinfo) {
        printk("\n xtvfs_read: pinfo = 0x%p !!!!!", pinfo);
        return 0;
    }
	if(pfile->f_mapping && pfile->f_mapping->host){
		driveno = BDAGetIndexBySb(pfile->f_mapping->host->i_sb);
	}
	if(driveno < 0){
		printk("\n xtvfs_read: Superblock not found, pfile = %p !!!!!", pfile);
		return 0;
	}
	lbuf = (char*) kmalloc(count, GFP_USER);
    if(NULL == lbuf) {
        printk("\n xtvfs_read: kmalloc failed");
        return -ENOMEM;
    }
    llbuf = lbuf;
#ifdef DEBUG
    printk("\n xtvfs_read: count = %d, handle = %lu, offset = %lld, i_bstream = %d",
           (int)count, handle, *offset, pinfo->i_bstream);
#endif/* DEBUG*/

    loff_t2XI64(&xoffset, offset);
    if(pinfo->i_bstream) {
        XI64SetLong(&xcount, 0, (unsigned long)count);
        #ifdef DEBUG
        printk("\n xtvfs_read: xcount = %s 0x%p",XI64ToChar( &xcount), &xcount);
        printk("\n xtvfs_read: xoffset = %s 0x%p",XI64ToChar( &xoffset), &xoffset);
        #endif/* DEBUG*/
        stat = DoOnAllocated(driveno, handle, &lbuf, &xcount, &xoffset, XHddLowRead);
        if(XTVFS_SUCCEED == stat) {
            XI64GetLong(&xcount, &high, &count1);
            m = count - count1;
        } else {
            XDEBUG_LOW_REPORT_1(0U,"DoOnAllocated failed, stat = 0x%x", stat);
            m = 0;
        }
    } else {	/* data file */
        stat = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_SET, &new_offset);
        m = XTVFS_Read(handle, lbuf, count);
    }
    if(m) {
        mm = copy_to_user(buf, llbuf, m);
        if(mm != 0){
            printk("\n xtvfs_read: copy_to_user return mm = %u!= 0, m = %u !!!!!", mm, m);
		}
    } else {
        stat = XTVFS_GetLastError();
        #ifdef DEBUG
        printk("\n xtvfs_read: XTVFS_Read failed, stat = 0x%x", stat);
        #endif/* DEBUG*/
    }
    kfree(llbuf);
    pfile->f_pos = *offset += m;
    #ifdef DEBUG
    printk("\n xtvfs_read:  m = %d",  m);
    #endif/* DEBUG*/
    return m;
}

struct xtvfs_file_info* FInfoRequestSet(struct file *file, loff_t offsetStart, loff_t offsetEnd)
{
	struct xtvfs_file_info* finfo;
	XDEBUG_DEFINE_FUNC(FInfoRequestSet);
	finfo = (struct xtvfs_file_info*)file->private_data;
	XERR_GO(finfo);
	finfo->f_request_offset_start = offsetStart >>  9;
	finfo->f_request_offset_end = offsetEnd >>  9;
	XDEBUG_HIGH_REPORT_2(0U,"start = %lu, end=%lu",
		finfo->f_request_offset_start, finfo->f_request_offset_end);
	XDEBUG_EXIT_POINT
	return finfo;
}

#if LINUX_VERSION_CODE > KERNEL_VERSION(2,6,37)
/*
 * The default operation (i.e., mode is zero) allocates and initializes to zero
 * the disk space within the range specified by offset and len.  The file size
 * (as reported by stat(2)) will be changed if offset+len is greater than the file size.
 *
 * Really we allocate multiple of 2 clusters and not initialize them.
 *
 * Not implemented:
 * Specifying the FALLOC_FL_PUNCH_HOLE flag in mode deallocates space (i.e.,
 * creates a hole) in the byte range starting at offset  and  continuing  for  len  bytes.
 * Within  the  specified  range, whole file system blocks are removed from the file.
 */
#undef FNAME_
#define FNAME_ "xtvfs_fallocate"
#undef FTIME_
#define FTIME_ xtvfs_fallocate_Time_
long xtvfs_fallocate(struct file *file, int mode, loff_t offset, loff_t len)
{
	unsigned long 	handle, FTIME_ = 0;
	loff_t			requested_file_size = offset + len;	/* max requested offset of the preallocated region */
    long			iblock, err = 0;	  /* returned error code, 0 means OK */
	PC_FILE *		pfile;
    struct inode	*inode ;
    int 			ret, ppartno = -1;
    struct address_space *mapping ;
	XTVFSSTATUS 	status;
	struct xtvfs_file_info* finfo;

	XDEBUG_DEFINE_FUNC(xtvfs_fallocate);

	XERR_CHECK_RAISE_P(mode, 0, err, -EOPNOTSUPP);
	ret = XtvfsIoCheckParams(file, &handle, &mapping, &inode);
	XERR_CHECK_RAISE_P(ret, 0, err, -EBADF);
	XJMP_GO(requested_file_size > i_size_read(inode));
	CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"xtvfs_fallocate")

	finfo = FInfoRequestSet(file, offset, requested_file_size);
	XERR_CHECK_RAISE(finfo, err, -EFAULT);

	iblock = (long)((requested_file_size - inode->i_sb->s_blocksize) >> inode->i_blkbits); /* We need the block, ending on  requested_file_size - 1*/
	XDEBUG_LOW_REPORT_6(0u,"handle = %lu  offset=%lld, len=%lld, inode =0x%p, requested_file_size = %lld, iblock=%ld",
				handle, offset, len, inode, requested_file_size, iblock);
	err = xtvfs_get_file_block(file, iblock, 0, 1);
	XERR_GO_P(err, 0);
	i_size_write(inode, requested_file_size);
	In(ppartno);
	/* We do allocation by 2 clusters, if used less then 1, we should free
	 * the last cluster on file close. It is done according to preallocate flag.
	 * There could be race condition, if somebody changes size simultaneously with us
	 * but currently it doesn't happen
	 */
	XtvfsUpdatePreallocateFlag(file, requested_file_size);
	Out(ppartno,FNAME_,  FTIME_);
	
XDEBUG_EXIT_POINT
 	return err;
}

#endif //LINUX_VERSION_CODE > KERNEL_VERSION(2,6,37)

/*---------------------------------------------------------------------------*/
long StreamWrite(int driveno, unsigned long handle, char *buf, size_t count, loff_t *offset)
/*!<
  \Description: 
	Writes count bytes from a stream file opened without O_DIRECT flag.
	Starting at position *offset; 
	the value *offset (which usually corresponds to the file pointer) 
	is then incremented. 
  \Parameters: 
      \- handle : in, file to write
      \- buf	: in: buffer, to write from
      \- count	: in, number of bytes to write 
      \- offset : In/out: in : offset to write; out: resulting offset 
  \Returns: Number of written bytes.
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS		stat;
    XI64			xoffset, xcount, size, xget;
    XI64			xone_cluster_size;
    long			high, m;
    XSECTOR         lba;
    unsigned long   requested, sectors, count1;

	stat = XTVFS_SUCCEED;
	m = 0;
    stat = XTVFS_GetSize(handle, &size);
    XI64SetLong(&xcount, 0, (unsigned long)count);
    #ifdef DEBUG
    printk("\n StreamWrite: xcount = %s 0x%p",XI64ToChar( &xcount), &xcount);
    #endif/* DEBUG*/
    loff_t2XI64(&xoffset, offset);
    #ifdef DEBUG
    printk("\n StreamWrite: xoffset = %s 0x%p",XI64ToChar( &xoffset),  &xoffset);
    #endif/* DEBUG*/
    /* try to write in allocated file */
    if( !XI64GE(&xoffset, &size)) {
        stat = DoOnAllocated(driveno, handle, &buf, &xcount, &xoffset, XHddLowWrite);
        if(XTVFS_SUCCEED == stat) {
            XI64GetLong(&xcount, &high, &count1);
            m = count - count1;
        } else {
            printk("\n StreamWrite: DoOnAllocated failed !!!");
        }
    }
	/* allocate and write */
    if(stat == XTVFS_SUCCEED) {
        if(!XI64Equal0(&xcount)) {
            /* allocate and write */
            XI64SetLong (&xone_cluster_size, 0, 512*g_StreamAllocationUnit);
            if(!XI64GE(&xcount, &xone_cluster_size))
                xget = xone_cluster_size;
            else
                xget = xcount;
            stat = XTVFS_GetFreeContiguousBlocks(handle, &xget, &lba, 0);
            if(stat == XTVFS_SUCCEED) {
                XI64GetLong(&xcount, &high, &requested);
                sectors =  requested >> 9;
                stat = XHddLowWrite(driveno, lba, buf, sectors);
                if(stat == XTVFS_SUCCEED) {
                    m += requested;
                } else {
                    printk("\n StreamWrite: XHddLowWrite failed lba = "XSECTOR_FORMAT_STRING", buf = 0x%p, sectors = %lu!!!",
                           lba, buf, sectors);
                }
                XI64Add(&xoffset, &xoffset, &xcount);
				if(!XI64Equal(&xget, &xcount)){
					stat = XTVFS_SetSize(handle, &xoffset);
				}
            }
        }
    }
    XI642loff_t(offset, &xoffset);
    #ifdef DEBUG
    printk("\n StreamWrite:xoffset  = %s offset = %d",XI64ToChar( &xoffset), (int)offset);
    #endif/* DEBUG*/
    return m;
}

/*---------------------------------------------------------------------------*/
ssize_t xtvfs_stream_write(struct file* pfile, const char* buf, size_t count, loff_t* offset)
/*!<
  \Description: 
	Writes count bytes into a stream file opened with O_DIRECT flag,
	starting at position *offset; 
	the value *offset (which usually corresponds to the file pointer) 
	is then incremented. 
	Fix file size.
	\Implementation: use generic_file_write. It will ask adress_space, where to write on disk.
  \Parameters: 
      \- pfile	: in,	file to write
      \- buf	: in:	buffer, to write from
      \- count	: in,	number of bytes to write 
      \- offset : In/out: in : offset to write; out: resulting offset 
  \Returns: Number of written bytes
\*---------------------------------------------------------------------------*/ 
{
    struct address_space *   mapping ;
    struct inode	*          inode;
    unsigned long            handle ;
    unsigned long            old_allocated_blocks;	
	unsigned short ftime ; 
	unsigned short fdate ; 
    ssize_t                  ret;
    loff_t                   size;
	struct super_block * sb;
	int err;
	int isAllocationSizeChanged = 0;
    /* for old version, when i_size is actual size
      XI64	                   xminoffset;
      loff_t                   minoffset, size;
    */
	unsigned long time;
    #ifdef VM_IO_OFF
    unsigned int             vm_io_flag;
    #endif/* VM_IO_OFF*/

	time = jiffies_to_msecs(jiffies); 
    #ifdef DEBUG
    printk("\n xtvfs_stream_write: count = %d, offset = %llu ", count, *offset);
    #endif/* DEBUG*/

	ret = XtvfsIoCheckParams(pfile, &handle, &mapping, &inode);
	if(0 != ret){
		printk("\n xtvfs_stream_write: XtvfsIoCheckParams failed, pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    if(!inode->i_sb) {
        printk("\n xtvfs_stream_write: inode->i_sb = 0 !!!!!");
        return -EFAULT;
    }

    size = i_size_read(inode);
    if (!access_ok(VERIFY_READ, buf, count)){
#ifdef DEBUG
        printk("\n xtvfs_stream_write: access is not ok, buf = 0x%p !!!!!", buf);
#endif
        return -EFAULT;
	}
    if(!current->mm) {
        printk("\n xtvfs_stream_write: current->mm = 0 !!!!!\n");
        return -EFAULT;
    }
    #ifdef VM_IO_OFF
    vm_io_flag = IoFlagOff(buf, count);
    #endif /* VM_IO_OFF*/

#ifdef FUSION_CONFIG_DRX780
	/* The call to flush_cache_all was added at the time to compensate for a known mips CPU issue. 
	     It turn out that the issue is compenstaed now in Storage helper (calling user space function cacheflush()).
	     So it needs to be omited. However, it is still needed for ARM cpu issue identified with the DRX780 STB.
	     So now it should be called only for DRX780 STB. See MSCQ 1067184
	 */
	flush_cache_all();
#endif

#ifdef DEBUG
   printk("\n xtvfs_stream_write: before generic_file_write");
#endif
    ret = generic_file_write(pfile, buf, count, offset);
#ifdef DEBUG
   printk("\n xtvfs_stream_write: after generic_file_write");
#endif
    #ifdef VM_IO_OFF
    if(vm_io_flag)
        IoFlagON(buf, count);
    #endif/* VM_IO_OFF*/
    /* for new version, when i_size is max offset */
#ifdef DEBUG
   printk("\n xtvfs_stream_write: *offset = %lld, inode->i_size = %llu", *offset, i_size_read(inode));
#endif/* DEBUG*/

	XtvfsInodeLock(inode);
	GetModificationTime(handle, &ftime, &fdate);
	inode->i_mtime.tv_sec = TranslateDosDate2Unix(ftime,fdate) ; 
	XtvfsInodeUnLock(inode);

    if(*offset > size )  
	{
#ifdef DEBUG
		printk("\n xtvfs_stream_write: setting size");
#endif
		XtvfsInodeLock(inode);
        i_size_write(inode, *offset);
		old_allocated_blocks = inode->i_blocks;
		inode->i_blocks = GetAllocatedBlocksByHandle(handle);
		/* 
		if we simultaneously allocated and GCed 2 clusters, 
		isAllocationSizeChanged = 0 and we will not call sync_blockdev.
		It could be so rarely, so it is not a problem
		*/
		isAllocationSizeChanged = (inode->i_blocks != old_allocated_blocks);
		XtvfsInodeUnLock(inode);
		XtvfsUpdatePreallocateFlag(pfile, *offset);
	}
    #ifdef XTVFS_FULL_DEBUG
    printk("\n xtvfs_stream_write: ret = %d", ret);
    #endif/* DEBUG*/
	/* now flush xtvfs inode and fat to sync with stream data */
	sb = inode->i_sb;
	/* sync block device according to time (BdevSyncPeriodGet() !=0) or according to allocation (BdevSyncPeriodGet() ==0) . */
	if ((BdevSyncPeriodGet() && IsBdevSyncTime()) || (!BdevSyncPeriodGet() && isAllocationSizeChanged)) {
		err = sync_blockdev(sb->s_bdev);
#ifdef DEBUG
		if (err != 0) {
				printk("\n" KERN_ERR "xtvfs_stream_write: sync_blockdev, ret = %d !!!!!",err);
		}
#endif
	}
 	LogFileWriteFinish("xtvfs_stream_write", pfile, count, *offset, LOG_WRITE_FLAG | LOG_STREAM_FLAG, time); 
    return ret;
}

/*---------------------------------------------------------------------------*/
ssize_t xtvfs_write(struct file * pfile, const char * buf,  size_t count,loff_t * offset)
/*!<
  \Description: 
	Writes count bytes into a file opened without O_DIRECT flag, starting at position *offset; 
	the value *offset (which usually corresponds to the file pointer) 
	is then incremented. 
  \Parameters: 
      \- pfile :in, file to write
      \- buf :in: buffer, to write from
      \- count :in, number of bytes to write 
      \- offset :In/out: in : offset to write; out: resulting offset 
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	int						ret, driveno = -1;
    unsigned long			handle ;
    size_t					m;
    char*					lbuf;
    XTVFSSTATUS				stat = 0;
    XI64					size;
    struct address_space *   mapping ;
    struct inode	*        inode ;
    struct xtvfs_inode_info* pinfo ;
	unsigned short 			ftime ; 
	unsigned short 			fdate ; 
	loff_t 					i_size;

    #ifdef DEBUG
    printk("\n xtvfs_write: count = %d, offset = %d ", count,  (int)*offset);
    #endif/* DEBUG*/
	ret = XtvfsIoCheckParams(pfile, &handle, &mapping, &inode);
	if(0 != ret){
		printk("\n xtvfs_write: XtvfsIoCheckParams failed, pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    pinfo = InodeGetXtvfsInfo(inode);
	if(0 == pinfo){
		printk("\n xtvfs_write: pinfo = 0, pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
	if(pfile->f_mapping && pfile->f_mapping->host){
		driveno = BDAGetIndexBySb(pfile->f_mapping->host->i_sb);
	}
	if(driveno < 0){
		printk("\n xtvfs_write: Superblock not found, pfile = %p !!!!!", pfile);
		return 0;
	}

	lbuf = (char*) kmalloc(count, GFP_USER);
    if(!lbuf) {
        printk("\n xtvfs_write: kmalloc failed");
        return -ENOMEM;
    }
    m = copy_from_user(lbuf, buf, count);
    if(m != 0) {
        printk("\n xtvfs_write:copy_from_user return m = %u != 0,   count = %u", m, count);
    }
	i_size = i_size_read(inode);
    if(pinfo->i_bstream) { /* strange case, stream opened without O_DIRECT flag */
        m = StreamWrite(driveno, handle, lbuf, count, offset);
        /* new version, i_size is max. offset. In future should be common with data file */
		GetModificationTime(handle, &ftime, &fdate);

        XtvfsInodeLock(inode);
		inode->i_mtime.tv_sec = TranslateDosDate2Unix(ftime,fdate) ; 
        if(*offset > i_size) {
            i_size_write(inode, *offset);
			inode->i_blocks = GetAllocatedBlocksByHandle(handle);
        }
        XtvfsInodeUnLock(inode);
    } else {	/* pinfo->i_bstream */
		loff_t2XI64(&size, offset);
#ifdef DEBUG
		printk("Before Write  : modification time is : %u \n", TranslateDosDate2Unix(ftime,fdate));
		printk("Before Write  : time from XTVFS is ftime = %d, fdate = %d \n",ftime,fdate); 
#endif
        stat = XTVFS_Seek(handle, &size, XFS_SEEK_MODE_SET, &size);
        m = XTVFS_Write(handle, lbuf, count, -1);
        *offset += m;
		GetModificationTime(handle, &ftime, &fdate);
#ifdef DEBUG
		printk("After Write  : modification time is : %u \n", TranslateDosDate2Unix(ftime,fdate));
		printk("After Write  : time from XTVFS is ftime = %d, fdate = %d \n",ftime,fdate); 
#endif
        XtvfsInodeLock(inode);
		inode->i_mtime.tv_sec = TranslateDosDate2Unix(ftime,fdate) ; 
        if(*offset > i_size) {
            i_size_write(inode, *offset);
			inode->i_blocks = GetAllocatedBlocksByHandle(handle);
        }
        XtvfsInodeUnLock(inode);
    }
    kfree(lbuf);
    mark_inode_dirty(inode);
    #ifdef DEBUG
    printk("\n xtvfs_write: size = %d, m = %d, offset = %lld", (int)i_size_read(inode), m, *offset);
    #endif/* DEBUG*/
    return m;
}

int xtvfs_open (struct inode * pinode,  struct file* pfile )
/*!<
  \Description: 
	Opens a file and saves its handle in pfile->private_data.
  \Parameters: 
      \- pinode : in, file to open inode
      \- pfile	: in, file to open
  \Returns: 0 on success -error code on error
\*---------------------------------------------------------------------------*/ 
{
    xtvfsFile handle;
    struct dentry * 		pdentry;
    char 					name[EMAXPATH] = "\\";
    int						n = EMAXPATH - 2;
    XTVFSSTATUS				stat;
    xtvfsMode				mode = 0;
    struct xtvfs_file_info *finfo;
    struct xtvfs_inode_info* pinfo;
	XI64					max_offset;
	loff_t 					i_size;

	XDEBUG_DEFINE_FUNC(xtvfs_open);

    pdentry = pfile->f_dentry;
    #ifdef DEBUG
    printk("\n xtvfs_open: name = %s", pdentry->d_name.name);
    #endif/* DEBUG*/
    n = NameFromDentry(pdentry, &name[0], EMAXPATH -1);
    if(!n)
        return -EFAULT;
    if(FileIsStream(pdentry)) {
        mode = XFS_MODE_VFS;
		if(!(pfile->f_flags & O_TRUNC)){
			mode |= XFS_MODE_LOOPING;
		}
/*check that it is O_DIRECT*/
        if(!(pfile->f_flags & O_DIRECT)) {
#ifdef DEBUG
            printk("\n xtvfs_open: stream file %s was not O_DIRECT, make it O_DIRECT", pdentry->d_name.name);
            printk(" f_flags = 0x%x O_DIRECT = 0x%x !!!!!\n",pfile->f_flags, O_DIRECT);
#endif/* DEBUG*/
            pfile->f_flags |= O_DIRECT;
        }
        pfile->f_op = &xtvfs_stream_file_operations;
        if(pfile->f_mapping)
            pfile->f_mapping->a_ops = &xtvfs_aops;
        else
            printk("\nxtvfs_create :pfile->f_mapping  = 0");
    }
    else {
		/* data file */
		if(pfile->f_flags & O_TRUNC){
			NewCluster_FindRemoveAll(pinode);
		}
		if (!(pfile->f_flags & O_NOCTTY)) {
			pfile->f_op = &xtvfs_generic_file_operations;
			if(pfile->f_mapping)
				pfile->f_mapping->a_ops = &xtvfs_generic_aops;
			else 
				printk("\n" KERN_ERR " xtvfs_open :pfile->f_mapping  = 0");
		}
    }
    if(pfile->f_mode & FMODE_WRITE) {
        if(pfile->f_mode & FMODE_READ)
            mode |= XFS_MODE_RDWR;
        else
            mode |= XFS_MODE_WR_ONLY;
    } else {
        if(pfile->f_mode & FMODE_READ)
            mode |= XFS_MODE_RD_ONLY;
        else {
            printk("\n" KERN_ERR "\n xtvfs_open: No read, no write !!! ");
            return -EFAULT;
        }
    }
    if(pfile->f_flags & O_TRUNC){
		mode |= XFS_MODE_TRUNCATE;
	}
    stat = XFS_Open(&name[0], mode, 0, &handle);
    #ifdef DEBUG
    printk("\n xtvfs_open: name = %s, stat = 0x%x, handle = %d, mode = 0x%lx, filp = 0x%p", name, stat, handle, mode, pfile);
    #endif/* DEBUG*/
    if(stat)
        return -EFAULT;
	n = XtvfsInodeCount(handle);
	if(n < 2){	/* update file size on 1st open*/
		stat = XTVFS_GetMaxOffset(handle, &max_offset);
		if(!stat){
			XI642loff_t(&i_size, &max_offset);
       		XtvfsInodeLock(pinode);
			i_size_write(pinode, i_size);
       		XtvfsInodeUnLock(pinode);
#ifdef DEBUG
			printk("\n xtvfs_open: n = %d,max_offset = %lld ", n, i_size);
#endif
		}
	}
    pfile->private_data = kmem_cache_alloc(xtvfs_file_cachep, GFP_KERNEL);
    finfo = (struct xtvfs_file_info *)pfile->private_data;
    finfo->f_handle = handle;
    finfo->f_offset_start = 0;
    finfo->f_offset_end = 0;
    finfo->f_lba_start = 0;
    finfo->f_request_offset_start = 0;
    finfo->f_request_offset_end = 0;
    pinfo = InodeGetXtvfsInfo(pinode);
    if(NULL == pinfo) {
        printk("\n xtvfs_open: pinfo = 0x%p !!!!!", pinfo);
        return 0;
    }
    InodeAddFile(pinode, pfile);
    pinfo->i_bstream = !!(mode & XFS_MODE_VFS);
#ifdef DEBUG
    printk("\n xtvfs_open: pinfo->i_bstream = %d ", pinfo->i_bstream);
#endif
#ifdef DEBUG_NEW_BUF
    printk("\n" KERN_ERR "xtvfs_open: inode=0x%p, name=%s",pinode, pdentry->d_name.name);
	NewCluster_Print(pinode);
#endif
	/* check if openning data file with size above warning threshold */
	if (!pinfo->i_bstream && isHugeFile(i_size_read(pinode))) {
		XDEBUG_WARNING_2(0u, "name = %s,  file size is greater than threshold, = %lld", pdentry->d_name.name, i_size_read(pinode));
	}

    return 0;
}

/*---------------------------------------------------------------------------*/
int xtvfs_flush (struct file * pfile
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,18)
				 ,  fl_owner_t id
#endif
)
/*!<
  \Description: 
	Called when a reference to an open file is closed-that is, 
	when the f_count field of the file object is decremented.
  \Parameters: 
      \- pfile :in: file to close 
	  \- id    :in: file owner id - in versions after 2.6.18
  \Returns: 0 on success, -errno on error
\*---------------------------------------------------------------------------*/ 
{
    XTVFSSTATUS stat;
    unsigned long handle;
	int ret;

	handle = FileGetHandle(pfile);
	if(INVALID_HANDLE == handle){
		printk("\n xtvfs_flush: FileGetHandle failed, pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    if(pfile->f_mode & FMODE_WRITE) {
		ret = UpdateDataFileSize(pfile->f_dentry->d_inode, handle);
        stat = XTVFS_Flush(handle);
		if(ret){
			return ret;
		}
        if(stat){
            return -EFAULT;
    }
    }
    return 0;
}

/*---------------------------------------------------------------------------*/
int xtvfs_release (struct inode * inode, struct file * pfile)
/*!<
  \Description: 
	Releases the file object. Called when the last reference to an open file 
	is closed-that is, when the f_count field of the file object becomes 0. 
  \Parameters: 
      \- inode : in, file to release inode, currently isn't used
      \- pfile : in, file to release
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
    unsigned long handle, blocks;
    XTVFSSTATUS stat;
	int ret;

	handle = FileGetHandle(pfile);
	if(INVALID_HANDLE == handle){
		printk("\n xtvfs_release: FileGetHandle failed, pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    if(pfile->f_mode & FMODE_WRITE) {
		ret = UpdateDataFileSize(pfile->f_dentry->d_inode, handle);
		if(ret){
			return ret;
		}
	}
    stat = XTVFS_CloseEx(handle, &blocks);
	inode->i_blocks = blocks;
    InodeDeleteFile(inode, pfile);
    kmem_cache_free(xtvfs_file_cachep, pfile->private_data);

#ifdef  DEBUG
	printk("\n xtvfs_release: handle = %lu, filp = 0x%p, stat = 0x%x", handle, pfile, stat);
#endif

    if(stat)
        return -EFAULT;
    return 0;
}

#undef FNAME_
#define FNAME_ "XTVFS_InodeWrite"
#undef FTIME_
#define FTIME_ XTVFS_InodeWrite_Time_
static int UpdateDataFileSize(struct inode * inode, unsigned long handle)
{
	unsigned long FTIME_;
	int ret = 0;
	struct xtvfs_inode_info*	pinfo;
	PC_FILE* 					pcfile;
	int       					ppartno;
	XI64						xsize;
	XTVFSSTATUS                 status;
	loff_t					    i_size;
	
	pinfo = InodeGetXtvfsInfo(inode);
	if(!pinfo->i_bstream){
		ppartno = BDAGetIndexBySb(inode->i_sb);
		pcfile = pc_fd2file(handle, PO_WRONLY|PO_RDWR);
		assert(pcfile);
		i_size = i_size_read(inode);	
		loff_t2XI64(&xsize, &i_size);
		In(ppartno)
		SetFsize(pcfile->pobj, &xsize);
		Out(ppartno, FNAME_, FTIME_);
	}
	return ret;
}

/*---------------------------------------------------------------------------*/
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,35)
	int xtvfs_fsync (struct file * pfile, struct dentry* dentry, int datasync)
#elif LINUX_VERSION_CODE < KERNEL_VERSION(3,1,0)
 	int xtvfs_fsync (struct file * pfile, int datasync)
#else
	int xtvfs_fsync (struct file * pfile, loff_t start, loff_t end, int datasync) 				 
#endif
/*!<
  \Description: 
	Writes all cached data of the file to disk.
	If datasync = 1, only file data should be flushed.  
  \Parameters: 
      \- file	: in, file to sync
      \- dentry	: in, file name
      \- datasync : 
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
    unsigned long handle;
    XTVFSSTATUS status;
	struct inode * inode = pfile->f_dentry->d_inode;
	struct super_block * sb;
	int ret = 0;
	XDEBUG_DEFINE_FUNC(FInfoRequestSet);

	XJMP_GO(pfile->f_mode & FMODE_WRITE);

	XDEBUG_APIENTER_1(0U,"filp=0x%p",pfile); 
    handle = FileGetHandle(pfile);

	XERR_CHECK_RAISE(INVALID_HANDLE != handle, ret, -EBADF);
	ret = UpdateDataFileSize(inode, handle);

    status = XTVFS_Flush(handle);
	XERR_CHECK_RAISE(!(status || ret), ret, -EIO);
#if LINUX_VERSION_CODE >= KERNEL_VERSION(2,6,35)
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,1,0)
	ret = generic_file_fsync(pfile, datasync);
#else
	ret = generic_file_fsync(pfile, start, end, datasync); 
#endif						
#endif
	sb = inode->i_sb;
	ret = sync_blockdev(sb->s_bdev);
	XERR_GO_P(ret,0);
XDEBUG_EXIT_POINT
	return ret;
}

/*---------------------------------------------------------------------------*/
int xtvfs_data_seek_ex (struct file *pfile, loff_t offset, int origin, loff_t*  pres_offset)
/*!<
  \Description: seek data and stream file 
  \Parameters: 
      \- pfile		: in
      \- offset		: in
      \- origin		: in
      \- pres_offset: out
  \Returns: 0 on success, error code on error
\*---------------------------------------------------------------------------*/ 
{
    loff_t        res;
    XI64          xoffset, xres;
    XTVFSSTATUS   stat;
    xtvfsFile	 handle;

    if((origin > 2) || (origin < 0)) {
        printk("\n xtvfs_data_seek_ex: origin = %d  !!!!!", origin);
        return -EFAULT;
    }
	handle = FileGetHandle(pfile);
	if(INVALID_HANDLE == handle){
		printk("\n xtvfs_data_seek_ex: FileGetHandle failed, pfile = 0x%p !!!!!", pfile);
        return -EFAULT;
    }
    loff_t2XI64(&xoffset, &offset);
    stat = XTVFS_Seek(handle, &xoffset, s_XSeekModes[origin], &xres);
    #ifdef DEBUG
    printk("\n xtvfs_data_seek:xoffset = %s  ", XI64ToChar(&xoffset));
    printk(":xres = %s  ", XI64ToChar(&xres));
    if(stat)
        printk("\n xtvfs_data_seek: stat = 0x%x", stat);
    #endif/* DEBUG*/
    XI642loff_t(&res, &xres);
    pfile->f_pos = res;
    *pres_offset = res;
    return stat;
}

/*---------------------------------------------------------------------------*/
int xtvfs_stream_seek_ex (struct file *file, loff_t offset, int origin, loff_t* pres_offset  )
/*!<
  \Description: seek stream file (like data + offset alignment check)
  \Parameters: 
      \- pfile		: in
      \- offset		: in
      \- origin		: in
      \- pres_offset: out
  \Returns: 0 on success, error code on error
\*---------------------------------------------------------------------------*/ 
{
    int           res = 0;

    if(offset & SECTOR_ALIGN) {
        *pres_offset = file->f_pos;
        res    = XTVFS_E_ARGUMENT;
    } else {
        res = xtvfs_data_seek_ex (file, offset, origin, pres_offset);
    }
    #ifdef DEBUG
    printk("\n xtvfs_stream_seek_ex: res = %d current = %lld,size = %lld, offset = %lld" ,
           res, file->f_pos, i_size_read(file->f_dentry->d_inode), offset);
    #endif/* DEBUG*/
    return res;
}

/*---------------------------------------------------------------------------*/
loff_t xtvfs_stream_seek (struct file *pfile, loff_t offset, int origin )
/*!<
  \Description: seek stream file
  \Parameters: 
      \- pfile : 
      \- offset : 
      \- origin : 
  \Returns: resulting offset
\*---------------------------------------------------------------------------*/ 
{
    loff_t res;
    xtvfs_stream_seek_ex (pfile, offset, origin, &res);
    return res;
}

/*---------------------------------------------------------------------------*/
loff_t xtvfs_data_seek (struct file *pfile, loff_t offset, int origin )
/*!<
  \Description: seek data file
  \Parameters: 
      \- pfile : 
      \- offset : 
      \- origin : 
  \Returns: resulting offset
\*---------------------------------------------------------------------------*/ 
{
    loff_t res;
    xtvfs_data_seek_ex (pfile, offset, origin, &res);
    return res;
}
/*---------------------------------------------------------------------------*/
static loff_t xtvfs_data_seek_check (struct file *pfile, loff_t offset, int origin )
/*!<
  \Description: seek data file
  \Parameters: 
      \- pfile : 
      \- offset : 
      \- origin : 
  \Returns: resulting offset
\*---------------------------------------------------------------------------*/ 
{
    loff_t res, i_size;

	XDEBUG_DEFINE_FUNC(xtvfs_data_seek_check);

	i_size = i_size_read(pfile->f_dentry->d_inode);
	/* check if reading above warning thrushold */
	if (isHugeFile(i_size)) {
		XDEBUG_WARNING_2(0u, "name = %s,  file size is greater than thrushold, = %lld", 
						pfile->f_dentry->d_name.name, i_size);
	}
	if (origin == SEEK_CUR) {
		res = offset + pfile->f_pos;
	}
	else if (origin == SEEK_END) {
		res = i_size + offset;
	}
	else {
		res = offset;
	}
	
	if (isHugeFileAndGrowing(i_size, res)) {
		XDEBUG_WARNING_3(0u, " file %s, offset =  %lld,  size =  %lld",
			  pfile->f_dentry->d_name.name, res, i_size);
	}
    pfile->f_pos = res;
    return res;
}

/*---------------------------------------------------------------------------*/
int FileGetCurrentOffsetRange(struct file *pfile, unsigned long *poffsetStart, unsigned long *poffsetEnd)
/*!<
  \Description: Get Current Offset Range from private pfile info
  \Parameters: 
      \- pfile			: in  : where from to take info
      \- poffsetStart	: out : offset of the beginning of current contigues block
      \- poffsetEnd		: out :	offset of the end of current contigues block
  \Returns: 0 on success, 1 on failure
\*---------------------------------------------------------------------------*/ 
{
    struct xtvfs_file_info *finfo;
    if((0 == pfile) || (0 == pfile->private_data)) {
        printk("\n FileGetCurrentOffsetRange: pfile = 0x%p !!!!!", pfile);
        return 1;
    }
    finfo = (struct xtvfs_file_info*)pfile->private_data;
    *poffsetStart = finfo->f_request_offset_start;
    *poffsetEnd   = finfo->f_request_offset_end;
    return 0;
}

/*---------------------------------------------------------------------------*/
int FileIsPossibleToWrite(struct file *pfile, int *b_canWrite)
/*!<
  \Description: check, if the file was opened for write
  \Parameters: 
      \- pfile		: in : file to check
      \- b_canWrite : out: 1 - yes, 0 -no
  \Returns: 0 on success
\*---------------------------------------------------------------------------*/ 
{
    *b_canWrite = !!(pfile->f_mode & FMODE_WRITE);
    return 0;
}
/*---------------------------------------------------------------------------*/
int FileIsPossibleToRead(struct file *pfile, int *b_canRead)
/*!<
  \Description: check, if the file was opened for read
  \Parameters: 
      \- pfile		: in : file to check
      \- b_canRead : out: 1 - yes, 0 -no
  \Returns: 0 on success
\*---------------------------------------------------------------------------*/ 
{
    *b_canRead = !!(pfile->f_mode & FMODE_READ);
    return 0;
}

/*---------------------------------------------------------------------------*/
int FileGetHandle(struct file *pfile)
/*!<
  \Description: Retrieves XTVFS handle from file
  \Parameters: 
      \- pfile :in: 
  \Returns: XTVFS handle on success,
			INVALID_HANDLE on failure
\*---------------------------------------------------------------------------*/
{
	if(NULL == pfile) {
        printk("\n FileGetHandle: pfile = NULL !!!!!");
        return INVALID_HANDLE;
    }
    if(NULL == pfile->private_data) {
        printk("\n FileGetHandle: pfile->private_data = NULL !!!!!");
        return INVALID_HANDLE;
    }
    return ((struct xtvfs_file_info *)(pfile->private_data))->f_handle;
}

/*---------------------------------------------------------------------------*/
int xtvfs_init_filecache(void) 
/*!<
  \Description: Initialize the file cache. Called at fs setup
				Taken from NFS implementation by Al Viro
  \Parameters: 
      \- void : 
  \Returns: 0 on success, error code on failure
\*---------------------------------------------------------------------------*/
{
    xtvfs_file_cachep = kmem_cache_create("xtvfs_file_cache",
                                           sizeof (struct xtvfs_file_info),
                                           0, SLAB_RECLAIM_ACCOUNT,
                                           NULL
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,23)
										  , NULL
#endif
		                                  );
    if (xtvfs_file_cachep == NULL) {
        printk(KERN_ERR "xtvfs_init_filecache: "
               "Couldn't initalize file slabcache\n");
        return -ENOMEM;
    }

    return 0;
}

/*---------------------------------------------------------------------------*/
void xtvfs_destroy_filecache(void) 
/*!<
  \Description: Called at fs teardown
				Taken from NFS implementation by Al Viro.
  \Parameters: 
      \- void : 
  \Returns: 
\*---------------------------------------------------------------------------*/
{
    kmem_cache_destroy(xtvfs_file_cachep);
}




#define SIZE_THRESHOLD 400000000		/* 400 MB */
#define GROW_SIZE_MASK 0x7FFFFFF		/* easy mask for 134 MB */
#define HUGE_SIZE 0x3FFFFFFF  /* 1 GB */
/* 
Description:
	Return true:
		Alaways if file is greater than HUGE_SIZE
		If file is greater than SIZE_THRESHOLD and size value cross an increment defined by GROW_SIZE_MASK
		
		The increment is defibd as 2^x in oreder to simplify teh calculation. It doe not need to be an accurate number
*/
int isHugeFileAndGrowing(loff_t oldSize, loff_t newSize)
{
	XDEBUG_DEFINE_FUNC(isHugeFileAndGrowing);

//	XDEBUG_WARNING_2(0u, " enter new size =  %lld,  old size =  %lld",  newSize,  oldSize);
	if (newSize < SIZE_THRESHOLD) {
		return 0;
	}
	if(newSize > HUGE_SIZE || oldSize > HUGE_SIZE){
		/* file size bigger than threshold */
		return 1;
	}
	if ((newSize & ~GROW_SIZE_MASK) != (oldSize  & ~GROW_SIZE_MASK))  {
		/* file size was increased by more than thrshold */
		return 1;
	}
	return 0;

}


int isHugeFile(loff_t size)
{
	XDEBUG_DEFINE_FUNC(isHugeFile);

//	XDEBUG_WARNING_1(0u, " enter size =  %lld",  size);
	if (size > SIZE_THRESHOLD) {
		return 1;
	}
	return 0;

}


/* 
Description:
	Check if it is time to sync the block device.
	Use jiffies to measure if the desired period
	Return true:
	If it is time to sync the block device
*/
static int IsBdevSyncTime(void)
{
	static unsigned long prev_time = 0;
	int ret;

	XDEBUG_DEFINE_FUNC(IsBdevSyncTime);

	ret = 0;

	if (prev_time == 0) {
		/* first time */
		XDEBUG_WARNING_2(0u, " HZ=%lu, BdevSyncPeriodGet()=%lu", (unsigned long)HZ, BdevSyncPeriodGet());
		prev_time = jiffies;
	}
	ret = time_after(jiffies, prev_time+BdevSyncPeriodGet());  /* ((long)(b) - (long)(a) < 0)) */
	if (ret) {
		prev_time = jiffies;
		XDEBUG_LOW_REPORT_1(0u, " jiffies =%lu\n", jiffies);
	}
	return ret;
}

