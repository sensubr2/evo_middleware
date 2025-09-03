/****************************************************************************
 *     Copyright (c) 2002-2012, Broadcom Corporation
 *     All Rights Reserved
 *     Confidential Property of Broadcom Corporation
 *
 *  THIS SOFTWARE MAY ONLY BE USED SUBJECT TO AN EXECUTED SOFTWARE LICENSE
 *  AGREEMENT  BETWEEN THE USER AND BROADCOM.  YOU HAVE NO RIGHT TO USE OR
 *  EXPLOIT THIS MATERIAL EXCEPT SUBJECT TO THE TERMS OF SUCH AN AGREEMENT.
 *
 * $brcm_Workfile: hdiosd.c $
 * $brcm_Revision: 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11 $
 * $brcm_Date: 6/14/12 8:09p $
 *
 * Module Description:
 *
 * Revision History:
 *
 * $brcm_Log: /HDI/Hdi_4/osd/hdiosd.c $
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/11   6/14/12 8:09p ksk
 * CSP539158: BCMOSD_VideoWindow_SetWindow should update still plane.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/10   2/16/12 10:27p ksk
 * CSP503293: Use alph_mutiplied_black color for stillplan and frambuffer
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/9   2/13/12 6:03p ksk
 * CSP499258: BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED is used for framebuffer
 * clear.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/8   10/31/11 4:07p ksk
 * CSP468929: Blit() with src palette(AYUV) is allowed without copying it
 * to backbuffer.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/7   10/18/11 6:08p ksk
 * CSP463074: Add bStillRenderCompleted to optimize Blit.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/6   10/17/11 5:49p ksk
 * CSP463699: Surface heap will be assigned in nexus.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/5   10/15/11 1:18a ksk
 * CSP463699: Moved backbuffer stillplane from general heap to Gfx heap
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/4   10/12/11 5:13p ksk
 * CSP463699: Check Osd optional feature.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/3   10/10/11 8:17p ksk
 * CSP462945: Redefined BSPCFG_DecoderConfig
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/2   9/28/11 11:16p ksk
 * CSP459944: Separate backbuffer name for area and surface. As long as
 * both are not enabled, there will no memory waste.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/97358_NDS_HDI4_M3.1_Int/ksk_97358_NDS_HDI4_M3.1/1   9/28/11 9:55p ksk
 * CSP459944: Enabling Area OSD
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/sureshkn_97358_NDS_HDI4_M3.1/1   8/18/11 6:43p sureshkn
 * CSP447275: Port Nexus based HDI4 for 7358
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/NDS_HDI4_M3.1_Int/ksk_NDS_HDI4_M3.1/1   12/15/10 8:35p ksk
 * CSP373514: Adding Hdmi support
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/cnovak_NDS_HDI4_M3.1/1   6/16/10 10:06a cnovak
 * CSP324984: Add bpxl.h since bvdc.h was removed from bspcfg.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/28   12/2/09 3:16p cnovak
 * CSP272934: When closing the video window, must use the still plane rect
 * and not the video window rect.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/27   11/10/09 11:16a cnovak
 * CSP270301: Since we support the OSD Surface API, all Area APIs should
 * return FEATURE_NOT_SUPPORTED. The exception right now is
 * HDIOSDDisplay(), which must return OK otherwise the TestTool will not
 * work.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/26   10/22/09 4:36p cnovak
 * CSP265953: Add BCMOSD_SetOperatingMode to tell the gfx driver about the
 * system mode.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/25   7/30/09 5:42p cnovak
 * CSP240064: Fill framebuffer with ARGB black instead of AYUV black.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_local/1   7/10/09 5:08a ksk
 * CSP242287: Still plane alpah must be g_pOsd->videoInverseAlpha when it
 * is disabled
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/23   6/4/09 5:39p cnovak
 * CSP234108: Replace BCMOSD_P_SURFACE_TYPES with a call to bspcfg.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/22   5/8/09 3:20p cnovak
 * CSP227155: Checkpoint - Surface API support. Minor cleanup in
 * CreateOSDArea.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/21   4/29/09 3:56p cnovak
 * CSP226228: Move towards a standard naming convention for our functions.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/20   4/24/09 10:51a cnovak
 * CSP190899: Check point. OSD Surface implementation and API name change
 * for Broadcom functions.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/19   3/19/09 6:21p cnovak
 * CSP190899: Fix release build compile warnings.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/18   3/18/09 2:18p cnovak
 * CSP179961: Performance improvements. Display refresh now happens on a
 * regular tick so we only need flags to indicate the state of the area.
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/2   3/13/09 4:40a ksk
 * CSP216885: To allow hdivideo to change video standard
 * 
 * 97454_NDS_HDI4_Integration/NDS_HDI4_M3_Int/ksk_NDS_HDI4_M3_client/1   1/20/09 6:24p ksk
 * CSP204809: To resolve a problem of showing OSD when setting
 * HDIOSDDisplay with on/off
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/15   9/25/08 2:55p cnovak
 * CSP179961: Video alpha needs to be inverted. Initialize video hole to
 * full screen.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/14   9/25/08 10:49a cnovak
 * CSP179961: Get video hole working with new blending equations.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/13   9/19/08 1:13p cnovak
 * CSP179961: Checkpoint. Development on-going.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/12   9/11/08 12:21p cnovak
 * CSP179961: Adding support for Surfaces. Fixed palette code.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/11   9/10/08 1:47p cnovak
 * CSP179961: Rename private types for consistency. Move private functions
 * from main osd driver module.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/10   9/9/08 9:58a cnovak
 * CSP179517: Working on still plane blending. Added a backbuffer (for
 * now). Work-In-Progress.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/9   9/3/08 1:20p cnovak
 * CSP179517: Checkpoint. Moving things around in order to accomadate
 * still plane.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/8   9/2/08 1:19p cnovak
 * CSP179517: Adding support for still plane.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/7   8/29/08 2:41p cnovak
 * CSP179961: Turn down one of the dbg messages.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/6   8/28/08 4:48p cnovak
 * CSP179961: Use new attribute to set pixel format for palette surfaces.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/5   8/27/08 6:33p cnovak
 * CSP180386: Change names for consistency.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/4   8/26/08 1:51p cnovak
 * CSP179961: Move static prototypes to hdiosd_priv.h. Fix problems with
 * mutex deadlock. Clean up palette table handling. Start adding surface
 * support.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/3   8/21/08 2:49p cnovak
 * CSP179961: Complete re-write of OSD driver.
 * 
 * 97454_NDS_HDI4_Integration/cnovak_NDS_HDI4_M3/2   8/15/08 11:08a cnovak
 * CSP174702: Porting to Nexus.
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
#include "nexus_base.h"
#include "nexus_platform.h"
#include "nexus_core_utils.h"
#include "nexus_display.h"
#include "nexus_graphics2d.h"

/* HDI driver (local) headers */
#include "bspcfg.h"
#include "hdiosd_impl.h"
#include "hdiosd_priv.h"

BDBG_MODULE(hdiosd);

/****************************************************************************
    Macro and Constant Definitions
****************************************************************************/
#define GET_NUM_COLORS(x)		(((x)==FOUR_COLOURS)?4:(((x)==SIXTEEN_COLOURS)?16:(((x)==TWO_FIVE_SIX_COLOURS))?256:-1))

/****************************************************************************
    Global Variables
****************************************************************************/
static BCMOSD_P_Context gOsdContext;
static BCMOSD_P_Context * g_pOsd = NULL;

