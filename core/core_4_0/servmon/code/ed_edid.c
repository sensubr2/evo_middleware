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
*  Task/Module Name    :  EDID structure handling
*  File Name           :  ed_edid.c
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

/* General includes */
#include "type.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes*/
#include "ed_edid.h"
#include "coredbg.h"

#ifdef HDTV

/*=============================================================================*/
/*                                                                             */
/* LOCAL CONSTANTS                                                             */
/*                                                                             */
/*=============================================================================*/

#define STD_TIMING_REFRESH_OFFSET   60  /* 60Hz */

#define EISA_CHAR_OFFSET        0x40    /* ASCII 'A' */
#define EISA_CHAR0_MASK         0x7C
#define EISA_CHAR0_SHIFT        2
#define EISA_CHAR1_MASK1        0x03
#define EISA_CHAR1_SHIFT1       3
#define EISA_CHAR1_MASK2        0xE0
#define EISA_CHAR1_SHIFT2       5
#define EISA_CHAR2_MASK         0x1F

#define CHROMA_SCALE            1024.0f
#define BITS76_MASK             0xC0
#define BITS54_MASK             0x30
#define BITS32_MASK             0x0C
#define BITS10_MASK             0x03
#define SHIFTBACK               2

#define BITS7654_MASK           0xF0
#define BITS3210_MASK           0x0F

#define SHIFT_2                 2
#define SHIFT_4                 4
#define SHIFT_6                 6
#define SHIFT_8                 8


#define UNUSED_STD_TIMING_BYTE  0x01
#define STD_TIMING_H_OFFSET     31
#define STD_TIMING_H_MULT       8

#define NUM_STD_TIMING_IDS      8

#define MIN_VERT_RATE_INDEX     5
#define MAX_VERT_RATE_INDEX     6
#define MIN_HORIZ_RATE_INDEX    7
#define MAX_HORIZ_RATE_INDEX    8
#define MAX_PIXEL_CLOCK_INDEX   9
#define START_FREQ_INDEX        12
#define C_INDEX                 13
#define M_INDEX_1               14
#define M_INDEX_2               15
#define K_INDEX                 16
#define J_INDEX                 17

#define GTF_PARAM_SCALE         2.0f
#define GTF_FREQ_SCALE          2
#define PIXEL_CLOCK_MULTIPLIER  10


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


static void EDID_DecodeStdTimingID(const UBYTE *std_timing, EDID_STANDARD_TIMING *timing);

/*******************************************************************************
 *
 *  Function Name : EDID_CheckBlockChecksum
 *  Description   : Verifies the checksum of the (generic) (E-)EDID block
 *
 *  Parameters    : block - pointer to the block buffer
 *  Changes       : nothing
 *  Returns       : TRUE if checksum OK, FALSE if failure
 *    
 ******************************************************************************/
BOOLEAN EDID_CheckBlockChecksum(const UBYTE *block)
{
    USHORT i;
    UBYTE total = 0;
 
    /* Sum all the bytes */
    for (i = 0; i < EEDID_BLOCK_SIZE; i ++)
        total = total + block[i];

    /* Checksum is OK if all bytes total 0 */
    return (BOOLEAN)(total == 0);
}

/*******************************************************************************
 *
 *  Function Name : EDID_CheckBlock
 *  Description   : Verifies checksum and tag of EDID block
 *
 *  Parameters    : block - pointer to EDID_BLOCK
 *  Changes       : nothing
 *  Returns       : TRUE if block checksum and tag OK, FALSE otherwise
 *    
 ******************************************************************************/
BOOLEAN EDID_CheckBlock(const EDID_BLOCK *block)
{
    BOOLEAN checksum_ok;
    BOOLEAN header_ok;

    /* Checksum is OK if all bytes total 0 */
    checksum_ok = EDID_CheckBlockChecksum((const UBYTE *)block);

    /* "VESA Enhanced Extended Display Identification Data - Implementation Guide",
       section 4.1 states that future versions of the EDID data structure may not contain
       the full 8-byte header, so the header should NOT be used to determine if this is 
       a valid EDID block.

       The assumption is made that the first byte represents the tag (0x00) and will remain static */
    header_ok = (BOOLEAN)(block->block.fields.header[0] == EDID_TAG);

    return (BOOLEAN)(checksum_ok && header_ok);
}

