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
*  File Name       : davinci_compositor.c
*  Description     : It contains compositor functions
*  Author          : MHCGraphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
********************************************************************************************** */
#include <string.h>
#include <ucos.h>
#include <blitter.h>
#include <common.h>
#include <surface.h>
#include "coretask.h"  /* For driver_sync_sem */
#include "davinciconfig.h"
#include "apitype.h"
#include "apigui.h"

#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "cdi_init.h"
#include "cdi_blitter.h"
#include "apigui32.h"
#include "graphicobject.h"
#ifdef FEATURE_ANIMAGIK
#include "axtype.h"
#include "davincianimagik.h"
#endif /* FEATURE_ANIMAGIK */
#include "osdrenderingmode.h"
#include "cdi_animagik.h"
#include "cdi_surface.h"
#include "genutil.h"
#include "plane.h"
#include "dal_plane.h"
#include "davinciplane.h"
#include "davinci_compositor.h"
#include "davinciapi.h"
#include "davinci_profiling.h"
#ifdef ENABLE_GRAPHICS_PROFILING
#include "apirtc.h"
#endif
#include "davinciglob.h"    /*hdiTransition_Lock*/
#include "cdi_blender.h"
#include "osdflip.h"
#include "dal_plane.h"
#include "blit_list.h"
#include "blender.h"

#include "davinci_framegrabber.h"

#ifdef REFRESHTASK_ASYN_IFRAME_DECODE
#include "stillplane.h" /*Asynchronous iframe decoding */
#endif
#include "davinciintraheader.h"

#if defined(ENABLE_CMAF_LOGS)
#include <syslog.h>
#endif /* ENABLE_CMAF_LOGS */

#ifndef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
extern BlitterBufferEx* stillplane_getPlaneBlitterBufferEx(void);
#endif
#ifdef FEATURE_ANIMAGIK
extern AX_ERROR_CODE AXUtil_GetIntersectionRectangle(_in_ AX_RECT src1Rect, _in_ AX_RECT src2Rect, _out_ AX_RECT *intersectRect, _out_ AX_BOOL *areIntersected);
#endif /* FEATURE_ANIMAGIK */

#ifdef GRAPHICS_SET_CPU_AFFINITY_TO_OSDREFRESH_TASK
/*This has been added here since there is a Intermittent hang issue at bootup, if OSDRefresh task's affinity was set to "AUTO" at the time of task creation at bootup.
BackGround: In tatasky, in dual-core(7356), CPU profiling has been done and found that moving OSDRefresh task to "AUTO" affinity is showing better multi core utilization.
This profiling has been done and confirmed by Relix and Satish as part of VOD improvemnts*/
extern void OSThreadSetAffinity(int cpus_to_use);
#endif

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
#include "egladapter.h"
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#ifdef DAVINCI_SHOW_FPS_COUNTER
#include "fps.h"
FPS compositorFps = { 0 };
#endif
#ifdef GRAPHICS_CANVAS_DUMP
#include "canvasdump.h"
#endif

#define NUM_STEREO_HALVES 2

/* Composite Plane Macros - Start */
#define COMPDATA_UTIL_POPULATE_BLIT_OP(src1, dst, pcolor, pglobal_blend_factor, pblend_rule, pblitMode, compData)\
{ \
    BOOLEAN batchBlitStatus = BlitterList_IsBegin(); \
    if(batchBlitStatus == TRUE) \
    {  \
        DavinciBlitBufferOp dvBlitBufOp = {0}; \
        dvBlitBufOp.srcBuf = src1; \
        dvBlitBufOp.dstBuf = dst; \
        dvBlitBufOp.opArea = &compData->opArea; \
        dvBlitBufOp.color = pcolor; \
        dvBlitBufOp.blend_rule = pblend_rule; \
        dvBlitBufOp.operation = pblitMode; \
        dvBlitBufOp.global_blend_factor = pglobal_blend_factor; \
        rc |= BlitterList_AddOperation (&dvBlitBufOp, NULL, NULL); \
    ++(compData->num_of_ops); \
    } \
}

#define ASSIGN_DIRTYRECT_TO_OPAREA(compData)\
{\
        compData->opArea.dstArea.position.x = compData->opArea.src1Area.position.x  = compData->currentDirtyRect.x;\
        compData->opArea.dstArea.position.y = compData->opArea.src1Area.position.y  = compData->currentDirtyRect.y;\
        compData->opArea.dstArea.dimension.width = compData->opArea.src1Area.dimension.width = compData->currentDirtyRect.width;\
        compData->opArea.dstArea.dimension.height = compData->opArea.src1Area.dimension.height = compData->currentDirtyRect.height;\
}

#define IS_VIDEO_RUNNING_IN_FULLSCREEN (getViewportWindowWidth() == osdresolution_getInputScreenWidth()&& getViewportWindowHeight() == osdresolution_getInputScreenHeight())

#define SUBTITLE_IN_FULLSCREEN (getViewportWindowWidth() == osdresolution_getInputScreenWidth() && getViewportWindowHeight() == (osdresolution_getInputScreenHeight()-4))
/* Macro to check whether subtitle needs to be shown in PIG window*/
#define IS_SUBTITLE_IN_PIG_WINDOW ((isVideoWindowSet() && isVideoplaneEnabled() && !SUBTITLE_IN_FULLSCREEN)? TRUE: FALSE)
#define IS_HDASSET_ON_PRIMARY_SDSURFACE ((isInputResolutionHD() && isSDOSDConfigured())?TRUE:FALSE)
#define IS_PRIMARY_HDSURFACE_CONFIGURED (((isInputResolutionSD() && isHDOSDConfigured()) || (isInputResolutionHD() && isHDOSDConfigured()))?TRUE:FALSE)
#define IS_STILLPLANE_COMPOSITION_REQUIRED ( \
    (                                        \
        surface_isStillplaneEnabled() &&     \
        (                                    \
            (f_stillplaneZorder == STILLPLANE_ZORDER_ABOVE_VIDEO) ||     \
            (                                \
                (f_stillplaneZorder == STILLPLANE_ZORDER_BEHIND_VIDEO) && \
                (!isVideoplaneEnabled() || (isVideoplaneEnabled()  && !IS_VIDEO_RUNNING_IN_FULLSCREEN)) \
            )                                \
        )                                    \
    )                                        \
    ? TRUE:FALSE                             \
)
/* Composite Plane Macros - END */
#define MARK_FULL_SCREEN_DIRTY \
{\
    DavinciRect dirtyRect;\
    dirtyRect.x = 0;\
    dirtyRect.y = 0;\
    dirtyRect.width = osdresolution_getInputScreenWidth();\
    dirtyRect.height = osdresolution_getInputScreenHeight();\
    genutil_setCurrentDirtyRect(dirtyRect);\
    genutil_setDirtyRectUpdatedCount(1);\
}

#if defined(GRAPHICS_SYNC_REFRESH_FLIP_MODEL) || defined(GRAPHICS_SYNC_REFRESH_BLIT_MODEL)
#define VSYNC_WAIT_VARIABLE_DECLARATION ULONG vsyncStartTime = 0,vsyncEndTime = 0, vsyncWaitTime =0;
#define VSYNC_CAPTURE_START_TIME_IN_MS  vsyncStartTime = OSTimeGetInMilliSecs();
#define VSYNC_CAPTURE_WAIT_TIME_IN_MS   \
                                                                            vsyncEndTime = OSTimeGetInMilliSecs();\
                                                                            vsyncWaitTime = vsyncEndTime - vsyncStartTime;
#define VSYNC_SET_MINIMUM_WAIT_TIME_TO_REFRESHTASK  \
                                                                                                    if (vsyncWaitTime < GRAPHICS_OSDREFRESHTASK_MIN_WAIT_TIME_IN_MS)\
                                                                                                    {\
                                                                                                        Compositor_SetOSDRefershSleepTimeInMilliseconds(GRAPHICS_OSDREFRESHTASK_MIN_WAIT_TIME_IN_MS - vsyncWaitTime);\
                                                                                                    }
#else
#define VSYNC_WAIT_VARIABLE_DECLARATION
#define VSYNC_CAPTURE_START_TIME_IN_MS
#define VSYNC_CAPTURE_WAIT_TIME_IN_MS
#define VSYNC_SET_MINIMUM_WAIT_TIME_TO_REFRESHTASK
#endif

/*
* DavinciCompositorData structure holds the necessary information required for
* compositing. CompositorData is used by render_osd_surface_rect and all the
* compositor utility functions.
*/
typedef struct tagDavinciCompositorData
{

    BlitterBufferEx dynSrcbuff[MAX_GRAPHIC_OBJECTS_ALLOWED];
    uint32_t num_of_ops;
    uint8_t dynamicBufferCnt;

    DavinciRect currentDirtyRect;

    DavinciStereoscopicOSDRenderingModel curS3DModel;
    DavinciOSDRenderingMode curOSDMode;

    OperationArea opArea;
    OperationArea opAreaStereoHalf[NUM_STEREO_HALVES];
}DavinciCompositorData;

typedef enum tagPrimarySurfaceId
{
    PRIMARY_SURFACE_HD=0,
    PRIMARY_SURFACE_SD,
    PRIMARY_SURFACE_LASTVALUE
}DavinciPrimarySurfaceType;

PROFILING_REFRESH_TASK_GLOBAL_VARIABLE_DECL;

/********************************STATIC VARIABLES DECL**********************************************/

static OperationArea  ip_screen_opArea = {{{0}}}, op_screen_opArea,ip_op_Screen_opArea = {{{0}}};
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
static DavinciRect  f_dirtyRectPrev = {0,0,0,0};
#endif
static uint8_t f_OSDRefershSleepTimeInMilliseconds;
/********************************STATIC VARIABLES DECL END*********************************************/

/*******************FUNCTION PROTOTYPES*****************************************************/
void OSDRefreshTask(void *p);

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
static void updatePrevBBDirtyArea(DavinciCompositorData *compData);
static void updatePrimarySurfaceAfterHDViweportFlip(void);
#endif
#ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL
static void updatePrimarySurfaceAfterHDBlenderVSync(void);
#endif
static int32_t f_stillplaneZorder = STILLPLANE_ZORDER_BEHIND_VIDEO; /* legacy behavior by default*/
static DavinciCompositorData compositorData = {{{0}}};

static int32_t CdiS3DPopulateBlitterOperations(BlitterBufferEx* src1, BlitterBufferEx* dst,
                                            uint32_t color,uint8_t global_blend_factor,uint32_t blend_rule,
                                            uint32_t blitMode, DavinciCompositorData *compData);

/**
*  To clear the backbuffer if still plane is not composited. Called from compositePlanes()
*
* @param  *compData -Pointer to the compositor data.
* @return  STATUS  - Status of the operation.
*
*/
static int32_t CdiClearBackBufferDirtyRectArea(DavinciCompositorData *compData);

#ifdef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
/**
*  To composite the iframe surface content on Back buffer.
*
* @param  *compData -Pointer to the compositor data.
* This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t CdiCompositeIFrameSurfaceOnBackbuffer(DavinciCompositorData *compData);

#else
/**
*  To composite the still plane on Back buffer.
*
* @param  *compData -Pointer to the compositor data.
* This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t CdiCompositeStillplaneOnBackbuffer(DavinciCompositorData *compData);

#endif


/**
*  To clear the quarter video area in PIG window mode. This area is cleared only in normal mode.
*  In stereoscopic 3d mode, this is not cleared hence quarter video is not displayed.
*
* @param  *compData -Pointer to the compositor data.
* This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t clearBackBufferQuarterVideoArea(DavinciCompositorData *compData);


#ifdef FEATURE_ANIMAGIK
#ifndef FEATURE_ANIMAGIK_V3
BOOLEAN isAnimationPlaneRefreshRequired(AX_REFRESH_FLAG animationPlaneRefreshStatus);

/**
* To composite animations on Back buffer if there is an animation plane.
*
* @param  *compData -Pointer to the compositor data.
This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t CdiCompositeAnimationOnBackbufferFromAnimPlane(DavinciCompositorData * compData);

#endif
/**
* To composite animations on Back buffer.
*
* @param  *compData -Pointer to the compositor data.
This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t CdiCompositeAnimationOnBackbuffer(DavinciCompositorData *compData, DavinciDynamicPlaneNode *plane);

int32_t DAL_PopulateAnimationData(BlitterBufferEx* srcBuf,
                                  BlitterBufferEx* dstBuf, OperationArea* opArea,
                                  uint32_t color, uint8_t global_blend_factor,
                                  uint32_t blend_rule, uint32_t operation,
                                  DavinciCanvas *srcCanvasToRelease,
                                  DavinciCanvas *dstCanvasToRelease);
#endif

/*
 * GRAPHICS_SYNC_REFRESH_BLIT_MODEL will work only if the FEATURE_ANIMAGIK is used.
 * Since this feature is not dependent on Animagik moving it out of the Feature Animagik
 */
#ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL
extern int HDI2CDIBlenderWaitForHDBlenderVSync(int vSyncCount);
#endif


#ifdef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
/**
*  This function takes care of final blitting the of HD OSD to primary SD Surface
*
* @param  *compData -Pointer to the compositor data.
This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t CdiRenderHDOSDToPrimarySDSurface(DavinciCompositorData *compData);
#endif

/**
*  This function takes care of final blitting the of HD OSD to primary SD Surface
*
* @param  *compData -Pointer to the compositor data.
This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t CdiRenderSDOSDToPrimarySDSurface(DavinciCompositorData *compData);

/**
*  This function takes care of final blitting the of HD/SD OSD to primary HD Surface
*
* @param  *compData -Pointer to the compositor data.
This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t updatePrimaryHD( DavinciCompositorData *compData);

/**
*  This function takes care of final blitting the of HD/SD OSD to primary SD Surface
*
* @param  *compData -Pointer to the compositor data.
This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t updatePrimarySD( DavinciCompositorData *compData);

/**
* To Initialize all the members  of DavinciCompositorData structure
*
* @param  *compData -Pointer to the data to be initialized.
This data is used throughout the composition process (OSDRefreshTask).
* @return  STATUS  - Status of the operation.
*
*/
static int32_t initializeCompositorData(DavinciCompositorData *compData);

/**
*    Utility function to calculate the opArea for for blitting to primary surface in normal OSD rendering mode.
*
* @param  *compData -Pointer to the compositor data. New opArea is calculated and updated in the compData.
*                    This data is used throughout the composition process (OSDRefreshTask).
* @param  propRect - The propRect calculated based on the new output screen dimensions.
* @param  primSurfType - Id to know whether it primary HD or primary SD.
* @return  STATUS  - Status of the operation.
*
*/
static int32_t updateOpAreaForPrimSurfaceInNormalMode(DavinciCompositorData * compData, GenUtilProportionateRect * propRect, DavinciPrimarySurfaceType primSurfType);



/**
* Utility function to check whether still plane needs to be composited or not.
*
* @param   void    - Pointer to the variable for the function to return the current model.
* @return  BOOLEAN  - Status of the operation.
*
*/

/**
*   Utility function to calculate the opArea for compositing in BackBuffer in stereoscopic two view OSD rendering mode.
*
* @param  *compData -Pointer to the compositor data. New opArea is calculated and updated in the compData.
*                    This data is used throughout the composition process (OSDRefreshTask).
* @param  planeType - Based on this planeType, disparity value is applied while compositing.
*
* @return  STATUS  - Status of the operation.
*
*/
static int32_t updateOpAreaForBBInStereoPerPlaneDepthModel(DavinciCompositorData * compData, DavinciPlaneType planeType);