/****************************************************************************
    Initialize OSD driver
****************************************************************************/
HDI_STATUS 
BCMOSD_Init(void)
{
    int i;
    NEXUS_Error rc;
    NEXUS_VideoFormatInfo formatInfo;
	NEXUS_PlatformConfiguration platformConfig;
    NEXUS_DisplaySettings displaySettings;
    const BSPCFG_VideoConfig * pVideoConfig;

    /* Crank up the debug level on the OSD objects */
    //BDBG_SetModuleLevel("hdiosd", BDBG_eMsg);
    //BDBG_SetModuleLevel("hdiosd_priv", BDBG_eMsg);
    //BDBG_SetModuleLevel("hdiosd_surface", BDBG_eMsg);
    //BDBG_SetModuleLevel("nexus_graphics2d", BDBG_eMsg);
    
    BDBG_MSG(("BCMOSD_Init"));

    if (g_pOsd == NULL) {
        /* Initialize our context */
        g_pOsd = &gOsdContext;
        BKNI_Memset(g_pOsd, 0x00, sizeof(*g_pOsd));
    }
	g_pOsd->bStillRenderCompleted = TRUE;

	NEXUS_Platform_GetConfiguration(&platformConfig);
	BSPCFG_GetGfxConfig(&g_pOsd->pGfxConfig);
    BSPCFG_GetVideoConfig(&pVideoConfig);
    g_pOsd->bIsSimulDisplay = pVideoConfig->bIsSimulDisplay;

    /* Set the current page */
    g_pOsd->activePage = OSD_PAGE_0;
    /* Grab the compositor handle */
    g_pOsd->hGfx2d = g_BspCfgHandles.hGfx2d;

    /* Protect the HDIOSD interface */
    BKNI_CreateMutex(&g_pOsd->hMutex);
    /* Protect the list during the update tick */
    BKNI_CreateMutex(&g_pOsd->hListMutex);

    /* Initialize the OSD Surface driver. OSD Area will be initialized here */
    BCMOSD_P_InitSurface(g_pOsd);
    
    /* Initialize the head pointers for the area lists */
    BLST_S_INIT(&g_pOsd->areaList);
    BLST_S_INIT(&g_pOsd->areaPool);

    /* Create the pool of OSD Areas */    
    for (i = 0; i < BCMOSD_P_MAX_OSD_AREAS; i++) {
        BCMOSD_P_Area * pArea;
        
        pArea = BKNI_Malloc(sizeof(*pArea));
        if (pArea == NULL) {
            /* Couldn't allocate memory at init. Fail now */
            return BERR_TRACE(NOT_OK);
        }
        /* Don't worry about clearing the memory. We'll do that when
           we pull it from the pool 
        */
        BLST_S_INSERT_HEAD(&g_pOsd->areaPool, pArea, link);
    }
    
    NEXUS_Display_GetSettings(g_BspCfgHandles.hSdDisplay, &displaySettings);
    NEXUS_VideoFormat_GetInfo(displaySettings.format, &formatInfo);

    /* These values are used for range checking at runtime */
    g_pOsd->osdRect.x = 0;
    g_pOsd->osdRect.y = 0;
    g_pOsd->osdRect.width = formatInfo.digitalWidth; 
    g_pOsd->osdRect.height = formatInfo.digitalHeight;
    
    /* Set the default background color */
    g_pOsd->videoBackgroundPixel = BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED;
    g_pOsd->videoBackgroundColor.y = BPXL_GET_COMPONENT(BPXL_eA8_Y8_Cb8_Cr8, g_pOsd->videoBackgroundPixel, 2);
    g_pOsd->videoBackgroundColor.u = BPXL_GET_COMPONENT(BPXL_eA8_Y8_Cb8_Cr8, g_pOsd->videoBackgroundPixel, 1);
    g_pOsd->videoBackgroundColor.v = BPXL_GET_COMPONENT(BPXL_eA8_Y8_Cb8_Cr8, g_pOsd->videoBackgroundPixel, 0);

    /* Initialize with VideoWindow enabled & full screen */    
    g_pOsd->videoInverseAlpha = 0x00; 
    g_pOsd->bVideoWindowEnabled = TRUE;
    g_pOsd->bVideoWindowFullScreen = TRUE;
    g_pOsd->videoWindowRect = g_pOsd->osdRect;

    {
        NEXUS_GraphicsSettings graphicsSettings;
        NEXUS_SurfaceCreateSettings createSettings;

        /* Create the FrameBuffer */
        NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
        createSettings.pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
        createSettings.width = g_pOsd->osdRect.width; 
        createSettings.height = g_pOsd->osdRect.height; 
		createSettings.heap = NEXUS_Platform_GetFramebufferHeap(0);
        g_pOsd->hFramebuffer = NEXUS_Surface_Create(&createSettings);
        if (g_pOsd->hFramebuffer == NULL) {
            /* Couldn't create the frame buffer */
            return BERR_TRACE(NOT_OK);
        }

        /* initialize the checkpoint related things */
        BCMOSD_P_CheckpointInit(g_pOsd);
        BKNI_Delay(100);
		
        /* Fill the framebuffer with background color */
        rc = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hFramebuffer, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED);
        //rc = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hFramebuffer, &g_pOsd->osdRect, g_pOsd->videoBackgroundPixel);
        if (rc) {rc = BERR_TRACE(rc);}

        /* Create the BackBuffer */
        NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
        createSettings.pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
        createSettings.width = g_pOsd->osdRect.width; 
        createSettings.height = g_pOsd->osdRect.height;
		/*Only name is separated. If Area/Surface is required at the same time, we need to separate backbuffer*/
		if((bool)BSPCFG_FEATURE_SUPPORT(Area) == TRUE){
	        g_pOsd->hBackbufferArea= NEXUS_Surface_Create(&createSettings);
	        if (g_pOsd->hBackbufferArea == NULL) {
	            /* Couldn't create the frame buffer */
	            return BERR_TRACE(NOT_OK);
	        }
	        /* Fill the backbuffer with background color */
	        rc = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hBackbufferArea, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR);
	        if (rc) {rc = BERR_TRACE(rc);}
		}
		
        /* Create the StillPlane */
        NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
        createSettings.pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
        createSettings.width = g_pOsd->osdRect.width; 
        createSettings.height = g_pOsd->osdRect.height;
        g_pOsd->hStillplane = NEXUS_Surface_Create(&createSettings);
        if (g_pOsd->hStillplane == NULL) {
            /* Couldn't create the frame buffer */
            return BERR_TRACE(NOT_OK);
        }
        /* Initialize stillplane such that video will show */
		rc = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hStillplane, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED);
		if (rc) {rc = BERR_TRACE(rc);}


        /* Configure the graphics display */
        NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
        /* Graphics is initially disabled */
        graphicsSettings.enabled = false;
        graphicsSettings.position.width = g_pOsd->osdRect.width;
        graphicsSettings.position.height = g_pOsd->osdRect.height;
        graphicsSettings.clip = graphicsSettings.position;
        
        /* These settings are critical to correctly blending with our single 
           gfx plane. 
        */
        graphicsSettings.sourceBlendFactor = NEXUS_CompositorBlendFactor_eConstantAlpha; /* graphics */
        graphicsSettings.destBlendFactor = NEXUS_CompositorBlendFactor_eInverseSourceAlpha; /* video */
        graphicsSettings.constantAlpha = 0xFF;

        graphicsSettings.frameBufferCallback.callback = BCMOSD_P_FramebufferCallback;
        graphicsSettings.frameBufferCallback.context = g_pOsd;
        graphicsSettings.frameBufferCallback.param = 0;
        rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
        if (rc) {rc = BERR_TRACE(rc);}
        /*graphicsSettings can be reused for 576P*/
        if(g_pOsd->bIsSimulDisplay)
        {
            NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            /* Graphics is initially disabled */
            graphicsSettings.enabled = false;
            graphicsSettings.position.width = g_pOsd->osdRect.width;
            graphicsSettings.position.height = g_pOsd->osdRect.height;
            graphicsSettings.clip = graphicsSettings.position;
        
            /* These settings are critical to correctly blending with our single 
               gfx plane. 
            */
            graphicsSettings.sourceBlendFactor = NEXUS_CompositorBlendFactor_eConstantAlpha; /* graphics */
            graphicsSettings.destBlendFactor = NEXUS_CompositorBlendFactor_eInverseSourceAlpha; /* video */
            graphicsSettings.constantAlpha = 0xFF;
            rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            if (rc) {rc = BERR_TRACE(rc);}
        }

        /* Attach the framebuffer to the display. This first call should be
           blocking
        */
        rc = NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hSdDisplay, g_pOsd->hFramebuffer);
        if (rc) {rc = BERR_TRACE(rc);}
	/*hFramebuffer can be reused for 576P*/
        if(g_pOsd->bIsSimulDisplay)
        {
            rc = NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hHdDisplay, g_pOsd->hFramebuffer);
            if (rc) {rc = BERR_TRACE(rc);}
        }
    }
    
    /* Enabled non-blocking updates */
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);

	g_pOsd->supportedFormats = g_pOsd->pGfxConfig->supportedFormats;

	if((bool)BSPCFG_FEATURE_SUPPORT(Area) == TRUE){
        /* CORE callbacks for AREA API */
        CORESetOSDCapability(g_pOsd->pGfxConfig->area.bOsd625Line, g_pOsd->pGfxConfig->area.colorDepth);
        CORESetOSDAreaCapability(g_pOsd->pGfxConfig->area.maxArea, g_pOsd->pGfxConfig->area.bOverlapDiffFormatAreas); 
	}
	CORESetOSDFormats(g_pOsd->supportedFormats);

    return OK;
}

