/****************************************************************************
 *     Copyright (c) 2002-2013, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdiosd_surface.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/7 $
 * $brcm_Date: 3/26/13 3:50p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/osd/hdiosd_surface.c $
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/7   3/26/13 3:50p sureshkn
 * CSP633811: two stage scaling supported and divided Vram & VramEx
 * graphics memory buffer allocations.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   2/16/12 10:27p ksk
 * CSP503293: Surpport Blend_Src_Over.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   10/31/11 4:08p ksk
 * CSP468929: Blit() with src palette(AYUV) is allowed without copying it
 * to backbuffer.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   10/17/11 5:50p ksk
 * CSP463699: Vram is Vram heap when advanced blit is supported.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   10/15/11 1:14a ksk
 * CSP463699: Move Vram from general heap to Gfx heap.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   10/12/11 5:13p ksk
 * CSP463699: Check Osd optional feature.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   9/28/11 9:55p ksk
 * CSP459944: Moving boardspefics to bspcfg.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/16/11 9:55p ksk
 * CSP456765: HDIOSDBlt should pass secondary surface even though pixel
 * format is palette and pallet is not set.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:44p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/7   7/2/10 10:43a cnovak
 * CSP320554: Update OSD scale factor in the capabilities based on
 * feedback from NDS.
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/6   6/17/10 11:10a cnovak
 * CSP320554: Turn off blitter scaling in the capabilities structure until
 * we receive more feedback.
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/5   6/16/10 10:14a cnovak
 * CSP320554: Add initial support for OSD scaling on copy blits. Remove
 * the ADV_OSD_FINAL define. This was only necessary while AdvOSD was in
 * a transitional deisgn state.
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/4   6/14/10 5:06p cnovak
 * CSP321854: When using the CPU to do copies/fills, force synchronization
 * with the full-frame render step in BCMOSD_P_RenderSurface. This is
 * necessary if the EPG is going to update the HDI_PRIMARY surface
 * directly and doesn't expect any artifacts. This does have a small
 * negative effect on performance.
 * 
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/3   4/28/10 8:31p ksk
 * CSP311452: 1 primary surface, HDIOSDSetSurfaceZOrder() should return
 * FEATURE_NOT_SUPPORTED by issue21 spec.
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/1   4/19/10 2:30p cnovak
 * CSP308547: Advanced OSD is now the default option.
 * 
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3.1/1   4/16/10 3:40p ksk
 * CSP308547: ADV_OSD_FINAL is default on in M3.1
 * 
 * cnovak_NDS_HDI4_M3/19   9/17/09 11:12a cnovak
 * CSP257826: Support final draft of Advanced OSD spec. Introduce
 * temporary compile switch to maintain build compatibility with older
 * header until BoB has also been migrated to final. Note that this
 * provides build compatibility, but many return types have changed in
 * the latest spec.
 * 
 * cnovak_NDS_HDI4_M3/18   6/19/09 10:34a cnovak
 * CSP236842: Put Nexus into "SameAsSurface" mode so we can pass 16b
 * colors in packed format instead of translating them into M2MC format.
 * 
 * cnovak_NDS_HDI4_M3/17   6/18/09 4:26p cnovak
 * CSP236842: Fix CPU optimization when doing 16bit color fills.
 * 
 * cnovak_NDS_HDI4_M3/16   6/11/09 1:38p cnovak
 * CSP234108: Adjust 16bit color so that it will work with the
 * Nexus/Magnum stack.
 * 
 * cnovak_NDS_HDI4_M3/15   6/8/09 5:31p cnovak
 * CSP234108: Preliminary support for 16bpp graphics. ARGB4444 not fully
 * working with testtool yet.
 * 
 * cnovak_NDS_HDI4_M3/14   6/2/09 5:51p cnovak
 * CSP227155: In GetVRAM, initialize the new surface to the background
 * color.
 * 
 * cnovak_NDS_HDI4_M3/13   6/2/09 2:57p cnovak
 * CSP227155: Re-enable PALETTE mode. Change GRC blits from non-blocking
 * to blocking.
 * 
 * cnovak_NDS_HDI4_M3/12   5/28/09 1:05p cnovak
 * CSP232818: Enable advanced surface (VRAM) support.
 * 
 * cnovak_NDS_HDI4_M3/11   5/27/09 3:00p cnovak
 * CSP227155: Remove secondary surface support - not required by testtool
 * any longer. Disable palette support - operation with testtool is too
 * unstable right now.
 * 
 * cnovak_NDS_HDI4_M3/10   5/15/09 10:15a cnovak
 * CSP227155: Increase max number of secondary surfaces to 15.
 * 
 * cnovak_NDS_HDI4_M3/9   5/15/09 8:56a cnovak
 * CSP227155: PrimarySurface is now a pointer to our surface type. More
 * tweaks based on issue 19 spec.
 * 
 * cnovak_NDS_HDI4_M3/8   5/8/09 3:23p cnovak
 * CSP227155: Checkpoint - Surface API & PALETTE support.
 * 
 * cnovak_NDS_HDI4_M3/7   4/30/09 6:08p cnovak
 * CSP227155: Fix mutex deadlocks.
 * 
 * cnovak_NDS_HDI4_M3/6   4/29/09 3:56p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * cnovak_NDS_HDI4_M3/5   4/24/09 11:15a cnovak
 * CSP190899: Comment out Advanced Blitter APIs. They're not yet in the
 * NDS headers we recently received.
 * 
 * cnovak_NDS_HDI4_M3/4   4/24/09 10:52a cnovak
 * CSP190899: Check point. OSD Surface implementation and API name change
 * for Broadcom functions.
 * 
 * cnovak_NDS_HDI4_M3/3   9/25/08 10:46a cnovak
 * CSP179961: Minor tweaks.
 * 
 * cnovak_NDS_HDI4_M3/2   9/11/08 12:14p cnovak
 * CSP179961: Surface support is almost complete.
 * 
 * cnovak_NDS_HDI4_M3/1   8/26/08 1:53p cnovak
 * CSP179961: Initial Revision
 * 
 ***************************************************************************/

/* HDI headers */
#include "type.h"
#include "hditype.h"
#include "hdiosd.h"
#include "hdievent.h"
#include "ucos.h"

/* Magnum headers */
#include "bstd.h"
#include "bkni.h"
#include "blst_squeue.h"

/* Nexus headers */
#if (BCHP_CHIP == 7325)
#include "nexus_base.h"
#endif
#include "nexus_display.h"
#include "nexus_graphics2d.h"
#include "nexus_platform.h"
#include "nexus_memory.h"

/* HDI driver (local) headers */
#include "bspcfg.h"
#include "hdivideo_impl.h"
#include "hdiosd_priv.h"

BDBG_MODULE(hdiosd_surface);

/****************************************************************************
****************************************************************************/
static BCMOSD_P_Context * g_pOsd = NULL;

/****************************************************************************
    Macro and Constant Definitions
****************************************************************************/
#define BCMOSD_P_SURFACE_SIZE       (720 * 576 * 4)

#define BCMOSD_P_INVALID_DEVICE     (-1)

#define BCMOSD_P_M2MC_CROSSOVER         (400000) /* Point over which we use M2MC instead of CPU */
#define BCMOSD_P_SCALE_TOLERANCE        (5)  /* Don't scale unless difference in width or height is greater than this */
#define SCALE_DOWN_MAX_HORIZONTAL   12      /* HW is 15, but we keep it less */
#define SCALE_DOWN_MAX_VERTICAL     5       /* HW is 7, but we keep it less */


/****************************************************************************
    Static function prototypes
****************************************************************************/
static HDI_STATUS 
BCMOSD_P_SurfaceParameterCheck(UBYTE surface_no, OSD_FORMATS format, USHORT width, USHORT height, HDI_SURFACE_FLAGS surface_f );
static HDI_STATUS 
BCMOSD_P_NdsToNexusPixel(OSD_FORMATS nds_format, NEXUS_PixelFormat *pixelFormat, ULONG *bytesPerPixel);
static HDI_STATUS
BCMOSD_P_SurfaceCopy(BCMOSD_P_Surface * dstSurface, NEXUS_Rect * dstRect, BCMOSD_P_Surface * srcSurface, NEXUS_Rect * srcRect);
static HDI_STATUS 
BCMOSD_P_SurfaceFill(BCMOSD_P_Surface * dstSurface, NEXUS_Rect * dstRect, void * colour_p);
static HDI_STATUS
BCMOSD_P_BlendSrcOver(BCMOSD_P_Surface * dstSurface, NEXUS_Rect * dstRect, BCMOSD_P_Surface * srcSurface, NEXUS_Rect * srcRect);
static HDI_STATUS
BCMOSD_P_BitmapParameterCheck(HDI_BITMAP * bitmap);

