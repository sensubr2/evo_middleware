/*****************************************************************************
*  Copyright (c) 1997-2000  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  NDS Browser
*  Task/Module Name    :  Browser palette header file
*  File Name           :  bpalette.h
*  Author              :  Steve Taylor
*
*  Description         :
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.29.2.1  $$Author:   nishanthcv  $$Date:   Apr 20 2007 20:57:32  $
*
******************************************************************************/

#ifndef _BPALETTE_H
#define _BPALETTE_H

#ifdef USE_16_COLOURS
#define BROWSER_BPP             (4)
#else
#define BROWSER_BPP             (8)
#endif

#define TRANSP_COLOUR_INDEX (0)
extern ULONG g_WhiteColourIndex;
extern ULONG  g_BlackColourIndex;
extern ULONG  g_BlueColourIndex;
extern ULONG  g_GreyColourIndex;

#define NUM_TRANSLUCENT_COLOURS (5)
#define NUM_IPG_PALETTE_ENTRIES	(16)
#define NUM_WEBSAFE_PALETTE_ENTRIES (216)

#define DEFAULT_TEXT_COLOUR     (g_BlackColourIndex)
#define DEFAULT_BG_COLOUR       (g_WhiteColourIndex)
#define DEFAULT_LINK_COLOUR     (g_BlueColourIndex)
#define DEFAULT_ALINK_COLOUR    (g_BlueColourIndex)

/* functions in BPALETTE.C */
extern STATUS SetupPalette(void);
extern STATUS Browser_SetupDavinciPalette(void);
extern void SetDefaultTruecolours(void);
extern void PaletteIndexToRGB( UBYTE palette_index, UBYTE *red, UBYTE *green, UBYTE *blue );
extern UBYTE ColourStringToPaletteIndex( UBYTE *colourStr );

/* Sujay - TC */
extern ULONG ColourStringToTrueColour( UBYTE *colourStr );

extern void ColourStringToPaletteYUVEntry(UBYTE *szColour, OSDYUVCOLOUR *yuv);
extern UBYTE CreateTranslucentEntry(UBYTE Translucency, UBYTE OpaqueIndex);
extern void ResetTranslucentColours(void);
extern STATUS LoadPalette(FRAME *frame, UBYTE *src, BOOLEAN useAllColors);
extern STATUS SetDownloadedPalette(FRAME *frame, CONTENT_OBJ *palette_obj);
extern UBYTE NearestColourRGBA(UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha);
#endif /* _BPALETTE_H */


