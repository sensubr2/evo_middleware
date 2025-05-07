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
*  Project Name        :    Closed Captioning
*  Task/Module Name    :    CC Palette Management
*  File Name           :    ccpalett.h
*  Author              :    Luc Kennedy-Lamb
*  Creation Date       :    Thu 07 April 2005
*
*  Description         :    Closed Captioning Palette Management
*                      :    
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   powerd  $$Date:   Sep 19 2006 17:32:58  $
*
******************************************************************************/

#ifndef CC_PALETTE_H_INCLUDED
#define CC_PALETTE_H_INCLUDED

#ifdef __cplusplus
extern "C" {
#endif

/******************************************
 *
 * Constants
 *
 ******************************************/

/* Defines the total number of OSD palette entries managed by the
 * window manager. */
#define OSD_PALETTE_ENTRIES         256


/******************************************
 *
 * Global Variables
 *
 ******************************************/

/* Table which maps 256 possible colour and opacity values to actual palette
 * indices.  This table is updated by a call to ccRealisePalette().
 * To retrieve an OSD palette index, use the CC_COLOR as the index.
 */
extern UBYTE g_ccPaletteMappingTable[OSD_PALETTE_ENTRIES];
    

/******************************************
 *
 * API
 *
 ******************************************/

/****************************************************************************
 *
 *  Function Name : ccSetAllowablePaletteEntries
 *  Description   : The CC client calls this function to set the range of
 *                  palette entries CC may dedicate for itself.
 *                  CC can operate on 17, 45 or 129 colours and will use one
 *                  of these colour palettes (largest that fits).
 *                  This function will set the palette in the window manager.
 *
 *  Arguments In  : idxFirstEntry   The first palette index for CC.
 *                  nEntries        The number of palette entries for CC.
 *                   
 *  Modifies      : CC internal palette map table.
 *  Returns       : OK      Palette was set.
 *                  ERROR   The number of allowable entries was too low (<17).
 *    
 ******************************************************************************/
extern STATUS ccSetAllowablePaletteEntries(USHORT idxFirstEntry, USHORT nEntries);

#ifdef __cplusplus
};
#endif

#endif /* CC_PALETTE_H_INCLUDED */
