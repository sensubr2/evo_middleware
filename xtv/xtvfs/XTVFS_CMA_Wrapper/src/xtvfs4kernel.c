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
	File:			xtvfs4kernel.c
	Description: 
  	XTVFS functionality necessary for kernel, but absent in xtvfs_api.h  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <linux/fs.h>
#include <linux/kernel.h>
#include <linux/buffer_head.h>
#include <linux/string.h>
#include <linux/version.h>
/* project include files */
#define stat _stat
#include "xtvdisk.h"
#undef stat
#include "inout.h"
#include "dosinode.h"
#include "xtvfs_cma_wrap.h"
#include "bda.h"
#include "xi64ll.h"
#include "xtvfs_iinode.h"
#include "extmanager.h"
#include "extent.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
extern struct timezone sys_tz;
extern int XtvfsUsedBlocksGet(void);
XDEBUG_DEFINE_FILE("xtvfs4kernel.c", XFS)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XTVFSSTATUS GetFreeContiguousBlocksData(xtvfsFile handle, XI64* numbytes,LBA *lba);
static XTVFSSTATUS GetContiguousAllocatedBlocksData (PC_FILE *pfile, XI64* poffset, XI64* pnumbytes, LBA * lba);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*---------------------------------------------------------------------------*/
static BLKBUFF* BufRead(int ppartno, XSECTOR block)
/*!<
  \Description: read sector
  \Parameters: 
      \- block :in, sector number
      \- ppartno:in, partition number
  \Returns: pointer to BLKBUFF struct, including buffer with readden data. 
			Should be freed after use.
			0 on error
\*---------------------------------------------------------------------------*/ 
{
	LPARTITION    *plpart = 0;
	BLKBUFF	      *pbuff;
	XTVFSSTATUS	  ret;
	
	/* TODO :  Currently we get the the plpart of partition 0 i.e. only internal partition is supported.
	           This should be changed to support external disk by receiveing ppartno as parameter
			   to this function
			   Please note that the third parameter of pc_prtno2prt instruct whther to check that the partition is mounted
	*/

   /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE); 
	if (!plpart) {
		printk("XTVFS::BufRead, ppartno = %d, Null data logical partition !!!!!\n",ppartno);
		return 0;
	}
	ret = pc_read_blk(plpart, block, &pbuff);
	if (ret) {
		printk("\n BufRead: pc_read_blk  failed, ret= 0x%x !!!!! \n", ret);
		return 0;
	}
	return pbuff;
}


/*---------------------------------------------------------------------------*/
static FINODE* InodeGet(int ppartno,  XSECTOR block, unsigned int index,
                  BLKBUFF** ppbuff, int* pb_myNode)
/*!<
  \Description: Find finode, defined by block index in cache, if not found, read from disc   
  \Parameters:  
  \- ppartno:	in, partition number
  \- block		:in: directory sector 
  \- index		:in: index of dosinode  
  \- ppbuff		:out: if not equal to 0, RAM copy of sector block, should be freed by caller after use.  
  \- pb_myNode	:out: 1, if finode was allocated (should free) 
  \Returns:  finode on sucess;
			0 on failure
  \*---------------------------------------------------------------------------*/ 
{
	DOSINODE*  pi;
	FINODE*	   pfinode;
	LPARTITION *plpart = 0;
	
	*pb_myNode = 0;
	*ppbuff = 0;

	
	/* TODO :  Currently we get the the plpart of partition 0 i.e. only internal partition is supported.
	           This should be changed to support external disk by receiveing ppartno as parameter
			   to this function
			   Please note that the third parameter of pc_prtno2prt instruct whther to check that the partition is mounted
	*/

   /* Get Pointer to the structure of data partition */
	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE); 
	if (!plpart) {
		printk("XTVFS::InodeGet, ppartno = %d, Null data logical partition !!!!!\n",ppartno);
		return 0;
	}
		/* search in inode cache */
	pfinode = pc_scani( plpart, block, index);
	if(pfinode) {	/* found */
		return pfinode;
	}
	/* finode did not found - allocate new and read */
	*ppbuff = BufRead(ppartno, block);
	if(!*ppbuff) {
		printk("InodeGet: BufRead failed, block = "XSECTOR_FORMAT_STRING " !!!\n", block);
		return 0;
	}
	pfinode = pc_memory_finode();
	if(!pfinode) {
		printk("\n InodeGet: no free finodes !!!!! \n");
		pc_free_buf(*ppbuff, 0);
		return 0;
	}
	*pb_myNode = 1;
	pi = (DOSINODE *) &((*ppbuff)->data[0]);
	pc_dos2inode( pfinode, (pi + index));
	pc_marki(pfinode, plpart, block, index);
	pfinode->opencount = 1;
	return pfinode;
}


