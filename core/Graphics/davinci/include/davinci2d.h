/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinci2D.h,v 1.9 2005/05/05 16:54:41 steve Exp $

*************************************************************************** */

#ifndef DAVINCI2D_H
#define DAVINCI2D_H

/* ************************************************************************ */
#include <ucos.h>

#include "davinciapi.h"

#include "davinciheap.h"

extern DaVinciPersonality davinci_personality;

/* ************************************************************************ */

#define UNDERLINE_ON 1
#define STRIKETHROUGH_ON 1

#define UNDERLINE_OFF 0
#define STRIKETHROUGH_OFF 0
#define TEXT_STYLE_ALIGN_LEFT (1)
#define TEXT_STYLE_ALIGN_RIGHT (2)
#define TEXT_STYLE_ALIGN_CENTER (3)
#define TEXT_STYLE_ALIGN_TOP (1)
#define TEXT_STYLE_ALIGN_BOTTOM (2)

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
#define IS_COMPLEX_SCRIPT_FONT_TYPE(fontType) ((TYPE_PANORAMA_FONT == fontType) || (TYPE_SCHIMA_COMPLEX_FONT == fontType)|| (TYPE_MONOTYPE_FONT == fontType) )

typedef struct tagDavinciFontScript
{
    int32_t listSize;
    int32_t *scriptIDList;
}DavinciFontScript;

/**
 * A combination of FONT_STYLE_xxx flags.
 */
typedef LONG FontStyleFlags;

/**
 * An opaque reference to a particular font.
 */
#ifdef ENABLE_LP64_SUPPORT
typedef uintptr_t FontTag;
#else
typedef uint32_t    FontTag;
#endif /* ENABLE_LP64_SUPPORT */

#define INVALID_FONT_TAG    ((FontTag)0)

typedef struct tagFontMetrics
{
    uint32_t pointSize;
    int32_t maxAscent;
    int32_t maxDescent;
} FontMetrics;

/**
 * Describes the encoding of the bitmap associated with a font glyph.
 */
typedef enum
{
    NO_GLYPH            =   0,      /* Glyph has no bitmap generated, just the metrics
                                       are valid. */
    GLYPH_MASK_8        =   0x01,   /* Bitmap is encoded as 8 bits per pixel left, to right,
                                       where 0 is "background", non-zero is "foreground" */
    GLYPH_WEIGHT_8      =   0x10,    /* As GLYPH_MASK_8 except any non-zero value is
                                       a "weighting" value used to antialiase fonts */
    GLYPH_WEIGHT_32     =   0x04

} GlyphEncoding;

typedef struct tagDavinciFont
{
    struct tagDavinciFont        *previous;
    struct tagDavinciFont        *next;
    uint16_t                     *fontName;
	FontFormatProperties fontFormatProperties;
    GlyphEncoding                encoding;
    FontTag                      nativeFont;                 /* Suitable NDS Font format */
    DaVinciFontMetrics           metrics;
    uint8_t                      charSet;
    uint16_t                     *fontFamily;
    DavinciFontScript      scriptList;
} DavinciFont;

typedef struct tagDavinciFontList
{
    DavinciFont **fonts;
    uint32_t  listSize;
} DavinciFontList;

typedef struct tagDavinciMultifontInfo
{
    DavinciFont** fontArray;
    DavinciFontUnicodeRangeInfo unicodeRangeInfo;
    uint16_t fontArraySize;
}DavinciMultifontInfo;


typedef struct tagDavinciCanvas
{
    struct tagDavinciCanvas *previous;
    struct tagDavinciCanvas *next;

    struct tagDavinciDriver             *driver;
    struct tagDavinciDriverData         *driverData;

    int32_t             originX;        /* origin */
    int32_t             originY;
    BOOLEAN             hasClip;
    int32_t             clipX;          /* clip area (origin relative) */
    int32_t             clipY;
    int32_t             clipW;
    int32_t             clipH;

    int32_t             boundsX, boundsX2;  /* calculated intersect in translated user coords */
    int32_t             boundsY, boundsY2;
    int32_t             boundsW, boundsH;

    int32_t             lineWidth;
    uint32_t            textMode;

    uint32_t            xorColor;
    int32_t             xorEnabled;
    uint32_t            activeForegroundColor;  /* Color to use as "foreground" when rendering in XOR mode */

    uint32_t            graphicColor;
    uint32_t            brushColor;
    uint32_t            textColor;
    uint32_t            textBackColor;
    uint32_t            textShadowColor;
    uint8_t             enableTextAliasing;
    uint8_t             colorTestAllowanceRed;
    uint8_t             colorTestAllowanceGreen;
    uint8_t             colorTestAllowanceBlue;
    uint8_t             colorTestAllowanceAlpha;
    struct tagDavinciFont   *currentFont;
    DavinciFontList  fontList;
    uint8_t             imageType;                      /* Associated Image type with this Canvas used for Animated Image */
    uint32_t            lock_count;
    TAG                              imageTAG;                     /* For animated image/Gif Support */
    struct graphicObjectBitmapData   *goBitmapInfo;                /* Placeholder for graphic object bitmap data */

#ifdef ENABLE_GRAPHICS_PROFILING
    void *canvasProfilingPlaceHolder;
    int time;
#endif

#if defined(WIN32) || defined(MHDK_STBS)
    /* Used in MHDK Simulator for Memory Diagnostics */
    uint32_t            canvasMemory;
#endif
    Underline underline;
    Strikethrough strikethrough;
    BOOLEAN             cachedCanvas;
    void *planeID;
    BOOLEAN isDisposed;  /*A Canvas on plane will be marked disposed if the asscociated plane is destroyed */    uint32_t hAlign;
    uint32_t vAlign;
    DavinciFontUnicodeRangeInfo unicodeRangeInfo;
} DavinciCanvas;

/* ************************************************************************ */

typedef struct tagDavinciLayer
{
    struct tagDavinciLayer  *previous;
    struct tagDavinciLayer  *next;

    DavinciCanvas           *originalCanvas;

    int32_t                 cellWidth, cellHeight;          /* Animation cell size */
    int32_t                 cellsAcross, cellsDown;
    int32_t                 totalCells;

    int32_t                 sequenceLength;
    int32_t                 sequenceIndex;
    int32_t                 *sequence;

    int32_t                 posx, posy;
    int32_t                 refx, refy;

    int32_t                 activeOffsetX;                  /* Based on sequence, the X,Y into */
    int32_t                 activeOffsetY;                  /* the original Canvas for the current frame */

    int32_t                 transform;

    int32_t                 lastRenderX;
    int32_t                 lastRenderY;
    int32_t                 lastRenderW;
    int32_t                 lastRenderH;

    BOOLEAN                 isVisible;
} DavinciLayer;

