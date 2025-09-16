/*functions, reqire new implementation for the kernel*/

/*from block.c*/

/*    Find existing or create an empty block in the buffer pool.*/
XTVFSSTATUS pc_alloc_blk(BLKBUFF **ppblk, LPARTITION *plpart, BLOCKT blockno, int *pbufValid);

/* Free a buffer by unlocking it. If waserr is true, zero out the
    drive number so the erroneous data is not cached. */
void pc_free_buf(BLKBUFF *pblk, int waserr);

/* Release all buffers associated with a logical partition*/
void pc_free_all_blk(LPARTITION *plpart);

/* Allocate and read a BLKBUFF, or get it from the buffer pool.*/
XTVFSSTATUS pc_read_blk(LPARTITION *plpart, BLOCKT blockno, BLKBUFF **pblk);

/* Flush a BLKBUFF to disk.*/
int pc_write_blk(BLKBUFF *pblk);


/*from lowl.c*/

/* swap in the page containing index                   */
dword* pc_pfswap(LPARTITION *plpart, CLUSTERTYPE index, int for_write);

/*for deletion task*/
/*rewrite XtvfsTask using Kernel timer and the sceduler task queue. */

/* bss.c*/
/*take off _mem_buff_pool*/

/*FatInit.c*/
// take off _fat_drive_pool