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

#ifdef __cplusplus
extern "C"
{
#endif

/* ************************************************************************ */

#define		ERR_DAVINCI_OK							(0x00000)
#define		ERR_DAVINCI_FAILED						(0x0FFFF)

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
#define		ERR_DAVINCI_UNIMPLEMENTED				(ERR_DAVINCI + 0x000A)
#define		ERR_DAVINCI_READPOINTER_ALLREADY_SET	(ERR_DAVINCI + 0x000B)
#define		ERR_DAVINCI_NOT_EXCLUSIVE				(ERR_DAVINCI + 0x000C)
#define		ERR_DAVINCI_NO_ACTION					(ERR_DAVINCI + 0x000D)
#define		ERR_DAVINCI_BLOCKED_BY_EXCLUSIVE_APP	(ERR_DAVINCI + 0x000E)
#define		ERR_DAVINCI_BAD_LAYER_CELL_SIZE			(ERR_DAVINCI + 0x000F)
#define		ERR_DAVINCI_BAD_LAYER_SEQUENCE			(ERR_DAVINCI + 0x0010)
#define		ERR_DAVINCI_BAD_WINDOW_HANDLE			(ERR_DAVINCI + 0x0011)
#define		ERR_DAVINCI_GLYPH_TOO_BIG				(ERR_DAVINCI + 0x0012)
#define		ERR_DAVINCI_NOT_SUPPORTED				(ERR_DAVINCI + 0x0013)
#define		ERR_DAVINCI_BUSY						(ERR_DAVINCI + 0x0014)
#define		ERR_DAVINCI_NOACCESS					(ERR_DAVINCI + 0x0015)
#define		ERR_DAVINCI_TOO_MANY_WINDOWS			(ERR_DAVINCI + 0x0016)
#define		ERR_DAVINCI_IS_PAINTING					(ERR_DAVINCI + 0x0017)
#define		ERR_DAVINCI_ILLEGAL_POSITION			(ERR_DAVINCI + 0x0018)
#define		ERR_DAVINCI_ILLEGAL_SIZE				(ERR_DAVINCI + 0x0019)
#define		ERR_DAVINCI_ILLEGAL_RESIZE				(ERR_DAVINCI + 0x001A)
#define		ERR_DAVINCI_WINDOW_AS_SOURCE_ILLEGAL	(ERR_DAVINCI + 0x001B)
#define		ERR_DAVINCI_TOO_MANY_CLIENTS	        (ERR_DAVINCI + 0x001C)

/* ************************************************************************ */

#define		TEXTMODE_TRANSPARENT	(0)
#define		TEXTMODE_OPAQUE			(1)

/* ************************************************************************ */

#define		LAYER_NO_TRANSFORM				(0)
#define		LAYER_ROT90_TRANSFORM			(1)
#define		LAYER_ROT180_TRANSFORM			(2)
#define		LAYER_ROT270_TRANSFORM			(3)
#define		LAYER_MIRROR_TRANSFORM			(4)
#define		LAYER_MIRROR_ROT90_TRANSFORM	(5)
#define		LAYER_MIRROR_ROT180_TRANSFORM	(6)
#define		LAYER_MIRROR_ROT270_TRANSFORM	(7)

/* ************************************************************************ */
#define     BLITMODE_IGNORE_TRANSPERENT (0)    /* We did not have any defined mode before, corresponding to WRITEIMAGELINEMODE_COPY_NON_TRANSP */
#define		BLITMODE_SRC_NO_TRANSLATE	(1)
#define		BLITMODE_HAS_BACKGROUND		(2)
#define		BLITMODE_NO_TRANSPARENT		(4)
#define		BLITMODE_SRC_NO_CLIP		(8)
#define		BLITMODE_MASK				(16)
#define     BLITMODE_TRANSPARENT_BLEND  (32)
#define     BLITMODE_DECODER_DEFAULT    (64)  /* changed from #define  BLITMODE_DECODER_DEFAULT    (0) as 0 has predefined meaning in DV3*/
#define     BLITMODE_ADJUST_ALPHA       (128)

/* ************************************************************************ */

#define		FONTSTYLE_PLAIN				(0x00000000)
#define		FONTSTYLE_BOLD				(0x00000001)
#define		FONTSTYLE_ITALIC			(0x00000002)
#define		FONTSTYLE_SHADOW			(0x00000004)
#define		FONTSTYLE_UNDERLINE			(0x00000008)
#define		FONTSTYLE_STRIKE			(0x00000010)

#define		FONTSTYLE_UNUSED_MASK		(0xFFFFFFE0)

/* ************************************************************************ */

#define     DAVINCI_FEATURE_LEGACY_PNG_TRANSPARENCY         0x00000001
#define     DAVINCI_FEATURE_LEGACY_COLOR_MATCHING           0x00000002
/* Added for backward compatibility of PNG transparency handling in HTML applications */
#define     DAVINCI_FEATURE_HTMLENGINE_PNG_TRANSPARENCY     0x00000003
#define     DAVINCI_FEATURE_DEFAULT_MODE                    0x00000000

/* ************************************************************************ */

#define     ANTIALIASING_NONE            0x0000
#define     ANTIALIASING_NORMAL          0x0001
#define     ANTIALIASING_ENHANCED        0x0002     /* only in ARGB32 mode */
#define     ANTIALIASING_ENHANCED_BLEND  0x0003     /* only in ARGB32 mode */

typedef enum{
    GLYPH_ANTIALIASING_NONE,
    GLYPH_ANTIALIASING_SINOTYPE
}GLYPH_ANTIALIASING_MODE;

/* ************************************************************************ */

/* Pixel format definitions. */
#define PIXEL_FORMAT_CLUT8              (0x00000001)
#define PIXEL_FORMAT_ARGB32_PACKED      (0x00000002)
#define PIXEL_FORMAT_AYUV               (0x00000004)
#define PIXEL_FORMAT_AYCbCr             (0x00000008)
#define PIXEL_FORMAT_Y4UV2_PLANAR       (0x00000010)
#define PIXEL_FORMAT_ARGB4444_PACKED    (0x00000020)
#define PIXEL_FORMAT_RGB565_PACKED      (0x00000040)
#define PIXEL_FORMAT_CbYCrY             (0x00000080)
#define PIXEL_FORMAT_YUV                (0x00000100)
#define PIXEL_FORMAT_RGB                (0x00000200)
#define PIXEL_FORMAT_YCbCr              (0x00000400)
#define PIXEL_FORMAT_YUV420_MB          (0x00000800)
#define PIXEL_FORMAT_YUV422_MB          (0x00001000)
#define PIXEL_FORMAT_ARGB1555_PACKED	(0x00002000) /* Balaguru - 1555ARGB */

#define GRAPHICS_RESOLUTION_SD_NTSC     (0x00000001)
#define GRAPHICS_RESOLUTION_SD_PAL      (0x00000002)
#define GRAPHICS_RESOLUTION_HD_720p     (0x00000004)
#define GRAPHICS_RESOLUTION_HD_1080i    (0x00000008)

#define VIDEO_HORIZONTAL_RESOLUTION_720   (720)
#define VIDEO_HORIZONTAL_RESOLUTION_640   (640)
#define VIDEO_HORIZONTAL_RESOLUTION_1280  (1280)
#define VIDEO_HORIZONTAL_RESOLUTION_1920  (1920)

#define VIDEO_VERTICAL_RESOLUTION_480     (480)
#define VIDEO_VERTICAL_RESOLUTION_576     (576)
#define VIDEO_VERTICAL_RESOLUTION_720     (720)
#define VIDEO_VERTICAL_RESOLUTION_1080    (1080)

/* ************************************************************************ */
/* For displaying un-supported Unicode characters */
/*The name is chosen to be similar as in DV2 */
#define QUESTION_MARK   (0x7f)
/* ************************************************************************ */

#if !defined __int8_t_defined && !defined __BIT_TYPES_DEFINED__
typedef signed char int8_t;
typedef signed short int16_t;
typedef signed int int32_t;

#endif

#if !defined UNSIGNED_TYPES_DEFINED
#define UNSIGNED_TYPES_DEFINED
typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
#endif
#ifndef __wtypes_h__
typedef BOOLEAN bool;
#endif

#ifdef CDI_IMPLEMENTATION
typedef int _Bool;		/* not really POSIX */

#define bool _Bool
#endif

#define true TRUE
#define false FALSE

/* ************************************************************************ */

typedef void *hDavinciCanvas;
typedef void *hDavinciFont;
typedef void *hDavinciFontFile;
typedef void *hDavinciWindow;
typedef void *hDavinciLayer;
typedef void *hDavinciTiledLayer;

/* ************************************************************************ */

typedef struct tagDaVinciFontMetrics
{
	uint32_t	flags;
	uint32_t	pointSize;
	uint32_t	ascent;
	uint32_t	descent;
	uint32_t	leading;
} DaVinciFontMetrics;

/* ***************************************************************************

  Windows : Generic

*************************************************************************** */

/**
 * Basically a unique ID that identifies the "caller"
 */
typedef unsigned int WINDOW_MANAGER_CLIENT_ID;

#define	EXCLUSIVE_WINDOW_HANDLE		((hDavinciWindow)(0))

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

extern int32_t daVinci3_SendKeyEvent(uint8_t type, uint8_t index, bool is_cooked, bool is_down, uint16_t code);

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
	int32_t 	(*pfGetEnable)(int index, bool *pres);
	int32_t 	(*pfSetEnable)(int index, bool on_or_off);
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
                                     uint32_t font_type);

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
                             
