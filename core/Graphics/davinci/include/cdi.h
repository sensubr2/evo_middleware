/* ******************************************************************************************
*  Copyright (c) 2011  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
**********************************************************************************************
*
*  File Name       : cdi.h
*  Description     :Prototypes for HDI and CDI layer functions
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 11-07-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */

#ifndef CDI_H_INCLUDED
#define CDI_H_INCLUDED

#include "cdi_config.h"
#include "davinci2d.h"
#include "davincidebug.h"

/* CDI error codes */
#define CDI_INVALID (-1)
#define CDI_OK (0)

#define HD_720P_SCREEN_WIDTH (1280)
#define HD_720P_SCREEN_HEIGHT (720)
#define HD_1080P_SCREEN_HEIGHT (1080) /* width and height of 1080i and 1080p are same */
#define HD_1080P_SCREEN_WIDTH (1920)
#define HD_ULTRA_SCREEN_WIDTH (3840)
#define HD_ULTRA_SCREEN_HEIGHT (2160)
#define SD_PAL_SCREEN_WIDTH (720)
#define SD_PAL_SCREEN_HEIGHT (576)
#define SD_NTSC_SCREEN_WIDTH (720)
#define SD_NTSC_SCREEN_HEIGHT (480)

#define SURFACE_PATH_X  "/dev/nds/surface"

#ifdef GRAPHICS_HD_OSD
#if GRAPHICS_HD_OSD_INPUT_RESOLUTION == 1080
#define INPUT_OSD_MAX_WIDTH HD_1080P_SCREEN_WIDTH
#define INPUT_OSD_MAX_HEIGHT HD_1080P_SCREEN_HEIGHT
#else
#define INPUT_OSD_MAX_WIDTH HD_720P_SCREEN_WIDTH
#define INPUT_OSD_MAX_HEIGHT HD_720P_SCREEN_HEIGHT
#endif
#else
#define INPUT_OSD_MAX_WIDTH SD_PAL_SCREEN_WIDTH
#define INPUT_OSD_MAX_HEIGHT SD_PAL_SCREEN_HEIGHT
#endif

#ifndef CDI_IMPLEMENTATION
/* FIXME !!!  Why DV3 in CDI platform is not working with MAX_SCANLINES (1080) ?? */
#ifdef HD_GRAPHICS
    #define MAX_SCANLINES       (1080)
#else
    #define MAX_SCANLINES   (576)
#endif
#else
#define MAX_SCANLINES   (576)
#endif

#define MAX_NO_IFRAME_DECODER (1)
#define OSD_PRIORITY        (182)
#define OSD_STACK_SIZE      (2*1024)
#define IFRAME_PRIORITY     (235)
#define IFRAME_STACK_SIZE   (2*1024)
#define MAX_IFRAME_REQUESTS             (8)

/* SLIDE AREA RELATED DEFINITIONS */
#define OSDREFRESH_EV_OFFSET                    0x80008000
#define OSDREFRESH_EV_SLIDE_OSD_AREA_RETURN     (OSDREFRESH_EV_OFFSET)
#define OSDREFRESH_EV_SLIDE_OSD_AREA            (OSDREFRESH_EV_OFFSET + 0x0001)
#define  OSDREFRESH_EV_SLIDE_DOWN               (OSDREFRESH_EV_OFFSET + 0x0002)
#define  OSDREFRESH_EV_SLIDE_UP                 (OSDREFRESH_EV_OFFSET + 0x0003)
#define  OSDREFRESH_EV_SLIDE_COMPLETE           (OSDREFRESH_EV_OFFSET + 0x0004)
#define  OSDREFRESH_EV_REFRESH                  (OSDREFRESH_EV_OFFSET + 0x0005)
#define  OSDREFRESH_EV_FLIP                     (OSDREFRESH_EV_OFFSET + 0x0006)

#ifdef GRAPHICS_VIDEO_OSD_ALIGNMENT
#define VIDEO_YCOORD_SHIFT 4
#else
#define VIDEO_YCOORD_SHIFT 0
#endif

#define DEVICE_TYPE_VIDEO (1)
#define DEVICE_TYPE_GFX (2)
#define DEVICE_TYPE_IFRAME (3)

#define RESOLUTION_SD (1)
/*
#define RESOLUTION_HD_720P (2)
#define RESOLUTION_HD_1080i (4)
*/
#define RESOLUTION_HD_1080P (8) /* TODO FIXME: both are 2 ? */


#define DEVICE_STATE_CONFIGURED (1)
#define DEVICE_STATE_SELECTED (2)
#define DEVICE_STATE_CLOSED (3)
#define DEVICE_STATE_RESERVED (4)