/* ************************************************************************ */

typedef struct tagDavinciTiledLayer
{
    struct tagDavinciTiledLayer *previous;
    struct tagDavinciTiledLayer *next;

    DavinciCanvas               *originalCanvas;

    int32_t                     tileWidth,tileHeight;
    int32_t                     tilesAcross, tilesDown, totalTiles;

    int32_t                     posx, posy;

    int32_t                     mapWidth, mapHeight;
    int32_t                     *mapData;
} DavinciTiledLayer;

/* ************************************************************************* */


/*This structure is added so that APIDavinci_CreateFontEx can support
  multiple fontNames as input , thereby returns the system font that
  matches the best from the input font list*/
typedef struct _fontName
{
    UBYTE * name;
    struct _fontName  *next;

}FONT_NAME_LIST;


typedef enum tag_FontMatchCriteria
{
   FONT_MATCH_EXACT,
   FONT_MATCH_BEST
}FontMatchCriteria;

typedef struct tag_FontData
{
   FONT_NAME_LIST *fontNames;
   uint16_t fontStyle;
   uint16_t pointSize;
   uint8_t  charSet;
   FontMatchCriteria  matchCriteria;
   DavinciFont **returnResult;
}FontData;


typedef struct tagDavinciBitmap
{
    USHORT width; /*width of the input bitmap*/
    USHORT height; /*height of the input bitmap*/
    USHORT bytes_per_scanline;
    UBYTE  *buffer;
    USHORT bytes_per_pixel;
    USHORT pixelFormat;
    ULONG *palette;
}DavinciBitmap;

typedef enum davinci_buffer_type
{
    DAVINCI_BUFFER_TYPE_CANVAS = 1,
    DAVINCI_BUFFER_TYPE_BITMAP  = 2,
    DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM = 3
}DavinciBufferType;

typedef union davinci_memory_buffer
{
    DavinciCanvas   *canvas;
    DavinciBitmap    *bitmap;
}DavinciMemoryBuffer;
#ifdef ENABLE_LP64_SUPPORT
typedef struct davinci_blit_param
{
    SHORT                       x;      /*x,y,width,height represents the area to be used for update*/
    SHORT                       y;
    USHORT                      width;
    USHORT                      height;
    DavinciBufferType           buffer_type;
    DavinciMemoryBuffer         memory_buffer;
    uint32_t                       blitMode;
    uint32_t                       blitParam;
}DavinciBlitParam;
#else
typedef struct davinci_blit_param
{
    SHORT                       x;      /*x,y,width,height represents the area to be used for update*/
    SHORT                       y;
    USHORT                      width;
    USHORT                      height;
    DavinciBufferType           buffer_type;
    DavinciMemoryBuffer         memory_buffer;
    ULONG                       blitMode;
    ULONG                       blitParam;
}DavinciBlitParam;
#endif

#ifdef ENABLE_LP64_SUPPORT
typedef struct davinci_image_data
{
    DavinciBufferType bufftype;
    DavinciMemoryBuffer buff;
    DavinciRect destRect;
    UBYTE *imageData;
    int32_t imageDataLen;
}DavinciImageData;

#else
typedef struct davinci_image_data
{
    DavinciBufferType bufftype;
    DavinciMemoryBuffer buff;
    DavinciRect destRect;
    UBYTE *imageData;
    LONG imageDataLen;
}DavinciImageData;
#endif

typedef enum tagDavincicacheImageType
{
    DAVINCI_CACHE_IMAGE_TYPE_STRING = 0,
	DAVINCI_CACHE_IMAGE_TYPE_ID = 1,
	DAVINCI_CACHE_IMAGE_TYPE_MAX
}DavincicacheImageType;

#ifdef ENABLE_LP64_SUPPORT
typedef struct tagDavinciCacheImageData
{
        UBYTE *driverName;
        UBYTE *imageData;
        int32_t imageDataLen;
        uint32_t cachePartitionID;
        UBYTE *imageName;
        uint32_t cachePriority;
        DavincicacheImageType imageType;
        uint32_t  cacheID;               /* Unique ID representing an entry in the cache
                                                                table corresponding to  the resource */
        DavinciCanvas **returnResult;
}DavinciCacheImageData;

typedef struct tcachedCanvasIdentifier
{
        DavincicacheImageType type;
        union{
                int32_t ID;
                uint8_t *URL;
        }cachedCanvasName;
        uint32_t cachePartitionID;
}CachedCanvasIdentifier;

#else

typedef struct tagDavinciCacheImageData
{
	UBYTE *driverName;
	UBYTE *imageData;
	LONG imageDataLen;
	ULONG cachePartitionID;
	UBYTE *imageName;
	ULONG cachePriority;
	DavincicacheImageType imageType;
	ULONG  cacheID; 		 /* Unique ID representing an entry in the cache
								table corresponding to	the resource */
	DavinciCanvas **returnResult;
}DavinciCacheImageData;

typedef struct tcachedCanvasIdentifier
{
	DavincicacheImageType type;
	union{
		int32_t ID;
		uint8_t *URL;
	}cachedCanvasName;
	ULONG cachePartitionID;
}CachedCanvasIdentifier;
#endif

typedef enum tagDavinciCacheImageListType
{
    DAVINCI_CACHE_IMAGE_LIST_ID = 0 ,
	DAVINCI_CACHE_IMAGE_LIST_STRING = 1,
	DAVINCI_CACHE_IMAGE_LIST_PARTITION_ID=2,
	DAVINCI_CACHE_IMAGE_LIST_MAX
}DavinciCacheImageListType;

#ifdef ENABLE_LP64_SUPPORT
typedef struct tagDavinciCacheImageList
{
        DavinciCacheImageListType listType;
        uint32_t imageListSize;
        uint32_t partitionId;
    uint32_t *imageList;
}DavinciCacheImageList;
#else
typedef struct tagDavinciCacheImageList
{
	DavinciCacheImageListType listType;
	ULONG imageListSize;
	ULONG partitionId;
    ULONG *imageList;
}DavinciCacheImageList;
#endif

typedef enum blitdatatype{
     BLIT_DATA_TYPE_CANVAS = 0,
     BLIT_DATA_TYPE_IMAGE_BYTE_ARRAY = 1,
     BLIT_DATA_TYPE_SURFACE_VIDEO = 2,
}BlitDataType;

typedef struct imagedata{
     uint8_t *byteArray;
     uint32_t dataLength;
}ImageData;

typedef  int8_t SurfaceID;

