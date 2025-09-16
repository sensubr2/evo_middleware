/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Root directory backup and restore.

!!!! IMPORTANT !!!!
Currently root dir copy component uses extent manger RAM buffer for cluster
buffers (via Infrastructure/ClusterBuffer), so the cluster buffers could be used
only on init time.

  1. Root directory will be backed up by file ROOT_DIR_CPY_NAME
  2. It's first cluster number will be saved in sectors ... as well.
  3. File interface is used only for allocation (po_extend_file).
	IO is done using the duplication table.

  For interface and use see root_dir_cpy.h 
 
  ===========================================================================
 
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <string.h>
#include <assert.h>
#else
#include <linux/string.h>
#endif /*__KERNEL__*/


/* project include files */
#include "xtvdisk.h"
#include "root_dir_cpy.h"
#include "WorkingSet.h"
/*****************************************************************************\
  \Special Definitions
\*****************************************************************************/

#ifdef ROOT_DIR_CPY_TEST
#define STATIC
#else 
#define STATIC static
#endif /*ROOT_DIR_CPY_TEST*/

 /*****************************************************************************\
 \Private Include files
\*****************************************************************************/
#include "root_dir_cpy_private.h"
#include "xtvfs_xdebug.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("RootDirCpyRun.c", XFS)
typedef struct _cluster_start_pair {
    XSECTOR Orig;		/* start sector of cluster of root  */
    XSECTOR Copy;		/* start sector of cluster of copy  */
    } CLUSTER_START_PAIR;

typedef ROOT_DIR_CPY_STATUS (*RootDirInClusterIO)(int ppartno, XSECTOR sector,
		XSECTOR copy_sector, unsigned char* buf, word n_to_write);

