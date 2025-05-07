/* ***************************************************************************

      Q U I C K S I L V E R   ( c ) 2 0 0 4   N D S   L t d

  Project:          daVinci CDI
  Component:        daVinci Graphics Library for CDI Builds
  CVS Module        middleware/davinciCDI

  $Id: cdi.c,v 1.36 2005/10/26 15:30:50 dykes Exp $

*************************************************************************** */

/* #define DAVINCI_DEBUG_TRACE_CALLS */
/* #define DAVINCI_DEBUG_PROFILE_CALLS */
#include <string.h>
#include <assert.h>

#include "type.h"
/*#include "xtvtypes.h" */
#include "ucos.h"
#include "apitype.h"
#include "apievent.h"
#include "apigui.h"
#include "apigfx.h"
#include "coretask.h"

#include "hditype.h"
#include "hdiosd.h"
#include "hdistill.h"
#include "hdivideo.h"
#include "hdievent.h"

#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinci2d.h"
#include "softwarerender.h"
#include "davinciheap.h"
#include "davincidebug.h"
#include "cdi.h"
#include "davincidriver_proc.h"
#include "dal_init.h"
#include "dal_surface.h"
#include "dal_blitter.h"
#include "dal_flip.h"
#include "davinci_iframedecoder.h"
#include "api_cmm.h" /*APIPseudoAlloc & Free */
#include "coretask.h"  /* OSD_REFRESH_TASK */

#include "xtvtypes.h"
#include "device.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "davinciglob.h"
#include "genutil.h"
#include "covertfp.h"
#include "plane.h"
#include "dal_plane.h"
#include "davinciplane.h"
#include "asyncimagedecode.h" /* asynchronuous image decoding on canvas */
#include "cdi_imagedecoderTask.h"
#if defined (WIN32) && defined (DV3_IMAGE_LOGGER)
#include "imagelogger.h"
#endif


#ifndef WIN32
#undef FEATURE_ANIMAGIK
#endif

#ifdef WIN32
/* Implemented Only for Simulator */
extern HDI_STATUS HDIDecodeToBuffer(void* srcData, int len, void *destBuffer, int x, int y);
#endif

#ifdef FEATURE_ANIMAGIK
#include "davincianimagik.h"

#define MAX_MULTI_OP_SUPPORTED 0

static DavinciCanvas* pAnimCanvas = NULL;

#ifndef FEATURE_ANIMAGIK_V3
static AX_REFRESH_FLAG f_animationPlaneRefreshStatus = AX_REFRESH_NOT_REQUIRED;
#endif

static BOOLEAN f_animationBufferDirty = FALSE;

static uint8_t InitAnimationEngine(void);
static void ReConfigureAnimCanvas(USHORT width, USHORT height);
static int RenderPendingAnimationFrames( void);
static AX_ERROR_CODE HDI_Render (AX_BLIT_STRUCT* aeBlitStructArray, UBYTE numOfOps);
#endif /* FEATURE_ANIMAGIK */

#ifdef GRAPHICS_TWO_SURFACE_MODEL
static void showFingerPrintOnSurface(void);
static void clearFingerPrintOnSurface(void);
#endif
#ifdef OSD_REFRESH_TIMER_USED
#define OSD_REFRESH_TIMEOUT 3
#define NUMBER_OF_MILLISECONDS_PER_OS_TICK (10)
#endif

BOOLEAN g_beginPaint = FALSE;


static uint32_t davinci_cmm_partition_size = 0;

static USHORT f_screen_width = 720;
#ifdef NTSC_LINE_STANDARD_SUPPORTED
static USHORT f_screen_height = 480;
#else
static USHORT f_screen_height = 576;
#endif

/* OnScreen Canvas memory is accessed by both AppTask and as well as RefreshTask,
 * Hence refresh lock is applied on oncsreen canvas operations and refreshTask operations
 */
static DAVINCI_MUTEX_WRAP osdRefreshLock;

#define IFRAME_IDLE     0
#define IFRAME_LOADING  1
#define IFRAME_LOADED   2
#define IFRAME_DECODING 3

#define MAX_OF(a,b)	((a) > (b) ? (a) : (b))
#define MAX_SCREEN_HEIGHT ((uint16_t)f_screen_height)
#define HDI_GET_VALID_HEIGHT(y,h) ((y+h<MAX_SCREEN_HEIGHT)? h : (MAX_SCREEN_HEIGHT-y))
#define EXPECTED_TIME_TAKEN_FOR_HDI_FLIP (4)

/* slide_speed_control needs to be changed w.r.t. the speed of the processor */
/* Modify NUM_SPEED_CONTROL_ELEMENTS and the elements of slide_speed_control[] to control the speed */
#define NUM_SPEED_CONTROL_ELEMENTS (5)
static const int slide_speed_control[NUM_SPEED_CONTROL_ELEMENTS] = {1,1,1,1, 1}; /* Move it once in three times */

#define DEBUG_HDI_C

#define PIXEL_FORMAT_DAVINCI_2_CDI( _X_)  ((_X_) >= DAVINCI_MAX_PIXEL_FORMAT ? -1 : pixel_format_lookup[_X_])

#define OSD1_PRIMARY    (0)
#define OSD1_BACK       (1)
#define OSD1_PAGE0      (4)
#define OSD1_PAGE1      (5)


#define OSD2_PRIMARY    (6)
#define OSD2_BACK       (7)
#define OSD2_PAGE0      (8)
#define OSD2_PAGE1      (9)
#define VIRTUAL_PRIMARY_SURFACE (10)



#define ANIMATION_PAGE OSD2_PRIMARY
#define ALPHA_MAX (255)




#define     MAX_SURFACES_FOR_SET_CLUT (8)

static uint32_t scale_4bit_to_8bit[] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77, 0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
static osd_surface osd1 = { OSD1_PRIMARY, OSD1_BACK, { OSD1_PAGE0, OSD1_PAGE1 }, 0 /* SelectedPage */, 0 /* Dirty */,  0 /*FreezeCount*/, 0 /*Frozen bit*/};

/*TODOU:you need to define this define in makefile or defines.mk */
#ifdef FEATURE_ANIMAGIK
static osd_surface osd2 = { OSD2_PRIMARY, OSD2_BACK, { OSD2_PAGE0, OSD2_PAGE1 }, 0 /* SelectedPage */, 0 /* Dirty */, 0 /*FreezeCount*/, 0 /*Frozen bit*/};
#endif


/* Plane Feature Support */
static uint8_t virtualPrimarySurface = VIRTUAL_PRIMARY_SURFACE;
static uint8_t activePrimarySurface = FALSE ;
static void updateVirtualPrimarySurface(CDISurface *currentActiveSurface);
static BOOLEAN virtualOnScreenSupport(void);
static BOOLEAN twoSurfaceModelSupport(void);
static void displayVirtualPrimarySurface(CDISurface *currentActiveSurface);
static void hideVirtualPrimarySurface(void);
static void createVirtualPrimarySurface(void);
static uint8_t getActivePrimarySurface(void);
static void setActivePrimarySurface(uint8_t primarySurface);
static uint8_t getVirtualPrimarySurface(void);


static int          dirtyRect_UpdatedCount = 0;
static DavinciRect  dirtyRect_Updated = {0,0,0,0};
static DavinciRect  dirtyRect_CurrentRendered = {0,0,0,0};
static int          dirtyRect_RenderedCount = 0;





static uint8_t numSurfacesForSetClut = 0;
static TAG surfacesForSetClut[MAX_SURFACES_FOR_SET_CLUT];

/* surface numbers for OSD
   0-1: unused
   2: OSD1 page 0
   3: OSD2 page 0
   4: OSD1 page 1
   5: OSD2 page 1
*/
static uint8_t hdi_surfaces[6]; /* for HD boxes */
static TAG hdi_tags[6];         /* for SD boxes */
static int hd_osd;
static OSDYUVCOLOUR palette[256];

OSD_FORMATS osd_format;
static int osd_bpp;
static int osd_pixfmt;

static int osd_flip_pending = 0;
static int iframe_decoder_state;
static uint8_t iframe_event;
static OS_EVENT *iframe_sem;
#ifdef GRAPHICS_TWO_SURFACE_MODEL_ENABLE_FLUSH
static uint8_t RefreshBit = 0 ;
#endif
static int osd_updated[2];

OS_EVENT *OSD_EV_QUEUE;

#ifdef GRAPHICS_TWO_SURFACE_MODEL
OSMsg *flipEvent = NULL;
#endif
static uint32_t pixel_format_lookup[ DAVINCI_MAX_PIXEL_FORMAT]={
    0,
    PALETTE,
    ARGB_8888,
    AYUV_8888,
    0xFFFFFFFF,
    0xFFFFFFFF,
    ARGB_4444,
    RGB_565,
    0xFFFFFFFF,
    0xFFFFFFFF ,
    0xFFFFFFFF,
    0xFFFFFFFF,
    0xFFFFFFFF,
    0xFFFFFFFF,
    0xFFFFFFFF,
    0xFFFFFFFF,
    0xFFFFFFFF,
    ARGB_1555,
    ABGR_4444,
    RGBA_4444
};

/* static */  const int32_t hdi2dv_status[8] = { /* TODO - keep this local | Merge -> static removed */
    ERR_DAVINCI_OK,
    ERR_DAVINCI_FAILED,
    ERR_DAVINCI_NOT_SUPPORTED,
    ERR_DAVINCI_UNIMPLEMENTED,
    ERR_DAVINCI_BADDRIVER,
    ERR_DAVINCI_BADPARAM,
    ERR_DAVINCI_FAILED,
    ERR_DAVINCI_NOMEM,
};

static uint8_t fullscreen_osd_status = 0;
static uint8_t firstInit = 0 ;

extern void hdiBlt_UnLock( void);
extern int32_t hdiBlt_Lock( uint16_t timeout );
extern int32_t ReConfigureCDISurface(USHORT width,USHORT height);
extern void DestroyAllCanvases(void);
static void fingerprintSemPend(void);
static void fingerprintSemPost(void);
static void fingerprintSemPendTimeout(uint32_t timeout, uint8_t *err);
void fingerprint_show_internal(uint8_t show);
void fingerprint_destroy_all(void);
static void show_fingerprint(void);
OS_EVENT *fingerprint_sem = NULL;


#define HDI2DV(s) (((s)<8)? hdi2dv_status[s]: ERR_DAVINCI_FAILED)

#ifdef GRAPHICS_ADVANCED_BLITTER_SUPPORT
HDI_BLITTER_CAPS blittercaps;
uint8_t *davinci_cmm_partition = NULL;
#endif

static uint8_t *f_davinciNetfrontContigmem = NULL;
static uint8_t *f_davinciWatermarkContigmem = NULL;
static int f_davinci_netfront_cmm_partition_size = 0;


int32_t
hdi_blit_ex(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
         DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitmode);
int32_t hdi_Fill2DEx(DavinciCanvas *canvas, int32_t x, int32_t y,
                   uint32_t w, uint32_t h, uint32_t color);
static void getSrcAndDestRectForCurentResolution(DavinciRect dirtyRect, CDISurface *cdi, DavinciRect *outPutDestRect ,DavinciRect *outPutSrcRect );



/************************************************************************** */
uint8_t* getNetfrontClientContigMemory(void)
{
    return f_davinciNetfrontContigmem;
}

uint8_t* getWatermarkClientContigMemory(void)
{
    return f_davinciWatermarkContigmem;
}

int32_t getDALPixelFormat(uint32_t davinciPixelFormat)
{
    return PIXEL_FORMAT_DAVINCI_2_CDI(davinciPixelFormat);
}

int32_t HDI_getHdi2Dv(HDI_STATUS status)
{
    return HDI2DV(status);
}

HDI_STATUS CORESetOSDCapability(BOOLEAN osd_625_line, COLOUR_DEPTH colors)
{
    return OK;
}

HDI_STATUS CORESetOSDFormats(OSD_FORMATS formats)
{
    DBG((CVR_MJR, MOD_DAL, "CORESetOSDFormats: Drivers supports OSD Formats 0x%08x\n", formats));

#ifdef GRAPHICS_OSD_PIXEL_FORMAT
    if(formats & GRAPHICS_OSD_PIXEL_FORMAT)
    {
        formats = GRAPHICS_OSD_PIXEL_FORMAT;
    }
#endif

    if(formats & AYUV_8888)
    {
        osd_format = AYUV_8888;
        osd_bpp = 4;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_AYUV;
    }
    else if(formats & ARGB_8888)
    {
        osd_format = ARGB_8888;
        osd_bpp = 4;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_ARGB32_PACKED;
    }
    else if(formats & ARGB_1555)
    {
        osd_format = ARGB_1555;
        osd_bpp = 2;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED;
    }
    else if (formats & RGB_565)
    {
        osd_format = RGB_565;
        osd_bpp = 2;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_RGB565_PACKED;
    }
    else if (formats & ARGB_4444)
    {
        osd_format = ARGB_4444;
        osd_bpp = 2;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED;
    }
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    else if(formats & RGBA_4444)
    {
        osd_format = RGBA_4444;
        osd_bpp = 2;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED;
    }
#endif
    else if (formats & ABGR_4444)
    {
        osd_format = ABGR_4444;
        osd_bpp = 2;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED;
    }
    else
    {
        osd_format = PALETTE;
        osd_bpp = 1;
        osd_pixfmt = DAVINCI_PIXEL_FORMAT_CLUT8;
    }

    DBG((CVR_MJR, MOD_DAL, "Selected OSD Format 0x%08x\n", osd_format));
    return OK;
}

/*

  The Enum STILL_COLOUR_FORMAT is not defined in HDI4 hence removing it.

HDI_STATUS CORESetStillPlaneCapabilities(DEVICE_NO decoder,
                                         STILL_COLOUR_FORMAT formats)
{
    return OK;
}
*/

/*
static void render_osd(osd_surface *osd)
{
    HDI_RECT src = {0, 0, f_screen_width, f_screen_height, osd->pages[osd->page]};
    HDI_RECT dst = {0, 0, f_screen_width, f_screen_height, osd->back};
    osd->dirty = 0;
    HDIOSDBlt(&dst, &src, NULL);
    if(osd->primary == 0)
    {
        src.surface_no = osd->back;
        src.x = 0;
        src.y = 4;
        src.height = 1;
        dst.x = 0;
        dst.y = 0;
        dst.height = 1;
        HDIOSDBlt(&dst, &src, NULL);
        dst.y = 1;
        HDIOSDBlt(&dst, &src, NULL);
        src.y = 0;
        src.height = 2;
        dst.y = 2;
        dst.height = 2;
        HDIOSDBlt(&dst, &src, NULL);
    }
    HDIOSDSurfaceFlip(osd->primary, osd->back, HDI_OSD_FLIP_VSYNC);
    osd_flip_pending = 1;
}
*/

static FingerprintData fp_data={0,0,0,0,NULL,0,0,0,0,NULL};

void fingerprint_init(void * tag, uint16_t x, uint16_t y, uint16_t w,uint16_t h, hDavinciCanvas fingerprint_canvas, uint8_t show_on_fullscreenOSD)
{
    DavinciCanvas *canvas;

    uint32_t  data_size;
    uint8_t *canvas_data;

    fingerprintSemPend();
    canvas      = (DavinciCanvas *)fingerprint_canvas;
    canvas->driver->pfLock(canvas);

    fp_data.tag = tag;
    fp_data.show = 0;

    fp_data.bpp         = canvas->driver->pfBytesPerPixel();
    fp_data.x = x;
    fp_data.y = y;
    fp_data.w = w;
    fp_data.h = h;
    fp_data.showOnFullscreenOSD = show_on_fullscreenOSD;
    canvas->driver->pfGetPointer(canvas, 0,0,(void **)(&canvas_data),canvas);

    /* Allocate memory to store the decoded fingerprint */
    data_size = fp_data.w * fp_data.h * fp_data.bpp;
    fp_data.dataStart = APIPseudoMalloc(data_size);
    memcpy(fp_data.dataStart, canvas_data, data_size);

    fp_data.initialised = 1;
    canvas->driver->pfReleasePointer(canvas);
    canvas->driver->pfUnLock(canvas);
    fingerprintSemPost();
 }

void fingerprint_deinit(TAG tag)
{

    fingerprintSemPend();
    if(fp_data.tag == tag)
    {
        fingerprint_show_internal(0);
        fp_data.initialised = 0;
        fp_data.bpp         = 0;	/* fp_data.canvas->driver->pfBytesPerPixel(); */
        fp_data.x = 0;
        fp_data.y = 0;
        fp_data.w = 0;
        fp_data.h = 0;
        if(fp_data.dataStart) /* Crash on iAPP */
            APIPseudoFree(fp_data.dataStart);
        fp_data.dataStart  = NULL;
    }
    fingerprintSemPost();
}

void fingerprint_destroy_all(void)
{

    fingerprintSemPend();
    fingerprint_show_internal(0);
    fp_data.initialised = 0;
    fp_data.bpp         = 0;    /* fp_data.canvas->driver->pfBytesPerPixel(); */
    fp_data.x = 0;
    fp_data.y = 0;
    fp_data.w = 0;
    fp_data.h = 0;
    if(fp_data.dataStart) /* Crash on iAPP */
        APIPseudoFree(fp_data.dataStart);
    fp_data.dataStart  = NULL;
    fingerprintSemPost();
}

 void fingerprint_show_internal(uint8_t show)
{
    if(!fp_data.initialised)
        return;
    if(show)
    {
#ifdef GRAPHICS_TWO_SURFACE_MODEL
        showFingerPrintOnSurface();
#else
        fp_data.show = 1;
#endif
    }
    else
    {
#ifdef GRAPHICS_TWO_SURFACE_MODEL
        clearFingerPrintOnSurface();
#else
        fp_data.show = 0;
#endif
    }
#ifndef GRAPHICS_TWO_SURFACE_MODEL
    /* No need to set the dirty flag if OSD is running in fullscreen mode */
    if(!fullscreen_osd_status)
    {
        osd1.dirty = 1;
    }
#endif
 }

/* Will be called by GUI/GFX when ever a fullscreen is created or is destroyed */

/* name & prototype change   "set_fullscreen_status(bool)"- Nalini    */
void set_fullscreen_status(uint8_t fullscreen_running)
{
    fullscreen_osd_status = fullscreen_running;
}


void fingerprint_show(uint8_t show)
{
    fingerprintSemPend();
    if(fp_data.initialised == 1)
    {
        fingerprint_show_internal(show);
    }
    fingerprintSemPost();
 }
#ifdef GRAPHICS_TWO_SURFACE_MODEL
static void showFingerPrintOnSurface(void)
{
    uint32_t bpp = 0;
    uint8_t *scan_line_pointer_primary = NULL, *scan_line_pointer_back = NULL ;
    uint32_t i = 0;
    uint8_t *data_line_ptr = NULL;
    HDI_STATUS status = NOT_OK;
    data_line_ptr = fp_data.dataStart;
    if(!fp_data.initialised)
    {
        return;
    }
    bpp = fp_data.bpp;
    for(i=0; i<fp_data.h; i++)
    {
        status = HDIOSDRetrieveSurfacelinePointerXt(osd1.primary, i+fp_data.y  /*line num */,(void **)(&scan_line_pointer_primary));
        status |= HDIOSDRetrieveSurfacelinePointerXt(osd1.back, i+fp_data.y  /*line num */,(void **)(&scan_line_pointer_back));
        if(status == OK)
        {
            memcpy(scan_line_pointer_primary+(fp_data.x*bpp), data_line_ptr, fp_data.w*bpp);
            memcpy(scan_line_pointer_back+(fp_data.x*bpp), data_line_ptr, fp_data.w*bpp);
        }
        data_line_ptr += fp_data.w*bpp;
    }
}
static void clearFingerPrintOnSurface(void)
{
    uint32_t bpp = 0;
    uint8_t *scan_line_pointer_primary = NULL, *scan_line_pointer_back = NULL ;
    uint32_t i = 0;
    uint8_t *data_line_ptr = NULL;
    HDI_STATUS status = NOT_OK;
    data_line_ptr = fp_data.dataStart;
    if(!fp_data.initialised)
    {
        return;
    }
    bpp = fp_data.bpp;
    for(i=0; i<fp_data.h; i++)
    {
        status = HDIOSDRetrieveSurfacelinePointerXt(osd1.primary, i+fp_data.y  /*line num */,(void **)(&scan_line_pointer_primary));
        status |= HDIOSDRetrieveSurfacelinePointerXt(osd1.back, i+fp_data.y  /*line num */,(void **)(&scan_line_pointer_back));
        if(status == OK)
        {
            memset(scan_line_pointer_primary + (fp_data.x*bpp), 0x00, fp_data.w*bpp);
            memset(scan_line_pointer_back + (fp_data.x*bpp), 0x00, fp_data.w*bpp);
        }
        data_line_ptr += fp_data.w*bpp;
    }
 }
#endif
static void show_fingerprint(void)
{
    uint32_t bpp;
    uint8_t *scan_line_pointer;
    uint32_t i;
    uint8_t *data_line_ptr= NULL;
    HDI_STATUS status = NOT_OK;

    data_line_ptr = fp_data.dataStart;

    if(!fp_data.initialised)
    {
        return;
    }
    bpp = fp_data.bpp;
    DBG((CVR_FRQ, MOD_STT, "fingerprint Showed"));
    for(i=0; i<fp_data.h; i++)
    {
        status = HDIOSDRetrieveSurfacelinePointerXt(osd1.back, i+fp_data.y  /*line num */,(void **)(&scan_line_pointer));
        if(status == OK)
        {
            memcpy(scan_line_pointer+(fp_data.x*bpp), data_line_ptr, fp_data.w*bpp);
            data_line_ptr+= fp_data.w*bpp;
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "show_fingerprint:HDIOSDRetrieveSurfacelinePointerXt failed status=%d\n",status));
            break ;
        }

    }
}


#ifdef FEATURE_ANIMAGIK
/* Used in MHDK for animations  */
static void render_osd_surface_with_animation(osd_surface *osd)
{
    HDI_BLITTER_PARAM src = {0};
    HDI_BLITTER_PARAM dst = {0};
	HDI_RECT src_rect = {0};
	HDI_RECT dst_rect = {0};
    uint8_t err = 0;
    HDI_STATUS s = NOT_OK;
    CDISurface *surface = NULL;
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
    DavinciRect dirtyRect = {0,0,f_screen_width,f_screen_height};

    src.width = f_screen_width;
    dst.width = f_screen_width;
    src.height= f_screen_height;
    dst.height= f_screen_height;
    src.global_alpha = 255;
    dst.global_alpha = 255;
    src.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE;
    src.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE;

    err = hdiBlt_Lock(0);

    src_rect.x              = src.x;
    src_rect.y              = src.y;
    src_rect.width          = src.width;
    src_rect.height         = src.height;


    dst_rect.x              = dst.x;
    dst_rect.y              = dst.y;
    dst_rect.width          = dst.width;
    dst_rect.height         = dst.height;
    dst_rect.surface_no     = dst.blitter_buffer.surface.surface_number = osd->back;

		src_rect.surface_no = src.blitter_buffer.surface.surface_number = osd->pages[osd->page];


    /* Fullscreen copy from Onscreen to back buffer */
    s = HDIOSDBlt(&dst_rect, &src_rect, NULL);
    if ( s != OK )
    {
        DBG((CVR_ERR, MOD_DAL, "render_osd_surface_with_animation:HDIOSDBlt1 failed s=%d\n",s));
    }
    /* If there is an active animation object on animation plane, blend animation plane contents
       with backbuffer using blit mode HDI_BLIT_MODE_BLEND_SRC_OVER */
    if(f_animationBufferDirty == TRUE)
    {
        src.blitter_buffer.surface.surface_number = ANIMATION_PAGE;
        /* Blend animations to back-buffer (i.e., on top of already copied Onscreen Contents */
        s = HDIOSDBltEx(&dst, &src, HDI_BLIT_MODE_BLEND_SRC_OVER, 0, 0);
        if ( s != OK )
        {
            DBG((CVR_ERR, MOD_DAL, "render_osd_surface_with_animation:HDIOSDBltEx failed s=%d\n",s));
        }
    }
    appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    while (appPlaneGroup != NULL)
    {
        plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
        surface = DavinciPlane_getSurfaceFromPlane(plane);
        while (surface != NULL)
        {
            DavinciRect outPutDestRect = {0} , outPutSrcRect = {0};
            getSrcAndDestRectForCurentResolution(dirtyRect, surface, &outPutDestRect ,&outPutSrcRect);
            src.x = outPutSrcRect.x;
            src.y = outPutSrcRect.y;
            src.width = outPutSrcRect.width;
            src.height= outPutSrcRect.height;
            dst.x = outPutDestRect.x;
            dst.y = outPutDestRect.y;
            dst.width = outPutDestRect.width;
            dst.height= outPutDestRect.height;
            src.blitter_buffer.surface.surface_number = surface->surfaceId;
            s = HDIOSDBltEx(&dst, &src, HDI_BLIT_MODE_BLEND_SRC_OVER, 0, 0);
            if ( s != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "render_osd_surface_with_animation:HDIOSDBltEx failed s=%d\n",s));
            }
            plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
            surface = DavinciPlane_getSurfaceFromPlane(plane);
        }
        appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    }

    osd->dirty = 0;
	 /* Avoids un-necessary sem-pends within OSD Refresh Task
       Of course, we may mis-fingerprint for 30ms some times (this is very rare)
    */

    if( (fp_data.show == 1) && (s==OK))
    {
        DBG((CVR_FRQ, MOD_DAL, "function: render_osd_surface. About to display fingerprints"));
        fingerprintSemPendTimeout(1, &err); /* Kept it here (inside the if() to avoid fingerprint overhead even if fingerprint is not received */
        /* Display Fingerprint on back buffer*/
        if( fp_data.show == 1 && err == 0 ) /*Perfect check after the semaphore lock*/
        {

            show_fingerprint();
        }
        if (err ==0)
            fingerprintSemPost(); /* release sem if the previous pend was successful */
    }
    if ( s == OK )
    {
        src_rect.surface_no = osd->back;
        dst_rect.surface_no = osd->primary;
        s = HDIOSDBlt(&dst_rect, &src_rect, NULL);
        if ( s == OK )
        {
            s = HDIOSDSurfaceFlush(&dst_rect);
            if ( s != OK )
            {
               DBG((CVR_ERR, MOD_DAL, "render_osd_surface_with_animation:HDIOSDSurfaceFlush failed s=%d\n",s));
            }
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "render_osd_surface_with_animation:HDIOSDBlt2 failed s=%d\n",s));
        }
    }
	hdiBlt_UnLock();
}
#endif

