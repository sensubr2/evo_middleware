/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 3 - - 2 0 0 4  N D S   L t d

  Project:			DaVinci III
  Component:		Public C API Header for Davinci
  CVS Module		newdavinci

  $Id: daVinciAPI.h,v 1.32 2005/10/12 07:39:59 dykes Exp $

*************************************************************************** */

#ifndef __davinciAPI_h__
#define __davinciAPI_h__

/* ************************************************************************ */

#ifdef ENABLE_LEGACY_ANDROID
#include "graphics_android_if.h" /* FIXME: DO NOT INCLUDE THIS HEADERFILE HERE */
#endif /*ENABLE_LEGACY_ANDROID*/

#ifdef __cplusplus
extern "C"
{
#endif

/* function in and out parameters prefix */
#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif
/* This file provides datatypes which are common for both dv2 and dv3 */
#include "davinciapi_type.h"
/* ************************************************************************ */

#define ERR_DAVINCI_OK							(0x00000)
#define ERR_DAVINCI_FAILED						(0x0FFFF)

#define ERR_DAVINCI								(0x01000)
#define ERR_DAVINCI_NOMEM						(ERR_DAVINCI + 0x0001)
#define ERR_DAVINCI_BADPARAM					(ERR_DAVINCI + 0x0002)
#define ERR_DAVINCI_BADDRIVER					(ERR_DAVINCI + 0x0003)
#define ERR_DAVINCI_SCREENSIZE					(ERR_DAVINCI + 0x0004)
#define ERR_DAVINCI_NOFONT						(ERR_DAVINCI + 0x0005)
#define ERR_DAVINCI_IMAGE_DECODE				(ERR_DAVINCI + 0x0006)
#define ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED	(ERR_DAVINCI + 0x0007)
#define ERR_DAVINCI_BLIT_SOURCE_SIZE_ERROR		(ERR_DAVINCI + 0x0008)
#define ERR_DAVINCI_BLIT_SCALING_NOT_SUPPORTED	(ERR_DAVINCI + 0x0009)
#define ERR_DAVINCI_UNIMPLEMENTED				(ERR_DAVINCI + 0x000A)
#define ERR_DAVINCI_READPOINTER_ALLREADY_SET	(ERR_DAVINCI + 0x000B)
#define ERR_DAVINCI_NOT_EXCLUSIVE				(ERR_DAVINCI + 0x000C)
#define ERR_DAVINCI_NO_ACTION					(ERR_DAVINCI + 0x000D)
#define ERR_DAVINCI_BLOCKED_BY_EXCLUSIVE_APP	(ERR_DAVINCI + 0x000E)
#define ERR_DAVINCI_BAD_LAYER_CELL_SIZE			(ERR_DAVINCI + 0x000F)
#define ERR_DAVINCI_BAD_LAYER_SEQUENCE			(ERR_DAVINCI + 0x0010)
#define ERR_DAVINCI_BAD_WINDOW_HANDLE			(ERR_DAVINCI + 0x0011)
#define ERR_DAVINCI_GLYPH_TOO_BIG				(ERR_DAVINCI + 0x0012)
#define ERR_DAVINCI_NOT_SUPPORTED				(ERR_DAVINCI + 0x0013)
#define ERR_DAVINCI_BUSY						(ERR_DAVINCI + 0x0014)
#define ERR_DAVINCI_NOACCESS					(ERR_DAVINCI + 0x0015)
#define ERR_DAVINCI_TOO_MANY_WINDOWS			(ERR_DAVINCI + 0x0016)
#define ERR_DAVINCI_IS_PAINTING					(ERR_DAVINCI + 0x0017)
#define ERR_DAVINCI_ILLEGAL_POSITION			(ERR_DAVINCI + 0x0018)
#define ERR_DAVINCI_ILLEGAL_SIZE				(ERR_DAVINCI + 0x0019)
#define ERR_DAVINCI_ILLEGAL_RESIZE				(ERR_DAVINCI + 0x001A)
#define ERR_DAVINCI_WINDOW_AS_SOURCE_ILLEGAL	(ERR_DAVINCI + 0x001B)
#define ERR_DAVINCI_TOO_MANY_CLIENTS	        (ERR_DAVINCI + 0x001C)
#define ERR_DAVINCI_GLYPH_NOT_FOUND             (ERR_DAVINCI + 0x001D)
#define ERR_DAVINCI_CMM_LOCK_FAILED             (ERR_DAVINCI + 0x001E)
#define ERR_DAVINCI_SYSTEM_ERROR                (ERR_DAVINCI + 0x001F)
#define ERR_DAVINCI_NOMEM_CMM                   (ERR_DAVINCI + 0x0020)
#define ERR_DAVINCI_NULLPTR                     (ERR_DAVINCI + 0x0021)
#define ERR_DAVINCI_INVALID_PIXEL_FORMAT        (ERR_DAVINCI + 0x0022)
#define ERR_DAVINCI_BLIT_FAILED                 (ERR_DAVINCI + 0x0023)
#define ERR_DAVINCI_PLANE_DRIVER_NOT_UNIQUE   (ERR_DAVINCI + 0x0024)
#define ERR_DAVINCI_ILLEGAL_STATE   (ERR_DAVINCI + 0x0025)

/* ************************************************************************* */

#define TEXTMODE_TRANSPARENT	(0)
#define TEXTMODE_OPAQUE			(1)
#define TEXT_MODE_NO_BLEND      (2)

/* ************************************************************************ */

#define LAYER_NO_TRANSFORM				(0)
#define LAYER_ROT90_TRANSFORM			(1)
#define LAYER_ROT180_TRANSFORM			(2)
#define LAYER_ROT270_TRANSFORM			(3)
#define LAYER_MIRROR_TRANSFORM			(4)
#define LAYER_MIRROR_ROT90_TRANSFORM	(5)
#define LAYER_MIRROR_ROT180_TRANSFORM	(6)
#define LAYER_MIRROR_ROT270_TRANSFORM	(7)

/* ************************************************************************ */
#define BLITMODE_IGNORE_TRANSPERENT (0)    /* We did not have any defined mode before, corresponding to WRITEIMAGELINEMODE_COPY_NON_TRANSP */
#define BLITMODE_SRC_NO_TRANSLATE	(1)
#define BLITMODE_HAS_BACKGROUND		(2)
#define BLITMODE_NO_TRANSPARENT		(4)
#define BLITMODE_SRC_NO_CLIP		(8)
#define BLITMODE_MASK				(16)
#define BLITMODE_TRANSPARENT_BLEND  (32)
#define BLITMODE_DECODER_DEFAULT    (64)  /* changed from #define  BLITMODE_DECODER_DEFAULT    (0) as 0 has predefined meaning in DV3*/
#define BLITMODE_ADJUST_ALPHA       (128)
#define BLITMODE_COPY_MULTIPLES     (256)

/* ************************************************************************ */

#define FONTSTYLE_PLAIN				(0x00000000)
#define FONTSTYLE_BOLD				(0x00000001)
#define FONTSTYLE_ITALIC			(0x00000002)
#define FONTSTYLE_SHADOW			(0x00000004)
#define FONTSTYLE_UNDERLINE			(0x00000008)
#define FONTSTYLE_STRIKE			(0x00000010)
/* The follwoing font styles(related to edge effects) are mutual exclusive,
* one edge style can not be combined with other font edge style
* example: FONTSTYLE_OUTLINE | FONTSTYLE_ITALIC -> correct
*          FONTSTYLE_OUTLINE | FONTSTYLE_EMBOSSED -> wrong
*/
#define FONTSTYLE_OUTLINE			(0x00000020)
#define FONTSTYLE_EMBOSSED			(0x00000040)
#define FONTSTYLE_ENGRAVED			(0x00000080)
#define FONTSTYLE_DROP_SHADOW_LEFT	(0x00000100)
#define FONTSTYLE_DROP_SHADOW_RIGHT	(0x00000200)
#define FONTSTYLE_BORDERED      (0x00000400)

#define FONTSTYLE_UNUSED_MASK		(0xFFFFFFE0)
#define FONT_DEFAULT_ITALIC_TILT_ANGLE 12
/* ************************************************************************ */

#define DAVINCI_FEATURE_LEGACY_PNG_TRANSPARENCY         0x00000001
#define DAVINCI_FEATURE_LEGACY_COLOR_MATCHING           0x00000002
/* Added for backward compatibility of PNG transparency handling in HTML applications */
#define DAVINCI_FEATURE_HTMLENGINE_PNG_TRANSPARENCY     0x00000003
#define DAVINCI_FEATURE_DEFAULT_MODE                    0x00000000

/* ************************************************************************ */

#define ANTIALIASING_NONE            0x0000
#define ANTIALIASING_NORMAL          0x0001
#define ANTIALIASING_ENHANCED        0x0002     /* only in ARGB32 mode */
#define ANTIALIASING_ENHANCED_BLEND  0x0003     /* only in ARGB32 mode */

typedef enum{
    GLYPH_ANTIALIASING_NONE,
    GLYPH_ANTIALIASING_SINOTYPE
}GLYPH_ANTIALIASING_MODE;

/* ************************************************************************ */

#define BYTES_PER_PIXEL_CLUT8       (1)
#define BYTES_PER_PIXEL_ARGB32      (4)
#define BYTES_PER_PIXEL_ABGR4444    (2)
#define DAVINCI_MAX_PIXEL_FORMAT    (20)
#define BYTES_PER_PIXEL_ARGB1555    (2)
#define BYTES_PER_PIXEL_RGB565      (2)
#define BYTES_PER_PIXEL_ARGB4444    (2)
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
#define BYTES_PER_PIXEL_RGBA4444    (2)
#endif
#define BYTES_PER_PIXEL_AYUV        (4)
/* *********************************************************************** */

/* The defines are generic for Graphics and Application which are independent of the Hdi or cdi driver defines*/
#define DAVINCI_PIXEL_FORMAT_CLUT8              (0x00000001)
#define DAVINCI_PIXEL_FORMAT_ARGB32_PACKED      (0x00000002)
#define DAVINCI_PIXEL_FORMAT_AYUV               (0x00000003)
#define DAVINCI_PIXEL_FORMAT_AYCbCr             (0x00000004)
#define DAVINCI_PIXEL_FORMAT_Y4UV2_PLANAR       (0x00000005)
#define DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED    (0x00000006)
#define DAVINCI_PIXEL_FORMAT_RGB565_PACKED      (0x00000007)
#define DAVINCI_PIXEL_FORMAT_CbYCrY             (0x00000008)
#define DAVINCI_PIXEL_FORMAT_YUV                (0x00000009)
#define DAVINCI_PIXEL_FORMAT_RGB                (0x0000000A)
#define DAVINCI_PIXEL_FORMAT_YCbCr              (0x0000000B)
#define DAVINCI_PIXEL_FORMAT_YUV420_MB          (0x0000000C)
#define DAVINCI_PIXEL_FORMAT_YUV422_MB          (0x0000000D)
#define DAVINCI_PIXEL_FORMAT_BGR888                     (0x0000000E)
#define DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT   (0x0000000F)
#define DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED_PREMULT   (0x00000010)
#define DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED	(0x00000011)
#define DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED    (0x00000012)
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
#define DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED    (0x00000013)    /*SCTV-ZoranPANADIC*/
#endif
#define DAVINCI_ALPHA_BLEND_SRC_OVER    (0x00000001)
#define DAVINCI_ALPHA_BLEND_SRC_IN      (0x00000002)
#define DAVINCI_ALPHA_BLEND_SRC_OUT     (0x00000004)
#define DAVINCI_ALPHA_BLEND_DST_OVER    (0x00000008)
#define DAVINCI_ALPHA_BLEND_DST_IN      (0x00000010)
#define DAVINCI_ALPHA_BLEND_DST_OUT     (0x00000020)

#define DAVINCI_CDI_BLENDING_RULES      (6)


#define GRAPHICS_RESOLUTION_SD_NTSC     (0x00000001)
#define GRAPHICS_RESOLUTION_SD_PAL      (0x00000002)
#define GRAPHICS_RESOLUTION_HD_720p     (0x00000004)
#define GRAPHICS_RESOLUTION_HD_1080i    (0x00000008)
#define GRAPHICS_RESOLUTION_HD_ULTRAP   (0x00000010)

#define VIDEO_HORIZONTAL_RESOLUTION_720   (720)
#define VIDEO_HORIZONTAL_RESOLUTION_640   (640)
#define VIDEO_HORIZONTAL_RESOLUTION_1280  (1280)
#define VIDEO_HORIZONTAL_RESOLUTION_1920  (1920)

#define VIDEO_VERTICAL_RESOLUTION_480     (480)
#define VIDEO_VERTICAL_RESOLUTION_576     (576)
#define VIDEO_VERTICAL_RESOLUTION_720     (720)
#define VIDEO_VERTICAL_RESOLUTION_1080    (1080)

#if !defined __int8_t_defined && !defined __BIT_TYPES_DEFINED__ && !defined ENABLE_LEGACY_ANDROID
typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;
#endif

#if !defined UNSIGNED_TYPES_DEFINED && !defined ENABLE_LEGACY_ANDROID && !defined _STDINT_H
#define UNSIGNED_TYPES_DEFINED
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
#endif


typedef void *hDavinciCanvas;
typedef void *hDavinciFont;
typedef void *hDavinciFontFile;
typedef void *hDavinciWindow;
typedef void *hDavinciLayer;
typedef void *hDavinciTiledLayer;
typedef void *hDavinciFontList;
typedef void *hDavinciBlitParam;
typedef void *hDavinciAsyncImageDecodeData;
typedef uint8_t davinci_PixelFormat;
typedef uint8_t davinci_AlphaBlendRule;
typedef void *hDavinciImageDataParam;
typedef void *hDavinciCacheImageData;
typedef void *hDavinciCacheImageList;
typedef void *hDavinciMultifontInfo;

typedef void *hDavinciBlitDataParams;
typedef void *hCachedCanvasIdentifier;
typedef void *hFontNameList;


typedef struct tagDaVinciFontMetrics
{
	uint32_t	flags;
	uint32_t	pointSize;
	uint32_t	ascent;
	uint32_t	descent;
	uint32_t	leading;
} DaVinciFontMetrics;

/* 8-bit PNG Decoding*/
#define     DAVINCI_USE_IMAGE_PALETTE       (0)
#define     DAVINCI_USE_SYSTEM_PALETTE      (1)


/* ***************************************************************************

  Windows : Generic

*************************************************************************** */

/**
 * Basically a unique ID that identifies the "caller"
 */
typedef unsigned int WINDOW_MANAGER_CLIENT_ID;

#define	EXCLUSIVE_WINDOW_HANDLE		((hDavinciWindow)(0))

#define	DEFAULT_WINDOW_MANAGER_CLIENT_ID		(1)


/* ***************************************************************************

  Events : Generic

*************************************************************************** */

typedef struct tagDaVinciEvent
{
	hDavinciWindow	window;
	uint16_t		eventClass;
	uint16_t		eventAction;
	uint32_t		timeStamp;	/* filled in on construction (maybe),
								   if 0 then filled when queried */
	uint32_t		param1;		/* key code */
	uint32_t		param2;		/* For Key events, top 8 bits are DAVINCI_UITYPE_xxx, next 8 bits are the device index,
								   next bit is set for cooked mode */
} DaVinciEvent;

#define EVENT_DAVINCI_CLASS_KEY		(0x0001)
#define EVENT_DAVINCI_CLASS_WINDOW	(0x0002)

#define	EVENT_DAVINCI_ACTION_ON		(0x0001)	/* param1 == KEYCODE,
												   param2 == 0 or ascii */
#define	EVENT_DAVINCI_ACTION_OFF	(0x0002)	/* param1 == KEYCODE,
												   param2 == 0 or ascii */
#define EVENT_DAVINCI_ACTION_PAINT	(0x0003)
#define EVENT_DAVINCI_ACTION_FOCUS	(0x0004)
#define EVENT_DAVINCI_ACTION_BLUR	(0x0005)
#define EVENT_DAVINCI_ACTION_CREATE (0x0006)
#define EVENT_DAVINCI_ACTION_DESTROY (0x007)

typedef int32_t (*DaVinciEventHandler)(WINDOW_MANAGER_CLIENT_ID id,
                                       DaVinciEvent *event);

/* ***************************************************************************

  UI

*************************************************************************** */

#define DAVINCI_UITYPE_UNKNOWN		(0)
#define DAVINCI_UITYPE_FRONT_PANEL	(1)
#define DAVINCI_UITYPE_RCH			(2)
#define DAVINCI_UITYPE_KEYBOARD		(3)

extern int32_t daVinci3_SendKeyEvent(uint8_t type, uint8_t key_index, BOOLEAN is_cooked, BOOLEAN is_down, uint16_t code);

/* ******************************************************************************

   daVinci Personality : Affects daVinci CDI implementation, must be called first

******************************************************************************* */

/* daVinci CDI knows that these indexes also match surface names
 * (IE stillplane must be /dev/nds/surface0 etc) */

#define DAVINCI_PERSONALITY_INDEX_STILL		(0x00000000)
#define DAVINCI_PERSONALITY_INDEX_VIDEO		(0x00000001)
#define DAVINCI_PERSONALITY_INDEX_OSD1		(0x00000002)
#define DAVINCI_PERSONALITY_INDEX_OSD2		(0x00000003)

#define DAVINCI_PERSONALITY_FLAG_NO_SCREEN_FLIP			(0x00000001)
#define DAVINCI_PERSONALITY_FLAG_COPY_FOR_SCREEN_FLIP	(0x00000002)

typedef struct
{
    int32_t surfaceId; /* or -1 for "no access allowed" */
	void    (*pfUpdated)(void *data, int size);
	/* If we don't have surface access, we may still have the info below */
	int32_t (*pfGetSurface)(uint32_t *pPixelFormat, uint32_t *pCaps, void **pPixels, int32_t *pStride);
	int32_t (*pfSetPalette)(uint8_t firstColor, uint8_t lastColor, uint8_t *alpha, uint8_t *red, uint8_t *green, uint8_t *blue);
	int32_t (*pfGetIOWindows)(int32_t *pinX, int32_t *pinY, int32_t *pinW, int32_t *pinH, int32_t *poutX, int32_t *poutY, int32_t *poutW, int32_t *poutH);
	int32_t (*pfSetIOWindows)(int32_t inx,   int32_t iny,   int32_t inw,   int32_t inh,   int32_t outx,   int32_t outy,   int32_t outw,   int32_t outh);
	int32_t (*pfGetMixWeight)(uint8_t *pres);
	int32_t (*pfSetMixWeight)(uint8_t weight);
} DaVinciSurfacePersonality;

typedef struct
{
	uint32_t	flags;
	/* Denc/Blender control */
	int			denc_id; /* or -1 for none. If we can't access denc, must have denc info callback */
	int			blender_id;	/* or -1 for none. If we can't access blender, each surface must have get/set enable status callback */
	int32_t 	(*pfDencInfo)(int32_t *pScreenWidth, int32_t *pScreenHeight);
	int32_t 	(*pfGetEnable)(int pf_index, BOOLEAN *pres);
	int32_t 	(*pfSetEnable)(int pf_index, BOOLEAN on_or_off);
    int32_t     (*pfDecodeIFrame)(int32_t x, int32_t y, void *data, uint32_t len);
	/* Input devices */
	char		**inputDeviceList;	/* Null terminated list of devices we use for key input */
	void		**reserved;			/* Coming soon to a davinci near you! UserInput abstraction */
	/* And four surfaces */
	DaVinciSurfacePersonality	surfaces[4];
} DaVinciPersonality;

extern int32_t daVinci3_DescribePersonality(DaVinciPersonality *p);

/* ***************************************************************************

  System Level :

*************************************************************************** */

extern int32_t daVinci3_ConnectApplication(WINDOW_MANAGER_CLIENT_ID *pID);
extern int32_t daVinci3_DisconnectApplication(WINDOW_MANAGER_CLIENT_ID id);

extern int32_t daVinci3_ControlFeatures(WINDOW_MANAGER_CLIENT_ID clientID,
                                        uint32_t featuresMask);

/* ***************************************************************************

  Font Registration

*************************************************************************** */

extern int32_t daVinci3_RegisterFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                     uint16_t *fontName,
                                     uint16_t *fontFamily,
                                     void *fontData, uint32_t fontDataLen,
                                     int32_t isFlashFileData,
                                     hDavinciFontFile *pReference,
                                     uint8_t  char_set,
                                     uint32_t font_type,
                                     uint32_t fontStyle);

