/****************************************************************************
 *  Copyright ( c ) 2010 :   N D S   L t d
 *  
 *  P R O P R I E T A R Y     &    C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Ltd.without
 *  whose prior written permission its contents must not be published, adapted 
 *  or reproduced in any form or disclosed or issued to any third party.

 *****************************************************************************
 * Project Name    :       Graphics
 * File Name       :       overtFP.c
 * Author          :       SindhuraP
 * Creation Date   :       22/06/2012
 * Description     :      
 *
 ************************************************************************** */
#include <stdio.h>
#include <string.h>
#include "type.h"
#include "davinciapi.h"
#include "davinci2d.h"
#include "davincidebug.h"
#include "cdi.h"
#include "dal_init.h"
#include "davinciapi_type.h"
#include "osd.h"
#include "davinciheap.h"
#include "plane.h"
#include "covertfp.h"
#include "apigui.h"
#ifdef FEATURE_ANIMAGIK_V3
#include "axaniminterface.h"
#include "axtype.h"
#include "dv3animhost.h"
#endif
#include "overtfp.h"
#include "genutil.h"

#define IS_FP_IN_FULLSCREEN ((isVideoWindowSet() && isVideoplaneEnabled() && IS_VIDEO_RUNNING_IN_FULLSCREEN)? TRUE: FALSE)

extern WINDOW_MANAGER_CLIENT_ID LGClientID ;
 
static FpParameters fpParams = {FALSE,FINGERPRINT_SAFE_AREA_TYPE_RESET,NULL,NULL,{0,0,0,0},{0,0,0,0}};
static void getRelativePosition(DavinciRect  *fpPosition, DavinciRect safeArea, DavinciRect fpArea );
#ifdef FEATURE_ANIMAGIK_V3
static STATUS createAnimagikAnimation(DavinciRect *newfpArea);
#endif
static BOOLEAN computePropportionateFPCoords(DavinciRect *fpPosition);

#define IS_FP_SAFEAREA_IN_FULLSCREEN (((fpParams.fpSafeArea.x == 0 && fpParams.fpSafeArea.y == 0 && fpParams.fpSafeArea.width == osdresolution_getInputScreenWidth()&& fpParams.fpSafeArea.height == osdresolution_getInputScreenHeight())||(fpParams.fpSafeArea.x == -1 && fpParams.fpSafeArea.y == -1 && fpParams.fpSafeArea.width == -1 && fpParams.fpSafeArea.height == -1)||(fpParams.fpSafeArea.x < 0 || fpParams.fpSafeArea.y < 0 || (fpParams.fpSafeArea.x + fpParams.fpSafeArea.width) > osdresolution_getInputScreenWidth()||(fpParams.fpSafeArea.y + fpParams.fpSafeArea.height) > osdresolution_getInputScreenHeight())) ? TRUE:FALSE)
#define INVALID_ANIM_CLIENT_HANDLE  NULL
#define INVALID_ANIMATOR    NULL
#define ANIMATION_LOOP_COUNT    0

#ifdef FEATURE_ANIMAGIK_V3

typedef struct __FP_Animation
{
    AX_IMAGE_STRUCT *frame_cfg;
    AX_ANIMATOR tag;
    AX_EFFECT_LIST effectList;
    AX_BASIC_ANIMATION animObj;
    void *planeID;
    SHORT nFrames;
}FP_Animation;

FP_Animation fpAnim;

#endif /*FEATURE_ANIMAGIK_V3*/

int32_t FingerPrint_SetParams(BOOLEAN fpState,void* goTag,void *fpBitmapTag,DavinciRect *fpArea)
{
    int32_t rc = ERR_DAVINCI_OK;

    DBG((CVR_API,MOD_FP,"FingerPrint_SetParams: Enter"));
    fpParams.fpPending = fpState;
    fpParams.fpBitmapTag = fpBitmapTag;
    fpParams.goTag = goTag;
    if(fpArea != NULL)
    {
        fpParams.fpArea = *fpArea;
    }
    else
    {
        memset(&fpParams.fpArea,0,sizeof(fpParams.fpArea));
    }
    DBG((CVR_MJR,MOD_FP,"FingerPrint_SetParams: fpParams.fpPending=%d fpParams.fpBitmapTag=%x ",fpParams.fpPending,fpParams.fpBitmapTag));
    DBG((CVR_MJR,MOD_FP,"FingerPrint_SetParams: fpParams.fpArea=[%d %d %d %d] ",fpParams.fpArea.x,fpParams.fpArea.y,fpParams.fpArea.width,fpParams.fpArea.height));
    return rc;
}

