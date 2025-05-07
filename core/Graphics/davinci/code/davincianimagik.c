/* *************************************************************************************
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
*  Description         :
*  File Name           :  davincianimagik.c
*  Author              :
*  Originated          :
*
***************************************************************************************/

/**********************************************************************************************************************/
/*****************************************************INCLUDES*********************************************************/
/**********************************************************************************************************************/



#include <stdlib.h>
#include <stddef.h>
#include <string.h>
#include "type.h"

#include "ucos.h"
#include "xtvtypes.h"
#include "device.h"
#include "davinciapi.h"
#include "davinciconfig.h"
#include "davinciglob.h"
#include "davinci2d.h"
#include "davinciwm.h"
#include "davincifm.h"
#include "davinciheap.h"
#include "api_cmm.h"
#include "davincianimagik.h"
#include "davinciheap.h"
#include "dal_animagik.h"
#include "cdi_config.h"

/**********************************************************************************************************************/
#ifndef NUMBER_OF_MILLISECONDS_PER_OS_TICK
#define NUMBER_OF_MILLISECONDS_PER_OS_TICK (10) /* REMEMBER change this if target */
                                             /* hardware changes!!!!!!!!!!!!!! */
#endif
/********************************************PRIVATE FUNCTION PROTYPES*************************************************/
/**********************************************************************************************************************/

static int32_t ConfigureAnimation(AX_UINT8 clientId, DavinciAnimCfg *animationConfig,  DavinciAnimTag *animationTag,  BOOLEAN reConfigure, BOOLEAN startFromCurrentFrame);
static int32_t ConvertDavinciCfgToAxCfg(AX_ANIMATION_CONFIGURATION 	*ax_animconfig,  DavinciAnimCfg *animationConfig );
static int32_t ConvertMultiFrameDavinciCfgToAxCfg(AX_ANIMATION_CONFIGURATION    *ax_animconfig,  DavinciAnimCfg *animationConfig);
static AX_ERROR_CODE AnimationStatusHandler(AX_UINT8 clientId, _in_ AX_ANIMATIOM_TAG animation_tag, _in_ AX_OBJECT_STATE animation_state, _in_ BOOLEAN auto_status_update);
static AX_UINT8 f_clientId = AX_ILLEGAL_CLIENT_ID;
/*******************************************PUBLIC FUNCTION DEFINITIONS***************************************************/
/*************************************************************************************************************************/
static AX_ERROR_CODE CreateDefaultAnimationClient( AX_CLIENT_ID *clientTag )
{
    AX_CLIENT axClient = {{0}};
    AX_ERROR_CODE status = AX_ERROR;

    /*TODO: Handle animation as separate Plane*/

    axClient.isClearAniBufRequired = DAL_IsClearAnimBufferReqd();

    axClient.maxNoOfAnimations = AX_MAX_NO_OF_ANIMATION;

    DAL_createDefaultAnimDst();

    axClient.animBuffer = DAL_getDefaultAnimDst();
    /*
        If the animation plane provided is shared by Application,
        then Animagik would take care of not to clear areas other than animated area.
        i.e the optimization of clearing all previous frames with unioned rectangle will be disabled.
        Note: Animagik will take of the area where the animation is happening.
        So Application has to ensure that there is no overlap of Animation object and OSD content.
    */
    axClient.isSharedBufferSupport = FALSE;
    axClient.refreshRate = GRAPHICS_REFRESH_DELAY;
    status = APIAXSys_CreateClient(&axClient, clientTag);
    if(status != AX_OK)
    {
        DBG((CVR_ERR, MOD_DAL, "cdi_hd.c:: AE APIAXSys_CreateClient failed \n"));
    }
    return status;
}

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_CreateAnimation																				*
 *																															  	*
 *  Description   : API to create a animation object 																			*
 *  Parameters    : 																											*
 *					1>  DavinciAnimCfg *animationConfig - Configuration to create an animation object				        *
 *					2>  DavinciAnimTag *animationTag => On successful creation, repective animation objects tag is returned*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED or ERR_DAVINCI_BADPARAM		*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_CreateAnimation(DavinciAnimCfg *animationConfig,  DavinciAnimTag* animationTag)
{
    int32_t     status  = ERR_DAVINCI_BADPARAM;

    if(animationConfig != NULL)
    {
        status  = ConfigureAnimation(f_clientId, animationConfig, animationTag, FALSE, FALSE);
    }
	
    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_CreateAnimation:  status [%d] animationTag [%d]\n", status, *animationTag));
    return status;
}


