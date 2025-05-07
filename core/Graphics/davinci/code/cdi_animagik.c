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
*  File Name       : cdi_animagik.c
*  Description     : It contains animagik functions.
*  Author          : MHC-Graphics@nds.com
*  Module/Component: Graphics
*  Date            : 30-06-2011
*********************************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:     $$Author:     $$Date:    $
*
**********************************************************************************************/
#include <string.h>	/*memset*/
#include <ucos.h>	/*USHORT*/
#include <errno.h>
#include <poll.h>
#include <surface.h>
#include <blitter.h>
#include <common.h>
#include "apitype.h"	/* STATUS */
#include "davinci2d.h"
#include "davincidebug.h"
#include "dal_init.h"
#include "dal_flip.h"
#include "cdi.h"
#include "cdi_init.h"
#include "cdi_surface.h"
#include "api_cmm.h"
#include "davincianimagik.h"

#include "cdi_blitter.h"
#include "osdrenderingmode.h"
#include "cdi_animagik.h"
#include "dal_animagik.h"
#include "davinciapi.h"	/*int32_t*/
#include "genutil.h"
#include <assert.h>
#include "blit_init.h"
#include "davinci_compositor.h"
#ifdef ENABLE_DV3_OPENGL_MODE
#include "axaniminterface.h"
#include "ax3daniminterface.h"
#include "ax3dhostinterface.h"

#include "dv3dapi.h"
#endif
#ifdef FEATURE_ANIMAGIK
#include "axtype.h"
#endif /* FEATURE_ANIMAGIK */
#include "plane.h"

/* To check whether the animation objects need to be rendered once or twice on the destination buffer*/
#define IS_RENDER_ANIM_OBJECTS_ONETIME_TO_DEST_BUFFER ((IN_PER_PLANE_DEPTH_MODE_WITH_ANIM_PLANE || (axR->curS3DModel == MODEL_SAME_DEPTH_FOR_PLANES))?TRUE:FALSE)

/* If in per plane depth mode with animation plane enabled. */
#define IN_PER_PLANE_DEPTH_MODE_WITH_ANIM_PLANE (((axR->curS3DModel == MODEL_PER_PLANE_DEPTH) && isAnimationPlaneRequired())? TRUE: FALSE)

/******************STATIC VARIABLE DECL**********************************************************/
#ifndef FEATURE_ANIMAGIK_V3
static AX_REFRESH_FLAG f_animationPlaneRefreshStatus = AX_REFRESH_NOT_REQUIRED;  
#endif
static BOOLEAN f_animationBufferDirty = FALSE;  
static AX_RECT f_prevAnimationDirtyRect = {0};
static BlitterBufferEx f_animationBuffEx = {0};  
  
/***************STATIC VARIABLE DECL END*****************************************************/

static void assignBlitVal(CdiAxRenderer *axR);
static int32_t assignSrc(CdiAxRenderer *axR);
static int32_t assignDst(CdiAxRenderer *axR);
static AX_ERROR_CODE axBlit(CdiAxRenderer *axR);
static AX_ERROR_CODE CDI_RenderAnimationImageList(AX_BLIT_STRUCT* aeBlitStructArray, UBYTE numOfOps);
#ifdef ENABLE_DV3_OPENGL_MODE
static AX_ERROR_CODE CDI_Configure3DAnimation (AX_ABSTRACT_ANIMATION animObj, AX_3D_ANIMATION_CONFIGURATION config);
#endif
static STATUS SetOperationalArea(int32_t src1_x,int32_t src1_y,int32_t src1_w,int32_t src1_h,
                       int32_t dst_x,int32_t dst_y,int32_t dst_w,int32_t dst_h,OperationArea *opArea);
#ifndef FEATURE_ANIMAGIK_V3
extern BOOLEAN isAnimationPlaneRefreshRequired(AX_REFRESH_FLAG animationPlaneRefreshStatus);
/***********************************************************************************************************************************************************************************************************************/
AX_REFRESH_FLAG animagik_getAnimationPlaneRefreshStatus(void)
{
    return f_animationPlaneRefreshStatus;
}
#endif

BOOLEAN animagik_isAnimationBufferDirty(void)
{
    return f_animationBufferDirty;
}

BlitterBufferEx* animagik_getPointerToAnimationBuffEx(void)
{
    return &f_animationBuffEx;
}

