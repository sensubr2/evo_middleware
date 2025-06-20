/* ****************************************************************************
*  Copyright (c) 2008  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  Animagik
*  Task/Module Name    :  Animagik
*  Description	       :  Contains Animagik module interface implementation
*  File Name           :  apiaxsys.c
*  Author              :  barathirajab & animeshb
*  Originated          :
*
******************************************************************************/

/********************************************************************************************************************************/
/*****************************************************INCLUDES******************************************************************/
/********************************************************************************************************************************/

#include "string.h"
#include "axtype.h"
#include "apiaxsys.h"
#include "axutil.h"
#include "axcorecom.h"
#include "apiaxgroup.h"
#include "axhost.h"

#define HASACTIVEANIMATION(curAniCfg) (((curAniCfg->animationState) & (AX_OBJECT_STARTED | AX_OBJECT_PAUSED | AX_OBJECT_DESTROYED)) || (curAniCfg->isUserStopped == AX_TRUE))\
|| ((curAniCfg->animationState == AX_OBJECT_STOPPED)  &&  ((curAniCfg->configuration.animationRetain ==  AX_TRUE) || ((curAniCfg->configuration.animationRetain ==  AX_FALSE)  &&  (curAniCfg->isLastFrameCleared ==  AX_FALSE))))

/********************************************************************************************************************************/
/*****************************************************STATIC VARIABLES**********************************************************/
/********************************************************************************************************************************/
/* animation engine current context cfg structure */
static AX_INIT_CFG f_ax;
/**********************************************************************************************************************/
/********************************************PRIVATE FUNCTION PROTYPES*************************************************/
/**********************************************************************************************************************/
static AX_ERROR_CODE ConfigureAnimation ( _in_ AX_CLIENT_ID clientId,_in_ AX_ANIMATION_INT_CFG *animationobj, _in_ AX_ANIMATION_CONFIGURATION *animationConfig );
static AX_ERROR_CODE FreeAnimationResource( AX_CLIENT_ID clientId, AX_ANIMATION_INT_CFG aniObj);
static AX_ERROR_CODE AcquireCurFrameCfg(_in_ AX_ANIMATION_INT_CFG *ax_cfg,  _in_out_ AX_ANIMATION_CONFIGURATION *animationConfig);
static AX_ERROR_CODE UpdateAnimationLoopConfiguration(AX_ANIMATION_INT_CFG *animationobj);
/********************************************************************************************************************************/
/*************************************************PUBLIC FUNCTION DEFINITIONS***************************************************/
/********************************************************************************************************************************/

/********************************************************************************************************************************
*																			  												    *
*  Function Name : APIAXSys_CreateAnimation																						    *
*																															  	*
*  Description   : API to create a animation object 																			*
*  Parameters    : 																											    *
*					1>  _in_ AX_CLIENT_ID clientId
*                   2>  _in_ AX_ANIMATION_CONFIGURATION *animationConfig - Configuration to create an animation object			*
*					3>  _out_ AX_ANIMATIOM_TAG* animationTag => On successful creation, respective animation objects tag is returned	*																												*
*  Returns       : Returns appropriate AX_ERROR_CODE																			*
*																			 												  	*
********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_CreateAnimation ( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_CONFIGURATION *animationConfig, _out_ AX_ANIMATIOM_TAG* aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_UINT16 slot = 0;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    if (( animationConfig != NULL ) && (aniTag != NULL))
    {
        *aniTag = AX_ILLEGAL_TAG;
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(status != AX_OK)
        {
           AX_DEBUG_LEVEL_0(("APIAXSys_CreateAnimation: status - [%X], clientId-[%d] is not valid, aniTag - [%d] \n", status, clientId, aniTag));
           AXHost_UnLock();
            return status;
        }
        for (slot = 0; slot < axClientContext->axClient.maxNoOfAnimations; slot++)
        {
            AX_DEBUG_LEVEL_0(("apiaxsys.c: clientId[%d] slot[%d]\n",clientId, slot));

            if (axClientContext->ax_cfg.aniObj[slot].orgObj.slotAvailability == AX_NOT_USED)
            {
                /*clear aniObj*/
                memset((void*)&(axClientContext->ax_cfg.aniObj[slot]), 0, sizeof(AX_ANIMATION_OBJECT));

                status = AX_OK;
                axClientContext->ax_cfg.aniObj[slot].lockCount = 0;
                status  = ConfigureAnimation(clientId, &(axClientContext->ax_cfg.aniObj[slot].orgObj), animationConfig);

                if (status == AX_OK)
                {
                    axClientContext->ax_cfg.aniObj[slot].clientId = clientId;
                    axClientContext->ax_cfg.aniObj[slot].orgObj.tag = slot;
                    axClientContext->ax_cfg.aniObj[slot].orgObj.animationState = AX_OBJECT_CONFIGURED;
                    axClientContext->ax_cfg.aniObj[slot].orgObj.slotAvailability = AX_USED;
                    axClientContext->ax_cfg.aniObj[slot].orgObj.lockCount = 0;
                    axClientContext->ax_cfg.aniObj[slot].orgObj.isUserStopped = AX_FALSE;
                    axClientContext->ax_cfg.aniObj[slot].orgObj.clientId = clientId;
                    *aniTag = slot;
                }
               AX_DEBUG_LEVEL_0(("APIAXSys_CreateAnimation: AXGroup_getDefaultGroupId [%x] : animObj [%x] : tag [%d]\n",
                        AXGroup_getDefaultGroupId(clientId),
                        &(axClientContext->ax_cfg.aniObj[slot].orgObj),
                        axClientContext->ax_cfg.aniObj[slot].orgObj.tag));
                status = APIAXGroup_AddAnimation(clientId, AXGroup_getDefaultGroupId(clientId), axClientContext->ax_cfg.aniObj[slot].orgObj.tag);
                break;
            }
        }
        AX_DEBUG_LEVEL_0((" APIAXSys_CreateAnimation clientId[%d] tag[%d]\n", clientId, *aniTag));
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_CreateAnimation status - [%X]\n", status));
    AXHost_UnLock();
    return (status);
}
/****************************************************************************************************
*  Function Name : AcquireCurFrameCfg																
*  Description      : API to set/update the start frame configuration of an animation object with the cureent frame configuration
*  Parameters     : 1>  _in_ AX_ANIMATION_INT_CFG *ax_cfg
*                   2>  _in_ AX_ANIMATION_CONFIGURATION *animationConfig - Configuration to be set on animation object	
*  Returns          : Returns appropriate AX_ERROR_CODE														
*******************************************************************************************************/
 static AX_ERROR_CODE AcquireCurFrameCfg(_in_ AX_ANIMATION_INT_CFG *ax_cfg,  _in_out_ AX_ANIMATION_CONFIGURATION *animationConfig)
 {
    if((ax_cfg == NULL) || (animationConfig == NULL))
    {
        return AX_BAD_PARAM;
    }
    AX_DEBUG_LEVEL_0(("apiaxsys.c: AcquireCurFrameCfg aniTag[%d]\n",ax_cfg->tag));    
    animationConfig->startAniX = ax_cfg->currentOutRect.x;
    animationConfig->startAniY = ax_cfg->currentOutRect.y;
    animationConfig->outputWidth = ax_cfg->currentOutRect.width;
    animationConfig->outputHeight = ax_cfg->currentOutRect.height;
    animationConfig->typeOfAnimation.fadeAnimation.startAlpha = ax_cfg->currentAlpha;
    animationConfig->typeOfAnimation.rectangleAnimation.startDestRect = ax_cfg->currentOutRect;
    animationConfig->typeOfAnimation.rectangleAnimation.startColor = ax_cfg->subAnimObj.rectangleAnimation.curFillColor;
    animationConfig->typeOfAnimation.windowAnimation.startDestWindow = ax_cfg->currentOutRect;
    animationConfig->typeOfAnimation.clipAnimation.startArea = ax_cfg->currentClipRect;
     return AX_OK;
 }