extern int32_t daVinci3_UnregisterFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                       hDavinciFontFile reference);

/* ***************************************************************************

  2D Graphics / Window Manager : Exclusive Mode

*************************************************************************** */

extern int32_t daVinci3_GetExclusiveMode(WINDOW_MANAGER_CLIENT_ID clientID);

extern int32_t daVinci3_ReleaseExclusiveMode(WINDOW_MANAGER_CLIENT_ID clientID);

extern int32_t daVinci3_ScreenFlip(WINDOW_MANAGER_CLIENT_ID clientID);

extern int32_t daVinci3_CheckExclusiveMode(WINDOW_MANAGER_CLIENT_ID clientID);

/* ***************************************************************************

  2D Graphics : Palette

*************************************************************************** */

extern int32_t daVinci3_ResetPalette(WINDOW_MANAGER_CLIENT_ID clientID);

extern int32_t daVinci3_SetPaletteRange(WINDOW_MANAGER_CLIENT_ID clientID,
                                        int32_t firstIndex,
                                        int32_t lastIndex,
                                        uint32_t *argbs);

extern int32_t daVinci3_RemapCanvas( WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas,
                                     uint32_t numEntries, uint32_t *table );
/* ***************************************************************************

  2D Graphics : Canvas Creation and Control

*************************************************************************** */