/********************************************************************************************************************************
 *  Function Name : daVinciAnimagik_SetAnimationCfg												
 *																							
 *  Description   : API to re-configure an animation object 											
 *  Parameters    : 																				
 *					1>  DavinciAnimCfg *animationConfig - Configuration to create an animation object	
 *					2>  DavinciAnimTag animationTag - Respective animation tag                                        
 *                  3>  startFromCurrentFrame decides whether to consider the current frame as start frame and 
 *                  	the animation looks like continues animation
 *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED or ERR_DAVINCI_BADPARAM	
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_SetAnimationCfg(DavinciAnimCfg *animationConfig,  DavinciAnimTag animationTag, BOOLEAN startFromCurrentFrame)
{
    int32_t     status  = ERR_DAVINCI_BADPARAM;

    if(animationConfig != NULL)
    {
        status  = ConfigureAnimation(f_clientId, animationConfig, &animationTag, TRUE, startFromCurrentFrame);
    }
	
    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_SetAnimationCfg:  status [%d] animationTag [%d] startFromCurrentFrame[%d]\n", status, animationTag, startFromCurrentFrame));
    return status;
}
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_StartAnimation																				*
 *																															  	*
 *  Description   : API to start an animation object, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 				*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_StartAnimation(DavinciAnimTag animationTag)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err = APIAXSys_StartAnimation(f_clientId, animationTag);

    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_StartAnimation: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
}
/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_PauseAnimation																				*
 *																															  	*
 *  Description   : API to pause an animation, which is in AX_OBJECT_CONFIGURED or AX_OBJECT_STOPPED state 						*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 * 																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_PauseAnimation(DavinciAnimTag animationTag)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err = APIAXSys_PauseAnimation(f_clientId, animationTag);

    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_PauseAnimation: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
}


/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_ResumeAnimation																				*
 *																															  	*
 *  Description   : API to resume an animation, which is in AX_OBJECT_PAUSE state 												*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_ResumeAnimation(DavinciAnimTag animationTag)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err = APIAXSys_ResumeAnimation(f_clientId, animationTag);

    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }
	
    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_ResumeAnimation: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
}


/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_StopAnimation																				*
 *																															  	*
 *  Description   : API to stop an animation, which is in AX_OBJECT_STARTED or AX_OBJECT_PAUSED state 							*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_StopAnimation(DavinciAnimTag animationTag)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err = APIAXSys_StopAnimation(f_clientId, animationTag);

    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_StopAnimation: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
}



/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_DestroyAnimation																			*
 *																															  	*
 *  Description   : API to destroy an animation object 																			*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag animationTag - Animation object Tag 												*
 *					2>   hDavinciCanvas cacheCanvas - Captures the last frame of animation on apllication buffer                       *
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_DestroyAnimation(DavinciAnimTag animationTag,  hDavinciCanvas cacheCanvas)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;
    DavinciCanvas *canvas = (DavinciCanvas *)cacheCanvas;
    AX_IMAGE_STRUCT cacheImage = {0};
    int32_t tempWidth = 0;  /*CQ 870470  - To resolve issue on BIG endian platform */
    int32_t tempHeight = 0;


    if(canvas != NULL)
    {
        cacheImage.bitmap = canvas;
	 
        daVinci2D_GetRealCanvasDimensions(canvas, &tempWidth, &tempHeight);  
		
        cacheImage.bitmapWidth  = tempWidth;  
        cacheImage.bitmapHeight = tempHeight;
        
        cacheImage.inputRect.x      = 0;
        cacheImage.inputRect.y      = 0;
        cacheImage.inputRect.width  = cacheImage.bitmapWidth;
        cacheImage.inputRect.height = cacheImage.bitmapHeight;
    }

    ax_err = APIAXSys_DestroyAnimation(f_clientId, animationTag,&cacheImage);

    if(ax_err != AX_OK)
    {
        status = ERR_DAVINCI_FAILED;
    }
    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_DestroyAnimation: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
}


/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_DestroyAllAnimations																			*
 *																															  	*
 *  Description   : API to destroy all animation objects 																		*
 *  Parameters    : 																											*
 *																																*
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_DestroyAllAnimations(void)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err = APIAXSys_DestroyAllAnimation(f_clientId);

    if(ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }
    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_DestroyAllAnimations: ax_err [%d] status [%d] \n", ax_err, status));
    return status;
}

DavinciAnimStatusCallback NotifyAnimationStatus = NULL;
/*****************************************************************************************
*  Function Name : AnimationStatusHandler
*  Description	 : notifying animation state.
*  Parameters	 : 1>AX_UINT8 clientId
*                  2>AX_ANIMATIOM_TAG animation_tag
*                  3>AX_OBJECT_STATE animation_state
*                  4>BOOLEAN auto_status_update
*  Returns       :Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
*****************************************************************************************/
static AX_ERROR_CODE AnimationStatusHandler(AX_UINT8 clientId, _in_ AX_ANIMATIOM_TAG animation_tag, _in_ AX_OBJECT_STATE animation_state, _in_ BOOLEAN auto_status_update)
{
    int32_t status = ERR_DAVINCI_FAILED;
    if( NotifyAnimationStatus != NULL)
    {
        NotifyAnimationStatus(animation_tag, animation_state, auto_status_update);
        status = ERR_DAVINCI_OK;
    }
    return status;
}

/*****************************************************************************************
*  Function Name : daVinciAnimagik_SetAnimationCallback
*  Description	 : Registers the client's callback function for notifying animation state.
*  Parameters	 :1>DavinciAnimStatusCallback callbackFunction
*  Returns       :Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
*****************************************************************************************/
int32_t daVinciAnimagik_SetAnimationCallback(DavinciAnimStatusCallback callbackFunction)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t status = ERR_DAVINCI_OK;

    NotifyAnimationStatus = callbackFunction;
    ax_err = APIAXSys_SetCallback(f_clientId, (AX_STATUS_CALLBACK)AnimationStatusHandler);
    if ( ax_err != AX_OK)
    {
        status = ERR_DAVINCI_FAILED;
    }
    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_SetAnimationCallback: ax_err [%d] status [%d] \n", ax_err, status));
    return status;
}
/*****************************************Davinci-Animagik private API definition***************************************************/