/********************************************************************************************************************************
*																			  												    *
*  Function Name : APIAXSys_SetAnimationCfg																						*
*																															  	*
*  Description   : API to set configuration for created animation object 														*
*  Parameters    : 																											    *
*					1>  _in_ AX_CLIENT_ID clientId
*                   2>  _in_ AX_ANIMATION_CONFIGURATION *animationConfig - Configuration to be set on animation object			*
*					3>  _in_ AX_ANIMATIOM_TAG animationTag for which cfg needs to be set                                         *
*                   4> AX_BOOL startFromCurrentFrame - decides whether to consider the current frame configuration as start configuration or not.
*  Returns       : Returns appropriate AX_ERROR_CODE																			*
*																			 												  	*
********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_SetAnimationCfg (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_CONFIGURATION *animationConfig, _in_ AX_ANIMATIOM_TAG aniTag, AX_BOOL startFromCurrentFrame)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    if (animationConfig != NULL)
    {
        AXHost_Lock();
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(status != AX_OK)
        {
           AX_DEBUG_LEVEL_0(("APIAXSys_SetAnimationCfg: status - [%X], clientId-[%d] is not valid, aniTag - [%d] \n", status, clientId, aniTag));
           AXHost_UnLock();
            return status;
        }
        if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
        {
            AX_DEBUG_LEVEL_0(("APIAXSys_SetAnimationCfg: status - [%X], aniTag - [%d] \n", status, aniTag));
             if(startFromCurrentFrame == AX_TRUE)
            {
                AX_ANIMATION_INT_CFG curObj ;
                memcpy(&curObj, &(axClientContext->ax_cfg.aniObj[aniTag].orgObj), sizeof(AX_ANIMATION_INT_CFG));
                axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState = AX_OBJECT_STARTED;/* Need to be fixed, */
                status = AXComputeCurrentAnimationAtrribs(clientId, &curObj);
                if(status != AX_OK)
                {
                    AX_DEBUG_LEVEL_0(("APIAXSys_SetAnimationCfg: computation failed, status - [%X]\n", status));
                    AXHost_UnLock();
                    return status;
                }
                status = AcquireCurFrameCfg(&curObj, animationConfig);
                if(status != AX_OK)
                {
                    AX_DEBUG_LEVEL_0(("APIAXSys_SetAnimationCfg: current  frame updation failed, status - [%X]\n", status));
                    AXHost_UnLock();                
                    return status;
                }
                axClientContext->ax_cfg.aniObj[aniTag].orgObj.nCounter = 0;/*Reset the animation frame counter*/                
            }
            if ( axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_STARTED )
            {
                FreeAnimationResource(clientId, axClientContext->ax_cfg.aniObj[aniTag].orgObj);
                status  = ConfigureAnimation(clientId, &(axClientContext->ax_cfg.aniObj[aniTag].orgObj), animationConfig);
            }
            else
            {
                axClientContext->ax_cfg.aniObj[aniTag].newObj = AXHost_Malloc(sizeof(AX_ANIMATION_INT_CFG));
                if(axClientContext->ax_cfg.aniObj[aniTag].newObj == NULL)
                {
                    AX_DEBUG_LEVEL_0(("\nAPIAXSys_SetAnimationCfg: Failed to allocate memory for newObj"));
                    AXHost_UnLock();
                    return AX_ERROR;
                }
                /* clear newAniObjCfg */
                memset((void*)(axClientContext->ax_cfg.aniObj[aniTag].newObj), 0, sizeof(AX_ANIMATION_INT_CFG));
                status  = ConfigureAnimation(clientId,  axClientContext->ax_cfg.aniObj[aniTag].newObj, animationConfig);
                axClientContext->ax_cfg.aniObj[aniTag].newObj->slotAvailability = AX_USED;
                axClientContext->ax_cfg.aniObj[aniTag].newObj->animationState = AX_OBJECT_CONFIGURED;
            }
        }
        AXHost_UnLock();
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_SetAnimationCfg tag[%d] status - [%X]\n", aniTag, status));
    return (status);
}
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_StartAnimation																						*
 *																															  	*
 *  Description   : API to start an animation object, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 				*
 *  Parameters    : 																											*
 *					1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_StartAnimation (_in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_StartAnimation: status - [%X] clientId-[%d] is not valid, aniTag - [%d] \n", status, clientId, aniTag));
       AXHost_UnLock();
        return status;
    }
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
    {
        /*Check the animationState.*/
        if ((axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_CONFIGURED)
            || (axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_STOPPED))
        {
            /* Acquire new cfg on start, if exist */
            if((axClientContext->ax_cfg.aniObj[aniTag].newObj != NULL) && (axClientContext->ax_cfg.aniObj[aniTag].newObj->animationState == AX_OBJECT_CONFIGURED))
            {
                /* free the org animation object cfg */
                /* TODO :: BRB <-------------------- Problematic case -------------------------> need to discuss */
                FreeAnimationResource(clientId, axClientContext->ax_cfg.aniObj[aniTag].orgObj);

                /* retain state related org obj to new obj */
                axClientContext->ax_cfg.aniObj[aniTag].newObj->tag = aniTag;
                axClientContext->ax_cfg.aniObj[aniTag].newObj->groupId = axClientContext->ax_cfg.aniObj[aniTag].orgObj.groupId;
                axClientContext->ax_cfg.aniObj[aniTag].newObj->lockCount = axClientContext->ax_cfg.aniObj[aniTag].orgObj.lockCount;
                axClientContext->ax_cfg.aniObj[aniTag].newObj->slotAvailability = AX_USED;

                /* assign the new obj to org obj */
                axClientContext->ax_cfg.aniObj[aniTag].orgObj = *(axClientContext->ax_cfg.aniObj[aniTag].newObj);

                AXHost_Free(axClientContext->ax_cfg.aniObj[aniTag].newObj);
                axClientContext->ax_cfg.aniObj[aniTag].newObj = NULL; /* mark it as invalid */

                AX_DEBUG_LEVEL_0(("apiaxsys.c: APIAXSys_StartAnimation aniTag[%d] AX_OBJECT_RECONFIGURED type[%d] duratio[%d] max_refresh_cycles[%d] \n",
                            aniTag, axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationType,
                            axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationDuration,
                            axClientContext->ax_cfg.aniObj[aniTag].orgObj.max_refresh_cycles));
            }
            else
            {
                if(axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_STOPPED)
                {
                    if(axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationStartDelay > 0)
                    {
                        axClientContext->ax_cfg.aniObj[aniTag].orgObj.delayCounter = axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationStartDelay/(axClientContext->axClient.refreshRate);
                    }
                }
            }

            /* init default values */
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.nCounter 			= 0;
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.currentAlpha = AX_ALPHA_MAX;
            memset(&axClientContext->ax_cfg.aniObj[aniTag].orgObj.currentOutRect,0,sizeof(AX_RECT));

            axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState = AX_OBJECT_STARTED;
            /* Notify the callback method when the animation status changes */
            if (axClientContext->ax_cfg.pfAnimationStatusUpdate != NULL)
            {
                (axClientContext->ax_cfg.pfAnimationStatusUpdate)(clientId, aniTag, AX_OBJECT_STARTED, AX_FALSE);
            }

        status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_StartAnimation clientId[%d], tag[%d] status [%d]\n",  clientId, aniTag, status));
    AXHost_UnLock();
    return status;
}
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_PauseAnimation																						*
 *																															  	*
 *  Description   : API to pause an animation, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 						*
 *  Parameters    : 																											*
 *					1>  _in_ AX_CLIENT_ID clientId
 *                  2>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 * 																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_PauseAnimation (_in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_PauseAnimation: status - [%X] clientId-[%d] is not valid, aniTag - [%d] \n", status, clientId, aniTag));
       AXHost_UnLock();
        return status;
    }
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
    {
        /*Check the animationState.*/
        if (axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_STARTED)
        {
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState = AX_OBJECT_PAUSED;
            /* Notify the callback method when the animation status changes */
            if (axClientContext->ax_cfg.pfAnimationStatusUpdate != NULL)
            {
                (axClientContext->ax_cfg.pfAnimationStatusUpdate)(clientId, aniTag, AX_OBJECT_PAUSED, AX_FALSE);
            }
            status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_PauseAnimationclientId[%d], tag[%d] status [%d]\n",  clientId, aniTag, status));
    AXHost_UnLock();
    return status;
}
 /********************************************************************************************************************************
  * 																															 *
  *  Function Name : APIAXSys_ResumeAnimation																						 *
  * 																															 *
  *  Description   : API to resume an animation, which is in AX_OBJECT_PAUSE state												 *
  *  Parameters    :																											 *
  * 				 1>  _in_ AX_CLIENT_ID clientId
  *                  2>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 											 *
  * 																															 *
  *  Returns	   : Returns appropriate AX_ERROR_CODE																			 *
  * 																															 *
  ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXSys_ResumeAnimation ( _in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_ResumeAnimation: status - [%X] clientId-[%d] is not valid, aniTag - [%d] \n", status, clientId, aniTag));
       AXHost_UnLock();
        return status;
    }
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
    {
        /*Check the animationState.*/
        if (axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_PAUSED)
        {
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState = AX_OBJECT_STARTED;
            /* Notify the callback method when the animation status changes */
            if (axClientContext->ax_cfg.pfAnimationStatusUpdate != NULL)
            {
                (axClientContext->ax_cfg.pfAnimationStatusUpdate)(clientId, aniTag, AX_OBJECT_STARTED, AX_FALSE);
            }
            status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_ResumeAnimationclientId[%d], tag[%d] status [%d]\n",  clientId, aniTag, status));
    AXHost_UnLock();
    return status;
 }
/********************************************************************************************************************************
 *																															  *
 *  Function Name : APIAXSys_StopAnimation																						  *
 *																															  *
 *  Description	: API to stop an animation, which is in AX_OBJECT_STARTED or AX_OBJECT_PAUSED state 						  *
 *  Parameters	:																											  *
 *				  1>  _in_ AX_CLIENT_ID clientId
 *                2>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag											  *
 *																															  *
 *  Returns		: Returns appropriate AX_ERROR_CODE 																		  *
 *																															  *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_StopAnimation ( _in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_StopAnimation: status - [%X] clientId-[%d] is not valid, aniTag - [%d] \n", status, clientId, aniTag));
       AXHost_UnLock();
        return status;
    }
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
    {
        /*Check the animationState.*/
        if ( (axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_STARTED)
            || (axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState == AX_OBJECT_PAUSED) )
        {
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState = AX_OBJECT_STOPPED;
            /* Notify the callback method when the animation status changes */
            if (axClientContext->ax_cfg.pfAnimationStatusUpdate != NULL)
            {
                (axClientContext->ax_cfg.pfAnimationStatusUpdate)(clientId, aniTag, AX_OBJECT_STOPPED, AX_FALSE);
            }
            status = AX_OK;
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.isUserStopped = AX_TRUE;
			axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.loopCount = 0;
			if(axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationLoopPlay == AX_LOOP_PLAY_TO_AND_FRO)
			{
				axClientContext->ax_cfg.aniObj[aniTag].orgObj.nCounter = 0;
			}
			else
			{
				axClientContext->ax_cfg.aniObj[aniTag].orgObj.nCounter = axClientContext->ax_cfg.aniObj[aniTag].orgObj.max_refresh_cycles - 1;
			}
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_StopAnimationclientId[%d], tag[%d] status [%d]\n",  clientId, aniTag, status));
    AXHost_UnLock();
    return status;
 }
 /********************************************************************************************************************************
  * 																															 *
  *  Function Name : APIAXSys_DestroyAnimation 																					 *
  * 																															 *
  *  Description   : API to destroy an animation object and cache the last frame on given image buffer                           *
  *  Parameters    :																											 *
  * 				 1>  _in_ AX_CLIENT_ID clientId
  *                  2>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 											 *
  *                  3>  _in_out_ AX_IMAGE_STRUCT *cacheImage - To cache the last frame on given buffer                          *
  * 																															 *
  *  Returns	   : Returns appropriate AX_ERROR_CODE																			 *
  * 																															 *
  ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXSys_DestroyAnimation ( _in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _in_out_ AX_IMAGE_STRUCT *cacheImage)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_DestroyAnimation: status [%X] clientId-[%d] is not valid, aniTag - [%d] \n", status, clientId, aniTag));
       AXHost_UnLock();
        return status;
    }
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
    {
        status = AX_OK;
        axClientContext->ax_cfg.aniObj[aniTag].orgObj.animationState = AX_OBJECT_DESTROYED;

        if((cacheImage != NULL) && (cacheImage->bitmap != NULL))
        {
            AX_DEBUG_LEVEL_0(("APIAXSys_DestroyAnimation(): AxCore_RenderLastFrameToAppBuffer() srcData[0x%x] startaniX[%d] startaniY[%d] srcX[%d] srcY[%d] srcwidth[%d] srcheight[%d] outwid[%d] outheight[%d] duration[%d] loopplay[%d] retain[%d] anitype[%d] \n",
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.srcImage.bitmap,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.startAniX,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.startAniY,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.srcImage.inputRect.x,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.srcImage.inputRect.y,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.srcImage.bitmapWidth,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.srcImage.bitmapHeight,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.outputWidth,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.outputHeight,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationDuration,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationLoopPlay,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationRetain,
                                axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.animationType ));

            status = AxCore_RenderLastFrameToAppBuffer (clientId, &(axClientContext->ax_cfg.aniObj[aniTag].orgObj), cacheImage);
        }
        /* Notify the callback method when the animation status changes */
        if (axClientContext->ax_cfg.pfAnimationStatusUpdate != NULL)
        {
            (axClientContext->ax_cfg.pfAnimationStatusUpdate)(clientId, aniTag, AX_OBJECT_DESTROYED, AX_FALSE);
        }
        axClientContext->ax_cfg.aniObj[aniTag].orgObj.nCounter = 0;

        /* TODO :: BRB <-------------------- Problematic case -------------------------> need to discuss */
        FreeAnimationResource(clientId, axClientContext->ax_cfg.aniObj[aniTag].orgObj);

        /* Free, if newObj is valid */
        if((axClientContext->ax_cfg.aniObj[aniTag].newObj != NULL) && (axClientContext->ax_cfg.aniObj[aniTag].newObj->animationState == AX_OBJECT_CONFIGURED))
        {
            FreeAnimationResource(clientId, *(axClientContext->ax_cfg.aniObj[aniTag].newObj));
            AXHost_Free(axClientContext->ax_cfg.aniObj[aniTag].newObj);
            axClientContext->ax_cfg.aniObj[aniTag].newObj = NULL;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_DestroyAnimation clientId[%d] tag[%d] cacheImage->bitmap[%d] status[%d]\n", clientId, aniTag, cacheImage->bitmap, status));
    AXHost_UnLock();
    return status;
 }
/********************************************************************************************************************************
 *  Function Name : APIAXSys_DestroyAllAnimation                                                                                *
 *                                                                                                                              *
 *  Description   : API to destroy an all animation object                                                                      *
 *  Parameters    : _in_ AX_CLIENT_ID clientId                                                                                                            *
 *                                                                                                                              *
 *                                                                                                                              *
 *  Returns       : Returns appropriate AX_ERROR_CODE                                                                           *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_DestroyAllAnimation (_in_ AX_CLIENT_ID clientId)
{
    AX_UINT16 slot = 0;
    AX_ERROR_CODE status = AX_OK;
    AX_IMAGE_STRUCT cacheImage = {0};
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_DestroyAllAnimation: status - [%X] clientId-[%d] is not valid, \n", status, clientId));
       AXHost_UnLock();
        return status;
    }
    for (slot = 0; slot < axClientContext->axClient.maxNoOfAnimations; slot++)
    {
        if (axClientContext->ax_cfg.aniObj[slot].orgObj.slotAvailability == AX_USED)
        {
          status = APIAXSys_DestroyAnimation (clientId, slot, &cacheImage);
        }
        if(status != AX_OK)
        {
            AX_DEBUG_LEVEL_0((" APIAXSys_DestroyAllAnimation: failed for client[%d], animTag[%d]  status [%d]\n",clientId, slot, status));
        }
     }
   AX_DEBUG_LEVEL_0((" APIAXSys_DestroyAllAnimation status [%d]\n", status));
   AXHost_UnLock();
   return status;
}
/*****************************************************************************************
 *  Function Name : APIAXSys_GetAnimationcfg
 *
 *  Description   : This api provides the animation configuration for a specific animation object
 *
 *  Parameters    : 1>_in_ AX_CLIENT_ID clientId,
 *                  2>_in_ AX_ANIMATIOM_TAG aniTag,
 *                  3>_out_ AX_ANIMATION_CONFIGURATION *animConfig
 *
 *  Returns       : Returns appropriate AX_ERROR_CODE
 *****************************************************************************************/
 AX_ERROR_CODE APIAXSys_GetAnimationcfg (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ AX_ANIMATION_CONFIGURATION *animConfig)
 {
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT  *axCCxt = {0};

    if(( animConfig != NULL))
    {
        AXHost_Lock();
        status = AXSys_GetClientContextInfo(clientId,&axCCxt);
        if((status != AX_OK) && (IS_VALID_ANIMATION_TAG(clientId, aniTag)))
        {
            AX_DEBUG_LEVEL_0(("axcore.c:renderAnimationFrame: status - [%X] clientId [%d] aniTag[%d]\n", status, clientId, aniTag));
            AXHost_UnLock();
            return status;
        }
        *animConfig = axCCxt->ax_cfg.aniObj[aniTag].orgObj.configuration;
        status = AX_OK;
        AXHost_UnLock();
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_GetAnimationcfg tag[%d] status [%d]\n", aniTag, status));
    return status;
 }
 /*****************************************************************************************
 *  Function Name : APIAXSys_DestroyClient                                                                                *
 *                                                                                                                              *
 *  Description   : API to destroy an all animation object                                                                      *
 *  Parameters    : _in_ AX_CLIENT_ID clientId                                                                                                            *
 *                                                                                                                              *
 *                                                                                                                              *
 *  Returns       : Returns appropriate AX_ERROR_CODE                                                                           *
 *                                                                                                                              *
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_DestroyClient (_in_ AX_CLIENT_ID clientId)
{
    AX_ERROR_CODE status = AX_OK;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status == AX_OK)
    {
        APIAXSys_DestroyAllAnimation(clientId);
        axClientContext->status = AX_NOT_USED;
        AXGroup_Terminate(clientId);
        AXHost_Free(axClientContext->ax_cfg.aniObj);
        memset(axClientContext, 0, sizeof(AX_CLIENT_CONTEXT));
    }
    else
    {
        AX_DEBUG_LEVEL_0(("APIAXSys_DestroyClient: Failed!!! status - [%X] clientId-[%d] clientStatus - [%d], \n", status, clientId, axClientContext->status));
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_DestroyClient status [%d]\n", status));
    AXHost_UnLock();
    return status;
}
/********************************************************AE-GFX Interface********************************************************/

 /********************************************************************************************************************************
  * 																															 *
  *  Function Name : APIAXSys_Init 																								 *
  * 																															 *
  *  Description   : API to configure Animation Engine																			 *
  *  Parameters    :																											 *
  *                  1>  _in_ AX_INIT *ax_init	 :	parameters which are needed for AE configuration								 *
  * 																															 *
  *  Returns	   : Returns AX_ERROR_CODE																						 *
  * 																															 *
  ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXSys_Init ( _in_ AX_INIT *axSysInfo )
 {
    AX_ERROR_CODE status = AX_BAD_PARAM;

    if ((axSysInfo != NULL )&& (axSysInfo->pfRenderImageList != NULL)&&
        (axSysInfo->pfMalloc != NULL)&& (axSysInfo->pfFree != NULL) && (axSysInfo->pfExclusiveLock != NULL) &&
        (axSysInfo->pfExclusiveUnLock != NULL))
    {
        status = AXHost_SetSysInfo(axSysInfo);
        if(status != AX_OK)
        {
            AX_DEBUG_LEVEL_0(("\napiaxsys.c:APIAXSys_Init() status[%d]\n", status));
            return status;
        }
        f_ax.axClientList = AXHost_Malloc(sizeof(AX_CLIENT_CONTEXT) * axSysInfo->maxNoOfClients);
        if(f_ax.axClientList != NULL)
        {
            memset(f_ax.axClientList, 0, sizeof(AX_CLIENT_CONTEXT) * axSysInfo->maxNoOfClients);
            status = AX_OK;
        }
        else
        {
            AX_DEBUG_LEVEL_0(("\nAPIAXSys_Init: Failed to allocate memory for axClientList"));
            status = AX_ERROR;
        }
    }
    AX_DEBUG_LEVEL_0(("\nAPIAXSys_Init() status[%d]\n", status));
    return status;
 }
  /********************************************************************************************************************************
   *  Function Name : APIAXSys_CreateClient
   *                                                                                                                              *
   *  Description   : API to configure Animation Engine                                                                           *
   *  Parameters    :                                                                                                             *
   *                  1>  _in_ AX_CLIENT *ax_Client
   *                  2>  _in_ AX_CLIENT_ID *clientId
   *                                                                                                                              *
   *  Returns       : Returns proper AX_ERROR_CODE                                                                                       *
   ********************************************************************************************************************************/
  AX_ERROR_CODE APIAXSys_CreateClient (_in_ AX_CLIENT *ax_Client, _in_ AX_CLIENT_ID *clientTag)
  {
     AX_ERROR_CODE status = AX_BAD_PARAM;
     AX_UINT8 slot = 0;
     AX_UINT8 maxNoOfClients = AXHost_GetMaximumClientsCount();

    if((ax_Client == NULL) && (clientTag == NULL))
    {
        AX_DEBUG_LEVEL_0(("APIAXSys_CreateClient(): status = AX_BAD_PARAM \n"));
        return status;
    }
    AXHost_Lock();
    for (slot = 0; slot < maxNoOfClients; slot++)
    {
        AX_DEBUG_LEVEL_0(("APIAXSys_CreateClient() slot[%X]\n", slot));
        if(f_ax.axClientList[slot].status == AX_NOT_USED)
        {
            *clientTag = slot;
            f_ax.axClientList[slot].ax_cfg.aniObj = (AX_ANIMATION_OBJECT *)AXHost_Malloc(sizeof(AX_ANIMATION_OBJECT) * ax_Client->maxNoOfAnimations);
            if(f_ax.axClientList[slot].ax_cfg.aniObj == NULL)
            {
                AX_DEBUG_LEVEL_0(("APIAXSys_CreateClient: Failed to allocate memory for  aniObj"));
                status = AX_ERROR;
                break;
            }
            memset(f_ax.axClientList[slot].ax_cfg.aniObj, 0, (sizeof(AX_ANIMATION_OBJECT) * ax_Client->maxNoOfAnimations));
            f_ax.axClientList[slot].axClient = *ax_Client;
            f_ax.axClientList[slot].status = AX_USED;
            AX_DEBUG_LEVEL_ERROR(("APIAXSys_CreateClient clientId[%d] animBuffer.userData[0x%x] bW[%d] bH[%d]\n",
                                    slot,
                                    ax_Client->animBuffer.userData,
                                    ax_Client->animBuffer.bitmapWidth,
                                    ax_Client->animBuffer.bitmapHeight));
            /*AX: Group: Intialize the Group for the given client Id.*/
            status = AXGroup_Init(*clientTag);
            break;
        }
        else
        {
            AX_DEBUG_LEVEL_0(("APIAXSys_CreateClient: status - [%X] clientId-[%d] clientStatus - [%d], \n", status, *clientTag, f_ax.axClientList[slot].status));
        }
    }
    AX_DEBUG_LEVEL_0(("APIAXSys_CreateClient() status[%d]\n", status));
    AXHost_UnLock();
    return status;
  }
 /********************************************************************************************************************************
  * 																															 *
  *  Function Name : APIAXSys_RenderAnimationObjects																				 *
  * 																															 *
  *  Description   : API to render next set of animation objects by Animation Engine											 *
  *  Parameters    :																											 *
  * 																															 *
  *  Returns	   : Returns appropriate AX_ERROR_CODE																			 *
  * 																															 *
  ********************************************************************************************************************************/
 AX_ERROR_CODE APIAXSys_RenderAnimationObjects(AX_CLIENT_ID clientId)
 {
     AX_ERROR_CODE status = AX_OK;

     AXHost_Lock();
     status = AXCore_DoAnimation(clientId);
     if(status != AX_OK)
     {
         AX_DEBUG_LEVEL_0(("APIAXSys_RenderAnimationObjects: status - [%X] clientId-[%d] \n", status, clientId));
     }
     AXHost_UnLock();
     return status;
 }
 /*****************************************************************************************************************************
 *                                                                                                                            *
 *  Function Name : APIAXSys_AdvanceRefreshCycle                                                                                             *
 *                                                                                                                            *
 *  Description   : API to request animation engine to enter next refresh cycle                                         *
 *  Parameters    :                                                                                                           *
 *                                                                                                                            *
 *  Returns     : Returns appropriate AX_ERROR_CODE                                                                           *
 *                                                                                                                            *
 ******************************************************************************************************************************/
 AX_ERROR_CODE APIAXSys_AdvanceRefreshCycle(AX_CLIENT_ID clientId)
 {
     AX_ERROR_CODE status = AX_OK;

     AXHost_Lock();
     status = AXCore_ComputeNextFrames(clientId);
     if(status != AX_OK)
     {
         AX_DEBUG_LEVEL_0(("APIAXSys_AdvanceRefreshCycle: status - [%X] clientId-[%d] \n", status, clientId));
     }
     AXHost_UnLock();
     return status;
 }
 /********************************************************************************************************************************
  * 																															 *
  *  Function Name : APIAXSys_GetDirtyRect																					 *
  * 																															 *
  *  Description   : API to get the invalidated rect of animation plane 														 *
  *  Parameters    :																											 *
  * 				 1>  _in_ AX_CLIENT_ID clientId
  *                  2>  _out_ AX_RECT *rect																							 *																																 *
  *  Returns	   : Returns appropriate AX_ERROR_CODE																			 *
  * 																															 *
  ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_GetDirtyRect(AX_CLIENT_ID clientId, AX_RECT *rect)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_GetDirtyRect: status - [%X] clientId [%d] \n", status, clientId));
       AXHost_UnLock();
        return status;
    }
    if ( rect != NULL )
    {
        if (!(axClientContext->ax_cfg.dirtyRect.width == 0 && axClientContext->ax_cfg.dirtyRect.height == 0))
        {
            rect->x = axClientContext->ax_cfg.dirtyRect.x;
            rect->y = axClientContext->ax_cfg.dirtyRect.y;
            rect->width = axClientContext->ax_cfg.dirtyRect.width;
            rect->height = axClientContext->ax_cfg.dirtyRect.height;
            AX_DEBUG_LEVEL_3 (("APIAXSys_GetDirtyRect x[%d] y[%d] w[%d] h[%d]  \n", rect->x , rect->y, rect->width, rect->height));
            status = AX_OK;
        }
    }
    else
    {
        status = AX_ERROR;
    }
    AXHost_UnLock();
    return status;
}
 /********************************************************************************************************************************
  * 																															*
  *  Function Name : APIAXSys_HasActiveAnimationObject 																		*
  * 																															*
  *  Description   : Refresh the animation plane , when any one of animation objects is active									*
  *  Parameters    :    AX_REFRESH_FLAG *animationPlaneRefreshStatus: decides whether to refresh the animation plane or not								*
  * 																															*
  *  Returns	   : Returns AX_ERROR_CODE 																						*
  * 																															*
  ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_HasActiveAnimationObject(AX_CLIENT_ID clientId, AX_REFRESH_FLAG *animationPlaneRefreshStatus)
{
    AX_ERROR_CODE er_code = AX_OK;
    AX_ANIMATION_OBJECT *aniObj;
    AX_ANIMATION_INT_CFG *curAniCfg=NULL;
    AX_GROUP_STRUCT *ax_grp_cfg = NULL;
    AX_GROUP_ANI_NODE_STRUCT *curAnim = NULL, *nextAnim = NULL;
    AX_GROUP_STRUCT *curGrpNode = NULL;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    *animationPlaneRefreshStatus = AX_REFRESH_NOT_REQUIRED;
    er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(er_code == AX_OK)
    {
        aniObj = axClientContext->ax_cfg.aniObj;
        ax_grp_cfg = axClientContext->ax_cfg.grpHeadNode;
        curGrpNode = ax_grp_cfg;
        /*Iterate Group*/
        while (curGrpNode != NULL)
        {
            if((curGrpNode->grpState == AX_USED) && (curGrpNode->grpAnimationState != AX_GROUP_DESTROYED))
            {
                curAnim = curGrpNode->animationHeadNode;
                /*Iterate Animation*/
                while (curAnim != NULL)
                {
                    nextAnim = curAnim->nextAnimationNode;
                    curAniCfg = &(aniObj[curAnim->aniTag].orgObj);
                    if((curAniCfg != NULL) && (curAniCfg->slotAvailability == AX_USED))
                    {
                        if(HASACTIVEANIMATION(curAniCfg))
                        {
                        	if((curAniCfg->animationState == AX_OBJECT_STOPPED) && (curAniCfg->configuration.animationRetain == AX_TRUE))
                    		{
	                    		*animationPlaneRefreshStatus = AX_REFRESH_REQUIRED_ON_COMPOSITION;								
								curAnim = nextAnim;
                    			continue;
                    		}
                            *animationPlaneRefreshStatus = AX_REFRESH_REQUIRED;
                            break;
                        }
                    }
                    curAnim = nextAnim;
                }
            }
            curGrpNode = curGrpNode->grpNextNode;;
        }
    }
    AXHost_UnLock();
    return er_code;
}
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_HideAnimation																						*
 *																															  	*
 *  Description   : API to hide an animation object                                                              				*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_HideAnimation(AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_ShowAnimation: status - [%X] clientId [%d] aniTag [%d]\n", status, clientId, aniTag));
       AXHost_UnLock();
        return status;
    }
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
    {
        axClientContext->ax_cfg.aniObj[aniTag].orgObj.isHidden = AX_TRUE;
        if(axClientContext->ax_cfg.aniObj[aniTag].newObj != NULL)
        {
            axClientContext->ax_cfg.aniObj[aniTag].newObj->isHidden = AX_TRUE;
        }
        status = AX_OK;
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_HideAnimation tag[%d] status [%d]\n", aniTag, status));
    AXHost_UnLock();
    return status;
}

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_ShowAnimation																						*
 *																															  	*
 *  Description   : API to show an animation object                                                             				*
 *  Parameters    : 																											*
 *					1>  _in_ AX_ANIMATIOM_TAG* animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_ShowAnimation(AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_ShowAnimation: status - [%X] clientId [%d] aniTag [%d]\n", status, clientId, aniTag));
       AXHost_UnLock();
        return status;
    }
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag))
    {
       axClientContext->ax_cfg.aniObj[aniTag].orgObj.isHidden = AX_FALSE;
       if(axClientContext->ax_cfg.aniObj[aniTag].newObj != NULL)
       {
           axClientContext->ax_cfg.aniObj[aniTag].newObj->isHidden = AX_FALSE;
       }
       status = AX_OK;
    }
    else
    {
        status = AX_ERROR;
    }
    AX_DEBUG_LEVEL_0((" APIAXSys_ShowAnimation tag[%d] status [%d]\n", aniTag, status));
    AXHost_UnLock();
    return status;
}
/*****************************************************************************************
*  Function Name : APIAXSys_SetCallback
*
*  Description	 : Registers the client's callback function for notifying animation state.
*
*  Parameters    :
*
*  Changes       :
*
*  Returns       :
*****************************************************************************************/
AX_ERROR_CODE APIAXSys_SetCallback(AX_CLIENT_ID clientId, AX_STATUS_CALLBACK callbackFunction)
{
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_ERROR_CODE status = AX_BAD_PARAM;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_ShowAnimation: status - [%X] clientId [%x] \n", status, clientId));
       AXHost_UnLock();
        return status;
    }
    axClientContext->ax_cfg.pfAnimationStatusUpdate = callbackFunction;
    AX_DEBUG_LEVEL_0(("APIAXSys_SetCallback() callbackFunction[0x%x]\n", callbackFunction));
    AXHost_UnLock();
    return AX_OK;
}
/*****************************************************************************************
*
*  Function Name : AXSys_GetClientContextInfo
*
*  Description	 : Gives the client info for  given client ID.
*
*  Parameters	 : _in_ AX_CLIENT_ID clientId, _out_ AX_CLIENT_CONTEXT **axClientContext
*
*  Returns		 : Returns AX_OK/AX_ERROR
*
*****************************************************************************************/
AX_ERROR_CODE AXSys_GetClientContextInfo( _in_ AX_CLIENT_ID clientId, _out_ AX_CLIENT_CONTEXT **axClientContext )
{
    AX_ERROR_CODE status = AX_ERROR;

    if ((axClientContext != NULL) && IS_VALID_CLIENT(clientId))
    {
        *axClientContext = &(f_ax.axClientList[clientId]);
        status = AX_OK;
    }
    return status;
}
/*****************************************************************************************
 *
 *	Function Name : AXSys_UpdateDirtyRect
 *
 *	Description   : update the animation drity rect area for the given client ID
 *
 *	Parameters	  : _in_ AX_CLIENT_ID clientId, _in_ AX_RECT *rect
 *
 *	Returns 	  : Returns AX_OK/AX_BAD_PARAM/AX_ERROR
 *
 *****************************************************************************************/