int32_t FingerPrint_SetSafeArea(FingerprintSafeArea *fpSafeareaData)
{
    GRAPHIC_OBJECT_FP *area = NULL;
    int32_t rc = ERR_DAVINCI_OK;

    DBG((CVR_MJR,MOD_FP,"FingerPrint_SetSafeArea: Enter"));

    if(fpSafeareaData->safeArea != NULL)
    {
        fpParams.fpSafeArea = *(fpSafeareaData->safeArea);
    }
    fpParams.fpSafeAreaflag= fpSafeareaData->type;

    DBG((CVR_MJR,MOD_FP,"FingerPrint_SetSafeArea: fpSafeArea[%d %d %d %d] fpSafeAreaflag=%d ",
        fpParams.fpSafeArea.x,fpParams.fpSafeArea.y,fpParams.fpSafeArea.width,
        fpParams.fpSafeArea.height,fpParams.fpSafeAreaflag));

    if ((area = GuiGetGraphicObject(fpParams.goTag)) != NULL)
    {
        if(area->fp_scrollable == FALSE)
        {
            rc = FingerPrint_Renderer();
        }
#ifdef FEATURE_ANIMAGIK_V3
        else
        {
            rc = FingerPrint_Anim_Renderer();
        }
#endif /*FEATURE_ANIMAGIK_V3*/
    }
    return rc;
}

static BOOLEAN computePropportionateFPCoords(DavinciRect *fpPosition)
{
    DavinciRect newfpArea = fpParams.fpArea;
    DavinciRect outputWindow = {0};
    BOOLEAN visibility =FALSE;

#ifdef GRAPHICS_FP_FOLLOW_VIDEO_WINDOW
    BOOLEAN followVideoWindow = TRUE;
    outputWindow = getViewportWindowRect();
    visibility =(isVideoplaneEnabled() && fpParams.fpPending);
#else
    BOOLEAN followVideoWindow = FALSE;
    outputWindow.x = 0;
    outputWindow.y = 0;
    outputWindow.width = daVinci3_GetCurrentOSDWidth();
    outputWindow.height = daVinci3_GetCurrentOSDHeight();
    visibility = fpParams.fpPending;
#endif
    
    DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: Enter "));
    if(visibility == TRUE)
    {
        newfpArea.x = ((fpParams.fpArea.x * daVinci3_GetCurrentOSDWidth()) / 720);
        newfpArea.y = ((fpParams.fpArea.y* daVinci3_GetCurrentOSDHeight()) / GenUtil_getSDHeight());
        DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: newfpArea.x = %d, newfpArea.y = %d", newfpArea.x, newfpArea.y));
        DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer:  fpParams.fpSafeAreaflag = %d", fpParams.fpSafeAreaflag));
        if(fpParams.fpSafeAreaflag == FINGERPRINT_SAFE_AREA_TYPE_WINDOW)
        {
            if(IS_FP_SAFEAREA_IN_FULLSCREEN)
            {
                *fpPosition = newfpArea;
                DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: FP_SAFEAREA_IS_IN_FULLSCREEN "));
            }
            else if(fpParams.fpSafeArea.width < newfpArea.width || fpParams.fpSafeArea.height < newfpArea.height)
            {
                visibility = FALSE;
                DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: fp is not fitting with in the safe area "));
            }
            else 
            {
                getRelativePosition(fpPosition,fpParams.fpSafeArea,newfpArea);
                DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: get relative position w.r.to safearea "));
            }
        }
        else
        {
            if(IS_FP_IN_FULLSCREEN || (followVideoWindow == FALSE) )
            {
                *fpPosition = newfpArea;
                DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: VIDEO_IS_IN_FULLSCREEN "));
            }
            else if(outputWindow.width < newfpArea.width || outputWindow.height < newfpArea.height)
            {
                visibility = FALSE;
                DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: fp is not fitting with in the video window "));
            }
            else 
            {
                getRelativePosition(fpPosition,outputWindow,newfpArea);
                DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: get relative position w.r.to videowindow "));
            }
        }
    }
    return visibility;
}