/* ***************************************************************************

  2D Graphics : Images

*************************************************************************** */

extern int32_t daVinci3_CreateCanvasFromImageData(WINDOW_MANAGER_CLIENT_ID ID,
                                                  char *driverName,
                                                  uint8_t *imageData,
                                                  int32_t imageDataLen,
                                                  hDavinciCanvas *canvas);

extern int32_t daVinci3_DrawImage(WINDOW_MANAGER_CLIENT_ID clientID,
                                  hDavinciCanvas canvas, uint8_t *data,
                                  int32_t len, int32_t x, int32_t y,
                                  int32_t w, int32_t h, uint32_t mode);

extern int32_t daVinci3_GetImageSize(WINDOW_MANAGER_CLIENT_ID clientID,
                                     uint8_t *data, int32_t len,
                                     int32_t *w, int32_t *h);

/* ***************************************************************************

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
                                           hDavinciCanvas canvas, bool enable);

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

extern int32_t daVinci3_SetFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, hDavinciFont font);

extern int32_t daVinci3_GetFont(WINDOW_MANAGER_CLIENT_ID clientID,
                                hDavinciCanvas canvas, hDavinciFont *font);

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
                                 hDavinciCanvas canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2);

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
                                         
extern int32_t daVinci3_ReadRow(WINDOW_MANAGER_CLIENT_ID clientID, 
                                hDavinciCanvas   hcanvas, uint16_t x, uint16_t y, 
                                void *buffer, uint16_t num_pixels);
                                    
extern int32_t daVinci3_DrawRow(WINDOW_MANAGER_CLIENT_ID clientID, hDavinciCanvas hcanvas, 
                                USHORT x, USHORT y, 
                                USHORT width, UBYTE *buffer, ULONG mode);

/* ***************************************************************************

  2D Graphics : Text

*************************************************************************** */