extern int32_t daVinci3_CreateCanvas(WINDOW_MANAGER_CLIENT_ID clientID,
                                     char *driverType,
                                     int32_t x, int32_t y,
                                     int32_t width, int32_t height,
                                     hDavinciCanvas *returnResult);

extern int32_t daVinci3_DestroyCanvas(WINDOW_MANAGER_CLIENT_ID clientID,
                                      hDavinciCanvas *canvas);

extern int32_t daVinci3_CloneCanvas(WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas source,
                                    hDavinciCanvas *returnResult);

extern int32_t daVinci3_Sync(WINDOW_MANAGER_CLIENT_ID clientID,
                             hDavinciCanvas canvas);

extern int32_t daVinci3_GetCanvasDriverName
                            (WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas hcanvas,
                            uint8_t **driverName);

extern int32_t daVinci3_GetCanvasType(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas, UBYTE** canvasType);

extern int32_t daVinci3_GetCanvasName(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas, UBYTE** canvasName);

extern int32_t daVinci3_GetCanvasPosition(WINDOW_MANAGER_CLIENT_ID clientID,
                                       hDavinciCanvas canvas, int32_t *xcoord, int32_t *ycoord );

#ifdef FEATURE_OVERLAY_APP
int32_t daVinci3_RePositionVirtualArea(WINDOW_MANAGER_CLIENT_ID clientID,USHORT x,USHORT y);
#endif


extern int32_t daVinci3_SetSDOutputArea(WINDOW_MANAGER_CLIENT_ID clientID,
                                                                              uint16_t  x, uint16_t y, uint16_t width, uint16_t height);
extern int32_t daVinci3_SetSDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t sdSafeAreaPercentage);
extern int32_t daVinci3_GetSDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t *sdSafeAreaPercentage);
extern int32_t daVinci3_SetHDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t  hdSafeAreaPercentage);
extern int32_t daVinci3_GetHDSafeAreaPercentage(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t *hdSafeAreaPercentage);

/* ***************************************************************************

  2D Graphics : Images

*************************************************************************** */

extern int32_t daVinci3_CreateCanvasFromImageData(WINDOW_MANAGER_CLIENT_ID ID,
                                                  char *driverName,
                                                  uint8_t *imageData,
                                                  int32_t imageDataLen,
                                                  hDavinciCanvas *canvas);

extern int32_t daVinci3_CreateCanvasFromImageDataWithPaletteInfo(WINDOW_MANAGER_CLIENT_ID clientID,
                                           char *driverName,
                                           uint8_t *imageData,
                                           int32_t imageDataLen,
                                           uint8_t palleteSource,
                                           hDavinciCanvas *returnResult);


extern int32_t daVinci3_CreateCanvasFromImageDataEx(WINDOW_MANAGER_CLIENT_ID clientID,
                                           char *driverName, uint8_t *imageData,int32_t imageDataLen,
                                           int32_t canvasWidth,int32_t canvasHeight,
                                           hDavinciCanvas *returnResult);


extern int32_t daVinci3_CreateCachedCanvasFromImageData(
                    WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCacheImageData cacheImageData);

extern int32_t daVinci3_GetCachedCanvas(WINDOW_MANAGER_CLIENT_ID clientID,
										hCachedCanvasIdentifier attributes,
										hDavinciCanvas *returnResult);


extern int32_t daVinci3_PurgeCanvasCache(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCacheImageList cacheImageList);
extern int32_t daVinci3_PurgeAllCanvasCache(WINDOW_MANAGER_CLIENT_ID clientID);

extern int32_t daVinci3_CreateCachedCanvasFromImageDataWithPaletteInfo(
                    WINDOW_MANAGER_CLIENT_ID clientID,
                    char *driverName,
                    uint8_t *imageData,
                    int32_t imageDataLen,
                    uint32_t cachePartitionID,
                    uint32_t cacheID,
                    uint32_t cachePriority,
                    uint8_t palleteSource,
                    hDavinciCanvas *returnResult);


extern int32_t daVinci3_DrawImage(WINDOW_MANAGER_CLIENT_ID clientID,
                                  hDavinciCanvas canvas, uint8_t *data,
                                  int32_t len, int32_t x, int32_t y,
                                  int32_t w, int32_t h, uint32_t mode);

extern int32_t daVinci3_GetImageSize(WINDOW_MANAGER_CLIENT_ID clientID,
                                     uint8_t *data, int32_t len,
                                     int32_t *w, int32_t *h);


/*****************************************************************************

  2D Graphics : Async Decoding of Image on canvas

*************************************************************************** */
extern int32_t daVinci3_AsyncImageDecodeOnCanvas(
                                WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciAsyncImageDecodeData imageRequestData,
                                uint32_t *requestID);

extern int32_t daVinci3_AsyncImageDecodeCancel(
                                              WINDOW_MANAGER_CLIENT_ID clientID,
                                              uint32_t requestId);

/*****************************************************************************

  2D Graphics : Font Creation and Control

*************************************************************************** */

extern int32_t daVinci3_CreateFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                   uint16_t *name, uint32_t pointSize,
                                   hDavinciFont *returnResult);

extern int32_t daVinci3_DestroyFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont *font);

extern int32_t daVinci3_ModifyFontStyle(WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciFont font, int32_t stylesToAdd,
                                        int32_t stylesToRemove, uint32_t newPointSize);

extern int32_t daVinci3_FillFontMetrics(WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciFont font, DaVinciFontMetrics *metrics);

/* ***************************************************************************

  2D Graphics : Properties

*************************************************************************** */

extern int32_t daVinci3_EnableTextAliasing(WINDOW_MANAGER_CLIENT_ID clientID,
                                           hDavinciCanvas canvas, BOOLEAN enable);

extern int32_t daVinci3_SetTextAliasingMode(WINDOW_MANAGER_CLIENT_ID clientID,
											hDavinciCanvas canvas, uint32_t mode);

extern int32_t daVinci3_SetTextMode(WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint32_t mode);

extern int32_t daVinci3_GetTextMode(WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint32_t *returnResult);

extern int32_t daVinci3_SetLineWidth(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas, int32_t width);

extern int32_t daVinci3_GetLineWidth(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas, int32_t *returnResult);

extern int32_t daVinci3_SetGraphicColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciCanvas canvas, uint32_t argb);

extern int32_t daVinci3_GetGraphicColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciCanvas canvas, uint32_t *returnResult);

extern int32_t daVinci3_SetBrushColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                          hDavinciCanvas canvas, uint32_t argb);

extern int32_t daVinci3_GetBrushColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                          hDavinciCanvas canvas, uint32_t *returnResult);

extern int32_t daVinci3_SetTextColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                         hDavinciCanvas canvas, uint32_t argb);

extern int32_t daVinci3_GetTextColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                         hDavinciCanvas canvas, uint32_t *returnResult);

extern int32_t daVinci3_SetTextBackColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                             hDavinciCanvas canvas, uint32_t argb);

extern int32_t daVinci3_GetTextBackColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                             hDavinciCanvas canvas, uint32_t *returnResult);

extern int32_t daVinci3_SetTextShadowColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciCanvas canvas, uint32_t argb);

extern int32_t daVinci3_GetTextShadowColorARGB(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciCanvas canvas, uint32_t *returnResult);

extern int32_t daVinci3_SetXORMode(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciCanvas canvas, uint32_t argb);

extern int32_t daVinci3_UnsetXORMode(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas);
extern int32_t daVinci3_GetOSDFormat(  WINDOW_MANAGER_CLIENT_ID clientID,uint32_t *OSD_Format);
extern int32_t daVinci3_OnscreenLock(WINDOW_MANAGER_CLIENT_ID clientID,uint16_t timeout);
extern int32_t daVinci3_OnscreenUnlock(  WINDOW_MANAGER_CLIENT_ID clientID);
extern int32_t daVinci3_DynamicMemConfig (BOOLEAN initScratchMemory);
extern int32_t daVinci3_ReleaseDynamicCMMPartition( WINDOW_MANAGER_CLIENT_ID clientID);
#ifdef GRAPHICS_IFRAME_CACHE_USED
extern int32_t daVinci3_ReleaseIframeCachePartition( WINDOW_MANAGER_CLIENT_ID clientID);
#endif
extern int32_t daVinci3_SetFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, hDavinciFont font);
extern int32_t daVinci3_SetFontEx(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciCanvas canvas, hDavinciFont *fontList ,int32_t listSize);
extern int32_t daVinci3_mapScripts(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont fontReference,
	                                       int32_t *scriptList, int32_t listSize);
