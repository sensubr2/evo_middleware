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
*  Task/Module Name    :  Display Information Extension (E-EDID DI-EXT) block handling
*  File Name           :  ed_diext.c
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
#include "ed_diext.h"

#ifdef HDTV
/*=============================================================================*/
/*                                                                             */
/* LOCAL CONSTANTS                                                             */
/*                                                                             */
/*=============================================================================*/

#define DIEXT_FORMAT_BYTE           0
#define DIEXT_DATA_ENABLE_MASK      0x80
#define DIEXT_DATA_ENABLE_HI_MASK   0x40
#define DIEXT_HDCP_MASK             0x08
#define DIEXT_DOUBLE_CLOCKING_MASK  0x04
#define DIEXT_PACKETIZED_VIDEO_MASK 0x02 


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
 *  Function Name : DIEXT_CheckBlock
 *  Description   : Verifies checksum and tag of DIEXT block
 *
 *  Parameters    : block - pointer to DIEXT_BLOCK
 *  Changes       : nothing
 *  Returns       : TRUE if block checksum and tag OK, FALSE otherwise
 *    
 ******************************************************************************/
BOOLEAN DIEXT_CheckBlock(const DIEXT_BLOCK *block)
{
    BOOLEAN checksum_ok;
    BOOLEAN header_ok;

    /* Checksum is OK if the total of all the bytes in the block is 0 */
    checksum_ok = EDID_CheckBlockChecksum((const UBYTE *)block);
    
    /* Check that the header tag is correct */
    header_ok = (BOOLEAN)(block->block.fields.header == EEDID_DIEXT_TAG);

    return (BOOLEAN)(checksum_ok && header_ok);
}

/*******************************************************************************
 *
 *  Function Name : DIEXT_DecodeFormat
 *  Description   : Decodes the format byte from the DIEXT block
 *
 *  Parameters    : di_format
 *  Changes       : nothing
 *  Returns       : nothing
 *    
 ******************************************************************************/
void DIEXT_DecodeFormat(const DIEXT_BLOCK *block, DIEXT_FORMAT *format)
{
    format->data_enable = (block->block.fields.di_format[DIEXT_FORMAT_BYTE] & DIEXT_DATA_ENABLE_MASK) ? TRUE : FALSE;
    format->data_enable_high = (block->block.fields.di_format[DIEXT_FORMAT_BYTE] * DIEXT_DATA_ENABLE_HI_MASK) ? TRUE : FALSE;
    format->hdcp = (block->block.fields.di_format[DIEXT_FORMAT_BYTE] & DIEXT_HDCP_MASK) ? TRUE : FALSE;
    format->double_clocking= (block->block.fields.di_format[DIEXT_FORMAT_BYTE] & DIEXT_DOUBLE_CLOCKING_MASK) ? TRUE : FALSE;
    format->packetized_video = (block->block.fields.di_format[DIEXT_FORMAT_BYTE] & DIEXT_PACKETIZED_VIDEO_MASK) ? TRUE : FALSE;
}
#endif /* HDTV */