/*****************************************************************************\
  \Variables
\*****************************************************************************/
STATIC CLUSTER_START_PAIR	s_RootClustersStartsSectors[MAX_NUM_PHYS_PARTS][MAX_ROOT_SIZE];
STATIC int 					s_RootClustersStartsSectorsCount[MAX_NUM_PHYS_PARTS];
STATIC unsigned long		s_LastCopyCluster[MAX_NUM_PHYS_PARTS];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void RootDirCopySizeUpdate(LPARTITION *plpart);
static XSTATUS	RootDirCpyRecover4kblock(int ppartno, XSECTOR blockno_from ,  XSECTOR blockno_to);


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyAddCluster(int ppartno, unsigned long cluster, unsigned long copyCluster)
/*!<
  \Description: Register Adding Cluster to root directory and add cluster to copy.
				Should be called from pc_insert_inode after root directory extention:
				line 1150:
				if(pmom->isroot)
					RootDirCpyAddCluster(...)
  \Parameters: 
      \- ppartno : 
      \- cluster :		new root cluster number
      \- copyCluster :  new copy cluster number, if 0, RootDirCpyAddCluster should allocate it 
  \Returns: ROOT_DIR_CPY_STATUS_OK on success
			ROOT_DIR_CPY_STATUS_NO_RAM if the duplication table is full
			ROOT_DIR_CPY_STATUS_NO_DISC_SPACE if (the data partition of) the disc is full
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCpyAddCluster) /* automatically added */ 
	unsigned long  next_copy_cluster;
	XSECTOR next_copy_cluster_start, cluster_start;
	int		idx;
	LPARTITION *plpart;
	{	if((ppartno >= MAX_NUM_PHYS_PARTS) || (ppartno < 0)){
			XDEBUG_ERROR_2(0u," RootDirCpyAddCluster:wrong ppartno = %d, MAX_NUM_PHYS_PARTS = %d !!!!!!", ppartno, MAX_NUM_PHYS_PARTS);
			return ROOT_DIR_CPY_STATUS_NOT_SUPPORTED;
		}
		if(s_RootClustersStartsSectorsCount[ppartno] >= MAX_ROOT_SIZE  ){
			XDEBUG_ERROR_3(0u," RootDirCpyAddCluster: s_RootClustersStartsSectorsCount[%d] = %d >= %d !!!!!!", 
				ppartno, s_RootClustersStartsSectorsCount[ppartno], MAX_ROOT_SIZE);
			return ROOT_DIR_CPY_STATUS_NO_RAM;
		}
		/* Get Pointer to the structure of data partition */
		plpart = pc_prtno2prt(ppartno,DATA_PARTITION,TRUE); 
		if (!plpart) {
			XDEBUG_ERROR_1(0u,"XTVFS::RootDirCpyAddCluster, ppartno = %d, Null data logical partition !!!!!",ppartno);
			return ROOT_DIR_CPY_STATUS_NOT_SUPPORTED;
		}
	}
	if(copyCluster){
		next_copy_cluster = copyCluster;
	} else {
		next_copy_cluster = pc_clgrow(plpart, s_LastCopyCluster[ppartno]);
		if(!next_copy_cluster){
			XDEBUG_ERROR_0(0u," RootDirCpyAddCluster: NO DISC SPACE !!!!!!");
			return ROOT_DIR_CPY_STATUS_NO_DISC_SPACE;
		} 
#ifdef DEBUG
		else {
			XDBG_Printf ("\n RootDirCpyAddCluster: added copy cluster %u \n", next_copy_cluster);
		}
#endif
		RootDirCopySizeUpdate(plpart);
	}
	s_LastCopyCluster[ppartno] = next_copy_cluster;
	cluster_start			= pc_cl2sector(plpart, cluster);
	next_copy_cluster_start = pc_cl2sector(plpart, next_copy_cluster);
	if(X_OK != MapLba(ppartno, &cluster_start, ROOT_CLUSTER_SIZE)) {
		return ROOT_DIR_CPY_STATUS_ERROR;
	}
	if(X_OK != MapLba(ppartno, &next_copy_cluster_start, ROOT_CLUSTER_SIZE)) {
		return ROOT_DIR_CPY_STATUS_ERROR;
	}
	idx = s_RootClustersStartsSectorsCount[ppartno]++;
	s_RootClustersStartsSectors[ppartno][idx].Orig = cluster_start;
	s_RootClustersStartsSectors[ppartno][idx].Copy = next_copy_cluster_start;
#ifdef DEBUG
	XDBG_Printf ("\n RootDirCpyAddCluster: added copy cluster" XSECTOR_FORMAT_STRING " of root " XSECTOR_FORMAT_STRING "\n", next_copy_cluster_start, cluster_start);
#endif
	return ROOT_DIR_CPY_STATUS_OK;
}


// common part for root dir copy functions (root directory clusters enumeration)
// special functionality is done by callback function rootDirInClusterIO
static ROOT_DIR_CPY_STATUS RootDirIO(
				int 				ppartno, 			// partition number
				XSECTOR 			sector,				// IO start sector
				unsigned char* 		buf, 				// buffer to IO
				dword 				n2IO, 				// count of sectors to IO
				RootDirInClusterIO 	rootDirInClusterIO	// callback function for IO
				)
{
	XSECTOR 			sec;
	word 				n_to_io;
	ROOT_DIR_CPY_STATUS rstat = ROOT_DIR_CPY_STATUS_ERROR;
	XSECTOR 		copy_sector;
	XDEBUG_DEFINE_FUNC(RootDirIO);
	/* check ppartno */

	XERR_CHECK_RAISE((ppartno < MAX_NUM_PHYS_PARTS)&&(ppartno >= 0), rstat, ROOT_DIR_CPY_STATUS_NOT_SUPPORTED);
	for (sec = sector; n2IO > 0; sec += n_to_io) {
		/* check sector from root */
		n_to_io = (word) n2IO;
		// n_to_io could be decreased till the cluster boundary to provide the sectors contiguity
		copy_sector = RootDirCpyGetCpySector(ppartno, sec, &n_to_io);	
		XERR_CHECK_RAISE_S(copy_sector != 0, rstat,	ROOT_DIR_CPY_STATUS_NOT_ROOT);
		/* IO sectors to/from copy*/
		rstat = rootDirInClusterIO(ppartno, sector, copy_sector, buf, n_to_io);
		XERR_GO(rstat == ROOT_DIR_CPY_STATUS_OK);
		buf += n_to_io;
		n2IO -= n_to_io;
	}
	rstat = ROOT_DIR_CPY_STATUS_OK; /* write succeeded */
XDEBUG_EXIT_POINT
	return rstat;
}

