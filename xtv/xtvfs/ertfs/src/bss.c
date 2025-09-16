/*
* EBS - RTFS (Real Time File Manager)
*
* Copyright EBS inc, 1996
* All rights reserved.
* This code may not be redistributed in source or linkable object form
* without the consent of its author.
*/
/* BSS Data declarations
*
*
*/




#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif
#include "xtvdisk.h"
#include "xtvfs_xdebug.h"

XDEBUG_DEFINE_FILE("bss.c", XFS)

/* BSS area used by the File System */

FINODE  *inoroot[MAX_NUM_DISKS];             /* Begining of inode pool */
FINODE  *mem_finode_freelist;
DROBJ   *mem_drobj_freelist;
byte    *mem_buff_pool;
/* If it is cleaner to claim rtfs global data from the BSS instead of using
    malloc we declare place holders in the BSS for the various sections.
*/
XDRIVE      mem_drives_structures[MAX_NUM_DISKS];
PHPARTITION mem_phy_parts_structures[MAX_NUM_PHYS_PARTS];
LPARTITION  mem_lparts_structures[MAX_NUM_PHYS_PARTS][MAX_NUM_LOGIC_PARTS];

BLKBUFF   mem_block_pool[NBLKBUFFS];
PC_FILE   mem_file_pool[NUSERFILES];
DROBJ     mem_drobj_pool[NDROBJS];
FINODE    mem_finode_pool[NFINODES];
byte      _mem_buff_pool[BUFFER_POOL_SIZE];
byte      _mem_buff[CLUSTER_SIZE + BUFFER_ALIGNMENT];

#ifdef DEBUG_INODE
extern FINODE*  s_Finode[MAX_NUM_PHYS_PARTS];
#endif

static char *partitions_str[MAX_NUM_LOGIC_PARTS] = {"DATA_PARTITION","STREAM_PARTITION"};


/* Each mounted physical partition needs core to store either the whole FAT in core
    or to store portions of it in core with swapping to disk(In pparts of XTVFS type we have two FATS - one for each logical partition).
    These declarations preallocate buffers in the BSS for this purpose.
    see the routiune pc_memory_fat_blocks_alloc() in this file for
    how these blocks are used.
*/


/****************************************************************************
    pc_prtno2prt -  Convert a physical partition number and logical partition type to a pointer to LPARTITION
  Description
    Given a physical partition number and logical partition type, look up the LPARTITION structure associated with it.
    Checks if is already  opened according to need_check parameter.
	Takes semaphore according to check_needed parameter. 
 Returns
    if check_needed is true ,returns NULL if partition is not opened or if the parameters are out of range.
    Otherwise always return the pointer of lpartition struct if parameters are not out of range.
    This call must be out of OS_CLAIM_FSCRITICAL because it calls
      OS_CLAIM_FSCRITICAL by itself
****************************************************************************/

LPARTITION  *pc_prtno2prt(int ppartno,LPART_TYPE lpart_type,int check_needed)
{
	LPARTITION  *plpart = 0;
	LPARTITION  *pretval = 0;
	XDEBUG_DEFINE_FUNC(pc_prtno2prt);

	if (IS_VALID_PPART_NUMBER(ppartno)){
		if(IS_VALID_LPART_TYPE(lpart_type)){
			/*If we need to check lpartition's state*/
			if(check_needed){
				OS_CLAIM_FSCRITICAL()
				plpart = &mem_lparts_structures[ppartno][lpart_type];
				if (plpart && plpart->is_open){
					pretval = plpart;
				}
				OS_RELEASE_FSCRITICAL()
			}
			else{
				pretval = &mem_lparts_structures[ppartno][lpart_type];
			}
		}
	}
#ifdef DEBUG
   if(0 == pretval){
	   XDEBUG_WARNING_3(0u, " WRONG PARAMETERS  ppartno =  %d, lpart_type = %d, partition_string = %s(OK for (XTVFS_Format) || FAT32) ",
	   		ppartno,lpart_type,GetPartitionString(lpart_type));
   }
#endif
	return(pretval);
}