/*---------------------------------------------------------------------------*/
DROBJ* DrobjGetByAddress(int ppartno,  XSECTOR block, unsigned int index)
/*!<
  \Description: Find a file or directory on disk according its DOSDIR placement on disk and return a DROBJ
  \Problem: For directories we should set pobj->blkinfo.my_frstblock, which is unknown for non-roots.
			We will set it to beginning of the cluster, including this dosinode. 
			This is correct, providing next assumption:
  \Assumption: non-root directory is not bigger then 1 cluster.
  \Parameters:
  	  \- ppartno:in : partition number
      \- block : in : DOSDIR placement sector
      \- index : in : DOSDIR placement index in sector
  \Returns: DROBJ* of found file or directory on success,
			0 on failure
\*---------------------------------------------------------------------------*/ 
{
	DROBJ*		pobj = 0;
	FINODE*		pinode;
	XTVFSSTATUS stat = XTVFS_SUCCEED;
	BLKBUFF*	pbuff = 0;
	int		b_myNode;
	unsigned long cluster;
	LPARTITION    *plpart;

	/* TODO :  Currently we get the the plpart of partition 0 i.e. only internal partition is supported.
	           This should be changed to support external disk by receiveing ppartno as parameter
			   to this function.
			   Please note that the third parameter of pc_prtno2prt instruct whther to check that the partition is mounted
	*/

	/* check for root */
	if((block == 0UL) && (index == 0)) {
		return pc_get_root( pc_prtno2prt(ppartno,DATA_PARTITION,FALSE));
	}
	/* find name */
	pinode = InodeGet(ppartno, block, index, &pbuff, &b_myNode);
	if(!pinode) {
		printk("\n DrobjGetByAddress: InodeGet failed !!!!! \n");
		return 0;
	}
#ifdef XTVFS_FULL_DEBUG
	printk("\n DrobjGetByAddress: InodeGet succeded  \n");
#endif
	/* allocate and fill pobj */
#ifndef MULTIPLE_DISK
	plpart = pc_prtno2prt(0, STREAM_PARTITION, 0);
#else
error: multiple disks are not supported yet 
#endif
	pobj = pc_allocobj(plpart);
	if(0 == pobj) {
		printk("\n DrobjGetByAddress: pc_allocobj failed !!!!! \n");
	}else {
#ifdef XTVFS_FULL_DEBUG
		printk("\n DrobjGetByAddress: allocobj succeded  \n");
#endif
		pc_free_memory_inode(pobj->finode);
		pobj->finode = pinode;
		/* TODO :  Currently we get the the plpart of partition 0 i.e. only internal partition is supported.
				   This should be changed to support external disk by receiveing ppartno as parameter
				   to this function
				   Please note that the third parameter of pc_prtno2prt instruct whther to check that the partition is mounted
		*/

	   /* Get Pointer to the structure of data partition */
		pobj->plpart = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE); 

		cluster      = pc_sec2cluster(pobj->plpart, block);
#ifdef XTVFS_FULL_DEBUG
		printk("\n DrobjGetByAddress: pc_sec2cluster succeded  \n");
#endif
		pobj->blkinfo.my_frstblock	= pc_cl2sector(pobj->plpart, cluster);
#ifdef XTVFS_FULL_DEBUG
		printk("\n DrobjGetByAddress: pc_cl2sector succeded  \n");
#endif
		pobj->blkinfo.my_block		= block;
		pobj->blkinfo.my_index		= index;
		pobj->isroot				= FALSE;
		/* if we didn't got pbuff from InodeGet, read it now */ 
		if(0 == pbuff) {
#ifdef XTVFS_FULL_DEBUG
			printk("\n DrobjGetByAddress: calling pc_read_blk  \n");
#endif
			stat = pc_read_blk(pobj->plpart, pobj->blkinfo.my_block, &pbuff);
			if(XTVFS_SUCCEED != stat) {
				printk("\n DrobjGetByAddress: pc_read_blk failed stat = 0x%x !!!!! \n", stat);
			}
#ifdef XTVFS_FULL_DEBUG
			else {
				printk("\n DrobjGetByAddress: pc_read_blk succeded  \n");
			}
#endif
		}
		if(XTVFS_SUCCEED == stat) {
			pobj->pblkbuff = pbuff;
			return pobj;	/* normal return */
		}
	}
/* failed, free_all */
#ifdef DEBUG
	printk("\n DrobjGetByAddress: calling pc_freei  \n");
#endif
	pc_freei(ppartno, pinode);
#ifdef DEBUG
	printk("\n DrobjGetByAddress: pc_freei succeeded  \n");
#endif
	if(0 != pbuff) {
		pc_free_buf(pbuff, 0);
	}
	return 0;
}


#undef FNAME_
#define FNAME_ "XTVFS_InodeWrite"
#undef FTIME_
#define FTIME_ XTVFS_InodeWrite_Time_
/*---------------------------------------------------------------------------*/
int  XTVFS_InodeWrite(struct inode *pinode)
/*!<
  \Description: Update/write file inode  on disc
  \Parameters: 
  	  \- pinode 		: in, VFS file inode	
  \Returns: - Linux ERROR on failure. 
			- 0 on success
\*---------------------------------------------------------------------------*/ 
{
	unsigned long FTIME_;
	DOSINODE *pi;
	FINODE*	  pfinode;
	char	  finode_file_name[16];
	char	  pinfo_file_name[16];
	BLKBUFF*  pbuff = 0;
	int       b_my_inode = 0, retval;
	int       ret = 0;
	int       status = XTVFS_SUCCEED; /* needed for In */
	int       ppartno;
	XI64      xisize;
	XSECTOR sector = SECTOR(pinode->i_ino);
	unsigned int num = NUM(pinode->i_ino);
	struct xtvfs_inode_info* pinfo;
	loff_t	i_size;

	ppartno = BDAGetIndexBySb(pinode->i_sb);
	if(ppartno < 0){
		printk("\n XtvfsWriteInodeNoLock: Superblock not found, pinode = %p !!!!!", pinode);
        return -EFAULT;
	}
	pinfo = InodeGetXtvfsInfo(pinode);
	In(ppartno)
	pfinode = InodeGet(ppartno,  sector, num, &pbuff, &b_my_inode);
	if(pfinode){
		pc_mfile(finode_file_name, pfinode->fname, pfinode->fext);
		pc_str2upper(pinfo_file_name, pinfo->i_name);
		if (strcmp(finode_file_name, pinfo_file_name)!= 0){ /* incorrect mapping of inode (see MSCQ1070593) */
			printk("XTVFS_InodeWrite: bad map of inode: pinfo name = %s  finode name = %s \n",
				    pinfo->i_name, finode_file_name);
			ret = -EFAULT;
			if(pbuff){ /* reset buff to avoid update date/time */
				pc_free_buf(pbuff, 1);
				pbuff = 0;
			}
		}else{ 
			if(!pinfo->i_bstream){ /* we do it only for data, because for stream i_size is max offset, not fsize */
				i_size = i_size_read(pinode);
				loff_t2XI64(&xisize, &i_size);
				pfinode->fsize = xisize;
			}
			if( (pfinode->fname[0] != PCDELETE) && (!pbuff)) {    /* cashed finode used - have now to read the sector */
#ifdef DEBUG
				printk("\n XTVFS_InodeWrite: calling  BufRead(" XSECTOR_FORMAT_STRING ")", sector );
#endif
				pbuff = BufRead(ppartno, sector);
				if(!pbuff) {
					printk("XTVFS_InodeWrite: BufRead failed, sector = " XSECTOR_FORMAT_STRING " !!!\n", sector);
			        ret = -EFAULT;
				}
			}
		}
	} else {
		printk("XTVFS_InodeWrite: InodeGet failed !!!\n");
		ret = -EFAULT;
	}
	if(pbuff){
		/* update date/time */
		
		TranslateUnixDate2dos(pinode->i_atime.tv_sec, &pfinode->ftime, &pfinode->fdate);
		pi = (DOSINODE *) &pbuff->data[0];
		pc_ino2dos(&(pi[num]), pfinode);

		retval = pc_write_blk(pbuff);
		if(!retval){
#ifdef DEBUG
			printk("\n ERROR: XTVFS_InodeWrite:  pc_write_blk sector " XSECTOR_FORMAT_STRING " failed", pbuff->blockno);
#endif
			ret = -EFAULT;
		}
		pc_free_buf(pbuff, (int)(!retval));
		
	}
	if(pfinode){
		pc_freei(ppartno, pfinode);
	}
	Out(ppartno, FNAME_,  FTIME_);
	return ret;
}



