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
*  Project Name        :  MOR
*  Task/Module Name    :  Block Map Extension parser functionality
*  File Name           :  ed_blkmp.c
*  Author              :  Rich Meston
*  Originated          :  08/02/2005
*
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   umeshns  $$Date:   Jun 14 2007 23:20:18  $
*
******************************************************************************/

#include "type.h"
#include "ed_edid.h"
#include "ed_blkmp.h"
#ifdef HDTV
/*=============================================================================*/
/*                                                                             */
/* LOCAL CONSTANTS                                                             */
/*                                                                             */
/*=============================================================================*/

#define MAX_BLOCKMAP_BLOCKS 126


/*=============================================================================*/
/*                                                                             */
/* LOCAL ENUMERATIONS                                                          */
/*                                                                             */
/*=============================================================================*/

/*=============================================================================*/
/*                                                                             */
/* LOCAL STRUCTURES / UNION ETC                                                */
/*                                                                             */
/*=============================================================================*/

/*=============================================================================*/
/*                                                                             */
/* LOCAL DATA DEFINITIONS                                                      */
/*                                                                             */
/*=============================================================================*/

static UBYTE f_block_map_tag[MAX_BLOCKMAP_BLOCKS];
static UBYTE f_total_blockmap_blocks = 0;


/*=============================================================================*/
/*                                                                             */
/* PUBLIC FUNCTION PROTOTYPES                                                  */
/*                                                                             */
/*=============================================================================*/

/*=============================================================================*/
/*                                                                             */
/* LOCAL FUNCTION PROTOTYPES                                                   */
/*                                                                             */
/*=============================================================================*/

/*=============================================================================*/
/*                                                                             */
/* LOCAL MACROS                                                                */
/*                                                                             */
/*=============================================================================*/



/*******************************************************************************
 *
 *  Function Name : BLKMP_CheckBlock
 *  Description   : Verifies checksum and tag of Block Map block
 *
 *  Parameters    : block - pointer to BLKMP_BLOCK
 *  Changes       : nothing
 *  Returns       : TRUE if block checksum and tag OK, FALSE otherwise
 *    
 ******************************************************************************/
BOOLEAN BLKMP_CheckBlock(const BLKMP_BLOCK *block)
{
    BOOLEAN checksum_ok;
    BOOLEAN header_ok;

    /* Checksum is OK if the total of all the bytes in the block is 0 */
    checksum_ok = EDID_CheckBlockChecksum((const UBYTE *)block);
    
    /* Check that the header tag is correct */
    header_ok = (BOOLEAN)(block->block.fields.tag == EEDID_BLKMP_TAG);

    return (BOOLEAN)(checksum_ok && header_ok);
}

/*******************************************************************************
 *
 *  Function Name : BLKMP_ReadBlockMap
 *  Description   : Reads the block map into a local structure
 *
 *  Parameters    : block - pointer to BLKMP_BLOCK
 *  Changes       : nothing
 *  Returns       : number of blocks in the block map
 *    
 ******************************************************************************/
UBYTE BLKMP_ReadBlockMap(const BLKMP_BLOCK *block)
{
    UBYTE i = 0;
    
    while ((i < MAX_BLOCKMAP_BLOCKS) && (block->block.fields.tags[i] != 0))
    {
        f_block_map_tag[i] = block->block.fields.tags[i];        
        
        /* Inrement the index */
        i++;
    }

    /* Store the count for future parameter validation */
    f_total_blockmap_blocks = i;

    /* Return the number of blocks in this block map */
    return f_total_blockmap_blocks; 
}

/*******************************************************************************
 *
 *  Function Name : BLKMP_GetBlockTag
 *  Description   : Gets the tag at the specified index in the block map structure
 *
 *  Parameters    : index - index into the block map structure (starting at 0)
 *  Changes       : nothing
 *  Returns       : tag of the specified block map entry
 *    
 ******************************************************************************/
UBYTE BLKMP_GetBlockTag(UBYTE index)
{
    UBYTE retval = 0;   /* No tag */
    
    /* Verify that the parameter is in range */
    if (index < f_total_blockmap_blocks)
    {
        retval = f_block_map_tag[index];
    }

    return retval;
    
}
#endif /* HDTV */

