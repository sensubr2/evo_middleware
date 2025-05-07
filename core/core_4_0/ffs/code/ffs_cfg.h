/*****************************************************************************
*  Copyright (c) 1995 - 2005  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in NDS Limited 
*  and may not be used except in accordance with the terms of the licence that you 
*  have entered into with NDS Limited. 
*  Use of this material without an express licence from NDS Limited shall be an  
*  infringement of copyright and any other intellectual property rights that may
*  be incorporated with this material.
******************************************************************************
*
*  Project Name        :    A3
*  Task/Module Name    :    Flash Filing System
*  File Name           :    ffs_cfg.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    8 September 2005
*
*  Description         :    Flashing Filing System Configuration
*                      :    This file is used to configure FFS for integration
*                           on different platforms.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*    $Revision:   1.0  $$Author:   prakashk  $$Date:   Nov 02 2006 12:35:30  $
*
******************************************************************************/

#ifdef FFS_USED 

#ifndef FFS_CFG_H_INCLUDED
#define FFS_CFG_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif


/******************************************
 *
 * Constants
 *
 ******************************************/

/* This buffer is essential to the consolidation process
 * and a warrants special mention.  The memory footprint
 * of FFS can be reduced by making this buffer smaller.
 *
 * The smaller the buffer the longer the consolidation
 * process and write data comparison may take.  Integrator beware.
 *
 * Consolidation occurs on a file by file basis.  If the
 * buffer is smaller than a file, then the file consolidation
 * will take longer as multiple read operations are required.
 *
 * If duplicate write data checking is enabled by the macro
 * FFS_REMOVE_DUPLICATE_BYTE_WRITES being defined then this working buffer
 * is also used to read file data in before a comparison is made.
 *
 * The optimum size for this buffer is the size of the largest 
 * file in the FFS volume.  A value of 0xFFFF is recommended.
 */
#define FFS_STATIC_WORKING_BUFFER_SIZE      0xFFFF


/* If defined, blocks of bytes are removed from write operations if they
 * duplicate the existing file data. (Slower, but increases flash longevity)
 *
 * If not defined, data is always written regardless of whether it is
 * duplicate or not. (Faster, but decreases flash longevity)
 */
/*#define FFS_REMOVE_DUPLICATE_BYTE_WRITES*/


/* Number of bytes to use for the file_id used bitmap. 
 * The larger this bitmap, the faster file creations are.  
 * Ideal is 8192 (0x10000/8) covering every single file_id possible.
 * IT MUST BE a power of 2 and: 0x0004 <= X <= 0xFFFF. 
 *
 * The integrator can reduce the memory footprint of FFS by reducing this
 * bitmap size, at the expense of FFS operational speed.
 */
#define FFS_SIZE_FILE_ID_BITMAP         8192


/* If defined, at initialisation time all files found in the FFS volume are
 * created inside the FILE MANAGER (FM) component. 
 */
/*#define FFS_INSTANTIATE_FILEMAN_FILES*/ /* nazeel : removed as this is not needed as of now */


/* The byte size of the FFS write cache.  The write cache is used to buffer
 * asynchronous writes before the FFS task is ready to commit the writes. 
 * If the write cache becomes full then the next write operation is blocked
 * until space becomes available.  */

/*FFS_CACHE_SIZE is cahnged from 4KB to 64KB as it improves the performance in writing to flash (taking less time)*/
#define FFS_CACHE_SIZE          (65536)



/* CQ79113
   Defines the byte alignment of journals written into flash memory. Some 
   compilers will generate code to extract WORD and DWORD values from
   unaligned addresses and some compilers won't. */
#define FFS_DATA_ALIGNMENT      4


#ifdef __cplusplus
};
#endif

#endif /* FFS_CFG_H_INCLUDED */

#endif /* FFS_USED */