/****************************************************************************
    Initialize the OSD Surface driver
****************************************************************************/
HDI_STATUS
BCMOSD_P_InitSurface(BCMOSD_P_Context * context)
{
    int i;

	if((bool)BSPCFG_FEATURE_SUPPORT(Surface) == FALSE){
		return OK;
	}
    
    //BDBG_SetModuleLevel("hdiosd_priv", BDBG_eMsg);
    //BDBG_SetModuleLevel("hdiosd_surface", BDBG_eMsg);
    
    g_pOsd = context;
    
    /* Initialize the head pointers for the surface lists */
    BLST_S_INIT(&g_pOsd->surfaceList);
    BLST_S_INIT(&g_pOsd->surfacePool);
    BLST_S_INIT(&g_pOsd->zorderList);

    /* Create the pool of OSD Surfaces */
    for (i = 0; i < g_pOsd->pGfxConfig->surface.maxNumberSurfaces; i++) {
        BCMOSD_P_Surface * pSurface;
        
        pSurface = BKNI_Malloc(sizeof(*pSurface));
        if (pSurface == NULL) {
            /* Couldn't allocate memory at init. Fail now */
            return BERR_TRACE(NOT_OK);
        }
        /* Don't worry about clearing the memory */
        BLST_S_INSERT_HEAD(&g_pOsd->surfacePool, pSurface, link);
    }

    {
        NEXUS_PlatformConfiguration platformConfig;
        /* Get VRAM heap pointer from the platform configuration */
        NEXUS_Platform_GetConfiguration(&platformConfig);
        /* Save the heap handle locally */
        g_pOsd->hVramHeap = platformConfig.heap[BSPCFG_HeapVram];
        g_pOsd->hVramExHeap = platformConfig.heap[BSPCFG_HeapVramEx];
    }
    {
        NEXUS_Graphics2DSettings graphics2dSettings;
        NEXUS_Graphics2D_GetSettings(g_pOsd->hGfx2d, &graphics2dSettings);
        /* Set the default color mode to "SameAsSurface". This means we're going 
           to pass 16bit color values to Nexus in a format (16bit packed) that matches
           the surface, not the M2MC. M2MC always wants 32bit values. 
        */
        graphics2dSettings.colorFormatType = NEXUS_ColorFormatType_eSameAsSurface;
        NEXUS_Graphics2D_SetSettings(g_pOsd->hGfx2d, &graphics2dSettings);
    }

    /* Set the initial format to invalid */
    g_pOsd->osdFormat = BCMOSD_P_INVALID_DEVICE;
    
    
    return OK;
}


/****************************************************************************
    Reserve memory for an OSD surface
****************************************************************************/
HDI_STATUS
HDIOSDGetVRAM(UBYTE surface_no, OSD_FORMATS format, USHORT width, USHORT height, HDI_SURFACE_FLAGS surface_f)
{
    HDI_STATUS hdiStatus = OK;
    BCMOSD_P_Surface *pSurface = NULL;
    ULONG bytesPerPixel;
    NEXUS_PixelFormat pixelFormat;
    NEXUS_SurfaceHandle surface;
    NEXUS_SurfaceCreateSettings createSettings;

	BSPCFG_FEATURE_CHECK(Surface);  
    /* Debug message is further down in the function where we think we're actually 
       going to create a surface. Having it here causes too much noise with the 
       testtool. 
    */
    //BDBG_MSG(("HDIOSDGetVRAM: s=%d, f=%d, w=%d, h=%d, flag=%d", surface_no, format, width, height, surface_f));

    /* Make sure the surface is not created already */ 
    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_no);
    if (pSurface != NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    } 

    /* Check for surface restrictions */
    hdiStatus = BCMOSD_P_SurfaceParameterCheck(surface_no, format, width, height, surface_f);
    if (hdiStatus != OK) {
        /* QCTools range checks the width & height up to an extreme (and
           unecessary) number. The current test runs both up to 65535. 
           In order to remove the QCT compile flag but still allow the test 
           to run in a reasonable amount of time, don't print any debug here...
        */
        //return BERR_TRACE(hdiStatus);
        return hdiStatus;
    }

    /* Convert pixel format from NDS to Nexus */
    if (BCMOSD_P_NdsToNexusPixel(format, &pixelFormat, &bytesPerPixel) != OK) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    }

    BDBG_MSG(("HDIOSDGetVRAM: s=%d, f=%d, w=%d, h=%d, flag=%d", surface_no, format, width, height, surface_f));

    /* Validate the surface numbers */
    if ((surface_f == HDI_PRIMARY) && (g_pOsd->numPrimarySurfaces >= g_pOsd->pGfxConfig->surface.maxNumberPrimarySurfaces)) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    } 
    if ((surface_f == HDI_BACKBUFFER) && (g_pOsd->numBackbufferSurfaces >= g_pOsd->pGfxConfig->surface.maxNumberBackBufferSurfaces)) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    } 
    if ((surface_f == HDI_SECONDARY) && (g_pOsd->numSecondarySurfaces >= g_pOsd->pGfxConfig->surface.maxNumberSecondarySurfaces)) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    } 

    if (BLST_S_EMPTY(&g_pOsd->surfacePool)) {
        /* Our pool of available surfaces is empty */
        return BERR_TRACE(HARDWARE_RESTRICTION);
    }

    /* Pull from our surface pool and add to the active list */
    pSurface = BLST_S_FIRST(&g_pOsd->surfacePool);

    /* Remove the surface from our pool before we clear the link element. 
       If something fails, we'll add it back later.
    */
    BLST_S_REMOVE_HEAD(&g_pOsd->surfacePool, link);
    BKNI_Memset(pSurface, 0, sizeof(*pSurface));

    /* Allocate a NEXUS surface */
    NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
    createSettings.pixelFormat = pixelFormat;
    if (pixelFormat == NEXUS_PixelFormat_ePalette8) {
        createSettings.palettePixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
    }
    createSettings.width = width; 
    createSettings.height = height;
	createSettings.heap = g_pOsd->hVramHeap;
    surface = NEXUS_Surface_Create(&createSettings);
    if (surface == NULL) {
        hdiStatus = BERR_TRACE(HARDWARE_RESTRICTION);
        goto errComplete;
    }
    pSurface->surface = surface;

    /* fill in the surface information */
    pSurface->surfaceNum = surface_no;
    pSurface->device = BCMOSD_P_INVALID_DEVICE;
    pSurface->pixelFormat = pixelFormat;
    pSurface->bytesPerPixel = bytesPerPixel;
    pSurface->width = width;
    pSurface->height = height;
    pSurface->surfaceFlags = surface_f;

    {
        /* Initialize the surface */
        uint32_t color = 0;
        NEXUS_Rect rect = {0, 0, width, height};
        BCMOSD_P_SurfaceFill(pSurface, &rect, &color);
    }

    switch (surface_f) {
        case HDI_PRIMARY:
            if (g_pOsd->osdFormat != format) {
                if (g_pOsd->osdFormat == BCMOSD_P_INVALID_DEVICE) {
                    g_pOsd->osdFormat = format;
                } else {
                    BDBG_ERR(("Primary Format Changed: %d->%d", g_pOsd->osdFormat, format));
                    hdiStatus = BERR_TRACE(HARDWARE_RESTRICTION);
                    goto errComplete;
                }
            }
            g_pOsd->numPrimarySurfaces++;
            BDBG_WRN(("PrimarySurfaces: %d", g_pOsd->numPrimarySurfaces));
            break;
        case HDI_BACKBUFFER:
            g_pOsd->numBackbufferSurfaces++;
            BDBG_WRN(("BackbufferSurfaces: %d", g_pOsd->numBackbufferSurfaces));
            break;
        case HDI_SECONDARY:
            g_pOsd->numSecondarySurfaces++;
            BDBG_WRN(("SecondarySurfaces: %d", g_pOsd->numSecondarySurfaces));
            break;
        default:
            break;
    }

    if (hdiStatus == OK) {
        /* Add the new area to our list */
        BLST_S_INSERT_HEAD(&g_pOsd->surfaceList, pSurface, link);
        return OK;
    }

errComplete:
    /* Something went wrong. Clean up here */
    if (pSurface) {
        if (pSurface->surface) {
            NEXUS_Surface_Destroy(pSurface->surface);
        }
        /* Put it back into our pool */
        BLST_S_INSERT_HEAD(&g_pOsd->surfacePool, pSurface, link);
    }

    return hdiStatus;
}

/****************************************************************************
    Free previously allocated surface memory 
****************************************************************************/
HDI_STATUS
HDIOSDFreeVRAM(UBYTE surface_no)
{
    BCMOSD_P_Surface *pSurface;

	BSPCFG_FEATURE_CHECK(Surface); 

    BDBG_MSG(("HDIOSDFreeVRAM: %d", surface_no));

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_no);
    if (pSurface == NULL) {
        BKNI_ReleaseMutex(g_pOsd->hMutex);
        return BERR_TRACE(PARAMETER_ERROR);
    }

    /* Remove the surface from our list */
    BLST_S_REMOVE(&g_pOsd->surfaceList, pSurface, BCMOSD_P_Surface, link);
    
    if (pSurface->surfaceFlags == HDI_PRIMARY) {
        BKNI_AcquireMutex(g_pOsd->hListMutex);
        g_pOsd->numPrimarySurfaces--;
        if (g_pOsd->numPrimarySurfaces == 0) {
            g_pOsd->osdFormat = BCMOSD_P_INVALID_DEVICE;
        }
        /* Primary surface no longer attached */
        g_pOsd->pPrimarySurface = NULL;
        BKNI_ReleaseMutex(g_pOsd->hListMutex);
    }

    if (pSurface->surfaceFlags == HDI_BACKBUFFER) {
        g_pOsd->numBackbufferSurfaces--;
    }
    if (pSurface->surfaceFlags == HDI_SECONDARY) {
        g_pOsd->numSecondarySurfaces--;
    }

    /* Get rid of the NEXUS surface */
    NEXUS_Surface_Destroy(pSurface->surface);

    /* Add it back to the pool */
    BLST_S_INSERT_HEAD(&g_pOsd->surfacePool, pSurface, link);


    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return OK;
}