/**
*    Utility function to calculate the opArea for for blitting to primary surface in normal OSD rendering mode.
*
* @param  *compData -Pointer to the compositor data. New opArea is calculated and updated in the compData.
*                    This data is used throughout the composition process (OSDRefreshTask).
* @param  propRect - The propRect calculated based on the new output screen dimensions.
* @param  primSurfType - Id to know whether it primary HD or primary SD.
* @return  STATUS  - Status of the operation.
*
*/
static int32_t updateOpAreaForPrimSurfaceInStereoSameDepthForPlanesModel(DavinciCompositorData * compData, GenUtilProportionateRect * propRect, DavinciPrimarySurfaceType primSurfType);

static int32_t compositePlanes(void);
static int32_t CdiCompositeSurfacePlaneOnBackbuffer(DavinciCompositorData * compData, DavinciDynamicPlaneNode *plane);
static int32_t CdiCompositeColorPlaneOnBackbuffer(DavinciCompositorData * compData, DavinciDynamicPlaneNode *plane);

/* Graphic-Object specific  API's for rendering */
static void updateGlobalDirtyRectSuitableForAllPlanes(void);  /* TODO:Check if return type is void or int b4 delivery */
static uint8_t getSrcAndDestRectForCurentResolution(DavinciRect dirtyRect, DavinciPlaneWindow *planeWindow, DavinciRect *outPutDestRect, DavinciRect *outPutSrcRect);
static void adjustCurrentRectForProportinatePlaneRect( DavinciRect dirtyRect, DavinciPlaneWindow *planeWindow , DavinciRect *outPutSrcRect );
#ifdef ENABLE_SHOW_SCREEN_REFRESH
static void showScreenRefresh(DavinciCompositorData *compData);
#endif
static int32_t compositeLoadingPlane(void);

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
static int32_t CdiCompositeStreamPlaneOnBackbuffer(DavinciCompositorData * compData, DavinciDynamicPlaneNode *plane);
static BOOLEAN isXEGLPlaneRefreshRequired(void);
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
static BlitterBufferEx* getPrimarySurfaceHDExToUpdate(void);
static uint8_t Compositor_GetOSDRefershSleepTimeInMilliseconds(void);
static void Compositor_SetOSDRefershSleepTimeInMilliseconds(uint8_t OSDRefershSleepTimeInMilliseconds);
static void Compositor_ResetOSDRefershSleepTimeInMilliseconds(void);
/******************************* FUNCTION PROTOTYPES END ***************************************/

#ifdef FEATURE_ANIMAGIK
int32_t DAL_PopulateAnimationData(BlitterBufferEx* srcBuf,
                                  BlitterBufferEx* dstBuf, OperationArea* opArea,
                                  uint32_t color, uint8_t global_blend_factor,
                                  uint32_t blend_rule, uint32_t operation,
                                  DavinciCanvas *srcCanvasToRelease,
                                  DavinciCanvas *dstCanvasToRelease)
{
    BOOLEAN batchBlitStatus = BlitterList_IsBegin();
    DavinciCompositorData *compData = &compositorData;
    int32_t rc = ERR_DAVINCI_OK;
    if(batchBlitStatus == TRUE)
    {
        DavinciBlitBufferOp dvBlitBufOp = {0};
        dvBlitBufOp.srcBuf = srcBuf;
        dvBlitBufOp.dstBuf = dstBuf;
        dvBlitBufOp.opArea = opArea;
        dvBlitBufOp.color = color;
        dvBlitBufOp.blend_rule = blend_rule;
        dvBlitBufOp.operation = operation;
        dvBlitBufOp.global_blend_factor = global_blend_factor;
        rc |= BlitterList_AddOperation (&dvBlitBufOp, srcCanvasToRelease, dstCanvasToRelease);
    }
    ++(compData->num_of_ops);
    return rc;
}
#endif /* FEATURE_ANIMAGIK */

#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
static BOOLEAN isXEGLPlaneRefreshRequired(void)
{
    int32_t isRefreshRequired = FALSE;
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
    EGLint streamState;

    DBG((CVR_FRQ, MOD_REF, ">>isXEGLPlaneRefreshRequired"));

    appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    while (appPlaneGroup != NULL)
    {
        plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
        while (plane != NULL)
        {
            switch (plane->type)
            {
                case PLANE_TYPE_XEGL_STREAM:
                {
                    DBG((CVR_FRQ, MOD_REF, " isXEGLPlaneRefreshRequired()::  stream 0x%p",plane->data.xeglStreamPlane.xeglStream));
                    if( EGLAD_STATUS_OK == EGLAdapter_QueryStream(plane->data.xeglStreamPlane.xeglStream, XEGL_STREAM_STATE, &streamState))
                    {
                        if(streamState == XEGL_STREAM_STATE_NEW_FRAME_AVAILABLE)
                        {
                            DBG((CVR_FRQ, MOD_REF, " isXEGLPlaneRefreshRequired():: XEGL_STREAM_STATE_NEW_FRAME_AVAILABLE "));
                            isRefreshRequired = TRUE;
                        }
                    }
                    else
                    {
                        DBG((CVR_ERR, MOD_REF, "EGLAdapter_QueryStream() failed"));
                    }
                }
                break;

                default:
                break;
            }
            plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
        }
        appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    }

    DBG((CVR_FRQ, MOD_REF, "<<isXEGLPlaneRefreshRequired: "));
    return isRefreshRequired;
}
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

/*
######################### updateGlobalDirtyRectSuitableForAllPlanes ################################

Every Client Visible Plane, Subtitle Plane, Fingerprints Plane etc update the DirtyRect
Two scenarions:
1) There is only update becuase of single client.
2) There is update because of multiple clients.

In both the scenarios it effects all the clients , since all the clients will be be recomposed
on every refresh.
It is required to identfy a new global rect which suits composition of all the planes.
so that once the src rect for a client plane is identifed it leads to a perfect rect
There is no loss of pixels or fraction division.

1) Traverse the entire plane group.
2) Identify the visible plane of individual groups.
3) For Current global rect , identfy the source rect of plane for compostion
	During this activty if the global rect could be enlarged/increased
	If it does not fit to get perfect src rect
4) If global rect is not suitable and needs to be updated, update the global rect.
5) If global rect is updated repeat the above steps from the beginning.
6) Repeat the above steps till we get a gloal rect which is suitable for all planes.

Disable AnisotropicFiltering calculation temporarley since it increases height
of Global rect height by 8 , which is currently not required and also if added
the expected global rect will differ and will impact perfect source rect of each plane.

######################### updateGlobalDirtyRectSuitableForAllPlanes ################################
*/

static void updateGlobalDirtyRectSuitableForAllPlanes(void)
{
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;
    uint32_t dirtyRectModified = FALSE;
    DavinciPlaneWindow planeWindow = {{0}};

    setDavinciAnisotropicFilteringStatus(FALSE);
    do
    {
        DBG((CVR_FRQ, MOD_REF, "updateGlobalDirtyRectSuitableForAllPlanes Enter \n"));
        appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
        dirtyRectModified = FALSE;

        while(appPlaneGroup != NULL)
        {
            plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
            while (plane != NULL)
            {
                DavinciRect newGlobalRect = {0};
                DavinciRect currentGlobalRect = genutil_getCurrentDirtyRect();

                if ((plane->type == PLANE_TYPE_SURFACE) || (plane->type == PLANE_TYPE_XEGL_STREAM))
                {
                    if (plane->type == PLANE_TYPE_SURFACE)
                    {
                        planeWindow.input.x = plane->data.surfacePlane.surface.input.x;
                        planeWindow.input.y = plane->data.surfacePlane.surface.input.y;
                        planeWindow.input.width = plane->data.surfacePlane.surface.input.w;
                        planeWindow.input.height = plane->data.surfacePlane.surface.input.h;

                        planeWindow.output.x = plane->data.surfacePlane.surface.output.x;
                        planeWindow.output.y = plane->data.surfacePlane.surface.output.y;
                        planeWindow.output.width = plane->data.surfacePlane.surface.output.w;
                        planeWindow.output.height = plane->data.surfacePlane.surface.output.h;

                        adjustCurrentRectForProportinatePlaneRect(currentGlobalRect, &planeWindow, &newGlobalRect);
                    }
                    else
                    {
                        adjustCurrentRectForProportinatePlaneRect(currentGlobalRect, &plane->planeWindow, &newGlobalRect);
                    }

                    if( (currentGlobalRect.x != newGlobalRect.x) || (currentGlobalRect.y != newGlobalRect.y) ||
                        (currentGlobalRect.width != newGlobalRect.width) || (currentGlobalRect.height != newGlobalRect.height))
                    {

                            dirtyRectModified = TRUE;
                            CDI_Update_DirtyRect(newGlobalRect);
                            /* Restart the calculation from first */
                            break;

                    }
                }
                plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
            }
            appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
        }
    }while(dirtyRectModified == TRUE);
    DBG((CVR_FRQ, MOD_REF, "updateGlobalDirtyRectSuitableForAllPlanes Exit \n"));
    setDavinciAnisotropicFilteringStatus(TRUE);
}

static int32_t CdiS3DPopulateBlitterOperations(BlitterBufferEx* src1, BlitterBufferEx* dst,
                                            uint32_t color,uint8_t global_blend_factor,uint32_t blend_rule,
                                            uint32_t blitMode, DavinciCompositorData *compData)
{
    BOOLEAN batchBlitStatus = BlitterList_IsBegin();
    int32_t rc = ERR_DAVINCI_OK;
    int32_t i =0;

    for (i = 0; i < NUM_STEREO_HALVES; i++)
    {
        if(batchBlitStatus == TRUE)
        {
            DavinciBlitBufferOp dvBlitBufOp = {0};

            dvBlitBufOp.srcBuf = src1;
            dvBlitBufOp.dstBuf = dst;
            dvBlitBufOp.opArea = &compData->opAreaStereoHalf[i];
            dvBlitBufOp.color = color;
            dvBlitBufOp.blend_rule = blend_rule;
            dvBlitBufOp.operation = blitMode;
            dvBlitBufOp.global_blend_factor = global_blend_factor;

            rc |= BlitterList_AddOperation (&dvBlitBufOp, NULL, NULL);
        }
        ++(compData->num_of_ops);
    }

    return rc;
}

static int32_t initializeCompositorData(DavinciCompositorData *compData)
{
    if (compData == NULL)
    {
        return ERR_DAVINCI_BADPARAM;
    }

    memset(compData, 0, sizeof(*compData));

    compData->currentDirtyRect = genutil_getCurrentDirtyRect();
    if (compData->currentDirtyRect.width <= 0 ||compData->currentDirtyRect.height <= 0)
    {
        DBG((CVR_FRQ, MOD_REF, "#Invalid Dirty Rectangle, doing full refresh # compData->currentDirtyRect.x is %d compData->currentDirtyRect.y is %d compData->currentDirtyRect.width is %d compData->currentDirtyRect.height is %d\n",compData->currentDirtyRect.x,compData->currentDirtyRect.y,compData->currentDirtyRect.width,compData->currentDirtyRect.height));

        compData->currentDirtyRect.x = compData->currentDirtyRect.y = 0;
        compData->currentDirtyRect.width = osdresolution_getInputScreenWidth();
        compData->currentDirtyRect.height = osdresolution_getInputScreenHeight();
    }
    /*TODO:rm*/
    DBG((CVR_FRQ, MOD_REF, "compData->currentDirtyRect.x is %d compData->currentDirtyRect.y is %d compData->currentDirtyRect.width is %d compData->currentDirtyRect.height is %d\n",compData->currentDirtyRect.x,compData->currentDirtyRect.y,compData->currentDirtyRect.width,compData->currentDirtyRect.height));

    compData->curS3DModel = OSDRenderingMode_S3DGetRenderingModel();

    OSDRenderingMode_GetMode(&compData->curOSDMode);

    /*
       Reasons for taking the entire horizontal strip in per plane depth model.
    1. In stereoscopic per plane depth model the planes can be at any disparity, so the backbuffer area to which the contents are copied varies.
       It depend upon the propRect values that we get from the propRect of   (width/2- disparity)
    2. The union  of dirtyRects in both stereoscopic halves come upto almost the horizontal width.
    3. To avoid the 1 pixel floating point error which can happen in the case of logical planes.
    */
    if (compData->curS3DModel == MODEL_PER_PLANE_DEPTH)
    {
        compData->currentDirtyRect.x = 0;
        compData->currentDirtyRect.width = osdresolution_getInputScreenWidth();
    }

    return ERR_DAVINCI_OK;
}

#ifdef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER

static int32_t CdiCompositeIFrameSurfaceOnBackbuffer(DavinciCompositorData *compData)
{
    int32_t rc = ERR_DAVINCI_OK;
    BlitterBufferEx *backbuffExPtr = NULL;
    IframeParameters iframeParameters = {0};
    DavinciRect srcRect = {0};
    DavinciRect outPutDestRect = {0};
    BlitterBufferEx *iframesurfacebuffExPtr = iframesurface_getSurfaceBlitterBufferEx();

    backbuffExPtr = init_getPointerToBackbuffEx();
    /* Stereoscopic Per plane depth mode */
    if (compData->curS3DModel == MODEL_PER_PLANE_DEPTH)
    {
        rc |= updateOpAreaForBBInStereoPerPlaneDepthModel(compData, DAVINCI_PLANE_TYPE_OSD);
        rc |= CdiS3DPopulateBlitterOperations(iframesurface_getSurfaceBlitterBufferEx(), backbuffExPtr, 0, ALPHA_MAX, 0, BLITTER_OPERATION_RESIZE_AREA, compData);
    }
    else  /* Normal mode or Stereoscopic Same depth for planes mode */
    {
        ASSIGN_DIRTYRECT_TO_OPAREA(compData)
        COMPDATA_UTIL_POPULATE_BLIT_OP(iframesurfacebuffExPtr, backbuffExPtr, 0, ALPHA_MAX, 0,BLITTER_OPERATION_COPY_AREA /*BLITTER_OPERATION_RESIZE_AREA*/, compData)
    }
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "CdiCompositeIFrameSurfaceOnBackbuffer() failed,  retVal = %d\n", rc));
    }
    return rc;
}

#else

static int32_t CdiCompositeStillplaneOnBackbuffer(DavinciCompositorData *compData)
{
    int32_t rc = ERR_DAVINCI_OK;
    BlitterBufferEx *backbuffExPtr = NULL;
    BlitterBufferEx *stillplaneBuffExPtr = NULL;

    stillplaneBuffExPtr = stillplane_getPlaneBlitterBufferEx();
    backbuffExPtr = init_getPointerToBackbuffEx();
    /* Stereoscopic Per plane depth mode */
    if (compData->curS3DModel == MODEL_PER_PLANE_DEPTH)
    {
        rc |= updateOpAreaForBBInStereoPerPlaneDepthModel(compData, DAVINCI_PLANE_TYPE_OSD);
        rc |= CdiS3DPopulateBlitterOperations(stillplaneBuffExPtr, backbuffExPtr, 0, ALPHA_MAX, 0, BLITTER_OPERATION_RESIZE_AREA, compData);

    }
    else  /* Normal mode or Stereoscopic Same depth for planes mode */
    {
        ASSIGN_DIRTYRECT_TO_OPAREA(compData)
        COMPDATA_UTIL_POPULATE_BLIT_OP(stillplaneBuffExPtr, backbuffExPtr, 0, ALPHA_MAX, 0, BLITTER_OPERATION_COPY_AREA, compData)

    }

    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "CdiCompositeStillplaneOnBackbuffer() failed,  retVal = %d\n", rc));
    }
    return rc;
}

