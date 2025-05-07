/*****************************************************************************
*  Copyright (c) 1995 - 2004  : NDS Limited
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation is vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the licence that you have entered into with NDS Limited. Use of
*  this material without an express licence from NDS Limited shall be
*  an infringement of copyright and any other intellectual property
*  rights that may be incorporated with this material.
******************************************************************************
*
*  Project Name        :    Animagik
*  Task/Module Name    :    Graphics
*  File Name           :    animagikv3.c
*  Author              :    Uvaraja Pandian
*  Creation Date       :    2 2012
*
*  Description         :    Interface for the animagik version v3
*                      :
*
******************************************************************************/



#include <string.h>
#include "type.h"
#include "ucos.h"

#include "device.h"
#include "apitype.h"
#include "xtvtypes.h"
#include "apisvm.h"
#include "apihdtv.h"
#include "api_cmm.h"
#include "apigui.h"
#include "davinciapi.h"
#include "api_dvci.h"
#include "apigfx.h"
#include "apigui32.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciglob.h"
#include "davinciheap.h"

#include "axtype.h"
#include "davincianimagik.h"
#include "dal_animagik.h"
#include "dal_init.h"

#include "davinci_profiling.h"
#include "davinci_canvascache.h"

ULONG allocCnt = 0;
ULONG deAllocCnt = 0;
ULONG allocSize = 0;

#ifdef FEATURE_ANIMAGIK
/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinci3_CreateAnimation                                                                                        *
 *                                                                                                                                  *
 *  Description   : API to create a animation object                                                                             *
 *  Parameters    :                                                                                                             *
 *                    1>  DavinciAnimCfg *animationConfig - Configuration to create an animation object                *
 *                    2>  DavinciAnimTag* animationTag => On successful creation, repective animation objects tag is returned    *                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
 int32_t daVinci3_CreateAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimCfg *animationConfig, DavinciAnimTag* animationTag)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateAnimation"));
    if(animationConfig != NULL)
    {
        status = daVinciGLOB_Lock( clientID );
        if(status == ERR_DAVINCI_OK )
        {
            status  = daVinciAnimagik_CreateAnimation(animationConfig, animationTag);
            daVinciGLOB_Unlock();
        }
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_CreateAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_CreateAnimation,diff_time);
    return status;
}

/*********************************************************************************************
 *  Function Name : daVinci3_SetAnimationCfg
 *
 *  Description      : API to re-configure an animation object
 *  Parameters      :
 *                  1> DavinciAnimCfg *animationConfig - Configuration to create an animation object
 *                  2> DavinciAnimTag animationTag - Respective animation tag
 *                  3> startFromCurrentFrame decides whether to consider the current frame as start frame and
 *                      the animation looks like continues animation
 *  Returns           : Returns appropriate Davinci Error Code
 *********************************************************************************************/
int32_t daVinci3_SetAnimationCfg(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimCfg *animationConfig, DavinciAnimTag animationTag, BOOLEAN startFromCurrentFrame)
{
    int32_t status = ERR_DAVINCI_BADPARAM;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationCfg"));
    if(animationConfig != NULL)
    {
        status = daVinciGLOB_Lock( clientID );
        if(status == ERR_DAVINCI_OK )
        {
            status  = daVinciAnimagik_SetAnimationCfg(animationConfig, animationTag, startFromCurrentFrame);
            daVinciGLOB_Unlock();
        }
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationCfg - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetAnimationCfg,diff_time);
    return status;
}