/*!<
  \Description: get diskno from givan driveno
  \Parameters: 
      \- driveno 	: In,		the device id (MSD DeviceId)
      \- ppartno	: Out, 	disk numbe
  \Returns: X_OK on success, X_ERROR on error
\*---------------------------------------------------------------------------*/
XSTATUS Driveno2Diskno(int driveno, int *diskno)
{
	int 	ppartno = 0;
	XSTATUS res;
	XDEBUG_DEFINE_FUNC(Driveno2Diskno); 

	XERR_CHECK_RAISE(driveno >= 0, res, X_ERROR); 
	ppartno = pc_driveno2prtno((MSD_DEVICE_ID)driveno);
	XERR_CHECK_RAISE(IS_VALID_PPART_NUMBER(ppartno), res, X_ERROR); 
	*diskno = PPARTNO_TO_DISKNO(ppartno);
	XERR_CHECK_RAISE(IS_VALID_DISK_NUMBER(*diskno), res, X_ERROR); 
	
	res = X_OK;
XDEBUG_EXIT_POINT
	return res;
}


/****************************************************************************
    pc_driveno2prtno -  Convert a device id to a physical partition number
  Description
    Given a device id, look up the PHPARTITION structure associated with it.
 Returns
    if was found - return its ppartno
    if not - return -1
    This call must be out of OS_CLAIM_FSCRITICAL because it calls
      OS_CLAIM_FSCRITICAL by itself
****************************************************************************/

int  pc_driveno2prtno(MSD_DEVICE_ID msd_dev_id)
{
	int		ppartno = 0;
	XDEBUG_DEFINE_FUNC(pc_driveno2prtno);

    OS_CLAIM_FSCRITICAL()
	for(ppartno = 0; (ppartno < MAX_NUM_PHYS_PARTS) ; ppartno++){
		/* we dont check IS_BOUND_PPART becuase msd_dev_id is set before bound state is updated */
		if (mem_phy_parts_structures[ppartno].msd_dev_id == msd_dev_id){
			break;
		}
	}
	OS_RELEASE_FSCRITICAL()
   if(ppartno == MAX_NUM_PHYS_PARTS){
	   XDEBUG_WARNING_1(0u, " ppartno was not found for msd_dev_id = %lu", msd_dev_id);
	   ppartno = -1;
   }
   return ppartno;
}

/****************************************************************************
    pc_prtno2driveno -  Convert a physical partition number to a device id
  Description
    Given a physical partition number, look up the PHPARTITION structure associated with it and return its device id.
 Returns
    if was found - return its device id
    if not - return -1
    This call must be out of OS_CLAIM_FSCRITICAL because it calls
      OS_CLAIM_FSCRITICAL by itself (in pc_getpprt)
****************************************************************************/

int  pc_prtno2driveno(int ppartno)
{
	PHPARTITION	*phpart = 0; 
	XDEBUG_DEFINE_FUNC(pc_prtno2driveno);
	
	phpart = pc_getpprt(ppartno,FALSE);
	if (phpart == NULL){
		return -1; 
	}else{
		return (int)(phpart->msd_dev_id); 
	}
}


/****************************************************************************
    pc_getpprt -  Convert a physical partition number to a pointer to PHPARTITION
  Description
    Given a physical partition number look up to the PHPARTITION structure associated with it.
    Checks if the parameter is valid and if check_needed is true checks alsothat the physical partition is opened.
	Takes semaphore before accessing the array.
 Returns
    pointer to physical partition's structure, or 0 if not opened or out of range parameter 
    This call must be out of OS_CLAIM_FSCRITICAL because it calls
      OS_CLAIM_FSCRITICAL by itself
****************************************************************************/

PHPARTITION  *pc_getpprt(int ppartno,int check_needed)
{
	XDEBUG_DEFINE_FUNC(pc_getpprt) /* automatically added */ 
	PHPARTITION  *phpart = 0;
	PHPARTITION  *pretval = 0;

	if(IS_VALID_PPART_NUMBER(ppartno)){
		OS_CLAIM_FSCRITICAL()
		phpart = &mem_phy_parts_structures[ppartno];
		if(check_needed){
			if (phpart && (MOUNT_PARTITION == phpart->ppart_state)){
				pretval = phpart;
			}
		}
		else{
			pretval = phpart;
		}
		OS_RELEASE_FSCRITICAL()
	}
#ifdef DEBUG
   if(0 == pretval){
	   XDEBUG_WARNING_1(0u," XTVFS_WARNING !!! pc_getpprt: WRONG PARAMETERS  ppartno = %d !!!",ppartno);
   }
#endif
	return(pretval);
}
/****************************************************************************
  XtvfsIsFat32Ppart -  Checks if the given physical partiton is of FAT32 type
  \-Description
  Returns - 1 if it's FAT32 type, 0 otherwise.
  
**************************************************************************/
int XtvfsIsFat32Ppart(int ppartno)
{
	/*avoid warning*/
	ARGSUSED_INT(ppartno);
	return 0;
}