/************************************************************************************************************************************
 *																			  												 	    *
 *  Function Name : ConfigureAnimation																						        *
 *																															  	    *
 *  Description   : API to create and re-configure an animation object 																*
 *  Parameters    : 																											    *
 *					1>   DavinciAnimCfg *animationConfig - Configuration to create an animation object				            *
 *					2>   DavinciAnimTag *animationTag    - For new object creation, On successful creation, respective animation objects tag is returned	        *
 *                                                         For re-configuration, animationTag will be taken as input                                                                         *
 *                  3>  BOOLEAN reConfigure - if True,then reconfigure, else create a new one                                   *
 *                  4> BOOLEAN startFromCurrentFrame -  decides whether to consider the current frame configuration as start configuration or not.
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED					        		*
 *																			 												  	    *
 ************************************************************************************************************************************/

static int32_t ConfigureAnimation(AX_UINT8 clientId, DavinciAnimCfg *animationConfig,  DavinciAnimTag *animationTag,  BOOLEAN reConfigure, BOOLEAN startFromCurrentFrame)
{
	int32_t						status = ERR_DAVINCI_BADPARAM;
	AX_ERROR_CODE 				ax_err = AX_ERROR;
	AX_ANIMATION_CONFIGURATION  ax_animconfig = {{0}};

	if ( animationConfig!=NULL && animationTag!=NULL )
	{
	    status = ERR_DAVINCI_OK;

	    DBG((CVR_FRQ, MOD_DV3, "ConfigureAnimation animationType[%d] reConfigure[%d]\n",animationConfig->animationType,reConfigure));

        status = ConvertDavinciCfgToAxCfg(&ax_animconfig,animationConfig);

		if(status == ERR_DAVINCI_OK)
		{
		    if(reConfigure == FALSE)
		    {
                ax_err = APIAXSys_CreateAnimation(clientId, &ax_animconfig, (AX_ANIMATIOM_TAG*)animationTag);
		    }
		    else
		    {
                        ax_err = APIAXSys_SetAnimationCfg(clientId, &ax_animconfig, (AX_ANIMATIOM_TAG)(*animationTag), startFromCurrentFrame);
                        if(ax_err != AX_OK)
                            return ERR_DAVINCI_FAILED;
		    }

		    if ((ax_animconfig.animationType & ANIMATION_TYPE_MULTIFRAME) == ANIMATION_TYPE_MULTIFRAME)
            {
                if(ax_animconfig.typeOfAnimation.frameAnimation.srcFrameCfgList!=NULL)
                {
                    APIFree(ax_animconfig.typeOfAnimation.frameAnimation.srcFrameCfgList);
                    ax_animconfig.typeOfAnimation.frameAnimation.srcFrameCfgList=NULL;
                }
            }
            if (ax_err != AX_OK)
			{
				status = ERR_DAVINCI_FAILED;
			}
		}
	}
	return status;
}
/************************************************************************************************************************************
 *																			  												 	    *
 *  Function Name : ConvertDavinciCfgToAxCfg																			        	*
 *																															  	    *
 *  Description   : API to convert DavinciCfg To Aanimation Cfg                                                                     *
 *  Parameters    : 																											    *
 *					1>  AX_ANIMATION_CONFIGURATION 	*ax_animconfig - Animation object configuration                         *
 *                  2>  DavinciAnimCfg *animationConfig - Davinci Configuration 				                                *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED									*
 *																			 												  	    *
 ************************************************************************************************************************************/