#undef FNAME_
#define FNAME_ "XTVFS_InodeRead"
#undef FTIME_
#define FTIME_ XTVFS_InodeRead_Time_
/*---------------------------------------------------------------------------*/
int XTVFS_InodeRead(int sbno, XSECTOR sector, unsigned int num, char* fullPath, 
time_t* punixTime, unsigned int* ptype, loff_t* psize, unsigned long* pblocks, char* name )
/*!<
  \Description: read file inode according its dosdir placement on disc.
  \Parameters: 
  	  \- sbno 		: in, superblock number in the table	
      \- sector		: in,  dosdir placement sector
      \- num		: in,  dosdir placement index
	  \- fullPath	: in,   file full path to get max offset from extent file for stream
      \- punixTime	: out, last access time
      \- ptype		: out, XTVFS file attributes.
      \- psize		: out, file size
      \- name		: out, file name
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	unsigned long FTIME_;
	DROBJ*  pobj;
	FINODE*	pfinode = 0;
	int     status = XTVFS_SUCCEED;
	XI64	alocated_size;
	int     ppartno;
	XI64	total_written_bytes, size_from_extent;
	LPART_TYPE lpart_type = DATA_PARTITION;
	LPARTITION* plpart;
	XLONG  high;

	ppartno = sbno;
	In(ppartno)
	pobj = DrobjGetByAddress(ppartno,  sector, num);
	if(pobj) {
		pfinode = pobj->finode;
		if(!pfinode) {
			printk("XTVFS_InodeRead: pfinode = 0 !!!\n");
		}
	}else{
		printk("XTVFS_InodeRead: DrobjGetByAddress failed !!!\n");
	}

	if(pfinode) {
		#ifdef DEBUG
		printk("\n XTVFS_InodeRead: reading  inode " XSECTOR_FORMAT_STRING ", name = %s.%s, fattr = 0x%x \n",
			sector, pfinode->fname, pfinode->fext, pfinode->fattribute);
		#endif
	
		FinodeGetMaxOffset(pobj, &total_written_bytes);
		*ptype = pfinode->fattribute;
		if(*ptype & AVFS){
			lpart_type = STREAM_PARTITION;
			if(pfinode->opencount <= 1){
			status = GetSizeFromExtentFile(fullPath, &size_from_extent, ILLEGAL_CONTEXT);			
			XtvfsCalculateTotalWrittenBytes(ppartno, &size_from_extent, 
										&pobj->finode->fsize, &total_written_bytes);	
			}
		}
		XI642loff_t(psize, &total_written_bytes);
		
		plpart = pc_prtno2prt(ppartno, lpart_type, FALSE);
		RoundBytesToClusterSize(plpart, &alocated_size, &pfinode->fsize, 1);
		XI64ShiftR(&alocated_size, &alocated_size, SECTOR_SIZE_LOG);
		XI64GetLong(&alocated_size, &high, pblocks);
		*punixTime	= TranslateDosDate2Unix(pfinode->ftime, pfinode->fdate);
		pc_mfile(name, pfinode->fname, pfinode->fext);
	} 
	
	if(pobj){
		pc_free_buf(pobj->pblkbuff, 0);
		pc_freeobj(pobj);
	}
	Out(ppartno, FNAME_,  FTIME_);
#ifdef DEBUG
	printk("\n XTVFS_InodeRead:*psize = %lld, *pblocks = %lu\n",*psize, *pblocks);
	printk(" XTVFS_InodeRead:alocated_size = %s, fsize = %s\n",
			 XI64ToChar(&alocated_size), XI64ToChar1(&pfinode->fsize));
#endif
	if(status){
		printk("\n XTVFS_InodeRead:GetSizeFromExtentFile failed, stat = 0x%x, fullPath= %s!!!!!\n",
			status, fullPath);
		pfinode = 0;
	}
	return pfinode ? XTVFS_SUCCEED : XTVFS_ERROR;
}

/*---------------------------------------------------------------------------*/
void XTVFS_GetDataFromPobj(DROBJ* pobj, char* name, unsigned long *pino_num, unsigned int* pd_type)
{
/*!<
  \Description: Get Information from pobj
  \Parameters: 
      \- pobj		: in,  DROBJ* of the file
      \- name		: out, entry name, 
      \- pd_type	: out,	  entry type (directory or regular file ) 
      \- pino_num	: out,	  linux inode number.
  \Returns: 
\*---------------------------------------------------------------------------*/ 
	pc_mfile(name, pobj->finode->fname, pobj->finode->fext);
	*pd_type = pc_isadir(pobj) ? DT_DIR : DT_REG;
	*pino_num = INODE(pobj->blkinfo.my_block, pobj->blkinfo.my_index);
}

#undef FNAME_
#define FNAME_ "XTVFS_ReadDir"
#undef FTIME_
#define FTIME_ XTVFS_XTVFS_ReadDir_Time_
/*---------------------------------------------------------------------------*/
int XTVFS_ReadDir(int sbno, XSECTOR sector, unsigned int num, struct  drobj** ppmom, struct drobj** ppobj, char* name,
                  unsigned int* pd_type, unsigned long *pino_num)