void AXSys_UpdateDirtyRect(_in_ AX_CLIENT_ID clientId, _in_ AX_RECT *rect)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status == AX_OK)
    {
        AX_RECT intersectRect = {0}, updatedDirtyRect = {0};
        AX_BOOL areIntersected = AX_FALSE;
        /* Clipping the current animation dirty area(rect) with animation buffer area */
        AXUtil_GetIntersectionRectangle(*rect, axClientContext->axClient.animBuffer.inputRect, &intersectRect, &areIntersected);
        if(areIntersected == AX_FALSE)
        {
            /*No need to update dirty rectangle, 
            since rect area is not part od OSD area */
            return;
        }
        /* Updating dirty area with previous dirty area and current animation dirty area */
        AXUtil_GetUnionRectangle(intersectRect, axClientContext->ax_cfg.dirtyRect, &updatedDirtyRect);
        axClientContext->ax_cfg.dirtyRect = updatedDirtyRect;
        AX_DEBUG_LEVEL_2(("apiaxsys.c: UpdateDirtyRect dirtyrect x[%d] y[%d] w[%d] h[%d] \n",
                        axClientContext->ax_cfg.dirtyRect.x,
                        axClientContext->ax_cfg.dirtyRect.y,
                        axClientContext->ax_cfg.dirtyRect.width,
                        axClientContext->ax_cfg.dirtyRect.height));
    }
    else
    {
        AX_DEBUG_LEVEL_0(("apiaxsys.c: AXSys_UpdateDirtyRect(): clientId - [%d] is not valid  \n", clientId));
    }
}
/*****************************************************************************************
 *	Function Name : AXSys_ClearDirtyRect
 *
 *	Description   : Clears the animation dirty rect area for the given client ID
 *
 *	Parameters	  : _in_ AX_CLIENT_ID clientId
 *
 *	Returns 	  : Returns AX_OK/AX_BAD_PARAM/AX_ERROR
 *****************************************************************************************/