static int32_t ConvertDavinciCfgToAxCfg(AX_ANIMATION_CONFIGURATION 	*ax_animconfig,  DavinciAnimCfg *animationConfig )
{
    int32_t             status = ERR_DAVINCI_OK;
    DavinciCanvas       *srcCanvas = NULL;

    ax_animconfig->animationType             = animationConfig->animationType;

    ax_animconfig->progressionType  = animationConfig->progressionType;
    ax_animconfig->startAniX                 = animationConfig->startAniX;
    ax_animconfig->startAniY                 = animationConfig->startAniY;
    ax_animconfig->outputWidth               = animationConfig->outputWidth;

    ax_animconfig->outputHeight              = animationConfig->outputHeight;
    ax_animconfig->animationDuration         = animationConfig->animationDuration;
	ax_animconfig->animationStartDelay		 = animationConfig->animationStartDelay;
    ax_animconfig->animationRetain           = animationConfig->animationRetain;
    ax_animconfig->animationLoopPlay         = animationConfig->animationLoopPlay;
    ax_animconfig->userData                  = animationConfig->userData;

    ax_animconfig->loopCount = animationConfig->loopCount;
    if(ax_animconfig->animationType &  AX_ANIMATION_TYPE_FADE)
    {
        ax_animconfig->typeOfAnimation.fadeAnimation.startAlpha = animationConfig->typeOfAnimation.fadeAnimation.startAlpha;
        ax_animconfig->typeOfAnimation.fadeAnimation.endAlpha   = animationConfig->typeOfAnimation.fadeAnimation.endAlpha;
    }

    if(ax_animconfig->animationType &  AX_ANIMATION_TYPE_MOVE)
    {
        ax_animconfig->typeOfAnimation.moveAnimation.endAniX = animationConfig->typeOfAnimation.moveAnimation.endAniX;
        ax_animconfig->typeOfAnimation.moveAnimation.endAniY = animationConfig->typeOfAnimation.moveAnimation.endAniY;
    }

    if(ax_animconfig->animationType &  AX_ANIMATION_TYPE_ZOOM)
    {
        ax_animconfig->typeOfAnimation.zoomAnimation.anchorPoint    = animationConfig->typeOfAnimation.zoomAnimation.anchorPoint;
        ax_animconfig->typeOfAnimation.zoomAnimation.endAniWidth    = animationConfig->typeOfAnimation.zoomAnimation.endAniWidth;
        ax_animconfig->typeOfAnimation.zoomAnimation.endAniHeight   = animationConfig->typeOfAnimation.zoomAnimation.endAniHeight;
    }

    if(ax_animconfig->animationType &  AX_ANIMATION_TYPE_SLIDE)
    {
        ax_animconfig->typeOfAnimation.slideAnimation.slideAction       = animationConfig->typeOfAnimation.slideAnimation.slideAction;
        ax_animconfig->typeOfAnimation.slideAnimation.slideDirection    = animationConfig->typeOfAnimation.slideAnimation.slideDirection;
        ax_animconfig->typeOfAnimation.slideAnimation.viewportRectX     = animationConfig->typeOfAnimation.slideAnimation.viewportRectX;
        ax_animconfig->typeOfAnimation.slideAnimation.viewportRectY     = animationConfig->typeOfAnimation.slideAnimation.viewportRectY;
        ax_animconfig->typeOfAnimation.slideAnimation.viewportRectWidth = animationConfig->typeOfAnimation.slideAnimation.viewportRectWidth;
        ax_animconfig->typeOfAnimation.slideAnimation.viewportRectHeight = animationConfig->typeOfAnimation.slideAnimation.viewportRectHeight;
    }

    if(ax_animconfig->animationType &  AX_ANIMATION_TYPE_WINDOW)
    {
        ax_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.x      = animationConfig->typeOfAnimation.windowAnimation.startSourceWindow.x;
        ax_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.y      = animationConfig->typeOfAnimation.windowAnimation.startSourceWindow.y;
        ax_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.width  = animationConfig->typeOfAnimation.windowAnimation.startSourceWindow.width;
        ax_animconfig->typeOfAnimation.windowAnimation.startSourceWindow.height = animationConfig->typeOfAnimation.windowAnimation.startSourceWindow.height;

        ax_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.x        = animationConfig->typeOfAnimation.windowAnimation.endSourceWindow.x;
        ax_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.y        = animationConfig->typeOfAnimation.windowAnimation.endSourceWindow.y;
        ax_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.width    = animationConfig->typeOfAnimation.windowAnimation.endSourceWindow.width;
        ax_animconfig->typeOfAnimation.windowAnimation.endSourceWindow.height   = animationConfig->typeOfAnimation.windowAnimation.endSourceWindow.height;


        ax_animconfig->typeOfAnimation.windowAnimation.startDestWindow.x        = animationConfig->typeOfAnimation.windowAnimation.startDestWindow.x;
        ax_animconfig->typeOfAnimation.windowAnimation.startDestWindow.y        = animationConfig->typeOfAnimation.windowAnimation.startDestWindow.y;
        ax_animconfig->typeOfAnimation.windowAnimation.startDestWindow.width    = animationConfig->typeOfAnimation.windowAnimation.startDestWindow.width;
        ax_animconfig->typeOfAnimation.windowAnimation.startDestWindow.height   = animationConfig->typeOfAnimation.windowAnimation.startDestWindow.height;

        ax_animconfig->typeOfAnimation.windowAnimation.endDestWindow.x      = animationConfig->typeOfAnimation.windowAnimation.endDestWindow.x;
        ax_animconfig->typeOfAnimation.windowAnimation.endDestWindow.y      = animationConfig->typeOfAnimation.windowAnimation.endDestWindow.y;
        ax_animconfig->typeOfAnimation.windowAnimation.endDestWindow.width  = animationConfig->typeOfAnimation.windowAnimation.endDestWindow.width;
        ax_animconfig->typeOfAnimation.windowAnimation.endDestWindow.height = animationConfig->typeOfAnimation.windowAnimation.endDestWindow.height;
    }

    if(ax_animconfig->animationType &  AX_ANIMATION_TYPE_RECTANGLE)
    {

        ax_animconfig->typeOfAnimation.rectangleAnimation.startColor    = animationConfig->typeOfAnimation.rectangleAnimation.startColor;
        ax_animconfig->typeOfAnimation.rectangleAnimation.endColor      = animationConfig->typeOfAnimation.rectangleAnimation.endColor;

        ax_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.x       =  animationConfig->typeOfAnimation.rectangleAnimation.startDestRect.x;
        ax_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.y       =  animationConfig->typeOfAnimation.rectangleAnimation.startDestRect.y;
        ax_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.width   =  animationConfig->typeOfAnimation.rectangleAnimation.startDestRect.width;
        ax_animconfig->typeOfAnimation.rectangleAnimation.startDestRect.height  =  animationConfig->typeOfAnimation.rectangleAnimation.startDestRect.height;


        ax_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.x     =  animationConfig->typeOfAnimation.rectangleAnimation.endDestRect.x;
        ax_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.y     =  animationConfig->typeOfAnimation.rectangleAnimation.endDestRect.y;
        ax_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.width =  animationConfig->typeOfAnimation.rectangleAnimation.endDestRect.width;
        ax_animconfig->typeOfAnimation.rectangleAnimation.endDestRect.height =  animationConfig->typeOfAnimation.rectangleAnimation.endDestRect.height;
    }
    if(ax_animconfig->animationType &  AX_ANIMATION_TYPE_CLIP)
    {
        ax_animconfig->typeOfAnimation.clipAnimation.startArea.x = animationConfig->typeOfAnimation.clipAnimation.startClipArea.x;
        ax_animconfig->typeOfAnimation.clipAnimation.startArea.y = animationConfig->typeOfAnimation.clipAnimation.startClipArea.y;
        ax_animconfig->typeOfAnimation.clipAnimation.startArea.width = animationConfig->typeOfAnimation.clipAnimation.startClipArea.width;
        ax_animconfig->typeOfAnimation.clipAnimation.startArea.height = animationConfig->typeOfAnimation.clipAnimation.startClipArea.height;

        ax_animconfig->typeOfAnimation.clipAnimation.endArea.x = animationConfig->typeOfAnimation.clipAnimation.endClipArea.x;
        ax_animconfig->typeOfAnimation.clipAnimation.endArea.y = animationConfig->typeOfAnimation.clipAnimation.endClipArea.y;
        ax_animconfig->typeOfAnimation.clipAnimation.endArea.width = animationConfig->typeOfAnimation.clipAnimation.endClipArea.width;
        ax_animconfig->typeOfAnimation.clipAnimation.endArea.height = animationConfig->typeOfAnimation.clipAnimation.endClipArea.height;
    }

    srcCanvas = (DavinciCanvas*)(animationConfig->srcCanvas);
    if ( srcCanvas != NULL )
    {
        int32_t tempWidth  = 0;  
        int32_t tempHeight = 0;
        ax_animconfig->srcImage.bitmap = srcCanvas;

        daVinci2D_GetRealCanvasDimensions(srcCanvas, &tempWidth, &tempHeight);  
		
        ax_animconfig->srcImage.bitmapWidth = tempWidth;  
        ax_animconfig->srcImage.bitmapHeight = tempHeight; 

        ax_animconfig->srcImage.inputRect.x      = animationConfig->inputRect.x;
        ax_animconfig->srcImage.inputRect.y      = animationConfig->inputRect.y;
        ax_animconfig->srcImage.inputRect.width  = animationConfig->inputRect.width;
        ax_animconfig->srcImage.inputRect.height = animationConfig->inputRect.height;
    }

    if ((ax_animconfig->animationType & ANIMATION_TYPE_MULTIFRAME) == ANIMATION_TYPE_MULTIFRAME)
    {
        status = ConvertMultiFrameDavinciCfgToAxCfg(ax_animconfig,animationConfig);
    }

    return status;
}
/************************************************************************************************************************************
 *																			  												 	    *
 *  Function Name : ConvertMultiFrameDavinciCfgToAxCfg																				*
 *																															  	    *
 *  Description   : API to convert  MultiFrame DavinciCfg To Aanimation Cfg                                                         *
 *  Parameters    : 																											    *
 *					1>  AX_ANIMATION_CONFIGURATION 	*ax_animconfig - Animation object configuration                         *
 *                  2>  DavinciAnimCfg *animationConfig - Davinci Configuration 				                                *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED									*
 *																			 												  	    *
 ************************************************************************************************************************************/