static STATUS SetOperationalArea(int32_t src1_x, int32_t src1_y, int32_t src1_w, int32_t src1_h,
                          int32_t dst_x, int32_t dst_y, int32_t dst_w, int32_t dst_h, OperationArea *opArea)
{
    USHORT status = ERROR;

    if(opArea != NULL)
    {    status = OK;
        opArea->src1Area.position.x         = src1_x;
        opArea->src1Area.position.y         = src1_y;
        opArea->src1Area.dimension.width    = src1_w;
        opArea->src1Area.dimension.height   = src1_h;
        opArea->dstArea.position.x          = dst_x;
        opArea->dstArea.position.y          = dst_y;
        opArea->dstArea.dimension.width     = dst_w;
        opArea->dstArea.dimension.height    = dst_h;
    }

    return status;
}

void clearAnimPlane()
{
    if(isAnimationPlaneRequired())
    {
        OperationArea temp_opArea = {{{0}}};
        BlitterOperation blitterOp = {0, NULL};
        int32_t status = 0;
        BlitterFillAreaOperation fillAreaOp = {{0}};

        temp_opArea.dstArea.position.x = temp_opArea.dstArea.position.y = 0;
        temp_opArea.dstArea.dimension.width = INPUT_OSD_MAX_WIDTH;
        temp_opArea.dstArea.dimension.height = INPUT_OSD_MAX_HEIGHT;

        blitterOp.parameters = (void*)&fillAreaOp;
        if((status = blitter_populateOperations(NULL,NULL,&f_animationBuffEx,&temp_opArea,TRANSPARENT_COLOUR, ALPHA_MAX,0,BLITTER_OPERATION_FILL_AREA,&blitterOp)) == ERR_DAVINCI_OK)
        {
            status = blitter_executeOperationList(&blitterOp, 1);
        }
        else
        {
            DBG((CVR_ERR, MOD_DAL, "cdi_hd.c:: AE buffer Clearing failed \n"));
        }
    }
}

#ifdef ENABLE_DV3_OPENGL_MODE

AX_ANIM_STATE convertSceneAnimStateToAXState(SceneState animState)
{
    AX_ANIM_STATE axState = AX_ANIM_STATE_INVALID;

    switch(animState)
    {
        case SCENE_ANIM_STARTED:
            axState = AX_ANIM_STATE_STARTED;
        break;

        case SCENE_ANIM_END:
            axState = AX_ANIM_STATE_STOPPED;
        break;

        default:
            axState = AX_ANIM_STATE_INVALID;
        break;
    }

    return axState;
}

void CDI_Notify3DAnimationStatus(DV3D_SCN scnHandle, void *animObj, SceneState sceneAnimState)
{
    AX_ANIM_STATE axState = AX_ANIM_STATE_INVALID;
    
    axState = convertSceneAnimStateToAXState(sceneAnimState);

    AXHost_Notify3DAnimationStatus(animObj, axState);
    
    DBG((CVR_MJR, MOD_DAL, " scnHandle[%p] animObj[%p] axState[%d] sceneAnimState[%d]\n", 
                                scnHandle, animObj, axState, sceneAnimState));
}

static AX_ERROR_CODE CDI_Activate3DAnimation (AX_UINT32 scnHandle)
{
    DBG((CVR_CTN, MOD_DAL, " Yet to Implement"));

    return AX_ERROR;
}


static AX_ERROR_CODE CDI_Start3DAnimation (AX_UINT32 scnHandle)
{
    DBG((CVR_CTN, MOD_DAL, " Yet to Implement"));

    return AX_ERROR;
}

static AX_ERROR_CODE CDI_Stop3DAnimation (AX_UINT32 scnHandle)
{
    dv3d_stopAnimation(scnHandle);    
}

static AX_ERROR_CODE CDI_Hide3DAnimation (AX_UINT32 scnHandle)
{
    DBG((CVR_CTN, MOD_DAL, " Yet to Implement"));

    return AX_ERROR;
}

static AX_ERROR_CODE CDI_Show3DAnimation (AX_UINT32 scnHandle)
{
    DBG((CVR_CTN, MOD_DAL, " Yet to Implement"));

    return AX_ERROR;    
}

static AX_ERROR_CODE CDI_Destroy3DAnimation (AX_UINT32 scnHandle)
{
    DBG((CVR_CTN, MOD_DAL, " Yet to Implement"));

    return AX_ERROR;    
}

