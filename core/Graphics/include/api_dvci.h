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

/* This file provides datatypes which are common for both dv2 and dv3 */
#include "davinciapi_type.h"
#include "davinciapi_video.h"
#include "ucos.h"

#ifdef ENABLE_LP64_SUPPORT
#include "stdint.h"
#endif
/* ************************************************************************ */
#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

typedef struct graphicObjectBitmapData
{
    BITMAP       bitmap;            /* For storing the graphic object bitmap */
    USHORT       numColors;         /* Number of colors present in the bitmap palette */
    OSDYUVCOLOUR *bitmapPalette;    /* Palette for the bitmap */
    UBYTE        osdPaletteID;      /* Identifier of the OSD palette used for construction of the image */
}GraphicObjectBitmapData;
/* ************************************************************************ */
#ifdef ENABLE_LP64_SUPPORT
typedef struct tagDavinciFontMetrics
{
    uint32_t       flags;
    uint32_t       pointSize;
    int32_t       ascent;
    int32_t       descent;
    uint32_t       leading;
} DavinciFontMetrics;
#else
typedef struct tagDavinciFontMetrics
{
    ULONG       flags;
    ULONG       pointSize;
    ULONG       ascent;
    ULONG       descent;
    ULONG       leading;
} DavinciFontMetrics;
#endif

typedef enum
{
    NO_GLYPH            =   0,      /* Glyph has no bitmap generated, just the metrics
                                       are valid. */
    GLYPH_MASK_8        =   0x01,   /* Bitmap is encoded as 8 bits per pixel left, to right,
                                       where 0 is "background", non-zero is "foreground" */
    GLYPH_WEIGHT_8      =   0x10,    /* As GLYPH_MASK_8 except any non-zero value is
                                       a "weighting" value used to antialiase fonts */
    GLYPH_WEIGHT_32 = 0x04
} GlyphEncoding;

typedef ULONG FontTag;
#ifdef ENABLE_LP64_SUPPORT
typedef struct tagDavinciFontScript
{
    int32_t listSize;
    int32_t*scriptIDList;
}DavinciFontScript;
#else
typedef struct tagDavinciFontScript
{
    LONG listSize;
    LONG *scriptIDList;
}DavinciFontScript;
#endif

typedef struct tagDavinciFont
{
    struct tagDavinciFont   *previous;
    struct tagDavinciFont   *next;
    USHORT                  *fontName;
	FontFormatProperties fontFormatProperties;
    GlyphEncoding           encoding;
    FontTag                 nativeFont;
    DavinciFontMetrics      metrics;
    FONT_FORMAT             ndsCoreFontFormat;              /* Suitable NDS Font format */
    USHORT                  charSet;
    DavinciFontScript    scriptList;
} DavinciFont;

#ifdef ENABLE_LP64_SUPPORT
typedef struct tagDavinciFontList
{
    DavinciFont **fonts;
    uint32_t  listSize;
} DavinciFontList;
#else
typedef struct tagDavinciFontList
{
    DavinciFont **fonts;
    ULONG  listSize;
} DavinciFontList;
#endif
typedef struct tagDavinciMultifontInfo
{
    DavinciFont ** fontArray;
    DavinciFontUnicodeRangeInfo unicodeRangeInfo;
    USHORT fontArraySize;
}DavinciMultifontInfo;


/* ************************************************************************ */
#ifdef ENABLE_LP64_SUPPORT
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

#ifdef _WIN32
    /* Used in MHDK Simulator for Memory Diagnostics */
    uint32_t           canvasMemory;
#endif
    Underline underline;
    Strikethrough strikethrough;
    void *planeID;
    BOOLEAN isDisposed;     /*A Canvas on plane will be marked disposed if the asscociated plane is destroyed */
   uint32_t hAlign;
   uint32_t vAlign;
   DavinciFontUnicodeRangeInfo unicodeRangeInfo;

} DavinciCanvas;
#else
typedef struct tagDavinciCanvas
{
    struct tagDavinciCanvas *previous;
    struct tagDavinciCanvas *next;

    struct tagDavinciDriver             *driver;
    struct tagDavinciDriverData         *driverData;

    LONG            originX;        /* origin */
    LONG            originY;
    BOOLEAN         hasClip;
    LONG            clipX;          /* clip area (origin relative) */
    LONG            clipY;
    LONG            clipW;
    LONG            clipH;

    LONG            boundsX, boundsX2;  /* calculated intersect in translated user coords */
    LONG            boundsY, boundsY2;
    LONG            boundsW, boundsH;

    LONG            lineWidth;
    ULONG           textMode;

    ULONG           xorColor;
    LONG            xorEnabled;
    ULONG           activeForegroundColor;  /* Color to use as "foreground" when rendering in XOR mode */

    ULONG           graphicColor;
    ULONG           brushColor;
    ULONG           textColor;
    ULONG           textBackColor;
    ULONG           textShadowColor;
    UBYTE           enableTextAliasing;
    UBYTE           colorTestAllowanceRed;
    UBYTE           colorTestAllowanceGreen;
    UBYTE           colorTestAllowanceBlue;
    UBYTE           colorTestAllowanceAlpha;

    struct tagDavinciFont   *currentFont;
    DavinciFontList fontList;
    UBYTE           imageType;                      /* Associated Image type with this Canvas used for Animated Image */
    ULONG           lock_count;

    TAG                              imageTAG;                     /* For animated image/Gif Support */
    struct graphicObjectBitmapData   *goBitmapInfo;                /* Placeholder for graphic object bitmap data */

#ifdef _WIN32
    /* Used in MHDK Simulator for Memory Diagnostics */
    ULONG           canvasMemory;
#endif
    Underline underline;
    Strikethrough strikethrough;
    void *planeID;
    BOOLEAN isDisposed;     /*A Canvas on plane will be marked disposed if the asscociated plane is destroyed */
   ULONG hAlign;
   ULONG vAlign;
   DavinciFontUnicodeRangeInfo unicodeRangeInfo;

} DavinciCanvas;
#endif
/****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
typedef struct
{
    int32_t   width;           /* Width of the canvas */
    int32_t   height;          /* Height of the canvas */
    UBYTE* data;            /* Image data */
    int32_t  length;           /* Image length */
}AsyncRawImageDecode;

