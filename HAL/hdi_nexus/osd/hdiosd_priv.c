/****************************************************************************
 *     Copyright (c) 2002-2012, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdiosd_priv.c $
 * $brcm_Revision: NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11 $
 * $brcm_Date: 2/16/12 10:27p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/osd/hdiosd_priv.c $
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11   2/16/12 10:27p ksk
 * CSP503293: Surpport Blend_Src_Over.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/10   2/13/12 6:03p ksk
 * CSP499258: BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED is used for clear
 * framebuffer.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/9   10/31/11 4:07p ksk
 * CSP468929: Blit() with src palette(AYUV) is allowed without copying it
 * to backbuffer.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8   10/18/11 6:09p ksk
 * CSP463074: Add bStillRenderCompleted to optimize Blit.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   10/18/11 5:07p ksk
 * CSP463074: bAreaBlendRequired and bSurfaceBlendRequired is false as
 * default.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   10/12/11 5:13p ksk
 * CSP463699: Check Osd optional feature.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   10/11/11 8:27p ksk
 * CSP463074: To avoid forever dead lock by event waiting.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   9/28/11 11:17p ksk
 * CSP459944: Separate backbuffer name for area and surface. As long as
 * both are not enabled, there will no memory waste.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   9/28/11 9:55p ksk
 * CSP459944: Area/Surface rendering will be controlled by pGfxConfig.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   9/27/11 5:53p ksk
 * CSP456643: Null pointer check in BCMOSD_P_RenderCallback.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/22/11 9:37p ksk
 * CSP456643: Blend Still Plane in case of OSD is disabled because Still
 * should not affected by OSD.
 * 
 * NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:44p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/2   6/16/10 10:07a cnovak
 * CSP321407: Add bpxl.h since bvdc.h was removed from bspcfg.
 * 
 * NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/1   6/14/10 5:05p cnovak
 * CSP321854: Enable blocking sync when we do the full-frame blit from
 * HDI_PRIMARY to the framebuffer. This forces the M2MC operation to
 * complete within the mutex so this step can be sync'd with CPU writes
 * to the primary surface.
 * 
 * cnovak_NDS_HDI4_M3/13   9/17/09 11:02a cnovak
 * CSP257826: BCMOSD_P_RenderSurface was not honoring the visibility flag
 * of the primary surface.
 * 
 * cnovak_NDS_HDI4_M3/12   5/15/09 8:57a cnovak
 * CSP227155: PrimarySurface is now a pointer to our surface type.
 * 
 * cnovak_NDS_HDI4_M3/11   5/13/09 11:38a cnovak
 * CSP227155: When we render the primary surface, if it's palette type, we
 * need to go through the backbuffer first. Possible problem with blend
 * equation.
 * 
 * cnovak_NDS_HDI4_M3/10   5/8/09 3:26p cnovak
 * CSP227155: Checkpoint - Surface API support.
 * 
 * cnovak_NDS_HDI4_M3/9   4/30/09 6:07p cnovak
 * CSP227155: Fix the render function to correctly handle surfaces. More
 * work to do.
 * 
 * cnovak_NDS_HDI4_M3/8   4/24/09 10:52a cnovak
 * CSP190899: Check point. OSD Surface implementation and API name change
 * for Broadcom functions.
 * 
 * cnovak_NDS_HDI4_M3/7   3/20/09 1:57p cnovak
 * CSP190899: To address performance issue, use a timer-based tick for
 * rendering the display until our Nexus vsync callback is available.
 * 
 * cnovak_NDS_HDI4_M3/6   3/18/09 2:11p cnovak
 * CSP179961: Performance improvements. Smarter cache flushing logic.
 * Remove _P_UpdatePage and _P_Refresh - no longer necessary. Our render
 * callback requests another callback when it's done -- we can't update
 * any faster than that.
 * 
 * NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   1/20/09 6:24p ksk
 * CSP204809: To be able to update page list when OSDDisplay is not
 * enabled.
 * 
 * cnovak_NDS_HDI4_M3/4   9/25/08 10:46a cnovak
 * CSP179961: Refactor. Add helper function for video hole. Update blend
 * equations.
 * 
 * cnovak_NDS_HDI4_M3/3   9/19/08 1:12p cnovak
 * CSP179961: Checkpoint. Development on-going.
 * 
 * cnovak_NDS_HDI4_M3/2   9/11/08 12:16p cnovak
 * CSP179961: Working on Surface support. Some refactoring.
 * 
 * cnovak_NDS_HDI4_M3/1   9/10/08 1:45p cnovak
 * CSP179961: Move private functions out of main driver module.
 * 
 ***************************************************************************/

/* HDI headers */
#include "type.h"
#include "hditype.h"
#include "hdiosd.h"
#include "hdievent.h"