static AX_ERROR_CODE CDI_Configure3DAnimation (AX_ABSTRACT_ANIMATION animObj, AX_3D_ANIMATION_CONFIGURATION config)
{
    SceneAnimConfig scnAnim = { 0 };

    scnAnim.m_StartMarker = config.startTime;
    scnAnim.m_EndMarker = config.endTime;
    scnAnim.m_LoopCount = config.loopCount;

    if(config.loopPlayMode != AX_NO_LOOP_PLAY)
    {
        scnAnim.m_IsLoopAnimation = true;
    }
    else
    {
        scnAnim.m_IsLoopAnimation = false;
    }
    scnAnim.userData = (void*) animObj;
    scnAnim.pSceneAnimStatusCbk =  CDI_Notify3DAnimationStatus;
    
    dv3d_configureAnimation((void *)config.sceneHandle, scnAnim);

    return AX_OK;
}
#endif /*ENABLE_DV3_OPENGL_MODE*/

uint8_t InitAnimationEngine(void)
{
#ifdef ENABLE_DV3_OPENGL_MODE
    AX_3D_INIT_PARAM initParam = { 0 };
#endif /* ENABLE_DV3_OPENGL_MODE */
	
    davinciAnimagik_InitAnimEngine(CDI_RenderAnimationImageList, AX_MAX_NO_OF_CLIENTS, AX_FALSE, AX_FALSE);
    
#ifdef ENABLE_DV3_OPENGL_MODE	
    initParam.pfConfigure = CDI_Configure3DAnimation;
    initParam.pfActivate = CDI_Activate3DAnimation;
    initParam.pfStart = CDI_Start3DAnimation;
    initParam.pfStop = CDI_Stop3DAnimation;
    initParam.pfShow = CDI_Show3DAnimation;
    initParam.pfHide = CDI_Hide3DAnimation;
    initParam.pfDestroy = CDI_Destroy3DAnimation;
    
    davinciAnimagik_Init3DAnimEngine(initParam);
#endif /*ENABLE_DV3_OPENGL_MODE*/	

	return 0;
}

#ifdef FEATURE_ANIMAGIK_V3
static int32_t RenderAnimationFrames( void)
{
    int32_t status = ERROR;
    DavinciRect davinci_rect = {0};
    DavinciAnimHandle animClientContext = daVinciAnimagik_GetAnimClient();
    AX_ERROR_CODE ax_status = AX_ERROR;
    AX_BOOL hasActiveAnimation = AX_FALSE;

    if(animClientContext != NULL)
    {
        ax_status = AXHost_AdvanceRefreshCycle((AX_CLIENT_HANDLE)animClientContext);

        AXHost_IsActiveAnimationsAvailable((AX_CLIENT_HANDLE)animClientContext, &hasActiveAnimation );
    }

    f_animationBufferDirty = (BOOLEAN)hasActiveAnimation;

    if (f_animationBufferDirty == TRUE )
    {
        AX_RECT ax_rect = {0};

        if((AXHost_GetDirtyRect((AX_CLIENT_HANDLE)animClientContext, &ax_rect) == AX_OK))
        {
            davinci_rect.x      =   ax_rect.x;
            davinci_rect.y      =   ax_rect.y;
            davinci_rect.width  =   ax_rect.width;
            davinci_rect.height =   ax_rect.height;
            
            CDI_Update_DirtyRect(davinci_rect);
            if(!isAnimationPlaneRequired())
            {
            /* Since BackBuffer is considered as Animation plane,
             * to clear previous animation frames, Backbuffer as to
             * blended with stillplane + onscreen with previous animation dirty rect
             */
                if ( f_prevAnimationDirtyRect.width != 0 ) /* To ensure valid rect */
                {
                    davinci_rect.x      =   f_prevAnimationDirtyRect.x;
                    davinci_rect.y      =   f_prevAnimationDirtyRect.y;
                    davinci_rect.width  =   f_prevAnimationDirtyRect.width;
                    davinci_rect.height =   f_prevAnimationDirtyRect.height;
                    CDI_Update_DirtyRect(davinci_rect);
                }
            /* Set the current Animation dirty rect as previous */
                f_prevAnimationDirtyRect = ax_rect;
            }
            surface_setOnscreenDirtyStatus(TRUE);
            status = OK;
        }
    }
    else
    {

        if(!isAnimationPlaneRequired())
        {
        /* if there are no animations and if previous animation dirty rect is valid, then make it invalid */
            if(f_prevAnimationDirtyRect.width != 0)
            {
                memset((void*)&f_prevAnimationDirtyRect, 0, sizeof(f_prevAnimationDirtyRect));
            }
        }
    }
    return status;
}