#define DEVICE_STATE_NONE (0)

#define CDI_INVALID_SURFACE (-1)
#define ALPHA_MAX (255)
#define TRANSPARENT_COLOUR (0x00000000)


#define IOCTL(x, fn, z) ioctl(x, fn, z); DBG((CVR_MJR, MOD_DAL, "ioctl: (%d, %s:0x%08X, %p)", x, #fn, fn, z))

#ifdef ENABLE_DV3_OPENGL_MODE
#define DV3_HD_VIEWPORT_FEATURE_TYPE VIEWPORT_FEATURE_EGL
#define DV3_HD_SURFACE_FEATURE_TYPE  SURFACE_FEATURE_EGL
#define DV3_SD_VIEWPORT_FEATURE_TYPE VIEWPORT_FEATURE_GFX
#define DV3_SD_SURFACE_FEATURE_TYPE  SURFACE_FEATURE_GFX

#else
#define DV3_HD_VIEWPORT_FEATURE_TYPE VIEWPORT_FEATURE_GFX
#define DV3_HD_SURFACE_FEATURE_TYPE  SURFACE_FEATURE_GFX
#define DV3_SD_VIEWPORT_FEATURE_TYPE VIEWPORT_FEATURE_GFX
#define DV3_SD_SURFACE_FEATURE_TYPE  SURFACE_FEATURE_GFX
#endif


/*************************************DATA TYPES*************************************************/
typedef struct
{
    int       fd; /*TODO::Change it to int32_t*/
    int       surfaceIdx;
    int8_t   surfaceId;
    uint32_t  pixelFormat;
    int32_t   pixWidth, pixHeight;
    TAG       hditag;
    void      *mem[MAX_SCANLINES];
    void *permanentAlignedPointer;
    size_t    memsize;
    uint32_t  stride;
    uint32_t  functionalityMask;
    void      *readModifyWriteBuffer;
    BOOLEAN      visible;
    uint8_t   mix_weight;
    uint8_t   globalAlphaMax; /* Copy of the value from CDI caps */
    BOOLEAN      decoderAttached;    /* only used if davinci doesn't use a personality for surface */
    int       bytes_per_pixel;
    BOOLEAN   dirty;
    uint32_t  type;
    void *bmhandle;  /*used for overlay planes */
    struct {
        int x, y, w, h;
    } input, output;
} CDISurface;

/* SLIDE AREA RELATED DEFINITIONS */
typedef enum
{
    OSD_SLIDE_UP,
    OSD_SLIDE_DOWN
} OSD_SLIDE_DIRECTION;

typedef enum
{
    STILL_INDEX,
    VIDEO_INDEX,
    OSD1_P0_INDEX,
    OSD2_P0_INDEX,
    OSD1_P1_INDEX,
    OSD2_P1_INDEX,
    ANIM_INDEX,
    DYNAMIC_PLANE_TYPE_INDEX,
    MAX_SURFACE_INDEX
} SURFACE_INDEXES;

typedef struct
{
    USHORT x_start, y_start;
    USHORT width, height;
} OSD_DIMENSIONS;

typedef struct tag_OSDREFRESH_PL_SLIDE_AREA
{
    OSD_DIMENSIONS      *osdarea;
    OSD_SLIDE_DIRECTION direction;
    USHORT      duration;     /* Duration in ticks  ( 1 Tick = 10ms ) */
    ULONG       time_start;
    TAG         offscreen_canvas;
    OSD_DIMENSIONS    *offscreen_osdarea;
}OSDREFRESH_PL_SLIDE_OSD_AREA;

typedef struct
{
    int viewport_fd;
    int viewport_num;
}OSDVIEWPORT;

typedef struct __viewportInfo
{
    int id;
    char path[NDS_MAX_DEV_LENGTH];
    int fd;
    uint32_t functionalityMask; /*   [][][][][..][GFX][IFRAME][VIDEO] */
    uint8_t numSurfaceConnections;
    int surfaceConnectionID[MAX_NUM_SURFACES];
    int deviceType; /* GFX or VIDEO */
    int resolution;
    int state;
}ViewportInfo;

typedef struct __viewportList
{
    int size;
    ViewportInfo viewport[MAX_NUM_VIEWPORTS];
}ViewportList;

typedef struct __blenderInfo
{
    int id;
    char path[NDS_MAX_DEV_LENGTH];
    int fd;
    uint32_t functionalityMask; /*   [][][][][..][GFX][IFRAME][VIDEO] */
    uint8_t numViewportConnections;
    uint8_t viewportConnectionID[MAX_NUM_VIEWPORTS];
    int deviceType;
    int state;
    int width;
    int height;
}BlenderInfo;