/*----------------------------------------------------------------------------------------------*/
/*    RootDirInClusterIO functions doing root dir copy functionality, bounded by cluster boundary 											*/
/*----------------------------------------------------------------------------------------------*/

// write buff to root dir copy.
static ROOT_DIR_CPY_STATUS RootDirInClusterWrite(
				int 				ppartno,			// partition number
				XSECTOR		sector, 			// root directory start sector
				XSECTOR 		copy_sector, 		// copy start sector
				unsigned char*		buf,				// buffer to IO
				word 				n_to_write			// count of sectors to write
				)
{
	ROOT_DIR_CPY_STATUS rstat;
	XSTATUS 			stat;
	XDEBUG_DEFINE_FUNC(RootDirInClusterWrite);
	/* write sector to copy*/
	stat = root_dir_devio_write(ppartno, copy_sector, buf, n_to_write);
	/* recover 4k block of copy with root */
	/* recovery may not work for not the first sector.
		we write more than 1 sector only on zeroing the cluster, very seldom CQ1595090
	*/	
	if ((stat)&&(TRUE == pc_getpprt(ppartno,FALSE)->isFourKLayout)){
		stat = RootDirCpyRecover4kblock(ppartno, sector, copy_sector);
	} 	
	if(stat){
		XDEBUG_ERROR_2(0u,"root_dir_devio_write failed: root dir copy sector = " XSECTOR_FORMAT_STRING ", buf = %p", copy_sector, buf);
		XERR_RAISE(rstat, ROOT_DIR_CPY_STATUS_BAD_SECTOR); 
	}
	rstat = ROOT_DIR_CPY_STATUS_OK; /* write succeeded */
XDEBUG_EXIT_POINT
	return rstat;
}

//read the copy and write to original (repaire).
static ROOT_DIR_CPY_STATUS RootDirInClusterRepair(
				int 				ppartno,			// partition number
				XSECTOR		sector, 			// root directory start sector
				XSECTOR		copy_sector,		// copy start sector
				unsigned char*		buf,				// buffer to IO
				word				n_to_copy			// count of sectors to read from copy and write to root
	)
{
	XSTATUS 			stat;
	ROOT_DIR_CPY_STATUS rstat;
	XDEBUG_DEFINE_FUNC(RootDirInClusterRepair);
	/* recover sector of root with copy*/
	stat = root_dir_devio_read(ppartno, copy_sector, buf, n_to_copy);
	if(stat){
		XDEBUG_ERROR_2(0u,"root_dir_devio_read failed: copy_sector = " XSECTOR_FORMAT_STRING ", buf = %p", copy_sector, buf);
		XERR_RAISE(rstat, ROOT_DIR_CPY_STATUS_BAD_SECTOR); 
	}
	stat = root_dir_devio_write(ppartno, sector, buf, n_to_copy);
	/* recover 4k block of root with copy*/
	/* recovery may not work for not the first sector.
		we write more than 1 sector only on zeroing the cluster, very seldom CQ1595090
	*/	
	if ((stat)&&(TRUE == pc_getpprt(ppartno,FALSE)->isFourKLayout)){
		stat = RootDirCpyRecover4kblock(ppartno, copy_sector, sector);
	} 	
	if(stat){
		XDEBUG_ERROR_2(0u,"root_dir_devio_write failed: root dir sector = " XSECTOR_FORMAT_STRING ", buf = %p", sector, buf);
	}else{
		XDEBUG_WARNING_2(0u,"copying root dir sector " XSECTOR_FORMAT_STRING " from copy sector " XSECTOR_FORMAT_STRING " ", sector, copy_sector);
	}
	rstat = ROOT_DIR_CPY_STATUS_OK; /* read succeeded */
XDEBUG_EXIT_POINT
	return rstat;
}

