/*****************************************************************************
*  Copyright (c) 2005  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  A3
*  Task/Module Name    :  Block Map Extension parser function definitions
*  File Name           :  ed_tiext.h
*  Author              :  Rich Meston
*  Originated          :  08/02/2005
*
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.0  $$Author:   srilakshmir  $$Date:   Mar 07 2007 20:12:00  $
*
******************************************************************************/

#ifndef BLKMP_H_INCLUDED
#define BLKMP_H_INCLUDED

#define EEDID_BLKMP_TAG             0xF0

/* Definition of a structure to hold an DIEXT block - 128 bytes buffer with field mapping */
typedef struct blockmap_block {
    union {
        UBYTE _buffer[EEDID_BLOCK_SIZE];
        
        struct {
            /* Header */
            UBYTE tag;                 /* 0xF0 */
            
            UBYTE tags[126];           /* Tags of other blocks */

            UBYTE checksum;

        } fields;
    } block;
} BLKMP_BLOCK;

BOOLEAN BLKMP_CheckBlock(const BLKMP_BLOCK *block);
UBYTE BLKMP_ReadBlockMap(const BLKMP_BLOCK *block);
UBYTE BLKMP_GetBlockTag(UBYTE indx);

#endif /* BLKMP_H_INCLUDED */