/*******************************************************************************
 *
 *  Function Name : EDID_Eisa3IDToString
 *  Description   : Converts 2 bytes to 3 characters for EISA ID String
 *
 *  Parameters    : eisa_3_id [in]  - pointer to 2 byte name data
 *                  id_string [out] - pointer to name string (3 characters + NULL)
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void EDID_Eisa3IDToString(const UBYTE *eisa_3_id, char *id_string)
{
	/* Convert compressed ASCII to uncompressed string */
	/* 1=A, 26=Z: Bits: *1111122 22233333, where 1/2/3 is the character */
    /* Offset of 0x40 is for ASCII 'A' */

	id_string[0] = (char)(EISA_CHAR_OFFSET + ((eisa_3_id[0] & EISA_CHAR0_MASK) >> EISA_CHAR0_SHIFT));
	id_string[1] = (char)(EISA_CHAR_OFFSET + (((eisa_3_id[0] & EISA_CHAR1_MASK1) << EISA_CHAR1_SHIFT1) | 
                                               ((eisa_3_id[1] & EISA_CHAR1_MASK2) >> EISA_CHAR1_SHIFT2)));
	id_string[2] = (char)(EISA_CHAR_OFFSET + (eisa_3_id[1] & EISA_CHAR2_MASK));
    id_string[3] = '\0';
}
 
/*******************************************************************************
 *
 *  Function Name : EDID_ExtractChromaticity
 *  Description   : Extracts the chromaticity information
 *
 *  Parameters    : block [in]   - pointer to EDID block
 *                  chroma [out] - pointer to result structure
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void EDID_ExtractChromaticity(const EDID_BLOCK *block, EDID_CHROMA *chroma)
{
    USHORT temp;
    
    /* Red X */
    temp = (USHORT)((block->block.fields.rg_low & BITS76_MASK) >> SHIFT_6);
    temp |= (block->block.fields.red_x) << SHIFTBACK;
    chroma->red.x = (float)temp / CHROMA_SCALE;

    /* Red Y */
    temp = (USHORT)((block->block.fields.rg_low & BITS54_MASK) >> SHIFT_4);
    temp |= (block->block.fields.red_y) << SHIFTBACK;
    chroma->red.y = (float)temp / CHROMA_SCALE;

    /* Green X */
    temp = (USHORT)((block->block.fields.rg_low & BITS32_MASK) >> SHIFT_2);
    temp |= (block->block.fields.green_x) << SHIFTBACK;
    chroma->green.x = (float)temp / CHROMA_SCALE;

    /* Green Y */
    temp = (USHORT)((block->block.fields.rg_low & BITS10_MASK));
    temp |= (block->block.fields.green_y) << SHIFTBACK;
    chroma->green.y = (float)temp / CHROMA_SCALE;

    /* Blue X */
    temp = (USHORT)((block->block.fields.bw_low & BITS76_MASK) >> SHIFT_6);
    temp |= (block->block.fields.blue_x) << SHIFTBACK;
    chroma->blue.x = (float)temp / CHROMA_SCALE;

    /* Blue Y */
    temp = (USHORT)((block->block.fields.bw_low & BITS54_MASK) >> SHIFT_4);
    temp |= (block->block.fields.blue_y) << SHIFTBACK;
    chroma->blue.y = (float)temp / CHROMA_SCALE;

    /* White X */
    temp = (USHORT)((block->block.fields.bw_low & BITS32_MASK) >> SHIFT_2);
    temp |= (block->block.fields.white_x) << SHIFTBACK;
    chroma->white.x = (float)temp / CHROMA_SCALE;

    /* White Y */
    temp = (USHORT)((block->block.fields.bw_low & BITS10_MASK));
    temp |= (block->block.fields.white_y) << SHIFTBACK;
    chroma->white.y = (float)temp / CHROMA_SCALE;
}