void AXSys_ClearDirtyRect(_in_ AX_CLIENT_ID clientId)
{
    AX_RECT rect = {0,0,0,0};
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_ERROR_CODE status = AX_BAD_PARAM;

    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status == AX_OK)
    {
       axClientContext->ax_cfg.dirtyRect = rect;
    }
    else
    {
        AX_DEBUG_LEVEL_0(("apiaxsys.c: AXSys_ClearDirtyRect(): clientId - [%d] is not valid  \n", clientId));
    }
}
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : APIAXSys_Term																								*
 *																															  	*
 *  Description   : API to terminate Animation Engine, which will free the resources hold.										*
 *  Parameters    : 																											*
 *					1>  void  																									*
 *																																*
 *  Returns       : Returns appropriate AX_ERROR_CODE																			*
 *																			 												  	*
 ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_Term(void)
{
    AX_ERROR_CODE status = AX_OK;
    AX_UINT8 clientTag = 0;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_UINT8 maxNoOfClients = AXHost_GetMaximumClientsCount();

    AXHost_Lock();
    for(clientTag  = 0; clientTag < maxNoOfClients; clientTag ++)
    {
        status = AXSys_GetClientContextInfo(clientTag, &axClientContext);
        if(status == AX_OK)
        {
            APIAXSys_DestroyClient(clientTag);
            AXHost_Free(axClientContext);
        }
        else
        {
            AX_DEBUG_LEVEL_0(("APIAXSys_Term: status [%X] clientId - [%d] is not valid \n", status, clientTag));
        }
    }
    AX_DEBUG_LEVEL_0(("APIAXSys_Term() status[%d]", status));
    AXHost_UnLock();
    return status;
}
/********************************************************************************************************************************/
/*************************************************PRIVATE FUNCTION DEFINITIONS***************************************************/
/********************************************************************************************************************************/