#endif

static int32_t CdiComposePlanesOnBackbuffer(DavinciCompositorData *compData)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciDynamicPlaneNode *plane = NULL;
    DavinciApplicationPlaneGroup *appPlaneGroup = NULL;

    DBG((CVR_FRQ, MOD_REF, ">>CdiComposePlanesOnBackbuffer:\n"));

    appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    while (appPlaneGroup != NULL)
    {
        plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
        while (plane != NULL)
        {
            switch (plane->type)
            {
                case PLANE_TYPE_SURFACE:
                        rc = CdiCompositeSurfacePlaneOnBackbuffer(compData, plane);
                        if (rc != ERR_DAVINCI_OK)
                        {
                            DBG((CVR_ERR, MOD_REF, "CdiCompositeSurfacePlaneOnBackbuffer() failed,  retVal = %d\n", rc));
                        }
                    break;
                case PLANE_TYPE_COLOR:
                    rc = CdiCompositeColorPlaneOnBackbuffer(compData, plane);
                    if (rc != ERR_DAVINCI_OK)
                    {
                        DBG((CVR_ERR, MOD_REF, "CdiCompositeColorPlaneOnBackbuffer() failed,  retVal = %d\n", rc));
                    }
                    break;
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
                case PLANE_TYPE_XEGL_STREAM:
                    rc = CdiCompositeStreamPlaneOnBackbuffer(compData, plane);
                    if (rc != ERR_DAVINCI_OK)
                    {
                        DBG((CVR_ERR, MOD_REF, "CdiCompositeStreamPlaneOnBackbuffer() failed,  retVal = %d\n", rc));
                    }
                    break;
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */
                default:
                    DBG((CVR_ERR, MOD_REF, "CdiCompositeColorPlaneOnBackbuffer() Invalid plane type"));
                    break;
            }
#ifdef FEATURE_ANIMAGIK
#ifdef FEATURE_ANIMAGIK_V3
        if (animagik_isAnimationBufferDirty() == TRUE) /* FIXME: Even if animation buffer is not dirty, animations need to be composited right?? */
        {
            CdiCompositeAnimationOnBackbuffer(compData, plane);
        }
#endif /*FEATURE_ANIMAGIK_V3*/
#endif /*FEATURE_ANIMAGIK*/
            plane = DavinciPlane_getNextActivePlane(appPlaneGroup);
        }
        appPlaneGroup = DavinciPlane_getNextApplicationPlaneGroup();
    }

    /*TODO:rm */
    DBG((CVR_FRQ, MOD_REF, "<<CdiComposePlanesOnBackbuffer: rc:%d\n",rc));
    return rc;
}

static int32_t CdiCompositeColorPlaneOnBackbuffer(DavinciCompositorData * compData, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect outPutDestRect = {0};
    uint32_t color = 0;
    UBYTE globalAlpha = 0;
    DavinciRect outputWindow = {0};
    BOOLEAN visible = FALSE;

    color = plane->isFrozen ? plane->data.colorPlane.backupData->color : plane->data.colorPlane.color;
    globalAlpha =  plane->isFrozen ? plane->backupData->globalAlpha : plane->globalAlpha;
    outputWindow = plane->isFrozen ? plane->data.colorPlane.backupData->outputWindow : plane->data.colorPlane.outputWindow;
    visible = plane->isFrozen ? plane->data.colorPlane.backupData->visible : plane->data.colorPlane.visible;
    if (visible == TRUE)
    {
        if (compData->curS3DModel == MODEL_PER_PLANE_DEPTH) /* Stereoscopic Per plane depth mode*/
        {
            /*TODO:Color Planes ,for now are not composed on per plane Depth */
            DBG((CVR_FRQ, MOD_REF, "Color Planes ,for now are not composed on per plane Depth\n"));
            return ERR_DAVINCI_BLIT_FAILED;
        }
        else
        {
            if (globalAlpha == 0 && (plane->blitOperation == COMPOSITION_MODE_SHADE))
            {
                return ERR_DAVINCI_OK;
            }
            if (((color >> 24) & 0xFF) == 0x00 && (plane->blitOperation == COMPOSITION_MODE_SHADE))
            {
                return ERR_DAVINCI_OK;  /* Transparent colorplane. */
            }
            if (GenUtil_AreRectanglesIntersecting(compData->currentDirtyRect, outputWindow) != TRUE)
            {
                return ERR_DAVINCI_OK;
            }
            GenUtil_GetIntersectionRectangle(compData->currentDirtyRect, outputWindow, &outPutDestRect);
            compData->opArea.dstArea.position.x = outPutDestRect.x;
            compData->opArea.dstArea.position.y = outPutDestRect.y;
            compData->opArea.dstArea.dimension.width = outPutDestRect.width;
            compData->opArea.dstArea.dimension.height = outPutDestRect.height;
            if (globalAlpha != 255) /* Simulate global blending since SHADE_AREA does not support it */
            {
                uint8_t a, r, g, b;
                a = ((((color >> 24) & 0xFF) * globalAlpha) / 255);
                r = ((((color >> 16) & 0xFF) * globalAlpha) / 255);
                g = ((((color >> 8) & 0xFF)* globalAlpha) / 255);
                b = (((color & 0xFF) * globalAlpha) / 255);
                color = shiftLeft24Bits[a] | shiftLeft16Bits[r] | shiftLeft8Bits[g] | (b);
            }
            COMPDATA_UTIL_POPULATE_BLIT_OP(NULL, init_getPointerToBackbuffEx(), color, 0, BLITTER_ALPHA_BLEND_SRC_OVER, plane->blitOperation, compData)
        }
    }
    return rc;
}

static int32_t CdiCompositeSurfacePlaneOnBackbuffer(DavinciCompositorData * compData, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    CDISurface *surface = NULL;
    BlitterBufferEx planeBuffer = {0};
    DavinciRect outPutDestRect = {0};
    DavinciRect outPutSrcRect = {0};
    UBYTE globalAlpha = plane->isFrozen ? plane->backupData->globalAlpha : plane->globalAlpha;
    uint32_t blitOperation = 0;
    DavinciPlaneWindow planeWindow = {{0}};
    surface = DavinciPlane_getRenderSurfaceFromPlane(plane);
    if (surface == NULL)
    {
        DBG((CVR_ERR, MOD_REF, "surface is NULL \n"));
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "GFX server CdiCompositeSurfacePlaneOnBackbuffer: surface is NULL");
#endif /* ENABLE_CMAF_LOGS */

    }
    if (surface->visible == TRUE)
    {
        if (surface->permanentAlignedPointer != NULL)
        {
            surface->mem[0] = surface->permanentAlignedPointer;
            DBG((CVR_FRQ, MOD_SRV, "Using permanent pointer\n"));
        }
        else
        {
            surface->mem[0] = daVinciHEAP_lock(surface->bmhandle); /* Lock the surface memory.. Released at the end of refresh */
        }

        if (surface->mem[0] == NULL)
        {
            DBG((CVR_ERR, MOD_REF, "surface->mem[0] NULL daVinciHEAP_lock failed \n"));
#if defined(ENABLE_CMAF_LOGS)
            syslog(LOG_INFO, "GFX server CdiCompositeSurfacePlaneOnBackbuffer: surface->mem[0] NULL daVinciHEAP_lock failed");
#endif /* ENABLE_CMAF_LOGS */

        }
        if (compData->curS3DModel == MODEL_PER_PLANE_DEPTH) /* Stereoscopic Per plane depth mode*/
        {
            /*TODO:Dynamic Planes ,for now are not composed on per plane Depth */
            DBG((CVR_FRQ, MOD_REF, "Surface Planes ,for now are not composed on per plane Depth\n"));
           return ERR_DAVINCI_BLIT_FAILED;
        }
        else /* Normal mode or Stereoscopic Same depth for planes mode */
        {
            /* 1. Get the intersection rect with the plane and current dirty rect
            2. Update the opArea src rect with the corresoponding calculated intersection rect and inputwindow
            opArea dst will be same as the intersection rect
            3. populate the blit oprtn.*/

            DBG((CVR_FRQ, MOD_REF, "CdiCompositeSurfacePlaneOnBackbuffer : Dirty Rect: %dx%d at location (%d,%d)\n  ", compData->currentDirtyRect.x, compData->currentDirtyRect.y, compData->currentDirtyRect.width, compData->currentDirtyRect.height));
            planeWindow.input.x = plane->data.surfacePlane.surface.input.x;
            planeWindow.input.y = plane->data.surfacePlane.surface.input.y;
            planeWindow.input.width = plane->data.surfacePlane.surface.input.w;
            planeWindow.input.height = plane->data.surfacePlane.surface.input.h;
            planeWindow.output.x = plane->data.surfacePlane.surface.output.x;
            planeWindow.output.y = plane->data.surfacePlane.surface.output.y;
            planeWindow.output.width = plane->data.surfacePlane.surface.output.w;
            planeWindow.output.height = plane->data.surfacePlane.surface.output.h;
            if (getSrcAndDestRectForCurentResolution(compData->currentDirtyRect, &planeWindow, &outPutDestRect, &outPutSrcRect))
            {
                compData->opArea.dstArea.position.x = outPutDestRect.x;
                compData->opArea.dstArea.position.y = outPutDestRect.y;
                compData->opArea.dstArea.dimension.width = outPutDestRect.width;
                compData->opArea.dstArea.dimension.height = outPutDestRect.height;


                compData->opArea.src1Area.position.x = outPutSrcRect.x;
                compData->opArea.src1Area.position.y = outPutSrcRect.y;
                compData->opArea.src1Area.dimension.width = outPutSrcRect.width;
                compData->opArea.src1Area.dimension.height = outPutSrcRect.height;

                planeBuffer.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
                planeBuffer.buffer.bitmap.pixelFormat = getDALPixelFormat(surface->pixelFormat);
                planeBuffer.buffer.bitmap.data = (uint8_t*)surface->mem[0];
                planeBuffer.buffer.bitmap.clut = NULL;
                planeBuffer.buffer.bitmap.clutPixelFormat = 0;
                planeBuffer.buffer.bitmap.numBytesPerLine = surface->pixWidth * surface->bytes_per_pixel;
                planeBuffer.buffer.bitmap.dimension.width = surface->pixWidth;
                planeBuffer.buffer.bitmap.dimension.height = surface->pixHeight;

                #ifdef GRAPHICS_CANVAS_DUMP
                if (ENABLE_FULL_SCREEN_OSD_DUMP)
                {
                    CANVAS_DBG(("davinci_compositor CdiCompositeSurfacePlaneOnBackbuffer BLITTER_BUFFER_TYPE_EX_BITMAP surface with mem:0x%X pixWidth:%d pixHeight:%d bytes_per_pixel:%d", planeBuffer.buffer.bitmap.data, surface->pixWidth, surface->pixHeight, surface->bytes_per_pixel));
                    CanvasDump_writeImageData(planeBuffer.buffer.bitmap.data, (4*surface->pixWidth * surface->pixHeight), surface->pixWidth, surface->pixHeight, "FS");
                }
                #endif

                if(outPutSrcRect.width == outPutDestRect.width && outPutSrcRect.height == outPutDestRect.height)
                {
                    blitOperation = BLITTER_OPERATION_BLEND_AREA;
                }
                else
                {
                    blitOperation = plane->blitOperation;
                }
                COMPDATA_UTIL_POPULATE_BLIT_OP(&planeBuffer, init_getPointerToBackbuffEx(), 0, globalAlpha, BLITTER_ALPHA_BLEND_SRC_OVER, blitOperation, compData)
            }
#if defined(ENABLE_CMAF_LOGS)
            else
            {
                syslog(LOG_INFO, "GFX server CdiCompositeSurfacePlaneOnBackbuffer: getSrcAndDestRectForCurentResolution failed ");
            }
#endif /* ENABLE_CMAF_LOGS */

              /* Blend animation on back buffer after onscreen if animation buffer is dirty */
#ifdef FEATURE_ANIMAGIK
#ifndef FEATURE_ANIMAGIK_V3
            /*
             * Used for animation rendering based on Animagik2.0 on top of the onScreen buffer
             */
            if (plane->appID == (void *)DAVINCI_APP_ID_ONSCREEN && animagik_isAnimationBufferDirty() == TRUE) /* FIXME: Even if animation buffer is not dirty, animations need to be composited right?? */
            {
                rc |= CdiCompositeAnimationOnBackbuffer(&compositorData, plane);
            }
#endif
#endif /* FEATURE_ANIMAGIK */
        }
    }
    return rc;
}


#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
static int32_t CdiCompositeStreamPlaneOnBackbuffer(DavinciCompositorData * compData, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    BlitterBitmapEx *planeBitmapBuffer = NULL;
    BlitterBufferEx planeBuffer = {0};
    DavinciRect outPutDestRect = {0};
    DavinciRect outPutSrcRect = {0};
    UBYTE globalAlpha = plane->globalAlpha;

    EGLAdapter_StreamConsumerAcquireBitmap(plane->data.xeglStreamPlane.xeglStream, &planeBitmapBuffer);
    if (planeBitmapBuffer == NULL)
    {
        DBG((CVR_ERR, MOD_REF, "planeBitmapBuffer is NULL xeglStreamConsumerAcquireBitmap failed \n"));
#if defined(ENABLE_CMAF_LOGS)
        syslog(LOG_INFO, "GFX server CdiCompositeStreamPlaneOnBackbuffer: planeBitmapBuffer is NULL xeglStreamConsumerAcquireBitmap failed stream[0x%X]",
                        plane->data.xeglStreamPlane.xeglStream);
#endif /* ENABLE_CMAF_LOGS */
        return ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_REF, "\n\n ********************** BLITTER DATA START******************** \n"));
    DBG((CVR_FRQ, MOD_REF, " CdiCompositeStreamPlaneOnBackbuffer planeBuffer = %p \n ",planeBitmapBuffer->data));
    DBG((CVR_FRQ, MOD_REF, " Area[%d %d]\n",  planeBitmapBuffer->dimension.width ,planeBitmapBuffer->dimension.height));
    DBG((CVR_FRQ, MOD_REF, " PixelFormat [0x%X] \n", planeBitmapBuffer->pixelFormat));
    DBG((CVR_FRQ, MOD_REF,  "*************************** BLITTER DATA END******************** \n\n\n"));

    if( NULL != planeBitmapBuffer->data)
    {
        if (compData->curS3DModel == MODEL_PER_PLANE_DEPTH) /* Stereoscopic Per plane depth mode*/
        {
            /*TODO:Dynamic Planes ,for now are not composed on per plane Depth */
            DBG((CVR_FRQ, MOD_REF, "Surface Planes ,for now are not composed on per plane Depth\n"));
           return ERR_DAVINCI_BLIT_FAILED;
        }
        else /* Normal mode or Stereoscopic Same depth for planes mode */
        {
            /* 1. Get the intersection rect with the plane and current dirty rect
            2. Update the opArea src rect with the corresoponding calculated intersection rect and inputwindow
            opArea dst will be same as the intersection rect
            3. populate the blit oprtn.*/

            DBG((CVR_FRQ, MOD_REF, "CdiCompositeSurfacePlaneOnBackbuffer : Dirty Rect: %dx%d at location (%d,%d)\n  ", compData->currentDirtyRect.x, compData->currentDirtyRect.y, compData->currentDirtyRect.width, compData->currentDirtyRect.height));
            if (getSrcAndDestRectForCurentResolution(compData->currentDirtyRect, &plane->planeWindow, &outPutDestRect, &outPutSrcRect))
            {
                compData->opArea.dstArea.position.x = outPutDestRect.x;
                compData->opArea.dstArea.position.y = outPutDestRect.y;
                compData->opArea.dstArea.dimension.width = outPutDestRect.width;
                compData->opArea.dstArea.dimension.height = outPutDestRect.height;


                compData->opArea.src1Area.position.x = outPutSrcRect.x;
                compData->opArea.src1Area.position.y = outPutSrcRect.y;
                compData->opArea.src1Area.dimension.width = outPutSrcRect.width;
                compData->opArea.src1Area.dimension.height = outPutSrcRect.height;

                planeBuffer.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
                planeBuffer.buffer.bitmap = *planeBitmapBuffer;

                COMPDATA_UTIL_POPULATE_BLIT_OP(&planeBuffer, init_getPointerToBackbuffEx(), 0, globalAlpha, BLITTER_ALPHA_BLEND_SRC_OVER, plane->blitOperation, compData)
            }
#if defined(ENABLE_CMAF_LOGS)
            else
            {
                syslog(LOG_INFO, "GFX server CdiCompositeStreamPlaneOnBackbuffer: getSrcAndDestRectForCurentResolution failed ");
            }
#endif
        }
    }
    return rc;
}
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */


