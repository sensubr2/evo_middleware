/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: FatInit.c $    $Revision: 5 $
  VSS last change:    $Author: Szak $    $Date: 10/27/03 11:18 $    $Modtime: 10/26/03 17:23 $
  
 Variable sized memory allocator functions for FATs.
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#ifndef __KERNEL__
#include <string.h>
#else
#include <linux/string.h>
#endif
/* project include files */
#include "xtvdisk.h"
#include "fat.h"
#include "xtvfs_xdebug.h"
XDEBUG_DEFINE_FILE("fatinit.c",XFS)
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const char *fat_ver_version_str; 
static byte    _fat_pparts_pool[MAX_NUM_PHYS_PARTS][FAT_POOL_SIZE];
static BLOCK_ALLOC		*fat_pparts[MAX_NUM_PHYS_PARTS][NUM_FATS_IN_PPART];
static FATSWAP s_FatSwap[MAX_NUM_PHYS_PARTS][NUM_FATS_IN_PPART];
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions Prototyoes
\*****************************************************************************/
static void init_fat_data(int ppartno);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
XTVFSSTATUS FatInit(int ppartno)
/*!<
  \Description: Allocate and initialize FAT RAM structures
	 Assign core memory from FAT pool array to store all or portions of FAT;
	 Align the storage according to BUFFER_ALIGNMENT  
	 Initialize fat_swap_structure of both logical partitions
  \Parameters: 
      \-in: ppartno - physical partition number.
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	byte *fat_pparts_pool;
	LPARTITION* plpart_stream = 0;
	LPARTITION* plpart_data = 0;
	
	/*Call to init the fat_low*/
	init_fat_low(ppartno);
	/*init the data structures */
	init_fat_data(ppartno);
	/*If it's general initialization of XTVFS, set zeroes to fat structures is enough*/
	if(MAX_NUM_PHYS_PARTS == ppartno){
		return XTVFS_SUCCEED;
	}
	/*Get logical partition.Validity of partitions' number is also checked.
	  But the logical partition mustn't be opened yet*/
	plpart_data = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE);
	/*Get logical partition.Validity of partitions' number is also checked.
	  But the logical partition mustn't be opened yet*/
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,FALSE);


	XDBG_Printf("SZ@NDS XTVFS:  %s,PPARTNO = %d, DFAT = %d, XFAT = %d \n", fat_ver_version_str,ppartno, DFAT_SIZE, XFAT_SIZE);
	fat_pparts_pool	=  (byte *) XtvfsAlignBuffer(ppartno,&_fat_pparts_pool[ppartno][DATA_PARTITION]);
	fat_pparts[ppartno][DATA_PARTITION]		= (BLOCK_ALLOC *) XtvfsAlignBuffer(ppartno,fat_pparts_pool);
	s_FatSwap[ppartno][DATA_PARTITION].n_blocks_total = DFAT_BUFFER_SIZE;
	assert (s_FatSwap[ppartno][DATA_PARTITION].n_blocks_total%8 == 0);
	s_FatSwap[ppartno][DATA_PARTITION].data_array		= fat_pparts[ppartno][DATA_PARTITION]->core;

	if ( NULL != plpart_stream) {
		fat_pparts[ppartno][STREAM_PARTITION]		= (BLOCK_ALLOC *) XtvfsAlignBuffer(ppartno,(void*)((unsigned long)fat_pparts[ppartno][DATA_PARTITION] + (DFAT_BUFFER_SIZE * sizeof(BLOCK_ALLOC))));
		s_FatSwap[ppartno][STREAM_PARTITION].n_blocks_total = XFAT_BUFFER_SIZE;
		assert (s_FatSwap[ppartno][STREAM_PARTITION].n_blocks_total%8 == 0);
		s_FatSwap[ppartno][STREAM_PARTITION].data_array		= fat_pparts[ppartno][STREAM_PARTITION]->core;
	}
	
	/* set and clean data fat*/
	plpart_data->fat_swap_structure = &s_FatSwap[ppartno][DATA_PARTITION];
	FatClean(&s_FatSwap[ppartno][DATA_PARTITION]);
	/* set and clean stream fat*/

	if ( NULL != plpart_stream) {
		plpart_stream->fat_swap_structure = &s_FatSwap[ppartno][STREAM_PARTITION];
		FatClean(&s_FatSwap[ppartno][STREAM_PARTITION]);
	}
	XDBG_Printf("\nDFAT_BUFFER_SIZE = %d,XFAT_BUFFER_SIZE = %d,sizeof(BLOCK_ALLOC) = %d,FAT_POOL_SIZE = %d\n",
		DFAT_BUFFER_SIZE,XFAT_BUFFER_SIZE,sizeof(BLOCK_ALLOC),FAT_POOL_SIZE);
	return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static void init_fat_data(int ppartno)

