/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* BLOCK.C - Directory block buffering routines
 
    Block buffers contain a data block, a LPARTITION pointer and a block number.
    If the LPARTITION pointer is Non Null the data is valid for the block.
    Blocks have three states.
        Unused  - May be grabbed to use on a block. (PLPART == NULL)
        Open    - May not be re-used until the routine using it lets go
        Closed  - Data is valid in the buffer but no one is using it.
                    if there are no Unused blocks this one may be used.
                    But if someone needs the data in here it will be re-opened
                    and used.
 
    Routines in this file include:
 
    pc_alloc_blk    -   Internal to this file.
    pc_blkpool      -   Internal to this file.
    pc_free_all_blk -   Release all buffers associated with a LPARTITION
    pc_free_buf -   Release a single buffer for possible re-use
 
    pc_init_blk -   Initialize a buffer's plpart and block #s. Zero its
                        data buffer
    pc_read_blk -   Read data from disk into a buffer
    pc_write_blk    -   Write data from the buffer to the disk (using disk's WriteVerify option)
    pc_write_blk_no_verify - Write data from the buffer to the disk (using disk's regular write)
    pc_scratch_blk  -   Allocate a block to use as a scratch buffer
*/

#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

XDEBUG_DEFINE_FILE("block.c", XFS)

LPARTITION *scratch_plpart = (LPARTITION *)-1;

/******************************************************************************
    PC_ALLOC_BLK - Find existing or create an empty block in the buffer pool.
 
Description
    Use plpart and blockno to search for a buffer in the buffer pool.
    If not found create a new buffer entry by discarding the Least recently
    used buffer in the buffer pool. The buffer is locked in core. A pointer to
    the buffer is returned in ppblk. If all buffers are in use it returns
    NULL in *ppblk.
 
 Returns
    Returns TRUE if the buffer was found in the pool or FALSE if a new
    buffer was assigned.
*****************************************************************************/

static dword    useindex;         
extern BLKBUFF  mem_block_pool[NBLKBUFFS];
extern byte     *mem_buff_pool;
extern byte     _mem_buff_pool[BUFFER_POOL_SIZE];

/* This function is used only by functions in this file */
XTVFSSTATUS pc_alloc_blk(BLKBUFF **ppblk, LPARTITION *plpart, BLOCKT blockno, int *pbufValid)   /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_alloc_blk) /* automatically added */ 
	BLKBUFF *pblk;
	BLKBUFF *oldest = 0;
	BLKBUFF *freeblk = 0;
	dword   lru = (dword) ~0L;

	/* Get or init the block pool */
	pblk = pc_blkpool(plpart);

	OS_CLAIM_FSCRITICAL()
	useindex += 1;
	while (pblk) {
		if (!pblk->plpart) {
			/* This buffer's free */
			freeblk = pblk;         /* BUG FIX */
		} else {
			if ( (pblk->plpart == plpart) && (pblk->blockno == blockno) && (plpart != scratch_plpart)  ) {
				/* Found it */
				*ppblk = pblk;
				/* Update the last recently used stuf */
				pblk->lru = useindex;
				pblk->use_count += 1;
				OS_RELEASE_FSCRITICAL()
				*pbufValid = TRUE;
				return(XTVFS_SUCCEED);
			} else {
				/* No match. see if its a candidate for swapping if we run out of
				    pointers */
				if (!pblk->use_count) {
					if (pblk->lru < lru) {
						lru = pblk->lru;
						oldest = pblk;
					}
				}
			}
		}
		pblk = pblk->pnext;
	}

	/* If off the end of the list we have to bump somebody */
	if (freeblk) {
		pblk = freeblk;
	} else {
		pblk = oldest;
	}

	if (!pblk) {
		OS_RELEASE_FSCRITICAL()
		pc_report_error(PCERR_BLOCKCLAIM);
		/* Panic */
		*ppblk = 0;
		set_errno(XTVFS_E_NO_MEM);
		return(XTVFS_E_NO_MEM);
	}

	pblk->lru = useindex;
	pblk->plpart = plpart;
	pblk->blockno = blockno;
	pblk->use_count = 1;

	*ppblk = pblk;
	OS_RELEASE_FSCRITICAL()
	/* Return FALSE since we didn't find it in the buffer pool */
	*pbufValid = FALSE;
	return (XTVFS_SUCCEED);
}

