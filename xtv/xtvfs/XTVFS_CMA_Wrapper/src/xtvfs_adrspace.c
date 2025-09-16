/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: xtvfs_direct_IO of address_space_operations implementation
 
  ===========================================================================
  
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/module.h>
#include <linux/init.h>
#include <linux/fs.h>
#include <linux/mpage.h>
#include <linux/uio.h>
#include <linux/mm.h>
#include <linux/buffer_head.h>
#include <linux/version.h>
#include <linux/writeback.h>
#include <linux/aio.h>
#include "xtvfs_Isuperblock.h"
#include "xtvfs_ifile.h"
#include "xtvfsapi.h"
#include "xtvfs_iinode.h"
#include "xi64ll.h"
#include "xtvfs_xdebug.h"
#include "xtvfs_cma_wrap.h"
#include "inout.h"

#define stat _stat
#include "xtvdisk.h"
#undef stat
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define XTVFS_ADRSPC_LEVEL "\n" KERN_NOTICE
XDEBUG_DEFINE_FILE("xtvfs_adrspace.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;
/*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int xtvfs_get_block_data(struct inode *inode, sector_t iblock, 
					struct buffer_head *bh_result, int create, int b_write);
int xtvfs_get_blocks_data(struct inode *inode, sector_t iblock,
                            unsigned long max_blocks,
                            struct buffer_head *bh_result, int create, int b_write);
int xtvfs_get_file_block_data(struct file *		filp, long iblock,
								struct buffer_head *bh_result, int create);
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,24)
int xtvfs_prepare_write(struct file *file, struct page *page, unsigned from, unsigned to);
#else
static int xtvfs_write_begin(struct file *file, struct address_space *mapping,
                 loff_t pos, unsigned len, unsigned flags,
                 struct page **pagep, void **fsdata);
#endif
int xtvfs_readpage(struct file *file, struct page *page);
sector_t xtvfs_bmap(struct address_space *mapping, sector_t block);
int xtvfs_writepage(struct page *page, struct writeback_control *wbc);
ssize_t xtvfs_direct_IO_data(int rw, struct kiocb *iocb, const struct iovec *iov,
                         loff_t offset, unsigned long nr_segs);

static ssize_t xtvfs_direct_IO(int rw, struct kiocb *iocb, const struct iovec *iov,
                               loff_t offset, unsigned long nr_segs);



static int xtvfs_get_blocks_read(struct inode *inode, sector_t iblock,
                            struct buffer_head *bh_result, int create);
static int xtvfs_get_blocks_write(struct inode *inode, sector_t iblock,
                            struct buffer_head *bh_result, int create);
static int xtvfs_get_blocks(struct inode *inode, sector_t iblock,
                            struct buffer_head *bh_result, int b_write);
static ssize_t xtvfs_direct_IO(int rw, struct kiocb *iocb, const struct iovec *iov,
                               loff_t offset, unsigned long nr_segs);
static int xtvfs_writepages(struct address_space *mapping, struct writeback_control *wbc);
static int xtvfs_readpages(struct file *file, struct address_space *mapping,
  struct list_head *pages, unsigned nr_pages);

/* stream file operations */
struct address_space_operations xtvfs_aops = {

        direct_IO:
	        xtvfs_direct_IO
        };

/*---------------------------------------------------------------------------*/
/*  Handle data files operations */
/*---------------------------------------------------------------------------*/

struct address_space_operations xtvfs_generic_aops = {
		readpage:
			xtvfs_readpage,
		readpages:
			xtvfs_readpages,
		writepage:
			xtvfs_writepage,
		writepages:
			xtvfs_writepages,
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,24)
		prepare_write:
			xtvfs_prepare_write,
		commit_write:
			generic_commit_write,
#else
		write_begin: 
			xtvfs_write_begin,
		write_end: 
			generic_write_end,		
#endif
#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,39)
		sync_page:
			block_sync_page,
#endif
        bmap:
	        xtvfs_bmap,
        direct_IO:
	        xtvfs_direct_IO_data
        };

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static inline ssize_t BlockdevDirectIO(int rw, struct kiocb *iocb,
       struct inode *inode, struct block_device *bdev, const struct iovec *iov,
       loff_t offset, unsigned long nr_segs, get_block_t get_block,
       dio_iodone_t end_io)
{
	return blockdev_direct_IO(rw, iocb, inode, 
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,1,0)
		bdev, 
#endif		
       iov, offset, nr_segs,  get_block
#if LINUX_VERSION_CODE < KERNEL_VERSION(3,1,0)
       , end_io
#endif		
       );      
}