static void render_osd_surface(osd_surface *osd)
{
    HDI_RECT src = {0, 0, 0, 0, 0};
    HDI_RECT dst = {0, 0, 0, 0, 0};
    uint8_t err=0;
    HDI_STATUS s = NOT_OK ;
    src.surface_no = osd->pages[osd->page];
    dst.surface_no = osd->back;                     /* Bala - BUILD - compiler in pass1 throws an error */

    osd->dirty = 0;
    src.width = f_screen_width;
    dst.width = f_screen_width;
    src.height= f_screen_height;
    dst.height= f_screen_height;

    err = hdiBlt_Lock(0);


    HDIOSDBlt(&dst, &src, NULL);
    hdiBlt_UnLock();

    /* Avoids un-necessary sem-pends within OSD Refresh Task
       Of course, we may mis-fingerprint for 30ms some times (this is very rare)
    */
    if( fp_data.show == 1 )
    {
        DBG((CVR_MJR, MOD_DAL, "function: render_osd_surface. About to display fingerprints"));
        fingerprintSemPendTimeout(1, &err); /* Kept it here (inside the if() to avoid fingerprint overhead even if fingerprint is not received */
        /* Display Fingerprint on back buffer*/
        if( fp_data.show == 1 && err == 0 ) /*Perfect check after the semaphore lock*/
        {

            show_fingerprint();
        }
        if (err ==0)
            fingerprintSemPost(); /* release sem if the previous pend was successful */
    }

    s = HDIOSDSurfaceFlip(osd->primary, osd->back, HDI_OSD_FLIP_VSYNC);
    if (s == OK )
    {
        osd_flip_pending = 1;
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "render_osd_surface:HDIOSDSurfaceFlip failed s=%d\n",s));
    }
}


/*
    SourceCanvas can only be either off-screen or on-screen.
    (Dynamic canvas should NOT be used)
*/
static int32_t
blit_on_surface(UBYTE dest_surface_no, int32_t dx, int32_t dy,
         DavinciCanvas *src, int32_t sx, int32_t sy, int32_t w, int32_t h)
{
    CDISurface *scdi = src->driverData->implementationData;

    HDI_RECT sr, dr;
    HDI_STATUS s;

    sr.x = sx + src->driverData->x;
    sr.y = sy + src->driverData->y;
    sr.width = w;
    sr.height = HDI_GET_VALID_HEIGHT(sr.y,h);
    sr.surface_no = scdi->surfaceId;

    dr.x = dx ;
    dr.y = dy ;
    dr.width = w;
    dr.height = HDI_GET_VALID_HEIGHT(dy, h);
    dr.surface_no = dest_surface_no;

    s = HDIOSDBlt(&dr, &sr, NULL);
    if ( s != OK )
    {
        DBG((CVR_ERR, MOD_DAL, "blit_on_surface:HDIOSDBlt failed s=%d\n",s));
    }

    return HDI2DV(s);
}

static int32_t
clear_surface(UBYTE dest_surface_no, int32_t dx, int32_t dy, int32_t w, int32_t h)
{

    HDI_RECT   dr;
    HDI_STATUS s = NOT_OK;
    OSDYUVCOLOUR yuva_transp= {0,0,0,0};  /* Transperent Colour */

    dr.x = dx ;
    dr.y = dy ;
    dr.width = w;
    dr.height = h;
    dr.surface_no = dest_surface_no;
    s = HDIOSDBlt(&dr, NULL, &yuva_transp);
    if (s!= OK)
    {
        DBG((CVR_ERR, MOD_DAL, "clear_surface:HDIOSDBlt failed s=%d\n",s));
    }

    return HDI2DV(s);
}

static void OSDSlideUp(OSDREFRESH_PL_SLIDE_OSD_AREA *slide_area)
{
    uint32_t first_time = 1;
    int ctrl = 0;
    int position = MAX_SCREEN_HEIGHT - 1 - slide_area->osdarea->y_start;
    HDI_RECT primary_rect;

    primary_rect.x = slide_area->osdarea->x_start;
    primary_rect.y = slide_area->osdarea->y_start;
    primary_rect.width = slide_area->osdarea->width;
    primary_rect.height = MAX_SCREEN_HEIGHT - 1 - slide_area->osdarea->y_start;;
    primary_rect.surface_no = osd1.primary ;

    while(1)
    {
        ctrl++;
        ctrl = ctrl%NUM_SPEED_CONTROL_ELEMENTS;
        if(slide_speed_control[ctrl])
        {
            position = position - slide_speed_control[ctrl];

            if(position <= 0)
            {
                /* Finish Sliding */
                break;
            }

            if(!first_time && ((slide_area->osdarea->y_start + slide_area->osdarea->height + position) < MAX_SCREEN_HEIGHT))
            {
                clear_surface(osd1.primary, slide_area->osdarea->x_start, slide_area->osdarea->y_start + slide_area->osdarea->height + position, slide_area->osdarea->width, slide_speed_control[ctrl]/*slide_area->osdarea->height*/);
            }
        }
        /* Show the OSD Banner at the calculated position */
        blit_on_surface(osd1.primary, slide_area->osdarea->x_start, position + slide_area->osdarea->y_start, slide_area->offscreen_canvas, slide_area->offscreen_osdarea->x_start, slide_area->offscreen_osdarea->y_start, slide_area->offscreen_osdarea->width, slide_area->offscreen_osdarea->height);

        HDIOSDSurfaceFlush(&primary_rect);

    }

    /* Sliding is complete. So, blit banner on OSD1 at the actual position */
    blit_on_surface(osd1.pages[osd1.page], slide_area->osdarea->x_start , slide_area->osdarea->y_start, slide_area->offscreen_canvas, slide_area->offscreen_osdarea->x_start, slide_area->offscreen_osdarea->y_start, slide_area->offscreen_osdarea->width, slide_area->offscreen_osdarea->height);

    /* Show on back buffer; This is useful if sliding is done before surface flip by the drivers  */
    blit_on_surface(osd1.back, slide_area->osdarea->x_start , slide_area->osdarea->y_start, slide_area->offscreen_canvas, slide_area->offscreen_osdarea->x_start, slide_area->offscreen_osdarea->y_start, slide_area->offscreen_osdarea->width, slide_area->offscreen_osdarea->height);

    /* Show on primary at the right positin */
    blit_on_surface(osd1.primary, slide_area->osdarea->x_start , slide_area->osdarea->y_start, slide_area->offscreen_canvas, slide_area->offscreen_osdarea->x_start, slide_area->offscreen_osdarea->y_start, slide_area->offscreen_osdarea->width, slide_area->offscreen_osdarea->height);

    /* HDIOSDSurfaceFlush()  to be used here */
    HDIOSDSurfaceFlush(&primary_rect);

}

static void OSDSlideDown(OSDREFRESH_PL_SLIDE_OSD_AREA *slide_area)
{
    /*Slides down using the back buffer */
    int ctrl = 0;
    int position = 0;
    HDI_RECT primary_rect;

    primary_rect.x = slide_area->osdarea->x_start;
    primary_rect.y = slide_area->osdarea->y_start;
    primary_rect.width = slide_area->osdarea->width;
    primary_rect.height = MAX_SCREEN_HEIGHT - 1 - slide_area->osdarea->y_start;;
    primary_rect.surface_no = osd1.primary ;

    /* Clear the banner from the on-screen and back-buffer, so that, any osd-refresh/flips from now on will not copy the banner to the primary */

    /* Clear osd1 */
    clear_surface(osd1.pages[osd1.page], slide_area->osdarea->x_start, slide_area->osdarea->y_start, slide_area->osdarea->width, slide_area->osdarea->height);

    /* Clear backbuffer surface, so that no pending flips will cause jerks in the sliding */
    clear_surface(osd1.back, slide_area->osdarea->x_start, slide_area->osdarea->y_start, slide_area->osdarea->width, slide_area->osdarea->height);

    /* do the sliding */
    while(1)
    {

        if(position+slide_area->osdarea->y_start >= MAX_SCREEN_HEIGHT)
        {
            /* Finish Sliding */
            break;
        }

        ctrl++;
        ctrl = ctrl%NUM_SPEED_CONTROL_ELEMENTS;

        /* Clear the top few lines */
        if(slide_speed_control[ctrl])
        {
            /* clear the few top lines */
            position = position + slide_speed_control[ctrl];
            clear_surface  (osd1.primary, slide_area->osdarea->x_start, slide_area->osdarea->y_start + position - slide_speed_control[ctrl] ,slide_area->osdarea->width, slide_speed_control[ctrl] );
        }

        /* Now copy the banner some lines down relative to the previous banner position */
        blit_on_surface(osd1.primary, slide_area->osdarea->x_start, slide_area->osdarea->y_start + position, slide_area->offscreen_canvas, slide_area->offscreen_osdarea->x_start, slide_area->offscreen_osdarea->y_start, slide_area->osdarea->width, slide_area->osdarea->height);

        HDIOSDSurfaceFlush(&primary_rect);
    }

    /* Clear the remaining part, if any */
    clear_surface(osd1.primary, slide_area->osdarea->x_start, slide_area->osdarea->y_start + position  ,slide_area->osdarea->width, MAX_SCREEN_HEIGHT - (slide_area->osdarea->y_start + position ));

    HDIOSDSurfaceFlush(&primary_rect);
}

#define SLIDE_DEBUG_ENABLED
void ActionSlideArea(OSDREFRESH_PL_SLIDE_OSD_AREA *slide_area)
{
    int time_start = 0;
    time_start = OSTimeGet();

    /* Wait for any osd-flip that is pending */
    /* Don't wait too long... */
    if(osd_flip_pending)
    {
        OSTimeDly(EXPECTED_TIME_TAKEN_FOR_HDI_FLIP); /* wait for a few (five) ticks */
        /* If flip doesn't happen within this time, a small flick will be displayed once during sliding, which is hardly noticeable */

    }

    if(slide_area->direction == OSD_SLIDE_DOWN)
    {
        OSDSlideDown(slide_area);
    }
    else
    {
        OSDSlideUp(slide_area);
    }
}
void OSDRefreshTask(void *p)
{
    OS_STATUS err;
    uint8_t uberr;
    uint32_t event = 0;
    PL_DRAW_STILL_PICT_STATUS pict_status;
    OSMsg *msg = NULL;
    USHORT time_out=0;

    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &uberr);
    OSSemPost(task_sync_sem);

    iframe_sem = OSSemCreate(1);

    #ifdef OSD_REFRESH_TIMER_USED
    time_out = OSD_REFRESH_TIMEOUT;
    #endif

    #ifdef WIN32
    CDIGraphicsDevices_Init();
    #endif


    for(;;)
    {
        OSDREFRESH_PL_SLIDE_OSD_AREA *pl_slide = NULL;

        /* TODO: Refresh Timeout needs to be corrected */
        msg = OSQPend(OSD_EV_QUEUE, time_out, &uberr);
        err = (uint16_t)uberr;


        if( ( err != OS_TIMEOUT ) && ( msg != NULL ) )
        {
            uint8_t IsRefreshNeeded = 0;

            event = msg->msg_ev;

            switch(event)
            {
                case HDI_EV_OSD_FLIP:
                {
#ifdef GRAPHICS_TWO_SURFACE_MODEL
                    OSSyncResponse(NULL, 0 ,  flipEvent->mailbox , OSGetTaskID(), flipEvent->source_id,  ERR_DAVINCI_OK  /*success */ , flipEvent->mb_count);
                    OSFreeMsgBuffer(flipEvent);
#else
                    osd_flip_pending = 0;
                    err = OS_TIMEOUT;
#endif
                }
                break;

#ifdef GRAPHICS_TWO_SURFACE_MODEL
                case OSDREFRESH_EV_FLIP:
                {
                    uint32_t  rc = ERR_DAVINCI_OK;

                    rc = HDIOSDSurfaceFlip (hdi_surfaces[OSD1_P0_INDEX] , hdi_surfaces[OSD1_P1_INDEX],HDI_OSD_FLIP_VSYNC);
                    if ( rc == OK )
                    {
                        flipEvent = msg;
                        msg=NULL ;
                    }
                    else
                    {
                        OSSyncResponse(NULL, 0 , msg->mailbox , OSGetTaskID(), msg->source_id,  ERR_DAVINCI_FAILED /*FLIP failed */ , flipEvent->mb_count);
                        DBG((CVR_ERR, MOD_DAL, "Flip Failed"));
                    }
                }
                break;
#endif

                case HDI_EV_FRAME_LOAD_COMPLETE_XT:
                {
                    if(iframe_decoder_state == IFRAME_LOADING)
                    {
                        /* Do this only if state is IFRAME_LOADING to avoid
                           confusion from stray events. */
                        iframe_decoder_state = IFRAME_LOADED;
                        OSSemPost(iframe_sem);
                    }
                }
                break;

                case HDI_EV_STILL_I_FRAME_DECODED_XT:
                {
                    iframe_decoder_state = IFRAME_IDLE;
                    OSSemPost(iframe_sem);
                    pict_status.status = OK;
                    pict_status.event_qualifier = iframe_event;
                    OSQPostPayload(APP_EV_QUEUE, EV_DRAW_STILL_PICT_STATUS,
                                   &pict_status, sizeof(pict_status));
                }
                break;

                case OSDREFRESH_EV_SLIDE_OSD_AREA:
                {
                    pl_slide   = (OSDREFRESH_PL_SLIDE_OSD_AREA *)msg->msg_pl;
                    ActionSlideArea(pl_slide);
                    OSSyncResponse(NULL, 0 ,  msg->mailbox , OSGetTaskID(), APP_TASK,  0 /*No event needs to be sent back */ , msg->mb_count);
                    IsRefreshNeeded = 1;
                }
                break;
            }

            if (msg)
            {
                OSFreeMsgBuffer(msg);
            }

            /* The event has been handled. If OSDRefresh is not required, go and wait for the next event */
            if ( !IsRefreshNeeded )
            {
                /* TODO: Refresh Timeout needs to be corrected */
                continue;
            }

        }

        cdi_refreshLock(0);

        if (osd1.isFrozen == FALSE)
        {
            hdiTransition_Lock(0);
#ifdef FEATURE_ANIMAGIK
            RenderPendingAnimationFrames();
#endif  /* FEATURE_ANIMATIX */

#ifndef GRAPHICS_TWO_SURFACE_MODEL
           if (!osd_flip_pending && (osd1.dirty ) )
           {
                    /*DavinciPlane_getActiveDynamicSuraceDirtyStatus() :also resets dirty bit if it was set */
                    #ifdef FEATURE_ANIMAGIK
                    render_osd_surface_with_animation(&osd1);
                    #else
                    render_osd_surface(&osd1);  /*  decide in this function, which surface to Blit from (either osd1 in EPG case, or browser surface, in Browser Case)*/
                    #endif
           }
#else
    if((virtualOnScreenSupport() == TRUE) && (twoSurfaceModelSupport() == TRUE) && (osd1.dirty))
    {
        CDISurface *visibleSurface = DavinciPlane_getTopMostVisibleSurface();

        /* (visibleSurface != NULL) && (getActivePrimarySurface() != getVirtualPrimarySurface())
           Means current active surface is EPG , Overlay needs to be shown now
           Transition from EPG to Overlay surface
        */
		if((visibleSurface != NULL) && (getActivePrimarySurface() != getVirtualPrimarySurface()))
        {
               /* Attach Virtual Primary Surface*/
               displayVirtualPrimarySurface(visibleSurface);
        }
        else
        {

           /* visibleSurface != NULL and ActivePrimarySurface == getVirtualPrimarySurface()
              There is some update on the visibleSurface,need to copy to Overlay Primary surface*/
            if(visibleSurface != NULL)
            {
                /* Update Virtual Primary surface */
                updateVirtualPrimarySurface(visibleSurface);
            }
			else
            {
                /* visibleSurface == NULL and ActivePrimarySurface == getVirtualPrimarySurface()
                   visibleSurface is hidden/destroyed, Transition from Overlay Primary surface
                   to EPG primary surface*/
                /* Detach Virtual Primary Surface*/
                hideVirtualPrimarySurface();
            }
        }
        osd1.dirty = 0 ;
    }
#endif
           hdiTransition_UnLock();
        }
        cdi_refreshUnLock();

#ifdef GRAPHICS_TWO_SURFACE_MODEL_ENABLE_FLUSH
        if ( RefreshBit == 1 )
        {
            HDI_RECT primary_rect = {0, 0, 0, 0, 0};
            RefreshBit = 0;
            primary_rect.x = 0;
            primary_rect.y = 0;
            primary_rect.width = f_screen_width;
            primary_rect.height = f_screen_height;
            primary_rect.surface_no = osd1.primary;
            HDIOSDSurfaceFlush(&primary_rect);
        }
#endif
        GRAPHICS_PERFORMANCE_REPORT_TRIGGER;
    } /* End of Task loop */
}

/* To detect whether the HD functions are available we call
   HDIOSDGetVRAM with invalid arguments.  If the HD functions are
   available, the return value will be PARAMETER_ERROR, otherwise
   FEATURE_NOT_SUPPORTED will be returned. */
static int detectHD(void)
{
     HDI_STATUS s = NOT_OK ;
     UBYTE os_err;
    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &os_err);
    OSSemPost(driver_sync_sem);
     s = HDIOSDGetVRAM(0, 0, 0, 0, 0); /* invalid */
    return s == PARAMETER_ERROR;
}


static int
init_osd(osd_surface *osd,uint8_t bFillSurface)
{
    HDI_STATUS s = NOT_OK ;
    HDI_RECT r = { 0, 0, 0, 0, 0};
    uint32_t black = 0;
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_MJR, MOD_DAL, "init_osd"));
    r.width = f_screen_width;
    r.height = f_screen_height;

    s  = HDIOSDGetVRAM(osd->primary, osd_format, f_screen_width, f_screen_height, HDI_PRIMARY);
    s |= HDIOSDGetVRAM(osd->back, osd_format, f_screen_width, f_screen_height, HDI_BACKBUFFER);

    if(osd_format == PALETTE)
    {
        s |= HDIOSDSetSurfacePalette(osd->primary, palette);
    }

#ifdef GRAPHICS_TWO_SURFACE_MODEL
    r.surface_no = osd->primary; /* Onscreen is same as primary in two surface model */
#else
    r.surface_no = osd->pages[0]; /* onscreen is page 0 */

    s |= HDIOSDGetVRAM(osd->pages[0], osd_format, f_screen_width,f_screen_height, HDI_SECONDARY);
    s |= HDIOSDGetVRAM(osd->pages[1], osd_format, f_screen_width,f_screen_height, HDI_SECONDARY);
#endif
    if ( s == OK )
    {
        s |= HDIOSDSetSurfaceBaseXt(0, osd->primary);
        s |= HDIOSDSetSurfaceBaseXt(0, osd->back);
        if ( s != OK )
        {
            DBG((CVR_ERR, MOD_DAL, "init_osd:HDIOSDSetSurfaceBaseXt Failed for Primay Surface/Back Buffer s=%d\n", s));
        }
    }
    else
    {
        DBG((CVR_ERR, MOD_DAL, "init_osd: HDIOSDGetVRAM: Atleast one surface creation failed s=%d\n", s));
    }

    if(bFillSurface && s == OK)
    {
        s = HDIOSDBlt(&r, NULL, &black); /* Present application a clean onscreen */
        osd->dirty = 1;
        if( s != OK)
        {
            DBG((CVR_ERR, MOD_DAL, "init_osd: Onscreen clearing failed : HDIOSDBlt status=%d\n", s));
        }
    }
    rc = HDI2DV(s);
    DBG((CVR_MJR, MOD_DAL, "init_osd - status:0x%0X", rc));
    return rc;
}

int32_t cdi_start(int32_t *pwidth, int32_t *pheight,uint8_t bFillSurface)
{
    uint8_t surface_list[2];
    YUV_COLOUR black = { 0, 0x80, 0x80 };
    HDI_STATUS s = NOT_OK;
    int32_t rc = ERR_DAVINCI;

    DBG((CVR_MJR, MOD_DAL, "cdi_start"));

    f_screen_width = daVinci3_GetCurrentOSDWidth();
    f_screen_height = daVinci3_GetCurrentOSDHeight();

    /* Check Whether Driver supports DV3 only once */
    if ( firstInit == 0 )
    {
        hd_osd = detectHD();
        firstInit++ ;
    }


    if(hd_osd)
    {
        rc = init_osd(&osd1, bFillSurface);
        if (rc != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "cdi_start:init_osd failed for osd1 rc=0x%x\n", rc));
        }
#ifdef FEATURE_ANIMAGIK
        rc = init_osd(&osd2,bFillSurface);
        if (rc != ERR_DAVINCI_OK)
        {
            DBG((CVR_ERR, MOD_DAL, "cdi_start:init_osd failed for osd2 rc=0x%x\n", rc));
        }
        surface_list[0] = osd2.primary;
        surface_list[1] = osd1.primary;
        s = HDIOSDSetSurfaceZOrder(0, 2, surface_list);
#endif
        if((virtualOnScreenSupport() == TRUE) && (twoSurfaceModelSupport() == TRUE))
        {
            createVirtualPrimarySurface();
            setActivePrimarySurface(osd1.primary);
        }



#ifdef GRAPHICS_TWO_SURFACE_MODEL
        hdi_surfaces[OSD1_P0_INDEX] = osd1.primary;
        hdi_surfaces[OSD1_P1_INDEX] = osd1.back;
#else
        hdi_surfaces[OSD1_P0_INDEX] = osd1.pages[0];
        hdi_surfaces[OSD1_P1_INDEX] = osd1.pages[1];
#ifdef FEATURE_ANIMAGIK
        hdi_surfaces[OSD2_P0_INDEX] = osd2.pages[0];
        hdi_surfaces[OSD2_P1_INDEX] = osd2.pages[1];
        hdi_surfaces[ANIM_INDEX] = ANIMATION_PAGE;
#endif

#endif

        setGraphicsCMMPartitionSize(GRAPHICS_CMM_MEMORY_SIZE + GRAPHICS_CANVAS_CACHE_RESERVED_SIZE);
        setNetFrontCMMPartitionSize(GRAPHICS_NETFRONT_MEMORY_SIZE);
#ifdef GRAPHICS_ADVANCED_BLITTER_SUPPORT
        s = HDIOSDGetBlitterCapability ( osd_format, &blittercaps);
        s = HDIOSDGetVRAMEx((getGraphicsCMMPartitionSize()+ getNetFrontCMMPartitionSize()) , &davinci_cmm_partition);
        if (s != OK)
        {
            DBG((CVR_ERR, MOD_DAL, "cdi_start: davinci_cmm_partition: Allocation FAILED size=%d\n", getGraphicsCMMPartitionSize() + getNetFrontCMMPartitionSize()));
        }
        else
        {
            f_davinciNetfrontContigmem = davinci_cmm_partition + getGraphicsCMMPartitionSize();
        }
#endif
    }
    else
    {
        /* TODO: Remove this block, as we are not going to support OSD Areas any more */
        HDICreateOSDArea(0, 0, f_screen_width, f_screen_height,
                         TWO_FIVE_SIX_COLOURS, palette, &hdi_tags[2]);
        /* Changes for displaying OffScreen Contents */
        HDICreateOSDArea(0x8000, 0x8000, f_screen_width, f_screen_height,
                         TWO_FIVE_SIX_COLOURS, palette, &hdi_tags[4]);
        hdi_tags[3] = hdi_tags[2];
        hdi_tags[5] = hdi_tags[4];
    }

    *pwidth = f_screen_width;
    *pheight = f_screen_height;

    DBG((CVR_MJR, MOD_DAL, "cdi_start - status:0x%0X", rc));
    return rc;
}