/****************************************************************************
    PC_BLKBOOLEAN - Return the first element in a buffer pool
 
Description
    Return the beginning of the buffer pool for a logical partition. If the pool
    is uninitialized, report it. The buffer pool should have been
    initialized in XTVFS init process.
 
 Returns
    Returns the beginning of the buffer pool or NULL if pc_init_blks_pool was
    not first called in XTVFS init process .
 
****************************************************************************/

/* Return the beginning of the buffer pool. Report an error if not already
    initialized */
BLKBUFF *pc_blkpool(LPARTITION *plpart)                             /*__fn__*/
{
	ARGSUSED_PVOID((PFVOID)plpart);
	return(mem_block_pool);
}

/****************************************************************************
    PC_FREE_ALL_BLK - Release all buffers associated with a logical partition
 
Description
    Use plpart to find all buffers in the buffer pool associated with the
    logical partition. Mark them as unused.
    If any are locked, print a debug message in debug mode to warn the
    programmer.
 
 Returns
    Nothing
****************************************************************************/
void pc_free_all_blk(LPARTITION *plpart)                                /*__fn__*/
{
	BLKBUFF *pblk;

	/* Get or init the block pool */
	pblk = pc_blkpool(plpart);

	OS_CLAIM_FSCRITICAL()
	while (pblk) {
		if (pblk->plpart == plpart) {
			if (pblk->use_count) {
				pc_report_error(PCERR_BLOCKLOCK);
			}
			pblk->use_count = 0;
			pblk->plpart = 0;
		}
		pblk = pblk->pnext;
	}

	OS_RELEASE_FSCRITICAL()

}

// Release buffers associated with sectors range
void pc_free_blk_range(
			LPARTITION *plpart, 	//	logical partition
			BLOCKT 		sectorRangeStart, 	// 	start of sector range to free
			int 		count		// 	size of sector range to free
			)   
{
	XDEBUG_DEFINE_FUNC(pc_free_blk_range) 
	BLKBUFF *pblk;
	BLOCKT sector_range_end = sectorRangeStart + count;
	pblk = pc_blkpool(plpart);

	OS_CLAIM_FSCRITICAL()
	while (pblk) {
		if ((pblk->plpart == plpart) && (pblk->blockno >= sectorRangeStart) && (pblk->blockno < sector_range_end))  {
			if (pblk->use_count > 0){
				pc_report_error(PCERR_BLOCKLOCK);
			}
			pblk->use_count = 0;
			pblk->plpart = 0;
		}
		pblk = pblk->pnext;
	}

	OS_RELEASE_FSCRITICAL()
}

/*****************************************************************************
    PC_FREE_BUF - Unlock a block buffer.
 
Description
    Give back a buffer to the system buffer pool so that it may
    be re-used. If was_err is TRUE this means that the data in the
    buffer is invalid so discard the buffer from the buffer pool.
 
 
 Returns
    Nothing
 
***************************************************************************/

/* Free a buffer by unlocking it. If waserr is true, zero out the
    lpartition number so the erroneous data is not cached. */
void pc_free_buf(BLKBUFF *pblk, int waserr)                     /*__fn__*/
{
	OS_CLAIM_FSCRITICAL()
	if (pblk) {
	    if (pblk->use_count){
			pblk->use_count -= 1;
	    }
		/* If the buffer is corrupted we null the buffer. This is safe even
		    in a multitasking environment because the region of the disk
		    containing the block is always locked exclusively when buffer
		    writes are taking place */
		if (waserr){
			pblk->plpart = 0;
	        }

        }
	OS_RELEASE_FSCRITICAL()
}