/*!<
  \Description: Init the fat's data structures of given physical partition/s.
  \Parameters: in ppartno
  \Returns: None

\*---------------------------------------------------------------------------*/

{
	XDEBUG_DEFINE_FUNC(init_fat_data) /* automatically added */ 
   /* if (MAX_NUM_PHYS_PARTS == ppartno) init all physical partitions' data because it's XTVFS initialization */
   if(MAX_NUM_PHYS_PARTS == ppartno){
	   memset(_fat_pparts_pool,0,sizeof(_fat_pparts_pool));
	   memset(fat_pparts,0,sizeof(fat_pparts));
	   memset(s_FatSwap,0,sizeof(s_FatSwap));
   }
   else if(IS_VALID_PPART_NUMBER(ppartno)){
      /*Init given physical partition's data */
      memset(&_fat_pparts_pool[ppartno][0],0,FAT_POOL_SIZE);
      memset(&fat_pparts[ppartno][0],0,sizeof(int)*NUM_FATS_IN_PPART);
      memset(&s_FatSwap[ppartno][0],0,sizeof(FATSWAP)*NUM_FATS_IN_PPART); 
   }
   else{
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:init_fat_data Given ppartno(= %d) is out of range. !!!!! ", ppartno);
   }

}


/*---------------------------------------------------------------------------*/
void FatClean(struct  fatswap* fat_swap_structure)
/*!<
  \Description: clean (zero fatswap structure
  \Parameters: in fat_swap_structure - structure to clean
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	fat_swap_structure->n_to_swap = 0;
	fat_swap_structure->n_blocks_used = 0;
	fat_swap_structure->block_0_is_valid = 0;
	pc_memfill(fat_swap_structure->pdirty, sizeof(fat_swap_structure->pdirty), (byte) 0);
	pc_memfill(fat_swap_structure->data_map, sizeof(fat_swap_structure->data_map), (byte) 0);
}
/*---------------------------------------------------------------------------*/
unsigned char * GetFatCachePtrAndSize (int ppartno,int lpart_type,int *size)
	/*!<
  \Description: Gets pointer to the FAT cache memory area and its size.
				(For XTVFS internal usage, as it is a big memory buffer)
  \Parameters: 
        \- in , Logical partition number - Whether the buffer starts from data fat or includes stream fat 
		\- out, size - size of the cache memory (bytes)
  \Returns: Aligned pointer to the begining of the cache memory
\*---------------------------------------------------------------------------*/
{
  unsigned long aligned_ptr;

  	aligned_ptr	=  XtvfsAlignBuffer(ppartno,(&_fat_pparts_pool[ppartno][DATA_PARTITION] + (lpart_type * DFAT_BUFFER_SIZE * sizeof(BLOCK_ALLOC))));
	*size = XFAT_BUFFER_SIZE * sizeof(BLOCK_ALLOC) + (!lpart_type) * DFAT_BUFFER_SIZE * sizeof(BLOCK_ALLOC);
	
  return (unsigned char*) aligned_ptr;
}

