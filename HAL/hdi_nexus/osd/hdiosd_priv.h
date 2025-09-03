/****************************************************************************
 *     Copyright (c) 2002-2013, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdiosd_priv.h $
 * $brcm_Revision: NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/9 $
 * $brcm_Date: 3/26/13 3:50p $
 *
 * Module Description:
 * Private header for for OSD support
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/osd/hdiosd_priv.h $
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/9   3/26/13 3:50p sureshkn
 * CSP633811: two stage scaling supported and divided Vram & VramEx
 * graphics memory buffer allocations.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/10   2/16/12 10:27p ksk
 * CSP503293:  Added BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED for
 * clearing pre-multiplied alpha surface.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/9   2/13/12 6:03p ksk
 * CSP499258: Add BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED 0x0.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8   11/10/11 9:41p ksk
 * CSP472105: Adjust back ground color.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   10/31/11 4:08p ksk
 * CSP468929: Blit() with src palette(AYUV) is allowed without copying it
 * to backbuffer.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   10/18/11 6:09p ksk
 * CSP463074: Add bStillRenderCompleted to optimize Blit.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   10/17/11 5:50p ksk
 * CSP463699: Surface heap will be assigned in nexus.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   10/15/11 1:15a ksk
 * CSP463699: Added Gfx heap handle.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   10/10/11 8:17p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   9/28/11 11:17p ksk
 * CSP459944: Separate backbuffer name for area and surface. As long as
 * both are not enabled, there will no memory waste.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/28/11 9:55p ksk
 * CSP459944: Add BSPCFG_GfxConfig to BCMOSD_P_Context.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:44p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   12/15/10 8:36p ksk
 * CSP373514: Adding Hdmi support
 * 
 * cnovak_NDS_HDI4_M3/17   9/17/09 11:01a cnovak
 * CSP257826: Add pixelBuffer to BCMOSD_P_Surface. This is necessary to
 * optimize small bitmap operations.
 * 
 * cnovak_NDS_HDI4_M3/16   6/4/09 5:38p cnovak
 * CSP234108: Remove BCMOSD_P_SURFACE_TYPES - it's now configurable in
 * bspcfg. Add bytesPerPixel.
 * 
 * cnovak_NDS_HDI4_M3/15   5/28/09 1:03p cnovak
 * CSP232818: Add context variables for advanced surface support.
 * 
 * cnovak_NDS_HDI4_M3/14   5/15/09 8:54a cnovak
 * CSP227155: Modify our definition of a PrimarySurface.
 * 
 * cnovak_NDS_HDI4_M3/13   5/8/09 3:24p cnovak
 * CSP227155: Move SURFACE_TYPES into our private header file.
 * 
 * cnovak_NDS_HDI4_M3/12   4/29/09 3:56p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * cnovak_NDS_HDI4_M3/11   4/24/09 10:52a cnovak
 * CSP190899: Check point. OSD Surface implementation and API name change
 * for Broadcom functions.
 * 
 * cnovak_NDS_HDI4_M3/10   3/18/09 2:08p cnovak
 * CSP179961: Remove _P_UpdatePage and _P_Refresh - no longer necessary.
 * 
 * cnovak_NDS_HDI4_M3/9   9/25/08 2:54p cnovak
 * CSP179961: Video alpha needs to be inverted.
 * 
 * cnovak_NDS_HDI4_M3/8   9/25/08 10:45a cnovak
 * CSP179961: Refactor. Add helper function for video hole.
 * 
 * cnovak_NDS_HDI4_M3/7   9/19/08 1:12p cnovak
 * CSP179961: Development & refactoring on-going.
 * 
 * cnovak_NDS_HDI4_M3/6   9/11/08 12:16p cnovak
 * CSP179961: Working on Surface support. Some refactoring.
 * 
 * cnovak_NDS_HDI4_M3/5   9/10/08 1:46p cnovak
 * CSP179961: Rename private types for consistency. Move private functions
 * from main osd driver module.
 * 
 * cnovak_NDS_HDI4_M3/4   9/9/08 9:56a cnovak
 * CSP179517: Add a backbuffer for now.
 * 
 * cnovak_NDS_HDI4_M3/3   9/3/08 1:18p cnovak
 * CSP179961: Add private BCMOSD_P_CopyRect.
 * 
 * cnovak_NDS_HDI4_M3/2   9/2/08 1:19p cnovak
 * CSP179517: Adding support for still plane.
 * 
 * cnovak_NDS_HDI4_M3/1   8/26/08 1:52p cnovak
 * CSP179961: Initial Revision.
 * 
 ***************************************************************************/

#ifndef _BCMOSD_PRIV_H_
#define _BCMOSD_PRIV_H_