extern int32_t daVinci3_UpdateFontScriptList(WINDOW_MANAGER_CLIENT_ID clientID, hFontNameList fontNames);
extern int32_t daVinci3_getMaxNumberOfScalableFonts(WINDOW_MANAGER_CLIENT_ID clientID, uint16_t *num);
extern int32_t daVinci3_getScriptId(WINDOW_MANAGER_CLIENT_ID clientID, char *isoString, int32_t *scriptId);
extern int32_t daVinci3_GetFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, hDavinciFont *font);
extern int32_t daVinci3_GetFontEngineType(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont font, uint32_t *result);

extern int32_t daVinci3_GetFontCharacterEncoding(WINDOW_MANAGER_CLIENT_ID clientID,
                                                 hDavinciFont font, uint8_t *result);
/* ***************************************************************************

  2D Graphics : User Clipping

*************************************************************************** */

extern int32_t daVinci3_TranslateCanvasOrigin(WINDOW_MANAGER_CLIENT_ID clientID,
                                              hDavinciCanvas canvas, int32_t dx, int32_t dy);

extern int32_t daVinci3_SetClip(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t x, int32_t y, int32_t w, int32_t h);

extern int32_t daVinci3_GetClip(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t *x, int32_t *y,
                                int32_t *w, int32_t *h, int32_t *present);

extern int32_t daVinci3_IntersectClipArea(WINDOW_MANAGER_CLIENT_ID clientID,
                                          hDavinciCanvas canvas, int32_t x, int32_t y, int32_t w, int32_t h);

extern int32_t daVinci3_ResetClipArea(WINDOW_MANAGER_CLIENT_ID clientID,
                                      hDavinciCanvas canvas);

extern int32_t daVinci3_GetRealCanvasDimensions(WINDOW_MANAGER_CLIENT_ID clientID,
                                                hDavinciCanvas canvas, int32_t *width, int32_t *height);

/* ***************************************************************************

  2D Graphics : Primitives

*************************************************************************** */

extern int32_t daVinci3_DrawRect(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height);

extern int32_t daVinci3_FillRect(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height);

extern int32_t daVinci3_ClearRect(WINDOW_MANAGER_CLIENT_ID clientID,
                                  hDavinciCanvas canvas, int32_t x, int32_t y, int32_t width, int32_t height);

extern int32_t daVinci3_DrawLine(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciCanvas canvas, int32_t startX, int32_t startY, int32_t endX, int32_t endY);

extern int32_t daVinci3_DrawPolyLine(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas, int32_t nPoints,
                                     int32_t *xData, int32_t *yData, int32_t bClose);

extern int32_t daVinci3_DrawArc(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t x, int32_t y,
                                int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle);

extern int32_t daVinci3_FillArc(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, int32_t x, int32_t y,
                                int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle);

extern int32_t daVinci3_DrawPolygon(WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, int32_t nPoints, int32_t *xData, int32_t *yData);

extern int32_t daVinci3_AdjustBrightness(WINDOW_MANAGER_CLIENT_ID clientID,
                                         hDavinciCanvas canvas,
                                         int32_t x, int32_t y,
                                         int32_t width, int32_t height,
                                         int32_t amt);

extern int32_t daVinci3_ShadeRect(WINDOW_MANAGER_CLIENT_ID clientID,hDavinciCanvas canvas,
						   		  int32_t x,int32_t y,int32_t width,int32_t height);

extern int32_t daVinci3_ReadRow(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y, void *buffer, int32_t num_pixels);

extern int32_t daVinci3_DrawRow(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y, int32_t width, void *buffer, uint32_t mode );

extern int32_t daVinci3_ReadBlock(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y, int32_t width, int32_t height, void *buffer, uint32_t mode);

extern int32_t daVinci3_DrawBlock(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, int32_t x, int32_t y, int32_t width, int32_t height, void *buffer, uint32_t mode );
/* ***************************************************************************

  2D Graphics : Text

*************************************************************************** */

extern int32_t daVinci3_DrawText(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciCanvas canvas, uint16_t *string, int32_t x, int32_t y);
extern int32_t daVinci3_DrawTextFitWidth(  WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, uint16_t *string, int32_t x, int32_t y, int32_t fitwidth, uint16_t *suffix );
extern int32_t daVinci3_FontStringWidth(WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciFont font, uint16_t *string, int32_t *result);

extern int32_t daVinci3_FontCharWidth(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, uint16_t char16, int32_t *result );
extern int32_t  daVinci3_FontStringDimension(WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciCanvas canvas, uint16_t *string, int32_t *width, int32_t *height);
/* ***************************************************************************

  2D Graphics : Blits and Copies

*************************************************************************** */

extern int32_t daVinci3_Blit(WINDOW_MANAGER_CLIENT_ID clientID,
                             hDavinciCanvas canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
                             hDavinciCanvas source, int32_t sx1, int32_t sy1, int32_t sx2, int32_t sy2,
                             uint32_t blitParam, uint32_t blitMode);

extern int32_t daVinci3_BlitPaletteImageData2D(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciCanvas canvas, int32_t dx1, int32_t dy1, int32_t dx2, int32_t dy2,
                                               uint8_t *data, uint32_t pixelWidth, uint32_t pitch, uint32_t height,
                                               uint32_t blitParam, uint32_t blitMode,
                                               uint32_t *palette);
extern int32_t daVinci3_ScaleAndBlitBuffer(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas *source,hDavinciCanvas *dest,  LONG sx, LONG sy, LONG sw, LONG sh,
                                           LONG dx, LONG dy,USHORT dw, USHORT dh);

extern int32_t daVinci3_ConvertTrueColortoSystemColor(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, uint32_t argb, uint32_t *SysColor  );
extern int32_t daVinci3_BlitFromSurfaceToCanvas(WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciBlitDataParams src, hDavinciCanvas dst,
                                            DavinciRect *dstOpArea,
                                            ULONG blitParam, ULONG blitMode);

/* ***************************************************************************

  2D Graphics : Pixel Access

*************************************************************************** */

extern int32_t daVinci3_PixelVisible(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciCanvas canvas, int32_t x, int32_t y, int32_t *result);

extern int32_t daVinci3_SetColorTestAllowance(WINDOW_MANAGER_CLIENT_ID clientID,
                                              hDavinciCanvas canvas,
                                              uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha);

extern int32_t daVinci3_GetColorTestAllowance(WINDOW_MANAGER_CLIENT_ID clientID,
                                              hDavinciCanvas canvas,
                                              uint8_t *red, uint8_t *green, uint8_t *blue, uint8_t *alpha);

extern int32_t daVinci3_GetPixel(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciCanvas canvas, int32_t x, int32_t y, uint32_t *result);

extern int32_t daVinci3_TestPixel(WINDOW_MANAGER_CLIENT_ID clientID,
                                  hDavinciCanvas canvas, int32_t x, int32_t y, uint32_t argb, int32_t *result);
extern int32_t daVinci3_GetCanvasBytesPerPixel(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas,uint32_t *result);

/* ***************************************************************************

  2D Graphics : Layers (sprites)

*************************************************************************** */

extern int32_t daVinci3_CreateLayer(WINDOW_MANAGER_CLIENT_ID clientID,
                                    uint8_t *imageData, int32_t imageDataLen, hDavinciLayer *pResult);

extern int32_t daVinci3_CreateMultiPartLayer(WINDOW_MANAGER_CLIENT_ID clientID,
                                             uint8_t *imageData, int32_t imageDataLen,
                                             int32_t frameWidth, int32_t frameHeight, hDavinciLayer *pResult);
extern int32_t daVinci3_DestroyLayer(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciLayer *layer);

extern int32_t daVinci3_GetLayerTotalFrames(WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t *result);

extern int32_t daVinci3_SetLayerAnimationSequence(WINDOW_MANAGER_CLIENT_ID clientID,
                                                  hDavinciLayer layer, int32_t numFrames, int32_t *sequence);

extern int32_t daVinci3_GetLayerAnimationSequenceLength(WINDOW_MANAGER_CLIENT_ID clientID,
                                                        hDavinciLayer layer, int32_t *result);

extern int32_t daVinci3_GetLayerAnimationSequenceIndex(WINDOW_MANAGER_CLIENT_ID clientID,
                                                       hDavinciLayer layer, int32_t *result);

extern int32_t daVinci3_SetLayerAnimationSequenceIndex(WINDOW_MANAGER_CLIENT_ID clientID,
                                                       hDavinciLayer layer, int32_t sequence_index);

extern int32_t daVinci3_LayerAnimationNext(WINDOW_MANAGER_CLIENT_ID clientID,
                                           hDavinciLayer layer);

extern int32_t daVinci3_LayerAnimationPrevious(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciLayer layer);

extern int32_t daVinci3_SetLayerReferencePoint(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciLayer layer, int32_t x, int32_t y);

extern int32_t daVinci3_GetLayerReferencePoint(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciLayer layer, int32_t *px, int32_t *py);

extern int32_t daVinci3_SetLayerPosition(WINDOW_MANAGER_CLIENT_ID clientID,
                                         hDavinciLayer layer, int32_t x, int32_t y);

extern int32_t daVinci3_GetLayerPosition(WINDOW_MANAGER_CLIENT_ID clientID,
                                         hDavinciLayer layer, int32_t *px, int32_t *py);

extern int32_t daVinci3_SetLayerPositionByReference(WINDOW_MANAGER_CLIENT_ID clientID,
                                                    hDavinciLayer layer, int32_t x, int32_t y);

extern int32_t daVinci3_GetLayerPositionByReference(WINDOW_MANAGER_CLIENT_ID clientID,
                                                    hDavinciLayer layer, int32_t *px, int32_t *py);