int32_t cdi_stop( void )
{
    DBG((CVR_MJR, MOD_DAL, "cdi_stop - doing nothing here"));
    DBG((CVR_MJR, MOD_DAL, "cdi_stop - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/* ************************************************************************ */

static
void addFDToSetClutList(TAG area)
{
    surfacesForSetClut[numSurfacesForSetClut++] = area;
}

static
void removeFDFromSetClutList(TAG area)
{
    int i;
    if (numSurfacesForSetClut > MAX_SURFACES_FOR_SET_CLUT)
    {
        return;
    }
    for ( i = 0; i < numSurfacesForSetClut; i ++ )
    {
        if ( surfacesForSetClut[i] == area )
        {
            for ( ; i < (numSurfacesForSetClut - 1); i ++ )
                surfacesForSetClut[i] = surfacesForSetClut[i+1];
            numSurfacesForSetClut--;
            break;
        }
    }
}

/* *******************************************************************************
 *
 * Generic daVinci Driver creation from surface.
 *
 * Can handle the following surface formats ( in order of preference ) :-
 *
 * PIXEL_FORMAT_ARGB32_PACKED   -   memory mapped framebuffer
 * PIXEL_FORMAT_CLUT8           -   memory mapped framebuffer
 * PIXEL_FORMAT_ARGB32_PACKED   -   file system interface
 * PIXEL_FORMAT_CLUT8           -   file system interface
 *
 ****************************************************************************** */

static
void zap( CDISurface *THIS )
{
    DBG((CVR_MJR, MOD_DAL, "zap"));
    if(!hd_osd)
        removeFDFromSetClutList(THIS->hditag);

    if ( THIS->readModifyWriteBuffer != NULL )
        daVinciHEAP_free( THIS->readModifyWriteBuffer );
    THIS->mem[0] = NULL;
    THIS->hditag = NULL;
    THIS->surfaceId = -1;
    DBG((CVR_MJR, MOD_DAL, "<<zap"));
}

static HDI_STATUS getscanlinepointers_sd(CDISurface *THIS)
{
    HDI_STATUS err = NOT_OK;
    int i;

    for (i = 0; i < THIS->pixHeight; i++)
    {
        err = HDIOSDRetrieveScanlinePointer(THIS->hditag, i, &THIS->mem[i]);
        if (err != OK)
        {
            DBG((CVR_ERR, MOD_DAL, "HDIOSDRetrieveScanlinePointer: %d", err));
            THIS->mem[0] = NULL;
            break;
        }
        memset(THIS->mem[i], 0, THIS->pixWidth * THIS->bytes_per_pixel);
    }

    return HDI2DV(err);
}

static int32_t getscanlinepointers_hd(CDISurface *THIS)
{
    HDI_STATUS err = NOT_OK;
    int i;

    for (i = 0; i < THIS->pixHeight; i++)
    {
        err = HDIOSDRetrieveSurfacelinePointerXt(THIS->surfaceId, i,
                                                 &THIS->mem[i]);
        if (err != OK)
        {
            DBG((CVR_ERR, MOD_DAL, "getscanlinepointers_hd:HDIOSDRetrieveSurfacelinePointerXt err=%d",err));
            THIS->mem[0] = NULL;
            break;
        }
        memset(THIS->mem[i], 0, THIS->pixWidth * THIS->bytes_per_pixel);
    }

    return HDI2DV(err);
}

/******************************************************************************
 * Called by stillplane, videoplane or osd to initialise a surface
 * structure . e.g. osd1
 *
 * Params:  THIS        An empty surface structure
 *          w, h        Surface size
 *          sidx        STILL = 0, VIDEO = 1, OSD1 = 2, OSD2 = 3
 *                      Index into surface_list, blender Z position and
 *                      davinci_personality.surfaces
 *
 *****************************************************************************/
int32_t CDISurface_new(CDISurface *THIS, int32_t w, int32_t h, int sidx)
{
    int32_t     rc = ERR_DAVINCI_OK;
    int         i;
    BOOLEAN staticSurface = FALSE;
    DBG((CVR_MJR, MOD_DAL, "CDISurface_new(%d, %d, %d)", w, h, sidx));
    THIS->surfaceIdx = sidx;
    THIS->pixWidth = w;
    THIS->pixHeight = h;
    THIS->mem[0] = NULL;
    THIS->globalAlphaMax = 255;
    THIS->input.x = 0;
    THIS->input.y = 0;
    THIS->input.w = w;
    THIS->input.h = h;
    THIS->output = THIS->input;

    switch(sidx){
    case STILL_INDEX:
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_CbYCrY;
        break;
    case VIDEO_INDEX:
        THIS->pixelFormat = DAVINCI_PIXEL_FORMAT_YUV420_MB;
        break;
    case OSD1_P0_INDEX:
    case OSD1_P1_INDEX:

    case OSD2_P0_INDEX:
    case OSD2_P1_INDEX:
    case ANIM_INDEX:
        staticSurface = TRUE;
    default:
    /* Dynamically created surfaces */

        if(staticSurface != TRUE && ((sidx & 0xF0) == 0))
        {
            DBG((CVR_ERR, MOD_DAL, "Indexing problem \n"));
            return ERR_DAVINCI_BADPARAM;
        }

        THIS->pixelFormat = osd_pixfmt;
        THIS->bytes_per_pixel = osd_bpp;

        if(hd_osd)
        {
            if (sidx < 0x0F)
            {
               THIS->surfaceId = hdi_surfaces[sidx];
               THIS->type = 0;
            }
            else
            {
               THIS->surfaceId =  sidx;
               THIS->visible = FALSE;
               THIS->dirty = 0;
               THIS->type = 0;
			}
            getscanlinepointers_hd(THIS);
        }
        else
        {
            THIS->hditag = hdi_tags[sidx]; /* TODO: Remove me if Area based concept is not supported */
            getscanlinepointers_sd(THIS);
        }

        if ( THIS->mem[0] == NULL )
        {
            THIS->readModifyWriteBuffer = daVinciHEAP_allocate(w * THIS->bytes_per_pixel, DAVINCI_HEAP_USER_HAL);
            if ( THIS->readModifyWriteBuffer == NULL )
            {
                rc = ERR_DAVINCI_NOMEM;
            }
        }
        else
        {
            THIS->stride = ((uint8_t*)THIS->mem[1] - (uint8_t*)THIS->mem[0]) / THIS->bytes_per_pixel;
        }
        break;
    }

    if (rc != ERR_DAVINCI_OK)
    {
        zap( THIS );
    }

    DBG((CVR_MJR, MOD_DAL, "zap - status:0x%0X", rc));
    return rc;
}

int32_t CDISurface_finalize( CDISurface *THIS )
{
    DBG((CVR_MJR, MOD_DAL, "CDISurface_finalize"));
    zap( THIS );
    DBG((CVR_MJR, MOD_DAL, "CDISurface_finalize - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/* ******************************************************************************* */

static int32_t
registerPalette(uint8_t firstColor, uint8_t lastColor, uint8_t *alpha,
                uint8_t *red, uint8_t *green, uint8_t *blue)
{
    int i;
    DBG((CVR_MJR, MOD_DAL, "registerPalette"));
    if(!hd_osd && numSurfacesForSetClut == 0)
    {
        DBG((CVR_MJR, MOD_DAL, "registerPalette - status:0x%0X", ERR_DAVINCI_OK));
        return ERR_DAVINCI_OK;
    }
    for(i = firstColor; i <= lastColor; i++)
    {
        uint32_t argb =
            (*alpha++ << 24) + (*red++ << 16) + (*green++ << 8) + *blue++;
        uint32_t ayuv = ARGB2AYUV(argb);

        palette[i].transp = ayuv >> 24;
        palette[i].y = ayuv >> 16;
        palette[i].u = ayuv >> 8;
        palette[i].v = ayuv;
    }

    if(hd_osd)
    {
        HDIOSDSetSurfacePalette(osd1.primary, palette);
        HDIOSDSetSurfacePalette(osd1.back, palette);
#ifdef FEATURE_ANIMAGIK
        HDIOSDSetSurfacePalette(osd2.primary, palette);
        HDIOSDSetSurfacePalette(osd2.back, palette);
#endif

#ifdef WIN32
#ifndef GRAPHICS_TWO_SURFACE_MODEL
        /* Balaguru - added for displaying Offscreen OSD */
        HDIOSDSetSurfacePalette(osd1.pages[0], palette);
        HDIOSDSetSurfacePalette(osd1.pages[1], palette);
#endif
#ifdef FEATURE_ANIMAGIK
        HDIOSDSetSurfacePalette(osd2.pages[0], palette);
        HDIOSDSetSurfacePalette(osd2.pages[0], palette);
#endif
#endif

    }
    else
    {
        for(i = 0; i < numSurfacesForSetClut; i++)
        {
            HDISetOSDAreaPalette(surfacesForSetClut[i], palette);
        }
    }

    DBG((CVR_MJR, MOD_DAL, "registerPalette - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

DRIVER_PROC_REGISTER_PALETTE CDISurface_proc_RegisterPalette(CDISurface *THIS)
{
    if (THIS->pixelFormat == DAVINCI_PIXEL_FORMAT_CLUT8)
    {
        if(!hd_osd)
            addFDToSetClutList(THIS->hditag);
        return registerPalette;
    }

    return NULL;
}

/* ***************************************************************************
 *
 * Convert from ARGB_32 to driver color.
 *
 * Implemented:
 *      PIXEL_FORMAT_CLUT8
 *      PIXEL_FORMAT_ARGB
 *      PIXEL_FORMAT_YUV
 *      PIXEL_FORMAT_ARGB4444
 *      PIXEL_FORMAT_ABGR4444
 *      PIXEL_FORMAT_ARGB1555
 *
 *************************************************************************** */

static
uint32_t clut8_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return daVinci2D_DriverHook_getGlobalPaletteIndexForColor( argb );
}

static
uint32_t argb32_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return argb;
}

static
uint32_t yuv_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return ARGB2AYUV(argb)|0xFF000000;
}

static
uint32_t ayuv_ToDriverColor(DavinciCanvas *canvas, uint32_t argb)
{
    return ARGB2AYUV(argb);
}

static
uint32_t argb4444_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
 /* Here we are taking most significant 4 bits from 8 bit alpha and
 assigning to variable a.Since in ARGB4444 format alpha has 4 bits */
    uint16_t a = ( (argb >> 28 ) & MAX_ARGB4444_COMPONENT );
    uint16_t r = ( (argb >> 20 ) & MAX_ARGB4444_COMPONENT );
    uint16_t g = ( (argb >> 12 ) & MAX_ARGB4444_COMPONENT );
    uint16_t b = ( (argb >>  4 ) & MAX_ARGB4444_COMPONENT);
    argb = ( a << 12 ) | ( r << 8 ) | ( g << 4 ) | b;
    return argb;
}
static
uint32_t abgr4444_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    uint16_t a = ( (argb >> 28 ) & 15 );
    uint16_t r = ( (argb >> 20 ) & 15 );
    uint16_t g = ( (argb >> 12 ) & 15 );
    uint16_t b = ( (argb >>  4 ) & 15 );
    argb = ( a << 12 ) | ( b << 8 ) | ( g << 4 ) | r;
    return argb;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
static
uint32_t rgba4444_ToDriverColor(DavinciCanvas *canvas, uint32_t argb)
{
    uint16_t a = ( (argb >> 28) & 15 );
    uint16_t r = ( (argb >> 20) & 15 );
    uint16_t g = ( (argb >> 12) & 15 );
    uint16_t b = ( (argb >> 4) & 15 );
    argb = (r << 12) | (g << 8) | (b << 4) | a;
    return argb;
}
#endif

/* Balaguru - 1555ARGB */
static
uint32_t argb1555_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    uint16_t a = ( (argb >> 24)?1:0);
    uint16_t r = ( (argb >> 19 ) & 0x1F );
    uint16_t g = ( (argb >> 11 ) & 0x1F );
    uint16_t b = ( (argb >>  3 ) & 0x1F );
    argb = ( a << 15 ) | ( r << 10 ) | ( g << 5 ) | b;
    return argb;
}

static
uint32_t stub_ToDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    DAVINCI_STUB_CRASH_N_BURN("CRASH&BURN: stub_ToDriverColor() invoked\n");
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_TODRIVERCOLOR CDISurface_proc_ToDriverColor( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case 0:     /* no pixel format for surface, just give it a useable stub */
        return argb32_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        return clut8_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        return argb32_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_YUV:
    case DAVINCI_PIXEL_FORMAT_CbYCrY:
        return yuv_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        return argb4444_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
        return abgr4444_ToDriverColor;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
        return rgba4444_ToDriverColor;
#endif
    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        return argb1555_ToDriverColor;
    case DAVINCI_PIXEL_FORMAT_AYUV:
        return ayuv_ToDriverColor;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable ToDriverColor proc for pixel format %d\n", THIS->pixelFormat ));
        return stub_ToDriverColor;
    }
}


uint32_t DAL_toPlatformColor(uint32_t argbColor)
{
   return stub_ToDriverColor(NULL, argbColor);
}


/* *******************************************************************************
 *
 * Convert driver color to davinci (ARGB32) color
 *
 * Implemented:
 *      PIXEL_FORMAT_CLUT8
 *      PIXEL_FORMAT_ARGB32_PACKED
 *      PIXEL_FORMAT_YUV
 *      PIXEL_FORMAT_ARGB4444_PACKED
 *      PIXEL_FORMAT_ABGR4444_PACKED
 *
 ****************************************************************************** */

static
uint32_t clut8_FromDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return daVinci2D_DriverHook_getColorFromIndex( argb );
}

static
uint32_t argb32_FromDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    return argb;
}

static
uint32_t yuv_FromDriverColor( DavinciCanvas *canvas, uint32_t yuv )
{
    return AYUV2ARGB( yuv | 0xFF000000 );
}

static
uint32_t ayuv_FromDriverColor(DavinciCanvas *canvas, uint32_t yuv)
{
    return AYUV2ARGB( yuv);
}

static
uint32_t argb4444_FromDriverColor( DavinciCanvas *canvas, uint32_t s )
{
    uint32_t a = ( s >> 12 ) & MAX_ARGB4444_COMPONENT;
    uint32_t r = ( s >>  8 ) & MAX_ARGB4444_COMPONENT;
    uint32_t g = ( s >>  4 ) & MAX_ARGB4444_COMPONENT;
    uint32_t b = ( s       ) & MAX_ARGB4444_COMPONENT;

    a = scale_4bit_to_8bit[ a ];
    r = scale_4bit_to_8bit[ r ];
    g = scale_4bit_to_8bit[ g ];
    b = scale_4bit_to_8bit[ b ];

    return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
}
static
uint32_t abgr4444_FromDriverColor( DavinciCanvas *canvas, uint32_t s )
{
    uint32_t a = ( s >> 12 ) & 15;
    uint32_t b = ( s >>  8 ) & 15;
    uint32_t g = ( s >>  4 ) & 15;
    uint32_t r = ( s       ) & 15;

    a = scale_4bit_to_8bit[ a ];
    b = scale_4bit_to_8bit[ b ];
    g = scale_4bit_to_8bit[ g ];
    r = scale_4bit_to_8bit[ r ];

    return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
static
uint32_t rgba4444_FromDriverColor( DavinciCanvas *canvas, uint32_t s )
{
    uint32_t r = (s >> 12) & 15;
    uint32_t g = (s >> 8) & 15;
    uint32_t b = (s >> 4) & 15;
    uint32_t a = s & 15;
    a = scale_4bit_to_8bit[a];
    b = scale_4bit_to_8bit[b];
    g = scale_4bit_to_8bit[g];
    r = scale_4bit_to_8bit[r];
    return (a << 24) | (r << 16) | (g << 8) | b;
}
#endif

/* Balaguru - 1555ARGB */
static
uint32_t argb1555_FromDriverColor( DavinciCanvas *canvas, uint32_t s )
{
    uint32_t a = ( s >> 15 ) & 0x01;
    uint32_t r = ( s >> 10 ) & 0x1F;
    uint32_t g = ( s >>  5 ) & 0x1F;
    uint32_t b = ( s       ) & 0x1F;

    a = (a?255:0);
    r = r << 3;
    g = g << 3;
    b = b << 3;

    /* a = scale_4bit_to_8bit[ a ]; /* Balaguru - FIX ME ???
    r = scale_4bit_to_8bit[ r ];
    g = scale_4bit_to_8bit[ g ];
    b = scale_4bit_to_8bit[ b ];*/

    return ( a << 24 ) | ( r << 16 ) | ( g << 8 ) | b;
}

static
uint32_t stub_FromDriverColor( DavinciCanvas *canvas, uint32_t argb )
{
    DAVINCI_STUB_CRASH_N_BURN("CRASH&BURN: stub_FromDriverColor() invoked\n");
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_FROMDRIVERCOLOR CDISurface_proc_FromDriverColor( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case 0:     /* no pixel format for surface, just give it a useable stub */
        return argb32_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        return clut8_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        return argb32_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_YUV:
    case DAVINCI_PIXEL_FORMAT_CbYCrY:
        return yuv_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        return argb4444_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
        return abgr4444_FromDriverColor;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
        return rgba4444_FromDriverColor;
#endif
    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        return argb1555_FromDriverColor;
    case DAVINCI_PIXEL_FORMAT_AYUV:
        return ayuv_FromDriverColor;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable FromDriverColor proc for pixel format %d\n", THIS->pixelFormat ));
        return stub_FromDriverColor;
    }
}

/* *****************************************************************************
 *
 * Fill2D Implementation
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using file system interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *
 ***************************************************************************** */

static
int32_t clut8_Fill2D(   DavinciCanvas *canvas, int32_t x, int32_t y,
                        uint32_t w, uint32_t h, uint32_t driverColor )
{
    uint8_t     *buffer;
    uint32_t    l;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "clut8_Fill2D"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    buffer = cdi->readModifyWriteBuffer;
    for ( l = 0; l < w; l ++ )
        buffer[l] = driverColor;

    while ( h > 0 )
    {
        HDIDrawOSDRow(cdi->hditag, x, y, buffer, w);
        y++;
        h--;
    }

    DBG((CVR_API, MOD_DAL, "clut8_Fill2D - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

static
int32_t map_clut8_Fill2D(DavinciCanvas *canvas, int32_t x, int32_t y,
                         uint32_t w, uint32_t h, uint32_t driverColor)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    uint8_t *dest;
    int32_t rc;
    DBG((CVR_API, MOD_DAL, "map_clut8_Fill2D"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint8_t*)cdi->mem[y] + x;

    rc = daVinci2D_clut8_fill(dest, cdi->stride, w, h, driverColor);

    DBG((CVR_API, MOD_DAL, "map_clut8_Fill2D - status:0x%0X", rc));
    return rc;
}

static
int32_t hdi_Fill2D(DavinciCanvas *canvas, int32_t x, int32_t y,
                   uint32_t w, uint32_t h, uint32_t color)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    void *clr = NULL;
    uint16_t pix16 = 0; /* Balaguru - 1555ARGB */
    HDI_RECT rect = {0};
    uint8_t palclr = 0;
    HDI_STATUS s = OK;
    int32_t rc = ERR_DAVINCI_OK;
    DBG((CVR_FRQ, MOD_DAL, "hdi_Fill2D"));
    rect.x = x + canvas->driverData->x;
    rect.y = y + canvas->driverData->y;
    rect.width = w;
    rect.height = h;
    rect.surface_no = cdi->surfaceId;

    switch(cdi->pixelFormat)
    {
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            palclr = (uint8_t)color;
            clr = &palclr;
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
             pix16 = (uint16_t)color;
             clr = &pix16;
             break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        case DAVINCI_PIXEL_FORMAT_AYUV:
            clr = &color;
            break;
    }
    hdiBlt_Lock(0);
    s = HDIOSDBlt(&rect, NULL, clr);
    if ( s != OK )
    {
        DBG((CVR_ERR, MOD_DAL, "hdi_Fill2D:HDIOSDBlt failed s=%d", s));
    }
    hdiBlt_UnLock();

    rc = HDI2DV(s);

    DBG((CVR_FRQ, MOD_DAL, "hdi_Fill2D - status:0x%0X", rc));
    return rc;
}

static
int32_t still_Fill2D(DavinciCanvas *canvas, int32_t x, int32_t y,
                     uint32_t w, uint32_t h, uint32_t color)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    YUV_COLOUR yuv;
    HDI_STATUS s;
    int32_t rc;
    DBG((CVR_API, MOD_DAL, "still_Fill2D"));
    yuv.y = color >> 16;
    yuv.u = color >> 8;
    yuv.v = color;

    s = HDIClearStillPlaneXt(0, STILL_PAGE_0, x, y, w, h, &yuv);

    rc = HDI2DV(s);
    DBG((CVR_API, MOD_DAL, "still_Fill2D - status:0x%0X", rc));
    return rc;
}

static
int32_t stub_Fill2D(DavinciCanvas *canvas, int32_t x, int32_t y,
                    uint32_t w, uint32_t h, uint32_t driverColor)
{
    DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: stub_Fill2D() invoked"));
    return ERR_DAVINCI_FAILED;
}

static int32_t stub_ShadeRect(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                    uint32_t w, uint32_t h, uint32_t driverColor)
{

    DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: stub_ShadeRect() invoked"));
    return ERR_DAVINCI_FAILED;
}

#ifdef GRAPHICS_ADVANCED_BLITTER_SUPPORT
/* Fill and blit operation using HDIOSDBltEx */
int32_t hdi_Fill2DEx(DavinciCanvas *canvas, int32_t x, int32_t y,
                   uint32_t w, uint32_t h, uint32_t color)
{
    CDISurface *dcdi = canvas->driverData->implementationData;
    HDI_BLITTER_PARAM dest = {0};
    uint32_t rc = ERR_DAVINCI_NOT_SUPPORTED;
    uint32_t bpp = 0;
    HDI_STATUS s = 0;
    void *clr = NULL;
    uint16_t pix16 = 0; /* Balaguru - 1555ARGB */
    uint8_t palclr = 0;


    DBG((CVR_FRQ, MOD_DAL, "hdi_Fill2DEx"));
    bpp = canvas->driver->pfBytesPerPixel();


    if ( canvas->driver->type == DRIVER_TYPE_DYNAMIC )
    {
        dest.x = x + canvas->driverData->x;
        dest.y = y + canvas->driverData->y;
        dest.width = w ;
        dest.height = h ;
        dest.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_BITMAP ;
        dest.blitter_buffer.bitmap.width = canvas->driverData->width  ;
        dest.blitter_buffer.bitmap.height = canvas->driverData->height ;
        canvas->driver->pfGetPointer(canvas, 0, 0, (void **)&dest.blitter_buffer.bitmap.bitmap, canvas );
    }
    else
    {
        dest.x = x + canvas->driverData->x;
        dest.y = y + canvas->driverData->y;
        dest.width = w ;
        dest.height = h ;
        dest.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE ;
        dest.blitter_buffer.surface.surface_number = dcdi->surfaceId;
    }

    switch (canvas->driver->pfGetPixelFormat())
    {
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            palclr = (uint8_t)color;
            clr = &palclr;
        break;
        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
        case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
            pix16 = (uint16_t)color;
            clr = &pix16;
        break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        case DAVINCI_PIXEL_FORMAT_AYUV:
            clr = &color;
        break;
    }

    hdiBlt_Lock(0);
    s = HDIOSDBltEx(&dest, NULL, HDI_BLIT_MODE_FILL, clr, 0);
    hdiBlt_UnLock();

    if ( s != OK )
    {
        DBG((CVR_ERR, MOD_DAL, "HW Fill has failed s = %d\n",s));
        DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.x ));
        DBG((CVR_ERR, MOD_DAL, " dest.y = %d\n", dest.y ));
        DBG((CVR_ERR, MOD_DAL, " dest.w = %d\n", dest.width));
        DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.height));
        DBG((CVR_ERR, MOD_DAL, "dest.buffer_type = %d \n",dest.blitter_buffer_type));
        if ( dest.blitter_buffer_type == HDI_BLITTER_BUFFER_TYPE_BITMAP )
        {
            DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.width = %d \n",dest.blitter_buffer.bitmap.width));
            DBG((CVR_ERR, MOD_DAL,  "dest.blitter_buffer.bitmap.height = %d \n",dest.blitter_buffer.bitmap.height));
            DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.bitmap = %x \n",dest.blitter_buffer.bitmap.bitmap));
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.surface.surface_number = %d \n ", dest.blitter_buffer.surface.surface_number));
        }
    }


    if (canvas->driver->type == DRIVER_TYPE_DYNAMIC)
        canvas->driver->pfReleasePointer(canvas);

    rc = HDI2DV(s);

    DBG((CVR_FRQ, MOD_DAL, "hdi_Fill2DEx - status:0x%0X", rc));
    return rc;
}

