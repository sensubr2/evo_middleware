/* ***************************************************************************
*  Copyright (c) 2002  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : DaVinci Graphics Library API Header
*  File Name           : api_dvci.h
*  Author              : Steve Coul
*  Originated          : Steve Coul
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.32  $$Author:   relixj  $$Date:   Jul 11 2007 16:35:24  $
*
******************************************************************************/

#ifndef __API_DVCI_H__
#define __API_DVCI_H__

/* ************************************************************************ */

typedef struct graphicObjectBitmapData
{
	BITMAP       bitmap;            /* For storing the graphic object bitmap */
	USHORT       numColors;         /* Number of colors present in the bitmap palette */
	OSDYUVCOLOUR *bitmapPalette;    /* Palette for the bitmap */
	UBYTE        osdPaletteID;      /* Identifier of the OSD palette used for construction of the image */
}GraphicObjectBitmapData;

typedef struct tagDavinciCanvas
{
	struct tagDavinciCanvas	*previous;	
	struct tagDavinciCanvas	*next;	

	struct tagDavinciDriver				*driver;		
	struct tagDavinciDriverData			*driverData;		

	LONG			originX;		/* origin */
	LONG			originY;
	BOOLEAN			hasClip;
	LONG			clipX;			/* clip area (origin relative) */
	LONG			clipY;
	LONG			clipW;
	LONG			clipH;

	LONG			boundsX, boundsX2;	/* calculated intersect in translated user coords */
	LONG			boundsY, boundsY2;
	LONG			boundsW, boundsH;			

	LONG			lineWidth;
	ULONG			textMode;

	ULONG			xorColor;			
	LONG			xorEnabled;
	ULONG			activeForegroundColor;	/* Color to use as "foreground" when rendering in XOR mode */

	ULONG			graphicColor;
	ULONG			brushColor;
	ULONG			textColor;
	ULONG			textBackColor;
	ULONG			textShadowColor;
	UBYTE			enableTextAliasing;
	UBYTE			colorTestAllowanceRed;
	UBYTE			colorTestAllowanceGreen;
	UBYTE			colorTestAllowanceBlue;
	UBYTE			colorTestAllowanceAlpha;

	struct tagDavinciFont	*currentFont;
	UBYTE           imageType;                      /* Associated Image type with this Canvas used for Animated Image */    
    ULONG           lock_count;

	TAG					             imageTAG;                     /* For animated image/Gif Support */
	struct graphicObjectBitmapData   *goBitmapInfo;                /* Placeholder for graphic object bitmap data */

#ifdef _WIN32
	/* Used in MHDK Simulator for Memory Diagnostics */
	ULONG			canvasMemory;
#endif

} DavinciCanvas;

/* ************************************************************************ */

typedef struct tagDavinciFontMetrics
{
	ULONG		flags;
	ULONG		pointSize;
	ULONG		ascent;
	ULONG		descent;
	ULONG		leading;
} DavinciFontMetrics;

/* ************************************************************************ */
typedef enum
{
	NO_GLYPH			=	0,		/* Glyph has no bitmap generated, just the metrics
									   are valid. */
	GLYPH_MASK_8		=	0x01,	/* Bitmap is encoded as 8 bits per pixel left, to right,
									   where 0 is "background", non-zero is "foreground" */
	GLYPH_WEIGHT_8		=	0x10	/* As GLYPH_MASK_8 except any non-zero value is 
									   a "weighting" value used to antialiase fonts */
} GlyphEncoding;

typedef ULONG FontTag;

typedef struct tagDavinciFont
{
	struct tagDavinciFont	*previous;	
	struct tagDavinciFont	*next;	
	LONG					canvasReferenceCount;			/* How many canvases are using this as their current font */
	LONG					destroyWhenNoLongerReferenced;	/* Set when font destroyed but still referenced. Will kill when ref count hits 0 */
	USHORT					*fontName;
	ULONG					pointSize;
	LONG					fontStyle;
	GlyphEncoding			encoding;
	FontTag					nativeFont;					
	DavinciFontMetrics		metrics;
	FONT_FORMAT				ndsCoreFontFormat;				/* Suitable NDS Font format */
} DavinciFont;

/* ************************************************************************ */