/***************************************************************************
    PC_INIT_BLK - Zero a BLKBUFF and add it to the buffer pool
Description
    Allocate and zero a BLKBUFF and add it to the to the buffer pool.
 
    Note: After initializing you "own" the buffer. You must release it by
    calling pc_free_buf() before it may be used for other blocks.
 
 Returns
    Returns a valid pointer or NULL if no core.
 
****************************************************************************/
XTVFSSTATUS pc_init_blk(LPARTITION *plpart, BLOCKT blockno, BLKBUFF **pblk)                /*__fn__*/
{
	XTVFSSTATUS ret;

	if ( !plpart || (blockno >= GET_NUMSECS(plpart)) ) {
		set_errno(XTVFS_E_ARGUMENT);
		return(XTVFS_E_ARGUMENT);
	} else {
		int pbufValid;
		ret = pc_alloc_blk(pblk, plpart , blockno, &pbufValid );
		if(ret) {
			set_errno(ret);
			return ret;
		}
		if (pblk) {
			pc_memfill((*pblk)->data, 512, '\0');
		}
		set_errno(XTVFS_SUCCEED);
		return (XTVFS_SUCCEED);
	}
}
/****************************************************************************
    PC_READ_BLK - Allocate and read a BLKBUFF, or get it from the buffer pool.
 
Description
    Use plpart and blockno to determine what block to read. Read the block
    or get it from the buffer pool and return the buffer.
 
    Note: After reading, you "own" the buffer. You must release it by
    calling pc_free_buf() before it may be used for other blocks.
 
 Returns
    Returns a valid pointer or NULL if block not found and not readable.
 
*****************************************************************************/

XTVFSSTATUS pc_read_blk(LPARTITION *plpart, BLOCKT blockno, BLKBUFF **pblk)                /*__fn__*/
{
	int			found_buffer;
	XTVFSSTATUS ret;
	XDEBUG_DEFINE_FUNC(pc_read_blk); 

	if ( !plpart ) {
		set_errno(XTVFS_E_ARGUMENT);
		return(XTVFS_E_ARGUMENT);
	}

	ret = pc_alloc_blk(pblk, plpart , blockno, &found_buffer);
    
	if ((!ret) && *pblk) {
		if (!found_buffer) {
			/* We allocated a buffer but it doesn't have valid data
			    read it in. If the read fails throw the buffer away */
			if (!devio_read(LPART_TO_PPART_NUMBER(plpart),  blockno, (*pblk)->data, (int) 1, FALSE)) {
				/* oops: Error, Discard the buffer */
				XDEBUG_ERROR_3 (0u, " pc_read_blk , ppartno = %d,(" XSECTOR_FORMAT_STRING ", 0x%p): devio_read failed ", LPART_TO_PPART_NUMBER(plpart),blockno, *pblk);
				pc_free_buf(*pblk, TRUE);
				*pblk = 0;
				ret = XTVFS_E_HARDWARE;
			}
		}
	}
	return(ret);
}

/****************************************************************************
    pc_read_boot_sector - get boot sector.
 
Description
   Read boot sector from sector 0, and if failed try read from his backup.

    ppartno: in: the disk identifier
    pBootSector: out: a pointer to a boot sector.
    
    Note: After reading, you "own" the buffer. You must release it by
    calling pc_free_buf() before it may be used for other blocks.
 
 Returns
    Returns a valid pointer or NULL if sector 0 and his backup not readable.
 
*****************************************************************************/

XTVFSSTATUS pc_read_boot_sector(int ppartno, BLKBUFF **pBootSector)                /*__fn__*/
{
	XTVFSSTATUS 	status = XTVFS_ERROR;
	XTVFSSTATUS 	status_scratch_blk;
	unsigned long  	boot_sector_backup ;
	XDEBUG_DEFINE_FUNC(pc_read_boot_sector); 

	status_scratch_blk = pc_scratch_blk(pBootSector);
	XERR_GO(status_scratch_blk == XTVFS_SUCCEED);

	XERR_GO( NULL != (*pBootSector)->data);

	if(pc_getpprt(ppartno,FALSE)->isFourKLayout){
		boot_sector_backup = BOOT_SECTOR_4K_LAYOUT_BACKUP;
	}else{
		boot_sector_backup = BOOT_SECTOR_BACKUP;
	}
	
	if(!devio_read(ppartno, 0 , (*pBootSector)->data, 1, FALSE))//read boot sector
	{
		if(!devio_read(ppartno, boot_sector_backup , (*pBootSector)->data, 1, FALSE))//read boot sector from backup
		{
			status = XTVFS_E_HARDWARE;
			XERR_GO(status == XTVFS_SUCCEED);
		}
	}
	
	status = XTVFS_SUCCEED;
	
XDEBUG_EXIT_POINT
	return(status);
}


