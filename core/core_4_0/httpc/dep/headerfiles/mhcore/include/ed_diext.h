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
*  Task/Module Name    :  Display Information Extension (E-EDID DI-EXT) block handling
*  File Name           :  ed_diext.h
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

#ifndef DIEXT_H_INCLUDED
#define DIEXT_H_INCLUDED

#define EEDID_DIEXT_TAG             0x40

/* Definition of a structure to hold an DIEXT block - 128 bytes buffer with field mapping */
typedef struct diext_block {
	union {
		UBYTE _buffer[EEDID_BLOCK_SIZE];
		
        struct {
			/* Header */
			UBYTE header;   /* 0x40 */
            UBYTE version_no;

            /* Digital Interface Standard/Specification Supported */
            UBYTE di_spec;
            UBYTE di_vers[4];   /* Coded depending on first byte, bits 6 and 7 */
            UBYTE di_format[2];
            UBYTE di_pcf[5];
            
            UBYTE display_device[6];

            UBYTE display_caps[35];

            UBYTE unused[17];

            UBYTE audio_support[9];

            UBYTE gamma[46];

            UBYTE misc;

            UBYTE checksum;

        } fields;
    } block;
} DIEXT_BLOCK;

/* Holds data format information */
typedef struct diext_format {
    BOOLEAN data_enable;
    BOOLEAN data_enable_high;
    BOOLEAN hdcp;
    BOOLEAN double_clocking;
    BOOLEAN packetized_video;
} DIEXT_FORMAT;

/* Function Prototypes */
BOOLEAN DIEXT_CheckBlock(const DIEXT_BLOCK *block);
void DIEXT_DecodeFormat(const DIEXT_BLOCK *block, DIEXT_FORMAT *format);

#endif /* DIEXT_H_INCLUDED */