static int32_t
hdi_BlitEx(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
         DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t color1,int32_t color2, int32_t blitmode)
{
    CDISurface *scdi = src->driverData->implementationData;
    CDISurface *dcdi = dst->driverData->implementationData;

    HDI_BLITTER_PARAM source = {0} , dest = {0};
    uint32_t rc = ERR_DAVINCI_NOT_SUPPORTED;
    HDI_STATUS s = 0;

        if ( src->driver->type == DRIVER_TYPE_DYNAMIC )
        {
            source.x = sx + src->driverData->x;
            source.y = sy + src->driverData->y;
            source.width = sw ;
            source.height = sh ;
            source.global_alpha = ALPHA_MAX ;
            source.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_BITMAP ;
            source.blitter_buffer.bitmap.width = src->driverData->width  ;
            source.blitter_buffer.bitmap.height = src->driverData->height  ;
            src->driver->pfGetPointer(src, 0, 0, (void **)&source.blitter_buffer.bitmap.bitmap, src );

        }
        else
        {
            source.x = sx + src->driverData->x;
            source.y = sy + src->driverData->y;
            source.width = sw ;
            source.height = sh ;
            source.global_alpha = ALPHA_MAX ;
            source.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE ;
            source.blitter_buffer.surface.surface_number = scdi->surfaceId;
        }

        if ( dst->driver->type == DRIVER_TYPE_DYNAMIC )
        {
            dest.x = dx + dst->driverData->x;
            dest.y = dy + dst->driverData->y;
            dest.width = dw ;
            dest.height = dh ;
            dest.global_alpha = ALPHA_MAX ;
            dest.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_BITMAP ;
            dest.blitter_buffer.bitmap.width = dst->driverData->width  ;
            dest.blitter_buffer.bitmap.height = dst->driverData->height ;
            dst->driver->pfGetPointer(dst, 0, 0, (void **)&dest.blitter_buffer.bitmap.bitmap, dst );
        }
        else
        {
            dest.x = dx + dst->driverData->x;
            dest.y = dy + dst->driverData->y;
            dest.width = dw ;
            dest.height = dh ;
            dest.global_alpha = ALPHA_MAX ;
            dest.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE ;
            dest.blitter_buffer.surface.surface_number = dcdi->surfaceId;
        }


        hdiBlt_Lock(0);
        s = HDIOSDBltEx(&dest, &source, blitmode,( void*)(&color1), (void *)(&color2));
        hdiBlt_UnLock();

        if ( s != OK )
        {

            DBG((CVR_ERR, MOD_DAL, "HW Blit has Succeded s = %d\n",s));

            DBG((CVR_ERR, MOD_DAL, "source.x = %d \n",source.x ));
            DBG((CVR_ERR, MOD_DAL, "source.y = %d \n",source.y ));
            DBG((CVR_ERR, MOD_DAL, "source.w = %d \n",source.width));
            DBG((CVR_ERR, MOD_DAL, "source.h = %d \n",source.height));
            DBG((CVR_ERR, MOD_DAL, "source.buffer_type = %d \n",source.blitter_buffer_type));
            if ( source.blitter_buffer_type == HDI_BLITTER_BUFFER_TYPE_SURFACE )
            {
                DBG((CVR_ERR, MOD_DAL, "SourcesurfaceID = %d \n",source.blitter_buffer.surface.surface_number));
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL, "source.blitter_buffer.bitmap.width = %d \n",source.blitter_buffer.bitmap.width));
                DBG((CVR_ERR, MOD_DAL,  "source.blitter_buffer.bitmap.height = %d \n",source.blitter_buffer.bitmap.height));
                DBG((CVR_ERR, MOD_DAL, "source.blitter_buffer.bitmap.bitmap = %x \n",source.blitter_buffer.bitmap.bitmap));
            }
            DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.x ));
            DBG((CVR_ERR, MOD_DAL, " dest.y = %d\n", dest.y ));
            DBG((CVR_ERR, MOD_DAL, " dest.w = %d\n", dest.width));
            DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.height));
            DBG((CVR_ERR, MOD_DAL, "dest.buffer_type = %d \n",dest.blitter_buffer_type));
            if (dest.blitter_buffer_type == HDI_BLITTER_BUFFER_TYPE_SURFACE)
            {
                DBG((CVR_ERR, MOD_DAL, "DestsurfaceID = %d \n",dest.blitter_buffer.surface.surface_number));
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.width = %d \n",dest.blitter_buffer.bitmap.width));
                DBG((CVR_ERR, MOD_DAL,  "dest.blitter_buffer.bitmap.height = %d \n",dest.blitter_buffer.bitmap.height));
                DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.bitmap = %x \n",dest.blitter_buffer.bitmap.bitmap));
            }
        }

        if (src->driver->type == DRIVER_TYPE_DYNAMIC)
            src->driver->pfReleasePointer(src);
        if ( dst->driver->type == DRIVER_TYPE_DYNAMIC)
            dst->driver->pfReleasePointer(dst);

        rc = HDI2DV(s);

    return (rc) ;
}

int32_t
hdi_blit_ex(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
         DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitmode)
{
    int32_t blitterOperation = 0;
    int32_t color1 = 0, color2 = 0;
    uint32_t rc = ERR_DAVINCI_NOT_SUPPORTED;
    switch(blitmode)
    {
        case WRITEIMAGELINEMODE_COPY:
            blitterOperation = HDI_BLIT_MODE_COPY;
            break;
        case WRITEIMAGELINEMODE_OPAQUE_IS_COLOR:
            blitterOperation = HDI_BLIT_MODE_MASK;
            color2 = blitparam;
            break;
        case WRITEIMAGELINEMODE_TRANSP_BLEND:
            blitterOperation = HDI_BLIT_MODE_BLEND_SRC_OVER;
            break;
        default:
            return rc;
    }
    rc = hdi_BlitEx(dst, dx, dy,  dw, dh,
                        src,  sx, sy, sw, sh, color1, color2, blitterOperation);
    return rc;

}

BOOLEAN genutil_isOperationSupported(int32_t operation)
{
    switch(operation)
    {
        case WRITEIMAGELINEMODE_COPY_MULTIPLES:
        case WRITEIMAGELINEMODE_COPY:
            operation = HDI_BLIT_MODE_COPY;
            break;
        case WRITEIMAGELINEMODE_OPAQUE_IS_COLOR:
            operation = HDI_BLIT_MODE_MASK;
            break;
        case WRITEIMAGELINEMODE_TRANSP_BLEND:
            operation = HDI_BLIT_MODE_BLEND_SRC_OVER;
            break;
        default:
            return FALSE;
    }
    return (((operation & blittercaps.supported_operations) != 0));
}

int32_t genutil_checkScalingCapability(  int32_t sw, int32_t sh, int32_t dw, int32_t dh,int32_t copymode)
{
    BOOLEAN valid = FALSE;
    int32_t rc = ERR_DAVINCI_NOT_SUPPORTED;
    uint8_t i = 0;
    if((sw != 0) && (sh != 0) && (dw != 0) && (dh != 0))
    {

        if(blittercaps.scaler_capability.type == HDI_BLITTER_CONTINUOUS_SCALING)
        {
            if((dw < sw) && ((sw/dw) <= blittercaps.scaler_capability.scaling_parameters.continuous_capability.max_downscale_hor))
            {
                valid = TRUE;
            }
            else
            {
                if((dw > sw)&& ((dw/sw) <= blittercaps.scaler_capability.scaling_parameters.continuous_capability.max_upscale_hor))
                {
                    valid = TRUE;
                }
            }
            if(((dh > sh) && ((dh/sh) <= blittercaps.scaler_capability.scaling_parameters.continuous_capability.max_upscale_ver)) && (valid == TRUE))
            {
                rc = ERR_DAVINCI_OK;
            }
            else
            {
                if(((dh < sh) && ((sh/dh) <= blittercaps.scaler_capability.scaling_parameters.continuous_capability.max_downscale_ver)) && (valid == TRUE))
                {
                    rc = ERR_DAVINCI_OK;
                }

            }
        }
        else
        {
            if(dw < sw  )
            {
                for( i = 0;i < 15;i++)
                {
                    if((dw * blittercaps.scaler_capability.scaling_parameters.discrete_capability.downscale_hor) == sw)
                    {
                        valid = TRUE;
                        i = 15;
                    }
                }
            }
            else
            {

                if(dw > sw )
                {
                    for( i = 0;i < 15;i++)
                    {
                        if((sw * blittercaps.scaler_capability.scaling_parameters.discrete_capability.upscale_hor) == dw)
                        {
                            valid = TRUE;
                            i = 15;
                        }
                    }
                }
            }
            if((dh < sh ) && (valid == TRUE))
            {
                for( i = 0;i < 15;i++)
                {
                    if((dh * blittercaps.scaler_capability.scaling_parameters.discrete_capability.downscale_ver) == sh)
                    {
                        i = 15;
                        rc = ERR_DAVINCI_OK;
                    }

                }
            }
            else
            {

                if((dh > sh ) && (valid == TRUE))
                {
                    for( i = 0;i < 15 ;i++)
                    {
                        if((sh * blittercaps.scaler_capability.scaling_parameters.discrete_capability.upscale_ver) == dh)
                        {
                            i = 15;
                            rc = ERR_DAVINCI_OK;
                        }
                    }
                }
            }

        }

    }
    else
    {
          DBG((CVR_ERR, MOD_DAL, "source or destination size is zero"));
          return rc;
    }
        return rc;

}
/* Assuming scaling supported for all blit modes supported by driver*/
BOOLEAN genutil_isScalingSupported(int32_t operation)
{
    BOOLEAN rc = FALSE;
    if(blittercaps.scaler_capability.type)
    {
        rc = TRUE;
    }

    return rc;
}
#else
BOOLEAN genutil_isOperationSupported(int32_t operation)
{
    return ((operation == WRITEIMAGELINEMODE_COPY )|| (operation == WRITEIMAGELINEMODE_COPY_MULTIPLES));
}
int32_t genutil_checkScalingCapability(  int32_t sw, int32_t sh, int32_t dw, int32_t dh,int32_t copymode)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}
BOOLEAN genutil_isScalingSupported(int32_t operation)
{
   return FALSE;
}
#endif


DRIVER_PROC_FILL2D CDISurface_proc_Fill2D(CDISurface *THIS)
{
   BOOLEAN stateFlag = FALSE;    /* TODO: FixMe - what is state flag - unexplained (Merge) */
    if (THIS->surfaceIdx == STILL_INDEX)
    {
        return still_Fill2D;
    }
    if(hd_osd)
    {
#ifdef GRAPHICS_ADVANCED_BLITTER_SUPPORT
     return hdi_Fill2DEx;
#else
     return hdi_Fill2D;
#endif
     }
    if(THIS->pixelFormat == DAVINCI_PIXEL_FORMAT_CLUT8)
    {
        if (THIS->mem[0] == NULL)
            return clut8_Fill2D;
        else
            return map_clut8_Fill2D;
    }
    DBG((CVR_ERR, MOD_DAL, "ERROR: impossible pixel format"));
    return stub_Fill2D;
}

static int32_t
hdi_blit(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw, int32_t dh,
         DavinciCanvas *src, int32_t sx, int32_t sy, int32_t sw, int32_t sh, int32_t blitparam, int32_t blitmode)
{
    CDISurface *scdi = src->driverData->implementationData;
    CDISurface *dcdi = dst->driverData->implementationData;
    HDI_RECT sr, dr;
    HDI_STATUS s = NOT_OK ;

    if (((sw == dw) && (sh == dh ) ) && (blitmode == WRITEIMAGELINEMODE_COPY))
    {
        uint8_t useHwBlitter = TRUE;
        int32_t direction   =   1;

        sr.x = sx + src->driverData->x;
        sr.y = sy + src->driverData->y;
        sr.width = sw;
        sr.height = sh;
        sr.surface_no = scdi->surfaceId;

        dr.x = dx + dst->driverData->x;
        dr.y = dy + dst->driverData->y;
        dr.width = dw;
        dr.height = dh;
        dr.surface_no = dcdi->surfaceId;
    /*
        Note : Currently HDI do not support overlaping blits , hence it has to be achieved through software

        case 1 :Overlap Blit src on Left to Dest on Right is achieved through software
        case 2 :Overlap Blit src on Right  to dest on Left is achieved through Hardware
        case 3 :Overlap Blit src on Top to Dest on Bottom is achieved throgh software
        case 4 :Overlap Blit src on Bottom to Dest on Top is achieved through Hardware

        For case 2 and 4 , blitter can be used though there is overlay since source data
        will not be modified during blit

        For case 1 and 3 , blitter cannot be used since source data will be modified during blit
        and leads to corruption

        Note : Executed test case for 1 and 3 case with blitter , results were not as expected

        We need to take care, while copying  from left-to-right and top-to-bottom.
        for intersecting source and destination .

        All Non overlapping blits are achived through Blitter

    */
        /* Check weather both canvas are of same type ( on/off screen canvas ) */
        if (src->driver == dst->driver)
        {
            DavinciRect srcRect = {0}, destRect = {0};

            srcRect.x         = sr.x;
            srcRect.y         = sr.y;
            srcRect.width     = sr.width;
            srcRect.height    = sr.height;

            destRect.x        = dr.x;
            destRect.y        = dr.y;
            destRect.width    = dr.width;
            destRect.height   = dr.height;

            /* Check whether blit area is overlappin/intersecting */
            if(GenUtil_AreRectanglesIntersecting(srcRect, destRect) )
            {

                 /* Blit is from Left to Right or Top to Bottom
                    use software else use blitter */
                 if( (sy < dy ||((sy == dy) && (sx < dx) )) )
                {
                         useHwBlitter = FALSE ;
                }
            }
        }

        if(useHwBlitter)
        {
            s = HDIOSDBlt(&dr, &sr, NULL);
        }
        else
        {
            /* Blit src on Top to Dest on Bottom */
            if ( sy < dy)
            {
                sy += sh - 1;
                dy += sh - 1;
                direction = -1;
            }
            else if(sy == dy && sx == dx)
            {
                /* dest x,y coordinated are same as src x,y coordinates , that is exact overlap
                nothing to do return */
                return   ERR_DAVINCI_OK;
            }

            while (sh > 0)
            {
                uint8_t *sourceData = NULL;

                s = src->driver->pfGetPointer(src, (uint32_t)sx, (uint32_t)sy, (void**)&sourceData, dst);

                if (s != ERR_DAVINCI_OK) break;

                src->driver->pfReleasePointer(src);

                /* Blit from left to right -->( sx< dx)
                    use software only if it on the same y co-ordinates--> (sy == dy) */
                if((sy == dy) && (sx < dx) )
                {
                    uint8_t *bufferedsource = NULL;
                    uint32_t  bpp = 0;
                    /* copy src to tempBuffer and use it as srcPtr
                    since src and dest coordinates are overlapping and src will be corupted during blit */
                    daVinciHEAP_getScratchSpace((void **)&bufferedsource, NULL);
                    bpp = dst->driver->pfBytesPerPixel();
                    memcpy(bufferedsource,  sourceData, sw * bpp);
                    sourceData = bufferedsource;
                }
                s = dst->driver->pfWriteImageLine(dst, dx, dy, sw, sourceData, blitmode, blitparam);
                if (s != ERR_DAVINCI_OK)
                {
                    break;
                }

                sh--;
                sy+=direction;
                dy+=direction;
            }
        }
         if ( s != OK )
         {
             DBG((CVR_ERR, MOD_DAL, "hdi_blit:HDIOSDBlt failed s=%d\n", s));
         }

         return HDI2DV(s);
    }
    else
    {
         return (ERR_DAVINCI_NOT_SUPPORTED) ;
    }
}



DRIVER_PROC_BLIT CDISurface_proc_Blit(CDISurface *cdi)
{
    /* Merge - code removed | TODO: double check this*/

#ifdef GRAPHICS_ADVANCED_BLITTER_SUPPORT
        return hdi_blit_ex;
#else
        return hdi_blit;
#endif

}

/* *******************************************************************************
 *
 * Write8BPP Scanline Data
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          -   using file system interface
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using file system interface
 *  PIXEL_FORMAT_YUV            -   using file system interface
 *  PIXEL_FORMAT_CLUT8          -   using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            -   using memory mapped framebuffer
 *
 * NOTE:
 *  No implementation supports the optional transform palette yet but this isn't
 *  used anywhere in daVinci either yet.
 *
 ****************************************************************************** */

static
int32_t map_clut8_Write8BPPScanline(DavinciCanvas *canvas,
                                    uint32_t x, uint32_t y,
                                        void *data, uint32_t dataLen,
                                        uint8_t *translationTable,
                                    uint32_t *palette, int32_t mode)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *dest;
    uint32_t rc;
    DBG((CVR_API, MOD_DAL, "map_clut8_Write8BPPScanline"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint8_t*)cdi->mem[y] + x;

    rc = daVinci2D_clut8_writeline8bpp(dest, dataLen, data, translationTable,
                                       palette, mode);

    DBG((CVR_API, MOD_DAL, "map_clut8_Write8BPPScanline - status:0x%0X", rc));
    return rc;
}

static
int32_t clut8_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void *data, uint32_t dataLen,
                                uint8_t *translationTable,
                                uint32_t *palette, int32_t mode)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    uint8_t     *dest;
    DBG((CVR_API, MOD_DAL, "clut8_Write8BPPScanline"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = cdi->readModifyWriteBuffer;

    HDIReadOSDRow(cdi->hditag, x, y, dest, dataLen);

    daVinci2D_clut8_writeline8bpp(dest, dataLen, data, translationTable,
                                  palette, mode);

    HDIDrawOSDRow(cdi->hditag, x, y, dest, dataLen);

    DBG((CVR_API, MOD_DAL, "clut8_Write8BPPScanline - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/* Balaguru - 1555ARGB */

static int32_t
map_argb1555_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             void *data, uint32_t dataLen,
                             uint8_t *translationTable, uint32_t *palette,
                             int32_t mode)
{
    uint16_t    *dest;
    CDISurface  *cdi = canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint16_t *)cdi->mem[y] + x;

    return daVinci2D_argb1555_writeline8bpp(dest, dataLen, data,
                                          translationTable, palette, mode);
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
static int32_t
mapRGBA4444Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             void *data, uint32_t dataLen,
                             uint8_t *translationTable, uint32_t *palette,
                             int32_t mode)
{
    uint16_t *dest = NULL;
    CDISurface *cdi = canvas->driverData->implementationData;
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *)cdi->mem[y] + x;
    return swRenderRGBA4444Writeline8bpp(dest, dataLen, data, translationTable, palette, mode);
}
#endif

static int32_t
mapAxxx4444Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             void *data, uint32_t dataLen,
                             uint8_t *translationTable, uint32_t *palette,
                             int32_t mode)
{
    uint16_t    *dest;
    CDISurface  *cdi = canvas->driverData->implementationData;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint16_t *)cdi->mem[y] + x;

    return swRenderAxxx4444Writeline8bpp(dest, dataLen, data,
                                          translationTable, palette, mode);
}
static int32_t
map_argb32_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             void *data, uint32_t dataLen,
                             uint8_t *translationTable, uint32_t *palette,
                             int32_t mode)
{
    uint32_t    *dest;
    CDISurface *cdi = canvas->driverData->implementationData;
    uint8_t     *d      =   data;
    uint8_t     *ed     =   d + dataLen;
    uint32_t    pix;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint32_t *)cdi->mem[y] + x;

    return daVinci2D_argb32_writeline8bpp(dest, dataLen, data,
                                          translationTable, palette, mode);
}

static int32_t
map_ayuv32_Write8BPPScanline(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             void *data, uint32_t dataLen,
                             uint8_t *translationTable, uint32_t *palette,
                             int32_t mode)
{
    uint32_t    *dest;
    CDISurface *cdi = canvas->driverData->implementationData;
    uint8_t     *d      =   data;
    uint8_t     *ed     =   d + dataLen;
    uint32_t    pix;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint32_t *)cdi->mem[y] + x;

    return daVinci2D_ayuv32_writeline8bpp(dest, dataLen, data,
                                          translationTable, palette, mode);
}

static
int32_t stub_Write8BPPScanline( DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void *data, uint32_t dataLen,
                                uint8_t *translationTable,
                                uint32_t *palette, int32_t mode)
{
    DAVINCI_STUB_CRASH_N_BURN("CRASH&BURN: stubWrite8BPPScanline invoked\n");
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_WRITE_8BPP_SCANLINE CDISurface_proc_Write8BPPScanline( CDISurface *THIS )
{
    switch( THIS->pixelFormat )
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if ( THIS->mem[0] == NULL )
            return clut8_Write8BPPScanline;
        else
            return map_clut8_Write8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
        if ( THIS->mem[0] != NULL )
            return map_argb32_Write8BPPScanline;
        else
            return stub_Write8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_AYUV:
        if ( THIS->mem[0] != NULL )
            return map_ayuv32_Write8BPPScanline;
        else
            return stub_Write8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        if ( THIS->mem[0] != NULL )
            return map_argb1555_Write8BPPScanline;
        else
            return stub_Write8BPPScanline;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if ( THIS->mem[0] != NULL )
            return mapAxxx4444Write8BPPScanline;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
        if (THIS->mem[0] != NULL)
            return mapRGBA4444Write8BPPScanline;
#endif
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable Write8BPPScanline proc for pixel format %d\n", THIS->pixelFormat ));
        return stub_Write8BPPScanline;
    }
}

/* ****************************************************************************
 *
 * Adjust Brightness
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          -   not supported
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED -   using file system interface
 *  PIXEL_FORMAT_YUV            -   using file system interface
 *  PIXEL_FORMAT_CLUT8          -   not supported
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED -   using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            -   using memory mapped framebuffer
 *
 *************************************************************************** */

static
int32_t stub_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              uint32_t w, uint32_t h, uint32_t amount )
{
    DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: stub_AdjustBrightness() invoked"));
    return ERR_DAVINCI_FAILED;
}

static int32_t
map_clut8_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                           uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *data;
    uint32_t rc;
    DBG((CVR_API, MOD_DAL, "map_clut8_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    data = (uint8_t*)cdi->mem[y] + x;

    rc = daVinci2D_clut8_adjust(data, w, h, cdi->stride, amount);

    DBG((CVR_API, MOD_DAL, " map_clut8_AdjustBrightness- status:0x%0X", rc));
    return rc;
}
/* Balaguru - 1555ARGB */
static int32_t
map_argb1555_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint16_t *data;
    uint32_t rc;
    DBG((CVR_API, MOD_DAL, "map_argb1555_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    data = (uint16_t*)cdi->mem[y] + x;

    rc = daVinci2D_argb1555_adjust(data, w, h, cdi->stride, amount);

    DBG((CVR_API, MOD_DAL, "map_argb1555_AdjustBrightness - status:0x%0X", rc));
    return rc;
}

static int32_t
mapAxxx4444AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint16_t *data;
    uint32_t rc;
    DBG((CVR_API, MOD_DAL, "mapAxxx4444AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    data = (uint16_t*)cdi->mem[y] + x;

    rc = swRenderAxxx4444Adjust(data, w, h, cdi->stride, amount);

    DBG((CVR_API, MOD_DAL, "mapAxxx4444AdjustBrightness - status:0x%0X", rc));
    return rc;
}

static int32_t
map_argb32_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint32_t *data;
    uint32_t rc;
    DBG((CVR_API, MOD_DAL, "map_argb32_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    data = (uint32_t*)cdi->mem[y] + x;

    rc = daVinci2D_argb32_adjust(data, w, h, cdi->stride, amount);

    DBG((CVR_API, MOD_DAL, "map_argb32_AdjustBrightness - status:0x%0X", rc));
    return rc;
}

static int32_t
map_ayuv32_AdjustBrightness(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t w, uint32_t h, uint32_t amount)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint32_t *data;
    uint32_t rc;
    DBG((CVR_API, MOD_DAL, "map_ayuv32_AdjustBrightness"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    data = (uint32_t*)cdi->mem[y] + x;

    rc = daVinci2D_ayuv32_adjust(data, w, h, cdi->stride, amount);

    DBG((CVR_API, MOD_DAL, "map_ayuv32_AdjustBrightness - status:0x%0X", rc));
    return rc;
}

DRIVER_PROC_ADJUSTBRIGHTNESS CDISurface_proc_AdjustBrightness(CDISurface *THIS)
{
    if ((THIS->surfaceIdx == STILL_INDEX) || (THIS->surfaceIdx == VIDEO_INDEX))
    {
        return stub_AdjustBrightness;
    }
     switch(THIS->pixelFormat)
     {
        case DAVINCI_PIXEL_FORMAT_CLUT8:
            return map_clut8_AdjustBrightness;
        case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
            if (THIS->mem[0] != NULL)
                return map_argb1555_AdjustBrightness;
            break;
        case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
            if (THIS->mem[0] != NULL)
                return map_argb32_AdjustBrightness;
            break;
        case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
        case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:          /*TODO:for RGBA4444 format*/
            if (THIS->mem[0] != NULL)
                return mapAxxx4444AdjustBrightness;
            break;
        case DAVINCI_PIXEL_FORMAT_AYUV:
            if (THIS->mem[0] != NULL)
                return map_ayuv32_AdjustBrightness;
            break;
      }
    DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable AdjustBrightness proc for  pixel format %d\n", THIS->pixelFormat));
    return stub_AdjustBrightness;
}

/* ****************************************************************************
 *
 * Get scanline row buffer
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          -   using file system interface
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using file system interface
 *  PIXEL_FORMAT_YUV            -   using file system interface
 *  PIXEL_FORMAT_CLUT8          -   using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            -   using memory mapped framebuffer
 *
 *************************************************************************** */

static
int32_t map_clut8_GetPointer(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                void **result, DavinciCanvas *destCanvas )
{
   int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t *dest;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "map_clut8_GetPointer"));
    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if (canvas->driverData->readLine != NULL && canvas->driverData->readCache != canvas->driverData->readLine)
    {
       rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
    }
    else
    {
        dest = (uint8_t*)cdi->mem[y];
        dest += x;

        if ( canvas->driver->pfGetPixelFormat() == destCanvas->driver->pfGetPixelFormat() )
        {
            canvas->driverData->readCache = (void*)dest;
            canvas->driverData->readLine  = (void*)dest;
            rc = ERR_DAVINCI_OK;
        } else {
            uint32_t numPixels = canvas->driverData->width - x;
            uint32_t sizemem = numPixels * destCanvas->driver->pfBytesPerPixel();
            canvas->driverData->readCache = NULL;
            canvas->driverData->readLine = daVinciHEAP_allocate( sizemem, DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );
            if ( canvas->driverData->readLine == NULL )
            {
                rc = ERR_DAVINCI_NOMEM;
            } else {
                daVinci2D_DriverHook_pixelEncodingTranslation( canvas,
                                                               dest,
                                                               numPixels,
                                                               destCanvas,
                                                               canvas->driverData->readLine );
                rc = ERR_DAVINCI_OK;
            }
        }
        canvas->driverData->getPointerCount++;
    }
    result[0] = canvas->driverData->readLine;

    DBG((CVR_API, MOD_DAL, "map_clut8_GetPointer - status:0x%0X", rc));
    return rc;
}

static
int32_t clut8_GetPointer(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            void **result, DavinciCanvas *destCanvas )
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t     *dest;
    uint32_t    rwsize;
    uint32_t    numPixels, sizemem;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "clut8_GetPointer"));
    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    numPixels = canvas->driverData->width - x;
    rwsize = numPixels * sizeof(uint8_t);

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    result[0] = NULL;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;
    HDIReadOSDRow(cdi->hditag, x, y, dest, rwsize);

    sizemem = numPixels * destCanvas->driver->pfBytesPerPixel();
    canvas->driverData->readCache = NULL;
    canvas->driverData->readLine = daVinciHEAP_allocate( sizemem, DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );
    if ( canvas->driverData->readLine == NULL )
    {
        rc = ERR_DAVINCI_NOMEM;
    } else {
        if ( canvas->driver->pfGetPixelFormat() == destCanvas->driver->pfGetPixelFormat() )
        {
            memmove( canvas->driverData->readLine, cdi->readModifyWriteBuffer, sizemem );
        } else {
            daVinci2D_DriverHook_pixelEncodingTranslation( canvas,
                                                           cdi->readModifyWriteBuffer,
                                                           numPixels,
                                                           destCanvas,
                                                           canvas->driverData->readLine );
        }
        rc = ERR_DAVINCI_OK;
    }

    result[0] = canvas->driverData->readLine;

    DBG((CVR_API, MOD_DAL, "clut8_GetPointer - status:0x%0X", rc));
    return rc;
}