extern int32_t daVinci3_RenderLayer(WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciLayer layer, hDavinciCanvas canvas);

extern int32_t daVinci3_GetLayerLastRenderRect(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciLayer layer, int32_t *x, int32_t *y, int32_t *w, int32_t *h);

extern int32_t daVinci3_SetLayerTransform(WINDOW_MANAGER_CLIENT_ID clientID,
                                          hDavinciLayer layer, int32_t transform);

extern int32_t daVinci3_GetLayerFrameSize(WINDOW_MANAGER_CLIENT_ID clientID,
                                          hDavinciLayer layer, int32_t *pwidth, int32_t *pheight);

extern int32_t daVinci3_GetLayerVisibleFlag(WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t *presult);

extern int32_t daVinci3_SetLayerVisibleFlag(WINDOW_MANAGER_CLIENT_ID clientID,
                                            hDavinciLayer layer, int32_t flag);

/* ***************************************************************************

  2D Graphics : TiledLayers (maps)

*************************************************************************** */

extern int32_t daVinci3_CreateTiledLayer(WINDOW_MANAGER_CLIENT_ID clientID,
                                         uint8_t *imageData, int32_t imageDataLen, int32_t tileWidth, int32_t tileHeight, int32_t mapColumns, int32_t mapRows, int32_t *mapData, hDavinciTiledLayer *pResult);

extern int32_t daVinci3_DestroyTiledLayer(WINDOW_MANAGER_CLIENT_ID clientID,
                                          hDavinciTiledLayer *pLayer);

extern int32_t daVinci3_SetTiledLayerPosition(WINDOW_MANAGER_CLIENT_ID clientID,
                                              hDavinciTiledLayer layer, int32_t x, int32_t y);

extern int32_t daVinci3_GetTiledLayerPosition(WINDOW_MANAGER_CLIENT_ID clientID,
                                              hDavinciTiledLayer layer, int32_t *px, int32_t *py);

extern int32_t daVinci3_RenderTiledLayer(WINDOW_MANAGER_CLIENT_ID clientID,
                                         hDavinciTiledLayer layer, hDavinciCanvas canvas, int32_t justCopy);

extern int32_t daVinci3_GetTiledLayerWorldSize(WINDOW_MANAGER_CLIENT_ID clientID,
                                               hDavinciTiledLayer layer, int32_t *pwidth, int32_t *pheight);

extern int32_t daVinci3_GetTiledLayerVisibleFlag(WINDOW_MANAGER_CLIENT_ID clientID,
                                                 hDavinciTiledLayer layer, int32_t *presult);

extern int32_t daVinci3_SetTiledLayerVisibleFlag(WINDOW_MANAGER_CLIENT_ID clientID,
                                                 hDavinciTiledLayer layer, int32_t flag);

/* ***************************************************************************

  Window Manager : Events

*************************************************************************** */

extern int32_t daVinci3_GetNextEvent(WINDOW_MANAGER_CLIENT_ID clientID,
                                     DaVinciEvent *returnStructure);

extern int32_t daVinci3_PushStoredKeyPressEvent(WINDOW_MANAGER_CLIENT_ID clientID,
                                                uint32_t keycode);
extern int32_t daVinci3_SendStoredKeyPressEvents(WINDOW_MANAGER_CLIENT_ID clientID);

extern int32_t daVinci3_SetKeyRepeatPeriod(WINDOW_MANAGER_CLIENT_ID clientID,
                                           int32_t repeatPeriodMillis);

extern int32_t daVinci3_SendEvent(WINDOW_MANAGER_CLIENT_ID clientID, DaVinciEvent *event, int send_all_windows);

extern int32_t daVinci3_SetEventHandler(WINDOW_MANAGER_CLIENT_ID clientID,
                                        DaVinciEventHandler evh);

/* ***************************************************************************

  Window Manager : Windows

*************************************************************************** */

extern int32_t daVinci3_CreateWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                     char *driver,
                                     hDavinciWindow parent,
                                     int32_t x, int32_t y,
                                     int32_t w, int32_t h,
                                     uint32_t flags,
                                     hDavinciWindow *result);

extern int32_t daVinci3_DestroyWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                      hDavinciWindow *pWindow);

extern int32_t daVinci3_DestroyAllWindowsForClient(WINDOW_MANAGER_CLIENT_ID clientID);

extern int32_t daVinci3_ShowWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window);

extern int32_t daVinci3_HideWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window);

extern int32_t daVinci3_MoveWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window, int32_t x, int32_t y,
                                   int32_t w, int32_t h);

extern int32_t daVinci3_GetWindowPos(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciWindow window, int32_t *px,
                                     int32_t *py, int32_t *pw, int32_t *ph);

extern int32_t daVinci3_Repaint(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciWindow window);

extern int32_t daVinci3_GetActiveWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciWindow *presult);

extern int32_t daVinci3_ActivateWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                       hDavinciWindow window);

extern int32_t daVinci3_BeginPaint(WINDOW_MANAGER_CLIENT_ID clientID,
                                   hDavinciWindow window, hDavinciCanvas *pCanvas,
                                   int32_t *px, int32_t *py, int32_t *pw, int32_t *ph);

extern int32_t daVinci3_EndPaint(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciWindow window);

extern int32_t daVinci3_NextWindow(WINDOW_MANAGER_CLIENT_ID id,
                                   hDavinciWindow w, hDavinciWindow *nw);

extern int32_t daVinci3_GetInputResolution( WINDOW_MANAGER_CLIENT_ID clientID,
											USHORT* pu16Resolution);
extern int16_t daVinci3_GetCurrentOSDWidth(void);

extern int16_t daVinci3_GetCurrentOSDHeight(void);

/* ***************************************************************************

  Windows : Navigation

*************************************************************************** */

#define DAVINCI_WINDOW_NAVIGATE_UP						(0x00000001)
#define DAVINCI_WINDOW_NAVIGATE_DOWN					(0x00000002)
#define DAVINCI_WINDOW_NAVIGATE_LEFT					(0x00000003)
#define DAVINCI_WINDOW_NAVIGATE_RIGHT					(0x00000004)
#define DAVINCI_WINDOW_NAVIGATE_PARENT					(0x00000005)
#define DAVINCI_WINDOW_NAVIGATE_CHILD					(0x00000006)
#define DAVINCI_WINDOW_NAVIGATE_NEXT					(0x00000007)
#define DAVINCI_WINDOW_NAVIGATE_PREVIOUS				(0x00000008)

#define DAVINCI_WINDOW_NAVIGATE_FLAG_SAME_APP			(0x00000001)
#define DAVINCI_WINDOW_NAVIGATE_FLAG_BASED_ON_TOP_LEVEL	(0x00000002)

/* Will return "no_action" if there is no suitable window to navigate to
 * OK on success,
 * no_action, if the given client ID does not own the focussed window */
extern int32_t daVinci3_WindowNavigate(WINDOW_MANAGER_CLIENT_ID id,
                                       int32_t type, int32_t flags);

/* ***************************************************************************

  OSD Control

*************************************************************************** */

int32_t daVinci3_EnableOSD(WINDOW_MANAGER_CLIENT_ID clientID, int32_t osd,
                           BOOLEAN enable);
void daVinci3_UnLockOSD(void);
void daVinci3_LockOSD(void);

/* ***************************************************************************

  Still Plane Control

*************************************************************************** */

int32_t daVinci3_EnableStillPlane(WINDOW_MANAGER_CLIENT_ID clientID,
                                  BOOLEAN enable);

int32_t daVinci3_GetStillPlaneEnableStatus(WINDOW_MANAGER_CLIENT_ID clientID,
                                           BOOLEAN *res);

int32_t daVinci3_SetStillMixWeight(WINDOW_MANAGER_CLIENT_ID clientID,
                                   uint8_t alpha);

int32_t daVinci3_GetStillMixWeight(WINDOW_MANAGER_CLIENT_ID clientID,
                                   uint8_t *res);

int32_t daVinci3_SetStillInputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                     int32_t x, int32_t y, int32_t width, int32_t height);

int32_t daVinci3_GetStillInputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                     int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight);

int32_t daVinci3_SetStillOutputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                      int32_t x, int32_t y, int32_t width, int32_t height);

int32_t daVinci3_GetStillOutputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                      int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight);

int32_t daVinci3_GetStillPlaneDimensions(WINDOW_MANAGER_CLIENT_ID clientID,
                                         int32_t *pwidth, int32_t *pheight);

/* ***************************************************************************

  2D Graphics : IFrames

*************************************************************************** */

int32_t daVinci3_DecodeIFrame(WINDOW_MANAGER_CLIENT_ID clientID,
                              hDavinciCanvas canvas, int32_t x, int32_t y,
                              void *data, uint32_t len);

/* ***************************************************************************

  2D Graphics : Hi Defintion

*************************************************************************** */

int32_t daVinci3_SetInputResolution(  WINDOW_MANAGER_CLIENT_ID clientID,
                              		uint32_t resolution);

int32_t daVinci3_SetOutputResolution(  WINDOW_MANAGER_CLIENT_ID clientID,
                              		uint32_t resolution);

int32_t daVinci3_EnableOSDOutput(WINDOW_MANAGER_CLIENT_ID clientID, int32_t osdOutput, int8_t enable );

int32_t daVinci3_IsOSDOutputEnabled ( WINDOW_MANAGER_CLIENT_ID clientID, int32_t osdOutput, int8_t * isOSDEnabled  );

/* ************************************************************************ */

extern int32_t daVinci3_Init (void);
extern const char *daVinci3_errorstr(int32_t err);
extern int32_t daVinci3_GetGlobalPaletteIndexForColor( WINDOW_MANAGER_CLIENT_ID clientID, uint32_t argb, uint32_t *palette_index);
extern uint32_t daVinci3_ARGB2AYUV(uint32_t argb);
extern uint32_t daVinci3_AYUV2ARGB(uint32_t ayuv);