/*---------------------------------------------------------------------------*/
static ssize_t xtvfs_direct_IO(int rw, struct kiocb *iocb, const struct iovec *iov,
                               loff_t offset, unsigned long nr_segs)
/*!<
  \Description: Direct IO execution
  \Implementation: a wrapper for BlockdevDirectIO (generic_direct_IO( )) function, passing it the address 
  of the filesystem-dependent function xtvfs_get_blocks that computes the position of the physical blocks
  on the block device.
  We also add to private inode info information about request for use in xtvfs_get_blocks to identify the current file.
  \Parameters: 
      \- rw		: in :if = READ - read operation, if = WRITE - write operation
      \- iocb	: in : structure, describing IO operation 
      \- iov	: in : structure includes user space buffer address and size
      \- offset : in : IO file byte offset
      \- nr_segs: in : IO byte size
  \Returns: count of transfered bytes
\*---------------------------------------------------------------------------*/ 
{
	struct file *file = iocb->ki_filp;
	struct inode *inode = file->f_mapping->host;
	struct xtvfs_file_info*  finfo;
	long long lret ;
	get_block_t *xtvfs_get_blocks;
	XDEBUG_DEFINE_FUNC(xtvfs_direct_IO);
	/* Set IO range to make possible identify the file* */  
	finfo = FInfoRequestSet(file, offset, offset + iov->iov_len);
	XERR_CHECK_RAISE(finfo, lret, -EFAULT);
	xtvfs_get_blocks = rw ? xtvfs_get_blocks_write : xtvfs_get_blocks_read;
	lret =  BlockdevDirectIO(rw, iocb, inode, inode->i_sb->s_bdev, iov,
	                          offset, nr_segs, xtvfs_get_blocks, NULL);
	XDEBUG_LOW_REPORT_6(0U, "offset = %llu bytes =  %lu sectors, end = %lu sectors, lret = %lld, rw = %d, nr_segs = %lu",
		   offset, finfo->f_request_offset_start, finfo->f_request_offset_end, lret, rw, nr_segs);
	XERR_CHECK_RAISE(lret, lret, -EFAULT);
XDEBUG_EXIT_POINT
	return lret;

}

/*---------------------------------------------------------------------------*/
#undef FNAME_
#define FNAME_ "xtvfs_get_file_block"
#undef FTIME_
#define FTIME_ xtvfs_get_file_block_Time_
int xtvfs_get_file_block(
    struct file *		filp,         /*in file*/
    long				iblock,       /*in block number (file offset)*/
    struct buffer_head *bh_result,    /*out bh to be filled*/
    int					b_write        /*in*/
)