#else

typedef struct
{
    LONG   width;           /* Width of the canvas */
    LONG   height;          /* Height of the canvas */
    UBYTE* data;            /* Image data */
    LONG  length;           /* Image length */
}AsyncRawImageDecode;
#endif

typedef enum tagDavincicacheImageType
{
    DAVINCI_CACHE_IMAGE_TYPE_STRING = 0,
	DAVINCI_CACHE_IMAGE_TYPE_ID = 1,
	DAVINCI_CACHE_IMAGE_TYPE_MAX
}DavincicacheImageType;

#ifdef ENABLE_LP64_SUPPORT
typedef struct
{
    uint32_t   width;            /* Width of the canvas */
    uint32_t   height;           /* Height of the canvas */
    UBYTE* data;             /* Image data */
    int32_t   length;           /* Image length */
    uint32_t  cachePriority;    /* Priority  for each canvas  consider while
								disposal */
    uint32_t  cachePartitionID; /* The partition ID of cache from which memory is
								consumed */
	DavincicacheImageType imageType;
	uint32_t  cacheID; 		 /* Unique ID representing an entry in the cache
											table corresponding to	the resource */
	UBYTE*	URL;			 /* Unique URL representing an entry in the cache
											table corresponding to	the resource */
}AsyncResourceImageDecode;

#else
typedef struct
{
    LONG   width;            /* Width of the canvas */
    LONG   height;           /* Height of the canvas */
    UBYTE* data;             /* Image data */
    LONG   length;           /* Image length */
    ULONG  cachePriority;    /* Priority  for each canvas  consider while
								disposal */
    ULONG  cachePartitionID; /* The partition ID of cache from which memory is
								consumed */
	DavincicacheImageType imageType;
	ULONG  cacheID; 		 /* Unique ID representing an entry in the cache
											table corresponding to	the resource */
	UBYTE*	URL;			 /* Unique URL representing an entry in the cache
											table corresponding to	the resource */
}AsyncResourceImageDecode;
#endif /* ENABLE_LP64_SUPPORT */

#ifdef ENABLE_LP64_SUPPORT
typedef struct
{
    uint32_t type;       /* Indicate the  type stored in the union
		                       * For raw it should be RAW_IMAGE_DECODE_REQUEST
		                       * Resource it should RESOURCE_IMAGE_DECODE_REQUEST */
    int32_t priority;    /* Priority for decoding the image */
    void *userID;     /* Image Tag provided by EPG which is used to
                       * identify the images */
   OS_EVENT *event_queue; /* post "EV_DRAW_IMAGE_ON_CANVAS_STATUS"event to this queue after decoding completes */
    union
    {
        AsyncRawImageDecode       rawImageData;
        AsyncResourceImageDecode  resourceImageData;
    }ImageData;
}AsyncImageRequestData;
#else
typedef struct
{
    ULONG type;       /* Indicate the  type stored in the union
		                       * For raw it should be RAW_IMAGE_DECODE_REQUEST
		                       * Resource it should RESOURCE_IMAGE_DECODE_REQUEST */
    LONG priority;    /* Priority for decoding the image */
    void *userID;     /* Image Tag provided by EPG which is used to
                       * identify the images */
   OS_EVENT *event_queue; /* post "EV_DRAW_IMAGE_ON_CANVAS_STATUS"event to this queue after decoding completes */
    union
    {
        AsyncRawImageDecode       rawImageData;
        AsyncResourceImageDecode  resourceImageData;
    }ImageData;
}AsyncImageRequestData;
#endif /* ENABLE_LP64_SUPPORT */

/***************************************************************************/

/* ************************************************************************ */

/*This structure is added so that APIDavinci_CreateFontEx can support
  multiple fontNames as input , thereby returns the system font that
  matches the best from the input font list.*/

typedef struct _fontName
{
    UBYTE * name;
    struct _fontName  *next;

}FONT_NAME_LIST;

typedef struct tagDavinciBitmap
{
    USHORT width; /*width of the input bitmap*/
    USHORT height; /*height of the input bitmap*/
    USHORT bytes_per_scanline;
    void   *buffer;
    USHORT bytes_per_pixel;
    USHORT pixelFormat;
    ULONG *palette;
}DavinciBitmap;