/********************************************************************************************************************************
 *
 *  Function Name : daVinci3_StartAnimation
 *
 *  Description   : API to start an animation object, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state                 *
 *  Parameters    :                                                                                                             *
 *                    1>  DavinciAnimTag* animationTag - Animation object Tag                                                 *
 *                                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/

int32_t daVinci3_StartAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_StartAnimation"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_StartAnimation(animationTag);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_StartAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_StartAnimation,diff_time);
    return status;
}

/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinci3_PauseAnimation                                                                                        *
 *                                                                                                                                  *
 *  Description   : API to pause an animation, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state                         *
 *  Parameters    :                                                                                                             *
 *                    1>  DavinciAnimTag* animationTag - Animation object Tag                                                 *
 *                                                                                                                                 *
 *  Returns       : Returns appropriate Davinci Error Code                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/

int32_t daVinci3_PauseAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_PauseAnimation"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciAnimagik_PauseAnimation(animationTag);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_PauseAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_PauseAnimation,diff_time);
    return status;
}



/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinci3_ResumeAnimation                                                                                        *
 *                                                                                                                                  *
 *  Description   : API to resume an animation, which is in AX_OBJECT_PAUSE state                                                 *
 *  Parameters    :                                                                                                             *
 *                    1>  DavinciAnimTag* animationTag - Animation object Tag                                                 *
 *                                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/

int32_t daVinci3_ResumeAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_ResumeAnimation"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status    = daVinciAnimagik_ResumeAnimation(animationTag);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_ResumeAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_ResumeAnimation,diff_time);
    return status;
}



/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinci3_StopAnimation                                                                                            *
 *                                                                                                                                  *
 *  Description   : API to stop an animation, which is in AX_OBJECT_STARTED or AX_OBJECT_PAUSED state                             *
 *  Parameters    :                                                                                                             *
 *                    1>  DavinciAnimTag* animationTag - Animation object Tag                                                 *
 *                                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/

int32_t daVinci3_StopAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_StopAnimation"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciAnimagik_StopAnimation(animationTag);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_StopAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_StopAnimation,diff_time);
    return status;
}



/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinci3_DestroyAnimation                                                                                        *
 *                                                                                                                                  *
 *  Description   : API to destroy an animation object                                                                             *
 *  Parameters    :                                                                                                             *
 *                    1>  DavinciAnimTag* animationTag - Animation object Tag                                                 *
 *                    2>  BOOLEAN retainLastFrame - whether to retain last frame on apllication buffer                       *
 *                                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
int32_t daVinci3_DestroyAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag, hDavinciCanvas cacheCanvas)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyAnimation"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciAnimagik_DestroyAnimation(animationTag, cacheCanvas);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyAnimation,diff_time);
    return status;
}

/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinci3_DestroyAnimation                                                                                        *
 *                                                                                                                                  *
 *  Description   : API to destroy all animation objects                                                                             *
 *  Parameters    :                                                                                                             *
 *                                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
int32_t daVinci3_DestroyAllAnimations(WINDOW_MANAGER_CLIENT_ID clientID )
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyAllAnimations"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_DestroyAllAnimations();
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_DestroyAllAnimations - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_DestroyAllAnimations,diff_time);
    return status;
}


/*****************************************************************************************
*
*  Function Name : daVinci3_SetAnimationCallback
*
*  Description     : Registers the client's callback function for notifying animation state.
*
*  Parameters     :
*
*  Changes         :
*
*  Returns         :
*
*****************************************************************************************/
int32_t daVinci3_SetAnimationCallback(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimStatusCallback callbackFunction)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationCallback"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciAnimagik_SetAnimationCallback(callbackFunction);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationCallback - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetAnimationCallback,diff_time);
    return status;
}
/*****************************************Davinci-Animagik private API definition***************************************************/

/******************************************************Group Animation Apis*****************************************************/
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_AnimationSendToBack                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_AnimationSendToBack(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag)
 {
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_AnimationSendToBack"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_AnimationSendToBack(animationTag);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_AnimationSendToBack - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_AnimationSendToBack,diff_time);
    return status;
 }

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_SetAnimationZIndex                                                                                 *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  DavinciAnimTag animationTag                                                                        *
 *                  2>  LONG nZIndex : The Z-Index of the Animation which needs to be set.                                 *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_SetAnimationZIndex(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag, LONG nZIndex)
 {
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationZIndex"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_SetAnimationZIndex(animationTag, nZIndex);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationZIndex - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetAnimationZIndex,diff_time);
    return status;
 }
 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_AnimationBringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_AnimationBringToFront(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag)
 {
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_AnimationBringToFront"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_AnimationBringToFront(animationTag);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_AnimationBringToFront - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_AnimationBringToFront,diff_time);
    return status;
 }