BOOLEAN IsActiveAnimationsAvailable(void)
{
    DavinciAnimHandle animClientContext = daVinciAnimagik_GetAnimClient();
    AX_BOOL hasActiveAnimation = AX_FALSE;
    AXHost_IsActiveAnimationsAvailable((AX_CLIENT_HANDLE)animClientContext, &hasActiveAnimation);
    return hasActiveAnimation;
}

#else
static int32_t RenderAnimationFrames( void)
{
    int32_t status = ERROR;
    DavinciRect davinci_rect = {0};
    AX_CLIENT_ID clientId = AX_ILLEGAL_CLIENT_ID;
    clientId = daVinciAnimagik_GetDefaultClientId();
    APIAXSys_HasActiveAnimationObject(clientId, &f_animationPlaneRefreshStatus);
	f_animationBufferDirty = isAnimationPlaneRefreshRequired(f_animationPlaneRefreshStatus);
	if(f_animationBufferDirty == TRUE)
	{
		AX_RECT ax_rect = {0};
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
		enableHDOSDFlip();
#endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */
		if((APIAXSys_AdvanceRefreshCycle(clientId) == AX_OK) && (APIAXSys_GetDirtyRect(clientId, &ax_rect) == AX_OK))
		{
			davinci_rect.x		=	ax_rect.x;
			ax_rect.y			+=	Y_COORDINATE_CORRECTION_SHIFT;
			davinci_rect.y		=	ax_rect.y;
			davinci_rect.width	=	ax_rect.width;
			davinci_rect.height =	ax_rect.height;

			CDI_Update_DirtyRect(davinci_rect);
			if(!isAnimationPlaneRequired())
			{
				/* Since BackBuffer is considered as Animation plane,
				* to clear previous animation frames, Backbuffer as to
				* blended with stillplane + onscreen with previous animation dirty rect
				*/
				if ( f_prevAnimationDirtyRect.width != 0 ) /* To ensure valid rect */
				{
					davinci_rect.x		=	f_prevAnimationDirtyRect.x;
					davinci_rect.y		=	f_prevAnimationDirtyRect.y;
					davinci_rect.width	=	f_prevAnimationDirtyRect.width;
					davinci_rect.height =	f_prevAnimationDirtyRect.height;
					CDI_Update_DirtyRect(davinci_rect);
				}
				/* Set the current Animation dirty rect as previous */
				f_prevAnimationDirtyRect = ax_rect;
			}
			surface_setOnscreenDirtyStatus(TRUE);
			status = OK;
		}
	}
    else
    {
#ifdef GRAPHICS_SYNC_REFRESH_FLIP_MODEL
        disableHDOSDFlip();
#endif /* GRAPHICS_SYNC_REFRESH_FLIP_MODEL */
        if(!isAnimationPlaneRequired())
        {
        /* if there are no animations and if previous animation dirty rect is valid, then make it invalid */
            if(f_prevAnimationDirtyRect.width != 0)
            {
                memset((void*)&f_prevAnimationDirtyRect, 0, sizeof(f_prevAnimationDirtyRect));
            }
        }
    }

    return status;
}

#endif /* !FEATURE_ANIMAGIK_V3 */

int RenderPendingAnimationFrames( void)
{
    int32_t status = ERROR;

    status = RenderAnimationFrames();

    return status;
}