/* To configure an animation */
static AX_ERROR_CODE ConfigureAnimation (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_INT_CFG *animationobj, _in_ AX_ANIMATION_CONFIGURATION *animationConfig)
{
    AX_ERROR_CODE status = AX_OK;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("apiaxsys.c:ConfigureAnimation: status - [%X] client Id [%x] \n", status, clientId));
        return  AX_BAD_PARAM;
    }
    if ( (animationobj != NULL) && (animationConfig != NULL))
    {
        status = AX_OK;
        animationobj->configuration = *animationConfig;

        AX_DEBUG_LEVEL_0(("apiaxsys.c: ax srcData[0x%x] tag [%d] startaniX[%d] startaniY[%d] srcX[%d] srcY[%d] srcwidth[%d] srcheight[%d] outwid[%d] outheight[%d] duration[%d] loopplay[%d] retain[%d] anitype[%d] speedcontroltype[%d]\n",
                                    animationobj->configuration.srcImage.bitmap,
                                    animationobj->tag,
                                    animationobj->configuration.startAniX,
                                    animationobj->configuration.startAniY,
                                    animationobj->configuration.srcImage.inputRect.x,
                                    animationobj->configuration.srcImage.inputRect.y,
                                    animationobj->configuration.srcImage.bitmapWidth,
                                    animationobj->configuration.srcImage.bitmapHeight,
                                    animationobj->configuration.outputWidth,
                                    animationobj->configuration.outputHeight,
                                    animationobj->configuration.animationDuration,
                                    animationobj->configuration.animationLoopPlay,
                                    animationobj->configuration.animationRetain,
                                    animationobj->configuration.animationType,
                                    animationobj->configuration.progressionType));
        animationobj->max_refresh_cycles = ((animationConfig->animationDuration / axClientContext->axClient.refreshRate));	/*+ 0.5 animationConfig->animationDuration /*/
        status = UpdateAnimationLoopConfiguration(animationobj);

        /* init default values */
        animationobj->nCounter = 0;
        animationobj->currentAlpha = AX_ALPHA_MAX;
        animationobj->counterDirection = DIRECTION_POSITIVE;
        animationobj->delayCounter = (animationConfig->animationStartDelay /axClientContext->axClient.refreshRate);
        AX_DEBUG_LEVEL_0(("apiaxsys.c: max_refresh_cycles[%d] \n", animationobj->max_refresh_cycles));

        if((status != AX_OK) || (animationobj->configuration.progressionType < 0) ||
            (animationobj->configuration.progressionType >= AX_ANIMATION_SPEED_CONTROL_TYPE_MAX))
        {
            status = AX_BAD_PARAM;
            return status;
        }
        if(animationobj->configuration.animationType & AX_ANIMATION_TYPE_FADE)
        {
            AX_DEBUG_LEVEL_0(("apiaxsys.c: FADE startAlpha - [%d], endAlpha - [%d]\n",animationConfig->typeOfAnimation.fadeAnimation.startAlpha, animationConfig->typeOfAnimation.fadeAnimation.endAlpha));
        }
        if(animationobj->configuration.animationType & AX_ANIMATION_TYPE_MOVE)
        {

            AX_DEBUG_LEVEL_0(("apiaxsys.c: MOVE endAniX[%d] endAniY[%d]\n",
                        animationobj->configuration.typeOfAnimation.moveAnimation.endAniX,
                        animationobj->configuration.typeOfAnimation.moveAnimation.endAniY));
        }
        if(animationobj->configuration.animationType & AX_ANIMATION_TYPE_ZOOM)
        {
            AX_DEBUG_LEVEL_0(("apiaxsys.c: ZOOM endAniWidth - [%d], endAniHeight - [%d]\n",
                            animationobj->configuration.typeOfAnimation.zoomAnimation.endAniWidth,
                            animationobj->configuration.typeOfAnimation.zoomAnimation.endAniHeight));
            animationobj->subAnimObj.zoomAnimation.previousOffsetWidth  = 0;
            animationobj->subAnimObj.zoomAnimation.previousOffsetHeight = 0;
        }
        if(animationobj->configuration.animationType & AX_ANIMATION_TYPE_SLIDE)
        {

             AX_DEBUG_LEVEL_0(("apiaxsys.c: SLIDE viewportRectStartX[%d] viewportRectStratY[%d] viewportRectWidth[%d] viewportRectHeight[%d]\n",
                        animationobj->configuration.typeOfAnimation.slideAnimation.viewportRectX,
                        animationobj->configuration.typeOfAnimation.slideAnimation.viewportRectY,
                        animationobj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth,
                        animationobj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight));
        }
        if(animationobj->configuration.animationType & AX_ANIMATION_TYPE_MULTIFRAME)
        {
            animationobj->configuration.typeOfAnimation.frameAnimation.srcFrameCfgList \
                  = (AX_FRAME_ANIMATION_CFG*)AXHost_Malloc( sizeof(AX_FRAME_ANIMATION_CFG)* animationConfig->typeOfAnimation.frameAnimation.noOfSrcFrames);
            if(animationobj->configuration.typeOfAnimation.frameAnimation.srcFrameCfgList!=NULL)
            {
                memcpy(
                    (void *) animationobj->configuration.typeOfAnimation.frameAnimation.srcFrameCfgList,
                    (void *) animationConfig->typeOfAnimation.frameAnimation.srcFrameCfgList,
                    ( sizeof(AX_FRAME_ANIMATION_CFG)* animationConfig->typeOfAnimation.frameAnimation.noOfSrcFrames));


                AX_DEBUG_LEVEL_0(("apiaxsys.c: FRAME Animation noOfFrames[%d] fcrameCfgList[0x%x]\n",
                                    animationobj->configuration.typeOfAnimation.frameAnimation.noOfSrcFrames,
                                    animationobj->configuration.typeOfAnimation.frameAnimation.srcFrameCfgList));

            }
            else
            {
                status = AX_ERROR;
            }
        }
        if(animationobj->configuration.animationType & AX_ANIMATION_TYPE_RECTANGLE)
        {
            animationobj->subAnimObj.rectangleAnimation.curFillColor = animationobj->configuration.typeOfAnimation.rectangleAnimation.startColor;
            AX_DEBUG_LEVEL_0(("apiaxsys.c: RECTANGLE ANIM sX[%d] sY[%d] sW[%d] sH[%d] eX[%d] eY[%d] eW[%d] eH[%d] sColor[0x%x] eColor[0x%x]\n",
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.x,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.y,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.width,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.height,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.x,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.y,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.width,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.height,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.startColor,
                        animationobj->configuration.typeOfAnimation.rectangleAnimation.endColor));
        }
        if(animationobj->configuration.animationType & AX_ANIMATION_TYPE_CLIP)
        {
            AX_DEBUG_LEVEL_0(("apiaxsys.c: CLIP ANIM sX[%d] sY[%d] sW[%d] sH[%d] eX[%d] eY[%d] eW[%d] eH[%d] \n",
                        animationobj->configuration.typeOfAnimation.clipAnimation.startArea.x,
                        animationobj->configuration.typeOfAnimation.clipAnimation.startArea.y,
                        animationobj->configuration.typeOfAnimation.clipAnimation.startArea.width,
                        animationobj->configuration.typeOfAnimation.clipAnimation.startArea.height,
                        animationobj->configuration.typeOfAnimation.clipAnimation.endArea.x,
                        animationobj->configuration.typeOfAnimation.clipAnimation.endArea.y,
                        animationobj->configuration.typeOfAnimation.clipAnimation.endArea.width,
                        animationobj->configuration.typeOfAnimation.clipAnimation.endArea.height));
        }
    }
    else
    {
        status = AX_BAD_PARAM;
    }
    AX_DEBUG_LEVEL_0((" ConfigureAnimation status [%d]\n", status));
    return (status);
}
static AX_ERROR_CODE UpdateAnimationLoopConfiguration(AX_ANIMATION_INT_CFG *animationobj)
{
	AX_ERROR_CODE status = AX_OK;
	if(animationobj == NULL)
	{
		return AX_BAD_PARAM;
	}
	if (animationobj->configuration.animationLoopPlay == AX_NO_LOOP_PLAY) 
	{	/* In NO_LOOP_PLAY loop play, animation object has to animate only once from src -> dest regardless of the loopCount */
		animationobj->configuration.loopCount = 1;
	}
	if(animationobj->configuration.loopCount == 0)
	{
		/*This is treated as infinite loop in case of AX_LOOP_PLAY_FORWARD and AX_LOOP_PLAY_TO_AND_FRO*/
		animationobj->isLoopInfinite = AX_TRUE;
	}
	else
	{
		animationobj->isLoopInfinite = AX_FALSE;
	}
	if(animationobj->configuration.animationLoopPlay == AX_LOOP_PLAY_TO_AND_FRO)
	{
		/*The animtion duration is for to and fro of animaton*/
		/*This is temporary approch/logic, need to be fixed properly*/
		animationobj->max_refresh_cycles =  (animationobj->max_refresh_cycles + 1)/ 2;
	}
	return status;
}