/****************************************************************************
    Turn the OSD on/off
****************************************************************************/
HDI_STATUS 
HDIOSDDisplay(BOOLEAN display_OSD)
{
    NEXUS_Error rc;
    HDI_STATUS hdiStatus = OK;
    NEXUS_GraphicsSettings graphicsSettings;

    BDBG_MSG(("HDIOSDDisplay: %d", display_OSD));

	if((bool)BSPCFG_FEATURE_SUPPORT(Area) == FALSE){
	/* Even though we're not supporting the AREA api, we must return OK here
           or else the TestTool will not display anything.
        */
		return OK;
	}
	BSPCFG_FEATURE_CHECK(Area);   

    if (g_pOsd->bOsdEnabled == display_OSD) {
        /* No state change -- nothing to do */
        return OK;
    }

    g_pOsd->bOsdEnabled = display_OSD;

    switch (display_OSD) {
        case TRUE:
            NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
            graphicsSettings.enabled = true;
            rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
            if(g_pOsd->bIsSimulDisplay)
            {
                NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
                graphicsSettings.enabled = true;
                rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            }
            /* When disabling graphics, Nexus clears the framebuffer. Reset it */
            NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hSdDisplay, g_pOsd->hFramebuffer);
            if(g_pOsd->bIsSimulDisplay)
            {
                rc = NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hHdDisplay, g_pOsd->hFramebuffer);
            }
            break;
        case FALSE:
            NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
            graphicsSettings.enabled = false;
            rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
            if(g_pOsd->bIsSimulDisplay)
            {
                NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
                graphicsSettings.enabled = false;
                rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            }
            break;
        default:
            hdiStatus = BERR_TRACE(PARAMETER_ERROR);
    }

    return hdiStatus;
}

/****************************************************************************
    Set the active OSD page
****************************************************************************/
HDI_STATUS 
HDISetOSDActivePage(OSD_PAGES OSD_page)
{
    BCMOSD_P_Area * pArea;
    HDI_STATUS hdiStatus = OK;

    BDBG_MSG(("HDISetOSDActivePage %d", OSD_page));

	BSPCFG_FEATURE_CHECK(Area);
	BSPCFG_FEATURE_CHECK(HDISetOSDActivePage);

       
    if ((OSD_page != OSD_PAGE_0) && (OSD_page != OSD_PAGE_1)){
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    if (g_pOsd->activePage == OSD_page) {
        /* Nothing to do */
        goto errComplete;
    }

    /* We're not "changing" the list of areas, but grab the list mutex so our render
       function doesn't try to update the display while we're reseting all the 
       dirty flags.
    */
    BKNI_AcquireMutex(g_pOsd->hListMutex);

    /* Clear the contents of the backbuffer */
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
    hdiStatus = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hBackbufferArea, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR);
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);

    g_pOsd->activePage = OSD_page;

    /* All visible areas of the new OSD page needs to be flagged as dirty. This is 
       necessary even if the OSD is disabled because we need the backbuffer to 
       be coherent.
    */
    pArea = BLST_S_FIRST(&g_pOsd->areaList);
    while (pArea != NULL) {
        if ((pArea->page == OSD_page) && (pArea->bIsVisible)) {
            pArea->bIsModified = TRUE;
        }
        pArea = BLST_S_NEXT(pArea, link);
    }
    BKNI_ReleaseMutex(g_pOsd->hListMutex);
    
    
errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);
    

    return hdiStatus;
}

/****************************************************************************
    Set the driver's OSD format
    
    This function is listed in the Area section of the spec, not Surface.
    For Areas, we only support palette. This function does not seem to apply
    to Surfaces, in which we support all formats
****************************************************************************/
HDI_STATUS 
HDISetOSDFormatXt(TAG area_tag, OSD_FORMATS format_required)
{
    BDBG_MSG(("HDISetOSDFormat %d", format_required));

	BSPCFG_FEATURE_CHECK(Area);      

    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
}