BOOLEAN isAnimationPlaneRequired(void)
{
    BOOLEAN isAnimationPlane = TRUE;
    uint32_t osdformat = 0;
    cdi_getosdformat(&osdformat);
    if(GenUtil_GetSystemPixelFormat() == DAVINCI_PIXEL_FORMAT_ARGB32_PACKED_PREMULT)
        isAnimationPlane = FALSE;
    return isAnimationPlane;
    
}
/************************************************Animation renderer *********************************************/
static void assignBlitVal(CdiAxRenderer *axR)
{
    if (axR->aeBlit[axR->nOp].blendMode == AX_BLEND_MODE_DST_OVER )
    {
        axR->blendmode = BLITTER_ALPHA_BLEND_DST_OVER;
    }
    else
    {
        axR->blendmode = BLITTER_ALPHA_BLEND_SRC_OVER;
    }

    switch(axR->aeBlit[axR->nOp].blitMode)
    {
        case AX_BLIT_MODE_COPY_AREA:
            axR->blitmode = BLITTER_OPERATION_RESIZE_AREA;
            break;
        case AX_BLIT_MODE_BLEND_AREA:
            axR->blitmode = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
            break;
        case AX_BLIT_MODE_FILL_AREA:
            axR->blitmode = BLITTER_OPERATION_FILL_AREA;
            break;
        case AX_BLIT_MODE_RESIZE_BLEND_AREA:
            axR->blitmode = BLITTER_OPERATION_RESIZE_AND_BLEND_AREA;
            break;
        default:
            DBG((CVR_ERR, MOD_DAL, "CDI_HD.c :: Invalid blit mode from AE \n"));
            break;
    }
}

static int32_t assignSrc(CdiAxRenderer *axR)
{
    int32_t status = ERR_DAVINCI_FAILED;
    axR->srcCanvas = NULL;
    if (axR->aeBlit[axR->nOp].srcArea1.bitmap != NULL)
    {
        axR->srcCanvas = ((DavinciCanvas*) axR->aeBlit[axR->nOp].srcArea1.bitmap);
#ifdef DAVINCI_ENABLE_CANVAS_VALIDATION
        status = davinci2D_IsCanvasValid(axR->srcCanvas);
        if(status == FALSE)
        {
            DBG((CVR_ERR, MOD_DAL, "assignSrc: Invalid src Canvas[0x%X]", axR->srcCanvas));
            assert(status);
        }
#endif
        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(axR->srcCanvas, &axR->anisrc);

        axR->srcBlitterBufEx = &axR->anisrc;
        status = ERR_DAVINCI_OK;
    }
    return status;
}

static int32_t assignDst (CdiAxRenderer *axR)
{
    int32_t status = ERR_DAVINCI_FAILED;

            /* check for valid Destination DavinciCanvas */
    if ( axR->aeBlit[axR->nOp].dstArea.bitmap != NULL)
    {
        DBG((CVR_MJR, MOD_DAL, " cdi_hd.c::renderimlist:: assume its a retain axR->srcCanvas \n"));
        axR->dstCanvas = ((DavinciCanvas*) axR->aeBlit[axR->nOp].dstArea.bitmap);
#ifdef DAVINCI_ENABLE_CANVAS_VALIDATION
        status = davinci2D_IsCanvasValid(axR->dstCanvas);
        if(status == FALSE)
        {
            DBG((CVR_ERR, MOD_DAL, "assignDst: Invalid dst Canvas[0x%X]", axR->dstCanvas));
            assert(status);
        }
#endif       

        Blitter_PopulateBlitBufferExFromCanvasWithoutDataPtr(axR->dstCanvas, &axR->aniDst);
        axR->dstBlitterBufEx = &axR->aniDst;
        status = ERR_DAVINCI_OK;
        
        axR->aeBlit[axR->nOp].outputRect.x =    axR->dstCanvas->driverData->x;
        axR->aeBlit[axR->nOp].outputRect.y  = axR->dstCanvas->driverData->y;
    }
    else/* considered as Animation plane*/
    {
        /*
         * Incase of animation has to be rendered on top of the user specified plane the below 
         * code has to be enabled
         * axR->dstBlitterBufEx = (BlitterBufferEx*)(axR->aeBlit[axR->nOp].dstArea.userData);
         */
        axR->dstCanvas = NULL;

#ifdef FEATURE_ANIMAGIK_V3
        /*Animation has to be rendered on the backbuffer ie floating animations*/
        axR->dstBlitterBufEx = init_getPointerToBackbuffEx();
#else
        axR->dstBlitterBufEx = (BlitterBufferEx*)(axR->aeBlit[axR->nOp].dstArea.userData);        
#endif /*FEATURE_ANIMAGIK_V3*/        
    }
    return status;
}