/*!<
  \Description: 
		Translates the block numbers relative to the beginning of the file into logical
		block numbers relative to positions of the block in the disk partition.
		Finds LBA and stores it in the b_blocknr field of the 
                corresponding buffer head and sets its BH_Mapped flag.
  \Parameters: 
    filp:		in : file ;
    iblock:		in : block number from the beginning of the file;
    bh_result:	out: pointer to buffer_head structure, b_rsector field of which shold be filled; 
    b_write:		in : write operation.
  \Returns: : 0 on success, -error code on error
\*---------------------------------------------------------------------------*/ 
{
	struct xtvfs_file_info*  finfo;
	XSECTOR                  lba_last_allocation_start, lba_for_write;  
	unsigned long            request_offset, num_sectors_for_write, delta = 0, unumbytes_for_write, cache_first_offset, last_allocation_num_sectors;
	xtvfsFile                handle;
	XTVFSSTATUS              status = 0;
	XI64                     offset, numbytes, xnumsectors, xmax_allocated_offset;
	long                     high_numsec = 0, high_numbytes = 0;
	struct inode       *     pinode;
	XTVFSDMACB               xtvfsdmacb;
	loff_t                   loffset, lsize;
	int                     b_unconditional_update_size = 0, sem_taken=FALSE, b_need_to_allocate = FALSE, b_check_if_already_allocated = FALSE;
	int						ret_val = 0, allocated_chunks_counter=0, print_eof_warning = TRUE;
	unsigned long 			FTIME_;
    int             		ppartno;
	PC_FILE *				pfile = 0;
	unsigned long   		refTime;
	unsigned long   		passedTime=0;	
	unsigned long		    tmp;
	int						block_size_in_sec;
	
	XDEBUG_DEFINE_FUNC(xtvfs_get_file_block);

	/* Take time to check that command time is not very long */
	refTime = XtvCurrentTime();

	finfo = (struct xtvfs_file_info*)filp->private_data;

	XERR_GO(finfo);
	handle = finfo->f_handle;
	pinode = filp->f_dentry->d_inode;
	block_size_in_sec = pinode->i_sb->s_blocksize / 512;
	request_offset = (unsigned long)(iblock * block_size_in_sec);

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"xtvfs_get_file_block")

	/* if in cached range - use cached value */
	if((request_offset < finfo->f_offset_end) && (request_offset >= finfo->f_offset_start) && finfo->f_lba_start) {
		delta = request_offset - finfo->f_offset_start;
		lba_for_write = finfo->f_lba_start + delta ;
		lba_last_allocation_start = finfo->f_offset_start;
		last_allocation_num_sectors = finfo->f_offset_end - finfo->f_offset_start;
		num_sectors_for_write = finfo->f_offset_end - request_offset;
		/* numbytes calculation */
		high_numbytes = num_sectors_for_write >> ((8 * sizeof(num_sectors_for_write)) - 9);
		unumbytes_for_write = num_sectors_for_write << 9;
		XDEBUG_ASSERT(!high_numbytes);
	} else {  /* not in the cache - ask XTVFS */
		b_check_if_already_allocated = TRUE;
	}

	XI64SetLong(&numbytes, 0x7FFFFFFFL, 0xFFFFFFFFUL);
	XI64SetLong(&offset, 0, request_offset);
	XI64ShiftL(&offset,&offset, 9);
	xtvfsdmacb = b_write ? (XTVFSDMACB)&lba_for_write : (XTVFSDMACB)0;

	while (b_check_if_already_allocated || b_need_to_allocate) {
		In(ppartno);
		sem_taken = TRUE;
		
		/* try using allocated */
		status = GetContiguousAllocatedBlocksWithoutLock(handle, &offset, &numbytes, &lba_for_write, xtvfsdmacb);
		b_check_if_already_allocated = FALSE;
		if (status==XTVFS_SUCCEED && !XI64Equal0(&numbytes)) {			
			cache_first_offset = request_offset; 
			XI64GetLong(&numbytes, &high_numbytes, &unumbytes_for_write);
			XDEBUG_ASSERT(!high_numbytes);
			XI64ShiftR(&xnumsectors,&numbytes, 9);
			XI64GetLong(&xnumsectors, &high_numsec, &num_sectors_for_write);
			lba_last_allocation_start = lba_for_write;
			last_allocation_num_sectors = num_sectors_for_write;
		} else {
			if(!b_write) {
				XDEBUG_LOW_REPORT_1(0U,"Read Only, no allocated, status = %x ", status);
				if(XTVFS_E_EOF == status){
					bh_result->b_size = 0;
					ret_val = 0;
					/* Exit without printing error */
					XJMP_GO_S (XTVFS_SUCCEED == status); 
				} else {
					ret_val = -EIO;
				}		
				XERR_GO (XTVFS_SUCCEED == status); 
			}
			b_need_to_allocate = TRUE;
			if ( print_eof_warning) {
				/* Get the allocated max offset from the extent data (with cluster resolution)*/
				status = GetMaxOffset(pfile, &xmax_allocated_offset, 0);
				XERR_GO(status == XTVFS_SUCCEED);
				if(XI64GR(&offset, &xmax_allocated_offset)){ 			
					XDEBUG_LOW_REPORT_2(0U, "Write after EOF. offset = %s > xmax_allocated_offset (from extent) = %s",
									 XI64ToChar(&offset), XI64ToChar1(&xmax_allocated_offset));
				}
				print_eof_warning = FALSE;
			}
		}	

		if(b_need_to_allocate) {
			/* allocated is not sufficient - allocate new */
			status = StreamAllocate(handle, &offset, &cache_first_offset, &lba_last_allocation_start, &last_allocation_num_sectors);
			if(status) {
				XDEBUG_LOW_REPORT_1(0U,"StreamAllocate failed, status=%x",status);
				ret_val = -EFAULT;
				XERR_GO (XTVFS_SUCCEED == status); 
			}
			XDEBUG_LOW_REPORT_2(0U,"after StreamAllocate: offset= %s, numsectors = %lu", XI64ToChar(&offset),last_allocation_num_sectors);
			b_unconditional_update_size = 1;
			allocated_chunks_counter++;
			
			status = GetMaxOffset(pfile, &xmax_allocated_offset, 1);
			if (status) {
				XDEBUG_ERROR_2(0u,"GetMaxOffset failed. handle = %d, status = %x",handle, status);
				XERR_GO (XTVFS_SUCCEED == status); 
			}
			if (XI64GR(&xmax_allocated_offset, &offset)){
				/* The allocation size is enough. We are going to exit from the loop */
				b_need_to_allocate = FALSE;
				delta = request_offset - cache_first_offset;
				lba_for_write = lba_last_allocation_start + delta;
				num_sectors_for_write = last_allocation_num_sectors - delta;
				unumbytes_for_write = num_sectors_for_write << 9;
			}
		} 
		
		/* calculate cache value */
		if(last_allocation_num_sectors) {
			XDEBUG_ASSERT(cache_first_offset <= request_offset);
			finfo->f_offset_end   = cache_first_offset + last_allocation_num_sectors;
			finfo->f_offset_start = cache_first_offset;
			finfo->f_lba_start    = lba_last_allocation_start;
		}

		/* We release here the semaphore in order to let other tasks run */
		Out(ppartno,FNAME_,  FTIME_);
		sem_taken = FALSE;
	}
	if(b_write){
		/* 
		Update fsize, if needed.
		We calculate the last offset according the offset end in the cache or f_request_offset_end (the smaller between them),
		and chek if it is bigger then fsize (after reducing deleted clusters).
		There are 3 cases here:
		1. Writing in the end of the file. no new allocation: The first sector write will update fsize to be f_request_offset_end
			-----------------------------------------------------------------
			|								|								|
			-----------------------------------------------------------------
			|				|							|					|
		f_offset_start		f_request_offset_start		f_request_offset_end		f_offset_end
		
		2. Writing in the end of the file, but after some sectors, a new allocation is needed:
			2.1 Wrinting in the place that already been allocated:  The first sector write will update fsize to be f_offset_end
			-----------------------------------------------------------------			-----------------------------------------------------------------
			|								|								|			|								|								|
			-----------------------------------------------------------------			-----------------------------------------------------------------
			|						|										|								|
		f_offset_start			f_request_offset_start							f_offset_end					f_request_offset_end
			
			2.2 When a new allocation is needed, The first sector write after the allocation will update fsize to be f_request_offset_end:
			-----------------------------------------------------------------			-----------------------------------------------------------------
			|								|								|			|								|								|
			-----------------------------------------------------------------			-----------------------------------------------------------------
									|													|					|											|
							f_request_offset_start									f_offset_start			f_request_offset_end								f_offset_end
						
			3. BDL: Writing in the hole that already been allocated (no new allocation). f_request_offset_end and f_offset_end are both smaller then real fsize, so fsize won't be updated

		*/
		lsize = finfo->f_offset_end;	
		if(finfo->f_request_offset_start <= lsize){ 
			if(lsize > finfo->f_request_offset_end){
				XDEBUG_LOW_REPORT_3(0U,"finfo->f_request_offset_start=%lu <= lsize=%lld > finfo->f_request_offset_end=%lu",
									finfo->f_request_offset_start, lsize, finfo->f_request_offset_end);
				last_allocation_num_sectors -= (lsize - finfo->f_request_offset_end) ;
				lsize = finfo->f_request_offset_end;
			} 
			loffset = lsize << 9;
			XDEBUG_LOW_REPORT_4(0U,"finfo->f_request_offset_start = %lu' lsize = %llu' finfo->f_request_offset_end = %lu, loffset = %lld", 
				   finfo->f_request_offset_start, lsize, finfo->f_request_offset_end,loffset);
			/* update PC_FILE->fptr, FINODE fsize in case of file increase or if b_unconditional_update_size = 1 */
			status = XtvfsUpdateSize(handle, loffset, b_unconditional_update_size, lba_last_allocation_start + last_allocation_num_sectors - 1);
			XERR_CHECK_RAISE_P(status , XTVFS_SUCCEED, status , -EFAULT);
		} else {
			XDEBUG_ERROR_2(0U,"finfo->f_request_offset_start = %lu > finfo->f_offset_end = %lu", finfo->f_request_offset_start, finfo->f_offset_end);
		}
	}

	/* Set calculation in buffer_head for return to VFS */
	if (MODULO_64BIT(lba_for_write,block_size_in_sec) != 0){
		XDEBUG_ERROR_2(0U,"lba is not aligned to block size.  lba = " XSECTOR_FORMAT_STRING ", block_size_in_sec = %d ",lba_for_write,block_size_in_sec);
		XERR_RAISE(status,XTVFS_ERROR);
	}
	if(bh_result){
		bh_result->b_blocknr = DIV_LBA_BY_BLOCK_SIZE(lba_for_write,block_size_in_sec);
		tmp = ((1<<pinode->i_blkbits) -1);  /* mask of  block size ( e.g if block size is 512 , first 9 bits (from right) are 1 , the rest 0) */
		bh_result->b_size = ~tmp;
		if(!high_numbytes){ /* if high_numbytes != 0 , b_size value is the maximal product of block size */
			bh_result->b_size &= unumbytes_for_write + tmp; /* round up unumbytes to product of block size */ 
		}
		bh_result->b_bdev = pinode->i_sb->s_bdev;
		bh_result->b_state |= (1UL << BH_Mapped);
		XDEBUG_LOW_REPORT_3(0U,"xtvfs_get_block LBA = " XSECTOR_FORMAT_STRING ", b_size = %u,  b_data= 0x%p", lba_for_write, bh_result->b_size, bh_result->b_data);
		if(!bh_result->b_size){
			XDEBUG_WARNING_0(0U,"xtvfs_get_block  b_size = 0");
		}
	}

	