/*!<
  \Description: Get Directory element according directory dosdir placement on disc
	First time for directory call with *ppmom = 0 and * ppobj;
	Every call will return next entry in the directory
	To finish the directory exploration after succesfull call(s) call with name = 0
	After failed call don't call with name = 0
  \Parameters: 
      \- sector		: in,	  dosdir placement sector
      \- num		: in,	  dosdir placement index
      \- ppmom		: in/out, directory DROBJ*
      \- ppobj		: in/out, entry DROBJ*blocs_count_end - blocs_count_start
      \- name		: in/out, entry name, if name = 0, end directory exploration
      \- pd_type	: out,	  entry type (directory or regular file ) 
      \- pino_num	: out,	  linux inode number.
  \Returns: 
\*---------------------------------------------------------------------------*/ 
{
	DROBJ*	  pobj_next = 0;
	int		ret = 0;
	unsigned long FTIME_;
	int            	status;
	int       ppartno = sbno;
	#ifdef DEBUG
	printk ("SZ@NDS XTVFS_ReadDir started\n");
	#endif 

	In(ppartno)
	if(!(*ppmom)) {	/* find directory DROBJ */
		*ppmom = DrobjGetByAddress(ppartno, sector,num);
		if(!*ppmom) {
			printk ("SZ@NDS DrobjGet failed\n");
			name = 0;
			ret = -ENOMEM;
		}
	} 
	if(name) {	/* find next entry */
		pobj_next = pc_get_inode(*ppobj, *ppmom, "*", "", 1);
		if(pobj_next) {
			if(IsFileExtent(pobj_next) || IsFileHidden(pobj_next)){ /* skip .EXT and hidden files*/
				pobj_next = pc_get_inode(pobj_next, *ppmom, "*", "", 1);
			}
		}
		if(pobj_next) {
			*ppobj = pobj_next;
			XTVFS_GetDataFromPobj(pobj_next, name, pino_num, pd_type); 
			ret = 0;
			#ifdef DEBUG
			printk ("SZ@NDS XTVFS_ReadDir name = %s, block = " XSECTOR_FORMAT_STRING ", index = %d\n",name, pobj_next->blkinfo.my_block, pobj_next->blkinfo.my_index );
			#endif

		} else {
			name = 0;
		}
	}

	if(!name ) { /* close exploration */
		if(*ppobj){
			pc_free_buf((*ppobj)->pblkbuff, FALSE);
			pc_freeobj(*ppobj);
		}
		if(*ppmom){
			pc_free_buf((*ppmom)->pblkbuff, FALSE);
			pc_freeobj(*ppmom);
		}
		if(!ret){
			ret = -EFAULT;
		}
	}
	Out(ppartno, FNAME_,  FTIME_);
#ifdef DEBUG
	printk ("SZ@NDS XTVFS_ReadDir finished ret = %d, *ppobj = 0x%p, *ppmom = 0x%p \n", ret, *ppobj, *ppmom);
	#endif 

	return ret;
}


unsigned int GetModificationTime(int handle, unsigned short *time, unsigned short *date) 
{
		PC_FILE *		pfile;
		pfile = pc_fd2file(handle, 0);
		if(!pfile){
			return 0U;
		}
		*time = (unsigned short) pfile->pobj->finode->ftime ; 
		*date = (unsigned short) pfile->pobj->finode->fdate ;
		return 1U; 
}

loff_t XtvfsGetBytes2Subtruct(int handle)
{
	PC_FILE* pfile;
	loff_t	clusters2subtruct;
	FINODE* pinode;
	loff_t  ret;

	pfile = pc_fd2file(handle, PO_WRONLY|PO_RDWR);
	if ( ! pfile ) {
		/* handle is not open for write ! */
		XDBG_Printf("\nSZ@NDS: XtvfsGetBytes2Subtruct: handle %d not open for write !!!!!\n", handle);
		return 0;
	}
	pinode = pfile->pobj->finode;
	clusters2subtruct = pinode->DeletedClusters;
	ret = clusters2subtruct * pfile->pobj->plpart->bytespcluster;
  #ifdef DEBUG
	printk("\n XtvfsGetBytes2Subtruct: %llu clusters = %llu bytes ", clusters2subtruct, ret );
  #endif  /* DEBUG */
    return ret;
}