/* To free the resources accosiated with an animation */
static AX_ERROR_CODE FreeAnimationResource( AX_CLIENT_ID clientId, AX_ANIMATION_INT_CFG aniObj)
{
    if( aniObj.slotAvailability == AX_USED)
    {
        if(aniObj.configuration.animationType & AX_ANIMATION_TYPE_MULTIFRAME)
        {
            if ( aniObj.configuration.typeOfAnimation.frameAnimation.srcFrameCfgList != NULL )
            {
                AXHost_Free(aniObj.configuration.typeOfAnimation.frameAnimation.srcFrameCfgList);
                aniObj.configuration.typeOfAnimation.frameAnimation.srcFrameCfgList = NULL;
            }
        }
    }
    return AX_OK;
}
/********************************************************************************************************************************
  * 																															 *
  *  Function Name : APIAXSys_SetAnimBuffer 																								 *
  * 																															 *
  *  Description   : API to set the animation buffer. This API is normally invoked when there is any change in UI resolution.																	 *
  *  Parameters    :																											 *
  * 				 1>  AX_IMAGE_STRUCT animBuf	 :	the new animbuffer with modified values								 *
  * 																															 *
  *  Returns	   : Returns AX_ERROR_CODE
  *	 Disclaimer	   : After this call, all animations will happen on this newly created buffer. It is recommended that application *
  *					 should terminate the ongoing animations before changing the resolution.									 *
  * 																															 *
  ********************************************************************************************************************************/