extern int32_t daVinci3_GetSurfaceMemory(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas *pHCanvas, UBYTE **pSurfaceMem);
extern int32_t daVinci3_ReleaseSurfaceMemory(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas *pHCanvas);
extern int32_t daVinci3_UpdateSurface(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas * pHCanvas, int32_t x, int32_t y, int32_t w, int32_t h);
extern int32_t daVinci3_SetPixelFormat(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *driverType, uint32_t  pixelFormat );

/*This function is capable of taking multiple fontNames as input and returns the system font that matches the best from the given fonts*/
extern int32_t daVinci3_CreateFontEx(WINDOW_MANAGER_CLIENT_ID clientID,
                                     hDavinciFontList fontNames, uint32_t fontStyle,
                                     uint32_t pointSize, uint8_t charSet, hDavinciFont *returnResult );
extern int32_t daVinci3_CreateFontV1(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFontList fontData);
/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_CopyPixels                                                                                             *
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

extern int32_t daVinci3_CopyPixels( WINDOW_MANAGER_CLIENT_ID clientID, hDavinciBlitParam src, hDavinciBlitParam dst);
extern int32_t daVinci3_GetFreeMemory(WINDOW_MANAGER_CLIENT_ID clientID,uint32_t *free_mem);
extern int32_t daVinci3_GetTotalMemory(WINDOW_MANAGER_CLIENT_ID clientID,uint32_t *total_mem);
extern int32_t daVinci3_GetUnfragMemory(WINDOW_MANAGER_CLIENT_ID clientID,uint32_t *unfrag_mem);


/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_GetImageInfo                                                                                           *
 *                                                                                                                                  *
 *  Description   : This API is used to get the image type from given image data                                                    *
 *  Parameters    :                                                                                                                 *
 *                  1> in imageData 		                                                                                        *
 *                                                                                                                                  *
 *                  2> in imageDataLen - Length of image data                                                                		*
 *                                                                                                                                  *
 *                  3> out imageInfo - Contains image information(imagetype, width, height...)
 *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/
extern int32_t daVinci3_GetImageInfo(WINDOW_MANAGER_CLIENT_ID clientID,
                                           uint8_t *imageData,
                                           int32_t imageDataLen,
                                            DavinciImageInfo *imageInfo);

/************************************************************************************************************************************
 *  Function Name : daVinci3_NotifyOutputVideoWindowParams                                                                                          *
 *  Description   : This API is used for notifying the graphics about the video window output parameteres                          *
 *  Parameters    :
 *                  @clientID(Input)   - The id of teh client of graphics                                                                                          *
 *                  @x(Input)   - X Position of the starting point of the video Window                                                                  *
 *                  @y(Input)   - Y Position of the starting point of the video Window                                                                  *
 *                  @width(Input)   -  width of the video Window                                                                                                *
 *                  @height(Input)   - height of the video Window                                                                                                *
 *                                        if width and height are sent as Zero, then its as per Hdi spec. full screen video
 *  Returns       : Returns appropriate Davinci Error Code                                                                                                      *
 ************************************************************************************************************************************/
int32_t daVinci3_NotifyOutputVideoWindowParams(WINDOW_MANAGER_CLIENT_ID clientID, int32_t x, int32_t y, int32_t width, int32_t height);

/************************************************************************************************************************************
 *  Function Name : daVinci3_NotifyVideoPlaneStatus                                                                                                        *
 *  Description   : This API is used for notifying the graphics the video plane status                                                             *
 *  Parameters    :
 *                  @clientID(Input)   - The id of teh client of graphics                                                                                          *
 *                  @enabled(Input)   - The flag to enable/disable video plane from the composition from refresh task              *
 *  Returns       : Returns appropriate Davinci Error Code                                                                                                      *
 ************************************************************************************************************************************/
int32_t daVinci3_NotifyVideoPlaneStatus(WINDOW_MANAGER_CLIENT_ID clientID, BOOLEAN enabled);
/* ***************************************************************************

  Animagik - Graphics : Interfaces

*************************************************************************** */

#define DAVINCI_MAX_NO_OF_ANIMATION 120
#define DAVINCI_MAX_NO_OF_GROUP_ANIMATION 120

typedef uint32_t DavinciAnimTag;
typedef uint32_t DavinciGroupID;
typedef void* DavinciAnimHandle;

/* DAVINCI - AE Animation types supported */
typedef enum davincianimationtype
{
	ANIMATION_TYPE_FADE		= 0x00000001,
	ANIMATION_TYPE_ZOOM		= 0x00000002,
	ANIMATION_TYPE_MOVE		= 0x00000004,
	ANIMATION_TYPE_SLIDE	= 0x00000008,
	ANIMATION_TYPE_MULTIFRAME	= 0x00000010,
	ANIMATION_TYPE_RECTANGLE	= 0x00000020,
	ANIMATION_TYPE_WINDOW = 0x00000040,
	ANIMATION_TYPE_CLIP = 0x00000080

}DavinciAnimationType;

typedef enum davinci_animation_speed_control_type
{
    ANIMATION_SPEED_CONTROL_TYPE_LINEAR = 0,
    ANIMATION_SPEED_CONTROL_TYPE_DECELERATE,
	ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE,
	ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE_LINEAR_DECELERATE,
	ANIMATION_SPEED_CONTROL_TYPE_MAX
}DavinciAnimationSpeedControlType;
/* AE - Fade animation configuration */
typedef struct _davinvi_fade_animation
{
    SHORT startAlpha;
    SHORT endAlpha;
}DavinviFadeAnimation;

/* AE - Move animation configuration */
typedef struct _davinvi_move_animation
{
    SHORT endAniX;
    SHORT endAniY;
}DavinviMoveAnimation;


/* anchor points supported for zoom animation*/
typedef enum _davincizoomanchorpoint
{
    ZOOM_TOP_LEFT 		= 1,
    ZOOM_TOP_RIGHT 		= 2,
    ZOOM_CENTER 		= 3,
    ZOOM_BOTTOM_LEFT 	= 4,
    ZOOM_BOTTOM_RIGHT 	= 5
}DavinciZoomAnchorPoint;


/* AE - Zoom animation configuration */
typedef struct _davinvi_zoom_animation
{
    SHORT endAniWidth;
    SHORT endAniHeight;
    DavinciZoomAnchorPoint anchorPoint;
}DavinviZoomAnimation;

/*AX - action supported by slide.*/
typedef enum _davinci_slide_action
{
    SLIDE_IN_ACTION =0,
    SLIDE_OUT_ACTION = 1
}DavinciSlideAction;

/*AX - direction for slide.*/
typedef enum _davinci_slide_direction
{
    SLIDE_DIRECTION_UP = 2,
    SLIDE_DIRECTION_DOWN = 3,
    SLIDE_DIRECTION_LEFT = 4,
    SLIDE_DIRECTION_RIGHT = 5
}DavinciSlideSirection;

/*AX - direction for Loop Play.*/
typedef enum _davinci_loopplay_type
{
    NO_LOOP_PLAY         = 0x00000000,
    FORWARD_LOOP_PLAY    = 0x00000001,
    REVERSE_LOOP_PLAY    = 0x00000002
}DavinciLoopPlayType;

/* AE - Slide animation configuration */
typedef struct _davinci_animation_slide
{
    SHORT viewportRectX, viewportRectY;
    SHORT viewportRectWidth, viewportRectHeight;
    DavinciSlideAction slideAction;
    DavinciSlideSirection slideDirection;
}DavinviSlideAnimation;


/* AE - Frame animation config List*/
typedef struct _davinci_frame_ani_cfg_list
{
    /* src canvas list*/
    void  *srcCanvas;
    DavinciRect	inputRect;
}DavinciFrameAniCfgList;

/* AE - Frame animation configuration */
typedef struct _davinci_animation_frame
{
    /* frame cfg list*/
    DavinciFrameAniCfgList *frameCfgList;
    SHORT noOfCanvas;
}DavinciFrameAnimation;


/* AE - Window animation configuration */
typedef struct _davinci_window_animation
{
    DavinciRect startSourceWindow;
    DavinciRect endSourceWindow;
    DavinciRect startDestWindow;
    DavinciRect endDestWindow;
}DavinciWindowAnimation;

/* AE - Rectangle animation configuration */
#ifdef ENABLE_LP64_SUPPORT
typedef struct _davinci_rectangle_animation
{
    DavinciRect startDestRect;
    DavinciRect endDestRect;
    uint32_t startColor;
    uint32_t endColor;
}DavinciRectangleAnimation;
#else
typedef struct _davinci_rectangle_animation
{
    DavinciRect startDestRect;
    DavinciRect endDestRect;
    ULONG startColor;
    ULONG endColor;
}DavinciRectangleAnimation;
#endif /* ENABLE_LP64_SUPPORT */
/* AE - Clip animation configuration */
typedef struct _davinci_clip_animation
{
    DavinciRect startClipArea;
    DavinciRect endClipArea;
}DavinciClipAnimation;


/* GFX - AE - Animation object configuraion properties */
typedef struct _davincianimcfg
{
	/* type og animation */
    DavinciAnimationType 	animationType;
    DavinciAnimationSpeedControlType progressionType;
    /* src canvas */
    void				*srcCanvas;

    DavinciRect	inputRect; /* of source canvas */

    /* animation start x on animation plane */
    SHORT 				startAniX;
    /* animation start y on animation plane */
    SHORT 				startAniY;
    /* actual output width of src image on animation plane */
    SHORT 				outputWidth;
    /* actual output height of src image on animation plane */
    SHORT 				outputHeight;
    /* Duration of animation in MilliSeconds */
#ifdef ENABLE_LP64_SUPPORT
    uint32_t 				animationDuration;
    /* Duration to delay the animation start in MilliSeconds */
	uint32_t				animationStartDelay;

#else
    ULONG 				animationDuration;
    /* Duration to delay the animation start in MilliSeconds */
	ULONG				animationStartDelay;
#endif /* ENABLE_LP64_SUPPORT */
    /* whether to retain the last animation frame or not */
    BOOLEAN 			animationRetain;
    /* whether to restart an animation on stop */
    DavinciLoopPlayType 	animationLoopPlay;
	/*indicates noof times animation to repeat
	* Default value is set to 0.
	* Default value is considered as infinite loop counter on AX_LOOP_PLAY_FORWARD or AX_LOOP_PLAY_TO_AND_FRO.
	* No effect on AX_NO_LOOP_PLAY.	*/
#ifdef ENABLE_LP64_SUPPORT
    int32_t  loopCount;
#else
    LONG  loopCount;
#endif /* ENABLE_LP64_SUPPORT */
    /* Pointer to user data, could be used by client module for data association */
    void * 				userData;
    /* Animation Configuration wrt AX_ANIMATION_TYPE */
    struct
    {
        DavinviFadeAnimation fadeAnimation;
        DavinviMoveAnimation moveAnimation;
        DavinviZoomAnimation zoomAnimation;
        DavinviSlideAnimation slideAnimation;
        DavinciFrameAnimation frameAnimation;
        DavinciRectangleAnimation rectangleAnimation;
        DavinciWindowAnimation windowAnimation;
        DavinciClipAnimation clipAnimation;
    }typeOfAnimation;
}DavinciAnimCfg;