/****************************************************************************
    Flip two OSD surfaces
****************************************************************************/
HDI_STATUS
HDIOSDSurfaceFlip(UBYTE old_surface, UBYTE new_surface, HDI_OSD_FLIP_TIME flip_time)
{
    BCMOSD_P_Surface *pOldSurface;
    BCMOSD_P_Surface *pNewSurface;
    NEXUS_SurfaceHandle tmpSurface;

	BSPCFG_FEATURE_CHECK(Surface); 

    BDBG_MSG(("HDIOSDSurfaceFlip: old=%d, new=%d", old_surface, new_surface));

    /* Only supporting flip on the next vsync */
    switch (flip_time) {
        case HDI_OSD_FLIP_VSYNC:
            break;
        case HDI_OSD_FLIP_VSYNC2:
        case HDI_OSD_FLIP_VSYNC3:
        default:
            return BERR_TRACE(PARAMETER_ERROR);
    }

    pOldSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), old_surface);
    pNewSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), new_surface);
    
    if ((pOldSurface == NULL) || (pNewSurface == NULL)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if (pOldSurface->device != pNewSurface->device) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if ((pOldSurface->surfaceFlags != HDI_PRIMARY) || (pNewSurface->surfaceFlags != HDI_BACKBUFFER)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    
    BKNI_AcquireMutex(g_pOsd->hMutex);

    /* Lock the list so we don't get caught in the middle of an update. We just need
       to swap the surface handles.
    */
    BKNI_AcquireMutex(g_pOsd->hListMutex);
    tmpSurface = pOldSurface->surface;
    pOldSurface->surface = pNewSurface->surface;
    pNewSurface->surface = tmpSurface;
    BKNI_ReleaseMutex(g_pOsd->hListMutex);

    /* Release the mutex then post the flip message */
    BKNI_ReleaseMutex(g_pOsd->hMutex);

    OSQPostToCore(HDI_EV_OSD_FLIP, NULL, 0);

    return OK;
}

/****************************************************************************
    Associate an OSD surface with an a/v decoder
****************************************************************************/
HDI_STATUS
HDIOSDSetSurfaceBaseXt(DEVICE_NO device, UBYTE surface_no)
{
    BCMOSD_P_Surface * pSurface;
    HDI_STATUS hdiStatus = OK;

	BSPCFG_FEATURE_CHECK(Surface); 

    BDBG_MSG(("HDIOSDSetSurfaceBaseXt[%ld]: s_no=%d", device, surface_no));

    if ((hdiStatus = BCMVIDEO_IsValidAVDevice(device)) != OK) {
        return BERR_TRACE(hdiStatus);
    }
    
    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_no);
    if (pSurface == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if ((pSurface->surfaceFlags != HDI_PRIMARY) && (pSurface->surfaceFlags != HDI_BACKBUFFER)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    /* Can't associate the surface with more than 1 device */
    if ((pSurface->device != device) && (pSurface->device != BCMOSD_P_INVALID_DEVICE)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    /* Not much to do since we only have one audio/video decoder */
    pSurface->device = device;
    
    /* According to HDI4 Reference Manual 8.5.9, "When a surface is associated 
       with a decoder, then by default it will take a position in the Z-order that is
       at the bottom of all the surfaces currently associated with that decoder."
       
       Since we only support 1 primary surface, if this one is a primary, make sure
       it's attached and visible. 
    */
    if (pSurface->surfaceFlags == HDI_PRIMARY) {
        BKNI_AcquireMutex(g_pOsd->hListMutex);
        pSurface->bIsVisible = TRUE;
        g_pOsd->pPrimarySurface = pSurface;
        BKNI_ReleaseMutex(g_pOsd->hListMutex);
    }

    return OK;
}

/****************************************************************************
    Control surface visibility
****************************************************************************/
HDI_STATUS
HDIOSDSetActiveSurfaceXt(DEVICE_NO device, UBYTE surface_no, BOOLEAN surface, BOOLEAN follow_vw)
{
    HDI_STATUS hdiStatus = OK;
    BCMOSD_P_Surface *pSurface;

	BSPCFG_FEATURE_CHECK(Surface); 

    BDBG_MSG(("HDIOSDSetActiveSurfaceXt[%ld]: s_no=%d, active=%d, follow_vw=%d", 
              device, surface_no, surface, follow_vw));
    
    if ((hdiStatus = BCMVIDEO_IsValidAVDevice(device)) != OK) {
        return BERR_TRACE(hdiStatus);
    }
    
    if ((surface != TRUE) && (surface != FALSE)) {
        return BERR_TRACE(PARAMETER_ERROR);
    } 
    if ((follow_vw != TRUE) && (follow_vw != FALSE)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    /* Get the surface */
    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_no);
    if (pSurface == NULL) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    if (pSurface->surfaceFlags != HDI_PRIMARY) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    if (pSurface->device != device) {
        hdiStatus = BERR_TRACE(NOT_OK);
        goto errComplete;
    }
    
    if (surface && follow_vw) {
        BDBG_ERR(("HDIOSDSetActiveSurfaceXt: follow_vw not supported"));
    }

    pSurface->bIsVisible = surface;
    pSurface->bFollowVwin = follow_vw; 

    /* Mark our zorder list for update */
    g_pOsd->bSurfaceListIsModified = TRUE;


errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return hdiStatus;
}

/****************************************************************************
    Blit data into the OSD surface
****************************************************************************/
HDI_STATUS
HDIOSDBlt(HDI_RECT * dest_p, HDI_RECT * source_p, void * colour_p)
{
    HDI_STATUS hdiStatus = OK;
    NEXUS_Rect dstRect, srcRect;
    BCMOSD_P_Surface *dstSurface, *srcSurface;

	BSPCFG_FEATURE_CHECK(Surface); 

    BDBG_MSG(("HDIOSDBlt: %p->%p [%p]", source_p, dest_p, colour_p));

    BKNI_AcquireMutex(g_pOsd->hMutex);

    if (dest_p == NULL) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    /* Must be either a fill or a blit... */
    if ((source_p == NULL) && (colour_p == NULL)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* Grab the destination surface. At minimum, destination must exist */
    dstSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), dest_p->surface_no);
    if (dstSurface == NULL) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

	/*Should pass secondary surface by HDI spec*/
    if (NEXUS_PIXEL_FORMAT_IS_PALETTE(dstSurface->pixelFormat) && (!dstSurface->bPaletteIsSet)
		&& (dstSurface->surfaceFlags != HDI_SECONDARY)) {
        /* Palette has not been set for this surface with a PALETTE format */
        hdiStatus = BERR_TRACE(NOT_OK);
        goto errComplete;
    }

    dstRect.x = dest_p->x;
    dstRect.y = dest_p->y;
    dstRect.width = dest_p->width;
    dstRect.height = dest_p->height;
    
    if (source_p == NULL) {
        /* Color Fill */
        hdiStatus = BCMOSD_P_SurfaceFill(dstSurface, &dstRect, colour_p);
    } else {
        /* Surface Blit */
        srcSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), source_p->surface_no);
        if (srcSurface == NULL) {
            hdiStatus = BERR_TRACE(PARAMETER_ERROR);
            goto errComplete;
        }

        srcRect.x = source_p->x;
        srcRect.y = source_p->y;
        srcRect.width = source_p->width;
        srcRect.height = source_p->height;

        hdiStatus = BCMOSD_P_SurfaceCopy(dstSurface, &dstRect, srcSurface, &srcRect);
    }

errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return hdiStatus;
}