typedef struct
{
    int size;
    BlenderInfo blender[MAX_NUM_BLENDERS];
}BlenderList;

typedef struct __surfaceInfo
{
    int id;
    char path[40];
    int fd;
    int functionalityMask; /* [][][][][][][GFX][VID] */
    int deviceType;  /* VIDEO (1), GFX (2), IFRAME (3) */
    int maxWidth;
    int maxHeight;
    int state;
}SurfaceInfo;

typedef struct __surfaceList
{
    int size;
    SurfaceInfo surface[MAX_NUM_SURFACES];
}SurfaceList;

typedef enum __osdSurfaces
{
    OSD_SURFACE_PRIMARY_HD_0 = 0,
    OSD_SURFACE_PRIMARY_HD_1,
    OSD_SURFACE_PRIMARY_SD_0,
    OSD_SURFACE_PRIMARY_SD_1  /* NOT BEING USED */
}OSD_SURFACE_ENUM;


/***************************************DATA TYPES END***********************************************************/
extern int32_t CDIGraphicsDevices_Init(void);
extern int32_t cdi_stop(void);
extern OS_EVENT* getPointerToOSDEventQueue(void);
extern uint32_t getInputResolution(void);
extern uint32_t getOutputResolution(void);
extern void OSDViewports_get (OSDVIEWPORT *OSDViewport, uint32_t viewportIndex);
extern int32_t OSDViewports_set(int i, int viewport_fd, int viewport_num);
extern BOOLEAN isInputResolutionSD(void);
extern BOOLEAN isInputResolutionHD(void);
extern DavinciRect getViewportWindowRect(void);
extern int32_t getDALPixelFormat(uint32_t davinciPixelFormat);
extern int32_t open_and_configure_iframe_decoder(void);
extern int32_t CdiAttachViewportAndSurface(int8_t viewport_index, int8_t surface_no, DavinciRect inputViewportWindow, DavinciRect outputViewportWindow);
extern void populateDefaultInputOutputResolution(void);
extern int32_t CdiSetupViewports(void);
extern void clearPrimarySDOutputSurfaceRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
extern void clearPrimaryHDOutputSurfaceRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
void clearPrimaryHDBuffEx1OutputSurfaceRect(uint16_t x, uint16_t y, uint16_t width, uint16_t height);
#endif
extern int32_t colDepthPrefs[];
extern int32_t CDIBlit(DavinciCanvas *dst, int32_t dx, int32_t dy,  int32_t dw, int32_t dh,
                       DavinciCanvas *src, int32_t sx, int32_t sy,
                       int32_t sw, int32_t sh, int32_t blitParam, int32_t blitMode);
extern int32_t CDIShadeRect(DavinciCanvas *canvas, int32_t x, int32_t y,
                            uint32_t width, uint32_t height, uint32_t driverColor);
extern int32_t CDISetVideoWindowParameters(int32_t x, int32_t y, int32_t width, int32_t height);
extern int32_t CDISetInputResolution(uint32_t resolution);
extern int32_t CDISetOutputResolution(uint32_t resolution);
extern int32_t CDIGetInputOutputResolution(uint32_t *ip_res,uint32_t *op_res);
extern int32_t CDIGetOSDInputOutputDimension(uint16_t *ip_width,uint16_t *ip_height,uint16_t *op_width,uint16_t *op_height);
extern int32_t CDISurface_generic_clearIFrame(uint32_t x, uint32_t y, uint32_t width, uint32_t height,uint32_t argb);
extern int32_t CDISurface_generic_decodeIFrame( CDISurface *THIS, int32_t x, int32_t y, void *buffer, uint32_t len );
extern void CDISetVideoPlaneStatus(BOOLEAN enablestatus);
extern void HDSurface_attach(void);
extern int32_t CDI_SetPixelFormat(uint8_t *driverType, uint32_t  pixelFormat );
extern int32_t cdi_iframeLock(uint16_t timeout);
extern void cdi_iframeUnLock( void);
extern int32_t getDALPixelFormat(uint32_t DvciPixFormat);
extern int32_t cdi_getosdformat(uint32_t *osdformat);
extern uint16_t CORESetOSDCapability(BOOLEAN osd_625_line, COLOUR_DEPTH colors);
extern int32_t CDIIsOSDOutputEnabled (int32_t osdOutput, int8_t * isOSDEnabled);
extern int32_t CDIEnableOSDOutput ( int32_t osdOutput, int8_t enable );
/* Returns file descriptor of HD OSD Viewport */
extern uint32_t CDIGetHDOSDViewportFD( void );