/* Balaguru - 1555ARGB */
static
int32_t map16BitGetPointer (DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              void **result, DavinciCanvas *destCanvas)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint16_t    *dest;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if (canvas->driverData->readLine != NULL && canvas->driverData->readCache != canvas->driverData->readLine)
    {
       rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
    }
    else
    {
        dest = (uint16_t*)cdi->mem[y] + x;

        if ( canvas->driver->pfGetPixelFormat() == destCanvas->driver->pfGetPixelFormat() )
        {
            canvas->driverData->readCache = (void*)dest;
            canvas->driverData->readLine  = (void*)dest;
            rc = ERR_DAVINCI_OK;
        } else {
            uint32_t numPixels = canvas->driverData->width - x;
            uint32_t sizemem = numPixels * destCanvas->driver->pfBytesPerPixel();
            canvas->driverData->readCache = NULL;
            canvas->driverData->readLine = daVinciHEAP_allocate( sizemem, DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );
            if ( canvas->driverData->readLine == NULL )
            {
                rc = ERR_DAVINCI_NOMEM;
            } else {
                daVinci2D_DriverHook_pixelEncodingTranslation( canvas,
                                                               dest,
                                                               numPixels,
                                                               destCanvas,
                                                               canvas->driverData->readLine );
                rc = ERR_DAVINCI_OK;
            }
        }
         canvas->driverData->getPointerCount++;
    }
    result[0] = canvas->driverData->readLine;
    DBG((CVR_API, MOD_DAL, "map16BitGetPointer - status:0x%0X", rc));
    return rc;
}



static
int32_t map_axxx32_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                              void **result, DavinciCanvas *destCanvas)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint32_t    *dest;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;

    canvas->driverData->cachePtrX = x;
    canvas->driverData->cachePtrY = y;

    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if (canvas->driverData->readLine != NULL && canvas->driverData->readCache != canvas->driverData->readLine)
    {
       rc = ERR_DAVINCI_READPOINTER_ALLREADY_SET;
    }
    else
    {
        dest = (uint32_t*)cdi->mem[y] + x;

        if ( canvas->driver->pfGetPixelFormat() == destCanvas->driver->pfGetPixelFormat() )
        {
            canvas->driverData->readCache = (void*)dest;
            canvas->driverData->readLine  = (void*)dest;
            rc = ERR_DAVINCI_OK;
        } else {
            uint32_t numPixels = canvas->driverData->width - x;
            uint32_t sizemem = numPixels * destCanvas->driver->pfBytesPerPixel();
            canvas->driverData->readCache = NULL;
            canvas->driverData->readLine = daVinciHEAP_allocate( sizemem, DAVINCI_HEAP_USER_CANVAS_LINE_CACHE );
            if ( canvas->driverData->readLine == NULL )
            {
                rc = ERR_DAVINCI_NOMEM;
            } else {
                daVinci2D_DriverHook_pixelEncodingTranslation( canvas,
                                                               dest,
                                                               numPixels,
                                                               destCanvas,
                                                               canvas->driverData->readLine );
                rc = ERR_DAVINCI_OK;
            }
        }
        canvas->driverData->getPointerCount++;
    }
    result[0] = canvas->driverData->readLine;
    DBG((CVR_API, MOD_DAL, "map_axxx32_GetPointer - status:0x%0X", rc));
    return rc;
}

static
int32_t stub_GetPointer(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                        void **result, DavinciCanvas *destCanvas)
{
    DAVINCI_STUB_CRASH_N_BURN("CRASH&BURN: stub_GetPointer invoked\n");
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_GETPOINTER CDISurface_proc_GetPointer( CDISurface *THIS )
{
    switch(THIS->pixelFormat)
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if (THIS->mem[0] == NULL)
            return clut8_GetPointer;
        else
            return map_clut8_GetPointer;
    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        if (THIS->mem[0] != NULL)
            return map16BitGetPointer;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
    case DAVINCI_PIXEL_FORMAT_AYUV:
        if (THIS->mem[0] != NULL)
            return map_axxx32_GetPointer;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
#endif
        if (THIS->mem[0] != NULL)
            return map16BitGetPointer;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable GetPointer proc for pixel format %d\n", THIS->pixelFormat));
        return stub_GetPointer;
    }
}

/* *******************************************************************************
 *
 * Generic scanline buffer release.
 *
 * Supports all pixel formats and mapping types - completely generic.
 *
 ****************************************************************************** */

static
int32_t generic_releasePointer(     DavinciCanvas *canvas )
{
    if(canvas->driverData->getPointerCount == 0)
    {
        return ERR_DAVINCI_OK;  /* Already zero.Prevent rollover */
    }
    canvas->driverData->getPointerCount--;
    if ( ( canvas->driverData->readCache == NULL ) &&
         ( canvas->driverData->readLine != NULL ) )
    {
        if ( canvas->driverData->readLine != ((CDISurface *)(canvas->driverData->implementationData))->readModifyWriteBuffer )
        {
            daVinciHEAP_free( canvas->driverData->readLine );
            canvas->driverData->readLine = NULL;
        }
    }
    if (canvas->driverData->getPointerCount == 0)
    {
        canvas->driverData->readLine = NULL;
        canvas->driverData->readCache = NULL;
    }
    return ERR_DAVINCI_OK;
}

DRIVER_PROC_RELEASEPOINTER CDISurface_proc_ReleasePointer( CDISurface *THIS )
{
    return (DRIVER_PROC_RELEASEPOINTER)generic_releasePointer;
}

/* *******************************************************************************
 *
 * Writeback Pointer
 *
 ****************************************************************************** */

static
int32_t nonmapped_WriteBackPointer( DavinciCanvas *canvas )
{
    CDISurface *cdi =   (CDISurface*)canvas->driverData->implementationData;
    void    *data   =   (void *)canvas->driverData->readLine;
    int32_t x       =   canvas->driverData->cachePtrX;
    int32_t y       =   canvas->driverData->cachePtrY;
    int32_t pixels  =   canvas->driverData->width - canvas->driverData->cachePtrX;
    int32_t err;
    DBG((CVR_API, MOD_DAL, "nonmapped_WriteBackPointer"));
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    HDIDrawOSDRow(cdi->hditag, x, y, data, pixels);

    err = generic_releasePointer( canvas );
    DBG((CVR_API, MOD_DAL, "nonmapped_WriteBackPointer - status:0x%0X", err));
    return err;
}

static
int32_t mapped_WriteBackPointer( DavinciCanvas *canvas )
{
    /* Pretty easy when we're mapped */
    return generic_releasePointer( canvas );
}

DRIVER_PROC_WRITEBACKPOINTER CDISurface_proc_WriteBackPointer(CDISurface *THIS)
{
    if ( THIS->mem[0] == NULL )
        return (DRIVER_PROC_WRITEBACKPOINTER)nonmapped_WriteBackPointer;
    else
        return (DRIVER_PROC_WRITEBACKPOINTER)mapped_WriteBackPointer;
}

/* *******************************************************************************
 *
 * Scanline write routine ( write native format horizontal data, left to right )
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          -   using file system interface
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using file system interface
 *  PIXEL_FORMAT_YUV            -   using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using file system interface
 *  PIXEL_FORMAT_CLUT8          -   using memory mapped frame buffer
 *  PIXEL_FORMAT_ARGB32_PACKED  -   using memory mapped frame buffer
 *  PIXEL_FORMAT_YUV            -   using memory mapped frame buffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    -   using memory mapped frame buffer
 *
 ******************************************************************************* */

static
int32_t map_clut8_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t replaceZeroColor )
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    uint8_t *source = (uint8_t*)data;
    uint8_t *dest;
    int32_t rc;
    DBG((CVR_API, MOD_DAL, "map_clut8_WriteImageLine"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint8_t *) cdi->mem[y] + x;

    rc = daVinci2D_clut8_writeline(dest, len, data, mode, replaceZeroColor, 1);

    DBG((CVR_API, MOD_DAL, "map_clut8_WriteImageLine - status:0x%0X", rc));
    return rc;
}

static
int32_t clut8_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                             uint32_t len, void *data, int32_t mode,
                             uint32_t replaceZeroColor )
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t     *dest;
    uint8_t     *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLine"));
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    dest = (uint8_t*)cdi->readModifyWriteBuffer;

    if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        /* seed the buffer with original scanline content */
        HDIReadOSDRow(cdi->hditag, x, y, dest, len);
    }

    rc = daVinci2D_clut8_writeline(dest, len, data, mode, replaceZeroColor, 1);

    if ( rc == ERR_DAVINCI_OK )
    {
        dest = cdi->readModifyWriteBuffer;
        HDIDrawOSDRow(cdi->hditag, x, y, dest, len);
    }

    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLine - status:0x%0X", rc));
    return rc;
}

/* Balaguru - 1555ARGB */
static int32_t
map_argb1555_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                          uint32_t len, void *data, int32_t mode,
                          uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint16_t    *dest;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLine"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint16_t *) cdi->mem[y] + x;

    rc = daVinci2D_argb1555_writeline(dest, len, data, mode, color, 1);

    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLine - status:0x%0X", rc));
    return rc;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
/* ***********************************************************************************************************************************
 *  Function Name : mapXXXA4444WriteImageLine
 *  Description      : Writes Data to Dest using given parameters
 *  Parameters      : Canvas - Pointer to Onscreen/Offscreen canvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different WriteImageLine Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */
static int32_t
mapXXXA4444WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                          uint32_t len, void *data, int32_t mode,
                          uint32_t color)
{
    int32_t rc = ERR_DAVINCI_BADPARAM;
    uint16_t *dest = NULL;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLine"));
    cdi = (CDISurface*)canvas->driverData->implementationData;
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *) cdi->mem[y] + x;
    rc = swRenderXXXA4444Writeline(dest, len, data, mode, color, 1);
    DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLine - status:0x%0X", rc));
    return rc;
}
#endif


static int32_t
mapAxxx4444WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                          uint32_t len, void *data, int32_t mode,
                          uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_BADPARAM;
    uint16_t    *dest = NULL;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLine"));
    cdi = (CDISurface*)canvas->driverData->implementationData;

    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint16_t *) cdi->mem[y] + x;
    rc = swRenderAxxx4444Writeline(dest, len, data, mode, color, 1);
    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLine - status:0x%0X", rc));
    return rc;
}


static int32_t
map_axxx32_WriteImageLine(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                          uint32_t len, void *data, int32_t mode,
                          uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint32_t    *dest;
    uint32_t    *source = (uint32_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLine"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint32_t *) cdi->mem[y] + x;

    rc = swRenderAxxx32Line(dest, len, data, mode, color, 1);

    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLine - status:0x%0X", rc));
    return rc;
}

#if 0

static
int32_t stub_WriteImage(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t len, void *data, int32_t mode,
                            uint32_t alpha )
{
    printf("\nJANAKI: stub_BlendImage Called");
    OSTimeDly(100);
    DBG((CVR_FRQ, MOD_DAL, "CRASH&BURN: stub_BlendImage\n"));
    for(;;);
}

DRIVER_PROC_BLENDIMAGE map_argb32_WriteImage(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                  uint32_t w, uint32_t h, void *data,
                                  uint32_t blend_mode, uint32_t color )

{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint32_t    *dest;
    uint32_t    *source = (uint32_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    register uint32_t    *dest;
    register uint32_t    *source = (uint32_t*)data;
    int32_t stride = 1;
    int32_t row_num = 0, col_num = 0;
    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLine"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

//    dest = (uint32_t *) cdi->mem[y] + x;

    row_num = 0; /* reset agian for readability */
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;
    while(row_num++ < h)
    {
        register int s_alpha;
        int da, sa= 0;

        int rb = 0;
        int g = 0;

#ifndef USE_FAST_BLENDING
        int dr, dg, db, sr, sg, sb ;
        int inv_alpha, ida;
#endif
        dest = (uint32_t *) cdi->mem[y+row_num] + x;
        col_num = 0;

#define USE_FAST_BLENDING
        while (col_num++ < w)
        {
            /* calculate transparent colour. R, G, B calculated separately */
            /* dest = (dest.(255-alpha) + new.alpha) / 255 */
            /* where alpha is the source pixel alpha added to the
                        master blend value (not greater than 255) */
            /* the original (true) inter-plane alpha values on the
                        plane are not touched */


            s_alpha = (*source >> 24) & 0xff;

            if (s_alpha > 0)/* Source alpha > 0 */
            {
                if(s_alpha == 0xff)
                {
                    /*  If source pixels is completely opaque, just copy it to dest. No need to blend
                                */
                    *dest = *source;
                }

                else

                {
                    /* only do calculation if alpha level > 0 (otherwise
                                    source completely invisible) */

                    /* is destination pixel already completely transparent? */
                    da = (*dest >> 24) & 0xff;
                    if (da > 0)
                    {

#ifdef USE_FAST_BLENDING
                        /* ..if not then we must do a blend - so pull out
                        R G B components */
                        sa = da + s_alpha * (255 - da) / 255;

                        /* alpha blend routine */

                        /* alpha blending the source and background colors */
                        rb = (((*source & 0x00ff00ff) * s_alpha) +
                        ((*dest & 0x00ff00ff) * (0xff - s_alpha))) & 0xff00ff00;
                        g = (((*source & 0x0000ff00) * s_alpha) +
                        ((*dest & 0x0000ff00) * (0xff - s_alpha))) & 0x00ff0000;

                        *dest =  (sa << 24) | ((rb | g) >> 8);

#else


                        /* ..if not then we must do a blend - so pull out
                                            R G B components */
                        dr  = (*dest >> 16) & 0xff;
                        dg  = (*dest >> 8 ) & 0xff;
                        db  = (*dest >> 0 ) & 0xff;

                        sr = (*source >> 16) & 0xff;
                        sg = (*source >> 8 ) & 0xff;
                        sb = (*source >> 0 ) & 0xff;

                        /* perform calculation */
                        /* need to divide by 255, but we also need to
                        shift to correct pos and mask off */
                        sa = da + s_alpha * (255 - da) / 255;

                        da = da * (255 - s_alpha)>> 8;// / 255;  /* destinatin alpha X weightage */
                        ida = 255 - da;
                        dr  = (dr * da + sr * ida)>> 8;//  / 255;
                        dg  = (dg * da + sg * ida)>> 8;//  / 255;
                        db  = (db * da + sb * ida)>> 8;//  / 255;

                        /* slap pixel values together */
                        *dest = (sa << 24) | (dr << 16) | (dg << 8) | db;

#endif
                    }
                    else
                    {
                        /* case da == 0 */
                        /* ..if destination pixel is already completely transparent
                                       then use the supplied pixel colours directly
                                       but use alpha value minus the master blend
                                       ratio to match transparency with blended
                                       areas */
#ifndef   CDI_IMPROVEMENT_EXPERIMENTAL
                        sa = s_alpha << 24;
                        dr  = *source & 0x00ffffff;

                        *dest = sa | dr;
#else


                        *dest = *source;   // Highly Experimental Change
#endif
                    }
                }
            }

            dest++;
            source += stride;
        }
    }
    printf("JANAKI:: map_argb32_BlendImage Returning %d ",rc);

    return rc;
}

#endif
static
int32_t stub_WriteImageLine(    DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                uint32_t len, void *data, int32_t copyZeros,
                                uint32_t replaceZeroColor )
{
    DAVINCI_STUB_CRASH_N_BURN("CRASH&BURN: stub_WriteImageLine\n");
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_WRITEIMAGELINE CDISurface_proc_WriteImageLine( CDISurface *THIS )
{
    switch(THIS->pixelFormat)
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if (THIS->mem[0] == NULL)
            return clut8_WriteImageLine;
        else
            return map_clut8_WriteImageLine;
     case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        if (THIS->mem[0] != NULL)
            return map_argb1555_WriteImageLine;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
    case DAVINCI_PIXEL_FORMAT_AYUV:
        if (THIS->mem[0] != NULL)
            return map_axxx32_WriteImageLine;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if (THIS->mem[0] != NULL)
            return mapAxxx4444WriteImageLine;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
        if (THIS->mem[0] != NULL)
            return mapXXXA4444WriteImageLine;
#endif
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable WriteImageLine proc for pixel format %d\n", THIS->pixelFormat));
        return stub_WriteImageLine;
    }
}


DRIVER_PROC_BLENDIMAGE CDISurface_proc_WriteImage(CDISurface *THIS)
{

    return NULL;
    /* Not yet supported in HDI */
#if 0
    switch( THIS->pixelFormat )
    {
    case PIXEL_FORMAT_CLUT8:
        return stub_BlendImage;
    case PIXEL_FORMAT_ARGB32_PACKED:
        if ( THIS->mem == NULL )
        {
            printf("\nJanaki Registered  stub_BlendImage");
            return (DRIVER_PROC_BLENDIMAGE)stub_BlendImage;
        }
        else
        {
            printf("\nJanaki Registered  map_argb32_WriteImage");
            return (DRIVER_PROC_BLENDIMAGE)map_argb32_WriteImage;

        }
    case PIXEL_FORMAT_YUV:
        return stub_BlendImage;

    case PIXEL_FORMAT_ARGB4444_PACKED:
        return stub_BlendImage;
    default:
        DBG((CVR_FRQ, MOD_DAL, "ERROR: No suitable WriteImageLine proc for pixel format %d\n", THIS->pixelFormat ));
        return (DRIVER_PROC_WRITEIMAGELINE)stub_BlendImage;
    }
#endif
}

/* ***************************************************************************
 *
 * Write a vertical line of data, top to bottom, in native format
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using filesystem interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 *
 *************************************************************************** */

static int32_t
map_clut8_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t     *dest;
    uint8_t     *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLineVertical"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint8_t*)cdi->mem[y] + x;

    rc = daVinci2D_clut8_writeline(dest, len, data, mode, color, cdi->stride);

    DBG((CVR_API, MOD_DAL, "map_clut8_WriteImageLineVertical - status:0x%0X", rc));
    return rc;
}

static
int32_t clut8_WriteImageLineVertical(   DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        uint32_t len, void *data, int32_t mode,
                                        uint32_t replaceZeroColor )
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLineVertical"));
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            HDIDrawOSDRow(cdi->hditag, x, y, source, 1);
            source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] )
            {
                HDIDrawOSDRow(cdi->hditag, x, y, source, 1);
            }
            source++;
            y++;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVertical - opaque-is-color\n"));
        rc = ERR_DAVINCI_UNIMPLEMENTED;
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVertical - transp-is-color\n"));
        rc = ERR_DAVINCI_UNIMPLEMENTED;
    }

    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLineVertical - status:0x%0X", rc));
    return rc;
}

/* Balaguru - 1555ARGB */
static int32_t
map_argb1555_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x,uint32_t y,
                                  uint32_t len, void *data, int32_t mode,
                                  uint32_t color)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    uint16_t    *dest;
    int32_t     rc;
    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLineVertical"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *)cdi->mem[y] + x;

    rc = daVinci2D_argb1555_writeline((uint16_t *)dest, len, data, mode, color, cdi->stride);

    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLineVertical - status:0x%0X", rc));
    return rc;
}
static int32_t
mapAxxx4444WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x,uint32_t y,
                                  uint32_t len, void *data, int32_t mode,
                                  uint32_t color)
{
    CDISurface *cdi = NULL;
    uint16_t    *dest = NULL;
    int32_t     rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLineVertical"));
    cdi = canvas->driverData->implementationData;
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *)cdi->mem[y] + x;

    rc = swRenderAxxx4444Writeline((uint16_t *)dest, len, data, mode, color, cdi->stride);

    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLineVertical - status:0x%0X", rc));
    return rc;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
/* ***********************************************************************************************************************************
 *  Function Name : mapXXXA4444WriteImageLineVertical
 *  Description      : Writes Data to Dest vertically using given parameters
 *  Parameters      : Canvas - Pointer to OSD Canvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different WriteImageLineVertical Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */
static int32_t
mapXXXA4444WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x,uint32_t y,
                                  uint32_t len, void *data, int32_t mode,
                                  uint32_t color)
{
    CDISurface *cdi = NULL;
    uint16_t *dest = NULL;
    int32_t rc = ERR_DAVINCI_BADPARAM;
     DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLineVertical"));

    cdi = canvas->driverData->implementationData;

    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *)cdi->mem[y] + x;

    rc = swRenderXXXA4444Writeline((uint16_t *)dest, len, data, mode, color, cdi->stride);

    DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLineVertical - status:0x%0X", rc));

    return rc;

}
#endif


static int32_t
map_axxx32_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x,uint32_t y,
                                  uint32_t len, void *data, int32_t mode,
                                  uint32_t color)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    uint32_t    *dest;
    int32_t     rc;
    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLineVertical"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint32_t*)cdi->mem[y] + x;

    rc = swRenderAxxx32Line(dest, len, data, mode, color, cdi->stride);

    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLineVertical - status:0x%0X", rc));
    return rc;
}

static int32_t
stub_WriteImageLineVertical(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t len, void *data, int32_t copyZeros,
                            uint32_t replaceZeroColor )
{
    DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: stub_WriteImageLineVertical\n"));
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_WRITEIMAGELINEVERT CDISurface_proc_WriteImageLineVert(CDISurface *THIS)
{
    switch(THIS->pixelFormat)
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if (THIS->mem[0] == NULL)
            return clut8_WriteImageLineVertical;
        else
            return map_clut8_WriteImageLineVertical;
    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        if (THIS->mem[0] != NULL)
             return map_argb1555_WriteImageLineVertical;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if (THIS->mem[0] != NULL)
            return mapAxxx4444WriteImageLineVertical;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case  DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
     if (THIS->mem[0] != NULL)
            return mapXXXA4444WriteImageLineVertical;
#endif
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
    case DAVINCI_PIXEL_FORMAT_AYUV:
        if (THIS->mem[0] != NULL)
            return map_axxx32_WriteImageLineVertical;
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable WriteImageLineVertical proc for pixel format %d\n", THIS->pixelFormat));
        return stub_WriteImageLineVertical;
    }
}

