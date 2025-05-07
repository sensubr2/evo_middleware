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
*  Task/Module Name    :  Timing Information Extension (E-EDID TI-EXT) block handling
*  File Name           :  ed_tiext.c
*  Author              :  Rich Meston
*  Originated          :  08/02/2005
*
*  Description         :  
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   umeshns  $$Date:   Jun 14 2007 23:20:20  $
*
******************************************************************************/



#include <string.h>

#include "type.h"
#include "ed_edid.h"
#include "ed_tiext.h"  /* Requires edid.h included before */

#ifdef HDTV

/*=============================================================================*/
/*                                                                             */
/* LOCAL CONSTANTS                                                             */
/*                                                                             */
/*=============================================================================*/

#define CEA_AUDIO_DATA_TAG      1
#define CEA_VIDEO_DATA_TAG      2
#define CEA_VENDOR_TAG          3
#define CEA_SPEAKER_ALLOC_TAG   4
#define CEA_EXTENSION_TAG       7
#define CEA_YCBCR_420_VIDEO_DATA_TAG  14


#define BIT7_MASK               0x80
#define BIT6_MASK               0x40
#define BIT5_MASK               0x20
#define BIT4_MASK               0x10
#define BIT3_MASK               0xF0
#define BITS765_MASK            0xE0
#define BITS43210_MASK          0x1F

#define SHIFT_5                 5
#define SHIFT_8                 8
#define SHIFT_16                16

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
 *  Function Name : TIEXT_CheckBlock
 *  Description   : Verifies checksum and tag of TIEXT block
 *
 *  Parameters    : block - pointer to TIEXT_BLOCK
 *  Changes       : nothing
 *  Returns       : TRUE if block checksum and tag OK, FALSE otherwise
 *    
 ******************************************************************************/
BOOLEAN TIEXT_CheckBlock(const TIEXT_BLOCK *block)
{
    BOOLEAN checksum_ok;
    BOOLEAN header_ok;

    /* Checksum is OK if all bytes total 0 */
    checksum_ok = EDID_CheckBlockChecksum((const UBYTE *)block);
    
    /* Check that the header tag is correct */
    header_ok = (BOOLEAN)(block->block.fields.header == EEDID_TIEXT_TAG);

    return (BOOLEAN)(checksum_ok && header_ok);
}

/*******************************************************************************
 *
 *  Function Name : TIEXT_GetTimingBlocks
 *  Description   : Gets a set of pointers to up to 6 extended timing information blocks
 *
 *  Parameters    : block [in]        - pointer to complete Timing Extension block
 *                  timing_desc [out] - pointer to pointer for each info block - ensure caller
 *                                      supplies a pointer with memory for at least 6 pointers.
 *                  
 *  Changes       : 
 *  Returns       : number of timing information blocks present in this TIEXT block
 *    
 ******************************************************************************/
UBYTE TIEXT_GetTimingBlocks(const TIEXT_BLOCK *block, UBYTE const **timing_desc)
{
    /* Count the number of blocks */
    UBYTE block_count = 0;
    UBYTE indx = block->block.fields.d;

    /* Maximum possible start is offset=110 bytes (18 bytes long, last byte of block is checksum) */
    while ((indx < (EEDID_BLOCK_SIZE - DETAILED_TIMING_DESC_SIZE)) && 
           (block->block._buffer[indx] + block->block._buffer[indx+1] != 0))
    {
        /* Store a pointer to the timing info block */
        timing_desc[block_count] = &block->block._buffer[indx];

        /* Found another block - increment the count */
        block_count ++;

        /* And try again 18 bytes later */
        indx += DETAILED_TIMING_DESC_SIZE;
    }

    return block_count;
}