#ifdef FEATURE_ANIMAGIK
#ifndef FEATURE_ANIMAGIK_V3
static int32_t CdiCompositeAnimationOnBackbufferFromAnimPlane(DavinciCompositorData * compData)
{
    int32_t rc = ERR_DAVINCI_OK;
    AX_CLIENT_ID clientId;

    clientId = daVinciAnimagik_GetDefaultClientId();

    /* For Global alpha blending Destination has to be Premult So using animationBuffEx for rendering animations and then coping to backbuffer */
    APIAXSys_RenderAnimationObjects(clientId);

    /* Stereoscopic Per plane depth mode */
    if(compData->curS3DModel == MODEL_PER_PLANE_DEPTH)
    {
        rc |= updateOpAreaForBBInStereoPerPlaneDepthModel(compData, DAVINCI_PLANE_TYPE_OSD);
        rc |= CdiS3DPopulateBlitterOperations(animagik_getPointerToAnimationBuffEx(), init_getPointerToBackbuffEx (), 0, ALPHA_MAX, BLITTER_ALPHA_BLEND_SRC_OVER, BLITTER_OPERATION_RESIZE_AND_BLEND_AREA, compData);

    }
    else /* Normal mode or Stereoscopic Same depth for planes mode */
    {
        ASSIGN_DIRTYRECT_TO_OPAREA(compData)
        COMPDATA_UTIL_POPULATE_BLIT_OP(animagik_getPointerToAnimationBuffEx(), init_getPointerToBackbuffEx (), 0, ALPHA_MAX, BLITTER_ALPHA_BLEND_SRC_OVER, BLITTER_OPERATION_BLEND_AREA, compData)
    }
    return rc;
}

int32_t CdiCompositeAnimationOnBackbuffer(DavinciCompositorData *compData, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;
    AX_CLIENT_ID clientId;
    PROFILING_TIME_DECLARATION(prev_time_axRendering,curr_time_axRendering,diff_time_axRendering);

    clientId = daVinciAnimagik_GetDefaultClientId();

    if (!isAnimationPlaneRequired())
    {
        /* For Global alpha blending Destination has to be Premult So directly using Backbuffer for rendering animations */

        PROFILING_GET_START_TIME(prev_time_axRendering);
        APIAXSys_RenderAnimationObjects(clientId);
        PROFILING_GET_TIME_DIFFERENCE(prev_time_axRendering,curr_time_axRendering,diff_time_axRendering);
        PROFILING_REFRESH_TASK_ANIMAGIK_TIME_TAKEN;
    }
    else
    {
        PROFILING_GET_START_TIME(prev_time_axRendering);
        rc |= CdiCompositeAnimationOnBackbufferFromAnimPlane(compData);
        PROFILING_GET_TIME_DIFFERENCE(prev_time_axRendering,curr_time_axRendering,diff_time_axRendering);
        PROFILING_REFRESH_TASK_ANIMAGIK_TIME_TAKEN;
    }

    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "CdiCompositeAnimationOnBackbuffer() failed,  retVal = %d\n", rc));
    }
    return rc;
}

BOOLEAN isAnimationPlaneRefreshRequired(AX_REFRESH_FLAG animationPlaneRefreshStatus)
{
	BOOLEAN isAnimPlaneRefreshRequired = AX_FALSE;

	if (animationPlaneRefreshStatus == AX_REFRESH_REQUIRED)
	{
		isAnimPlaneRefreshRequired = AX_TRUE;
	}
	else if(animationPlaneRefreshStatus == AX_REFRESH_REQUIRED_ON_COMPOSITION)
	{
		AX_ERROR_CODE errCode = AX_OK;
		AX_CLIENT_ID clientId = AX_ILLEGAL_CLIENT_ID;
		AX_RECT animationPlaneDirtyRect = {0};
		DavinciRect graphicsDirtyRect = {0};
		updateGlobalDirtyRectSuitableForAllPlanes();
		graphicsDirtyRect = genutil_getCurrentDirtyRect();
		clientId = daVinciAnimagik_GetDefaultClientId();
		errCode = APIAXSys_GetDirtyRect(clientId, &animationPlaneDirtyRect);
		if(errCode == AX_OK)
		{
			AX_RECT intersectRect = {0};
			AX_RECT srcRect1 = {0};
			srcRect1.x = graphicsDirtyRect.x;
			srcRect1.y = graphicsDirtyRect.y;
			srcRect1.width = graphicsDirtyRect.width;
			srcRect1.height = graphicsDirtyRect.height;
			AXUtil_GetIntersectionRectangle(srcRect1, animationPlaneDirtyRect, &intersectRect, (AX_BOOL*)&isAnimPlaneRefreshRequired);
		}
	}
	return isAnimPlaneRefreshRequired;
}

#else /*!FEATURE_ANIMAGIK_V3*/

int32_t CdiCompositeAnimationOnBackbuffer(DavinciCompositorData *compData, DavinciDynamicPlaneNode *plane)
{
    int32_t rc = ERR_DAVINCI_OK;

    PROFILING_TIME_DECLARATION(prev_time_axRendering,curr_time_axRendering,diff_time_axRendering);

    if (!isAnimationPlaneRequired())
    {
        PROFILING_GET_START_TIME(prev_time_axRendering);
        /* For Global alpha blending Destination has to be Premult So directly using Backbuffer for rendering animations */
        AXHost_RenderAnimationObjects((AX_CLIENT_HANDLE)daVinciAnimagik_GetAnimClient(), (AX_IMAGE_HANDLE)plane->planeID);

        PROFILING_GET_TIME_DIFFERENCE(prev_time_axRendering,curr_time_axRendering,diff_time_axRendering);
        PROFILING_REFRESH_TASK_ANIMAGIK_TIME_TAKEN;
    }

    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "CdiCompositeAnimationOnBackbuffer() failed,  retVal = %d\n", rc));
    }
    return rc;
}
#endif /* FEATURE_ANIMAGIK_V3 */


#endif /*FEATURE_ANIMAGIK*/

#ifdef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
static int32_t CdiRenderHDOSDToPrimarySDSurface(DavinciCompositorData *compData)
{
    int16_t inpW_SD =0;
    int16_t inpH_SD = 0;
    int16_t outW_SD = 0;
    int16_t outH_SD = 0;
    int16_t hShift = 0;
    int32_t rc = ERR_DAVINCI_OK;
    GenUtilProportionateRect propRect_SD = { 0 };
    DavinciRect sdOutputArea = {0};

    /*According to the input resolution assign the screen width and height*/
    if (getInputResolution() == GRAPHICS_RESOLUTION_HD_1080i )
    {
        inpW_SD = VIDEO_HORIZONTAL_RESOLUTION_1920;
        inpH_SD = VIDEO_VERTICAL_RESOLUTION_1080;
    }
    else if (getInputResolution() == GRAPHICS_RESOLUTION_HD_720p)
    {
        inpW_SD = VIDEO_HORIZONTAL_RESOLUTION_1280;
        inpH_SD = VIDEO_VERTICAL_RESOLUTION_720;
    }

    outW_SD = VIDEO_HORIZONTAL_RESOLUTION_720;
    outH_SD = (int16_t)GenUtil_getSDHeight();

    if (compData->curS3DModel == MODEL_SAME_DEPTH_FOR_PLANES)
    {

        OSDRenderingMode_S3DGetPlaneDisparityValue(DAVINCI_PLANE_TYPE_OSD, &hShift);

        rc |= GenUtil_GetProportionateRectFromInputSrcRect( &propRect_SD, &compData->currentDirtyRect, inpW_SD, inpH_SD, (outW_SD/2-hShift), outH_SD);
        updateOpAreaForPrimSurfaceInStereoSameDepthForPlanesModel(compData, &propRect_SD, PRIMARY_SURFACE_SD);
        rc |= CdiS3DPopulateBlitterOperations(init_getPointerToBackbuffEx (), surface_getPointerToPrimarySDBuffEx(), 0, ALPHA_MAX, 0, BLITTER_OPERATION_RESIZE_AREA,compData);
    }
    else
    {
        daVinci2D_GetSDOutputArea(&sdOutputArea);

        if((sdOutputArea.width != outW_SD) || (sdOutputArea.height!= outH_SD))
        {
            DBG((CVR_FRQ, MOD_DV3, "SD Safe Area is set"));
            if(TRUE == getSDOutputAreaChanged())
            {
                compData->opArea.dstArea.position.x        = 0;
                compData->opArea.dstArea.position.y        = 0;
                compData->opArea.dstArea.dimension.width   = outW_SD;
                compData->opArea.dstArea.dimension.height  = outH_SD;
                COMPDATA_UTIL_POPULATE_BLIT_OP(NULL, surface_getPointerToPrimarySDBuffEx(), 0, ALPHA_MAX, 0, BLITTER_OPERATION_FILL_AREA, compData)
                setSDOutputAreaChanged(FALSE);
            }

            rc |= GenUtil_GetProportionateRectFromInputSrcRect(&propRect_SD,
                         &compData->currentDirtyRect, inpW_SD, inpH_SD, sdOutputArea.width, sdOutputArea.height);

            propRect_SD.outputDstRect.x = propRect_SD.outputDstRect.x + sdOutputArea.x;
            propRect_SD.outputDstRect.y = propRect_SD.outputDstRect.y + sdOutputArea.y;

            rc |= updateOpAreaForPrimSurfaceInNormalMode(compData, &propRect_SD, PRIMARY_SURFACE_SD);
            COMPDATA_UTIL_POPULATE_BLIT_OP(init_getPointerToBackbuffEx (), surface_getPointerToPrimarySDBuffEx(), 0, ALPHA_MAX, 0, BLITTER_OPERATION_RESIZE_AREA, compData)

        }
        else
        {
            DBG((CVR_FRQ, MOD_DV3,"SD safe Area is not set "));
            rc |= GenUtil_GetProportionateRectFromInputSrcRect( &propRect_SD, &compData->currentDirtyRect, inpW_SD, inpH_SD, outW_SD, outH_SD);
            rc |= updateOpAreaForPrimSurfaceInNormalMode(compData, &propRect_SD, PRIMARY_SURFACE_SD);
            COMPDATA_UTIL_POPULATE_BLIT_OP(init_getPointerToBackbuffEx (), surface_getPointerToPrimarySDBuffEx(), 0, ALPHA_MAX, 0, BLITTER_OPERATION_RESIZE_AREA, compData)
        }

    }

    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "CdiRenderHDOSDToPrimarySDSurface() failed,  retVal = %d\n", rc));
    }

    return rc;
}
#endif

static int32_t CdiRenderSDOSDToPrimarySDSurface(DavinciCompositorData *compData)
{
    int32_t inpW_SD =0;
    int32_t inpH_SD = 0;
    int32_t outW_SD = 0;
    int32_t outH_SD = 0;
    int32_t rc = ERR_DAVINCI_OK;
    int16_t hShift = 0;
    GenUtilProportionateRect propRect_SD = {0};

    inpW_SD = VIDEO_HORIZONTAL_RESOLUTION_720;
    inpH_SD = GenUtil_getSDHeight();

    outW_SD = VIDEO_HORIZONTAL_RESOLUTION_720;
    outH_SD = GenUtil_getSDHeight();
    if (compData->curS3DModel == MODEL_SAME_DEPTH_FOR_PLANES)
    {

        OSDRenderingMode_S3DGetPlaneDisparityValue(DAVINCI_PLANE_TYPE_OSD, &hShift);
        rc |= GenUtil_GetProportionateRectFromInputSrcRect( &propRect_SD, &compData->currentDirtyRect, inpW_SD, inpH_SD, (outW_SD/2-hShift), outH_SD);
        rc |= updateOpAreaForPrimSurfaceInStereoSameDepthForPlanesModel(compData, &propRect_SD, PRIMARY_SURFACE_SD);
        rc |= CdiS3DPopulateBlitterOperations(init_getPointerToBackbuffEx (), surface_getPointerToPrimarySDBuffEx(), 0, ALPHA_MAX,  0, BLITTER_OPERATION_RESIZE_AREA, compData );

    }
    else
    {
        rc |= GenUtil_GetProportionateRectFromInputSrcRect( &propRect_SD, &compData->currentDirtyRect, inpW_SD, inpH_SD, outW_SD, outH_SD);
        rc |= updateOpAreaForPrimSurfaceInNormalMode(compData, &propRect_SD, PRIMARY_SURFACE_SD);
        COMPDATA_UTIL_POPULATE_BLIT_OP(init_getPointerToBackbuffEx (),surface_getPointerToPrimarySDBuffEx(), 0, ALPHA_MAX, 0, BLITTER_OPERATION_COPY_AREA, compData)
    }
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "CdiRenderSDOSDToPrimarySDSurface() failed,  retVal = %d\n", rc));
    }
    return rc;
}


static int32_t CdiClearBackBufferDirtyRectArea(DavinciCompositorData *compData)
{
    int32_t rc = ERR_DAVINCI_OK;

    ASSIGN_DIRTYRECT_TO_OPAREA(compData)
    COMPDATA_UTIL_POPULATE_BLIT_OP(NULL, init_getPointerToBackbuffEx (),TRANSPARENT_COLOUR,ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA, compData)

    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "CdiClearBackBufferDirtyRectArea() failed,  retVal = %d\n", rc));
    }

    return rc;
}