/* To stop/resume OSD Refresh operation*/
extern int32_t freezeOSD(void);
extern int32_t unfreezeOSD(void);
extern int32_t CDIGetInputOutputDimension(uint16_t *ip_width, uint16_t *ip_height, uint16_t *op_width, uint16_t *op_height);
extern void SetOsdDirtyBit(void);
/**
*  To initiate a fullscreen update whenever the rendering mode changes or input/output resolution changes.
*  It also clears the primary surfaces if the new model is MODEL_SAME_DEPTH_FOR_PLANES to avoid
*  previous screen artifacts.
*/
extern int16_t getViewportWindowWidth(void);
extern DavinciRect getViewportWindowRect(void);
extern int16_t getViewportWindowX(void);
extern int16_t getViewportWindowY(void);
extern int16_t getViewportWindowHeight(void);
extern void setViewportWindowRect(DavinciRect viewPortWindowRect);
extern uint16_t osdresolution_getInputScreenWidth(void);
extern uint16_t osdresolution_getInputScreenHeight(void);
extern uint16_t osdresolution_getOutputScreenWidth(void);
extern uint16_t osdresolution_getOutputScreenHeight(void);
extern uint16_t osdresolution_getActualOutputScreenWidth(void);
extern uint16_t osdresolution_getActualOutputScreenHeight(void);

extern BOOLEAN isHDOSDConfigured(void);
extern BOOLEAN isVideoWindowSet(void);
extern BOOLEAN isVideoplaneEnabled(void);
extern BOOLEAN isSDOSDConfigured(void);

uint16_t cdi_getInputScreenWidth(void); /* TODO */
uint16_t cdi_getInputScreenHeight(void);
BOOLEAN cdi_isStillPlaneEnabled(void);
uint32_t cdi_getDALOSDPixelFormat(void);
int32_t stillplane_decodeIFrame(CDISurface *THIS, int32_t x, int32_t y, void *buffer, uint32_t len);
int32_t iframedecoder_decodeOnSurface(void *buffer, uint32_t len);
int32_t iframedecoder_decodeOnCanvas(DavinciCanvas *canvas, int32_t x, int32_t y, void *buffer, uint32_t len);
uint32_t Getosd_bpp(void);
extern void getCurrentResolutionRect(DavinciRect dirtyRect, CDISurface *cdi, DavinciRect *currentResolutionRect);

int32_t Blitter_BatchBegin(void);
int32_t Blitter_BatchEnd(void);
BOOLEAN Blitter_IsBatchBlitBegin (void);
uint8_t* getNetfrontClientContigMemory(void);
uint8_t* getWatermarkClientContigMemory(void);
int32_t DAL_BlitBuffer(DavinciBlitParam *src, DavinciBlitParam *dst);
int32_t DAL_InvalidateOSD(void);
extern uint16_t ContigMsync(void); /* Defined in SHIM */
extern uint16_t ContigMemoryInit(size_t heap_size); /* Defined in SHIM */
extern void* ContigMalloc(size_t size); /* Defined in SHIM */
extern void OSDViewport_closeAllGfxViewports(void);
extern BOOLEAN OSDHDViewport_isHorizontalUpScaleSupported(void);
extern BOOLEAN OSDHDViewport_isVerticalUpScaleSupported(void);



/**
*  TODO: As of Now the implementation is not using the src and dst surface type to get the pixel format.
*  Function needs to be modified if there is the difference between the pixel format of src and dst.
*/
BOOLEAN DAL_isScalingPossible(OSD_SURFACE_ENUM srcSurfaceType, int32_t srcWidth,
                           int32_t srcHeight, OSD_SURFACE_ENUM dstSurfaceType, int32_t dstWidth,int32_t dstHeight);

uint32_t DAL_GetBytesPerPixelFromCDIPixelformat(uint32_t cdiPixelFormat);

int32_t setInputResolution(uint32_t resolution);
int32_t setOutputResolution(uint32_t resolution);


#ifdef GRAPHICS_ENABLE_VIEWPORT_ANTI_FLICKER_FILTER
extern void CdiViewportEnableAntiflicker(int8_t viewportIndex, uint32_t enableViewPortAntiflickerControl);
#endif

int32_t stillplane_blitIFrameOnPrimarySurface(USHORT width, USHORT height);
void DAL_GetWidthAndHeightForResolution(uint32_t resolution, uint16_t *width, uint16_t *height);
#ifdef DV3_IMAGE_LOGGER
void DAL_getBackBufferScanline(int16_t x, int16_t y, uint8_t **imageData);
#endif

#ifdef ENABLE_LP64_SUPPORT
int32_t graphicsDevicesInit(void);
int32_t graphicsContigMemInit(void);
#endif /* ENABLE_LP64_SUPPORT */

#endif