typedef enum davinci_buffer_type
{
    DAVINCI_BUFFER_TYPE_CANVAS = 1,
    DAVINCI_BUFFER_TYPE_BITMAP = 2,
    DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM = 3
}DavinciBufferType;

typedef union davinci_memory_buffer
{
    DavinciCanvas   *canvas;
    DavinciBitmap   *bitmap;
}DavinciMemoryBuffer;

#ifdef ENABLE_LP64_SUPPORT
typedef struct davinci_blit_param
{
    SHORT                x;      /*x,y,width,height represents the area to be used for update*/
    SHORT                y;
    USHORT               width;
    USHORT               height;
    DavinciBufferType    buffer_type;
    DavinciMemoryBuffer  memory_buffer;
    uint32_t                blitMode;
    uint32_t                blitParam;
}DavinciBlitParam;
#else
typedef struct davinci_blit_param
{
    SHORT                x;      /*x,y,width,height represents the area to be used for update*/
    SHORT                y;
    USHORT               width;
    USHORT               height;
    DavinciBufferType    buffer_type;
    DavinciMemoryBuffer  memory_buffer;
    ULONG                blitMode;
    ULONG                blitParam;
}DavinciBlitParam;
#endif /* ENABLE_LP64_SUPPORT */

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
#endif /* ENABLE_LP64_SUPPORT */
typedef enum tag_FontMatchCriteria
{
   FONT_MATCH_EXACT,
   FONT_MATCH_BEST
}FontMatchCriteria;
typedef struct tag_FontData
{
   FONT_NAME_LIST *fontNames;
   USHORT fontStyle;
   USHORT pointSize;
   UBYTE  charSet;
   FontMatchCriteria  matchCriteria;
   DavinciFont **returnResult;
}FontData;



#ifdef ENABLE_LP64_SUPPORT
typedef struct tagDavinciCacheImageData
{
	UBYTE *driverName; /*Type of Canvas */
	UBYTE *imageData; /* Image data to be decoded */
	int32_t imageDataLen; /* Length of the data */
	uint32_t cachePartitionID; /* Cache Partition under which image to be cached */
	UBYTE *imageName; /* String defining the unieque Id for Image */
	uint32_t cachePriority; /* Priority for caching */
	DavincicacheImageType imageType; /* Type of Image being cached */
	uint32_t  cacheID;
	DavinciCanvas **returnResult; /* cached canvas */
}DavinciCacheImageData;

#else
typedef struct tagDavinciCacheImageData
{
	UBYTE *driverName; /*Type of Canvas */
	UBYTE *imageData; /* Image data to be decoded */
	LONG imageDataLen; /* Length of the data */
	ULONG cachePartitionID; /* Cache Partition under which image to be cached */
	UBYTE *imageName; /* String defining the unieque Id for Image */
	ULONG cachePriority; /* Priority for caching */
	DavincicacheImageType imageType; /* Type of Image being cached */
	ULONG  cacheID;
	DavinciCanvas **returnResult; /* cached canvas */
}DavinciCacheImageData;
#endif /* ENABLE_LP64_SUPPORT */

#ifdef ENABLE_LP64_SUPPORT
typedef struct tcachedCanvasIdentifier
{
	DavincicacheImageType type;
	union{
		int32_t  ID;
		uint8_t *URL;
	}cachedCanvasName;
	uint32_t cachePartitionID;
}CachedCanvasIdentifier;

#else

typedef struct tcachedCanvasIdentifier
{
	DavincicacheImageType type;
	union{
		ULONG ID;
		UBYTE *URL;
	}cachedCanvasName;
	ULONG cachePartitionID;
}CachedCanvasIdentifier;
#endif /* ENABLE_LP64_SUPPORT */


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
#endif /* ENABLE_LP64_SUPPORT */

/*
 * The below enum has been introduced for APIDavinci_BlitData which
 * tells about the source for blitting.
 */
typedef enum blitdatatype{
     BLIT_DATA_TYPE_CANVAS = 0,
     BLIT_DATA_TYPE_IMAGE_BYTE_ARRAY = 1,
     BLIT_DATA_TYPE_SURFACE_VIDEO = 2,
}BlitDataType;

/*
 * This structure is exposed to get Image Data for the structure DavinciBlitDataParams
 * Currently blitting source type as Image is not supported.
 */
 #ifdef ENABLE_LP64_SUPPORT
 typedef struct imagedata{
     uint8_t *byteArray;
     uint32_t dataLength;
}ImageData;
 #else
typedef struct imagedata{
     UBYTE *byteArray;
     ULONG dataLength;
}ImageData;
#endif
typedef  UBYTE SurfaceID;

/*
 * The below struct is used for populating data for the source.
 * Parameters  :                                                                                                                   *
 *                @type(Input) - The source can be canvas, image or surface.                                                         *
 *                @data(Input) - According to the source type data has to be populated.                                               *
 *                @opArea(Input) - The area which needs to be copied.
 */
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
/* Note: These codes are reflected within mchai\code\platform.c for the K2
         Java wrapper, and also exist within mchai\code\com\nds\core\davinci\davinci.c. */