static int32_t ConvertMultiFrameDavinciCfgToAxCfg(AX_ANIMATION_CONFIGURATION 	*ax_animconfig,  DavinciAnimCfg *animationConfig )
{
    int32_t						status = ERR_DAVINCI_FAILED;
	DavinciCanvas				*srcCanvas = NULL;
	uint16_t                    srcImageIndex = 0;
    ax_animconfig->typeOfAnimation.frameAnimation.noOfSrcFrames = animationConfig->typeOfAnimation.frameAnimation.noOfCanvas;

    DBG((CVR_FRQ, MOD_DV3, "frame animation framecount[%d]\n",ax_animconfig->typeOfAnimation.frameAnimation.noOfSrcFrames));

    ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList \
        =(AX_FRAME_ANIMATION_CFG*) daVinciHEAP_allocate(( sizeof(AX_FRAME_ANIMATION_CFG)*animationConfig->typeOfAnimation.frameAnimation.noOfCanvas),DAVINCI_HEAP_USER_ANIMAGIK);

    if(ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList!=NULL)
    {
        for (srcImageIndex=0;srcImageIndex<ax_animconfig->typeOfAnimation.frameAnimation.noOfSrcFrames;srcImageIndex++)
        {
            srcCanvas = (DavinciCanvas*)(animationConfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].srcCanvas);
            DBG((CVR_FRQ, MOD_DV3, "frame animation srcImageIndex[%u]\n",srcImageIndex));
            if ( srcCanvas != NULL )
            {
                int32_t  tempWidth  = 0;
                int32_t  tempHeight = 0;
                ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.bitmap = srcCanvas;

                daVinci2D_GetRealCanvasDimensions( srcCanvas, &tempWidth, &tempHeight);  
       
                ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.bitmapWidth = tempWidth;  
                ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.bitmapHeight = tempHeight; 

				DBG((CVR_FRQ, MOD_DV3, " Frame Animation bitmap w[%d] h[%d] \n",
                                    ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.bitmapWidth,
                                   ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.bitmapHeight));

                /* assign canvas input rect */
				ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.x \
				    = animationConfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.x;
				ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.y \
				    = animationConfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.y;
				ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.width
				    = animationConfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.width;
				ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.height
				    = animationConfig->typeOfAnimation.frameAnimation.frameCfgList[srcImageIndex].inputRect.height;

			    DBG((CVR_FRQ, MOD_DV3, "  Frame Animation inrect x[%d] y[%d] w[%d] h[%d] \n",
                                    ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.x,
                                   ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.y,
                                    ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.width,
                                    ax_animconfig->typeOfAnimation.frameAnimation.srcFrameCfgList[srcImageIndex].srcImage.inputRect.height));


			}
			else
			{
			    DBG((CVR_ERR, MOD_DV3, "frame animation srcCanvas NULL - ERR_DAVINCI_BADPARAM\n"));
			    status = ERR_DAVINCI_BADPARAM;
			    break;
			}
        }
        status = ERR_DAVINCI_OK;
    }
    return status;
}