/***********************************************************************************
 *
 *  Function Name : daVinci3_SetAnimationBoundary
 *
 *  Description   : API to set animation boundary, since APP is registered for OUT_OF_BOUND notification
 *  Parameters    :
 *                  1>  DavinciAnimTag aniTag
 *                  2>  DavinciRect *boundaryRect
 *  Returns       : Returns AX_ERROR_CODE
 *
 ***********************************************************************************/
 int32_t daVinci3_SetAnimationBoundary(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag aniTag, DavinciRect *boundaryRect)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationBoundary"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinciAnimagik_SetAnimationBoundary(aniTag, boundaryRect);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_SetAnimationBoundary - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_SetAnimationBoundary,diff_time);
    return status;
 }
/***********************************************************************************
 *
 *  Function Name : daVinci3_GetZIndex
 *
 *  Description   : API to get animation z-order
 *  Parameters    :
 *                  1>  DavinciAnimTag aniTag
 *                  2>  int32_t *ZIndex
 *  Returns       : Returns AX_ERROR_CODE
 *
 ***********************************************************************************/
 int32_t daVinci3_GetZIndex(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag aniTag, int32_t *ZIndex)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetZIndex"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinciAnimagik_GetZIndex(aniTag, ZIndex);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetZIndex - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetZIndex,diff_time);
    return status;
 }
/***********************************************************************************
 *
 *  Function Name : daVinci3_GetCurrentAnimationBounds
 *
 *  Description   : API to get animation current bounds.
 *  Parameters    :
 *                  1>  DavinciAnimTag aniTag
 *                  2>  DavinciRect *currentBound
 *  Returns       : Returns AX_ERROR_CODE
 *
 ***********************************************************************************/
 int32_t daVinci3_GetCurrentAnimationBounds(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag aniTag, DavinciRect *currentBound)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCurrentAnimationBounds"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
        status = daVinciAnimagik_GetCurrentAnimationBounds(aniTag, currentBound);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GetCurrentAnimationBounds - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GetCurrentAnimationBounds,diff_time);
    return status;
 }
/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinci3_HideAnimation                                                                                        *
 *                                                                                                                                  *
 *  Description   : API to hide an animation object                                                                             *
 *  Parameters    :                                                                                                             *
 *                    1>  DavinciAnimTag* animationTag - Animation object Tag                                                 *
 *                                                                                                                                *
 *  Returns       : Returns appropriate Davinci Error Code                                                                        *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
int32_t daVinci3_HideAnimation(WINDOW_MANAGER_CLIENT_ID clientID, DavinciAnimTag animationTag, BOOLEAN enable)
{
    int32_t status = ERR_DAVINCI_FAILED;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_HideAnimation"));
    status = daVinciGLOB_Lock( clientID );
    if (status == ERR_DAVINCI_OK)
    {
        status  = daVinciAnimagik_HideAnimation(animationTag, enable);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_HideAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_HideAnimation,diff_time);
    return status;
}


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupCreate                                                                                           *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which is created                                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupCreate(WINDOW_MANAGER_CLIENT_ID clientID, ULONG *groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupCreate"));
    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupCreate((uint32_t*)groupId);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_GroupCreate - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupCreate,diff_time);
    return status;
 }


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupAdd                                                                                              *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  ANIMATION_OBJECT *animationObject : animation Object to be added.                                  *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupAdd(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, DavinciAnimTag animationTag)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupAdd"));
    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK)
    {
        status  = daVinciAnimagik_GroupAddAnimation(groupId, animationTag);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_GroupAdd - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupAdd,diff_time);
    return status;
 }


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupGetCount                                                                                         *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  UINT nCOunt      : no of animation Object in the animation Group.                                 *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupGetCount(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, USHORT *nCount)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupGetCount"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
         status  = daVinciAnimagik_GroupGetCount(groupId, nCount);
         daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupGetCount - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupGetCount,diff_time);
    return status;
 }


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupRemoveAll                                                                                        *
 *                                                                                                                              *
 *  Description   : API to remove all the animation Object in the group.                                                        *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupRemoveAll(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupRemoveAll"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
         status  = daVinciAnimagik_GroupRemoveAll(groupId);
         daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupRemoveAll - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupRemoveAll,diff_time);
    return status;
 }



 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupRemoveAnimation                                                                                           *
 *                                                                                                                              *
 *  Description   : API to remove the animation Object in the group.                                                            *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  ANIMATION_OBJECT *animationObject : The animation object to be removed.                            *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupRemoveAnimation(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, DavinciAnimTag animationTag)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupRemoveAnimation"));
    status = daVinciGLOB_Lock( clientID );

    if ( status == ERR_DAVINCI_OK )
    {
         status  = daVinciAnimagik_GroupRemoveAnimation(groupId, animationTag);
         daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_GroupRemoveAnimation - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupRemoveAnimation,diff_time);
    return status;
  }


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupSetZIndex                                                                                        *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order of the whole Group.                                                                  *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id where the animation object is to be added.                           *
 *                  2>  LONG nZIndex : The Z-Index of the Group which needs to be set.                                    *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupSetZIndex(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, LONG nZIndex)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupSetZIndex"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupSetZIndex(groupId, nZIndex);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupSetZIndex - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupSetZIndex,diff_time);
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupSendToBack                                                                                       *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at end of the Group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the end of the group.                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupSendToBack(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupSendToBack"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupSendToBack(groupId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupSendToBack - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupSendToBack,diff_time);
    return status;
 }


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupBringToFront                                                                                     *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupBringToFront(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupBringToFront"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupBringToFront(groupId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupBringToFront - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupBringToFront,diff_time);
    return status;
 }