#undef FNAME_
#define FNAME_ "XtvfsUpdateSize"
#undef FTIME_
#define FTIME_ XtvfsUpdateSize_Time_
/*---------------------------------------------------------------------------*/
XTVFSSTATUS XtvfsUpdateSize(int handle, loff_t size, int b_nonconditional, XSECTOR lba )
/*!<
  \Description: update PC_FILE->fptr, FINODE fsize 
  \Parameters: 
      \- handle : in : XTVFS file handle
      \- size : in : new file size 
      \- b_nonconditional : if 0, change only if size more then current size,
							if 1 - always
\*---------------------------------------------------------------------------*/
{
	PC_FILE* 	pfile;
	XI64     	xsize, xptr;
	int      		do_update;
	loff_t		clusters2subtruct;
	FINODE* 	pinode;
	int         ppartno = -1;
    unsigned long 	FTIME_;
	XTVFSSTATUS status = XTVFS_SUCCEED ;
	XDEBUG_DEFINE_FUNC(XtvfsUpdateSize);
	
	/*Get PC_FILE and check handle validity and related ppartno validity*/
	CHECK_PPART_NUMBER_BY_HANDLE(pfile, handle, PO_WRONLY|PO_RDWR, ppartno, "XtvfsUpdateSize")

	if ( ! pfile ) {
		/* handle is not open for write ! */
		XDBG_Printf("\nSZ@NDS: XtvfsUpdateSize: handle %d not open for write !!!!!\n", handle);
		return XTVFS_E_HANDLE;
	}
	pinode = pfile->pobj->finode;
	loff_t2XI64(&xptr, &size);
	In(ppartno)
	clusters2subtruct = pinode->DeletedClusters;
	size -= clusters2subtruct * pfile->pobj->plpart->bytespcluster;
	loff_t2XI64(&xsize, &size);
	do_update = XI64GR(&xsize, &pinode->fsize) || b_nonconditional;
  #ifdef DEBUG
	printk("\n XtvfsUpdateSize: size:  %lld, fsize = %s, do_update = %d, clusters2subtruct = %llu", size, XI64ToChar(&pfile->pobj->finode->fsize), do_update, clusters2subtruct);
  #endif  /* DEBUG */
	if(do_update){
		 OS_CLAIM_LOG_LPART(pfile->pobj->plpart->phpart->ppart_number)
		 if(XI64GR(&xsize, &pfile->pobj->finode->alloced_size)){
			XDEBUG_ERROR_5(0u, "new fsize=%s > AlSize=%s, old fsize=%s,"
				"finode = 0x%p, clusters2subtruct = %llu", 
				XI64ToChar(&xsize), XI64ToChar1(&pfile->pobj->finode->alloced_size),
				XI64ToChar2(&pfile->pobj->finode->fsize), pfile->pobj->finode, clusters2subtruct);
		}
		SetFsize(pfile->pobj, &xsize);
		   XI64Set(&pfile->fptr, &xptr);
			pfile->fptr_cluster = pc_sec2cluster(pfile->pobj->plpart, lba - GET_PPART_BASE(pfile->pobj->plpart->phpart));
			pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster); /* round down */
		status = pc_update_inode(pfile->pobj, TRUE, TRUE); /* update the changes on the disk */
		   /* there's nothing much to do if updates failed... */
#ifdef DEBUG
		if(XTVFS_SUCCEED != status){
		 	printk("\n XtvfsUpdateSize: pc_update_inode failed, stat = 0x%x", status);
			}
#endif	/* DEBUG */
		   OS_RELEASE_LOG_LPART(pfile->pobj->plpart->phpart->ppart_number)
	}
	Out(ppartno,FNAME_, FTIME_);
    return status;
}

void XtvfsUpdatePreallocateFlag(struct file* filp, loff_t size)
{
	PC_FILE* pcfile;
	struct xtvfs_file_info*  finfo;
	unsigned long size_in_sectors;

	finfo = (struct xtvfs_file_info*)filp->private_data;	
	pcfile = pc_fd2file(finfo->f_handle, PO_WRONLY|PO_RDWR);
	if ( ! pcfile ) {
		/* handle is not open for write ! */
		XDBG_Printf("\nSZ@NDS: XtvfsUpdatePreallocateFlag: handle %d, filp = 0x%x not open for write !!!!!\n", finfo->f_handle, filp);
		return;
	}
	size_in_sectors = ((unsigned long long)size + 511ULL)>>9 ;
	if(  finfo->f_offset_end >= (size_in_sectors + (unsigned int)g_StreamAllocationUnit)){
		pcfile->pobj->finode->openflags |= OF_PREALLOCATE;
	} else {
		pcfile->pobj->finode->openflags &= ~OF_PREALLOCATE;
	}
#ifdef DEBUG
	  printk("\n XtvfsUpdatePreallocateFlag: PreallocateFlag:  0x%x", pcfile->pobj->finode->openflags & OF_PREALLOCATE);
#endif	/* DEBUG */
	return;
}


/*---------------------------------------------------------------------------*/
int  XtvfsInodeCount(int handle)
/*!<
  \Description: Returns open count of finode
  \Parameters: 
      \- handle : in : file handle
  \Returns: open count of finode
\*---------------------------------------------------------------------------*/
{
	PC_FILE* pfile;

	pfile = pc_fd2file(handle,0);
	if ( ! pfile ) {
		return 0;
	}
	return pfile->pobj->finode->opencount;
}

#include <linux/limits.h>
#define XTVFS_4KER_LEVEL  "\n" KERN_NOTICE
#define GET_BLK_LEVEL "\n" KERN_NOTICE
#define  LOG_SECTOR_SIZE (9)  /* 2^9 = 512 bytes */


static XTVFSSTATUS GetFreeContiguousBlocksData(xtvfsFile handle ,XI64* numbytes,LBA *lba)
/*!<
  \Description: allocate contiguous space for file.
		It is assummed that seek operation was done before
		and all file pointers are at end of allocatted size/
  \Parameters:
      \- handle   : in , File handle.
      \- numBytes : in , desireable number of contiguous bytes.
                    out , actual number of contiguous bytes allocated.
      \- lba      : out , LBA address of the begining of contiguous section.
      \- pdmacompletecb : in , call back pointer - not in use currently.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat = XTVFS_SUCCEED;
    PC_FILE *		pfile = 0;
	XDRIVE *		pdrive;
	XI64            xnbytes, ltemp;
	long			high;
	unsigned long	low;
    unsigned long   n_blocks_need, block_in_cluster;
	CLUSTERTYPE		next_cluster;      /* FAT32 */
	CLUSTERTYPE		n_clusters;        /* FAT32 */
	int           ppartno = 0;
	XDEBUG_DEFINE_FUNC(GetFreeContiguousBlocksData)

	/* Preventive EOF check */
	*lba = 0;
	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"GetFreeContiguousBlocksData")

	pdrive = pfile->pobj->plpart->phpart->pdrive;
	high = 0;
	low = 0;
	XI64SetLong(&xnbytes, high, low);

	/* if the  file is zero sized make sure the current cluster pointer
	    is invalid */
	if (XI64Equal0(&pfile->pobj->finode->alloced_size)) {
		pfile->fptr_cluster = 0;
	}
	/*  pfile->fptr, pfile->fptr_block and pfile->fptr_cluster points are update due to GetContig ... call */
	/* need to allocate more contiguous space  at end of file */
	/* fptr is exactly on cluster boundry,  */
	/* allocate new space */
	/* how many bytes need to allocate? */
	XI64Set(&xnbytes, numbytes);
	/* Extending the file   */
	/* Translate number of required bytes to number of required sectors  */
	XI64SetLong(&ltemp, 0, 511);
	XI64Add(&ltemp, &ltemp, &xnbytes);
	XI64ShiftR(&ltemp, &ltemp, LOG_SECTOR_SIZE);
	XI64GetLong(&ltemp, &high, &n_blocks_need);
	block_in_cluster = (word) (n_blocks_need % pfile->pobj->plpart->secpalloc);
	/* how many clusters are left-
	*  assume 1 for the current cluster.
	*   subtract out the blocks in the current
	*   round up by adding secpalloc-1 and then
	*   divide by sectors per cluster
	*/
	n_clusters = (1 +
				  (((CLUSTERTYPE)n_blocks_need + block_in_cluster - 1)  /  (CLUSTERTYPE)pfile->pobj->plpart->secpalloc));
	/* Call pc_alloc_chain to build a chain up to n_cluster clusters long. 
	Return the first cluster in pfile->fptr_cluster and return the # of clusters in the chain.
	If pfile->fptr_cluster is non zero link the current cluster to the new one */
	n_clusters = pc_alloc_chain(pfile->pobj->plpart, &pfile->fptr_cluster, n_clusters);