typedef struct davinciblitdataparams{
     BlitDataType type;
     union{
           DavinciCanvas *canvas;
           ImageData image;// PNG/JPG/MPEG-IFRAME image
           SurfaceID id; //CDI Surface ID
     }data;
     DavinciRect opArea;
}DavinciBlitDataParams;

/* ************************************************************************ */

extern int32_t daVinci2D_ConnectAdapter( void );
extern int32_t daVinci2D_DisconnectAdapter( void );
extern int32_t daVinci2D_DisconnectClient( void );

/* ************************************************************************ */

extern int32_t daVinci2D_GetAbsoluteScreenSize( int32_t *pw, int32_t *ph );
extern int32_t daVinci2D_CreateCanvas( uint8_t *driverType, int32_t x, int32_t y, int32_t width, int32_t height, DavinciCanvas **returnResult );
extern int32_t daVinci2D_DestroyCanvas( DavinciCanvas **canvas );
extern int32_t daVinci2D_CloneCanvas( DavinciCanvas *source, DavinciCanvas **returnResult );

extern int32_t daVinci2D_CreateCanvasFromImageData( uint8_t *driverName, uint8_t *imageData, int32_t imageDataLen, DavinciCanvas **returnResult );

extern int32_t daVinci2D_CreateCanvasFromImageDataWithPaletteInfo(uint8_t *driverName, uint8_t *imageData, int32_t imageDataLen, uint8_t palleteSource, DavinciCanvas **returnResult);

extern int32_t daVinci2D_CreateCanvasFromImageDataEx( uint8_t *driverName, uint8_t *imageData, int32_t imageDataLen, int32_t icanvasWidth,
                                                                                                            int32_t icanvasHeight, DavinciCanvas **returnResult );

extern int32_t daVinci2D_CreateCachedCanvasFromImageData(DavinciCacheImageData *cacheImageData);
extern int32_t daVinci2D_CreateCachedCanvasFromImageDataWithPaletteInfo(uint8_t *driverName, uint8_t *imageData, int32_t imageDataLen, uint32_t cachePartitionID, uint32_t cacheID, uint32_t cachePriority, uint8_t palleteSource, DavinciCanvas **returnResult);
extern int32_t daVinci2D_GetCachedCanvas(CachedCanvasIdentifier *attributes, DavinciCanvas **returnResult);


extern int32_t daVinci2D_DrawImage(DavinciCanvas *canvas, uint8_t *data,
                                   int32_t len, int32_t x, int32_t y,
                                   int32_t w, int32_t h, uint32_t mode);
extern int32_t daVinci2D_GetImageSize(uint8_t *data, int32_t len,
                                      int32_t *w, int32_t *h);

extern int32_t daVinci2D_Sync( DavinciCanvas *canvas );

extern int32_t daVinci2D_ResetWindowRegionList( DavinciCanvas *canvas );
extern int32_t daVinci2D_AddIncludeRegion( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h );
extern int32_t daVinci2D_AddExcludeRegion( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h );

extern int32_t daVinci2D_CreateFont( uint16_t *name, uint32_t pointSize, DavinciFont **returnResult );
extern int32_t daVinci2D_CreateFontEx( FONT_NAME_LIST *fontNames, uint32_t fontStyle,
                                             uint32_t pointSize, uint8_t charSet, DavinciFont **returnResult );
extern int32_t daVinci2D_CreateFontV1(FontData * fontData);
extern int32_t daVinci2D_DestroyFont( DavinciFont **font );
extern int32_t daVinci2D_SetFont( DavinciCanvas *canvas, DavinciFont *font );
extern int32_t daVinci2D_SetFontEx(DavinciCanvas *canvas, DavinciFont **fontList, int32_t listSize);
extern int32_t daVinci2D_GetFont( DavinciCanvas *canvas, DavinciFont **pfont );
extern int32_t daVinci2D_FillFontMetrics( DavinciFont *font, DaVinciFontMetrics *metrics );

extern int32_t daVinci2D_GetRealCanvasDimensions( DavinciCanvas *canvas, int32_t *width, int32_t *height );
extern int32_t daVinci2D_GetCanvasSizeInBytes(DavinciCanvas *canvas);
extern int32_t daVinci2D_TranslateCanvasOrigin( DavinciCanvas *canvas, int32_t dx, int32_t dy );
extern int32_t daVinci2D_ResetClipArea( DavinciCanvas *canvas );
extern int32_t daVinci2D_GetClip( DavinciCanvas *canvas, int32_t *x, int32_t *y, int32_t *w, int32_t *h, int32_t *present );
extern int32_t daVinci2D_SetClip( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h );
extern int32_t daVinci2D_IntersectClipArea( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h );
extern int32_t daVinci2D_SetLineWidth( DavinciCanvas *canvas, int32_t width );
extern int32_t daVinci2D_GetLineWidth( DavinciCanvas *canvas, int32_t *returnResult );
extern int32_t daVinci2D_SetGraphicColorARGB( DavinciCanvas *canvas, uint32_t rgba );
extern int32_t daVinci2D_GetGraphicColorARGB( DavinciCanvas *canvas, uint32_t *returnResult );
extern int32_t daVinci2D_SetBrushColorARGB( DavinciCanvas *canvas, uint32_t rgba );
extern int32_t daVinci2D_GetBrushColorARGB( DavinciCanvas *canvas, uint32_t *returnResult );
extern int32_t daVinci2D_SetTextColorARGB( DavinciCanvas *canvas, uint32_t rgba );
extern int32_t daVinci2D_GetTextColorARGB( DavinciCanvas *canvas, uint32_t *returnResult );
extern int32_t daVinci2D_SetTextBackColorARGB( DavinciCanvas *canvas, uint32_t rgba );
extern int32_t daVinci2D_GetTextBackColorARGB( DavinciCanvas *canvas, uint32_t *returnResult );
extern int32_t daVinci2D_SetTextShadowColorARGB( DavinciCanvas *canvas, uint32_t rgba );
extern int32_t daVinci2D_GetTextShadowColorARGB( DavinciCanvas *canvas, uint32_t *returnResult );
extern int32_t daVinci2D_SetTextAliasingMode( DavinciCanvas *canvas, uint32_t enable );