/***************************************************************************
    PC_WRITE_BLK - Flush a BLKBUFF to disk.
Description
    Use plpart and blockno information in pblk to flush it's data buffer
    to disk (the write to the disk is verifired by the disk)
 
 Returns
    Returns TRUE if the write succeeded.
****************************************************************************/
/* Write */
int pc_write_blk(BLKBUFF *pblk)                                 /*__fn__*/
{
	int ret_val;

	if (!pblk || !pblk->plpart) {
		return(FALSE);
	}
	ret_val = devio_write(LPART_TO_PPART_NUMBER(pblk->plpart),pblk->blockno, pblk->data, (int) 1, FALSE);
	return(ret_val);
}

/***************************************************************************
    PC_WRITE_BLK_NO_VERIFY - Flush a BLKBUFF to disk.
Description
    Use plpart and blockno information in pblk to flush it's data buffer
    to disk.
 
 Returns
    Returns TRUE if the write succeeded.
****************************************************************************/
int pc_write_blk_no_verify(BLKBUFF *pblk)                                 /*__fn__*/
{
	int ret_val;

	if (!pblk || !pblk->plpart) {
		return(FALSE);
	}
	ret_val = devio_write(LPART_TO_PPART_NUMBER(pblk->plpart),pblk->blockno, pblk->data, (int) 1, FALSE);
	return(ret_val);
}


/***************************************************************************
    PC_SCRATCH_BLK - Return a block for scratch purposes.
Description
    Use the block buffer pool as a heap of 512 byte memory locations
    When done call void pc_free_buf(pblk, TRUE) to clean up
 
 Returns
    Returns a blkbuf if one is available or NULL
****************************************************************************/
extern LPARTITION *scratch_plpart;  /* See bss.c */

/* Write */
XTVFSSTATUS pc_scratch_blk(BLKBUFF **pblk)                                   /*__fn__*/
{
	int bfound;
	XTVFSSTATUS ret;
/*    OS_CLAIM_FSCRITICAL()*/
/*    OS_RELEASE_FSCRITICAL()*/
/*    pc_alloc_blk(&pblk, scratch_plpart, BLOCKEQ0);*/
	ret = pc_alloc_blk(pblk, scratch_plpart, BLOCKEQ0, &bfound);
	assert((!ret && *pblk));
	if(!*pblk) {
		set_errno(XTVFS_E_NO_MEM);
		ret = XTVFS_E_NO_MEM;
	}
	return ret;
}
/****************************************************************************
    pc_init_blks - init the blocks pool 
 
Description
    
 
 Returns
    Nothing
****************************************************************************/

void pc_init_blks_pool(void)                            
{
	int i =0;
	int j = 0;
	unsigned long bufStart;
	
	/* Zero block buffer pool data */
	useindex = 0;
  	mem_buff_pool = 0;
	/*Reg. layer should return the default alignment value*/
	mem_buff_pool   = (byte *)  XtvfsAlignBuffer(0,_mem_buff_pool);
	/* Initialize the block buffer array */
	for (i = 0, j = 1; i < (NBLKBUFFS-1); i++, j++) {
		pc_memfill(&mem_block_pool[i], sizeof(BLKBUFF) , (byte) 0);
		/* Assign buffers and align them according to BUFFER_ALIGNMENT */
		if(i==0) {
			/*Reg. layer should return the default alignment value*/
			bufStart = XtvfsAlignBuffer(0,mem_buff_pool);
			mem_block_pool[i].data = (byte *)bufStart;
		} else {
			/* After the first one, the remaining buffers will automatically be aligned */
			mem_block_pool[i].data = mem_block_pool[i-1].data + BUF_SIZE;
		}
		mem_block_pool[i].pnext = mem_block_pool + j;
	}
	pc_memfill(&mem_block_pool[NBLKBUFFS-1], sizeof(BLKBUFF) , (byte) 0);
	mem_block_pool[NBLKBUFFS-1].pnext = 0;
	mem_block_pool[NBLKBUFFS-1].data = mem_block_pool[NBLKBUFFS-2].data + BUF_SIZE;
}