/******************************************************Group Animation Apis*****************************************************/
/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_AnimationSendToBack                                                                         *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    : 1>   DavinciAnimTag animationTag                                                                                                             *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_AnimationSendToBack(DavinciAnimTag animationTag)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err = APIAXGroup_AnimationSendToBack(f_clientId, animationTag);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_AnimationSendToBack: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
 }
 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_SetAnimationZIndex                                                                          *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>   DavinciAnimTag animationTag                                                                        *
 *                  2>   int32_t nZIndex : The Z-Index of the Animation which needs to be set.                                 *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_SetAnimationZIndex(DavinciAnimTag animationTag,  int32_t nZIndex)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err = APIAXGroup_SetAnimationZIndex(f_clientId, animationTag, nZIndex);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_SetAnimationZIndex: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
 }


 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_AnimationBringToFront                                                                       *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>    DavinciAnimTag animationTag                                        *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_AnimationBringToFront(DavinciAnimTag animationTag)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err = APIAXGroup_AnimationBringToFront(f_clientId, animationTag);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_AnimationBringToFront: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
 }

/********************************************************************************************************************************
 *																			  												 	*
 *  Function Name : daVinciAnimagik_HideAnimation																			    *
 *																															  	*
 *  Description   : API to hide an animation object                                                             				*
 *  Parameters    : 																											*
 *					1>   DavinciAnimTag  animationTag - Animation object Tag 												*
 *					2>   BOOLEAN enable - decides to hide/show an animation object											*
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED								*
 *																			 												  	*
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_HideAnimation(DavinciAnimTag animationTag,  BOOLEAN enable)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    if(enable == TRUE)
    {
        ax_err = APIAXSys_HideAnimation(f_clientId, animationTag);
    }
    else
    {
        ax_err = APIAXSys_ShowAnimation(f_clientId, animationTag);
    }

    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_HideAnimation: ax_err [%d] status [%d] animationTag [%d]\n", ax_err, status, animationTag));
    return status;
}



/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupCreate                                                                                 *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t *groupId    :  group id which is created                                                    *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupCreate(uint32_t *groupId)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err = APIAXGroup_Create(f_clientId, (AX_ANIMATIOM_GROUP_ID*)groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupCreate: ax_err [%d] status [%d] groupID [%x]\n", ax_err, status, *groupId));
    return status;
 }

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupAddAnimation                                                                                    *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>   DavinciAnimTag animationTag                                                                          *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupAddAnimation(uint32_t groupId,  DavinciAnimTag animationTag)
 {

    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_AddAnimation(f_clientId, groupId, animationTag);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupAddAnimation: ax_err [%d] status [%d] groupID [%x] animationTag [%d]\n", ax_err, status,groupId, animationTag));
    return status;
 }




 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupGetCount                                                                               *
 *                                                                                                                              *
 *  Description   : API to create a group in Animation Engine                                                                   *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>   uint16_t nCOunt     :  no of animation Object in the animation Group.                                *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupGetCount(uint32_t groupId,  uint16_t *nCount)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_GetAnimationCount(f_clientId, groupId, nCount);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupGetCount: ax_err [%d] status [%d] groupID [%x] nCount [%d]\n", ax_err, status, groupId, *nCount));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupRemoveAll                                                                              *
 *                                                                                                                              *
 *  Description   : API to remove all the animation Object in the group.                                                        *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupRemoveAll(uint32_t groupId)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_RemoveAllAnimations(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupRemoveAll: ax_err [%d] status [%d] groupID [%x] \n", ax_err, status, groupId));
    return status;
 }

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupRemoveAnimation                                                                        *
 *                                                                                                                              *
 *  Description   : API to remove the animation Object in the group.                                                            *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>    DavinciAnimTag animationTag                                                               *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupRemoveAnimation(uint32_t groupId,  DavinciAnimTag animationTag)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_RemoveAnimation(f_clientId, groupId, animationTag);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupRemoveAnimation: ax_err [%d] status [%d] groupID [%x] animationTag [%d]\n", ax_err, status, groupId, animationTag));
    return status;
  }

 /********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupSetZIndex                                                                              *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order of the whole Group.                                                                  *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id where the animation object is to be added.                           *
 *                  2>   int32_t nZIndex : The Z-Index of the Group which needs to be set.                                     *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_GroupSetZIndex(uint32_t groupId,  int32_t nZIndex)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_SetZIndex(f_clientId, groupId, nZIndex);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupSetZIndex: ax_err [%d] status [%d] groupID [%x] ZIndex [%d]\n", ax_err, status,groupId, nZIndex));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupSendToBack                                                                             *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at end of the Group.                                                                 *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id which has to sent to the end of the group.                           *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupSendToBack(uint32_t groupId)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_SendToBack(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupSendToBack: ax_err [%d] status [%d] groupID [%x]\n", ax_err, status,groupId));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupBringToFront                                                                           *
 *                                                                                                                              *
 *  Description   : API to set the Z-Order at start of the Group.                                                               *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId    :  group id which has to sent to the start of the group.                         *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_GroupBringToFront(uint32_t groupId)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err =  APIAXGroup_BringToFront(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupBringToFront: ax_err [%d] status [%d] groupID [%x]\n", ax_err, status,groupId));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupStart                                                                                  *
 *                                                                                                                              *
 *  Description   : API to start all the animation in the group.                                                                *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to start animation                                                                                                             *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/

 int32_t daVinciAnimagik_GroupStart(uint32_t groupId)
 {

    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_Start(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupStart: ax_err [%d] status [%d] groupID [%x] animationTag [%d]\n", ax_err, status,groupId));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupPause                                                                                  *
 *                                                                                                                              *
 *  Description   : API to pause all the animation in the group.                                                                *
 *                                                                                                               *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to pause animation                                         *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupPause(uint32_t groupId)
 {

    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_Pause(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupPause: ax_err [%d] status [%d] groupID [%x] \n", ax_err, status,groupId));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupResume                                                                                 *
 *                                                                                                                              *
 *  Description   : API to Resume all the animation in the group.                                                               *
 *                                                                                                              *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to Resume animation                                        *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupResume(uint32_t groupId)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_Resume(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupResume: ax_err [%d] status [%d] groupID [%x] \n", ax_err, status,groupId));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupStop                                                                                   *
 *                                                                                                                              *
 *  Description   : API to Stop all the animation in the group.                                                                 *
 *                                                                                                               *
 * Parameters     : 1>   uint32_t groupId    :  group id which has to Stop animation                                          *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                                *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupStop(uint32_t groupId)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;


    ax_err =  APIAXGroup_Stop(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupStop:  status [%d] groupID [%x] \n", status,groupId));
    return status;

 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupDestroy                                                                                *
 *                                                                                                                              *
 *  Description   : API to Destroy all the animation in the group, but the animation object are associated to default Group..   *
 *                                                                                                               *
 *  Parameters    : 1>   uint32_t groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/
 int32_t daVinciAnimagik_GroupDestroy(uint32_t groupId)
 {
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err =  APIAXGroup_Destroy(f_clientId, groupId);
    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupDestroy: status [%d] groupID [%x] \n",  status, groupId));
    return status;
 }

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupDispose                                                                                *
 *                                                                                                                              *
 *  Description   : API to Move all the animation in the group and associated to default Group..                                                              *
 *                                                                                                               *
 *   Parameters   : 1>   uint32_t *groupId    :  group id which has to Destroy animation                                       *
 *                                                                                                                              *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/
int32_t daVinciAnimagik_GroupDispose(uint32_t *groupId)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    ax_err =  APIAXGroup_Dispose(f_clientId, (AX_ANIMATIOM_GROUP_ID*)groupId);
    if ( ax_err != AX_OK)
    {
        status = ERR_DAVINCI_FAILED;
    }

    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupDispose: status [%d] groupID [%x] \n", status, *groupId));
    return status;
}

/********************************************************************************************************************************
 *                                                                                                                              *
 *  Function Name : daVinciAnimagik_GroupHide                                                                                   *
 *                                                                                                                              *
 *  Description   : API to hide all the animations in the group.                                                                *
 *  Parameters    :                                                                                                             *
 *                  1>   uint32_t groupId  :  group id which has to hide animation                                           *
 *                  2>   BOOLEAN enable    : decides to hide/show all the animations in the group.                           *
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED                               *
 *                                                                                                                              *
 ********************************************************************************************************************************/