extern int32_t daVinci2D_SetTextMode( DavinciCanvas *canvas, uint32_t mode );
extern int32_t daVinci2D_GetTextMode( DavinciCanvas *canvas, uint32_t *returnResult );
extern int32_t daVinci2D_SetXORMode( DavinciCanvas *canvas, uint32_t rgba );
extern int32_t daVinci2D_UnsetXORMode( DavinciCanvas *canvas );
extern int32_t daVinci2D_DrawRect( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height );
extern int32_t daVinci2D_FillRect( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height );
extern int32_t daVinci2D_ClearRect( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height );
extern int32_t daVinci2D_DrawLine( DavinciCanvas *canvas, int32_t startX, int32_t startY, int32_t endX, int32_t endY );
extern int32_t daVinci2D_DrawPolyLine( DavinciCanvas *canvas, int32_t nPoints, int32_t *xData, int32_t *yData, int32_t bClose );
extern int32_t daVinci2D_DrawArc( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle );
extern int32_t daVinci2D_FillArc( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle );
extern int32_t daVinci2D_DrawPolygon( DavinciCanvas *canvas, int32_t nPoints, int32_t *xData, int32_t *yData );
extern int32_t daVinci2D_AdjustBrightness( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t amount );
extern int32_t daVinci2D_ShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height);
extern int32_t daVinci2D_DrawText( DavinciCanvas *canvas, uint16_t *string, int32_t x, int32_t y );
extern int32_t daVinci2D_DrawTextFitWidth(DavinciCanvas *canvas, uint16_t *string, int32_t x, int32_t y, int32_t fit_width, uint16_t *suffix);
extern int32_t daVinci2D_FontStringDimension(DavinciCanvas *canvas, uint16_t  *string, int32_t *resultWidth, int32_t *resultHeight);
extern int32_t daVinci2D_FontStringWidth( DavinciFont *font, uint16_t  *string, int32_t *result );
extern int32_t daVinci2D_FontCharWidth(DavinciFont *font, uint16_t  char16, int32_t *result);
extern int32_t daVinci2D_ModifyFontStyle( DavinciFont *font, int32_t stylesToAdd, int32_t stylesToRemove, uint32_t newPointSize );

extern int32_t daVinci2D_Blit(  DavinciCanvas *canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
                                DavinciCanvas *source, int32_t sx1, int32_t sy1, int32_t sx2, int32_t sy2,
                                uint32_t blitParam, uint32_t blitMode );

extern int32_t daVinci2D_BlitFromSurfaceToCanvas(DavinciBlitDataParams *src, DavinciCanvas *dst,
                                        DavinciRect *dstOpArea,
                                        ULONG blitParam, ULONG blitMode);

extern int32_t daVinci2D_ReadRow(DavinciCanvas *canvas, int32_t x, int32_t y, void *buffer, int32_t num_pixels);
extern int32_t daVinci2D_DrawRow(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, uint8_t *buffer, int32_t mode );

extern int32_t daVinci2D_ReadBlock(DavinciCanvas *canvas, int32_t x, int32_t y,int32_t width, int32_t height,  void *buffer, uint32_t mode);
extern int32_t daVinci2D_DrawBlock(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, void *buffer_direct_image, int32_t mode );
extern int32_t daVinci2D_RenderAnimation(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, void *buffer_direct_image, int32_t mode );

extern int32_t daVinci2d_GetCanvasDriverName(DavinciCanvas *pcanvas, uint8_t **driverName);

extern int32_t daVinci2D_ScreenFlip( void );

extern int32_t daVinci2D_DecodeIFrame( DavinciCanvas *canvas, int32_t x, int32_t y, void *data, uint32_t length );

extern int32_t daVinci2D_PixelVisible( DavinciCanvas *canvas, int32_t x, int32_t y, int32_t *result );
extern int32_t daVinci2D_SetColorTestAllowance( DavinciCanvas *canvas, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha );
extern int32_t daVinci2D_GetColorTestAllowance( DavinciCanvas *canvas, uint8_t *red, uint8_t *green, uint8_t *blue, uint8_t *alpha );
extern int32_t daVinci2D_GetPixel( DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t *result );
extern int32_t daVinci2D_TestPixel( DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t rgba, int32_t *result );
int32_t daVinci2D_GetCanvasBytesPerPixel(DavinciCanvas *canvas, uint32_t *bytesPerPixel);
extern int32_t daVinci2D_ResetPalette( void );
extern int32_t daVinci2D_SetPaletteRange( int32_t firstIndex, int32_t lastIndex, uint32_t *argbs );
extern int32_t daVinci2D_BlitPaletteImageData2D(DavinciCanvas *canvas,
                                                int32_t dx1, int32_t dy1,
                                                int32_t dx2, int32_t dy2,
                                                uint8_t *data, uint32_t width,
                                                uint32_t pitch, uint32_t height,
                                                uint32_t param, uint32_t mode,
                                                uint32_t *palette);

extern int32_t daVinci2D_CreateMultiPartLayer( uint8_t *imageData, int32_t imageDataLen, int32_t frameWidth, int32_t frameHeight, DavinciLayer **pResult );
extern int32_t daVinci2D_DestroyLayer( DavinciLayer **layer );
extern int32_t daVinci2D_GetLayerTotalFrames( DavinciLayer *layer, int32_t *result );
extern int32_t daVinci2D_SetLayerAnimationSequence( DavinciLayer *layer, int32_t numFrames, int32_t *sequence );
extern int32_t daVinci2D_GetLayerAnimationSequenceLength( DavinciLayer *layer, int32_t *result );
extern int32_t daVinci2D_GetLayerAnimationSequenceIndex( DavinciLayer *layer, int32_t *result );
extern int32_t daVinci2D_SetLayerAnimationSequenceIndex( DavinciLayer *layer, int32_t sequence_index );
extern int32_t daVinci2D_LayerAnimationNext( DavinciLayer *layer );
extern int32_t daVinci2D_LayerAnimationPrevious( DavinciLayer *layer );
extern int32_t daVinci2D_SetLayerReferencePoint( DavinciLayer *layer, int32_t x, int32_t y );
extern int32_t daVinci2D_GetLayerReferencePoint( DavinciLayer *layer, int32_t *px, int32_t *py );
extern int32_t daVinci2D_SetLayerPosition( DavinciLayer *layer, int32_t x, int32_t y );
extern int32_t daVinci2D_GetLayerPosition( DavinciLayer *layer, int32_t *px, int32_t *py );
extern int32_t daVinci2D_SetLayerPositionByReference( DavinciLayer *layer, int32_t x, int32_t y );
extern int32_t daVinci2D_GetLayerPositionByReference( DavinciLayer *layer, int32_t *px, int32_t *py );
extern int32_t daVinci2D_RenderLayer( DavinciLayer *layer, DavinciCanvas *canvas );
extern int32_t daVinci2D_GetLayerLastRenderRect( DavinciLayer *layer, int32_t *x, int32_t *y, int32_t *w, int32_t *h );
extern int32_t daVinci2D_SetLayerTransform( DavinciLayer *layer, int32_t t );
extern int32_t daVinci2D_GetLayerFrameSize( DavinciLayer *layer, int32_t *pwidth, int32_t *pheight );
extern int32_t daVinci2D_GetLayerVisibleFlag( DavinciLayer *layer, int32_t *presult );
extern int32_t daVinci2D_SetLayerVisibleFlag( DavinciLayer *layer, int32_t flag );