#define     ERR_DAVINCI_OK                          (0x00000)
#define     ERR_DAVINCI                             (0x01000)
#define     ERR_DAVINCI_NOMEM                       (ERR_DAVINCI + 0x0001)
#define     ERR_DAVINCI_BADPARAM                    (ERR_DAVINCI + 0x0002)
#define     ERR_DAVINCI_BADDRIVER                   (ERR_DAVINCI + 0x0003)
#define     ERR_DAVINCI_SCREENSIZE                  (ERR_DAVINCI + 0x0004)
#define     ERR_DAVINCI_NOFONT                      (ERR_DAVINCI + 0x0005)
#define     ERR_DAVINCI_IMAGE_DECODE                (ERR_DAVINCI + 0x0006)
#define     ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED (ERR_DAVINCI + 0x0007)
#define     ERR_DAVINCI_BLIT_SOURCE_SIZE_ERROR      (ERR_DAVINCI + 0x0008)
#define     ERR_DAVINCI_BLIT_SCALING_NOT_SUPPORTED  (ERR_DAVINCI + 0x0009)
#define     ERR_DAVINCI_UNIMPLEMENTED               (ERR_DAVINCI + 0x000A)
#define     ERR_DAVINCI_NOT_SUPPORTED               (ERR_DAVINCI + 0x0013)
#define     ERR_DAVINCI_ILLEGAL_SIZE				(ERR_DAVINCI + 0x0019)
/* ************************************************************************ */

#define     CONFIGPARAM_NO_OSD_CONTROL  (1) /* HTMLEngine Dynamic Canvas support */

/* ************************************************************************ */

#define     FONTSTYLE_PLAIN             (0x00000000)
#define     FONTSTYLE_BOLD              (0x00000001)
#define     FONTSTYLE_ITALIC            (0x00000002)
#define     FONTSTYLE_SHADOW1           (0x00000004)
#define     FONTSTYLE_EDGE1             (0x00000008)
#define     FONTSTYLE_EDGE2             (0x00000010)
#define     FONTSTYLE_CORE_RENDERMODE   (0x00000020)

#define     FONTSTYLE_NEEDS_EXTRA_SPACE(fs) ( ( fs & FONTSTYLE_ITALIC ) != 0 )

/* ************************************************************************ */

#define     TEXTMODE_TRANSPARENT    (0)
#define     TEXTMODE_OPAQUE         (1)
#define     TEXT_MODE_NO_BLEND      (2)

/* ************************************************************************ */

#define     BLITMODE_SRC_NO_TRANSLATE   (1)
#define     BLITMODE_HAS_BACKGROUND     (2)
#define     BLITMODE_NO_TRANSPARENT     (4)
#define     BLITMODE_SRC_NO_CLIP        (8)
#define     BLITMODE_MASK               (16)

/* ************************************************************************ */
/* HD Support */
#define MAX_X_COORDINATE                  (APIDavinci_GetCurrentOSDWidth() - 1)
#define MAX_Y_COORDINATE                  (APIDavinci_GetCurrentOSDHeight() - 1)

#define CURRENT_SCREEN_WIDTH              APIDavinci_GetCurrentOSDWidth()
#define CURRENT_SCREEN_HEIGHT             APIDavinci_GetCurrentOSDHeight()
/* ************************************************************************* */

/*******************************************************************************
                            OSD Configuration
********************************************************************************/
#define CONFIGURE_OSD_OUTPUT_PORT_SD    1
#define CONFIGURE_OSD_OUTPUT_PORT_HD    2
/********************************************************************************/

#define INITIAL_UNICODE_RANGE_SIZE 10  /*Initial Size of the memory to be allocated for storing unicode range when using multifont feature. This is also the amount by which the memory is extended if needed*/

/********************************************************************************/


extern STATUS APIGettheError(UBYTE **o_Errorbuf);