static AX_ERROR_CODE axBlit(CdiAxRenderer *axR)
{
    AX_ERROR_CODE errCode = AX_ERROR;
    int32_t status = ERR_DAVINCI_FAILED;

    if((axR->srcBlitterBufEx!=NULL) && (axR->dstBlitterBufEx->buffer.bitmap.data != NULL))
    {
        DavinciCanvas * srcCanvasToRelease = NULL;
        DavinciCanvas * dstCanvasToRelease = NULL;
        
        srcCanvasToRelease = axR->srcCanvas;
        dstCanvasToRelease = axR->dstCanvas;

#ifndef FEATURE_ANIMAGIK_V3
        axR->aeBlit[axR->nOp].outputRect.y +=  Y_COORDINATE_CORRECTION_SHIFT;
#endif /*!FEATURE_ANIMAGIK_V3*/
        if (IS_RENDER_ANIM_OBJECTS_ONETIME_TO_DEST_BUFFER || (axR->curOSDMode == DAVINCI_OSD_RENDERING_MODE_NORMAL))
        {
            SetOperationalArea (
                axR->aeBlit[axR->nOp].srcArea1.inputRect.x,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.y,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.width,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.height,
                axR->aeBlit[axR->nOp].outputRect.x ,
                axR->aeBlit[axR->nOp].outputRect.y ,
                axR->aeBlit[axR->nOp].outputRect.width,
                axR->aeBlit[axR->nOp].outputRect.height,
                &axR->opArea);

            status = DAL_PopulateAnimationData(axR->srcBlitterBufEx, axR->dstBlitterBufEx,
                                                &axR->opArea, axR->aeBlit[axR->nOp].color,
                axR->aeBlit[axR->nOp].globalAlpha,
                                                axR->blendmode, axR->blitmode,
                                                srcCanvasToRelease, dstCanvasToRelease);

        }
        else if (axR->curS3DModel == MODEL_PER_PLANE_DEPTH )
        {
            OSDRenderingMode_S3DGetPlaneDisparityValue(DAVINCI_PLANE_TYPE_OSD, &axR->hShift);

            SetOperationalArea (
                axR->aeBlit[axR->nOp].srcArea1.inputRect.x,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.y,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.width,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.height,
                axR->aeBlit[axR->nOp].outputRect.x/2 -  axR->aeBlit[axR->nOp].outputRect.x*axR->hShift/osdresolution_getInputScreenWidth()+ axR->hShift ,
                axR->aeBlit[axR->nOp].outputRect.y ,
                axR->aeBlit[axR->nOp].outputRect.width/2 - axR->aeBlit[axR->nOp].outputRect.width*axR->hShift/osdresolution_getInputScreenWidth(),
                axR->aeBlit[axR->nOp].outputRect.height,
                &axR->opArea);
            status = DAL_PopulateAnimationData(axR->srcBlitterBufEx, axR->dstBlitterBufEx,
                                                &axR->opArea, axR->aeBlit[axR->nOp].color,
                                                axR->aeBlit[axR->nOp].globalAlpha,
                                                axR->blendmode, axR->blitmode,
                                                srcCanvasToRelease, dstCanvasToRelease);

            SetOperationalArea (
                axR->aeBlit[axR->nOp].srcArea1.inputRect.x,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.y,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.width,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.height,
                axR->aeBlit[axR->nOp].outputRect.x/2 -  axR->aeBlit[axR->nOp].outputRect.x*axR->hShift/osdresolution_getInputScreenWidth() + osdresolution_getInputScreenWidth()/2,
                axR->aeBlit[axR->nOp].outputRect.y ,
                axR->aeBlit[axR->nOp].outputRect.width/2 - axR->aeBlit[axR->nOp].outputRect.width*axR->hShift/osdresolution_getInputScreenWidth() ,
                axR->aeBlit[axR->nOp].outputRect.height,
                &axR->opArea);

            status = DAL_PopulateAnimationData(axR->srcBlitterBufEx, axR->dstBlitterBufEx,
                                                &axR->opArea, axR->aeBlit[axR->nOp].color,
                                                axR->aeBlit[axR->nOp].globalAlpha,
                                                axR->blendmode, axR->blitmode,
                                                srcCanvasToRelease, dstCanvasToRelease);

        }

        if ( status == ERR_DAVINCI_FAILED )
        {
            errCode = AX_ERROR;

            DBG((CVR_ERR, MOD_DAL, " cdi_hd.c::renderimlist:: srcData[0x%x] in.x[%d] in.y[%d] in.w[%d] in.h[%d] out.x[%d] out.y[%d] out.w[%d] out.h[%d] axR->blitmode[%d]al[%d]    \n",
                axR->aeBlit[axR->nOp].srcArea1.bitmap,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.x,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.y,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.width,
                axR->aeBlit[axR->nOp].srcArea1.inputRect.height,
                axR->aeBlit[axR->nOp].outputRect.x ,
                axR->aeBlit[axR->nOp].outputRect.y ,
                axR->aeBlit[axR->nOp].outputRect.width,
                axR->aeBlit[axR->nOp].outputRect.height,
                axR->blitmode,
                axR->aeBlit[axR->nOp].globalAlpha));
        }
        else
        {
            errCode = AX_OK;
        }
    }
    return errCode;
}