extern int32_t daVinci2D_CreateTiledLayer( uint8_t *imageData, int32_t imageDataLen, int32_t tileWidth, int32_t tileHeight, int32_t mapColumns, int32_t mapRows, int32_t *mapData, DavinciTiledLayer **pResult );
extern int32_t daVinci2D_DestroyTiledLayer( DavinciTiledLayer **pLayer );
extern int32_t daVinci2D_SetTiledLayerPosition( DavinciTiledLayer *layer, int32_t x, int32_t y );
extern int32_t daVinci2D_GetTiledLayerPosition( DavinciTiledLayer *layer, int32_t *px, int32_t *py );
extern int32_t daVinci2D_RenderTiledLayer( DavinciTiledLayer *layer, DavinciCanvas *canvas, int32_t justCopy );
extern int32_t daVinci2D_GetTiledLayerWorldSize( DavinciTiledLayer *layer, int32_t *pwidth, int32_t *pheight );
extern int32_t daVinci2D_GetTiledLayerVisibleFlag( DavinciTiledLayer *layer, int32_t *presult );
extern int32_t daVinci2D_SetTiledLayerVisibleFlag( DavinciTiledLayer *layer, int32_t flag );

extern int32_t daVinci2D_EnableStillPlane( BOOLEAN enable );
extern int32_t daVinci2D_GetStillPlaneEnableStatus( BOOLEAN *res );
extern int32_t daVinci2D_SetStillMixWeight( uint8_t alpha );
extern int32_t daVinci2D_GetStillMixWeight( uint8_t *res );
extern int32_t daVinci2D_SetStillInputWindow( int32_t x, int32_t y, int32_t width, int32_t height );
extern int32_t daVinci2D_GetStillInputWindow( int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight );
extern int32_t daVinci2D_SetStillOutputWindow( int32_t x, int32_t y, int32_t width, int32_t height );
extern int32_t daVinci2D_GetStillOutputWindow( int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight );
extern int32_t daVinci2D_GetStillPlaneDimensions( int32_t *pwidth, int32_t *pheight );
extern int32_t daVinci2D_ConnectStillPlane(int32_t *pwidth, int32_t *pheight);
extern int32_t daVinci2D_DestroyStillPlane(void);
extern int32_t daVinci2D_LockCanvas(DavinciCanvas *c);
extern int32_t daVinci2D_UnlockCanvas(DavinciCanvas *c);
extern int32_t daVinci2D_EnableOSD(int32_t osd, BOOLEAN enable);
extern int32_t daVinci2D_ConvertTrueColortoSystemColor(DavinciCanvas *canvas, uint32_t argb, uint32_t *SysColor  );
extern int32_t daVinci2D_GetImageInfo(uint8_t *imageData, int32_t imageDataLen, DavinciImageInfo *imageInfo);
extern int32_t davinci2D_GetCanvasList(DavinciCanvas** pCanvasList);
extern int32_t davinci2D_GetCanvasType(DavinciCanvas *canvas,UBYTE** canvasType);
extern int32_t davinci2D_GetCanvasName(DavinciCanvas *canvas, UBYTE** canvasName);
extern int32_t daVinci2D_GetCanvasPosition(DavinciCanvas *canvas, int32_t *xcoord, int32_t *ycoord);
/* ***************************************************************************

  Definition of Driver Layer

*************************************************************************** */

extern void daVinci2D_DriverHook_getSystemPalettePointers( uint8_t **palpha,
                                                           uint8_t **pred,
                                                           uint8_t **pgreen,
                                                           uint8_t **pblue );
extern uint32_t daVinci2D_DriverHook_getGlobalPaletteIndexForColor( uint32_t argb );
extern uint32_t daVinci2D_DriverHook_getColorFromIndex( uint32_t palette_index );
extern int32_t daVinci2D_GetOSDFormat(uint32_t *OSD_Format);
extern int32_t daVinci2D_getBpp(uint32_t osdFormat);
extern int32_t daVinci2D_OnscreenLock(uint16_t timeout);
extern int32_t daVinci2D_OnscreenUnLock(void);
extern void * daVinci2D_DriverHook_pixelEncodingTranslation( DavinciCanvas *sCanvas, void *source, int32_t numpixels,
                                                               DavinciCanvas *dCanvas, void *dest );
extern uint8_t daVinci2D_findColorCore42(uint32_t argb, uint32_t *found);


extern int32_t daVinci2D_RemapCanvas( DavinciCanvas *canvas, uint32_t numEntries,
                                        uint32_t *table );
extern int32_t daVinci2D_DestroyStillPlane(void);
extern int32_t daVinci2D_ScaleAndBlitBuffer(  DavinciCanvas *source,DavinciCanvas *dest,
                                        LONG sx, LONG sy, LONG sw, LONG sh, LONG dx,
                                        LONG dy,USHORT dw, USHORT dh);
extern int32_t daVinci2D_SetInputResolution(uint32_t resolution);
extern int32_t daVinci2D_SetOutputResolution(uint32_t resolution);

/* Functions to control the refresh operations from Application */
extern void daVinci2D_LockOSD(void);
extern void daVinci2D_UnLockOSD(void);

/* Functions to get surface information */
extern int32_t davinci2D_GetDALPixelFormat(uint32_t DvciPixFormat);
extern int32_t daVinci2D_GetBytesPerPixel(uint32_t osdFormat);

extern void markCanvasesOnPlaneDisposed(void *planeID);

/*******************************************************************************
 *
 *  Function Name : daVinci2D_InitCanvasListSem()
 *  Description   : Initialises the canvas list semaphore.
 *  Parameters    : None
 *  Returns       : status code
 *
 ******************************************************************************/
int32_t daVinci2D_InitCanvasListSem(void);