extern STATUS APIDavinci_SetConfigParam(ULONG param); /* HTMLEngine Dynamic Canvas support */
extern STATUS APIDavinci_CloseDownEngine( void );
extern STATUS APIDavinci_StartEngine( TAG osd1, TAG osd2 );
extern STATUS APIDavinci_CreateCanvas( UBYTE *driverType, LONG x, LONG y, LONG width, LONG height, DavinciCanvas **returnResult );
extern STATUS APIDavinci_DestroyCanvas( DavinciCanvas **canvas );
extern STATUS APIDavinci_CloneCanvas( DavinciCanvas *source, DavinciCanvas **returnResult );
extern STATUS APIDavinci_CreateCanvasFromImageData( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, DavinciCanvas **returnResult );
extern STATUS APIDavinci_CreateCanvasFromImageDataEx( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, LONG canvasWidth, LONG canvasHeight, DavinciCanvas **returnResult );
extern STATUS APIDavinci_AsyncImageDecodeOnCanvas(AsyncImageRequestData* imageRequestData, ULONG *requestID);
extern STATUS APIDavinci_AsyncImageDecodeCancel(ULONG requestId);
extern STATUS APIDavinci_CreateCachedCanvasFromImageData(UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, ULONG cachePartitionID, ULONG cacheID, ULONG cachePriority, DavinciCanvas **returnResult);
extern STATUS APIDavinci_CreateCachedCanvasFromImageDataWithPaletteInfo( UBYTE *driverName, UBYTE *imageData, LONG imageDataLen, ULONG cachePartitionID, ULONG cacheID, ULONG cachePriority, UBYTE palleteSource, DavinciCanvas **returnResult );
extern STATUS APIDavinci_PurgeCanavsCache(ULONG cacheID[], ULONG listSize);
extern STATUS APIDavinci_FillCanvasWithBitmapData( DavinciCanvas *canvas, BITMAP *imageData, OSDYUVCOLOUR *palette, UBYTE numColours );
extern STATUS APIDavinci_CreateFont( UBYTE *name, LONG size, DavinciFont **returnResult );
extern STATUS APIDavinci_DestroyFont( DavinciFont **font );
extern STATUS APIDavinci_SetFont( DavinciCanvas *canvas, DavinciFont *font );
extern STATUS APIDavinci_SetFontEx(DavinciCanvas *canvas, DavinciFont **fontlist, LONG Size);
extern STATUS APIDavinci_mapScripts(DavinciFont *fontReference, LONG *scriptList , LONG listSize );
extern STATUS APIDavinci_GetScriptId(UBYTE *isoString, LONG *scriptId);
extern STATUS APIDavinci_GetMaxNumberOfScalableFonts( USHORT *num);
extern STATUS APIDavinci_GetFont( DavinciCanvas *canvas, DavinciFont **font );
extern STATUS APIDavinci_UpdateFontScriptList(FONT_NAME_LIST *fontNames);

extern STATUS APIDavinci_GetCurrentFontCharacterEncoding( DavinciCanvas *canvas, UBYTE *result );
extern STATUS APIDavinci_GetFontCharacterEncoding( DavinciFont *font, UBYTE *result );
extern STATUS APIDavinci_GetFontEngineType( DavinciFont *font, ULONG *result );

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
extern STATUS APIDavinci_DrawTextFitWidth(DavinciCanvas *canvas, UBYTE *info_string, LONG x, LONG y, ULONG fitwidth, UBYTE *suffix);
extern STATUS APIDavinci_FontStringWidth( DavinciFont *font, UBYTE *string, LONG *result );
extern STATUS APIDavinci_FontStringDimension(DavinciCanvas *canvas, UBYTE *string, LONG *width, LONG *height);
extern STATUS APIDavinci_ModifyFontStyle( DavinciFont *font, LONG stylesToAdd, LONG stylesToRemove, LONG newSize );
extern STATUS APIDavinci_CopyArea( DavinciCanvas *canvas, LONG x, LONG y, LONG w, LONG h, LONG offsetX, LONG offsetY );

extern STATUS APIDavinci_Blit(  DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
                                DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
                                ULONG blitParam, ULONG blitMode );
extern STATUS APIDavinci_Blit_Ext(  DavinciCanvas *canvas, LONG dx1, LONG dy1, LONG dx2, LONG dy2,
                                        DavinciCanvas *source, LONG sx1, LONG sy1, LONG sx2, LONG sy2,
                                        ULONG blitParam, ULONG blitMode, TAG *imageTAG );
extern STATUS APIDavinci_GifShow( TAG imageTAG );
extern STATUS APIDavinci_GifHide( TAG imageTAG );
extern STATUS APIDavinci_GifStart( TAG imageTAG, BOOLEAN isAnimated_once );
extern STATUS APIDavinci_GifStop( TAG imageTAG );
extern STATUS APIDavinci_GifDestroy( TAG imageTAG );
extern STATUS APIDavinci_GetAnimationStatus( TAG imageTAG,USHORT *imageOperationStatus,USHORT *imageFrameNo );
extern void   APIDavinci_RemoveAllAnimImage(void);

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
extern STATUS APIDavinci_GetCanvasType(DavinciCanvas* canvas, UBYTE** canvasType);
extern STATUS APIDavinci_GetCanvasName(DavinciCanvas* canvas, UBYTE** canvasName);
extern STATUS APIDavinci_GetCanvasPosition(DavinciCanvas *canvas, LONG *xcoord, LONG *ycoord);

/* Added for use by HTMLEngine */
extern STATUS APIDavinci_GetJPEGImageSize(const UBYTE *imageData, ULONG imageDataLen,
                                  USHORT *width, USHORT *height);
extern STATUS APIDavinci_DecodeAndBlitJPEG(TAG area_tag, USHORT x, USHORT y,
                                   const UBYTE *imageData, ULONG imageDataLen,
                                   COLOUR_DEPTH color_depth,
                                   OSDYUVCOLOUR *palette,
                                   USHORT width, USHORT height);

STATUS APIDavinci_ScaleAndBlitBuffer_Ex(  TAG hw_area_tag,UBYTE *source, LONG sx, LONG sy, LONG sw, LONG sh,
                     LONG dx, LONG dy, LONG dw, LONG dh);

STATUS APIDavinci_ReadImageFromArea(TAG area_tag, USHORT x, USHORT y,
                                    USHORT width, USHORT height, UBYTE* pixelBuffer);