/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupStart                                                                                            *
 *                                                                                                                              *
 *  Description   : API to start all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG groupId    :  group id which has to start animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupStart(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupStart"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupStart(groupId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupStart - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupStart,diff_time);
    return status;
 }


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupPause                                                                                            *
 *                                                                                                                              *
 *  Description   : API to pause all the animation in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to pause animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupPause(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupPause"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupPause(groupId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupPause - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupPause,diff_time);
    return status;
 }


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupResume                                                                                           *
 *                                                                                                                              *
 *  Description   : API to Resume all the animation in the group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Resume animation                                        *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupResume(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupResume"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status =  daVinciAnimagik_GroupResume(groupId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupResume - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupResume,diff_time);
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupStop                                                                                             *
 *                                                                                                                              *
 *  Description   : API to Stop all the animation in the group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Stop animation                                          *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupStop(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupStop"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupStop(groupId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupStop - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupStop,diff_time);
    return status;
 }


/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupDestroy                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupDestroy(WINDOW_MANAGER_CLIENT_ID clientID,  ULONG groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupDestroy"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupDestroy(groupId);
        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupDestroy - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupDestroy,diff_time);
    return status;
 }
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupDispose                                                                                          *
 *                                                                                                                              *
 *  Description   : API to Move all the animation in the group and associated to default Group..                                                              *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinci3_GroupDispose(WINDOW_MANAGER_CLIENT_ID clientID,  ULONG *groupId)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupDispose"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status  = daVinciAnimagik_GroupDispose((uint32_t*)groupId);
        daVinciGLOB_Unlock();
    }

    DBG((CVR_API, MOD_DV3, "daVinci3_GroupDispose - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupDispose,diff_time);
    return status;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinci3_GroupHide                                                                                          *
 *                                                                                                                              *
 *  Description   : API to hide all the animations in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>  ULONG groupId    :  group id which has to hide animation                                           *
 *                                                                                                                              *
 *  Returns       : Returns AX_ERROR_CODE                                                                                       *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinci3_GroupHide(WINDOW_MANAGER_CLIENT_ID clientID, ULONG groupId, BOOLEAN enable)
 {
    int32_t status = ERR_DAVINCI_OK;
    PROFILING_TIME_DECLARATION(prev_time,curr_time,diff_time);
    PROFILING_GET_START_TIME(prev_time);
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupHide"));
    status = daVinciGLOB_Lock( clientID );
    if ( status == ERR_DAVINCI_OK )
    {
        status = daVinciAnimagik_GroupHide( groupId, enable);

        daVinciGLOB_Unlock();
    }
    DBG((CVR_API, MOD_DV3, "daVinci3_GroupHide - status:0x%0X", status));
    PROFILING_GET_TIME_DIFFERENCE(prev_time,curr_time,diff_time);
    PROFILING_UPDATE_GRAPHICS_OPERATIONS_NODE(OPERATION_GroupHide,diff_time);
    return status;
}


/****************************************************************
 *  Function Name : daVinciAnimagik_AnimMalloc
 *  Description   : API to allocate memory for a given size.
 *  Returns       : address of memory on success or returns NULL
 ****************************************************************/

static void* daVinciAnimagik_AnimMalloc( ULONG size)
{
    allocCnt++;
    allocSize += size;

    return (daVinciHEAP_allocate((int) size, DAVINCI_HEAP_USER_ANIMAGIK));
}

/****************************************************************
 *  Function Name : daVinciAnimagik_AnimFree
 *  Description   : API to allocate free memory for a given pointer.
 ****************************************************************/
static void daVinciAnimagik_AnimFree( void* ptr)
{
    deAllocCnt++;
    daVinciHEAP_free(ptr);
}

/********************************************************************************************************************************
 *                                                                                                                                      *
 *  Function Name : daVinciAnimagik_LockObject                                                                                            *
 *                                                                                                                                  *
 *  Description   : Animation objects need to be protected from concurrent access.                                              *
 *                  The API provides mutually exclusive access to the caller.                                                   *
 *                                                                                                                                *
 *  Returns       : Returns appropriate AX_ERROR_CODE                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
static AX_ERROR_CODE daVinciAnimagik_LockObject(void)
{
    cdi_refreshLock(0);
    return AX_OK;
}

/********************************************************************************************************************************
 *                                                                                                                                   *
 *  Function Name : daVinciAnimagik_UnLockObject                                                                                         *
 *                                                                                                                                  *
 *  Description   : Animation objects need to be protected from concurrent access.                                              *
 *                  The API releases mutually exclusive access from caller.                                                                 *
 *                                                                                                                                *
 *  Returns       : NIL                                                                            *
 *                                                                                                                                   *
 ********************************************************************************************************************************/
static void daVinciAnimagik_UnLockObject (void)
{
    cdi_refreshUnLock();
}

int32_t davinciAnimagik_InitAnimEngine(AX_FUNPTR_RENDER_IMAGE_LIST pfRenderImageList,
                                        AX_UINT32 maxNoOfClient,
                                        AX_BOOL isSharedSurface,
                                        AX_BOOL isClearAniBufRequired)
{
    AX_INIT ax_init = {0};
    AX_ERROR_CODE ax_err = AX_ERROR;

    ax_init.pfRenderImageList = pfRenderImageList;
    ax_init.pfMalloc = daVinciAnimagik_AnimMalloc;
    ax_init.pfFree = daVinciAnimagik_AnimFree;
    ax_init.pfExclusiveLock = daVinciAnimagik_LockObject;
    ax_init.pfExclusiveUnLock = daVinciAnimagik_UnLockObject;
    ax_init.maxNoOfClients = maxNoOfClient;
    ax_err = APIAXSys_Init(&ax_init);
    return ax_err;
}

int32_t daVinciAnimagik_SetAnimDestination(AX_IMAGE_STRUCT animBuf)
{
    AX_CLIENT_ID clientId = AX_ILLEGAL_CLIENT_ID;
    AX_ERROR_CODE ax_err = AX_ERROR;

    clientId = daVinciAnimagik_GetDefaultClientId();
    ax_err = APIAXSys_SetAnimBuffer(clientId, &animBuf);
    if(ax_err != AX_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "hdi.c :: Animagik: daVinciAnimagik_SetAnimDestination: APIAXSys_SetAnimBuffer is failed ax_err[%d]\n",ax_err));
    }

    DBG((CVR_MJR, MOD_DAL, "hdi.c :: Animagik: daVinciAnimagik_SetAnimDestination ax_err[%d]\n",ax_err));

    return ax_err;
}


#endif /* FEATURE_ANIMATIX */



