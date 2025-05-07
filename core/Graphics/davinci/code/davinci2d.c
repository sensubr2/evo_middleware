/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: daVinci2D.c,v 1.24 2005/11/08 16:41:31 james Exp $

*************************************************************************** */

/* #define DAVINCI_DEBUG_TRACE_CALLS */
/* #define DAVINCI_DEBUG_PROFILE_CALLS */

#include <stdlib.h>
#include <string.h>
#include "type.h"
#if API>=40
#include "xtvtypes.h"
#endif
#include "apitype.h"
#include "hditype.h"

#include "apigui.h"
#include "apigfx.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciheap.h"
#include "davinciapi_type.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciwm.h"
#include "davincise.h"
#include "davincidecoder.h"
#include "davinciglob.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "dal_surface.h"
#include "api_cmm.h"
#include "genutil.h"
#include "plane.h"
#include "dal_plane.h"
#include "davinciplane.h"
#include "graphicsstub.h"
#include "davinci_canvascache.h"
#include "davincifm.h"
#include "textrender.h"

#include "davincifm.h"
#include "davinci_profiling.h"
#include "davinci_iframedecoder.h"
#ifdef FEATURE_ANIMAGIK_V3
#include "axaniminterface.h"
#endif
#include "overtfp.h"

#ifdef CDI_IMPLEMENTATION
#include "davinci_compositor.h"
#include "blitter_hw_int.h"
#include "blit_init.h"
#include "cdi_stillplane.h"
#include "cdi_surface.h"
#include "davinci_framegrabber.h"
#endif

#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
#include "schimatextlayoutengine.h"
#endif
#include "davinciintraheader.h"
#ifdef COUNT_CACHE_HITS
extern int char_cache_hits, char_cache_misses ;
extern int alloc_count , free_count , cached_count ;
extern int glyph_cache_hits , glyph_cache_misses ;
#endif

/* Enable this macro to get Dynamic Canvas Diagnostics */
#undef DYNAMIC_CANVAS_DIAGNOSTICS

#if defined(DYNAMIC_CANVAS_DIAGNOSTICS) || defined(GRAPHICS_DYNAMIC_CANVAS_PROFILING)
static void printDynamicCanvasList();
#endif

#ifdef GRAPHICS_DYNAMIC_CANVAS_PROFILING
void enableDynamicCanvasProfiling(SHORT enable);
typedef struct tag_DynamicCanvasProfile
{
    DavinciCanvas   *headCanvas;
    SHORT           intialCount,finalCount;
    ULONG           intialMemory, finalMemory;
}DynamicCanvasProfile;
static DynamicCanvasProfile dynCanvasProfile;
#endif

#ifndef DAVINCI_WM
#define daVinciWM_EnsureExclusive() (ERR_DAVINCI_OK)
#endif

#define __MAX(a, b) (((a) < (b)) ? (b) : (a))
#define __MIN(a, b) (((a) < (b)) ? (a) : (b))
#define __ABS(a)        (((a) < 0) ? -(a) : (a))

#define UNUSED_POLYBUFFER_MAX   (0x80000000)
#define UNUSED_POLYBUFFER_MIN   (0x7FFFFFFF)

#define UNICODE_CHAR_NEW_SHEQEL_SIGN (0x20AA)

#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH (720)
#endif
unsigned short int palette_1555[256]; /* 11Jun07 */

uint32_t gCurrentOSDFormat=0 ;

/* static uint32_t palette_argb8888[256]; */ /* 14th Feb 2008 */

extern uint32_t getFontType(FontTag fonttag);
extern void DestroyAllCanvases(void);
extern void DestroyAllDynamicCanvases(void);

static int32_t destroyCanvas(DavinciCanvas **canvas);
static DavinciDriver* findDriver(uint8_t *ansiName);
static void updateDriverPalette(void);
static int32_t getRectIntersect( int32_t x1, int32_t y1, int32_t w1, int32_t h1,
                          int32_t x2, int32_t y2, int32_t w2, int32_t h2,
                          int32_t *x, int32_t *y, int32_t *w, int32_t *h );
static void fillColorLookupTable( uint8_t *lookup, uint32_t numEntries, uint32_t *table );
static int32_t CanvasLockRequired(DavinciCanvas *source , DavinciCanvas *dest);
static int32_t validateCopyPixelParams(DavinciBlitParam *src, DavinciBlitParam *dst);

static int32_t unLockCanvas(DavinciCanvas *source, DavinciCanvas *dest);
static int32_t lockCanvas(DavinciCanvas *source, DavinciCanvas *dest);
static int32_t destroyCanvas(DavinciCanvas **canvas);
static
BOOLEAN colorTest(uint32_t current, uint32_t test, uint8_t ra, uint8_t ga, uint8_t ba, uint8_t aa);
static int32_t createCanvas(uint8_t *driverType, int32_t x, int32_t y, int32_t width, int32_t height, DavinciCanvas **returnResult);
static int32_t createExactMatchFont(FontData *fontData);

typedef int32_t (*renderGlyphFp)(DavinciCanvas *canvas, int32_t x, int32_t y, Glyph *glyph,
                                 int32_t overlap, uint32_t width, uint8_t enable_cache);

static int32_t updateCanvasFontList( DavinciCanvas *canvas, DavinciFont **font);
static int32_t daVinci2D_LockCanvasList(uint16_t timeout);
static void daVinci2D_UnLockCanvasList(void);
static uint32_t findDavinciColorInPalette(uint32_t argb);
static void mapAppBlitModeToDaVinci(DavinciBlitParam *dst);
static int32_t softwareResize(DavinciBlitParam *src, DavinciBlitParam *dst);
static int32_t clipFillPositiveRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
static BOOLEAN translateOriginAndClip(DavinciCanvas *canvas, int32_t *x, int32_t *y, int32_t *width, int32_t *height);
static int32_t addFillOperation(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color, DavinciRect *dirtyRect, BOOLEAN *isOpAdded);
static int32_t fillOperation(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color);
static int32_t addBlitOperation(DavinciCanvas *src, int32_t sx, int32_t sy,
                                int32_t sw, int32_t sh,
                                DavinciCanvas *dst, int32_t dx, int32_t dy,
                                int32_t dw , int32_t dh ,
                                int32_t blitparam, int32_t blitmode,
                                DavinciRect *dirtyRect, BOOLEAN *isOpAdded);

void scale_blit_data(uint8_t *source, int32_t sourceWidth, uint8_t *dest, int32_t destWidth, int32_t bytesPerPixel);
#if defined (CDI_IMPLEMENTATION) && !defined (GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER)
static int32_t blitterSW_ResizeAreaCanvasToStillPlaneBuffer(hDavinciCanvas srcCanvas,int32_t sx, int32_t sy,int32_t sw, int32_t sh,int32_t dx, int32_t dy,int32_t dw, int32_t dh, uint8_t globalAlpha);
#endif

#ifdef GRAPHICS_TWO_PASS_VIDEO_FRAME_CAPTURE
static int32_t blitFromSurfaceToCanvasTwoPass(DavinciBlitDataParams *src, DavinciCanvas *dst,
                                        DavinciRect *dstOpArea, ULONG blitParam,
                                        ULONG blitMode);
#endif /* GRAPHICS_TWO_PASS_VIDEO_FRAME_CAPTURE */

static int32_t blitFromSurfaceToCanvas( SurfaceID sourceID, DavinciRect *inputRect,
												DavinciCanvas *DestCanvas, DavinciRect *outputRect,
												uint32_t blitParam, uint32_t blitMode );

/* ***************************************************************************

  Global Data

*************************************************************************** */
static DavinciCanvas        *canvas_list        =   NULL;
DavinciCanvas *dynamic_canvas_list_head = NULL;

static DavinciLayer         *layer_list         =   NULL;
static DavinciTiledLayer    *tiled_layer_list   =   NULL;
static DavinciFont          *font_list          =   NULL;

static int32_t              outputScreenWidth, outputScreenHeight;

static int32_t          curvePointsX[360];
static int32_t          curvePointsY[360];
static int32_t          curveLastWidth      =   -1;
static int32_t          curveLastHeight     =   -1;
/* Semaphore for protection of canvas list for synchronous and asynchronous
 * request
 */
static OS_EVENT *f_canvasListSem = NULL;

static OSDYUVCOLOUR ayuv_palette[256];


OSDYUVCOLOUR   *pg_ayuv_palette  = ayuv_palette;
extern OSDYUVCOLOUR *osd_palette;



#define         TRIG_FP_RATIO       (15)

static const int32_t    sineTable[360]  =   {
    0, 571, 1143, 1714, 2285, 2855, 3425, 3993, 4560, 5126, 5690,
    6252, 6812, 7371, 7927, 8480, 9032, 9580, 10125, 10668,
    11207, 11743, 12275, 12803, 13327, 13848, 14364, 14876,
    15383, 15886, 16383, 16876, 17364, 17846, 18323, 18794,
    19260, 19720, 20173, 20621, 21062, 21497, 21926, 22347,
    22762, 23170, 23571, 23964, 24351, 24730, 25101, 25465,
    25821, 26169, 26509, 26841, 27165, 27481, 27788, 28087,
    28377, 28659, 28932, 29196, 29451, 29697, 29935, 30163,
    30381, 30591, 30791, 30982, 31164, 31336, 31498, 31651,
    31794, 31928, 32051, 32165, 32270, 32364, 32449, 32523,
    32588, 32643, 32688, 32723, 32748, 32763, 32768, 32763,
    32748, 32723, 32688, 32643, 32588, 32523, 32449, 32364,
    32270, 32165, 32051, 31928, 31794, 31651, 31498, 31336,
    31164, 30982, 30791, 30591, 30381, 30163, 29935, 29697,
    29451, 29196, 28932, 28659, 28377, 28087, 27788, 27481,
    27165, 26841, 26509, 26169, 25821, 25465, 25101, 24730,
    24351, 23964, 23571, 23170, 22762, 22347, 21926, 21497,
    21062, 20621, 20173, 19720, 19260, 18794, 18323, 17846,
    17364, 16876, 16384, 15886, 15383, 14876, 14364, 13848,
    13327, 12803, 12275, 11743, 11207, 10668, 10125, 9580,
    9032, 8480, 7927, 7371, 6812, 6252, 5690, 5126, 4560,
    3993, 3425, 2855, 2285, 1714, 1143, 571, 0, -571, -1143,
    -1714, -2285, -2855, -3425, -3993, -4560, -5126, -5690,
    -6252, -6812, -7371, -7927, -8480, -9032, -9580, -10125,
    -10668, -11207, -11743, -12275, -12803, -13327, -13848,
    -14364, -14876, -15383, -15886, -16383, -16876, -17364,
    -17846, -18323, -18794, -19260, -19720, -20173, -20621,
    -21062, -21497, -21926, -22347, -22762, -23170, -23571,
    -23964, -24351, -24730, -25101, -25465, -25821, -26169,
    -26509, -26841, -27165, -27481, -27788, -28087, -28377,
    -28659, -28932, -29196, -29451, -29697, -29935, -30163,
    -30381, -30591, -30791, -30982, -31164, -31336, -31498,
    -31651, -31794, -31928, -32051, -32165, -32270, -32364,
    -32449, -32523, -32588, -32643, -32688, -32723, -32748,
    -32763, -32768, -32763, -32748, -32723, -32688, -32643,
    -32588, -32523, -32449, -32364, -32270, -32165, -32051,
    -31928, -31794, -31651, -31498, -31336, -31164, -30982,
    -30791, -30591, -30381, -30163, -29935, -29697, -29451,
    -29196, -28932, -28659, -28377, -28087, -27788, -27481,
    -27165, -26841, -26509, -26169, -25821, -25465, -25101,
    -24730, -24351, -23964, -23571, -23170, -22762, -22347,
    -21926, -21497, -21062, -20621, -20173, -19720, -19260,
    -18794, -18323, -17846, -17364, -16876, -16384, -15886,
    -15383, -14876, -14364, -13848, -13327, -12803, -12275,
    -11743, -11207, -10668, -10125, -9580, -9032, -8480,
    -7927, -7371, -6812, -6252, -5690, -5126, -4560, -3993,
    -3425, -2855, -2285, -1714, -1143, -571
};

/* ***************************************************************************

  Drivers

*************************************************************************** */
extern DavinciDriver davinciDriver_anim;
extern DavinciDriver davinciDriver_null;
extern DavinciDriver davinciDriver_onscreen;
extern DavinciDriver davinciDriver_offscreen;
extern DavinciDriver davinciDriver_shadow;
extern DavinciDriver davinciDriver_stillplane;
extern DavinciDriver davinciDriver_memory_palette_8;
extern DavinciDriver davinciDriver_memory_palette_8_sd;
extern DavinciDriver davinciDriver_memory_argb_4444;
extern DavinciDriver davinciDriver_memory_abgr_4444;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
extern DavinciDriver davinciDriver_memory_rgba_4444;
#endif
extern DavinciDriver davinciDriver_memory_argb_1555; /* Balaguru - 1555ARGB */
extern DavinciDriver davinciDriver_memory_argb_32;
extern DavinciDriver davinciDriver_memory_argb_32_premult;
extern DavinciDriver davinciDriver_memory_ayuv;
extern DavinciDriver davinciDriver_window;
extern DavinciDriver davinciDriver_osd1;
extern DavinciDriver davinciDriver_osd1_offscreen;
extern DavinciDriver davinciDriver_osd2;
extern DavinciDriver davinciDriver_osd2_offscreen;
extern int32_t  davinciDriver_onscreen_max_width;
extern int32_t  davinciDriver_onscreen_max_height;
extern int32_t  davinciDriver_offscreen_max_width;
extern int32_t  davinciDriver_offscreen_max_height;

BOOLEAN daVinci2D_FontExist(DavinciFont *font);
/* PICK ONE ...... */

#if 1
/* Set DYNAMIC canvases matching OSD */
static DavinciDriver *DriverToUseForDynamic = NULL;
#else
/* force DYNAMIC canvases to 256 color */
static DavinciDriver *DriverToUseForDynamic = &davinciDriver_memory_palette_8;
#endif

#ifdef GIFDECODE_USED
extern ImageDecoderClass *decoder_AGIF;
#define DECODER_CLASS_IS_AGIF(x) x == decoder_AGIF
#else
#define DECODER_CLASS_IS_AGIF(x) 0
#endif

static
int32_t checkDynamicProxy(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    if (DriverToUseForDynamic == NULL)
    {
        DriverToUseForDynamic = findDriver((uint8_t*)"VISIBLE_SCREEN");

        if (DriverToUseForDynamic == NULL)
        {
#ifdef DAVINCI_DYNAMIC_OSD_PLANES   /* Temporary hack: Will work with only in premult .Change the function to get the system pixel format   */
           DriverToUseForDynamic = findDriver( (uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_32_PREMULT");
           DBG((CVR_ERR, MOD_DV3, "**** FEATURE_DYNAMIC_PLANES enabled. Works only with premult ***** \n"));
#else
            rc = ERR_DAVINCI_BADDRIVER; /* didn't find dynamic driver which matches OSD */
#endif
        } else if (DriverToUseForDynamic->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED)
        {
            DriverToUseForDynamic = findDriver((uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_32");
        }else if (DriverToUseForDynamic->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT )
        {
            DriverToUseForDynamic = findDriver( (uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_32_PREMULT");
        } else if (DriverToUseForDynamic->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_AYUV)
        {
            DriverToUseForDynamic = findDriver((uint8_t*)"DYNAMIC_MEMORY_PIXEL_AYUV");
        } else if (DriverToUseForDynamic->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED)
        {
            DriverToUseForDynamic = findDriver((uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_4444");
        } else if (DriverToUseForDynamic->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED)
        {
            DriverToUseForDynamic = findDriver((uint8_t*)"DYNAMIC_MEMORY_PIXEL_ABGR_4444");

        } else if (DriverToUseForDynamic->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED) /* Balaguru - 1555ARGB */
        {
            DriverToUseForDynamic = findDriver((uint8_t*)"DYNAMIC_MEMORY_PIXEL_ARGB_1555");
        }
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
        else if (DriverToUseForDynamic->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED)
        {
            DriverToUseForDynamic = findDriver((uint8_t*)"DYNAMIC_MEMORY_PIXEL_RGBA_4444");
        }
#endif
        else
        {
            DriverToUseForDynamic = findDriver((uint8_t*)"DYNAMIC_MEMORY_PIXEL_256_PALETTE");
        }
    }
    return rc;
}

static
int32_t dynamic_Create(DavinciCanvas *canvas, int32_t x, int32_t y,
                       int32_t width, int32_t height)
{
    int32_t rc = checkDynamicProxy();
    canvas->driver = DriverToUseForDynamic;
    rc = canvas->driver->pfCreate(canvas, x, y, width, height);
    return rc;
}

static
int32_t dynamic_BytesPerPixel(void)
{
    checkDynamicProxy();
    return DriverToUseForDynamic->pfBytesPerPixel();
}

static DavinciDriver davinciDriver_memory = {
    (uint8_t*)"DYNAMIC_MEMORY",
    0,
    DRIVER_TYPE_DYNAMIC,
    NULL, NULL, dynamic_BytesPerPixel, NULL, NULL,
    NULL, dynamic_Create, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL, NULL, NULL,
    NULL, NULL, NULL, NULL
};

static BOOLEAN isDriverDynamic(uint8_t *driverName)
{
    if (strcmp((char *)davinciDriver_memory.ansiName, (char *)driverName) == 0)
        return TRUE;
    else
        return FALSE;
}

static DavinciDriver *haldrivers[]  = {
#ifdef HDI_IMPLEMENTATION
    &davinciDriver_onscreen,
    &davinciDriver_offscreen,
    &davinciDriver_osd1,
    &davinciDriver_osd1_offscreen,

    &davinciDriver_osd2,
    &davinciDriver_osd2_offscreen,
#endif
    &davinciDriver_memory,
#if GRAPHICS_OSD_PIXEL_FORMAT != OSD_PIXEL_FORMAT_PALETTE
	&davinciDriver_memory_argb_32_premult,
    &davinciDriver_memory_argb_32,
	&davinciDriver_memory_ayuv,
    &davinciDriver_memory_argb_4444,
    &davinciDriver_memory_abgr_4444,
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    &davinciDriver_memory_rgba_4444,
#endif
    &davinciDriver_memory_argb_1555, /* Balaguru - 1555ARGB */
#endif
    &davinciDriver_memory_palette_8,
    &davinciDriver_memory_palette_8_sd,
#ifdef DAVINCI_WM
    &davinciDriver_window,
#endif
#ifdef DAVINCI_SHADOW_OSD
    &davinciDriver_shadow,
#endif
    &davinciDriver_stillplane,
    &davinciDriver_anim,
    &davinciDriver_null,
};

static
DavinciDriver *findDriver(uint8_t *ansiName)
{
    DavinciDriver *driver = NULL;
    unsigned int i = 0;
    for (i = 0; i < sizeof(haldrivers) / sizeof(DavinciDriver*); i++)
    {
        if (haldrivers[i]->ansiName != NULL)
        {
            if (!strcmp( (char *)(haldrivers[i]->ansiName), (char *)ansiName))
            {
                driver = haldrivers[i];
                break;
            }
        }
    }

    if (driver == NULL)
    {
        DBG((CVR_API, MOD_DV3, "findDriver(): DavinciPlane_findPlaneDynamicDriver: \"%s\"\n",ansiName));
        driver = DavinciPlane_findPlaneDynamicDriver(ansiName);
    }
    return driver;
 }





/* ***************************************************************************

  Palette Stuff (internal)

*************************************************************************** */

static uint8_t palette_alpha[256];
static uint8_t palette_red[256];
static uint8_t palette_green[256];
static uint8_t palette_blue[256];

int32_t daVinci2D_GetOSDFormat(uint32_t *OSD_Format)
{
    return cdi_getosdformat(OSD_Format);
}

int32_t daVinci2D_GetBytesPerPixel(uint32_t osdFormat)
{
    int32_t osdBpp = 0;
    switch(osdFormat)
    {
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            osdBpp = BYTES_PER_PIXEL_ARGB32;
            break;
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            osdBpp = BYTES_PER_PIXEL_CLUT8;
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
            osdBpp = BYTES_PER_PIXEL_ARGB1555;
            break;
        case DAVINCI_PIXEL_FORMAT_RGB565_PACKED:
            osdBpp = BYTES_PER_PIXEL_RGB565;
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            osdBpp = BYTES_PER_PIXEL_ARGB4444;
            break;
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
            osdBpp = BYTES_PER_PIXEL_ABGR4444;
            break;
        case DAVINCI_PIXEL_FORMAT_AYUV:
            osdBpp = BYTES_PER_PIXEL_AYUV;
            break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
            osdBpp = BYTES_PER_PIXEL_RGBA4444;
            break;
#endif
        default:
            break;
    }
    return osdBpp;
}

int32_t davinci2D_GetDALPixelFormat(uint32_t davinciPixelFormat)
{
    return getDALPixelFormat(davinciPixelFormat);
}

int32_t daVinci2D_OnscreenLock(uint16_t timeout)
{
	int32_t rc = ERR_DAVINCI_FAILED;
	rc = cdi_refreshLock(timeout);
	if(rc == ERR_DAVINCI_OK)
	{
		rc = freezeOSD();
		cdi_refreshUnLock();
	}
	DBG((CVR_API, MOD_DV3,  "daVinci2D_OnscreenLock(), Return Val= %d", rc));
    return rc;
}
int32_t daVinci2D_OnscreenUnLock(void)
{
	int32_t rc = ERR_DAVINCI_FAILED;
	rc = cdi_refreshLock(0);
	if(rc == ERR_DAVINCI_OK)
	{
		rc = unfreezeOSD();
		cdi_refreshUnLock();
	}
	DBG((CVR_API, MOD_DV3,  "daVinci2D_OnscreenUnLock(), Return Val = %d", rc));
    return rc;
}

/* static int private_palette = DAVINCI_USER_PALETTE; */

/* called from drivers */
void *daVinci2D_DriverHook_pixelEncodingTranslation(DavinciCanvas *sCanvas, void *source, int32_t numpixels,
                                                    DavinciCanvas *dCanvas, void *dest)
{
    uint32_t scolor = sCanvas->driver->pfGetPixelFormat();
    uint32_t dcolor = dCanvas->driver->pfGetPixelFormat();

    if (scolor == dcolor) return source;

    if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_CLUT8))
    {
        uint16_t *s = (uint16_t*)source;
        uint8_t  *d = (uint8_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = findDavinciColorInPalette(*s++);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED))
    {
        uint16_t *s = (uint16_t*)source;
        uint32_t  *d = (uint32_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_YUV))
    {
        uint16_t    *s  =   (uint16_t*)source;
        uint8_t     *d  =   (uint8_t*)dest;
        uint32_t    t;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            t = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            *d++ = ((t>>16)&255);
            *d++ = ((t>> 8)&255);
            *d++ = ((t    )&255);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_CLUT8) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED))
    {
        uint8_t  *s = (uint8_t*)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            int i = *s++;
            uint32_t pix = ((palette_alpha[i]<<24) | (palette_red[i]<<16) | (palette_green[i]<<8) | palette_blue[i]);
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED))
    {
        uint32_t  *s = (uint32_t*)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, *s++);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_YUV) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED))
    {
        uint8_t *s  =   (uint8_t*)source;
        uint16_t *d =   (uint16_t*)dest;
        while (numpixels > 0)
        {
            uint32_t pix;
            pix = 0xFF000000 | (s[0] << 16) | (s[1] << 8) | s[2];
            s+=3;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            pix = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    }else if ((scolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_CLUT8))
    {
        uint16_t *s = (uint16_t*)source;
        uint8_t  *d = (uint8_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, *s);
            *d++ = findDavinciColorInPalette(*s++);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED))
    {
        uint16_t *s = (uint16_t *)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED))
    {
        uint16_t *s = (uint16_t*)source;
        uint32_t  *d = (uint32_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_YUV))
    {
        uint16_t    *s  =   (uint16_t*)source;
        uint8_t     *d  =   (uint8_t*)dest;
        uint32_t    t;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            t = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            *d++ = ((t>>16)&255);
            *d++ = ((t>> 8)&255);
            *d++ = ((t    )&255);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_CLUT8) && (dcolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED))
    {
        uint8_t  *s = (uint8_t*)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            int i = *s++;
            uint32_t pix = ((palette_alpha[i]<<24) | (palette_blue[i]<<16) | (palette_green[i]<<8) | palette_red[i]);
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED))
    {
        uint16_t *s = (uint16_t *)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED))
    {
        uint32_t  *s = (uint32_t*)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, *s++);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_YUV) && (dcolor == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED))
    {
        uint8_t *s  =   (uint8_t*)source;
        uint16_t *d =   (uint16_t*)dest;
        while (numpixels > 0)
        {
            uint32_t pix;
            pix = 0xFF000000 | (s[0] << 16) | (s[1] << 8) | s[2];
            s+=3;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            pix = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_CLUT8)) /* Balaguru - 1555ARGB */
    {
        uint16_t *s = (uint16_t*)source;
        uint8_t  *d = (uint8_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = (uint32_t)*s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = (uint8_t)findDavinciColorInPalette(pix);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED))
    {
        uint16_t *s = (uint16_t*)source;
        uint32_t  *d = (uint32_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = (uint32_t)*s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_YUV))
    {
        uint16_t  *s  =   (uint16_t*)source;
        uint8_t    *d  =   (uint8_t*)dest;
        uint32_t  t;
        while (numpixels > 0)
        {
            uint32_t pix = (uint32_t)*s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            t = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            *d++ = ((t>>16) & 255);
            *d++ = ((t>> 8) & 255);
            *d++ = ((t ) & 255);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_CLUT8) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED))
    {
        uint8_t  *s = (uint8_t*)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            int i = *s++;
            uint32_t pix = ((palette_alpha[i]<<24) | (palette_red[i]<<16) | (palette_green[i]<<8) | palette_blue[i]);
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED))
    {
        uint32_t  *s = (uint32_t*)source;
        uint16_t *d = (uint16_t *)dest;
        while (numpixels > 0)
        {
            *d++ = dCanvas->driver->pfToDriverColor(dCanvas, *s++);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_YUV) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED))
    {
        uint8_t *s  =   (uint8_t*)source;
        uint16_t *d =   (uint16_t*)dest;
        while (numpixels > 0)
        {
            uint32_t pix;
            pix = 0xFF000000 | (s[0] << 16) | (s[1] << 8) | s[2];
            s+=3;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            pix = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_CLUT8))
    {
        uint32_t *s = (uint32_t*)source;
        uint8_t  *d = (uint8_t *)dest;
        while (numpixels > 0)
        {
            *d++ = findDavinciColorInPalette(*s++);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_CLUT8) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED))
    {
        uint8_t  *s = (uint8_t*)source;
        uint32_t *d = (uint32_t *)dest;
        while (numpixels > 0)
        {
            int i = *s++;
            *d++ = ((palette_alpha[i]<<24) | (palette_red[i]<<16) | (palette_green[i]<<8) | palette_blue[i]);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_CLUT8) && (dcolor == DAVINCI_PIXEL_FORMAT_YUV))
    {
        uint8_t *s  =   (uint8_t*)source;
        uint8_t *d  =   (uint8_t*)dest;
        uint32_t t;
        while (numpixels > 0)
        {
            int i = *s++;
            t = dCanvas->driver->pfToDriverColor(dCanvas, (palette_alpha[i]<<24)|(palette_red[i]<<16)|(palette_green[i]<<8)|palette_blue[i]);
            *d++ = ((t>>16)&255);
            *d++ = ((t>> 8)&255);
            *d++ = ((t)&255);
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_YUV) && (dcolor == DAVINCI_PIXEL_FORMAT_CLUT8))
    {
        uint8_t *s  =   (uint8_t*)source;
        uint8_t *d  =   (uint8_t*)dest;
        while (numpixels > 0)
        {
            uint32_t pix;
            pix = 0xFF000000 | (s[0] << 16) | (s[1] << 8) | s[2];
            s+=3;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            pix = dCanvas->driver->pfToDriverColor(dCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    } else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_YUV))
    {
        uint32_t    *s  =   (uint32_t*)source;
        uint8_t     *d  =   (uint8_t*)dest;
        uint32_t    t;
        while (numpixels > 0)
        {
            t = dCanvas->driver->pfToDriverColor(dCanvas, *s++);
            *d++ = ((t>>16)&255);
            *d++ = ((t>> 8)&255);
            *d++ = ((t)&255);
            numpixels--;
        }
    }
    /* Start  : This part of code is not tested because currently we are not supporting canvases of diferent pixel format*/
    else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED))
    {
        uint32_t *s = (uint32_t *)source;
        uint32_t *d = (uint32_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    }
    else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT))
    {
        uint32_t *s = (uint32_t *)source;
        uint32_t *d = (uint32_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = dCanvas->driver->pfToDriverColor(sCanvas, pix);
            *d++ = pix;
            numpixels--;
        }
    }
    else if ((scolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT) && (dcolor == DAVINCI_PIXEL_FORMAT_CLUT8))
    {
        uint32_t *s = (uint32_t *)source;
        uint8_t *d = (uint8_t *)dest;
        while (numpixels > 0)
        {
            uint32_t pix = *s++;
            pix = sCanvas->driver->pfToARGBColor(sCanvas, pix);
            *d++ = findDavinciColorInPalette(pix);
            numpixels--;
        }
    }
    else if ((scolor == DAVINCI_PIXEL_FORMAT_CLUT8) && (dcolor == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT))
    {
        uint8_t *s  =   (uint8_t *)source;
        uint32_t *d = (uint32_t *)dest;
        uint32_t argb;
        while (numpixels > 0)
        {
            int i = *s++;
            argb = ((palette_alpha[i]<<24) | (palette_red[i]<<16) | (palette_green[i]<<8) | palette_blue[i]);
            *d++ = dCanvas->driver->pfToDriverColor(sCanvas, argb);
            numpixels--;
        }
    }    /* End  : This part of code is not tested because currently we are not supporting canvases of diferent pixel format*/
    else
    {
        DBG((CVR_WRN, MOD_DV3, "Warning: GFX corrupt, davinci cannot convert colorspace %d to %d\n", scolor, dcolor));
    }
    return dest;
}

/* called from drivers */
uint32_t daVinci2D_DriverHook_getColorFromIndex(uint32_t i)
{
    return (palette_alpha[i]<<24) | (palette_red[i]<<16) | (palette_green[i]<<8) | palette_blue[i];
}

/* called from drivers */
uint32_t daVinci2D_DriverHook_getGlobalPaletteIndexForColor(uint32_t argb)
{
    return findDavinciColorInPalette(argb);
}

/* called from drivers */
void daVinci2D_DriverHook_getSystemPalettePointers(uint8_t **palpha,
                                                    uint8_t **pred,
                                                    uint8_t **pgreen,
                                                    uint8_t **pblue)
{
    if (palpha != NULL) palpha[0] = palette_alpha;
    if (pred   != NULL) pred[0]   = palette_red;
    if (pgreen != NULL) pgreen[0] = palette_green;
    if (pblue  != NULL) pblue[0]  = palette_blue;
}

/* forward ref */
static void setEntireDavinciPalette(uint8_t *alpha, uint8_t *red, uint8_t *green, uint8_t *blue, int32_t tellDrivers);
static void readEntireDavinciPalette(uint8_t *alpha, uint8_t *red, uint8_t *green, uint8_t *blue);

#define NUM_CLUT_CACHE_ENTRIES      (256)

typedef struct ClutCacheEntry
{
    struct      ClutCacheEntry *prev;
    struct      ClutCacheEntry *next;
    uint32_t        match;      /* how far out from ARGB is the color at index ? */
    uint32_t        argb;       /* ARGB value of matched color */
    uint8_t         index;      /* Palette index for this color */
} ClutCacheEntry;

static ClutCacheEntry *clut_head = NULL;
static ClutCacheEntry *clut_tail = NULL;

static ClutCacheEntry clutCache[NUM_CLUT_CACHE_ENTRIES];

static
void resetClutCache(void)
{
    int i;

    clut_head = clutCache;
    clut_tail = &clutCache[NUM_CLUT_CACHE_ENTRIES-1];

    for (i = 0; i < NUM_CLUT_CACHE_ENTRIES; i ++)
    {
        if (i != 0)
            clutCache[i].prev = &clutCache[i-1];
        else
            clutCache[i].prev = NULL;

        if (i != (NUM_CLUT_CACHE_ENTRIES-1))
            clutCache[i].next = &clutCache[i+1];
        else
            clutCache[i].next = NULL;

        clutCache[i].match = 0xFFFFFFFF;
        clutCache[i].argb  = 0x00000000;
        clutCache[i].index = 0x00;
    }
}
#if 0
static
void promoteCacheEntry(ClutCacheEntry *e)
{
    if (e == clut_head) return;

    if (e == clut_tail)
    {
        clut_tail = e->prev;
        clut_tail->next = NULL;
    } else {
        e->prev->next = e->next;
        e->next->prev = e->prev;
    }
    e->prev = NULL;
    e->next = clut_head;
    clut_head->prev = e;
    clut_head = e;
}

static
int findCacheMatch(uint32_t argb, uint8_t *rColor, uint32_t *rMatch)
{
    ClutCacheEntry *cc = clut_head;
    while (cc != NULL)
    {
        if (cc->argb == argb)
        {
            *rColor = cc->index;
            *rMatch = cc->match;
            promoteCacheEntry(cc);
            return 1;
        }
        cc = cc->next;
    }
    return 0;
}

static
void addToCache(uint32_t argb, uint8_t index_clutcash, uint32_t match)
{
    ClutCacheEntry *cc = clut_tail;

    cc->match   =   match;
    cc->argb    =   argb;
    cc->index   =   index_clutcash;
    promoteCacheEntry(cc);
}

static
void findColor(uint8_t min_alpha, uint8_t max_alpha, uint32_t argb,
               uint8_t *rColor, uint32_t *rMatch)
{
    if (findCacheMatch(argb, rColor, rMatch))
        return;

    /* do look up */
    {
        int     a   =   (argb>>24) & 255;
        int     r   =   (argb>>16) & 255;
        int     g   =   (argb>>8)  & 255;
        int     b   =   (argb) & 255;

        uint32_t    match   =   0xFFFFFFFF;
        uint8_t     color   =   0;

        int     i;

        for (i = 1; i < 256; i ++)
        {
            if ((palette_alpha[i] >= min_alpha) &&
                (palette_alpha[i] <= max_alpha))
            {
                uint32_t    diff    =   0;

                /* calculate difference */
                diff += __ABS(palette_red[i] - r) * 153;
                diff += __ABS(palette_green[i] - g) * 127;
                diff += __ABS(palette_blue[i] - b) * 101;

                if (diff < match)
                {
                    color = (uint8_t)i;
                    match = diff;
                }
            }
        }

        if(match > 0 && private_palette < 256)
        {
            match = 0;
            color = private_palette++;

            palette_red[color] = r;
            palette_green[color] = g;
            palette_blue[color] = b;
            palette_alpha[color] = a;

            updateDriverPalette();
        }

        if (rMatch != NULL) *rMatch = match;
        if (rColor != NULL) *rColor = color;
    }

    /* write back to cache */
    addToCache(argb, *rColor, *rMatch);
}
#endif
/* ------------------------ END: PALETTE LOOKUP ------------------------ */

#define square(x) ((x)*(x))

/* Match a color to the closest palette color using the same method as
   Core4.2.  Return index of closest match and matched color in
   *found. */
uint8_t
daVinci2D_findColorCore42(uint32_t argb, uint32_t *found)
{

    uint8_t a = (argb>>24) & 255;
    uint8_t r = (argb>>16) & 255;
    uint8_t g = (argb>>8)  & 255;
    uint8_t b = (argb) & 255;

    uint32_t    match   =   0xFFFFFFFF;
    uint8_t     color   =   0;

    int     i;

/* extern void __stdcall OutputDebugStringA(const char *lpOutputString);
OutputDebugStringA("daVinci2D_findColorCore42 \n");*/


/*sprintf(buf,"Looking for - %d, %d, %d, %d\n", a, r, g, b);
OutputDebugStringA(buf);*/

    for (i = 1; i < 256; i ++)
    {
        uint32_t diff = 0;

/* sprintf(buf,"%d, %d, %d, %d \n", palette_alpha[i], palette_red[i], palette_green[i], palette_blue[i]);
OutputDebugStringA(buf);*/

        if(r == palette_red[i] && g == palette_green[i] && b == palette_blue[i] && a == palette_alpha[i])
        {
            color = i;
            break;
        }

        diff += square(r - palette_red[i]);
        diff += square(g - palette_green[i]);
        diff += square(b - palette_blue[i]);
        diff += square(a - palette_alpha[i]);

        if (diff < match)
        {
            color = (uint8_t)i;
            match = diff;
        }
    }

    if (found != NULL)
    {
        *found = (palette_alpha[color] << 24) | (palette_red[color] << 16) |
            (palette_green[color] << 8) | palette_blue[color];

    }




    return color;
}

static uint32_t findDavinciColorInPalette(uint32_t argb)
{
    uint8_t reqAlpha = argb >> 24;


	if (reqAlpha == 0)
        return 0;

    return daVinci2D_findColorCore42(argb, NULL);

#if 0

    if(daVinciGLOB_GetFeaturesMask() & DAVINCI_FEATURE_LEGACY_COLOR_MATCHING)
    {
        return daVinci2D_findColorCore42(argb, NULL);
    }

    if(reqAlpha == 255)
    {
        amin = 255;
        amax = 255;
    }
    else
    {
        amin = reqAlpha - 64;
        amax = reqAlpha + 64;
        if(amin < 0)
            amin = 0;
        if(amax > 255)
            amax = 255;
    }

    findColor(amin, amax, argb, &rc, &m);
    return rc;
#endif
}

static const uint8_t defPal[]   =   {
/* Color 0 - transparent black - enforced - used for sprite masking */
0x00, 0x00, 0x00, 0x00,
/* Color 1..10 - extra gray shades to bulk out the web safe (greys are common) */
0xFF, 0x11, 0x11, 0x11, 0xFF, 0x22, 0x22, 0x22, 0xFF, 0x44, 0x44, 0x44,
0xFF, 0x55, 0x55, 0x55, 0xFF, 0x77, 0x77, 0x77, 0xFF, 0x88, 0x88, 0x88, 0xFF, 0xAA, 0xAA, 0xAA,
0xFF, 0xBB, 0xBB, 0xBB, 0xFF, 0xDD, 0xDD, 0xDD, 0xFF, 0xEE, 0xEE, 0xEE,
/* Color 11.15 - some shades of blue to fill in gaps (we use blue a lot in TV) */
0xFF, 0x00, 0x00, 0x1A,
0xFF, 0x00, 0x00, 0x4D, 0xFF, 0x00, 0x00, 0x80, 0xFF, 0x00, 0x00, 0xB3, 0xFF, 0x00, 0x00, 0xE6,
/* Color 16 to 39 - spare */
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,
0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00,

/* Web safe palette - opaque 216 colors from 40 to 255 */
0xFF, 0x00, 0x00, 0x00, 0xFF, 0x00, 0x00, 0x33, 0xFF, 0x00, 0x00, 0x66, 0xFF, 0x00, 0x00, 0x99,
0xFF, 0x00, 0x00, 0xCC, 0xFF, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x33, 0x00, 0xFF, 0x00, 0x33, 0x33,
0xFF, 0x00, 0x33, 0x66, 0xFF, 0x00, 0x33, 0x99, 0xFF, 0x00, 0x33, 0xCC, 0xFF, 0x00, 0x33, 0xFF,
0xFF, 0x00, 0x66, 0x00, 0xFF, 0x00, 0x66, 0x33, 0xFF, 0x00, 0x66, 0x66, 0xFF, 0x00, 0x66, 0x99,
0xFF, 0x00, 0x66, 0xCC, 0xFF, 0x00, 0x66, 0xFF, 0xFF, 0x00, 0x99, 0x00, 0xFF, 0x00, 0x99, 0x33,
0xFF, 0x00, 0x99, 0x66, 0xFF, 0x00, 0x99, 0x99, 0xFF, 0x00, 0x99, 0xCC, 0xFF, 0x00, 0x99, 0xFF,
0xFF, 0x00, 0xCC, 0x00, 0xFF, 0x00, 0xCC, 0x33, 0xFF, 0x00, 0xCC, 0x66, 0xFF, 0x00, 0xCC, 0x99,
0xFF, 0x00, 0xCC, 0xCC, 0xFF, 0x00, 0xCC, 0xFF, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x00, 0xFF, 0x33,
0xFF, 0x00, 0xFF, 0x66, 0xFF, 0x00, 0xFF, 0x99, 0xFF, 0x00, 0xFF, 0xCC, 0xFF, 0x00, 0xFF, 0xFF,
0xFF, 0x33, 0x00, 0x00, 0xFF, 0x33, 0x00, 0x33, 0xFF, 0x33, 0x00, 0x66, 0xFF, 0x33, 0x00, 0x99,
0xFF, 0x33, 0x00, 0xCC, 0xFF, 0x33, 0x00, 0xFF, 0xFF, 0x33, 0x33, 0x00, 0xFF, 0x33, 0x33, 0x33,
0xFF, 0x33, 0x33, 0x66, 0xFF, 0x33, 0x33, 0x99, 0xFF, 0x33, 0x33, 0xCC, 0xFF, 0x33, 0x33, 0xFF,
0xFF, 0x33, 0x66, 0x00, 0xFF, 0x33, 0x66, 0x33, 0xFF, 0x33, 0x66, 0x66, 0xFF, 0x33, 0x66, 0x99,
0xFF, 0x33, 0x66, 0xCC, 0xFF, 0x33, 0x66, 0xFF, 0xFF, 0x33, 0x99, 0x00, 0xFF, 0x33, 0x99, 0x33,
0xFF, 0x33, 0x99, 0x66, 0xFF, 0x33, 0x99, 0x99, 0xFF, 0x33, 0x99, 0xCC, 0xFF, 0x33, 0x99, 0xFF,
0xFF, 0x33, 0xCC, 0x00, 0xFF, 0x33, 0xCC, 0x33, 0xFF, 0x33, 0xCC, 0x66, 0xFF, 0x33, 0xCC, 0x99,
0xFF, 0x33, 0xCC, 0xCC, 0xFF, 0x33, 0xCC, 0xFF, 0xFF, 0x33, 0xFF, 0x00, 0xFF, 0x33, 0xFF, 0x33,
0xFF, 0x33, 0xFF, 0x66, 0xFF, 0x33, 0xFF, 0x99, 0xFF, 0x33, 0xFF, 0xCC, 0xFF, 0x33, 0xFF, 0xFF,
0xFF, 0x66, 0x00, 0x00, 0xFF, 0x66, 0x00, 0x33, 0xFF, 0x66, 0x00, 0x66, 0xFF, 0x66, 0x00, 0x99,
0xFF, 0x66, 0x00, 0xCC, 0xFF, 0x66, 0x00, 0xFF, 0xFF, 0x66, 0x33, 0x00, 0xFF, 0x66, 0x33, 0x33,
0xFF, 0x66, 0x33, 0x66, 0xFF, 0x66, 0x33, 0x99, 0xFF, 0x66, 0x33, 0xCC, 0xFF, 0x66, 0x33, 0xFF,
0xFF, 0x66, 0x66, 0x00, 0xFF, 0x66, 0x66, 0x33, 0xFF, 0x66, 0x66, 0x66, 0xFF, 0x66, 0x66, 0x99,
0xFF, 0x66, 0x66, 0xCC, 0xFF, 0x66, 0x66, 0xFF, 0xFF, 0x66, 0x99, 0x00, 0xFF, 0x66, 0x99, 0x33,
0xFF, 0x66, 0x99, 0x66, 0xFF, 0x66, 0x99, 0x99, 0xFF, 0x66, 0x99, 0xCC, 0xFF, 0x66, 0x99, 0xFF,
0xFF, 0x66, 0xCC, 0x00, 0xFF, 0x66, 0xCC, 0x33, 0xFF, 0x66, 0xCC, 0x66, 0xFF, 0x66, 0xCC, 0x99,
0xFF, 0x66, 0xCC, 0xCC, 0xFF, 0x66, 0xCC, 0xFF, 0xFF, 0x66, 0xFF, 0x00, 0xFF, 0x66, 0xFF, 0x33,
0xFF, 0x66, 0xFF, 0x66, 0xFF, 0x66, 0xFF, 0x99, 0xFF, 0x66, 0xFF, 0xCC, 0xFF, 0x66, 0xFF, 0xFF,
0xFF, 0x99, 0x00, 0x00, 0xFF, 0x99, 0x00, 0x33, 0xFF, 0x99, 0x00, 0x66, 0xFF, 0x99, 0x00, 0x99,
0xFF, 0x99, 0x00, 0xCC, 0xFF, 0x99, 0x00, 0xFF, 0xFF, 0x99, 0x33, 0x00, 0xFF, 0x99, 0x33, 0x33,
0xFF, 0x99, 0x33, 0x66, 0xFF, 0x99, 0x33, 0x99, 0xFF, 0x99, 0x33, 0xCC, 0xFF, 0x99, 0x33, 0xFF,
0xFF, 0x99, 0x66, 0x00, 0xFF, 0x99, 0x66, 0x33, 0xFF, 0x99, 0x66, 0x66, 0xFF, 0x99, 0x66, 0x99,
0xFF, 0x99, 0x66, 0xCC, 0xFF, 0x99, 0x66, 0xFF, 0xFF, 0x99, 0x99, 0x00, 0xFF, 0x99, 0x99, 0x33,
0xFF, 0x99, 0x99, 0x66, 0xFF, 0x99, 0x99, 0x99, 0xFF, 0x99, 0x99, 0xCC, 0xFF, 0x99, 0x99, 0xFF,
0xFF, 0x99, 0xCC, 0x00, 0xFF, 0x99, 0xCC, 0x33, 0xFF, 0x99, 0xCC, 0x66, 0xFF, 0x99, 0xCC, 0x99,
0xFF, 0x99, 0xCC, 0xCC, 0xFF, 0x99, 0xCC, 0xFF, 0xFF, 0x99, 0xFF, 0x00, 0xFF, 0x99, 0xFF, 0x33,
0xFF, 0x99, 0xFF, 0x66, 0xFF, 0x99, 0xFF, 0x99, 0xFF, 0x99, 0xFF, 0xCC, 0xFF, 0x99, 0xFF, 0xFF,
0xFF, 0xCC, 0x00, 0x00, 0xFF, 0xCC, 0x00, 0x33, 0xFF, 0xCC, 0x00, 0x66, 0xFF, 0xCC, 0x00, 0x99,
0xFF, 0xCC, 0x00, 0xCC, 0xFF, 0xCC, 0x00, 0xFF, 0xFF, 0xCC, 0x33, 0x00, 0xFF, 0xCC, 0x33, 0x33,
0xFF, 0xCC, 0x33, 0x66, 0xFF, 0xCC, 0x33, 0x99, 0xFF, 0xCC, 0x33, 0xCC, 0xFF, 0xCC, 0x33, 0xFF,
0xFF, 0xCC, 0x66, 0x00, 0xFF, 0xCC, 0x66, 0x33, 0xFF, 0xCC, 0x66, 0x66, 0xFF, 0xCC, 0x66, 0x99,
0xFF, 0xCC, 0x66, 0xCC, 0xFF, 0xCC, 0x66, 0xFF, 0xFF, 0xCC, 0x99, 0x00, 0xFF, 0xCC, 0x99, 0x33,
0xFF, 0xCC, 0x99, 0x66, 0xFF, 0xCC, 0x99, 0x99, 0xFF, 0xCC, 0x99, 0xCC, 0xFF, 0xCC, 0x99, 0xFF,
0xFF, 0xCC, 0xCC, 0x00, 0xFF, 0xCC, 0xCC, 0x33, 0xFF, 0xCC, 0xCC, 0x66, 0xFF, 0xCC, 0xCC, 0x99,
0xFF, 0xCC, 0xCC, 0xCC, 0xFF, 0xCC, 0xCC, 0xFF, 0xFF, 0xCC, 0xFF, 0x00, 0xFF, 0xCC, 0xFF, 0x33,
0xFF, 0xCC, 0xFF, 0x66, 0xFF, 0xCC, 0xFF, 0x99, 0xFF, 0xCC, 0xFF, 0xCC, 0xFF, 0xCC, 0xFF, 0xFF,
0xFF, 0xFF, 0x00, 0x00, 0xFF, 0xFF, 0x00, 0x33, 0xFF, 0xFF, 0x00, 0x66, 0xFF, 0xFF, 0x00, 0x99,
0xFF, 0xFF, 0x00, 0xCC, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x33, 0x00, 0xFF, 0xFF, 0x33, 0x33,
0xFF, 0xFF, 0x33, 0x66, 0xFF, 0xFF, 0x33, 0x99, 0xFF, 0xFF, 0x33, 0xCC, 0xFF, 0xFF, 0x33, 0xFF,
0xFF, 0xFF, 0x66, 0x00, 0xFF, 0xFF, 0x66, 0x33, 0xFF, 0xFF, 0x66, 0x66, 0xFF, 0xFF, 0x66, 0x99,
0xFF, 0xFF, 0x66, 0xCC, 0xFF, 0xFF, 0x66, 0xFF, 0xFF, 0xFF, 0x99, 0x00, 0xFF, 0xFF, 0x99, 0x33,
0xFF, 0xFF, 0x99, 0x66, 0xFF, 0xFF, 0x99, 0x99, 0xFF, 0xFF, 0x99, 0xCC, 0xFF, 0xFF, 0x99, 0xFF,
0xFF, 0xFF, 0xCC, 0x00, 0xFF, 0xFF, 0xCC, 0x33, 0xFF, 0xFF, 0xCC, 0x66, 0xFF, 0xFF, 0xCC, 0x99,
0xFF, 0xFF, 0xCC, 0xCC, 0xFF, 0xFF, 0xCC, 0xFF, 0xFF, 0xFF, 0xFF, 0x00, 0xFF, 0xFF, 0xFF, 0x33,
0xFF, 0xFF, 0xFF, 0x66, 0xFF, 0xFF, 0xFF, 0x99, 0xFF, 0xFF, 0xFF, 0xCC, 0xFF, 0xFF, 0xFF, 0xFF };

static
void defaultPalette(int32_t performDriverUpdate)
{
    uint8_t palpha[256];
    uint8_t pred[256];
    uint8_t pgreen[256];
    uint8_t pblue[256];
    int i;
    for (i = 0; i < 256; i ++)
    {
        palpha[i]   = defPal[(i*4)+0];
        pred[i]     = defPal[(i*4)+1];
        pgreen[i]   = defPal[(i*4)+2];
        pblue[i]    = defPal[(i*4)+3];
    }

    setEntireDavinciPalette(palpha, pred, pgreen, pblue, performDriverUpdate);
}

int32_t
daVinci2D_LockCanvas(DavinciCanvas *c)
{
    int32_t err = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    err = c->driver->pfLock(c);
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CMM_LOCK,diff_time);

    return err;
}

int32_t
daVinci2D_UnlockCanvas(DavinciCanvas *c)
{
    int32_t err = ERR_DAVINCI_OK;
	err = c->driver->pfUnLock(c);

#if defined (GRAPHICS_TWO_SURFACE_MODEL_ENABLE_FLUSH) && defined(HDI_IMPLEMENTATION)
    hdi_SetRefreshBit(c);
#endif
	return err;
}


/* ***************************************************************************

  Start up and shutdown, used for connecting to adapter devices

*************************************************************************** */
int32_t daVinci2D_ConnectAdapter(void)
{
    int     rc=0;

    defaultPalette(0);

    if ((davinci_personality.denc_id != -1) && (davinci_personality.blender_id != -1))
    {
        rc = cdi_start(&outputScreenWidth, &outputScreenHeight,1);
    }

    if (rc == ERR_DAVINCI_OK)
    {
        /* Init drivers */
        rc |= davinciDriver_osd1.pfConnect(outputScreenWidth, outputScreenHeight);
        if (rc != ERR_DAVINCI_OK)
        DBG((CVR_ERR, MOD_DV3, "connect OSD failed\n"));
#ifndef CDI_IMPLEMENTATION
        rc |= davinciDriver_stillplane.pfConnect(outputScreenWidth, outputScreenHeight);
        if (rc != ERR_DAVINCI_OK)
            DBG((CVR_ERR, MOD_DV3, "connect stillplane failed\n"));
#endif
#ifdef DAVINCI_WM
        rc |= davinciDriver_window.pfConnect(outputScreenWidth, outputScreenHeight);
        if (rc != ERR_DAVINCI_OK)
            DBG((CVR_ERR, MOD_DV3, "connect window failed\n"));
#endif

        defaultPalette(1);

    }

    if (rc != ERR_DAVINCI_OK)
    {
        rc = ERR_DAVINCI_FAILED;
        DBG((CVR_ERR, MOD_DV3, "DAVINCI PANIC : davinci failed to boot\n"));
    }
    return rc;
}

int32_t daVinci2D_DisconnectAdapter(void)
{
    davinciDriver_onscreen.pfDisconnect();
    davinciDriver_stillplane.pfDisconnect();
#ifdef DAVINCI_WM
    davinciDriver_window.pfDisconnect();
#endif

    cdi_stop();
    return ERR_DAVINCI_OK;
}

int32_t daVinci2D_DisconnectClient(void)
{
    DBG((CVR_API, MOD_DV3, "TODO: daVinci2D_DisconnectClient() should remove all structures associated with the current client\n"));
    return ERR_DAVINCI_OK;
}

static
void readEntireDavinciPalette(uint8_t *alpha, uint8_t *red, uint8_t *green, uint8_t *blue)
{
    int i;
    for (i = 0; i < 256; i ++)
    {
        alpha[i] = palette_alpha[i];
        red[i] = palette_red[i];
        green[i] = palette_green[i];
        blue[i] = palette_blue[i];
    }
}

static
void updateDriverPalette(void)
{
    int i;

    for (i = 0; i < sizeof(haldrivers) / sizeof(DavinciDriver*); i++)
    {
        if (haldrivers[i] != NULL)
            if (haldrivers[i]->ansiName != NULL)
                if (haldrivers[i]->pfRegisterPalette != NULL)
                    haldrivers[i]->pfRegisterPalette(0, 255, palette_alpha, palette_red, palette_green, palette_blue);
    }
}

static
void setEntireDavinciPalette(uint8_t *alpha, uint8_t *red, uint8_t *green, uint8_t *blue, int32_t tellDrivers)
{
    unsigned int i;
    unsigned int pixel; /* 11Jun07 */

    resetClutCache();

    /* Install into global array */
    for (i = 0; i < 256; i ++)
    {
        if (i == 0)
        {
            palette_alpha[0] = palette_red[0] = palette_green[0] = palette_blue[0] = 0;
            palette_1555[0] = 0;
/*            palette_argb8888[0] = 0; Used for text-drawing optimisation*/
            alpha++; red++; green++; blue++;
        } else {
            palette_alpha[i]    =   *alpha++;
            palette_red[i]      =   *red++;
            palette_green[i]    =   *green++;
            palette_blue[i]     =   *blue++;

            /* palette_argb8888[i] = */ pixel = ((palette_alpha[i] << 24) | (palette_red[i] << 16) |
                                       (palette_green[i] << 8) | (palette_blue[i] ));
            palette_1555[i] = ((pixel & 0x80000000) >> 16 ) | ((pixel & 0x00F80000) >> 9) | ((pixel & 0x0000F800) >> 6) | ((pixel & 0x000000F8) >> 3);
        }
    }

    if (tellDrivers)
    {
        updateDriverPalette();
    }
}

/* ***************************************************************************

  Geometry and stuff

*************************************************************************** */

static
void updateTransform(DavinciCanvas *canvas)
{
    int x1 = canvas->clipX + canvas->originX;
    int y1 = canvas->clipY + canvas->originY;
    int x2 = x1 + canvas->clipW - 1;
    int y2 = y1 + canvas->clipH - 1;

    /* Intersect this with 0,0,driverW,driverH as boundsXY */

    if ((x1 >= (int)canvas->driverData->width) ||
        (y1 >= (int)canvas->driverData->height) ||
        (x2 < 0) || (y2 < 0))
    {
        /* no intersect */
        canvas->boundsX  = -1;
        canvas->boundsX2 = -1;
        canvas->boundsY  = -1;
        canvas->boundsY2 = -1;
    } else {
        if (x1 < 0)
            x1 = 0;
        if (y1 < 0)
            y1 = 0;
        if (x2 >= (int)canvas->driverData->width)
            x2 = canvas->driverData->width-1;
        if (y2 >= (int)canvas->driverData->height)
            y2 = canvas->driverData->height-1;
        canvas->boundsX  = x1;
        canvas->boundsX2 = x2;
        canvas->boundsY  = y1;
        canvas->boundsY2 = y2;
    }
}

static
int32_t resetPolygonBuffer(DavinciCanvas *canvas)
{
    int32_t i;
    for (i = 0; i < canvas->driverData->height; i ++)
    {
        canvas->driverData->polyLimits[0][i] = UNUSED_POLYBUFFER_MIN;
        canvas->driverData->polyLimits[1][i] = UNUSED_POLYBUFFER_MAX;
    }

    canvas->driverData->polyMinY = canvas->driverData->height+1;
    canvas->driverData->polyMaxY = -1;
    return ERR_DAVINCI_OK;
}

int32_t daVinci2D_ConvertTrueColortoSystemColor(DavinciCanvas *canvas, uint32_t argb, uint32_t *SysColor  )
{

	int32_t rc=ERR_DAVINCI_FAILED;
	if( SysColor !=NULL  && canvas->driver->pfToDriverColor != NULL && canvas != NULL)
    {
        *SysColor = canvas->driver->pfToDriverColor( canvas ,argb );
    	rc=ERR_DAVINCI_OK;
    }
	return rc;
}

static
int32_t renderPolygonBuffer(DavinciCanvas *canvas, uint32_t colorindex)
{
    int32_t rc  =   ERR_DAVINCI_OK;

    if (canvas->driverData->polyMinY <= canvas->driverData->polyMaxY)
    {
            if (rc == ERR_DAVINCI_OK)
            {
                int32_t i;
                for (i = canvas->driverData->polyMinY; i <= canvas->driverData->polyMaxY; i++)
                {
                    int32_t t1 = canvas->driverData->polyLimits[0][i];
                    int32_t t2 = canvas->driverData->polyLimits[1][i];

                    if ((t1 <= canvas->boundsX2) && (t2 >= canvas->boundsX))
                    {
                        t1 = __MAX(t1, canvas->boundsX);
                        t2 = __MIN(t2, canvas->boundsX2);
                        rc = canvas->driver->pfFill2D(canvas, t1, i, (t2-t1+1), 1, colorindex);
                    }
                    if (rc != ERR_DAVINCI_OK) break;
                }
            }
    }
    return rc;
}

static
int32_t _addPolyEdge(DavinciCanvas *canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    int32_t dx,dy,t;
    int32_t type = 0, incdec = 0;       /* type 0 = predx */
    int32_t e_noinc = 0, e = 0, e_inc = 0;
    int32_t i,start,end,var;
    int32_t cx,cy;


    if (x1 > x2)
    {
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }

    dx = x2 - x1;
    dy = y2 - y1;

    if (dy < dx && dy > 0)
    {
        e_noinc = 2 * dy;
        e = 2 * dy - dx;
        e_inc = 2 * (dy - dx);
        type = 0;
        incdec = 1;
    } else if (dy == dx && dy > 0)
    {
        e_noinc = 2 * dy;
        e = 2 * dy - dx;
        e_inc = 2 * (dy - dx);
        type = 0;
        incdec = 1;
    } else if (dy > dx && dy > 0)
    {
        e_noinc = 2 * dx;
        e = 2 * dx - dy;
        e_inc = 2 * (dx - dy);
        type = 1;
        incdec = 1;
    } else if (-dy < dx && dy < 0)
    {
        dy = -dy;
        e_noinc = 2 * dy;
        e = 2 * dy - dx;
        e_inc = 2 * (dy - dx);
        type = 0;
        incdec = -1;
    } else if (dy == -dx && dy < 0)
    {
        dy = -dy;
        e_noinc = (2 * dy);
        e = 2 * dy - dx;
        e_inc = 2 * (dy - dx);
        type = 0;
        incdec = -1;
    } else if (-dy > dx && dy < 0)
    {
        dx = -dx;
        e_noinc = - (2*dx); e = 2 * dx - dy;
        e_inc = - 2 * (dx - dy);
        type = 1;
        incdec = -1;
        t = x1; x1 = x2; x2 = t;
        t = y1; y1 = y2; y2 = t;
    }

    if (type == 0)
    {
        start = x1;
        end = x2;
        var = y1;
    } else {
        start = y1;
        end = y2;
        var = x1;
    }

    for (i = start; i <= end; i++)
    {
        if (type == 1)
        {
            cx = var;
            cy = i;
        } else {
            cx = i;
            cy = var;
        }

        /* pixop on cx, cy */

        if ((cy >= canvas->boundsY) && (cy <= canvas->boundsY2))
        {
            /* 'y' is in canvas clip range */
            DAVINCI_ASSERT(cy >= 0 && cy < canvas->driverData->height);
            canvas->driverData->polyLimits[0][cy] = __MIN(canvas->driverData->polyLimits[0][cy], cx);
            canvas->driverData->polyLimits[1][cy] = __MAX(canvas->driverData->polyLimits[1][cy], cx);
            canvas->driverData->polyMinY = __MIN(canvas->driverData->polyMinY, cy);
            canvas->driverData->polyMaxY = __MAX(canvas->driverData->polyMaxY, cy);
        }

        if (e < 0)
            e += e_noinc;
        else {
            var += incdec;
            e += e_inc;
        }
    }
    return ERR_DAVINCI_OK;
}

/**
 * Routine to add an "edge" for a polygon to the raster buffer. This routine assumes
 * that the polygon edges are set such that vertices are ordered.
 *
 * @param   canvas      Graphic canvas.
 * @param   x1          Start vertex X coordinate.
 * @param   y1          Start vertex Y coordinate.
 * @param   x2          End vertex X coordinate.
 * @param   y2          End vertex Y coordinate.
 * @return  A status code.
 */
static
int32_t addPolyEdge(DavinciCanvas *canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2)
{
    if (y1 == y2)
    {
        return ERR_DAVINCI_OK;          /* Don't process horizontal lines */
    }
    return _addPolyEdge(canvas, x1, y1, x2, y2);
}

static void
clipScaleMin(int32_t min, int32_t *p1, int32_t *p2, int32_t d1, int32_t d2)
{
    if (*p1 < min)
    {
        *p2 += (min - *p1) * d1 / d2;
        *p1 = min;
    }
}

static void
clipScaleMax(int32_t max, int32_t *p1, int32_t *p2, int32_t d1, int32_t d2)
{
    if(*p1 > max)
    {
        *p2 -= (*p1 - max) * d1 / d2;
        *p1 = max;
    }
}
 int clipRect(DavinciCanvas *canvas, int32_t *x, int32_t *y, int32_t *w, int32_t *h)
{
    int32_t x1, x2, y1, y2;

    if(*w == 0)
        return 0;
    if(*h == 0)
        return 0;
    if(*x > canvas->boundsX2)   /* off the right-hand edge */
        return 0;
    if(*y > canvas->boundsY2)   /* off the bottom edge */
        return 0;
    if(*x + *w <= canvas->boundsX) /* off the left-hand edge */
        return 0;
    if(*y + *h <= canvas->boundsY) /* off the top edge */
        return 0;

    x1 = __MAX(*x, canvas->boundsX);
    y1 = __MAX(*y, canvas->boundsY);
    x2 = __MIN(*x + *w, canvas->boundsX2 + 1);
    y2 = __MIN(*y + *h, canvas->boundsY2 + 1);

    *x = x1;
    *y = y1;
    *w = x2 - x1;
    *h = y2 - y1;

    return 1;
}

/*
 * Fill the buffer in the user specified coordinate
 * Prerequisite : Coordinates has to be translated.
 */
static int32_t fillOperation(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    rc = daVinci2D_LockCanvas(canvas);

    if (rc == ERR_DAVINCI_OK)
    {
        DBG((CVR_FRQ, MOD_DV3, "Fill_Op Canvas[%p] XYWH[%d %d %d %d]", canvas, x, y, w, h));

        /*Default process of filling the rectangle*/
        rc = clipFillPositiveRect(canvas, x, y, w, h, color);

        daVinci2D_UnlockCanvas (canvas);
    }

    DAVINCI_DBG_PRINT_ON_ERROR((rc == ERR_DAVINCI_OK), MOD_DV3);

    return rc;
}

/*
 * Add the fill operation to the batchlist if it has begin.
 * Otherwise it will throw  operation not added
 * Prerequisite : Coordinates has to be translated and clipped.
 */

static int32_t addFillOperation(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color, DavinciRect *dirtyRect, BOOLEAN *isOpAdded)
{
    BOOLEAN hasBatchBlitStarted = FALSE;
    BOOLEAN isOpPossibleByBlitter = FALSE;
    int32_t rc = ERR_DAVINCI_BADPARAM;

    *isOpAdded = FALSE;

    /*Check whether Application BatchBlit has started*/
    hasBatchBlitStarted = Blitter_IsBatchBlitBegin();

    DBG((CVR_FRQ, MOD_DV3, "Add_Fill Operation Canvas[%p] XYWH[%d %d %d %d] BatchStart[%d]",
                                                        canvas, x, y, w, h, hasBatchBlitStarted));

    DBG((CVR_MJR, MOD_DV3, "Fill-%s", (char *)canvas->driver->ansiName));

    if(hasBatchBlitStarted == TRUE)
    {
        /*Check whether the operation is feasible by the blitter*/
        isOpPossibleByBlitter = Blitter_CheckFillOperation(canvas, x, y, w, h);

        DBG((CVR_FRQ, MOD_DV3, "Add_Fill isOpPossibleByBlitter[%d]", isOpPossibleByBlitter));

        if(isOpPossibleByBlitter == TRUE)
        {
            DBG((CVR_FRQ, MOD_DV3, "Add_Fill dirtyRect XYWH[%d %d %d %d]",
                                                    dirtyRect->x, dirtyRect->y,
                                                    dirtyRect->width, dirtyRect->height));

            /*Add the operation to the List with Dirty Area*/
            rc = Blitter_AddFillOperation(canvas, x, y, w, h, color, dirtyRect);

            rc = Blitter_Convert2CDIErrorCode(rc);

            *isOpAdded = TRUE;
        }
    }

    DBG((CVR_FRQ, MOD_DV3, "Add_Fill Operation isOpAdded[%d]", *isOpAdded));
    return rc;
}

/* Translate the coordinate wrt origin and do clip*/
static BOOLEAN translateOriginAndClip(DavinciCanvas *canvas, int32_t *x, int32_t *y, int32_t *width, int32_t *height)
{
    int32_t px = *x + canvas->originX;
    int32_t py = *y + canvas->originY;
    BOOLEAN isInsideVisibleArea = FALSE;

    if (*width < 0)
    {
        *width = -*width;
        px = px - *width;
    }

    if (*height < 0)
    {
        *height = -*height;
        py = py - *height;
    }

    *x = px;
    *y = py;
    DBG((CVR_FRQ, MOD_DV3, "TranslateOrigin XYWH[%d %d %d %d]", *x, *y, *width, *height));

    /*Check whether the area to be update is inside the visible area*/
    isInsideVisibleArea = clipRect(canvas, x, y, width, height);

    DBG((CVR_FRQ, MOD_DV3, "Clip isInsideVisibleArea[%d]", isInsideVisibleArea));
    return isInsideVisibleArea;
}

/*
 * Add the blit operation to the batchlist if it has begin.
 * Otherwise it will throw  operation not added
 * Prerequisite : Coordinates has to be translated and clipped.
 */
static int32_t addBlitOperation(DavinciCanvas *src, int32_t sx, int32_t sy,
                                int32_t sw, int32_t sh,
                                DavinciCanvas *dst, int32_t dx, int32_t dy,
                                int32_t dw , int32_t dh ,
                                int32_t blitparam, int32_t blitmode,
                                DavinciRect *dirtyRect, BOOLEAN *isOpAdded)
{
    BOOLEAN hasBatchBlitStarted = FALSE;
    BOOLEAN isOpPossibleByBlitter = FALSE;
    int32_t rc = ERR_DAVINCI_BADPARAM;

    *isOpAdded = FALSE;

    /*Check whether Application BatchBlit has started*/
    hasBatchBlitStarted = Blitter_IsBatchBlitBegin();

    DBG((CVR_FRQ, MOD_DV3, "Add_Blit Operation DstCanvas[%p] XYWH[%d %d %d %d] BatchStart[%d]",
                                                        dst, dx, dy, dw, dh, hasBatchBlitStarted));

    DBG((CVR_FRQ, MOD_DV3, "Add_Blit Operation SrcCanvas[%p] XYWH[%d %d %d %d] blitparam[%d] blitmode[%d]",
                                                        src, sx, sy, sw, sh, blitparam, blitmode));

    if(hasBatchBlitStarted == TRUE)
    {
        /*Check whether the operation is feasible by the blitter*/
        isOpPossibleByBlitter = Blitter_CheckBlitOperation(dst, dx, dy, dw, dh, src, sx, sy,
                                            sw, sh,blitparam, blitmode);

        DBG((CVR_FRQ, MOD_DV3, "Add_Blit isOpPossibleByBlitter[%d]", isOpPossibleByBlitter));

        if(isOpPossibleByBlitter == TRUE)
        {
            DBG((CVR_FRQ, MOD_DV3, "Add_Blit dirtyRect XYWH[%d %d %d %d]",
                                                    dirtyRect->x, dirtyRect->y,
                                                    dirtyRect->width, dirtyRect->height));

            /*Add the operation to the List with Dirty Area*/
            rc = Blitter_AddBlitOperation(dst, dx, dy, dw, dh, src, sx, sy,
                                            sw, sh,blitparam, blitmode, dirtyRect);

            rc = Blitter_Convert2CDIErrorCode(rc);

            *isOpAdded = TRUE;
        }
    }

    DBG((CVR_FRQ, MOD_DV3, "Add_Blit Operation isOpAdded[%d]", *isOpAdded));
    return rc;
}

static
int32_t clipFillPositiveRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)
{
    int32_t rc  =   ERR_DAVINCI_OK;

	if(clipRect(canvas, &x, &y, &w, &h))
    {
        if ( canvas->driver->pfFill2D != NULL )
        {
            rc = canvas->driver->pfFill2D(canvas, x, y, w, h, color);
            if ( (( ERR_DAVINCI_OK == rc ) && ( canvas->driver->type == DRIVER_TYPE_ONSCREEN ) )
            ||
            (( ERR_DAVINCI_OK == rc ) && (canvas->driver->type == DRIVER_TYPE_DYNAMIC_SURFACE) )
            )

            {
                canvas->driverData->dirtyRect.x = x + canvas->driverData->x;
                canvas->driverData->dirtyRect.y = y + canvas->driverData->y;
                canvas->driverData->dirtyRect.width = w;
                canvas->driverData->dirtyRect.height = h;
                /*
                 * After clipping only we have to set the dirty rect
                 * Since this API will called from the loop we have to update the
                 * dirty rectangle here
                 */
                CDI_Update_DirtyRect ( canvas->driverData->dirtyRect );
            }
        }
        else
        {
            rc = ERR_DAVINCI_UNIMPLEMENTED;
        }

    }

    return rc;
}

static
int32_t clipShadePositiveRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h, uint32_t color)
{
    int32_t rc  =   ERR_DAVINCI_OK;

    if(canvas->driver->pfShadeRect == NULL)
        return ERR_DAVINCI_UNIMPLEMENTED;

    if(clipRect(canvas, &x, &y, &w, &h))
    {
        rc = canvas->driver->pfShadeRect(canvas, x, y, w, h, color);

        if (ERR_DAVINCI_OK != rc)
            return rc;

        canvas->driverData->dirtyRect.x = x + canvas->driverData->x;
        canvas->driverData->dirtyRect.y = y + canvas->driverData->y;
        canvas->driverData->dirtyRect.width = w;
        canvas->driverData->dirtyRect.height = h;
    }
    return rc;
}

static
int32_t clipRenderLine(DavinciCanvas *canvas, int32_t x1, int32_t y1, int32_t x2, int32_t y2, uint32_t color, int32_t width)
{
    int32_t     rc  =   ERR_DAVINCI_FAILED;

    if (x1 == x2)
    {
        /* Vertical Line */
        if (y1 < y2)
        {
            rc = clipFillPositiveRect(canvas, x1, y1, width, y2-y1+1, color);
        } else {
            rc = clipFillPositiveRect(canvas, x1, y2, width, y1-y2+1, color);
        }
    } else {
        if (y1 == y2)
        {
            /* Horizontal Line */
            if (x1 < x2)
            {
                rc = clipFillPositiveRect(canvas, x1, y1, x2-x1+width, width, color);
            } else {
                rc = clipFillPositiveRect(canvas, x2, y1, x1-x2+width, width, color);
            }
        } else {

            /* Arbitary Line */

            int32_t dx,dy,t;
            int32_t type = 0, incdec = 0;       /* type 0 = predx */
            int32_t e_noinc = 0, e = 0, e_inc = 0;
            int32_t i,start,end,var;
            int32_t cx,cy;
            int32_t lowx, highx, pixel_op, doy;

            resetPolygonBuffer(canvas);

            if (x1 > x2)
            {
                t = x1; x1 = x2; x2 = t;
                t = y1; y1 = y2; y2 = t;
            }

            dx = x2 - x1;
            dy = y2 - y1;

            if (dy < dx && dy > 0)
            {
                e_noinc = 2 * dy;
                e = 2 * dy - dx;
                e_inc = 2 * (dy - dx);
                type = 0;
                incdec = 1;
            } else if (dy == dx && dy > 0)
            {
                e_noinc = 2 * dy;
                e = 2 * dy - dx;
                e_inc = 2 * (dy - dx);
                type = 0;
                incdec = 1;
            } else if (dy > dx && dy > 0)
            {
                e_noinc = 2 * dx;
                e = 2 * dx - dy;
                e_inc = 2 * (dx - dy);
                type = 1;
                incdec = 1;
            } else if (-dy < dx && dy < 0)
            {
                dy = -dy;
                e_noinc = 2 * dy;
                e = 2 * dy - dx;
                e_inc = 2 * (dy - dx);
                type = 0;
                incdec = -1;
            } else if (dy == -dx && dy < 0)
            {
                dy = -dy;
                e_noinc = (2 * dy);
                e = 2 * dy - dx;
                e_inc = 2 * (dy - dx);
                type = 0;
                incdec = -1;
            } else if (-dy > dx && dy < 0)
            {
                dx = -dx;
                e_noinc = - (2*dx); e = 2 * dx - dy;
                e_inc = - 2 * (dx - dy);
                type = 1;
                incdec = -1;
                t = x1; x1 = x2; x2 = t;
                t = y1; y1 = y2; y2 = t;
            }

            if (type == 0)
            {
                start = x1;
                end = x2;
                var = y1;
            } else {
                start = y1;
                end = y2;
                var = x1;
            }

            for (i = start; i <= end; i++)
            {
                if (type == 1)
                {
                    cx = var;
                    cy = i;
                } else {
                    cx = i;
                    cy = var;
                }

                /* pixop on cx, cy */

                for (pixel_op = 0; pixel_op < width; pixel_op++)
                {
                    lowx = cx;
                    highx = cx + width - 1;
                    doy = cy + pixel_op;

                    if ((doy >= canvas->boundsY) && (doy <= canvas->boundsY2))
                    {
                        /* 'y' is in canvas clip range */
                        DAVINCI_ASSERT(doy >= 0 && doy < canvas->driverData->height);

                        if ((doy>=canvas->driverData->polyMinY) && (doy<=canvas->driverData->polyMaxY))
                        {
                            /* already in poly 'y' range, must have a previous value allready */
                            canvas->driverData->polyLimits[0][doy] = __MIN(canvas->driverData->polyLimits[0][doy], lowx);
                            canvas->driverData->polyLimits[1][doy] = __MAX(canvas->driverData->polyLimits[1][doy], highx);
                        } else {
                            /* virgin scanline */
                            canvas->driverData->polyLimits[0][doy] = lowx;
                            canvas->driverData->polyLimits[1][doy] = highx;
                            canvas->driverData->polyMinY = __MIN(canvas->driverData->polyMinY, doy);
                            canvas->driverData->polyMaxY = __MAX(canvas->driverData->polyMaxY, doy);
                        }
                    }
                }

                if (e < 0)
                    e += e_noinc;
                else {
                    var += incdec;
                    e += e_inc;
                }
            }

            /* The X exents of valid scanlines may be out of range, we
               need to modify the start/end Y coords of the pixel
               buffer to only include those scanlines which intersect
               the valid X range, and clip the X range as required */

            /* Part #1. Modify "start" as required to match first
               intersecting scanline */
            start = canvas->driverData->polyMinY;
            end   = canvas->driverData->polyMaxY;
            for (cy = start; cy <= end; cy ++)
            {
                if (canvas->driverData->polyLimits[0][cy] <= canvas->boundsX2)
                {
                    if (canvas->driverData->polyLimits[1][cy] >= canvas->boundsX)
                    {
                        break;
                    }
                }
                canvas->driverData->polyMinY++;
            }

            /* Part #2. Modify "end" as required to match last
               intersecting scanline */
            start = canvas->driverData->polyMaxY;
            end   = canvas->driverData->polyMinY;
            for (cy = start; cy >= end; cy --)
            {
                if (canvas->driverData->polyLimits[0][cy] <= canvas->boundsX2)
                {
                    if (canvas->driverData->polyLimits[1][cy] >= canvas->boundsX)
                    {
                        break;
                    }
                }
                canvas->driverData->polyMaxY--;
            }

            /* Now walk the active scanlines and clip X extent */
            start = canvas->driverData->polyMinY;
            end   = canvas->driverData->polyMaxY;
            for (cy = start; cy <= end; cy ++)
            {
                DAVINCI_ASSERT(cy >= 0 && cy < canvas->driverData->height);
                canvas->driverData->polyLimits[0][cy] = __MAX(canvas->driverData->polyLimits[0][cy], canvas->boundsX);
                canvas->driverData->polyLimits[1][cy] = __MIN(canvas->driverData->polyLimits[1][cy], canvas->boundsX2);
            }

            /* and render the buffer */
                rc = renderPolygonBuffer(canvas, color);

            if ( ( ERR_DAVINCI_OK == rc ) && ( canvas->driver->type == DRIVER_TYPE_ONSCREEN ) )
            {
                int32_t tempEndX,
                        tempEndY,
                        tempStartX,
                        tempStartY;

                tempEndX = __MAX ( x1, x2 );
                tempEndY = __MAX ( y1, y2 );
                tempStartX = __MIN ( x1, x2 );
                tempStartY = __MIN ( y1, y2 );

            	tempStartX = __MAX ( tempStartX, canvas->boundsX );
            	tempStartY = __MAX ( tempStartY, canvas->boundsY );
                tempEndX = __MIN ( tempEndX, canvas->boundsX2 );
                tempEndY = __MIN ( tempEndY, canvas->boundsY2 );

                canvas->driverData->dirtyRect.x = tempStartX + canvas->driverData->x;
                canvas->driverData->dirtyRect.y = tempStartY + canvas->driverData->y;
                canvas->driverData->dirtyRect.width = tempEndX - tempStartX + 1;
                canvas->driverData->dirtyRect.height = tempEndY - tempStartY + 1;
                /*
                 * After clipping only we have to set the dirty rect
                 * Since this API will called from the loop we have to update the
                 * dirty rectangle here
                 */

                CDI_Update_DirtyRect ( canvas->driverData->dirtyRect );
            }
        }
    }
    return rc;
}

static
void    makeOvalPoints(int32_t xdiameter, int32_t ydiameter)
{
    int32_t i,x,y;

    if ((xdiameter!=curveLastWidth) || (ydiameter!=curveLastHeight))
    {
        curveLastWidth  = xdiameter;
        curveLastHeight = ydiameter;

        for (i = 0; i < 360; i ++)
        {

            x = sineTable[(i + 90) % 360];
            y = sineTable[(i + 180) % 360];

            x = ((x * xdiameter)) /2;
            y = ((y * ydiameter)) /2;

            x += (xdiameter << (TRIG_FP_RATIO-1));
            y += (ydiameter << (TRIG_FP_RATIO-1));

            x >>= TRIG_FP_RATIO;
            y >>= TRIG_FP_RATIO;

            if (x >= xdiameter) x = xdiameter-1;
            if (y >= ydiameter) y = ydiameter-1;

            curvePointsX[i] = x;
            curvePointsY[i] = y;
        }
    }
}

static
int32_t clipDimPositiveRect(DavinciCanvas *canvas, int32_t x, int32_t y,
                            int32_t w, int32_t h, int32_t amount)
{
    int32_t rc  =   ERR_DAVINCI_OK;

    if(clipRect(canvas, &x, &y, &w, &h))
    {
        if (canvas->driver->pfAdjustBrightness == NULL)
        {
            rc = ERR_DAVINCI_UNIMPLEMENTED;
        }
        else
        {
            rc = canvas->driver->pfAdjustBrightness(canvas, x, y, w, h, amount);

            if (ERR_DAVINCI_OK == rc)
            {
                canvas->driverData->dirtyRect.x = x + canvas->driverData->x;
                canvas->driverData->dirtyRect.y = y + canvas->driverData->y;
                canvas->driverData->dirtyRect.width = w;
                canvas->driverData->dirtyRect.height = h;
            }
        }
    }

    return rc;
}

/* ***************************************************************************

  Fonts tools etc

*************************************************************************** */

static
int32_t getNdsCoreFont(DavinciFont *font)
{
    int32_t status = ERR_DAVINCI_FAILED;
    uint16_t emptyFam[1] = { 0 };

    if (font->nativeFont != INVALID_FONT_TAG)
    {
        daVinciFM_releaseFontReference(font->nativeFont);
        font->nativeFont = INVALID_FONT_TAG;
    }

    status = daVinciFM_getFontReference(font->fontName, emptyFam,
                                        font->fontFormatProperties.pointSize, &(font->nativeFont),
                                        &(font->encoding));
    return status;
}

static
void fillInFontMetrics(DavinciFont *font, int32_t pointSize)
{
#ifdef GRAPHICS_USE_GLOBAL_METRICS_FOR_GLYPH_HEIGHT
    if(TYPE_PANORAMA_FONT == getFontType(font->nativeFont))
    {
        if (font->nativeFont != 0)
        {
            FontMetrics fontMetrics = {0};
            int32_t rc = ERR_DAVINCI_OK;

            rc = daVinciFM_getFontMetrics(font->nativeFont, font->fontFormatProperties.pointSize, &fontMetrics);

            if (rc == ERR_DAVINCI_OK)
            {
                font->metrics.pointSize = pointSize;
                font->metrics.ascent = fontMetrics.maxAscent;
                font->metrics.descent = fontMetrics.maxDescent;
                font->metrics.leading  =   0;
            }
            else
            {
                /* urk - try and blag it - should never happen */
                font->metrics.pointSize =   pointSize;
                font->metrics.ascent    =   pointSize;
                font->metrics.descent   =   pointSize / 10;
                font->metrics.leading   =   1;
            }
        }
    }
    else
#endif /* GRAPHICS_USE_GLOBAL_METRICS_FOR_GLYPH_HEIGHT */
    {
        int32_t xadv = 0;
        Glyph *glyph = NULL;
        int32_t rc = ERR_DAVINCI_OK;
        uint32_t fontEngineType = 0;
        daVinciFM_GetFontEngineType(font->nativeFont, &fontEngineType);
        daVinciFM_setFontProperties(font->nativeFont,&(font->fontFormatProperties));

        if(fontEngineType == TYPE_SCHIMA_COMPLEX_FONT)
        {
            FontMetrics fontMetrics = {0};
            daVinciFM_getFontId(font->nativeFont,(int32_t*)&(font->fontFormatProperties.fontId));
            rc = daVinciFM_getFontMetrics(font->nativeFont, font->fontFormatProperties.pointSize, &fontMetrics);
            font->metrics.ascent    =   fontMetrics.maxAscent;
            font->metrics.descent   =   fontMetrics.maxDescent;
            font->metrics.pointSize = font->fontFormatProperties.pointSize;
            font->metrics.leading = 0;
        }
        else
        {
            /*TODO: Update davinci Script to Font map here. Currently not done due to performance issues*/
            rc = daVinciFM_getGlyph(font->nativeFont, (uint16_t)32, &(font->fontFormatProperties),
                                    0,
                                    0,
                                    &glyph, 0, &xadv);
            if ((rc == ERR_DAVINCI_OK) && (glyph != NULL))
            {
                if((fontEngineType == TYPE_FFS_FONT ) ||(fontEngineType ==  TYPE_FFS_EXT_FONT))
                {
                    daVinciFM_getMaxAscentAndDecent(font->nativeFont, font->fontFormatProperties.pointSize, &font->metrics.ascent,  &font->metrics.descent);
                }
                else
                {
                    font->metrics.ascent    =   glyph->yAscent;
                    font->metrics.descent   =   glyph->yDescent;
                }

                font->metrics.pointSize = glyph->pointSize;
                font->metrics.leading = glyph->yLeading;
                daVinciFM_releaseGlyph(glyph);
            }
            else
            {
                /* urk - try and blag it - should never happen */
                font->metrics.pointSize = pointSize;
                font->metrics.ascent    = pointSize;
                font->metrics.descent   = pointSize / 10;
                font->metrics.leading   = 1;
            }
        }
    }
    DBG((CVR_MJR, MOD_FON, "fillInFontMetrics font=%x pointSize=%d font->metrics.ascent= %d font->metrics.descent = %d font->metrics.leading=%d fontid=%d",font, pointSize,font->metrics.ascent,font->metrics.descent,font->metrics.leading,font->fontFormatProperties.fontId));
}

static
void terminateFont(DavinciFont *font)
{
    if (font != NULL)
    {
        if (font->nativeFont != INVALID_FONT_TAG)
        {
            daVinciFM_releaseFontReference(font->nativeFont);
        }

        if (font->fontName != NULL)
        {
            daVinciHEAP_free((void*)font->fontName);
        }

        if (font->previous != NULL)
        {
            font->previous->next = font->next;
        }

        if (font->next != NULL)
        {
            font->next->previous = font->previous;
        }

        if (font == font_list)
        {
            font_list = font->next;
        }
        if(font->scriptList.scriptIDList != NULL)
        {
            daVinciHEAP_free(font->scriptList.scriptIDList);
            font->scriptList.scriptIDList = NULL;
            font->scriptList.listSize = 0;
        }
        daVinciHEAP_free((void*)font);
    }
}

/* ************************************************************************* */

int32_t daVinci2D_ScreenFlip(void)
{
    int32_t status;
    if (davinci_personality.flags & DAVINCI_PERSONALITY_FLAG_NO_SCREEN_FLIP)
    {
        status = ERR_DAVINCI_NOT_SUPPORTED;
    } else if (davinci_personality.flags & DAVINCI_PERSONALITY_FLAG_COPY_FOR_SCREEN_FLIP)
    {
        DavinciCanvas *dest;
        DavinciCanvas *source;

        int32_t dw = davinciDriver_onscreen_max_width;
        int32_t dh = davinciDriver_onscreen_max_height;
        int32_t sw = davinciDriver_offscreen_max_width;
        int32_t sh = davinciDriver_offscreen_max_height;

        status = daVinci2D_CreateCanvas((uint8_t*)"OFF_SCREEN", 0, 0, sw, sh, &source);
        if (status == ERR_DAVINCI_OK)
        {
            status = daVinci2D_CreateCanvas((uint8_t*)"VISIBLE_SCREEN", 0, 0, dw, dh, &dest);
            if (status == ERR_DAVINCI_OK)
            {
                status = daVinci2D_Blit(dest, 0, 0, dw-1, dh-1, source, 0, 0, sw-1, sh-1, 0, BLITMODE_NO_TRANSPARENT);
                daVinci2D_DestroyCanvas(&dest);
            }
            daVinci2D_DestroyCanvas(&source);
        }
    } else {
        status = daVinciWM_EnsureExclusive();
        if (status == ERR_DAVINCI_OK)
        {
            daVinci2D_LockCanvasList(0);
            status = davinciDriver_onscreen.pfScreenFlip(canvas_list);
            if (status == ERR_DAVINCI_OK)
            {
                /* Waiting for a vsync may be nice here - dunno */
            }
            daVinci2D_UnLockCanvasList();
        }
    }
    return status;
}

/* ***************************************************************************

  Palette Routines

*************************************************************************** */

int32_t daVinci2D_ResetPalette(void)
{
    int32_t status = daVinciWM_EnsureExclusive();
    if (status == ERR_DAVINCI_OK)
    {
        uint8_t palpha[256];
        uint8_t pred[256];
        uint8_t pgreen[256];
        uint8_t pblue[256];
        int i;

        for (i = 0; i < 256; i ++)
        {
            palpha[i]   = defPal[(i*4)+0];
            pred[i]     = defPal[(i*4)+1];
            pgreen[i]   = defPal[(i*4)+2];
            pblue[i]    = defPal[(i*4)+3];
        }

        setEntireDavinciPalette(palpha, pred, pgreen, pblue, 1);
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_SetPaletteRange(int32_t firstIndex, int32_t lastIndex, uint32_t *argbs)
{
    int32_t status;

    if (argbs == NULL)
    {
        daVinci2D_ResetPalette();
    	status = ERR_DAVINCI_OK;

        {
            uint8_t alpha[256];
            uint8_t red[256];
            uint8_t green[256];
            uint8_t blue[256];

            if(lastIndex >= DAVINCI_USER_PALETTE)
                lastIndex = DAVINCI_USER_PALETTE - 1;

            readEntireDavinciPalette(alpha, red, green, blue);

            while (firstIndex <= lastIndex)
            {
                OSDRGBCOLOUR rgb;
                OSDYUVCOLOUR ayuv;

                rgb.r = red[firstIndex];
                rgb.g = green[firstIndex];
                rgb.b = blue[firstIndex];

                APIRgb2Yuv(&rgb, &ayuv);
                if(firstIndex <256 && firstIndex >= 0)
                {
                    ayuv_palette[firstIndex].y = ayuv.y;
                    ayuv_palette[firstIndex].u = ayuv.u;
                    ayuv_palette[firstIndex].v = ayuv.v;
                    ayuv_palette[firstIndex].transp = alpha[firstIndex];
                }

                argbs++;
                firstIndex++;
            }

            status = ERR_DAVINCI_OK;
        }


    }
    else if(firstIndex >= DAVINCI_USER_PALETTE)
    {
        status = ERR_DAVINCI_OK;
    }
    else
    {
        uint8_t alpha[256];
        uint8_t red[256];
        uint8_t green[256];
        uint8_t blue[256];

        if(lastIndex >= DAVINCI_USER_PALETTE)
            lastIndex = DAVINCI_USER_PALETTE - 1;

        readEntireDavinciPalette(alpha, red, green, blue);

        while (firstIndex <= lastIndex)
        {
            OSDRGBCOLOUR rgb;
            OSDYUVCOLOUR ayuv;

            alpha[firstIndex] = (argbs[0] >> 24) & 255;
            red[firstIndex]   = (argbs[0] >> 16) & 255;
            green[firstIndex] = (argbs[0] >> 8) & 255;
            blue[firstIndex]  = (argbs[0]) & 255;

            rgb.r = red[firstIndex];
            rgb.g = green[firstIndex];
            rgb.b = blue[firstIndex];

            APIRgb2Yuv(&rgb, &ayuv);
            if(firstIndex <256 && firstIndex >= 0)
            {
                ayuv_palette[firstIndex].y = ayuv.y;
                ayuv_palette[firstIndex].u = ayuv.u;
                ayuv_palette[firstIndex].v = ayuv.v;
                ayuv_palette[firstIndex].transp = alpha[firstIndex];
            }

            argbs++;
            firstIndex++;
        }

        setEntireDavinciPalette(alpha, red, green, blue, 1);
        status = ERR_DAVINCI_OK;
    }

    return status;
}

/* ***************************************************************************

  Fonts

*************************************************************************** */

int32_t daVinci2D_CreateFont(uint16_t *name, uint32_t pointSize, DavinciFont **returnResult)
{
    int32_t rc  =   ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_FON, ">>> CreateFont ENTER "));

    if ((name != NULL) && (pointSize > 0) && (returnResult != NULL))
    {
#ifdef GRAPHICS_DEBUG
        davinciDebug_printUnicodeString(name);
#endif
        DBG((CVR_FRQ, MOD_FON, "pointSize %d ", pointSize));
        *returnResult = (DavinciFont *)daVinciHEAP_allocate(sizeof(DavinciFont), DAVINCI_HEAP_USER_STRUCT_FONT);
        if (*returnResult == NULL)
        {
            DBG((CVR_ERR, MOD_FON, "daVinciHEAP_allocate failed"));
            rc = ERR_DAVINCI_NOMEM;
        } else {

            (*returnResult)->scriptList.listSize = 0;
            (*returnResult)->scriptList.scriptIDList = NULL;
            (*returnResult)->previous                       =   NULL;
            (*returnResult)->next                           =   NULL;
            (*returnResult)->fontName                       =   daVinciHEAP_copyUnicodeString(name);
            if ((*returnResult)->fontName == NULL)
            {
                DBG((CVR_ERR, MOD_FON, "daVinciHEAP_copyUnicodeString failed"));
                rc = ERR_DAVINCI_NOMEM;
                daVinciHEAP_free(*returnResult);
                *returnResult = NULL;
            } else {
                (*returnResult)->nativeFont = INVALID_FONT_TAG;
                (*returnResult)->fontFormatProperties.pointSize = pointSize;
                (*returnResult)->fontFormatProperties.style = FONTSTYLE_PLAIN;

                rc = getNdsCoreFont(*returnResult);

                (*returnResult)->fontFormatProperties.edgeEffect.type = EFFECT_NONE;
                (*returnResult)->fontFormatProperties.edgeEffect.boarderColor1 = 0;
                (*returnResult)->fontFormatProperties.edgeEffect.boarderColor2 = 0;
                (*returnResult)->fontFormatProperties.edgeEffect.boarderThickness_x = (*returnResult)->fontFormatProperties.edgeEffect.boarderThickness_y = 0;
                (*returnResult)->fontFormatProperties.fontId = 0x7f;
                if (rc == ERR_DAVINCI_OK)
                {
                    /* link to global list */
                    (*returnResult)->previous   =   NULL;
                    (*returnResult)->next       =   font_list;
                    if (font_list != NULL)
                    {
                        font_list ->previous = (*returnResult);
                    }
                    font_list = (*returnResult);

                    fillInFontMetrics(*returnResult, pointSize);
                }
                else
                {
                    DBG((CVR_ERR, MOD_FON, "font not found"));
                    daVinciHEAP_free((void*)((*returnResult)->fontName));
                    daVinciHEAP_free((void*)*returnResult);
                    *returnResult = NULL;
                    rc = ERR_DAVINCI_BADPARAM;
                }
            }
        }
    }

    DBG((CVR_API, MOD_FON, "<<< returning with status 0x%0X font =%x ", rc,*returnResult));
    return rc;
}

int32_t daVinci2D_DestroyFont(DavinciFont **font)
{
    int32_t rc  =   ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_FON, ">>> DestroyFont ENTER "));
    if (font != NULL)
    {
        if (*font != NULL)
        {
         DBG((CVR_FRQ, MOD_FON, "*font = %x",*font));
            if(daVinci2D_FontExist(*font) != TRUE)
            {
               return ERR_DAVINCI_NOFONT ;
            }
                terminateFont(*font);
            *font = NULL;
            rc = ERR_DAVINCI_OK;
        }
    }
     DBG((CVR_API, MOD_FON, "<<< returning with status 0x%0X  ", rc));
    return rc;
}

int32_t daVinci2D_ModifyFontStyle(DavinciFont *font, int32_t stylesToAdd,
                                  int32_t stylesToRemove, uint32_t newPointSize)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_MJR, MOD_FON, "daVinci2D_ModifyFontStyle font =%x stylesToAdd=%d stylesToRemove= %d newPointSize = %d ", font,stylesToAdd,stylesToRemove,newPointSize));

    /* sujay -- this check fails & hence no no font is rendered.
    if ((font != NULL) && ((stylesToAdd&FONTSTYLE_UNUSED_MASK)==0) && ((stylesToRemove&FONTSTYLE_UNUSED_MASK)==0)) */
	if (font != NULL)
    {
    	LONG previousStyle = font->fontFormatProperties.style;
		LONG previousPointSize = font->fontFormatProperties.pointSize;
        font->fontFormatProperties.style &= (~stylesToRemove);
		if(stylesToAdd & FONTSTYLE_PLAIN)
		{
			font->fontFormatProperties.style = FONTSTYLE_PLAIN;
		}
		else
		{
       		 font->fontFormatProperties.style |= stylesToAdd;
		}
        if (newPointSize > 0)
        {
            font->fontFormatProperties.pointSize = newPointSize;
        }
		rc = getNdsCoreFont(font);
		if(rc == ERR_DAVINCI_OK)
		{
			fillInFontMetrics(font, font->fontFormatProperties.pointSize);
		}
		else
		{
			/* reverting the font properties to the previous, since getNdsCoreFont failed to get the native font*/
			font->fontFormatProperties.style = previousStyle;
			font->fontFormatProperties.pointSize = previousPointSize;
		}
    }

    DBG((CVR_MJR, MOD_FON, "daVinci2D_ModifyFontStyle font->fontFormatProperties.style=%d font->fontFormatProperties.pointSize= %d newPointSize = %d ", font->fontFormatProperties.style,font->fontFormatProperties.pointSize));
    return rc;
}


int32_t daVinci2D_FillFontMetrics(DavinciFont *font, DaVinciFontMetrics *metrics)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((font != NULL) && (metrics != NULL))
    {
        metrics->pointSize  =   font->metrics.pointSize;
        metrics->ascent     =   font->metrics.ascent;
        metrics->descent    =   font->metrics.descent;
        metrics->leading    =   font->metrics.leading;
        rc = ERR_DAVINCI_OK;
    }
     DBG((CVR_MJR, MOD_FON, "daVinci2D_FillFontMetrics font =%x pointSize=%d font->metrics.ascent= %d font->metrics.descent = %d font->metrics.leading=%d ", font,font->metrics.pointSize,font->metrics.ascent,font->metrics.descent,font->metrics.leading));
    return rc;
}


BOOLEAN daVinci2D_FontExist(DavinciFont *font)
{
    BOOLEAN font_exist= FALSE;
    DavinciFont *temp_font=font_list;

    while(temp_font != NULL)
    {
        if(temp_font == font)
        {
            font_exist = TRUE;
            break;
        }
        temp_font= temp_font->next;
    }
    return font_exist;
}

/* ***************************************************************************

  Canvas Objects

*************************************************************************** */

int32_t daVinci2D_GetAbsoluteScreenSize(int32_t *pw, int32_t *ph)
{
    if (pw != NULL) pw[0] = outputScreenWidth;
    if (ph != NULL) ph[0] = outputScreenHeight;
    return ERR_DAVINCI_OK;
}

#ifdef ENABLE_MEM_STATS
void Mem_Stats_DynamicCanvasList()
{
    DavinciCanvas  *canvas = NULL;
    int i= 0;
    int total_memory = 0;
    canvas = canvas_list;
    printf("\n--------------- DYNAMIC CANVAS DIAGNOSTICS ------------\n");
    while(canvas != NULL)
    {

        if(canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            i++;
            printf("%02d | width = %08d, height = %08d, memory=%08d \n",i, canvas->driverData->width,canvas->driverData->height,4*canvas->driverData->width*canvas->driverData->height);
            total_memory+= canvas->driver->pfBytesPerPixel()*canvas->driverData->width*canvas->driverData->height;
        }
        canvas = canvas->next;
    }
    printf("\n----------------------------------------------------------\nTotal Memory Used for Dynamic Canvases (%d) = %08d KB\n",i,total_memory/1024);
}
#endif /* ENABLE_MEM_STATS */


#if defined(DYNAMIC_CANVAS_DIAGNOSTICS) || defined(GRAPHICS_DYNAMIC_CANVAS_PROFILING)
static void printDynamicCanvasList()
{
    DavinciCanvas  *canvas = NULL;
    int i= 0;
    int total_memory = 0;
    canvas = canvas_list;
    DBG((CVR_API, MOD_MEM, "\nGRAPHICS\n--------------------------- DYNAMIC CANVAS DIAGNOSTICS\n---------------------------\n"));
    while(canvas != NULL)
    {

        if(canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            i++;
            DBG((CVR_FRQ, MOD_MEM, "%02d | width = %08d, height = %08d, memory=%08d \n",i, canvas->driverData->width,canvas->driverData->height,4*canvas->driverData->width*canvas->driverData->height));
            total_memory+= canvas->driver->pfBytesPerPixel()*canvas->driverData->width*canvas->driverData->height;
        }
        canvas = canvas->next;
    }
    DBG((CVR_API, MOD_MEM, "\n----------------------------------------------------------\nTotal Memory Used for Dynamic Canvases (%d) = %08d KB\n",i,total_memory/1024));
}
#endif

#ifdef GRAPHICS_DYNAMIC_CANVAS_PROFILING


void enableDynamicCanvasProfiling(SHORT enable)
{
    DavinciCanvas *profCanvas = NULL;
    if (enable)
    {
        /*Get the Intial Statistic of Dynamic Canvas like:*
          No. of active Canvas
          Total Memory Occupied by the canvas.
          */
          dynCanvasProfile.headCanvas = canvas_list;

          dynCanvasProfile.intialCount = 0;
          dynCanvasProfile.intialMemory = 0L;

          profCanvas = canvas_list;
          while (profCanvas != NULL)
          {
                if (profCanvas->driver->type == DRIVER_TYPE_DYNAMIC)
                {
                    dynCanvasProfile.intialCount++;
                    dynCanvasProfile.intialMemory += profCanvas->driver->pfBytesPerPixel() * profCanvas->driverData->width * profCanvas->driverData->height;
                }
                profCanvas = profCanvas->next;
          }
    }
    else
    {
        printDynamicCanvasList();

        dynCanvasProfile.finalMemory = 0L;
        dynCanvasProfile.finalCount = 0;

        profCanvas =  canvas_list;
        while (profCanvas != NULL)
        {
            if (profCanvas->driver->type == DRIVER_TYPE_DYNAMIC)
            {

                dynCanvasProfile.finalCount++;
                dynCanvasProfile.finalMemory += profCanvas->driver->pfBytesPerPixel() * profCanvas->driverData->width * profCanvas->driverData->height;
            }

            profCanvas = profCanvas->next;
        }



        DBG((CVR_API, MOD_MEM, "\n|-------------------------------DYNAMIC CANVAS PROFILING--------------------------------|\n"));
        DBG((CVR_API, MOD_MEM, "|Intial Canvas | Final Canvas | Net Canvas | Intial Canvas | Final Canvas |  Net Canvas   |\n"));
        DBG((CVR_API, MOD_MEM, "|   Count      |    Count     |   Created  |   Memory (KB) |  Memory (KB) |   Memory (KB) |\n"));
        DBG((CVR_API, MOD_MEM, "|-----------------------------------------------------------------------------------------|\n"));
        DBG((CVR_API, MOD_MEM, "|%13d | %12d | %10d | %13ld | %12ld | %13ld |\n",
                dynCanvasProfile.intialCount,
                dynCanvasProfile.finalCount,
                dynCanvasProfile.finalCount - dynCanvasProfile.intialCount,
                (dynCanvasProfile.intialMemory / 1024),
                (dynCanvasProfile.finalMemory / 1024),
                ((dynCanvasProfile.finalMemory / 1024) - (dynCanvasProfile.intialMemory / 1024))));
        DBG((CVR_API, MOD_MEM, "|-----------------------------------------------------------------------------------------|\n"));
        dynCanvasProfile.headCanvas = NULL;
        dynCanvasProfile.intialCount = 0;
        dynCanvasProfile.finalCount = 0;
        dynCanvasProfile.intialMemory = 0L;
        dynCanvasProfile.finalMemory = 0L;
    }
}

#endif


int32_t daVinci2D_CreateCanvas(uint8_t *driverType, int32_t x, int32_t y, int32_t width, int32_t height, DavinciCanvas **returnResult)
{
     int32_t rc  =  ERR_DAVINCI_FAILED;

    PROFILING_TIME_DECLARATION(start_time,end_time,diff_time);
    PROFILING_TIME_DECLARATION(clear_rect_start_time,clear_rect_end_time,clear_rect_time_taken);
    PROFILING_GET_CANVAS_START_TIME(start_time);

     rc = createCanvas(driverType, x, y, width, height, returnResult);
     if ((rc == ERR_DAVINCI_OK) &&  ((*returnResult)->driver->type == DRIVER_TYPE_DYNAMIC))
     {

       PROFILING_GET_START_TIME(clear_rect_start_time);

          rc = daVinci2D_ClearRect(*returnResult, x, y, width, height);

       PROFILING_COUNT_INCREMENT(createCanvasCount);
       PROFILING_GET_TIME_DIFFERENCE(clear_rect_start_time,clear_rect_end_time,clear_rect_time_taken);
       PROFILING_GET_CANVAS_TIME_DIFFERENCE(start_time,end_time,diff_time);
       PROFILING_UPDATE_CANVAS_NODE(clear_rect_time_taken,OPERATION_CREATE_CANVAS);
     }

     return rc;

}

static int32_t createCanvas(uint8_t *driverType, int32_t x, int32_t y, int32_t width, int32_t height, DavinciCanvas **returnResult)
{
    int32_t rc                  =   ERR_DAVINCI_FAILED;
    DavinciCanvas   *canvas     =   NULL;
    DavinciDriver*  driver      =   findDriver(driverType);
#if defined(_WIN32) || defined(MHDK_STBS)
      ULONG freeCMMbefore = 0;
      ULONG freeCMMafter=0;
      CMM_STATS stats;
#endif /*   _WIN32 || MHDK_STBS */
    DBG((CVR_API, MOD_DV3, "CreateCanvas %s %dx%d@%d,%d", driverType, width, height, x, y));

    if (driver == NULL)
    {
        rc = ERR_DAVINCI_BADPARAM;
    } else {
#if 0 /* TODO: handle exclusive/windowed mode separately for OSD1/2 */

        /* If driver only supports exclusive mode, check that we're in
        that mode */
        if (driver->modeType & DRIVER_MODE_EXCLUSIVE)
        {
          rc = daVinciWM_EnsureExclusive();
          if (rc != ERR_DAVINCI_OK) return rc;
        }

        /* If driver only supports windowed mode, ensure we are not in
         exclusive mode */
        if (driver->modeType & DRIVER_MODE_WINDOWED)
        {
           rc = daVinciWM_EnsureExclusive();
           if (rc != ERR_DAVINCI_NOT_EXCLUSIVE) return ERR_DAVINCI_FAILED;
        }
#endif
        DBG((CVR_FRQ, MOD_DV3, "daVinciHEAP_allocate-sizeof(DavinciCanvas): %d\n",sizeof(DavinciCanvas)));

#if defined(_WIN32) || defined(MHDK_STBS)
         if (daVinciHEAP_GetFreeCMM_Memory(&freeCMMbefore)==NOT_OK)
        {
            freeCMMbefore = 0;
        }
#endif /*   _WIN32 || MHDK_STBS */
        canvas = daVinciHEAP_allocate(sizeof(DavinciCanvas),
                                      DAVINCI_HEAP_USER_STRUCT_CANVAS);
        if (canvas == NULL )
        {
            DBG((CVR_ERR, MOD_DV3, "failed to allocate canvas struct"));
            rc = ERR_DAVINCI_NOMEM;
        } else {
            canvas->fontList.fonts = NULL;
            canvas->fontList.listSize = 0;
            canvas->unicodeRangeInfo.rangeArraySize = 0;
            canvas->unicodeRangeInfo.unicodeRangeArray = NULL;
            canvas->previous            =   NULL;
            canvas->next                =   NULL;
            canvas->driver              =   driver;
            canvas->driverData          =   NULL;

            canvas->originX             =   0;
            canvas->originY             =   0;
            canvas->clipX               =   0;
            canvas->clipY               =   0;
            canvas->clipW               =   width;
            canvas->clipH               =   height;
            canvas->hasClip         =  FALSE;

        /* -- Setup later
            int32_t             boundsX, boundsX2;
            int32_t             boundsY, boundsY2;
        */

            canvas->lineWidth           =   1;
            canvas->textMode            =   TEXTMODE_TRANSPARENT;

            canvas->xorColor            =   0;  /* setup after driver */
            canvas->xorEnabled          =   0;

            canvas->graphicColor        =   0;  /* setup after driver */
            canvas->brushColor          =   0;  /* setup after driver */
            canvas->textColor           =   0;  /* setup after driver */
            canvas->textBackColor       =   0;  /* setup after driver */
            canvas->textShadowColor     =   0;  /* setup after driver */
            canvas->enableTextAliasing          =   ANTIALIASING_ENHANCED_BLEND;
            canvas->colorTestAllowanceRed       =   0;
            canvas->colorTestAllowanceGreen     =   0;
            canvas->colorTestAllowanceBlue      =   0;
            canvas->colorTestAllowanceAlpha     =   0;
            canvas->currentFont         =   NULL;
            canvas->lock_count = 0;
            canvas->imageTAG = 0;
            canvas->underline.style = 0;
            canvas->strikethrough.style = 0;
            canvas->planeID = NULL;
            canvas->isDisposed = FALSE;
            canvas->hAlign = TEXT_STYLE_ALIGN_LEFT;
            canvas->vAlign = TEXT_STYLE_ALIGN_TOP;
            canvas->underline.thickness = GRAPHICS_UNDERLINE_THICKNESS;
            canvas->underline.position = GRAPHICS_UNDERLINE_OFFSET;

            PROFILING_INITIALISE_CANVAS_PLACEHOLDER;

#if defined(WIN32) || defined(MHDK_STBS)
            canvas->canvasMemory =0;
#endif  /*   _WIN32 || MHDK_STBS */

            rc = canvas->driver->pfCreate(canvas, x, y, width, height);

#if defined(_WIN32) || defined(MHDK_STBS)
            if (daVinciHEAP_GetFreeCMM_Memory(&freeCMMafter)==NOT_OK)
            {
                freeCMMafter = 0;
            }
            canvas->canvasMemory = freeCMMbefore - freeCMMafter;
#endif /*   _WIN32 || MHDK_STBS */

            if (rc != ERR_DAVINCI_OK)
            {
                DBG((CVR_ERR, MOD_DV3, "driver->create failed"));
                /* Failed - kill any resources */
                daVinciHEAP_free(canvas);
                canvas = NULL;
                *returnResult = NULL;
            }
            else
            {

                /* Get driver to setup default canvas colors */
                canvas->xorColor            =   canvas->driver->pfToDriverColor(canvas, 0x00000000);
                canvas->graphicColor        =   canvas->driver->pfToDriverColor(canvas, 0xFFFFFFFF);
                canvas->brushColor          =   canvas->driver->pfToDriverColor(canvas, 0xFFC0C0C0);
                canvas->textColor           =   canvas->driver->pfToDriverColor(canvas, 0xFF000000);
                canvas->textBackColor       =   canvas->driver->pfToDriverColor(canvas, 0x00000000);
                canvas->textShadowColor     =   canvas->driver->pfToDriverColor(canvas, 0xFF202020);



                /* Get clipping area and user->driver coordinate
                   transforms */
                updateTransform(canvas);

                if ( rc == ERR_DAVINCI_OK )
                {
                     /* If we're doing okay so far, allocate polygon buffers */
                    canvas->driverData->polyMinY        =   height;
                    canvas->driverData->polyMaxY        =   0;
                    canvas->driverData->polyLimits[0]   =   daVinciHEAP_allocate(height * sizeof(int32_t), DAVINCI_HEAP_USER_POLYGON);
                    canvas->driverData->polyLimits[1]   =   daVinciHEAP_allocate(height * sizeof(int32_t), DAVINCI_HEAP_USER_POLYGON);

                    if ((canvas->driverData->polyLimits[0] == NULL) || (canvas->driverData->polyLimits[1] == NULL))
                    {
                        DBG((CVR_ERR, MOD_DV3, "failed to allocate polygon buffers"));
                        rc = ERR_DAVINCI_NOMEM;
                        if ( canvas->driverData->polyLimits[0] != NULL )
                        {
                            daVinciHEAP_free(canvas->driverData->polyLimits[0]);
                        }
                        if ( canvas->driverData->polyLimits[1] != NULL )
                        {
                            daVinciHEAP_free(canvas->driverData->polyLimits[1]);
                        }
                        canvas->driver->pfDestroy(canvas);
                        daVinciHEAP_free(canvas);
                        canvas = NULL;
                        *returnResult = NULL;
                    }
                    else
                    {
                        daVinci2D_LockCanvasList(0);
                        /* Attach new canvas to global list */
                        canvas->next =   canvas_list;
                        if (canvas->next != NULL)
                        {
                            canvas->next->previous = canvas;
                        }
                        canvas_list = canvas;

                        PROFILING_GET_CANVAS_POINTER;

                        /* return */
                        *returnResult = canvas;
                        daVinci2D_UnLockCanvasList();
                    }
                }

            }
        }
    }

#ifdef DYNAMIC_CANVAS_DIAGNOSTICS
    printDynamicCanvasList();
#endif
    return rc;
}

/* ********************************************************* */


static
uint32_t getpxlformat(void *pdata)
{
    ImageDecoderData *imd = pdata;
    return imd->canvas->driver->pfGetPixelFormat();
}

static
uint32_t getpxl(void *pdata, uint32_t argb)
{
    ImageDecoderData *imd = pdata;
    return imd->canvas->driver->pfToDriverColor(imd->canvas, argb);
}

static
int32_t wrtln(void *pdata, void *buffer, int nPixels, int scanline)
{
    ImageDecoderData *imd = pdata;
    uint8_t *data = buffer;
    int32_t x = imd->x;
    int32_t y = imd->y + scanline;
    int32_t w = nPixels;
    int32_t h = 1;

    if(!clipRect(imd->canvas, &x, &y, &w, &h))
        return ERR_DAVINCI_OK;
    if(x != imd->x)
        data += imd->canvas->driver->pfBytesPerPixel() * (x - imd->x);

    return imd->canvas->driver->pfWriteImageLine(imd->canvas, x, y, w,
                                                 data, imd->mode, 0);
}



int32_t daVinci2D_DrawImage(DavinciCanvas *canvas, uint8_t *data, int32_t len,
                            int32_t x, int32_t y, int32_t w, int32_t h,
                            uint32_t mode)
{
    int32_t err = ERR_DAVINCI_OK;
    ImageDecoderClass *decoder_class = NULL;
    ImageDecoder *decode = NULL;
    ImageDecoderData imd;
     int width, height;

    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);

    imd.canvas = canvas;
    imd.x = x;
    imd.y = y;
    /* CQ-245258 */
    if ( mode == BLITMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP )
    {
        imd.mode = WRITEIMAGELINEMODE_BITMAPDECODER_LOCAL_PALETTE_AS_COLORMAP ;
    }
    else if (mode == BLITMODE_DECODER_DEFAULT)
    {
        imd.mode = WRITEIMAGELINEMODE_DECODER_DEFAULT;
    }
    else if (mode & BLITMODE_NO_TRANSPARENT)
    {
        imd.mode = WRITEIMAGELINEMODE_COPY;
    }
    else if (mode & BLITMODE_HAS_BACKGROUND)
    {
        imd.mode = WRITEIMAGELINEMODE_TRANSP_IS_COLOR;
    }
    else if (mode & BLITMODE_MASK)
    {
        imd.mode = WRITEIMAGELINEMODE_OPAQUE_IS_COLOR;
    }
    else if (mode & BLITMODE_TRANSPARENT_BLEND)
    {
        imd.mode = WRITEIMAGELINEMODE_TRANSP_BLEND;
    }
    else if(mode & BLITMODE_IGNORE_TRANSPERENT)
    {
        imd.mode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
    }
    else
    {
        imd.mode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
    }

    if (canvas == NULL)
    {
        err = ERR_DAVINCI_BADPARAM;
    }

    if (err == ERR_DAVINCI_OK)
    {
        decoder_class = getImageDecoder(data, len);
        if (decoder_class == NULL)
        {
            err = ERR_DAVINCI_IMAGE_DECODE;
        }
    }

    if (err == ERR_DAVINCI_OK)
    {
        int bpp = canvas->driver->pfBytesPerPixel();
        err = decoder_class->init(data, len, bpp, getpxl,wrtln, &decode,getpxlformat);
    }

    if (err == ERR_DAVINCI_OK)
    {

        err = decode->cls->getSize(decode, &width, &height);
    }

    if (err == ERR_DAVINCI_OK)
    {
        err = daVinci2D_LockCanvas(canvas);
    }

    if (err == ERR_DAVINCI_OK)
    {
        PROFILING_GET_START_TIME(prev_time);
		/* Palette to be used for decoding Palette based image is Image palette */
        decode->paletteToUse = DAVINCI_USE_IMAGE_PALETTE;
        err = decode->cls->decode(decode, &imd);

        PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);

        /*Destination canvas rectangle updated.*/
        /*CQ 278759: DBS FIX for Scale and Blit*/
        canvas->driverData->dirtyRect.x = canvas->originX + x + canvas->driverData->x;
        canvas->driverData->dirtyRect.y = canvas->originY + y + canvas->driverData->y;
        canvas->driverData->dirtyRect.width = width;
        canvas->driverData->dirtyRect.height = height;
        err = contigMsync(canvas, "daVinci2D_DrawImage");
        daVinci2D_UnlockCanvas(canvas);
    }

    if (decode != NULL)
    {
        decode->cls->finalize(decode);
    }

    PROFILING_UPDATE_DECODE_NODE(OPERATION_DRAW_IMAGE, OSGetTaskID(), diff_time, decode->cls->getImageType(),width,height,
                                (width*height*(canvas->driver->pfBytesPerPixel())), err);

    return err;
}

int32_t daVinci2D_CreateCanvasFromImageData(uint8_t *driverName, uint8_t *imageData, int32_t imageDataLen, DavinciCanvas **returnResult)
{
    int32_t rc = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_IMG, "Entry:daVinci2D_CreateCanvasFromImageData()"));

    /*Calling the new function with paletteSource parameter as '0' i.e., to use image palette*/
    rc = daVinci2D_CreateCanvasFromImageDataWithPaletteInfo(driverName, imageData, imageDataLen, DAVINCI_USE_IMAGE_PALETTE, returnResult);

    DBG((CVR_API, MOD_IMG, "Exit with status 0x%0X",rc));
    return rc;
}

/*daVinci2D_CreateCanvasFromImageDataWithPaletteInfo:
 * Takes an extra parameter 'palleteSource' which specifies which palette to use while decoding palette based PNG images- System palette or image palette.
 */
int32_t daVinci2D_CreateCanvasFromImageDataWithPaletteInfo(uint8_t *driverName, uint8_t *imageData, int32_t imageDataLen, uint8_t palleteSource, DavinciCanvas **returnResult)
{
    int32_t width = 0, height = 0;
    int32_t rc = ERR_DAVINCI_OK;
    ImageDecoderClass *decoder_class = NULL;
    DavinciDriver*  driver = NULL;
    ImageDecoder *decode = NULL;
    int32_t bytesPerPixel = 0;
    ImageDecoderData imd = {NULL};

    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_TIME_DECLARATION(prev_time_decoder,curr_time_decoder,diff_time_decoder);
    PROFILING_GET_CANVAS_START_TIME(prev_time);
    PROFILING_COUNT_INCREMENT(createCanvasImageCount);

    DBG((CVR_API, MOD_IMG, "Enter daVinci2D_CreateCanvasFromImageDataWithPaletteInfo"));

    if ((driverName == NULL) || (imageData == NULL) || (imageDataLen == 0))
    {
        DBG((CVR_ERR, MOD_IMG, "EXIT with status ERR_DAVINCI_BADPARAM "));
        return ERR_DAVINCI_BADPARAM;
    }

    decoder_class = getImageDecoder(imageData, imageDataLen);
    if (decoder_class == NULL)
    {
        DBG((CVR_ERR, MOD_IMG, " EXIT  with Status:ERR_DAVINCI_IMAGE_DECODE since no suitable decoder found"));
        return ERR_DAVINCI_IMAGE_DECODE;
    }

    driver = findDriver(driverName);
    if (driver == NULL)
    {
        DBG((CVR_ERR, MOD_IMG, "EXIT with status since No suitable Driver found"));
        return ERR_DAVINCI_BADDRIVER;
    }

    if (driver->pfBytesPerPixel == NULL)
    {
        DBG((CVR_MJR, MOD_IMG, "HACK: bytesPerPixel, pseudo driver - assume 1\n"));
        bytesPerPixel = 1;
    } else {
        bytesPerPixel = driver->pfBytesPerPixel();
    }

    rc = decoder_class->init(imageData, imageDataLen, bytesPerPixel, getpxl, wrtln, &decode,getpxlformat);

    if (rc != ERR_DAVINCI_OK || decode == NULL)
    {
        DBG((CVR_ERR, MOD_IMG, " EXIt with status ERR_DAVINCI_IMAGE_DECODE since Decoder class initialisation failed"));
        return ERR_DAVINCI_IMAGE_DECODE;
    }

    rc = decode->cls->getSize(decode, &width, &height);
    decode->paletteToUse = palleteSource; /*Updating the palette info*/
    if (rc == ERR_DAVINCI_OK)
    {
        rc = createCanvas(driverName, 0, 0, width, height, returnResult);
        if (rc == ERR_DAVINCI_OK)
        {
            rc = daVinci2D_LockCanvas(returnResult[0]);
            if (rc == ERR_DAVINCI_OK)
            {
                imd.canvas = *returnResult;
                imd.x = 0;
                imd.y = 0;
                imd.mode = WRITEIMAGELINEMODE_COPY;
                if(DECODER_CLASS_IS_AGIF(decoder_class))
                {
                    APIGifInitialize(imageData,(TAG *)(&(returnResult[0]->imageTAG)));
                }
                else
                {
                    PROFILING_GET_START_TIME(prev_time_decoder);

                    rc = decode->cls->decode(decode, &imd);

                    PROFILING_GET_TIME_DIFFERENCE(prev_time_decoder,curr_time_decoder,diff_time_decoder);

                    if(rc != ERR_DAVINCI_OK && rc != ERR_DAVINCI_NOMEM)
                    {
                        DBG((CVR_ERR, MOD_IMG, " Decode failed Status: 0x%0X", rc));
                        rc = ERR_DAVINCI_IMAGE_DECODE;
                    }
                }
                /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
                returnResult[0]->driverData->dirtyRect.width = 0;
                rc = contigMsync(returnResult[0], "daVinci2D_CreateCanvasFromImageDataWithPaletteInfo");
                daVinci2D_UnlockCanvas(returnResult[0]);
            }
            PROFILING_GET_CANVAS_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
            PROFILING_UPDATE_CANVAS_NODE(CLEAR_RECT_NOT_APPLICABLE,OPERATION_CREATE_CANVAS_FROM_IMAGE_DATA);
            if(rc != ERR_DAVINCI_OK)
            {
                daVinci2D_DestroyCanvas(returnResult);
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_IMG, " Canvas Creation failed Status: 0x%0X", rc));
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_IMG, " Get size failed Status: 0x%0X", rc));
        rc = ERR_DAVINCI_IMAGE_DECODE;
    }
    decode->cls->finalize(decode);
    PROFILING_UPDATE_DECODE_NODE_INFO(OPERATION_CREATE_CANVAS_FROM_IMAGE_DATA, OSGetTaskID(), diff_time_decoder,
                                decode->cls->getImageType(), width, height, (width*height*(driver->pfBytesPerPixel())), palleteSource, rc);

    DBG((CVR_API, MOD_IMG, "Exit with status 0x%0X",rc));
    return rc;
}


int32_t daVinci2D_CreateCanvasFromImageDataEx(uint8_t *driverName,uint8_t *imageData,int32_t imageDataLen,int32_t canvasWidth,int32_t canvasHeight,DavinciCanvas **outCanvas)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DavinciCanvas *tempCanvas = NULL;
    int32_t tempWidth  = 0;
    int32_t tempHeight = 0;

    if ((driverName == NULL) || (imageData == NULL) || (imageDataLen == 0))
    {
        return ERR_DAVINCI_BADPARAM;
    }

    /* Creating a temporary canvas out of the image */
    rc = daVinci2D_CreateCanvasFromImageData(driverName, imageData, imageDataLen, &tempCanvas);
    if (rc == ERR_DAVINCI_OK)
    {
        daVinci2D_GetRealCanvasDimensions(tempCanvas, &tempWidth, &tempHeight);

        /* Added for the async image decode,when app is not passing width and
         * height, for that case image width and height is considered
         */
        if((canvasWidth == 0) && (canvasHeight == 0))
        {
            canvasWidth  = tempWidth;
            canvasHeight = tempHeight;
        }

        if((tempWidth != canvasWidth) || ( tempHeight != canvasHeight))
        {
            rc = createCanvas(driverName, 0, 0, canvasWidth, canvasHeight, outCanvas);
            if (rc == ERR_DAVINCI_OK)
            {
                /* Blit */
                rc = daVinci2D_Blit(*outCanvas, 0, 0, canvasWidth-1, canvasHeight-1, tempCanvas, 0, 0, tempCanvas->driverData->width-1,
                                          tempCanvas->driverData->height-1, 0, BLITMODE_NO_TRANSPARENT);
                if (rc != ERR_DAVINCI_OK)
                {
                    daVinci2D_DestroyCanvas(outCanvas);
                }
                daVinci2D_DestroyCanvas(&tempCanvas);
            }
        }
        else
        {
            *outCanvas = tempCanvas;
        }
    }
    return rc;
}

/* Only dynamic canvases are allowed */
int32_t daVinci2D_CreateCachedCanvasFromImageData(DavinciCacheImageData *cacheImageData)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_API, MOD_CHE, "daVinci2D_CreateCachedCanvasFromImageData Enter"));
    if (isDriverDynamic(cacheImageData->driverName) == FALSE)
    {
        DBG((CVR_ERR, MOD_CHE, "Bad Driver cacheImageData->driverName = %s ",cacheImageData->driverName));
        return ERR_DAVINCI_BADPARAM;
    }

    rc = DavinciCanvasCache_getCanvasReference(cacheImageData);

    if (rc == ERR_DAVINCI_OK) /* cache hit */
    {
        DBG((CVR_FRQ, MOD_CHE, "daVinci2D_CreateCachedCanvasFromImageData Image found in cache"));
        PROFILING_CACHE_HIT_COUNT(cache_hit_count);
        return ERR_DAVINCI_OK;
    }

    rc = daVinci2D_CreateCanvasFromImageData(cacheImageData->driverName, cacheImageData->imageData, cacheImageData->imageDataLen, cacheImageData->returnResult);

    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_CHE, "daVinci2D_CreateCachedCanvasFromImageData Error Imagedecoding rc = %x",rc ));
        return rc;
    }

    if (DavinciCanvasCache_addCanvas(cacheImageData) == ERR_DAVINCI_OK)
    {
        PROFILING_FILL_UP_CACHE_DETAILS;
    }
    else
    {
        DBG((CVR_API, MOD_CHE, "Image could not be cached because of no memory "));
    }
    DBG((CVR_API, MOD_CHE, "daVinci2D_CreateCachedCanvasFromImageData Exit",rc));
    return rc;
}

int32_t daVinci2D_GetCachedCanvas(CachedCanvasIdentifier *attributes, DavinciCanvas **returnResult)
{
	int32_t rc = ERR_DAVINCI_OK;
	DavinciCacheImageData cacheImageData = {0};

    	DBG((CVR_API, MOD_CHE, "daVinci2D_GetCachedCanvas Enter"));
	cacheImageData.imageType = attributes->type;
	if(cacheImageData.imageType  == DAVINCI_CACHE_IMAGE_TYPE_STRING )
	{
		cacheImageData.imageName = attributes->cachedCanvasName.URL;
	}
	else if (cacheImageData.imageType  == DAVINCI_CACHE_IMAGE_TYPE_ID  )
	{
		cacheImageData.cacheID = attributes->cachedCanvasName.ID;
	}
	else
	{
		rc = ERR_DAVINCI_BADPARAM;
		DBG((CVR_ERR, MOD_CHE, "daVinci2D_GetCachedCanvas ERR_DAVINCI_BADPARAM"));
	}
	if(rc == ERR_DAVINCI_OK)
	{
		cacheImageData.cachePartitionID = attributes->cachePartitionID;
		cacheImageData.returnResult = returnResult;
		rc  = DavinciCanvasCache_getCanvasReference(&cacheImageData);
	}
    	DBG((CVR_API, MOD_CHE, "daVinci2D_GetCachedCanvas Exit",rc));
	return rc;
}


/*
* daVinci2D_CreateCachedCanvasFromImageDataWithPaletteInfo():
* Application should purge the image created using system palette if the system palette is changed.
* Also it should use different cache id if a single image is decoded with image and system palette together.
*/
int32_t daVinci2D_CreateCachedCanvasFromImageDataWithPaletteInfo(uint8_t *driverName, uint8_t *imageData, int32_t imageDataLen, uint32_t cachePartitionID, uint32_t cacheID, uint32_t cachePriority, uint8_t palleteSource, DavinciCanvas **returnResult)
{
    int32_t rc = ERR_DAVINCI_FAILED;
	DavinciCacheImageData cacheImageDataTemp = {0}, *cacheImageData = NULL;
    DBG((CVR_API, MOD_DV3, " ENTRY daVinci2D_CreateCachedCanvasFromImageDataWithPaletteInfo"));
    if ((driverName == NULL) || (imageData == NULL) || (imageDataLen == 0) || (isDriverDynamic(driverName) == FALSE) || returnResult == NULL)
    {
        DBG((CVR_ERR, MOD_DV3, " Bad parameters for daVinci2D_CreateCachedCanvasFromImageDataWithPaletteInfo"));
        return ERR_DAVINCI_BADPARAM;
    }
    cacheImageData = &cacheImageDataTemp;

	cacheImageDataTemp.driverName = driverName;
	cacheImageDataTemp.imageData = imageData;
	cacheImageDataTemp.imageDataLen = imageDataLen;
	cacheImageDataTemp.cachePartitionID = cachePartitionID;
	cacheImageDataTemp.cacheID = cacheID;
	cacheImageDataTemp.cachePriority = cachePriority;
	cacheImageDataTemp.returnResult = returnResult;
	cacheImageDataTemp.imageType = DAVINCI_CACHE_IMAGE_TYPE_ID;

    *returnResult = (DavinciCanvas*)DavinciCanvasCache_getCanvasReference(cacheImageData);

    if (*returnResult != NULL) /* cache hit */
    {
        PROFILING_CACHE_HIT_COUNT(cache_hit_count);
        DBG((CVR_FRQ, MOD_DV3, "Cache hit: returning cached reference-> cache ID=%d",cacheID));
        return ERR_DAVINCI_OK;
    }

    rc = daVinci2D_CreateCanvasFromImageDataWithPaletteInfo(driverName, imageData, imageDataLen, palleteSource, returnResult);
    DBG((CVR_FRQ, MOD_DV3, "After daVinci2D_CreateCanvasFromImageDataWithPaletteInfo: status=%d",rc));
    if (rc != ERR_DAVINCI_OK)
    {
        return rc;
    }

    PROFILING_FILL_UP_CACHE_DETAILS;
    DBG((CVR_FRQ, MOD_DV3, "Adding the canvas image decoded using system palette to cache-> cache id= %d",cacheID));
    DavinciCanvasCache_addCanvas(cacheImageData);
    DBG((CVR_API, MOD_DV3, "EXIT daVinci2D_CreateCachedCanvasFromImageDataWithPaletteInfo"));
    return rc;
}


int32_t daVinci2D_GetImageSize(uint8_t *data, int32_t len,
                               int32_t *w, int32_t *h)
{
    int32_t err = ERR_DAVINCI_OK;
    ImageDecoderClass *decoder_class = NULL;
    ImageDecoder *decode = NULL;

    if (data == NULL || w == NULL || h == NULL)
        return ERR_DAVINCI_BADPARAM;

    decoder_class = getImageDecoder(data, len);
    if (decoder_class == NULL)
    {
        return ERR_DAVINCI_IMAGE_DECODE;
    }

    decoder_class->init(data, len, 1, getpxl, wrtln, &decode,getpxlformat);

    if(decode == NULL)
        return ERR_DAVINCI_IMAGE_DECODE;

    err = decode->cls->getSize(decode, w, h);

    if(err != ERR_DAVINCI_OK)
        err = ERR_DAVINCI_IMAGE_DECODE;

    decode->cls->finalize(decode);

    return err;
}

/* ********************************************************* */

int32_t daVinci2D_CloneCanvas(DavinciCanvas *source, DavinciCanvas **returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    DavinciCanvas *canvas = NULL;

    if ( (source!=NULL) && ( returnResult != NULL ) )
    {
        /* copy source canvas struct, bump driver reference count, link to canvas list.
           If a font is registered, bump its ref count too. */
       canvas = daVinciHEAP_allocate(sizeof(DavinciCanvas),
                                      DAVINCI_HEAP_USER_STRUCT_CANVAS);
        if (canvas == NULL)
        {
            DBG((CVR_ERR, MOD_DV3, "failed to allocate canvas struct"));
            rc = ERR_DAVINCI_NOMEM;
        } else {

            memcpy( canvas, source, sizeof(DavinciCanvas) );

            canvas->driverData->referenceCount++;

            daVinci2D_LockCanvasList(0);

            /* Attach new canvas to global list */
            canvas->next                =   canvas_list;
            if (canvas->next != NULL)
            {
                canvas->next->previous = canvas;
            }
            canvas_list = canvas;

            PROFILING_GET_CANVAS_POINTER;

            *returnResult = canvas;

            daVinci2D_UnLockCanvasList();

            rc = OK;
        }

    }
    return rc;
}

/* Only to be called by cache Manager */
int32_t destroyPurgedCanvas(DavinciCanvas **canvas)
{
    return destroyCanvas(canvas);
}

static int32_t destroyCanvas(DavinciCanvas **canvas)
{
    int32_t rc = ERR_DAVINCI_BADDRIVER;

    if(canvas == NULL || canvas[0] == NULL)
        return ERR_DAVINCI_BADPARAM;


    if ((*canvas)->driverData != NULL)
    {
        (*canvas)->driverData->referenceCount--;

        if ((*canvas)->driverData->referenceCount == 0 )
        {
            daVinciHEAP_free((*canvas)->driverData->polyLimits[0]);
            daVinciHEAP_free((*canvas)->driverData->polyLimits[1]);
            if ((*canvas)->driver != NULL)  /* If the canvas is on plane, its possible that it might be already destroyed by application/GC.
                                                               So the drivermemory and canvas memory in native is already released */
            {
                PROFILING_DELETE_CANVAS;
                (*canvas)->driver->pfDestroy(*canvas);
            }
        }


        if ((*canvas)->previous != NULL)
        {
            (*canvas)->previous->next = (*canvas)->next;
        } else {
            daVinci2D_LockCanvasList(0);
            canvas_list = (*canvas)->next;

            PROFILING_GET_CANVAS_POINTER;
            daVinci2D_UnLockCanvasList();
        }

        if ((*canvas)->next != NULL)
        {
            (*canvas)->next->previous = (*canvas)->previous;
        }
        if((*canvas)->fontList.fonts != NULL)
        {
            daVinciHEAP_free((*canvas)->fontList.fonts);
            (*canvas)->fontList.fonts = NULL;
        }
        if((*canvas)->unicodeRangeInfo.unicodeRangeArray != NULL && (*canvas)->unicodeRangeInfo.rangeArraySize > 0)
        {
            daVinciHEAP_free((*canvas)->unicodeRangeInfo.unicodeRangeArray);
            (*canvas)->unicodeRangeInfo.unicodeRangeArray = NULL;
            (*canvas)->unicodeRangeInfo.rangeArraySize = 0;
        }
        daVinciHEAP_free(*canvas);
        *canvas = NULL;
        rc = ERR_DAVINCI_OK;
    }

#ifdef DYNAMIC_CANVAS_DIAGNOSTICS
        printDynamicCanvasList();
#endif

    return rc;
}

int32_t daVinci2D_DestroyCanvas(DavinciCanvas **canvas)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if(canvas == NULL || canvas[0] == NULL)
        return ERR_DAVINCI_BADPARAM;

    if ((*canvas)->planeID != NULL  &&  (*canvas)->isDisposed == TRUE)
    {
        /* A canvas on plane but corresponding plane already destroyed */
        daVinciHEAP_free((*canvas)->driverData);
        (*canvas)->driver = NULL;
    }
    else if ((*canvas)->driver->type == DRIVER_TYPE_DYNAMIC)
    {
        rc = DavinciCanvasCache_dropCanvasReference(*canvas);

        if(rc == ERR_DAVINCI_OK) /* canvas found in cache, and referenceCount dropped */
        {
            *canvas = NULL;
            return rc;
        }
    }
    return destroyCanvas(canvas); /* canvas not cached, destroy it! */
}

int32_t daVinci2D_Sync(DavinciCanvas *canvas)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        if (canvas->driver->pfSync == NULL)
        {
            rc = ERR_DAVINCI_OK;    /* doing a sync on an object with no method is okay (nothing to do) */
        } else {
            rc = canvas->driver->pfSync(canvas);
        }
    }
    return rc;
}

/* ***************************************************************************

  Canvas Properties

*************************************************************************** */

static BOOLEAN isEnhancedAntialiasingSupported(DavinciCanvas *canvas)
{
    BOOLEAN enhancedBlendSupported = FALSE;

    if (canvas->driver->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT
            || canvas->driver->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED
            || canvas->driver->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED
            || canvas->driver->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED
            || canvas->driver->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
            || canvas->driver->pfGetPixelFormat() == DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED
#endif
        )
    {
        enhancedBlendSupported = TRUE;
    }
    return enhancedBlendSupported;
}

int32_t daVinci2D_SetTextAliasingMode(DavinciCanvas *canvas, uint32_t mode)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if ((canvas != NULL) && (mode <= ANTIALIASING_ENHANCED_BLEND))
    {
        if (!(isEnhancedAntialiasingSupported(canvas) && (mode > ANTIALIASING_NORMAL)))
        {
            /* if plane does not support Enhanced Antialiasing, then just use normal anti-aliasing */
            mode = ANTIALIASING_NORMAL;
        }
        canvas->enableTextAliasing = mode;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetTextMode(DavinciCanvas *canvas, uint32_t mode)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    /*if ((canvas!=NULL) && ((mode==TEXTMODE_OPAQUE) || (mode==TEXTMODE_TRANSPARENT)))*/
	if (canvas != NULL)
    {
        canvas->textMode = mode;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetTextMode(DavinciCanvas *canvas, uint32_t *returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas!=NULL) && (returnResult!=NULL))
    {
        returnResult[0] = canvas->textMode;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetLineWidth(DavinciCanvas *canvas, int32_t width)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (width > 0))
    {
        canvas->lineWidth = width;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetLineWidth(DavinciCanvas *canvas, int32_t *returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (returnResult != NULL))
    {
        *returnResult = canvas->lineWidth;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetGraphicColorARGB(DavinciCanvas *canvas, uint32_t rgba)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->graphicColor        =   canvas->driver->pfToDriverColor(canvas, rgba);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetGraphicColorARGB(DavinciCanvas *canvas, uint32_t *returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (returnResult != NULL))
    {
        returnResult[0]             =   canvas->driver->pfToARGBColor(canvas, canvas->graphicColor);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetBrushColorARGB(DavinciCanvas *canvas, uint32_t rgba)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->brushColor          =   canvas->driver->pfToDriverColor(canvas, rgba);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetBrushColorARGB(DavinciCanvas *canvas, uint32_t *returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (returnResult != NULL))
    {
        returnResult[0]             =   canvas->driver->pfToARGBColor(canvas, canvas->brushColor);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetTextColorARGB(DavinciCanvas *canvas, uint32_t rgba)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->textColor           =   canvas->driver->pfToDriverColor(canvas, rgba);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetTextColorARGB(DavinciCanvas *canvas, uint32_t *returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (returnResult != NULL))
    {
        returnResult[0]             =   canvas->driver->pfToARGBColor(canvas, canvas->textColor);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetTextBackColorARGB(DavinciCanvas *canvas, uint32_t rgba)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->textBackColor           =   canvas->driver->pfToDriverColor(canvas, rgba);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetTextBackColorARGB(DavinciCanvas *canvas, uint32_t *returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (returnResult != NULL))
    {
        returnResult[0]             =   canvas->driver->pfToARGBColor(canvas, canvas->textBackColor);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetTextShadowColorARGB(DavinciCanvas *canvas, uint32_t rgba)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->textShadowColor         =   canvas->driver->pfToDriverColor(canvas, rgba);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetTextShadowColorARGB(DavinciCanvas *canvas, uint32_t *returnResult)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (returnResult != NULL))
    {
        returnResult[0]             =   canvas->driver->pfToARGBColor(canvas, canvas->textShadowColor);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetXORMode(DavinciCanvas *canvas, uint32_t rgba)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->xorColor            =   canvas->driver->pfToDriverColor(canvas, rgba);
        canvas->xorEnabled          =   1;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_UnsetXORMode(DavinciCanvas *canvas)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->xorEnabled          =   0;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}
int32_t daVinci2D_SetFont(DavinciCanvas *canvas, DavinciFont *font)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas!=NULL) && (font!=NULL))
    {
        canvas->currentFont = font;
        /*if font list sets to a canvas previously,free the canvas font list */
        if(canvas->fontList.fonts != NULL)
        {
            daVinciHEAP_free(canvas->fontList.fonts);
            canvas->fontList.fonts = NULL;
        }
        canvas->fontList.listSize = 0;
        if(canvas->unicodeRangeInfo.unicodeRangeArray != NULL && canvas->unicodeRangeInfo.rangeArraySize > 0)
        {
            daVinciHEAP_free(canvas->unicodeRangeInfo.unicodeRangeArray);
            canvas->unicodeRangeInfo.rangeArraySize = 0;
            canvas->unicodeRangeInfo.unicodeRangeArray = NULL;
        }
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

static int32_t updateCanvasFontList( DavinciCanvas *canvas, DavinciFont **font)
{
    int32_t i=0, count = 0;
    int32_t rc = ERR_DAVINCI_OK;
    uint32_t fontType = getFontType(canvas->currentFont->nativeFont);
    /*if first font set to canvas is panorama/schima then only update the canvas font list*/
    if(IS_COMPLEX_SCRIPT_FONT_TYPE(fontType))
    {
        for(i = 0; i < canvas->fontList.listSize; i++)
        {
            if(font[i] != NULL)
            {
                fontType = getFontType(font[i]->nativeFont);
                /*update canvas font list with only panorama/schima fonts*/
                if(IS_COMPLEX_SCRIPT_FONT_TYPE(fontType))
                {
                    /*if application is not updating font scriptid list, update the font scriptid list with default script id in the font file*/
                    rc |= daVinciFM_updateDefaultFontScriptIDList(font[i]);
                    canvas->fontList.fonts[count]=font[i];
                    count ++;
                }
                }
                else
                {
                    DBG((CVR_ERR, MOD_DV3,  "updateCanvasFontList(), font[%d] is NULL", i));
                    rc = ERR_DAVINCI_BADPARAM;
                break;
            }
        }
        canvas->fontList.listSize = count;
    }
    return rc;

}

int32_t daVinci2D_SetFontEx(DavinciCanvas *canvas, DavinciFont **fontList, int32_t listSize)
{
    int32_t rc = ERR_DAVINCI_BADPARAM ;
    if(listSize <= GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS)
    {
        canvas->currentFont = fontList[0];
        /*if font list sets to a canvas previously,free the canvas font list */
        if(canvas->fontList.fonts != NULL)
        {
            daVinciHEAP_free(canvas->fontList.fonts);
            canvas->fontList.fonts = NULL;
            canvas->fontList.listSize = 0;
        }
        if(canvas->unicodeRangeInfo.unicodeRangeArray != NULL && canvas->unicodeRangeInfo.rangeArraySize > 0)
        {
            daVinciHEAP_free(canvas->unicodeRangeInfo.unicodeRangeArray);
            canvas->unicodeRangeInfo.rangeArraySize = 0;
            canvas->unicodeRangeInfo.unicodeRangeArray = NULL;
        }
        canvas->fontList.fonts = daVinciHEAP_allocate(sizeof(DavinciFont*) * listSize, DAVINCI_HEAP_USER_STRUCT_CANVAS);
        if(canvas->fontList.fonts != NULL)
        {
            canvas->fontList.listSize = listSize;
            rc = updateCanvasFontList(canvas,fontList);
        }
        else
        {
            rc = ERR_DAVINCI_NOMEM;
            DBG((CVR_ERR, MOD_DV3,  "daVinci2D_SetFontEx() daVinciHEAP_allocate failed for size[%d]", sizeof(DavinciFont*) *listSize ));
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DV3,  "daVinci2D_SetFontEx(), fontlistsize is greater than GRAPHICS_MAX_NUMBER_OF_SCALABLE_FONTS"));
    }
    return rc;
}

int32_t daVinci2D_GetFont(DavinciCanvas *canvas, DavinciFont **returnedFont)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if ((canvas!=NULL) && (returnedFont!=NULL))
    {
        *returnedFont = canvas->currentFont;
        rc = ERR_DAVINCI_OK;
    }

    return rc;
}

int32_t daVinci2D_TranslateCanvasOrigin(DavinciCanvas *canvas, int32_t dx, int32_t dy)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if (canvas != NULL)
    {
        canvas->originX += dx;
        canvas->originY += dy;

        canvas->clipX-=dx;
        canvas->clipY-=dy;

        updateTransform(canvas);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetClip(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        if (w < 0)
        {
            x = x + w;
            w = -w;
        }

        if (h < 0)
        {
            y = y + h;
            h = -h;
        }

        canvas->clipX = x;
        canvas->clipY = y;
        canvas->clipW = w;
        canvas->clipH = h;
        canvas->hasClip = TRUE;
        updateTransform(canvas);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetClip(DavinciCanvas *canvas, int32_t *x, int32_t *y, int32_t *w, int32_t *h, int32_t *present)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas!=NULL) && (x!=NULL) && (y!=NULL) && (w!=NULL) && (h!=NULL) && (present!=NULL))
    {
        x[0] = canvas->clipX;
        y[0] = canvas->clipY;
        w[0] = canvas->clipW;
        h[0] = canvas->clipH;
        present[0] = canvas->hasClip;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_IntersectClipArea(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t w, int32_t h)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    int32_t x1,y1,w1,h1,dx,dy,dw,dh, present;
    /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
    canvas->driverData->dirtyRect.width = 0;

    rc = daVinci2D_GetClip( canvas, &x1, &y1, &w1, &h1, &present );
    if ( rc == OK )
    {
        getRectIntersect( x,y,w,h,x1,y1,w1,h1, &dx, &dy, &dw, &dh );
        rc = daVinci2D_SetClip(canvas, dx, dy, dw, dh);
    }

    return rc;
}

/* seriously untested! */
int32_t daVinci2D_ResetClipArea(DavinciCanvas *canvas)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->clipX = -canvas->originX;
        canvas->clipY = -canvas->originY;
        canvas->clipW = canvas->driverData->width;
        canvas->clipH = canvas->driverData->height;
        canvas->hasClip = FALSE;
        updateTransform(canvas);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetRealCanvasDimensions(DavinciCanvas *canvas, int32_t *width, int32_t *height)
{
    int32_t rc = ERR_DAVINCI_OK;

	if ((canvas == NULL) )
    {
        rc = ERR_DAVINCI_BADPARAM;
    }
    else
    {
        if (width != NULL)
        {
            *width = canvas->driverData->width;
        }
        if (height != NULL)
        {
            *height= canvas->driverData->height;
        }

    }

    return rc;
}

/* ***************************************************************************

  2D Primitives

*************************************************************************** */

int32_t daVinci2D_DrawRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t rc = ERR_DAVINCI_OK;
    if (canvas == NULL)
        rc = ERR_DAVINCI_BADPARAM;

    if(rc == ERR_DAVINCI_OK)
        rc = daVinci2D_LockCanvas(canvas);

    if(rc == ERR_DAVINCI_OK)
    {
        /* change the coordinates of start xy to absolute to canvas */
        int32_t px  =   x + canvas->originX;
        int32_t py  =   y + canvas->originY;

        if (width < 0)
        {
            width = -width;
            px = px - width;
        }
        if (height < 0)
        {
            height = -height;
            py = py - height;
        }

        if (width <= canvas->lineWidth)
        {
            rc = clipFillPositiveRect(canvas, px, py, width, height, canvas->graphicColor);
        } else {
            rc = clipFillPositiveRect(canvas, px, py, canvas->lineWidth, height, canvas->graphicColor);
            rc = clipFillPositiveRect(canvas, px+width-canvas->lineWidth, py, canvas->lineWidth, height, canvas->graphicColor);
        }

        if (height <= canvas->lineWidth)
        {
            rc = clipFillPositiveRect(canvas, px, py, width, height, canvas->brushColor);
        } else {
            rc = clipFillPositiveRect(canvas, px, py, width, canvas->lineWidth, canvas->graphicColor);
            rc = clipFillPositiveRect(canvas, px, py+height-canvas->lineWidth, width, canvas->lineWidth, canvas->graphicColor);
        }

        daVinci2D_UnlockCanvas(canvas);
    }
    return rc;
}

int32_t daVinci2D_FillRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    BOOLEAN isInsideVisibleArea = FALSE;
    BOOLEAN isOpAdded = FALSE;

    DBG((CVR_API, MOD_DV3, "Enter daVinci2D_FillRect"));
    DBG((CVR_MJR, MOD_DV3, "Fill Area:: Canvas[%p] XYWH[%d %d %d %d]", canvas, x, y, width, height));


    if (canvas != NULL)
    {
        uint32_t clearColor = canvas->brushColor;

        /*Check whether the area to be update, is inside the visible area*/
        isInsideVisibleArea = translateOriginAndClip(canvas, &x, &y, &width, &height);

        DBG((CVR_FRQ, MOD_DV3, "clearColor[%d] isInsideVisibleArea[%d] Translated XYWH[%d %d %d %d]",
                                            clearColor, isInsideVisibleArea,
                                            x, y, width, height));

        if(isInsideVisibleArea == TRUE)
        {
            DavinciRect dirtyRect = { 0 };

            dirtyRect.x = x + canvas->driverData->x;
            dirtyRect.y = y + canvas->driverData->y;
            dirtyRect.width = width;
            dirtyRect.height = height;

            /*
             * "isOpAdded" will be set to return in the below use-case
             * 1. Batch blit has been started by Application
             * 2. Operation is supported by the blitter
             */
            rc = addFillOperation(canvas, x, y, width, height, clearColor, &dirtyRect, &isOpAdded);

            DBG((CVR_FRQ, MOD_DV3, "isOpAdded[%d] rc[0x%x]", isOpAdded, rc));

            /*
             * The below code will execute only when the below condition has hit.
             * 1. Batch blit has not started
             * 2. Batch blit has started and the operation is not supported by the blitter
             */
            if(isOpAdded == FALSE)
            {
                /*Execute the partial list*/
                rc = Blitter_ExecutePartialBatchList();
                DBG((CVR_FRQ, MOD_DV3, "Execute Partial rc[0x%x]", rc));

                rc = fillOperation(canvas, x, y, width, height, clearColor);
            }
        }
        rc = ERR_DAVINCI_OK;
    }

    DAVINCI_DBG_PRINT_ON_ERROR((rc == ERR_DAVINCI_OK), MOD_DV3);

    DBG((CVR_API, MOD_DV3, "Exit daVinci2D_FillRect - status:0x%0X", rc));
    return rc;
}

int32_t daVinci2D_ClearRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    BOOLEAN isInsideVisibleArea = FALSE;
    BOOLEAN isOpAdded = FALSE;

    DBG((CVR_API, MOD_DV3, "Enter daVinci2D_ClearRect"));
    DBG((CVR_MJR, MOD_DV3, "Clear Area:: Canvas[%p] XYWH[%d %d %d %d]", canvas, x, y, width, height));

    if (canvas != NULL)
    {
        uint32_t clearColor = canvas->driver->pfToDriverColor(canvas, 0);

        /*Check whether the area to be update, is inside the visible area*/
        isInsideVisibleArea = translateOriginAndClip(canvas, &x, &y, &width, &height);

        DBG((CVR_FRQ, MOD_DV3, "clearColor[%d] isInsideVisibleArea[%d] Translated XYWH[%d %d %d %d]",
                                            clearColor, isInsideVisibleArea,
                                            x, y, width, height));

        if(isInsideVisibleArea == TRUE)
        {
            DavinciRect dirtyRect = { 0 };

            dirtyRect.x = x + canvas->driverData->x;
            dirtyRect.y = y + canvas->driverData->y;
            dirtyRect.width = width;
            dirtyRect.height = height;

            /*
             * "isOpAdded" will be set to return in the below use-case
             * 1. Batch blit has been started by Application
             * 2. Operation is supported by the blitter
             */
            rc = addFillOperation(canvas, x, y, width, height, clearColor, &dirtyRect, &isOpAdded);
            DBG((CVR_FRQ, MOD_DV3, "isOpAdded[%d] rc[0x%x]", isOpAdded, rc));

            /*
             * The below code will execute only when the below condition has hit.
             * 1. Batch blit has not started
             * 2. Batch blit has started and the operation is not supported by the blitter
             */
            if(isOpAdded == FALSE)
            {
                /*Execute the partial list*/
                rc = Blitter_ExecutePartialBatchList();
                DBG((CVR_FRQ, MOD_DV3, "Execute Partial rc[0x%x]", rc));

                rc = fillOperation(canvas, x, y, width, height, clearColor);
            }
        }
        rc = ERR_DAVINCI_OK;
    }

    DAVINCI_DBG_PRINT_ON_ERROR((rc == ERR_DAVINCI_OK), MOD_DV3);

    DBG((CVR_API, MOD_DV3, "Exit daVinci2D_ClearRect - status:0x%0X", rc));

    return rc;
}

int32_t daVinci2D_DrawLine(DavinciCanvas *canvas, int32_t startX, int32_t startY, int32_t endX, int32_t endY)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        rc = daVinci2D_LockCanvas(canvas);

        if(rc == ERR_DAVINCI_OK)
        {
        rc = clipRenderLine(canvas, startX+canvas->originX,
                                        startY+canvas->originY,
                                        endX+canvas->originX,
                                        endY+canvas->originY,
                                        canvas->graphicColor,
                                        canvas->lineWidth);

            daVinci2D_UnlockCanvas(canvas);
        }
    }
    return rc;
}

int32_t daVinci2D_DrawPolyLine(DavinciCanvas *canvas, int32_t nPoints, int32_t *xData, int32_t *yData, int32_t bClose)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (xData != NULL) && (yData != NULL) && (nPoints >= 0))
        rc = ERR_DAVINCI_OK;
    if(rc == ERR_DAVINCI_OK)
        rc = daVinci2D_LockCanvas(canvas);
    if(rc == ERR_DAVINCI_OK)
    {
        if (nPoints == 0)
        {
            rc = ERR_DAVINCI_OK;
        } else {
            int32_t i;
            for (i = 1; i < nPoints; i ++)
            {
                rc = clipRenderLine(canvas,
                                    xData[i-1] + canvas->originX,
                                    yData[i-1] + canvas->originY,
                                    xData[i]   + canvas->originX,
                                    yData[i]   + canvas->originY,
                                    canvas->graphicColor, canvas->lineWidth);
                if (rc != ERR_DAVINCI_OK) break;
            }
            if ((bClose != 0) && (rc == ERR_DAVINCI_OK))
            {
                rc = clipRenderLine(canvas,
                                    xData[nPoints-1] + canvas->originX,
                                    yData[nPoints-1] + canvas->originY,
                                    xData[0]         + canvas->originX,
                                    yData[0]         + canvas->originY,
                                    canvas->graphicColor, canvas->lineWidth);
            }
        }
        daVinci2D_UnlockCanvas(canvas);
    }
    return rc;
}

int32_t daVinci2D_DrawArc(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle)
{
    int32_t rc = ERR_DAVINCI_OK;

    if (canvas == NULL)
        rc = ERR_DAVINCI_BADPARAM;
    if(rc == ERR_DAVINCI_OK)
        rc = daVinci2D_LockCanvas(canvas);
    if(rc == ERR_DAVINCI_OK)
    {
        int32_t px  =   x + canvas->originX;
        int32_t py  =   y + canvas->originY;
        int32_t i;
        int32_t lx,ly;

        if (width < 0)
        {
            width = -width;
            px = px - width;
        }
        if (height < 0)
        {
            height = -height;
            py = py - height;
        }

        makeOvalPoints(width, height);

        if (arcAngle < 0)
        {
            startAngle+=arcAngle;
            arcAngle = 0-arcAngle;
        }

        while (startAngle < 0) startAngle+=360;
        if (arcAngle > 360) arcAngle = 360;
        arcAngle+=startAngle;

        lx = curvePointsX[startAngle % 360] + px;
        ly = curvePointsY[startAngle % 360] + py;

        for (i = startAngle+1; i <= arcAngle; i ++)
        {
            rc = clipRenderLine(canvas, lx, ly,
                                 curvePointsX[i%360] + px,
                                 curvePointsY[i%360] + py,
                                 canvas->graphicColor, canvas->lineWidth);
            lx = curvePointsX[i%360] + px;
            ly = curvePointsY[i%360] + py;
        }

        daVinci2D_UnlockCanvas(canvas);
    }
    return rc;
}

int32_t daVinci2D_FillArc(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t startAngle, int32_t arcAngle)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if (canvas != NULL)
    {
        int32_t px  =   x + canvas->originX;
        int32_t py  =   y + canvas->originY;
        int32_t i;
        int32_t lx,ly;
        int32_t mid_px  =   px + (width / 2);
        int32_t mid_py  =   py + (height / 2);
        int32_t midAngle;

        if (width < 0)
        {
            width = -width;
            px = px - width;
        }
        if (height < 0)
        {
            height = -height;
            py = py - height;

        }

        makeOvalPoints(width, height);

        if (arcAngle < 0)
        {
            startAngle+=arcAngle;
            arcAngle = 0-arcAngle;
        }

        while (startAngle < 0) startAngle+=360;
        if (arcAngle > 360) arcAngle = 360;

        midAngle = startAngle + (arcAngle / 2);
        arcAngle+=startAngle;

        resetPolygonBuffer(canvas);

        lx = curvePointsX[startAngle % 360] + px;
        ly = curvePointsY[startAngle % 360] + py;

        addPolyEdge(canvas, mid_px, mid_py, lx, ly);

        for (i = startAngle; i <= midAngle; i ++)
        {
            addPolyEdge(canvas, lx, ly,
                         curvePointsX[i%360] + px,
                         curvePointsY[i%360] + py);
            lx = curvePointsX[i%360] + px;
            ly = curvePointsY[i%360] + py;
        }
        addPolyEdge(canvas, lx, ly, mid_px, mid_py);

        rc = daVinci2D_LockCanvas(canvas);
        if (rc == ERR_DAVINCI_OK)
        {
            rc = renderPolygonBuffer(canvas, canvas->brushColor);

            resetPolygonBuffer(canvas);

            lx = curvePointsX[midAngle % 360] + px;
            ly = curvePointsY[midAngle % 360] + py;

            addPolyEdge(canvas, mid_px, mid_py, lx, ly);

            for (i = midAngle; i <= arcAngle; i ++)
            {
                addPolyEdge(canvas, lx, ly,
                             curvePointsX[i%360] + px,
                             curvePointsY[i%360] + py);
                lx = curvePointsX[i%360] + px;
                ly = curvePointsY[i%360] + py;
            }
            addPolyEdge(canvas, lx, ly, mid_px, mid_py);

            rc = renderPolygonBuffer(canvas, canvas->brushColor);
            /*Destination canvas rectangle updated.*/
            /*CQ 278759: DBS FIX for Scale and Blit*/
            canvas->driverData->dirtyRect.x = px + canvas->driverData->x;
            canvas->driverData->dirtyRect.y = py + canvas->driverData->y;
            canvas->driverData->dirtyRect.width = width;
            canvas->driverData->dirtyRect.height = height;

            daVinci2D_UnlockCanvas(canvas);
        }
    }
    return rc;
}

int32_t daVinci2D_DrawPolygon(DavinciCanvas *canvas, int32_t nPoints, int32_t *xPoints, int32_t *yPoints)
{
    int32_t rc;
    int32_t i = 0;
    int32_t min_x, min_y, max_x, max_y;
    resetPolygonBuffer(canvas);

    min_x = abs(xPoints[i] + canvas->originX);
    min_y = abs(yPoints[i] + canvas->originY);
    max_x = abs(xPoints[i] + canvas->originX);
    max_y = abs(yPoints[i] + canvas->originY);

    for (i = 0; i < (nPoints-1); i ++)
    {
        addPolyEdge(canvas, xPoints[i]+canvas->originX, yPoints[i]+canvas->originY, xPoints[i+1]+canvas->originX, yPoints[i+1]+canvas->originY);
        min_x = __MIN(min_x , abs(xPoints[i+1] + canvas->originX));
        min_y = __MIN(min_y , abs(yPoints[i+1] + canvas->originY));
        max_x = __MAX(max_x , abs(xPoints[i+1] + canvas->originX));
        max_y = __MAX(max_y , abs(yPoints[i+1] + canvas->originY));
    }

    addPolyEdge(canvas, xPoints[nPoints-1]+canvas->originX, yPoints[nPoints-1]+canvas->originY, xPoints[0]+canvas->originX, yPoints[0]+canvas->originY);

    rc = daVinci2D_LockCanvas(canvas);
    if (rc == ERR_DAVINCI_OK)
    {
        rc = renderPolygonBuffer(canvas, canvas->brushColor);

        if ( rc == ERR_DAVINCI_OK )
        {
                int32_t tempEndX,
                        tempEndY,
                        tempStartX,
                        tempStartY;

                tempEndX = __MAX ( min_x, max_x );
                tempEndY = __MAX ( min_y, max_y );
                tempStartX = __MIN ( min_x, max_x );
                tempStartY = __MIN ( min_y, max_y );

            	tempStartX = __MAX ( tempStartX, canvas->boundsX );
            	tempStartY = __MAX ( tempStartY, canvas->boundsY );

                tempEndX = __MIN ( tempEndX, canvas->boundsX2 );
                tempEndY = __MIN ( tempEndY, canvas->boundsY2 );

                canvas->driverData->dirtyRect.x = tempStartX + canvas->driverData->x;
                canvas->driverData->dirtyRect.y = tempStartY + canvas->driverData->y;
                canvas->driverData->dirtyRect.width = tempEndX - tempStartX + 1;
                canvas->driverData->dirtyRect.height = tempEndY - tempStartY + 1;

        }

        daVinci2D_UnlockCanvas(canvas);
    }
    return rc;
}

int32_t daVinci2D_AdjustBrightness(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, int32_t amount)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci2D_AdjustBrightness"));
    if (canvas != NULL)
    {
        rc = daVinci2D_LockCanvas(canvas);

        if (rc == ERR_DAVINCI_OK)
        {
        int32_t px  =   x + canvas->originX;
        int32_t py  =   y + canvas->originY;

        if (width < 0)
        {
            width = -width;
            px -= width;
        }
        if (height < 0)
        {
            height = -height;
            py -= height;
        }

        rc = clipDimPositiveRect(canvas, px, py, width, height, amount);
    }
        daVinci2D_UnlockCanvas(canvas);
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_AdjustBrightness - status:0x%0X", rc));
	return rc;
}

int32_t daVinci2D_ShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci2D_ShadeRect: Canvas = %d, x=%d, y=%d,width=%d,height=%d",canvas,x,y,width,height));

    if (canvas != NULL)
    {
        rc = daVinci2D_LockCanvas(canvas);
        if (rc == ERR_DAVINCI_OK)
        {
        int32_t px  =   x + canvas->originX;
        int32_t py  =   y + canvas->originY;
        if (width < 0)
        {
            width = -width;
            px = px - width;
        }
        if (height < 0)
        {
            height = -height;
            py = py - height;
        }
        rc = clipShadePositiveRect(canvas, px, py, width, height, canvas->brushColor);

            daVinci2D_UnlockCanvas(canvas);
        }
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_ShadeRect - status:0x%0X", rc));
	return rc;
}

/* ***************************************************************************

  Text Rendering

*************************************************************************** */

static BOOLEAN isComplexScript(uint16_t *string)
{

    BOOLEAN isComplex = FALSE;

    static BOOLEAN isCharacterWizeRenderingEnabled = (BOOLEAN)GRAPHICS_CHARACTERWISE_RENDERING_ENABLED_STATUS;

    if (isCharacterWizeRenderingEnabled == FALSE)
    {
        isComplex = TRUE;
        goto exit;
    }

    if (string == NULL)
        goto exit;

    while(
            *string != 0 &&
            (
                ( *string < 0x00FF ) ||           /* Basic Latin & Extended Latin */
                ( (*string & 0xFF00 ) == 0x0500 )  || /* Cyrillic Extension, Armenian and Hebrew */                                             //(*string < 0x007F)&& ((*string < 0x05FF))
                ( (*string & 0xFFFF) == UNICODE_CHAR_NEW_SHEQEL_SIGN ) /*Adding for Hebrew Shekel Symbol*/
            )
        )
    {
        string ++;
    }

    if (*string == 0)
    {
        goto exit; /* Simple Script */
    }
    else
    {
        isComplex = TRUE;
        goto exit;
    }

    exit:
    DBG((CVR_API, MOD_DV3, "isComplexScript? %d\n", (int)isComplex));
    return isComplex;
}

int32_t daVinci2D_DrawText(DavinciCanvas *canvas, uint16_t *string, int32_t x, int32_t y)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    int32_t str_width = USE_GLYPH_WIDTH;
    uint32_t textColor = 0, textBackColor = 0;
    int32_t  height = 0,x_orignal =0;
    int32_t dirtyX = 0, dirtyY = 0, dirtyWidth = 0, dirtyHeight = 0, underlinePosition = 0;
    renderGlyphFp renderGlyphFn = NULL;
    Glyph *glyph = NULL;
    int32_t xadv = 0;
    int32_t overlap = 0;
    uint32_t fontType = 0;

    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_TIME_DECLARATION(prev_time_fe,curr_time_fe,diff_time_fe);
    PROFILING_GET_START_TIME(prev_time);
    PROFILING_HITS_MISSES_DECLARATION;
    PROFILING_HITS_MISSES_INITIALIZATION;

#ifdef COUNT_CACHE_HITS
    static uint32_t count_dt = 0;
#endif
    DBG((CVR_API, MOD_FON, "daVinci2D_DrawText ENTER canvas %p x %d y = %d ", canvas, x, y));

    if (canvas == NULL)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    if (canvas->currentFont == NULL)
    {
        return ERR_DAVINCI_NOFONT;
    }

#ifdef GRAPHICS_PERFORMANCE_TWEAK_FOR_TEXT_CLIP
    {
        int32_t cx = x, cy = y, cw = 0, ch = 0;

        cw = 4000; /* A string starting outside of the left side of the screen and having a length of 4000 px is unlikely */
        /*
                TODO: check for 10 or 20 characters
                if the string is small, estimate it's width ie., cw =  pointSize*4*numberOfCharacters
           */
        ch = 4 * canvas->currentFont->fontFormatProperties.pointSize;  /* Performance Optimization: assumption that a character can hava maximum height of four times the point size */

        if (0 == clipRect(canvas, &cx, &cy, &cw, &ch))
        {
            return ERR_DAVINCI_OK; /* Performance Optimization: no renderable area - do not attempt to decode the font */
        }
    }
#endif /*GRAPHICS_PERFORMANCE_TWEAK_FOR_TEXT_CLIP*/
    if(string != NULL && string [0] == 0)
    {
        DBG((CVR_WRN, MOD_FON, "Nothing to draw: String is empty"));
        return ERR_DAVINCI_OK;
    }
    x = x + canvas->originX;
    y = y + canvas->originY;
    x_orignal =x;
#ifdef GRAPHICS_DEBUG
        DBG((CVR_FRQ, MOD_FON, "string to Draw"));
        davinciDebug_printUnicodeString(string);
#endif

    if ((x > canvas->boundsX2) || (y > canvas->boundsY2))
    {
        DBG((CVR_WRN, MOD_FON, "Nothing to draw: out of bounds"));
        return ERR_DAVINCI_OK;
    }

    rc = daVinci2D_LockCanvas(canvas);

    if (rc == ERR_DAVINCI_OK)
    {
        int32_t lineColor = canvas->graphicColor;
        int32_t lineWidth = canvas->lineWidth;
        if(canvas->driver->pfBytesPerPixel() > 1) /* For true color */
        {
            if(canvas->driver->pfBytesPerPixel() == 4)
               cdi_getosdformat(&gCurrentOSDFormat); /* Assuming only ARGB_8888 is supported in 32 bit color */
            textColor = daVinci2D_DriverHook_getGlobalPaletteIndexForColor(canvas->driver->pfToARGBColor(canvas,canvas->textColor));
            textBackColor = daVinci2D_DriverHook_getGlobalPaletteIndexForColor(canvas->driver->pfToARGBColor(canvas,canvas->textBackColor));
        }
        else
        {
            textColor = canvas->textColor;
            textBackColor = canvas->textBackColor;
        }
        DBG((CVR_FRQ, MOD_FON, "textColor 0x%08x textBackColor 0x%08x", canvas->textColor, canvas->textBackColor));
        DBG((CVR_FRQ, MOD_FON, "canvas->textMode 0x%08x pointSize %d", canvas->currentFont->nativeFont, canvas->textMode, canvas->currentFont->fontFormatProperties.pointSize));
        daVinciFM_preProcess(canvas->currentFont->nativeFont,
                            textColor,
                            textBackColor,
                            canvas->textMode
                            );
        fontType = getFontType(canvas->currentFont->nativeFont);
     	daVinciFM_setFontProperties(canvas->currentFont->nativeFont,&(canvas->currentFont->fontFormatProperties));

        if((TYPE_PANORAMA_FONT == fontType || TYPE_MONOTYPE_FONT == fontType)&& isComplexScript(string))
        {
            /*if fontlist is set to a canvas,needs to clear old script list and setting new script list to panorama */
            if(canvas->fontList.fonts != NULL)
            {
                rc = daVinciFM_mapScriptsToFonts(canvas->fontList);
                if(canvas->unicodeRangeInfo.unicodeRangeArray != NULL && canvas->unicodeRangeInfo.rangeArraySize > 0)
                    rc = davinciFM_setUnicodeRange(canvas->fontList.fonts[0],canvas->unicodeRangeInfo);
            }
            else
            {   /*Update the Graphics Font to Script Map and then update the same to the panorama list*/
                daVinciFM_updateDV3ScriptToFontMap(canvas->currentFont->nativeFont);
                daVinciFM_mapScriptsToFontsFromDV3List();
            }
        }
        if((TYPE_PANORAMA_FONT == fontType || TYPE_MONOTYPE_FONT == fontType)&& isComplexScript(string))
        {
            uint32_t fitwidth = canvas->driverData->width - x +  (3 *  canvas->currentFont->fontFormatProperties.pointSize); /* Limiting the number of characters to canvas bound.*/

            DBG((CVR_FRQ, MOD_FON, "FONT Engine type is %s", (TYPE_MONOTYPE_FONT == fontType) ? "MONOTYPE" : "PANAROMA"));
            PROFILING_GET_START_TIME(prev_time_fe);

            rc |= daVinciFM_getStringGlyph(canvas->currentFont->nativeFont,
                                    string,
                                    &(canvas->currentFont->fontFormatProperties),
                                    fitwidth,
                                    NULL,/*suffix*/
                                    canvas->driver->pfToARGBColor(canvas, canvas->textColor),
                                    canvas->driver->pfToARGBColor(canvas, canvas->textBackColor),
                                    &glyph, string[1], &xadv );

            PROFILING_GET_TIME_DIFFERENCE(prev_time_fe,curr_time_fe,diff_time_fe);

            if(rc == ERR_DAVINCI_OK)
            {
                /*  Since, the glyph represents the whole string, width
                    will be taken from the 'glyph' itself.
                */
                switch(canvas->driver->pfGetPixelFormat())
                {
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                        if(glyph->encoding == GLYPH_WEIGHT_32)
                        {
                            /* TODO: Handle Other Pixel formats for GLYPH_WEIGHT_32. */
                            rc = renderGlyphTrueColor(canvas, x, y, glyph, overlap, str_width, 0);
                        }
                        else
                        {
                            rc = renderGlyph(canvas, x, y, glyph, overlap, str_width, 0);
                        }
                        break;
                    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
                        rc = renderGlyphARGB1555(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
                    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
                        rc = renderGlyphAxxx4444(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
                    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
                        rc = renderGlyphXXXA4444(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
#endif
                    default:
                        rc = renderGlyph(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
                }
                dirtyWidth = glyph->pixelWidth;
                dirtyHeight = glyph->pixelHeight;
                underlinePosition = y - canvas->originY + glyph->yAscent + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
                DBG((CVR_MJR, MOD_FON, " fitwidth=%d glyph->yAscent =%d,glyph->yDescent=%d glyph->xAdvance =%d ",fitwidth, glyph->yAscent,glyph->yDescent,glyph->xAdvance));
                daVinciFM_releaseStringGlyph(glyph);
            }
            /*if fontlist is set to a canvas,needs to clear Script list
            otherwise next drawtext rendering uses old mapped script list*/
            if(canvas->fontList.fonts != NULL)
            {
                DavinciFontUnicodeRangeInfo tempUniRangeInfo = {NULL,0};
                rc = daVinciFM_clearFontScriptMaps(canvas->fontList);
                /*Clear the unicode range info in the end, so that it does not affect other operations*/
                rc = davinciFM_setUnicodeRange(canvas->fontList.fonts[0],tempUniRangeInfo);
            }
        }
#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
        else if(TYPE_SCHIMA_COMPLEX_FONT == fontType)
        {
            rc = Schima_DrawText(canvas,string, x, y,&dirtyWidth,&dirtyHeight,&underlinePosition);
        }
#endif
        else
        {
             DBG((CVR_FRQ, MOD_FON, "FONT Engine type is BITMAP or FONTFUSION"));
            /* Get string width */
            if ((canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
            {
                daVinci2D_FontStringWidth(canvas->currentFont, string, &str_width);
                 DBG((CVR_FRQ, MOD_FON, "str_width %d ", str_width));
            }
            switch(canvas->driver->pfGetPixelFormat())
            {
                case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                    renderGlyphFn = renderGlyph;
                    break;
                case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
                    renderGlyphFn = renderGlyphARGB1555;
                    break;
                case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
                    renderGlyphFn = renderGlyphAxxx4444;
                    break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
                case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
                    renderGlyphFn = renderGlyphXXXA4444;
                    break;
#endif
                default:
                    renderGlyphFn = renderGlyph;
                    break;
            }
            while (string[0] != 0)
            {
                /*sujay - added for JavaApps wherein an newline=0x0a & carriage return=0x0d is considered as an character &
                is rendered as a glyph correspondingly.
                if(string[0] == 0x0A || string[0] == 0x0D || string[0] == 0x09)
                    break;
                */

                PROFILING_GET_START_TIME(prev_time_fe);

                rc = daVinciFM_getGlyph(canvas->currentFont->nativeFont,
                                        string[0],
                                        &(canvas->currentFont->fontFormatProperties),
                                        canvas->textColor,
                                        canvas->textBackColor,
                                        &glyph, string[1], &xadv );
                if (rc != ERR_DAVINCI_OK)
                {
                    rc = daVinciFM_getGlyph(canvas->currentFont->nativeFont,
                                        QUESTION_MARK,
                                        &(canvas->currentFont->fontFormatProperties),
                                        canvas->textColor,
                                        canvas->textBackColor,
                                        &glyph, string[1], &xadv );

                }

                PROFILING_GET_TIME_DIFFERENCE(prev_time_fe,curr_time_fe,diff_time_fe);

                if(rc != ERR_DAVINCI_OK)
                {
                    string++;
                    continue;
                }
                glyph->textColor = canvas->textColor;
                glyph->textBackColor = canvas->textBackColor;

                rc = renderGlyphFn(canvas, x, y, glyph, overlap, str_width, 1);
                /*  To optimize text-background filling, the str_width for
                    the whole text is passed above, and is required to be
                    done only once, and hence 'str_width' is invalidated here.
                */
                str_width = 0;

                x += xadv;
                overlap = __MAX(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - xadv;


                daVinciFM_releaseGlyph(glyph);
                if (rc != ERR_DAVINCI_OK)
                    break;

                string++;
            }
           /*Destination canvas rectangle updated.*/
           height = canvas->currentFont->metrics.ascent + canvas->currentFont->metrics.descent;
           /*CQ 278759: DBS FIX for Scale and Blit*/
           dirtyWidth = x - x_orignal;
           dirtyHeight = height;
            if( TYPE_BM_FONT == getFontType(canvas->currentFont->nativeFont) || TYPE_DOUBLE_BYTE_BM_FONT == getFontType(canvas->currentFont->nativeFont))
            {
                underlinePosition = y - canvas->originY + ((canvas->currentFont->metrics.ascent * GRAPHICS_FONT_ASCENT_PERCENTAGE_WRT_BITMAP_FONT_LINES)/100) + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
            }
            else
            {
                underlinePosition = y - canvas->originY + canvas->currentFont->metrics.ascent + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
            }
        }
        /*underline and strikethrough line color is same as text color and line thickness is one*/
        canvas->graphicColor = canvas->textColor;

        if(canvas->strikethrough.style == STRIKETHROUGH_ON)
        {
            canvas->lineWidth = GRAPHICS_STRIKETHROUGH_THICKNESS;
            DBG((CVR_FRQ, MOD_FON, "STRIKETHROUGH_ON:: lineColor %d lineWidth %d textColor %d textBackColor %d", canvas->graphicColor, canvas->lineWidth));
            DBG((CVR_FRQ, MOD_FON, " Drawing line at x1[%d%d] x2[%d%d] ",x_orignal-canvas->originX, y-canvas->originY+(dirtyHeight/2), x_orignal-canvas->originX+dirtyWidth, y-canvas->originY+(dirtyHeight/2)));
            daVinci2D_DrawLine(canvas, x_orignal-canvas->originX, y-canvas->originY+(dirtyHeight/2), x_orignal-canvas->originX+dirtyWidth, y-canvas->originY+(dirtyHeight/2));
        }
        if(canvas->underline.style == UNDERLINE_ON)
        {
            canvas->lineWidth = canvas->underline.thickness;
            DBG((CVR_FRQ, MOD_FON, "UNDERLINE_ON:: lineColor %d lineWidth %d textColor %d textBackColor %d", canvas->graphicColor, canvas->lineWidth));
            DBG((CVR_FRQ, MOD_FON, "Drawing line at x1[%d%d] x2[%d%d]",x_orignal-canvas->originX, underlinePosition, x_orignal-canvas->originX+dirtyWidth, underlinePosition));
            daVinci2D_DrawLine(canvas, x_orignal-canvas->originX, underlinePosition, x_orignal-canvas->originX+dirtyWidth-canvas->lineWidth, underlinePosition);
        }
        canvas->graphicColor = lineColor;
        canvas->lineWidth = lineWidth;

        dirtyX = x_orignal;
        dirtyY = y;

       DBG((CVR_FRQ, MOD_FON, "glyphwidth =%d glyphheight ", dirtyWidth,dirtyHeight));

        /* When we apply the clip to the canvas dirty rectangle has to apply for that portion which Graphics has to draw*/
        clipRect(canvas,&dirtyX, &dirtyY, &dirtyWidth, &dirtyHeight);
        DBG((CVR_FRQ, MOD_FON, "CLIPPED AREA :: x %d y %d w %d h %d", dirtyX, dirtyY, dirtyWidth, dirtyHeight));
        canvas->driverData->dirtyRect.x = dirtyX + canvas->driverData->x;
        canvas->driverData->dirtyRect.y = dirtyY + canvas->driverData->y;
        canvas->driverData->dirtyRect.width = dirtyWidth;
        canvas->driverData->dirtyRect.height = dirtyHeight;
        DBG((CVR_FRQ, MOD_FON, "DIRTY RECT AREA :: x %d y %d w %d h %d",
            canvas->driverData->dirtyRect.x,  canvas->driverData->dirtyRect.y,
             canvas->driverData->dirtyRect.width,  canvas->driverData->dirtyRect.height));
        rc = contigMsync(canvas, "daVinci2D_DrawText");
        daVinci2D_UnlockCanvas(canvas);
    }

#ifdef COUNT_CACHE_HITS
    if(count_dt %10 == 0)
        DBG((CVR_FRQ, MOD_FON, "\nGLYPH BITMAP CACHING: hits:%d, miss:%d : %d+%d=%d ",char_cache_hits, char_cache_misses,cached_count, free_count, alloc_count));
    count_dt++;

    if(count_dt == 2000)
        print_hash();
#endif

    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_DRAWTEXT_NODE(OPERATION_DRAWTEXT);

#ifdef INVOKE_AUTOMATIC_TESTS
{
    static int count_required = 0;
    if (count_required == 0)
    {
            printf("RUN_TESTS_MULTIPROCESS\n");
            extern    void testGraphicsServerMain(void);
            testGraphicsServerMain();
            count_required++;
    }
}
#endif
    DBG((CVR_API, MOD_FON,"daVinci2D_DrawText EXIT with status 0x%0X",rc));
    return rc;
}



int32_t daVinci2D_DrawTextFitWidth(DavinciCanvas *canvas, uint16_t *string, int32_t x, int32_t y, int32_t fit_width, uint16_t *suffix)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    int32_t str_width = USE_GLYPH_WIDTH;
    int32_t width_rendered = 0;
    static DavinciFont *font_used = 0;
    static uint32_t point_size = 0;
    static int32_t suffix_width = 0;
    int32_t string_width = 0;
    int32_t rem_str_chars = 0;
    STRING_FIT_STATUS fit_status = FIT_OVERFLOWS_RENDERING_TEXT;
    uint8_t b_draw_suffix = 0; /* boolean variable used to decide whether to draw suffix or not */
    int32_t dirtyX = 0, dirtyY = 0, dirtyWidth = 0, dirtyHeight = 0, underlinePosition = 0;
    Glyph   *glyph = NULL;
    int32_t xadv = 0;
    int32_t overlap = 0, x_orignal = 0;

    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_TIME_DECLARATION(prev_time_fe,curr_time_fe,diff_time_fe);
    PROFILING_GET_START_TIME(prev_time);
    PROFILING_HITS_MISSES_DECLARATION;
    PROFILING_HITS_MISSES_INITIALIZATION;

    DBG((CVR_API, MOD_FON, "daVinci2D_DrawTextFitWidth ENTER canvas %p x %d y = %d fit_width", canvas, x, y,fit_width));
#ifdef COUNT_CACHE_HITS
    static uint32_t count_dt = 0;
#endif
    if ((canvas == NULL) || (string == NULL) || (suffix == NULL))
    {
        return ERR_DAVINCI_BADPARAM;
    }

    if (canvas->currentFont == NULL)
    {
        return ERR_DAVINCI_NOFONT;
    }

#ifdef GRAPHICS_PERFORMANCE_TWEAK_FOR_TEXT_CLIP
        {
            int32_t cx = x, cy = y, cw = 0, ch = 0;

            cw = fit_width;
            ch = 4 * canvas->currentFont->fontFormatProperties.pointSize; /* Performance Optimizatoin: assumption that a character can hava maximum width of four times the point size */

            if ( 0 == clipRect(canvas, &cx, &cy, &cw, &ch))
            {
                return ERR_DAVINCI_OK; /* Performance Optimizatoin: no renderable area */
            }
        }
#endif /*GRAPHICS_PERFORMANCE_TWEAK_FOR_TEXT_CLIP*/

    if(string [0] == 0)
    {
       DBG((CVR_WRN, MOD_FON, "String is Empty Nothing to Draw:"));
        return ERR_DAVINCI_OK; /* No characters to draw */
    }
    x = x + canvas->originX;
    y = y + canvas->originY;
    x_orignal=x;

#ifdef GRAPHICS_DEBUG
    DBG((CVR_FRQ, MOD_FON, "string to Draw"));
    davinciDebug_printUnicodeString(string);
    DBG((CVR_FRQ, MOD_FON, "suffix to Draw"));
    davinciDebug_printUnicodeString(suffix);
#endif
    if ((x > canvas->boundsX2) || (y > canvas->boundsY2))
    {
        DBG((CVR_WRN, MOD_FON, "Nothing to draw: out of bounds"));
        return ERR_DAVINCI_OK;
    }

    /* Don't let the string cross the canvas bounds */
    if (fit_width > (canvas->driverData->width - x))
    {
       fit_width = canvas->driverData->width - x;
    }

    rc = daVinci2D_LockCanvas(canvas);

    if (rc == ERR_DAVINCI_OK)
    {
        int32_t lineColor = canvas->graphicColor;
        int32_t lineWidth = canvas->lineWidth;
        uint32_t fontType;

        DBG((CVR_FRQ, MOD_FON, "textColor 0x%08x textBackColor 0x%08x", canvas->textColor, canvas->textBackColor));
        DBG((CVR_FRQ, MOD_FON, "fitwidth = %d canvas->textMode 0x%08x pointSize %d", fit_width, canvas->currentFont->nativeFont, canvas->textMode, canvas->currentFont->fontFormatProperties.pointSize));
        daVinciFM_preProcess(canvas->currentFont->nativeFont,
                            canvas->textColor,
                            canvas->textBackColor,
                            canvas->textMode
                            );
        fontType = getFontType(canvas->currentFont->nativeFont);
       	daVinciFM_setFontProperties(canvas->currentFont->nativeFont,&(canvas->currentFont->fontFormatProperties));
        if(IS_COMPLEX_SCRIPT_FONT_TYPE(fontType))
        {
            /* if fontlist is set to a canvas,needs to clear old script list
                    and setting new script list to panorama */
            if(canvas->fontList.fonts != NULL)
            {
                rc = daVinciFM_mapScriptsToFonts(canvas->fontList);
                if(canvas->unicodeRangeInfo.unicodeRangeArray != NULL && canvas->unicodeRangeInfo.rangeArraySize > 0)
                    rc = davinciFM_setUnicodeRange(canvas->fontList.fonts[0],canvas->unicodeRangeInfo);
            }
            else
            {
            /*Update the Graphics Font to Script Map and then update the same to the panorama list*/
                daVinciFM_updateDV3ScriptToFontMap(canvas->currentFont->nativeFont);
                daVinciFM_mapScriptsToFontsFromDV3List();
            }
        }
        if((TYPE_PANORAMA_FONT == fontType || TYPE_MONOTYPE_FONT == fontType)&& isComplexScript(string))
        {
            DBG((CVR_FRQ, MOD_FON, "FONT Engine type is %s", (TYPE_MONOTYPE_FONT == fontType) ? "MONOTYPE" : "PANAROMA"));

                /* String completely fits within the bounds, so render it */

            PROFILING_GET_START_TIME(prev_time_fe);

            rc |= daVinciFM_getStringGlyph(canvas->currentFont->nativeFont,
                                    string,
                                    &(canvas->currentFont->fontFormatProperties),
                                    fit_width,
                                    suffix,
                                    canvas->driver->pfToARGBColor(canvas, canvas->textColor),
                                    canvas->driver->pfToARGBColor(canvas, canvas->textBackColor),
                                    &glyph, string[1], &xadv );

            PROFILING_GET_TIME_DIFFERENCE(prev_time_fe,curr_time_fe,diff_time_fe);

            if(rc == ERR_DAVINCI_OK)
            {
                /*  Since, the glyph represents the whole string, width
                    will be taken from the 'glyph' itself.
                */
                switch(canvas->driver->pfGetPixelFormat())
                {
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                        if(glyph->encoding == GLYPH_WEIGHT_32)
                        {
                            rc = renderGlyphTrueColor(canvas, x, y, glyph, overlap, str_width, 0);
                        }
                        else
                        {
                            rc = renderGlyph(canvas, x, y, glyph, overlap, str_width, 0);
                        }
                        break;
                    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
                        rc = renderGlyphARGB1555(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
                    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
                        rc = renderGlyphAxxx4444(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
                    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
                        rc = renderGlyphXXXA4444(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
#endif
                    default:
                        rc = renderGlyph(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
                }
                dirtyWidth = glyph->pixelWidth;
                dirtyHeight = glyph->pixelHeight;
                underlinePosition = y - canvas->originY + glyph->yAscent + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
                DBG((CVR_MJR, MOD_FON, " glyph->yAscent =%d,glyph->yDescent=%d glyph->xAdvance =%d ", glyph->yAscent,glyph->yDescent,glyph->xAdvance));
                daVinciFM_releaseStringGlyph(glyph);
            }
            /*if fontlist is set to a canvas,needs to clear Script list otherwise next drawtext
             rendering uses old mapped script list*/
            if(canvas->fontList.fonts != NULL)
            {
                DavinciFontUnicodeRangeInfo tempUniRangeInfo = {NULL,0};
                rc = daVinciFM_clearFontScriptMaps(canvas->fontList);
                /*Clear the unicode range info in the end, so that it does not affect other operations*/
                rc = davinciFM_setUnicodeRange(canvas->fontList.fonts[0],tempUniRangeInfo);
            }
        }
#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
        else if(TYPE_SCHIMA_COMPLEX_FONT == fontType  )
        {
            rc = Schima_DrawTextFitwidth(canvas,string,suffix,x,y,fit_width,&dirtyWidth,&dirtyHeight,&underlinePosition);
        }
#endif
        else
        {
            DBG((CVR_FRQ, MOD_FON, "FONT Engine type is BITMAP or FONTFUSION"));
            /* Get string width */
            if ((canvas->textMode & TEXTMODE_OPAQUE) == TEXTMODE_OPAQUE)
            {
                daVinci2D_FontStringWidth(canvas->currentFont, string, &str_width); /* Get the string pixel width */
                DBG((CVR_FRQ, MOD_FON, "str_width %d fit_width %d", str_width, fit_width));
                if(str_width <= fit_width)
                {
                    fit_status = FIT_RENDERING_TEXT_UNCONDITIONALLY;
                }
                else
                {
                    str_width = fit_width ;
                    fit_status = FIT_OVERFLOWS_RENDERING_TEXT ;
                }
            }

            /* Calculate suffix width. TODO: Don't do it again and again, unless font/pointsize is changed */
            if( (fit_status != FIT_RENDERING_TEXT_UNCONDITIONALLY) && (suffix != NULL) ) /* (  && ( fit_status != FIT_RENDERING_TEXT_UNCONDITIONALLY) && (suffix != NULL)) && (suffix_width == 0 || font_used != canvas->currentFont || point_size != canvas->currentFont->pointSize) ) *//* Assuming suffix is always "..." */
            {
                /* Calculate the suffix width */
                DBG((CVR_FRQ, MOD_FON, "suffix_width %d",suffix_width));
                daVinci2D_FontStringWidth(canvas->currentFont, suffix, (int32_t *)&suffix_width); /* Get the suffix pixel width */
                if(suffix_width <= fit_width)
                    b_draw_suffix = 1; /* fit_width is big enough to draw the suffix */
                font_used  = canvas->currentFont;
                point_size = canvas->currentFont->fontFormatProperties.pointSize;
            }

            while (string[0] != 0)
            {

                PROFILING_GET_START_TIME(prev_time_fe);

                rc = daVinciFM_getGlyph(canvas->currentFont->nativeFont,
                                        string[0],
                                        &(canvas->currentFont->fontFormatProperties),
                                        canvas->textColor,
                                        canvas->textBackColor,
                                        &glyph, string[1], &xadv);
                if (rc != ERR_DAVINCI_OK)
                {
                    rc = daVinciFM_getGlyph(canvas->currentFont->nativeFont,
                                        QUESTION_MARK,
                                        &(canvas->currentFont->fontFormatProperties),
                                        canvas->textColor,
                                        canvas->textBackColor,
                                        &glyph, string[1], &xadv);

                }

                PROFILING_GET_TIME_DIFFERENCE(prev_time_fe,curr_time_fe,diff_time_fe);

                if(rc != ERR_DAVINCI_OK)
                {
                    string++;
                    continue;
                }

                /* See if we need to start rendering suffix */
                if(fit_status == FIT_OVERFLOWS_RENDERING_TEXT && fit_width-xadv-width_rendered  < suffix_width)
                {
                    daVinciFM_releaseGlyph(glyph);

                    /* check whether the remaining string fits or not
                       Don't show text if more than 4 chars are left                            */
                    for(rem_str_chars = 0; rem_str_chars < 5 && string[rem_str_chars] != 0 ; ) /* Changed from 3 to 4 for CQ#ULive00277248:drawText() method of Canvas (rendered text length = fitWidth), suffix is also rendering along with text */
                    {
                        rem_str_chars++;
                    }

                    /* Suffix width represents the width of 3 dots(.)
                    hence max of two charaters can fit
                    Hence if more than two charaters are there directly render suffix
                    if only two charaters left check wheter they can fit else
                    render suffix it self */
                    if( rem_str_chars < 5 )
                    {

                        /* With the assumtion that, single character always fits in the
                           suffix_width  + xadv
                           hence render the charatcer itself rather than suffix
                           if more than one character check whether it  fits in the available
                           with or not */
                        /* Check whether the remaining charater can be fit
                        fit_width - width_rendered represents the available
                        width for rendering
                        */
                        daVinci2D_FontStringWidth(canvas->currentFont, string, (int32_t*)&string_width) ;
                        if (string_width <= (fit_width - width_rendered ))
                        {
                            /* Whole string fits, so render the rest of the string unconditionally  */
                            fit_status = FIT_RENDERING_TEXT_UNCONDITIONALLY;
                        	continue;
                            /* Go and draw the rest of the string */

                        }
                        else
                        {
                            /* string will not fit, so start rendering suffix NOW  */
                            if(b_draw_suffix)
                            {
                                fit_status = FIT_OVERFLOWS_RENDERING_SUFFIX;
                                string = suffix;
                            	continue; /* with suffix */
                            }
                            else
                            {
                                break;
                            }
                        }
                    }
                    else
                    {
                        /* string will not fit, so start rendering suffix NOW  */
                        if(b_draw_suffix)
                        {
                            fit_status = FIT_OVERFLOWS_RENDERING_SUFFIX;
                            string = suffix;
                            continue;
                        }
                        else
                        {
                            break;
                        }
                    }
                }

                glyph->textColor = canvas->textColor;
                glyph->textBackColor = canvas->textBackColor;
                switch(canvas->driver->pfGetPixelFormat())
                {
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                        rc = renderGlyph(canvas, x, y, glyph, overlap, str_width,  1);
                        break;
                    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
                        rc = renderGlyphARGB1555(canvas, x, y, glyph, overlap, str_width,  1);
                        break;
                    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
                        rc = renderGlyphAxxx4444(canvas, x, y, glyph, overlap, str_width, 1);
                        break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
                    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
                        rc = renderGlyphXXXA4444(canvas, x, y, glyph, overlap, str_width, 0);
                        break;
#endif
                    default:
                        rc = renderGlyph(canvas, x, y, glyph, overlap, str_width,  1);
                        break;
                }

                /*  To optimize text-background filling, the str_width for
                    the whole text is passed above, and is required to be
                    done only once, and hence 'str_width' is invalidated here.                  */

                str_width = 0;
                x += xadv;
                width_rendered += xadv;
                overlap = __MAX(glyph->xAdvance, glyph->xLeading + glyph->pixelWidth) - xadv;

                daVinciFM_releaseGlyph(glyph);

                /* Give up, if any error occurs */
                if (rc != ERR_DAVINCI_OK)
                    break;

                string++;
            }
            if( TYPE_BM_FONT == getFontType(canvas->currentFont->nativeFont) || TYPE_DOUBLE_BYTE_BM_FONT == getFontType(canvas->currentFont->nativeFont))
            {
                underlinePosition = y - canvas->originY + ((canvas->currentFont->metrics.ascent * GRAPHICS_FONT_ASCENT_PERCENTAGE_WRT_BITMAP_FONT_LINES)/100) + canvas->underline.position  + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
            }
            else
            {
                underlinePosition = y - canvas->originY + canvas->currentFont->metrics.ascent + canvas->underline.position + (canvas->currentFont->fontFormatProperties.pointSize/GRAPHICS_UNDERLINE_POINTSIZE_OFFSET);
            }
            dirtyWidth = width_rendered;
            dirtyHeight = canvas->currentFont->metrics.ascent + canvas->currentFont->metrics.descent;
        }
        /*underline and strikethrough line color is same as text color and line thickness is one*/
        canvas->graphicColor = canvas->textColor;
        if(canvas->strikethrough.style == STRIKETHROUGH_ON)
        {
            canvas->lineWidth = GRAPHICS_STRIKETHROUGH_THICKNESS;
            DBG((CVR_FRQ, MOD_FON, "STRIKETHROUGH_ON:: lineColor %d lineWidth %d textColor %d textBackColor %d", canvas->graphicColor, canvas->lineWidth));
            DBG((CVR_FRQ, MOD_FON, " Drawing line at x1[%d%d] x2[%d%d] ",x_orignal-canvas->originX, y-canvas->originY+(dirtyHeight/2), x_orignal-canvas->originX+dirtyWidth, y-canvas->originY+(dirtyHeight/2)));
            daVinci2D_DrawLine(canvas, x_orignal-canvas->originX, y-canvas->originY+(dirtyHeight/2), x_orignal-canvas->originX+dirtyWidth, y-canvas->originY+(dirtyHeight/2));
        }
        if(canvas->underline.style == UNDERLINE_ON)
        {
            canvas->lineWidth = canvas->underline.thickness;
            DBG((CVR_FRQ, MOD_FON, "UNDERLINE_ON:: lineColor %d lineWidth %d textColor %d textBackColor %d", canvas->graphicColor, canvas->lineWidth));
            DBG((CVR_FRQ, MOD_FON, "Drawing line at x1[%d%d] x2[%d%d]",x_orignal-canvas->originX, underlinePosition, x_orignal-canvas->originX+dirtyWidth, underlinePosition));
            daVinci2D_DrawLine(canvas, x_orignal-canvas->originX, underlinePosition, x_orignal-canvas->originX+dirtyWidth-canvas->lineWidth , underlinePosition);
        }
        canvas->graphicColor = lineColor;
        canvas->lineWidth = lineWidth;
        dirtyX =  x_orignal;
        dirtyY =  y;
        DBG((CVR_FRQ, MOD_FON, "glyphwidth =%d glyphheight ", dirtyWidth,dirtyHeight));

        /* When we apply the clip to the canvas dirty rectangle has to apply for that portion which Graphics has to draw*/
        clipRect(canvas,&dirtyX, &dirtyY, &dirtyWidth, &dirtyHeight);
        DBG((CVR_FRQ, MOD_FON, "CLIPPED AREA :: x %d y %d w %d h %d", dirtyX, dirtyY, dirtyWidth, dirtyHeight));
        canvas->driverData->dirtyRect.x = dirtyX + canvas->driverData->x;
        canvas->driverData->dirtyRect.y = dirtyY + canvas->driverData->y ;
        canvas->driverData->dirtyRect.width = dirtyWidth;
        canvas->driverData->dirtyRect.height = dirtyHeight;
        DBG((CVR_FRQ, MOD_FON, "DIRTY RECT AREA :: x %d y %d w %d h %d",
            canvas->driverData->dirtyRect.x,  canvas->driverData->dirtyRect.y,
             canvas->driverData->dirtyRect.width,  canvas->driverData->dirtyRect.height));
        rc = contigMsync(canvas, "daVinci2D_DrawTextFitWidth");
        daVinci2D_UnlockCanvas(canvas);
    }
    #ifdef COUNT_CACHE_HITS
    if(count_dt %10 == 0)
       DBG((CVR_FRQ, MOD_FON, "fitwidth  GLYPH BITMAP CACHING: hits:%d, miss:%d : %d+%d=%d glyph_cache_misses=%d glyph_cache_hits=%d ",char_cache_hits, char_cache_misses,cached_count, free_count, alloc_count,glyph_cache_misses,glyph_cache_hits));
    count_dt++;

    if(count_dt == 2000)
        print_hash();
#endif
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_DRAWTEXT_NODE(OPERATION_DRAWTEXT_FITWIDTH);
    DBG((CVR_API, MOD_FON,"daVinci2D_DrawTextFitWidth EXIT with status 0x%0X",rc));
    return rc;
}

int32_t daVinci2D_FontStringDimension(DavinciCanvas *canvas, uint16_t  *string, int32_t *resultWidth, int32_t *resultHeight)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_FON, "daVinci2D_FontStringDimension ENTER canvas %p ", canvas));

    if(string != NULL && string [0] == 0)
    {
        return ERR_DAVINCI_OK;
    }

    if ((canvas != NULL) && (resultWidth !=NULL) && (resultHeight != NULL) && (string != NULL))
    {
        Glyph *glyph = NULL, stringGlyph = {0};

        resultWidth[0] = 0;
        resultHeight[0] = 0;
#ifdef GRAPHICS_DEBUG
        DBG((CVR_FRQ, MOD_FON, "string for dimension"));
        davinciDebug_printUnicodeString(string);
#endif
        if(canvas->currentFont->nativeFont != 0)
        {
            uint32_t fontType = getFontType(canvas->currentFont->nativeFont);
            daVinciFM_setFontProperties(canvas->currentFont->nativeFont,&(canvas->currentFont->fontFormatProperties));
            if(IS_COMPLEX_SCRIPT_FONT_TYPE(fontType))
            {
                /*if fontlist is set to a canvas,we needs to clear old script list
                            and setting new script list to panorama */
                if(canvas->fontList.fonts != NULL)
                {
                    rc = daVinciFM_mapScriptsToFonts(canvas->fontList);
                    if(canvas->unicodeRangeInfo.unicodeRangeArray != NULL && canvas->unicodeRangeInfo.rangeArraySize > 0)
                        rc = davinciFM_setUnicodeRange(canvas->fontList.fonts[0],canvas->unicodeRangeInfo);
                }
                else
                {   /*Update the Graphics Font to Script Map and then update the same to the panorama list*/
                    daVinciFM_updateDV3ScriptToFontMap(canvas->currentFont->nativeFont);
                    daVinciFM_mapScriptsToFontsFromDV3List();
                }
            }
        if((TYPE_PANORAMA_FONT == fontType || TYPE_MONOTYPE_FONT == fontType)&& isComplexScript(string))
            {

                rc = daVinciFM_getStringMetrics(canvas->currentFont->nativeFont,
                                                string,
                                                &(canvas->currentFont->fontFormatProperties),
                                                0,
                                                0,
                                                &stringGlyph);

                if(rc == ERR_DAVINCI_OK)
                {
                    /*
                      * Why xAdvance and not pixelWidth?
                      * In our previous implementation of getStringWidth(), pixelWidth was sent to the application.
                      * In order to achive the backward compatibility the same has been achived by sending the xAdvance value
                      * to the application.
                      */
                    resultWidth[0] = stringGlyph.xAdvance;
                    resultHeight[0] = stringGlyph.pixelHeight;

                     /*if fontlist is set to a canvas,needs to clear Script list otherwise
                        next StringDimension calculation uses old mapped script list*/
                    if(canvas->fontList.fonts != NULL)
                    {
                        DavinciFontUnicodeRangeInfo tempUniRangeInfo  = {NULL,0};
                        rc = daVinciFM_clearFontScriptMaps(canvas->fontList);
                        /*Clear the unicode range info in the end, so that it does not affect other operations*/
                        rc = davinciFM_setUnicodeRange(canvas->fontList.fonts[0],tempUniRangeInfo);
                    }
                }
            }
            else if(TYPE_SINOTYPE_FONT == fontType)
            {
                /*TODO: UvarajaP: optimization is possible at Sinotype font engine
                    level by using isRangeSupported(), add the Point size alone */
                rc = daVinciFM_getStringMetrics(canvas->currentFont->nativeFont,
                                                string,
                                                &(canvas->currentFont->fontFormatProperties),
                                                0,
                                                0,
                                                &stringGlyph);
                resultWidth[0] = stringGlyph.xAdvance;
                resultHeight[0] = stringGlyph.pixelHeight;
            }
#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
            else if(TYPE_SCHIMA_COMPLEX_FONT == fontType)
            {
               rc = Schima_GetStringMetrics(canvas->currentFont,string,canvas->textColor,canvas->textBackColor,resultWidth,resultHeight);
            }
#endif
            else
            {
                int32_t xadv = 0;
                while (string[0] != 0)
                {
                    rc = daVinciFM_getGlyph(canvas->currentFont->nativeFont,
                                            string[0],
                                            &(canvas->currentFont->fontFormatProperties),
                                            0,
                                            0,
                                            &glyph,
                                            string[1],
                                            &xadv);

                    if (rc != ERR_DAVINCI_OK)
                    {
                         rc = daVinciFM_getGlyph(canvas->currentFont->nativeFont,
                                            QUESTION_MARK,
                                            &(canvas->currentFont->fontFormatProperties),
                                            0,
                                            0,
                                            &glyph,
                                            string[1],
                                            &xadv);
                    }


                    if(rc != ERR_DAVINCI_OK && glyph != NULL)
                    {
                        string++;
                        continue;
                    }

                    resultWidth[0] += xadv;
                    daVinciFM_releaseGlyph(glyph);

                    if (rc != ERR_DAVINCI_OK) break;
                    string++;
                }
                resultHeight[0] = canvas->currentFont->metrics.ascent + canvas->currentFont->metrics.descent;
            }
        }
    }
     DBG((CVR_MJR, MOD_FON,"fontstringwidth[0] =%d , fontstringdimension[0]=%d",resultWidth[0],resultHeight[0]));
     DBG((CVR_API, MOD_FON,"EXIT with status 0x%0X",rc));
    return rc;
}

int32_t daVinci2D_FontStringWidth(DavinciFont *font, uint16_t  *string, int32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    result[0] = 0;
    DBG((CVR_API, MOD_FON, "daVinci2D_FontStringWidth ENTER font %p ", font));
    if(string != NULL && string [0] == 0)
    {
        return ERR_DAVINCI_OK;
    }

    if ((font!=NULL) && (string!=NULL))
    {
        Glyph *glyph = NULL, stringGlyph = {0};
        uint32_t fontType;
        rc = ERR_DAVINCI_OK;

#ifdef GRAPHICS_DEBUG
        DBG((CVR_FRQ, MOD_FON, "string for width"));
        davinciDebug_printUnicodeString(string);
#endif
        fontType = getFontType(font->nativeFont);
        daVinciFM_setFontProperties(font->nativeFont,&(font->fontFormatProperties));
        if(IS_COMPLEX_SCRIPT_FONT_TYPE(fontType))
        {
            /*Update the Graphics Font to Script Map and then update the same to the panorama list*/
            daVinciFM_updateDV3ScriptToFontMap(font->nativeFont);
            daVinciFM_mapScriptsToFontsFromDV3List();
        }
        if((TYPE_PANORAMA_FONT == fontType || TYPE_MONOTYPE_FONT == fontType)&& isComplexScript(string))
        {
            /* Panorama string width calculation is different from others */
            rc = daVinciFM_getStringMetrics(font->nativeFont,
                                        string,
                                        &(font->fontFormatProperties),
                                        0,
                                        0,
                                        &stringGlyph);

            if(rc == ERR_DAVINCI_OK)
            {
                /*
                  * Why xAdvance and not pixelWidth?
                  * In our previous implementation pixelWidth is assigned with xAdvance value.
                  * In order to achive the backward compatibility the same has been achived by passing the xAdvance
                  * to the application.
                  */
                result[0] = stringGlyph.xAdvance;
            }

        }
        else if (TYPE_SINOTYPE_FONT == fontType)
        {
            /*TODO: UvarajaP: optimization is possible at Sinotype font engine
                    level by using isRangeSupported(), add the Point size alone */
            rc = daVinciFM_getStringMetrics(font->nativeFont,string, &(font->fontFormatProperties),0,
                                                   0,&stringGlyph);
            result[0] = stringGlyph.xAdvance;
        }
#ifdef SCHIMA_COMPLEXSCRIPT_FONT_USED
        else if(TYPE_SCHIMA_COMPLEX_FONT == fontType)
        {
            rc = Schima_GetStringWidth(font,string,result);
        }
#endif
        else
        {
            int32_t xadv = 0;
            while (string[0] != 0)
            {
                rc = daVinciFM_getGlyph(font->nativeFont,
                                        string[0], &(font->fontFormatProperties), 0, 0, &glyph, string[1], &xadv);

                if (rc != ERR_DAVINCI_OK)
                {
                     rc = daVinciFM_getGlyph(font->nativeFont,
                                        QUESTION_MARK, &(font->fontFormatProperties), 0, 0, &glyph, string[1], &xadv);
                }


                if(rc != ERR_DAVINCI_OK && glyph != NULL)
                {
                    string++;
                    continue;
                }

                result[0] += xadv;
                daVinciFM_releaseGlyph(glyph);

                if (rc != ERR_DAVINCI_OK) break;
                string++;
            }
        }
    }
    DBG((CVR_MJR, MOD_FON," fontstringwidth[0]=%d", result[0]));
    DBG((CVR_API, MOD_FON,"EXIT with status 0x%0X",rc));
    return rc;
}


int32_t daVinci2D_FontCharWidth(DavinciFont *font, uint16_t  char16, int32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    result[0] = 0;
    DBG((CVR_API, MOD_FON, "daVinci2D_FontCharWidth ENTER font %p char16=%x ", font,char16));
    if ((font!=NULL) && char16 != 0)
    {
        Glyph *glyph = NULL;
        daVinciFM_setFontProperties(font->nativeFont,&(font->fontFormatProperties));
        /*Update the Graphics Font to Script Map and then update the same to the panorama list*/
        daVinciFM_updateDV3ScriptToFontMap(font->nativeFont); /*Updating Graphics Font to script Map*/
        daVinciFM_mapScriptsToFontsFromDV3List();
        rc = daVinciFM_getGlyph(font->nativeFont,
                                char16, &(font->fontFormatProperties),
                            	0,
                                font->fontFormatProperties.style, &glyph, 0x0000 /*Next character */, result);
        /* If no glyph is found for the given char-code, a '?' is shown in place of it,
           so, return the width of the Question Mark (?) */
        if (rc != ERR_DAVINCI_OK)
        {
            rc = daVinciFM_getGlyph(font->nativeFont, QUESTION_MARK, &(font->fontFormatProperties), 0, 0, &glyph, 0x0000 /*Next character */, result);
        }
        daVinciFM_releaseGlyph(glyph);
    }
    DBG((CVR_MJR, MOD_FON," fontcharwidth[0]=%d", result[0]));
    DBG((CVR_API, MOD_FON,"EXIT with status 0x%0X",rc));
    return rc;
}

/* ***************************************************************************

  Canvas Blits

*************************************************************************** */
static
int32_t blitNoScaling(DavinciCanvas *source, int32_t sx, int32_t sy,
                      int32_t sw, int32_t sh,
                      DavinciCanvas *dest, int32_t dx, int32_t dy,
                      uint32_t zeroColor, int32_t copymode)
{
    int32_t rc  =   ERR_DAVINCI_FAILED;

    /* By default use the hardware blitter for WRITEIMAGELINEMODE_COPY , if threshold is defined
       then based on the threshold , use hardware or soft blit accordingly */
    uint32_t useHwBlitter=1;
    DBG((CVR_API, MOD_DV3, "blitNoScaling"));
    DBG((CVR_FRQ, MOD_DV3, "Bliting from - %s  to %s", (char *)source->driver->ansiName, (char *)dest->driver->ansiName));

    rc = lockCanvas(source, dest);

    if (rc == ERR_DAVINCI_OK)
    {
        useHwBlitter = GenUtil_CheckBlitterThreshold(dest, copymode, sw, sh);

        GRAPHICS_PERFORMANCE_REPORT_SET_BLITTER_USAGE(useHwBlitter);
        /* rc made ERR_DAVINCI_NOT_SUPPORTED to check if any of the below condition for
                  hardware blit fails  or hardware blit is not supported, do software blit*/
        rc  =   ERR_DAVINCI_NOT_SUPPORTED;

        if(useHwBlitter && dest->driver->pfBlit &&
               dest->driver->pfBlit == source->driver->pfBlit && (genutil_isOperationSupported(copymode)))
        {
            /* since Destination and source are of the same width and height , sw and sh are used to indiacte
                         detination canvas width and height as well */
            DBG((CVR_FRQ, MOD_DV3, "Doing a hardware blit"));
            rc = dest->driver->pfBlit(dest, dx, dy, sw , sh , source, sx, sy, sw,sh,zeroColor,copymode);
        }

        if(rc == ERR_DAVINCI_NOT_SUPPORTED)
        {
            DBG((CVR_FRQ, MOD_DV3, "Doing a software blit"));
            rc = BlitterSW_Operation(source, sx, sy, sw, sh, dest, dx, dy, ALPHA_MAX, copymode, zeroColor);

            if (rc == ERR_DAVINCI_OK)
            {
                rc = contigMsync(source, "blitNoScaling");
                if (rc == ERR_DAVINCI_OK)
                {
                    rc = contigMsync(dest, "blitNoScaling");
                }
            }
        }
    }
    unLockCanvas(source, dest);

    DBG((CVR_API, MOD_DV3, "blitNoScaling - status:0x%0X", rc));
    return rc;
}


void scale_blit_data(uint8_t *source, int32_t sourceWidth, uint8_t *dest, int32_t destWidth, int32_t bytesPerPixel)
{
    int32_t i = 0 ;
    int32_t j = 0;
    int32_t pos = 0;
    int32_t frac = 0;

    /* destWidth and sourceWidth values should not be greater than 16 bits */
    if (destWidth != 1)
	{
       frac = ((sourceWidth - 1)<< 16) / (destWidth - 1);
    }

	for (i = 0; i < destWidth; i ++)
    {
        uint8_t *s = source + ((pos >> 16) * bytesPerPixel);

        for (j = 0; j < bytesPerPixel; j ++)
        {
            *dest++ = *s++;
        }

        pos+=frac;
    }
}


static int32_t unLockCanvas(DavinciCanvas *source, DavinciCanvas *dest)
{
    int rc = ERR_DAVINCI_FAILED;

    rc = daVinci2D_UnlockCanvas(dest);

    if((source != dest) && (CanvasLockRequired(source, dest) == TRUE))
    {
             rc |= daVinci2D_UnlockCanvas(source);
         }

    return rc;

}

static int32_t lockCanvas(DavinciCanvas *source, DavinciCanvas *dest)
{
     int rc = ERR_DAVINCI_FAILED;
     if((source != dest) && (CanvasLockRequired(source, dest) == TRUE))
     {
               rc = daVinci2D_LockCanvas(source);
     }

    rc = daVinci2D_LockCanvas(dest);

    return rc;
}

static
int32_t blitScaled(DavinciCanvas *source, int32_t sx, int32_t sy, int32_t sw, int32_t sh,
                   DavinciCanvas *dest, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
                   uint32_t zeroColor, int32_t copymode)
{
    uint8_t *scaledData =   NULL;
    int32_t rc          =   ERR_DAVINCI_FAILED;

    int32_t direction   =   1;
    int32_t fracSY = 0;

    int32_t scaledHardwareBlit = ERR_DAVINCI_NOT_SUPPORTED ;
    DBG((CVR_API, MOD_DV3, "blitScaled"));
        /*CQ:00277718 Application Crashs when loading a marquee Interactive application*/
    rc = lockCanvas(source, dest);

    if (rc == ERR_DAVINCI_OK)
    {
        if ( dest->driver->pfBlit && (dest->driver->pfBlit == source->driver->pfBlit ) && (genutil_isOperationSupported(copymode)) && (genutil_isScalingSupported(copymode)))
        #ifdef GRAPHICS_PERFORMANCE_REPORT
        if( guseBlitter)
        #endif
        {
            scaledHardwareBlit = genutil_checkScalingCapability(sw,sh,dw,dh,copymode);
            if(scaledHardwareBlit == ERR_DAVINCI_OK)
            {
                scaledHardwareBlit = dest->driver->pfBlit(dest, dx, dy, dw , dh , source, sx, sy,sw, sh,zeroColor,copymode);
            }
            rc = scaledHardwareBlit;
        }

        /* Hardware Blit is not supported,or copymode !=  WRITEIMAGELINEMODE_COPY */
        if(scaledHardwareBlit == ERR_DAVINCI_NOT_SUPPORTED)
        #ifdef GRAPHICS_PERFORMANCE_REPORT
        if(!guseBlitter)
        #endif
        {
           if(copymode != WRITEIMAGELINEMODE_COPY_MULTIPLES)
           {

	             if (dw != sw)
	             {
	                  int scaledDataSize;
	                  daVinciHEAP_getScratchSpace((void**)&scaledData, &scaledDataSize);
	             }
	             /* CQ784430: Source  has to be divided into n-1 parts if destination has n lines */
	                        /* dh and sh values should not be greater than 16 bits */
	             if (dh != 1)
	             {
	                 fracSY = ((sh - 1) << 16) / (dh - 1);
	             }
	             if ((source->driver == dest->driver) && (sy < dy) && (source == dest))
	             {
	                    sy = sy + sh - 1;
	                    dy = dy + dh - 1;
	                    direction=-1;
	                    fracSY*=-1;
	             }

	             sy<<=16;

	             while (dh > 0)
	             {
	                uint8_t *sourceData = NULL;
	                rc = source->driver->pfGetPointer(source, (uint32_t)sx, (uint32_t)(sy>>16), (void**)&sourceData, dest);
	                if (rc != ERR_DAVINCI_OK) break;
	                if (dw == sw)
	                {
	                    rc = dest->driver->pfWriteImageLine(dest, dx, dy, sw, sourceData, copymode, zeroColor);
	                }
	                else
	                {
	                    scale_blit_data(sourceData, sw, scaledData, dw, dest->driver->pfBytesPerPixel());
	                    rc = dest->driver->pfWriteImageLine(dest, dx, dy, dw, scaledData, copymode, zeroColor);
	                }
	                source->driver->pfReleasePointer(source);
	                dh--;
	                sy+=fracSY;
	                dy+=direction;
	             }
           	}
		    else
		    {
		         rc = BlitterSW_ScaledOperation(source, sx, sy, sw, sh, dest, dx, dy, dw, dh ,ALPHA_MAX, copymode, zeroColor);

		    }

        }
        /*CQ:00277718 Application Crasher when loading a marquee Interactive application*/
    }
    rc = unLockCanvas(source, dest);

    DBG((CVR_API, MOD_DV3, "blitScaled - status:0x%0X", rc));
	return rc;
}

int32_t daVinci2D_Blit(DavinciCanvas *canvas, int32_t dx1, int32_t dy1,
                       int32_t dx2, int32_t dy2,
                       DavinciCanvas *source, int32_t sx1, int32_t sy1,
                       int32_t sx2, int32_t sy2,
                       uint32_t blitParam, uint32_t blitMode)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    int32_t copymode = 0 , applyDestClip = TRUE;

    DBG((CVR_API, MOD_DV3,"ENTER daVinci2D_Blit"));

    if ((canvas!=NULL) && (source!=NULL))
    {
        int32_t dw  =   dx2 - dx1 + 1;      /* DisplacementX = pixel width from inclusive coords */
        int32_t dh  =   dy2 - dy1 + 1;
        int32_t sw  =   sx2 - sx1 + 1;
        int32_t sh  =   sy2 - sy1 + 1;

        int32_t sourceBoundX;
        int32_t sourceBoundY;
        int32_t sourceBoundX2;
        int32_t sourceBoundY2;

        uint32_t    zeroColor   =   0;

        DBG((CVR_FRQ, MOD_DV3, "BLITTING from %s to %s",source->driver->ansiName ,canvas->driver->ansiName));
        DBG((CVR_FRQ, MOD_DV3, "Source Canvas::[W:%d H:%d] Destination Canvas::[W:%d H:%d]",
                                                source->driverData->width, source->driverData->height,
                                                canvas->driverData->width, canvas->driverData->height));
        DBG((CVR_FRQ, MOD_DV3, "Blitting Area Src[W:%d H:%d] Dest[W:%d H:%d]", sw, sh, dw, dh));

        DBG((CVR_FRQ, MOD_DV3, "blitParam[0x%x] blitMode[%d]", blitParam, blitMode));


        if ((blitMode & BLITMODE_HAS_BACKGROUND) || (blitMode & BLITMODE_MASK))
        {
            zeroColor = (blitParam >> 24) & 255;    /* alpha component */

            if ((zeroColor == 0) && (blitMode & BLITMODE_HAS_BACKGROUND))
            {
                /* if you asked for a background replacement color
                   which is transparent, it's a copy! */
                blitMode = blitMode & (~BLITMODE_HAS_BACKGROUND);
                blitMode = blitMode | BLITMODE_NO_TRANSPARENT;
            } else {
                zeroColor = canvas->driver->pfToDriverColor(canvas, blitParam);
            }
        }

        /* setup copy mode */

        if (blitMode & BLITMODE_NO_TRANSPARENT)
        {
            copymode = WRITEIMAGELINEMODE_COPY;
        }
        else if (blitMode & BLITMODE_HAS_BACKGROUND)
        {
            copymode = WRITEIMAGELINEMODE_TRANSP_IS_COLOR;
        }
        else if (blitMode & BLITMODE_MASK)
        {
            copymode = WRITEIMAGELINEMODE_OPAQUE_IS_COLOR;
        }
        else if (blitMode & BLITMODE_TRANSPARENT_BLEND)
        {
            uint32_t  osdformat;

            if ( ERR_DAVINCI_OK == cdi_getosdformat(&osdformat))
            {
                switch(osdformat)
                {
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
                    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
                    copymode = WRITEIMAGELINEMODE_TRANSP_BLEND;
                        zeroColor = blitParam;
                        break;

                    default:
                        copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
                        DBG((CVR_WRN, MOD_DV3, "daVinci2D_Blit( ) Warning: BLITMODE_TRANSPARENT_BLEND not supported. So copying only opaque pixels:  OSDFormat %x",osdformat));
                }
            }
            else
            {
                DBG((CVR_ERR, MOD_DV3, "daVinci2D_Blit( ) cdi_getosdformat failed\n"));
            }
        }
        else if(blitMode & BLITMODE_IGNORE_TRANSPERENT)
        {
            copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
        }
        else if (blitMode & BLITMODE_ADJUST_ALPHA)
        {
            uint32_t  osdformat = 0;
            uint16_t  status;
            status = cdi_getosdformat(&osdformat);
            if (status == ERR_DAVINCI_OK)
            {
                switch(osdformat)
                {
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
                    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
                    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
                        copymode = WRITEIMAGELINEMODE_ADJUST_ALPHA;
                        zeroColor = blitParam;
                        break;
                    default:
                        copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
                        DBG((CVR_WRN, MOD_DV3, "daVinci2D_Blit( ) Warning: BLITMODE_ADJUST_ALPHA not supported. So copying only opaque pixels:  OSDFormat %x",osdformat));
                }
            }
        }
        else if (blitMode & BLITMODE_COPY_MULTIPLES)
        {
            copymode = WRITEIMAGELINEMODE_COPY_MULTIPLES;

            if (( dw != sw) || ( dh != sh ))
            {
                /* It's a resize option , do not apply clip */
                blitMode = blitMode | BLITMODE_SRC_NO_CLIP;
                applyDestClip = FALSE;
            }
        }
        else
        {
            copymode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
        }

        /* Step #1: Anything to blit? */
        if ((dw==0) || (dh==0) || (sw==0) || (sh==0))
        {
            rc = ERR_DAVINCI_OK; /* Nothing to do. Either the source
                                    or destination are zero */
        }
        else if (!((dw>0)&&(dh>0)&&(sw>0)&&(sh>0)))
        {
            /* Step #2: Don't allow rotation yet - sorry :-) */
            rc = ERR_DAVINCI_BLIT_ROTATION_NOT_SUPPORTED;
        }
        else
        {
            /* Step#3: Translate source if required */
            if ((blitMode & BLITMODE_SRC_NO_TRANSLATE) == 0)
            {
                sx1 += source->originX;
                sy1 += source->originY;
                sx2 += source->originX;
                sy2 += source->originY;
            }

            /* Step#4: Get usable bounds for source */
            if (blitMode & BLITMODE_SRC_NO_CLIP)
            {
                sourceBoundX    =   0;
                sourceBoundY    =   0;
                sourceBoundX2   =   source->driverData->width-1;
                sourceBoundY2   =   source->driverData->height-1;
            } else {
                sourceBoundX    =   source->boundsX;
                sourceBoundY    =   source->boundsY;
                sourceBoundX2   =   source->boundsX2;
                sourceBoundY2   =   source->boundsY2;
            }

            /* Step#5: clip source */
            clipScaleMin(sourceBoundX, &sx1, &dx1, sw, dw);
            clipScaleMax(sourceBoundX2, &sx2, &dx2, sw, dw);
            clipScaleMin(sourceBoundY, &sy1, &dy1, sh, dh);
            clipScaleMax(sourceBoundY2, &sy2, &dy2, sh, dh);

            /* Step#6: Translate destination */
            dx1 += canvas->originX;
            dy1 += canvas->originY;
            dx2 += canvas->originX;
            dy2 += canvas->originY;

            /* Step#7: Check destination is at least partially on screen */
            if (dx1 > canvas->boundsX2 || dx2 < canvas->boundsX ||
                dy1 > canvas->boundsY2 || dy2 < canvas->boundsY)
            {
                rc = ERR_DAVINCI_OK;    /* completely off screen - cool. */
            }
            else
            {
                if (applyDestClip)
                {
                    /* Step#8: clip destination */
                    clipScaleMin(canvas->boundsX, &dx1, &sx1, sw, dw);
                    clipScaleMax(canvas->boundsX2, &dx2, &sx2, sw, dw);
                    clipScaleMin(canvas->boundsY, &dy1, &sy1, sh, dh);
                    clipScaleMax(canvas->boundsY2, &dy2, &sy2, sh, dh);
                }

                /* Step: #9. Do we actually have anything to blit
                   after clipping? */
                if (sx2 < sx1 || sy2 < sy1)
                {
                    /* source is clipped away entirely! */
                    rc = ERR_DAVINCI_OK;
                }
                else
                {
                    /* Okay, as far as I'm aware, we are now ready to blit */
                    BOOLEAN isOpAdded = FALSE;
                    DavinciRect dirtyRect = { 0 };
                    int32_t swidth  = sx2 - sx1 + 1;
                    int32_t sheight = sy2 - sy1 + 1;
                    int32_t dwidth  = dx2 - dx1 + 1;
                    int32_t dheight = dy2 - dy1 + 1;

                    dirtyRect.x = dx1 + canvas->driverData->x;
                    dirtyRect.y = dy1 + canvas->driverData->y;
                    dirtyRect.width = dwidth;
                    dirtyRect.height = dheight;

                    rc = addBlitOperation(source, sx1, sy1, swidth, sheight,
                                     canvas, dx1, dy1, dwidth, dheight,
                                     zeroColor, copymode, &dirtyRect, &isOpAdded);

                    if(isOpAdded == FALSE)
                    {
                        /*Execute the partial list*/
                        rc = Blitter_ExecutePartialBatchList();
                        DBG((CVR_FRQ, MOD_DV3, "Execute Partial rc[0x%x]", rc));

                        /*Destination canvas rectangle updated.*/
                        /*CQ 278759: DBS FIX for Scale and Blit*/
                        canvas->driverData->dirtyRect.x = dirtyRect.x;
                        canvas->driverData->dirtyRect.y = dirtyRect.y;
                        canvas->driverData->dirtyRect.width = dirtyRect.width;
                        canvas->driverData->dirtyRect.height = dirtyRect.height;

                        /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
                        if(canvas != source)
                            source->driverData->dirtyRect.width = 0;

                        if ((swidth==dwidth) && (sheight == dheight))
                        {
                            rc = blitNoScaling(source, sx1, sy1, swidth, sheight,
						canvas, dx1, dy1, zeroColor,
						copymode);
                        }
                        else
                        {
                            rc = blitScaled(source, sx1, sy1, swidth, sheight,
						canvas, dx1, dy1, dwidth, dheight,
						zeroColor, copymode);
                        }

                    }

                }
            }
        }
    }

    DBG((CVR_API, MOD_DV3, "Exit daVinci2D_Blit - status:0x%0X", rc));
    return rc;
}

int32_t daVinci2D_BlitPaletteImageData2D(DavinciCanvas *canvas,
                                         int32_t dx1, int32_t dy1,
                                         int32_t dx2, int32_t dy2,
                                         uint8_t *data, uint32_t pixelWidth,
                                         uint32_t pitch, uint32_t height,
                                         uint32_t blitParam, uint32_t blitMode,
                                         uint32_t *palette)
{
    DavinciDriver *driver;
    DavinciCanvas source;
    int32_t rc;


    switch(canvas->driver->pfGetPixelFormat())
    {
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            if(palette != NULL)
            {
                driver = &davinciDriver_memory_palette_8;
            }
            else
            {
                driver = &davinciDriver_memory_palette_8_sd;
            }
            break;
#if GRAPHICS_OSD_PIXEL_FORMAT != OSD_PIXEL_FORMAT_PALETTE
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
            driver = &davinciDriver_memory_argb_32;
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            driver = &davinciDriver_memory_argb_32_premult;
            break;
        case DAVINCI_PIXEL_FORMAT_AYUV:
            driver = &davinciDriver_memory_ayuv;
            break;
#endif
        default:
            return ERR_DAVINCI_UNIMPLEMENTED;
    }

    /* we fake this canvas - never let it out of this routine, because
       not all fields are valid, just enough for use to blit data */
    source.previous   = NULL;
    source.next       = NULL;
    source.driver     = driver;
    source.driverData = NULL;
    source.originX    = 0;
    source.originY    = 0;
    source.clipX      = 0;
    source.clipY      = 0;
    source.clipW      = pixelWidth;
    source.clipH      = height;
    source.lock_count = 0;

    rc = driver->pfCreate(&source, 0, 0, pixelWidth, height);

    if (rc == ERR_DAVINCI_OK)
    {
        uint32_t        i;
        uint8_t     *p = data;

        updateTransform(&source);

        rc = daVinci2D_LockCanvas(&source);
        if (rc == ERR_DAVINCI_OK)
        {
            for (i = 0; i < height; i ++)
            {
                driver->pfWriteScanLine8BPP(&source, 0, i, p, pixelWidth, NULL,
                                            palette, WRITEIMAGELINEMODE_COPY);
                p+=pitch;
            }

            rc = daVinci2D_Blit(canvas, dx1, dy1, dx2, dy2,
                                &source, 0, 0, pixelWidth-1, height-1,
                                blitParam, blitMode);
            /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
            (&source)->driverData->dirtyRect.width = 0;
            daVinci2D_UnlockCanvas(&source);
        }

        driver->pfDestroy(&source);
    }

    return rc;
}

/* Remaps the colours in the canvas with the supplied colour map table */
int32_t daVinci2D_RemapCanvas( DavinciCanvas *canvas,
                               uint32_t numEntries, uint32_t *table )
{
    int32_t rc;
    uint32_t pixelFormat;
    uint32_t *tableIterator;

	if (canvas == NULL || table == NULL)
        return ERR_DAVINCI_BADPARAM;

    pixelFormat = canvas->driver->pfGetPixelFormat();
    rc = daVinci2D_LockCanvas(canvas);
    if (rc == ERR_DAVINCI_OK)
    {

        uint32_t   width  = canvas->driverData->width;
        uint32_t   height = canvas->driverData->height;
        uint32_t  i,j;

        uint32_t x = 0;

        /* height--;  bottom Y co-ordinate */

        switch(pixelFormat)
        {
            case DAVINCI_PIXEL_FORMAT_CLUT8:
            {
                /* System is running in Palette mode */
            	uint8_t lookup[256];
                fillColorLookupTable(lookup, numEntries, table);

                do{
                    uint8_t *sourceData = NULL;
                    height--;
                    rc = canvas->driver->pfGetPointer(canvas, x, (uint32_t)height,
                                                      (void **)&sourceData, canvas);
                    if (rc != ERR_DAVINCI_OK) break;

                    for ( i = 0; i < width; i++ )
                    {
                        sourceData[i] = lookup[ sourceData[i] ];
                    }

                    rc = canvas->driver->pfWriteImageLine(canvas, x, (uint32_t)height, width,
                                                          sourceData, WRITEIMAGELINEMODE_COPY, 0);
                    canvas->driver->pfReleasePointer(canvas);
                    if (rc != ERR_DAVINCI_OK) break;

                   }while(height != 0);
                }
             	break;

            case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
            case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
            case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
                /* System is running in 16-bit mode */
                j = numEntries;
                tableIterator = table;
                while ( j > 0 )
                {
                    /* Filling the colour map as per driver's pixel format */
                    tableIterator[0] = canvas->driver->pfToDriverColor(canvas, tableIterator[0]);
                    tableIterator[1] = canvas->driver->pfToDriverColor(canvas, tableIterator[1]);
                    j--;
                    tableIterator+=2;
                }

                do{
                    uint16_t *sourceData = NULL;
                    height--;
                    rc = canvas->driver->pfGetPointer(canvas, x, (uint32_t)height,
                                                      (void**)&sourceData, canvas);
                    if (rc != ERR_DAVINCI_OK) break;

                    for ( i = 0; i < width; i++ )
                    {
                        tableIterator = table;
                        for( j = 0; j < numEntries; j++)
                        {
                            if(sourceData[i] == (uint16_t)tableIterator[0])
                            {
                                sourceData[i] = (uint16_t)tableIterator[1];
                                break;
                            }
                            tableIterator+=2;
                        }
                    }

                    rc = canvas->driver->pfWriteImageLine(canvas, x, (uint32_t)height, width,
                                                          (void*)sourceData, WRITEIMAGELINEMODE_COPY, 0);
                    canvas->driver->pfReleasePointer(canvas);
                    if (rc != ERR_DAVINCI_OK) break;

                }while(height != 0);

                break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
                {
                    /* System is running in 32-bit mode */
                    j = numEntries;
                    tableIterator = table;
                    while ( j > 0 )
                    {
                        /* Filling the colour map as per driver's pixel format */
                        tableIterator[0] = canvas->driver->pfToDriverColor(canvas, tableIterator[0]);
                        tableIterator[1] = canvas->driver->pfToDriverColor(canvas, tableIterator[1]);
                        j--;
                        tableIterator+=2;
                    }

                    do
                    {
                        uint32_t *sourceData = NULL;
                        height--;
                        rc = canvas->driver->pfGetPointer(canvas, x, (uint32_t)height,
                                                          (void**)&sourceData, canvas);
                        if (rc != ERR_DAVINCI_OK)
                            break;
                        for ( i = 0; i < width; i++ )
                        {
                            tableIterator = table;
                            for( j = 0; j < numEntries; j++)
                            {
                                if(sourceData[i] == tableIterator[0])
                                {
                                    sourceData[i] = tableIterator[1];
                                    break;
                                }
                                tableIterator += 2;
                            }
                        }
                        rc = canvas->driver->pfWriteImageLine(canvas, x, (uint32_t)height, width,
                                                              (void*)sourceData, WRITEIMAGELINEMODE_COPY, 0);
                        canvas->driver->pfReleasePointer(canvas);
                        if (rc != ERR_DAVINCI_OK)
                            break;
                    }while(height != 0);
            }
                break;

            case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:

                do{
                    uint32_t *sourceData = NULL;
                    height--;
                    rc = canvas->driver->pfGetPointer(canvas, x, (uint32_t)height,
                                                      (void**)&sourceData, canvas);
                    if (rc != ERR_DAVINCI_OK) break;

                    for ( i = 0; i < width; i++ )
                    {
                        tableIterator = table;
                        for( j = 0; j < numEntries; j++)
                        {
                            if(sourceData[i] == tableIterator[0])
                            {
                                sourceData[i] = tableIterator[1];
                                break;
                            }
                            tableIterator += 2;
                        }
                    }

                    rc = canvas->driver->pfWriteImageLine(canvas, x, (uint32_t)height, width,
                                                          (void*)sourceData, WRITEIMAGELINEMODE_COPY, 0);
                    canvas->driver->pfReleasePointer(canvas);
                    if (rc != ERR_DAVINCI_OK) break;

                }while(height != 0);

                break;
        	case DAVINCI_PIXEL_FORMAT_AYUV:
        	case DAVINCI_PIXEL_FORMAT_AYCbCr:
        	case DAVINCI_PIXEL_FORMAT_Y4UV2_PLANAR:
        	case DAVINCI_PIXEL_FORMAT_RGB565_PACKED:
        	case DAVINCI_PIXEL_FORMAT_CbYCrY:
        	case DAVINCI_PIXEL_FORMAT_YUV:
        	case DAVINCI_PIXEL_FORMAT_RGB:
        	case DAVINCI_PIXEL_FORMAT_YCbCr:
        	case DAVINCI_PIXEL_FORMAT_YUV420_MB:
        	case DAVINCI_PIXEL_FORMAT_YUV422_MB:
            	rc = ERR_DAVINCI_UNIMPLEMENTED;
            	break;
            default:
                rc = ERR_DAVINCI_FAILED;
        }
        /*Destination canvas rectangle updated.*/
        /*CQ 278759: DBS FIX for Scale and Blit*/
        canvas->driverData->dirtyRect.x = canvas->originX + canvas->driverData->x;
        canvas->driverData->dirtyRect.y = canvas->originY + canvas->driverData->y;
        canvas->driverData->dirtyRect.width = width;
        canvas->driverData->dirtyRect.height = height;
        daVinci2D_UnlockCanvas(canvas);
    }

    return rc;
}

/* ***************************************************************************

  Portable Pixels

*************************************************************************** */

int32_t daVinci2D_PixelVisible(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if ((canvas != NULL) && (result != NULL))
    {
        *result = TRUE;

        x+=canvas->originX;
        y+=canvas->originY;

        if ( (x < canvas->boundsX) || ( x > canvas->boundsX2 ) ||
             (y < canvas->boundsY) || ( y > canvas->boundsY2 ) )
        {
            *result = FALSE;
        }

        rc = ERR_DAVINCI_OK;

    }
    return rc;
}

int32_t daVinci2D_GetPixel(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t *result)
{
    int32_t  rc  =   ERR_DAVINCI_BADPARAM;

    if ((canvas != NULL) && (result != NULL))
    {
        int32_t vis = FALSE;
        *result = 0;
        rc = daVinci2D_PixelVisible(canvas, x, y, &vis );
        if ( rc == ERR_DAVINCI_OK )
        {
            if ( vis == TRUE )
            {
                rc = canvas->driver->pfLock( canvas );
                if ( rc == ERR_DAVINCI_OK )
                {
                    if(canvas->driver->pfGetPointer != NULL)
                    {
                        void *pixel = NULL;
                        rc = canvas->driver->pfGetPointer(canvas, x, y, (void **)&pixel, canvas);
                        if(rc == ERR_DAVINCI_OK)
                        {
                            switch(canvas->driver->pfBytesPerPixel())
                            {
                                case FOUR_BYTES_PER_PIXEL:
                                {
                                    *result = canvas->driver->pfToARGBColor(canvas, *((uint32_t *)pixel));
                                    break;
                                }
                                case TWO_BYTES_PER_PIXEL:
                                {
                                    *result = canvas->driver->pfToARGBColor(canvas, *((uint16_t *)pixel));
                                    break;
                                }
                                case ONE_BYTE_PER_PIXEL:
                                {
                                    *result = canvas->driver->pfToARGBColor(canvas, *((uint8_t *)pixel));
                                    break;
                                }
                                default:
                                    rc = ERR_DAVINCI_BADPARAM;
                                    break;
                            }

                             canvas->driver->pfReleasePointer(canvas);
                        }
                    }
                    /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
                    canvas->driverData->dirtyRect.width = 0;
                    canvas->driver->pfUnLock( canvas );
                }
            }
        }
    }
    return rc;
}

int32_t daVinci2D_TestPixel(DavinciCanvas *canvas, int32_t x, int32_t y, uint32_t rgba, int32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if ((canvas != NULL) && (result != NULL))
    {
        rc = daVinci2D_PixelVisible(canvas, x, y, result);
        if (rc == ERR_DAVINCI_OK)
        {
            if (*result == FALSE)
            {
                rc = ERR_DAVINCI_OK;
            }
            else
            {
                uint32_t    current = 0;
                rc = daVinci2D_GetPixel(canvas, x, y, &current);
                if ( rc == ERR_DAVINCI_OK )
                {
                    *result = colorTest(current, rgba, canvas->colorTestAllowanceRed, canvas->colorTestAllowanceGreen, canvas->colorTestAllowanceBlue, canvas->colorTestAllowanceAlpha );
                }
                else
                {
                    rc = ERR_DAVINCI_FAILED;
                }
            }
        }
    }
    return rc;
}

int32_t daVinci2D_GetCanvasBytesPerPixel(DavinciCanvas *canvas, uint32_t *bytesPerPixel)
{
    int32_t  rc  =   ERR_DAVINCI_BADPARAM;
    if ( canvas != NULL )
    {
        *bytesPerPixel = canvas->driver->pfBytesPerPixel();
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}
int32_t daVinci2D_SetColorTestAllowance(DavinciCanvas *canvas, uint8_t red, uint8_t green, uint8_t blue, uint8_t alpha)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (canvas != NULL)
    {
        canvas->colorTestAllowanceRed    =    red;
        canvas->colorTestAllowanceGreen  =    green;
        canvas->colorTestAllowanceBlue   =    blue;
        canvas->colorTestAllowanceAlpha  =    alpha;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetColorTestAllowance(DavinciCanvas *canvas, uint8_t *red, uint8_t *green, uint8_t *blue, uint8_t *alpha)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((canvas != NULL) && (red != NULL) && (green != NULL) && (blue != NULL) && (alpha != NULL))
    {
        *red    =    canvas->colorTestAllowanceRed;
        *green  =    canvas->colorTestAllowanceGreen;
        *blue   =    canvas->colorTestAllowanceBlue;
        *alpha  =    canvas->colorTestAllowanceAlpha;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

/* ***************************************************************************

  Layers (Sprites)

*************************************************************************** */

static
void layerUpdateActiveCoords(DavinciLayer *s)
{
    s->activeOffsetX = (s->sequence[s->sequenceIndex] % s->cellsAcross) * s->cellWidth;
    s->activeOffsetY = (s->sequence[s->sequenceIndex] / s->cellsAcross) * s->cellHeight;
}

int32_t daVinci2D_CreateMultiPartLayer(uint8_t *imageData, int32_t imageDataLen, int32_t frameWidth, int32_t frameHeight, DavinciLayer **pResult)
{
    int32_t status;
    DavinciCanvas *canvas = NULL;
    DavinciLayer *layer   = NULL;

    layer = daVinciHEAP_allocate(sizeof(DavinciLayer), DAVINCI_HEAP_USER_STRUCT_LAYER);

    if (layer == NULL)
    {
        status = ERR_DAVINCI_NOMEM;
    } else {

        status = daVinci2D_CreateCanvasFromImageData((uint8_t*)"DYNAMIC_MEMORY", imageData, imageDataLen, &canvas);

        if (status == ERR_DAVINCI_OK)
        {
            layer->originalCanvas       =   canvas;

            if ((frameWidth == -1) && (frameHeight == -1))
            {
                frameWidth  = canvas->driverData->width;
                frameHeight = canvas->driverData->height;
            }

            if (((canvas->driverData->width % frameWidth) != 0) || ((canvas->driverData->height % frameHeight) != 0))
            {
                status = ERR_DAVINCI_BAD_LAYER_CELL_SIZE;
            } else {

                layer->isVisible        =   TRUE;

                layer->cellWidth        =   frameWidth;
                layer->cellHeight       =   frameHeight;

                layer->cellsAcross      =   canvas->driverData->width  / layer->cellWidth;
                layer->cellsDown        =   canvas->driverData->height / layer->cellHeight;

                layer->totalCells       =   layer->cellsAcross * layer->cellsDown;

                layer->sequenceLength   =   layer->totalCells;
                layer->sequenceIndex    =   0;
                layer->sequence         =   daVinciHEAP_allocate(sizeof(int32_t) * layer->sequenceLength, DAVINCI_HEAP_USER_LAYER_DATA);

                if (layer->sequence == NULL)
                {
                    status = ERR_DAVINCI_NOMEM;
                } else {
                    int32_t i;

                    for (i = 0; i < layer->sequenceLength; i ++) layer->sequence[i] = i;

                    layer->refx = layer->refy = 0;
                    layer->posx = layer->posy = 0;

                    layer->activeOffsetX        =   0;
                    layer->activeOffsetY        =   0;

                    status = ERR_DAVINCI_OK;
                }

                layer->transform = LAYER_NO_TRANSFORM;
                layer->lastRenderX=0;
                layer->lastRenderY=0;
                layer->lastRenderW=0;
                layer->lastRenderH=0;
            }
        }
    }

    /* Kill anything that went wrong */
    if (status != ERR_DAVINCI_OK)
    {
        if (canvas != NULL)
        {
            daVinci2D_DestroyCanvas(&canvas);
        }
        if (layer != NULL)
        {
            if (layer->sequence != NULL) daVinciHEAP_free(layer->sequence);
            daVinciHEAP_free(layer);
        }
    } else {
        /* attach new sprite to list and set return result */
        layer->previous =   NULL;
        layer->next     =   layer_list;
        if (layer->next != NULL) layer->next->previous = layer;
        layer_list      =   layer;
        pResult[0] = layer;
    }

    return status;
}

int32_t daVinci2D_DestroyLayer(DavinciLayer **layer)
{
    int32_t status = ERR_DAVINCI_BADPARAM;

    if (layer != NULL)
    {
        if (layer[0] != NULL)
        {
            if (layer[0]->originalCanvas != NULL)
            {
                daVinci2D_DestroyCanvas(&(layer[0]->originalCanvas));
            }
            if (layer[0]->sequence != NULL)
            {
                daVinciHEAP_free(layer[0]->sequence);
            }

            if ((*layer)->previous != NULL)
            {
                (*layer)->previous->next = (*layer)->next;
            } else {
                layer_list = (*layer)->next;
            }

            if ((*layer)->next != NULL)
            {
                (*layer)->next->previous = (*layer)->previous;
            }


            daVinciHEAP_free(layer[0]);
            layer[0] = NULL;

            status = ERR_DAVINCI_OK;
        }
    }
    return status;
}

int32_t daVinci2D_GetLayerTotalFrames(DavinciLayer *layer, int32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((layer!=NULL) && (result!=NULL))
    {
        result[0] = layer->totalCells;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetLayerAnimationSequence(DavinciLayer *layer, int32_t numFrames, int32_t *sequence)
{
    int32_t rc;

    if ((layer == NULL) || (numFrames < 1) || (sequence == NULL))
    {
        rc = ERR_DAVINCI_BADPARAM;
    } else {
        int32_t *s = daVinciHEAP_allocate(sizeof(int32_t) * numFrames, DAVINCI_HEAP_USER_LAYER_DATA);
        if (s == NULL)
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {
            if (layer->sequence) daVinciHEAP_free(layer->sequence);
            layer->sequence = s;

            /* If current sequence index would still be valid, keep it */
            if (layer->sequenceIndex >= numFrames) layer->sequenceIndex = 0;

            layer->sequenceLength = numFrames;

            memcpy(layer->sequence, sequence, numFrames * sizeof(int32_t));

            rc = ERR_DAVINCI_OK;
        }
    }
    return rc;
}

int32_t daVinci2D_GetLayerAnimationSequenceLength(DavinciLayer *layer, int32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((layer!=NULL) && (result!=NULL))
    {
        result[0] = layer->sequenceLength;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetLayerAnimationSequenceIndex(DavinciLayer *layer, int32_t *result)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if ((layer!=NULL) && (result!=NULL))
    {
        result[0] = layer->sequenceIndex;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetLayerAnimationSequenceIndex(DavinciLayer *layer, int32_t sequence_index)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    if (layer != NULL)
    {
        if (sequence_index >= layer->sequenceLength)
        {
            status = ERR_DAVINCI_BAD_LAYER_SEQUENCE;
        } else {
            layer->sequenceIndex = sequence_index;
            layerUpdateActiveCoords(layer);
            status = ERR_DAVINCI_OK;
        }
    }
    return status;
}

int32_t daVinci2D_LayerAnimationNext(DavinciLayer *layer)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    if (layer != NULL)
    {
        layer->sequenceIndex++;
        if (layer->sequenceIndex == layer->sequenceLength) layer->sequenceIndex = 0;
        layerUpdateActiveCoords(layer);
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_LayerAnimationPrevious(DavinciLayer *layer)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    if (layer != NULL)
    {
        layer->sequenceIndex--;
        if (layer->sequenceIndex < 0) layer->sequenceIndex = layer->sequenceLength;
        layerUpdateActiveCoords(layer);
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_SetLayerReferencePoint(DavinciLayer *layer, int32_t x, int32_t y)
{
    int32_t status;
    if (layer == NULL)
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {
        layer->refx = x;
        layer->refy = y;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_GetLayerReferencePoint(DavinciLayer *layer, int32_t *px, int32_t *py)
{
    int32_t status;
    if ((layer == NULL) || (px == NULL) || (py == NULL))
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {
        px[0] = layer->refx;
        py[0] = layer->refy;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_SetLayerPosition(DavinciLayer *layer, int32_t x, int32_t y)
{
    int32_t status;
    if (layer == NULL)
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {
        layer->posx = x;
        layer->posy = y;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_GetLayerPosition(DavinciLayer *layer, int32_t *px, int32_t *py)
{
    int32_t status;
    if ((layer == NULL) || (px == NULL) || (py == NULL))
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {
        px[0] = layer->posx;
        py[0] = layer->posy;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_SetLayerPositionByReference(DavinciLayer *layer, int32_t x, int32_t y)
{
    int32_t dx = 0,dy = 0;
    int32_t status = daVinci2D_GetLayerPositionByReference(layer, &dx, &dy);
    if (status == ERR_DAVINCI_OK)
    {
        dx = x - dx;
        dy = y - dy;

        layer->posx += dx;
        layer->posy += dy;
    }
    return status;
}

int32_t daVinci2D_GetLayerPositionByReference(DavinciLayer *layer, int32_t *px, int32_t *py)
{
    int32_t status;
    if ((layer == NULL) || (px == NULL) || (py == NULL))
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {

        switch(layer->transform)
        {
        case LAYER_NO_TRANSFORM:
            px[0] = layer->refx;
            py[0] = layer->refy;
            break;
        case LAYER_ROT90_TRANSFORM:
            px[0] = layer->cellHeight - 1 - layer->refy;
            py[0] = layer->refx;
            break;
        case LAYER_ROT180_TRANSFORM:
            px[0] = layer->cellWidth - 1 - layer->refx;
            py[0] = layer->cellHeight- 1 - layer->refy;
            break;
        case LAYER_ROT270_TRANSFORM:
            px[0] = layer->refy;
            py[0] = layer->cellWidth- 1 - layer->refx;
            break;
        case LAYER_MIRROR_TRANSFORM:
            px[0] = layer->cellWidth- 1 - layer->refx;
            py[0] = layer->refy;
            break;
        case LAYER_MIRROR_ROT90_TRANSFORM:
            px[0] = layer->cellHeight - 1 - layer->refy;
            py[0] = layer->cellWidth  - 1 - layer->refx;
            break;
        case LAYER_MIRROR_ROT180_TRANSFORM:
            px[0] = layer->refx;
            py[0] = layer->cellHeight - 1 - layer->refy;
            break;
        case LAYER_MIRROR_ROT270_TRANSFORM:
            px[0] = layer->refy;
            py[0] = layer->refx;
            break;
        }

        px[0]+=layer->posx;
        py[0]+=layer->posy;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_RenderLayer(DavinciLayer *layer, DavinciCanvas *canvas)
{
    int32_t status;

    if ((layer == NULL) || (canvas == NULL))
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {

        if (layer->isVisible == FALSE) return ERR_DAVINCI_OK;

        layer->lastRenderX      =   layer->posx;
        layer->lastRenderY      =   layer->posy;

        layer->posx             +=  canvas->originX;        /* quicker than doing +origin in all the below */
        layer->posy             +=  canvas->originY;        /* undone at the end of the switch */

        switch(layer->transform)
        {
        case LAYER_NO_TRANSFORM:
            status = spriteEngineBlit_NoTransform(canvas,
                                                    layer->posx,
                                                    layer->posy,
                                                    layer->posx+layer->cellWidth-1,
                                                    layer->posy+layer->cellHeight-1,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight,
                                                    0);
            layer->lastRenderW      =   layer->cellWidth;
            layer->lastRenderH      =   layer->cellHeight;
            break;
        case LAYER_ROT90_TRANSFORM:
            status = spriteEngineBlit_Rot90Transform(canvas,
                                                    layer->posx+layer->cellHeight-1,
                                                    layer->posy,
                                                    layer->posx,
                                                    layer->posy+layer->cellWidth-1,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight);
            layer->lastRenderW      =   layer->cellHeight;
            layer->lastRenderH      =   layer->cellWidth;
            break;
        case LAYER_ROT180_TRANSFORM:
            status = spriteEngineBlit_Rot180Transform(canvas,
                                                    layer->posx+layer->cellWidth-1,
                                                    layer->posy+layer->cellHeight-1,
                                                    layer->posx,
                                                    layer->posy,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight);
            layer->lastRenderW      =   layer->cellWidth;
            layer->lastRenderH      =   layer->cellHeight;
            break;
        case LAYER_ROT270_TRANSFORM:
            status = spriteEngineBlit_Rot270Transform(canvas,
                                                    layer->posx,
                                                    layer->posy+layer->cellWidth-1,
                                                    layer->posx+layer->cellHeight-1,
                                                    layer->posy,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight);
            layer->lastRenderW      =   layer->cellHeight;
            layer->lastRenderH      =   layer->cellWidth;
            break;
        case LAYER_MIRROR_TRANSFORM:
            status = spriteEngineBlit_MirrorTransform(canvas,
                                                    layer->posx+layer->cellWidth-1,
                                                    layer->posy,
                                                    layer->posx,
                                                    layer->posy+layer->cellHeight-1,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight);
            layer->lastRenderW      =   layer->cellWidth;
            layer->lastRenderH      =   layer->cellHeight;
            break;
        case LAYER_MIRROR_ROT90_TRANSFORM:
            status = spriteEngineBlit_MirrorRot90Transform(canvas,
                                                    layer->posx+layer->cellHeight-1,
                                                    layer->posy+layer->cellWidth-1,
                                                    layer->posx,
                                                    layer->posy,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight);
            layer->lastRenderW      =   layer->cellHeight;
            layer->lastRenderH      =   layer->cellWidth;
            break;
        case LAYER_MIRROR_ROT180_TRANSFORM:
            status = spriteEngineBlit_MirrorRot180Transform(canvas,
                                                    layer->posx,
                                                    layer->posy+layer->cellHeight-1,
                                                    layer->posx+layer->cellWidth-1,
                                                    layer->posy,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight);
            layer->lastRenderW      =   layer->cellWidth;
            layer->lastRenderH      =   layer->cellHeight;
            break;
        case LAYER_MIRROR_ROT270_TRANSFORM:
            status = spriteEngineBlit_MirrorRot270Transform(canvas,
                                                    layer->posx,
                                                    layer->posy,
                                                    layer->posx+layer->cellHeight-1,
                                                    layer->posy+layer->cellWidth-1,
                                                    layer->originalCanvas,
                                                    layer->activeOffsetX,
                                                    layer->activeOffsetY,
                                                    layer->cellWidth,
                                                    layer->cellHeight);
            layer->lastRenderW      =   layer->cellHeight;
            layer->lastRenderH      =   layer->cellWidth;
            break;
        default:
            status = ERR_DAVINCI_BLIT_SOURCE_SIZE_ERROR;
        }
        layer->posx             -=  canvas->originX;
        layer->posy             -=  canvas->originY;
    }
    return status;
}

int32_t daVinci2D_GetLayerLastRenderRect(DavinciLayer *layer, int32_t *x, int32_t *y, int32_t *w, int32_t *h)
{
    int32_t status;
    if ((layer==NULL) || (x == NULL) || (y == NULL) || (w == NULL) || (h == NULL))
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {

        x[0]=layer->lastRenderX;
        y[0]=layer->lastRenderY;
        w[0]=layer->lastRenderW;
        h[0]=layer->lastRenderH;

        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_SetLayerTransform(DavinciLayer *layer, int32_t t)
{
    int32_t status, px=0,py=0;
    if ((layer == NULL) || (t < LAYER_NO_TRANSFORM) || (t > LAYER_MIRROR_ROT270_TRANSFORM))
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {

        switch(layer->transform)
        {
        case LAYER_NO_TRANSFORM:
            px = layer->refx;
            py = layer->refy;
            break;
        case LAYER_ROT90_TRANSFORM:
            px = layer->cellHeight - 1 - layer->refy;
            py = layer->refx;
            break;
        case LAYER_ROT180_TRANSFORM:
            px = layer->cellWidth - 1 - layer->refx;
            py = layer->cellHeight- 1 - layer->refy;
            break;
        case LAYER_ROT270_TRANSFORM:
            px = layer->refy;
            py = layer->cellWidth - 1 - layer->refx;
            break;
        case LAYER_MIRROR_TRANSFORM:
            px = layer->cellWidth- 1 - layer->refx;
            py = layer->refy;
            break;
        case LAYER_MIRROR_ROT90_TRANSFORM:
            px = layer->cellHeight - 1 - layer->refy;
            py = layer->cellWidth  - 1 - layer->refx;
            break;
        case LAYER_MIRROR_ROT180_TRANSFORM:
            px = layer->refx;
            py = layer->cellHeight - 1 - layer->refy;
            break;
        case LAYER_MIRROR_ROT270_TRANSFORM:
            px = layer->refy;
            py = layer->refx;
            break;
        }
        layer->posx += (px-layer->refx);
        layer->posy += (py-layer->refy);

        layer->transform = t;

        switch(t)
        {
        case LAYER_NO_TRANSFORM:
            px = layer->refx;
            py = layer->refy;
            break;
        case LAYER_ROT90_TRANSFORM:
            px = layer->cellHeight - 1 - layer->refy;
            py = layer->refx;
            break;
        case LAYER_ROT180_TRANSFORM:
            px = layer->cellWidth - 1 - layer->refx;
            py = layer->cellHeight- 1 - layer->refy;
            break;
        case LAYER_ROT270_TRANSFORM:
            px = layer->refy;
            py = layer->cellWidth - 1 - layer->refx;
            break;
        case LAYER_MIRROR_TRANSFORM:
            px = layer->cellWidth- 1 - layer->refx;
            py = layer->refy;
            break;
        case LAYER_MIRROR_ROT90_TRANSFORM:
            px = layer->cellHeight - 1 - layer->refy;
            py = layer->cellWidth  - 1 - layer->refx;
            break;
        case LAYER_MIRROR_ROT180_TRANSFORM:
            px = layer->refx;
            py = layer->cellHeight - 1 - layer->refy;
            break;
        case LAYER_MIRROR_ROT270_TRANSFORM:
            px = layer->refy;
            py = layer->refx;
            break;
        }
        layer->posx -= (px-layer->refx);
        layer->posy -= (py-layer->refy);

        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_GetLayerFrameSize(DavinciLayer *layer, int32_t *pwidth, int32_t *pheight)
{
    int32_t rc;
    if (layer == NULL)
    {
        rc = ERR_DAVINCI_BADPARAM;
    } else {
        if (pwidth) pwidth[0] = layer->cellWidth;
        if (pheight) pheight[0] = layer->cellHeight;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetLayerVisibleFlag(DavinciLayer *layer, int32_t *presult)
{
    int32_t rc;
    if ((layer == NULL) || (presult == NULL))
    {
        rc = ERR_DAVINCI_BADPARAM;
    } else {
        presult[0] = layer->isVisible ? 1 : 0;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_SetLayerVisibleFlag(DavinciLayer *layer, int32_t flag)
{
    int32_t rc;
    if (layer == NULL)
    {
        rc = ERR_DAVINCI_BADPARAM;
    } else {
        layer->isVisible = (flag != 0);
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

/* ***************************************************************************

  Tiled Layers (Maps)

*************************************************************************** */

int32_t daVinci2D_CreateTiledLayer(uint8_t *imageData, int32_t imageDataLen, int32_t tileWidth, int32_t tileHeight, int32_t mapColumns, int32_t mapRows, int32_t *mapData, DavinciTiledLayer **pResult)
{
    int32_t status;
    DavinciCanvas       *canvas     = NULL;
    DavinciTiledLayer   *layer      = NULL;

    layer = daVinciHEAP_allocate(sizeof(DavinciTiledLayer), DAVINCI_HEAP_USER_STRUCT_TILED_LAYER);
    if (layer == NULL)
    {
        status = ERR_DAVINCI_NOMEM;
    } else {

        status = daVinci2D_CreateCanvasFromImageData((uint8_t*)"DYNAMIC_MEMORY", imageData, imageDataLen, &canvas);

        if (status == ERR_DAVINCI_OK)
        {

            layer->originalCanvas       =   canvas;

            if (((canvas->driverData->width % tileWidth) != 0) || ((canvas->driverData->height % tileHeight) != 0))
            {
                status = ERR_DAVINCI_BAD_LAYER_CELL_SIZE;
            } else {

                layer->tileWidth        =   tileWidth;
                layer->tileHeight       =   tileHeight;

                layer->tilesAcross      =   canvas->driverData->width  / layer->tileWidth;
                layer->tilesDown        =   canvas->driverData->height / layer->tileHeight;

                layer->totalTiles       =   layer->tilesAcross * layer->tilesDown;

                layer->posx = layer->posy = 0;

                layer->mapWidth     =   mapColumns;
                layer->mapHeight    =   mapRows;

                layer->mapData      =   daVinciHEAP_allocate(mapColumns * mapRows * sizeof(int32_t), DAVINCI_HEAP_USER_LAYER_DATA);

                if (layer->mapData == NULL)
                {
                    status = ERR_DAVINCI_NOMEM;
                } else {
                    memcpy(layer->mapData, mapData, mapColumns * mapRows * sizeof(int32_t));
                    status = ERR_DAVINCI_OK;
                }
            }
        }
    }

    /* Kill anything that went wrong */
    if (status != ERR_DAVINCI_OK)
    {
        if (canvas != NULL)
        {
            daVinci2D_DestroyCanvas(&canvas);
        }
        if (layer != NULL)
        {
            if (layer->mapData != NULL) daVinciHEAP_free(layer->mapData);
            daVinciHEAP_free(layer);
        }
    } else {
        /* attach new sprite to list and set return result */
        layer->previous =   NULL;
        layer->next     =   tiled_layer_list;
        if (layer->next != NULL) layer->next->previous = layer;
        tiled_layer_list        =   layer;
        pResult[0] = layer;
    }

    return status;
}

int32_t daVinci2D_DestroyTiledLayer(DavinciTiledLayer **layer)
{
    int32_t status = ERR_DAVINCI_BADPARAM;

    if (layer != NULL)
    {
        if (layer[0] != NULL)
        {
            if (layer[0]->originalCanvas != NULL)
            {
                daVinci2D_DestroyCanvas(&(layer[0]->originalCanvas));
            }
            if (layer[0]->mapData != NULL)
            {
                daVinciHEAP_free(layer[0]->mapData);
            }

            if ((*layer)->previous != NULL)
            {
                (*layer)->previous->next = (*layer)->next;
            } else {
                tiled_layer_list = (*layer)->next;
            }

            if ((*layer)->next != NULL)
            {
                (*layer)->next->previous = (*layer)->previous;
            }


            daVinciHEAP_free(layer[0]);
            layer[0] = NULL;

            status = ERR_DAVINCI_OK;
        }
    }
    return status;
}

int32_t daVinci2D_SetTiledLayerPosition(DavinciTiledLayer *layer, int32_t x, int32_t y)
{
    int32_t status;
    if (layer == NULL)
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {
        layer->posx = x;
        layer->posy = y;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_GetTiledLayerPosition(DavinciTiledLayer *layer, int32_t *px, int32_t *py)
{
    int32_t status;
    if ((layer == NULL) || (px == NULL) || (py == NULL))
    {
        status = ERR_DAVINCI_BADPARAM;
    } else {
        px[0] = layer->posx;
        py[0] = layer->posy;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

int32_t daVinci2D_RenderTiledLayer(DavinciTiledLayer *layer, DavinciCanvas *canvas, int32_t justCopy)
{
    /* FOR NOW WE'LL TRY AND DRAW THE WHOLE MAP! */

    int32_t     render_x,render_y,row,column;

    int32_t     start_x         =   layer->posx + canvas->originX;
    int32_t     start_y         =   layer->posy + canvas->originY;
    int32_t     *tiles;
    int32_t     tw              =   layer->tileWidth;
    int32_t     th              =   layer->tileHeight;

    render_y = start_y;
    for (row = 0; row < layer->mapHeight; row++)
    {
        render_x = start_x;
        tiles = &(layer->mapData[(row*layer->mapWidth)]);

        for (column = 0; column < layer->mapWidth; column++)
        {
            int32_t     tileIndex = *tiles++;

            if (tileIndex != 0)
            {
                int32_t     sy      =   ((tileIndex-1) / layer->tilesAcross) * th;
                int32_t     sx      =   ((tileIndex-1) % layer->tilesAcross) * tw;

                spriteEngineBlit_NoTransform(canvas,
                                                render_x,
                                                render_y,
                                                render_x+tw-1,
                                                render_y+th-1,
                                                layer->originalCanvas,
                                                sx,
                                                sy,
                                                tw,
                                                th,
                                                justCopy);

            }

            render_x += tw;
        }
        render_y += th;
    }

    return ERR_DAVINCI_OK;
}

int32_t daVinci2D_GetTiledLayerWorldSize(DavinciTiledLayer *layer, int32_t *pwidth, int32_t *pheight)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    if (layer != NULL)
    {
        if (pwidth != NULL) pwidth[0] = layer->tileWidth * layer->mapWidth;
        if (pheight!= NULL)pheight[0] = layer->tileHeight* layer->mapHeight;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

int32_t daVinci2D_GetTiledLayerVisibleFlag(DavinciTiledLayer *layer, int32_t *presult)
{
    return ERR_DAVINCI_UNIMPLEMENTED;
}

int32_t daVinci2D_SetTiledLayerVisibleFlag(DavinciTiledLayer *layer, int32_t flag)
{
    return ERR_DAVINCI_UNIMPLEMENTED;
}

/* ***************************************************************************

  OSD Control

*************************************************************************** */

int32_t daVinci2D_EnableOSD(int32_t osd, BOOLEAN enable)
{
    DavinciDriver *dr = NULL;
    int32_t err = ERR_DAVINCI_BADPARAM;

    switch(osd)
    {
    case 0:
        dr = &davinciDriver_osd1;
        break;
    case 1:
        dr = &davinciDriver_osd2;
        break;

    }

    if (dr && dr->pfEnable)
    {
        err = dr->pfEnable(enable);
    }

    return err;
}

/* ***************************************************************************

  StillPlane Control

*************************************************************************** */

int32_t daVinci2D_EnableStillPlane(BOOLEAN enable)
{
    if (davinciDriver_stillplane.pfEnable == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfEnable(enable);
}

int32_t daVinci2D_GetStillPlaneEnableStatus(BOOLEAN *res)
{
    if (davinciDriver_stillplane.pfGetEnableStatus == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfGetEnableStatus(res);
}

int32_t daVinci2D_SetStillMixWeight(uint8_t alpha)
{
    if (davinciDriver_stillplane.pfSetMixWeight == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfSetMixWeight(alpha);
}

int32_t daVinci2D_GetStillMixWeight(uint8_t *res)
{
    if (davinciDriver_stillplane.pfGetMixWeight == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfGetMixWeight(res);
}

int32_t daVinci2D_SetStillInputWindow(int32_t x, int32_t y, int32_t width, int32_t height)
{
    if (davinciDriver_stillplane.pfSetInputWindow == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfSetInputWindow(x, y, width, height);
}

int32_t daVinci2D_GetStillInputWindow(int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight)
{
    if (davinciDriver_stillplane.pfGetInputWindow == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfGetInputWindow(px, py, pwidth, pheight);
}

int32_t daVinci2D_SetStillOutputWindow(int32_t x, int32_t y, int32_t width, int32_t height)
{
    if (davinciDriver_stillplane.pfSetOutputWindow == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfSetOutputWindow(x, y, width, height);
}

int32_t daVinci2D_GetStillOutputWindow(int32_t *px, int32_t *py, int32_t *pwidth, int32_t *pheight)
{
    if (davinciDriver_stillplane.pfGetOutputWindow == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfGetOutputWindow(px, py, pwidth, pheight);
}

int32_t daVinci2D_GetStillPlaneDimensions(int32_t *pwidth, int32_t *pheight)
{
    if (davinciDriver_stillplane.pfGetDimensions == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfGetDimensions(pwidth, pheight);
}

/* These APIS are used while recreating the still plane. Generally during transiting to a different resolution */
int32_t daVinci2D_ConnectStillPlane(int32_t *pwidth, int32_t *pheight)
{
    if (davinciDriver_stillplane.pfConnect == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfConnect(*pwidth, *pheight);
}

int32_t daVinci2D_DestroyStillPlane()
{
    if (davinciDriver_stillplane.pfDisconnect == NULL) return ERR_DAVINCI_NOT_SUPPORTED;
    return davinciDriver_stillplane.pfDisconnect();
}

/* ***************************************************************************

    IFrame Support

*************************************************************************** */

int32_t daVinci2D_DecodeIFrame(DavinciCanvas *canvas, int32_t x, int32_t y,
                                void *data, uint32_t length)
{
    if (davinci_personality.pfDecodeIFrame != NULL)
    {
        return davinci_personality.pfDecodeIFrame(x, y, data, length);
    }
    else
    {
        if (canvas == NULL)
            return ERR_DAVINCI_BADPARAM;
        if (canvas->driver->pfDecodeIFrame == NULL)
            return ERR_DAVINCI_NOT_SUPPORTED;
        return canvas->driver->pfDecodeIFrame(canvas, x, y, data, length, INVALID_RESOURCE_ID);
    }
}

int32_t daVinci2D_ScaleAndBlitBuffer(  DavinciCanvas *source,DavinciCanvas *dest,  LONG sx, LONG sy, LONG sw, LONG sh,
                     LONG dx, LONG dy,USHORT dw, USHORT dh)
{
	if ((source != NULL) && (dest != NULL) && (dw > 0 ) && (dh > 0))
    {
        /*CQ 278759: DBS FIX for Scale and Blit*/
        dest->driverData->dirtyRect.x = dx + dest->driverData->x;
        dest->driverData->dirtyRect.y = dy + dest->driverData->y;
        dest->driverData->dirtyRect.width = dw;
        dest->driverData->dirtyRect.height = dh;
    	return blitScaled(source,  sx,  sy,  sw,  sh, dest, dx, dy, dw, dh,0, 0);
    }
	else
    	return ERR_DAVINCI_BADPARAM;
}

/* ***************************************************************************

    HiDefintion

*************************************************************************** */

int32_t daVinci2D_SetInputResolution(uint32_t resolution)
{
	return CDISetInputResolution(resolution);
}
int32_t daVinci2D_SetOutputResolution(uint32_t resolution)
{
	return CDISetOutputResolution(resolution);
}

/**              Taken from DV2
 * Calculate and return a rectangle description for the intersection between
 * two given areas. If the two source rectangles do not intersect return an
 * empty rectangle at 0x0.
 *
 * <p>This routine only handles rectangles with a +ve width and height. </p>
 *
 * @param   x1      Top-left X coordinate of the 1st source rectangle.
 * @param   y1      Top-left Y coordinate of the 1st source rectangle.
 * @param   w1      +VE width of the 1st source rectangle.
 * @param   h1      +VE height of the 1st source rectangle.
 * @param   x2      Top-left X coordinate of the 2nd source rectangle.
 * @param   y2      Top-left Y coordinate of the 2nd source rectangle.
 * @param   w2      +VE width of the 2nd source rectangle.
 * @param   h2      +VE height of the 2nd source rectangle.
 *
 * @param   x       Pointer to return result for top-left X coordinate of the final rectangle. MUST NOT BE A NULL POINTER.
 * @param   y       Pointer to return result for top-left Y coordinate of the final rectangle. MUST NOT BE A NULL POINTER.
 * @param   w       Pointer to return result for the width of the final rectangle. MUST NOT BE A NULL POINTER.
 * @param   h       Pointer to return result for the height of the final rectangle. MUST NOT BE A NULL POINTER.
 *
 * @return  0 if an intersection was found.
 */
static
int32_t getRectIntersect( int32_t x1, int32_t y1, int32_t w1, int32_t h1,
                          int32_t x2, int32_t y2, int32_t w2, int32_t h2,
                          int32_t *x, int32_t *y, int32_t *w, int32_t *h )
{
    int32_t rc = 0;

    *x      =   __MAX( x1, x2 );
    *w      =   __MIN( x1 + w1, x2 + w2 );
    *y      =   __MAX( y1, y2 );
    *h      =   __MIN( y1 + h1, y2 + h2 );

    if ( ((*w - *x)<0) || ((*h - *y)<0) )
    {
        /* no intersection */
        *x = 0;
        *y = 0;
        *w = 0;
        *h = 0;
        rc = -1;
    } else {
        *w-=*x;
        *h-=*y;
    }
    return rc;
}


static
void fillColorLookupTable( uint8_t *lookup, uint32_t numEntries, uint32_t *table )
{
    uint16_t   i = 0;

    /* initialise table with 1:1 mapping */
    for (i = 0; i < 256; i++)
    {
        lookup[i] = (uint8_t)i;
    }

    /* Insert color-remap values */
    while ( numEntries > 0 )
    {
        uint32_t sourceIndex = findDavinciColorInPalette( table[0] );
        uint32_t destIndex   = findDavinciColorInPalette( table[1] );

        lookup[ sourceIndex ] = (UBYTE)destIndex;

        numEntries--;
        table+=2;
    }
}

static
BOOLEAN colorTest(uint32_t current, uint32_t test, uint8_t ra, uint8_t ga, uint8_t ba, uint8_t aa)
{
    int32_t     b1 =    (int32_t)(current & 0x0FF);
    int32_t     b2 =    (int32_t)(test & 0x0FF );
    int32_t     g1 =    (int32_t)((current >> 8 ) & 0x0FF );
    int32_t     g2 =    (int32_t)((test >> 8 ) & 0x0FF );
    int32_t     r1 =    (int32_t)((current >> 16 ) & 0x0FF );
    int32_t     r2 =    (int32_t)((test >> 16 ) & 0x0FF );
    int32_t     a1 =    (int32_t)((current >> 24 ) & 0x0FF );
    int32_t     a2 =    (int32_t)((test >> 24 ) & 0x0FF );

    if ( __ABS( a1-a2 ) > aa ) return FALSE;
    if ( __ABS( r1-r2 ) > ra ) return FALSE;
    if ( __ABS( g1-g2 ) > ga ) return FALSE;
    if ( __ABS( b1-b2 ) > ba ) return FALSE;

    return TRUE;
}

/*************************************************************
 * Function    :davinci2D_GetCanvasList
 * Description  Get DavinciCanvas List pointer.
 *
 * @param     pCanvasList
 *
 *
 * @return    An API status code.
 *************************************************************/
int32_t davinci2D_GetCanvasList(DavinciCanvas** pCanvasList)
{
    *pCanvasList = canvas_list;
     return OK;
}

#if defined(WIN32) || defined(MHDK_STBS)

/* Following functions are used for MHDK Simulator for Memory Diagnostics */


/*************************************************************
 * Function    :getCanvasScanLineAsRGB
 * Description  The function converts the different pixel format
            	into generic windows RGB format
 *
 * @param		Input is the canvas and the lineNo to scan
 *
 * @return		The window RGB color format for the canvas
 *            	An API status code.
 *************************************************************/
int32_t getCanvasScanLineAsRGB(DavinciCanvas *canvas, uint32_t lineNo, ULONG *rgbScanLine)
{
    int32_t rc;
    uint32_t pixelFormat;
    int r, g, b;
    ULONG rgb;

    if (canvas == NULL )
        return ERR_DAVINCI_BADPARAM;

    pixelFormat = canvas->driver->pfGetPixelFormat();
    rc = daVinci2D_LockCanvas(canvas);
    if (rc == ERR_DAVINCI_OK)
    {
        int32_t width = canvas->driverData->width;
        int32_t i;
        uint32_t data;

        switch(pixelFormat)
        {
            case DAVINCI_PIXEL_FORMAT_CLUT8:
            {
                uint8_t *sourceData = NULL;
                rc = canvas->driver->pfGetPointer(canvas, 0, lineNo, (void**)&sourceData, canvas);
                if (rc == ERR_DAVINCI_OK)
                {
                    for (i = 0; i < width; i++)
                    {
                        data = canvas->driver->pfToARGBColor(canvas, sourceData[i]);
                        r = (data & 0x00FF0000) >> 16;
                        g = (data & 0x0000FF00) >> 8;
                        b = data & 0x000000FF;

                        rgb = (b << 16) + (g << 8) + r;
                        *rgbScanLine = rgb;
                        *rgbScanLine++;
                    }
                    canvas->driver->pfReleasePointer(canvas);
                }
            break;
            }
            case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
            case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
            case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
            {
                uint16_t *sourceData = NULL;
                rc = canvas->driver->pfGetPointer(canvas, 0, lineNo,
                                                                     (void**)&sourceData, canvas);
                if (rc == ERR_DAVINCI_OK)
                {
                    for ( i = 0; i < width; i++ )
                    {
                        data = canvas->driver->pfToARGBColor(canvas, sourceData[i]);
                        r = (data & 0x00FF0000) >> 16;
                        g = (data & 0x0000FF00) >> 8;
                        b = data & 0x000000FF;
                        rgb = (b << 16) + (g << 8) + r;
                        *rgbScanLine = rgb;
                        *rgbScanLine++;
                    }
                    canvas->driver->pfReleasePointer(canvas);
                }
                break;
            }
            case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
            {
                uint32_t *sourceData = NULL;
                rc = canvas->driver->pfGetPointer(canvas, 0, lineNo,(void**)&sourceData, canvas);
                if (rc == ERR_DAVINCI_OK)
                {
                    for (i = 0; i < width; i++)
                    {
                        data = sourceData[i] & 0x00FFFFFF;
                        r = (data & 0x00FF0000) >> 16;
                        g = (data & 0x0000FF00) >> 8;
                        b = data & 0x000000FF;
                        rgb = (b << 16) + (g << 8) + r;
                        *rgbScanLine = rgb;
                        *rgbScanLine++;
                    }
                    canvas->driver->pfReleasePointer(canvas);
                }
                break;
            }
            case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            {
              uint32_t *sourceData = NULL;
              rc = canvas->driver->pfGetPointer(canvas, 0, lineNo,(void**)&sourceData, canvas);
              if (rc == ERR_DAVINCI_OK)
              {
                for (i = 0; i < width; i++)
                {
                  data = canvas->driver->pfToARGBColor(canvas, sourceData[i]);
                  r = (data & 0x00FF0000) >> 16;
                  g = (data & 0x0000FF00) >> 8;
                  b = data & 0x000000FF;
                  rgb = shiftLeft16Bits[b] + shiftLeft8Bits[g] + r;
                  *rgbScanLine = rgb;
                  *rgbScanLine++;
                }
                canvas->driver->pfReleasePointer(canvas);
              }
              break;
            }
            case DAVINCI_PIXEL_FORMAT_AYUV:
            case DAVINCI_PIXEL_FORMAT_AYCbCr:
            case DAVINCI_PIXEL_FORMAT_Y4UV2_PLANAR:
            case DAVINCI_PIXEL_FORMAT_RGB565_PACKED:
            case DAVINCI_PIXEL_FORMAT_CbYCrY:
            case DAVINCI_PIXEL_FORMAT_YUV:
            case DAVINCI_PIXEL_FORMAT_RGB:
            case DAVINCI_PIXEL_FORMAT_YCbCr:
            case DAVINCI_PIXEL_FORMAT_YUV420_MB:
            case DAVINCI_PIXEL_FORMAT_YUV422_MB:
                rc = ERR_DAVINCI_UNIMPLEMENTED;
                break;
            default:
                rc = ERR_DAVINCI_FAILED;
        }
        /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
        canvas->driverData->dirtyRect.width = 0;
        daVinci2D_UnlockCanvas(canvas);
    }
    return rc;
}

/*************************************************************
 * Function    :davinci2D_GetCanvasScanLineAsABGR
 * Description  The function converts the different pixel format
            	into generic windows ABGR format
 *
 * @param	   Input is the canvas and the lineNo to scan
 *
 * @return	   The window ABGR color format for the canvas
 *            	   An API status code.
 *************************************************************/
int32_t davinci2D_GetCanvasScanLineAsABGR(DavinciCanvas *canvas, uint32_t lineNo, uint32_t *abgrScanLine)
{
    int32_t rc = ERR_DAVINCI_OK;
    uint32_t bytesPerPixel = 0, pixelFormat = 0;
    int32_t r = 0, g = 0, b = 0, a = 0;
    uint32_t abgr = 0;
	uint8_t *sourceData = NULL;

	if (canvas == NULL || abgrScanLine == NULL)
	{
		DBG((CVR_ERR, MOD_DV3, "davinci2D_GetCanvasScanLineAsABGR - canvas is null"));
		return ERR_DAVINCI_BADPARAM;
	}

    pixelFormat = canvas->driver->pfGetPixelFormat();
	bytesPerPixel = canvas->driver->pfBytesPerPixel();
    rc = daVinci2D_LockCanvas(canvas);
    if (rc == ERR_DAVINCI_OK)
    {
        int32_t width = canvas->driverData->width;
        int32_t cnt = 0;
        uint32_t trueColor = 0;
		rc = canvas->driver->pfGetPointer(canvas, 0, lineNo, (void**)&sourceData, canvas);
		if (rc == ERR_DAVINCI_OK)
		{

        	switch(pixelFormat)
	        {
				case DAVINCI_PIXEL_FORMAT_CLUT8:
	            {

	                for (cnt = 0; cnt < width; cnt++)
	                {
	                    trueColor = canvas->driver->pfToARGBColor(canvas, *(uint8_t *)sourceData);
						a = (trueColor & 0xFF000000) >> 24;
	                    r = (trueColor & 0x00FF0000) >> 16;
	                    g = (trueColor & 0x0000FF00) >> 8;
	                    b = trueColor & 0x000000FF;

	                    abgr = (a<< 24) + (b << 16) + (g << 8) + r;
						sourceData += bytesPerPixel;
	                    *abgrScanLine = abgr;
	                    abgrScanLine++;
	                }
	            break;
	            }
			    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
	            case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
	            case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
	            case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
	            {

	                for (cnt = 0; cnt < width; cnt++)
	                {
	                    trueColor = canvas->driver->pfToARGBColor(canvas, *(uint16_t *)sourceData);
						a = (trueColor & 0xFF000000) >> 24;
	                    r = (trueColor & 0x00FF0000) >> 16;
	                    g = (trueColor & 0x0000FF00) >> 8;
	                    b = trueColor & 0x000000FF;

	                    abgr = (a<< 24) + (b << 16) + (g << 8) + r;
						sourceData += bytesPerPixel;
	                    *abgrScanLine = abgr;
	                    abgrScanLine++;
	                }
	            break;
	            }
	            case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
	            {
	                for (cnt = 0; cnt < width; cnt++)
	                {
	                    trueColor = *(uint32_t*)sourceData ;
						a = (trueColor & 0xFF000000) >> 24;
	                    r = (trueColor & 0x00FF0000) >> 16;
	                    g = (trueColor & 0x0000FF00) >> 8;
	                    b = trueColor & 0x000000FF;
	                    abgr = (a<< 24) + (b << 16) + (g << 8) + r;
						sourceData += bytesPerPixel;
	                    *abgrScanLine = abgr;
	                    abgrScanLine++;
	                }
	                break;
	            }
	            default:
				{
					DBG((CVR_ERR, MOD_DV3, "davinci2D_GetCanvasScanLineAsABGR - pixelFormat =%d is not supported",pixelFormat));
					rc = ERR_DAVINCI_FAILED;
				}
	        }
		}
		canvas->driver->pfReleasePointer(canvas);
        /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
        canvas->driverData->dirtyRect.width = 0;
        daVinci2D_UnlockCanvas(canvas);
    }
	else
	{
		DBG((CVR_ERR, MOD_DV3, "davinci2D_GetCanvasScanLineAsABGR - Lock canvas is failed "));
	}
	DBG((CVR_API, MOD_DV3, "davinci2D_GetCanvasScanLineAsABGR - rc = %d",rc));
    return rc;
}


/*************************************************************
 * Function    : davinci2D_GetDriverNamePtr
 *
 * Description : Get pointer to canvase driver name.
 *
 * @Param      pCanvas - Pointer to the canvas
 * @param      name - Pointer to the UBYTE poinetr. Reference
 *             to the driver name is assigned to this.
 *
 * @return     An API status code.
 *
 *************************************************************/
int32_t davinci2D_GetDriverNamePtr(DavinciCanvas* pCanvas, UBYTE **name)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    *name = NULL;
    if(pCanvas != NULL && pCanvas->isDisposed == FALSE)
    {
        *name = (UBYTE*)(pCanvas->driver->ansiName);
        status = ERR_DAVINCI_OK;
    }
    return status;
}

/*************************************************************
 * Function    :davinci2D_GetCanvasWidth
 * Description  Get DavinciCanvas width
 *
 * @param     pCanvas
 *
 * @return    width of the canvas
 *              API Status Code
 *************************************************************/

int32_t davinci2D_GetCanvasWidth(DavinciCanvas* pCanvas,int32_t *pCanvasWidth)
{
	int32_t status = ERR_DAVINCI_BADPARAM;
	if(pCanvas != NULL)
    {
        *pCanvasWidth = pCanvas->driverData->width;
    	status = ERR_DAVINCI_OK;
    }
	return status;
}

/*************************************************************
 * Function    :davinci2D_GetCanvasHeight
 * Description  Get DavinciCanvas Height
 *
 * @param     pCanvas
 *
 *
 * @return    height of the canvas
 *              API Status Code
 *************************************************************/

int32_t davinci2D_GetCanvasHeight(DavinciCanvas* pCanvas, int32_t *pCanvasHeight)
{
	int32_t status = ERR_DAVINCI_BADPARAM;
	if(pCanvas != NULL)
    {
        *pCanvasHeight = pCanvas->driverData->height;
    	status = ERR_DAVINCI_OK;
    }
	return status;
}

/*************************************************************
 * Function    :davinci2D_GetCanvasMemory
 * Description  Get DavinciCanvas Memory
 *
 * @param     pCanvas
 *
 *
 * @return    Memory of the canvas
 *              API Status Code
 *************************************************************/

int32_t davinci2D_GetCanvasMemory(DavinciCanvas* pCanvas,ULONG *pCanvasMemory)
{
	int32_t status = ERR_DAVINCI_BADPARAM;
	if(pCanvas != NULL)
    {
        *pCanvasMemory = pCanvas->canvasMemory;
    	status = ERR_DAVINCI_OK;
    }
	return status;
}

#endif /*   _WIN32 || MHDK_STBS */

void DestroyAllDynamicCanvases(void)
{
    DavinciCanvas   *list_head     =   NULL;
    DavinciCanvas   *temp = NULL;

    daVinci2D_LockCanvasList(0);

    list_head = canvas_list;

    /* Reset the driver to use for dynamic canvases */
    while ( list_head != NULL )
    {
        if (list_head->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            temp = list_head->next;
            daVinci2D_DestroyCanvas(&list_head);
            list_head = temp;
        }
        else
        {
           list_head = list_head->next;
        }
    }

    daVinci2D_UnLockCanvasList();
}

void markCanvasesOnPlaneDisposed(void *planeID)
{
    DavinciCanvas   *curNode = NULL;

    daVinci2D_LockCanvasList(0);

    curNode = canvas_list;
    while ( curNode != NULL )
    {
        if (curNode->planeID == planeID)
        {
            curNode->isDisposed = TRUE;
        }
        curNode = curNode->next;
    }
    daVinci2D_UnLockCanvasList();
}

void DestroyAllCanvases(void)
{
    DavinciCanvas   *list_head       =   NULL;
    DavinciCanvas   *temp = NULL;

    /* Reset the driver to use for dynamic canvases */
    DriverToUseForDynamic = NULL;
    daVinci2D_LockCanvasList(0);
    list_head = canvas_list;

    while ( list_head != NULL )
    {
        if (list_head->driver->type == DRIVER_TYPE_ONSCREEN  ||
        	list_head->driver->type == DRIVER_TYPE_OFFSCREEN ||
            list_head->driver->type == DRIVER_TYPE_DYNAMIC
            )
        {
            temp = list_head->next;
            daVinci2D_DestroyCanvas(&list_head);
            list_head = temp;
        }
        else
        {
           list_head = list_head->next;
        }
    }

    daVinci2D_UnLockCanvasList();
}

void daVinci2D_LockOSD(void)
{
    CDISurface_LockOSD();
}

void daVinci2D_UnLockOSD(void)
{
    CDISurface_UnLockOSD();
}

extern int g_OSDFORMAT;

/* Parameter mode is not used for now */
int32_t daVinci2D_ReadBlock(DavinciCanvas *canvas, int32_t x, int32_t y,int32_t width, int32_t height,  void *buffer, uint32_t mode)
{
    int32_t rc          =   ERR_DAVINCI_FAILED;
    void *scanline_ptr = NULL;
    uint32_t bytesPerPixel = 0;
    int32_t top =0;
    int32_t num_pixels = width;
    DBG((CVR_API, MOD_DV3, "daVinci2D_ReadBlock"));

    rc = daVinci2D_LockCanvas(canvas);

    if(ERR_DAVINCI_OK == rc)
    {
        bytesPerPixel = canvas->driver->pfBytesPerPixel();
        for(top = 0; top <height  && (( y + top ) < (canvas->driverData->height - 1 - 4 /* y co-ordinate is shifted by 4 for fingerprinting*/)); top++)
        {
            uint32_t *p = (uint32_t *)buffer;
            /*  Get the scanline pointer of the canvas,
                convert the rowdata into 8BPP palette data and
                dump the data to buffer
            */
            scanline_ptr = NULL;
            rc = canvas->driver->pfGetPointer(canvas, x, y+top, &scanline_ptr, canvas);
            if (rc == ERR_DAVINCI_OK)
            {
                switch(bytesPerPixel)
                {
                    case 1: /* 1 byte per pixel, ie. Palette mode */
                        {
                            uint8_t *l_buf= scanline_ptr;
                            uint32_t  *line_read_32bpp = buffer;
                            int i = 0;

                            for(i = 0; i< num_pixels ; i++)
                            {
                                /* Convert palette indices (8BPP) to ARGB 32bit values */
                                *line_read_32bpp++ = (uint32_t)canvas->driver->pfToARGBColor(canvas, *l_buf++);
                            }
                        }
                        break;

                    case 4: /* 4 bytes per pixel (assuming ARGB_8888 ) */

                        memcpy(buffer, scanline_ptr, num_pixels*4);
                        break;

                    case 2: /* 2 bytes per pixel */
                        {
                            uint16_t *l_buf= scanline_ptr;
                            uint32_t  *line_read_32bpp = buffer;
                            int i = 0;
                            for(i = 0; i< num_pixels ; i++)
                            {
                                *line_read_32bpp++ = (uint32_t)canvas->driver->pfToARGBColor(canvas, *l_buf++);
                            }
                        }
                        break;
                }   /* Switch */
                canvas->driver->pfReleasePointer(canvas);

            }/* Inner if */

            /* Update buffer pointer and get ready to read next line of the block */
/*            ((uint32_t *)buffer)+= width; */
            p += width;
            buffer = p;
        } /* for loop */
        daVinci2D_UnlockCanvas(canvas);
    } /* if () */

    DBG((CVR_API, MOD_DV3, "daVinci2D_ReadBlock - status:0x%0X", rc));
	return rc;
}

int32_t daVinci2D_DrawBlock(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, void *buffer_direct_image, int32_t mode )
{
    int32_t rc          =   ERR_DAVINCI_FAILED;
    void *scanline_ptr = NULL;
    uint32_t bytesPerPixel = 0;
    int32_t top = 0;
    uint8_t *buffer = (uint8_t *)buffer_direct_image;
    DBG((CVR_API, MOD_DV3, "daVinci2D_DrawBlock"));
    rc = daVinci2D_LockCanvas(canvas);
 if(!rc)
    {
        bytesPerPixel = canvas->driver->pfBytesPerPixel();
        for(top = 0; top <height   && (( y + top ) < (canvas->driverData->height - 1 - 4)); top++)
        {
            /*  Get the scanline pointer of the canvas,
                convert the ARGB buffer data to 8bit, if necessary and
                write the (converted) row-data to the scanline                   */
            scanline_ptr = NULL;
            rc = canvas->driver->pfGetPointer(canvas, x,y+top, &scanline_ptr, canvas);
            if(!rc)
            {
                switch(bytesPerPixel)
                {

                    case 1: /* 1 byte per pixel, ie. Palette mode */
                    {
                        uint8_t *l_buf= scanline_ptr;
                        uint32_t  *inp_buffer = (uint32_t  *)buffer;
                        int i = 0;

                        for(i = 0; i< width ; i++)
                        {
                            /* Convert 32bit row-data to driver colour and then
                                write the converted data to the scanline        */
                            *l_buf++ = (uint8_t)canvas->driver->pfToDriverColor(canvas,*inp_buffer++);
                        }
                    }
                    break;

                    case 4: /* Four bytes per pixel, works only for ARGB_8888 */
                        memcpy(scanline_ptr, buffer, width*4);
                        break;

                    case 2: /* Two bytes per pixel ie., ARGB_1555, ARGB_0565 or ARGB_4444*/
                    {
                        uint16_t *l_buf= scanline_ptr;
                        uint32_t  *inp_buffer = (uint32_t  *)buffer;
                        int i = 0;

                        for(i = 0; i< width ; i++)
                        {
                            /* Convert 32bit row-data to driver colour and then
                                write the converted data to the scanline        */
                            *l_buf++ = (uint16_t)canvas->driver->pfToDriverColor(canvas,*inp_buffer++);
                        }
                    }
                    break;
                } /* switch(g_OSDFORMAT) */
                canvas->driver->pfReleasePointer(canvas);
            }
            buffer+= 4*width;

        }
        /*Destination canvas rectangle updated.*/
        canvas->driverData->dirtyRect.x = canvas->originX + x;
        canvas->driverData->dirtyRect.y = canvas->originY + y + canvas->driverData->y;
        canvas->driverData->dirtyRect.width = width;
        canvas->driverData->dirtyRect.height = height;
        daVinci2D_UnlockCanvas(canvas);
    }
    DBG((CVR_API, MOD_DV3, "daVinci2D_DrawBlock - status:0x%0X", rc));
	return rc;
}

int32_t daVinci2D_RenderAnimation(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, int32_t height, void *buffer_direct_image, int32_t mode )
{
    int32_t rc          =   ERR_DAVINCI_FAILED;
    void *scanline_ptr = NULL;
    uint32_t bytesPerPixel = 0;
    int32_t top = 0;
    uint8_t *buffer = (uint8_t *)buffer_direct_image;
    DBG((CVR_API, MOD_DV3, "ENTRY"));
    rc = daVinci2D_LockCanvas(canvas);


    if(!rc)
    {
        bytesPerPixel = canvas->driver->pfBytesPerPixel();
        for(top = 0; top < height && (( y + top ) < (canvas->driverData->height - 1 - 4)); top++)
        {
            /*  Get the scanline pointer of the canvas,
                convert the ARGB buffer data to 8bit, if necessary and
                write the (converted) row-data to the scanline                   */
            scanline_ptr = NULL;
            rc = canvas->driver->pfGetPointer(canvas, x, y+top, &scanline_ptr, canvas);
            if(!rc)
            {
                switch(bytesPerPixel)
                {

                    case 1: /* 1 byte per pixel, ie. Palette mode */
                    {
                        uint8_t *l_buf= scanline_ptr;
                        uint32_t  *inp_buffer = (uint32_t  *)buffer;
                        int i = 0;

                        for(i = 0; i< width ; i++)
                        {
                            /* Convert 32bit row-data to driver colour and then
                                write the converted data to the scanline        */
                            *l_buf++ = (uint8_t)canvas->driver->pfToDriverColor(canvas,*inp_buffer++);
                        }
                    }
                    break;

                    case 4: /* Four bytes per pixel, works only for ARGB_8888 */
                        memcpy(scanline_ptr, buffer, width*4);
                        break;

                    case 2: /* Two bytes per pixel ie., ARGB_1555, ARGB_0565 or ARGB_4444*/
                    {
                        uint16_t *l_buf= scanline_ptr;
                        uint32_t  *inp_buffer = (uint32_t  *)buffer;
                        int i = 0;

                        for(i = 0; i< width ; i++)
                        {
                            /* Convert 32bit row-data to driver colour and then
                                write the converted data to the scanline        */
                            *l_buf++ = (uint16_t)canvas->driver->pfToDriverColor(canvas,*inp_buffer++);
                        }
                    }
                    break;
                } /* switch(g_OSDFORMAT) */
                canvas->driver->pfReleasePointer(canvas);
            }
            buffer+= 4*width;

        }
        /*Destination canvas rectangle updated.*/
        canvas->driverData->dirtyRect.x = canvas->originX + x + canvas->driverData->x;
        canvas->driverData->dirtyRect.y = canvas->originY + y + canvas->driverData->y;
        canvas->driverData->dirtyRect.width = width;
        canvas->driverData->dirtyRect.height = height;
        daVinci2D_UnlockCanvas(canvas);
    }
    DBG((CVR_API, MOD_DV3, "EXIT with - status:0x%0X", rc));
	return rc;
}

#ifdef GIF_ROW_ACCESS_TO_SURFACE_ENABLED
/*************************************************************
 * Function    : daVinci2D_ReadRow
 *
 * Description : Read one row of pixels from the canvas and converts
 *               all the pixels to 8BPP.
 *              This function is used by AnimatedGIF
 *
 * @Param      canvas - Pointer to the canvas from which to be read row-data
 * @param      x - x-co-ordinate of the source-canvas row
 *             y - y-co-ordinate of the source-canvas row
 *             buffer - (Output) pointer to the buffer where to store the 8BPP data that
 *             is generated from the data read
 *             num_pixels - number of pixels to be read from the pixel (x,y)
 *
 * @return     An API status code.
 *
 *************************************************************/
int32_t daVinci2D_ReadRow(DavinciCanvas *canvas, int32_t x, int32_t y,
                       void *buffer, int32_t num_pixels)
{
    int32_t rc          =   ERR_DAVINCI_FAILED;
    void *scanline_ptr = NULL;
    uint32_t bytesPerPixel = 0;
    DBG((CVR_API, MOD_DV3, "daVinci2D_ReadRow"));

    rc = daVinci2D_LockCanvas(canvas);

    if(ERR_DAVINCI_OK == rc)
    {
        /*  Get the scanline pointer of the canvas,
            convert the rowdata into 8BPP palette data and
            dump the data to buffer
        */
        rc = canvas->driver->pfGetPointer(canvas, x, y, &scanline_ptr, canvas);
        bytesPerPixel = canvas->driver->pfBytesPerPixel();
        if (rc == ERR_DAVINCI_OK)
        {
            switch(bytesPerPixel)
            {
                case 1: /* 1 byte per pixel, ie. Palette mode */
                    {
                        uint8_t *l_buf= scanline_ptr;
                        uint32_t  *line_read_32bpp = buffer;
                        int i = 0;

                        for(i = 0; i< num_pixels ; i++)
                        {
                            /* Convert palette indices (8BPP) to ARGB 32bit values */
                            *line_read_32bpp++ = (uint32_t)canvas->driver->pfToARGBColor(canvas, *l_buf++);
                        }
                    }
                    break;

                case 4: /* 4 bytes per pixel (assuming ARGB_8888 ) */

                    memcpy(buffer, scanline_ptr, num_pixels*4);
                    break;

                case 2: /* 2 bytes per pixel */
                    {
                        uint16_t *l_buf= scanline_ptr;
                        uint32_t  *line_read_32bpp = buffer;
                        int i = 0;
                        for(i = 0; i< num_pixels ; i++)
                        {
                            *line_read_32bpp++ = (uint32_t)canvas->driver->pfToARGBColor(canvas, *l_buf++);
                        }
                    }
                    break;
            }
            canvas->driver->pfReleasePointer(canvas);
        }
        daVinci2D_UnlockCanvas(canvas);
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_ReadRow - status:0x%0X", rc));
	return rc;
}
#endif

/*************************************************************
 * Function    : daVinci2D_DrawRow
 *
 * Description : Converts the given 8BPP pixel buffer to the native OSDFormat
 *              and write it to the canvas at the given (x,y) co-ordinates.
 *              This function is used by AnimatedGIF
 *
 * @Param      canvas - Pointer to the canvas to which data to be written
 * @param      x - x-co-ordinate of the destination-canvas row
 *             y - y-co-ordinate of the destination-canvas row
 *             buffer - (Input) pointer to the buffer that carries 8BPP row-data
 *             num_pixels - number of pixels to be written
 *             from the pixel (x,y)
 *
 * @return     An API status code.
 *
 *************************************************************/
int32_t daVinci2D_DrawRow(DavinciCanvas *canvas, int32_t x, int32_t y, int32_t width, uint8_t *buffer, int32_t mode )
{
    int32_t rc          =   ERR_DAVINCI_FAILED;
    void *scanline_ptr = NULL;
    uint32_t bytesPerPixel = 0;

    DBG((CVR_API, MOD_DV3, "daVinci2D_DrawRow"));
    rc = daVinci2D_LockCanvas(canvas);

    if(!rc)
    {
        /*  Get the scanline pointer of the canvas,
            convert the ARGB buffer data to 8bit, if necessary and
            write the (converted) row-data to the scanline                   */
        rc = canvas->driver->pfGetPointer(canvas, x, y, &scanline_ptr, canvas);
        bytesPerPixel = canvas->driver->pfBytesPerPixel();
        if(!rc)
        {
            switch(bytesPerPixel)
            {

                case 1: /* 1 byte per pixel, ie. Palette mode */
                {
                    uint8_t *l_buf= scanline_ptr;
                    uint32_t  *inp_buffer = (uint32_t  *)buffer;
                    int i = 0;

                    for(i = 0; i< width ; i++)
                    {
                        /* Convert 32bit row-data to driver colour and then
                            write the converted data to the scanline        */
                        *l_buf++ = (uint8_t)canvas->driver->pfToDriverColor(canvas,*inp_buffer++);
                    }
                }
                break;

                case 4: /* Four bytes per pixel, works only for ARGB_8888 */
                    memcpy(scanline_ptr, buffer, width*4);
                    break;

                case 2: /* Two bytes per pixel ie., ARGB_1555, ARGB_0565 or ARGB_4444*/
                {
                    uint16_t *l_buf= scanline_ptr;
                    uint32_t  *inp_buffer = (uint32_t  *)buffer;
                    int i = 0;

                    for(i = 0; i< width ; i++)
                    {
                        /* Convert 32bit row-data to driver colour and then
                            write the converted data to the scanline        */
                        *l_buf++ = (uint16_t)canvas->driver->pfToDriverColor(canvas,*inp_buffer++);
                    }
                }
                break;
            } /* switch(g_OSDFORMAT) */
            canvas->driver->pfReleasePointer(canvas);
        }
        /*Destination canvas rectangle updated.*/
        /*CQ 278759: DBS FIX for Scale and Blit*/
        canvas->driverData->dirtyRect.x = canvas->originX + x + canvas->driverData->x;
        canvas->driverData->dirtyRect.y = canvas->originY + y + canvas->driverData->y;
        canvas->driverData->dirtyRect.width = width;
        canvas->driverData->dirtyRect.height = 1;
        daVinci2D_UnlockCanvas(canvas);
    }
    DBG((CVR_API, MOD_DV3, "daVinci2D_DrawRow - status:0x%0X", rc));
	return rc;
}

/*************************************************************
 * Function    : daVinci2d_GetCanvasDriverName
 *
 * Description : Get the name of the driver used by the canvas
 *
 * @Param      pcanvas - Pointer to the canvas to which data to be written
 * @param      driverName - Name of the driver to be returned
 *
 * @return     An API status code.
 *
 *************************************************************/
int32_t daVinci2d_GetCanvasDriverName(DavinciCanvas *pcanvas, uint8_t **driverName)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_API, MOD_DV3, "daVinci2d_GetCanvasDriverName"));

    rc = daVinci2D_LockCanvas(pcanvas);
    if(rc == ERR_DAVINCI_OK)
    {
        if(driverName != NULL)
        {
            *driverName = (uint8_t *)pcanvas->driver->ansiName;
            rc = ERR_DAVINCI_OK;
        }
        /* Source canvas rectangle width is invalidated here to avoid unnecessary ONSCREEN refresh. During unlock of the canvas the dirty rectangle is set; but just because the Source is OnScreen, we should not be dirtying the visible screen. */
        pcanvas->driverData->dirtyRect.width = 0;
        daVinci2D_UnlockCanvas(pcanvas);
    }
    DBG((CVR_API, MOD_DV3, "daVinci2d_GetCanvasDriverName - status:0x%0X", rc));
	return rc;
}

static int32_t CanvasLockRequired(DavinciCanvas *source , DavinciCanvas *dest)
{

    /* If both are on screen canvas
       Do not lock the source , since already Dest has acquired Refresh Lock
       If source attempts to acquire the same leads to dead lock
       Refresh lock is acquired during On-screen operation to enusre that
       Refresh Task do not refersh the contents to primary screen thereby avoiding Flickering
       */
    if (
          ( (dest->driver->type == DRIVER_TYPE_ONSCREEN)&&
            ( source->driver->type == DRIVER_TYPE_ONSCREEN)
          )
       )
       {
           return FALSE ;
       }
    /* Currently if both source and dest canvas are off-screen
       source is allowed to lock , since there is no specific reason to avoid lock
       this has to be revisited if we get some specific reason to avoid */

    /* Source canvas is required to be locked , since both canvas are different */
    if (
          ( (dest->driver == source->driver) && (dest->driver->type == DRIVER_TYPE_DYNAMIC_SURFACE)&&
            (source->driver->type == DRIVER_TYPE_DYNAMIC_SURFACE)
          )
       )
        {
            return FALSE;
        }
    return TRUE ;
}
    /************************************************************************************************************************************
 *                                                                                                                                  *
 *                                                                                                                                  *
 *  Function Name : daVinci2D_GetSurfaceMemory                                                                                      *
 *                                                                                                                                  *
 *  Description   : API to get the surface memory pointer for the input canvas passed                                               *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the canvas whose memory poiter is requested                                                             *
 *                  2> out  the memory associated with the input canvas                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 *  Disclaimer:If application is using this API to get the surface memory. Internally this API locks the memory and give the        *
 *  associated pointer to application. If the canvas is onscreen, it is the responsibility of application to release memory  by     *
 *  calling daVinci2D_ReleaseSurfaceMemory  and update the onscreen content to primary  by calling daVinci2D_UpdateSurface          *
 *  as refresh task is blocked due to locking of onscreen canvas.                                                                   *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci2D_GetSurfaceMemory(DavinciCanvas *pCanvas, uint8_t **pSurfaceMem)
{
    uint32_t rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci2D_GetSurfaceMemory"));

    if((pCanvas != NULL) && (pCanvas->driver->pfGetPointer != NULL))
    {
        rc = daVinci2D_LockCanvas(pCanvas);
        if((rc == ERR_DAVINCI_OK) && (pSurfaceMem != NULL))
        {
            rc = pCanvas->driver->pfGetPointer(pCanvas, 0, 0, (void**)pSurfaceMem, pCanvas);
            if(rc == ERR_DAVINCI_OK)
                rc = pCanvas->driver->pfReleasePointer(pCanvas);
        }
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_GetSurfaceMemory - status:0x%0X", rc));
	return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci2D_ReleaseSurfaceMemory                                                                                  *
 *                                                                                                                                  *
 *  Description   : API to unlock the canvas  that was locked by daVinci2D_GetSurfaceMemory                                         *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the surface whose pixel format needs to be changed                                                      *
 *                  2> in   the  pixel format to be set                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/
int32_t daVinci2D_ReleaseSurfaceMemory(DavinciCanvas *pCanvas)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_API, MOD_DV3, "daVinci2D_ReleaseSurfaceMemory"));

    if(pCanvas != NULL)
    {
        rc = daVinci2D_UnlockCanvas(pCanvas);
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_ReleaseSurfaceMemory - status:0x%0X", rc));
	return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci2D_UpdateSurface                                                                                         *
 *                                                                                                                                  *
 *  Description   : API to flush the contents of the canvas to the display device.                                                  *
 *                  The updation is applicable only for OnScreen surface.                                                           *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the onscreen or offscreen canvas                                                                        *
 *                  2> in   x,y,w,h the area parameter to be updated                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/
int32_t daVinci2D_UpdateSurface(DavinciCanvas *pCanvas, int32_t x, int32_t y, int32_t w, int32_t h)
{
    DavinciRect rect;
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_API, MOD_DV3, "daVinci2D_UpdateSurface"));

    if((pCanvas != NULL) && (pCanvas->driverData->implementationData != NULL))
    {
       if(clipRect(pCanvas, &x, &y, &w, &h))
       {
            rect.x = (uint16_t) x;
            rect.y = (uint16_t) y;
            rect.width  = (uint16_t) w;
            rect.height = (uint16_t) h;
            CDI_Update_DirtyRect(rect);
            CDISurface_generic_updated(pCanvas->driverData->implementationData);
            rc = ERR_DAVINCI_OK;
       }
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_UpdateSurface - status:0x%0X", rc));
	return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci2d_SetPixelFormat                                                                                        *
 *                                                                                                                                  *
 *  Description   : This function is to support pixel format on CDI platform with latest drivers.                                   *
 *                  The supported pixel formats are                                                                                 *
 *                  PIXEL_FORMAT_ARGB_8888_PACKED_PREMULT   (0x00004000U)                                                           *
 *                  PIXEL_FORMAT_ARGB_8888_PACKED           (0x00000002U)                                                           *
 *                  The  above defines are present in Graphics.h in cdi/include.                                                    *
 *                                                                                                                                  *
 *  Parameters    :                                                                                                                 *
 *                  1> in   the surface whose pixel format needs to be changed                                                      *
 *                  2> in   the  pixel format to be set                                                                             *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/


int32_t daVinci2d_SetPixelFormat(uint8_t *driverType, uint32_t  pixelFormat )
{
     int32_t rc = ERR_DAVINCI_FAILED;
     DBG((CVR_API, MOD_DV3, "daVinci2d_SetPixelFormat"));

     if (driverType != NULL)
     {
        rc = CDI_SetPixelFormat(driverType,  pixelFormat );
     }

     DBG((CVR_API, MOD_DV3, "daVinci2d_SetPixelFormat - status:0x%0X", rc));
	 return rc;
}

int32_t daVinci2D_CreateFontEx( FONT_NAME_LIST *fontNames, uint32_t fontStyle,
                                             uint32_t pointSize, uint8_t charSet, DavinciFont **returnResult )

{
    int32_t rc  =   ERR_DAVINCI_BADPARAM;
    int8_t fontMatchScore =0,bestFontMatchScore = 0;
    uint16_t emptyFam[1] = { 0 };
    uint16_t *tempName = NULL;
    uint16_t *bestName = NULL;
    GlyphEncoding           encoding = NO_GLYPH;
    GlyphEncoding           bestFontEncoding = NO_GLYPH;
    FontTag                 nativeFont = INVALID_FONT_TAG;
    FontTag                 bestNativeFont = INVALID_FONT_TAG;
    DBG((CVR_API, MOD_DV3, "daVinci2D_CreateFontEx"));
    if (fontNames == NULL)
    {
      rc = daVinciFM_getFontReferenceEx(  tempName, emptyFam, pointSize,
                                         &nativeFont, &encoding, &fontMatchScore, charSet, fontStyle );
      bestFontEncoding = encoding;
      bestNativeFont = nativeFont;
    }
    else
    {
        while(fontNames != NULL)
        {
            tempName  =   daVinciHEAP_copyUnicodeString((uint16_t *)fontNames->name);
            rc = daVinciFM_getFontReferenceEx(tempName, emptyFam, pointSize,
                                                &nativeFont, &encoding, &fontMatchScore, charSet, fontStyle );

            if(bestFontMatchScore == 0 || bestFontMatchScore < fontMatchScore)
            {
                bestFontMatchScore = fontMatchScore;
                bestFontEncoding = encoding;
                bestNativeFont = nativeFont;
                bestName = tempName;
            }
            fontNames = fontNames->next;

        }

    }

    if ( (pointSize > 0) && (returnResult != NULL))
    {
        *returnResult = (DavinciFont *)daVinciHEAP_allocate(sizeof(DavinciFont), DAVINCI_HEAP_USER_STRUCT_FONT);
        if (*returnResult == NULL )
        {
            rc = ERR_DAVINCI_NOMEM;
        } else {

            (*returnResult)->previous                       =   NULL;
            (*returnResult)->next                           =   NULL;

            (*returnResult)->fontFormatProperties.pointSize = pointSize;
            (*returnResult)->fontFormatProperties.style = fontStyle;
            (*returnResult)->nativeFont                     =   bestNativeFont;
            (*returnResult)->encoding                       =   bestFontEncoding;
            (*returnResult)->fontName                       =   bestName;

            (*returnResult)->fontFormatProperties.edgeEffect.type = EFFECT_NONE;
            (*returnResult)->fontFormatProperties.edgeEffect.boarderColor1 = 0;
            (*returnResult)->fontFormatProperties.edgeEffect.boarderColor2 = 0;
            (*returnResult)->fontFormatProperties.edgeEffect.boarderThickness_x = (*returnResult)->fontFormatProperties.edgeEffect.boarderThickness_y = 0;

             /* link to global list */

            (*returnResult)->previous   =   NULL;
            (*returnResult)->next       =   font_list;
            (*returnResult)->scriptList.listSize = 0;
            (*returnResult)->scriptList.scriptIDList = NULL;
            if (font_list != NULL)
            {
                font_list ->previous = (*returnResult);
            }
            font_list = (*returnResult);

            fillInFontMetrics(*returnResult, pointSize);
        }
        rc = ERR_DAVINCI_OK;
    }
    else
    {
        rc = ERR_DAVINCI_BADPARAM;
        DBG((CVR_ERR, MOD_DV3, "daVinci2D_CreateFontEx Failed due to pointSize < 0) or (returnResult == NULL)"));
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_CreateFontEx - status:0x%0X", rc));
	return rc;
}
static int32_t createExactMatchFont(FontData *fontData)
{
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    FontTag nativeFont = INVALID_FONT_TAG;
    uint16_t *fontName = NULL;
    GlyphEncoding encoding = NO_GLYPH;
    DavinciFont *davinciFont = NULL;

    DBG((CVR_API, MOD_FON,"createExactMatchFont- Enter \n"));
    *(fontData->returnResult) = NULL;
    errorCode = daVinciFM_getExactMatchFontReference(fontData, &nativeFont, &encoding,&fontName);
    if ( errorCode == ERR_DAVINCI_OK)
    {
        davinciFont = (DavinciFont *)daVinciHEAP_allocate(sizeof(DavinciFont), DAVINCI_HEAP_USER_STRUCT_FONT);
        if ( davinciFont != NULL)
        {

            davinciFont->previous                       =   NULL;
            davinciFont->next                           =   NULL;

            davinciFont->fontFormatProperties.pointSize =   fontData->pointSize;
            davinciFont->fontFormatProperties.style =   fontData->fontStyle;
            davinciFont->nativeFont                     =   nativeFont;
            davinciFont->encoding                       =   encoding;
            davinciFont->fontName                       =   fontName;

             /* link to global list */

            davinciFont->previous   =   NULL;
            davinciFont->next       =   font_list;
            davinciFont->scriptList.listSize = 0;
            davinciFont->scriptList.scriptIDList = NULL;
            if (font_list != NULL)
            {
                font_list ->previous = davinciFont;
            }
            font_list = davinciFont;

            fillInFontMetrics(davinciFont, fontData->pointSize);
            *(fontData->returnResult) = davinciFont;
        }
        else
        {
            errorCode = ERR_DAVINCI_NOMEM;
            DBG((CVR_ERR, MOD_FON," createExactMatchFont- Mem allocation for davinciFont failed \n"));
        }
    }
    DBG((CVR_API, MOD_FON,"createExactMatchFont- Exit errorCode =%x \n",errorCode));
    return errorCode;
}

int32_t daVinci2D_CreateFontV1(FontData * fontData)
{
    int32_t rc  =   ERR_DAVINCI_BADPARAM;

    DBG((CVR_API, MOD_FON,"daVinci2D_CreateFontV1 Enter fontData->matchCriteria = %x \n",fontData->matchCriteria));
    if(fontData->matchCriteria == FONT_MATCH_EXACT)
    {
        rc = createExactMatchFont(fontData);
    }
    else
    {
        rc = daVinci2D_CreateFontEx( fontData->fontNames, fontData->fontStyle,fontData->pointSize,
        fontData->charSet, fontData->returnResult);
    }
    DBG((CVR_API, MOD_FON,"daVinci2D_CreateFontV1 Exit rc = %x \n",rc));
    return rc;
}
static int32_t validateCopyPixelParams(DavinciBlitParam *src, DavinciBlitParam *dst)
{
    int32_t rc = ERR_DAVINCI_OK;
    if((src == NULL) || (dst == NULL))
    {
        DBG((CVR_ERR, MOD_DV3, "Input params are NULL src =%x dest =%x \n",src,dst));
        return ERR_DAVINCI_BADPARAM;
    }
    if((src->width == 0) || (src->height == 0))
    {
        DBG((CVR_ERR, MOD_DV3, "Src Buffer Width or Height is Zero width = %d height = %d \n",src->width,src->height));
        return ERR_DAVINCI_BADPARAM;
    }
    if((dst->width == 0) || (dst->height == 0))
    {
        DBG((CVR_ERR, MOD_DV3, "Dst Buffer Width or Height is Zero width = %d height = %d \n",dst->width,dst->height));
        return ERR_DAVINCI_BADPARAM;
    }
    if((src->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP) || (src->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM))
    {
        if(src->memory_buffer.bitmap->buffer == NULL)
        {
            DBG((CVR_ERR, MOD_DV3, "Src Buffer is NULL \n"));
            rc = ERR_DAVINCI_BADPARAM;
        }
        if((src->x + src->width) > src->memory_buffer.bitmap->width)
        {
            DBG((CVR_ERR, MOD_DV3, "Src width is more than Buffer width x = %d w =%d BufferWidth =%d \n",src->x,src->width,src->memory_buffer.bitmap->width));
            rc = ERR_DAVINCI_BADPARAM;
        }
        if((src->y + src->height) > src->memory_buffer.bitmap->height )
        {
            DBG((CVR_ERR, MOD_DV3, "Src height is more than Buffer height y = %d h =%d BufferHeight =%d \n",src->y,src->height,src->memory_buffer.bitmap->height));
            rc = ERR_DAVINCI_BADPARAM;
        }
    }
    else /* Src type is canvas */
    {
        if(src->memory_buffer.canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            if((src->x + src->width) > src->memory_buffer.canvas->driverData->width)
            {
                DBG((CVR_ERR, MOD_DV3, "Src width is more than canvas width x = %d w =%d srcCanvasWidth =%d \n",src->x,src->width,src->memory_buffer.canvas->driverData->width));
                rc = ERR_DAVINCI_BADPARAM;
            }
            if((src->y + src->height) > src->memory_buffer.canvas->driverData->height )
            {
                DBG((CVR_ERR, MOD_DV3, "Src height is more than canvas height y = %d h =%d srcCanvasHeight =%d \n",src->y,src->height,src->memory_buffer.canvas->driverData->height));
                rc = ERR_DAVINCI_BADPARAM;
            }
        }
        else
        {
            if((src->x + src->width) > ((CDISurface*)(src->memory_buffer.canvas->driverData->implementationData))->pixWidth)
            {
                DBG((CVR_ERR, MOD_DV3, "Src width is more than canvas width x = %d w =%d srcCanvasWidth =%d \n",src->x,src->width,((CDISurface*)(src->memory_buffer.canvas->driverData->implementationData))->pixWidth));
                rc = ERR_DAVINCI_BADPARAM;
            }
            if((src->y + src->height) > ((CDISurface*)(src->memory_buffer.canvas->driverData->implementationData))->pixHeight)
            {
                DBG((CVR_ERR, MOD_DV3, "Src height is more than canvas height y = %d h =%d srcCanvasHeight =%d \n",src->y,src->height,((CDISurface*)(src->memory_buffer.canvas->driverData->implementationData))->pixHeight));
                rc = ERR_DAVINCI_BADPARAM;
            }
        }
    }
    if(dst->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP)
    {
        if(dst->memory_buffer.bitmap->buffer == NULL)
        {
            DBG((CVR_ERR, MOD_DV3, "Dst Buffer is NULL \n"));
            rc = ERR_DAVINCI_BADPARAM;
        }
        if((dst->x + dst->width) > dst->memory_buffer.bitmap->width)
        {
            DBG((CVR_ERR, MOD_DV3, "Dst width is more than Buffer width x = %d w =%d BufferWidth =%d \n",dst->x,dst->width,dst->memory_buffer.bitmap->width));
            rc = ERR_DAVINCI_BADPARAM;
        }
        if((dst->y + dst->height) > dst->memory_buffer.bitmap->height)
        {
            DBG((CVR_ERR, MOD_DV3, "Dst height is more than Buffer height y = %d h =%d BufferHeight =%d \n",dst->y,dst->height,dst->memory_buffer.bitmap->height));
            rc = ERR_DAVINCI_BADPARAM;
        }
    }
    else
    {
        if(dst->memory_buffer.canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        {
            if((dst->x + dst->width) > dst->memory_buffer.canvas->driverData->width)
            {
                DBG((CVR_ERR, MOD_DV3, "Dst width is more than canvas width x = %d w =%d BufferWidth =%d \n",dst->x,dst->width,dst->memory_buffer.canvas->driverData->width));
                rc = ERR_DAVINCI_BADPARAM;
            }
            if((dst->y + dst->height) > dst->memory_buffer.canvas->driverData->height )
            {
                DBG((CVR_ERR, MOD_DV3, "dst height is more than canvas height y = %d h =%d BufferHeight =%d \n",dst->y,dst->height,dst->memory_buffer.canvas->driverData->height));
                rc = ERR_DAVINCI_BADPARAM;
            }
        }
        else
        {
            if((dst->x + dst->width) > ((CDISurface*)(dst->memory_buffer.canvas->driverData->implementationData))->pixWidth)
            {
                DBG((CVR_ERR, MOD_DV3, "Dst width is more than canvas width x = %d w =%d BufferWidth =%d \n",dst->x,dst->width,((CDISurface*)(dst->memory_buffer.canvas->driverData->implementationData))->pixWidth));
                rc = ERR_DAVINCI_BADPARAM;
            }
            if((dst->y + dst->height) > ((CDISurface*)(dst->memory_buffer.canvas->driverData->implementationData))->pixHeight)
            {
                DBG((CVR_ERR, MOD_DV3, "Dst height is more than canvas height y = %d h =%d BufferHeight =%d \n",dst->y,dst->height,((CDISurface*)(dst->memory_buffer.canvas->driverData->implementationData))->pixHeight));
                rc = ERR_DAVINCI_BADPARAM;
            }
        }
    }
    return rc;
}

static void mapAppBlitModeToDaVinci(DavinciBlitParam *dst)
{
    uint16_t bytesPerPixel= 0;

    switch (dst->blitMode)
    {
        case BLITMODE_IGNORE_TRANSPERENT:
            dst->blitMode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
            break;

        case BLITMODE_NO_TRANSPARENT:
            dst->blitMode = WRITEIMAGELINEMODE_COPY;
            break;

        case BLITMODE_TRANSPARENT_BLEND:
        {
            if (dst->buffer_type == DAVINCI_BUFFER_TYPE_CANVAS)
                bytesPerPixel = dst->memory_buffer.canvas->driver->pfBytesPerPixel();
            else if (dst->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP)
                bytesPerPixel = dst->memory_buffer.bitmap->bytes_per_pixel;

            if(bytesPerPixel != 1)
                dst->blitMode = WRITEIMAGELINEMODE_TRANSP_BLEND;
            else
                dst->blitMode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
            break;
        }
        default:
            dst->blitMode = WRITEIMAGELINEMODE_COPY_NON_TRANSP;
            break;
    }
}

static int32_t softwareResize(DavinciBlitParam *src, DavinciBlitParam *dst)
{
    uint8_t *scaledData = NULL;
    int32_t direction   = 1;
    int32_t fracSY      = 0;
    int scaledDataSize  = 0;
    uint16_t bytesPerPixel = 0;
    LONG y = 0;
    int32_t rc = ERR_DAVINCI_FAILED;

    DBG((CVR_API, MOD_DV3, "ENTER"));

    daVinciHEAP_getScratchSpace((void**)&scaledData, &scaledDataSize);

    if (dst->height != 1)
    {
         fracSY = ((src->height - 1) << 16) / (dst->height - 1);
    }

    if ((src->memory_buffer.canvas->driver == dst->memory_buffer.canvas->driver) && (src->y < dst->y) && (src == dst))
    {
        src->y = src->y + src->height - 1;
        dst->y = dst->y + dst->height - 1;
        direction=-1;
        fracSY*=-1;
    }

    y = (src->y)<<16;

    switch (dst->buffer_type)
    {
        case DAVINCI_BUFFER_TYPE_CANVAS:
        {
            bytesPerPixel = dst->memory_buffer.canvas->driver->pfBytesPerPixel();
            switch(src->buffer_type)
            {
                case DAVINCI_BUFFER_TYPE_BITMAP:
                case DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM:
                while(dst->height > 0)
                {
                    uint8_t *sourceData = NULL;
                    sourceData =(uint8_t*)src->memory_buffer.bitmap->buffer;
#ifdef ENABLE_LP64_SUPPORT
                    sourceData += ((((y)>>16) * src->memory_buffer.bitmap->width * bytesPerPixel)+ ((int32_t)(src->x * (uint16_t)bytesPerPixel)));
#else
                    sourceData += ((((y)>>16) * src->memory_buffer.bitmap->width * bytesPerPixel)+ (src->x * bytesPerPixel));
#endif

                    if (dst->width == src->width)
                    {
                        rc = dst->memory_buffer.canvas->driver->pfWriteImageLine(
                             dst->memory_buffer.canvas, dst->x, dst->y,
                             dst->width, sourceData, dst->blitParam, dst->blitMode);
                    }
                    else
                    {
                        scale_blit_data(sourceData, src->width, (uint8_t*)scaledData,
                                        dst->width, bytesPerPixel);
                        rc = dst->memory_buffer.canvas->driver->pfWriteImageLine(
                             dst->memory_buffer.canvas, (uint32_t)dst->x,
                             (uint32_t)dst->y,(uint32_t)dst->width, scaledData,
                             dst->blitParam, dst->blitMode);

                        if(rc != ERR_DAVINCI_OK) /* If both src and dst are canvas, we use blit */
                        {
                           DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels in Writeline  failed for source to destination copy "));
                           break;
                        }
                    }

                    (dst->height)--;
                    y+=fracSY;
                    dst->y+=direction;
                }

                break;

                default:
                break;
             }
        }
        break;

        case DAVINCI_BUFFER_TYPE_BITMAP:
        case DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM:
            return ERR_DAVINCI_NOT_SUPPORTED;

        default:
        break;
    }

    DBG((CVR_ERR, MOD_DV3, "Exit status rc = 0x%0X",rc));
    return rc;
}


/*******************************************************************************
 *                                                                                                                                       *
 *  Function Name : daVinci2D_CopyPixels                                                                            *
 *                                                                                                                                       *
 *  Description   : This function is to provide a generic  copy between Bitmap and Canvases       *
 *                                                                                                                                       *
 *                                                                                                                                       *
 *  Parameters    : 1> in   the Source Structure to Read                                                          *
 *                  2> in   the Destination Structure to write                                                           *
 *                  The structure is defined as                                                                               *
 *                                                                                                                                       *
 *                   typedef struct davinci_blit_param                                                                    *
 *                   {                                                                                                                  *
 *                       SHORT                       x;      Note-x,y,width,height represents the area to be *
 *                                                                 used for update                                               *
 *                       SHORT                       y;                                                                            *
 *                       USHORT                      width;                                                                     *
 *                       USHORT                      height;                                                                    *
 *                       DavinciBufferType           buffer_type;                                                         *
 *                       DavinciMemoryBuffer         memory_buffer;                                                 *
 *                   }DavinciBlitParam;                                                                                         *
 *  Assumption    : The Copy Area width and height should be within srcbounds. The copy area  *
 *                         is same for both source and destination                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/

int32_t daVinci2D_CopyPixels(DavinciBlitParam *src, DavinciBlitParam *dst)
{
    uint16_t bytesPerPixel= 0;
    uint16_t  i=0;
    uint8_t *srcAddress = NULL , *dstAddress = NULL, *srcAddress_start = NULL, *dstAddress_start = NULL;
    int32_t rc = ERR_DAVINCI_FAILED;
    DavinciRect bufferSrcArea = {0}, bufferDstArea = {0};
    writeLineFn writeFn = NULL;
    uint32_t  osdformat = 0;
    uint32_t useHwBlitter = TRUE;
    BOOLEAN isResizeRequired = FALSE;

    rc = validateCopyPixelParams(src, dst);
    if( rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3, "daVinci2D_CopyPixels :: Invalid Input Params Exit status rc = 0x%0X",rc));
        return rc;
    }

    switch (dst->buffer_type)
    {
        case DAVINCI_BUFFER_TYPE_CANVAS:
            if (src->buffer_type == DAVINCI_BUFFER_TYPE_CANVAS)
            {
                /*Use the direct blit function as Src and Dst both are canvas*/
                DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels :: Src and Destination both are canvas calling direct blit function"));
                rc = daVinci2D_Blit(dst->memory_buffer.canvas, dst->x, dst->y,
                          (dst->x + dst->width - 1) ,(dst->y + dst->height - 1),
                           src->memory_buffer.canvas, src->x, src->y,
                          (src->x + src->width - 1), (src->y + src->height - 1),
                           dst->blitParam,  dst->blitMode);
                if (rc != ERR_DAVINCI_OK)
                {
                    DBG((CVR_API, MOD_DV3, "daVinci2D_CopyPixels canvas to canvas blit failed Exit with status 0x%0X",rc));
                    return rc;
                }
            }
            else if (src->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM)
            {
                mapAppBlitModeToDaVinci(dst);

                useHwBlitter = GenUtil_CheckBlitterThreshold(
                               dst->memory_buffer.canvas, dst->blitMode,
                               dst->width, dst->height);
                if(useHwBlitter == TRUE)
                {
                    useHwBlitter = genutil_isOperationSupported(dst->blitMode);
                    isResizeRequired = ((src->width == dst->width ) && (src->height == dst->height )) ? FALSE : TRUE;

                }
                if((useHwBlitter == TRUE) && (isResizeRequired == TRUE))
                {
                   useHwBlitter = genutil_isScalingSupported(dst->blitMode);
                }

                GRAPHICS_PERFORMANCE_REPORT_SET_BLITTER_USAGE(useHwBlitter);
                if(useHwBlitter)
                {
                    DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels :: Threshold is within limits going for a hardware Blitter"));
                    rc = daVinci2D_LockCanvas(dst->memory_buffer.canvas);
                    if(rc == ERR_DAVINCI_OK)
                    {
                        rc = DAL_BlitBuffer(src, dst);
                        /* Update the dirty rect */
                        dst->memory_buffer.canvas->driverData->dirtyRect.x = dst->x + dst->memory_buffer.canvas->driverData->x;
                        dst->memory_buffer.canvas->driverData->dirtyRect.y = dst->y + dst->memory_buffer.canvas->driverData->y;
                        dst->memory_buffer.canvas->driverData->dirtyRect.width = dst->width;
                        dst->memory_buffer.canvas->driverData->dirtyRect.height = dst->height ;
                        DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels o/p :: x =%d y =%d w =%d h =%d",dst->memory_buffer.canvas->driverData->dirtyRect.x , dst->memory_buffer.canvas->driverData->dirtyRect.y ,dst->memory_buffer.canvas->driverData->dirtyRect.width , dst->memory_buffer.canvas->driverData->dirtyRect.height));
                        daVinci2D_UnlockCanvas(dst->memory_buffer.canvas);
                    }
                    return rc;
                }

                DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels :: GOING FOR A S/W BLIT" ));
                useHwBlitter = FALSE;
            }

            if ((src->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP) || (useHwBlitter == FALSE))
            {
                rc = daVinci2D_LockCanvas(dst->memory_buffer.canvas);
                if(rc == ERR_DAVINCI_OK)
                {
                    dst->memory_buffer.canvas->driver->pfGetPointer(dst->memory_buffer.canvas, dst->x, dst->y,(void**)&dstAddress_start,dst->memory_buffer.canvas);
                    if(dstAddress_start == NULL)
                    {
                        DBG((CVR_FRQ, MOD_DV3, "dst->memory_buffer.canvas->driver->pfGetPointer failed Exit with ERR_DAVINCI_FAILED"));
                        daVinci2D_UnlockCanvas(dst->memory_buffer.canvas);
                        return ERR_DAVINCI_FAILED;
                    }
                    bytesPerPixel = dst->memory_buffer.canvas->driver->pfBytesPerPixel();

                    /*Dst Canvas Area-Width & height*/
                    if(dst->memory_buffer.canvas->driver->type == DRIVER_TYPE_DYNAMIC)
                    {
                        bufferDstArea.width = dst->memory_buffer.canvas->driverData->width;
                        bufferDstArea.height = dst->memory_buffer.canvas->driverData->height;
                    }
                    else
                    {
                        bufferDstArea.width = ((CDISurface*)(dst->memory_buffer.canvas->driverData->implementationData))->pixWidth;
                        bufferDstArea.height = ((CDISurface*)(dst->memory_buffer.canvas->driverData->implementationData))->pixHeight;
                    }

                    /*Src Bitmap Area-Width & height*/
                    bufferSrcArea.width = src->memory_buffer.bitmap->width;
                    bufferSrcArea.height = src->memory_buffer.bitmap->height;

                    /*Src Bitmap starting address to read the data. */
                    srcAddress_start = (uint8_t*)src->memory_buffer.bitmap->buffer + (src->y * bufferSrcArea.width *bytesPerPixel) + src->x*bytesPerPixel;

                }
                else
                {
                    DBG((CVR_API, MOD_DV3, "daVinci2D_CopyPixels in bitmap to canvas acquiring lock for dst canvas failed Exit with ERR_DAVINCI_FAILED"));
                    return ERR_DAVINCI_FAILED;
                }

            }

            else
            {
                return ERR_DAVINCI_BADPARAM;
            }
            break;

        /* Destination is Bitmap */
        case DAVINCI_BUFFER_TYPE_BITMAP:
            /*Dst Bitmap Area-Width & height*/
            bufferDstArea.width = dst->memory_buffer.bitmap->width;
            bufferDstArea.height = dst->memory_buffer.bitmap->height;

            bytesPerPixel = dst->memory_buffer.bitmap->bytes_per_pixel;
            /*Dst Bitmap starting address to write the data.*/
            dstAddress_start = (uint8_t*)dst->memory_buffer.bitmap->buffer + (dst->y * bufferDstArea.width*bytesPerPixel) + dst->x*bytesPerPixel;

            if(src->buffer_type == DAVINCI_BUFFER_TYPE_CANVAS)
            {
                rc = daVinci2D_LockCanvas(src->memory_buffer.canvas);

                if(rc == ERR_DAVINCI_OK)
                {
                    src->memory_buffer.canvas->driver->pfGetPointer(src->memory_buffer.canvas, src->x, src->y,(void**)&srcAddress_start,src->memory_buffer.canvas);
                    if(srcAddress_start == NULL)
                    {
                         DBG((CVR_FRQ, MOD_DV3, "src->memory_buffer.canvas->driver->pfGetPointer failed"));
                         daVinci2D_UnlockCanvas(src->memory_buffer.canvas);
                         return ERR_DAVINCI_FAILED;
                    }
                    /*Src Canvas Area-Width & height*/
                    if(dst->memory_buffer.canvas->driver->type == DRIVER_TYPE_DYNAMIC)
                    {
                        bufferSrcArea.width = src->memory_buffer.canvas->driverData->width;
                        bufferSrcArea.height = src->memory_buffer.canvas->driverData->height;
                    }
                    else
                    {
                        bufferSrcArea.width = ((CDISurface*)(src->memory_buffer.canvas->driverData->implementationData))->pixWidth;
                        bufferSrcArea.height = ((CDISurface*)(src->memory_buffer.canvas->driverData->implementationData))->pixHeight;
                    }

                }
                else
                {
                    DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels in canvas to bitmap acquiring lock for src canvas failed"));
                    return ERR_DAVINCI_FAILED;
                }
            }

            else if (src->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP)
            {
                /*Src Bitmap Area-Width & height*/
                bufferSrcArea.width = src->memory_buffer.bitmap->width;
                bufferSrcArea.height = src->memory_buffer.bitmap->height;

                /*Src Bitmap starting address to read the data*/
                srcAddress_start = (uint8_t*)src->memory_buffer.bitmap->buffer + (src->y * bufferSrcArea.width*bytesPerPixel) + src->x*bytesPerPixel;
            }

            else if(src->buffer_type == DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM)
            {
                return ERR_DAVINCI_NOT_SUPPORTED;
            }

            else
            {
                return ERR_DAVINCI_BADPARAM;
            }

            break;

        /*Destination is Bitmap(from Contig Mem)*/
        case DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM:
        return ERR_DAVINCI_NOT_SUPPORTED;
            break;

        default:
            return ERR_DAVINCI_BADPARAM;
    }

    /* Get the Davinci blit mode*/
    mapAppBlitModeToDaVinci(dst);

    cdi_getosdformat( &osdformat );
    switch (bytesPerPixel)
    {
        case 4:
        {
            if(osdformat != DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
                writeFn = (writeLineFn)&swRenderAxxx32Line;
            else
                writeFn = (writeLineFn)&swRenderAxxx32PremultLine;
        }
        break;
        case 2:
        {
            if(osdformat == DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED)
                writeFn = (writeLineFn)&daVinci2D_argb1555_writeline;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
            else if(osdformat == DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED)
                writeFn = (writeLineFn)&swRenderXXXA4444Writeline;
#endif
            else if (osdformat == DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED)
                writeFn = (writeLineFn)&swRenderARGB4444ToABGR4444Writeline;
            else
                writeFn = (writeLineFn)&swRenderAxxx4444Writeline;
        }
        break;
        case 1:
            writeFn = (writeLineFn)&daVinci2D_clut8_writeline;
            break;
        default:
            rc = ERR_DAVINCI_BADPARAM;
            break;
    }

    if (rc)
        return rc;

    if((src->width != dst->width) || (src->height!= dst->height))
    {
        DBG((CVR_FRQ, MOD_DV3, " SRC and DST is not same going for a S/W resize"));
        rc = softwareResize(src, dst);
    }
    else
    {
        // Below commented line to be deleted after 6 month
        //for(i = 0; (i < dst->height && (( dst->y + i ) < bufferDstArea.height )) ; i++ )

        for(i = 0; i < dst->height; i++)
        {
            dstAddress = dstAddress_start + i*bufferDstArea.width*bytesPerPixel;
            srcAddress = srcAddress_start + i*bufferSrcArea.width*bytesPerPixel ;
            rc = writeFn((void *)dstAddress, dst->width,
                 (void *)srcAddress, dst->blitMode, dst->blitParam, 1);

            if(rc != ERR_DAVINCI_OK) /* If both src and dst are canvas, we use blit */
            {
               break;/* write line failed */
               DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels in Writeline  failed for source to destination copy "));
            }
        }
    }

    if(src->buffer_type == DAVINCI_BUFFER_TYPE_CANVAS)
    {
        src->memory_buffer.canvas->driver->pfReleasePointer(src->memory_buffer.canvas);
        daVinci2D_UnlockCanvas(src->memory_buffer.canvas);
    }
    if(dst->buffer_type == DAVINCI_BUFFER_TYPE_CANVAS)
    {
        dst->memory_buffer.canvas->driver->pfReleasePointer(dst->memory_buffer.canvas);
        dst->memory_buffer.canvas->driverData->dirtyRect.x = dst->x + dst->memory_buffer.canvas->driverData->x;
        dst->memory_buffer.canvas->driverData->dirtyRect.y = dst->y + dst->memory_buffer.canvas->driverData->y;
        dst->memory_buffer.canvas->driverData->dirtyRect.width = dst->width;
        dst->memory_buffer.canvas->driverData->dirtyRect.height = dst->height ;
        DBG((CVR_FRQ, MOD_DV3, "daVinci2D_CopyPixels o/p :: x =%d y =%d w =%d h =%d",dst->memory_buffer.canvas->driverData->dirtyRect.x , dst->memory_buffer.canvas->driverData->dirtyRect.y ,dst->memory_buffer.canvas->driverData->dirtyRect.width , dst->memory_buffer.canvas->driverData->dirtyRect.height));
        daVinci2D_UnlockCanvas(dst->memory_buffer.canvas);
    }

    DBG((CVR_ERR, MOD_DV3, "Exit status rc = 0x%0X",rc));
    return rc;
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci2D_EnableOSDOutput                                                                                     *
 *                                                                                                                                  *
 *  Description   : This API shall be used to know whether an OSD output is currently enabled.                                      *
 *  Parameters    :                                                                                                                 *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @enable(Input)    -  Possible Values are :                                                                     *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci2D_EnableOSDOutput ( int32_t osdOutput, int8_t enable )
{
    return CDIEnableOSDOutput (osdOutput, enable );
}

/************************************************************************************************************************************
 *                                                                                                                                  *
 *  Function Name : daVinci3_IsOSDOutputEnabled                                                                                     *
 *                                                                                                                                  *
 *  Description   : This API shall be used to know whether an OSD output is currently enabled.                                      *
 *  Parameters    :                                                                                                                 *
 *                  @osdOutput(Input) -  Possible Values are :                                                                      *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_SD,                                                              *
 *                                       CONFIGURE_OSD_OUTPUT_PORT_HD                                                               *
 *                  @enable(Output)    -  Possible Values are :                                                                     *
 *                                       TRUE,                                                                                      *
 *                                       FALSE.                                                                                     *
 *  Returns       : Returns appropriate Davinci Error Code                                                                          *
 *                                                                                                                                  *
 ************************************************************************************************************************************/

int32_t daVinci2D_IsOSDOutputEnabled(int32_t osdOutput, int8_t * isOSDEnabled)
{
    return CDIIsOSDOutputEnabled ( osdOutput, isOSDEnabled );
}

/************************************************************************************************************************************
 *  Function Name : daVinci2D_GetImageInfo                                                                                           *
 *                                                                                                                                  *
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
int32_t daVinci2D_GetImageInfo(uint8_t *imageData, int32_t imageDataLen, DavinciImageInfo *imageInfo)
{
    int32_t status = ERR_DAVINCI_OK;
    ImageDecoderClass *decoder_class = NULL;
    ImageDecoder *decode = NULL;

    if ((imageData == NULL) || (imageInfo == NULL))
        return ERR_DAVINCI_BADPARAM;

    imageInfo->imageType = IMAGE_TYPE_UNKNOWN;
    imageInfo->width = 0;
    imageInfo->height = 0;
    decoder_class = getImageDecoder(imageData, imageDataLen);

    if (decoder_class == NULL)
        return ERR_DAVINCI_OK; /* Unknown Image: Workaround for DUIF. TODO: Remove this once DUIF handles exceptions */

    status = decoder_class->init(imageData, imageDataLen, 0, NULL, NULL, &decode, NULL);

    if (status != ERR_DAVINCI_OK)
        return ERR_DAVINCI_IMAGE_DECODE;

    imageInfo->imageType = decoder_class->getImageType();
    status = decode->cls->getSize(decode, (int*)&(imageInfo->width), (int*)&(imageInfo->height));
    decoder_class->finalize(decode);

    if (status != ERR_DAVINCI_OK)
    {
        status = ERR_DAVINCI_IMAGE_DECODE;
    }

    return ERR_DAVINCI_OK;
}

int32_t davinci2D_NotifyOutputVideoWindowParams(int32_t x, int32_t y, int32_t width, int32_t height)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    rc = CDISetVideoWindowParameters(x, y, width, height);
    return rc;
}

int32_t davinci2D_NotifyVideoPlaneStatus(BOOLEAN enabled)
{
    CDISetVideoPlaneStatus(enabled);
    return ERR_DAVINCI_OK;
}

int32_t daVinci2D_GetCanvasSizeInBytes(DavinciCanvas *canvas)
{
    if (canvas == NULL || canvas->driver == NULL || canvas->driverData == NULL)
    {
        return ERR_DAVINCI_BADPARAM;
    }
    return (canvas->driver->pfBytesPerPixel() * canvas->driverData->width * canvas->driverData->height);
}

/*******************************************************************************
 *
 *  Function Name : daVinci2D_InitCanvasListSem()
 *  Description   : Initialises the canvas list semaphore.
 *  Parameters    : None
 *  Returns       : status code
 *
 ******************************************************************************/
int32_t daVinci2D_InitCanvasListSem(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    if (f_canvasListSem == NULL)
    {
        f_canvasListSem = OSSemCreate(1);
        if(f_canvasListSem == NULL)
        {
            rc = ERR_DAVINCI_FAILED;
        }
    }
    return rc;
}

/*******************************************************************************
 *
 *  Function Name : lockImageDecoder()
 *  Description   : Acquires the canvas list semaphore.
 *  Parameters    : timeout
 *  Returns       : status code
 *
 ************************************************\******************************/
static int32_t daVinci2D_LockCanvasList(uint16_t timeout)
{
    int32_t err = ERR_DAVINCI_OK;

    if(f_canvasListSem)
        OSSemPend(f_canvasListSem, timeout, (UBYTE *)&err);

    return err == OK? ERR_DAVINCI_OK: ERR_DAVINCI_FAILED;
}

/*******************************************************************************
 *
 *  Function Name : daVinci2D_UnLockCanvasList()
 *  Description   : Releases the canvs list semaphore.  This should be called
 *                  once updation is complete .
 *  Parameters    : None
 *  Returns       : nothing
 *
 ******************************************************************************/
static void daVinci2D_UnLockCanvasList(void)
{
    if(f_canvasListSem)
        OSSemPost(f_canvasListSem);
}


void davinci2D_SetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes)
{
    if(textAttributes->ta[UNDERLINE].styleAttributes.underline.style != 0xFFFF)
    {
    canvas->underline.style = textAttributes->ta[UNDERLINE].styleAttributes.underline.style;
    }
    if(textAttributes->ta[STRIKETHROUGH].styleAttributes.strikethrough.style != 0xFFFF)
    {
    canvas->strikethrough.style = textAttributes->ta[STRIKETHROUGH].styleAttributes.strikethrough.style;
    }
    if(textAttributes->ta[H_ALIGN].styleAttributes.hAlign != 0xFFFF)
    {
        canvas->hAlign = textAttributes->ta[H_ALIGN].styleAttributes.hAlign;
    }
    if(textAttributes->ta[V_ALIGN].styleAttributes.vAlign != 0xFFFF)
    {
        canvas->vAlign = textAttributes->ta[V_ALIGN].styleAttributes.vAlign;
    }
    if(textAttributes->ta[UNDERLINE].styleAttributes.underline.thickness!= 0xFFFF)
    {
        canvas->underline.thickness = textAttributes->ta[UNDERLINE].styleAttributes.underline.thickness;
    }
    if(textAttributes->ta[UNDERLINE].styleAttributes.underline.position!= 0xFFFF)
    {
        canvas->underline.position = textAttributes->ta[UNDERLINE].styleAttributes.underline.position;
    }
}
void davinci2D_GetTextAttributes(DavinciCanvas *canvas, TextAttributesArgs *textAttributes)
{
    if(textAttributes != NULL && canvas != NULL)
    {
        textAttributes->ta[UNDERLINE].styleAttributes.underline.style = canvas->underline.style;
        textAttributes->ta[STRIKETHROUGH].styleAttributes.strikethrough.style = canvas->strikethrough.style;
        textAttributes->ta[H_ALIGN].styleAttributes.hAlign = canvas->hAlign;
        textAttributes->ta[V_ALIGN].styleAttributes.vAlign = canvas->vAlign;
    }
}

BOOLEAN davinci_isValidPixelFormat(davinci_PixelFormat pixFormat)
{
    if ((pixFormat >= DAVINCI_PIXEL_FORMAT_CLUT8) && (pixFormat <= DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED))
    {
        return TRUE;
    }
    else
    {
        return FALSE;
    }
}


BOOLEAN davinci_IsRuleValid (davinci_AlphaBlendRule rule)
{
    switch (rule)
    {
        case DAVINCI_ALPHA_BLEND_SRC_OVER:
        case DAVINCI_ALPHA_BLEND_SRC_IN:
        case DAVINCI_ALPHA_BLEND_SRC_OUT:
        case DAVINCI_ALPHA_BLEND_DST_OVER:
        case DAVINCI_ALPHA_BLEND_DST_IN:
        case DAVINCI_ALPHA_BLEND_DST_OUT:
            return TRUE;

        default:
            break;
    }

    return FALSE;
}


int32_t daVinci2D_BeginBatchBlit(void)
{
    int32_t status = ERR_DAVINCI_OK;

    DBG((CVR_API,MOD_DV3, "daVinci2D_BeginBatchBlit Enter\n"));
    status = Blitter_BatchBegin();
    DBG((CVR_API,MOD_DV3, "daVinci2D_BeginBatchBlit Exit\n"));
    return status;
}

int32_t daVinci2D_EndBatchBlit(void)
{

    int32_t status = ERR_DAVINCI_OK;

    DBG((CVR_API,MOD_DV3, "daVinci2D_EndBatchBlit Enter\n"));
    status = Blitter_BatchEnd();
    DBG((CVR_API,MOD_DV3, "daVinci2D_EndBatchBlit Exit\n"));
    return status;
}

int32_t daVinci2D_InvalidateOSD(void)
{
    int32_t status = ERR_DAVINCI_OK;

    DBG((CVR_API,MOD_DV3, "daVinci2D_InvalidateOSD Enter\n"));
    status  = DAL_InvalidateOSD();
    DBG((CVR_API,MOD_DV3, "daVinci2D_InvalidateOSD Exit\n"));
    return status;
}

#if defined(DAVINCI_ENABLE_CANVAS_VALIDATION)
BOOLEAN davinci2D_IsCanvasValid(DavinciCanvas* pCanvas)
{
    BOOLEAN canvasValid = FALSE;
    DavinciCanvas *pCanvasList = NULL;

    if( NULL == pCanvas)
        return canvasValid;

    davinci2D_GetCanvasList(&pCanvasList);

    while(NULL != pCanvasList)
    {
        if(pCanvasList == pCanvas)
        {
            canvasValid = TRUE;
            break;
        }

        pCanvasList = pCanvasList->next;
    }

    return canvasValid;
}
#endif

static int32_t getfontEdgeEffect(int32_t fontStyle, CharEdgeEffectType *type)
{
	 if(type == NULL)
	 {
	    return ERR_DAVINCI_BADPARAM;
	 }
	 *type = 0;
	 if(fontStyle & FONTSTYLE_EMBOSSED) *type = EMBOSSED;
	 else if(fontStyle & FONTSTYLE_ENGRAVED) *type = ENGRAVED;
	 else if(fontStyle & FONTSTYLE_OUTLINE) *type = OUTLINE;
	 else if(fontStyle & FONTSTYLE_DROP_SHADOW_LEFT) *type = DROP_SHADOW_LEFT;
	 else if(fontStyle & FONTSTYLE_DROP_SHADOW_RIGHT) *type = DROP_SHADOW_RIGHT;
         else if(fontStyle & FONTSTYLE_BORDERED) *type = BORDER;
	return ERR_DAVINCI_OK;
}
int32_t daVinci2D_ApplyFontStyle(DavinciFont *font, FontFormatProperties *fontFormatProperties)
{
	 int32_t rc = ERR_DAVINCI_BADPARAM;

	 if (font != NULL)
	 {
		font->fontFormatProperties = *fontFormatProperties;
		if(font->fontFormatProperties.style & FONTSTYLE_PLAIN)
		{
			font->fontFormatProperties.style = FONTSTYLE_PLAIN;
		}
		getfontEdgeEffect(font->fontFormatProperties.style, &font->fontFormatProperties.edgeEffect.type);
		rc = getNdsCoreFont(font);
	 }
	 return rc;
}
int32_t daVinci2D_GetFontFormatProperties(DavinciFont *font, FontFormatProperties *fontFormatProperties)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if (font != NULL && fontFormatProperties != NULL)
    {
        *fontFormatProperties = font->fontFormatProperties;
        rc = ERR_DAVINCI_OK;
    }
    return rc;
}

#ifdef ENABLE_GRAPHICS_PROFILING
void daVinci2D_EnableGraphicsProfiling(void)
{
    DBG((CVR_API,MOD_DV3, "daVinci2D_EnableGraphicsProfiling Enter\n"));
    EnableGraphicProfiling();
    DBG((CVR_API,MOD_DV3, "daVinci2D_EnableGraphicsProfiling Exit\n"));
}

void daVinci2D_DisableGraphicsProfiling(void)
{
    DBG((CVR_API,MOD_DV3, "daVinci2D_DisableGraphicsProfiling Enter\n"));
    DisableGraphicProfiling();
    DBG((CVR_API,MOD_DV3, "daVinci2D_DisableGraphicsProfiling Exit\n"));
}

void daVinci2D_PrintGraphicsProfilingData(void)
{
    DBG((CVR_API,MOD_DV3, "daVinci2D_PrintGraphicsProfilingData Enter\n"));
    PrintGraphicProfilingData();
    DBG((CVR_API,MOD_DV3, "daVinci2D_PrintGraphicsProfilingData Exit\n"));
}

void daVinci2D_ClearGraphicsProfilingData(void)
{
    DBG((CVR_API,MOD_DV3, "daVinci2D_ClearGraphicsProfilingData Enter\n"));
    ClearGraphicProfilingData();
    DBG((CVR_API,MOD_DV3, "daVinci2D_ClearGraphicsProfilingData Exit\n"));
}

#endif



/*******************************************************************************
 *  Function Name : daVinci2D_GetGraphicsMemory                                                                *
 *                                                                                                                                       *
 *  Description      : This API shall be used to get the start address of the netfront partition in     *
 *                          contig  mem.                                                                                          *
 *  Parameters     : @memClientID -  For Caller Identification                                                  *
 *                          @pGraphicsMem(Output) -Pointer containing the start address  of the          *
 *                              netfront partition from contig mem.In case if  allocation fails or if the size *
 *                              is not defined by the  project it will be returned as NULL and the STATUS  *
 *                              will be not ok.                                                                                     *
 *                                                                                                                                       *
 *  Returns       : Returns appropriate Davinci Error Code                                                        *
 *                                                                                                                                       *
 ******************************************************************************/
int32_t daVinci2D_GetGraphicsMemory(DavinciGraphicsMemoryClient memClientID,
                                    DavinciGraphicsMemory* pGraphicsMem)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, "ENTRY daVinci2D_GetGraphicsMemory"));

    if(DAVINCI_GRAPHICS_MEMORY_CLIENT_NETFRONT == memClientID)
    {
        if (getNetFrontCMMPartitionSize() > 0)
        {
            pGraphicsMem->pMemory = (void*)getNetfrontClientContigMemory();
            if(pGraphicsMem->pMemory == NULL)
            {
                status = ERR_DAVINCI_FAILED;
            }
            pGraphicsMem->size = getNetFrontCMMPartitionSize();
        }
        else
        {
            DBG((CVR_API, MOD_DV3, "daVinci2D_GetGraphicsMemory - Memory for NetFront is not configured"));
            pGraphicsMem->pMemory= NULL;
            pGraphicsMem->size = 0;
            status = ERR_DAVINCI_ILLEGAL_SIZE;
        }
    }
    else if (DAVINCI_GRAPHICS_MEMORY_CLIENT_WATERMARK == memClientID)
    {
        if (getWatermarkCMMPartitionSize() > 0)
        {
            pGraphicsMem->pMemory = (void*)getWatermarkClientContigMemory();
            if(pGraphicsMem->pMemory == NULL)
            {
                status = ERR_DAVINCI_FAILED;
            }
            pGraphicsMem->size = getWatermarkCMMPartitionSize();
        }
        else
        {
            DBG((CVR_API, MOD_DV3, "daVinci2D_GetGraphicsMemory - Memory for Watermark is not configured"));
            pGraphicsMem->pMemory= NULL;
            pGraphicsMem->size = 0;
            status = ERR_DAVINCI_ILLEGAL_SIZE;
        }
    }
    else
    {
        DBG((CVR_API, MOD_DV3, "daVinci2D_GetGraphicsMemory - INVALID Client"));
        pGraphicsMem->pMemory= NULL;
        pGraphicsMem->size = 0;
        status = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_API, MOD_DV3, "daVinci2D_GetGraphicsMemory - EXIT with status:0x%0X", status));

    return status;
}

#if 0
uint32_t davinci2D_toPlatformColor(uint32_t argbColor)
{
    uint32_t returnColor = 0;
    uint32_t pixelFormat = 0;

    daVinci2D_GetOSDFormat(&pixelFormat);
    switch(pixelFormat)
    {
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            returnColor = clut8_ToDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
            returnColor = argb32_ToDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT:
            returnColor = argb32ToPremultDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_YUV:
            returnColor = yuv_ToDriverColor(NULL, argbColor);
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
            returnColor = argb4444_ToDriverColor(NULL, argbColor);
            break;
        default:
            DBG((CVR_ERR, MOD_DAL, "ERROR: Pixel format not supported %d\n", pixelFormat));
            returnColor = 0;
    }
    return returnColor;
}
#endif

int32_t daVinci2D_SetStillPlaneZOrder(STILLPLANE_ZORDER zOrder)
{
#ifndef CDI_IMPLEMENTATION
#ifdef WIN32
		SIM_HDI_StillPlaneSetZOrder(zOrder);
		return ERR_DAVINCI_OK;
#else
		DBG((CVR_ERR, MOD_DV3, "daVinci2D_SetStillPlaneZOrder is not supported"));
		return ERR_DAVINCI_NOT_SUPPORTED;
#endif
#else
#ifndef ENABLE_DV3_OPENGL_MODE
    Compositor_SetStillplaneZOrder(zOrder);
#endif
    return ERR_DAVINCI_OK;
#endif
}

#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
int32_t daVinci2D_BlitOnStillPlane(hDavinciCanvas srcCanvas, int32_t sX, int32_t sY, int32_t sW, int32_t sH, int32_t dX, int32_t dY, int32_t dW, int32_t dH, int32_t globalAlpha)
{

#if defined (WIN32) /* TODO: Make this an else if ladder */

	SIM_HDI_DecodeCanvasOnStillPlane((DavinciCanvas*)srcCanvas,sX, sY, sW, sH, dX, dY, dW, dH, globalAlpha, BLITMODE_NO_TRANSPARENT);
	return ERR_DAVINCI_OK;

#elif defined (HDI_IMPLEMENTATION)
		DBG((CVR_ERR, MOD_DV3, "daVinci2D_BlitOnStillPlane: is not supported"));
        return ERR_DAVINCI_NOT_SUPPORTED;
#else /*for cdi platforms*/
    int32_t status = 0;
    DavinciRect dirtyRect = { 0, 0};

	if (srcCanvas == NULL || sW == 0 || sW == 0 || dW == 0 || dH ==0)
	{
		DBG((CVR_ERR, MOD_DV3, "daVinci2D_BlitOnStillPlane: parameter error"));
		return ERR_DAVINCI_BADPARAM;
	}

    dY += VIDEO_YCOORD_SHIFT; /* Contents on Onscreen is drawn down by 4 pixels. Do so for contents on stillplane too */

    if (dY >= INPUT_OSD_MAX_HEIGHT)
    {
        DBG((CVR_ERR, MOD_DV3, "daVinci2D_BlitOnStillPlane: dY out of range"));
        return  ERR_DAVINCI_OK; /* No visible area to blit */
    }

    if ((dY + dH) >= INPUT_OSD_MAX_HEIGHT)
    {
        dH = INPUT_OSD_MAX_HEIGHT - dY;
    }

    status  = daVinci2D_LockCanvas(srcCanvas);
    if (status != ERR_DAVINCI_OK)
    {
		DBG((CVR_ERR, MOD_DV3, "daVinci2D_BlitOnStillPlane: Lock canvas is failed, status:%x", status));
		return status;
    }

    if(Blitter_IsScalingSupported(((DavinciCanvas*)srcCanvas)->driver->pfGetPixelFormat(), sW, sH, ((DavinciCanvas*)srcCanvas)->driver->pfGetPixelFormat(), dW, dH))/*Assuming only one Pixel format is present*/
    {
        status  = BlitterHW_ResizeAreaCanvasToBuffer((DavinciCanvas*)srcCanvas, sX, sY, sW, sH, stillplane_getPlaneBlitterBufferEx(), dX, dY, dW, dH, (uint8_t)globalAlpha); /* TODO: Consider blit mode too */
    }
    else
    {
        DBG((CVR_WRN, MOD_DV3, "Hardware blitting not possible. Hence doing Software Blit. This may impact performance"));
        status  = blitterSW_ResizeAreaCanvasToStillPlaneBuffer((DavinciCanvas*)srcCanvas, sX, sY, sW, sH, dX, dY, dW, dH, (uint8_t)globalAlpha);
    }
    if (status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3, "daVinci2D_BlitOnStillPlane: Blitting on Still failed, status:%x", status));
    }
    else
    {
        dirtyRect.x = dX;
        dirtyRect.y = dY;
        dirtyRect.width = dW;
        dirtyRect.height = dH;
        CDI_Update_DirtyRect(dirtyRect);
    }
    daVinci2D_UnlockCanvas(srcCanvas);
	DBG((CVR_API, MOD_DV3, "daVinci2D_BlitOnStillPlane: status:%x", status));
    return status;
#endif
}

#ifdef CDI_IMPLEMENTATION

/* Function to do software blit on still plane when Harware blit is not possible*/

static
int32_t blitterSW_ResizeAreaCanvasToStillPlaneBuffer(hDavinciCanvas srcCanvas,
                              int32_t sx, int32_t sy,
                              int32_t sw, int32_t sh,
                              int32_t dx, int32_t dy,
                              int32_t dw, int32_t dh, uint8_t globalAlpha)
{
    uint8_t *scaledData =   NULL;
    int32_t rc =   ERR_DAVINCI_FAILED;
    int32_t direction =   1;
    int32_t fracSY = 0;
    DavinciCanvas* source = (DavinciCanvas*)srcCanvas;
    DBG((CVR_API, MOD_DV3, "ENTRY blitterSW_ResizeAreaCanvasToStillPlaneBuffer()"));
    if(source == NULL)
    {
        DBG((CVR_API, MOD_DV3, "Source canvas is NULL"));
        return ERR_DAVINCI_BADPARAM;
    }
    if((osdresolution_getInputScreenWidth() < (dx + dw)) || (osdresolution_getInputScreenHeight() < (dy + dh))
        ||(source->driverData->width < (sx + sw)) ||(source->driverData->height < (sy + sh)))
    {
        DBG((CVR_ERR, MOD_DV3, " Invalid area!!!!!"));
        return ERR_DAVINCI_BADPARAM;
    }
    if (dw != sw)
    {
        int scaledDataSize;
        daVinciHEAP_getScratchSpace((void**)&scaledData, &scaledDataSize);
    }
    if (dh != 1)
    {
        fracSY = ((sh - 1) << 16) / (dh - 1);
    }

    sy<<=16;

    while (dh > 0)
    {
        uint8_t *sourceData = NULL;
        uint8_t *dstData = NULL;
        rc = source->driver->pfGetPointer(source, (uint32_t)sx, (uint32_t)(sy>>16),
              (void**)&sourceData, source);//here the target has been provided as source, since at present, Graphics has only single pixel format
        dstData = stillplane_getPointer(dx, dy);
        if (rc != ERR_DAVINCI_OK) break;
        if (dw == sw)
        {
            rc = swRenderLine(dstData, source->driver->pfGetPixelFormat(), dw, sourceData, source->driver->pfGetPixelFormat(), WRITEIMAGELINEMODE_COPY, 0, 1);//here the source and dest pixel formts have been provided as source, since at present, Graphics has only single pixel format
        }
        else
        {
            scale_blit_data(sourceData, sw, scaledData, dw, stillplane_getBytesPerPixel());
            rc = swRenderLine(dstData, source->driver->pfGetPixelFormat(), dw, scaledData, source->driver->pfGetPixelFormat(), WRITEIMAGELINEMODE_COPY, 0, 1);//here the source and dest pixel formts have been provided as source, since at present, Graphics has only single pixel format
        }
        source->driver->pfReleasePointer(source);
        dh--;
        sy+=fracSY;
        dy+=direction;
    }
    return rc;
}
#endif


#else
int32_t daVinci2D_BlitOnStillPlane(hDavinciCanvas srcCanvas, int32_t sX, int32_t sY, int32_t sW, int32_t sH, int32_t dX, int32_t dY, int32_t dW, int32_t dH, int32_t globalAlpha)
{
	return ERR_DAVINCI_NOT_SUPPORTED;
}

#endif
int32_t daVinci2D_DecodeImageOnClientBuffer(DavinciImageData *imageParams)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "ENTRY daVinci2D_DecodeImageOnClientBuffer"));
	if(imageParams->bufftype == DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM)
	{
	    DBG((CVR_FRQ, MOD_DV3, "decoding image on DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM"));
		status = decodeIframeOnClientBuffer(imageParams);
	}
	DBG((CVR_API, MOD_DV3, "EXIT daVinci2D_DecodeImageOnClientBuffer status =%d",status));
	return status;
}

int32_t davinci2D_GetCanvasType(DavinciCanvas *canvas,UBYTE** canvasType)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DV3, "davinci2D_GetCanvasType"));
	if ((canvas != NULL) && (canvasType!= NULL))
    {
		switch(canvas->driver->type)
		{
			case DRIVER_TYPE_OFFSCREEN:
				*canvasType = (UBYTE*)"OFF_SCREEN";
				DBG((CVR_FRQ, MOD_DV3, "Canvas Type:OFF_SCREEN"));
				break;

			case DRIVER_TYPE_DYNAMIC  :
				*canvasType = (UBYTE*)"DYNAMIC_MEMORY";
				DBG((CVR_FRQ, MOD_DV3, "Canvas Type:DYNAMIC_MEMORY"));
				break;

			case DRIVER_TYPE_ONSCREEN  :
				*canvasType = (UBYTE*)"ONSCREEN";
				DBG((CVR_FRQ, MOD_DV3, "Canvas Type:ONSCREEN"));
				break;

			default:
				*canvasType = (UBYTE*)"OTHER";
		}
		rc = ERR_DAVINCI_OK;
	}
	DBG((CVR_API, MOD_DV3, "davinci2D_GetCanvasType - status:0x%0X", rc));
	return rc;
}

int32_t davinci2D_GetCanvasName(DavinciCanvas *canvas, UBYTE** canvasName)
{
	int32_t rc = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DV3, "davinci2D_GetCanvasName"));
	if ((canvas != NULL) && (canvasName != NULL))
    {
		*canvasName = (UBYTE*)canvas->driver->ansiName;
		DBG((CVR_FRQ, MOD_DV3, "Canvas Name:%s",canvas->driver->ansiName));
		rc = ERR_DAVINCI_OK;
	}
	DBG((CVR_API, MOD_DV3, "davinci2D_GetCanvasName - status:0x%0X", rc));
	return rc;
}

int32_t daVinci2D_GetCanvasPosition(DavinciCanvas *canvas, int32_t *xcoord, int32_t *ycoord)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
	DBG((CVR_API, MOD_DV3, "daVinci2D_GetCanvasPosition"));
	if ((canvas != NULL) && (xcoord != NULL) && (ycoord != NULL))
	{
         *xcoord = canvas->driverData->x;
         *ycoord= canvas->driverData->y;
		 DBG((CVR_FRQ, MOD_DV3, "Canvas Position: x=%d y=%d",*xcoord,*ycoord));
		 rc = ERR_DAVINCI_OK;
	}
	DBG((CVR_API, MOD_DV3, "daVinci2D_GetCanvasPosition- status:0x%0X", rc));
    return rc;
}

int32_t daVinci2D_SetSDOutputArea(uint16_t  x, uint16_t y, uint16_t width, uint16_t height)
{
    DavinciRect rect = {0,0,0,0};

    DBG((CVR_API, MOD_DV3, "daVinci2D_SetSDOutputArea [XYWH][%d %d %d %d]", x, y, width, height));

    if((width == 0) || (height == 0) || (( x + width) > VIDEO_HORIZONTAL_RESOLUTION_720) || (( y + height) > GenUtil_getSDHeight()))
    {
        DBG((CVR_ERR, MOD_DV3, "INVALID PARAMS [X Y W H] [%d %d %d %d]", x, y, width, height));
        return ERR_DAVINCI_BADPARAM;
    }

    cdi_refreshLock(0);
    if(FALSE == DAL_isScalingPossible(OSD_SURFACE_PRIMARY_SD_0, osdresolution_getInputScreenWidth(),
                    osdresolution_getInputScreenHeight(), OSD_SURFACE_PRIMARY_SD_0, width, height))
    {
        DBG((CVR_ERR, MOD_DV3, "Scaling is not supported for these values [W H] [%d %d]", width, height));
        cdi_refreshUnLock();
        return ERR_DAVINCI_BADPARAM;
    }

    setSDOutputArea(x, y, width, height);

    setSDOutputAreaChanged(TRUE);

    rect.width = osdresolution_getInputScreenWidth();
    rect.height = osdresolution_getInputScreenHeight();

    CDI_Update_DirtyRect(rect);
    surface_setOnscreenDirtyStatus(TRUE);

    cdi_refreshUnLock();

    return ERR_DAVINCI_OK;

}

int32_t daVinci2D_GetSDOutputArea(DavinciRect *sdOutputRect)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, "daVinci2D_GetSDOutputArea"));

    cdi_refreshLock(0);
    if (sdOutputRect != NULL)
    {
        getSDOutputArea(sdOutputRect);

        DBG((CVR_FRQ, MOD_DV3, "daVinci2D_GetSDOutputArea [XYWH][%d %d %d %d]",
           sdOutputRect->x, sdOutputRect->y, sdOutputRect->width, sdOutputRect->height));
        status = ERR_DAVINCI_OK;
    }

    cdi_refreshUnLock();
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci2D_SetSDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to set the SD safe area with the given*
 *                          safe area percentage.                           *
 *  Parameters    : @sdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci2D_SetSDSafeAreaPercentage(uint16_t sdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, " daVinci2D_SetSDSafeAreaPercentage hdSafeAreaPercentage %d", sdSafeAreaPercentage));
    cdi_refreshLock(0);
    status = setSDSafeArea(sdSafeAreaPercentage);
    cdi_refreshUnLock();
    DBG((CVR_API, MOD_DV3, " daVinci2D_SetSDSafeAreaPercentage status %d", status));
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci2D_GetSDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to get the SD safe area percentage*
 *  Parameters    : @sdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci2D_GetSDSafeAreaPercentage(uint16_t *sdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, " daVinci2D_GetSDSafeAreaPercentage "));
    if(sdSafeAreaPercentage != NULL)
    {
        cdi_refreshLock(0);
        *sdSafeAreaPercentage = getSDSafeAreaPercentage();
        cdi_refreshUnLock();
        status = ERR_DAVINCI_OK;
        DBG((CVR_API, MOD_DV3, " daVinci2D_GetSDSafeAreaPercentage *hdSafeAreaPercentage %d", *sdSafeAreaPercentage));
    }
    DBG((CVR_API, MOD_DV3, " daVinci2D_GetSDSafeAreaPercentage status %d", status));
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci2D_SetHDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to set the HD safe area with the given*
 *                          safe area percentage.                           *
 *......................HDMI does not have safe area concept, but some Tv`s are cropping display area.*
 *......................so this provision gives user to set his desired safe area through user setting...*
 *  Parameters    : @hdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci2D_SetHDSafeAreaPercentage(uint16_t hdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_OK;
    DBG((CVR_API, MOD_DV3, " daVinci2D_SetHDSafeAreaPercentage hdSafeAreaPercentage %d", hdSafeAreaPercentage));
    cdi_refreshLock(0);
    status = setHDSafeArea(hdSafeAreaPercentage);
    cdi_refreshUnLock();
    DBG((CVR_API, MOD_DV3, " daVinci2D_SetHDSafeAreaPercentage status %d", status));
    return status;
}
/*****************************************************************************
 *  Function Name : daVinci2D_GetHDSafeAreaPercentage             *
 *                                                                           *
 *  Description   : This API shall be used to get the HD safe area percentage*
 *  Parameters    : @hdSafeAreaPercentage                                      *
 *                                                                           *
 *  Returns       : Returns appropriate Davinci Error Code                   *
 *                                                                           *
 ******************************************************************************/
int32_t daVinci2D_GetHDSafeAreaPercentage(uint16_t *hdSafeAreaPercentage)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DV3, " daVinci2D_GetHDSafeAreaPercentage "));
    if(hdSafeAreaPercentage != NULL)
    {
        cdi_refreshLock(0);
        *hdSafeAreaPercentage = getHDSafeAreaPercentage();
        cdi_refreshUnLock();
        status = ERR_DAVINCI_OK;
        DBG((CVR_API, MOD_DV3, " daVinci2D_GetHDSafeAreaPercentage *hdSafeAreaPercentage %d", *hdSafeAreaPercentage));
    }
    DBG((CVR_API, MOD_DV3, " daVinci2D_GetHDSafeAreaPercentage status %d", status));
    return status;
}
int32_t daVinci2D_SetUnicodeRange(DavinciCanvas* canvas, DavinciFontUnicodeRangeInfo* unicodeRangeInfo)
{
    int32_t status = ERR_DAVINCI_NOMEM;
    DBG((CVR_API, MOD_DV3, "ENTRY daVinci2D_SetUnicodeRange"));
    if(canvas->unicodeRangeInfo.unicodeRangeArray != NULL && canvas->unicodeRangeInfo.rangeArraySize > 0)
    {
        daVinciHEAP_free(canvas->unicodeRangeInfo.unicodeRangeArray);
        canvas->unicodeRangeInfo.rangeArraySize = 0;
        canvas->unicodeRangeInfo.unicodeRangeArray = NULL;
    }

    canvas->unicodeRangeInfo.rangeArraySize = unicodeRangeInfo->rangeArraySize;
    canvas->unicodeRangeInfo.unicodeRangeArray = daVinciHEAP_allocate(sizeof(DavinciFontUnicodeRange) * unicodeRangeInfo->rangeArraySize, DAVINCI_HEAP_USER_STRUCT_CANVAS);
    if(canvas->unicodeRangeInfo.unicodeRangeArray != NULL)
    {
        memcpy(canvas->unicodeRangeInfo.unicodeRangeArray,unicodeRangeInfo->unicodeRangeArray,sizeof(DavinciFontUnicodeRange) * unicodeRangeInfo->rangeArraySize);
#ifdef GRAPHICS_DEBUG
        {
            int32_t rangeIndex = 0, rangeArrLen = canvas->unicodeRangeInfo.rangeArraySize;
            DBG((CVR_FRQ, MOD_DV3, "Unicode Range Array Length = %d",rangeArrLen));
            for(rangeIndex = 0; rangeIndex < rangeArrLen; rangeIndex++)
            {
                DBG((CVR_FRQ, MOD_DV3, "Unicode Range Array elements"));
                DBG((CVR_FRQ, MOD_DV3, "[%d]FontID           : %d", rangeIndex, canvas->unicodeRangeInfo.unicodeRangeArray[rangeIndex].fontID));
                DBG((CVR_FRQ, MOD_DV3, "[%d]Range Start Value: %d", rangeIndex, canvas->unicodeRangeInfo.unicodeRangeArray[rangeIndex].uniStart));
                DBG((CVR_FRQ, MOD_DV3, "[%d]Range End Value  : %d", rangeIndex, canvas->unicodeRangeInfo.unicodeRangeArray[rangeIndex].uniEnd));
            }
        }
#endif
        status = ERR_DAVINCI_OK;
    }
    DBG((CVR_API, MOD_DV3, "EXIT daVinci2D_SetUnicodeRange status =%d",status));
    return status;
}

/*Gets the String Dimensions for given string. Only supported for Panorama font engine. Else ERR_DAVINCI_NOT_SUPPORTED is returned*/
int32_t daVinci2D_GetMultiFontStringDimension(DavinciMultifontInfo* multifontInfo, uint16_t  *string, int32_t *resultWidth, int32_t *resultHeight)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    DavinciFont *font = multifontInfo->fontArray[0];
    DavinciFontUnicodeRangeInfo tempUniRangeInfo  = {NULL,0};
    DavinciFontList fontlist = {NULL,0};
    DBG((CVR_API, MOD_DV3, "ENTRY daVinci2D_GetMultiFontStringDimension"));
    if((resultWidth !=NULL) && (resultHeight != NULL))
    {
        resultWidth[0] = 0;
        resultHeight[0] = 0;
    }
    if(string != NULL && string [0] == 0)
    {
        return ERR_DAVINCI_OK;
    }

    if ((font!=NULL)  && (resultWidth !=NULL) && (resultHeight != NULL))
    {
        Glyph stringGlyph = {0};
        uint32_t fontType;
        rc = ERR_DAVINCI_OK;

        fontType = getFontType(font->nativeFont);
        if(multifontInfo->fontArray != NULL)
        {
            fontlist.listSize = multifontInfo->fontArraySize;
            fontlist.fonts = multifontInfo->fontArray;
            daVinciFM_mapScriptsToFonts(fontlist);
            if(multifontInfo->unicodeRangeInfo.unicodeRangeArray != NULL && multifontInfo->unicodeRangeInfo.rangeArraySize > 0)
                davinciFM_setUnicodeRange(font, multifontInfo->unicodeRangeInfo);
        }
        if(TYPE_PANORAMA_FONT == fontType || TYPE_MONOTYPE_FONT == fontType)
        {
            /* Panorama string width calculation is different from others */
            rc |= daVinciFM_getStringMetrics(font->nativeFont,
                                        string,
                                        &(font->fontFormatProperties),
                                        0,
                                        0,
                                        &stringGlyph);

            if(rc == ERR_DAVINCI_OK)
            {
                /*
                  * Why xAdvance and not pixelWidth?
                  * In our previous implementation pixelWidth is assigned with xAdvance value.
                  * In order to achive the backward compatibility the same has been achived by passing the xAdvance
                  * to the application.
                  */
                resultWidth[0] = stringGlyph.xAdvance;
                resultHeight[0] = stringGlyph.pixelHeight;
                DBG((CVR_FRQ, MOD_DV3, "resultWidth = %d",resultWidth[0]));
                DBG((CVR_FRQ, MOD_DV3, "resultHeight = %d",resultHeight[0]));
            }
            if(multifontInfo->fontArray != NULL)
            {
                rc |= daVinciFM_clearFontScriptMaps(fontlist);
                /*Clear the unicode range info in the end, so that it does not affect other operations*/
                rc |= davinciFM_setUnicodeRange(font, tempUniRangeInfo);
            }

        }
        else
        {
            rc = ERR_DAVINCI_NOT_SUPPORTED;
            DBG((CVR_ERR, MOD_DV3, "daVinci2D_GetMultiFontStringDimension: Feature not supported -  status =%d",rc));
        }
    }
    DBG((CVR_API, MOD_DV3, "EXIT daVinci2D_GetMultiFontStringDimension status =%d",rc));
    return rc;
}

/* TODO: The GenUtil_GetProportionateRect might be used. Need to check */
static void getProprtionateRect(DavinciRect inputRect,
                                        DavinciRect outRect,
                                        DavinciRect newInputRect,
                                        DavinciRect *resultNewOutpuRect )
{
    if(resultNewOutpuRect == NULL)
    {
        DBG((CVR_ERR, MOD_DV3, "ERROR: Invalid input arguments"));
        return;
    }

    resultNewOutpuRect->x = newInputRect.x + ((outRect.x - inputRect.x) * newInputRect.width) / inputRect.width;
    resultNewOutpuRect->y = newInputRect.y + ((outRect.y - inputRect.y) * newInputRect.height) / inputRect.height;
    resultNewOutpuRect->width = (newInputRect.width * outRect.width) / inputRect.width;
    resultNewOutpuRect->height = (newInputRect.height * outRect.height) / inputRect.height;
}

int32_t daVinci2D_BlitFromSurfaceToCanvas(DavinciBlitDataParams *src,
                                         DavinciCanvas *dst, DavinciRect *dstOpArea,
                                         ULONG blitParam, ULONG blitMode)
{
    int32_t status = ERR_DAVINCI_OK;

    DBG((CVR_API, MOD_DV3, "Enter"));

    if((src == NULL) || (dst == NULL) || (dstOpArea == NULL) || (blitParam < 0))
    {
        DBG((CVR_ERR, MOD_DV3,"Error: Invalid input parameters"));
    }

    switch(src->type)
    {
        case BLIT_DATA_TYPE_CANVAS:
            status = daVinci2D_Blit( dst, dstOpArea->x, dstOpArea->y,
                                dstOpArea->x + dstOpArea->width - 1,
                                dstOpArea->y + dstOpArea->height - 1,
                                src->data.canvas, src->opArea.x,
                                src->opArea.y,
                                src->opArea.x + src->opArea.width - 1,
                                src->opArea.y + src->opArea.height - 1,
                                blitParam,
                                blitMode );
            if(status != ERR_DAVINCI_OK)
            {
                DBG((CVR_ERR, MOD_DV3,"ERROR: Blit Failed"));
                return status;
            }

            break;
        case BLIT_DATA_TYPE_IMAGE_BYTE_ARRAY :
            status = ERR_DAVINCI_NOT_SUPPORTED;
            break;
        case BLIT_DATA_TYPE_SURFACE_VIDEO:
#ifdef GRAPHICS_TWO_PASS_VIDEO_FRAME_CAPTURE
            status = blitFromSurfaceToCanvasTwoPass(src, dst, dstOpArea, blitParam, blitMode);
#else
            status = blitFromSurfaceToCanvas(src->data.id, &src->opArea, dst,
                                            dstOpArea, blitParam, blitMode);
#endif /*GRAPHICS_TWO_PASS_VIDEO_FRAME_CAPTURE*/
            if(status != ERR_DAVINCI_OK)
            {
                DBG((CVR_ERR, MOD_DV3,"ERROR: Blit from Surface to Canvas Failed"));
                return status;
            }
            break;
        default:
            DBG((CVR_ERR, MOD_DV3,"Invalid input source type"));
    }


    DBG((CVR_API, MOD_DV3, "Exit: status = %d", status));

    return status;
}

#ifdef GRAPHICS_TWO_PASS_VIDEO_FRAME_CAPTURE
int32_t blitFromSurfaceToCanvasTwoPass(DavinciBlitDataParams *src, DavinciCanvas *dst,
                                        DavinciRect *dstOpArea, ULONG blitParam,
                                        ULONG blitMode)
{
    int32_t status = ERR_DAVINCI_OK;
    DavinciCanvas *dynamicCanvas = NULL;

    DBG((CVR_API, MOD_DV3, "Enter"));

    status = daVinci2D_CreateCanvas((uint8_t*)"DYNAMIC_MEMORY", src->opArea.x, src->opArea.y,
                            src->opArea.width, src->opArea.height, &dynamicCanvas);
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3,"ERROR: Create Canvas failed"));
        return status;
    }

    status = blitFromSurfaceToCanvas(src->data.id, &src->opArea, dynamicCanvas,
                            &src->opArea, blitParam, blitMode);
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3,"ERROR: Blit from Surface to Canvas failed"));
        return status;
    }

    status = daVinci2D_Blit(dst, dstOpArea->x, dstOpArea->y, (dstOpArea->x + dstOpArea->width - 1),
                            (dstOpArea->y + dstOpArea->height - 1), dynamicCanvas,
                            dynamicCanvas->driverData->x, dynamicCanvas->driverData->y,
                            (dynamicCanvas->driverData->x + dynamicCanvas->driverData->width - 1),
                            (dynamicCanvas->driverData->y + dynamicCanvas->driverData->height - 1),
                            blitParam, blitMode);
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3,"ERROR: Blit failed"));
        return status;
    }

    status = daVinci2D_DestroyCanvas(&dynamicCanvas);
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3,"ERROR: Destroy Canvas failed"));
    }

    DBG((CVR_API, MOD_DV3,"Exit: status = %d", status));
    return status;
}
#endif /* GRAPHICS_TWO_PASS_VIDEO_FRAME_CAPTURE */

/* TODO: The below API can be moved to any of the CDI files. */
int32_t blitFromSurfaceToCanvas( SurfaceID sourceID, DavinciRect *inputRect,
                                DavinciCanvas *DestCanvas, DavinciRect *outputRect,
                                uint32_t blitParam, uint32_t blitMode )
{
    int32_t status = ERR_DAVINCI_BADPARAM;
#ifdef CDI_IMPLEMENTATION
    DavinciRect destCanvasOutRect = {0}; //this is given DestCanvas area
    DavinciRect newOutRect = {0}; // this is intersection area of  DestCanvas area and outputRect, so this should be part of "DestCanvas area"
    BOOLEAN areIntersected = FALSE;
    BOOLEAN isResizeRequired = FALSE;
    BlitterBufferEx dstPtrBuff = {0};
    BlitterBufferEx srcPtrBuff = {0};
    OperationArea opArea = {{{0}}};
    BlitterOperation blitterOp = {0};
    int32_t blitterOperation = 0;
    BlitterCopyAreaOperation copyAreaOp = {{0}};
    BlitterResizeAreaOperation resizeAreaOperation = { {0} };
    BlitterBlendAreaOperation blendAreaOperation = { {0} };
    BlitterResizeAndBlendAreaOperation resizeAndBlendAreaOperation = { {0} };
    DavinciRect newInputRect = {0};

    DBG((CVR_API, MOD_DV3,"Enter"));

    if((sourceID == CDI_INVALID_SURFACE) || (inputRect == NULL) ||
       (DestCanvas == NULL) || (outputRect == NULL) || (blitParam < 0))
    {
        DBG((CVR_ERR, MOD_DV3, "Error: Invalid input arguments"));
        return status;
    }

    status = daVinci2D_GetRealCanvasDimensions(DestCanvas, (int32_t *)(&destCanvasOutRect.width), (int32_t *)(&destCanvasOutRect.height));
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DV3,"ERROR: Getting Canvas Dimension Failed"));
        return status;
    }

    /* Validation of intersection and to get intersection area of DestCanvas area and given outputRect*/
    /* Translate destination canvas area */
    destCanvasOutRect.x += DestCanvas->originX;
    destCanvasOutRect.y += DestCanvas->originY;

    /* Validate the rectangles intersection */
    status = GenUtil_AreRectangleIntersected(destCanvasOutRect, *outputRect, &newOutRect, &areIntersected);
    if(status != ERR_DAVINCI_OK || areIntersected == FALSE)
    {
        DBG((CVR_ERR, MOD_DV3,"ERROR: GenUtil_AreRectangleIntersected() Failed"));
        return ERR_DAVINCI_FAILED;
    }

    /* Get proportaionte new src rect from the given src rect, dest rect and new dest rect */
    getProprtionateRect(*outputRect, newOutRect, *inputRect, &newInputRect);

    /* Convert the given blitmode to native blitter operation*/
    if ((newInputRect.width != newOutRect.width ) || ( newInputRect.height != newOutRect.height))
    {
        isResizeRequired = TRUE;
    }

    if(blitMode == BLITMODE_NO_TRANSPARENT)
    {
        if(isResizeRequired == TRUE)
        {
            blitterOperation =  BLITTER_OPERATION_RESIZE_AREA;
            blitterOp.parameters = &resizeAreaOperation ;
        }
        else
        {
            blitterOperation =  BLITTER_OPERATION_COPY_AREA;
            blitterOp.parameters = &copyAreaOp ;
        }
    }
    else if (blitMode == BLITMODE_TRANSPARENT_BLEND)
    {
        if(isResizeRequired == TRUE)
        {
            blitterOperation =  BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
            blitterOp.parameters = &resizeAndBlendAreaOperation ;
        }
        else
        {
            blitterOperation =  BLITTER_OPERATION_BLEND_AREA;
            blitterOp.parameters = &blendAreaOperation ;
        }
    }

    /* Update the dest blitter operation*/
    Blitter_GetBlitBufferExFromCanvas(DestCanvas,&dstPtrBuff);

    /* Update the src blitter operation*/
    srcPtrBuff.type = BLITTER_BUFFER_TYPE_EX_SURFACE;
    srcPtrBuff.buffer.surface.surfaceId = sourceID;
    UpdateOperationArea(&opArea,&newInputRect,&newOutRect);

    /* Populate the blitter operations and excute it*/
    if((status = blitter_populateOperations(&srcPtrBuff,NULL,&dstPtrBuff,&opArea,0, ALPHA_MAX, 0, blitterOperation ,&blitterOp)) == ERR_DAVINCI_OK)
    {
        status = blitter_executeOperationList(&blitterOp, 1);
        if(status != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DV3,	"Error: Blit excecution status %d", status));
            status = ERR_DAVINCI_NOT_SUPPORTED;
        }
        Blitter_ReleaseCanvas(DestCanvas);/*dest Canvas has been loked while updating dest blitter operation*/
    }

    DBG((CVR_API, MOD_DV3,"Exit: status = %d", status));
#endif
    return status;
}
/*******************************************************************************
 *  Function Name : daVinci2D_HDOSDFlip                                                     *
 *  Description   : This API shall be used to post HD OSD flip event to Graphics refresh task   *
 *  Parameters     : @enable -  signifies whether to enable or disable flip                     *
 *  Returns       : Returns appropriate Davinci Error Code                                           *
 *                                                                                               *
 ******************************************************************************/
int32_t daVinci2D_HDOSDFlip(uint8_t enable)
{
    int32_t status = ERR_DAVINCI_OK;
    OS_STATUS osstatus = OS_NO_ERR;
    OS_EVENT *OSDEventQueue = NULL;
    DBG((CVR_API, MOD_DV3, "daVinci2D_HDOSDFlip Entry, enable = %d\n",enable));
    OSDEventQueue = getPointerToOSDEventQueue();
    if(OSDEventQueue)
    {
            osstatus = OSQPostPayload(OSDEventQueue, GRAPHICS_HDOSD_FLIP_EVENT, &enable, sizeof(enable));
            if (osstatus != OS_NO_ERR)
            {
                DBG((CVR_ERR, MOD_DV3, "daVinci2D_HDOSDFlip:OSQPostPayload Failed osstatus is %d\n", osstatus));
                status = ERR_DAVINCI_FAILED;
            }
    }
    else
    {
            DBG((CVR_ERR, MOD_DV3, "daVinci2D_HDOSDFlip:getPointerToOSDEventQueue returns invalid event queue\n"));
            status = ERR_DAVINCI_FAILED;
    }
    DBG((CVR_API, MOD_DV3, "daVinci2D_HDOSDFlip Exit, status is %d\n", status));
    return status;
}

int32_t daVinci2D_GetCanvasContigMemoryAddress(DavinciCanvas *canvas,
                                                uintptr_t *pSurfaceMem)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;

    if (NULL != canvas && NULL != canvas->driver)
    {
        switch (canvas->driver->type)
        {
            case DRIVER_TYPE_ONSCREEN:
            case DRIVER_TYPE_OFFSCREEN:
            case DRIVER_TYPE_DYNAMIC_SURFACE:
            DBG((CVR_API, MOD_DV3, "daVinci2D_GetCanvasContigMemoryAddress for [%p] canvas->driver->type [DRIVER_TYPE_ONSCREEN]\n", canvas));
            if( NULL != canvas->driverData)
            {
                CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
                if(NULL != cdi)
                {
                    *pSurfaceMem = (uintptr_t)cdi->mem[0];
                    rc = ERR_DAVINCI_OK;
                }
            }
            break;

            case DRIVER_TYPE_DYNAMIC:
            DBG((CVR_API, MOD_DV3, "daVinci2D_GetCanvasContigMemoryAddress for [%p] canvas->driver->type [DRIVER_TYPE_DYNAMIC]\n",canvas));
            {
                canvas->driver->pfGetPointer(canvas, 0, 0, (void **)pSurfaceMem, canvas);
                rc = ERR_DAVINCI_OK;
            }
            break;

            default:
            return ERR_DAVINCI_BADDRIVER;
        }
    }

    DAVINCI_DBG_PRINT_ON_ERROR((rc == ERR_DAVINCI_OK), MOD_DV3);

    return rc;
}