/* **************************************************************************
 *
 * Write a horizontal scanline of data, right to left, in native format.
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using filesystem interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 ************************************************************************** */

static int32_t
map_clut8_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                uint32_t len, void *data, int32_t mode,
                                uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t     *dest;
    uint8_t     *source = data;
    CDISurface *cdi = canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "map_clut8_WriteImageLineReverse"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint8_t*)cdi->mem[y] + x;

    rc = daVinci2D_clut8_writeline(dest, len, data, mode, color, -1);

    DBG((CVR_API, MOD_DAL, "map_clut8_WriteImageLineReverse - status:0x%0X", rc));
    return rc;
}

static int32_t
clut8_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                            uint32_t len, void *data, int32_t mode,
                            uint32_t color)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    int32_t rc = ERR_DAVINCI_FAILED;
    uint8_t *source = data;
    uint8_t *dest = cdi->readModifyWriteBuffer;
    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLineReverse"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    if(mode != WRITEIMAGELINEMODE_COPY)
    {
        HDIReadOSDRow(cdi->hditag, x - (len - 1), y, dest, len);
    }

    dest += len - 1;

    rc = daVinci2D_clut8_writeline(dest, len, data, mode, color, -1);

    HDIDrawOSDRow(cdi->hditag, x, y, cdi->readModifyWriteBuffer, len);

    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLineReverse - status:0x%0X", rc));
    return rc;
}

/* Balaguru - 1555ARGB */
static int32_t
map_argb1555_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint16_t    *dest;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLineReverse"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint16_t *) cdi->mem[y] + x;

    rc = daVinci2D_argb1555_writeline(dest, len, data, mode, color, -1);

    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLineReverse - status:0x%0X", rc));
    return rc;
}

static int32_t
mapAxxx4444WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_BADPARAM;
    uint16_t    *dest = NULL;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLineReverse"));
    cdi = (CDISurface*)canvas->driverData->implementationData;
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *) cdi->mem[y] + x;
    rc = swRenderAxxx4444Writeline(dest, len, data, mode, color, -1);

    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLineReverse - status:0x%0X", rc));
    return rc;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
/* ***********************************************************************************************************************************
 *  Function Name :mapXXXA4444WriteImageLineReverse
 *  Description      : Writes Data to Dest in reverse order ie from right to left using given parameters
 *  Parameters      : Canvas - Pointer to Dynamiccanvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different WriteImageLine Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */

static int32_t
mapXXXA4444WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_BADPARAM;
    uint16_t    *dest = NULL;
    CDISurface *cdi = NULL;
    DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLineReverse"));
    cdi = (CDISurface*)canvas->driverData->implementationData;
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *) cdi->mem[y] + x;
    rc = swRenderXXXA4444Writeline(dest, len, data, mode, color, -1);

    DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLineReverse - status:0x%0X", rc));
    return rc;
}
#endif

static int32_t
map_axxx32_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                 uint32_t len, void *data, int32_t mode,
                                 uint32_t color)
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint32_t    *dest;
    uint32_t    *source = (uint32_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLineReverse"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;

    dest = (uint32_t *) cdi->mem[y] + x;

    rc = swRenderAxxx32Line(dest, len, data, mode, color, -1);

    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLineReverse - status:0x%0X", rc));
    return rc;
}

static int32_t
stub_WriteImageLineReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                           uint32_t len, void *data, int32_t copyZeros,
                           uint32_t replaceZeroColor)
{
    DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: stub_WriteImageLineReverse\n"));
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_WRITEIMAGELINEVERT CDISurface_proc_WriteImageLineReverse(CDISurface *THIS)
{
    switch(THIS->pixelFormat)
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if (THIS->mem[0] == NULL)
            return clut8_WriteImageLineReverse;
        else
            return map_clut8_WriteImageLineReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        if (THIS->mem[0] != NULL)
            return map_argb1555_WriteImageLineReverse;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if (THIS->mem[0] != NULL)
            return mapAxxx4444WriteImageLineReverse;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
         if (THIS->mem[0] != NULL)
         return mapXXXA4444WriteImageLineReverse;
#endif
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
    case DAVINCI_PIXEL_FORMAT_AYUV:
        if(THIS->mem[0] != NULL)
            return map_axxx32_WriteImageLineReverse;
    default:
        DBG((CVR_FRQ, MOD_DAL, "ERROR: No suitable WriteImageLineReverse proc for pixel format %d\n", THIS->pixelFormat));
        return stub_WriteImageLineReverse;
    }
}

/* ***************************************************************************
 *
 * Write a vertical line of data, bottom to top, in native format.
 *
 * Implemented:
 *  PIXEL_FORMAT_CLUT8          using filesystem interface
 *  PIXEL_FORMAT_ARGB32_PACKED  using file system interface
 *  PIXEL_FORMAT_ARGB4444_PACKED    using file system interface
 *  PIXEL_FORMAT_YUV            using file system interface
 *  PIXEL_FORMAT_CLUT8          using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB32_PACKED  using memory mapped framebuffer
 *  PIXEL_FORMAT_ARGB4444_PACKED    using memory mapped framebuffer
 *  PIXEL_FORMAT_YUV            using memory mapped framebuffer
 *
 ************************************************************************** */

static int32_t
map_clut8_WriteImageLineVerticalReverse(DavinciCanvas *canvas, uint32_t x, uint32_t y,
                                        uint32_t len, void *data, int32_t mode,
                                        uint32_t color)
{
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t     *dest;
    DBG((CVR_API, MOD_DAL, "map_clut8_WriteImageLineVerticalReverse"));
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;
    dest = (uint8_t*)cdi->mem[y] + x;

    rc = daVinci2D_clut8_writeline(dest, len, data, mode, color, -cdi->stride);

    DBG((CVR_API, MOD_DAL, "map_clut8_WriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}

static int32_t
clut8_WriteImageLineVerticalReverse(DavinciCanvas *canvas,
                                    uint32_t x, uint32_t y,
                                    uint32_t len, void *data, int32_t mode,
                                    uint32_t replaceZeroColor )
{
    int32_t     rc = ERR_DAVINCI_FAILED;
    uint8_t *source = (uint8_t*)data;
    CDISurface *cdi = (CDISurface*)canvas->driverData->implementationData;
    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLineVerticalReverse"));
    x+=canvas->driverData->x;
    y+=canvas->driverData->y;

    if ( mode == WRITEIMAGELINEMODE_COPY )
    {
        while ( len-- > 0 )
        {
            HDIDrawOSDRow(cdi->hditag, x, y, source, 1);
            source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_COPY_NON_TRANSP )
    {
        while ( len-- > 0 )
        {
            if ( source[0] )
            {
                HDIDrawOSDRow(cdi->hditag, x, y, source, 1);
            }
            source++;
            y--;
        }
        rc = ERR_DAVINCI_OK;
    } else if ( mode == WRITEIMAGELINEMODE_OPAQUE_IS_COLOR )
    {
        DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVerticalReverse - opaque-is-color\n"));
        rc = ERR_DAVINCI_UNIMPLEMENTED;
    } else if ( mode == WRITEIMAGELINEMODE_TRANSP_IS_COLOR )
    {
        DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: clut8_WriteImageLineVerticalReverse - transp-is-color\n"));
        rc = ERR_DAVINCI_UNIMPLEMENTED;
    }
    DBG((CVR_API, MOD_DAL, "clut8_WriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}

/* Balaguru - 1555ARGB */
static int32_t
map_argb1555_WriteImageLineVerticalReverse(DavinciCanvas *canvas,
                                         uint32_t x,uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t color)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    uint16_t    *dest;
    int32_t     rc;
    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLineVerticalReverse"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *)cdi->mem[y] + x;

    rc = daVinci2D_argb1555_writeline( (uint16_t *)dest, len, data, mode, color, -cdi->stride);

    DBG((CVR_API, MOD_DAL, "map_argb1555_WriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}
static int32_t
mapAxxx4444WriteImageLineVerticalReverse(DavinciCanvas *canvas,
                                         uint32_t x,uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t color)
{
    CDISurface *cdi = NULL;
    uint16_t    *dest = NULL;
    int32_t     rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLineVerticalReverse"));
    cdi = canvas->driverData->implementationData;

    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *)cdi->mem[y] + x;
    rc = swRenderAxxx4444Writeline( (uint16_t *)dest, len, data, mode, color, -((int32_t)cdi->stride));

    DBG((CVR_API, MOD_DAL, "mapAxxx4444WriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}

#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
/* ***********************************************************************************************************************************
 *  Function Name : mapXXXA4444WriteImageLineVerticalReverse
 *  Description      : Writes Data to Dest vertically from bottom to top using given parameters
 *  Parameters      : Canvas - Pointer to OSD canvas,
                          : x ,y     - Point where coping starts from.
                          : Data    - pixels in RGBA4444
                          : datalen - No. of pixels
                          : mode    - Different WriteImageLineVertical Copy modes
*  Returns            : Appropriate Davinci Error Code
 *********************************************************************************************************************************** */
static int32_t
mapXXXA4444WriteImageLineVerticalReverse(DavinciCanvas *canvas,
                                         uint32_t x,uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t color)
{
    CDISurface *cdi = NULL;
    uint16_t *dest = NULL;
    int32_t  rc = ERR_DAVINCI_BADPARAM;
    DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLineVerticalReverse"));
    cdi = canvas->driverData->implementationData;

    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint16_t *)cdi->mem[y] + x;

    rc = swRenderXXXA4444Writeline((uint16_t *)dest, len, data, mode, color, -((int32_t)cdi->stride));

    DBG((CVR_API, MOD_DAL, "mapXXXA4444WriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}
#endif

static int32_t
map_axxx32_WriteImageLineVerticalReverse(DavinciCanvas *canvas,
                                         uint32_t x,uint32_t y,
                                         uint32_t len, void *data, int32_t mode,
                                         uint32_t color)
{
    CDISurface *cdi = canvas->driverData->implementationData;
    uint32_t    *dest;
    int32_t     rc;
    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLineVerticalReverse"));
    x += canvas->driverData->x;
    y += canvas->driverData->y;
    dest = (uint32_t*)cdi->mem[y] + x;

    rc = swRenderAxxx32Line(dest, len, data, mode, color, -cdi->stride);

    DBG((CVR_API, MOD_DAL, "map_axxx32_WriteImageLineVerticalReverse - status:0x%0X", rc));
    return rc;
}

static int32_t
stub_WriteImageLineVerticalReverse(DavinciCanvas *canvas,
                                   uint32_t x, uint32_t y,
                                   uint32_t len, void *data,
                                   int32_t copyZeros, uint32_t replaceZeroColor)
{
    DBG((CVR_ERR, MOD_DAL, "CRASH&BURN: stub_WriteImageLineVerticalReverse\n"));
    return ERR_DAVINCI_UNIMPLEMENTED;
}

DRIVER_PROC_WRITEIMAGELINEVERTREVERSE CDISurface_proc_WriteImageLineVertReverse( CDISurface *THIS )
{
    switch(THIS->pixelFormat)
    {
    case DAVINCI_PIXEL_FORMAT_CLUT8:
        if (THIS->mem[0] == NULL)
            return clut8_WriteImageLineVerticalReverse;
        else
            return map_clut8_WriteImageLineVerticalReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED: /* Balaguru - 1555ARGB */
        if (THIS->mem[0] != NULL)
            return map_argb1555_WriteImageLineVerticalReverse;
    case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
    case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
        if (THIS->mem[0] != NULL)
            return mapAxxx4444WriteImageLineVerticalReverse;
    case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
    case DAVINCI_PIXEL_FORMAT_AYUV:
        if(THIS->mem[0] != NULL)
            return map_axxx32_WriteImageLineVerticalReverse;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
    case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
        if(THIS->mem[0] != NULL)
            return mapXXXA4444WriteImageLineVerticalReverse;
#endif
    default:
        DBG((CVR_ERR, MOD_DAL, "ERROR: No suitable WriteImageLineVerticalReverse proc for pixel format %d\n", THIS->pixelFormat));
        return stub_WriteImageLineVerticalReverse;
    }
}

/* **************************************************************************
 *
 * Routine to get surface dimensions - completely generic.
 *
 ************************************************************************** */

int32_t CDISurface_generic_getDimensions(CDISurface *THIS, int32_t *pw, int32_t *ph)
{
    pw[0] = THIS->pixWidth;
    ph[0] = THIS->pixHeight;
    return ERR_DAVINCI_OK;
}

/* **************************************************************************
 *
 * Routine to get output window - generic.
 *
 ************************************************************************** */

int32_t CDISurface_generic_getOutputWindow( CDISurface *THIS, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph )
{
    *px = THIS->output.x;
    *py = THIS->output.y;
    *pw = THIS->output.w;
    *ph = THIS->output.h;

    return ERR_DAVINCI_OK;
}

/* ***************************************************************************
 *
 * Routine to set output window - generic.
 *
 ************************************************************************** */

int32_t CDISurface_generic_setOutputWindow( CDISurface *THIS, int32_t x, int32_t y, int32_t w, int32_t h )
{
    int rc = ERR_DAVINCI_UNIMPLEMENTED;
    int sidx = THIS->surfaceIdx;
    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_setOutputWindow %d %dx%d@%d,%d", THIS->surfaceIdx, w, h, x, y));
    if (sidx < 4 && davinci_personality.surfaces[sidx].pfSetIOWindows != NULL)
    {
        rc = davinci_personality.surfaces[sidx].pfSetIOWindows( -1, -1, -1, -1, x, y, w, h );
    }
    else if(THIS->surfaceIdx == VIDEO_INDEX)
    {
        HDI_STATUS s = HDISetOutputVideoWindowXt(0, x, y, w, h);
        rc = HDI2DV(s);
    }

    if(rc == ERR_DAVINCI_OK)
    {
        THIS->output.x = x;
        THIS->output.y = y;
        THIS->output.w = w;
        THIS->output.h = h;
    }

    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_setOutputWindow - status:0x%0X", rc));
    return rc;
}

/* ***************************************************************************
 *
 * Routine to get input window - generic.
 *
 ************************************************************************** */

int32_t CDISurface_generic_getInputWindow( CDISurface *THIS, int32_t *px, int32_t *py, int32_t *pw, int32_t *ph )
{
    *px = THIS->input.x;
    *py = THIS->input.y;
    *pw = THIS->input.w;
    *ph = THIS->input.h;

    return ERR_DAVINCI_OK;
}

/* ***************************************************************************
 *
 * Routine to set input window - generic.
 *
 *************************************************************************** */

int32_t CDISurface_generic_setInputWindow(CDISurface *THIS, int32_t x,
                                          int32_t y, int32_t w, int32_t h)
{
    int sidx = THIS->surfaceIdx;
    int rc = ERR_DAVINCI_NOACCESS;
    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_setInputWindow"));
    if (sidx < 4 && davinci_personality.surfaces[sidx].pfSetIOWindows)
    {

         rc = davinci_personality.surfaces[sidx].pfSetIOWindows( x, y, w, h, -1, -1, -1, -1 );

    }
    else if(THIS->surfaceIdx == VIDEO_INDEX)
    {
        HDI_STATUS s = HDISetInputVideoWindowXt(0, x * 32768 / f_screen_width,
                                                y * 32768 / f_screen_height,
                                                w * 32768 / f_screen_width,
                                                h * 32768 / f_screen_height);
        rc = HDI2DV(s);
    }

    if(rc == ERR_DAVINCI_OK)
    {
        THIS->input.x = x;
        THIS->input.y = y;
        THIS->input.w = w;
        THIS->input.h = h;
    }

    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_setInputWindow - status:0x%0X", rc));
    return rc;
}

/* ***************************************************************************
 *
 * Routine to get global alpha - generic code.
 *
 *************************************************************************** */

int32_t CDISurface_generic_getMixWeight(CDISurface *THIS, uint8_t *res)
{
    int sidx = THIS->surfaceIdx;
    int rc;
    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_getMixWeight"));
    if(sidx < 4 && davinci_personality.surfaces[sidx].pfGetMixWeight != NULL)
    {
        rc = davinci_personality.surfaces[sidx].pfGetMixWeight(res);
    }
    else
    {
        if(res)
            *res = THIS->mix_weight;
        rc = ERR_DAVINCI_OK;
    }

    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_getMixWeight - status:0x%0X", rc));
    return rc;
}

/* ***************************************************************************
 *
 * Routine to set global alpha - generic code.
 *
 *************************************************************************** */

int32_t CDISurface_generic_setMixWeight(CDISurface *THIS, uint8_t alpha)
{
    int rc = ERR_DAVINCI_FAILED;
    int sidx = THIS->surfaceIdx;
    HDI_STATUS s;
    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_setMixWeight"));
    if (sidx < 4 && davinci_personality.surfaces[sidx].pfSetMixWeight != NULL)
    {
        rc = davinci_personality.surfaces[sidx].pfSetMixWeight(alpha);
    }
    else if(THIS->surfaceIdx == VIDEO_INDEX)
    {
        s = HDISetVideoPlaneFadeXt(0, alpha);
        rc = HDI2DV(s);
    }
    else if(THIS->surfaceIdx == STILL_INDEX)
    {
        s = HDISetStillPlaneFadeXt(0, alpha);
        rc = HDI2DV(s);
    }

    if(rc == ERR_DAVINCI_OK)
    {
        THIS->mix_weight = alpha;
    }

    DBG((CVR_MJR, MOD_DAL, "CDISurface_generic_setMixWeight - status:0x%0X", rc));
    return rc;
}

/* ***************************************************************************
 *
 * Routine to get the enabled status ( on blender? ) of a surface - generic.
 *
 *************************************************************************** */

int32_t CDISurface_generic_getEnableStatus( CDISurface *THIS, BOOLEAN *res )
{
    res[0] = THIS->visible;
    return ERR_DAVINCI_OK;
}

/* ***************************************************************************
 *
 * Routine to enable surface ( place on blender ) - generic code.
 *
 *************************************************************************** */

int32_t osd_enable( CDISurface *THIS, BOOLEAN flag )
{
    HDI_STATUS s = NOT_OK;
    DBG((CVR_MJR, MOD_DAL, "osd_enable"));
    DBG((CVR_FRQ, MOD_DAL, "%s Surface",((flag == TRUE) ? "Enable" : "Disable ")));
   if(hd_osd)
    {

        s = HDIOSDSetActiveSurfaceXt(0, osd1.primary, flag, FALSE) ;
        if ( s == OK )
        {
            osd1.dirty = 1;
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "osd_enable:HDIOSDSetActiveSurfaceXt failed s=%d", s));
        }
    }
    else
    {
        if(flag)
        {
            HDIShowOSDArea(THIS->hditag);
            HDISetOSDActivePage(THIS->surfaceIdx - 2);
        }
        else
        {
            HDIHideOSDArea(THIS->hditag);
        }
    }
    DBG((CVR_MJR, MOD_DAL, "osd_enable status:0x%0X", HDI2DV(s)));
    return HDI2DV(s);
}

int32_t still_enable(CDISurface *THIS, BOOLEAN enabled)
{
    HDI_STATUS status = NOT_OK;
    DBG((CVR_API, MOD_DAL, "still_enable"));
    DBG((CVR_FRQ, MOD_DAL, "StillPlane Expected to be %s", ((enabled == TRUE) ? "Enabled" : "Disabled")));
    status = HDIEnableStillPlaneXt(0, enabled);
    DBG((CVR_API, MOD_DAL, "still_enable - status:0x%0X", HDI2DV(status)));
    return HDI2DV(status);
}

int32_t video_enable(CDISurface *THIS, BOOLEAN enabled)
{
    DBG((CVR_MJR, MOD_DAL, "video_enable"));
    HDIEnableVideoPlaneXt(0, enabled);
    DBG((CVR_MJR, MOD_DAL, "video_enable - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

int32_t CDISurface_generic_enable(CDISurface *THIS, BOOLEAN enabled)
{
    THIS->visible = enabled;

    switch(THIS->surfaceIdx){
    case STILL_INDEX:
        return still_enable(THIS, enabled);
    case VIDEO_INDEX:
        return video_enable(THIS, enabled);
    case OSD1_P0_INDEX:
    case OSD1_P1_INDEX:
    case OSD2_P0_INDEX:
    case OSD2_P1_INDEX:
    case ANIM_INDEX:

        return osd_enable(THIS, enabled);
    }

    return ERR_DAVINCI_FAILED;
}

/* ****************************************************************************
 *
 * Generic routine, surface updated
 *
 **************************************************************************** */
void CDISurface_LockOSD(void)
{
    g_beginPaint = TRUE;
    osd1.dirty = 0;
}


void CDISurface_UnLockOSD(void)
{
    g_beginPaint = FALSE;
    osd1.dirty = 1;
}

int32_t freezeOSD(void)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_MJR, MOD_DAL, "freezeOSD()"));
#if defined (GRAPHICS_TWO_SURFACE_MODEL) && !defined (GRAPHICS_VIRTUAL_SCREEN)
	rc = ERR_DAVINCI_NOT_SUPPORTED;
#else
    {
        osd1.isFrozen = TRUE;
        osd1.freezeCount++;
        rc = ERR_DAVINCI_OK;
    }
#endif
    DBG((CVR_MJR, MOD_DAL, "freezeOSD - status:0x%0X", rc));
    return rc;
}
int32_t unfreezeOSD(void)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    DBG((CVR_MJR, MOD_DAL, "unfreezeOSD()"));
#if defined (GRAPHICS_TWO_SURFACE_MODEL) && !defined (GRAPHICS_VIRTUAL_SCREEN)
	rc = ERR_DAVINCI_NOT_SUPPORTED;
#else
/*  else */
    {

        if(osd1.freezeCount == 0)
        {
            rc = ERR_DAVINCI_NO_ACTION;
        }
        else
        {
            osd1.freezeCount--;
            if(osd1.freezeCount == 0)
            {
                osd1.isFrozen = FALSE;
            }
            rc = ERR_DAVINCI_OK;
        }
    }
#endif
    DBG((CVR_MJR, MOD_DAL, "unfreezeOSD - status:0x%0X", rc));
    return rc;
}

int32_t CDISurface_generic_updated( CDISurface *THIS )
{
    int32_t  rc = ERR_DAVINCI_FAILED;
    uint32_t sidx = THIS->surfaceIdx;
    DBG((CVR_API, MOD_DAL, "CDISurface_generic_updated"));

    switch ( sidx )
    {
        case OSD1_P0_INDEX:
        {
            osd1.dirty = TRUE;
            rc = ERR_DAVINCI_OK;
            break;

        }
#ifndef GRAPHICS_TWO_SURFACE_MODEL
        case OSD1_P1_INDEX:
        {
            if(osd1.page == 1)
            {
                osd1.dirty = TRUE;
                rc = ERR_DAVINCI_OK;
            }
            break;
        }
#endif
        default:
        {
          if (THIS->surfaceIdx > 0x0F && THIS->surfaceIdx < 0xEF)
          {
              THIS->dirty = TRUE;
              rc = ERR_DAVINCI_OK;
          }
        }
    }

    DBG((CVR_API, MOD_DAL, "CDISurface_generic_updated - status:0x%0X", rc));
    return rc;
}

/* ****************************************************************************
 *
 * Routine sync line (copy) from one surface to another, but only when
 * both surfaces are the same pixel encoding please! (Used by "shadow"
 * canvases in daVinci )
 *
 **************************************************************************** */

int32_t CDISurface_generic_syncLine(CDISurface *source, CDISurface *dest,
                                    uint32_t line, uint32_t x, uint32_t width)
{
    DBG((CVR_API, MOD_DAL, "CDISurface_generic_syncLine"));
    /* Warning - this will break on any planar mode */
    if (source->mem[0])
    {
        uint8_t *s = (uint8_t*)source->mem[line] + x;
        uint8_t *d = (uint8_t*)dest->mem[line] + x;
        memcpy( d, s, width );
    } else {
        HDICopyOSDBlock(source->hditag, dest->hditag, x, line, width, 1,
                        x, line);
    }

    DBG((CVR_API, MOD_DAL, "CDISurface_generic_syncLine - status:0x%0X", ERR_DAVINCI_OK));
    return ERR_DAVINCI_OK;
}

/* ************************************************************************** */

static HDI_STATUS iframe_wait(int state, int timeout)
{
    uint8_t err;

    DBG((CVR_FRQ, MOD_DAL, "waiting for iframe decoder state %d", state));

    OSSemPend(iframe_sem, timeout, &err);

    return iframe_decoder_state == state? OK: NOT_OK;
}

int32_t stillplane_decodeIFrame(CDISurface *THIS, int32_t x,
                                        int32_t y, void *buffer, uint32_t len)
{
    uint8_t *data = buffer;
    HDI_STATUS s;
    int32_t ret;
    uint8_t ife;
    DBG((CVR_API, MOD_DAL, "stillplane_decodeIFrame"));
    ife = len >> 24;
    len &= 0xffffff;

    /* Wait for any current decode to finish.  If it takes longer than
       1 second, we attempt to proceed anyway. */
    iframe_wait(IFRAME_IDLE, 100);
    s = HDIResetIFrameLoadXt(0);

    while(s == OK && len > 0)
    {
        int slen = len > 0xffff? 0xffff: len;
        iframe_decoder_state = IFRAME_LOADING;
        s = HDIRequestIFrameLoadXt(0, data, slen, buffer, 0);
        len -= slen;
        data += slen;
        if(s != OK)
            break;
        s = iframe_wait(IFRAME_LOADED, 100);
    }

    if(s == OK)
    {
        iframe_event = ife;
        iframe_decoder_state = IFRAME_DECODING;
        s = HDIDecodeToStillXt(0, STILL_PAGE_0, x, y);
    }

    if(s != OK)
    {
        iframe_decoder_state = IFRAME_IDLE;
        OSSemPost(iframe_sem);
    }

    ret = HDI2DV(s);
    DBG((CVR_API, MOD_DAL, "stillplane_decodeIFrame - status:0x%0X", ret));
    return ret;
}

static void fingerprintSemPendTimeout(uint32_t timeout, uint8_t *err)
{
    static BOOLEAN initialised = FALSE;

    if(initialised == FALSE)
    {
        fingerprint_sem = OSSemCreate(1);
        initialised = TRUE;
    }

    OSSemPend(fingerprint_sem, timeout, err);
}

static void fingerprintSemPend()
{
    static BOOLEAN initialised = FALSE;
    uint8_t err;
    if(initialised == FALSE)
    {
        fingerprint_sem = OSSemCreate(1);
        initialised = TRUE;
    }

    OSSemPend(fingerprint_sem, 30, &err);
}


static void fingerprintSemPost(void)
{
    OSSemPost(fingerprint_sem);

}

/* ***************************************************************************

    HiDefintion

*************************************************************************** */



int32_t SetOSDResolution(uint32_t resolution)
{
    HDI_STATUS hdi_status = NOT_OK ;
    int32_t davinci_rc = OK;
    uint32_t pwidth,pheight;

#ifdef HD_GRAPHICS

    hdiTransition_Lock(0);
	cdi_refreshLock(0);

	#ifdef WIN32
	{
		/* For locking the simulator Refresh task from trying to update OSD - Nishanth */
		extern void Simulator_LockOSD();
		Simulator_LockOSD();
	}
	#endif

    hdi_status = OK;
    davinci_rc = HDI2DV(hdi_status);

    if(davinci_rc == ERR_DAVINCI_OK)
    {
        fingerprint_destroy_all();
        LGFreeAllOSDAreas();

        /* Free Existing Surfaces */
        hdi_status = HDIOSDFreeVRAM(osd1.primary);
        if ( hdi_status != OK )
        {
            DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd1.primary hdi_status=%d", hdi_status));
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd1.back);
            if ( hdi_status != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd1.back hdi_status=%d", hdi_status));
            }
        }
#ifndef GRAPHICS_TWO_SURFACE_MODEL
        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd1.pages[0]);
            if ( hdi_status != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd1.pages[0] hdi_status=%d", hdi_status));
            }
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd1.pages[1]);
            if ( hdi_status != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd1.pages[1] hdi_status=%d", hdi_status));
            }
        }
#endif
#ifdef FEATURE_ANIMAGIK
        if(hdi_status == OK)
		{
            hdi_status = HDIOSDFreeVRAM(osd2.primary);
            if ( hdi_status != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd2.primary hdi_status=%d", hdi_status));
            }
		}

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd2.back);
            if ( hdi_status != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd2.back hdi_status=%d", hdi_status));
            }
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd2.pages[0]);
            if ( hdi_status != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd2.pages[0] hdi_status=%d", hdi_status));
            }
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd2.pages[1]);
            if ( hdi_status != OK )
            {
                DBG((CVR_ERR, MOD_DAL, "SetOSDResolution:HDIOSDFreeVRAM failed for osd2.pages[1] hdi_status=%d", hdi_status));
            }
        }
#endif
        davinci_rc =  daVinci2D_DestroyStillPlane();

        if((hdi_status == OK) && (davinci_rc == OK ))
        {
            /* Set the osd format internal variable appropriately */
            //CORESetOSDFormats(osd_formats);
            if (cdi_start(&pwidth, &pheight,0) == ERR_DAVINCI_OK)
            {
				davinci_rc = ReConfigureCDISurface(f_screen_width,f_screen_height);
#ifdef FEATURE_ANIMAGIK
				ReConfigureAnimCanvas(f_screen_width,f_screen_height);
#endif
                if(davinci_rc == ERR_DAVINCI_OK)
                {
					cdi_refreshUnLock ();
                    hdiTransition_UnLock();

					#ifdef WIN32
					{
						/* For un-locking the simulator Refresh task - Nishanth */
						extern void Simulator_UnLockOSD();
						Simulator_UnLockOSD();
					}
					#endif

                    return ERR_DAVINCI_OK ;
                }
            }
        }
    }

	cdi_refreshUnLock();
	hdiTransition_UnLock();


	#ifdef WIN32
	{
		/* For un-locking the simulator Refresh task - Nishanth */
		extern void Simulator_UnLockOSD();
		Simulator_UnLockOSD();
	}
	#endif

#endif

    return ERR_DAVINCI_FAILED;
}

int32_t CDISetInputResolution(uint32_t resolution)
{
    return SetOSDResolution(resolution);
}

int32_t CDISetOutputResolution(uint32_t resolution)
{
	return ERR_DAVINCI_OK;
}

int32_t CDIGraphicsDevices_Init(void)
{
    OS_EVENT    *cdirefresh_lock    = NULL;

#ifdef DAVINCI_ENABLE_CANVAS_VALIDATION
    davinciDebug_enableCanvasValidation();
#endif

	 /* START - create cdiRefresh semaphore, which would be used by refresh task and onscreen */
	cdirefresh_lock   =  OSSemCreate(1);
	if(cdirefresh_lock == NULL)
	{
		DBG((CVR_ERR, MOD_DAL, "CDIGraphicsInit() Unable to create semaphore cdirefresh_lock\n"));
		return ERR_DAVINCI_FAILED;
	}

	osdRefreshLock.ownedTaskID = DAVINCI_INVALID_TASK_ID;
    osdRefreshLock.lockCount = 0;
    osdRefreshLock.sem = cdirefresh_lock;
    /* Create default  app lication plane group for overlay: Only overlay planes supported in HDI  */
    DavinciPlane_createApplicationPlaneGroup((void*)DAVINCI_APP_ID_OVERLAY, DAVINCI_APP_ZORDER_OVERLAY);
#ifdef FEATURE_ANIMAGIK
    InitAnimationEngine();
#endif
	return ERR_DAVINCI_OK;
}

int32_t  iframesurface_clear(uint32_t x, uint32_t y, uint32_t width, uint32_t height,uint32_t argb)
{
    return ERR_DAVINCI_OK;
}


/* Balaguru - Transparency fix */
STATUS APISetOSDSurfacesFormat(OSD_FORMATS  osd_formats)
{
    HDI_STATUS hdi_status;
    int32_t davinci_rc;
    int32_t pwidth,pheight;

    if((osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI( DAVINCI_PIXEL_FORMAT_RGB565_PACKED)) &&
        (osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI( DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED)) &&
        (osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI( DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED)) &&
        (osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI(  DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED)) &&
        (osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI( DAVINCI_PIXEL_FORMAT_CLUT8)) &&
        (osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI( DAVINCI_PIXEL_FORMAT_ARGB32_PACKED)) &&
        (osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI( DAVINCI_PIXEL_FORMAT_AYUV))
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
        &&
        (osd_formats != PIXEL_FORMAT_DAVINCI_2_CDI(DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED))
#endif
        )
    {
        return ILLEGAL_PARAMETER;
    }

    hdiTransition_Lock(0);

    /*hdi_status = HDISetOSDFormat(osd_formats);*/
    davinci_rc = HDI2DV(hdi_status);

    if(davinci_rc == ERR_DAVINCI_OK)
    {
        fingerprint_destroy_all();
        LGFreeAllOSDAreas();
        DestroyAllCanvases();

        /* Free Existing Surfaces */
        hdi_status = HDIOSDFreeVRAM(osd1.primary);
        if ( hdi_status!= OK )
        {
            DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd1.primary hdi_status=%d", hdi_status));
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd1.back);
            if ( hdi_status!= OK )
            {
                DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd1.back hdi_status=%d", hdi_status));
            }
        }
#ifndef  GRAPHICS_TWO_SURFACE_MODEL
        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd1.pages[0]);
            if ( hdi_status!= OK )
            {
                DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd1.pages[0] hdi_status=%d", hdi_status));
            }
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd1.pages[1]);
            if ( hdi_status!= OK )
            {
                DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd1.pages[1] hdi_status=%d", hdi_status));
            }
        }