int32_t daVinciAnimagik_GroupHide(uint32_t groupId,  BOOLEAN enable)
{
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t     status  = ERR_DAVINCI_OK;

    if(enable == TRUE)
    {
        ax_err =  APIAXGroup_Hide(f_clientId, groupId);
    }
    else
    {
        ax_err =  APIAXGroup_Show(f_clientId, groupId);
    }

    if ( ax_err != AX_OK)
    {
        status  = ERR_DAVINCI_FAILED;
    }
    DBG((CVR_FRQ, MOD_DV3, "daVinciAnimagik_GroupHide:  status [%d] groupID [%x] \n", status, groupId));
    return status;
}

/****************************************************************
 *  Function Name : daVinciAnimagik_CreateDefaultClient
 *  Description   : API to create a default client.
 *  Returns       : client ID
 ****************************************************************/
int32_t daVinciAnimagik_CreateDefaultClient(void)
{
    /*  Creating a default client, since Evolution has no requirement to create more than one client
    */
    AX_ERROR_CODE ax_err = AX_ERROR;
    int32_t status = ERR_DAVINCI_OK;
    AX_CLIENT_ID clientTag;
    
    ax_err = CreateDefaultAnimationClient(&clientTag);
    if ( ax_err == AX_OK)
    {
        f_clientId = clientTag;
    }
    else
    {
        status  = ERR_DAVINCI_FAILED;        
    }
    return status;
}
/****************************************************************
 *  Function Name : daVinciAnimagik_DestroyDefaultClient
 *  Description   : API to destroy all animation objects in a default client.
 *  Returns       : Returns appropriate Davinci Error Code  ERR_DAVINCI_OK  or ERR_DAVINCI_FAILED
 ****************************************************************/
