/*
	$Header: /home/archive/FontFusion/FontFusion/core/t2kextra.h,v 1.18 2012/01/19 21:11:59 sflynn Exp $

 * t2kextra.h
 * Font Fusion Copyright (c) 1989-2012 all rights reserved by Bitstream Inc.
 * http://www.bitstream.com/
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

/* #define ENABLE_BOLDFILTER */

/* #define ENABLE_FLICKER_FILTER */

/* #define ENABLE_UNDERLINEFILTER */

/* #define ENABLE_MULTIPLE_FILTERS */

/* #define ENABLE_OUTLINEFILTER */

/* #define ENABLE_GLOWFILTER */

/*
 * Enable strong filter for Greyscale
 */
/* #define ENABLE_STRONG_FILTER */

/* #define ENABLE_TRIM_FILTER */

/* #define ENABLE_CJK_TRIM_FILTER */

/* End of list */

#ifdef ENABLE_MULTIPLE_FILTERS 
#define T2K_NUM_MULTIPLE_FILTERS  6
#endif


#ifdef ENABLE_T2K_TV_EFFECTS

typedef struct {
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	uint8 selector;			/* FCC style  : 0 none, 1 raised, 2 depressed, 3 uniform(outline), 4 drop-shadow-left, 5 drop-shadow-right */
	int32 dX, dY;			/* dX,dY is the thickhness of the border. (Should be 1 or 2 ) */
	uint32 Red;				/* Red, Green, Blue is the color of the character. */
	uint32 Green;			/* (All values should be between 0 and 255) */
	uint32 Blue;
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
	uint32 Red;				/* Red, Green, Blue is the color of the character. */
	uint32 Green;			/* (All values should be between 0 and 255) */
	uint32 Blue;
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

#ifdef ENABLE_BOLDFILTER
/*
 * Creates a bold character by overprinting the shapes.
 * It my be more optimal to not use this and instead use a draw_string
 * function that can do the same thing since this would eliminate the need
 * to cache the bold shapes.
 *
 * This function can be invoked right after T2K_RenderGlyph().
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that poins at T2K_BoldFilterParams
 *
 */
void T2K_CreateBoldCharacter( T2K *t, void *params );

typedef struct {
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	int32 dX;				/* dX is the amout of pixels to add to the character shapes, should be 1 or higher */
} T2K_BoldFilterParams;		/* You may want to make dx = 1 at low size, but at larger sizes make it bigger than 1 */

#endif/* ENABLE_BOLDFILTER */

#ifdef ENABLE_STRONG_FILTER
void T2K_CreateStrongCharacter(T2K * t, void * params);

typedef struct {
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	uint8 strongFactor;		/* factor by which greyscale should be enhanced */
}T2K_StrongFilterParams;
#endif /* ENABLE_STRONG_FILTER */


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

#ifdef ENABLE_EXTENDED_LCD_OPTION

void T2K_WriteToExtHorLCDPixels( T2K *t, uint16 cmd );
void T2K_WriteToExtVerLCDPixels( T2K *t, uint16 cmd );

#ifndef ENABLE_LCD_OPTION

#define QUANT_VALUE 4
#define LEVEL_COUNT (QUANT_VALUE*3 +1)

#endif /* ENABLE_LCD_OPTION */
#endif /* ENABLE_EXTENDED_LCD_OPTION */

#ifdef ENABLE_FLICKER_FILTER
void T2K_FlickerFilterExample( T2K *t, void *params );
#endif /* ENABLE_FLICKER_FILTER */


#ifdef ENABLE_UNDERLINEFILTER

/**
 * Creates a character with underline or strike-through. 
 *
 * This function can be invoked right after T2K_RenderGlyph().
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that points at T2K_UnderLineFilterParams
 */
void T2K_CreateUnderlineCharacter( T2K *t, void *params );

typedef struct {
	uint8 greyScaleLevel;    /* greyScaleLevel used */
	uint8 isUnderline;       /* non zero if underline is needed else strike through */
#ifdef ENABLE_EXTENDED_LCD_OPTION
	/* 0 for gray and monochrome else for LCD mode */
	uint16 mode;             /* If ext LCD modes are used then the modes used should be
							  * passed in this member variable */
#endif /* ENABLE_EXTENDED_LCD_OPTION */
} T2K_UnderLineFilterParams;

#endif/* ENABLE_UNDERLINEFILTER */


#ifdef ENABLE_MULTIPLE_FILTERS

typedef struct {
	/* The array of filter method pointers */
	FF_T2K_FilterFuncPtr activeFilters[ T2K_NUM_MULTIPLE_FILTERS ];
	/* The array of filter arguments */
	void *parameters[ T2K_NUM_MULTIPLE_FILTERS ];
	/* Current number of registered filters */
	int16 numOfFilters;
	/* Current filter tag */
	uint32 filterTag;
} T2K_MultipleFilterParams;

/**
 * Makes a character glyph to pass through all the registered filters to the multiple filter. 
 *
 * This function can be invoked right after T2K_RenderGlyph().
 *
 * t:      is a pointer to the T2K scaler object;
 * params: is a void pointer that points at T2K_MultipleFilterParams
 */
void T2K_MultipleFilter ( T2K *t, void *params );

/**
 * Initializes the the multiple filter class.
 *
 * filterParams: is a pointer that points at T2K_MultipleFilterParams.
 */
void T2K_MultipleFilter_Init ( T2K_MultipleFilterParams *filterParams );

/**
 * Adds a new filter to the multiple filter class.
 *
 * filterParams: is a pointer that points at T2K_MultipleFilterParams.
 * filterTag   : the filter that should be ORed with the current filter.
 * index       : the index at which the filter will be set. This value also decides the 
 *               the order at whih the filter will be applied.
 * filterToAdd : pointer to the filter method that has to be added.
 * params      : pointer to the arguments that has to be passed when this particular filter
 *               is applied.
 * errCode     : will be non-zero in case of exceptional conditions.
 *
 * The new filterTag is returned if the addition of the new filter is successful.
 * 
 */
uint32 T2K_MultipleFilter_Add ( T2K_MultipleFilterParams *filterParams, uint32 filterTag, uint8 index, FF_T2K_FilterFuncPtr filterToAdd, void *Params, int *errCode );

/**
 * Deletes the existing filter from the multiple filter class.
 *
 * filterParams: is a pointer that points at T2K_MultipleFilterParams.
 * filterTag   : the filter that should be ORed with the current filter.
 * index       : the index at which the filter will be deleted. 
 * errCode     : will be non-zero in case of exceptional conditions.
 *
 * The new filterTag is returned if the deletion of the filter is successful.
 * 
 */
uint32 T2K_MultipleFilter_Delete ( T2K_MultipleFilterParams *filterParams, uint32 filterTag, uint8 index, int *errCode );

#endif/* ENABLE_MULTIPLE_FILTERS */


#ifdef ENABLE_OUTLINEFILTER

/**
 * Creates a outlined character 
 *
 * This function can be invoked right after T2K_RenderGlyph().
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that points at T2K_OutlineFilterParams
 */
void T2K_CreateOutlineCharacter( T2K *t, void *params );

typedef struct 
{
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	uint8 thickness;		/* tells the thickness of border (Should be 1 or 2 ) */
} T2K_OutlineFilterParams;

#endif /* ENABLE_OUTLINEFILTER */

#ifdef ENABLE_BITMAP_CLIP

/**
 * Creates a clipping in Boldened character 
 *
 * This function can be invoked right after T2K_RenderGlyph().
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that points at T2K_BitmapClipParams
 */
void T2K_BitmapClip( T2K *t, void *params );

typedef struct 
{
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	F16Dot16 fraction;      /* fraction with which to clip: it should be less than 1 */
} T2K_BitmapClipParams;

#endif /* ENABLE_BITMAP_CLIP */

#ifdef ENABLE_GLOWFILTER

typedef struct {
	uint8 greyScaleLevel;	/* greyScaleLevel used */
	int32 spread;			/* spread of glow. (Should be 2 to 10 ) */
	int32 glow;				/* The Glow Power */
	uint32 Red;				/* Red, Green, Blue is the color of the character. */
	uint32 Green;			/* (All values should be between 0 and 255) */
	uint32 Blue;
	uint32 glowR;			/* borderR, borderG, borderB is the color of the border.*/
	uint32 glowG; 			/* (All values should be between 0 and 255) */
	uint32 glowB;
} T2K_GlowFilerParams;

/*
 * Creates a glow effect around antialiased character.
 *
 * This function can be invoked right after T2K_RenderGlyph().
 * You probably should use T2K_RenderGlyph with GrayScale for best results.
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that points at T2K_GlowFilerParams
 *
 */
void T2K_CreateGlowCharacter( T2K *t, void *params );
#endif /* ENABLE_GLOWFILTER */


#ifdef ENABLE_TRIM_FILTER

typedef struct
{
	uint8 numRowsRemFromTop;		/* number of rows removed from the top of the glyph. */
	uint8 numRowsRemFromBottom;		/* number of rows removed from the bottom of the glyph. */
} T2K_TrimFilterParams;

/*
 * Removes the empty rows/lines at the top and bottom of a glyph.
 * The glyph metrics (height and fTop) are updated accordingly.
 *
 * This function can be invoked right after T2K_RenderGlyph().
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that points at T2K_TrimFilterParams
 *
 * Fills the T2K_TrimFilterParams struct with the number of rows removed from the top and bottom of the glyph.
 */
void T2K_RemoveExtraRows(T2K *t, void *params);

#endif /* ENABLE_TRIM_FILTER */

#ifdef ENABLE_CJK_TRIM_FILTER
typedef struct
{
	F16Dot16 originalAdvWidth;	/* Will be filled by Filter */
	int16 originalfLeft;		/* Will be filled by Filter */
	uint8 greyScaleLevel;		/* User has to fill this before calling API */
	uint8 spaceTrimFlag;		/* User has to set this, by default extra spaced will be trimmed and metrics
								 * will be updated. Pass 0x01 if only advance Width needs to be updated
								 */
}T2K_CJKTrimGlyphMetricsParams;

/*
 * Updated Glyph Advance Width and fLeft, this should only be used with CJK Glyphs.
 *
 * This function can be invoked right after T2K_RenderGlyph().
 *
 * t:       is a pointer to the T2K scaler object;
 * params:  is a void pointer that points at T2K_TrimFilterParams
 *
 * Fills the T2K_CJKTrimGlyphMetricsParams struct with the previous values of fTop and Advance Width.
 */
void T2K_CJKTrimGlyphMetrics(T2K * t, void * param);
#endif /* ENABLE_CJK_TRIM_FILTER */

#ifdef __cplusplus
}
#endif  /* __cplusplus */
#endif /* __T2K_EXTRA__ */