typedef enum tag_Image_type
{   
    IMAGE_TYPE_UNKNOWN,
    IMAGE_TYPE_PNG,
    IMAGE_TYPE_STILL_GIF,
    IMAGE_TYPE_ANIM_GIF,
    IMAGE_TYPE_JPEG

} DAVINCI_IMAGE_TYPE;


/* ************************************************************************ */
/* Note: These codes are reflected within mchai\code\platform.c for the K2
		 Java wrapper, and also exist within mchai\code\com\nds\core\davinci\davinci.c. */

#define		ERR_DAVINCI								(0x01000)
#define		ERR_DAVINCI_NOMEM						(ERR_DAVINCI + 0x0001)
#define		ERR_DAVINCI_BADPARAM					(ERR_DAVINCI + 0x0002)
#define		ERR_DAVINCI_BADDRIVER					(ERR_DAVINCI + 0x0003)
#define		ERR_DAVINCI_SCREENSIZE					(ERR_DAVINCI + 0x0004)
#define		ERR_DAVINCI_NOFONT						(ERR_DAVINCI + 0x0005)
#define		ERR_DAVINCI_IMAGE_DECODE				(ERR_DAVINCI + 0x0006)
#define		ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED	(ERR_DAVINCI + 0x0007)
#define		ERR_DAVINCI_BLIT_SOURCE_SIZE_ERROR		(ERR_DAVINCI + 0x0008)
#define		ERR_DAVINCI_BLIT_SCALING_NOT_SUPPORTED	(ERR_DAVINCI + 0x0009)

/* ************************************************************************ */

#define     CONFIGPARAM_NO_OSD_CONTROL  (1) /* HTMLEngine Dynamic Canvas support */

/* ************************************************************************ */

#define		FONTSTYLE_PLAIN				(0x00000000)
#define		FONTSTYLE_BOLD				(0x00000001)
#define		FONTSTYLE_ITALIC			(0x00000002)
#define		FONTSTYLE_SHADOW1			(0x00000004)
#define		FONTSTYLE_EDGE1				(0x00000008)
#define		FONTSTYLE_EDGE2				(0x00000010)
#define		FONTSTYLE_CORE_RENDERMODE	(0x00000020)

#define		FONTSTYLE_NEEDS_EXTRA_SPACE(fs)	( ( fs & FONTSTYLE_ITALIC ) != 0 )

/* ************************************************************************ */

#define		TEXTMODE_TRANSPARENT	(0)
#define		TEXTMODE_OPAQUE			(1)

/* ************************************************************************ */

#define		BLITMODE_SRC_NO_TRANSLATE	(1)
#define		BLITMODE_HAS_BACKGROUND		(2)
#define		BLITMODE_NO_TRANSPARENT		(4)
#define		BLITMODE_SRC_NO_CLIP		(8)
#define		BLITMODE_MASK				(16)

/* ************************************************************************ */
/* HD Support */
#define MAX_X_COORDINATE                  (APIDavinci_GetCurrentOSDWidth() - 1)
#define MAX_Y_COORDINATE                  (APIDavinci_GetCurrentOSDHeight() - 1)

#define CURRENT_SCREEN_WIDTH              APIDavinci_GetCurrentOSDWidth()
#define CURRENT_SCREEN_HEIGHT             APIDavinci_GetCurrentOSDHeight()
/* ************************************************************************* */

extern STATUS APIGettheError(UBYTE **o_Errorbuf);

extern STATUS APIDavinci_SetConfigParam(ULONG param); /* HTMLEngine Dynamic Canvas support */
extern STATUS APIDavinci_CloseDownEngine( void );
extern STATUS APIDavinci_StartEngine( TAG osd1, TAG osd2 );
extern STATUS APIDavinci_CreateCanvas( UBYTE *driverType, LONG x, LONG y, LONG width, LONG height, DavinciCanvas **returnResult );
extern STATUS APIDavinci_DestroyCanvas( DavinciCanvas **canvas );
extern STATUS APIDavinci_CloneCanvas( DavinciCanvas *source, DavinciCanvas **returnResult );
extern STATUS APIDavinci_CreateCanvasFromImageData( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, DavinciCanvas **returnResult );
extern STATUS APIDavinci_FillCanvasWithBitmapData( DavinciCanvas *canvas, BITMAP *imageData, OSDYUVCOLOUR *palette, UBYTE numColours );
extern STATUS APIDavinci_CreateFont( UBYTE *name, LONG size, DavinciFont **returnResult );
extern STATUS APIDavinci_DestroyFont( DavinciFont **font );
extern STATUS APIDavinci_SetFont( DavinciCanvas *canvas, DavinciFont *font );
extern STATUS APIDavinci_GetFont( DavinciCanvas *canvas, DavinciFont **font );