#include "type.h"
#include "hditype.h"
#include "hdiosd.h"

#include "hdiosd_impl.h"

/****************************************************************************
    Macro and Constant Definitions
****************************************************************************/
/* Defines that deal with Areas */
#define HDI_MAX_OSD_PAGES           2

/* 15 4/16 color areas or 1 256 & 1 4/16 color area */
#define HDI_MAX_AREAS_PER_PAGE      15 
#define BCMOSD_P_MAX_OSD_AREAS      (HDI_MAX_OSD_PAGES * HDI_MAX_AREAS_PER_PAGE)

#define BCMOSD_P_TWO_FIVE_SIX_COLORS 256

/* Define black for AYUV*/
#define BCMOSD_P_BACKGROUND_COLOR 0x00008080
#define BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED 0x00000000 /*Still and Framebuffer should use this color*/

/****************************************************************************
    Enumerations
****************************************************************************/

/****************************************************************************
    Structure Definitions
****************************************************************************/
typedef struct {
    ULONG   numAreasUsed;
    BOOLEAN bPalette256Used;
} BCMOSD_P_PaletteData;

/* Describe an OSD Area */
typedef struct BCMOSD_P_Area {
    BLST_S_ENTRY(BCMOSD_P_Area) link;
    OSD_FORMATS  format;
    OSD_PAGES    page;
    BOOLEAN      bIsVisible;
    BOOLEAN      bIsModified;
    UBYTE        backgroundColor;
    COLOUR_DEPTH colorDepth;
    NEXUS_Rect   rect;
    NEXUS_SurfaceHandle surface;
} BCMOSD_P_Area;

/* Describe an OSD Surface */
typedef struct BCMOSD_P_Surface {
    BLST_S_ENTRY(BCMOSD_P_Surface) link;
    UBYTE        surfaceNum; /* surface number */
    DEVICE_NO    device;     /* Associated a/v device */
    USHORT       width; 
    USHORT       height;
    NEXUS_Pixel  pixelFormat;
    ULONG        bytesPerPixel;
    BOOLEAN      bFollowVwin;
    BOOLEAN      bIsVisible;
    BOOLEAN      bPaletteIsSet;
    HDI_SURFACE_FLAGS surfaceFlags;
    NEXUS_SurfaceHandle surface;

    /* We need a pointer to the pixelBuffer in order to optimize small bitmap blits/fills
       that use the CPU and not the GRC. This allows us to use our common blit/fill routines
       without having to create a temporary Nexus surfaces
    */    
    void *          pixelBuffer;
} BCMOSD_P_Surface;

/* Forward prototype our lists */
typedef struct BCMOSD_P_AreaList BCMOSD_P_AreaList;
typedef struct BCMOSD_P_SurfaceList BCMOSD_P_SurfaceList;

/* 
    HDIOSD Context Structure
*/
typedef struct {
    /* The basic objects required for Still+Video+OSD */
	const BSPCFG_GfxConfig * pGfxConfig;
    NEXUS_Rect osdRect;
    NEXUS_SurfaceHandle hFramebuffer;
    NEXUS_SurfaceHandle hBackbufferArea;
    NEXUS_SurfaceHandle hStillplane;
    /* If PrimarySurface is valid, we're using the OSD Surface API */
    BCMOSD_P_Surface  * pPrimarySurface;

    BKNI_MutexHandle hMutex;
    BKNI_MutexHandle hListMutex;

    NEXUS_Graphics2DHandle hGfx2d;
    NEXUS_CallbackDesc checkpointCallback;

    /* OSD Area support */
    
    OSD_PAGES   activePage;
    BOOLEAN     bOsdEnabled;  /* OSD is enabled */
    OSD_FORMATS osdFormat;   /* default OSD format */
    BCMOSD_P_PaletteData paletteData[HDI_MAX_OSD_PAGES];
    /* Create a list of areas */
    BLST_S_HEAD(BCMOSD_P_AreaList, BCMOSD_P_Area) areaList;
    /* Create a pool of areas. Used to pre-allocate all areas at init */
    BLST_S_HEAD(BCMOSD_P_AreaPoolList, BCMOSD_P_Area) areaPool;

    /* OSD Surface support */

    OSD_FORMATS supportedFormats;

    /* Create a list of Surfaces */
    BLST_S_HEAD(BCMOSD_P_SurfaceList, BCMOSD_P_Surface) surfaceList;
    /* Create a pool of Surfaces */
    BLST_S_HEAD(BCMOSD_P_SurfacePool, BCMOSD_P_Surface) surfacePool;
    /* Create a Z-Order list for Surfaces */
    BLST_S_HEAD(BCMOSD_P_SurfaceZorder, BCMOSD_P_Surface) zorderList;

    /* For production, we only support 1 primary & 1 backbuffer surface. For
       the test tool, we may need to support more 
    */
    int numPrimarySurfaces;
    int numBackbufferSurfaces;
    int numSecondarySurfaces;
    BOOLEAN bSurfaceListIsModified;
    
    /* VRAM support */
    NEXUS_HeapHandle hVramHeap;
    void * pCachedVramAddress;

    /* VRAMEx support */
    NEXUS_HeapHandle hVramExHeap;
    void * pCachedVramExAddress;

    /* Still Plane support */

    BCMOSD_StillSettings still;
	BOOLEAN	bStillRenderCompleted;

    /* Video Window support */
    
    YUV_COLOUR  videoBackgroundColor;
    NEXUS_Pixel videoBackgroundPixel;
    BOOLEAN     bVideoWindowEnabled;
    BOOLEAN     bVideoWindowFullScreen;
    unsigned    videoInverseAlpha;
    NEXUS_Rect  videoWindowRect;

    BOOLEAN bIsSimulDisplay;


} BCMOSD_P_Context;