XDEBUG_EXIT_POINT
		
	if (sem_taken == TRUE) {
		Out(ppartno,FNAME_,  FTIME_);
	}
	if (timePassed (refTime, IO_TIME_TH, &passedTime)) {
		XDEBUG_WARNING_3(0U, "ret_val = %d. xtvfs_get_file_block tooks %lu (mSec). number of chuncks allocation: %d ", ret_val, passedTime, allocated_chunks_counter);
	} else {
		XDEBUG_LOW_REPORT_3(0U, "ret_val = %d xtvfs_get_file_block tooks %lu (mSec). number of chuncks allocation: %d ", ret_val, passedTime, allocated_chunks_counter);
	}

	return ret_val;
}

/*---------------------------------------------------------------------------*/
static int xtvfs_get_blocks_read(struct inode *inode, sector_t iblock,
                            struct buffer_head *bh_result, int create)
/*!<
  \Description: Translate file sector offset into partition sector offset for file,
				represented by inode.
				This function is called on read operation
  \Implementation : Find corresponding file structure and use xtvfs_get_file_block
  \Parameters: 
      \- inode		: in : inode, representing the file 
      \- iblock		: in : file sector offset
      \- bh_result	: out: buffer head, to be filled
	  \- create:		in : if nonzero and iblock block of file doesn't exist, create it.
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	return  xtvfs_get_blocks(inode, iblock, bh_result, 0);
}

/*---------------------------------------------------------------------------*/
static int xtvfs_get_blocks_write(struct inode *inode, sector_t iblock,
                            struct buffer_head *bh_result, int create)