#ifdef DEBUG
	if (!n_clusters) {
		printk("\n" KERN_ERR "GetFreeContiguousBlocks_data: pc_alloc_chain failed, !!!!!");
	}
#endif
	XERR_CHECK_RAISE(n_clusters, stat, XTVFS_ERROR);
	
	pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster);
	/* Calculate the last cluster in this chain.   */
	next_cluster = (CLUSTERTYPE) (pfile->fptr_cluster + n_clusters -1);/* FAT32 */
	/* link the chain to the directory object if just starting   */
	if (!pc_finode_cluster(pfile->pobj->plpart,pfile->pobj->finode))/* FAT32 */
		pc_pfinode_cluster(pfile->pobj->plpart,pfile->pobj->finode,pfile->fptr_cluster);/* FAT32 */
	/* calculate amount of bytes allcated   */
	XI64SetLong(&ltemp, 0L, n_clusters);
	XI64Mul(&xnbytes, &ltemp, &pfile->pobj->plpart->xbytespcluster);
	XI64Set(numbytes, &xnbytes);
	
	/* update allocated  size   */
	XI64Add(&ltemp, &pfile->pobj->finode->alloced_size, &xnbytes);
	SetAlSize(pfile->pobj, &ltemp); 

	*lba = pfile->fptr_block + block_in_cluster;
	/*	Can asign exact number of blocks in call below */
	XERR_CHECK_RAISE((X_OK == MapLba(ppartno, lba, 1)), stat, XTVFS_ERROR);
	
	/* seek to EOF */  /* TBD may more efficient seek to the beginning of the last cluster */
	pfile->fptr_cluster = next_cluster;
	pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster) + pfile->pobj->plpart->secpalloc - 1;
	XI64SetLong(&ltemp, 0L, 1);
	XI64Sub(&pfile->fptr, &pfile->pobj->finode->alloced_size, &ltemp);
  
	pfile->needs_flush = TRUE;

XDEBUG_EXIT_POINT
#ifdef DEBUG
	printk("\n" KERN_WARNING "GetFreeContiguousBlocks_data : stat = 0x%x, numbytes = %s\n", stat, XI64ToChar(numbytes) );
#endif
	return stat;
}

	/*---------------------------------------------------------------------------*/
	static XTVFSSTATUS GetContiguousAllocatedBlocksData (PC_FILE *pfile, XI64* poffset, 
						XI64* pnumbytes, LBA * lba)
	/*!<
	  \Description: get the lba of the file offset and the amount of contiguous bytes. 
  					The file pointers will move to end of region 
					(min(poffset + pnumbytes, EOF) )
	  \Parameters: 
		  \- pfile : in : file
		  \- poffset : in : byte offset, LBA of which we should find
		  \- pnumbytes : in/out : Requested (in) and really available(out) number of bytes 
		  \- lba :  out : LBA of requested offset
	  \Returns: XTVFSSTATUS
	\*---------------------------------------------------------------------------*/
{

	XDRIVE *		pdrive;
	XTVFSSTATUS		stat = XTVFS_SUCCEED;
	XI64            xoffset, xsize;
	unsigned long	low, byte_in_cluster;
	CLUSTERTYPE		next_cluster;      /* FAT32 */
	CLUSTERTYPE		n_clusters;        /* FAT32 */
	int           	ppartno = 0; 
	long			high;
	XI64			pnumbytes_requested;
	XDEBUG_DEFINE_FUNC(GetContiguousAllocatedBlocksData)

	/* Check routine argument offset */
	XERR_CHECK_RAISE(poffset, stat, XTVFS_ERROR);
	XERR_CHECK_RAISE(pnumbytes, stat, XTVFS_ERROR);
	*lba = 0;

	pnumbytes_requested = *pnumbytes;
    ppartno = LPART_TO_PPART_NUMBER(pfile->pobj->plpart);
	pdrive = pfile->pobj->plpart->phpart->pdrive;
	high = 0;
	low = 0;
	_synch_file_ptrs(pfile);
	_po_lseek(pfile, poffset, PSEEK_SET, 0);
	XI64SetLong(pnumbytes, high, low); /* return 0 in case of error */
	XERR_CHECK_RAISE_S(!XI64GE(poffset, &pfile->pobj->finode->alloced_size), stat, XTVFS_E_EOF);
	/* if above fails, then at end or outside of allocated size, probably need to allocated more space */

	/* Find the length of the contigous blocks */
	/* how many contiguous clusters can we get ?   */
	n_clusters = pc_get_chain(pfile->pobj->plpart, pfile->fptr_cluster,
							  &next_cluster, ULONG_MAX);
	if (!n_clusters) {
#ifdef DEBUG
		printk("\n" KERN_ERR "GetContiguousAllocatedBlocks_data : pc_get_chain failed, !!!!!");
#endif
		XERR_CHECK_RAISE_S(n_clusters, stat, XTVFS_ERROR);
	}

	stat = X_OK;
	/* Find the correct number of available bytes */
	/* 1. Get number of contiguous bytes */
	XI64SetLong(&xsize, 0L, n_clusters);
	XI64Mul(&xsize, &xsize, &pfile->pobj->plpart->xbytespcluster);
	/* get the  byte offset in first cluster */
	XI64GetLong(poffset, &high, &low); /* assumes cluster size in 2^x */
	byte_in_cluster = (word) (low % pfile->pobj->plpart->bytespcluster );  /* assume pdrive->bytespcluster%512 = 0 */
	/* get number of contiguous bytes from offset (subtracte byte offset from number of contiguous bytes) */
	XI64SetLong(&xoffset, 0, byte_in_cluster);
	XI64Sub(&xsize, &xsize, &xoffset);
	/* truncate requested size if smaller than avaiable */
	if (XI64GR(&pnumbytes_requested, &xsize)) {
		XI64Set(&pnumbytes_requested, &xsize);
	}
	/* Now get the LBA */
	pfile->fptr_block = pc_cl2sector(pfile->pobj->plpart, pfile->fptr_cluster);
	/* we already have byte_in_cluster */
	*lba = pfile->fptr_block + ((byte_in_cluster+511)>>9);
	/*	Can asign exact number of blocks in call below */
	if(X_OK != MapLba(ppartno, lba, 1)) {
#ifdef DEBUG
		printk("\n" KERN_ERR "GetContiguousAllocatedBlocks_data : MapLba failed !!!!!");
#endif
		/* move file pointers to the end of region */
		XI64Add(&pfile->fptr, poffset, &pnumbytes_requested);	/* we point to the end of read region */
		XI64ShiftR(&xsize, &pnumbytes_requested, 9);
		XI64GetLong(&xsize, &high, &low);
		assert(!high);
		pfile->fptr_block += low;
	    pfile->fptr_cluster = pc_sec2cluster(pfile->pobj->plpart, pfile->fptr_block);
		stat = XTVFS_ERROR;
	}
	*pnumbytes = pnumbytes_requested;
XDEBUG_EXIT_POINT
	return stat;
} 