typedef int32_t(*DRIVER_PROC_SYNC)( DavinciCanvas *canvas );
typedef int32_t(*DRIVER_PROC_FLIP)( DavinciCanvas *canvas_list_head );
typedef int32_t(*DRIVER_PROC_CONNECT)( int32_t width, int32_t height );
typedef int32_t(*DRIVER_PROC_DISCONNECT)( void );
typedef int32_t(*DRIVER_PROC_REGISTER_PALETTE)( uint8_t firstColor, uint8_t lastColor, uint8_t *alpha, uint8_t *red, uint8_t *green, uint8_t *blue );
typedef int32_t(*DRIVER_PROC_CREATE)(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height);
typedef int32_t(*DRIVER_PROC_DESTROY)(DavinciCanvas *canvas);
typedef int32_t(*DRIVER_PROC_LOCK)(DavinciCanvas *canvas);
typedef int32_t(*DRIVER_PROC_UNLOCK)(DavinciCanvas *canvas);
typedef uint32_t(*DRIVER_PROC_TODRIVERCOLOR)(DavinciCanvas *canvas, uint32_t argb);
typedef uint32_t(*DRIVER_PROC_FROMDRIVERCOLOR)(DavinciCanvas *canvas, uint32_t argb);
typedef int32_t(*DRIVER_PROC_FILL2D)(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t width, uint32_t height, uint32_t driverColor);
typedef int32_t(*DRIVER_PROC_WRITE_8BPP_SCANLINE)(DavinciCanvas *canvas, uint32_t x, uint32_t y, void * data, uint32_t dataLen, uint8_t *indexTranslationTable, uint32_t *argbPalette, int32_t mode);
typedef int32_t(*DRIVER_PROC_ADJUSTBRIGHTNESS)(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t width, uint32_t height, uint32_t amount);
typedef int32_t(*DRIVER_PROC_GETPOINTER)(DavinciCanvas *canvas, uint32_t x, uint32_t y, void * *result, DavinciCanvas *destCanvas );
typedef int32_t(*DRIVER_PROC_RELEASEPOINTER)(DavinciCanvas *canvas );
typedef int32_t(*DRIVER_PROC_WRITEBACKPOINTER)(DavinciCanvas *canvas );
typedef int32_t(*DRIVER_PROC_WRITEIMAGELINE)(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t w, void * data, int32_t copyZeros, uint32_t replaceZeroColor );
typedef int32_t(*DRIVER_PROC_WRITEIMAGELINEVERT)(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t len, void * data, int32_t copyZeros, uint32_t replaceZeroColor );
typedef int32_t(*DRIVER_PROC_WRITEIMAGELINEREVERSE)(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t w, void * data, int32_t copyZeros, uint32_t replaceZeroColor );
typedef int32_t(*DRIVER_PROC_WRITEIMAGELINEVERTREVERSE)(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t len, void * data, int32_t copyZeros, uint32_t replaceZeroColor );
typedef int32_t(*DRIVER_PROC_ENABLE)( BOOLEAN status );
typedef int32_t(*DRIVER_PROC_GETENABLESTATUS)( BOOLEAN *presult );
typedef int32_t(*DRIVER_PROC_SETMIX)( uint8_t mix );
typedef int32_t(*DRIVER_PROC_GETMIX)( uint8_t *presult );
typedef int32_t(*DRIVER_PROC_SETINPUTWINDOW)( int32_t x, int32_t y, int32_t w, int32_t h );
typedef int32_t(*DRIVER_PROC_GETINPUTWINDOW)( int32_t *px, int32_t *py, int32_t *pw, int32_t *ph );
typedef int32_t(*DRIVER_PROC_SETOUTPUTWINDOW)( int32_t x, int32_t y, int32_t w, int32_t h );
typedef int32_t(*DRIVER_PROC_GETOUTPUTWINDOW)( int32_t *px, int32_t *py, int32_t *pw, int32_t *ph );
typedef int32_t(*DRIVER_PROC_GETDIMENSIONS)( int32_t *pw, int32_t *ph );
typedef int32_t(*DRIVER_PROC_BYTESPERPIXEL)( void );
typedef uint32_t(*DRIVER_PROC_GETPIXELFORMAT)( void );
typedef int32_t(*DRIVER_PROC_DECODEIFRAME)(DavinciCanvas *canvas, int32_t x, int32_t y, void *data, uint32_t datalen, uint32_t resourceID);
typedef int32_t (*DRIVER_PROC_BLIT)(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh, int32_t blitParam, int32_t blitmode );
typedef int32_t (*DRIVER_PROC_MOVE)(DavinciCanvas *c, int32_t x, int32_t y,
                                    int32_t w, int32_t h);

typedef int32_t (*DRIVER_PROC_SHADEAREA)(DavinciCanvas *canvas, int32_t x, int32_t y,
                                         uint32_t width, uint32_t height, uint32_t driverColor);

typedef int32_t (*DRIVER_PROC_BLENDIMAGE)(DavinciCanvas *canvas, uint32_t x, uint32_t y, uint32_t w,uint32_t h, void * data, int32_t blend_mode, uint32_t blend_color );

/* The writeImageLine driver routines must obey these flags */
#define WRITEIMAGELINEMODE_COPY             (0)
#define WRITEIMAGELINEMODE_COPY_NON_TRANSP  (1)
#define WRITEIMAGELINEMODE_OPAQUE_IS_COLOR  (2)
#define WRITEIMAGELINEMODE_TRANSP_IS_COLOR  (3)
#define WRITEIMAGELINEMODE_TRANSP_BLEND     (4)
#define WRITEIMAGELINEMODE_ADJUST_ALPHA  (5)
#define WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA  (7) /* Works only with 8bit Data.Used in TEXT_MODE_NO_BLEND.*/
#define WRITEIMAGELINEMODE_FILL_COLOR_USING_ALPHA_32BIT (8) /* Works only with 32bit Data.Used in TEXT_MODE_NO_BLEND.*/

/* CQ-245258 */
#define WRITEIMAGELINEMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP (6)
#define WRITEIMAGELINEMODE_FILL_COLOR   (8)
#define WRITEIMAGELINEMODE_COPY_MULTIPLES (9)

#define WRITEIMAGELINEMODE_DECODER_DEFAULT  (254)


/* CQ-245258 */
#define     BLITMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP (256 )

#define TRANSPARENT_BLEND_TOTALLY_OPAQUE    255


#define DRIVER_MODE_EXCLUSIVE       (0x01L)
#define DRIVER_MODE_WINDOWED        (0x02L)

#define DRIVER_TYPE_MASK            (0xFFFF0000)
#define DRIVER_MEMORY_TYPE_SURFACE  (0x00010000)
#define DRIVER_MEMORY_TYPE_BITMAP   (0x00020000)
#define DRIVER_MEMORY_TYPE_HEAP     (0x00040000)
#define DRIVER_MEMORY_TYPE_STILL    (0x00080000)
#define DRIVER_MEMORY_TYPE_VIDEO    (0x00100000)

#define DRIVER_USAGE_TYPE_ONSCREEN  (0x01000000)
#define DRIVER_USAGE_TYPE_OFFSCREEN (0x02000000)
#define DRIVER_USAGE_TYPE_ANIM      (0x04000000)
#define DRIVER_USAGE_TYPE_DYNAMIC   (0x08000000)
#define DRIVER_USAGE_TYPE_PLANE     (0x30000000)    /*TODO:Make it 0x10000000 after removing the old overlay code*/