/* API added for removing external dependency on canvas structure */
STATUS APIDavinci_SetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData *goBitmapInfo);
STATUS APIDavinci_GetGOBitmapInfo(DavinciCanvas *canvas, GraphicObjectBitmapData **goBitmapInfo);

STATUS APIDavinci_SetOutputResolution(ULONG resolution);
STATUS APIDavinci_SetInputResolution(ULONG resolution);
STATUS APIDavinci_GetInputResolution(USHORT* resolution);

STATUS APIDavinci_EnableOSDOutput (LONG osdOutput, UBYTE enable);
STATUS APIDavinci_IsOSDOutputEnabled (LONG osdOutput, UBYTE * isEnabled);

USHORT APIDavinci_GetCurrentOSDHeight(void);
USHORT APIDavinci_GetCurrentOSDWidth(void);

STATUS APIDavinci_GetStillPlaneStatus(BOOLEAN *still_plane_status);
STATUS APIDavinci_ShadeRect(DavinciCanvas *canvas, LONG x, LONG y,LONG width, LONG height);
STATUS APIDavinci_GetColourDepth( COLOUR_DEPTH *colour_depth);
ULONG APIDavinci_GetOSDFormat( ULONG *osdformat);
STATUS APIDavinci_ConvertTrueColortoSystemColor(DavinciCanvas * canvas, ULONG argb, ULONG *SysColor  );
STATUS APIDavinci_OnscreenLock( USHORT timeout);
STATUS APIDavinci_OnscreenUnlock( void);
STATUS APIDavinci_ScaleAndBlitBuffer(  TAG sourcetag,TAG desttag, LONG sx, LONG sy, LONG sw, LONG sh,
                                       LONG dx, LONG dy, USHORT dw, USHORT dh);

/* API`s added for downloadable fonts */
extern STATUS APIDavinci_RegisterFont(UBYTE *name, CORE_FONT *font, UBYTE pt, UBYTE dynamic);
extern STATUS APIDavinci_UnregisterAllDynamicFonts(void);
extern STATUS APIDavinci_UnregisterFont( CORE_FONT *coreFont);
extern STATUS APIDavinci_RegisterFontEx(UBYTE *name,CORE_FONT *font,UBYTE pt,UBYTE dynamic,ULONG fontStyle,UBYTE *fontFamily);

/************************************************************************
*
* Function Name: APIDavinci_LinkFont
*
* @param: CORE_FONT: Pointer to the Core Font structure.
*
* @return: OK/ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOFONT.
*
* Description: It will link the core font to obtain the
*              reference of the font via the Create Font.
*              Currently this API is trigger by the application manager.
*
*************************************************************************/
extern STATUS APIDavinci_LinkFont(CORE_FONT *font);

/************************************************************************
*
* Function Name:     APIDavinci_UnLinkFont
*
* @param:  CORE_FONT: Pointer to the Core Font structure.
*
* @return: OK/ERR_DAVINCI_BADPARAM/ERR_DAVINCI_NOFONT.
*
* Description: It will unlink the core font, so that create font will not consider
*              this CORE FONT reference during the font object creation
*              Currently this API is trigger by the application manager.
*
*************************************************************************/
extern STATUS APIDavinci_UnLinkFont(CORE_FONT *font);

/* API's to access  Surface*/
extern STATUS APIDavinci_GetSurfaceMemory(DavinciCanvas *pCanvas, UBYTE **pSurfaceMem);
extern STATUS APIDavinci_ReleaseSurfaceMemory(DavinciCanvas *pCanvas);
extern STATUS APIDavinci_UpdateSurface(DavinciCanvas *pCanvas, LONG x, LONG y, LONG w, LONG h);

/*  API to support  pixel format on CDI platform with latest drivers.                                   *
                   The supported pixel formats are                                                                                 *
                   PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT   (0x00004000U)                                                           *
                   PIXEL_FORMAT_ARGB_8888_PACKED           (0x00000002U)   */
extern STATUS APIDavinci_SetPixelFormat(UBYTE *name, ULONG  pixelFormat );

/*This function is capable of taking multiple fontNames as input and returns the system font that matches the best from the given fonts.
  This is at present implemented for DV3 platform. For DV2 it takes the first font from the Fontlist and creates the nearest match present from the system font*/
extern STATUS APIDavinci_CreateFontEx(FONT_NAME_LIST *fontNames, ULONG fontStyle, ULONG pointSize, UBYTE charSet, DavinciFont **font);

extern STATUS APIDavinci_CreateFontV1(FontData *fontData);

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : APIDavinci_CopyPixels                                                                                             *
 *                                                                                                                                  *
 *  Description   : This function is to provide a generic  copy between Bitmap and Canvases                                         *
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Parameters    : 1> in   the Source Structure to Read                                                                            *
 *                  2> in   the Destination Structure to write                                                                      *
 *                  The structure is defined as                                                                                     *
 *                                                                                                                                  *
 *                   typedef struct davinci_blit_param                                                                              *
 *                   {                                                                                                              *
 *                       SHORT                       x;      Note-x,y,width,height represents the area to be used for update        *
 *                       SHORT                       y;                                                                             *
 *                       USHORT                      width;                                                                         *
 *                       USHORT                      height;                                                                        *
 *                       DavinciBufferType           buffer_type;                                                                   *
 *                       DavinciMemoryBuffer         memory_buffer;                                                                 *
 *                   }DavinciBlitParam;                                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