/*******************************************************************************
 *
 *  Function Name : TIEXT_DecodeNativeByte
 *  Description   : Decodes the byte containing native and support information
 *
 *  Parameters    : block [in] - pointer to timing extension block
 *                  native_support [out] - decoded native and support information
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void TIEXT_DecodeNativeByte(const TIEXT_BLOCK *block,
                            TIEXT_NATIVE_SUPPORT *native_support)
{
    native_support->underscan_support   = (block->block.fields.native_support & BIT7_MASK) ? TRUE : FALSE;
    native_support->basic_audio_support = (block->block.fields.native_support & BIT6_MASK) ? TRUE : FALSE;
    native_support->ycbcr444_support    = (block->block.fields.native_support & BIT5_MASK) ? TRUE : FALSE;
    native_support->ycbcr422_support    = (block->block.fields.native_support & BIT4_MASK) ? TRUE : FALSE;

    native_support->no_of_native_formats = (UBYTE)(block->block.fields.native_support & BIT3_MASK);
}


/*******************************************************************************
 *
 *  Function Name : TIEXT_DecodeCEADataBlock
 *  Description   : Decodes the CEA data block in Rev 3 Timing Info Extension
 *
 *  Parameters    : block [in] - pointer to timing extension block
 *                  data_block_collection [out] - decoded data block
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void TIEXT_DecodeCEADataBlock(const TIEXT_BLOCK *block,
                                        CEA_DATA_BLOCK_COLLECTION *data_block_collection)
{
    UBYTE count;
    const UBYTE *cea_block;
    UBYTE *cea_block_end;
    UBYTE i;
    BOOLEAN unrecognised_tag;
    UBYTE sad_index;

    /* Get a pointer to the start of the CEA Data Block */
    cea_block = &block->block.fields.data_block_start;
    
    /* Calculate the end pointer */
    cea_block_end = (UBYTE *)(block->block.fields.d + (ULONG)block);

    /* Initialise the data_block_collection to 0 (this includes the counters) */
    memset(data_block_collection, 0, sizeof(CEA_DATA_BLOCK_COLLECTION)); /*lint !e534 */

    unrecognised_tag = FALSE;    

    while (!unrecognised_tag && cea_block < cea_block_end)
    {

        /* Search through the CEA Data Block for tags */
        switch ((*cea_block & BITS765_MASK) >> SHIFT_5)
        {
        case CEA_AUDIO_DATA_TAG:
            count = (UBYTE)((*cea_block & BITS43210_MASK) / SHORT_AUDIO_DESC_SIZE);
            cea_block++;

            for (i = 0; i < count; i ++)
            {
                /* Protection code here 'cause of lint highlights */
                sad_index = data_block_collection->no_of_short_audio_desc;
                if (sad_index < MAX_SHORT_DESCRIPTORS)
                {
                    data_block_collection->short_audio_desc[sad_index][0] = *cea_block++;
                    data_block_collection->short_audio_desc[sad_index][1] = *cea_block++;
                    data_block_collection->short_audio_desc[sad_index][2] = *cea_block++;
                }
                
                /* Increment the number of short video desciptors */
                data_block_collection->no_of_short_audio_desc ++;
            }
            break;

        case CEA_VIDEO_DATA_TAG:
#ifdef ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT
        case CEA_EXTENSION_TAG:
#endif
            count = (UBYTE)(*cea_block & BITS43210_MASK);
#ifdef ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT
            if (CEA_EXTENSION_TAG == ((*cea_block & BITS765_MASK) >> SHIFT_5))
            {
                if(cea_block[1] == CEA_YCBCR_420_VIDEO_DATA_TAG)
                {
                    cea_block++; /* In case of Extension tag, We need to skip extra byte */
                    if (count)
                    {
                        count--; /* Count is including extended Tag Code byte */
                    }
                }
                else
                {
					cea_block++; /* Skip data tag and length byte */
                    cea_block+= count;
                    break;
                }
            }
#endif
            cea_block++;
            for (i = 0; i < count; i ++)
            {
                data_block_collection->short_video_desc[data_block_collection->no_of_short_video_desc] = *cea_block;
                /* Increment the number of short video desciptors */
                data_block_collection->no_of_short_video_desc ++;
                /* Increment the read pointer */
                cea_block++;
            }
            break;

        case CEA_VENDOR_TAG:
            count = (UBYTE)((*cea_block & BITS43210_MASK) - (IEEE_REF_ID_SIZE));
            cea_block++;

            /* CQ 158274 - HDMI crash on Sony 3DTV
                         RCA - Here the parsing of ieee reg id was wrong and offset 
                         incrementation was also wrong 
                         Fix - Corrected parsing of ieee reg id and offset incrementation */
            /* Get the IEEE Ref ID - this is the first 3 bytes */
            data_block_collection->ieee_reg_id = *cea_block + 
                                                (*(cea_block+1) << SHIFT_8) + 
                                                (*(cea_block+2) << SHIFT_16);
            cea_block += IEEE_REF_ID_SIZE;

            for (i = 0; i < count; i ++)
            {
                data_block_collection->vendor_bytes[data_block_collection->no_of_vendor_bytes] = *cea_block;
            
                /* Increment the number of short video desciptors */
                data_block_collection->no_of_vendor_bytes ++;
            
                /* Increment the read pointer */
                cea_block++;
            }
            break;

        case CEA_SPEAKER_ALLOC_TAG:
            /* Count is irrelevant for Speaker Allocation - always 3 bytes */
            cea_block++;

            data_block_collection->speaker_alloc[0] = *cea_block++;
            data_block_collection->speaker_alloc[1] = *cea_block++;
            data_block_collection->speaker_alloc[2] = *cea_block++;
            break;



        default:
            unrecognised_tag = TRUE;
#ifdef EEDID_DEBUG
            printf ("CEA Decode: Undefined Block Tag [%02X, %p->%p]!\n", *cea_block, cea_block, cea_block_end);
#endif
            break;
        }
    }
}
#endif /* HDTV */