/*********************** R E V I S I O N   H I S T O R Y **********************
 *
 *     $Header: /home/archive/FontFusion/FontFusion/core/t2kextra.h,v 1.18 2012/01/19 21:11:59 sflynn Exp $
 *                                                                           *
 *     $Log: t2kextra.h,v $
 *     Revision 1.18  2012/01/19 21:11:59  sflynn
 *     Changed a Header macro in a Log comment
 *
 *     Revision 1.17  2012/01/19 16:44:42  sflynn
 *     Finalized corrections to initial Header and Copyright year and Author
 *
 *     Revision 1.16  2012/01/17 22:27:20  sflynn
 *     Updated files to correct the initial Header, exact filename and/or correct Copyright year.
 *
 *     Revision 1.15  2011/08/16 04:30:25  himanshu
 *     Updating CJK Trim Filter as per OEM requirement.
 *
 *     Revision 1.14  2011/08/09 09:52:01  himanshu
 *     Adding CJK Trim Filter.
 *
 *     Revision 1.13  2011/08/02 06:25:26  manish
 *     Adding Trim Filter.
 *
 *     Revision 1.12  2010/09/12 15:38:47  himanshu
 *     Warning fix due to filter tag updates.
 *
 *     Revision 1.11  2010/09/09 12:44:49  himanshu
 *     Adding support for 32bit filter tag.
 *
 *     Revision 1.10  2009/09/11 05:36:12  himanshu
 *     Adding Strong Filer for Grayscale.
 *
 *     Revision 1.9  2009/08/07 11:21:08  rpasricha
 *     Implementation: Bitmap Clipping Filter
 *
 *     Revision 1.8  2007/12/19 07:20:25  jaydeep
 *     Change the 2 parameters 'dX' & 'dY' (in glow filter) to single parameter 'spread'
 *
 *     Revision 1.7  2007/12/11 15:12:53  jaydeep
 *     Added the glow Filter.
 *
 *     Revision 1.6  2007/06/11 02:24:07  ljoshi
 *     Jaydeep: Adding the ouline filter for mono and gray mode.
 *
 *     Revision 1.5  2006/04/28 17:49:29  sflynn
 *     no message
 *
 *     Revision 1.12  2005/08/22 15:17:47  Shawn_Flynn
 *     Modified to add support for the Multiple  bitmap Filter functionality.
 *     
 *     Revision 1.11  2005/07/18 19:38:52  Shawn_Flynn
 *     Initial version of underline/strike-thru filter function.
 *     
 *     Revision 1.10  2005/04/21 17:35:36  Shawn_Flynn
 *     Modified to support the new ENABLE_EXTENDED_LCD_OPTION mode.
 *
 *     Revision 1.9  2003/04/30 19:30:19  Shawn_Flynn
 *     Changed elements R,G and B to Red, Green and Blue to avoid compiler
 *     warnings.
 *
 *     Revision 1.8  2003/01/14 19:41:13  Shawn_Flynn
 *     Add data structures and prototype statement for a bitmap bold-smear
 *     filter function.
 *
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