/****************************************************************************
  XtvfsIsXtvfsType -  Checks if the given physical partiton name is of XTVFS type
  \-Description
  \-Returns - 1 if it's XTVFS type, 0 otherwise.
  
**************************************************************************/

/*Checks if the given physical partiton name is ofXTVFS type*/
int XtvfsIsXtvfsType(int context,char *PpartPath)
{
	/*avoid warnings*/
	context = context;
	PpartPath = PpartPath;
	return 1;
}

/****************************************************************************
    PC_DRNO2DR -  Convert a disk number to a pointer to XDRIVE
 
 Description
    Given a disk number look up the XDRIVE structure associated with it.
	If the parameter check_open is true, the disk must be opened.
 
 Returns
    Returns NULL if diskno is not an open disk and check_open is true.
 
****************************************************************************/

XDRIVE  *pc_dskno2disk(int diskno,int check_open)                                    /*__fn__*/
{
	XDRIVE  *pdisk;
	XDRIVE  *pretval;

	OS_CLAIM_FSCRITICAL()
	pretval = 0;
	/* Check disk number   */
    if(IS_VALID_DISK_NUMBER(diskno)){
		pdisk = &mem_drives_structures[diskno];
		if(check_open){
			if (pdisk && pdisk->is_open) {
				pretval = pdisk;
			}
		}
		else{
			pretval = pdisk;
		}
	}
	OS_RELEASE_FSCRITICAL()
	return(pretval);
}

/****************************************************************************
   pc_init_finodes_pool - init the finodes pool.Called as part of XTVFS init process. 
 
  \-Description
  
 
 Returns
    Nothing
****************************************************************************/

void pc_init_finodes_pool(void)
{
	int i = 0;
	FINODE *pfi;
	
	mem_finode_freelist = 0;
	/* Make a NULL terminated FINODE freelist using
	   pnext as the link. This linked freelist is used by the FINODE
	   memory allocator routine */
	pfi = mem_finode_freelist = mem_finode_pool;
	for (i = 0; i < NFINODES-1; i++) {
		pfi++;
		mem_finode_freelist->pnext = pfi;
		mem_finode_freelist++;
		mem_finode_freelist->pnext = 0;
	}

	mem_finode_freelist = &mem_finode_pool[0];
}
/****************************************************************************
    pc_init_files_pool - init the files pool. Called as part of XTVFS init process.
 
  \-Description
  
 Returns
    Nothing
****************************************************************************/

void pc_init_files_pool(void)
{
   int i = 0;
	/* Mark all user files free */
	for (i = 0; i < NUSERFILES; i++)
		mem_file_pool[i].is_free = TRUE;
}


/****************************************************************************
    PC_FINODE_POOL - Return the first element in a free FINODE pool
 
  \-Description
    Return the beginning of the buffer pool of a FINODE.
 
  \- Returns
    Returns the beginning of the finodes pool.
 
****************************************************************************/

FINODE *pc_finode_pool(void)            
{
	return(mem_finode_pool);
}
/****************************************************************************
    PC_FINODE_ITEM - Return a certain element in a FINODE pool
   \-Description
   \- Returns 
	  The requested finode from the pool.
 
 
****************************************************************************/

FINODE *pc_finode_item(int idx)            
{
	return(&mem_finode_pool[idx]);
}
 
/****************************************************************************
 pc_finode_set_allocated_pool 
  \-Description
      Set the first item of the allocated finode pool of given physical partition
  \-Returns
     None
****************************************************************************/
void pc_finode_set_allocated_pool(int ppartno,FINODE *pfinode)
{
	XDEBUG_DEFINE_FUNC(pc_finode_set_allocated_pool) /* automatically added */ 
	/*If reset all array is requested*/
	if(MAX_NUM_PHYS_PARTS == ppartno){
		/*must be zero value*/
		assert(!pfinode);
		memset(inoroot,0,sizeof(inoroot));
	}
	else if(IS_VALID_PPART_NUMBER(ppartno)){
		inoroot[ppartno] = pfinode;
	}
	else{
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS::pc_finode_set_allocated_pool Given ppartno(= %d) is out of range. !!!!! ", ppartno);
	}



}
/****************************************************************************
 pc_finode_free_pool
   \-Description
   \-Returns
   The first item of the FREE finode pool
 
****************************************************************************/