/****************************************************************************
    Function Prototypes for private helper functions -- Surfaces
****************************************************************************/
HDI_STATUS
BCMOSD_P_InitSurface(BCMOSD_P_Context * context);

BCMOSD_P_Surface *
BCMOSD_P_GetSurface(BCMOSD_P_SurfaceList *surfaceList, UBYTE surface_no);

/****************************************************************************
    Function Prototypes for private helper functions -- Areas
****************************************************************************/
HDI_STATUS 
BCMOSD_P_AllocatePalette(BCMOSD_P_PaletteData *pPalette, COLOUR_DEPTH num_colours);
HDI_STATUS 
BCMOSD_P_FreePalette(BCMOSD_P_PaletteData *pPalette, COLOUR_DEPTH num_colours);
HDI_STATUS 
BCMOSD_P_IsValidArea(BCMOSD_P_AreaList *areaList, TAG tag);
HDI_STATUS 
BCMOSD_P_CheckOverlap(BCMOSD_P_AreaList *areaList, NEXUS_Rect *rect, OSD_PAGES page);
HDI_STATUS 
BCMOSD_P_CopyPixelBuffer(BCMOSD_P_Area * area, int x, int y, int pixels, void * ptr, bool write);
HDI_STATUS 
BCMOSD_P_GetPageNum(USHORT * x, USHORT * y, OSD_PAGES * page);
HDI_STATUS 
BCMOSD_P_ValidateOsdArea(NEXUS_Rect *areaRect, NEXUS_Rect *osdRect, COLOUR_DEPTH num_colours);

/****************************************************************************
    Function Prototypes for private helper functions -- Common (Areas & Surfaces)
****************************************************************************/
HDI_STATUS 
BCMOSD_P_SetBlockingSync(NEXUS_Graphics2DHandle hGfx2d, bool bBlockedSync);
HDI_STATUS 
BCMOSD_P_SetPalette(NEXUS_SurfaceHandle surface, OSDYUVCOLOUR *palette_p);
HDI_STATUS 
BCMOSD_P_SetPaletteColor(NEXUS_SurfaceHandle surface, OSDYUVCOLOUR *palette_p, unsigned element);
HDI_STATUS 
BCMOSD_P_FillRect(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle surface, NEXUS_Rect * pRect, uint32_t color);
HDI_STATUS
BCMOSD_P_CopyRect(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle src, NEXUS_Rect *srcRect, NEXUS_SurfaceHandle dst, NEXUS_Rect *dstRect);
HDI_STATUS
BCMOSD_P_UpdateVideoWindow(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle src, 
            NEXUS_SurfaceHandle out, NEXUS_Rect * rect, NEXUS_Pixel color);
void 
BCMOSD_P_FramebufferCallback(void *context, int param);
void 
BCMOSD_P_CheckpointCallback(void *context, int param);
void 
BCMOSD_P_PrintRect(NEXUS_Rect * rect);
void
BCMOSD_P_PrintPixels(NEXUS_SurfaceHandle surface, int16_t x, int16_t y, uint16_t width, uint16_t height);
void
BCMOSD_P_Checkpoint(NEXUS_Graphics2DHandle hGfx2d);
void 
BCMOSD_P_CheckpointInit(void *context);
void
BCMOSD_P_DoBlend(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle hSource, NEXUS_Rect *srcRect, 
							NEXUS_SurfaceHandle hDest, NEXUS_Rect *destRect,
							NEXUS_SurfaceHandle hOutput, NEXUS_Rect *outputRect);

#endif /* _BCMOSD_PRIV_H_ */