//recover root 4k block with 4k block of copy (repaire), then write the new data. 
static ROOT_DIR_CPY_STATUS RootDirInClusterWriteFix4K(
					int 				ppartno,			// partition number
					XSECTOR		sector, 			// root directory start sector
					XSECTOR		copy_sector,		// copy start sector
					unsigned char*		buf,				// buffer to IO
					word				n_to_write			// count of sectors to write
					)
{
	XSTATUS 			stat;
	ROOT_DIR_CPY_STATUS rstat;
	XDEBUG_DEFINE_FUNC(RootDirInClusterWriteFix4K);
	/* try recover 4k block of root sector */
	stat = RootDirCpyRecover4kblock(ppartno, copy_sector, sector);
	XERR_CHECK_RAISE_P(stat, XSTATUS_OK, rstat, ROOT_DIR_CPY_STATUS_ERROR);
	/* write the new data sector */
	stat = root_dir_devio_write(ppartno, sector, buf, n_to_write);
	XERR_CHECK_RAISE_P(stat, XSTATUS_OK, rstat, ROOT_DIR_CPY_STATUS_ERROR);
	rstat = ROOT_DIR_CPY_STATUS_OK;
XDEBUG_EXIT_POINT
	return rstat;
}

/*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
/*!<
  \Description:  Check if the block buffer is from root.
			  If yes, write buff to root dir copy.

			  To be called from pc_write_blk before return.
  \Parameters:
      \- ppartno 	: ppart number
      \- sector	 	: sector to write to
      \- buf 	  	: pointer to buffer - the content to write
      \- n_to_write  : num sectors to write

  \Returns: ROOT_DIR_CPY_STATUS
	ROOT_DIR_CPY_STATUS_BAD_SECTOR write failed
	ROOT_DIR_CPY_STATUS_NOT_ROOT the sector is not from root
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyUpdateCopy(int ppartno, XSECTOR sector, unsigned char * buf, dword n2Write)
{
	return RootDirIO(ppartno, sector, buf, n2Write, RootDirInClusterWrite);
}


/*---------------------------------------------------------------------------*/
/*!<
  \Description:  Check if the block buffer is from root. 
                     If yes, read the copy and write to original (repaire).
                     
  			  called in case MSD_HIGH_Read failed (in devio_read). 	  	   
  \Parameters: 
      \- ppartno 	: ppart number
      \- sector	 	: sector to read from
      \- buf 	  	: pointer to buffer - to set the read content 
      \- n2read  	: num sectors to read
  \Returns:   	
     ROOT_DIR_CPY_STATUS_OK - if we succeeded to read the copy. (ignore failure of recovery write )
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyReadFixBlk(int ppartno, XSECTOR sector, unsigned char * buf, dword n2read)
{
	return RootDirIO(ppartno, sector, buf, n2read, RootDirInClusterRepair);
}


/*---------------------------------------------------------------------------*/
/*!<
  \Description:  Check if the block buffer is from root and that we're 4k layout. 
                     If yes, recover root 4k block with 4k block of copy (repaire), then write the new data. 

  			  called in case MSD_HIGH_Write failed (in devio_write). 
  			  
  background - in FUSION, if we are 4k layout, write might fail:
		      assuming there a bad sector  - a whole 4k block is bad.
		      write to one of the block's sector will fail (due to pre-read of 4k in bda).
		      therefore, we need overwrite the whole 4k block.
		      for more info see CQ1067862.	   
  \Parameters: 
      \- ppartno 	: ppart number
      \- sector	 	: sector to write to
      \- buf 	  	: pointer to buffer - the content to write
      \- n2write  : num sectors to write
  \Returns: 
    ROOT_DIR_CPY_STATUS_OK if manage to recovery and write to root sector,
  								   else error. if its not 4k layout return error.
\*---------------------------------------------------------------------------*/
ROOT_DIR_CPY_STATUS RootDirCpyWriteFix4kBlk(int ppartno, XSECTOR sector, unsigned char * buf, dword n2write)
{
	return RootDirIO(ppartno, sector, buf, n2write, RootDirInClusterWriteFix4K);
}