/*******************************************************************************
 *
 *  Function Name : EDID_DecodeStdTimingID
 *  Description   : Decodes a single Standard Timing field from the EDID block
 *
 *  Parameters    : std_timing [in] - pointer to standard timing section
 *                  timing [out]    = return of decoded standard timing structure
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
static void EDID_DecodeStdTimingID(const UBYTE *std_timing, EDID_STANDARD_TIMING *timing)
{
    /* Default to unused */
    timing->valid = FALSE;
        
    /* Unused Standard Timing information fields are set so 0x0101 */
    if (std_timing[0] != UNUSED_STD_TIMING_BYTE && std_timing[1] != UNUSED_STD_TIMING_BYTE)
    {
        timing->valid=TRUE;
        
        timing->horiz_active_pixels = (USHORT)((std_timing[0] + STD_TIMING_H_OFFSET) * STD_TIMING_H_MULT);
    
        switch ((std_timing[1] & BITS76_MASK) >> SHIFT_6)
        {
        case 0:
            timing->aspect_ratio = AR_16_TO_10;
            break;
        case 1:
            timing->aspect_ratio = AR_4_TO_3;
            break;
        case 2:
            timing->aspect_ratio = AR_5_TO_4;
            break;
        case 3:
            timing->aspect_ratio = AR_16_TO_9;
            break;
        default:
            timing->aspect_ratio = AR_4_TO_3;
#ifdef HDTV_DEBUG
                  CORE_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"EDID_DecodeStdTimingID","Unexpected Aspect Ratio (forcing to 4:3)!\n"));
#endif
            break;
        }

        timing->refresh_rate = (UBYTE)((std_timing[1] & 0x3F) + STD_TIMING_REFRESH_OFFSET);
    }
}

/*******************************************************************************
 *
 *  Function Name : EDID_DecodeStdTimingIDs
 *  Description   : Decodes a 8 standard timing IDs
 *
 *  Parameters    : block [in] - pointer to EDID block
 *                  timing [out] - pointer to an array of 8 decoded standard timing blocks
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void EDID_DecodeStdTimingIDs(const EDID_BLOCK *block, EDID_STANDARD_TIMING *timing)
{
    UBYTE i;

    for (i = 0; i < NUM_STD_TIMING_IDS; i ++)
    {
        EDID_DecodeStdTimingID(block->block.fields.std_timing_id[i], &timing[i]);
    }
}


/*******************************************************************************
 *
 *  Function Name : EDID_QryDetailedTimingDesc
 *  Description   : Determines if the detailed timing block is a detailed timing
 *                  information or a descriptor
 *
 *  Parameters    : detailed_timing [in] = pointer to detailed timing block
 *  Changes       : nothing
 *  Returns       : TRUE if descriptor, FALSE if detailed timing information
 *    
 ******************************************************************************/
BOOLEAN EDID_QryDetailedTimingDesc(const UBYTE *detailed_timing)
{
    /* Returns true if PixelClock/Flag = 0: this indicates a descriptor */
    return (BOOLEAN)(detailed_timing[0] + detailed_timing[1] == 0);
}