/* AE object states */
typedef enum _davincianimstate
{
	 ANIMATION_OBJECT_CONFIGURED 	    = 0x0001,
	 ANIMATION_OBJECT_STARTED		    = 0x0002,
	 ANIMATION_OBJECT_STOPPED		    = 0x0004,
	 ANIMATION_OBJECT_PAUSED		    = 0x0008,
	 ANIMATION_OBJECT_DESTROYED		    = 0x0010,
	 ANIMATION_OBJECT_OUT_OF_BOUND = 0x0020
}DavinciAnimState;

/************************************************************************************************************************
*
*  Function Name : daVinci3_GetAnimClient
*
*  Description   : API to get the animation client.
*  Parameters    :
*                  1>   DavinciAnimHandle clientHandle
*
*  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
*
*************************************************************************************************************************/
int32_t daVinci3_GetAnimClient(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimHandle * clientHandle);


/* status callback */
typedef void (* DavinciAnimStatusCallback)(DavinciAnimTag animation_tag, DavinciAnimState animation_state, BOOLEAN auto_status_update);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_CreateAnimation																						*
 *																															  	*
 *  Description   : API to create a animation object 																			*
 *  Parameters    : 																											*
 *					1>  DavinciAnimCfg *animationConfig - Configuration to create an animation object				*
 *					2> DavinciAnimTag* animationTag => On successful creation, repective animation objects tag is returned	*																												*
 *  Returns       : Returns appropriate Davinci Error Code																			*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinci3_CreateAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimCfg *animationConfig, DavinciAnimTag* animationTag);


/*********************************************************************************************
 *
 *  Function Name : daVinci3_SetAnimationCfg
 *
 *  Description      : API to re-configure an animation object
 *  Parameters      :
 *					1>  DavinciAnimCfg *animationConfig - Configuration to create an animation object
 *					2> DavinciAnimTag animationTag - Respective animation tag
 *                                3> BOOLEAN startFromCurrentFrame - decides whether to consider the current frame as start frame and the animation looks like continues animation
 *                                                  startFromCurrentFrame with TRUE considers the current frame as start frame for new transition and ignores the actual start configuration from animationConfig.
 *  Returns           : Returns appropriate Davinci Error Code
 *
 *********************************************************************************************/

int32_t daVinci3_SetAnimationCfg(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimCfg *animationConfig, DavinciAnimTag animationTag, BOOLEAN startFromCurrentFrame);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_StartAnimation																						*
 *																															  	*
 *  Description   : API to start an animation object, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 				*
 *  Parameters    : 																											*
 *					1>  DavinciAnimTag* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code																			*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinci3_StartAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_PauseAnimation																						*
 *																															  	*
 *  Description   : API to pause an animation, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 						*
 *  Parameters    : 																											*
 *					1>  DavinciAnimTag* animationTag - Animation object Tag 												*
 * 																																*
 *  Returns       : Returns appropriate Davinci Error Code																			*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinci3_PauseAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_ResumeAnimation																						*
 *																															  	*
 *  Description   : API to resume an animation, which is in AX_OBJECT_PAUSE state 												*
 *  Parameters    : 																											*
 *					1>  DavinciAnimTag* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code																			*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinci3_ResumeAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_StopAnimation																							*
 *																															  	*
 *  Description   : API to stop an animation, which is in AX_OBJECT_STARTED or AX_OBJECT_PAUSED state 							*
 *  Parameters    : 																											*
 *					1>  DavinciAnimTag* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code																			*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinci3_StopAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag);

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_DestroyAnimation																						*
 *																															  	*
 *  Description   : API to destroy an animation object 																			*
 *  Parameters    : 																											*
 *					1>  DavinciAnimTag* animationTag - Animation object Tag 												*
 *					2>  hDavinciCanvas cacheCanvas - To retain last frame on application buffer                       *
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code																			*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinci3_DestroyAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag, hDavinciCanvas cacheCanvas);


/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_DestroyAnimation																						*
 *																															  	*
 *  Description   : API to destroy all animation objects 																			*
 *  Parameters    : 																											*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code																			*
 *																			 												  	*
 ********************************************************************************************************************************/
int32_t daVinci3_DestroyAllAnimations(WINDOW_MANAGER_CLIENT_ID clientID );

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinci3_HideAnimation																						*
 *																															  	*
 *  Description   : API to hide an animation object                                                             				*
 *  Parameters    : 																											*
 *					1>  DavinciAnimTag* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code																		*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinci3_HideAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag, BOOLEAN enable);

/*****************************************************************************************
*
*  Function Name : daVinci3_SetAnimationCallback
*
*  Description	 : Registers the client's callback function for notifying animation state.
*
*  Parameters	 :
*
*  Changes		 :
*
*  Returns		 :
*
*****************************************************************************************/
int32_t daVinci3_SetAnimationCallback(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimStatusCallback callbackFunction);