/*!<
  \Description: Translate file sector offset into partition sector offset for file,
				represented by inode.
				This function is called on write operation
  \Implementation : Find corresponding file structure and use xtvfs_get_file_block
  \Parameters: 
      \- inode		: in : inode, representing the file 
      \- iblock		: in : file sector offset
      \- bh_result	: out: buffer head, to be filled
	  \- create:		in : if nonzero and iblock block of file doesn't exist, create it.
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	return  xtvfs_get_blocks(inode, iblock,
                            bh_result, 1);
}

/*---------------------------------------------------------------------------*/
static int xtvfs_get_blocks(struct inode *inode, sector_t iblock,
                            struct buffer_head *bh_result, int b_write)
/*!<
  \Description: Translate file sector offset into partition sector offset for file,
				represented by inode.
  \Implementation : Find corresponding file structure and use xtvfs_get_file_block
  \Parameters: 
      \- inode		: in : inode, representing the file 
      \- iblock		: in : file sector offset
      \- bh_result	: out: buffer head, to be filled
	  \- b_write	: in : write operation.
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	int 			ret = 0;
	loff_t 			byte_offset, min_offset;	
	XI64			XI64_numbytes;
	struct file *pfile;
	struct xtvfs_file_info*  finfo;
	
	XDEBUG_DEFINE_FUNC(xtvfs_get_blocks);
	
	bh_result->b_size = 0;	// in case of error
	byte_offset = ((loff_t)iblock) * inode->i_sb->s_blocksize;
	XERR_GO(b_write || (byte_offset < i_size_read(inode)));	//Nothing to read after EOF
	/* Number of files with the same inode could be opened. check which file this request for */
	pfile = InodeFindFile(inode, b_write, iblock);
	if(pfile){
		finfo = (struct xtvfs_file_info*)pfile->private_data;
		XTVFS_GetMinOffset(finfo->f_handle, &XI64_numbytes);
		XI642loff_t(&min_offset, &XI64_numbytes);
		XERR_CHECK_RAISE(byte_offset >= min_offset, ret, -EFAULT);	// No IO should be before BOF
		
		ret = xtvfs_get_file_block(pfile, iblock, bh_result, b_write);
	}
	else{
		printk("\n xtvfs_get_blocks : InodeFindFile failed !!!!! ");
		ret = -EFAULT;
	}
	if(!bh_result->b_size){
		printk("\n xtvfs_get_blocks  b_size = 0 !!!!!");
	}