FINODE *pc_finode_free_pool(void)
{
   return mem_finode_freelist;
}

/****************************************************************************
 pc_set_finode_free_pool
   \-Description
   Set the first free item of the FREE finode pool
   \-Returns
       None
****************************************************************************/

static void pc_set_finode_free_pool(FINODE *pfi)
{
    mem_finode_freelist = pfi;
}
/****************************************************************************
    PC_FILE_POOL_ITEM- Return the requested element in a PC_FILE pool
 
   \-Description
		Return the requested item from the buffer pool of a PC_FILE.
 
   \-Returns
		Returns requested item from the PC_FILE POOL.
****************************************************************************/
PC_FILE *pc_file_pool_item(int idx)            
{
	return(&mem_file_pool[idx]);
}

/*  the FINODE structure freed (returned to the heap.) */
void pc_free_memory_inode(FINODE *pinode)
{
	XDEBUG_DEFINE_FUNC(pc_free_memory_inode) /* automatically added */ 
	FINODE *preturn;

	if (pinode != 0) {
		XDEBUG_ASSERT(pinode->opencount == 0);
		/* Free it by putting it at the head of the freelist */
		OS_CLAIM_FSCRITICAL()
#ifdef DEBUG_INODE
		if(pinode == s_Finode[LPART_TO_PPART_NUMBER(pinode->my_plpart)]) {
			XDBG_Printf("SZ@NDS pc_free_memory_inode: freeing pinode = 0x%x\n", pinode);
			s_Finode[LPART_TO_PPART_NUMBER(pinode->my_plpart)] = 0;
		}
#endif

		/* check that it is not in free list */
		for (preturn = pc_finode_free_pool(); preturn; preturn = preturn->pnext) {
			if(pinode == preturn) {
				XDEBUG_WARNING_1(0u,"SZ@NDS pc_free_memory_inode: freeing free pinode = %p !!!", pinode);
				OS_RELEASE_FSCRITICAL()
				return;
			}
		}
		pinode->pnext = pc_finode_free_pool();
		/*set the global varibale pointer */
		pc_set_finode_free_pool(pinode);
		OS_RELEASE_FSCRITICAL()
		preturn = pinode;
	} else {
		XDEBUG_ERROR_0(0u,"SZ@NDS pc_free_memory_inode: pinode = 0 !!!!!");
		assert(pinode);
	}
}
/**************************************************************************
    PC_MEMORY_FINODE -  Allocate a FINODE structure
   \-Description
		allocates and zeroes the space needed to
		store a FINODE structure. 
 
	\-Returns
		If an ALLOC returns a valid pointer or NULL if no more core. 
 
*****************************************************************************/

FINODE *pc_memory_finode(void)                            /*__fn__*/
{
	XDEBUG_DEFINE_FUNC(pc_memory_finode) /* automatically added */ 
	FINODE *preturn;
	/* Alloc: return the first structure from the freelist */
	OS_CLAIM_FSCRITICAL()
	preturn =  pc_finode_free_pool();
	if (preturn) {
		/*set the global varibale pointer */
		pc_set_finode_free_pool(preturn->pnext);
		/* Zero the structure */
		pc_memfill(preturn, sizeof(FINODE) , (byte) 0);
		OS_RELEASE_FSCRITICAL()
#ifdef DEBUG_INODE
		XDBG_Printf("SZ@NDS pc_memory_finode: allocated  pinode = 0x%x\n", preturn);
#endif
	} else {
		OS_RELEASE_FSCRITICAL()
		pc_report_error(PCERR_FINODEALLOC);
#ifdef DEBUG_INODE
		XDEBUG_ERROR_0(0u,"SZ@NDS pc_memory_finode failed !!!!!");
#endif
	}
	return(preturn);
}

/**************************************************************************
    pc_get_memory_buff  - return pointer to memory buff
   \-Description
		Gets pointer to memory buff of cluster size. the buffer is set with zeros.
 		For XTVFS internal usage.
 		*********** assuming it's being called under In/Out locks ***********
    \- Parameters
		- ppartno 	: in, ppart number
		- num_bytes  : in, requested buffer size
	\-Returns
		if given num_bytes is bigger than buff size - return NULL.
		else return aligned pointer to the begining of the memory buff 
 
*****************************************************************************/
byte* pc_get_memory_buff(int ppartno ,int num_bytes)
{	
	static unsigned long aligned_ptr = 0;

	if (num_bytes > CLUSTER_SIZE){
		return NULL;
	}
	/* get aligned buff (performed only once) */
	if (!aligned_ptr){
		aligned_ptr = XtvfsAlignBuffer(ppartno,_mem_buff);
	}	
	pc_memfill((byte*) aligned_ptr, num_bytes , (byte) 0);
  	return (byte*) aligned_ptr;
}