static AX_ERROR_CODE CDI_RenderAnimationImageList (AX_BLIT_STRUCT* aeBlit, UBYTE numOfOps)
{
    AX_ERROR_CODE errCode = AX_ERROR;
    CdiAxRenderer axR;   
    memset(&axR, 0, sizeof(axR));

    axR.aeBlit = aeBlit;
    axR.curS3DModel = OSDRenderingMode_S3DGetRenderingModel();
    OSDRenderingMode_GetMode(&axR.curOSDMode);

    if(numOfOps <= MAX_MULTI_OP_SUPPORTED)
    {
        for (axR.nOp = 0; axR.nOp < numOfOps; axR.nOp++ )
        {
            assignSrc(&axR);
            assignBlitVal(&axR);
            assignDst(&axR);
            errCode = axBlit(&axR);

            }
        }

    if ( errCode == AX_ERROR )
    {
        DBG((CVR_ERR, MOD_DAL, "CDI_HD.c :: CDI_RenderAnimationImageList errCode[%d] \n", errCode));
    }
    return errCode;
}

#ifdef FEATURE_ANIMAGIK_V3
int32_t DAL_GetAnimDestinationPlaneProp(AX_IMAGE_HANDLE destPlaneObj, AX_RECT *outParams)
{
    DavinciPlaneParams outPlaneParams = { 0 };
    int32_t errorCode = ERR_DAVINCI_BADPARAM;
    
    if((outParams != NULL) && (destPlaneObj != 0))
    {
        /*Render the animation based on the plane coordinate*/
        DavinciPlane_GetParameters((void *)destPlaneObj, &outPlaneParams);

        outParams->x = outPlaneParams.outputWindow.x;
        outParams->y = outPlaneParams.outputWindow.y;
        outParams->width = outPlaneParams.outputWindow.width;
        outParams->height = outPlaneParams.outputWindow.height;

        errorCode = ERR_DAVINCI_OK;
    }
    
    return errorCode;
}
#endif /* FEATURE_ANIMAGIK_V3 */

AX_IMAGE_STRUCT DAL_getDefaultAnimDst(void)
{
    AX_IMAGE_STRUCT planeStruct = { 0 };

    /*TODO:: Handle for the separate animation plane*/
    planeStruct.pixelFormat = AX_PIXEL_FORMAT_ARGB_8888;
    planeStruct.bitmapWidth = INPUT_OSD_MAX_WIDTH;
    planeStruct.bitmapHeight = INPUT_OSD_MAX_HEIGHT;
    
    planeStruct.inputRect.x = 0;
    planeStruct.inputRect.y = 0;
    planeStruct.inputRect.width = INPUT_OSD_MAX_WIDTH;
    planeStruct.inputRect.height = INPUT_OSD_MAX_HEIGHT;
    
    planeStruct.paletteData = NULL;
    
    planeStruct.userData = (void *)init_getPointerToBackbuffEx();
    planeStruct.bitmap = NULL;
    
#ifdef FEATURE_ANIMAGIK_V3
    planeStruct.imageHandle = (AX_IMAGE_HANDLE)init_getPointerToBackbuffEx();
#endif /* FEATURE_ANIMAGIK_V3 */
        
    return planeStruct;
}

int32_t DAL_destroyDefaultAnimDst(void)
{
    int32_t status = ERR_DAVINCI_OK;
    /*TODO: Handle for separate plane*/
    return status;
}

int32_t DAL_createDefaultAnimDst( void )
{
    int32_t status = ERR_DAVINCI_OK;
    /*TODO: Handle for separate plane*/
    return status;
}

BOOLEAN DAL_IsClearAnimBufferReqd(void)
{
    /*TODO: Handle for separate plane*/
    return FALSE;
}