extern STATUS APIDavinci_GetCurrentFontCharacterEncoding( DavinciCanvas *canvas, UBYTE *result );
extern STATUS APIDavinci_GetFontCharacterEncoding( DavinciFont *font, UBYTE *result );

extern STATUS APIDavinci_GetRealCanvasDimensions( DavinciCanvas *canvas, LONG *width, LONG *height );
extern STATUS APIDavinci_TranslateCanvasOrigin( DavinciCanvas *canvas, LONG dx, LONG dy );
extern STATUS APIDavinci_ResetClipArea( DavinciCanvas *canvas );
extern STATUS APIDavinci_GetClip( DavinciCanvas *canvas, LONG *x, LONG *y, LONG *w, LONG *h, BOOLEAN *present );
extern STATUS APIDavinci_SetClip( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h );
extern STATUS APIDavinci_IntersectClipArea( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h );
extern STATUS APIDavinci_SetLineWidth( DavinciCanvas *canvas, LONG width );
extern STATUS APIDavinci_GetLineWidth( DavinciCanvas *canvas, LONG *returnResult );
extern STATUS APIDavinci_SetGraphicColorRGBA( DavinciCanvas *canvas, ULONG rgba );
extern STATUS APIDavinci_GetGraphicColorRGBA( DavinciCanvas *canvas, ULONG *returnResult );
extern STATUS APIDavinci_SetBrushColorRGBA( DavinciCanvas *canvas, ULONG rgba );
extern STATUS APIDavinci_GetBrushColorRGBA( DavinciCanvas *canvas, ULONG *returnResult );
extern STATUS APIDavinci_SetTextColorRGBA( DavinciCanvas *canvas, ULONG rgba );
extern STATUS APIDavinci_GetTextColorRGBA( DavinciCanvas *canvas, ULONG *returnResult );
extern STATUS APIDavinci_SetTextBackColorRGBA( DavinciCanvas *canvas, ULONG rgba );
extern STATUS APIDavinci_GetTextBackColorRGBA( DavinciCanvas *canvas, ULONG *returnResult );
extern STATUS APIDavinci_SetTextShadowColorRGBA( DavinciCanvas *canvas, ULONG rgba );
extern STATUS APIDavinci_GetTextShadowColorRGBA( DavinciCanvas *canvas, ULONG *returnResult );
extern STATUS APIDavinci_SetTextMode( DavinciCanvas *canvas, ULONG mode );
extern STATUS APIDavinci_GetTextMode( DavinciCanvas *canvas, ULONG *returnResult );
extern STATUS APIDavinci_SetXORMode( DavinciCanvas *canvas, ULONG rgba );
extern STATUS APIDavinci_UnsetXORMode( DavinciCanvas *canvas );
extern STATUS APIDavinci_DrawRect( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height );
extern STATUS APIDavinci_FillRect( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height );
extern STATUS APIDavinci_ClearRect( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height );
extern STATUS APIDavinci_DrawLine( DavinciCanvas *canvas, LONG x1, LONG y1, LONG x2, LONG y2 );
extern STATUS APIDavinci_DrawPolyLine( DavinciCanvas *canvas, LONG nPoints, LONG *xData, LONG *yData, BOOLEAN bClose );
extern STATUS APIDavinci_DrawArc( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG startAngle, LONG arcAngle );
extern STATUS APIDavinci_FillArc( DavinciCanvas *canvas, LONG x, LONG y, LONG width, LONG height, LONG startAngle, LONG arcAngle );
extern STATUS APIDavinci_DrawPolygon( DavinciCanvas *canvas, LONG nPoints, LONG *xData, LONG *yData );
extern STATUS APIDavinci_DrawText( DavinciCanvas *canvas, UBYTE *string, LONG x, LONG y );
extern STATUS APIDavinci_FontStringWidth( DavinciFont *font, UBYTE *string, LONG *result );
extern STATUS APIDavinci_ModifyFontStyle( DavinciFont *font, LONG stylesToAdd, LONG stylesToRemove, LONG newSize );
extern STATUS APIDavinci_CopyArea( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h, LONG offsetX, LONG offsetY );