AX_ERROR_CODE APIAXSys_SetAnimBuffer(_in_ AX_CLIENT_ID clientId,_in_ AX_IMAGE_STRUCT *anim_buf)
{
    AX_ERROR_CODE status = AX_ERROR;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    status = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(status != AX_OK)
    {
       AX_DEBUG_LEVEL_0(("APIAXSys_SetAnimBuffer: status - [%X] clientId [%d] \n", status, clientId));
       AXHost_UnLock();
        return status;
    }
    memcpy(&(axClientContext->axClient.animBuffer), anim_buf, sizeof(AX_IMAGE_STRUCT));
    AXHost_UnLock();
    return status;
}
/***********************************************************************************************************
  *  Function Name : APIAXSys_SetUserData 																		
  *  Description      : API to set user data for a perticular animation object
  *  Parameters      :																								
  * 				 1> aniTag 
  * 				 2> userData																						
  *  Returns	   : Returns proper AX_ERROR_CODE
  **************************************************************************************************************/
AX_ERROR_CODE APIAXSys_SetUserData(_in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag, void* userData)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    if(IS_VALID_ANIMATION_TAG(clientId, aniTag) == AX_TRUE)
    {
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(status == AX_OK)
        {
            axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.userData = userData;
        }        
    }
    AX_DEBUG_LEVEL_0(("APIAXSys_SetUserData: status - [%X] clientId [%d] , aniTag-[%d]  \n", status, clientId, aniTag));
    AXHost_UnLock();    
    return status;
}
/***********************************************************************************************************
  *  Function Name : APIAXSys_GetUserData 																		
  *  Description      : API to get user data for a perticular animation object
  *  Parameters     :																								
  * 				 1> aniTag 
  * 				 2> userData																						
  *  Returns	   : Returns userdata for the requested animatio object
  **************************************************************************************************************/