/****************************************************************************
    XtvfsInitDiskStructure- Reset disks data structures

   \-Description
		Reset one or all disks data structures according to parameter.
   \- Parameters
		- ppartno : in, ppart number
   \-Returns
		None
****************************************************************************/
void XtvfsInitDiskStructure(int diskno)
{
	XDEBUG_DEFINE_FUNC(XtvfsInitDiskStructure) /* automatically added */ 
	/* MAX_NUM_DISKS indicates that all disks structures should be reset.Should be called as part of XTVFS Init*/
	if(MAX_NUM_DISKS == diskno){
		memset(mem_drives_structures,0,sizeof(mem_drives_structures)); 
	}
	else if(IS_VALID_DISK_NUMBER(diskno)){ /*Reset one disk data - if valid number*/
		memset(&mem_drives_structures[diskno],0,sizeof(XDRIVE)); 
	}
	else{
		/*diskno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS::XtvfsInitDiskStructure Given diskno(= %d) is out of range. !!!!! ", diskno);
	}
}
/****************************************************************************
    XtvfsInitPpartsStructure- Reset pparts data structures
 
   \-Description
		Reset one or all pparts data structures according to parameter.
   \- Parameters
		- ppartno : in, ppart number
   \-Returns
		None
****************************************************************************/
void XtvfsInitPpartsStructure(int ppartno)
{
	XDEBUG_DEFINE_FUNC(XtvfsInitPpartsStructure) /* automatically added */ 
	/* MAX_NUM_PHYS_PARTS indicates that all pparts structures should be reset.Should be called as part of XTVFS Init*/
	if(MAX_NUM_PHYS_PARTS == ppartno){
		memset(mem_phy_parts_structures,0,sizeof(mem_phy_parts_structures)); 
	}
	else if(IS_VALID_PPART_NUMBER(ppartno)){ /* one ppart reset - if is valid number*/
		memset(&mem_phy_parts_structures[ppartno],0,sizeof(PHPARTITION)); 
	}
	else{
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS::XtvfsInitPpartsStructure Given ppartno(= %d) is out of range. !!!!! ", ppartno);
	}
}
/****************************************************************************
    XtvfsInitLpartsStructure- Reset logical partitions data structures of given ppart number
 
   \-Description
		Reset logical partitions data structures of one or all pparts - according to parameter.
   \- Parameters
		- ppartno : in, ppart number
   \-Returns
		None
****************************************************************************/
void XtvfsInitLpartsStructure(int ppartno)
{
	XDEBUG_DEFINE_FUNC(XtvfsInitLpartsStructure) /* automatically added */ 
	/* MAX_NUM_PHYS_PARTS indicates that all logical partitions structures should be reset.Should be called as part of XTVFS Init*/
	if(MAX_NUM_PHYS_PARTS == ppartno){
		memset(mem_lparts_structures,0,MAX_NUM_LOGIC_PARTS * MAX_NUM_PHYS_PARTS * sizeof(LPARTITION)); 
	}
	else if(IS_VALID_PPART_NUMBER(ppartno)){/* One laprtitions pair - if ppart number is valid*/
		memset(&mem_lparts_structures[ppartno],0,MAX_NUM_LOGIC_PARTS*sizeof(LPARTITION)); 
	}
	else{
		/*diskno is not ppartno - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS::XtvfsInitLpartsStructure Given ppartno(= %d) is out of range. !!!!! ", ppartno);
	}
}



/****************************************************************************
    GetPartitionString- Returns a string representation of the type of partition
 
   \-Description
		two partitions exists in the file system - Stream and Data. Given a code
		the function returns the relevant string.
   \- Parameters
		- lpart_type : in, partition type
   \-Returns
		A string representation of the partition code.
****************************************************************************/
char* GetPartitionString(LPART_TYPE lpart_type) 
{

	assert( lpart_type < MAX_NUM_LOGIC_PARTS ) ; 
	return partitions_str[lpart_type] ; 

}