/*---------------------------------------------------------------------------*/
/*!<
  \Description: recover 4k block. should be called only in case we are 4k layout.

  background - in FUSION, if we are 4k layout, write might fail:
		      assuming there a bad sector - a whole 4k block is bad.
		      write to one of the block's sector will fail (due to pre-read of 4k in bda).
		      therefore, we need overwrite the whole 4k block.
		      for more info see CQ1067862.  
  \Parameters: 
      \- ppartno : ppart number
      \- blockno_from   : sector to recover with (read its 4k block)
      \- blockno_to : sector to be recoverd (overwrite its 4k block)
  \Returns: ROOT_DIR_CPY_STATUS
\*---------------------------------------------------------------------------*/
static XSTATUS RootDirCpyRecover4kblock(int ppartno, XSECTOR blockno_from ,  XSECTOR blockno_to){

	XSTATUS			stat = XSTATUS_ERROR;
	byte			*mem_buff;
	XDEBUG_DEFINE_FUNC(RootDirCpyRecover4kblock);

	if (TRUE != pc_getpprt(ppartno,FALSE)->isFourKLayout){
		XERR_RAISE(stat, XSTATUS_ERROR); 
	}
	XDEBUG_WARNING_2(0u,"try recover 4k block of sector = " XSECTOR_FORMAT_STRING " with sector = " XSECTOR_FORMAT_STRING " ", blockno_to, blockno_from);
	
	/* map sectors to its 4k block start. if its already aligned - no impact */
	blockno_from = (blockno_from >> 3) << 3 ; 
	blockno_to = (blockno_to >> 3) << 3 ;

	mem_buff = pc_get_memory_buff(ppartno, 512*8); /* get 4k buffer */
	assert( mem_buff != NULL);
	XERR_CHECK_RAISE(mem_buff != NULL, stat, XSTATUS_ERROR);

	stat = root_dir_devio_read(ppartno, blockno_from, mem_buff, 8);
	XERR_GO(stat == XSTATUS_OK);

	stat = root_dir_devio_write(ppartno, blockno_to, mem_buff, 8); 
	XERR_GO(stat == XSTATUS_OK);

XDEBUG_EXIT_POINT
	return stat;	
}

/*---------------------------------------------------------------------------*/
XSECTOR RootDirCpyGetCpySector(int ppartno, XSECTOR sector, word *pn_to_io)
/*!<
  \Description: Check, that the sector is from root and if yes, Calculate sector number of root copy 
  \Parameters: 
      \- ppartno : in :ppart number
      \- sector	 : in : Root directory sector number
      \- pn_to_io : in/out, count of sectors, requested / allowed for IO
  \Returns: 
	corresponding sector number of root copy, if the sector is from root
	 0 - if sector is not  from root or other error.
\*---------------------------------------------------------------------------*/
{ 
	int				idx;
	XSECTOR     	offset, copy_sector;
	word 			 n_to_io;
	XDEBUG_DEFINE_FUNC(RootDirCpyGetCpySector);

	copy_sector = 0;
	XERR_GO((ppartno < MAX_NUM_PHYS_PARTS) && (ppartno >= 0));

	idx = RootDirClusterSequentialNumber(ppartno, sector);
	if(idx >= 0){
		// if we are here, offset < ROOT_CLUSTER_SIZE 
		offset = (word)(sector - s_RootClustersStartsSectors[ppartno][idx].Orig);	
		copy_sector = s_RootClustersStartsSectors[ppartno][idx].Copy + offset;
		if((offset + *pn_to_io) > ROOT_CLUSTER_SIZE){
			n_to_io = (word)(ROOT_CLUSTER_SIZE - offset);
			XDEBUG_ERROR_3(0U,"*pn_to_io = %u is too big, decreesed it to %u, cluster offset = " XSECTOR_FORMAT_STRING,
				*pn_to_io, n_to_io, offset);
			*pn_to_io = n_to_io;
		}
	}
	XDEBUG_EXIT_POINT
	return copy_sector;
}