#endif
#ifdef FEATURE_ANIMAGIK
        if ( hdi_status == OK)
		{
            hdi_status = HDIOSDFreeVRAM(osd2.primary);
            if ( hdi_status!= OK )
            {
                DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd2.primary hdi_status=%d", hdi_status));
            }
		}

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd2.back);
            if ( hdi_status!= OK )
            {
                DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd2.back hdi_status=%d", hdi_status));
            }
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd2.pages[0]);
            if ( hdi_status!= OK )
            {
                DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd2.pages[0] hdi_status=%d", hdi_status));
            }
        }

        if(hdi_status == OK)
        {
            hdi_status = HDIOSDFreeVRAM(osd2.pages[1]);
            if ( hdi_status!= OK )
            {
                DBG((CVR_ERR, MOD_DAL, "APISetOSDSurfacesFormat:HDIOSDFreeVRAM failed for osd2.pages[1] hdi_status=%d", hdi_status));
            }
        }
#endif
        if(hdi_status == OK)
        {
            /* Set the osd format internal variable appropriately */
            CORESetOSDFormats(PIXEL_FORMAT_DAVINCI_2_CDI( osd_formats));

			/* The primary surface access is a change in HDI4 spec, and expected
			   to be available in all future HDI4 based systems.
			   SkyLife specific change is made here for using Primary surface for interactive applications
			   to improve performance. This is not generalized as the C EPG is not tested with this change.
			   TODO : This part of the code should be made generic based on global configuration of the Graphics system.
			*/


            if (cdi_start( &pwidth, &pheight,0) == ERR_DAVINCI_OK)
            {
                davinci_rc = ReConfigureCDISurface(f_screen_width,f_screen_height);
                if(davinci_rc == ERR_DAVINCI_OK)
                {
                    hdiTransition_UnLock();
                    return OK;
                }
            }
        }
    }

    hdiTransition_UnLock();

    return NOT_OK;
}

int32_t cdi_getosdformat(uint32_t  *osdformat)
{
    switch( osd_format)
    {
        case PALETTE:
        {
            *osdformat= DAVINCI_PIXEL_FORMAT_CLUT8;
        }
        break;
        case ARGB_8888:
        {
            *osdformat=DAVINCI_PIXEL_FORMAT_ARGB32_PACKED;
        }
        break;
        case AYUV_8888:
        {
            *osdformat=DAVINCI_PIXEL_FORMAT_AYUV;
        }
        break;
        case ARGB_4444:
        {
            *osdformat=DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED;
        }
        break;
        case ABGR_4444:
        {
            *osdformat=DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED;
        }
        break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
        case RGBA_4444:
        {
            *osdformat = DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED;
        }
        break;
#endif
        case RGB_565:
        {
            *osdformat=DAVINCI_PIXEL_FORMAT_RGB565_PACKED;
        }
        break;
        case ARGB_1555:
        {
        	*osdformat=DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED;
        }
        break;
        default :
        {
        	*osdformat=0;
        }
        break;
    }
    return OK;
}

DRIVER_PROC_SHADEAREA CDISurface_proc_ShadeRect(CDISurface *THIS)
{
   switch (THIS->pixelFormat)
   {
     case DAVINCI_PIXEL_FORMAT_ARGB32_PACKED:
         return swRenderAxxx32CanvasShadeRect;
         break;
     case DAVINCI_PIXEL_FORMAT_ARGB4444_PACKED:
     case DAVINCI_PIXEL_FORMAT_ABGR4444_PACKED:
         return swRenderAxxx16CanvasShadeRect;
         break;
#ifdef GRAPHICS_OSD_PIXEL_FORMAT_RGBA4444
     case DAVINCI_PIXEL_FORMAT_RGBA4444_PACKED:
         return swRenderXXXA4444CanvasShadeRect;
         break;
#endif
     case DAVINCI_PIXEL_FORMAT_ARGB1555_PACKED:
         return hdi_Fill2D;
         break;
     default:
        return map_clut8_Fill2D;
   }
}

void  CDI_Update_DirtyRect(DavinciRect rect)
{
    /*Dirty Rectangle Implementation stub for now */

    USHORT min_x, min_y, max_x, max_y;

    if(dirtyRect_UpdatedCount ==0)
    {
        dirtyRect_Updated.x = rect.x;
        dirtyRect_Updated.y = rect.y;
        dirtyRect_Updated.width = rect.width;
        dirtyRect_Updated.height = rect.height;

        /* x2, y2 should not cross the available screen area */
        if((dirtyRect_Updated.x + dirtyRect_Updated.width) > f_screen_width)
            dirtyRect_Updated.width = (f_screen_width - dirtyRect_Updated.x);

        if((dirtyRect_Updated.y + dirtyRect_Updated.height) > f_screen_height)
            dirtyRect_Updated.height = (f_screen_height - dirtyRect_Updated.y);

        dirtyRect_UpdatedCount++;
    }
    else
    {
        min_x = MIN_VAL(rect.x, dirtyRect_Updated.x );
        min_y = MIN_VAL(rect.y, dirtyRect_Updated.y);

        max_x = MAX_VAL(rect.x+ rect.width, dirtyRect_Updated.x+dirtyRect_Updated.width);
        max_y = MAX_VAL(rect.y+rect.height, dirtyRect_Updated.y+dirtyRect_Updated.height);

        /* x2, y2 should not cross the available screen area */
        max_x = MIN_VAL(max_x, (f_screen_width ));
        max_y = MIN_VAL(max_y, (f_screen_height));


        dirtyRect_Updated.x = min_x;
        dirtyRect_Updated.y = min_y;
        dirtyRect_Updated.width = max_x-min_x;
        dirtyRect_Updated.height = max_y-min_y;
        dirtyRect_UpdatedCount++;
    }


}
#ifdef FEATURE_ANIMAGIK
static uint8_t InitAnimationEngine(void)
{
    davinciAnimagik_InitAnimEngine(HDI_Render, AX_MAX_NO_OF_CLIENTS, AX_FALSE, AX_TRUE);
}

AX_IMAGE_STRUCT DAL_getDefaultAnimDst(void)
{
    AX_IMAGE_STRUCT planeStruct = { 0 };
    int32_t width = 0;
    int32_t height = 0;

    daVinci2D_GetRealCanvasDimensions(pAnimCanvas, &width, &height);

    planeStruct.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
    planeStruct.bitmapWidth = width;
    planeStruct.bitmapHeight = height;
    planeStruct.inputRect.x = 0;
    planeStruct.inputRect.y = 0;
    planeStruct.inputRect.width = width;
    planeStruct.inputRect.height = height;
    planeStruct.paletteData = NULL;
    planeStruct.userData = NULL;
    planeStruct.bitmap = pAnimCanvas;
#ifdef FEATURE_ANIMAGIK_V3
    planeStruct.imageHandle = pAnimCanvas;
#endif /*FEATURE_ANIMAGIK_V3*/

    return planeStruct;
}

#ifdef FEATURE_ANIMAGIK_V3
int32_t DAL_GetAnimDestinationPlaneProp(AX_IMAGE_HANDLE destPlaneObj, AX_RECT *outParams)
{
    int32_t errorCode = ERR_DAVINCI_OK;

    outParams->x = 0;
    outParams->y = 4;
    outParams->width = f_screen_width;
    outParams->height = f_screen_height;

    return errorCode;
}
#endif /* FEATURE_ANIMAGIK_V3 */


int32_t DAL_createDefaultAnimDst( USHORT width, USHORT height )
{
    int32_t status = ERR_DAVINCI_OK;

    if(pAnimCanvas == NULL)
    {
        status = daVinci3_CreateCanvas(1,"ANIM", (int32_t)0, (int32_t)0+4, (int32_t)f_screen_width, (int32_t)f_screen_height-4, &pAnimCanvas);
        if(status)
        {
            DBG((CVR_ERR, MOD_DAL, "hdi.c :: Animagik: CreateDefaultAnimationClient: Create Canvas failed\n"));
        }
    }

    return status;
}

int32_t DAL_destroyDefaultAnimDst(void)
{
    int32_t status = ERR_DAVINCI_FAILED;

    if(pAnimCanvas != NULL)
    {
        status = daVinci3_DestroyCanvas(1, &pAnimCanvas);
    }

    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "hdi.c :: Animagik: DestroyDefaultAnimationDestination: Destroy Canvas failed()\n"));
    }

    return status;
}

BOOLEAN DAL_IsClearAnimBufferReqd(void)
{
    return TRUE;
}

static void ReConfigureAnimCanvas(USHORT width, USHORT height)
{
    int status = 0;
    int adjBufHeight = 0;
    AX_IMAGE_STRUCT animBuf = {0};
    AX_ERROR_CODE ax_err = AX_ERROR;
    AX_CLIENT_ID clientId = AX_ILLEGAL_CLIENT_ID;

    DAL_destroyDefaultAnimDst();

    pAnimCanvas = NULL;

    /* Fingerprinting adjustment */
    adjBufHeight = height - 4;

    status = daVinci3_CreateCanvas(1, "ANIM", (int32_t)0, (int32_t)0+4, (int32_t)width, (int32_t)adjBufHeight, &pAnimCanvas);
    if(status != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "hdi.c :: Animagik: InitAnimationEngine: Create Canvas failed\n"));
    }

    animBuf = DAL_getDefaultAnimDst()

    DBG((CVR_MJR, MOD_DAL, "hdi.c :: Animagik: ANIM CANVAS status[%d]\n",status));

    daVinciAnimagik_SetAnimDestination(animBuf);
}

#ifdef FEATURE_ANIMAGIK_V3
static int32_t RenderAnimationFrames(void)
{
    int32_t         status          = ERR_DAVINCI_FAILED;
    AX_ERROR_CODE   ax_status       = AX_ERROR;
    DavinciRect     davinci_rect    = {0};
    DavinciAnimHandle animClientContext =  daVinciAnimagik_GetAnimClient();

    if(animClientContext != NULL)
    {
        AXHost_ClearAnimPlane((AX_CLIENT_HANDLE)animClientContext);
        ax_status = AXHost_AdvanceRefreshCycle((AX_CLIENT_HANDLE)animClientContext);

        AXHost_IsActiveAnimationsAvailable((AX_CLIENT_HANDLE)animClientContext, &f_animationBufferDirty);

        if ((ax_status == AX_OK) && (f_animationBufferDirty == AX_TRUE))
        {
            ax_status = AXHost_RenderAnimationObjects((AX_CLIENT_HANDLE)animClientContext, (void*)pAnimCanvas);

            if(ax_status == AX_OK)
            {
                AX_RECT ax_rect = {0};

                ax_status = AXHost_GetDirtyRect((AX_CLIENT_HANDLE)animClientContext, &ax_rect);
                if (ax_status == AX_OK)
                {
                    davinci_rect.x = (int16_t)ax_rect.x;
                    davinci_rect.y = (int16_t)ax_rect.y;
                    davinci_rect.width = (int16_t)ax_rect.width;
                    davinci_rect.height = (int16_t)ax_rect.height;

                   CDI_Update_DirtyRect(davinci_rect);

                   status = ERR_DAVINCI_OK;
                }
            }
            osd1.dirty = TRUE;
        }
    }
    return status;
}
#else /*FEATURE_ANIMAGIK_V3*/
static int32_t RenderAnimationFrames(void)
{
    int32_t         status          = ERR_DAVINCI_FAILED;
    AX_ERROR_CODE   ax_status       = AX_ERROR;
    DavinciRect     davinci_rect    = {0};

    AX_CLIENT_ID clientId = AX_ILLEGAL_CLIENT_ID;

    clientId = daVinciAnimagik_GetDefaultClientId();
    APIAXSys_HasActiveAnimationObject(clientId, &f_animationPlaneRefreshStatus);
    if (( f_animationPlaneRefreshStatus == AX_REFRESH_REQUIRED) || ((f_animationPlaneRefreshStatus == AX_REFRESH_REQUIRED_ON_COMPOSITION) && (osd1.dirty )))
	{
		f_animationBufferDirty = TRUE;
	}
    if ( f_animationBufferDirty == TRUE )
    {
        if ((APIAXSys_AdvanceRefreshCycle(clientId) == AX_OK) && (APIAXSys_RenderAnimationObjects(clientId) == AX_OK))
        {
           AX_RECT ax_rect = {0};
           ax_status = APIAXSys_GetDirtyRect(clientId, &ax_rect);
           if (ax_status == AX_OK)
           {
                davinci_rect.x = (int16_t)ax_rect.x;
                davinci_rect.y = (int16_t)ax_rect.y;
                davinci_rect.width = (int16_t)ax_rect.width;
                davinci_rect.height = (int16_t)ax_rect.height;

               CDI_Update_DirtyRect(davinci_rect);

               status = ERR_DAVINCI_OK;
           }
        }
        osd1.dirty = TRUE;
    }

    return status;
}

#endif /* !FEATURE_ANIMAGIK_V3 */
/* Render animations */
static int RenderPendingAnimationFrames( void)
{
    int32_t status = ERR_DAVINCI_FAILED;

    status = RenderAnimationFrames();
    return status;
}

/* Multiple operations are not supported*/
static AX_ERROR_CODE HDI_Render (AX_BLIT_STRUCT* aeBlitStructArray, UBYTE numOfOps)
{
    AX_ERROR_CODE errCode = AX_ERROR;
    HDI_RECT dst, src;
    int32_t status = ERR_DAVINCI_FAILED;

    uint32_t blitmode = 0, blitparam = 0;

    DavinciCanvas *src_canvas = NULL;
    DavinciCanvas *dst_canvas = NULL;

    if((numOfOps != 1) || (aeBlitStructArray == NULL))
    {
        DBG((CVR_ERR, MOD_DAL, "hdi.c :: Animagik: HDI_Render: Too many Operations"));
        return AX_BAD_PARAM;
    }

    src_canvas = (DavinciCanvas *)aeBlitStructArray->srcArea1.bitmap;
#if defined(DAVINCI_ENABLE_CANVAS_VALIDATION)
    if(aeBlitStructArray[0].blitMode != AX_BLIT_MODE_FILL_AREA)
    {
        status = davinci2D_IsCanvasValid(src_canvas);
        if(status == FALSE)
        {
            DBG((CVR_ERR, MOD_DAL, "HDI_Render: Invalid src Canvas[0x%X]", src_canvas));
            assert(status);
        }
    }
#endif

    dst_canvas = (DavinciCanvas *)aeBlitStructArray->dstArea.bitmap;
#if defined(DAVINCI_ENABLE_CANVAS_VALIDATION)
    status = davinci2D_IsCanvasValid(dst_canvas);
    if(status == FALSE)
    {
        DBG((CVR_ERR, MOD_DAL, "HDI_Render: Invalid dst Canvas %d", dst_canvas));
        assert(status);
    }
#endif

    /* TODO?: CHECK WHETHER THE PARAMETERS ARE CORRECT */
    dst.x = (SHORT)aeBlitStructArray->outputRect.x;
    dst.y = (SHORT)aeBlitStructArray->outputRect.y;
    dst.width = (USHORT)aeBlitStructArray->outputRect.width;
    dst.height = (USHORT)aeBlitStructArray->outputRect.height;

    src.x = (SHORT)aeBlitStructArray->srcArea1.inputRect.x;
    src.y = (SHORT)aeBlitStructArray->srcArea1.inputRect.y;
    src.width = (USHORT)aeBlitStructArray->srcArea1.inputRect.width;
    src.height = (USHORT)aeBlitStructArray->srcArea1.inputRect.height;

    if(aeBlitStructArray->globalAlpha <255)
    {
        blitmode |= BLITMODE_ADJUST_ALPHA;
        blitparam = aeBlitStructArray->globalAlpha;
    }

#if 0
    if(src_canvas!= NULL && src_canvas->driver->modeType & DRIVER_TYPE_SURFACE)
    {
        /* TODO: USE H/W Driver Calls directly, whenever possible */
    }
    else
#endif
    {

		if(dst.width >0 && dst.height>0)
		{
			switch(aeBlitStructArray[0].blitMode)
			{
				case AX_BLIT_MODE_COPY_AREA:
				{
					status = daVinci2D_Blit(dst_canvas, dst.x, dst.y, dst.x+dst.width-1, dst.y+dst.height-1, src_canvas, src.x, src.y, src.x+src.width-1, src.y+src.height-1, blitparam, BLITMODE_NO_TRANSPARENT);
				}
				break;

				case AX_BLIT_MODE_BLEND_AREA:
				{
					 status = daVinci2D_Blit(dst_canvas, dst.x, dst.y, dst.x+dst.width-1, dst.y+dst.height-1, src_canvas, src.x, src.y, src.x+src.width-1, src.y+src.height-1, blitparam, blitmode?blitmode:BLITMODE_TRANSPARENT_BLEND);
				}
				break;

	            case AX_BLIT_MODE_FILL_AREA:
	            {
	                status = daVinci2D_SetBrushColorARGB(dst_canvas, aeBlitStructArray->color);
                    status |= daVinci2D_FillRect(dst_canvas, dst.x, dst.y, dst.width, dst.height);
	            }
	            break;

				case AX_BLIT_MODE_RESIZE_BLEND_AREA:
				{
					 /* blitmode = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA; */
					 status = daVinci2D_Blit(dst_canvas, dst.x, dst.y, dst.x+dst.width-1, dst.y+dst.height-1, src_canvas, src.x, src.y, src.x+src.width-1, src.y+src.height-1, blitparam, blitmode?blitmode:BLITMODE_TRANSPARENT_BLEND);
				}
				break;

				default:
				DBG((CVR_ERR, MOD_DAL, "hdi.c :: Animagik: HDI_Render: Invalid blit mode from AE \n"));
					 break;

			}
		}
		else
		{
			DBG((CVR_ERR, MOD_DAL, "ERROR: HDI_Render: dst.width < 0 or  dst.height < 0"));
		}

    }

    if(status == OK)
        errCode = AX_OK;
    return errCode;
}
#endif /* FEATURE_ANIMAGIK */