int32_t FingerPrint_Renderer(void)
{
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect fpPosition = fpParams.fpArea;
    BOOLEAN visibility = computePropportionateFPCoords(&fpPosition);
    if(fpParams.fpPending == TRUE)
    { 
        if(visibility == TRUE)
        {
            rc = daVinci3_SetPosition(LGClientID, fpParams.fpBitmapTag, fpPosition.x, fpPosition.y);
            rc |= daVinci3_SetVisibility(LGClientID, fpParams.fpBitmapTag, TRUE);
        }
        else
        {
            rc = daVinci3_SetVisibility(LGClientID, fpParams.fpBitmapTag, FALSE);
        }
    }
    DBG((CVR_MJR,MOD_FP,"FingerPrint_Renderer: visibility=%d NewfpPosition [%d %d %d %d] ",visibility,fpPosition.x,fpPosition.y,fpPosition.width,fpPosition.height));
    DBG((CVR_API,MOD_FP,"FingerPrint_Renderer: Exit rc=%d",rc));
    return rc;

}

static void getRelativePosition(DavinciRect  *fpPosition, DavinciRect safeArea, DavinciRect fpArea)
{
    DBG((CVR_API,MOD_FP,"getRelativePosition: Enter"));

    /* The below LOGIC:
     * The Finger Print will be moved to the relative position as it was shown 
     * in the FSV. Example: If it was shown in the middle of the FSV then it 
     * will be shown in the middle of the PIG Window.
     */
    fpPosition->x = safeArea.x + ((fpArea.x * safeArea.width)/daVinci3_GetCurrentOSDWidth());
    fpPosition->y = safeArea.y + ((fpArea.y * safeArea.height)/daVinci3_GetCurrentOSDHeight());
    if((fpPosition->x + fpArea.width) > (safeArea.x + safeArea.width))
    {
        fpPosition->x = safeArea.x + (safeArea.width - fpArea.width);  
    }
    if((fpPosition->y + fpArea.height) > (safeArea.y + safeArea.height))
    {
        fpPosition->y = safeArea.y + (safeArea.height - fpArea.height);
    }
    DBG((CVR_MJR,MOD_FP,"getRelativePosition: Exit - fpPosition->x=%d, fpPosition->y=%d ",fpPosition->x,fpPosition->y));
}

#ifdef FEATURE_ANIMAGIK_V3
int32_t FingerPrint_Anim_Renderer(void)
{
    BOOLEAN visibility = FALSE;
    int32_t rc = ERR_DAVINCI_OK;
    DavinciRect newfpArea = fpParams.fpArea;

    DBG((CVR_API,MOD_FP,"FingerPrint_Anim_Renderer: Enter"));

    if(fpParams.fpPending == TRUE)
    {
        visibility = computePropportionateFPCoords(&newfpArea);
        if(visibility == TRUE)
        {
            if ((fpAnim.animObj == NULL) || (fpAnim.tag == NULL))
            {
                rc = createAnimagikAnimation(&newfpArea);
                rc |= AX_StartAnimator(fpAnim.tag);
            }
            rc |= APIDavinci_SetVisibility(fpAnim.planeID, TRUE);
        }
    }
    return rc;
}
static STATUS createAnimagikAnimation(DavinciRect *newfpArea)
{
    STATUS status = ERROR;
    AX_EFFECT_LIST effectList = {0};
    AX_ANIMATION_CONFIGURATION config = {{0}};
    AX_CLIENT_HANDLE clientHandle = INVALID_ANIM_CLIENT_HANDLE;
    AX_ANIMATOR animator = INVALID_ANIMATOR;
    FP_Animation *anim_data = &fpAnim;
    void *planeID = fpParams.fpBitmapTag;
    GRAPHIC_OBJECT_FP *area = NULL;
    AX_POSITION startPos,endPos;
    BOOLEAN visibility = FALSE;
    hDavinciCanvas canvas;
    AX_IMAGE_STRUCT srcObj = { 0 };
    memset(&config, 0 , sizeof(AX_ANIMATION_CONFIGURATION));

    DBG((CVR_API,MOD_FP,"createAnimagikAnimation, newfpArea = {%d, %d, %d, %d}", newfpArea->x, newfpArea->y,newfpArea->width, newfpArea->height));
    /*Set anim config properties read from client.h*/
    if ((area = GuiGetGraphicObject(fpParams.goTag)) != NULL)
    {
        config.outputWidth = area->fp_anim_props.width;
        config.outputHeight = area->fp_anim_props.height;
        config.duration = area->fp_anim_props.anim_duration;
        startPos.xPos = newfpArea->x;
        startPos.yPos = newfpArea->y;
        endPos.xPos = area->fp_anim_props.end_pos.xPos;
        endPos.yPos = newfpArea->y;
        canvas = area->area_tag;
    }
    config.outputStartX = newfpArea->x;
    config.outputStartY = newfpArea->y;
    config.loopPlayMode = AX_LOOP_PLAY_FORWARD;
    config.progressionType = AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR;
    config.loopCount = ANIMATION_LOOP_COUNT;
    config.retainFrame = AX_TRUE;

    srcObj.bitmapWidth = config.outputWidth;
    srcObj.bitmapHeight = config.outputHeight;
    srcObj.pixelFormat=0;
    srcObj.bitmap = canvas;
    srcObj.userData = NULL;
    srcObj.inputRect.height = (SHORT)config.outputHeight;
    srcObj.inputRect.width = (SHORT)config.outputWidth;
    srcObj.inputRect.x = 0;
    srcObj.inputRect.y = 0;

    config.srcImage = srcObj;
    do /*Not a real loop*/
    {
        config.dstImage = davinciAnimagik_ConvertPlaneToAnimImage(planeID);
        if(AX_CreateEffectList(&effectList) != AX_OK)
        {
            APIDavinci_DestroyPlane(planeID);
            break;
        }
        if(AX_SetMoveEffect(effectList,startPos,endPos) != AX_OK)
        {
            APIDavinci_DestroyPlane(planeID);
            break;
        }

        if(AX_CreateBasicAnimation(&anim_data->animObj) != AX_OK)
        {
            APIDavinci_DestroyPlane(planeID);
            break;
        }
        config.listEffect = effectList;
        if(AX_ConfigureBasicAnimation(anim_data->animObj, config) != AX_OK)
        {
            AX_DisposeAnimObj(anim_data->animObj);
            APIDavinci_DestroyPlane(planeID);
            break;
        }
        if(daVinci3_GetAnimClient(DEFAULT_WINDOW_MANAGER_CLIENT_ID, &clientHandle) != ERR_DAVINCI_OK)
        {
            AX_DisposeAnimObj(anim_data->animObj);
            APIDavinci_DestroyPlane(planeID);
            break;
        }
        if(AX_CreateAnimator(&animator, clientHandle, anim_data->animObj) != AX_OK)
        {
            AX_DisposeAnimObj(anim_data->animObj);
            APIDavinci_DestroyPlane(planeID);
            break;
        }

        anim_data->tag = animator;
        anim_data->effectList = effectList;
        anim_data->planeID = planeID;
        status = OK;
    }while(0);
    DBG((CVR_API,MOD_FP,"createAnimagikAnimation : CreateAnimagikAnimation EXIT [%d]", status));
    return status;
}