static int32_t updatePrimarySD( DavinciCompositorData *compData )
{
    int32_t rc = ERR_DAVINCI_OK;

    /* Blit to Primary SD surface */
#ifdef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
    if (IS_HDASSET_ON_PRIMARY_SDSURFACE) /*Check whether SD output is configured for input resolution HD*/
    {
        rc |= CdiRenderHDOSDToPrimarySDSurface(compData);
    }
    else if (isSDOSDConfigured())  /*Check whether SD output is configured for input resolution SD*/
#endif /*GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD*/
    {
        if ( isInputResolutionSD() )
        {
            rc |= CdiRenderSDOSDToPrimarySDSurface(compData);
        }
    }
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "failed,  retVal = %d\n", rc));
    }

    return rc;

}
static int32_t updatePrimaryHD( DavinciCompositorData *compData )
{
    int32_t rc = ERR_DAVINCI_OK;
    int16_t hShift = 0;
    GenUtilProportionateRect propRect_HD = {0};

    if (cdiblender_isHDBlenderAvailable())
    {
        uint16_t outputWidthHD = osdresolution_getOutputScreenWidth();
        uint16_t outputHeightHD = osdresolution_getOutputScreenHeight();
        uint16_t inputWidthHD = osdresolution_getInputScreenWidth();
        uint16_t inputHeightHD = osdresolution_getInputScreenHeight();
        /* Blit to Primary HD surface */
#ifdef GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD
        if (IS_PRIMARY_HDSURFACE_CONFIGURED) /*Check whether HD output is configured for input resolution SD & HD*/
#endif /* GRAPHICS_ENABLE_HDOSD_AUTOFIT_TO_SD */
        {
            BlitterBufferEx* primaryHDBuffEx = getPrimarySurfaceHDExToUpdate();
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
           updatePrevBBDirtyArea(compData);
#endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */

            if (compData->curS3DModel == MODEL_SAME_DEPTH_FOR_PLANES)
            {
                OSDRenderingMode_S3DGetPlaneDisparityValue(DAVINCI_PLANE_TYPE_OSD, &hShift);
                rc |= GenUtil_GetProportionateRectFromInputSrcRect (&propRect_HD, &compData->currentDirtyRect,
                                                                        osdresolution_getInputScreenWidth(), osdresolution_getInputScreenHeight(),
                                                                        (uint16_t)(osdresolution_getOutputScreenWidth()/2-hShift), osdresolution_getOutputScreenHeight());
                rc |= updateOpAreaForPrimSurfaceInStereoSameDepthForPlanesModel(compData, &propRect_HD, PRIMARY_SURFACE_HD);
            }
            else
            {
                DavinciRect hdSafeArea = {0, 0, 0, 0};
                GenUtilProportionateRect propRectHD = {0, 0, 0, 0};
                getAppliedHDSafeArea(&hdSafeArea);
                if((hdSafeArea.width != outputWidthHD) || (hdSafeArea.height != outputHeightHD))
                {
                    DBG((CVR_FRQ, MOD_DV3, "HD custom Safe Area is set"));
                    if(TRUE == isHDSafeAreaChanged())
                    {
                        /*Clear the primary HD surface to avoid any OSD residues*/
                        compData->opArea.dstArea.position.x = 0;
                        compData->opArea.dstArea.position.y = 0;
                        compData->opArea.dstArea.dimension.width = outputWidthHD;
                        compData->opArea.dstArea.dimension.height = outputHeightHD;
                        COMPDATA_UTIL_POPULATE_BLIT_OP(NULL, surface_getPointerToPrimaryHDBuffEx0(), 0, ALPHA_MAX, 0, BLITTER_OPERATION_FILL_AREA, compData)
                        setHDSafeAreaChanged(FALSE); /*Cleaing HD surface has to happen only once, when there is a change in safe area */
                        compData->currentDirtyRect.x = 0;
                        compData->currentDirtyRect.y = 0;
                        compData->currentDirtyRect.width = inputWidthHD;
                        compData->currentDirtyRect.height = inputHeightHD;
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
                        COMPDATA_UTIL_POPULATE_BLIT_OP(NULL, surface_getPointerToPrimaryHDBuffEx1(), 0, ALPHA_MAX, 0, BLITTER_OPERATION_FILL_AREA, compData)
#endif
                    }
                    else
                    {
                        DBG((CVR_FRQ, MOD_DV3,"\nupdatePrimaryHD:HD custom Safe Area is Not Changed\n"));
                    }
                    outputWidthHD = hdSafeArea.width;
                    outputHeightHD = hdSafeArea.height;
                }
                else
                {
                    DBG((CVR_FRQ, MOD_DV3,"HD custom safe Area is not set "));
                    hdSafeArea.x = hdSafeArea.y = 0;
                }
                rc |= GenUtil_GetProportionateRectFromInputSrcRect(&propRectHD,
                                                                   &compData->currentDirtyRect,
                                                                   inputWidthHD, inputHeightHD,
                                                                   outputWidthHD, outputHeightHD);
                propRectHD.outputDstRect.x += hdSafeArea.x;
                propRectHD.outputDstRect.y += hdSafeArea.y;
                rc |= updateOpAreaForPrimSurfaceInNormalMode(compData, &propRectHD, PRIMARY_SURFACE_HD);
            }
            if (compData->curS3DModel == MODEL_SAME_DEPTH_FOR_PLANES ) /* 3d mode */
            {
                rc |= CdiS3DPopulateBlitterOperations(init_getPointerToBackbuffEx (), primaryHDBuffEx, 0, ALPHA_MAX, 0, BLITTER_OPERATION_RESIZE_AREA, compData);
            }
            else
            {
                COMPDATA_UTIL_POPULATE_BLIT_OP(init_getPointerToBackbuffEx (), primaryHDBuffEx,0,ALPHA_MAX,0,BLITTER_OPERATION_RESIZE_AREA,compData)
            }
            if(rc != ERR_DAVINCI_OK)
            {
                DBG((CVR_ERR, MOD_REF, "updatePrimaryHD() failed,  retVal = %d\n", rc));
            }
        }
    }
    return rc;

}

static int32_t clearBackBufferQuarterVideoArea(DavinciCompositorData *compData)
{
    int32_t rc = ERR_DAVINCI_OK;

    if (compData->curOSDMode == DAVINCI_OSD_RENDERING_MODE_NORMAL)
    {
        DavinciRect viewPortWindow = getViewportWindowRect();
        /* Clear video area on the back buffer to make the video visible */
        if (isVideoWindowSet() && isVideoplaneEnabled() && GenUtil_AreRectanglesIntersecting (compData->currentDirtyRect, viewPortWindow))
        {
            DavinciRect intersectRect = { 0 };

            GenUtil_GetIntersectionRectangle(compData->currentDirtyRect, getViewportWindowRect(), &intersectRect);

            /* Backbuffer is currently holding the i-frame but video window must be shown. So clear videoArea in the back-buffer.  */
            compData->opArea.dstArea.position.x = intersectRect.x;
            compData->opArea.dstArea.position.y = intersectRect.y;
            compData->opArea.dstArea.dimension.width  = intersectRect.width;
            compData->opArea.dstArea.dimension.height =  intersectRect.height;

            COMPDATA_UTIL_POPULATE_BLIT_OP(NULL, init_getPointerToBackbuffEx (), TRANSPARENT_COLOUR,ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA, compData)

        }
    }
    if(rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "clearBackBufferQuarterVideoArea() failed,  retVal = %d\n", rc));
    }
    return rc;
}
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
static void updatePrimarySurfaceAfterHDViweportFlip(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    VSYNC_WAIT_VARIABLE_DECLARATION
    PROFILING_TIME_DECLARATION(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);
    PROFILING_VARIABLE_DECLARATION(prev_time_refWait,curr_time_refWait);
    PROFILING_VARIABLE_DECLARATION(prof_ref_delay_start,prof_ref_delay_end);
    rc |= initializeCompositorData(&compositorData);
    /* Reset dirty area and count */
    genutil_resetDirtyRect();
    genutil_setDirtyRectUpdatedCount(0);

    Blitter_BatchBegin();

    rc = updatePrimaryHD(&compositorData);    /* Blit to Primary HD surface */

    VSYNC_CAPTURE_START_TIME_IN_MS
    PROFILING_GET_START_TIME(prev_time_refWait);
    OSDFlip_WaitForFlipResponse();/* wait for surface flip(on vsync) to complete*/
    VSYNC_CAPTURE_WAIT_TIME_IN_MS
    PROFILING_GET_TIME_DIFFERENCE(prev_time_refWait,curr_time_refWait,diff_time_refWait);
    if ((rc == ERR_DAVINCI_OK) && (compositorData.num_of_ops != 0))
    {
        rc |= Blitter_BatchEnd();
        PROFILING_GET_TIME_DIFFERENCE(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);
        PROFILING_ADD_REFRESH_TASK_BLIT_EXEC_TIME_AND_NUM_OF_OPS;
        compositorData.num_of_ops = 0;
    }
    if(rc == ERR_DAVINCI_OK)
    {
        int8_t primaryHD1SurfaceID = 0;
        int8_t tempSurface = CDI_INVALID_SURFACE;
        BlitterBufferEx *primaryHDBuffEx0Ptr = NULL;
        BlitterBufferEx *primaryHDBuffEx1Ptr = NULL;
        BlitterBufferEx tempPrimaryHDBuffEx = {0};
        PROFILING_GET_START_TIME(prof_ref_delay_start);

        primaryHDBuffEx0Ptr = surface_getPointerToPrimaryHDBuffEx0();
        primaryHDBuffEx1Ptr = surface_getPointerToPrimaryHDBuffEx1();
        tempPrimaryHDBuffEx = *primaryHDBuffEx1Ptr;
        /*swapping the two primary surfaces stuctures*/
        surface_setPrimaryHDBuffEx1(primaryHDBuffEx0Ptr);
        surface_setPrimaryHDBuffEx0(&tempPrimaryHDBuffEx);

        primaryHD1SurfaceID = init_getPrimaryHD1SurfaceID();
        tempSurface = init_getPrimaryHD0SurfaceID();
        init_setPrimaryHD0SurfaceID(primaryHD1SurfaceID);
        init_setPrimaryHD1SurfaceID(tempSurface);

        primaryHDBuffEx0Ptr = surface_getPointerToPrimaryHDBuffEx0();
        OSDFlip_RequestFlip(primaryHDBuffEx0Ptr->buffer.surface.surfaceId);

        PROFILING_GET_TIME_DIFFERENCE(prof_ref_delay_start,prof_ref_delay_end,diff_time_refDelay);
        PROFILING_UPDATE_REF_WAIT_TIME(diff_time_refDelay);
    }
    else
    {
        /*      [CQ 2402953] Refresh(STB) has Hanged on "OSDFlip_WaitForFlipResponse",
                it happens when there is failure in either populating(updatePrimaryHD) or executing(Blitter_BatchEnd) blit operation.
                the following "OSDFlip_NullifyWaitForFlipResponse" has added to avoid hang.
        */
        OSDFlip_NullifyWaitForFlipResponse();
        DBG((CVR_ERR, MOD_DAL, "davinci_compositor.c::  updatePrimarySurfaceAfterHDViweportFlip(): Execute failed rc %d\n",rc));
    }
    VSYNC_SET_MINIMUM_WAIT_TIME_TO_REFRESHTASK
}
#endif/*GRAPHICS_SYNC_REFRESH_FLIP_MODEL*/

#ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL
static void updatePrimarySurfaceAfterHDBlenderVSync(void)
{

    int32_t rc = ERR_DAVINCI_OK;
    int alreadyWaited;
    int vsyncWaitStatus = 0;
    VSYNC_WAIT_VARIABLE_DECLARATION
    PROFILING_TIME_DECLARATION(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);
    PROFILING_VARIABLE_DECLARATION(prev_time_refWait,curr_time_refWait);
    PROFILING_VARIABLE_DECLARATION(prof_ref_delay_start,prof_ref_delay_end);

    rc |= initializeCompositorData(&compositorData);
    /* Reset dirty area and count */
    genutil_resetDirtyRect();
    genutil_setDirtyRectUpdatedCount(0);

    Blitter_BatchBegin();

    rc = updatePrimaryHD(&compositorData);    /* Blit to Primary HD surface */
#ifdef GRAPHICS_SD_PAL_SYNC_REFRESH_BLIT_MODEL_ON_HD_BLENDER
    if (cdiblender_isSDBlenderAvailable())
    {
        rc |= updatePrimarySD(&compositorData);    /* Blit to Primary SD surface */
    }
#endif

    alreadyWaited = 0;
    PROFILING_GET_START_TIME(prev_time_refWait);

    VSYNC_CAPTURE_START_TIME_IN_MS
    vsyncWaitStatus = HDI2CDIBlenderWaitForHDBlenderVSync((int)GRAPHICS_SYNC_REFRESH_WAIT_TIME_IN_VSYNCS);
    if (vsyncWaitStatus == 0)
    {
        alreadyWaited = 1;
        VSYNC_CAPTURE_WAIT_TIME_IN_MS
    }
    else
    {
        DBG((CVR_ERR, MOD_REF, "updatePrimarySurfaces: VSyncWait FAILED vsyncWaitStatus is %d", vsyncWaitStatus));
    }

    PROFILING_GET_TIME_DIFFERENCE(prev_time_refWait,curr_time_refWait,diff_time_refWait);
    /* Primary HD update would have executed the list on FLIP model, So check num_ops before execution */
    if ((rc == ERR_DAVINCI_OK) && (compositorData.num_of_ops != 0))
    {
        PROFILING_GET_START_TIME(prev_time_blitExec);

        rc |= Blitter_BatchEnd();

        PROFILING_GET_TIME_DIFFERENCE(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);
        PROFILING_ADD_REFRESH_TASK_BLIT_EXEC_TIME_AND_NUM_OF_OPS;

        compositorData.num_of_ops=0;

        if (!alreadyWaited)
        {
            Compositor_SetOSDRefershSleepTimeInMilliseconds(GRAPHICS_REFRESH_DELAY); /* If there is no animation, wait for some time */
        }
        else
        {
            VSYNC_SET_MINIMUM_WAIT_TIME_TO_REFRESHTASK
        }
    }
    else
    {
        if (!alreadyWaited)
        {
            Compositor_SetOSDRefershSleepTimeInMilliseconds(GRAPHICS_REFRESH_DELAY); /* Giving explicit time-delay here, so, in case any failures, this high priority (88?) task don't get stuck in a loop */
        }
        DBG((CVR_ERR, MOD_REF, "updatePrimarySurfaces: An error occured in updating Primary HD"));
    }
    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "updatePrimarySurfaces FAILED  retVal = %d\n", rc));
    }
    return;
}

#endif/*GRAPHICS_SYNC_REFRESH_BLIT_MODEL*/