/*******************************************************************************
 *
 *  Function Name : EDID_DecodeDetailedTiming
 *  Description   : Decodes a single instance of detailed timing information
 *
 *  Parameters    : detailed_timing [in] - pointer to detailed timing block
 *                  timing [out]         - pointer to decoded detailed timing structure
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void EDID_DecodeDetailedTiming(const UBYTE *detailed_timing, EDID_DETAILED_TIMING *timing)
{
    timing->pixel_clock = (detailed_timing[0] + (detailed_timing[1] << 8)) * 10000;

    timing->horiz_active = (USHORT)(detailed_timing[2] + ((detailed_timing[4] & BITS7654_MASK) << SHIFT_4));
    timing->horiz_blanking = (USHORT)(detailed_timing[3] + ((detailed_timing[4] &BITS3210_MASK) << SHIFT_8));

    timing->vert_active = (USHORT)(detailed_timing[5] + ((detailed_timing[7] & BITS7654_MASK) << SHIFT_4));
    timing->vert_blanking = (USHORT)(detailed_timing[6] + ((detailed_timing[7] & BITS3210_MASK) << SHIFT_8));

    timing->horiz_sync_offset = (USHORT)(detailed_timing[8] + ((detailed_timing[11] & BITS76_MASK) << SHIFT_2));
    timing->horiz_sync_width = (USHORT)(detailed_timing[9] + ((detailed_timing[11] & BITS54_MASK) << SHIFT_4));
    timing->vert_sync_offset = (UBYTE)(((detailed_timing[10] & BITS7654_MASK) >> SHIFT_4) + ((detailed_timing[11] & BITS32_MASK) << SHIFT_2));
    timing->vert_sync_width = (UBYTE)((detailed_timing[10] & BITS3210_MASK) + ((detailed_timing[11] & BITS10_MASK) << SHIFT_4));

    timing->horiz_image_size = (USHORT)(detailed_timing[12] + ((detailed_timing[14] & BITS7654_MASK) << SHIFT_4));
    timing->vert_image_size = (USHORT)(detailed_timing[13] + ((detailed_timing[14] & BITS3210_MASK) << SHIFT_8));

    timing->horiz_border = detailed_timing[15];
    timing->vert_border = detailed_timing[16];

    /* Flag decoding - there are more bits that can be decoded */
    timing->interlaced = (detailed_timing[17] & 0x80) ? TRUE : FALSE;
}

/*******************************************************************************
 *
 *  Function Name : EDID_GetTimingDescType
 *  Description   : Returns the tag of the timing descriptor
 *
 *  Parameters    : detailed_timing [in] - pointer to detailed timing block
 *  Changes       : nothing
 *  Returns       : value of detailed timing type tag
 *    
 ******************************************************************************/
UBYTE EDID_GetTimingDescType(const UBYTE *detailed_timing)
{
    /* Return the flag byte */
    return detailed_timing[3];
}

/*******************************************************************************
 *
 *  Function Name : EDID_TD_GetASCIIString
 *  Description   : Gets an ASCII string from a Timing Descriptor block
 *
 *  Parameters    : desc [in]  - descriptor block
 *                  text [out] - output text, null terminated
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void EDID_TD_GetASCIIString(const UBYTE *desc, char *text)
{
    UBYTE i = 0;
    
    /* Descriptor Data is at offset of 5 bytes */
    desc += 5;

    do
    {
        /* Expression simplified to remove ambiguity */
        text[i] = (char)desc[i];
        i++;
    }
    while (i < 13 && desc[i] != 0x0A);

    /* Append terminator */
    text[i] = '\0';
}

/*******************************************************************************
 *
 *  Function Name : EDID_TD_DecodeMonitorRangeLimits
 *  Description   : Decodes the monitor range limits Timing Descriptor block
 *
 *  Parameters    : desc [in]    - range limits descriptor
 *                  limits [out] - decoded range limits structure
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void EDID_TD_DecodeMonitorRangeLimits(const UBYTE *desc, EDID_TD_RANGE_LIMITS *limits)
{
    limits->min_vert_rate = desc[MIN_VERT_RATE_INDEX];
    limits->max_vert_rate = desc[MAX_VERT_RATE_INDEX];
    limits->min_horiz_rate = desc[MIN_HORIZ_RATE_INDEX];
    limits->max_horiz_rate = desc[MAX_HORIZ_RATE_INDEX];
    limits->max_pixel_clock = (USHORT)(desc[MAX_PIXEL_CLOCK_INDEX] * PIXEL_CLOCK_MULTIPLIER);

    if (desc[10] != 0)
    {
        /* Secondary GTF parameters are included */
        limits->secondary_gtf = TRUE;
        limits->start_freq = (USHORT)(desc[START_FREQ_INDEX] * GTF_FREQ_SCALE);
        limits->C = (float)desc[C_INDEX] / GTF_PARAM_SCALE;
        limits->M = (USHORT)(desc[M_INDEX_1] + (desc[M_INDEX_2] << SHIFT_8));
        limits->K = desc[K_INDEX];
        limits->J = (float)desc[J_INDEX] / GTF_PARAM_SCALE;
    }
    else
    {
        /* No secondary GTF parameters */
        limits->secondary_gtf = FALSE;
    }
    
}
#endif /* HDTV */

