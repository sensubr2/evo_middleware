/*
* EBS - RTFS (Real Time File Manager)
*
*
* Copyright EBS Inc. 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/******************************************************************************
    PC_MEMRY - System specific memory management routines.
 
Summary
    All global memory management occurs in this file including:
 
        .  Declaration of globals
        .  Initialization of systemwide lists and tables.
        .  Optional de-allocation of systemwide lists and tables.
 
******************************************************************************/

#include "xtvdisk.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("pc_memry.c",XFS)

unsigned long XtvfsAlignBuffer(int diskno,void* p)
{
	unsigned long align;
	XTVFS_DiskRequiredAlignment(diskno,&align, 0); /* align is a bit mask of the alignment, i.e.: 
					 if buffer should be aligned to 8 align will be 0b0111 
					 sector size is not required */
	return ((unsigned long)p + align) & (~align);
	/*  return (((unsigned long)p + BUFFER_ALIGNMENT - 1) / BUFFER_ALIGNMENT) * BUFFER_ALIGNMENT;*/
}

/**************************************************************************
    PC_NUSERFILES -  Return total number of uses allowed in the system
 
	\-Description
		This routine returns the number of user in the system
 
	\-Returns
		The maximum number of users
*****************************************************************************/
int pc_num_users(void)                                  /* __fn__ */
{
	return(NUM_USERS);
}

/**************************************************************************
    PC_NUSERFILES -  Return total number of userfiles alloed in the system
 
	\-Description
		This routine returns the number of user files in the system
 
	\-Returns
		The maximum number of files can be opened by users
*****************************************************************************/

int pc_nuserfiles(void)                                 /* __fn__ */
{
	return(NUSERFILES);
}

int pc_mem_check()
{
	XDEBUG_DEFINE_FUNC(pc_mem_check)
	int		i, j;
	DROBJ   *pobj = 0;
	BLKBUFF *pbuf = 0;
	FINODE  *pinode = 0;
    PC_FILE *pfile = 0;
	int		ret = 1;

	
	pbuf = pc_blkpool(0) ;
	OS_CLAIM_FSCRITICAL()
   	pobj = pc_drobj_free_pool();
	pinode = pc_finode_free_pool();
	OS_RELEASE_FSCRITICAL()


	for(i = 0; pobj; i++) {
		pobj = (DROBJ*)pobj->plpart;
	}
	if( i < NDROBJS) {
		XDBG_Printf("\n pc_mem_check: i = %d < NDROBJS = %d\n",i , NDROBJS);
		ret = 0;
	}

	for(i = 0; pbuf;pbuf = pbuf->pnext ) {
		if((pbuf->plpart == 0) || (pbuf->use_count == 0)) {
			i++;
		} else {
			XDBG_Printf(" pc_mem_check: pbuf->plpart = %d != 0\n",pbuf->plpart);
			ret = 0;
		}
	}
	if( i < NBLKBUFFS) {
		XDBG_Printf(" pc_mem_check: i = %d < NBLKBUFFS = %d\n",i , NBLKBUFFS);
		ret = 0;
	}

	for (i = 0; i < NUSERFILES; i++) {
		pfile = pc_file_pool_item(i);      
		if(pfile->is_free != TRUE) {
			XDBG_Printf("pc_mem_check: mem_file_pool[%d].is not free \n",i );
			ret = 0;
		}
	}

	for(i = 0; pinode && (i <= NFINODES); i++)
		pinode = pinode->pnext;
	if( i < NFINODES) {
		XDBG_Printf(" pc_mem_check: i = %d < NFINODES = %d\n",i , NFINODES);
		ret = 0;
	} else if( i > NFINODES) {
		XDEBUG_WARNING_2(0u," pc_mem_check: i = %d > NFINODES = %d !!!",i , NFINODES);
		ret = 0;
	}
	j = 0;
	for(i = 0; i < NFINODES; i++) {
		j+=pc_finode_item(i)->opencount;
		/*
				if(mem_finode_pool[i].opencount > 0){
				    XDBG_Printf(" opencount %d %s, block %d, index %d \n ", mem_finode_pool[i].opencount, mem_finode_pool[i].fname, mem_finode_pool[i].my_block, mem_finode_pool[i].my_index);
				}
		*/
	}
	if(j) {
		XDBG_Printf(" pc_mem_check: open inode count %d != 0\n", j);
		ret = 0;
	}
	if(ret) {
		XDBG_Printf(" pc_mem_check: OK\n");
	}
	return ret;
}
/*
byte* GetBuf(BLKBUFF *pblk)
{
	return(pblk->pData);
}
*/