/******************************************************Group Animation Apis*****************************************************/
/********************************************************************************************************************************
*																															   *
*  Function Name : daVinci3_SetAnimationZIndex																					   *
*																															   *
*  Description	 : API to set the Z-Order at start of the Group.															   *
*  Parameters	 :																											   *
*				   1>  ULONG *groupId	  :  group id which has to sent to the start of the group.						   *
*																															   *
*  Returns		 : Returns AX_ERROR_CODE																					   *
*																															   *
********************************************************************************************************************************/
int32_t daVinci3_SetAnimationZIndex(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag, LONG nZIndex);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_AnimationBringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_AnimationBringToFront(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_AnimationBringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_AnimationSendToBack(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag);
/***********************************************************************************
 *
 *  Function Name : daVinci3_SetAnimationBoundary
 *
 *  Description   : API to set animation boundary, since APP is registered for OUT_OF_BOUND notification
 *  Parameters    :
 *                  1>  DavinciAnimTag aniTag
 *                  2>  DavinciRect *boundaryRect
 *  Returns       : Returns AX_ERROR_CODE
 *
 ***********************************************************************************/
 int32_t daVinci3_SetAnimationBoundary(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag aniTag, DavinciRect *boundaryRect);
/***********************************************************************************
 *
 *  Function Name : daVinci3_GetZIndex
 *
 *  Description   : API to set animation boundary, since APP is registered for OUT_OF_BOUND notification
 *  Parameters    :
 *                  1>  DavinciAnimTag aniTag
 *                  2>  int32_t *ZIndex
 *  Returns       : Returns AX_ERROR_CODE
 *
 ***********************************************************************************/
 int32_t daVinci3_GetZIndex(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag aniTag, int32_t *ZIndex);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupCreate                                                                                           *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which is created                                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupCreate(WINDOW_MANAGER_CLIENT_ID clientID, ULONG *groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupAdd                                                                                              *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  ANIMATION_OBJECT *animationObject : animation Object to be added.                                  *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupAdd(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, DavinciAnimTag animationTag);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupGetCount                                                                                         *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  UINT nCOunt      : no of animation Object in the animation Group.                                 *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupGetCount(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, USHORT *nCOunt);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupRemoveAll                                                                                        *
 *                                                                                                                              *
 *  Description   : API to remove all the animation Object in the group.                                                        *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupRemoveAll(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupRemove                                                                                           *
 *                                                                                                                              *
 *  Description   : API to remove the animation Object in the group.                                                            *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  ANIMATION_OBJECT *animationObject : The animation object to be removed.                            *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupRemoveAnimation(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, DavinciAnimTag animationTag);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupSetZIndex                                                                                        *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order of the whole Group.                                                                  *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  ULONG nZIndex : The Z-Index of the Group which needs to be set.                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupSetZIndex(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, LONG nZIndex);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupSendToBack                                                                                       *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at end of the Group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the end of the group.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupSendToBack(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupBringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupBringToFront(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupStart                                                                                            *
 *                                                                                                                              *
 *  Description   : API to start all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to start animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupStart(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupPause                                                                                            *
 *                                                                                                                              *
 *  Description   : API to pause all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to pause animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupPause(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupResume                                                                                           *
 *                                                                                                                              *
 *  Description   : API to Resume all the animation in the group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Resume animation                                        *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupResume(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupStop                                                                                             *
 *                                                                                                                              *
 *  Description   : API to Stop all the animation in the group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Stop animation                                          *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupStop(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupDestroy                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupDestroy(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId);
 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupDispose                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupDispose(WINDOW_MANAGER_CLIENT_ID clientID, ULONG *groupId);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupHide                                                                                          *
 *                                                                                                                              *
 *  Description   : API to hide all the animations in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG groupId    :  group id which has to hide animation                                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupHide(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, BOOLEAN enable);


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_EnableGraphicsProfiling                                                                                          *
 *                                                                                                                              *
 *  Description   : API to enable graphics profiling.                                                                *
 *  Parameters    :                                                                                                             *
 *                  None                                           *
 *                                                                                                                              *
 *  Returns       : None                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 void daVinci3_EnableGraphicsProfiling(void);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_DisableGraphicsProfiling                                                                                          *
 *                                                                                                                              *
 *  Description   : API to disable graphics profiling.                                                                *
 *  Parameters    :                                                                                                             *
 *                  None                                           *
 *                                                                                                                              *
 *  Returns       : None                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 void daVinci3_DisableGraphicsProfiling(void);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_PrintGraphicsProfilingData                                                                                          *
 *                                                                                                                              *
 *  Description   : API to print all data captured in graphics profiling.                                                                *
 *  Parameters    :                                                                                                             *
 *                  None                                           *
 *                                                                                                                              *
 *  Returns       : None                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 void daVinci3_PrintGraphicsProfilingData(void);

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_ClearGraphicsProfilingData                                                                                          *
 *                                                                                                                              *
 *  Description   : API to clear all data captured in graphics profiling.                                                                *
 *  Parameters    :                                                                                                             *
 *                  None                                           *
 *                                                                                                                              *
 *  Returns       : None                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 void daVinci3_ClearGraphicsProfilingData(void);


 /***************************For Stereoscopic 3d support **************************/

/* List of all possible rendering modes. */
typedef enum tagDavinciOSDRenderingMode
{
	DAVINCI_OSD_RENDERING_MODE_NORMAL=0,			 /* Normal - Single View Rendering mode */
	DAVINCI_OSD_RENDERING_MODE_STEREOSCOPIC_SIDE_BY_SIDE,    /* Replicated Side by Side Views Rendering mode */
	DAVINCI_OSD_RENDERING_MODE_INVALID       /* For checking  */
}DavinciOSDRenderingMode;

/* List of all Davinci logical rendering planes. */
/* Identifiers needed to specify the depth positioning per plane */
typedef enum tagDavinciPlaneType
{
	DAVINCI_PLANE_TYPE_OSD=0,				/* EPG/iAPP Plane  */
	DAVINCI_PLANE_TYPE_SUBTITLE,		/* Subtitle Plane - For subtitle rendering.  */
	DAVINCI_PLANE_TYPE_INVALID		/* For checking  */
}DavinciPlaneType;

/*	Davinci Disparity Info
	1. type (Enum) - Rendering plane type (DavinciPlaneType )
	2. disparity   - Shift (in pixels) applied to each view (of stereoscopic views).
*/
typedef struct tagDavinciDisparityInfo
{
	DavinciPlaneType type;
	int16_t disparity;
}DavinciDisparityInfo;

/*	Davinci Disparity Configuration
	1. infoCount		- size of the disparityInfo Array.
	2. disparityInfo   - Pointer to the array of type DavinciDisparityInfo
*/
typedef struct tagDavinciDisparityConfig
{
	uint32_t infoCount;
	DavinciDisparityInfo *disparityInfo;
}DavinciDisparityConfig;


/************************************************************************************************************************************
 * To set a rendering mode.
 *
 * @param   mode    - The rendering mode to set. Following are the list of rendering modes allowed...
*							DAVINCI_OSD_RENDERING_MODE_NORMAL
*							DAVINCI_OSD_RENDERING_MODE_STEREOSCOPIC_SIDE_BY_SIDE.
 * @param   config  - Pointer to the disparity config structure specifying the initial depth info for planes.
 *						- Ignored when mode is DAVINCI_RENDERING_MODE_NORMAL. NULL can be passed
 *						- For Side By Side mode valid depth configuration is expected
 * @return  STATUS  - Status of the operation.
 *
  ************************************************************************************************************************************/
  int32_t daVinci3_SetRenderingMode(WINDOW_MANAGER_CLIENT_ID clientID, DavinciOSDRenderingMode mode, DavinciDisparityConfig *config);

/************************************************************************************************************************************
 * To get the current rendering mode.
 *
 * @param   mode    - Pointer to the variable for the function to return the current mode.
 * @return  STATUS  - Status of the operation.
 *
 ************************************************************************************************************************************/
 int32_t daVinci3_GetRenderingMode(WINDOW_MANAGER_CLIENT_ID clientID, DavinciOSDRenderingMode *mode);

extern int32_t daVinci3_CreatePlane(WINDOW_MANAGER_CLIENT_ID clientID, DavinciPlaneParams *planeParams, void **planeID);
extern int32_t daVinci3_DestroyPlane(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID);
extern int32_t daVinci3_SetVisibility(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, BOOLEAN visibility);
extern int32_t daVinci3_GetPlaneParameters(WINDOW_MANAGER_CLIENT_ID clientID,void *planeID, DavinciPlaneParams *outPlaneParams);
extern int32_t daVinci3_SetZOrder(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, int32_t zOrder);
extern int32_t daVinci3_SetPlaneColor(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, uint32_t color);
extern int32_t daVinci3_MakePlaneFreezable(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, BOOLEAN enable);
extern int32_t daVinci3_FreezePlane(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID);
extern int32_t daVinci3_UnFreezePlane(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID);
extern int32_t daVinci3_SetPosition(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, int16_t x, int16_t y);
extern int32_t daVinci3_SetGlobalAlpha(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, uint8_t globalAlpha);
extern int32_t daVinci3_BringToFront(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, int32_t *newZOrder);
extern int32_t daVinci3_SendToBack(WINDOW_MANAGER_CLIENT_ID clientID, void *planeID, int32_t *newZOrder);
extern int32_t daVinci3_GetPlaneIDFromSurfacePlaneName(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *name, void **planeID);
extern int32_t daVinci3_SetPlaneParams(WINDOW_MANAGER_CLIENT_ID clientID, DavinciPlaneParams *planeParams, void *planeID , DAVINCI_PLANEPARAMS_PROP_ID *planeParamId);

int32_t daVinci3_BeginBatchBlit (WINDOW_MANAGER_CLIENT_ID clientID);
int32_t daVinci3_EndBatchBlit (WINDOW_MANAGER_CLIENT_ID clientID);
int32_t daVinci3_ApplyFontStyle( WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont font, FontFormatProperties *fontFormatProperties);
int32_t daVinci3_GetFontFormatProperties( WINDOW_MANAGER_CLIENT_ID clientID,hDavinciFont font, FontFormatProperties *fontFormatProperties );
int32_t daVinci3_GetGraphicsMemory(WINDOW_MANAGER_CLIENT_ID clientID,
                                  DavinciGraphicsMemoryClient memClientID,
                                  DavinciGraphicsMemory* pGraphicsMem);

int32_t daVinci3_InvalidateOSD (WINDOW_MANAGER_CLIENT_ID clientID);
#ifdef __cplusplus
};
#endif

/***********************************************************************************
 *
 *  Function Name : daVinci3_GetCurrentAnimationBounds
 *
 *  Description   : API to get animation current bounds.
 *  Parameters    :
 *                  1>  DavinciAnimTag aniTag
 *                  2>  DavinciRect *currentBound
 *  Returns       : Returns AX_ERROR_CODE
 *
 ***********************************************************************************/
 int32_t daVinci3_GetCurrentAnimationBounds(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag aniTag, DavinciRect *currentBound);

 /************************************************************************************************************************************
 * To set the text attributes to a canvas.
 *
 * @param   textAttributes   - text styles to be set to a canvas.
 * @return  STATUS  - Status of the operation.
 *
 ************************************************************************************************************************************/
 int32_t daVinci3_SetTextAttributes(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, TextAttributesArgs* textAttributes);

/* Blit the content from a canvas to Stillplane */
int32_t daVinci3_BlitOnStillplane(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, int32_t sX, int32_t sY, int32_t sW, int32_t sH, int32_t dX, int32_t dY, int32_t dW, int32_t dH, int32_t globalAlpha);
/* Use this function to display still plane above video plane */
int32_t daVinci3_SetStillPlaneZOrder(WINDOW_MANAGER_CLIENT_ID clientID, STILLPLANE_ZORDER zOrder);
int32_t daVinci3_GetTextAttributes(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas canvas, TextAttributesArgs* textAttributes);

 #if defined(WIN32) || defined(MHDK_STBS)
 int32_t daVinci3_GetCanvasScanLineAsABGR(hDavinciCanvas canvas, uint32_t lineNo, uint32_t *abgrScanLine);
 #endif
int32_t daVinci3_DecodeImageOnClientBuffer( WINDOW_MANAGER_CLIENT_ID clientID, hDavinciImageDataParam imageParams);
  /************************************************************************************************************************************
 * This API is used by application to set safe area for displaying overt Fingerprint.
 *
 * @param   FingerprintSafeArea    -  Represents the safe area of the Fingerprint to be placed in the targeted OSD.
 *								 Application should choose safeArea in such a way that it doesn't overlap with critical OSD elements.
 *
 * @return  STATUS  - Status of the operation.
 *
 ************************************************************************************************************************************/
int32_t  daVinci3_SetFingerprintSafeArea(WINDOW_MANAGER_CLIENT_ID clientID, FingerprintSafeArea *safeArea);

/*Used to get the font ID for the corresponding fontReference*/
int32_t daVinci3_GetFontID(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFont fontReference, int32_t* fontID );

/*Used to get the string dimension when Multifont is used*/
int32_t daVinci3_GetMultiFontStringDimension(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciMultifontInfo multifontInfo, uint16_t *string, int32_t *width, int32_t *height );

/*Used to set the unicode array when Multifont feature is used*/
int32_t daVinci3_SetUnicodeRange(WINDOW_MANAGER_CLIENT_ID clientID,
                            hDavinciCanvas canvas, DavinciFontUnicodeRangeInfo* unicodeRangeInfo);

/*Link/UnLink the font*/
int32_t daVinci3_LinkFont(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFontFile font);
int32_t daVinci3_UnLinkFont(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciFontFile font);

#ifdef DV3_IMAGE_LOGGER
int32_t daVinci3_CaptureOSD(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *fileName, int16_t x, int16_t y, int16_t width, int16_t height);
int32_t daVinci3_CompareImage(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t *fileName, int16_t x, int16_t y, int16_t width, int16_t height,
                                      uint16_t tolerance, BOOLEAN *compareStatus);
#endif
int32_t daVinci3_HDOSDFlip(WINDOW_MANAGER_CLIENT_ID clientID, uint8_t enable);
#endif /* __davinciAPI_h__ */