void FingerPrint_Anim_Destroy(void)
{
    DBG((CVR_API,MOD_FP,"FingerPrint_Anim_Destroy enter"));

    if(ERR_DAVINCI_OK != APIDavinci_SetVisibility(fpAnim.planeID, FALSE))
        DBG((CVR_API,MOD_FP,"FingerPrint_Anim_Destroy: APIDavinci_SetVisibility failed"));

    if(AX_OK != AX_StopAnimator(fpAnim.tag))
        DBG((CVR_API,MOD_FP,"FingerPrint_Anim_Destroy:AX_StopAnimator failed"));

    if(AX_OK != AX_DestroyAnimator(fpAnim.tag))
        DBG((CVR_API,MOD_FP,"FingerPrint_Anim_Destroy:: AX_DestroyAnimator failed"));

    fpAnim.animObj = NULL;
    fpAnim.tag = NULL;

    return;
}
#endif /*FEATURE_ANIMAGIK_V3*/

#ifdef ENABLE_LP64_SUPPORT
void FingerPrint_GetTagAndPlaneID(uintptr_t* goTag, uintptr_t* PlaneID)
#else
void FingerPrint_GetTagAndPlaneID(int32_t* goTag, int32_t* PlaneID)
#endif /* ENABLE_LP64_SUPPORT */
{
#ifdef ENABLE_LP64_SUPPORT
    *goTag = (uintptr_t)fpParams.goTag;
    *PlaneID = (uintptr_t)fpParams.fpBitmapTag;
#else
    *goTag = (int32_t)fpParams.goTag;
    *PlaneID = (int32_t)fpParams.fpBitmapTag;
#endif /* ENABLE_LP64_SUPPORT */
    DBG((CVR_MJR,MOD_FP,"FingerPrint_GetTagAndPlaneID: Exit - goTag=%x, PlaneID=%x ",*goTag,*PlaneID));
}

/*for BMOCK*/
FpParameters* getFPParameters(void)
{
    return &fpParams;
}