#undef FNAME_
#define FNAME_ "GetBlocksData"
#undef FTIME_
#define FTIME_  _Time_
/*---------------------------------------------------------------------------*/
int GetBlocksData( xtvfsFile handle,unsigned long ublock, LBA *lba,
                   int create ,unsigned long* pLastallocationStart, struct inode *pinode)
/*!<
  \Description: get the lba of the file offset and the amount of contiguous bytes.
  \Parameters: 
      \- handle : in : file handle
      \- ublock : in : sector file offset to get LBA for
      \- lba	: out: the lba of the file offset	
      \- create : in : 1 - for write; 0 - for read 	:out: 1 -  block is new
      \- pLastallocationStart : out: sector file offset of the last allocation start  
      \- pinode  : in : LINUX inode of the file
  \Returns: Number of sectors allocated on the last allocation
  
\*---------------------------------------------------------------------------*/
{
	unsigned long   FTIME_, unumsectors;
	loff_t 	loffset;
	XI64    offset, numbytes, xnumsectors,size, xisize;
	int		numsectors;
	XTVFSSTATUS              status = 0;
	long                     high;
	PC_FILE *pfile;
	int           	ppartno = 0, sem_taken = FALSE; 
	loff_t 			isize = 0;
	XDEBUG_DEFINE_FUNC(GetBlocksData)

	loffset = ublock<<9;
	loff_t2XI64(&offset, &loffset); 
	XI64SetLong(&numbytes, 0x7FFFFFFFL, 0xFFFFFFFFUL);

	In(ppartno);
	sem_taken = TRUE;

	/*Get PC_FILE and check handle validity and related ppartno validity*/
    CHECK_PPART_NUMBER_BY_HANDLE(pfile,handle,0,ppartno,"GetBlocksData")
#ifdef DEBUG    
	if(!pfile) {
		printk("\n" KERN_ERR "GetBlocksData: can not get pfile, handle = %d !!!!!", handle);
	}
#endif
	XERR_CHECK_RAISE_S(pfile, numsectors, -EFAULT);
	
	/* The allocation mechanism depends on updated 'fsize'.
	We rely on Linux for file size and do not update the fsize
	for every write (for performance reasons). This is why
	we have to copy the linux size into fsize here*/
	isize = i_size_read(pinode);
	loff_t2XI64(&xisize, &isize);
    SetFsize(pfile->pobj, &xisize);

	size = pfile->pobj->finode->fsize;
	if(create){
		/* need to write to file.  Might need to extend */
		/* So, temporary make fsize = alloced_size to allow seek to end of allocatted in 
		   function below */
		SetFsize(pfile->pobj, &pfile->pobj->finode->alloced_size);
	}
	status = GetContiguousAllocatedBlocksData(pfile, &offset, &numbytes, lba);
	if(create){
		SetFsize(pfile->pobj, &size);
	}
	if(status) {
		if (status != XTVFS_E_EOF) {
#ifdef DEBUG
			printk("\n" KERN_ERR " GetBlocksData: GetContiguousAllocatedBlocksData failed stat = 0x%x!!!!!", status);
#endif
		}
		XERR_CHECK_RAISE_S(status == XTVFS_E_EOF, numsectors, -EFAULT);
		
		/* at end of allocated size, need to allocate */
#ifdef DEBUG		
		if(!create) {
			XI64ShiftR(&xnumsectors, &pfile->pobj->finode->alloced_size, 9);
			XI64GetLong(&xnumsectors, &high, &unumsectors);
			printk("\n" KERN_ERR " GetBlocksData: need to allocate but create=0 ");
			printk("\n" KERN_ERR " ublock = %lu, allocated = %lu ", ublock, unumsectors );
		}
#endif
		XERR_CHECK_RAISE(create, numsectors, -EFAULT);
		
		status = XTVFS_DataAllocate(pfile, &offset, pLastallocationStart, lba, &unumsectors, pinode);
		XERR_CHECK_RAISE_P(status, XTVFS_SUCCEED, numsectors, -EFAULT);

	} else {
		*pLastallocationStart = ublock; 			
		XI64ShiftR(&xnumsectors,&numbytes, 9);
		XI64GetLong(&xnumsectors, &high, &unumsectors);		
	}
	numsectors = (int)unumsectors;

XDEBUG_EXIT_POINT	
	if(numsectors < 0){
		printk("\n" KERN_WARNING " GetBlocksData: handle=%d, ublock=%lu, lba=" XSECTOR_FORMAT_STRING ", create=%d ,*pLastallocationStart=%lu ", 
		   	handle, ublock, *lba, create, *pLastallocationStart);
	}
	if (sem_taken == TRUE){
		Out(ppartno,FNAME_,  FTIME_);
	}
	return numsectors;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS XTVFS_DataAllocate(PC_FILE *pfile, XI64* offset, 
			XULONG* pLastAllocationStart, XSECTOR* lba_for_write, XULONG* pnumAlocatedSectors, struct inode *pinode)
/*!<
  \Description:  Allocate sectors to a data file. The function receives an offset into which 
  a write operation is taking place, calculates number of sectors required to be allocated and
  performs the allocation.
  \Parameters: 
      \- pfile			: in : pointer to the PC_FILE structure of the file  
      \- offset			: in : write offset, bytes
	  \- pLastAllocationStart: out :sector offset of the last contiguous allocation
  	  \- lba_for_write			: out : LBA of the write start
  \- pnumAlocatedSectors	: out : number of Alocated Sectors of the last contiguous allocation
  \Returns: XTVFSSTATUS  
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		status = XTVFS_ERROR;
	XULONG			min_allocation_sectors = 64, offset_for_write, total_allocation_in_sectors, current_allocated_sectors, delta;
	int 			handle = -1, allocated_chunks_counter=0;
	XI64			bytes2allocate, written_max_offset, min_allocation_bytes, allocated_numbytes, xallocated_sectors;
	long            high;
	XDEBUG_DEFINE_FUNC(XTVFS_DataAllocate);

	FinodeGetMaxOffset(pfile->pobj, &written_max_offset); /* for restore in case of error */
	total_allocation_in_sectors = GetAllocatedBlocks(pfile);
	status = CalculateAllocationSize(offset, total_allocation_in_sectors, min_allocation_sectors, 
			&bytes2allocate, &offset_for_write);
	if (status) {
		XDEBUG_ERROR_1(0u, "CalculateAllocationSize failed. status = %x", status);
		XERR_GO (XTVFS_SUCCEED == status); 
	}
	handle = PcFileGetHandle(pfile);
	XDEBUG_ASSERT(handle >= 0);

	/* Allocate in a loop till the size we need, including allocation for curent write */
	XI64SetLong(&min_allocation_bytes, 0L, min_allocation_sectors * 512);
	XI64SetLong(&allocated_numbytes, 0L, 0UL);
	while (total_allocation_in_sectors <= offset_for_write) {
		*pLastAllocationStart = total_allocation_in_sectors;
		allocated_numbytes = bytes2allocate;
		status = GetFreeContiguousBlocksData(handle, &allocated_numbytes, lba_for_write);
		if (status) {
			XDEBUG_ERROR_1(0u, "GetFreeContiguousBlocksData failed. status = %x", status);
			XERR_GO (XTVFS_SUCCEED == status); 
		}
		XDEBUG_ASSERT(!XI64Equal0(&allocated_numbytes));
		allocated_chunks_counter++;
		/* Update total_allocation_in_sectors */
		XI64ShiftR(&xallocated_sectors, &allocated_numbytes, 9);
		XI64GetLong(&xallocated_sectors, &high, &current_allocated_sectors);
		total_allocation_in_sectors += current_allocated_sectors;	
		/* update bytes2allocate, for print purpose */
		XI64Sub(&bytes2allocate, &bytes2allocate, &allocated_numbytes);
		/* Sign the allocated sectors as newly allocated (for VFS to know to return content 0 when reading these sectors) */
		NewCluster_AddClusters(pinode,*pLastAllocationStart,current_allocated_sectors);
#ifdef DEBUG_NEW_BUF
		NewCluster_Print(pinode);
#endif

		XDEBUG_LOW_REPORT_4(0u, "left bytes to allocate  = %s , last contiguous allocation start = %lu, total_allocation_in_sectors=%lu, offset_for_write=%lu\n", 
			XI64ToChar(&bytes2allocate), *pLastAllocationStart, total_allocation_in_sectors, offset_for_write);
	}
	
	/* Calculate out parameter pnumAlocatedSectors */
	XI64ShiftR(&xallocated_sectors, &allocated_numbytes, 9);
	XI64GetLong(&xallocated_sectors, &high, pnumAlocatedSectors);
	
	/* calculate lba_for_write */
	delta = offset_for_write - *pLastAllocationStart;
	*lba_for_write += delta; 
	
	XDEBUG_LOW_REPORT_6(0u, "status = 0x%x,  total_allocation_in_sectors = %lu, pLastAllocationStart =%lu, offset_for_write = %lu, lba_for_write = " XSECTOR_FORMAT_STRING ", allocated_chunks_counter=%d", 
		   status, total_allocation_in_sectors,*pLastAllocationStart, offset_for_write,  *lba_for_write, allocated_chunks_counter);

XDEBUG_EXIT_POINT
	
	if(status != XTVFS_SUCCEED){		
		XDEBUG_ERROR_1(0u, "status = 0x%x, revert all last allocation", status);
		XTVFS_SetMaxOffset(handle, &written_max_offset);	/* restore becase of error */
	}
	return status;
}

/*---------------------------------------------------------------------------*/
void 	XtvfsFlushPageCache(int ppartno)
/*!<
  \Description: Flushes linux block cache
  \Parameters:
      \- ppartno : The physical partition number
  *---------------------------------------------------------------------------*/
{
	struct super_block *psb = 0;
	int 				ret = -1;
	MSD_DEVICE_ID 		device_id = 0xFFFFFFFF;
	PHPARTITION  		*ppart = 0;
	XDEBUG_DEFINE_FUNC(XtvfsFlushPageCache);
	ppart = pc_getpprt(ppartno, 1);
	XERR_GO(ppart);
	device_id = ppart->msd_dev_id;
	psb = BdaGetSbByDevId(device_id);
	XERR_GO(psb);
	ret = sync_blockdev(psb->s_bdev);

XDEBUG_EXIT_POINT
	if (ret != 0) {
		XDEBUG_ERROR_3(1U, " ppartno = %d, device_id = %lu, ret = %d", ppartno, device_id, ret);
	}
}