extern STATUS APIDavinci_Blit(	DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
								DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
								ULONG blitParam, ULONG blitMode );
extern STATUS APIDavinci_Blit_Ext(	DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
										DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
										ULONG blitParam, ULONG blitMode, TAG *imageTAG );
extern STATUS APIDavinci_GifShow( TAG imageTAG );
extern STATUS APIDavinci_GifHide( TAG imageTAG );
extern STATUS APIDavinci_GifStart( TAG imageTAG, BOOLEAN isAnimated_once );
extern STATUS APIDavinci_GifStop( TAG imageTAG );
extern STATUS APIDavinci_GifDestroy( TAG imageTAG );
extern STATUS APIDavinci_GetAnimationStatus( TAG imageTAG,USHORT *imageOperationStatus,USHORT *imageFrameNo );
extern void   APIDavinci_RemoveAllAnimImage();

extern STATUS APIDavinci_ScreenFlip( void );

extern STATUS APIDavinci_GetSine( LONG angle, LONG *returnResult );
extern STATUS APIDavinci_GetCoSine( LONG angle, LONG *returnResult );
extern STATUS APIDavinci_GetTrigMathScale( LONG *returnResult );
extern STATUS APIDavinci_GetApproxSQRT( LONG number, LONG *returnResult );

extern STATUS APIDavinci_PixelVisible( DavinciCanvas *canvas, LONG x, LONG y, BOOLEAN *result );
extern STATUS APIDavinci_SetColorTestAllowance( DavinciCanvas *canvas, UBYTE red, UBYTE green, UBYTE blue, UBYTE alpha );
extern STATUS APIDavinci_GetColorTestAllowance( DavinciCanvas *canvas, UBYTE *red, UBYTE *green, UBYTE *blue, UBYTE *alpha );
extern STATUS APIDavinci_GetPixel( DavinciCanvas *canvas, LONG x, LONG y, ULONG *result );
extern STATUS APIDavinci_TestPixel( DavinciCanvas *canvas, LONG x, LONG y, ULONG rgba, BOOLEAN *result );

extern STATUS APIDavinci_RemapCanvas( DavinciCanvas *canvas, ULONG numEntries, ULONG *table );
extern STATUS APIDavinci_SetPalette( ULONG *palette );
extern STATUS APIDavinci_GetPaletteID( UBYTE *paletteID);
extern STATUS APIDavinci_FillFontMetrics( DavinciFont *font, DavinciFontMetrics *metrics );
extern STATUS APIDavinci_IsScalableFont(UBYTE fontType, BOOLEAN *isScalable);

/* Added for use by HTMLEngine */
extern STATUS APIDavinci_GetJPEGImageSize(const UBYTE *imageData, ULONG imageDataLen, 
                                  USHORT *width, USHORT *height);
extern STATUS APIDavinci_DecodeAndBlitJPEG(TAG area_tag, USHORT x, USHORT y, 
                                   const UBYTE *imageData, ULONG imageDataLen,
                                   COLOUR_DEPTH color_depth, 
                                   OSDYUVCOLOUR *palette, 
                                   USHORT width, USHORT height);




/* API added for removing external dependency on canvas structure */
STATUS APIDavinci_SetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData *goBitmapInfo);
STATUS APIDavinci_GetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData **goBitmapInfo);

STATUS APIDavinci_SetOutputResolution(ULONG resolution);
STATUS APIDavinci_SetInputResolution(ULONG resolution);
STATUS APIDavinci_GetInputResolution(USHORT* resolution);

USHORT APIDavinci_GetCurrentOSDHeight(void);
USHORT APIDavinci_GetCurrentOSDWidth(void);

STATUS APIDavinci_GetStillPlaneStatus(BOOLEAN *still_plane_status);
STATUS APIDavinci_ShadeRect(DavinciCanvas *canvas, LONG x, LONG y,LONG width, LONG height);

/* ************************************************************************ */

#endif /* __API_DVCI_H__ */