extern int32_t daVinci3_DrawText(WINDOW_MANAGER_CLIENT_ID clientID,
                                 hDavinciCanvas canvas, uint16_t *string, int32_t x, int32_t y);

extern int32_t daVinci3_FontStringWidth(WINDOW_MANAGER_CLIENT_ID clientID,
                                        hDavinciFont font, uint16_t *string, int32_t *result);

extern int32_t daVinci3_FontCharWidth(   WINDOW_MANAGER_CLIENT_ID clientID,
                                    hDavinciFont font, uint16_t char16, int32_t *result );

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
                                                       hDavinciLayer layer, int32_t index);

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
extern int16_t daVinci3_GetCurrentOSDWidth();

extern int16_t daVinci3_GetCurrentOSDHeight();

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
                           bool enable);

/* ***************************************************************************

  Still Plane Control

*************************************************************************** */

int32_t daVinci3_EnableStillPlane(WINDOW_MANAGER_CLIENT_ID clientID,
                                  bool enable);

int32_t daVinci3_GetStillPlaneEnableStatus(WINDOW_MANAGER_CLIENT_ID clientID,
                                           bool *res);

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

  Video Plane Control

*************************************************************************** */

int32_t daVinci3_EnableVideoPlane(WINDOW_MANAGER_CLIENT_ID clientID,
                                  bool enable);

int32_t daVinci3_GetVideoPlaneEnableStatus(WINDOW_MANAGER_CLIENT_ID clientID,
                                           bool *res);

int32_t daVinci3_SetVideoMixWeight(WINDOW_MANAGER_CLIENT_ID clientID,
                                   uint8_t alpha);

int32_t daVinci3_GetVideoMixWeight(WINDOW_MANAGER_CLIENT_ID clientID,
                                   uint8_t *res);

int32_t daVinci3_SetVideoInputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                     int32_t x, int32_t y, int32_t width, int32_t height);

int32_t daVinci3_GetVideoInputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                     int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight);

int32_t daVinci3_SetVideoOutputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                      int32_t x, int32_t y, int32_t width, int32_t height);

int32_t daVinci3_GetVideoOutputWindow(WINDOW_MANAGER_CLIENT_ID clientID,
                                      int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight);

int32_t daVinci3_GetVideoPlaneDimensions(WINDOW_MANAGER_CLIENT_ID clientID,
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


/* ************************************************************************ */

extern int32_t daVinci3_Init (void);
extern const char *daVinci3_errorstr(int32_t err);
extern int32_t daVinci3_GetGlobalPaletteIndexForColor( WINDOW_MANAGER_CLIENT_ID clientID, uint32_t argb, uint32_t *index);
extern uint32_t daVinci3_ARGB2AYUV(uint32_t argb);
extern uint32_t daVinci3_AYUV2ARGB(uint32_t ayuv);

#ifdef __cplusplus
};
#endif

#endif /* __davinciAPI_h__ */