extern STATUS APIDavinci_CopyPixels(DavinciBlitParam *src, DavinciBlitParam *dst);

/* ************************************************************************ */

/* API to get graphics free memory*/
extern STATUS APIDavinci_GetFreeMemory(ULONG * free_cmm);
/* API to get graphics total memory*/
extern STATUS APIDavinci_GetTotalMemory(ULONG * total_cmm);
/* API to get graphics unfragmented memory*/
extern STATUS APIDavinci_GetUnfragMemory(ULONG *unfrag_memory);
/************************************************************************************************************************************
 *  Function Name : APIDavinci_GetImageInfo                                                                                        *
 *  Description   : This API is used to get the image info from given image data                                                    *
 *  Parameters    :                                                                                                                 *
 *                  @imageData(Input)                                                                                               *
 *                                                                                                                                  *
 *                  @imageDataLen(Input) - Length of image data                                                                     *
 *                                                                                                                                  *
 *                  @imageInfo(output) - Contains image information(imagetype, width, height...)
 *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 ************************************************************************************************************************************/
extern STATUS APIDavinci_GetImageInfo(UBYTE *imageData, LONG imageDataLen, DavinciImageInfo *imageInfo);

/************************************************************************************************************************************
 *  Function Name : APIDavinci_CreatePlane
 *  Description   : This API creates plane,called from appMgr
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeParams(Input)   - planeParams: properties of plane
 *                  @planeID - Pointer which contains plane id on success.
 *  Returns       : Returns appropriate Davinci Error Code

 ************************************************************************************************************************************/
extern STATUS APIDavinci_CreatePlane(DavinciPlaneParams *planeParams, void **planeID);

/*
 *  Function Name : APIDavinci_DestroyPlane
 *  Description   : This API is used to Destroy plane,called from appMgr
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)   - of the plane
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_DestroyPlane(void *planeID);

/*
 *  Function Name : APIDavinci_SetVisibility
 *  Description   : This API is used to hide/unhide the plane,called from appMgr
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @visibility(Input) -  visibility:TRUE to show plane
 *                                                   FALSE to hide plane
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_SetVisibility(void *planeID, BOOLEAN visibility);

/*
 *  Function Name : APIDavinci_SetZOrder
 *  Description   : This API is used to change the Zorder of a plane.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @zOrder(Input) -  new Zorder
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_SetZOrder(void *planeID, LONG zOrder);

/*
 *  Function Name : APIDavinci_SetPosition
 *  Description   : This API is used to change the position of a plane.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @ x, y(Input) -  new position coordinate
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_SetPosition(void *planeID, SHORT x, SHORT y);

/*
 *  Function Name : APIDavinci_BringToFront
 *  Description   : This API is used to move the plane to front of existing planes.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @newZOrder (output) - The modified zorder of the plane after movement.
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_BringToFront(void *planeID, LONG *newZOrder);

/*
 *  Function Name : APIDavinci_SendToBack
 *  Description   : This API is used to move the plane to back of existing planes.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @newZOrder (output) - The modified zorder of the plane after movement.
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_SendToBack(void *planeID, LONG *newZOrder);


/*
 *  Function Name : APIDavinci_SetGlobalAlpha
 *  Description   : This API is used to change the global alpha of a plane.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @ globalAlpha(Input) - new globalAlpha
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_SetGlobalAlpha(void *planeID, UBYTE  globalAlpha);

/*
 *  Function Name : APIDavinci_SetPlaneColor
 *  Description   : This API is used to change the color of a color plane.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @zOrder(Input) -  new Zorder
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_SetPlaneColor(void *planeID, ULONG color);


/*
 *  Function Name : APIDavinci_makePlaneFreezable
 *  Description   : This API is used to create double buffer to a plane so that it can be freezed.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *                  @enable : enable/disable freezability
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_MakePlaneFreezable(void *planeID, BOOLEAN enable);

/*
 *  Function Name : APIDavinci_UnFreezePlane
 *  Description   : API to un-freeze already freezed plane. Plane remains unaffected if its not in freeze state.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_UnFreezePlane(void *planeID);

/*
 *  Function Name : APIDavinci_FreezePlane
 *  Description   : API to freeze the plane not in freeze state.Plane remains unaffected if its in freeze state.
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)    - of the plane
 *
 *  Returns       : Returns appropriate Davinci Error Code

 */
extern STATUS APIDavinci_FreezePlane(void *planeID);
/*
 *  Function Name : APIDavinci_GetPlaneParameters
 *  Description   : This API gives dimensions,input window and output window properties of  plane
 *  Parameters    :                                                                                                                                                                  *
 *                  @planeID(Input)         - of the plane
 *                  @outPlaneParams(output) - contains dimension,input window and output window properties of  plane
 *  Returns       : Returns appropriate Davinci Error Code

 */
STATUS APIDavinci_GetPlaneParameters(void *planeID, DavinciPlaneParams *outPlaneParams);