/****************************************************************************
    Create an OSD Area
****************************************************************************/
HDI_STATUS 
HDICreateOSDArea(USHORT x, USHORT y, USHORT width, USHORT height, 
    COLOUR_DEPTH num_colours, OSDYUVCOLOUR *palette_p, TAG *area_tag_p)
{
    OSD_PAGES page;
    BOOLEAN bClutReserved = FALSE;
    BCMOSD_P_Area *pArea = NULL;
    HDI_STATUS hdiStatus = OK;
    NEXUS_Rect rect;
    NEXUS_SurfaceHandle surface;
    NEXUS_SurfaceCreateSettings createSettings;

	BSPCFG_FEATURE_CHECK(Area);       
    
    BDBG_MSG(("HDICreateOSDArea: x=%d, y=%d, w=%d, h=%d, c=%d, palette=%x",
        x, y, width, height, num_colours, (int)palette_p));

    if (BCMOSD_P_GetPageNum(&x, &y, &page) != OK) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* Don't fill our rect until we've determined the page. X/Y are adjusted in the 
       page lookup function 
    */
    rect.x = x;
    rect.y = y;
    rect.width = width;
    rect.height = height;
    
    /* Check coordinates for area restrictions */
    if (BCMOSD_P_ValidateOsdArea(&rect, &(g_pOsd->osdRect), num_colours) != OK) {
        BDBG_ERR(("HDICreateOSDArea: parameter error (%d,%d,%d,%d) c=%d", x, y, width, height, num_colours));
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    /* Check for surface overlap */
    if (BCMOSD_P_CheckOverlap(&(g_pOsd->areaList), &rect, page) != OK) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    hdiStatus = BCMOSD_P_AllocatePalette(&(g_pOsd->paletteData[page]), num_colours);
    if (hdiStatus) {
        hdiStatus = BERR_TRACE(hdiStatus);
        goto errComplete;
    }
    bClutReserved = TRUE;

    if (BLST_S_EMPTY(&g_pOsd->areaPool)) {
        /* Our pool is empty */
        hdiStatus = BERR_TRACE(NOT_OK);
        goto errComplete;
    }
    /* Pull from our area pool and add to the active list */
    pArea = BLST_S_FIRST(&g_pOsd->areaPool);

    /* Remove the area from our pool before we clear the link element. 
       If something fails, we'll add it back later.
    */
    BLST_S_REMOVE_HEAD(&g_pOsd->areaPool, link);
    BKNI_Memset(pArea, 0, sizeof(*pArea));

    /* Allocate a NEXUS surface */
    NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
    switch (num_colours) {
        case FOUR_COLOURS:
            createSettings.pixelFormat = NEXUS_PixelFormat_ePalette2;
            break;
        case SIXTEEN_COLOURS:
            createSettings.pixelFormat = NEXUS_PixelFormat_ePalette4;
            break;
        case TWO_FIVE_SIX_COLOURS:
            createSettings.pixelFormat = NEXUS_PixelFormat_ePalette8;
            break;
        default:
            hdiStatus = BERR_TRACE(NOT_OK);
            goto errComplete;
    }        
    createSettings.palettePixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
    createSettings.width = width; 
    createSettings.height = height; 
    surface = NEXUS_Surface_Create(&createSettings);
    if (surface == NULL) {
        hdiStatus = BERR_TRACE(NOT_OK);
        goto errComplete;
    }
    pArea->surface = surface;

    /* Now fill in the rest of the surface information */
    pArea->page = page;
    pArea->colorDepth = num_colours;
    pArea->rect.x = x;
    pArea->rect.y = y;
    pArea->rect.width = width;
    pArea->rect.height = height;

    /* Only update the palette if one was supplied */
    if (palette_p != NULL) {
        hdiStatus = BCMOSD_P_SetPalette(pArea->surface, palette_p);
    }

    /* Add the new area to our list */
    BKNI_AcquireMutex(g_pOsd->hListMutex);
    BLST_S_INSERT_HEAD(&g_pOsd->areaList, pArea, link);
    BKNI_ReleaseMutex(g_pOsd->hListMutex);
    *area_tag_p = (TAG)pArea;

    return OK;

errComplete:
    /* Something went wrong, clean everything up before exit */
    if (bClutReserved) {
        BCMOSD_P_FreePalette(&(g_pOsd->paletteData[page]), num_colours);
    }
    if (pArea) {
        if (pArea->surface) {
            NEXUS_Surface_Destroy(pArea->surface);
        }
        /* Put it back into our pool */
        BLST_S_INSERT_HEAD(&g_pOsd->areaPool, pArea, link);
    }

    return hdiStatus;
}

/****************************************************************************
    Delete an OSD Area
****************************************************************************/
HDI_STATUS 
HDIDeleteOSDArea(TAG area_tag)
{
    BCMOSD_P_Area	*pArea;

    BDBG_MSG(("HDIDeleteOSDArea[%p]", area_tag));

	BSPCFG_FEATURE_CHECK(Area);       

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pArea = (BCMOSD_P_Area *)area_tag;
    
    BCMOSD_P_FreePalette(&(g_pOsd->paletteData[pArea->page]), pArea->colorDepth);
    
    /* Remove the area from our list */
    BKNI_AcquireMutex(g_pOsd->hListMutex);
    BLST_S_REMOVE(&g_pOsd->areaList, pArea, BCMOSD_P_Area, link);
    BKNI_ReleaseMutex(g_pOsd->hListMutex);

    /* Get rid of the NEXUS surface */
    NEXUS_Surface_Destroy(pArea->surface);

    /* Add it back to the pool */
    BLST_S_INSERT_HEAD(&g_pOsd->areaPool, pArea, link);

    /* If the area was visible, clear it from the framebuffer */	
    if((pArea->bIsVisible) && (pArea->page == g_pOsd->activePage)) {
        NEXUS_Rect rect = pArea->rect;
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
        BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hBackbufferArea, &rect, BCMOSD_P_BACKGROUND_COLOR);
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);
    }

    BKNI_ReleaseMutex(g_pOsd->hMutex);


    return OK;
}

/****************************************************************************
    Show an OSD Area
****************************************************************************/
HDI_STATUS 
HDIShowOSDArea(TAG area_tag)
{   
    BCMOSD_P_Area	*pArea;

    BDBG_MSG(("HDIShowOSDArea[%p]", area_tag));

	BSPCFG_FEATURE_CHECK(Area);        

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return BERR_TRACE(PARAMETER_ERROR);
    } 

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pArea = (BCMOSD_P_Area *)area_tag;
    
    if (pArea->bIsVisible == FALSE) {
        pArea->bIsVisible = TRUE;
        pArea->bIsModified = TRUE;
    }

    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return OK;
}

/****************************************************************************
    Hide an OSD Area
****************************************************************************/
HDI_STATUS 
HDIHideOSDArea (TAG area_tag)
{
    BCMOSD_P_Area	*pArea;
    
    BDBG_MSG(("HDIHideOSDArea[%p]", area_tag));

	BSPCFG_FEATURE_CHECK(Area); 

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pArea = (BCMOSD_P_Area *)area_tag;
    
    if (pArea->bIsVisible == TRUE) {
        pArea->bIsVisible = FALSE;
        pArea->bIsModified = TRUE;
    }
    
    BKNI_ReleaseMutex(g_pOsd->hMutex);
    
    return OK;
}

/****************************************************************************
    Replace all the elements of an OSD area's palette
****************************************************************************/
HDI_STATUS 
HDISetOSDAreaPalette(TAG area_tag, OSDYUVCOLOUR *palette_p)
{
    HDI_STATUS hdiStatus;
    BCMOSD_P_Area *pArea;
    
    //BDBG_MSG(("HDISetOSDAreaPalette"));

	BSPCFG_FEATURE_CHECK(Area);       

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pArea = (BCMOSD_P_Area *)area_tag;
    hdiStatus = BCMOSD_P_SetPalette(pArea->surface, palette_p);
    
    pArea->bIsModified = TRUE;
    
    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return hdiStatus;
}

/******************************************************************************
    Replace a single color in the palette of an OSD area
****************************************************************************/
HDI_STATUS 
HDISetOSDAreaPaletteColour(TAG area_tag, OSDYUVCOLOUR *palette_p, UBYTE element)
{
    BCMOSD_P_Area *pArea;
    HDI_STATUS hdiStatus = OK;
    
    //BDBG_MSG(("HDISetOSDAreaPaletteColour"));

	BSPCFG_FEATURE_CHECK(Area);        

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    pArea = (BCMOSD_P_Area *)area_tag;

    if (element >= GET_NUM_COLORS(pArea->colorDepth)) {
        hdiStatus = BERR_TRACE(PARAMETER_ERROR);
        goto errComplete;
    }

    hdiStatus = BCMOSD_P_SetPaletteColor(pArea->surface, palette_p, element);
  
    pArea->bIsModified = TRUE;

errComplete:
    BKNI_ReleaseMutex(g_pOsd->hMutex);


    return hdiStatus;
}