AX_ERROR_CODE APIAXSys_GetUserData(_in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag, void **userData )
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    if((userData != NULL) && ((IS_VALID_ANIMATION_TAG(clientId, aniTag) == AX_TRUE)))
    {
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(status == AX_OK)
        {
            *userData = (axClientContext->ax_cfg.aniObj[aniTag].orgObj.configuration.userData);
        }
    }
    AX_DEBUG_LEVEL_0(("APIAXSys_GetUserData: status - [%X] clientId [%d], aniTag-[%d] \n", status, clientId, aniTag));    
    AXHost_UnLock();    
    return status;

}

/*****************************************************************************
  *  Function Name : APIAXSys_GetZIndex 								
  *  Description   : API to return z-index for the given animation tag
  *  Parameters    :								
  * 				 1> _in_ AX_CLIENT_ID clientId
  * 				 2> _in_ AX_ANIMATIOM_TAG aniTag
  *                  3> _out_  AX_INT32 *ZIndex
  *  Returns	   : Returns proper AX_ERROR_CODE AX_OK/AX_BAD_PARAM
  ****************************************************************************/
AX_ERROR_CODE APIAXSys_GetZIndex(_in_ AX_CLIENT_ID clientId, AX_ANIMATIOM_TAG aniTag, AX_INT32 *ZIndex)
{
    AX_ERROR_CODE status = AX_OK;

    AXHost_Lock();
    if((ZIndex != NULL) && ((IS_VALID_ANIMATION_TAG(clientId, aniTag) == AX_TRUE)))
    {
        status = AXGroup_GetGroupAnimationNodeZIndex(clientId, aniTag, ZIndex);
    }
    else
    {
        status = AX_BAD_PARAM;
    }
    AX_DEBUG_LEVEL_0(("APIAXSys_GetZIndex: status - [%X] clientId [%d], aniTag-[%d],  ZIndex[%d]\n", status, clientId, aniTag, *ZIndex));    
    AXHost_UnLock();    
    return status;
}
/*****************************************************************************
  *  Function Name : APIAXSys_SetAnimationBoundary
  *  Description   : Application wants to be notified when  animation moves completely out of boundary.
  *                  pre condition: Animation has to be inside the boundary, when appilcation sets the boundary.
  *  Parameters    :								
  * 				 1> _in_ AX_CLIENT_ID clientId
  * 				 2> _in_ AX_ANIMATIOM_TAG aniTag
  *                  3> _in_ AX_RECT *boundaryRect
  *  Returns	   : Returns proper AX_ERROR_CODE AX_OK/AX_BAD_PARAM
  ****************************************************************************/
AX_ERROR_CODE APIAXSys_SetAnimationBoundary(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _in_ AX_RECT *boundaryRect)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    if((boundaryRect != NULL) &&(boundaryRect->width != 0) && (boundaryRect->height != 0) && ((IS_VALID_ANIMATION_TAG(clientId, aniTag) == AX_TRUE)))
    {
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(status == AX_OK)
        {
            AX_ANIMATION_INT_CFG *curAniCfg = &(axClientContext->ax_cfg.aniObj[aniTag].orgObj);
            curAniCfg->isOutOfBoundRegistered = AX_TRUE;
            curAniCfg->animationBoundary = *boundaryRect;
        }
    }
    AX_DEBUG_LEVEL_0(("APIAXSys_GetUserData: status - [%X] clientId [%d], aniTag-[%d] \n", status, clientId, aniTag));    
    AXHost_UnLock();    
    return status;
}
/*****************************************************************************
  *  Function Name : APIAXSys_GetCurrentBounds								
  *  Description   : API to get current animation bounds.
  *  Parameters    :								
  * 				 1> _in_ AX_CLIENT_ID clientId
  * 				 2> _in_ AX_ANIMATIOM_TAG aniTag
  *                  3> _out_ AX_RECT *currentBound
  *  Returns	   : Returns proper AX_ERROR_CODE AX_OK/AX_BAD_PARAM
  ****************************************************************************/
AX_ERROR_CODE APIAXSys_GetCurrentBounds(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag, _out_ AX_RECT *currentBound)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    AXHost_Lock();
    if((currentBound != NULL) && ((IS_VALID_ANIMATION_TAG(clientId, aniTag) == AX_TRUE)))
    {
        status = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(status == AX_OK)
        {
            AX_ANIMATION_INT_CFG *curAniCfg = &(axClientContext->ax_cfg.aniObj[aniTag].orgObj);
            *currentBound = curAniCfg->currentOutRect;
        }
    }
    AX_DEBUG_LEVEL_0(("APIAXSys_GetCurrentBounds: status - [%X] clientId [%d], aniTag-[%d] \n", status, clientId, aniTag));    
    AXHost_UnLock();    
    return status;
}

AX_BOOL AXSys_IsValidAnimationTag(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATIOM_TAG aniTag)
{
    AX_BOOL status = AX_FALSE;
    
    if(IS_VALID_CLIENT(clientId))
    {
        if(IS_VALID_ANIMATION_TAG(clientId, aniTag) == AX_TRUE)
        {
            status = AX_TRUE;
        }
        else
        {
            AX_DEBUG_LEVEL_1(("Animagik:AXSys_IsValidAnimationTag(): aniTag[%d] is invalid", aniTag));
        }
    }
    else
    {
        AX_DEBUG_LEVEL_1(("Animagik:AXSys_IsValidAnimationTag(): clientId[%d] is invalid", clientId));
    }
    return status;
}