XDEBUG_EXIT_POINT
	if(ret){
		XDEBUG_ERROR_4(0u,"b_write = %d, byte_offset = %lld, min_offset = %lld, iblock = %llu",
			       b_write, byte_offset, min_offset, (unsigned long long)iblock);		
	}
	return ret;
}

/*---------------------------------------------------------------------------*/
/*  Handle data files operations */
/*---------------------------------------------------------------------------*/


/* define logging level for get_block.. functions */
#define GET_BLK_LOG_LEVEL "\n" KERN_NOTICE
/*---------------------------------------------------------------------------*/
int xtvfs_get_block_data_read(struct inode *inode, sector_t iblock, struct buffer_head *bh_result, int create)
{
	return xtvfs_get_block_data(inode, iblock, bh_result, create, 0);
}
/*---------------------------------------------------------------------------*/
int xtvfs_get_block_data_write(struct inode *inode, sector_t iblock, struct buffer_head *bh_result, int create)
{
	return xtvfs_get_block_data(inode, iblock, bh_result, create, 1);
}
/*---------------------------------------------------------------------------*/
int xtvfs_get_block_data(struct inode *inode, sector_t iblock, struct buffer_head *bh_result, int create, int b_write)
{
	unsigned int max_blocks = bh_result->b_size >> inode->i_blkbits;
	
	int ret = xtvfs_get_blocks_data(inode, iblock, max_blocks,
						  bh_result, create, b_write);

	if (ret != 0) {
#ifdef DEBUG
		printk("\n" KERN_ERR " xtvfs_get_block_data xtvfs_get_blocks_data returned = %d", ret);
#endif
		bh_result->b_size = (ret << inode->i_blkbits);
	}
	return ret;
}

/*---------------------------------------------------------------------------*/
int xtvfs_get_blocks_data_read(struct inode *inode, sector_t iblock,
                            unsigned long max_blocks,
                            struct buffer_head *bh_result, int create)
{
	return xtvfs_get_blocks_data(inode, iblock,max_blocks,bh_result, create, 0);
}

/*---------------------------------------------------------------------------*/
int xtvfs_get_blocks_data_write(struct inode *inode, sector_t iblock,
                            unsigned long max_blocks,
                            struct buffer_head *bh_result, int create)
{
	return xtvfs_get_blocks_data(inode, iblock,max_blocks,bh_result, create, 1);
}

/*---------------------------------------------------------------------------*/
int xtvfs_get_blocks_data(struct inode *inode, sector_t iblock,
                            unsigned long max_blocks,
                            struct buffer_head *bh_result, int create, int b_write)
/*!<
  \Description: Translate file sector offset into partition sector offset for file,
				represented by inode.
  \Implementation : Find corresponding file structure and use xtvfs_get_file_block_data
  \Parameters: 
      \- inode		: in : inode, representing the file 
      \- iblock		: in : file sector offset
      \- bh_result	: out: buffer head, to be filled
	  \- create:		in : if nonzero and iblock block of file doesn't exist, create it.
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	int ret;
	struct file *filp;
	unsigned long sector_offset;
	sector_offset = iblock; 

	/* Number of files with the same inode could be opened. check which file this request for */
	filp = InodeFindFile(inode, b_write, sector_offset);
	if(filp){
		ret = xtvfs_get_file_block_data(filp, sector_offset, bh_result, create);
	}
	else{
#ifdef DEBUG
		printk("\n" KERN_ERR " xtvfs_get_blocks_data : InodeFindFile failed !!!!! ");
#endif
		ret = -EFAULT;
	}
	return ret;
}
void NewCluster_Print(struct inode *pinode);

