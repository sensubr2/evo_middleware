/*
 * T2kextra.h
 * Font Fusion Copyright (c) 1989-2002 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
 * http://www.typesolutions.com/
 * Author: Sampo Kaasila
 *
 * This software is the property of Bitstream Inc. and it is furnished
 * under a license and may be used and copied only in accordance with the
 * terms of such license and with the inclusion of the above copyright notice.
 * This software or any other copies thereof may not be provided or otherwise
 * made available to any other person or entity except as allowed under license.
 * No title to and no ownership of the software or intellectual property
 * contained herein is hereby transferred. This information in this software
 * is subject to change without notice
 */

 
#ifndef __T2K_EXTRA__
#define __T2K_EXTRA__

#ifdef __cplusplus
extern "C" {            /* Assume C declarations for C++ */
#endif  /* __cplusplus */
/* List of extra FontFusion capabilities that can be enabled or disabled by activating the commented out defines in this list */
/* #define ENABLE_T2K_TV_EFFECTS */

/* #define ENABLE_COLORBORDERS */

/* #define ENABLE_FLICKER_FILTER */

/* End of list */


#ifdef ENABLE_T2K_TV_EFFECTS

typedef struct {
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	uint8 selector;			/* FCC style  : 0 none, 1 raised, 2 depressed, 3 uniform(outline), 4 drop-shadow-left, 5 drop-shadow-right */
	int32 dX, dY;			/* dX,dY is the thickhness of the border. (Should be 1 or 2 ) */
	uint32 R,G,B;			/* R,G,B, is the color of the character. (All values should be between 0 and 255) */
	uint32 borderR, borderG, borderB;	/* borderR, borderG, borderB is the color of the border.  (All values should be between 0 and 255) */
	uint32 sunnyBorderR, sunnyBorderG, sunnyBorderB;	/* This is the sunny side of the border. Only used for raised and depressed styles  (All values should be between 0 and 255) */
} T2K_TVFilterParams;

/*
 * A plug in filter which implements the 6 FCC character edge effects
 *
 * This function can be invoked right after T2K_RenderGlyph().
 * You probably should use T2K_RenderGlyph with GrayScale and in T2K_TV_MODE_2 for best results.
 * (Alternatively you could also try native hints combined with GrayScale)
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that poins at T2K_TVFilterParams
 * myParams->selector : selects the FCC styles : 0 none, 1 raised, 2 depressed, 3 uniform(outline), 4 drop-shadow-left, 5 drop-shadow-right 
 *
 */
void T2K_TV_Effects( T2K *t, void *params );

#endif /* ENABLE_T2K_TV_EFFECTS */


#ifdef ENABLE_COLORBORDERS
typedef struct {
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	int32 dX, dY;			/* dX,dY is the thickhness of the border. (Should be 1 or 2 ) */
	uint32 R,G,B;			/* R,G,B, is the color of the character. (All values should be between 0 and 255) */
	uint32 borderR, borderG, borderB;	/* borderR, borderG, borderB is the color of the border.  (All values should be between 0 and 255) */
} T2K_BorderFilerParams;

/*
 * Creates a bordered colored antialiased character.
 *
 * This function can be invoked right after T2K_RenderGlyph().
 * You probably should use T2K_RenderGlyph with GrayScale and in T2K_TV_MODE for best results.
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that poins at T2K_BorderFilerParams
 *
 */
void T2K_CreateBorderedCharacter( T2K *t, void *params );
#endif /* ENABLE_COLORBORDERS */


#ifdef ENABLE_LCD_OPTION

#define QUANT_VALUE 4
#define LEVEL_COUNT (QUANT_VALUE*3 +1)

/*
 * This trivial routine just drives the implicit gray-pixels
 * on RGB like displays, where the pixels alternate between
 * the different RGB colors. The gray-pixel this routine is
 * driving is 5 pixels wide (shape 1,2,3,2,1) and 1 tall.
 * This implements the Gibson LCD Option for T2K
 */
void T2K_WriteToGrayPixels( T2K *t );
#endif /* ENABLE_LCD_OPTION */

#ifdef ENABLE_FLICKER_FILTER 
void T2K_FlickerFilterExample( T2K *t, void *params );
#endif


#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /* __T2K_EXTRA__ */
/*********************** R E V I S I O N   H I S T O R Y **********************
 *  
 *     $Header:   P:/core_3_0/FontFusn/Code/T2KEXTRA.H_v   1.4   Aug 06 2002 11:56:40   POWERC  $
 *                                                                           *
 *     $Log:   P:/core_3_0/FontFusn/Code/T2KEXTRA.H_v  $
 * 
 *    Rev 1.4   Aug 06 2002 11:56:40   POWERC
 * CQ11100
 * FontFusion version 2.3 update.
 *     Revision 1.7  2002/03/06 21:26:46  Reggers
 *     New filter functions for FCC compliance
 *     Revision 1.6  2000/06/14 21:31:25  reggers
 *     Removed extraneous LCD_OPTION setting.
 *     Revision 1.5  2000/03/27 22:17:15  reggers
 *     Updates for new LCD mode and functionality
 *     Revision 1.4  1999/10/19 16:17:14  shawn
 *     Added a manifest for a Flicker Filter.
 *     
 *     Revision 1.3  1999/09/30 15:12:04  jfatal
 *     Added correct Copyright notice.
 *     Revision 1.2  1999/05/17 15:58:16  reggers
 *     Inital Revision
 *                                                                           *
******************************************************************************/