/*---------------------------------------------------------------------------*/
int RootDirClusterSequentialNumber(int ppartno, XSECTOR sector)
/*!<
  \Description: Check, if the sector is from root. 
				If yes - return index in s_RootClustersStartsSectors
				If no - return -1
  \Parameters: 
      \- ppartno : ppart number
      \- sector : sector to be checked
  \Returns: 
		index in table, if sector is in the table
		-1, if index is not in the table
			
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirClusterSequentialNumber) /* automatically added */ 
	int				i;
	XSECTOR cluster_start_sector;
	{	if((ppartno >= MAX_NUM_PHYS_PARTS) || (ppartno < 0)){
			XDEBUG_ERROR_2(0u," wrong ppartno = %d, MAX_NUM_PHYS_PARTS = %d !!!!!!", ppartno, MAX_NUM_PHYS_PARTS);
			return -1;
	}	}
	for(i = 0; i < s_RootClustersStartsSectorsCount[ppartno]; i++){
		cluster_start_sector = s_RootClustersStartsSectors[ppartno][i].Orig;
		if((cluster_start_sector <= sector) && (cluster_start_sector + ROOT_CLUSTER_SIZE > sector)) {
			return i;
		}
	}
	return -1;
}

void DuplicationTableZero(int ppartno)
{
	XDEBUG_DEFINE_FUNC(DuplicationTableZero) /* automatically added */ 
	{	if((ppartno >= MAX_NUM_PHYS_PARTS) || (ppartno < 0)){
			XDEBUG_ERROR_2(0u," wrong ppartno = %d, MAX_NUM_PHYS_PARTS = %d !!!!!!", ppartno, MAX_NUM_PHYS_PARTS);
			return;
	}	}
	memset(&s_RootClustersStartsSectors[ppartno], 0, sizeof(s_RootClustersStartsSectors[ppartno]));
	s_RootClustersStartsSectorsCount[ppartno] = 0; 
}

/*---------------------------------------------------------------------------*/
static void RootDirCopySizeUpdate(LPARTITION *plpart)
/*!<
  \Description: Adds cluster size to root directory copy size and allocated size
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(RootDirCopySizeUpdate) /* automatically added */ 
	DROBJ	*pcopy_obj;
	FINODE  *pcopy_inode;
	XI64	xcluster_size, ltemp;

	XI64SetLong(&xcluster_size, 0L, CLUSTER_SIZE);
	pcopy_obj	= RootDirCopyGet(plpart);
	{	if(0 == pcopy_obj){
			XDEBUG_ERROR_0(0u," pcopy_obj = 0 !!!!!!");
			return;
	}	}
	pcopy_inode	= pcopy_obj->finode;
	if(0 == pcopy_inode){
			XDEBUG_ERROR_1(0u," pcopy_inode = 0, pcopy_obj = 0x%p !!!!!!", pcopy_obj);
	} else {
		XI64Add(&ltemp,&pcopy_inode->alloced_size, &xcluster_size);
		SetAlSize(pcopy_obj, &ltemp);
		pcopy_inode->fsize = pcopy_inode->alloced_size;
	}
	if(pc_update_inode(pcopy_obj, 0, 0)){
		XDEBUG_ERROR_0(0u," pc_update_inode failed !!!!!!");
	}

	pc_freeobj(pcopy_obj);
}