/* Composites all DV3 logical planes and update primary screens */
static int32_t compositePlanes(void)
{

    int32_t rc = ERR_DAVINCI_OK;
    PROFILING_REFRESH_TASK_SUBTITLE_VARIABLE_DECL;
    PROFILING_TIME_DECLARATION(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);

    updateGlobalDirtyRectSuitableForAllPlanes();

    rc |= initializeCompositorData(&compositorData);
#ifdef ENABLE_SHOW_SCREEN_REFRESH
    showScreenRefresh(&compositorData);
#endif

    Blitter_BatchBegin();

    if (IS_STILLPLANE_COMPOSITION_REQUIRED)    /* Composite Still plane on back buffer if required */
    {
#ifdef GRAPHICS_CDI_DISABLE_INTERMEDIATE_IFRAME_BUFFER
        rc |= CdiCompositeIFrameSurfaceOnBackbuffer(&compositorData);
#else
        rc |= CdiCompositeStillplaneOnBackbuffer(&compositorData);
#endif
        /* Clear the quarter video window area in BB to view the video in PIG window.*/
        if (f_stillplaneZorder == STILLPLANE_ZORDER_BEHIND_VIDEO) /* Stillplane behind video plane */
        {
           rc |= clearBackBufferQuarterVideoArea(&compositorData);
        }

    }
    else  /* The first plane(still plane) has not been copied to BB so start with clearing the dirty rect area in back buffer . */
    {
        rc |= CdiClearBackBufferDirtyRectArea(&compositorData);
    }

    DBG((CVR_FRQ, MOD_REF, "before CdiComposePlanesOnBackbuffer: compositorData.num_of_ops: %d\n",compositorData.num_of_ops));
    rc |= CdiComposePlanesOnBackbuffer(&compositorData);
    DBG((CVR_FRQ, MOD_REF, "after CdiComposePlanesOnBackbuffer: compositorData.num_of_ops: %d\n",compositorData.num_of_ops));

/******* Blit final content in Backbuffer to Primary display surface ******/
#if (defined GRAPHICS_SYNC_REFRESH_BLIT_MODEL && !defined GRAPHICS_SD_PAL_SYNC_REFRESH_BLIT_MODEL_ON_HD_BLENDER) || !defined GRAPHICS_SYNC_REFRESH_BLIT_MODEL
    if (cdiblender_isSDBlenderAvailable())
    {
            rc |= updatePrimarySD(&compositorData);    /* Blit to Primary SD surface */
    }
#endif

#ifndef GRAPHICS_SYNC_REFRESH_BLIT_MODEL   /* Otherwise, HD Shall be VSync'ed after the composition completes */
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    if(CDIFLIP_isHDOSDFlipEnabled() == FALSE)
#endif
    {
        rc |= updatePrimaryHD(&compositorData);    /* Blit to Primary HD surface */
    }
#endif

    if ((rc == ERR_DAVINCI_OK) && (compositorData.num_of_ops != 0))
    {
        PROFILING_REFRESH_TASK_GET_DIRTYRECT_HEIGHT_WIDTH;
        PROFILING_GET_START_TIME(prev_time_blitExec);

        rc |= Blitter_BatchEnd();

#ifdef FEATURE_ANDROID_PROFILE
        /*Copying Back Buffer Contents to Android Surface*/
        BlitBackbufferOnSurface((uint8_t *)(init_getPointerToBackbuffEx()->buffer.bitmap.data));
#endif
        PROFILING_GET_TIME_DIFFERENCE(prev_time_blitExec,curr_time_blitExec,diff_time_blitExec);
        PROFILING_REFRESH_TASK_BLIT_EXEC_TIME_AND_NUM_OF_OPS;

        compositorData.num_of_ops=0;
    }else if ((rc != ERR_DAVINCI_OK) && (compositorData.num_of_ops != 0))
    {
        DBG((CVR_ERR, MOD_REF, "skipping Blitter_BatchEnd as failed in CdiComposePlanesOnBackbuffer "));
    }
    FrameGrabber_RefreshTaskCB(NULL);

#ifndef GRAPHICS_SYNC_REFRESH_BLIT_MODEL /* Otherwize, it will be reset after primary HD is blit */
    /* Reset dirty area and count */
    genutil_resetDirtyRect();
    genutil_setDirtyRectUpdatedCount(0);
#endif

    DavinciPlane_unlockVisiblePlanes(); /* earlier, we locked the visible plans on the fly */
    if (rc != ERR_DAVINCI_OK)
    {
        DBG((CVR_ERR, MOD_REF, "Composition Failed in compositePlanes(),  retVal = %d\n", rc));
    }
    return rc;
}


/*OSD Refresh Task*/
void OSDRefreshTask(void *p)
{
    osd_surface *OSDOnscreen = NULL;
    UBYTE error = 0;
    ULONG queuePendTimeInTicks = 0;
    int32_t status = ERR_DAVINCI_OK;
    OS_STATUS err = OS_NO_ERR;
    UBYTE event_count = 0;
    OS_EVENT *OSDEventQueue = NULL;
    ULONG event = 0;
    OSMsg *msg = NULL;
    uint8_t delayInMilliSec = NUMBER_OF_MILLISECONDS_PER_OS_TICK;
    uint8_t hdOSDFlipEnabled = FALSE;
    uint8_t activeAnimation = FALSE;
#if defined(OSD_REFRESH_TIMER_USED) && defined(OSD_REFRESH_RATE_CORRECTION)
    ULONG timeStampAtStartOfRefresh = 0,timeConsumedByRefreshTask = 0;
#endif /* OSD_REFRESH_TIMER_USED && OSD_REFRESH_RATE_CORRECTION */
#if defined(ENABLE_CMAF_LOGS)
    static uint32_t xglRefreshCount = 0;
#endif /* ENABLE_CMAF_LOGS */

    PROFILING_REFRESH_TASK_VARIABLE_DECL;

    OSSemPend(driver_sync_sem, OS_NO_TIMEOUT, &error);
    OSSemPost(driver_sync_sem);


#ifdef FEATURE_ANDROID_PROFILE
    /*Waiting For Completion of Evolution Graphics Initialization */
    OSSemPend(android_sync_sem, OS_NO_TIMEOUT, &error);
    OSSemPost(android_sync_sem);
#endif

    /*  Set the timeout to be used by this Task, based on
    the switch PLATFORM_GRAPHICS_REFRESH_TIMEOUT_TICKS used for the project */
#ifdef OSD_REFRESH_TIMER_USED
    queuePendTimeInTicks = OSD_REFRESH_TIMEOUT;
    DBG((CVR_FRQ, MOD_REF, "OSDRefreshTask: Timeout:%lu Ticks\n",OSD_REFRESH_TIMEOUT));
#else
    queuePendTimeInTicks = OS_NO_TIMEOUT;/*wait infinitly on queue for event*/
    DBG((CVR_FRQ, MOD_REF, "OSDRefreshTask: Running on OSDEvents \n"));
#endif /*OSD_REFRESH_TIMER_USED*/
#ifdef GRAPHICS_SET_CPU_AFFINITY_TO_OSDREFRESH_TASK
/*This has been added here since there is a Intermittent hang issue at bootup, if OSDRefresh task's affinity was set to "AUTO" at the time of task creation at bootup.
BackGround: In tatasky, in dual-core(7356), CPU profiling has been done and found that moving OSDRefresh task to "AUTO" affinity is showing better multi core utilization.
This profiling has been done and confirmed by Relix and Satish as part of VOD improvemnts*/
    OSThreadSetAffinity(GRAPHICS_SET_CPU_AFFINITY_TO_OSDREFRESH_TASK);
#endif
    OSDEventQueue = getPointerToOSDEventQueue();
    for(;;)
    {
        PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
        PROFILING_TIME_DECLARATION(prev_time_axComputation,curr_time_axComputation,diff_time_axComputation);
        PROFILING_TIME_DECLARATION(prev_time_composition,curr_time_composition,diff_time_composition);
        PROFILING_TIME_DECLARATION(prev_time_refLock,curr_time_refLock,diff_time_refLock);
        PROFILING_TIME_DECLARATION(prev_time_inputResolutionChange, curr_time_inputResolutionChange, diff_time_inputResolutionChange);
        PROFILING_TIME_DECLARATION(prev_time_outputResolutionChange, curr_time_outputResolutionChange, diff_time_outputResolutionChange);
        PROFILING_VARIABLE_DECLARATION(prev_time_refWait,curr_time_refWait);

        PROFILING_REFRESH_TASK_START_TIME_DECL;

        PROFILING_GET_START_TIME(prev_time);
        PROFILING_GET_START_TIME(prev_time_refWait);
        msg = NULL; error = 0; event = 0; event_count = 0;

        #if defined OSD_REFRESH_TIMER_USED && defined(OSD_REFRESH_RATE_CORRECTION) && !defined (GRAPHICS_SYNC_REFRESH_BLIT_MODEL)
        #ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
            if(CDIFLIP_isHDOSDFlipEnabled() == FALSE)/*when Animations are active in Flip model, no need to check time for sleep*/
        #endif
            {
                uint8_t timeOutInMilliseconds = OSD_REFRESH_TIMEOUT * NUMBER_OF_MILLISECONDS_PER_OS_TICK - timeConsumedByRefreshTask;
                if(timeOutInMilliseconds < GRAPHICS_OSDREFRESHTASK_MIN_WAIT_TIME_IN_MS)
                {
                    timeOutInMilliseconds = GRAPHICS_OSDREFRESHTASK_MIN_WAIT_TIME_IN_MS; /*Refresh task should give chance to other tasks to run*/
                }
                Compositor_SetOSDRefershSleepTimeInMilliseconds(timeOutInMilliseconds);
            }
        #endif

        err = OSQGetQueueEntryCount(OSDEventQueue, &event_count);
        if ((err == OS_NO_ERR) && (event_count > 0))
        {
            msg = OSQPend(OSDEventQueue, queuePendTimeInTicks, &error);
        }
        else
        {
            delayInMilliSec = Compositor_GetOSDRefershSleepTimeInMilliseconds();
            if(delayInMilliSec)
            {
                if(delayInMilliSec % NUMBER_OF_MILLISECONDS_PER_OS_TICK)
                {
                    OSTimeDlyInMilliSeconds(delayInMilliSec);
                }
                else
                {
                   /* wake up on event or timer expiry ( Refresh task is in ideal state) or wait time is
                   in multiples of NUMBER_OF_MILLISECONDS_PER_OS_TICK during update */
                    queuePendTimeInTicks = delayInMilliSec/NUMBER_OF_MILLISECONDS_PER_OS_TICK;
                    msg = OSQPend(OSDEventQueue, queuePendTimeInTicks, &error);
                }
                Compositor_ResetOSDRefershSleepTimeInMilliseconds();
            }
        }
        if ((msg != NULL) && (error == OS_NO_ERR))
        {
            event = msg->msg_ev;
        }
#if defined(OSD_REFRESH_TIMER_USED) && defined(OSD_REFRESH_RATE_CORRECTION) && !defined (GRAPHICS_SYNC_REFRESH_BLIT_MODEL)
        timeStampAtStartOfRefresh = OSTimeGetInMilliSecs();
#endif

        PROFILING_GET_TIME_DIFFERENCE(prev_time_refWait,curr_time_refWait,diff_time_refWait);

        PROFILING_GET_START_TIME(prev_time_refLock);

        cdi_refreshLock(0);

        PROFILING_GET_TIME_DIFFERENCE(prev_time_refLock,curr_time_refLock,diff_time_refLock);

        switch(event)
        {
            case GRAPHICS_INPUT_RESOLUTION_CHANGE_EVENT:
                PROFILING_GET_START_TIME(prev_time_inputResolutionChange);
#ifdef FEATURE_ANIMAGIK
#ifdef FEATURE_ANIMAGIK_V3
                if (IsActiveAnimationsAvailable() == TRUE)
                {
                    DBG((CVR_WRN, MOD_REF, "OSDREfreshTask:Fatal Error :Change Resolution is requested when Animations are active :Behaviour is undefined"));
                }
#endif
#endif          /* converting Ubyte pointer to uint32_t pointer to access uint32_t value */
                status = setInputResolution(*((uint32_t *)(((OS_PAYLOAD *)msg->msg_pl)->buffer)));
                DBG((CVR_FRQ, MOD_REF, "OSDRefreshTask::msg->mailbox is %p msg->source_id is %d  msg->dest_id is %d msg->mb_count is %d status is %d\n", msg->mailbox,OSGetTaskID(), msg->source_id, msg->mb_count,status));
                err = OSSyncResponse(NULL, 0, msg->mailbox, OSGetTaskID(), msg->source_id, status, msg->mb_count);
                if (err != OS_NO_ERR)
                {
                    DBG((CVR_ERR, MOD_REF, "OSDRefreshTask:OSSyncResponse Failed %d\n", err));
                }
                PROFILING_GET_TIME_DIFFERENCE(prev_time_inputResolutionChange, curr_time_inputResolutionChange, diff_time_inputResolutionChange);
            break;
            case GRAPHICS_OUTPUT_RESOLUTION_CHANGE_EVENT:
                PROFILING_GET_START_TIME(prev_time_outputResolutionChange);
#ifdef FEATURE_ANIMAGIK
#ifdef FEATURE_ANIMAGIK_V3
                if (IsActiveAnimationsAvailable() == TRUE)
                {
                    DBG((CVR_FTL, MOD_REF, "OSDREfreshTask:Fatal Error :Change Resolution is requested when Animations are active :Behaviour is undefined"));
                }
#endif
#endif
                /* converting Ubyte pointer to uint32_t pointer to access uint32_t value */
                status = setOutputResolution(*((uint32_t *)(((OS_PAYLOAD *)msg->msg_pl)->buffer)));
                err = OSSyncResponse(NULL, 0, msg->mailbox, OSGetTaskID(), msg->source_id, status, msg->mb_count);
                if (err != OS_NO_ERR)
                {
                    DBG((CVR_ERR, MOD_REF, "OSDRefreshTask:OSSyncResponse Failed %d\n", err));
                }
                PROFILING_GET_TIME_DIFFERENCE(prev_time_outputResolutionChange, curr_time_outputResolutionChange, diff_time_outputResolutionChange);
            break;
#ifdef REFRESHTASK_ASYN_IFRAME_DECODE
            case IFRAME_DECODE_EVENT:
                if (event == IFRAME_DECODE_EVENT )
                {
                    event = 0;
                    decodeIFrameFromTask((IframeDecodePayload *)(((OS_PAYLOAD *)msg->msg_pl)->buffer));
                PROFILING_REFRESH_TASK_IFRAME;
                }
            break;
#endif
#ifdef GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT
            case GRAPHICS_POWERSTANDBY_EVENT:
            {
                OSSyncResponse(NULL, 0, APP_EV_QUEUE, OSD_REFRESH_TASK, APP_TASK, 0, 0);
                /*Block the Task and will be released in daVinci3GLOB_PowMGRCB*/
                daVinciGLOB_PowerLock(0); /*Put Refresh task into sleep mode. This is for the Graphics Shutdown*/
            }
            break;

            case GRAPHICS_POWERRESUME_EVENT:
            {
                err = OSSyncResponse( NULL, 0, APP_EV_QUEUE, OSD_REFRESH_TASK, APP_TASK, 0, 0);
            }
            break;
#endif /*GRAPHICS_CONFIG_POWER_MANAGEMENT_SUPPORT*/
            case GRAPHICS_REFRESH_EVENT:
            {
                DBG((CVR_WRN, MOD_REF, "OSDREfreshTask:GRAPHICS_REFRESH_EVENT\n"));
            }
            break;

            case GRAPHICS_HDOSD_FLIP_EVENT:
            {
                hdOSDFlipEnabled = (*((uint8_t *)(((OS_PAYLOAD *)msg->msg_pl)->buffer)));
                DBG((CVR_WRN, MOD_REF, "OSDREfreshTask:GRAPHICS_HDOSD_FLIP_EVENT hdOSDFlip = %d\n",hdOSDFlipEnabled));
            }
            break;

            default:
                DBG((CVR_FRQ, MOD_REF, "OSDRefreshTask:Void event - %d\n", event));
            break;

        }


        OSDOnscreen = surface_getPointerToOnscreenParameters();
        if(OSDOnscreen->isFrozen == FALSE)
        {
#ifdef ENABLE_DV3_OPENGL_MULTI_PROC_MODE
            /* Check whether the XEGL Plane has something to refresh */
            if (isXEGLPlaneRefreshRequired())
            {
#if defined(ENABLE_CMAF_LOGS)
                xglRefreshCount++;
                /*when qml epgapp is active UI, log every 40 seconds */
                if(xglRefreshCount >= 2000 )
                {
                    xglRefreshCount = 0;
                    syslog(LOG_INFO, "GFX server OSDRefreshTask XEGL refresh true");
                }
#endif
                MARK_FULL_SCREEN_DIRTY;
                OSDOnscreen->dirty = TRUE;
            }
#endif /* ENABLE_DV3_OPENGL_MULTI_PROC_MODE */

#ifdef FEATURE_ANIMAGIK
            PROFILING_GET_START_TIME(prev_time_axComputation);
            if(RenderPendingAnimationFrames() == OK)
            {
                activeAnimation = TRUE;
                PROFILING_REFRESH_TASK_ANIMAGIK;
            }
            PROFILING_GET_TIME_DIFFERENCE(prev_time_axComputation,curr_time_axComputation,diff_time_axComputation);
#endif /* FEATURE_ANIMAGIK */
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
            if((hdOSDFlipEnabled) || (activeAnimation))
            {
                DBG((CVR_WRN, MOD_REF, "OSDREfreshTask: Sync Refresh enable hdOSDFlipEnabled = %d activeAnimation = %d \n",hdOSDFlipEnabled , activeAnimation));
                enableHDOSDFlip();
                activeAnimation = FALSE;
            }
            else
            {
                disableHDOSDFlip();
                DBG((CVR_WRN, MOD_REF, "OSDREfreshTask: Sync Refresh diasable hdOSDFlipEnabled = %d activeAnimation = %d \n",hdOSDFlipEnabled , activeAnimation));
            }
#endif /* FEATURE_ANIMAGIK */

            if (OSDOnscreen->dirty) /* TODO: Check for planes dirty bit also */
            {
#ifdef DAVINCI_SHOW_FPS_COUNTER
                FPS_ThreadStart(&compositorFps);
#endif
                /* Reset the dirty bit. */
                OSDOnscreen->dirty = 0;
                PROFILING_GET_START_TIME(prev_time_composition);
                /* Now composite all the Davinci planes and show them in primary visible surfaces. */
                status = compositePlanes();
                cdi_refreshUnLock(); /* So, EPG can proceed with further drawings */
#ifdef GRAPHICS_SYNC_REFRESH_BLIT_MODEL
                updatePrimarySurfaceAfterHDBlenderVSync(); /* Transition lock and refresh locks are released in this function */
#elif defined  GRAPHICS_SYNC_REFRESH_FLIP_MODEL
                if(CDIFLIP_isHDOSDFlipEnabled() == TRUE)
                {
                    /* IPDTH-50385 - Program Banner is missing when clicked OK
                    sometimes after exiting itv app and on going back to QML EPG UI, there is a momentary flicker observed
                    as xegl stream status is XEGL_STREAM_STATE_NEW_FRAME_AVAILABLE but BlitterBitmapEx is NULL. During that
                    particular failure composition cycle, since xegl plane is not composited, it leads to a blank UI screen
                    for a moment. If there is no further xegl update from EPG app, it leads to a longer period of blank UI.
                    so on any failure in compositePlanes, skip updating primary visible surface.
                    */
                    if(status == ERR_DAVINCI_OK)
                    {
                        updatePrimarySurfaceAfterHDViweportFlip();
                    }
                    else
                    {
                        DBG((CVR_ERR, MOD_REF, "skipping updatePrimarySurfaceAfterHDViweportFlip as failed in compositePlanes "));
                    }
                }
#endif
                PROFILING_GET_TIME_DIFFERENCE(prev_time_composition,curr_time_composition,diff_time_composition);
                PROFILING_UPDATE_COMPOSITION_TIME;

                PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
                PROFILING_UPDATE_REFRESH_TASK_NODE(dirtyrect_height,dirtyrect_width,no_of_operations,diff_time_composition,diff_time_axComputation,animagik_rendering_time,refTaskStartTime,diff_time_refLock,blitLockTime,blitExecTime,diff_time_refWait, diff_time_inputResolutionChange, diff_time_outputResolutionChange);
#ifdef DAVINCI_SHOW_FPS_COUNTER
                FPS_ThreadEnd(&compositorFps);
#endif
            }
            else
            {
                cdi_refreshUnLock();
                Compositor_SetOSDRefershSleepTimeInMilliseconds(GRAPHICS_REFRESH_DELAY);
            }
        }
        else
        {
           if (OSDOnscreen->dirty)
            {
                OSDOnscreen->dirty = 0;
                compositeLoadingPlane(); /* Compose Loading Plane if exists */
            }
            cdi_refreshUnLock();
            Compositor_SetOSDRefershSleepTimeInMilliseconds(GRAPHICS_REFRESH_DELAY);
        }

        if (msg != NULL)
        {
            OSFreeMsgBuffer(msg);
        }
        GRAPHICS_PERFORMANCE_REPORT_TRIGGER;
#if defined(OSD_REFRESH_TIMER_USED) && defined(OSD_REFRESH_RATE_CORRECTION) && !defined (GRAPHICS_SYNC_REFRESH_BLIT_MODEL)
        timeConsumedByRefreshTask = OSTimeGetInMilliSecs() - timeStampAtStartOfRefresh;
#endif /*OSD_REFRESH_TIMER_USED) && OSD_REFRESH_RATE_CORRECTION*/
    PROFILING_REFRESH_TASK_RESET_ANIMAGIK_AND_IFRAME_FLAG;
    }
}