/****************************************************************************
    Set the Z order of a surface
****************************************************************************/
HDI_STATUS
HDIOSDSetSurfaceZOrder(DEVICE_NO device, UBYTE number_s, UBYTE * surface_list_p)
{
    int i;
    HDI_STATUS hdiStatus = OK;
    BCMOSD_P_Surface *pSurface;

	BSPCFG_FEATURE_CHECK(Surface);
	BSPCFG_FEATURE_CHECK(HDIOSDSetSurfaceZOrder);

    BDBG_MSG(("HDIOSDSetSurfaceZOrder: %d surfaces", number_s));

    if (g_pOsd->pGfxConfig->surface.maxNumberPrimarySurfaces == 1) {
        /* If we only support 1 primary surface, we're not supposed to support this feature */
        return BERR_TRACE(FEATURE_NOT_SUPPORTED);
    }

    if ((hdiStatus = BCMVIDEO_IsValidAVDevice(device)) != OK) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    
    if (!surface_list_p) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if (number_s > g_pOsd->pGfxConfig->surface.maxNumberSurfaces) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    /* First, loop through all the surfaces in the list to qualify them */
    for (i = 0; i < number_s; i++) {
        pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_list_p[i]);
        if (pSurface == NULL) {
            hdiStatus = BERR_TRACE(NOT_OK);
            break;
        }
        if (pSurface->surfaceFlags != HDI_PRIMARY) {
            hdiStatus = BERR_TRACE(NOT_OK);
            break;
        }
        if (pSurface->device != device) {
            hdiStatus = BERR_TRACE(NOT_OK);
            break;
        }
    }

    if (hdiStatus != OK) {
        goto errComplete;
    }
    
    /* Everything in the new list is valid. Purge the old list first */
    BLST_S_INIT(&g_pOsd->zorderList);

    /* Now, loop through all of them to add them to the Zorder list. We could've 
       done this above, but we would have to empty the list if we hit an error
    */
    for (i = 0; i < number_s; i++) {
        pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_list_p[i]);
        BLST_S_INSERT_HEAD(&(g_pOsd->zorderList), pSurface, link);
    }
    
    g_pOsd->bSurfaceListIsModified = TRUE;
    

errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);


    return hdiStatus;
}

/****************************************************************************
    Associate a color palette with a surface
****************************************************************************/
HDI_STATUS
HDIOSDSetSurfacePalette(UBYTE surface_no, OSDYUVCOLOUR * palette_p)
{
    HDI_STATUS hdiStatus = OK;
    BCMOSD_P_Surface *pSurface;

	BSPCFG_FEATURE_CHECK(Surface); 
    
    BDBG_MSG(("HDIOSDSetSurfacePalette: s_no=%d", surface_no));

    if (!palette_p) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_no);
    if (pSurface == NULL) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* Can't set a palette on secondary surfaces */    
    if (pSurface->surfaceFlags == HDI_SECONDARY) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    if (! NEXUS_PIXEL_FORMAT_IS_PALETTE(pSurface->pixelFormat)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    hdiStatus = BCMOSD_P_SetPalette(pSurface->surface, palette_p);
    if (hdiStatus == OK) {
        pSurface->bPaletteIsSet = TRUE;
    }

errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return hdiStatus;
}

/****************************************************************************
    Set a single color within a surface palette
****************************************************************************/
HDI_STATUS
HDIOSDSetSurfacePaletteColour(UBYTE surface_no, OSDYUVCOLOUR * palette_p, UBYTE element)
{
    HDI_STATUS hdiStatus = OK;
    BCMOSD_P_Surface *pSurface;

	BSPCFG_FEATURE_CHECK(Surface); 

    BDBG_MSG(("HDIOSDSetSurfacePaletteColour: s_no=%d, index=%d", surface_no, element));
    
    if (!palette_p) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if (element >= BCMOSD_P_TWO_FIVE_SIX_COLORS) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_no);
    if (pSurface == NULL) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    if (pSurface->surfaceFlags == HDI_SECONDARY) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    if (! NEXUS_PIXEL_FORMAT_IS_PALETTE(pSurface->pixelFormat)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    if (pSurface->bPaletteIsSet == FALSE) {
        hdiStatus = BERR_TRACE(NOT_OK);
        goto errComplete;
    }

    hdiStatus = BCMOSD_P_SetPaletteColor(pSurface->surface, palette_p, element);

errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);
    
    
    return hdiStatus;
}

/****************************************************************************
    Flush the contents described by HDI_RECT to the screen
****************************************************************************/
HDI_STATUS
HDIOSDSurfaceFlush(HDI_RECT *rect)
{
    HDI_STATUS hdiStatus = OK;
    BCMOSD_P_Surface *pSurface;

	BSPCFG_FEATURE_CHECK(Surface); 

    BDBG_MSG(("HDIOSDSurfaceFlush"));

    BKNI_AcquireMutex(g_pOsd->hMutex);
    
    if (rect == NULL) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), rect->surface_no);
    if (pSurface == NULL) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    if (pSurface->surfaceFlags != HDI_PRIMARY) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    
    /* NOTE: Currently, we're not doing anything with this flush routine becuase
       we're flushing the entire primary surface everytime we do an update. The 
       reason we're doing that is because the NDS application isn't using this
       flush routine correctly. We talked with NDS about this, and once they
       start using the flush routine correctly, we will implement our "dirty rectangle"
       support. 
    */
    

errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);
    
    
    return hdiStatus;
}

/****************************************************************************
    Return a scanline pointer into the surface memory
****************************************************************************/
HDI_STATUS
HDIOSDRetrieveSurfacelinePointerXt(UBYTE surface_no, ULONG line_no, void ** rpointer)
{
    BCMOSD_P_Surface *pSurface;
    NEXUS_SurfaceMemory surfaceMemory;

	BSPCFG_FEATURE_CHECK(Surface); 

    //BDBG_MSG(("HDIOSDRetrieveSurfacelinePointerXt[%d]: line=%d", surface_no, line_no));

    /* We support this call because we flush the primary surface cache on 
       every update. Once NDS starts using the HDIOSDSurfaceFlush() function
       correctly, we shouldn't have to do that.
    */

    if (rpointer == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    pSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), surface_no);
    if (pSurface == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if (line_no >= pSurface->height) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    NEXUS_Surface_GetMemory(pSurface->surface, &surfaceMemory);
    *rpointer = (surfaceMemory.buffer + (surfaceMemory.pitch * line_no));

    //BDBG_MSG(("s[%d]:l[%d]:%p", surface_no, line_no, *rpointer));

    return OK;
}