/****************************************************************************
    Clear an OSD area
****************************************************************************/
HDI_STATUS 
HDIClearOSDArea(TAG area_tag, UBYTE background_colour)
{
    BCMOSD_P_Area	*pArea;
    NEXUS_Rect rect;
    
    BDBG_MSG(("HDIClearOSDArea[%p]: %d", area_tag, background_colour));

	BSPCFG_FEATURE_CHECK(Area);         

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    pArea = (BCMOSD_P_Area *)area_tag;

    if (background_colour >= GET_NUM_COLORS(pArea->colorDepth)) {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    rect = pArea->rect;
    rect.x = 0;
    rect.y = 0;
    
    pArea->backgroundColor = background_colour;

    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
    BCMOSD_P_FillRect(g_pOsd->hGfx2d, pArea->surface, &rect, background_colour);
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);

    pArea->bIsModified = TRUE;
    
    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
HDIClearOSDAreaEx(TAG area_tag, OSD_TRUE_COLOUR_PIXEL_DATA background_colour)
{
    BDBG_MSG(("HDIClearOSDAreaEx[%p]: %d", area_tag, background_colour));

	BSPCFG_FEATURE_CHECK(Area); 
	BSPCFG_FEATURE_CHECK(HDIClearOSDAreaEx); 

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Move an OSD area to a new location
****************************************************************************/
HDI_STATUS 
HDIMoveOSDArea(TAG area_tag, USHORT new_x, USHORT new_y)
{
    OSD_PAGES page;
    BCMOSD_P_Area *pArea;
    NEXUS_Rect rect;
    HDI_STATUS hdiStatus;


    BDBG_MSG(("HDIMoveOSDArea[%p]: x=%d y=%d", area_tag, new_x, new_y));

	BSPCFG_FEATURE_CHECK(Area);        

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    pArea = (BCMOSD_P_Area *)area_tag;

    /* Get the page number */
    if (BCMOSD_P_GetPageNum(&new_x, &new_y, &page) != OK) {
        return PARAMETER_ERROR;
    }
        
    /* do not support 256 color osd move, based on NDS doc. 10.12 */
    if (pArea->colorDepth == TWO_FIVE_SIX_COLOURS) {
        return PARAMETER_ERROR;
    }

    /* Make sure Y direction movement is a multiple of 2 */
    if (((pArea->rect.y - new_y) % 2) != 0) {
        return PARAMETER_ERROR;
    }

    rect.x = new_x;
    rect.y = new_y;
    rect.width = pArea->rect.width;
    rect.height = pArea->rect.height;

    /* Bounds check the new values */
    if (BCMOSD_P_ValidateOsdArea(&rect, &(g_pOsd->osdRect), pArea->colorDepth) != OK) {
        return PARAMETER_ERROR;
    }

    BKNI_AcquireMutex(g_pOsd->hMutex);

    /* Remove this area from the device list so it doesn't get caught up 
       on the overlap check. We'll add it back when we're done
    */
    BKNI_AcquireMutex(g_pOsd->hListMutex);
    BLST_S_REMOVE(&g_pOsd->areaList, pArea, BCMOSD_P_Area, link);

    /* Check for area overlap */
    hdiStatus = BCMOSD_P_CheckOverlap(&(g_pOsd->areaList), &rect, pArea->page);

    /* Before we check status, add the device back to the list */
    BLST_S_INSERT_HEAD(&g_pOsd->areaList, pArea, link);

    if (hdiStatus != OK) {
        goto errComplete;
    }

    /* Update the page if necessary */
    if (g_pOsd->bOsdEnabled && (pArea->bIsVisible) && (pArea->page == g_pOsd->activePage)) {
        /* If the surface was visible on the active page, clear the framebuffer */
        NEXUS_Rect rect = pArea->rect;
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
        BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hBackbufferArea, &rect, BCMOSD_P_BACKGROUND_COLOR);
        BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);
    }

    pArea->rect.x = new_x;
    pArea->rect.y = new_y;
    
    pArea->bIsModified = TRUE;

errComplete:
    BKNI_ReleaseMutex(g_pOsd->hListMutex);
    BKNI_ReleaseMutex(g_pOsd->hMutex);
    
    return OK;
}