void updateInputOperationArea(void)
{
    ip_screen_opArea.src1Area.position.x = ip_screen_opArea.src1Area.position.y = 0;
    ip_screen_opArea.src2Area.position.x = ip_screen_opArea.src2Area.position.y = 0;
    ip_screen_opArea.dstArea.position.x = ip_screen_opArea.dstArea.position.y  = 0;
    ip_screen_opArea.src1Area.dimension.width = osdresolution_getInputScreenWidth();
    ip_screen_opArea.src2Area.dimension.width = osdresolution_getInputScreenWidth();
    ip_screen_opArea.dstArea.dimension.width = osdresolution_getInputScreenWidth();
    ip_screen_opArea.src1Area.dimension.height = osdresolution_getInputScreenHeight();
    ip_screen_opArea.src2Area.dimension.height = osdresolution_getInputScreenHeight();
    ip_screen_opArea.dstArea.dimension.height = osdresolution_getInputScreenHeight();

    ip_op_Screen_opArea.src1Area.position.x = 0;
    ip_op_Screen_opArea.src1Area.position.y = 0;
    ip_op_Screen_opArea.src2Area.position.x = 0;
    ip_op_Screen_opArea.src2Area.position.y = 0;
    ip_op_Screen_opArea.src1Area.dimension.width = osdresolution_getInputScreenWidth();
    ip_op_Screen_opArea.src2Area.dimension.width = osdresolution_getInputScreenWidth();
    ip_op_Screen_opArea.src1Area.dimension.height = osdresolution_getInputScreenHeight();
    ip_op_Screen_opArea.src2Area.dimension.height = osdresolution_getInputScreenHeight();
}

void updateOutputOperationArea(void)
{
    op_screen_opArea.src1Area.position.x = op_screen_opArea.src1Area.position.y = 0;
    op_screen_opArea.src2Area.position.x = op_screen_opArea.src2Area.position.y = 0;
    op_screen_opArea.dstArea.position.x   = op_screen_opArea.dstArea.position.y  = 0;
    op_screen_opArea.src1Area.dimension.width = osdresolution_getOutputScreenWidth();
    op_screen_opArea.src2Area.dimension.width = osdresolution_getOutputScreenWidth();
    op_screen_opArea.dstArea.dimension.width = osdresolution_getOutputScreenWidth();
    op_screen_opArea.src1Area.dimension.height = osdresolution_getOutputScreenHeight();
    op_screen_opArea.src2Area.dimension.height = osdresolution_getOutputScreenHeight();
    op_screen_opArea.dstArea.dimension.height = osdresolution_getOutputScreenHeight();


    ip_op_Screen_opArea.dstArea.position.x = ip_op_Screen_opArea.dstArea.position.y = 0;
    ip_op_Screen_opArea.dstArea.dimension.width =osdresolution_getOutputScreenWidth();
    ip_op_Screen_opArea.dstArea.dimension.height = osdresolution_getOutputScreenHeight();
}

void CDITriggerFullScreenRefreshAndClearPrimaryHShiftDeltaArea(void)
{
    int16_t hShiftInSingleView = 0;
    DavinciRect rect = {0, 0, 0, 0};

    rect.width = osdresolution_getInputScreenWidth();
    rect.height = osdresolution_getInputScreenHeight();

    cdi_refreshLock(0);
    CDI_Update_DirtyRect(rect);
    surface_setOnscreenDirtyStatus(TRUE);

    if ( OSDRenderingMode_S3DGetRenderingModel() == MODEL_SAME_DEPTH_FOR_PLANES )
    {
        OSDRenderingMode_S3DGetPlaneDisparityValue(DAVINCI_PLANE_TYPE_OSD, &hShiftInSingleView);
        if(hShiftInSingleView != 0)
        {
            /* Because of the horizontal shift in single view stereoscopic rendering model the backbuffer may not be copied to the entire
            *   primary visible surface. So we must clear the remaining portion of primary surface to avoid artifacts.
            */

            clearPrimarySDOutputSurfaceRect(0, 0, hShiftInSingleView , GenUtil_getSDHeight() );
            clearPrimarySDOutputSurfaceRect((VIDEO_HORIZONTAL_RESOLUTION_720 -hShiftInSingleView), 0, hShiftInSingleView,  GenUtil_getSDHeight() );


            clearPrimaryHDOutputSurfaceRect(0, 0, hShiftInSingleView, osdresolution_getOutputScreenHeight());
            clearPrimaryHDOutputSurfaceRect(osdresolution_getOutputScreenWidth() -hShiftInSingleView, 0, hShiftInSingleView, osdresolution_getOutputScreenHeight() );

        }
    }
    cdi_refreshUnLock();
}

static int32_t updateOpAreaForPrimSurfaceInNormalMode(DavinciCompositorData *compData, GenUtilProportionateRect *propRect, DavinciPrimarySurfaceType primSurfType)
{
    int32_t retVal = ERR_DAVINCI_BADPARAM;

    if (compData != NULL && propRect != NULL)
    {

        compData->opArea.src1Area.position.x       = propRect->outputSrcRect.x;
        compData->opArea.src1Area.position.y       = propRect->outputSrcRect.y;
        compData->opArea.src1Area.dimension.width  = propRect->outputSrcRect.width;
        compData->opArea.src1Area.dimension.height = propRect->outputSrcRect.height;

        compData->opArea.dstArea.position.x        = propRect->outputDstRect.x;
        compData->opArea.dstArea.position.y        = propRect->outputDstRect.y;
        compData->opArea.dstArea.dimension.width   = propRect->outputDstRect.width;
        compData->opArea.dstArea.dimension.height  = propRect->outputDstRect.height;
        retVal = ERR_DAVINCI_OK;
    }
    return retVal;
}

static int32_t updateOpAreaForPrimSurfaceInStereoSameDepthForPlanesModel(DavinciCompositorData *compData, GenUtilProportionateRect *propRect, DavinciPrimarySurfaceType primSurfType)
{
    int32_t retVal = ERR_DAVINCI_BADPARAM;
    int16_t hShift =0;
    int16_t outWidth = 0;
    int8_t i = 0;

    OSDRenderingMode_S3DGetPlaneDisparityValue(DAVINCI_PLANE_TYPE_OSD, &hShift);

    if (compData != NULL && propRect != NULL)
    {
        if (primSurfType == PRIMARY_SURFACE_HD )
        {
            outWidth = osdresolution_getOutputScreenWidth();
        }
        else
        {
            outWidth = VIDEO_HORIZONTAL_RESOLUTION_720;
        }

        compData->opAreaStereoHalf[0].dstArea.position.x = propRect->outputDstRect.x + hShift;
        compData->opAreaStereoHalf[1].dstArea.position.x = outWidth/2 + propRect->outputDstRect.x;

        for (i = 0; i < NUM_STEREO_HALVES; i++)
        {
            compData->opAreaStereoHalf[i].src1Area.position.x       = propRect->outputSrcRect.x;
            compData->opAreaStereoHalf[i].src1Area.position.y       = propRect->outputSrcRect.y;
            compData->opAreaStereoHalf[i].src1Area.dimension.width  = propRect->outputSrcRect.width;
            compData->opAreaStereoHalf[i].src1Area.dimension.height = propRect->outputSrcRect.height;


            compData->opAreaStereoHalf[i].dstArea.position.y = propRect->outputDstRect.y;
            compData->opAreaStereoHalf[i].dstArea.dimension.width = propRect->outputDstRect.width;
            compData->opAreaStereoHalf[i].dstArea.dimension.height = propRect->outputDstRect.height;

        }

        retVal = ERR_DAVINCI_OK;
    }
    return retVal;
}

static int32_t updateOpAreaForBBInStereoPerPlaneDepthModel(DavinciCompositorData *compData, DavinciPlaneType planeType)
{
    int16_t hShift = 0;
    int32_t retVal = ERR_DAVINCI_BADPARAM;
    int8_t i = 0;
    GenUtilProportionateRect dirtyPropRect;
    memset(&dirtyPropRect, 0, sizeof(dirtyPropRect));

    if(compData != NULL)
    {

        OSDRenderingMode_S3DGetPlaneDisparityValue(planeType, &hShift);
        GenUtil_GetProportionateRectFromInputSrcRect (&dirtyPropRect,  &compData->currentDirtyRect,     osdresolution_getInputScreenWidth(), osdresolution_getInputScreenHeight(), (osdresolution_getInputScreenWidth()/2-hShift),  osdresolution_getInputScreenHeight()    );

        compData->opAreaStereoHalf[0].dstArea.position.x = hShift + dirtyPropRect.outputDstRect.x;
        compData->opAreaStereoHalf[1].dstArea.position.x = osdresolution_getInputScreenWidth()/2 + dirtyPropRect.outputDstRect.x;

        for (i = 0; i < NUM_STEREO_HALVES; i++)
        {
            compData->opAreaStereoHalf[i].src1Area.position.x        =    dirtyPropRect.outputSrcRect.x;
            compData->opAreaStereoHalf[i].src1Area.position.y        =    dirtyPropRect.outputSrcRect.y;
            compData->opAreaStereoHalf[i].src1Area.dimension.width   =     dirtyPropRect.outputSrcRect.width;
            compData->opAreaStereoHalf[i].src1Area.dimension.height  =     dirtyPropRect.outputSrcRect.height;

            compData->opAreaStereoHalf[i].dstArea.position.y = dirtyPropRect.outputDstRect.y;
            compData->opAreaStereoHalf[i].dstArea.dimension.width = dirtyPropRect.outputDstRect.width;
            compData->opAreaStereoHalf[i].dstArea.dimension.height = dirtyPropRect.outputDstRect.height;
        }
        retVal  = ERR_DAVINCI_OK;
    }
    return retVal;

}

#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
                /*
                 * BRB - 772 -
                 * On viewport flip enabled mode, union the previous and current dirty area for backbuffer to primaryhd,
                 * so that updates which happended on previous primary buffer
                 * would also get reflected on the current primary buffer
                 */

static void updatePrevBBDirtyArea(DavinciCompositorData *compData)
{
    if(CDIFLIP_isHDOSDFlipEnabled() == TRUE)
    {
        DavinciRect  unionRect = {0,0,0,0};
        GenUtil_GetUnionRectangle(f_dirtyRectPrev, compData->currentDirtyRect, &unionRect);
        compData->currentDirtyRect = unionRect;
        f_dirtyRectPrev = genutil_getCurrentDirtyRect();
    }
}

void resetPrevBBDirtyRect(void)
{
    memset(&f_dirtyRectPrev, 0, sizeof(DavinciRect));
}
#endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */

