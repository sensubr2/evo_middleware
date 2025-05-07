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
*  Task/Module Name    :  Timing Information Extension (E-EDID TI-EXT) block handling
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

#ifndef TIEXT_H_INCLUDED
#define TIEXT_H_INCLUDED

#define MAX_DESCRIPTORS_PER_TIEXT   6
#ifdef ENABLE_EDID_VIDEO_MODE_EXTN_SUPPORT
#define MAX_SHORT_VIDEO_DESCRIPTORS 107
#else
#define MAX_SHORT_VIDEO_DESCRIPTORS 32
#endif
#define MAX_SHORT_DESCRIPTORS       32
#define SHORT_AUDIO_DESC_SIZE       3
#define SPEAKER_ALLOC_DESC_SIZE     3
#define IEEE_REF_ID_SIZE            3

#define EEDID_TIEXT_TAG             0x02

/* Definition of a structure to hold an TIEXT block - 128 bytes buffer with field mapping */
typedef struct tiext_block {
	union {
        UBYTE _buffer[EEDID_BLOCK_SIZE];
		
        struct {
            /* Header */
            UBYTE header;           /* 0x02 */
            UBYTE revision_no;

            UBYTE d;                /* Offset to start of detailed timing descriptions */

            UBYTE native_support;   /* only present for rev 2 and above */
            UBYTE data_block_start; /* use to obtain the address of the CEA Data Block (rev3 only) */

            /* The detailed timing information is contained within the data section, 
                starting at offset <d> from the start of the block.*/
            UBYTE data[122];

            UBYTE checksum;
        } fields;
    } block;
} TIEXT_BLOCK;

/* Holds the number of native formats and support information */
typedef struct tiext_native_support {
    BOOLEAN underscan_support;
    BOOLEAN basic_audio_support;
    BOOLEAN ycbcr444_support;
    BOOLEAN ycbcr422_support;
    UBYTE no_of_native_formats;
} TIEXT_NATIVE_SUPPORT;

/* This CEA Data Block Collection is used for Timing Extension rev 3 */
typedef struct CEA_DATA_BLOCK_COLLECTION {
    UBYTE no_of_short_video_desc;
    UBYTE short_video_desc[MAX_SHORT_VIDEO_DESCRIPTORS];

    UBYTE no_of_short_audio_desc;
    UBYTE short_audio_desc[MAX_SHORT_DESCRIPTORS][SHORT_AUDIO_DESC_SIZE];
    
    UBYTE speaker_alloc[SPEAKER_ALLOC_DESC_SIZE];     /* Fixed at 3 bytes */
    
    ULONG ieee_reg_id;                                /* 3 bytes long */
    
    UBYTE no_of_vendor_bytes;
    UBYTE vendor_bytes[MAX_SHORT_DESCRIPTORS];
} CEA_DATA_BLOCK_COLLECTION;


/* Function Prototypes */
BOOLEAN TIEXT_CheckBlock(const TIEXT_BLOCK *block);
UBYTE   TIEXT_GetTimingBlocks(const TIEXT_BLOCK *block, UBYTE const **timing_desc);
void    TIEXT_DecodeNativeByte(const TIEXT_BLOCK *block,
                               TIEXT_NATIVE_SUPPORT *native_support);
void    TIEXT_DecodeCEADataBlock(const TIEXT_BLOCK *block,
                                 CEA_DATA_BLOCK_COLLECTION *data_block_collection);

#endif /* TIEXT_H_INCLUDED */