/*---------------------------------------------------------------------------*/
int xtvfs_get_file_block_data(
    struct file *		filp,         //in file
    long				iblock,       //in block number (file offset)
    struct buffer_head *bh_result,    //out bh to be filled
    int					create        //in
)

/*!<
  \Description: 
		Translates the block numbers relative to the beginning of the file into logical
		block numbers relative to positions of the block in the disk partition.
		Finds LBA and stores it in the b_blocknr field of the 
                corresponding buffer head and sets its BH_Mapped flag.
  \Parameters: 
    filp:		in : file ;
    iblock:		in : block number from the beginning of the file;
    bh_result:	out: pointer to buffer_head structure, b_rsector field of which shold be filled; 
    create:		in : if nonzero and iblock block of file doesn't exist, create it.
  \Returns: : 0 on success, -error code on error
\*---------------------------------------------------------------------------*/ 
{
	XTVFSSTATUS 			 stat = XTVFS_ERROR;
	struct xtvfs_file_info*  finfo;
	XSECTOR                  lba;
	unsigned long            request_offset, delta = 0, cache_first_offset;
	struct inode       *     pinode;
	xtvfsFile                handle;
	int						 newFlag, numsectors=0;
	int						 block_size_in_sec;
	XDEBUG_DEFINE_FUNC(xtvfs_get_file_block_data);

	finfo = (struct xtvfs_file_info*)filp->private_data;
	XERR_GO(finfo);
	handle = finfo->f_handle;
	pinode = filp->f_dentry->d_inode;
	block_size_in_sec = pinode->i_sb->s_blocksize / 512;
	request_offset = (unsigned long)(iblock * block_size_in_sec);

	/* if in cached range - use cached value */
	if((request_offset < finfo->f_offset_end) && (request_offset >= finfo->f_offset_start) && finfo->f_lba_start) {
		delta = (request_offset - finfo->f_offset_start);
		lba = finfo->f_lba_start + delta ;
	} else {  /* not in the cache - ask XTVFS */
		numsectors = GetBlocksData(handle,request_offset,&lba,create, &cache_first_offset, pinode);

		/* calculate cache value */
		if(numsectors<0) {
			finfo->f_lba_start = 0;
			printk("\n" KERN_ERR " gfbd numsectors<0 !!!!!");
			return -EFAULT;
		}
		finfo->f_offset_end   = cache_first_offset + numsectors;
		finfo->f_offset_start = cache_first_offset;
		finfo->f_lba_start    = lba + cache_first_offset - request_offset;
	}
	/* test if block was newly allocated. If it is write operation,  clean the bit */
	newFlag = NewCluster_TestBlock(pinode,request_offset,create);
#ifdef DEBUG_NEW_BUF
	printk("\n" KERN_ERR "request_offset=%lu, create=%d, newFlag=%d, numsectors=%d, cache_blk=%lu ",
						request_offset,create,newFlag,numsectors,cache_first_offset);
#endif
	if (create && newFlag) {
		set_buffer_new(bh_result);
	}

	/* if buffer is new and it is a read, do not map. This  will cause VFS to return zeros as needed by posix */
	if (!newFlag || create) {
		if (MODULO_64BIT(lba,(XSECTOR)block_size_in_sec) != 0){
			XDEBUG_ERROR_2(0U,"lba is not aligned to block size.  lba = "XSECTOR_FORMAT_STRING ", block_size_in_sec = %d ",lba ,block_size_in_sec);
			XERR_RAISE(stat,XTVFS_ERROR);
		}
		map_bh(bh_result, pinode->i_sb, DIV_LBA_BY_BLOCK_SIZE(lba,block_size_in_sec));
	}
	if(!bh_result->b_size){
#ifdef DEBUG
		printk("\n" KERN_WARNING " xtvfs_get_file_block_data  b_size = 0 !!!!!");
		printk("\n" KERN_WARNING " xtvfs_get_file_block_data:LBA  = "XSECTOR_FORMAT_STRING",  file_size=%lld", lba, i_size_read(pinode));
#endif
	}
#ifdef DEBUG
	printk("\n xtvfs_get_file_block_data  b_size = %u", bh_result->b_size);
	printk("\n xtvfs_get_file_block_data:LBA  = "XSECTOR_FORMAT_STRING",  file_size=%lld", lba, i_size_read(pinode));
	printk("\n xtvfs_get_file_block_data  f_offset_start = %lu, f_offset_end = %lu, f_lba_start = "XSECTOR_FORMAT_STRING"", 
		   finfo->f_offset_start,  finfo->f_offset_end, finfo->f_lba_start);
#endif
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return stat;
}