/****************************************************************************
    Slide an OSD area up or down
****************************************************************************/
HDI_STATUS 
HDISlideOSDArea(TAG area_tag, BOOLEAN direction_down, USHORT slide_duration )
{
    BDBG_MSG(("HDISlideOSDArea[%p]: %d %d", area_tag, direction_down, slide_duration));

	BSPCFG_FEATURE_CHECK(Area); 
	BSPCFG_FEATURE_CHECK(HDISlideOSDArea);


    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    if ((direction_down != TRUE) && (direction_down != FALSE)) {
        return PARAMETER_ERROR;
    }

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Write pixel data directly into the scan line of an OSD area
****************************************************************************/
HDI_STATUS 
HDIDrawOSDRow(TAG area_tag, USHORT area_x, USHORT area_y, UBYTE  *write_data_p, USHORT num_pixels)
{
    OSD_PAGES page;
    BCMOSD_P_Area	*pArea;
    HDI_STATUS hdiStatus;

    ////BDBG_MSG(("HDIDrawOSDRow[%p]: x=%d y=%d n=%d", area_tag, area_x, area_y, num_pixels));
    
	BSPCFG_FEATURE_CHECK(Area); 

    #if 0
    {
        int i;
        for (i = 0; i < num_pixels; i++) {
            BKNI_Printf("%02x ", write_data_p[i]);
        }
        BKNI_Printf("\n");
    }
    #endif

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    pArea = (BCMOSD_P_Area *)area_tag;

    /* Get the page number */
    if (BCMOSD_P_GetPageNum(&area_x, &area_y, &page) != OK) {
        return PARAMETER_ERROR;
    }

    if (num_pixels == 0) {
        /* Nothing to do */
        return OK;
    }

    if ((area_x >= pArea->rect.width) || (area_y >= pArea->rect.height)) {
        /* out of OSD area */
        return PARAMETER_ERROR;  
    }

////    BKNI_AcquireMutex(g_pOsd->hMutex);

    hdiStatus = BCMOSD_P_CopyPixelBuffer(pArea, area_x, area_y, num_pixels, write_data_p, true);
    if (hdiStatus != OK) {
        hdiStatus = BERR_TRACE(hdiStatus);
        goto errComplete;
    }

    pArea->bIsModified = TRUE;

errComplete:
////    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return OK;
}

/****************************************************************************
    Read pixel data from the scan line of an OSD area
****************************************************************************/
HDI_STATUS 
HDIReadOSDRow(TAG area_tag, USHORT area_x, USHORT area_y, UBYTE  *read_data_p, USHORT num_pixels)
{
    OSD_PAGES page;
    BCMOSD_P_Area	*pArea;
    HDI_STATUS hdiStatus;

    ///BDBG_MSG(("HDIReadOSDRow"));

	BSPCFG_FEATURE_CHECK(Area);      

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    pArea = (BCMOSD_P_Area *)area_tag;

    /* Get the page number */
    if (BCMOSD_P_GetPageNum(&area_x, &area_y, &page) != OK) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    if (num_pixels == 0) {
        /* Nothing to do */
        return OK;
    }

    if ((area_x >= pArea->rect.width) || (area_y >= pArea->rect.height)) {
        /* out of OSD area */
        return BERR_TRACE(PARAMETER_ERROR);
    }

    hdiStatus = BCMOSD_P_CopyPixelBuffer(pArea, area_x, area_y, num_pixels, read_data_p, false);

    return BERR_TRACE(hdiStatus);
}

/****************************************************************************
    Copy a block from one OSD area to another 
****************************************************************************/
HDI_STATUS 
HDICopyOSDBlock(TAG src_area_tag, TAG dest_area_tag, 
    USHORT src_x, USHORT src_y, USHORT width, USHORT height, USHORT dest_x, USHORT dest_y )
{
    BCMOSD_P_Area	*pSrcArea;
    BCMOSD_P_Area	*pDstArea;
    NEXUS_Rect srcRect;
    NEXUS_Rect dstRect;

    BDBG_MSG(("HDICopyOSDBlock"));

	BSPCFG_FEATURE_CHECK(Area);         

    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), src_area_tag) != OK) {
        return PARAMETER_ERROR;
    }
    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), dest_area_tag) != OK) {
        return PARAMETER_ERROR;
    }

    pSrcArea = (BCMOSD_P_Area *)src_area_tag;
    pDstArea = (BCMOSD_P_Area *)dest_area_tag;

    srcRect = pSrcArea->rect;
    dstRect = pDstArea->rect;
    
    /* Check the color depth - must be the same */
    if (pSrcArea->colorDepth != pDstArea->colorDepth) {
        return PARAMETER_ERROR;
    }

    /* X & Y are relative to the area. Make sure they don't start outside */
    if ((src_x >= srcRect.width) || (src_y >= srcRect.height)) {
        return PARAMETER_ERROR;
    }
    if ((dest_x >= dstRect.width) || (dest_y >= dstRect.height)) {
        return PARAMETER_ERROR;
    }

    /* Clip if necessary */
    if ((dest_x + width) > dstRect.width) {
        width = dstRect.width - dest_x;
    }
    if ((dest_y + height) > dstRect.height) {
        height = dstRect.height - dest_y;
    }
    if ((src_x + width) > srcRect.width) {
        if ((srcRect.width - src_x) < width) {
            width = srcRect.width - src_x;
        }
    }
    if ((src_y + height) > srcRect.height) {
        if ((srcRect.height - src_y) < height) {
            height = srcRect.height - src_y;
        }
    }

    /* Grab the interface mutex */
    BKNI_AcquireMutex(g_pOsd->hMutex);

    /* Now fill in our rectangles with the new coordinates */
    srcRect.x = src_x;
    srcRect.y = src_y;
    srcRect.width = width;
    srcRect.height = height;

    dstRect.x = dest_x;
    dstRect.y = dest_y;
    dstRect.width = width;
    dstRect.height = height;

    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
    BCMOSD_P_CopyRect(g_pOsd->hGfx2d, pSrcArea->surface, &srcRect, pDstArea->surface, &dstRect);
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);

    pDstArea->bIsModified = TRUE;

    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return OK;
}

/****************************************************************************
    Gradually fade an OSD area
****************************************************************************/
HDI_STATUS 
HDIFadeOSDArea(TAG area_tag, BOOLEAN fade_out, USHORT fade_duration )
{
    BDBG_MSG(("HDIFadeOSDArea"));

	BSPCFG_FEATURE_CHECK(Area); 
	BSPCFG_FEATURE_CHECK(HDIFadeOSDArea);

    return BERR_TRACE(FEATURE_NOT_IMPLEMENTED);
}

/****************************************************************************
    Return a pointer to the beginning of a scanline in a given OSD Area
****************************************************************************/
HDI_STATUS 
HDIOSDRetrieveScanlinePointer(TAG area_tag, ULONG scanline, void **rPointer)
{
    BCMOSD_P_Area *pArea;
    NEXUS_SurfaceMemory mem;

    //BDBG_MSG(("HDIOSDRetrieveScanlinePointer: line %d", scanline));

	BSPCFG_FEATURE_CHECK(Area);          
	BSPCFG_FEATURE_CHECK(HDIOSDRetrieveScanlinePointer);

    /* ENABLING THIS API AS CUSTOMER REQ TO SPEED UP ACTIVE GAME PERFORMANCE */
#if 0

    /* WE REALLY SHOULDN'T SUPPORT THIS. WE HAVE NO WAY OF KNOWING WHEN THE
       APPLICATION WRITES INTO THE PIXEL BUFFER, SO THERE'S NO WAY TO KNOW
       WHEN TO FLUSH AND UPDATE THE AREA
    */
    return BERR_TRACE(FEATURE_NOT_SUPPORTED);
#endif    

    if (rPointer == NULL) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    /* Check OSD Tag */
    if (BCMOSD_P_IsValidArea(&(g_pOsd->areaList), area_tag) != OK) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    pArea = (BCMOSD_P_Area*)area_tag;
    
    if (pArea->colorDepth != TWO_FIVE_SIX_COLOURS) {
        return BERR_TRACE(HARDWARE_RESTRICTION);
    }

    if (scanline >= pArea->rect.height) {
        return BERR_TRACE(PARAMETER_ERROR);
    }

    NEXUS_Surface_GetMemory(pArea->surface, &mem);
    *rPointer = (mem.buffer + (mem.pitch * scanline));
    
    /* If the user writes into this buffer, we won't know when to flush it */
    /*  BDBG_ERR(("Returning pointer to a cache memory address: %p", *rPointer)); */
    

#if 1
	BKNI_Delay(1);
#endif
    return OK;
}

/****************************************************************************
    Give blitter access to external drivers like Still Plane
****************************************************************************/
HDI_STATUS
BCMOSD_FillRect(NEXUS_SurfaceHandle surface, NEXUS_Rect * pRect, uint32_t color)
{
    BDBG_MSG(("BCMOSD_FillRect"));    

    BKNI_AcquireMutex(g_pOsd->hMutex);

    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
    BCMOSD_P_FillRect(g_pOsd->hGfx2d, surface, pRect, color);
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);

    BKNI_ReleaseMutex(g_pOsd->hMutex);

    return OK;    
}

/****************************************************************************
    Give blitter access to external drivers like Still Plane
****************************************************************************/
HDI_STATUS
BCMOSD_CopyRect(NEXUS_SurfaceHandle src, NEXUS_Rect *srcRect, NEXUS_SurfaceHandle dst, NEXUS_Rect *dstRect)
{
    BDBG_MSG(("BCMOSD_CopyRect"));    
    
    /* Grab the interface mutex */
    BKNI_AcquireMutex(g_pOsd->hMutex);

    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);
    BCMOSD_P_CopyRect(g_pOsd->hGfx2d, src, srcRect, dst, dstRect);
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);

    BKNI_ReleaseMutex(g_pOsd->hMutex);
    
    return OK;
}

/****************************************************************************
****************************************************************************/
HDI_STATUS
BCMOSD_StillPlane_GetDefaultSettings(BCMOSD_StillSettings *pSettings)
{
    BDBG_ASSERT(pSettings);

    BDBG_MSG(("BCMOSD_StillPlane_GetDefaultSettings"));    
    
    pSettings->bIsVisible = FALSE;
    pSettings->alpha = 0x00; /* Transparent */
    pSettings->surface = NULL; /* No surface */
    
    return OK;
}