/****************************************************************************
    Advanced Blitter Support
****************************************************************************/

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIOSDGetBlitterCapability(OSD_FORMATS osd_format, HDI_BLITTER_CAPS *capability_p)
{
    HDI_STATUS hdiStatus = OK;

	BSPCFG_FEATURE_CHECK(Surface); 
	BSPCFG_FEATURE_CHECK(AdvancedBlit); 

    BDBG_MSG(("HDIOSDGetBlitterCaps: %d", osd_format));
    
    if (capability_p == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    
    if (osd_format > RGBA_8888) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

	if ((osd_format & g_pOsd->supportedFormats) == 0) {
		return HARDWARE_RESTRICTION;
	}

    BKNI_Memset(capability_p, 0x00, sizeof(HDI_BLITTER_CAPS));
    
    capability_p->supported_operations = g_pOsd->pGfxConfig->advancedBlit.supportedOperation;
	 capability_p->cpu_cache_enabled = g_pOsd->pGfxConfig->advancedBlit.cacheEnabled;; /* VRAM memory is cached */
    capability_p->global_alpha_support = g_pOsd->pGfxConfig->advancedBlit.supportedGlobalAlpha;
    capability_p->scaler_capability.type = g_pOsd->pGfxConfig->advancedBlit.scalingType;
    capability_p->scaler_capability.scaling_parameters.continuous_capability.max_upscale_hor = g_pOsd->pGfxConfig->advancedBlit.maxUpScalerHor;;
    capability_p->scaler_capability.scaling_parameters.continuous_capability.max_upscale_ver = g_pOsd->pGfxConfig->advancedBlit.maxUpScalerVer;;
    capability_p->scaler_capability.scaling_parameters.continuous_capability.max_downscale_hor = g_pOsd->pGfxConfig->advancedBlit.maxDownScalerHor;;
    capability_p->scaler_capability.scaling_parameters.continuous_capability.max_downscale_ver = g_pOsd->pGfxConfig->advancedBlit.maxOownScalerVer;;
       
    return hdiStatus;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIOSDGetVRAMEx(ULONG size, void  **memory_p)
{
    const BSPCFG_GfxConfig * gfxConfig;
    NEXUS_MemoryAllocationSettings memorySettings;

	BSPCFG_FEATURE_CHECK(Surface); 
	BSPCFG_FEATURE_CHECK(AdvancedBlit);

    BDBG_MSG(("HDIOSDGetVRAMEx: %d", size));

    BSPCFG_GetGfxConfig(&gfxConfig);

    if ((memory_p == NULL) || (size == 0)) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    *memory_p = NULL;

    if (size > gfxConfig->surface.maxVramExSize) {
        return BERR_TRACE(NO_SPACE);
    }
    
    if (g_pOsd->pCachedVramExAddress != NULL) {
        return BERR_TRACE(NOT_OK);
    }
        
    NEXUS_Memory_GetDefaultAllocationSettings(&memorySettings);
    memorySettings.heap = g_pOsd->hVramExHeap;
    if (NEXUS_Memory_Allocate(size, &memorySettings, &(g_pOsd->pCachedVramExAddress)) != NEXUS_SUCCESS) {
        g_pOsd->pCachedVramExAddress = NULL;
        return BERR_TRACE(NO_SPACE);
    }

    *memory_p = g_pOsd->pCachedVramExAddress;

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
HDIOSDFreeVRAMEx(void)
{
    const BSPCFG_GfxConfig * gfxConfig;

	BSPCFG_FEATURE_CHECK(Surface); 
	BSPCFG_FEATURE_CHECK(AdvancedBlit);

    BDBG_MSG(("HDIOSDFreeVRAMEx"));

    BSPCFG_GetGfxConfig(&gfxConfig);

    if (g_pOsd->pCachedVramExAddress == NULL) {
        return BERR_TRACE(NOT_OK);
    }
    
    if (g_pOsd->hVramExHeap == NULL) {
        return BERR_TRACE(NOT_OK);
    }
    
    NEXUS_Memory_Free(g_pOsd->pCachedVramExAddress);

    g_pOsd->pCachedVramExAddress = NULL;

    return OK;
}

/****************************************************************************
    The NDS TestTool looks for error returns in this order of precedence:
    
    FEATURE_NOT_SUPPORTED > PARAMETER_ERROR > HARDWARE_RESTRICTION > NOT_OK
    
    While it may not be possible to match this in the driver implementation,
    it's a good thing to keep in mind and to attempt to match, thus reducing
    the number of potential TestTool issues. 
****************************************************************************/
HDI_STATUS 
HDIOSDBltEx(HDI_BLITTER_PARAM *dest_p, HDI_BLITTER_PARAM *source_p, HDI_BLIT_MODE blit_mode, void *colour1_p, void *colour2_p)
{
    HDI_STATUS hdiStatus = OK;
    int dataSize;
    BOOLEAN bScaledCopy = FALSE;
    ULONG bytesPerPixel;
    NEXUS_PixelFormat pixelFormat;
    NEXUS_Rect dstRect, srcRect, scaleRect;
    BOOLEAN bDstCreated = FALSE, bSrcCreated = FALSE;
    BOOLEAN bScalingBufferCreated = FALSE;    
    NEXUS_SurfaceHandle      hScaleSurface = NULL;
    BCMOSD_P_Surface dstSurface, srcSurface, scaleSurface;
    BCMOSD_P_Surface * pDstSurface, * pSrcSurface, *pScaleSurface;

	BSPCFG_FEATURE_CHECK(Surface); 
	BSPCFG_FEATURE_CHECK(AdvancedBlit);

    BDBG_MSG(("HDIOSDBltEx: %d", blit_mode));

    /* Always check dest parameters. We don't know if we need the source yet */
    if (NULL == dest_p) {
        return BERR_TRACE(PARAMETER_ERROR);
    }
    if ((dest_p->blitter_buffer_type != HDI_BLITTER_BUFFER_TYPE_SURFACE) &&
        (dest_p->blitter_buffer_type != HDI_BLITTER_BUFFER_TYPE_BITMAP)) {

        return BERR_TRACE(PARAMETER_ERROR);
    }

    switch (blit_mode) {
		case HDI_BLIT_MODE_BLEND_SRC_OVER:
        case HDI_BLIT_MODE_COPY:
            /* Doing a blit from source -> dest. Validate the source pointer */
            if (NULL == source_p) {
                return BERR_TRACE(PARAMETER_ERROR);
            }
            if ((source_p->blitter_buffer_type != HDI_BLITTER_BUFFER_TYPE_SURFACE) &&
                (source_p->blitter_buffer_type != HDI_BLITTER_BUFFER_TYPE_BITMAP)) {

                return BERR_TRACE(PARAMETER_ERROR);
            }
            /* We need to know if we're scaling so we can create a Nexus surface. 
               When scaling, have have to use the blitter instead of the CPU, so no
               shortcuts.
            */
            if (abs(dest_p->width - source_p->width) > BCMOSD_P_SCALE_TOLERANCE) {
                bScaledCopy = TRUE;
            }
            if (abs(dest_p->height - source_p->height) > BCMOSD_P_SCALE_TOLERANCE) {
                bScaledCopy = TRUE;
            }
            BDBG_MSG(("BltEx: %d(%d,%d,%d,%d) <- %d(%d,%d,%d,%d)", 
                    dest_p->blitter_buffer_type, 
                    dest_p->x, dest_p->y, dest_p->width, dest_p->height, 
                    source_p->blitter_buffer_type,
                    source_p->x, source_p->y, source_p->width, source_p->height));
            break;
        case HDI_BLIT_MODE_FILL:
            if (NULL == colour1_p) { 
                return BERR_TRACE(PARAMETER_ERROR);
            }
            BDBG_MSG(("BltEx: %d(%d,%d,%d,%d)", 
                    dest_p->blitter_buffer_type, 
                    dest_p->x, dest_p->y, dest_p->width, dest_p->height));
            break;

        case HDI_BLIT_MODE_SKIP_COLOUR:
        case HDI_BLIT_MODE_REPLACE_COLOUR:
        case HDI_BLIT_MODE_BLEND_DST_OVER:
        case HDI_BLIT_MODE_MASK:
            return BERR_TRACE(HARDWARE_RESTRICTION);
            break;
        default:
            /* Default case is invalid request */
            return BERR_TRACE(PARAMETER_ERROR);
            break;
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    /* Fill in our DST rectangle */
    dstRect.x = dest_p->x;
    dstRect.y = dest_p->y;
    dstRect.width = dest_p->width;
    dstRect.height = dest_p->height;

    /* We need to properly configure temp surfaces with the correct pixel size. This is 
       based on the pixel type of the primary surface(s). It shouldn't matter what the pixel type is.
    */
    hdiStatus = BCMOSD_P_NdsToNexusPixel(g_pOsd->osdFormat, &pixelFormat, &bytesPerPixel);
    if (hdiStatus != OK) {
        hdiStatus = BERR_TRACE(hdiStatus);
        goto errComplete;
    }

    /* Handle destination buffer */
    if (dest_p->blitter_buffer_type == HDI_BLITTER_BUFFER_TYPE_SURFACE) {
        HDI_SURFACE * dstBuffer = (HDI_SURFACE *)&(dest_p->blitter_buffer);

        pDstSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), dstBuffer->surface_number);
        if (pDstSurface == NULL) {
            hdiStatus = BERR_TRACE(PARAMETER_ERROR);
            goto errComplete;
        }
    } else {
        /* Create a dummy surface to hold our bitmap buffer information */
        NEXUS_SurfaceCreateSettings surfaceCreateSettings;
        HDI_BITMAP * dstBuffer = (HDI_BITMAP *)&(dest_p->blitter_buffer);

        hdiStatus = BCMOSD_P_BitmapParameterCheck(dstBuffer);
        if (hdiStatus != OK) {
            hdiStatus = BERR_TRACE(hdiStatus);
            goto errComplete;
        }

        /* Setup some of the common settings. These are needed whether we create a
           temporary surface or not.
        */
        dstSurface.width = dstBuffer->width;
        dstSurface.height = dstBuffer->height;
        dstSurface.pixelFormat = pixelFormat;
        dstSurface.bytesPerPixel = bytesPerPixel;
        dstSurface.pixelBuffer = dstBuffer->bitmap;

        /* We don't need to create a temp surface if 1) we're going to use the CPU
           to do the work AND 2) we're not scaling
        */
        dataSize = dstSurface.width * dstSurface.height * bytesPerPixel;
         if (((dataSize < BCMOSD_P_M2MC_CROSSOVER) && (bScaledCopy == FALSE)) && blit_mode != HDI_BLIT_MODE_BLEND_SRC_OVER)  {
            dstSurface.surface = NULL;
        } else {
            /* Create a temporary Nexus surface so we can use the M2Mc
               but it shouldn't matter what the pixel type is since we're just doing a copy blit
            */
            NEXUS_Surface_GetDefaultCreateSettings(&surfaceCreateSettings);
            surfaceCreateSettings.pixelFormat = dstSurface.pixelFormat;
            surfaceCreateSettings.width = dstSurface.width; 
            surfaceCreateSettings.height = dstSurface.height; 
            surfaceCreateSettings.pMemory = dstSurface.pixelBuffer;
            dstSurface.surface = NEXUS_Surface_Create(&surfaceCreateSettings);
            if (dstSurface.surface == NULL) {
                hdiStatus = BERR_TRACE(HARDWARE_RESTRICTION);
                goto errComplete;
            }
            bDstCreated = true;
        }

        pDstSurface = &dstSurface;
    }

    /* If we're doing a FILL we don't have a source. Go ahead and call the 
       fill routine now and then get out
    */
    if (blit_mode == HDI_BLIT_MODE_FILL) {
        hdiStatus = BCMOSD_P_SurfaceFill(pDstSurface, &dstRect, colour1_p);
        goto noErrComplete;
    }

    /* Fill in our SRC rectangle */
    srcRect.x = source_p->x;
    srcRect.y = source_p->y;
    srcRect.width = source_p->width;
    srcRect.height = source_p->height;

    /* Handle source buffer */
    if (source_p->blitter_buffer_type == HDI_BLITTER_BUFFER_TYPE_SURFACE) {
        HDI_SURFACE * srcBuffer = (HDI_SURFACE *)&(source_p->blitter_buffer);

        pSrcSurface = BCMOSD_P_GetSurface(&(g_pOsd->surfaceList), srcBuffer->surface_number);
        if (pSrcSurface == NULL) {
            hdiStatus = BERR_TRACE(PARAMETER_ERROR);
            goto errComplete;
        }
    } else {
        NEXUS_SurfaceCreateSettings surfaceCreateSettings;
        HDI_BITMAP * srcBuffer = (HDI_BITMAP *)&(source_p->blitter_buffer);

        hdiStatus = BCMOSD_P_BitmapParameterCheck(srcBuffer);
        if (hdiStatus != OK) {
            hdiStatus = BERR_TRACE(hdiStatus);
            goto errComplete;
        }

        srcSurface.width = srcBuffer->width;
        srcSurface.height = srcBuffer->height;
        srcSurface.pixelFormat = pixelFormat;
        srcSurface.bytesPerPixel = bytesPerPixel;
        srcSurface.pixelBuffer = srcBuffer->bitmap;

        /* We don't need to create a temp surface if 1) we're going to use the CPU
           to do the work AND 2) we're not scaling
        */
        dataSize = srcSurface.width * srcSurface.height * bytesPerPixel;
        if ((dataSize < BCMOSD_P_M2MC_CROSSOVER) && (bScaledCopy == FALSE) && blit_mode == HDI_BLIT_MODE_COPY) {
            srcSurface.surface = NULL;
        } else {
            /* Create a temporary Nexus surface so we can use the M2Mc
               but it shouldn't matter what the pixel type is since we're just doing a copy blit
            */
            NEXUS_Surface_GetDefaultCreateSettings(&surfaceCreateSettings);
            surfaceCreateSettings.pixelFormat = srcSurface.pixelFormat;
            surfaceCreateSettings.width = srcSurface.width; 
            surfaceCreateSettings.height = srcSurface.height; 
            surfaceCreateSettings.pMemory = srcSurface.pixelBuffer;
            srcSurface.surface = NEXUS_Surface_Create(&surfaceCreateSettings);
            if (srcSurface.surface == NULL) {
                hdiStatus = BERR_TRACE(HARDWARE_RESTRICTION);
                goto errComplete;
            }
            bSrcCreated = true;
        }

        pSrcSurface = &srcSurface;
    }

    /* We've got 2 surfaces. Do the blit operation */
	if(blit_mode == HDI_BLIT_MODE_COPY){	
        if ((srcRect.width/(dstRect.width+1) >= SCALE_DOWN_MAX_HORIZONTAL) || \
            (srcRect.height/(dstRect.height+1) >= SCALE_DOWN_MAX_VERTICAL))
        {   
            NEXUS_SurfaceCreateSettings surfaceCreateSettings;

            /* Make sure dest width/height is valid */
            if ((dstRect.width <= 0) || (dstRect.height <= 0)) {
                hdiStatus = BERR_TRACE(PARAMETER_ERROR);
                goto errComplete;
            }

            /* 
             * copy src to destination is too small than what HW can handle, so do two stage scaling 
             * src to temp (scaling buffer) and then temp to destination.
             */
            NEXUS_Surface_GetDefaultCreateSettings(&surfaceCreateSettings);
            surfaceCreateSettings.width = srcRect.width/(dstRect.width+1) >= SCALE_DOWN_MAX_HORIZONTAL ? srcRect.width/SCALE_DOWN_MAX_HORIZONTAL : dstRect.width;
            surfaceCreateSettings.height = srcRect.height/(dstRect.height+1) >= SCALE_DOWN_MAX_VERTICAL ? srcRect.height/SCALE_DOWN_MAX_VERTICAL  : dstRect.height;
            surfaceCreateSettings.pixelFormat = pixelFormat;
            surfaceCreateSettings.heap = g_pOsd->hVramHeap;
            hScaleSurface = NEXUS_Surface_Create(&surfaceCreateSettings);
            if (!hScaleSurface) {
                hdiStatus = BERR_TRACE(NOT_OK);
                goto errComplete;
            }

            bScalingBufferCreated = true;

            scaleRect.x = 0;
            scaleRect.y = 0;
            scaleRect.width = surfaceCreateSettings.width;
            scaleRect.height = surfaceCreateSettings.height;
    
            scaleSurface.width = surfaceCreateSettings.width;
            scaleSurface.height = surfaceCreateSettings.height;
            scaleSurface.pixelFormat = surfaceCreateSettings.pixelFormat;
            scaleSurface.bytesPerPixel = bytesPerPixel;
            scaleSurface.surface = hScaleSurface;

            pScaleSurface = &scaleSurface;
            
            /* do first level of scaling */            
            hdiStatus = BCMOSD_P_SurfaceCopy(pScaleSurface, &scaleRect, pSrcSurface, &srcRect); 
            if (hdiStatus != OK) {
                hdiStatus = BERR_TRACE(hdiStatus);
                goto errComplete;
            }

            /* do second level of scaling */
            hdiStatus = BCMOSD_P_SurfaceCopy(pDstSurface, &dstRect, pScaleSurface, &scaleRect);             
            goto noErrComplete;            
        }
        else
        {        
    	    hdiStatus = BCMOSD_P_SurfaceCopy(pDstSurface, &dstRect, pSrcSurface, &srcRect);    	
    	}
	}else if(blit_mode == HDI_BLIT_MODE_BLEND_SRC_OVER){
		hdiStatus = BCMOSD_P_BlendSrcOver(pDstSurface, &dstRect, pSrcSurface, &srcRect);
	}


errComplete:
noErrComplete:
    if (true == bDstCreated) {
        NEXUS_Surface_Destroy(dstSurface.surface);
    }
    if (true == bSrcCreated) {
        NEXUS_Surface_Destroy(srcSurface.surface);
    }
    if (true == bScalingBufferCreated) {
        NEXUS_Surface_Destroy(hScaleSurface);
    }

    BKNI_ReleaseMutex(g_pOsd->hMutex);


    return hdiStatus;
}

/****************************************************************************
    Checks whether the parameters comply with spec restrictions and 
    customization document.
****************************************************************************/
static HDI_STATUS 
BCMOSD_P_SurfaceParameterCheck(UBYTE surface_no, OSD_FORMATS format, USHORT width, USHORT height, HDI_SURFACE_FLAGS surface_f )
{
    /* General area restrictions. We're using unsigned numbers -- no need
       to check for negative bounds
    */

    /* First, make sure the format type is a valid one */
    switch (format) {
        case RGB_565:
        case ARGB_1555:
        case ARGB_4444:
        case PALETTE:
        case ARGB_8888:
        case AYUV_8888:
        case ABGR_1555:
        case ABGR_4444:
        case ABGR_8888:
        case RGBA_5551:
        case RGBA_4444:
        case RGBA_8888:       
            break;
        default:
            return PARAMETER_ERROR;
    }

    /* Now make sure we support it.
       OSD_FORMATS is a bitmap, so we can do a bit compare against what we
       currently support
    */
    if ((format & g_pOsd->supportedFormats) == 0) {
        return HARDWARE_RESTRICTION;
    }
    /* Validate the surface flags */
    if ((surface_f != HDI_PRIMARY) && (surface_f != HDI_BACKBUFFER) && (surface_f != HDI_SECONDARY)) {
        return PARAMETER_ERROR;
    }
    /* Can't have 0 width or height */
    if (!width || !height) {
        return PARAMETER_ERROR;
    }
    
    if ((surface_f == HDI_SECONDARY) && ((width > g_pOsd->osdRect.width) || (height > g_pOsd->osdRect.height))) {
        return HARDWARE_RESTRICTION;
    }
    if ((width > g_pOsd->osdRect.width) || (height > g_pOsd->osdRect.height)) {
        return PARAMETER_ERROR;
    }
    /* Primary & Backbuffer surfaces should be full screen OSD */
    if ((surface_f == HDI_PRIMARY) || (surface_f == HDI_BACKBUFFER)) {
        if ((g_pOsd->osdRect.width != width) || (g_pOsd->osdRect.height != height)) {
            return PARAMETER_ERROR;
        }
    }

    return OK;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS 
BCMOSD_P_NdsToNexusPixel(OSD_FORMATS nds_format, NEXUS_PixelFormat *pixelFormat, ULONG *bytesPerPixel)
{
    HDI_STATUS hdiStatus = OK;

    switch (nds_format) {
        case PALETTE:
            *pixelFormat = NEXUS_PixelFormat_ePalette8;
            *bytesPerPixel = 1;
            break;
        case ARGB_8888:
            *pixelFormat = NEXUS_PixelFormat_eA8_R8_G8_B8;
            *bytesPerPixel = 4;
            break;
        case ARGB_4444:
            *pixelFormat = NEXUS_PixelFormat_eA4_R4_G4_B4;
            *bytesPerPixel = 2;
            break;
        case ARGB_1555:
            *pixelFormat = NEXUS_PixelFormat_eA1_R5_G5_B5;
            *bytesPerPixel = 2;
            break;
        case RGB_565:
            *pixelFormat = NEXUS_PixelFormat_eR5_G6_B5;
            *bytesPerPixel = 2;
            break;
        case AYUV_8888:
            *pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
            *bytesPerPixel = 4;
            break;

        case RGBA_5551:        
            *pixelFormat = NEXUS_PixelFormat_eR5_G5_B5_A1;
            *bytesPerPixel = 2;
            break;

        case RGBA_4444:
            *pixelFormat = NEXUS_PixelFormat_eR4_G4_B4_A4;
            *bytesPerPixel = 2;
            break;

        case RGBA_8888:
            *pixelFormat = NEXUS_PixelFormat_eR8_G8_B8_A8;
            *bytesPerPixel = 4;
            break;
            
        default:
            hdiStatus = NOT_OK;
    }

    return hdiStatus;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
BCMOSD_P_BitmapParameterCheck(HDI_BITMAP * bitmap)
{
    if (NULL == bitmap->bitmap) {
        return PARAMETER_ERROR;
    }
    if ((bitmap->width == 0) || (bitmap->height == 0)) {
        return PARAMETER_ERROR;
    }
    if ((bitmap->width > g_pOsd->osdRect.width) || (bitmap->height > g_pOsd->osdRect.height)) {
        return PARAMETER_ERROR;
    }
    if (bitmap->bitmap < (UBYTE *)g_pOsd->pCachedVramExAddress) {
        return PARAMETER_ERROR;
    }
    
    return OK;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
BCMOSD_P_SurfaceCopy(BCMOSD_P_Surface * dstSurface, NEXUS_Rect * dstRect, BCMOSD_P_Surface * srcSurface, NEXUS_Rect * srcRect)
{
    uint32_t dataSize;
    HDI_STATUS hdiStatus = OK;
    BOOLEAN bScaledCopy;
    BOOLEAN bClippedCopy;
    NEXUS_Rect newSrcRect, newDstRect;
    NEXUS_SurfaceMemory dstSurfaceMemory, srcSurfaceMemory;
    
    if (srcSurface->pixelFormat != dstSurface->pixelFormat) {
        /* Source and Destination must be the same pixel format */
        hdiStatus = BERR_TRACE(NOT_OK);
        goto errComplete;
    }

    if ((srcRect->x < 0) || (srcRect->y < 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((srcRect->width <= 0) || (srcRect->height <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    /* No part of the source rect can be outside source surface */
    if ((srcRect->x + srcRect->width) > srcSurface->width) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((srcRect->y + srcRect->height) > srcSurface->height) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* Make sure dest width/height is valid */
    if ((dstRect->width <= 0) || (dstRect->height <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((dstRect->x >= dstSurface->width) || (dstRect->y >= dstSurface->height)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if (((dstRect->x + dstRect->width) <= 0) || ((dstRect->y + dstRect->height) <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    
    /* Check for scale before we do clipping */
    bScaledCopy = FALSE;
    if (abs(dstRect->width - srcRect->width) > BCMOSD_P_SCALE_TOLERANCE) {
        bScaledCopy = TRUE;
    }
    if (abs(dstRect->height - srcRect->height) > BCMOSD_P_SCALE_TOLERANCE) {
        bScaledCopy = TRUE;
    }

    /* Make sure the destination rectangle is within destination surface. Clip
       if necessary.
    */
    bClippedCopy = FALSE;
    newDstRect.x = (dstRect->x<0) ? 0 : dstRect->x;
    newDstRect.y = (dstRect->y<0) ? 0 : dstRect->y;
    if (dstRect->x < 0) {
        bClippedCopy = TRUE;
        newDstRect.width = dstRect->width + dstRect->x;
    } else if ((dstRect->x + dstRect->width) > dstSurface->width) {
        bClippedCopy = TRUE;
        newDstRect.width = dstSurface->width - dstRect->x;
    } else {
        newDstRect.width = dstRect->width;
    }
    if (dstRect->y < 0) {
        bClippedCopy = TRUE;
        newDstRect.height = dstRect->height + dstRect->y;
    } else if ((dstRect->y + dstRect->height) > dstSurface->height) {
        bClippedCopy = TRUE;
        newDstRect.height = dstSurface->height - dstRect->y;
    } else {
        newDstRect.height = dstRect->height;
    }

    /* Now setup the source rectangle based on our "adjusted" destination rectangle. */
    if (dstRect->x < 0) {
        newSrcRect.x = srcRect->x - dstRect->x;
    } else {
        newSrcRect.x = srcRect->x;
    }
    if (dstRect->y < 0) {
        newSrcRect.y = srcRect->y - dstRect->y;
    } else {
        newSrcRect.y = srcRect->y;
    }

    /* We don't support clipping on a scaled copy - at least not yet. 
       Check and if both, fall back to clipping
    */
    if ((bScaledCopy == TRUE) && (bClippedCopy == TRUE)) {
        bScaledCopy = FALSE;
    }

    /* If we need to scale, the source width/height don't change. Assume this and
       then adjust if necessary. 
       If we clip, the source width/height may need to get modified to match the 
       destination. 
    */
    newSrcRect.width = srcRect->width;
    newSrcRect.height = srcRect->height;
    if (bScaledCopy == FALSE) {
        if (newDstRect.width < srcRect->width) {
            newSrcRect.width = newDstRect.width;
        }
        if (newDstRect.height < srcRect->height) {
            newSrcRect.height = newDstRect.height;
        }
    }
    
    if ((newSrcRect.width == 0) || (newSrcRect.height == 0)) {
        /* App sent an invalid set of coordinates */
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    BDBG_MSG(("BCMOSD_P_SurfaceCopy: %d(%d,%d,%d,%d) -> %d(%d,%d,%d,%d)", 
              srcSurface->surfaceNum,
              newSrcRect.x, newSrcRect.y, newSrcRect.width, newSrcRect.height,
              dstSurface->surfaceNum, 
              newDstRect.x, newDstRect.y, newDstRect.width, newDstRect.height));
        
    /* Figure out how much data needs to be moved. 720x576x4 = 1658880 bytes 
       for a full 32-bit surface 
    */
    dataSize = newDstRect.height * newDstRect.width * dstSurface->bytesPerPixel;

    /* If we don't have a Nexus surface, we need to fill in the pertinent data ourselves */
    if (dstSurface->surface == NULL) {
        dstSurfaceMemory.pitch = dstSurface->width * dstSurface->bytesPerPixel;
        dstSurfaceMemory.buffer = dstSurface->pixelBuffer;
    } else {
        NEXUS_Surface_GetMemory(dstSurface->surface, &dstSurfaceMemory);
    }

    if (srcSurface->surface == NULL) {
        srcSurfaceMemory.pitch = srcSurface->width * srcSurface->bytesPerPixel;
        srcSurfaceMemory.buffer = srcSurface->pixelBuffer;
    } else {
        NEXUS_Surface_GetMemory(srcSurface->surface, &srcSurfaceMemory);
    }

    /* Use the CPU for smaller fills. The optimum cross-over point hasn't been
       figured out yet, but we get a significant performance boost. 
    */
    if ((dataSize < BCMOSD_P_M2MC_CROSSOVER) && (bScaledCopy == FALSE)) {
        int y;
        /* The EPG is writing into the primary OSD buffer and expecting the write to 
           be synchronized with the full-frame render step (blitting our primary 
           buffer to the framebuffer). The only way to do this is to grab the mutex
           that we use whenever we attach/detach the primary surface.
           This only needs to be done when we're using the CPU for small blits/fills. 
           When we use the M2MC for larger operations, they are naturally synchronized
           because there is only one M2MC.
        */
        BKNI_AcquireMutex(g_pOsd->hListMutex);
        for (y = 0; y < newDstRect.height; y++) {
            void * srcPixel, * dstPixel;
            srcPixel = srcSurfaceMemory.buffer + (srcSurfaceMemory.pitch * (newSrcRect.y + y));
            srcPixel += (newSrcRect.x * srcSurface->bytesPerPixel);
            dstPixel = dstSurfaceMemory.buffer + (dstSurfaceMemory.pitch * (newDstRect.y + y));
            dstPixel += (newDstRect.x * dstSurface->bytesPerPixel);
            BKNI_Memcpy(dstPixel, srcPixel, (newDstRect.width * dstSurface->bytesPerPixel));
        }
        BKNI_ReleaseMutex(g_pOsd->hListMutex);
    } else {
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
        hdiStatus = BCMOSD_P_CopyRect(g_pOsd->hGfx2d, srcSurface->surface, &newSrcRect, dstSurface->surface, &newDstRect);
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);
        if (hdiStatus != OK) {
            hdiStatus = BERR_TRACE(hdiStatus);
        }
    }
    
errComplete:
    return hdiStatus;
}

/****************************************************************************
    dest_p is assumed to be valid 
****************************************************************************/
static HDI_STATUS
BCMOSD_P_SurfaceFill(BCMOSD_P_Surface * dstSurface, NEXUS_Rect * dstRect, void * colour_p)
{
    uint32_t color = 0;
    uint32_t dataSize;
    NEXUS_Rect newRect;
    HDI_STATUS hdiStatus = OK;
    NEXUS_SurfaceMemory dstSurfaceMemory;


    BDBG_MSG(("BCMOSD_P_SurfaceFill: %d(%d,%d,%d,%d)", 
                  dstSurface->surfaceNum, dstRect->x, dstRect->y, dstRect->width, dstRect->height));
    
    
    if (((dstRect->x + dstRect->width) <= 0) || ((dstRect->y + dstRect->height) <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((dstRect->x >= dstSurface->width) || (dstRect->y >= dstSurface->height)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((dstRect->width <= 0) || (dstRect->height <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* Fill now supports clipping */
    newRect.x = (dstRect->x<0)?0:dstRect->x;
    newRect.y = (dstRect->y<0)?0:dstRect->y;
    if (dstRect->x < 0) {
        newRect.width = dstRect->width + dstRect->x;
    } else if ((dstRect->x + dstRect->width) > dstSurface->width) {
        newRect.width = dstSurface->width - dstRect->x;
    } else {
        newRect.width = dstRect->width;
    }
    if (dstRect->y < 0) {
        newRect.height = dstRect->height + dstRect->y;
    } else if ((dstRect->y + dstRect->height) > dstSurface->height) {
        newRect.height = dstSurface->height - dstRect->y;
    } else {
        newRect.height = dstRect->height;
    }

    if (NEXUS_PIXEL_FORMAT_IS_PALETTE(dstSurface->pixelFormat)) {
        /* in NDS MW and new qctools : colour_p is interpreted as a pointer to palette entry 
           if destination surface has a PALETTE format */
        uint32_t palette_index = *(UBYTE *) colour_p;           
        if (palette_index >= BCMOSD_P_TWO_FIVE_SIX_COLORS) { 
            hdiStatus = BERR_TRACE(NOT_OK);
            goto errComplete;
        }
        color = palette_index;
        //BDBG_MSG(("FillIndex: %d", palette_index));
    } else {
        /* If not palette, colour_p contains a color that matches the 
           surface type. The application is taking on responsibility for
           correctly matching the byte order and endianness
        */
        switch (dstSurface->bytesPerPixel) {
            case 2:
                color = *(uint16_t*)colour_p;
                break;
            case 4:
                color = *(uint32_t*)colour_p;
                break;
            default:
                /* Should never get here */
                BKNI_Fail();
        }
        //BDBG_MSG(("FillColor[%d]: %08x", dstSurface->bytesPerPixel, color));
    }

    /* Figure out how much data needs to be moved. 720x576x4 = 1658880 bytes 
       for a full 32-bit surface 
    */
    dataSize = newRect.height * newRect.width * dstSurface->bytesPerPixel;

    /* If we don't have a Nexus surface, we need to fill in the pertinent data ourselves */
    if (dstSurface->surface == NULL) {
        dstSurfaceMemory.pitch = dstSurface->width * dstSurface->bytesPerPixel;
        dstSurfaceMemory.buffer = dstSurface->pixelBuffer;
    } else {
        NEXUS_Surface_GetMemory(dstSurface->surface, &dstSurfaceMemory);
    }

    /* Use the CPU for smaller fills. The optimum cross-over point hasn't been
       figured out yet...
    */
    if (dataSize < BCMOSD_P_M2MC_CROSSOVER) {
        int y;
        /* The EPG is writing into the primary OSD buffer and expecting the write to 
           be synchronized with the full-frame render step (blitting our primary 
           buffer to the framebuffer). The only way to do this is to grab the mutex
           that we use whenever we attach/detach the primary surface.
           This only needs to be done when we're using the CPU for small blits/fills. 
           When we use the M2MC for larger operations, they are naturally synchronized
           because there is only one M2MC.
        */
        BKNI_AcquireMutex(g_pOsd->hListMutex);
        for (y = newRect.y; y < (newRect.y + newRect.height); y++) {
            int x;
            void * pixel;
            pixel = dstSurfaceMemory.buffer + (dstSurfaceMemory.pitch * y);
            pixel += (newRect.x * dstSurface->bytesPerPixel);
            switch (dstSurface->bytesPerPixel) {
                case 1:
                    BKNI_Memset(pixel, color, (newRect.width * dstSurface->bytesPerPixel));
                    break;
                case 2: {
                    uint16_t * pixel16 = pixel;
                    for (x = 0; x < newRect.width; x++) {
                        pixel16[x] = color;
                    }
                    break;
                }
                case 4: {
                    uint32_t * pixel32 = pixel;
                    for (x = 0; x < newRect.width; x++) {
                        pixel32[x] = color;
                    }
                    break;
                }
            }
        }
        BKNI_ReleaseMutex(g_pOsd->hListMutex);
    } else {
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
        hdiStatus = BCMOSD_P_FillRect(g_pOsd->hGfx2d, dstSurface->surface, &newRect, color);
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);
        if (hdiStatus != OK) {
            hdiStatus = BERR_TRACE(hdiStatus);
            goto errComplete;
        }
    }

errComplete:
    return hdiStatus;
}

/****************************************************************************
****************************************************************************/
static HDI_STATUS
BCMOSD_P_BlendSrcOver(BCMOSD_P_Surface * dstSurface, NEXUS_Rect * dstRect, BCMOSD_P_Surface * srcSurface, NEXUS_Rect * srcRect)
{
    HDI_STATUS hdiStatus = OK;
    NEXUS_Rect newSrcRect, newDstRect;

	if(dstSurface->pixelFormat == NEXUS_PixelFormat_ePalette8){
		BDBG_WRN(("There might be color distortion so APP should not try blending for dest palette pixel"));
	}

	if((bool)BSPCFG_FEATURE_SUPPORT(EpgPreMultipliedAlpha) == FALSE){
		BDBG_WRN(("There might be color distortion so APP should use pre-multiplied alpha surface"));
		BDBG_WRN(("and HDI driver should enable BSPCFG_EpgPreMultipliedAlpha_Support in bspcfg.h."));
		BDBG_WRN(("However, if qctool and epg is not ready yet, BSPCFG_EpgPreMultipliedAlpha_Support can be disabled for a while."));
	}
    
    if (srcSurface->pixelFormat != dstSurface->pixelFormat) {
        /* Source and Destination must be the same pixel format */
        hdiStatus = BERR_TRACE(NOT_OK);
        goto errComplete;
    }

    if ((srcRect->x < 0) || (srcRect->y < 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((srcRect->width <= 0) || (srcRect->height <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    /* No part of the source rect can be outside source surface */
    if ((srcRect->x + srcRect->width) > srcSurface->width) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((srcRect->y + srcRect->height) > srcSurface->height) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* Make sure dest width/height is valid */
    if ((dstRect->width <= 0) || (dstRect->height <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if ((dstRect->x >= dstSurface->width) || (dstRect->y >= dstSurface->height)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    if (((dstRect->x + dstRect->width) <= 0) || ((dstRect->y + dstRect->height) <= 0)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }
    
    /* Make sure the destination rectangle is within destination surface. Clip
       if necessary.
    */
    newDstRect.x = (dstRect->x<0) ? 0 : dstRect->x;
    newDstRect.y = (dstRect->y<0) ? 0 : dstRect->y;
    if (dstRect->x < 0) {
        newDstRect.width = dstRect->width + dstRect->x;
    } else if ((dstRect->x + dstRect->width) > dstSurface->width) {
        newDstRect.width = dstSurface->width - dstRect->x;
    } else {
        newDstRect.width = dstRect->width;
    }
    if (dstRect->y < 0) {
        newDstRect.height = dstRect->height + dstRect->y;
    } else if ((dstRect->y + dstRect->height) > dstSurface->height) {
        newDstRect.height = dstSurface->height - dstRect->y;
    } else {
        newDstRect.height = dstRect->height;
    }

    /* Now setup the source rectangle based on our "adjusted" destination rectangle. */
    if (dstRect->x < 0) {
        newSrcRect.x = srcRect->x - dstRect->x;
    } else {
        newSrcRect.x = srcRect->x;
    }
    if (dstRect->y < 0) {
        newSrcRect.y = srcRect->y - dstRect->y;
    } else {
        newSrcRect.y = srcRect->y;
    }

    newSrcRect.width = srcRect->width;
    newSrcRect.height = srcRect->height;
    
    if ((newSrcRect.width == 0) || (newSrcRect.height == 0)) {
        /* App sent an invalid set of coordinates */
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    BDBG_MSG(("BCMOSD_P_BlendSrcOver: %d(%d,%d,%d,%d) -> %d(%d,%d,%d,%d)", 
              srcSurface->surfaceNum,
              newSrcRect.x, newSrcRect.y, newSrcRect.width, newSrcRect.height,
              dstSurface->surfaceNum, 
              newDstRect.x, newDstRect.y, newDstRect.width, newDstRect.height));
        
	BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
	BCMOSD_P_DoBlend(g_pOsd->hGfx2d, srcSurface->surface, &newSrcRect, dstSurface->surface, &newDstRect, dstSurface->surface, &newDstRect);
	BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);
	
errComplete:
    return hdiStatus;
}