int32_t daVinciAnimagik_DestroyDefaultClient(void)
{
    int32_t status = ERR_DAVINCI_OK;
    AX_ERROR_CODE ax_err = AX_ERROR;
    ax_err = APIAXSys_DestroyClient(f_clientId);
    if(ax_err == AX_OK)
    {
        f_clientId = AX_ILLEGAL_CLIENT_ID;
    }
    else
    {
        status = ERR_DAVINCI_FAILED;
    }
    return status;
}
/****************************************************************
 *  Function Name : daVinciAnimagik_GetDefaultClientId
 *  Description   : API to get default clientId
 *  Returns       : Returns default clientId
 ****************************************************************/
uint8_t daVinciAnimagik_GetDefaultClientId(void)
{
    return f_clientId;
}

/****************************************************************
 *  Function Name : daVinciAnimagik_GetZIndex
 *  Description   : API to get ZIndex of animation
 *  Returns       : Returns proper davinci code
 ****************************************************************/
int32_t daVinciAnimagik_GetZIndex(DavinciAnimTag aniTag, int32_t *ZIndex)
{
    int32_t status = ERR_DAVINCI_OK;
    AX_ERROR_CODE ax_err = AX_ERROR;
    AX_INT32 ax_ZIndex  = 0;

    ax_err = APIAXSys_GetZIndex(f_clientId, aniTag, &ax_ZIndex);
    *ZIndex = (int32_t)ax_ZIndex;
    
    if(ax_err != AX_OK)
    {
        status = ERR_DAVINCI_FAILED;
    }
    return status;
}
/****************************************************************
 *  Function Name : daVinciAnimagik_SetAnimationBoundary
 *  Description   : Application wants to be notified when  animation moves completely out of boundary.
 *                  pre condition: Animation has to be inside the boundary, when appilcation sets the boundary.
 *  Returns       : Returns proper davinci code
 ****************************************************************/
int32_t daVinciAnimagik_SetAnimationBoundary(DavinciAnimTag aniTag, DavinciRect *boundaryRect)
{
    int32_t status = ERR_DAVINCI_OK;
    AX_ERROR_CODE ax_err = AX_ERROR;
    AX_RECT rect;
    rect.x = boundaryRect->x;
    rect.y = boundaryRect->y;
    rect.width = boundaryRect->width;
    rect.height = boundaryRect->height;
    ax_err = APIAXSys_SetAnimationBoundary(f_clientId, aniTag, &rect);
    if(ax_err != AX_OK)
    {
        status = ERR_DAVINCI_FAILED;
    }
    return status;
}
/****************************************************************
 *  Function Name : daVinciAnimagik_GetCurrentAnimationBounds
 *  Description   : API to get current bounds of animation
 *  Parameters    :
 *                  1> DavinciAnimTag aniTag
 *                  2> DavinciRect *currentBound
 *  Returns       : Returns proper davinci code
 ****************************************************************/
int32_t daVinciAnimagik_GetCurrentAnimationBounds(DavinciAnimTag aniTag, DavinciRect *currentBound)
{
    int32_t status = ERR_DAVINCI_OK;
    AX_ERROR_CODE ax_err = AX_ERROR;
    AX_RECT rect;
    if(currentBound != NULL)
    {
        ax_err = APIAXSys_GetCurrentBounds(f_clientId, aniTag, &rect);
        currentBound->x = (AX_INT16)rect.x;
        currentBound->y = (AX_INT16)rect.y;
        currentBound->width = (AX_INT16)rect.width;
        currentBound->height = (AX_INT16)rect.height;
        if(ax_err != AX_OK)
        {
            status = ERR_DAVINCI_FAILED;
        }
    }
    else
    {
        status = ERR_DAVINCI_BADPARAM;
    }
    return status;
}