/****************************************************************************
    Allow the still plane driver to force an update
****************************************************************************/
HDI_STATUS
BCMOSD_StillPlane_SetSettings(BCMOSD_StillSettings *pNewSettings)
{   
    NEXUS_Pixel color;
    BOOLEAN bStillIsVisible;
    BCMOSD_StillSettings *pOldSettings = &g_pOsd->still;

    BDBG_MSG(("BCMOSD_StillPlane_SetSettings"));    
    
    BKNI_AcquireMutex(g_pOsd->hMutex);

    bStillIsVisible = TRUE;
    if (g_pOsd->bVideoWindowEnabled && g_pOsd->bVideoWindowFullScreen) {
        if (g_pOsd->videoInverseAlpha == 0x00) {
            /* Don't do anything. We have a full screen opaque video window */
            bStillIsVisible = FALSE;
        }
    }

    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);

    /* If the still is visible and we get called, something has most likely 
       changed. Clear the old image first.
    */
    if (bStillIsVisible) {
		BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hStillplane, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED);
    }

    /* If the still image is visible and not covered by the video plane, 
       blit it into our still plane 
    */
    if (bStillIsVisible && pNewSettings->bIsVisible) {
    
        color = BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, pNewSettings->alpha, 0, 0x80, 0x80);
		BCMOSD_P_UpdateVideoWindow(g_pOsd->hGfx2d, pNewSettings->surface, g_pOsd->hStillplane, &pNewSettings->rect, color);
    }

    if (bStillIsVisible) {
        /* Now handle the video window. We already checked above for a full
           screen opaque video window. If it exists, still plane isn't visible 
        */
        
        if (g_pOsd->bVideoWindowEnabled || pNewSettings->bIsVisible == FALSE) {
            NEXUS_Rect rect;
            if (g_pOsd->bVideoWindowFullScreen || pNewSettings->bIsVisible == FALSE) {
                rect = g_pOsd->osdRect;
            } else {
                rect = g_pOsd->videoWindowRect;
            }
            color = BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, g_pOsd->videoInverseAlpha, 0, 0x80, 0x80);
            BCMOSD_P_UpdateVideoWindow(g_pOsd->hGfx2d, g_pOsd->hStillplane, g_pOsd->hStillplane, &rect, color);
        }
    }

    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);

    /* Grab everything and set the modified flag */
    *pOldSettings = *pNewSettings;
	g_pOsd->bStillRenderCompleted = FALSE;

    BKNI_ReleaseMutex(g_pOsd->hMutex);

    
    return OK;    
}

/****************************************************************************
    Allow the video driver to tell us about the video background color.
    Not sure if this is still necessary...
****************************************************************************/
HDI_STATUS
BCMOSD_VideoWindow_SetBackground(YUV_COLOUR * color)
{
    if (color == NULL) {
        return NOT_OK;
    }

    BDBG_MSG(("BCMOSD_VideoWindow_SetBackground: %08x", *color));

    g_pOsd->videoBackgroundColor = *color;
    g_pOsd->videoBackgroundPixel = 
        BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, 0, color->y, color->u, color->v);
    
    return OK;
}

/****************************************************************************
    Allow the video driver to tell us about the video alpha
****************************************************************************/
HDI_STATUS
BCMOSD_VideoWindow_SetAlpha(unsigned alpha)
{
    unsigned inverseAlpha = (0xFF - alpha);
    
    BDBG_MSG(("BCMOSD_VideoWindow_SetAlpha: %d", alpha));

    if (g_pOsd->videoInverseAlpha == inverseAlpha) {
        return OK;
    }
    
    g_pOsd->videoInverseAlpha = inverseAlpha;

    /* NOTE: This function isn't complete. We should refresh everything 
       any time the alpha value changes, but we're not done yet
    */

    return OK;    
}

/****************************************************************************
    Allow the video driver to tell us about the video window
****************************************************************************/
HDI_STATUS
BCMOSD_VideoWindow_SetWindow(NEXUS_Rect * rect, bool bEnabled)
{
    NEXUS_Pixel color;
    NEXUS_Rect tmpRect;

    BDBG_MSG(("BCMOSD_Vwindow_SetWindow %d", bEnabled));

    BKNI_AcquireMutex(g_pOsd->hMutex);

    if (rect == NULL) {
        tmpRect = g_pOsd->osdRect;
    } else {
        tmpRect = *rect;
    }

    /* If StillPlane isn't visible, nothing to do */
    if (g_pOsd->still.bIsVisible == false) {
        goto noErrComplete;
    }
    
    /* Update the video hole in our still plane. If there was a change,
       we need to close the previous hole before opening a new one.
    */
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, true);

    if (g_pOsd->bVideoWindowEnabled && g_pOsd->still.bIsVisible) {
        /* Close the previous video hole using StillPlane alpha */
        color = BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, g_pOsd->still.alpha, 0, 0x80, 0x80);
        BCMOSD_P_UpdateVideoWindow(g_pOsd->hGfx2d, g_pOsd->still.surface, g_pOsd->hStillplane, &g_pOsd->still.rect, color);
    }

    /* If the window is being opened, cut a new hole */
    if (bEnabled == TRUE) {
        BDBG_MSG(("VideoInverseAlpha: %x", g_pOsd->videoInverseAlpha)); 
        color = BPXL_MAKE_PIXEL(BPXL_eA8_Y8_Cb8_Cr8, g_pOsd->videoInverseAlpha, 0, 0x80, 0x80);
        BCMOSD_P_UpdateVideoWindow(g_pOsd->hGfx2d, g_pOsd->hStillplane, g_pOsd->hStillplane, &tmpRect, color);
    }
    
    BCMOSD_P_SetBlockingSync(g_pOsd->hGfx2d, false);
    
noErrComplete:
    /* Copy the new settings */
    g_pOsd->bVideoWindowEnabled = bEnabled;
    g_pOsd->videoWindowRect = tmpRect;
    g_pOsd->bVideoWindowFullScreen = (rect ? FALSE : TRUE);

	g_pOsd->bStillRenderCompleted = FALSE;
    BKNI_ReleaseMutex(g_pOsd->hMutex);
    
    
    return OK;
}