/*
 *  Function Name : APIDavinci_GetOnScreenPlaneID
 *  Description   : API to get ID of Onscreen Plane. NULL is teturned in HDI platform or if the onscreen plane does not exist.
 *  Parameters    : @planeID(__in__out__): Pointer to hold the plane id.
 *  Returns       : Returns appropriate Davinci Error Code

 */
STATUS APIDavinci_GetOnScreenPlaneID(void **planeID);

/************************************************************************************************************************************
 * To set the text attributes to a canvas.
 *
 * @param   textAttributes   - text styles to be set to a canvas.
 * @return  STATUS  - Status of the operation.
 *
 ************************************************************************************************************************************/
extern STATUS APIDavinci_SetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes);
extern STATUS APIDavinci_GetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes);

STATUS APIDavinci_BeginBatchBlit(void);
STATUS APIDavinci_EndBatchBlit(void);
STATUS APIDavinci_GetFontStringWidth( DavinciFont *font, UBYTE *string, USHORT *stringWidth);
STATUS APIDavinci_CopyToStillplane(DavinciCanvas *canvas, LONG sX, LONG sY, LONG sW, LONG sH, LONG dX, LONG dY, LONG dW, LONG dH, LONG globalAlpha, LONG blitMode);
STATUS APIDavinci_SetStillPlaneZOrder(STILLPLANE_ZORDER zOrder);
STATUS APIDavinci_ApplyFontStyle( DavinciFont *font, FontFormatProperties *fontFormatProperties);
void APIDavinci_EnableGraphicsProfiling(void);
void APIDavinci_DisableGraphicsProfiling(void);
void APIDavinci_PrintGraphicsProfilingData(void);
void APIDavinci_ClearGraphicsProfilingData(void);
BOOLEAN APIDavinci_IsProfilingSupported(void);
/*******************************************************************************
 *  Function Name : APIDavinci_GetGraphicsMemory                                                               *
 *                                                                                                                                       *
 *  Description      : This API shall be used to get the start address of the  netfront partition from*
 *                           contig mem.                                                                                           *
 *  Parameters    :                                                                                                                *
 *                       @memClientID(Input)     -This enum value will indicate the specific client.       *
 *                       @pGraphicsMem(Output) -Pointer containing the start address of the netfront  *
 *                                 partition from contig mem.In case if  allocation fails or if the size is not *
 *                                 defined by the  project it will be returned as NULL and the STATUS will  *
 *                                 be not ok.                                                                                        *
 *                                                                                                                                       *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/
STATUS APIDavinci_GetGraphicsMemory(DavinciGraphicsMemoryClient memClientID,
                                    DavinciGraphicsMemory* pGraphicsMem);


/*
 *  Function Name : APIDavinci_InvalidateOSD
 *  Description   : Invalidate the OSD screen ie make full screen refresh forcibily
 *  Parameters    : void                                                                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code
 */
extern STATUS APIDavinci_InvalidateOSD(void);
extern STATUS APIDavinci_DecodeImageOnClientBuffer(DavinciImageData *imageParams);
extern STATUS APIDavinci_GetGlobalPaletteIndexForColor(ULONG argb, ULONG *paletteIndex);
extern STATUS APIDavinci_SetSDOutputArea(USHORT x, USHORT y, USHORT width, USHORT height);
extern STATUS APIDavinci_SetSDSafeAreaPercentage(USHORT sdSafeAreaPercentage);
extern STATUS APIDavinci_GetSDSafeAreaPercentage(USHORT *sdSafeAreaPercentage);
extern STATUS APIDavinci_SetHDSafeAreaPercentage(USHORT hdSafeAreaPercentage);
extern STATUS APIDavinci_GetHDSafeAreaPercentage(USHORT *hdSafeAreaPercentage);
extern STATUS APIDavinci_CreateCachedCanvasFromImageDataEx(DavinciCacheImageData *cacheImageData);
extern STATUS APIDavinci_PurgeCanavsCacheEx(DavinciCacheImageList *cacheImageList);
extern STATUS APIDavinci_GetCachedCanvas(CachedCanvasIdentifier *attributes, DavinciCanvas **returnResult);
STATUS APIDavinci_SetFingerprintSafeArea(FingerprintSafeArea *safeArea) ;
STATUS APIDavinci_GetFontID(DavinciFont *fontReference, LONG* fontID);
STATUS APIDavinci_GetMultiFontStringDimension( DavinciMultifontInfo* multifontInfo, UBYTE *string, LONG *width, LONG *height);
STATUS APIDavinci_SetUnicodeRange(DavinciCanvas *canvas, DavinciFontUnicodeRangeInfo* unicodeRangeInfo);
STATUS APIDavinci_BlitData(DavinciBlitDataParams *src,DavinciCanvas *dst,DavinciRect *dstOpArea,ULONG blitParam,ULONG blitMode);
STATUS APIDavinci_CaptureOSD(UBYTE *fileName, USHORT x, USHORT y, USHORT width, USHORT height);
STATUS APIDavinci_CompareImage(UBYTE *fileName, USHORT x, USHORT y, USHORT width, USHORT height, USHORT tolerance, BOOLEAN *compareStatus);
STATUS APIDavinci_HDOSDFlip(UBYTE enable);


#ifdef __cplusplus
}
#endif  /* __cplusplus */

#endif /* __API_DVCI_H__ */