/* define logging level for address space functions */
#define MAP_LOG_LEVEL "\n" KERN_NOTICE
/*!<
  \Description: 
		Overload of stadard Linux function. Used to specify the local implemetation of get_block
		See the chapter on Accessing Files in Understandung Linux kernel for more details
  *---------------------------------------------------------------------------*/ 
sector_t xtvfs_bmap(struct address_space *mapping, sector_t block)
{
#ifdef DEBUG
	printk(MAP_LOG_LEVEL " xtvfs_bmap: mapping = 0x%p, block = %d", mapping, (int)block);
#endif
	if (mapping->i_mmap_writable) {
		return generic_block_bmap(mapping,block,xtvfs_get_block_data_write);
	} else {
		return generic_block_bmap(mapping,block,xtvfs_get_block_data_read);
	}
}


/*!<
  \Description: 
		Overload of stadard Linux function. Used to specify the local implemetation of get_block
		See the chapter on Accessing Files in Understandung Linux kernel for more details
  *---------------------------------------------------------------------------*/ 
int xtvfs_writepage(struct page *page, struct writeback_control *wbc)
{
	return block_write_full_page(page, xtvfs_get_block_data_write, wbc);
}

#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,24)
/*!<
  \Description: 
		Overload of stadard Linux function. Used to specify the local implemetation of get_block
		See the chapter on Accessing Files in Understandung Linux kernel for more details
  *---------------------------------------------------------------------------*/ 
int xtvfs_prepare_write(struct file *file, struct page *page, unsigned from, unsigned to)
{
	return block_prepare_write(page,from, to, xtvfs_get_block_data_write); /* ext2 */
}
#else
static int xtvfs_write_begin(struct file *file, struct address_space *mapping,
                 loff_t pos, unsigned len, unsigned flags,
                 struct page **pagep, void **fsdata)
{
	 *pagep = NULL; /* needed in kernel version < 2.6.36 */

#if LINUX_VERSION_CODE < KERNEL_VERSION(2,6,36)
     return  block_write_begin(file, mapping, pos, len, flags, pagep, fsdata,
                                                        xtvfs_get_block_data_write);
#else
	 return  block_write_begin(mapping, pos, len, flags, pagep, xtvfs_get_block_data_write);
#endif
}
#endif

/*!<
  \Description: 
		Overload of stadard Linux function. Used to specify the local implemetation of get_block
		See the chapter on Accessing Files in Understandung Linux kernel for more details
  *---------------------------------------------------------------------------*/ 
int xtvfs_readpage(struct file *file, struct page *page)
{
	return block_read_full_page(page, xtvfs_get_block_data_read); /*fat */
}

ssize_t xtvfs_direct_IO_data(int rw, struct kiocb *iocb, const struct iovec *iov,
                         loff_t offset, unsigned long nr_segs)
{
	struct file *file = iocb->ki_filp;
	struct inode *inode = file->f_mapping->host;
#ifdef DEBUG
	printk(MAP_LOG_LEVEL " xtvfs_direct_IO_data : rw = %d, iocb = 0x%p ", rw, iocb);
	printk(MAP_LOG_LEVEL "         iovec = 0x%p, offset = %lld, nr_segs = %lu ", iov, offset, nr_segs);
	BUG();  /* not verified yet  */
#endif

	if (rw){
		return BlockdevDirectIO(rw, iocb, inode, inode->i_sb->s_bdev, iov, offset, nr_segs, xtvfs_get_block_data_write, NULL);
	} else {
		return BlockdevDirectIO(rw, iocb, inode, inode->i_sb->s_bdev, iov, offset, nr_segs, xtvfs_get_block_data_read, NULL);
	}
	
 }

int xtvfs_writepages(struct address_space *mapping, struct writeback_control *wbc)
{
	return mpage_writepages(mapping, wbc, xtvfs_get_block_data_write);
}
 

int xtvfs_readpages(struct file *file, struct address_space *mapping,
  struct list_head *pages, unsigned nr_pages)
{
	return mpage_readpages(mapping, pages, nr_pages, xtvfs_get_block_data_read);
 }