#ifdef GRAPHICS_PLATFORM_CDI

#define DRIVER_TYPE_ONSCREEN    (DRIVER_MEMORY_TYPE_BITMAP  |DRIVER_USAGE_TYPE_ONSCREEN)
#define DRIVER_TYPE_OFFSCREEN   (DRIVER_MEMORY_TYPE_BITMAP  |DRIVER_USAGE_TYPE_OFFSCREEN)
#define DRIVER_TYPE_DYNAMIC     (DRIVER_MEMORY_TYPE_BITMAP  |DRIVER_USAGE_TYPE_DYNAMIC)
#define DRIVER_TYPE_ANIMATION   (DRIVER_MEMORY_TYPE_BITMAP  |DRIVER_USAGE_TYPE_ANIM)
#define DRIVER_TYPE_DYNAMIC_SURFACE  (DRIVER_MEMORY_TYPE_BITMAP | DRIVER_USAGE_TYPE_PLANE)

#else

#define DRIVER_TYPE_ONSCREEN    (DRIVER_MEMORY_TYPE_SURFACE |DRIVER_USAGE_TYPE_ONSCREEN)
#define DRIVER_TYPE_OFFSCREEN   (DRIVER_MEMORY_TYPE_SURFACE |DRIVER_USAGE_TYPE_OFFSCREEN)
#define DRIVER_TYPE_DYNAMIC     (DRIVER_MEMORY_TYPE_HEAP    |DRIVER_USAGE_TYPE_DYNAMIC)
#define DRIVER_TYPE_ANIMATION   (DRIVER_MEMORY_TYPE_SURFACE |DRIVER_USAGE_TYPE_ANIM)
#define DRIVER_TYPE_DYNAMIC_SURFACE  (DRIVER_MEMORY_TYPE_SURFACE | DRIVER_USAGE_TYPE_PLANE)

#endif

#define MAX_ARGB4444_COMPONENT  (0xF)



#define DRIVER_TYPE_UNKNOWN     (0)

/* Character to display when glyph is not present in font file */
#ifdef GRAPHICS_UNKNOWN_CHARACTER
#define QUESTION_MARK (GRAPHICS_UNKNOWN_CHARACTER)
#else
#define QUESTION_MARK (0x7F)
#endif


typedef struct tagDavinciDriver
{
    const uint8_t   *ansiName;
    int32_t                                 modeType;
    int32_t                                 type;
    DRIVER_PROC_CONNECT                     pfConnect;
    DRIVER_PROC_DISCONNECT                  pfDisconnect;
    DRIVER_PROC_BYTESPERPIXEL               pfBytesPerPixel;
    DRIVER_PROC_GETPIXELFORMAT              pfGetPixelFormat;
    DRIVER_PROC_FLIP                        pfScreenFlip;
    DRIVER_PROC_REGISTER_PALETTE            pfRegisterPalette;
    DRIVER_PROC_CREATE                      pfCreate;
    DRIVER_PROC_DESTROY                     pfDestroy;
    DRIVER_PROC_LOCK                        pfLock;
    DRIVER_PROC_UNLOCK                      pfUnLock;
    DRIVER_PROC_TODRIVERCOLOR               pfToDriverColor;
    DRIVER_PROC_FROMDRIVERCOLOR             pfToARGBColor;
    DRIVER_PROC_FILL2D                      pfFill2D;
    DRIVER_PROC_WRITE_8BPP_SCANLINE         pfWriteScanLine8BPP;
    DRIVER_PROC_GETPOINTER                  pfGetPointer;
    DRIVER_PROC_RELEASEPOINTER              pfReleasePointer;
    DRIVER_PROC_WRITEBACKPOINTER            pfWriteBackPointer; /* NOTE : This should only be invoked if getpointer is called successfully and where it is required to return original pixel formats - relies on the fact that for mmaped surfaces, you get a pointer */
    DRIVER_PROC_WRITEIMAGELINE              pfWriteImageLine;
    DRIVER_PROC_WRITEIMAGELINEVERT          pfWriteImageLineVertical;
    DRIVER_PROC_WRITEIMAGELINEREVERSE       pfWriteImageLineReverse;
    DRIVER_PROC_WRITEIMAGELINEVERTREVERSE   pfWriteImageLineVerticalReverse;
    DRIVER_PROC_ENABLE                      pfEnable;
    DRIVER_PROC_GETENABLESTATUS             pfGetEnableStatus;
    DRIVER_PROC_SETMIX                      pfSetMixWeight;
    DRIVER_PROC_GETMIX                      pfGetMixWeight;
    DRIVER_PROC_SETINPUTWINDOW              pfSetInputWindow;
    DRIVER_PROC_GETINPUTWINDOW              pfGetInputWindow;
    DRIVER_PROC_SETOUTPUTWINDOW             pfSetOutputWindow;
    DRIVER_PROC_GETOUTPUTWINDOW             pfGetOutputWindow;
    DRIVER_PROC_GETDIMENSIONS               pfGetDimensions;
    DRIVER_PROC_SYNC                        pfSync;
    DRIVER_PROC_DECODEIFRAME                pfDecodeIFrame;
    DRIVER_PROC_BLIT                        pfBlit;
    DRIVER_PROC_ADJUSTBRIGHTNESS            pfAdjustBrightness;
    DRIVER_PROC_MOVE                        pfMove;
    DRIVER_PROC_SHADEAREA                   pfShadeRect;
    DRIVER_PROC_BLENDIMAGE                  pfWriteImage;
} DavinciDriver;

#define COMMON_DRIVER_DATA_FIELDS       \
    int32_t     x;                      \
    int32_t     y;                      \
    int32_t     width;                  \
    int32_t     height;                 \
    int32_t     polyMinY;               \
    int32_t     polyMaxY;               \
    int32_t     *polyLimits[2];         \
    void        *implementationData;    \
    void        *readCache;             \
    void        *readLine;              \
    uint8_t     getPointerCount;        \
    int32_t     cachePtrX, cachePtrY;   \
    int32_t     referenceCount;         \
    int32_t     lockCount;              \
    DavinciRect dirtyRect;

typedef struct tagDavinciDriverData
{
    COMMON_DRIVER_DATA_FIELDS
} DavinciDriverData;

typedef struct tagDavinciDriverMemory
{
    COMMON_DRIVER_DATA_FIELDS
    TAG             memTag;
    UBYTE           *memory;
} DavinciDriverMemory;

/*CQ: 277203 Screen Flip Change for DBS.*/
#if defined (GRAPHICS_TWO_SURFACE_MODEL_ENABLE_FLUSH) && defined(HDI_IMPLEMENTATION)
void hdi_SetRefreshBit(DavinciCanvas *canvas) ;
#endif