/****************************************************************************
    Allow the video driver to change video standard
****************************************************************************/
HDI_STATUS
BCMOSD_VideoStandard_Change(VIDEO_STANDARDS standard, bool isEnter, bool isReuseSurface)
{
    NEXUS_Error rc;
    HDI_STATUS hdiStatus = OK;
    NEXUS_GraphicsSettings graphicsSettings;

    /*Before changing video standard*/
    if(isEnter == true)
    {
        /*Mute OSD*/
        NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
        graphicsSettings.enabled = false;
        graphicsSettings.frameBufferCallback.callback = NULL;
        graphicsSettings.frameBufferCallback.context = NULL;
        graphicsSettings.frameBufferCallback.param = 0;
        rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
        if(g_pOsd->bIsSimulDisplay)
        {
            NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            graphicsSettings.enabled = false;
            graphicsSettings.frameBufferCallback.callback = NULL;
            graphicsSettings.frameBufferCallback.context = NULL;
            graphicsSettings.frameBufferCallback.param = 0;
            rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
        }
        if (rc) {rc = BERR_TRACE(rc);}
        /*Remove surface if size is changed*/
        if(isReuseSurface != true)
        {
            if(g_pOsd->hFramebuffer)
                NEXUS_Surface_Destroy(g_pOsd->hFramebuffer);
            if(g_pOsd->hBackbufferArea)
                NEXUS_Surface_Destroy(g_pOsd->hBackbufferArea);
            if(g_pOsd->hStillplane)
                NEXUS_Surface_Destroy(g_pOsd->hStillplane);
        }

    }
    /*After changing video standard*/
    else
    {
        NEXUS_GraphicsSettings graphicsSettings;
        NEXUS_SurfaceCreateSettings createSettings;
        NEXUS_VideoFormatInfo formatInfo;
        NEXUS_DisplaySettings displaySettings;

        /*Create surface if size is changed*/
        if(isReuseSurface != true)
        {
            NEXUS_Display_GetSettings(g_BspCfgHandles.hSdDisplay, &displaySettings);
            NEXUS_VideoFormat_GetInfo(displaySettings.format, &formatInfo);

            /* These values are used for range checking at runtime */
            g_pOsd->osdRect.x = 0;
            g_pOsd->osdRect.y = 0;
            g_pOsd->osdRect.width = formatInfo.digitalWidth; 
            g_pOsd->osdRect.height = formatInfo.digitalHeight;
            /* Create the FrameBuffer */
            NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
            createSettings.pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
            createSettings.width = g_pOsd->osdRect.width; 
            createSettings.height = g_pOsd->osdRect.height;
			createSettings.heap = NEXUS_Platform_GetFramebufferHeap(0);
            g_pOsd->hFramebuffer = NEXUS_Surface_Create(&createSettings);
            if (g_pOsd->hFramebuffer == NULL) {
                /* Couldn't create the frame buffer */
                return BERR_TRACE(NOT_OK);
            }

            /* Create the BackBuffer */
            NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
            createSettings.pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
            createSettings.width = g_pOsd->osdRect.width; 
            createSettings.height = g_pOsd->osdRect.height;
			/*Only name is separated. If Area/Surface is required at the same time, we need to separate backbuffer*/
			if((bool)BSPCFG_FEATURE_SUPPORT(Area) == TRUE){
				g_pOsd->hBackbufferArea= NEXUS_Surface_Create(&createSettings);
				if (g_pOsd->hBackbufferArea == NULL) {
					/* Couldn't create the frame buffer */
					return BERR_TRACE(NOT_OK);
				}
				/* Fill the backbuffer with background color */
				rc = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hBackbufferArea, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR);
				if (rc) {rc = BERR_TRACE(rc);}
			}
			
            /* Create the StillPlane */
            NEXUS_Surface_GetDefaultCreateSettings(&createSettings);
            createSettings.pixelFormat = NEXUS_PixelFormat_eA8_Y8_Cb8_Cr8;
            createSettings.width = g_pOsd->osdRect.width; 
            createSettings.height = g_pOsd->osdRect.height;
            g_pOsd->hStillplane = NEXUS_Surface_Create(&createSettings);
            if (g_pOsd->hStillplane == NULL) {
                /* Couldn't create the frame buffer */
                return BERR_TRACE(NOT_OK);
            }
            /* Fill the framebuffer with background color */
            rc = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hFramebuffer, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED);
            if (rc) {rc = BERR_TRACE(rc);}
            /* Fill the StillPlan with background color */
			rc = BCMOSD_P_FillRect(g_pOsd->hGfx2d, g_pOsd->hStillplane, &g_pOsd->osdRect, BCMOSD_P_BACKGROUND_COLOR_ALPHA_MULTIPLIED);
			if (rc) {rc = BERR_TRACE(rc);}

        }
        /* Configure the graphics display */
        NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
        graphicsSettings.enabled = true;
        graphicsSettings.position.width = g_pOsd->osdRect.width;
        graphicsSettings.position.height = g_pOsd->osdRect.height;
        graphicsSettings.clip = graphicsSettings.position;

        /* These settings are critical to correctly blending with our single 
        gfx plane. 
        */
        graphicsSettings.sourceBlendFactor = NEXUS_CompositorBlendFactor_eConstantAlpha; /* graphics */
        graphicsSettings.destBlendFactor = NEXUS_CompositorBlendFactor_eInverseSourceAlpha; /* video */
        graphicsSettings.constantAlpha = 0xFF;

        graphicsSettings.frameBufferCallback.callback = BCMOSD_P_FramebufferCallback;
        graphicsSettings.frameBufferCallback.context = g_pOsd;
        graphicsSettings.frameBufferCallback.param = 0;
        rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
        if (rc) {rc = BERR_TRACE(rc);}
        if(g_pOsd->bIsSimulDisplay)
        {
            NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            graphicsSettings.enabled = true;
            graphicsSettings.position.width = g_pOsd->osdRect.width;
            graphicsSettings.position.height = g_pOsd->osdRect.height;
            graphicsSettings.clip = graphicsSettings.position;

            /* These settings are critical to correctly blending with our single 
            gfx plane. 
            */
            graphicsSettings.sourceBlendFactor = NEXUS_CompositorBlendFactor_eConstantAlpha; /* graphics */
            graphicsSettings.destBlendFactor = NEXUS_CompositorBlendFactor_eInverseSourceAlpha; /* video */
            graphicsSettings.constantAlpha = 0xFF;
            rc = NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
	      if (rc) {rc = BERR_TRACE(rc);}
        }
        
        /* Attach the framebuffer to the display. This first call should be
        blocking
        */
        rc = NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hSdDisplay, g_pOsd->hFramebuffer);
        if (rc) {rc = BERR_TRACE(rc);}
        if(g_pOsd->bIsSimulDisplay)
        {
            rc = NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hHdDisplay, g_pOsd->hFramebuffer);
            if (rc) {rc = BERR_TRACE(rc);}
        }
    }
    return hdiStatus;
}

/****************************************************************************
    Set the operating mode of the graphics driver
****************************************************************************/
HDI_STATUS
BCMOSD_SetOperatingMode(OPERATING_MODES mode)
{
    HDI_STATUS hdiStatus = OK;
    NEXUS_GraphicsSettings graphicsSettings, graphicsHdmiSettings;

    BDBG_MSG(("BCMOSD_SetOperatingMode %d", mode));

    NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
    if(g_pOsd->bIsSimulDisplay)
    {
        NEXUS_Display_GetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsHdmiSettings);
    }    
    switch (mode) {
        case NORMAL_MODE:
            graphicsSettings.enabled = true;
            NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
            if(g_pOsd->bIsSimulDisplay)
            {
                graphicsHdmiSettings.enabled = true;
                NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            }
            /* When disabling graphics, Nexus clears the framebuffer. Reset it */
            NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hSdDisplay, g_pOsd->hFramebuffer);
            if(g_pOsd->bIsSimulDisplay)
            {
                NEXUS_Display_SetGraphicsFramebuffer(g_BspCfgHandles.hHdDisplay, g_pOsd->hFramebuffer);
            }
            break;
        case STANDBY_MODE:
            graphicsSettings.enabled = false;
            NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hSdDisplay, &graphicsSettings);
            if(g_pOsd->bIsSimulDisplay)
            {
                graphicsHdmiSettings.enabled = false;
                NEXUS_Display_SetGraphicsSettings(g_BspCfgHandles.hHdDisplay, &graphicsSettings);
            }
            break;
        case SHUTDOWN_MODE:
            hdiStatus = HARDWARE_RESTRICTION;
            break;
        default:
            hdiStatus = PARAMETER_ERROR;
            break;
    }
    
    return hdiStatus;
}