/* Magnum headers */
#include "bstd.h"
#include "bkni.h"
#include "bkni_multi.h"
#include "blst_squeue.h"
#include "bpxl.h"

/* Nexus headers */
#include "nexus_core_utils.h"
#include "nexus_base.h"
#include "nexus_graphics2d.h"

/* HDI driver (local) headers */
#include "ntimer.h"
#include "bspcfg.h"
#include "hdiosd_priv.h"

BDBG_MODULE(hdiosd_priv);

/****************************************************************************
    Macro and Constant Definitions
****************************************************************************/
static BKNI_EventHandle hBlitterEvent;
static BKNI_MutexHandle hCheckPointMutex;


/****************************************************************************
****************************************************************************/
BCMOSD_P_Surface *
BCMOSD_P_GetSurface(BCMOSD_P_SurfaceList *surfaceList, UBYTE surface_no)
{
    BCMOSD_P_Surface *pSurface;
        
    /* This also handles the case when our list is empty */    
    pSurface = BLST_S_FIRST(surfaceList);
    while (pSurface != NULL) {
        if (pSurface->surfaceNum == surface_no) {
            /* Found it */
            break;
        }
        pSurface = BLST_S_NEXT(pSurface, link);
    }
    
    return pSurface;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMOSD_P_SetBlockingSync(NEXUS_Graphics2DHandle hGfx2d, bool bBlockedSync)
{
    /* Feature deprecated in latest Nexus, so stubbing it off */
#if 0    
    NEXUS_Graphics2DSettings graphics2dSettings;
    NEXUS_Graphics2D_GetSettings(hGfx2d, &graphics2dSettings);

    graphics2dSettings.blockedSync = bBlockedSync;

    NEXUS_Graphics2D_SetSettings(hGfx2d, &graphics2dSettings);
#endif    
    return OK;
}

/****************************************************************************
    Allocate the palette table based on the rules in the HDI spec:
    - If either page has NO 256 color area, allow up to 15 4/16 color areas
    - If no other areas are present, allow 1 256 color area and 1 additional
      4/16 color area at y = 0. 
****************************************************************************/
HDI_STATUS
BCMOSD_P_AllocatePalette(BCMOSD_P_PaletteData *pPalette, COLOUR_DEPTH num_colours)
{
    HDI_STATUS hdiStatus = OK;

    BDBG_ASSERT(pPalette);

    /* Restrictions for advanced (256 color) driver - 
    */
    switch (num_colours) {
        case FOUR_COLOURS:
        case SIXTEEN_COLOURS:
            if (pPalette->numAreasUsed >= HDI_MAX_AREAS_PER_PAGE) {
                hdiStatus = BERR_TRACE(PARAMETER_ERROR);
                break;
            }
            if ((pPalette->bPalette256Used) && (pPalette->numAreasUsed > 1)) {
                hdiStatus = BERR_TRACE(PARAMETER_ERROR);
                break;
            }
            pPalette->numAreasUsed++;
            break;
        case TWO_FIVE_SIX_COLOURS:
            if (pPalette->bPalette256Used) {
                hdiStatus = BERR_TRACE(PARAMETER_ERROR);
                break;
            }
            if (pPalette->numAreasUsed > 1) {
                /* There's already 1 or more 4/16 color surfaces created */
                hdiStatus = BERR_TRACE(PARAMETER_ERROR);
                break;
            }
            pPalette->bPalette256Used = true;
            break;
        default:
            /* Invalid color value */
            hdiStatus = BERR_TRACE(PARAMETER_ERROR);
            break;
    }


    return hdiStatus;
}

/****************************************************************************
    Free the allocate palette table
****************************************************************************/
HDI_STATUS
BCMOSD_P_FreePalette(BCMOSD_P_PaletteData *pPalette, COLOUR_DEPTH num_colours)
{
    BDBG_ASSERT(pPalette);
    
    switch(num_colours) {
        case FOUR_COLOURS:
        case SIXTEEN_COLOURS:
            pPalette->numAreasUsed--;
            break;
        case TWO_FIVE_SIX_COLOURS:
            pPalette->bPalette256Used = FALSE;
            break;
        default:
            break;
    }
    
    return OK;
}

/****************************************************************************
    Per HDI spec, validate the coordinate space for an OSD area based on 
    color depth
****************************************************************************/
HDI_STATUS 
BCMOSD_P_ValidateOsdArea(NEXUS_Rect *areaRect, NEXUS_Rect *osdRect, COLOUR_DEPTH num_colours )
{
    //BDBG_MSG(("BCMOSD_P_ValidateOsdArea"));    

    /* General area restrictions. We're using unsigned numbers -- no need
       to check for negative bounds
    */
    if ((areaRect->x >= osdRect->width) || (areaRect->y >= osdRect->height)) {
        return PARAMETER_ERROR;
    }
    if (((areaRect->x + areaRect->width) > osdRect->width) || ((areaRect->y + areaRect->height) > osdRect->height)) {
        return PARAMETER_ERROR;
    }

    /* Color-specific restrictions */
    switch(num_colours) {
        case SIXTEEN_COLOURS:
            if (((areaRect->width>=2) && (areaRect->width<=720)) && (!(areaRect->width%2))){
                if ((areaRect->x<=osdRect->width-2) && ((areaRect->y>=4) && (areaRect->y<=osdRect->height-2)) && ((areaRect->height>=20) && (!(areaRect->height % 2))))
                    return OK;
                else if ((areaRect->x<=osdRect->width-2) && ((!areaRect->y) && (areaRect->height == 2)))
                    return OK;
            }
            break;
        case TWO_FIVE_SIX_COLOURS:
            if (((areaRect->width>=2) && (areaRect->width<=720)) && (!(areaRect->width%2))){
                if ((areaRect->x<=osdRect->width-2) && ((areaRect->y>=4) && (areaRect->y<=osdRect->height-2)) && (!(areaRect->height % 2)))
                    return OK;
            }
            break;

        case FOUR_COLOURS:
            if (((areaRect->width>=4) && (areaRect->width<=720)) && (!(areaRect->width %4))){
                if ((areaRect->x<=osdRect->width-4) && ((areaRect->y>=4) && (areaRect->y<=osdRect->height-2)) && ((areaRect->height>=20) && (!(areaRect->height % 2))))
                    return OK;
                else if ((areaRect->x<=osdRect->width-4) && ((!areaRect->y) && (areaRect->height == 2)))
                    return OK;
            }
        default:
            break;
    }

    return PARAMETER_ERROR;
}

/****************************************************************************
    Determine which OSD page the x/y pair is on
****************************************************************************/
HDI_STATUS
BCMOSD_P_GetPageNum(USHORT * x, USHORT * y, OSD_PAGES * page)
{
    USHORT x_off = *x;
    USHORT y_off = *y;

    /* Determine the osd page */
    if ((x_off >= BG_PAGE_X_ADDRESS) && (y_off >= BG_PAGE_Y_ADDRESS)) {
        *x = x_off - BG_PAGE_X_ADDRESS;
        *y = y_off - BG_PAGE_Y_ADDRESS;
        *page = OSD_PAGE_1;
    } else if ((x_off < BG_PAGE_X_ADDRESS) && (y_off < BG_PAGE_Y_ADDRESS)) {
        *page = OSD_PAGE_0;
    } else {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    return OK;
}

/****************************************************************************
    Check for overlap amongst the OSD areas on this page
****************************************************************************/
HDI_STATUS
BCMOSD_P_CheckOverlap(BCMOSD_P_AreaList *areaList, NEXUS_Rect *rect, OSD_PAGES page)
{
    BCMOSD_P_Area *pArea;
    USHORT lx1, lx2, ly1, ly2, rx1, rx2, ry1, ry2;

    //BDBG_MSG(("BCMOSD_P_CheckOverlap"));    

    lx2 = rect->x;
    ly2 = rect->y;
    rx2 = lx2 + rect->width - 1;
    ry2 = ly2 + rect->height - 1;
    
    pArea = BLST_S_FIRST(areaList);
    while (pArea != NULL) {
        if (pArea->page != page) {
            pArea = BLST_S_NEXT(pArea, link);
            continue;
        }
        lx1 = pArea->rect.x;
        ly1 = pArea->rect.y;
        rx1 = lx1 + pArea->rect.width - 1;
        ry1 = ly1 + pArea->rect.height - 1;

        if (ly1 <= ly2) {
            if (ly2 <= ry1) {
                return BERR_TRACE(PARAMETER_ERROR);
            }
        } else if (ly1 <= ry2) {
            return BERR_TRACE(PARAMETER_ERROR);
        }

        pArea = BLST_S_NEXT(pArea, link);
    }

    return OK;
}

/****************************************************************************
    Determine whether or not a device exists in the list
****************************************************************************/
HDI_STATUS
BCMOSD_P_IsValidArea(BCMOSD_P_AreaList *areaList, TAG tag)
{
    BCMOSD_P_Area *pArea;
        
    if (tag == NULL) {
        return NOT_OK;
    }
    
    /* This also handles the case when our list is empty */    
    pArea = BLST_S_FIRST(areaList);
    while (pArea != NULL) {
        if (pArea == tag) {
            /* Found it */
            return OK;
        }
        pArea = BLST_S_NEXT(pArea, link);
    }
    
    /* If we got here, we've reached the end of our list w/o finding the area */
    return NOT_OK;
}

/****************************************************************************
    balgraphic_surface_copy_buffer - Copy a buffer of pixels into our surface

    Would it be faster to create a temporary surface and use the M2M ?
****************************************************************************/
HDI_STATUS 
BCMOSD_P_CopyPixelBuffer(BCMOSD_P_Area * area, int x, int y, int pixels, void * ptr, bool write)
{
    uint8_t *srcMem, *dstMem;
    uint8_t mask;
    uint32_t leading_pixels=0, trailing_pixels=0;
    uint32_t pixel_to_byte_shift, bit_per_pixel_shift;
    uint32_t w;
    uint32_t byte_offset;
    uint8_t * pStart;
    NEXUS_SurfaceCreateSettings createSettings;
    NEXUS_SurfaceMemory surfaceMemory;

    NEXUS_Surface_GetCreateSettings(area->surface, &createSettings);
    NEXUS_Surface_GetMemory(area->surface, &surfaceMemory);

    switch(createSettings.pixelFormat) {
        case NEXUS_PixelFormat_ePalette2:
            pixel_to_byte_shift = 2;
            bit_per_pixel_shift = 1;
            break;
        case NEXUS_PixelFormat_ePalette4:
            pixel_to_byte_shift = 1;
            bit_per_pixel_shift = 2;
            break;
        case NEXUS_PixelFormat_ePalette8:
            pixel_to_byte_shift = 0;
            bit_per_pixel_shift = 3;
            break;
        default:
            return BERR_TRACE(NOT_OK);
            break;
    }

    byte_offset = (x >> pixel_to_byte_shift);

    /* Set up src and dest mem address */
    if (write) {
        dstMem = (surfaceMemory.buffer) + y * surfaceMemory.pitch + (x >> pixel_to_byte_shift);
        srcMem = ptr;
        pStart = dstMem;
    } else {
        srcMem = (surfaceMemory.buffer) + y * surfaceMemory.pitch + (x >> pixel_to_byte_shift);
        dstMem = ptr;
        pStart = srcMem;
    }

    w = area->rect.width - x;
    if (w > pixels) {
        w = pixels;
    }

    if (pixel_to_byte_shift) {
        int pixels_per_byte = (1 << pixel_to_byte_shift);

        /* Check for leading byte */
        leading_pixels = pixels_per_byte - (x % pixels_per_byte);
        trailing_pixels = (x + w) % pixels_per_byte;

        if (leading_pixels == pixels_per_byte) {
            leading_pixels = 0;
        }
        if (trailing_pixels == pixels_per_byte) {
            trailing_pixels = 0;
        }

        if (leading_pixels) {
            mask = 0xff;
            mask <<= (leading_pixels << bit_per_pixel_shift);
            /* Leading pixels need to be zero'd out if reading */
            if (!write) {
                *dstMem = 0;
            }
            *dstMem = ((*dstMem) & mask) | ((*srcMem) & (~mask));
            srcMem++;
            dstMem++;
            w -= leading_pixels;
        }
        w >>= pixel_to_byte_shift;
    }

    /* Copy middle bytes */
    BKNI_Memcpy(dstMem, srcMem, w);

    if (trailing_pixels) {
        dstMem += w;
        srcMem += w;
        /* Check for the tailing byte */
        mask = 0xff;
        mask >>= (trailing_pixels << bit_per_pixel_shift);
        /* Trailing pixels need to be zero'd out if reading */
        if (!write) {
            *dstMem = 0;
        }
        *dstMem = ((*dstMem) & mask) | ((*srcMem) & (~mask));
    }

    if (write) {
        dstMem = (surfaceMemory.buffer) + (y * surfaceMemory.pitch) + (x >> pixel_to_byte_shift);
        NEXUS_FlushCache(dstMem, (pixels >> pixel_to_byte_shift));
    }

    return OK;
}

/****************************************************************************
    Copy a rectangle from source to destination
****************************************************************************/
HDI_STATUS
BCMOSD_P_CopyRect(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle src, 
    NEXUS_Rect *srcRect, NEXUS_SurfaceHandle dst, NEXUS_Rect *dstRect)
{
    NEXUS_Error rc;

    rc = NEXUS_Graphics2D_FastBlit(hGfx2d, 
        dst, 
        dstRect, 
        src, 
        srcRect, 
        NEXUS_BlitColorOp_eCopySource, 
        NEXUS_BlitAlphaOp_eCopySource, 
        BCMOSD_P_BACKGROUND_COLOR);
    if (rc) {
        rc = BERR_TRACE(rc);
        return NOT_OK;
    }

    BCMOSD_P_Checkpoint(hGfx2d); 
    
    return OK;
}

/****************************************************************************
    Fill a portion of the area with the supplied color
****************************************************************************/
HDI_STATUS
BCMOSD_P_FillRect(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle surface, NEXUS_Rect * pRect, uint32_t color)
{
    NEXUS_Graphics2DFillSettings fillSettings;
    
    BDBG_ASSERT(hGfx2d);

    NEXUS_Graphics2D_GetDefaultFillSettings(&fillSettings);
    fillSettings.surface = surface;
    fillSettings.color = color;
    if (pRect) {
        fillSettings.rect = *pRect;
    }
    fillSettings.colorOp = NEXUS_FillOp_eCopy;
    fillSettings.alphaOp = NEXUS_FillOp_eCopy;
    NEXUS_Graphics2D_Fill(hGfx2d, &fillSettings);
    BCMOSD_P_Checkpoint(hGfx2d);

    return OK;
}

/****************************************************************************
****************************************************************************/
void
BCMOSD_P_PrintPixels(NEXUS_SurfaceHandle surface, int16_t x, int16_t y, uint16_t width, uint16_t height)
{
    int count = 0;
    int x_start = x;
    int y_start = y;
    NEXUS_Pixel *pixel;
    NEXUS_SurfaceMemory surfaceMemory;
    NEXUS_SurfaceCreateSettings createSettings;

    BSTD_UNUSED(BCMOSD_P_PrintPixels);

    NEXUS_Surface_GetCreateSettings(surface, &createSettings);
    NEXUS_Surface_GetMemory(surface, &surfaceMemory);

    while (y++ < (y_start + height)) {
        x = x_start;
        pixel = (NEXUS_Pixel *)((uint8_t *)surfaceMemory.buffer + (y * surfaceMemory.pitch));
        while (x++ < (x_start + width)) {
            BKNI_Printf("%08x ", pixel[x]);
            if ((++count % 8) == 0) {
                BKNI_Printf("\n");
            }
        }
    }
    if (count % 8) {
        BKNI_Printf("\n");
    }
}

/****************************************************************************
****************************************************************************/
void
BCMOSD_P_PrintRect(NEXUS_Rect * rect)
{
    BSTD_UNUSED(BCMOSD_P_PrintRect);
    if (rect == NULL) {
        return;
    }
    BDBG_ERR(("x=%d y=%d w=%d h=%d", rect->x, rect->y, rect->width, rect->height));
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMOSD_P_SetPaletteColor(NEXUS_SurfaceHandle surface, OSDYUVCOLOUR *palette_p, unsigned element)
{
    NEXUS_SurfaceMemory surfaceMemory; 

    NEXUS_Surface_GetMemory(surface, &surfaceMemory);
    if (element >= surfaceMemory.numPaletteEntries) {
        return BERR_TRACE(NOT_OK);
    }
    surfaceMemory.palette[element] =
		BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, palette_p->transp, palette_p->y, palette_p->u, palette_p->v);
    NEXUS_FlushCache(surfaceMemory.palette, sizeof(NEXUS_Pixel) * surfaceMemory.numPaletteEntries);
    
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS 
BCMOSD_P_SetPalette(NEXUS_SurfaceHandle surface, OSDYUVCOLOUR *palette_p)
{
    int i;
    NEXUS_SurfaceMemory surfaceMemory; 

    NEXUS_Surface_GetMemory(surface, &surfaceMemory);
    for (i = 0; i < surfaceMemory.numPaletteEntries; i++) {
        surfaceMemory.palette[i] =
			BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, palette_p->transp, palette_p->y, palette_p->u, palette_p->v);
        palette_p++;
    }

    NEXUS_FlushCache(surfaceMemory.palette, sizeof(NEXUS_Pixel) * surfaceMemory.numPaletteEntries);
    
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMOSD_P_UpdateVideoWindow(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle src, 
            NEXUS_SurfaceHandle out, NEXUS_Rect * rect, NEXUS_Pixel color)
{
    NEXUS_Error rc;
    NEXUS_Graphics2DBlitSettings blitSettings;

    /* This is video alpha */
    NEXUS_Graphics2D_GetDefaultBlitSettings(&blitSettings);
    blitSettings.source.surface = src;
    blitSettings.source.rect = *rect;
    blitSettings.output.surface = out;
    blitSettings.output.rect = *rect;
    blitSettings.constantColor = color;
    
    blitSettings.alphaOp = NEXUS_BlitAlphaOp_eUseBlendEquation;
    blitSettings.alphaBlend.a = NEXUS_BlendFactor_eConstantAlpha;
    blitSettings.alphaBlend.b = NEXUS_BlendFactor_eOne;
    
    blitSettings.colorOp = NEXUS_BlitColorOp_eUseBlendEquation;
	blitSettings.colorBlend.a = NEXUS_BlendFactor_eConstantAlpha;
	blitSettings.colorBlend.b = NEXUS_BlendFactor_eSourceColor;
    
    rc = NEXUS_Graphics2D_Blit(hGfx2d, &blitSettings);
    if (rc) { 
        rc = BERR_TRACE(rc);
        return NOT_OK;
    }

    BCMOSD_P_Checkpoint(hGfx2d);
    
    return OK;
}

/****************************************************************************
****************************************************************************/
void 
BCMOSD_P_CheckpointCallback(void *context, int param)
{
    BCMOSD_P_Context *pContext = (BCMOSD_P_Context *)context;

    BDBG_ASSERT(pContext);
    BSTD_UNUSED(param);

    BKNI_SetEvent(hBlitterEvent);
}

void 
BCMOSD_P_Checkpoint(NEXUS_Graphics2DHandle hGfx2d)
{
    int rc;

    BKNI_AcquireMutex(hCheckPointMutex);

    BDBG_ASSERT(hGfx2d);

    rc = NEXUS_Graphics2D_Checkpoint(hGfx2d, NULL);
    if (rc == NEXUS_GRAPHICS2D_QUEUED) {
#define CHECKPOINT_TIMEOUT 1000
		/*To avoid deadlock forever, added timeout. If it happened, need to debug the root cause.*/
        if(BERR_TIMEOUT == BKNI_WaitForEvent(hBlitterEvent, CHECKPOINT_TIMEOUT)){
			BDBG_ERR(("TimeOut from BCMOSD_P_Checkpoint"));
        }
    }

    BKNI_ReleaseMutex(hCheckPointMutex);
}

void 
BCMOSD_P_CheckpointInit(void *context)
{
    BCMOSD_P_Context *pContext = (BCMOSD_P_Context *)context;
    NEXUS_Graphics2DSettings graphics2DSettings;

    BKNI_CreateMutex(&hCheckPointMutex);
    BKNI_CreateEvent(&hBlitterEvent);
    NEXUS_Graphics2D_GetSettings(pContext->hGfx2d, &graphics2DSettings);

    graphics2DSettings.checkpointCallback.callback = BCMOSD_P_CheckpointCallback;
    graphics2DSettings.checkpointCallback.context = context;

    graphics2DSettings.blockedSync = false;
    graphics2DSettings.completionTimeout = 0;
    graphics2DSettings.pollingCheckpoint = false; 
    NEXUS_Graphics2D_SetSettings(pContext->hGfx2d, &graphics2DSettings);
}


/****************************************************************************
****************************************************************************/
void
BCMOSD_P_DoBlend(NEXUS_Graphics2DHandle hGfx2d, NEXUS_SurfaceHandle hSource, NEXUS_Rect *srcRect, 
							NEXUS_SurfaceHandle hDest, NEXUS_Rect *destRect,
							NEXUS_SurfaceHandle hOutput, NEXUS_Rect *outputRect)
{
    NEXUS_Error rc;
    NEXUS_Graphics2DBlitSettings blitSettings;
	NEXUS_SurfaceCreateSettings surfaceCreateSettings;

    NEXUS_Graphics2D_GetDefaultBlitSettings(&blitSettings);

	/*
		Src: Alpha multiply for Src will be decided by BSPCFG_EpgPreMultipliedAlpha_Support.
		Dst: Alpha will not be multiplied so need to make Dst Surface as alpha multiplied surface before blend.
		Out: Output surface will be alpha multiplied surface.
	*/

    blitSettings.source.surface = hSource;
	if(srcRect){
		blitSettings.source.rect = *srcRect;
	}
    blitSettings.dest.surface = hDest;
	if(destRect){
		blitSettings.dest.rect = *destRect;
	}
    blitSettings.output.surface = hOutput;
	if(outputRect){
		blitSettings.output.rect = *outputRect;
	}
	if(hDest){
	    blitSettings.alphaOp = NEXUS_BlitAlphaOp_eUseBlendEquation;
	    blitSettings.alphaBlend.a = NEXUS_BlendFactor_eOne;
	    blitSettings.alphaBlend.b = NEXUS_BlendFactor_eSourceAlpha;
	    blitSettings.alphaBlend.subtract_cd = false;
	    blitSettings.alphaBlend.c = NEXUS_BlendFactor_eInverseSourceAlpha;
	    blitSettings.alphaBlend.d = NEXUS_BlendFactor_eDestinationAlpha;
	    blitSettings.alphaBlend.subtract_e = false;
	    blitSettings.alphaBlend.e = NEXUS_BlendFactor_eZero;

	    blitSettings.colorOp = NEXUS_BlitColorOp_eUseBlendEquation;
	    blitSettings.colorBlend.a = NEXUS_BlendFactor_eSourceColor;
		if((bool)BSPCFG_FEATURE_SUPPORT(EpgPreMultipliedAlpha) == TRUE){
			blitSettings.colorBlend.b = NEXUS_BlendFactor_eOne;
		}else{
			blitSettings.colorBlend.b = NEXUS_BlendFactor_eSourceAlpha;
		}
	    blitSettings.colorBlend.subtract_cd = false;
	    blitSettings.colorBlend.c = NEXUS_BlendFactor_eInverseSourceAlpha;
	    blitSettings.colorBlend.d = NEXUS_BlendFactor_eDestinationColor;
	    blitSettings.colorBlend.subtract_e = false;
	    blitSettings.colorBlend.e = NEXUS_BlendFactor_eZero;
	}

	NEXUS_Surface_GetCreateSettings(hSource,&surfaceCreateSettings);
	if(surfaceCreateSettings.pixelFormat == NEXUS_PixelFormat_ePalette8){
		blitSettings.horizontalFilter = NEXUS_Graphics2DFilterCoeffs_ePointSample;
		blitSettings.verticalFilter = NEXUS_Graphics2DFilterCoeffs_ePointSample;
	}else{
		blitSettings.horizontalFilter = NEXUS_Graphics2DFilterCoeffs_eAnisotropic;
		blitSettings.verticalFilter = NEXUS_Graphics2DFilterCoeffs_eAnisotropic;
	}
    
    rc = NEXUS_Graphics2D_Blit(hGfx2d, &blitSettings);
    if (rc) {rc = BERR_TRACE(rc);}
    BCMOSD_P_Checkpoint(hGfx2d);
}

/****************************************************************************
****************************************************************************/
static void
BCMOSD_P_RenderSurface(BCMOSD_P_Context * pContext)
{
    NEXUS_SurfaceHandle hPrimarySurface;
    
    /* Based on the current implementation of the BOB EPG, pointers to the 
       cached pixel buffer are directly accessed by the app, but we don't 
       know when they are finished with an update. Because of this, we need to 
       flush the entire pixel buffer on each update
    */

    /* If we have a Z list, we need to blend the dirty rectangles here... */

    BKNI_AcquireMutex(pContext->hListMutex);
    /* PrimarySurface pointer was already checked, but we didn't lock the list 
       until just now so check it again.
    */
    if (pContext->pPrimarySurface == NULL) {
        goto errComplete;
    }

	pContext->bStillRenderCompleted = TRUE;
    hPrimarySurface = pContext->pPrimarySurface->surface;
    
    if (pContext->pPrimarySurface->bIsVisible == false) {
		BCMOSD_P_FillRect(pContext->hGfx2d, pContext->hFramebuffer, NULL, BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED);
		BCMOSD_P_DoBlend(pContext->hGfx2d, pContext->hFramebuffer, NULL, pContext->hStillplane, NULL, pContext->hFramebuffer, NULL);
    } else {
		/* For speed, we want to post this M2MC transaction and keep going. 
		Unfortunately, the EPG is writing into the primary OSD buffer and 
		expecting no display artifiacts. The only way we can do that is to 
		make sure this render step completes within our mutex, and to block with
		the same mutex when we use the CPU to do small copies/fills. 
		*/
		BCMOSD_P_SetBlockingSync(pContext->hGfx2d, true);   
		BCMOSD_P_DoBlend(pContext->hGfx2d, hPrimarySurface, NULL, pContext->hStillplane, NULL, pContext->hFramebuffer, NULL);
		BCMOSD_P_SetBlockingSync(pContext->hGfx2d, false);   
    }
	
errComplete:
    BKNI_ReleaseMutex(pContext->hListMutex);

}

/****************************************************************************
****************************************************************************/
static void
BCMOSD_P_RenderArea(BCMOSD_P_Context * pContext)
{
    bool bBlendRequired = false;
    NEXUS_Rect srcRect;
    BCMOSD_P_Area *pArea;

    /* Go through all modified surfaces on the active OSD page and blit 
       them into the framebuffer. Don't let the list change while we're doing 
       an update 
    */
    BKNI_AcquireMutex(pContext->hListMutex);

/* Clashes with Checkpoint. So, commenting it.  */
#if 0    
    /* Request a callback when our non-blocking blits/fills are done */
    NEXUS_Graphics2D_Checkpoint(pContext->hGfx2d, &pContext->checkpointCallback);
#endif

    pArea = BLST_S_FIRST(&pContext->areaList);
    while (pArea != NULL) {
        if ((pArea->page != pContext->activePage)||(!BSPCFG_FEATURE_SUPPORT(HDIOSDRetrieveScanlinePointer) && !pArea->bIsModified)) 
		{
            pArea = BLST_S_NEXT(pArea, link);
            continue;
        }
        
        /* We're updating something in the backbuffer. Need to re-blend w/ the stillplane */
        bBlendRequired = true;
		pContext->bStillRenderCompleted = TRUE;

        srcRect.x = 0;
        srcRect.y = 0;
        srcRect.width = pArea->rect.width;
        srcRect.height = pArea->rect.height;

        /* Clear the dirty flag BEFORE we blit the contents into the back buffer.
           If we do it after, we give the app a race condition to update the area 
           where we might miss the flag
        */
        pArea->bIsModified = FALSE;

        /* If the area is visible, blit its contents into the framebuffer.
           If the area is not visible, clear the area
        */
        if (pArea->bIsVisible) {
            BCMOSD_P_CopyRect(pContext->hGfx2d, pArea->surface, &srcRect, pContext->hBackbufferArea, &pArea->rect);
        } else {
            BCMOSD_P_FillRect(pContext->hGfx2d, pContext->hBackbufferArea, &pArea->rect, BCMOSD_P_BACKGROUND_COLOR);
        }

        pArea = BLST_S_NEXT(pArea, link);
    }

    /* We're done w/ the area list. Unlock the interface */
    BKNI_ReleaseMutex(pContext->hListMutex);

    if (bBlendRequired) {
        BCMOSD_P_DoBlend(pContext->hGfx2d, pContext->hBackbufferArea, NULL, pContext->hStillplane, NULL, pContext->hFramebuffer, NULL);
    }

}

#define BCMOSD_P_OSD_RENDER_TICK    (33) /* ms */

/****************************************************************************
****************************************************************************/
static void
BCMOSD_P_RenderCallback(void *context, int param)
{
    BCMOSD_P_Context * pContext = (BCMOSD_P_Context *)context;

    /*BDBG_ERR(("FramebufferCallback"));*/
        
    if (pContext == NULL) {
        return;
    }

    /* Schedule the next callback before we render the surface. The callback
       rate should be independent of time required to render into our framebuffer 
    */
    NTIMER_ScheduleTimer(BCMOSD_P_OSD_RENDER_TICK, BCMOSD_P_RenderCallback, pContext, 0);

	BKNI_AcquireMutex(pContext->hMutex);

    if((bool)BSPCFG_FEATURE_SUPPORT(Surface) == TRUE) {
       BCMOSD_P_RenderSurface(pContext);
    }
	if((bool)BSPCFG_FEATURE_SUPPORT(Area) == TRUE){
        BCMOSD_P_RenderArea(pContext);
    }
	/*Need to show Still picture*/
	if((pContext->bStillRenderCompleted == FALSE) && (pContext->hFramebuffer && pContext->hStillplane))
	{
		if(((bool)BSPCFG_FEATURE_SUPPORT(Area) == TRUE) && pContext->hBackbufferArea){
			BCMOSD_P_DoBlend(pContext->hGfx2d, pContext->hBackbufferArea, NULL, pContext->hStillplane, NULL, pContext->hFramebuffer, NULL);
			pContext->bStillRenderCompleted = TRUE;
		}else if((bool)BSPCFG_FEATURE_SUPPORT(Surface) == TRUE){
			BCMOSD_P_FillRect(pContext->hGfx2d, pContext->hFramebuffer, NULL, BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED);
			BCMOSD_P_DoBlend(pContext->hGfx2d, pContext->hFramebuffer, NULL, pContext->hStillplane, NULL, pContext->hFramebuffer, NULL);
			pContext->bStillRenderCompleted = TRUE;
		}else{
			BDBG_ERR(("Please check why you meet this case"));
		}	
	}
	BKNI_ReleaseMutex(pContext->hMutex);
}

/****************************************************************************
    Nexus callback after framebuffer has been attached
****************************************************************************/
void
BCMOSD_P_FramebufferCallback(void *context, int param)
{
    static bool bTimerInit = false;
    BCMOSD_P_Context * pContext = (BCMOSD_P_Context *)context;

    BDBG_ASSERT(pContext);
    
    /* As a temporary work-around for our current refresh issue, use 
       a timer callback to refresh the OSD. We won't be in phase with 
       the vsync, but this doesn't seem to be an issue with the Area API, 
       plus we weren't necessarily in phase to begin with.
       
       Work is being done on a Nexus callback that gives will put us in 
       phase w/ vsync from the VEC. Once that work is done, we'll migrate
       this code.
    */
    if (bTimerInit == false) {
        NTIMER_ScheduleTimer(BCMOSD_P_OSD_RENDER_TICK, BCMOSD_P_RenderCallback, pContext, 0);
        bTimerInit = true;
    }
}