/*CQ: 277203 Screen Flip Change for DBS.*/
int32_t CDIScreen_Flip(void)
{
     int32_t rc = ERR_DAVINCI_OK;

     /* Flip should not be called by Two applications simultaniously
        Currently there is no scenario of this type */
#ifdef GRAPHICS_TWO_SURFACE_MODEL
     ULONG ret_event = 0;
     /* For two surface model,flip between primary and backbuffer */
     OSQEasyPostSyncTimeout(NULL, 0, OSD_EV_QUEUE, OSGetTaskID() , OSD_REFRESH_TASK , OSDREFRESH_EV_FLIP, &ret_event /*APP_EV_SLIDE_COMPLETE*/,0,0, /*payload.duration+2*/0);
     /* Update the return value sent by Refresh Task */
     rc = ret_event ;
#else
      /* For four surfce model , flip between on and off screen */
     osd1.dirty = 1 ;
     osd1.page = !osd1.page ;
#endif
     return rc;
}

#ifdef GRAPHICS_TWO_SURFACE_MODEL
#ifdef GRAPHICS_TWO_SURFACE_MODEL_ENABLE_FLUSH
void hdi_SetRefreshBit(DavinciCanvas *canvas)
{
    /* Check whether desctination is Primary Surface */
    if ( canvas->driverData->implementationData != NULL &&
          ( ((CDISurface*)canvas->driverData->implementationData)->surfaceId == osd1.primary ))
        {
            RefreshBit = 1 ;
    }
}
#endif
#endif

int32_t CDI_SetPixelFormat(uint8_t *driverType, uint32_t  pixelFormat )
{
    return ERR_DAVINCI_OK;
}

/************************************************************/
/* Onscreen Refresh Lock */
/************************************************************/
int32_t cdi_refreshLock(uint16_t timeout)
{
	return(daVinciGLOB_OSWrapMutexSemWait(&osdRefreshLock, timeout));
}

int32_t cdi_refreshUnLock( void)
{
    return (daVinciGLOB_OSWrapMutexSemSignal(&osdRefreshLock));
}

/************************************************************/
/* Blitter Lock */
/************************************************************/
int32_t Blitter_Lock(uint16_t timeout)
{
    return ERR_DAVINCI_OK;
}

int32_t Blitter_UnLock( void)
{
    return ERR_DAVINCI_OK;
}

/************************************************************/
/* Iframe Sync Lock */
/************************************************************/
int32_t cdi_iframeLock(uint16_t timeout)
{
    return ERR_DAVINCI_OK;
}

void cdi_iframeUnLock( void)
{
    return;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : CDIEnableOSDOutput                                                                                          *
 *                                                                                                                              *
 *  Description   : This API shall be used to configure the OSD output behavior.                                                *
 *                                                                                                                              *
 *  Returns       : returns the proper error code                                                                                                         *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t CDIEnableOSDOutput ( int32_t osdOutput, int8_t enable )
{
    int32_t retval = ERR_DAVINCI_NOT_SUPPORTED;

    DBG((CVR_ERR, MOD_DAL, "HDI.c :: CDIEnableOSDOutput osdOutput [%d] enable[%d] errCode[%d] \n", osdOutput, enable, retval));

    return retval;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : CDIIsOSDOutputEnabled                                                                                       *
 *                                                                                                                              *
 *  Description   : This API shall be used to know whether an OSD output is currently enabled.                                  *
 *                                                                                                                              *
 *  Returns       : returns the proper error code                                                                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t CDIIsOSDOutputEnabled (int32_t osdOutput, int8_t * isOSDEnabled)
{
   int32_t retval = ERR_DAVINCI_BADPARAM;

   if ( isOSDEnabled != NULL )
   {
       *isOSDEnabled = FALSE;

       if ( osdOutput == CONFIGURE_OSD_OUTPUT_PORT_SD )
       {
           *isOSDEnabled = TRUE;
       }

       DBG((CVR_MJR, MOD_DAL, "HDI.c :: CDIIsOSDOutputEnabled osdOutput [%d] isOSDEnabled[%d] errCode[%d] \n", osdOutput, *isOSDEnabled, retval));

       retval = ERR_DAVINCI_OK;
   }
   else
   {
       DBG((CVR_ERR, MOD_DAL, "HDI.c :: CDIIsOSDOutputEnabled osdOutput [%d] isOSDEnabled[%d] errCode[%d] \n", osdOutput, *isOSDEnabled, retval));
   }

   return retval;
}

int32_t iframedecoder_decodeOnCanvas(DavinciCanvas *canvas, int32_t x, int32_t y, void *buffer, uint32_t len)
{
	int32_t retval = ERR_DAVINCI_NOT_SUPPORTED;

#ifdef WIN32
	uint8_t *canvas_buffer = NULL;

	canvas->driver->pfGetPointer(canvas, x,y,(void **)(&canvas_buffer),canvas);

	retval = HDIDecodeToBuffer(buffer, len, canvas_buffer, x, y);

	canvas->driver->pfReleasePointer(canvas);
#endif

	return retval;
}
int32_t CDIGetOSDInputOutputDimension(uint16_t * ip_width, uint16_t * ip_height, uint16_t * op_width, uint16_t * op_height)
{
    return ERR_DAVINCI_OK;
}

void CDISetVideoPlaneStatus(BOOLEAN enablestatus)
{
    return;
}

int32_t CDISetVideoWindowParameters(int32_t x, int32_t y, int32_t width, int32_t height)
{
    return ERR_DAVINCI_OK;
}


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : getCurrentOffScreen                                                                                         *
 *                                                                                                                              *
 *  Description   : This function returns the current active off-screen
                    This works currently only for 4 surface model and is targeted for simulator                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  void                                                                                                    *
 *                                                                                                                              *
 *  Returns       : Returns current  off screen                                                                                 *
 *                                                                                                                              *
 ********************************************************************************************************************************/
int getCurrentOffScreen(void)
{
    /* osd1.page always point to current On Screen , this API is
    required only by simulator */
	if(osd1.page == 0)
	{
        return osd1.pages[1] ;
    }
	else
	{
        return osd1.pages[0] ;
    }
}



/* Graphics heap memory used as CMM Partition */
uint32_t getGraphicsCMMPartitionSize(void)
{
    return davinci_cmm_partition_size;
}

void setGraphicsCMMPartitionSize(uint32_t size)
{
    davinci_cmm_partition_size = size;
    DBG((CVR_MJR, MOD_DAL, "setGraphicsCMMPartitionSize(%d) (you should see this debug only once)",size));
}


uint32_t getNetFrontCMMPartitionSize(void)
{
    return f_davinci_netfront_cmm_partition_size;
}

void setNetFrontCMMPartitionSize(uint32_t size)
{
    f_davinci_netfront_cmm_partition_size = size;
    DBG((CVR_MJR, MOD_DAL, "setNetFrontCMMPartitionSize(%d) (you should see this debug only once)",size));
}

static void displayVirtualPrimarySurface(CDISurface *currentActiveSurface)
{
    HDI_STATUS s = NOT_OK;
    HDI_BLITTER_PARAM dest = {0};
    uint16_t color = 0xF000;
    DavinciRect rect = {0};

    /* Fill the Overlay primary surface with Black color ,
       only if visible surface is of differnt resolution
       else Copy of Visble surface will take care to overwrite the entire
       Overlay primary surface */
    if((currentActiveSurface->input.w != f_screen_width) || (currentActiveSurface->input.h != f_screen_height))
    {
        dest.x = 0;
        dest.y = 0;
        dest.width = f_screen_width ;
        dest.height = f_screen_height;
        dest.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE ;
        dest.blitter_buffer.surface.surface_number = getVirtualPrimarySurface();

        hdiBlt_Lock(0);
        s = HDIOSDBltEx(&dest, NULL, HDI_BLIT_MODE_FILL, (void *)(&color), 0);
        hdiBlt_UnLock();
        if(s != OK)
        {
            DBG((CVR_ERR, MOD_DAL, "HW Fill has failed during swap s = %d\n",s));
            DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.x));
            DBG((CVR_ERR, MOD_DAL, " dest.y = %d\n", dest.y ));
            DBG((CVR_ERR, MOD_DAL, " dest.w = %d\n", dest.width));
            DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.height));
            DBG((CVR_ERR, MOD_DAL, "dest.buffer_type = %d \n",dest.blitter_buffer_type));
            if ( dest.blitter_buffer_type == HDI_BLITTER_BUFFER_TYPE_BITMAP )
            {
                DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.width = %d \n",dest.blitter_buffer.bitmap.width));
                DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.height = %d \n",dest.blitter_buffer.bitmap.height));
                DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.bitmap = %x \n",dest.blitter_buffer.bitmap.bitmap));
            }
            else
            {
                DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.surface.surface_number = %d \n ", dest.blitter_buffer.surface.surface_number));
            }
        }
    }
    rect.x = currentActiveSurface->output.x;
    rect.y = currentActiveSurface->output.y;
    rect.width = currentActiveSurface->output.w;
    rect.height = currentActiveSurface->output.h;
    cdi_refreshLock(0);
    CDI_Update_DirtyRect(rect);
    cdi_refreshUnLock();

    updateVirtualPrimarySurface(currentActiveSurface);

    s = HDIOSDSetActiveSurfaceXt(0, osd1.primary, FALSE, FALSE) ;
    DBG((CVR_MJR, MOD_DAL, "osd1.primary set  FALSE %d \n",s));

    s = HDIOSDSetActiveSurfaceXt(0, getVirtualPrimarySurface(), TRUE, FALSE) ;
    setActivePrimarySurface(getVirtualPrimarySurface());
}

static void hideVirtualPrimarySurface(void)
{
    HDI_STATUS s = NOT_OK;
    s = HDIOSDSetActiveSurfaceXt(0, getVirtualPrimarySurface(), FALSE, FALSE) ;
    DBG((CVR_MJR, MOD_DAL, "virtualPrimarySurface set FALSE %d \n",s));
    s = HDIOSDSetActiveSurfaceXt(0, osd1.primary, TRUE, FALSE);
    DBG((CVR_MJR, MOD_DAL, " osd1.primary set   TRUE %d \n",s));
    setActivePrimarySurface(osd1.primary);
}



static void updateVirtualPrimarySurface(CDISurface *currentActiveSurface)
{
    HDI_BLITTER_PARAM source = {0} , dest = {0};
    uint32_t rc = ERR_DAVINCI_NOT_SUPPORTED;
    HDI_STATUS s = NOT_OK;
    DavinciRect outPutDestRect = {0} ,outPutSrcRect = {0};

    getSrcAndDestRectForCurentResolution(dirtyRect_Updated, currentActiveSurface, &outPutDestRect , &outPutSrcRect );
    source.global_alpha = ALPHA_MAX;
    source.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE ;
    source.blitter_buffer.surface.surface_number = currentActiveSurface->surfaceId;
    source.x = outPutSrcRect.x;
    source.y = outPutSrcRect.y;
    source.width = outPutSrcRect.width ;
    source.height = outPutSrcRect.height;

    dest.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE ;
    dest.blitter_buffer.surface.surface_number = getVirtualPrimarySurface();
    dest.x = outPutDestRect.x;
    dest.y = outPutDestRect.y;
    dest.width = outPutDestRect.width ;
    dest.height = outPutDestRect.height;
    dirtyRect_UpdatedCount = 0 ;

    hdiBlt_Lock(0);
    s = HDIOSDBltEx(&dest, &source, HDI_BLIT_MODE_COPY, NULL, NULL);
    hdiBlt_UnLock();

    if ( s != OK )
    {
        DBG((CVR_ERR, MOD_DAL, "HW Blit has failed s = %d\n",s));

        DBG((CVR_ERR, MOD_DAL, "source.x = %d \n",source.x));
        DBG((CVR_ERR, MOD_DAL, "source.y = %d \n",source.y));
        DBG((CVR_ERR, MOD_DAL, "source.w = %d \n",source.width));
        DBG((CVR_ERR, MOD_DAL, "source.h = %d \n",source.height));
        DBG((CVR_ERR, MOD_DAL, "source.buffer_type = %d \n",source.blitter_buffer_type));
        DBG((CVR_ERR, MOD_DAL, "SourcesurfaceID = %d \n",source.blitter_buffer.surface.surface_number));


        DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.x ));
        DBG((CVR_ERR, MOD_DAL, " dest.y = %d\n", dest.y ));
        DBG((CVR_ERR, MOD_DAL, " dest.w = %d\n", dest.width));
        DBG((CVR_ERR, MOD_DAL, " dest.x = %d\n", dest.height));
        DBG((CVR_ERR, MOD_DAL, "dest.buffer_type = %d \n",dest.blitter_buffer_type));
        DBG((CVR_ERR, MOD_DAL, "DestsurfaceID = %d \n",dest.blitter_buffer.surface.surface_number));

    }

}

static BOOLEAN virtualOnScreenSupport(void)
{
#if defined (GRAPHICS_VIRTUAL_SCREEN)
    return TRUE ;
#else
    return FALSE;
#endif
}

static BOOLEAN twoSurfaceModelSupport(void)
{
#if defined (GRAPHICS_TWO_SURFACE_MODEL)
    return TRUE ;
#else
    return FALSE;
#endif
}


void getCurrentResolutionRect(DavinciRect dirtyRect, CDISurface *cdi, DavinciRect *currentResolutionRect)
{
    /* This function returns the dirty rect as per the OSD resolution for HDI platform
          Currently on Box Resize is not supported by hardware
          Hence it is assumed that Applicaiton wants the overlay to be repositioned and displayed ( center aligned , left aligned etc)
          or Else it wants to show on OSD screen as it is .
          Application resolution is same as OSD resolution then it will be shown as it is.
          If application resolution is less then OSD , then it will be repositioned accordingly
          Respoition details are provided by output window */

   /* If APP is of same resolution , then output.x = 0 , else it holds the reposition value */
   currentResolutionRect->x = dirtyRect.x + cdi->output.x;
   currentResolutionRect->y = dirtyRect.y + cdi->output.y;
   currentResolutionRect->width = dirtyRect.width;
   currentResolutionRect->height = dirtyRect.height;
   DBG((CVR_MJR, MOD_DAL, " currentResolutionRect->x =%d currentResolutionRect->y = %d currentResolutionRect->w =%d currentResolutionRect->h =%d \n", currentResolutionRect->x , currentResolutionRect->y , currentResolutionRect->width , currentResolutionRect->height));

}

static void getSrcAndDestRectForCurentResolution(DavinciRect dirtyRect, CDISurface *cdi, DavinciRect *outPutDestRect ,DavinciRect *outPutSrcRect )
{
    if ((cdi->input.w == f_screen_width) && (cdi->input.h == f_screen_height))
    {
         *outPutDestRect = dirtyRect ;
		 *outPutSrcRect = dirtyRect ;
    }
	else /* It is repostion by default */
	{
	    DavinciRect planeOutputWindowRect = {0};
		planeOutputWindowRect.x = cdi->output.x;
		planeOutputWindowRect.y = cdi->output.y;
		planeOutputWindowRect.width = cdi->output.w;
		planeOutputWindowRect.height = cdi->output.h;
		GenUtil_GetIntersectionRectangle(dirtyRect,planeOutputWindowRect,outPutDestRect);
		outPutSrcRect->x = outPutDestRect->x - cdi->output.x ;
		outPutSrcRect->y = outPutDestRect->y - cdi->output.y ;
		outPutSrcRect->width = outPutDestRect->width;
		outPutSrcRect->height= outPutDestRect->height;
		DBG((CVR_MJR, MOD_DAL, " outPutSrcRect->x = %d outPutSrcRect->y =%d outPutSrcRect->width = %d outPutSrcRect->height =%d \n", outPutSrcRect->x, outPutSrcRect->y, outPutSrcRect->width, outPutSrcRect->height));

	}
}

static void createVirtualPrimarySurface()
{
    HDI_STATUS s = OK ;
    HDI_RECT r = { 0, 0, 0, 0, 0};
    uint32_t black = 0;
    r.width = f_screen_width;
    r.height = f_screen_height;

    s = HDIOSDGetVRAM(getVirtualPrimarySurface(), osd_format, f_screen_width, f_screen_height, HDI_PRIMARY);
    if(s == OK)
    {
        s |= HDIOSDSetSurfaceBaseXt(0, getVirtualPrimarySurface());
    }
    if(s == OK)
    {
        r.surface_no = getVirtualPrimarySurface();
        if(osd_format == PALETTE)
        {
            s |= HDIOSDSetSurfacePalette(r.surface_no, palette);
        }
        s = HDIOSDBlt(&r, NULL, &black);
    }
}

static uint8_t getActivePrimarySurface()
{
    DBG((CVR_MJR, MOD_DAL, "activePrimarySurace = %d \n",activePrimarySurface));
    return activePrimarySurface;
}

static void setActivePrimarySurface(uint8_t primarySurface)
{
    DBG((CVR_MJR, MOD_DAL, "status = %d \n",primarySurface));
    activePrimarySurface = primarySurface;
}

static uint8_t getVirtualPrimarySurface(void)
{
    return virtualPrimarySurface;
}

int32_t Blitter_BatchBegin(void)
{
	return ERR_DAVINCI_NOT_SUPPORTED;
}

int32_t Blitter_BatchEnd(void)
{
	return ERR_DAVINCI_NOT_SUPPORTED;
}

BOOLEAN Blitter_IsBatchBlitBegin (void)
{
	return FALSE;
}

int32_t DAL_BlitBuffer(DavinciBlitParam *src, DavinciBlitParam *dst)
{
    int32_t rc = ERR_DAVINCI_FAILED;
    HDI_BLITTER_PARAM source = {0};
    HDI_BLITTER_PARAM dest = {0};
    HDI_STATUS status = 0;

    DBG((CVR_API, MOD_DAL, " ENTRY DAL_BlitBuffer"));

    switch (dst->buffer_type)
    {
        case DAVINCI_BUFFER_TYPE_CANVAS:
        {

            CDISurface *dcdi = (CDISurface*)dst->memory_buffer.canvas->driverData->implementationData;

            source.x = src->x;
            source.y = src->y;
            source.width = src->width;
            source.height = src->height;
            source.global_alpha = ALPHA_MAX;
            source.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_BITMAP;
            source.blitter_buffer.bitmap.width = src->memory_buffer.bitmap->width;
            source.blitter_buffer.bitmap.height = src->memory_buffer.bitmap->height;
            source.blitter_buffer.bitmap.bitmap = src->memory_buffer.bitmap->buffer;


            dest.x = dst->x + dst->memory_buffer.canvas->driverData->x;
            dest.y = dst->y + dst->memory_buffer.canvas->driverData->y;
            dest.width = dst->width ;
            dest.height = dst->height ;
            dest.global_alpha = ALPHA_MAX;
            dest.blitter_buffer_type = HDI_BLITTER_BUFFER_TYPE_SURFACE ;
            dest.blitter_buffer.surface.surface_number = dcdi->surfaceId;

            status = hdiBlt_Lock(0);
            if(ERR_DAVINCI_OK == status)
            {
                status = HDIOSDBltEx(&dest, &source, dst->blitMode, NULL, NULL);
                if ( status != OK )
                {
                    DBG((CVR_API, MOD_DAL, "HDIOSDBltEx1 FAILED status %d", status));
                    DBG((CVR_ERR, MOD_DAL, "SRC CORDINATE x %d y %d w %d h %d",
                        source.x,source.y, source.width, source.height));
                    DBG((CVR_ERR, MOD_DAL, "DEST COORDINATE x %d y %d w %d h %d ",
                        dest.x, dest.y, dest.width,dest.height));
                    DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.width %d ",
                        source.blitter_buffer.bitmap.width));
                    DBG((CVR_ERR, MOD_DAL, "dest.blitter_buffer.bitmap.height %d",
                        source.blitter_buffer.bitmap.height));
                    DBG((CVR_ERR, MOD_DAL, "blit_mode %d surface no %d",
                        dst->blitMode, dcdi->surfaceId));
                }

                hdiBlt_UnLock();
            }
            else
            {
                DBG((CVR_ERR, MOD_DV3, "DAL_BlitBuffer acquiring lock failed "));
            }
        }
        break;

        case DAVINCI_BUFFER_TYPE_BITMAP_GRAPHICS_MEM:
        rc = ERR_DAVINCI_NOT_SUPPORTED;
        break;

        default:
        break;

    }

    rc = HDI2DV(status);
    DBG((CVR_API, MOD_DAL, " EXIT DAL_BlitBuffer with status 0x%0x", rc));

    return (rc);
}


uint16_t osdresolution_getInputScreenWidth(void)
{
    return f_screen_width;
}
uint16_t osdresolution_getInputScreenHeight(void)
{
    return f_screen_height;
}

int32_t DAL_InvalidateOSD(void)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

BOOLEAN isImagedecoderReentrant(AsyncImageRequestData* imageRequestData)
{
	return FALSE;
}

int32_t platform_queueImageDecoderTask(AsyncImageRequestData* imageRequestData,uint32_t *requestID)
{
	return ERR_DAVINCI_OK;
}


int32_t decodeIframeOnClientBuffer(DavinciImageData *imageParams)
{
	return ERR_DAVINCI_NOT_SUPPORTED;
}

void surface_setOnscreenDirtyStatus(BOOLEAN dirty)
{
   DBG((CVR_ERR, MOD_DAL, "API NOT SUPPORTED "));
}

BOOLEAN DAL_isScalingPossible(OSD_SURFACE_ENUM srcSurfaceType, int32_t srcWidth,
                           int32_t srcHeight, OSD_SURFACE_ENUM dstSurfaceType, int32_t dstWidth,int32_t dstHeight)
{
    DBG((CVR_ERR, MOD_DAL, "API NOT SUPPORTED "));
    return FALSE;
}

BOOLEAN Blitter_CheckFillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height)
{
    DBG((CVR_ERR, MOD_DAL, "API NOT SUPPORTED "));
    return FALSE;
}

int32_t Blitter_AddFillOperation (DavinciCanvas *srcCanvas, int32_t XPos,
                      int32_t YPos, int32_t width, int32_t height, uint32_t color, DavinciRect *dirtyRect)
{
    int32_t status = ERR_DAVINCI_NOT_SUPPORTED;

    DBG((CVR_ERR, MOD_DAL, "API NOT SUPPORTED "));

    return status;
}

BOOLEAN Blitter_CheckBlitOperation(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode)
{
    DBG((CVR_ERR, MOD_DAL, "API NOT SUPPORTED "));
    return FALSE;
}


int32_t Blitter_AddBlitOperation(DavinciCanvas *dst, int32_t dx, int32_t dy, int32_t dw , int32_t dh ,
                                    DavinciCanvas *src, int32_t sx, int32_t sy,
                                    int32_t sw, int32_t sh,int32_t blitparam, int32_t blitmode, DavinciRect *dirtyRect)
{
    int32_t status = ERR_DAVINCI_NOT_SUPPORTED;

    DBG((CVR_ERR, MOD_DAL, "API NOT SUPPORTED "));

    return status;
}

int32_t Blitter_ExecutePartialBatchList(void)
{
    return ERR_DAVINCI_NOT_SUPPORTED;
}

int32_t Blitter_Convert2CDIErrorCode(int32_t blitterErrorCode)
{
    int32_t CDIErrorCode = ERR_DAVINCI_NOT_SUPPORTED;

    DBG((CVR_ERR, MOD_DAL, "API NOT SUPPORTED "));

    return CDIErrorCode;
}

#if defined (WIN32) && defined (DV3_IMAGE_LOGGER)
void DAL_getBackBufferScanline(int16_t x, int16_t y ,uint8_t **imageData)
{
    uint8_t * tempPtr = NULL;
    if(imageData != NULL)
    {
        HDIOSDRetrieveSurfacelinePointerXt(osd1.primary, y, &tempPtr);
        tempPtr += x*4;
        *imageData = tempPtr;
    }
}
#endif