typedef struct tagDynamicARGBDriverData
{
    COMMON_DRIVER_DATA_FIELDS
    uint32_t *bitmap;
    DAVINCI_MEM_HANDLE bmhandle;
} DynamicARGBDriverData;

#if defined (CDI_IMPLEMENTATION)
typedef struct osd_surface {
    int dirty;
    void *mem;
    int freezeCount;
    USHORT isFrozen;
} osd_surface;
#else
typedef struct osd_surface {
    uint8_t primary;
    uint8_t back;
    uint8_t pages[2];
    int page;
    int dirty;
    int freezeCount;
    USHORT isFrozen;
} osd_surface;
#endif

typedef enum StringFitStatus_tag
{
    FIT_UN_INITIALISED=0,
    FIT_OVERFLOWS_RENDERING_TEXT,
    FIT_OVERFLOWS_RENDERING_SUFFIX,
    FIT_RENDERING_TEXT_UNCONDITIONALLY
}STRING_FIT_STATUS;

/* ************************************************************************ */


extern int32_t daVinci2D_GetSurfaceMemory(DavinciCanvas *pCanvas, uint8_t **pSurfaceMem);
extern int32_t daVinci2D_ReleaseSurfaceMemory(DavinciCanvas *pCanvas);
extern int32_t daVinci2D_UpdateSurface(DavinciCanvas *pCanvas, int32_t x, int32_t y, int32_t w, int32_t h);
extern int32_t daVinci2d_SetPixelFormat(uint8_t *driverType, uint32_t  pixelFormat );
extern int32_t daVinci2D_CopyPixels(DavinciBlitParam *src, DavinciBlitParam *dst);
extern int32_t daVinci2D_GetGraphicsMemory(DavinciGraphicsMemoryClient memClientID,
                                    DavinciGraphicsMemory* pGraphicsMem);
/* ************************************************************************ */

/*******************************************************************************
                            OSD Configuration
********************************************************************************/
#define CONFIGURE_OSD_OUTPUT_PORT_SD    1
#define CONFIGURE_OSD_OUTPUT_PORT_HD    2
/********************************************************************************/

int32_t daVinci2D_EnableOSDOutput ( int32_t osdOutput, int8_t enable );
int32_t daVinci2D_IsOSDOutputEnabled(int32_t osdOutput, int8_t * isOSDEnabled);
int32_t davinci2D_NotifyOutputVideoWindowParams(int32_t x, int32_t y, int32_t width, int32_t height);
int32_t davinci2D_NotifyVideoPlaneStatus(BOOLEAN enabled);


/* Internal function to destroyCanavs - to  be used by DavinciCanvasCache Module */
extern int32_t destroyPurgedCanvas(DavinciCanvas **canvas); /* to be called by cache Manager */

extern void davinci2D_SetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes);
extern void davinci2D_GetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes);

BOOLEAN davinci_IsRuleValid (davinci_AlphaBlendRule rule);
BOOLEAN davinci_isValidPixelFormat(davinci_PixelFormat pixFormat);
int32_t daVinci2D_BeginBatchBlit(void);
int32_t daVinci2D_EndBatchBlit(void);
void daVinci2D_EnableGraphicsProfiling(void);
void daVinci2D_DisableGraphicsProfiling(void);
void daVinci2D_PrintGraphicsProfilingData(void);
void daVinci2D_ClearGraphicsProfilingData(void);

int32_t daVinci2D_InvalidateOSD(void);

/*internal function - to be used by textrender.c*/
extern int clipRect(DavinciCanvas *canvas, int32_t *x, int32_t *y, int32_t *w, int32_t *h);
int32_t daVinci2D_ApplyFontStyle(DavinciFont *font, FontFormatProperties *fontFormatProperties);
int32_t daVinci2D_GetFontFormatProperties(DavinciFont *font, FontFormatProperties *fontFormatProperties);

#if defined(DAVINCI_ENABLE_CANVAS_VALIDATION)
BOOLEAN davinci2D_IsCanvasValid(DavinciCanvas* pCanvas);
#endif

#if defined(WIN32) || defined(MHDK_STBS)

/* Following functions are used for MHDK Simulator for Memory Diagnostics */
int32_t davinci2D_GetCanvasScanLineAsABGR(DavinciCanvas *canvas, uint32_t lineNo, uint32_t *abgrScanLine);
int32_t getCanvasScanLineAsRGB(DavinciCanvas *canvas, uint32_t lineNo, ULONG *rgbScanLine);
int32_t davinci2D_GetDriverNamePtr(DavinciCanvas* pCanvas, UBYTE **name);
int32_t davinci2D_GetCanvasWidth(DavinciCanvas* pCanvas,int32_t *pCanvasWidth);
int32_t davinci2D_GetCanvasHeight(DavinciCanvas* pCanvas, int32_t *pCanvasHeight);
int32_t davinci2D_GetCanvasMemory(DavinciCanvas* pCanvas,ULONG *pCanvasMemory);

#endif  /* _WIN32  | MHDK_STBS */

int32_t daVinci2D_BlitOnStillPlane(hDavinciCanvas srcCanvas, int32_t sX, int32_t sY, int32_t sW, int32_t sH, int32_t dX, int32_t dY, int32_t dW, int32_t dH, int32_t globalAlpha);
int32_t daVinci2D_SetStillPlaneZOrder(STILLPLANE_ZORDER zOrder);
int32_t daVinci2D_DecodeImageOnClientBuffer(DavinciImageData *imageParams);
int32_t daVinci2D_SetSDOutputArea(uint16_t  x, uint16_t y, uint16_t width, uint16_t height);
int32_t daVinci2D_GetSDOutputArea(DavinciRect *sdOutputRect);
int32_t daVinci2D_SetSDSafeAreaPercentage(uint16_t sdSafeAreaPercentage);
int32_t daVinci2D_GetSDSafeAreaPercentage(uint16_t *sdSafeAreaPercentage);
int32_t daVinci2D_SetHDSafeAreaPercentage(uint16_t  hdSafeAreaPercentage);
int32_t daVinci2D_GetHDSafeAreaPercentage(uint16_t *hdSafeAreaPercentage);
int32_t daVinci2D_SetUnicodeRange(DavinciCanvas* canvas, DavinciFontUnicodeRangeInfo* unicodeRangeInfo);
int32_t daVinci2D_GetMultiFontStringDimension(DavinciMultifontInfo* multifontInfo, uint16_t  *string, int32_t *resultWidth, int32_t *resultHeight);
int32_t daVinci2D_HDOSDFlip(uint8_t enable);




#endif /* __DAVINCI2D_H__ */




