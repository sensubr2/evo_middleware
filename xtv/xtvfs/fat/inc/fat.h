/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: fat.h $    $Revision: 3 $
  VSS last change:    $Author: Obeneliy $    $Date: 26/02/04 16:54 $    $Modtime: 26/02/04 16:53 $
  
\*****************************************************************************/

#ifndef _FAT_H_
#define _FAT_H_

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvfs_config.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* Size of the internal FAT buffers (in 512 byte chunks, should be multiple of 8). We statically 
    allocate arrays based on this in (pc_memry.c) file. Small values should be OK in the Sandisk
	environment since IO is fast. Note that reducing the Buffer size will increase the amount of 
    FAT flushing. Must be at least 1. */
/* FAT buffer for the Data partition */
#define DFAT_BUFFER_SIZE  (((DFAT_SIZE + 7)/8)*8)  

/* FAT buffer for the Stream partition */
#define XFAT_BUFFER_SIZE  (((XFAT_SIZE + 7)/8)*8)  

/* Number of FATs in one physical partition (Data logical partition + Stream logical partition) */
#define NUM_FATS_IN_PPART 2
#define FAT_POOL_SIZE (( (DFAT_BUFFER_SIZE + XFAT_BUFFER_SIZE) * sizeof(BLOCK_ALLOC)) + (NUM_FATS_IN_PPART * BUFFER_ALIGNMENT))

/* Get the maximum between DFAT_BUFFER_SIZE & XFAT_BUFFER_SIZE in order to define a FATSWAP structure
   that will suit both logical partitions (the FATSWAP structure is a managerial structure, so the memory lost
   is relatively small (comparing to define separate structure for each partition) */
#if (DFAT_BUFFER_SIZE >= XFAT_BUFFER_SIZE)
#define FAT_BUFFER_SIZE		DFAT_BUFFER_SIZE
#else
#define FAT_BUFFER_SIZE		XFAT_BUFFER_SIZE
#endif

/* Structure used to track cached fat blocks */
typedef struct fatswap
{
    word  n_to_swap;  /* Next to swap. For implementing round robin */
        /* These two counters track cache usage as we fill it. Eventually the
           FAT fills and we go into swapping mode at steady state. Currently is not used  */
    word  n_blocks_used;  /* How many blocks in the cache have we used. Currently is not used */
    word  n_blocks_total; /* How many blocks are available in the cache */
    byte   pdirty[FAT_BUFFER_SIZE/8];   /* map of blocks needing flushing. Each byte entry represent 8 blocks */
    int block_0_is_valid; /*  If TRUE then data_map[0] contains the offset
                                  of the first block of the FAT */
    dword   data_map[FAT_BUFFER_SIZE];   /* Should be 4 * FAT_BUFFER_SIZE */
								/* Table that maps block numbers in the fat to
				                              block offsets in our data array. zero means
				                              the block is not mapped. Except.. data_map[0-8]
				                              contains block zero-8 of the FAT which
				                              is at location 0-8 in the data array */
    dword* data_array;   /* Block buffer area */
} FATSWAP;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
int fat_read(LPARTITION *plpart, XSECTOR blockno, byte * buf);
/*!<
  \Description: Read FAT 8 Sectors till success or timeout:
	1.	Read the first FAT 8 sectors.
	2.	LOOP (MAX_RETRIES / 2) times
		i.	Read the second FAT sector during MRT
		ii.	Read the first FAT sector during MRT
	Its the caller responsibilty to align blockno to 4k
  \Parameters: 
      \- plpart  : Logical partition structure
      \- blockno : Sector to read
      \- buf : Buffer to read to
  \Returns: 1 on success, 0 on failure
\*---------------------------------------------------------------------------*/
int fat_read_ex(LPARTITION *plpart, XSECTOR blockno, byte * buf, int n_to_read);
/*!<
  \Description: Read FAT Sectors till success or timeout:
	1.	Read the first FAT sector.
	2.	LOOP (MAX_RETRIES / 2) times
		i.	Read the second FAT sector during MRT
		ii.	Read the first FAT sector during MRT

  \Parameters: 
      \- plpart  : Logical partition structure
      \- blockno : Sector to read
      \- buf : Buffer to read to
      \- n_to_read : number of sectors to read
  \Returns: 1 on success, 0 on failure
\*---------------------------------------------------------------------------*/
/*---------------------------------------------------------------------------*/
void init_fat_low(int ppartno);
/*!<
  \Description: Init the fat_low data
  \Parameters: 
  \Returns: None
\*---------------------------------------------------------------------------*/

/*===========================================================================*/


#endif  /* _FAT_H_ */