/*
################################ getSrcAndDestRectForCurentResolution ###############################
Based on the Global Dirty rect ,
Identify the src and destination rect of planes based on the windows for compositon
Once the rects are identified , update/position the output dirty rect(destination rect) of plane
based on output window
If the globaldirty rect is not intersecting the output window of the plane.
Then return false since plane is not affected by diry area
################################ getSrcAndDestRectForCurentResolution ###############################
*/
static uint8_t getSrcAndDestRectForCurentResolution(DavinciRect dirtyRect, DavinciPlaneWindow *planeWindow, DavinciRect *outPutDestRect, DavinciRect *outPutSrcRect)
{
    uint8_t ret = TRUE ;
    DavinciRect surfaceOutputWindow = {0} ;

    DBG((CVR_FRQ, MOD_REF, " getSrcAndDestRectForCurentResolution Enter \n"));
    surfaceOutputWindow.x =  planeWindow->output.x;
    surfaceOutputWindow.y = planeWindow->output.y;
    surfaceOutputWindow.width = planeWindow->output.width;
    surfaceOutputWindow.height = planeWindow->output.height;

    if(GenUtil_AreRectanglesIntersecting(dirtyRect, surfaceOutputWindow))
    {
        GenUtilProportionateRect propRect = {0};
        DavinciRect intersectRect = {0} , outPutWindowRect ={0};
        GenUtil_GetIntersectionRectangle(dirtyRect, surfaceOutputWindow, &intersectRect);

        /* Map it 0,0 offset */
        outPutWindowRect.x = intersectRect.x - planeWindow->output.x;
        outPutWindowRect.y = intersectRect.y - planeWindow->output.y;
        outPutWindowRect.width = intersectRect.width;
        outPutWindowRect.height = intersectRect.height;

        GenUtil_GetProportionateRectFromInputSrcRect(&propRect, &outPutWindowRect, planeWindow->output.width, planeWindow->output.height,
                                          planeWindow->input.width,  planeWindow->input.height);
        outPutDestRect->x = propRect.outputSrcRect.x + planeWindow->output.x;
        outPutDestRect->y = propRect.outputSrcRect.y + planeWindow->output.y;
        outPutDestRect->width = propRect.outputSrcRect.width;
        outPutDestRect->height = propRect.outputSrcRect.height;
        *outPutSrcRect = propRect.outputDstRect;
        DBG((CVR_FRQ, MOD_REF,  " in.x =%d in.y = %d  in.w =%d in.h =%d \n", dirtyRect.x , dirtyRect.y , dirtyRect.width , dirtyRect.height));
        DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->x = %d outPutSrcRect->y = %d \n",outPutSrcRect->x, outPutSrcRect->y));
        DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->width = %d   outPutSrcRect->height = %d \n",outPutSrcRect->width, outPutSrcRect->height));

        DBG((CVR_FRQ, MOD_REF, "outPutDestRect->x = %d outPutDestRect->y = %d \n",outPutDestRect->x, outPutDestRect->y));
        DBG((CVR_FRQ, MOD_REF, "outPutDestRect->width = %d   outPutDestRect->height = %d \n",outPutDestRect->width, outPutDestRect->height));
    }
    else
    {
        DBG((CVR_FRQ, MOD_REF, " Dirty Rect do no intersect with Plane \n"));
        ret = FALSE;
    }
    DBG((CVR_FRQ, MOD_REF, " getSrcAndDestRectForCurentResolution Exit ret = %x \n",ret));
    return ret;
}

/*
################################ DAL_GetRectAsPerRenderingResolution ###############################
Based on the Global Dirty rect ,
Identify the src and destination rect of planes based on the windows for compositon
Once the rects are identified , update/position the output dirty rect(destination rect) of plane
based on output window
If the globaldirty rect is not intersecting the output window of the plane.
Then return false since plane is not affected by diry area
################################ DAL_GetRectAsPerRenderingResolution ###############################
*/
void DAL_GetRectAsPerRenderingResolution(DavinciRect dirtyRect, CDISurface *surface, DavinciRect *renderingResolutionRect)
{

    GenUtilProportionateRect propRect = {0};
	DBG((CVR_FRQ, MOD_REF, "DAL_GetRectAsPerRenderingResolution Enter\n"));
        GenUtil_GetProportionateRectFromInputSrcRect(&propRect, &dirtyRect, surface->input.w, surface->input.h, surface->output.w, surface->output.h);
    renderingResolutionRect->x = surface->output.x + propRect.outputDstRect.x;
    renderingResolutionRect->y =surface->output.y + propRect.outputDstRect.y;
    renderingResolutionRect->width = propRect.outputDstRect.width;
    renderingResolutionRect->height = propRect.outputDstRect.height;
	DBG((CVR_FRQ, MOD_REF,  " in.x =%d in.y = %d  in.w =%d in.h =%d \n", dirtyRect.x , dirtyRect.y , dirtyRect.width , dirtyRect.height));
        DBG((CVR_FRQ, MOD_REF, "renderingResolutionRect->x = %d renderingResolutionRect->y = %d \n",renderingResolutionRect->x , renderingResolutionRect->y));
        DBG((CVR_FRQ, MOD_REF, "renderingResolutionRect->width = %d   renderingResolutionRect->height = %d \n",renderingResolutionRect->width , renderingResolutionRect->height));
	DBG((CVR_FRQ, MOD_REF, "DAL_GetRectAsPerRenderingResolution Exit\n"));
    }

/*
################################ adjustCurrentRectForProportinatePlaneRect ###############################
Based on the Global Dirty rect ,
Identify the src and destination rect of planes based on the windows for compositon
Return the updated global rect
################################ adjustCurrentRectForProportinatePlaneRect ###############################
*/
static void adjustCurrentRectForProportinatePlaneRect( DavinciRect dirtyRect, DavinciPlaneWindow *planeWindow , DavinciRect *outPutSrcRect )
{
    DavinciRect surfaceOutputWindow = {0} ;
    DBG((CVR_FRQ, MOD_REF, "adjustCurrentRectForProportinatePlaneRect Enter \n"));
    surfaceOutputWindow.x = planeWindow->output.x;
    surfaceOutputWindow.y = planeWindow->output.y;
    surfaceOutputWindow.width = planeWindow->output.width;
    surfaceOutputWindow.height = planeWindow->output.height;

    if(GenUtil_AreRectanglesIntersecting(dirtyRect, surfaceOutputWindow))
    {
        GenUtilProportionateRect propRect = {0};
        DavinciRect intersectRect = {0} , outPutWindowRect ={0};
        DBG((CVR_FRQ, MOD_REF, "adjustCurrentRectForProportinatePlaneRect Outputwindow and dirty rect intersect  \n"));
        GenUtil_GetIntersectionRectangle(dirtyRect, surfaceOutputWindow, &intersectRect);


        outPutWindowRect.x = intersectRect.x - planeWindow->output.x;
        outPutWindowRect.y = intersectRect.y - planeWindow->output.y;
        outPutWindowRect.width = intersectRect.width;
        outPutWindowRect.height = intersectRect.height;

        GenUtil_GetProportionateRectFromInputSrcRect(&propRect, &outPutWindowRect, planeWindow->output.width, planeWindow->output.height,
                                       planeWindow->input.width,  planeWindow->input.height);
        if((outPutWindowRect.x == propRect.outputSrcRect.x) &&
           (outPutWindowRect.y == propRect.outputSrcRect.y)&&
           (outPutWindowRect.width == propRect.outputSrcRect.width) &&
           (outPutWindowRect.height == propRect.outputSrcRect.height))
        {
            /* Proportinate windows did not modify */
            *outPutSrcRect = dirtyRect;
            DBG((CVR_FRQ, MOD_REF, "adjustCurrentRectForProportinatePlaneRect Proportinate windows did not modify "));
            DBG((CVR_FRQ, MOD_REF,  " in.x =%d in.y = %d  in.w =%d in.h =%d \n", dirtyRect.x , dirtyRect.y , dirtyRect.width , dirtyRect.height));
            DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->x = %d outPutSrcRect->y = %d \n",outPutSrcRect->x , outPutSrcRect->y));
            DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->width = %d   outPutSrcRect->height = %d \n",outPutSrcRect->width , outPutSrcRect->height));

        }
        else
        {
            /*Poportiante widows got modified */
            DBG((CVR_FRQ, MOD_REF, "adjustCurrentRectForProportinatePlaneRect Proportinate windows got modified "));
            outPutSrcRect->x = propRect.outputSrcRect.x + planeWindow->output.x;
            outPutSrcRect->y = propRect.outputSrcRect.y + planeWindow->output.y;
            outPutSrcRect->width = propRect.outputSrcRect.width;
            outPutSrcRect->height = propRect.outputSrcRect.height;
            DBG((CVR_FRQ, MOD_REF,  " in.x =%d in.y = %d  in.w =%d in.h =%d \n", dirtyRect.x , dirtyRect.y , dirtyRect.width , dirtyRect.height));
            DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->x = %d outPutSrcRect->y = %d \n",outPutSrcRect->x , outPutSrcRect->y));
            DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->width = %d   outPutSrcRect->height = %d \n",outPutSrcRect->width , outPutSrcRect->height));

        }
    }
    else
    {
        DBG((CVR_FRQ, MOD_REF, "adjustCurrentRectForProportinatePlaneRect Plane and dirty rect do not intersect  \n"));
        *outPutSrcRect = dirtyRect;
        DBG((CVR_FRQ, MOD_REF,  " in.x =%d in.y = %d  in.w =%d in.h =%d \n", dirtyRect.x , dirtyRect.y , dirtyRect.width , dirtyRect.height));
        DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->x = %d outPutSrcRect->y = %d \n",outPutSrcRect->x , outPutSrcRect->y));
        DBG((CVR_FRQ, MOD_REF, "outPutSrcRect->width = %d   outPutSrcRect->height = %d \n",outPutSrcRect->width , outPutSrcRect->height));
    }

    DBG((CVR_FRQ, MOD_REF, "adjustCurrentRectForProportinatePlaneRect Exit \n"));
}

#ifdef ENABLE_SHOW_SCREEN_REFRESH
static void showScreenRefresh(DavinciCompositorData *compData)
 {
    uint32_t color = 0;
    static uint8_t colorCounter = 0;
    int32_t rc = ERR_DAVINCI_OK;

    colorCounter++;
    switch(colorCounter % 3)
    {
        case 0:
            color = 0xFFFF0000;
        break;
        case 1:
            color = 0xFF00FF00;
        break;
        case 2:
            color = 0xFF0000FF;
        break;
    }

    Blitter_BatchBegin();

    compData->opArea.dstArea.position.x = compData->currentDirtyRect.x;
    compData->opArea.dstArea.position.y = compData->currentDirtyRect.y;
    compData->opArea.dstArea.dimension.width = compData->currentDirtyRect.width;

    compData->opArea.dstArea.dimension.height = compData->currentDirtyRect.height;


    COMPDATA_UTIL_POPULATE_BLIT_OP(NULL, init_getPointerToBackbuffEx(), color, 0, BLITTER_ALPHA_BLEND_SRC_OVER, BLITTER_OPERATION_FILL_AREA, compData)

    rc |= updatePrimarySD(compData);    /* Blit to Primary SD surface */
    rc |= updatePrimaryHD(compData);    /* Blit to Primary HD surface */
   if (compData->num_of_ops != 0)
    {
            Blitter_BatchEnd();
            compData->num_of_ops = 0;
    }
     initializeCompositorData(compData);
     OSTimeDly(3);      /* Increase the delay if required */
 }

#endif

void Compositor_SetStillplaneZOrder(STILLPLANE_ZORDER zOrder)
{
    f_stillplaneZorder = zOrder;
}

static int32_t compositeLoadingPlane()
{
    DavinciDynamicPlaneNode *plane = NULL;
    BlitterBufferEx backBufferCopy = {0};
    uint32_t OSDFormat = 0;
    int32_t rc = ERR_DAVINCI_OK;
    DavinciCompositorData *compData;
    plane = DavinciPlane_getLoadingPlane();
    if (plane == NULL)
    {
        DBG((CVR_FRQ, MOD_REF, "No Loading Plane to compose"));
        return rc;
    }

    compData = &compositorData;
    initializeCompositorData(compData);
    Blitter_BatchBegin();
    compData->currentDirtyRect = plane->driverProc->pfGetOutputWindow(plane);
    compData->opArea.dstArea.position.x = compData->currentDirtyRect.x;
    compData->opArea.dstArea.position.y = compData->currentDirtyRect.y;
    compData->opArea.dstArea.dimension.width = compData->currentDirtyRect.width;
    compData->opArea.dstArea.dimension.height = compData->currentDirtyRect.height;
    compData->opArea.src1Area.position.x = compData->opArea.src1Area.position.y = 0;
    compData->opArea.src1Area.dimension.width = compData->currentDirtyRect.width;
    compData->opArea.src1Area.dimension.height = compData->currentDirtyRect.height;
    cdi_getosdformat(&OSDFormat);
    backBufferCopy.type = BLITTER_BUFFER_TYPE_EX_BITMAP;
    backBufferCopy.buffer.surface.surfaceId = CDI_INVALID_SURFACE;
    backBufferCopy.buffer.bitmap.pixelFormat = cdi_getDALOSDPixelFormat();
    backBufferCopy.buffer.bitmap.data = daVinciHEAP_lock(plane->backgroundData);
    if (backBufferCopy.buffer.bitmap.data == NULL)
    {
        DBG((CVR_ERR, MOD_REF, "CMM Lock failed"));
        return ERR_DAVINCI_CMM_LOCK_FAILED;
    }
    backBufferCopy.buffer.bitmap.clut = NULL;
    backBufferCopy.buffer.bitmap.clutPixelFormat = 0;
    backBufferCopy.buffer.bitmap.numBytesPerLine = compData->currentDirtyRect.width * daVinci2D_GetBytesPerPixel(OSDFormat);
    backBufferCopy.buffer.bitmap.dimension.width = compData->currentDirtyRect.width;
    backBufferCopy.buffer.bitmap.dimension.height = compData->currentDirtyRect.height;
    COMPDATA_UTIL_POPULATE_BLIT_OP(&backBufferCopy, init_getPointerToBackbuffEx(), 0, plane->globalAlpha, 0, BLITTER_OPERATION_COPY_AREA, compData)
    if (plane->driverProc->pfCanRender(plane) == TRUE)
    {
        if (plane->type == PLANE_TYPE_SURFACE)
        {
            rc |= CdiCompositeSurfacePlaneOnBackbuffer(compData, plane);
        }
        else if (plane->type == PLANE_TYPE_COLOR)
        {
            rc = CdiCompositeColorPlaneOnBackbuffer(compData, plane);
        }
        #ifdef FEATURE_ANIMAGIK_V3
            RenderPendingAnimationFrames();
            CdiCompositeAnimationOnBackbuffer(compData, plane);
        #endif
    }
    rc |= updatePrimarySD(compData);    /* Blit to Primary SD surface */
    rc |= updatePrimaryHD(compData);    /* Blit to Primary HD surface */
    if (compData->num_of_ops != 0)
    {
        Blitter_BatchEnd();
        compData->num_of_ops = 0;
    }
    return rc;
}

static uint8_t Compositor_GetOSDRefershSleepTimeInMilliseconds(void)
{
    return f_OSDRefershSleepTimeInMilliseconds;
}

static void Compositor_SetOSDRefershSleepTimeInMilliseconds(uint8_t OSDRefershSleepTimeInMilliseconds)
{
    f_OSDRefershSleepTimeInMilliseconds = OSDRefershSleepTimeInMilliseconds;
}

static void Compositor_ResetOSDRefershSleepTimeInMilliseconds(void)
{
    f_OSDRefershSleepTimeInMilliseconds = 0;
}

static BlitterBufferEx* getPrimarySurfaceHDExToUpdate(void)
{
    BlitterBufferEx* primaryHDBuffEx = surface_getPointerToPrimaryHDBuffEx0();
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
    if(CDIFLIP_isHDOSDFlipEnabled() == TRUE)
    {
        primaryHDBuffEx = surface_getPointerToPrimaryHDBuffEx1();
    }
#endif
    return primaryHDBuffEx;
}


