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
*  Description         :  Contains core animation api's for calculation & rendering images
*  File Name           :  axcore.c
*  Author              :  barathirajab & animeshb
*  Originated          :
*
***************************************************************************************/

/**********************************************************************************************************************/
/*****************************************************INCLUDES*********************************************************/
/**********************************************************************************************************************/
#include "string.h"
#include "axtype.h"
#include "apiaxsys.h"
#include "axutil.h"
#include "axcorecom.h"
#include "apiaxgroup.h"
#include "axhost.h"

/**********************************************************************************************************************/
/********************************************MACROS*************************************************/
/**********************************************************************************************************************/

#define SCALE_FACTOR            1000 /* multipling the distance covered in each frame with SCALE_FACTOR inorder to take care fractional values */

#define IS_ANIMATION_RUNNING(x) 	((x->slotAvailability == AX_USED) && ((x->animationState == AX_OBJECT_STARTED) || (x->animationState == AX_OBJECT_PAUSED)))
#define IS_RETAIN_LASTFRAME(x)		((x->slotAvailability == AX_USED) && ((x->configuration.animationRetain) && (x->animationState == AX_OBJECT_STOPPED)))
#define IS_ANIMATION_DESTROYED(x) 	((x->slotAvailability == AX_USED) && (x->animationState == AX_OBJECT_DESTROYED))
/* Maximum refresh cycle : The no.of frames or osd refreshs required for an animation to reach end configuration */
/* Animation cycle : If the frames of the animation object reaches to Maximum refresh cycle, then animtion object completed one animation cycle.*/
/* In AX_LOOP_PLAY_TO_AND_FRO, the animation cycle is 2(1. src->dest for reaching start to end configuration, 2.dest->src  for reaching end to start configuration) */
#define IS_ANIMATION_CYCLE_COMPLETED(animCfg) (((animCfg)->nCounter >= 0) && ((animCfg)->nCounter <  (animCfg)->max_refresh_cycles))
/* If the animation has not  infinite loop, animation has to be stopped depending on the animation loop count*/
/* So the time taken to complete the animation is = animation duration * loopcount */
#define IS_ANIMATION_COMPLETED(animCfg) ((animCfg->isLoopInfinite == AX_FALSE) && (animCfg->configuration.loopCount == 0))

/*This macro is used to avoid unnecesary function size(not actual funsize) for debuding/maintaing code */
#define RENDER_DBG_ARGUMENTS "axcore.c:  clientId[%d] tag[%d] counter[%d] aniType[0x%x] inrect x[%d] y[%d] w[%d] h[%d] outrect x[%d] y[%d] w[%d] h[%d] clipRect x[%d] y[%d] w[%d] h[%d] \n",\
                                    clientTag,\
                                    curAniCfg->tag,\
                                    curAniCfg->nCounter,\
                                    curAniCfg->configuration.animationType,\
                                    curAniCfg->currentSrc.inputRect.x,\
                                    curAniCfg->currentSrc.inputRect.y,\
                                    curAniCfg->currentSrc.inputRect.width,\
                                    curAniCfg->currentSrc.inputRect.height,\
                                    axBlitStructArray.outputRect.x,\
                                    axBlitStructArray.outputRect.y,\
                                    axBlitStructArray.outputRect.width,\
                                    axBlitStructArray.outputRect.height,\
                                    axBlitStructArray.clipRect.x,\
                                    axBlitStructArray.clipRect.y,\
                                    axBlitStructArray.clipRect.width,\
                                    axBlitStructArray.clipRect.height

/**********************************************************************************************************************/
/********************************************PRIVATE FUNCTION PROTYPES*************************************************/
/**********************************************************************************************************************/

static AX_ERROR_CODE RectangleAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect);
static AX_ERROR_CODE FadeAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect);
static AX_ERROR_CODE MoveAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect);
static AX_ERROR_CODE ZoomAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect);
static AX_ERROR_CODE SlideAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect, _out_ AX_RECT *aniObjInRect);
static AX_ERROR_CODE MultiFrameAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect, _out_ AX_IMAGE_STRUCT *currentSrc);
static AX_ERROR_CODE WindowAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect, _out_ AX_RECT *aniObjInRect);
static AX_ERROR_CODE ClipAnimation(AX_CLIENT_ID clientId, _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *currentClipRect);

static AX_ERROR_CODE updateWindowAnimationRanges (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *windowSrcRectRange, _out_ AX_RECT *windowDestRectRange );
static AX_ERROR_CODE AntiShakeFilter( _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_INT32 *coordinate, _out_ AX_INT32 *length , _in_ AX_INT32 prevLength);
static AX_ERROR_CODE clearPreviousFrameArea(_in_ AX_CLIENT_ID clientId, AX_ANIMATION_INT_CFG *curAniCfg);
static AX_ERROR_CODE clearAnimation(_in_ AX_CLIENT_ID clientId, AX_ANIMATION_INT_CFG *curAniCfg);
static AX_ERROR_CODE updateAnimationCounter (_in_out_ AX_ANIMATION_INT_CFG  *curAniCfg);
static AX_ERROR_CODE isRenderingRequired(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_INT_CFG  *curAniCfg, _out_ AX_BOOL *renderFrame);
static AX_ERROR_CODE clearDirtyAnimationPlane(_in_ AX_CLIENT_ID clientId);
static AX_ERROR_CODE renderAnimationFrame(_in_ AX_UINT8 clientTag, _in_ AX_UINT32 animationTag);
static void trimClipValues(AX_CLIENT_ID clientId,  AX_RECT *axRect);
static AX_ERROR_CODE  applyClipOnSourceAndDestination(_in_ AX_RECT clipRect, _in_out_ AX_RECT *srcRect, _in_out_ AX_RECT *destRect, _out_ AX_BOOL *IsClippedAreaVisible);
static AX_ERROR_CODE updateDistanceCoverd( _in_ AX_INT32 time,
												_out_ AX_INT32 *distCovered,
												_in_out_ AX_INT32 *prevDistEffect,
												_in_ AX_INT32 distTravelled,
												_in_ AX_INT32 currentAcceleratiomType,
												_out_ AX_ANIMATION_INT_CFG *animCfg);

/*************************************************************************************************************************/
/*******************************************PUBLIC FUNCTION DEFINITIONS***************************************************/
/************************************************************************************************************************/
/*************************************************************************************************************************
*  Function Name : animationEasingEffect
*  Description   : Provides animation speed control effect based on the speed control type. It could be either LINEAR or DECELERATE or ACCELERATE.
*  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ int *distCovered, _in_ int range, _out_ int *currEffectPrevDist
*					distCovered		= Total distance covered till the current frame.
*					prevDistEffect  = Previous distance of the current effect. Useful when more than 1 effect(LINEAR, DECELERATE or ACCELERATE) is used for the animation.
*  Changes       :
*  Returns       : returns appropriate error code
*************************************************************************************************************************/
static AX_ERROR_CODE animationEasingEffect(_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_INT32 *distCovered, _in_ AX_INT32 range, _in_out_ AX_INT32 *prevDistEffect)
{
    AX_INT32 total_time      = aniObj->max_refresh_cycles - 1;
    AX_INT32 uniform_time    = 0;
    AX_INT32 acceleration_time = 0;
    AX_INT32 deceleration_time = 0;

    AX_INT32 max_velocity  = 0;
    AX_ERROR_CODE       er_code = AX_OK;

    AX_INT32 distTravelled = 0; /* distance travelled for every refresh cycle */
    AX_INT32 non_uniform_time = 0;

    if(aniObj->configuration.progressionType == AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR)
    {
        uniform_time = total_time;
    }
    else if(aniObj->configuration.progressionType == AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE)
    {
        deceleration_time = total_time;
    }
	else if(aniObj->configuration.progressionType == AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE)
    {
        acceleration_time = total_time;
    }
    else if(aniObj->configuration.progressionType == AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE_LINEAR_DECELERATE)
    {
         non_uniform_time = total_time - uniform_time;
        if(non_uniform_time % 2)
        {
            acceleration_time = (total_time - uniform_time)/2;
            deceleration_time = acceleration_time + 1;
        }
        else
        {
            acceleration_time = deceleration_time = (total_time - uniform_time)/2;
        }
    }
    if(aniObj->nCounter == 0)
    {
        *distCovered = 0;
        *prevDistEffect = 0;
         return AX_OK;
    }

    /* max_velocity (v) = distance/((0.5 * acceleration_time) + uniform_time + (0.5 * decelaration_time)) */
    max_velocity = (range * SCALE_FACTOR * 2)/((acceleration_time + (uniform_time*2) + deceleration_time));

    /* For Acceleration effect */
    if((acceleration_time) && (aniObj->nCounter <= acceleration_time))
    {
		AX_INT32 time = aniObj->nCounter;
        /* distance (s) = ut + 1/2*a*sqare(t) where a = (v-u)/t, v = max_velocity, u = 0 */		
        distTravelled = (max_velocity * time * time)/(2*acceleration_time);		
		updateDistanceCoverd(time, distCovered, prevDistEffect, distTravelled, AX_ANIMATION_SPEED_CONTROL_TYPE_ACCELERATE, aniObj);
    }

    /* For Linear movement */
    else if((uniform_time) && (aniObj->nCounter > acceleration_time) && (aniObj->nCounter <= (acceleration_time + uniform_time)))
    {
        AX_INT32 time =  aniObj->nCounter - acceleration_time;
        /* distance (s) = ut */
        distTravelled = time * max_velocity;		
		updateDistanceCoverd(time, distCovered, prevDistEffect, distTravelled, AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR, aniObj);
    }

    /* For Deceleration effect */
    else if((deceleration_time) && (aniObj->nCounter > (acceleration_time + uniform_time)) && (aniObj->nCounter <= total_time))
    {
		AX_INT32 time = aniObj->nCounter - (acceleration_time + uniform_time);
        /* distance (s) = ut + 1/2*a*square(t) where a = (v - u)/t , v = 0 , u = max_velocity*/
        distTravelled = ((2 * deceleration_time * max_velocity * time) -  (max_velocity * time * time))/(2 * deceleration_time); /* optimized form of s = ut + 1/2 a * sqare(t) */		
		updateDistanceCoverd(time, distCovered, prevDistEffect, distTravelled, AX_ANIMATION_SPEED_CONTROL_TYPE_DECELERATE, aniObj);
    }
    return er_code;
}

static AX_ERROR_CODE updateDistanceCoverd( _in_ AX_INT32 time,
												_out_ AX_INT32 *distCovered,
												_in_out_ AX_INT32 *prevDistEffect,
												_in_ AX_INT32 distTravelled,
												_in_ AX_INT32 currentAcceleratiomType,
												_out_ AX_ANIMATION_INT_CFG *animCfg)
{
	if( animCfg->previousAcceleratiomType != currentAcceleratiomType)
	{
		/*preserving total distance coverd in till the previous transistion */
		PRESERVE_PREVIUOS_DISTANCE;
	}		 
	*distCovered = *prevDistEffect + distTravelled;
	animCfg->currentAcceleratiomType = currentAcceleratiomType;
	return AX_OK;
}

/*************************************************************************************************************************
*  Function Name : RectangleAnimation_GetLastFrameParameters
*  Description   : Gets the last frame parameters for rectangle aniamtion wrt given animation object
*  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj,  _out_ AX_RECT *aniObjOutputRect
*  Changes       :
*  Returns       : returns appropriate error code
*************************************************************************************************************************/

static AX_ERROR_CODE RectangleAnimation_GetLastFrameParameters( _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect)
{

    AX_ERROR_CODE   er_code         = AX_OK;

    aniObjOutputRect->x = aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.x;
    aniObjOutputRect->y = aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.y;
    aniObjOutputRect->width = aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.width;
    aniObjOutputRect->height = aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.height;

#if 0
	er_code = AXUtil_GetTransitionColor(
        aniObj->configuration.typeOfAnimation.rectangleAnimation.startColor,
        aniObj->configuration.typeOfAnimation.rectangleAnimation.endColor,
        MAX_PROGRESS,  /* colorRange: Total distance to be travelled  */
        MAX_PROGRESS,  /* MAX range for the last refresh cycle */
        &aniObj->subAnimObj.rectangleAnimation.curFillColor);
#endif

	aniObj->subAnimObj.rectangleAnimation.curFillColor = aniObj->configuration.typeOfAnimation.rectangleAnimation.endColor;


	return er_code;
}

/*************************************************************************************************************************
*  Function Name : RectangleAnimation
*  Description   : Does rectangle aniamtion wrt given animation object
*  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj
*  Changes       :
*  Returns       : returns appropriate error code
*************************************************************************************************************************/
static AX_ERROR_CODE RectangleAnimation ( _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect)
{
    AX_RECT         currentAnimRect = {0};
    AX_RECT         animRectRange   = {0};
    AX_ERROR_CODE   er_code         = AX_BAD_PARAM;

    AX_INT32 currDestX = 0, currDestY = 0, currDestWidth = 0, currDestHeight = 0;
    if(aniObj != NULL && aniObjOutputRect != NULL)
    {
        if (aniObj->nCounter >= 0 && aniObj->nCounter < aniObj->max_refresh_cycles)
        {
            er_code = AX_OK;

            if(aniObj->nCounter == aniObj->max_refresh_cycles - 1) /* do not calculate for last frame, to avoid rounding off */
            {
                er_code = RectangleAnimation_GetLastFrameParameters(aniObj, aniObjOutputRect);

            }
            else
            {
                animRectRange.x = (aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.x
                                                            - aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.x);
                animRectRange.y = (aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.y
                                                            - aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.y);
                animRectRange.width = (aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.width
                                                            - aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.width);
                animRectRange.height = (aniObj->configuration.typeOfAnimation.rectangleAnimation.endDestRect.height
                                                            - aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.height);

                currentAnimRect.x       = aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.x;
                currentAnimRect.y       = aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.y;
                currentAnimRect.width   = aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.width;
                currentAnimRect.height  = aniObj->configuration.typeOfAnimation.rectangleAnimation.startDestRect.height;

                /* Calculate the progression value with MAX_PROGRESS range and then multiple the progression value with the exact range for get each dimension */
                animationEasingEffect(aniObj, &aniObj->subAnimObj.rectangleAnimation.progress, MAX_PROGRESS, &aniObj->subAnimObj.rectangleAnimation.prevDistEffect);

                currDestX = ((aniObj->subAnimObj.rectangleAnimation.progress * animRectRange.x)/ (MAX_PROGRESS * SCALE_FACTOR));
                currDestY = ((aniObj->subAnimObj.rectangleAnimation.progress * animRectRange.y)/ (MAX_PROGRESS * SCALE_FACTOR));
                currDestWidth = ((aniObj->subAnimObj.rectangleAnimation.progress * animRectRange.width)/ (MAX_PROGRESS * SCALE_FACTOR));
                currDestHeight = ((aniObj->subAnimObj.rectangleAnimation.progress * animRectRange.height)/ (MAX_PROGRESS * SCALE_FACTOR));

                aniObjOutputRect->x = currentAnimRect.x + currDestX;
                aniObjOutputRect->y = currentAnimRect.y + currDestY;
                aniObjOutputRect->width = currentAnimRect.width + currDestWidth;
                aniObjOutputRect->height = currentAnimRect.height + currDestHeight;

                er_code = AXUtil_GetTransitionColor(
                aniObj->configuration.typeOfAnimation.rectangleAnimation.startColor,
                aniObj->configuration.typeOfAnimation.rectangleAnimation.endColor,
                MAX_PROGRESS,  /* colorRange Total distance to be travelled  */
                aniObj->subAnimObj.rectangleAnimation.progress/SCALE_FACTOR,  /*  % change in color for  MAX_PROGRESS range */
                &aniObj->subAnimObj.rectangleAnimation.curFillColor);
            }
       }

        AX_DEBUG_LEVEL_3(("axcore.c: RectangleAnimation::  tag[%d] counter[%d] maxRefCyc[%d] :: out_rect=>x[%d] y[%d] w[%d] h[%d] curFillColor[%ld]\n",
                                                aniObj->tag,
                                                aniObj->nCounter,
                                                aniObj->max_refresh_cycles,
                                                aniObjOutputRect->x,
                                                aniObjOutputRect->y,
                                                aniObjOutputRect->width,
                                                aniObjOutputRect->height,
                                                aniObj->subAnimObj.rectangleAnimation.curFillColor));
    }
    return er_code;
}

/*****************************************************************************************
 *  Function Name : FadeAnimation
 *  Description   : Does fade aniamtion wrt given animation object
 *  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj
 *  Changes       :
 *  Returns       : returns appropriate error code
 *****************************************************************************************/
static AX_ERROR_CODE FadeAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect)
{
    AX_ERROR_CODE       er_code = AX_BAD_PARAM;
    AX_INT32                alphaRange = 0;
	AX_UINT16				currentAlpha = 0;

    if(aniObj != NULL && aniObjOutputRect != NULL && aniObj->nCounter >= 0 && aniObj->nCounter < aniObj->max_refresh_cycles)
    {
        er_code = AX_OK;

		if(aniObj->nCounter == aniObj->max_refresh_cycles - 1)
        {
            aniObj->currentAlpha = aniObj->configuration.typeOfAnimation.fadeAnimation.endAlpha;
        }
        else
        {
			alphaRange = (aniObj->configuration.typeOfAnimation.fadeAnimation.endAlpha
                       - aniObj->configuration.typeOfAnimation.fadeAnimation.startAlpha);

			/* Calculate the progression value with MAX_PROGRESS range and then multiple the progression value with the exact range for get each dimension */
            animationEasingEffect(aniObj, &aniObj->subAnimObj.fadeAnimation.progress, MAX_PROGRESS, &aniObj->subAnimObj.fadeAnimation.prevDistEffect);
			currentAlpha =(AX_UINT16) ((aniObj->subAnimObj.fadeAnimation.progress * alphaRange)/ (MAX_PROGRESS * SCALE_FACTOR));

			aniObj->currentAlpha = (aniObj->configuration.typeOfAnimation.fadeAnimation.startAlpha + currentAlpha);
        }

        aniObjOutputRect->x       = aniObj->configuration.startAniX;
        aniObjOutputRect->y       = aniObj->configuration.startAniY;
        aniObjOutputRect->width   = aniObj->configuration.outputWidth;
        aniObjOutputRect->height  = aniObj->configuration.outputHeight;

       AX_DEBUG_LEVEL_2((" FadeAnimation tag[%d]   aniObj->nCounter[%d]  alpha[%d] \n", aniObj->tag, aniObj->nCounter, aniObj->currentAlpha));

    }

    return er_code;

 }


/*****************************************************************************************
*  Function Name : MoveAnimation
*  Description   : Does move aniamtion wrt given animation object
*  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj
*  Changes       :
*  Returns       : returns appropriate error code
*****************************************************************************************/
static AX_ERROR_CODE MoveAnimation ( _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect)
{
    AX_ERROR_CODE   er_code = AX_BAD_PARAM;



    AX_INT32 rangeX = 0, rangeY = 0;
	AX_INT32 distanceTravelledX = 0, distanceTravelledY = 0;

    if(aniObj != NULL && aniObjOutputRect != NULL)
    {
	    if(aniObj->nCounter >= 0 && aniObj->nCounter < aniObj->max_refresh_cycles)
	    {
            er_code = AX_OK;
			if(aniObj->nCounter == aniObj->max_refresh_cycles - 1)
            {
                aniObjOutputRect->x       = aniObj->configuration.typeOfAnimation.moveAnimation.endAniX;

                aniObjOutputRect->y       = aniObj->configuration.typeOfAnimation.moveAnimation.endAniY;
            }
            else
            {
                rangeX = (aniObj->configuration.typeOfAnimation.moveAnimation.endAniX - aniObj->configuration.startAniX);
				rangeY = (aniObj->configuration.typeOfAnimation.moveAnimation.endAniY - aniObj->configuration.startAniY);

				animationEasingEffect(aniObj, &aniObj->subAnimObj.moveAnimation.progress,
							MAX_PROGRESS, &aniObj->subAnimObj.moveAnimation.prevDistEffect);
				distanceTravelledX = ((aniObj->subAnimObj.moveAnimation.progress / SCALE_FACTOR) * rangeX)/ MAX_PROGRESS;
				distanceTravelledY = ((aniObj->subAnimObj.moveAnimation.progress / SCALE_FACTOR) * rangeY)/ MAX_PROGRESS;

				aniObjOutputRect->x       = aniObj->configuration.startAniX + distanceTravelledX;
                aniObjOutputRect->y       = aniObj->configuration.startAniY + distanceTravelledY;
            }

	        aniObjOutputRect->width   = aniObj->configuration.outputWidth;
	        aniObjOutputRect->height  = aniObj->configuration.outputHeight;
	    }
	       AX_DEBUG_LEVEL_3(("axcore.c: <<<<<<<<<move>>>>>>>>  tag[%d] counter[%d] max_refcyc[%d] off=>x[%d] y[%d]:: out_rect=>x[%d] y[%d] w[%d] h[%d] \n",
	                                            aniObj->tag,
	                                            aniObj->nCounter,
	                                            aniObj->max_refresh_cycles,
                                                distanceTravelledX,
                                                distanceTravelledY,
	                                            aniObjOutputRect->x,
	                                            aniObjOutputRect->y,
	                                            aniObjOutputRect->width,
	                                            aniObjOutputRect->height));



    }


    return er_code;
}



/*****************************************************************************************
*  Function Name : ZoomAnimation
*  Description   : Does zoom aniamtion wrt given animation object
*  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj
*  Changes       :
*  Returns       : returns appropriate error code
*****************************************************************************************/

static AX_ERROR_CODE ZoomAnimation ( _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect)
{

    AX_INT32           offsetX = 0;
    AX_INT32           offsetY =0;
    AX_INT32           offsetWidth = 0;
    AX_INT32           offsetHeight = 0;
    AX_INT32           currentOffsetX = 0;
    AX_INT32           currentOffsetY = 0;

    AX_ERROR_CODE       er_code = AX_BAD_PARAM;
    AX_INT32   zoomWidthRange = 0, zoomHeightRange = 0;

    if(aniObj != NULL && aniObjOutputRect != NULL)
    {
        if(aniObj->nCounter >= 0 && aniObj->nCounter < aniObj->max_refresh_cycles)
        {
            er_code  = AX_OK;

            zoomWidthRange = aniObj->configuration.typeOfAnimation.zoomAnimation.endAniWidth - aniObj->configuration.outputWidth;
            zoomHeightRange = aniObj->configuration.typeOfAnimation.zoomAnimation.endAniHeight  - aniObj->configuration.outputHeight;

            if(aniObj->nCounter == aniObj->max_refresh_cycles - 1)
            {
                offsetWidth = zoomWidthRange;
                offsetHeight = zoomHeightRange;
            }
            else
            {
                animationEasingEffect(aniObj, &aniObj->subAnimObj.zoomAnimation.progress, MAX_PROGRESS, &aniObj->subAnimObj.zoomAnimation.prevDistEffect);
                offsetWidth = ((aniObj->subAnimObj.zoomAnimation.progress / SCALE_FACTOR) * zoomWidthRange)/MAX_PROGRESS;
                offsetHeight = ((aniObj->subAnimObj.zoomAnimation.progress / SCALE_FACTOR) * zoomHeightRange)/MAX_PROGRESS;
            }


            /* BRB - Need to move this switch as seperate API */
            switch ( aniObj->configuration.typeOfAnimation.zoomAnimation.anchorPoint)
            {
                case AX_ZOOM_TOP_LEFT:
                {

                    offsetX = 0;
                    offsetY = 0;

                }
                break;

                case AX_ZOOM_TOP_RIGHT:
                {


                    offsetX = offsetWidth;
                    offsetY = 0;

                }
                break;

                case AX_ZOOM_BOTTOM_LEFT:
                {


                    offsetX = 0;
                    offsetY = offsetHeight;

                }
                break;

                case AX_ZOOM_BOTTOM_RIGHT:
                {

                    offsetX = offsetWidth;
                    offsetY = offsetHeight;

                }
                break;

                case AX_ZOOM_CENTER:
                {
                    currentOffsetX = offsetWidth / 2;
                    currentOffsetY = offsetHeight / 2;

                    /* To eliminate the shake effect in the animation */
                    AntiShakeFilter(aniObj, &currentOffsetX, &offsetWidth, aniObj->subAnimObj.zoomAnimation.previousOffsetWidth);
                    AntiShakeFilter(aniObj, &currentOffsetY, &offsetHeight, aniObj->subAnimObj.zoomAnimation.previousOffsetHeight);

                    offsetX = currentOffsetX;
                    offsetY = currentOffsetY;

                    aniObj->subAnimObj.zoomAnimation.previousOffsetWidth = offsetWidth;
                    aniObj->subAnimObj.zoomAnimation.previousOffsetHeight = offsetHeight;
                }
                break;

                default:
                    break;
            }
            aniObjOutputRect->x 	= aniObj->configuration.startAniX - offsetX;
            aniObjOutputRect->y 	= aniObj->configuration.startAniY - offsetY;
            aniObjOutputRect->width = aniObj->configuration.outputWidth + offsetWidth;
            aniObjOutputRect->height = aniObj->configuration.outputHeight + offsetHeight;
        }
        AX_DEBUG_LEVEL_3(("axcore.c: *****************zoom******************  tag[%d] counter[%d] off_x[%d] y[%d] outrect x[%d] y[%d] w[%d] h[%d] \n",
                                                aniObj->tag,
                                                aniObj->nCounter,
                                                offsetX,
                                                offsetY,
                                                aniObjOutputRect->x,
                                                aniObjOutputRect->y,
                                                aniObjOutputRect->width,
                                                aniObjOutputRect->height));

    }

    return er_code;
}
/* This filter is eliminates the shake effect in the center zoom animation.
 *  The shake happens if the number of frames are greater than the half of zoomWidth range and  zoomHeight range
 */
static AX_ERROR_CODE AntiShakeFilter( _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_INT32 *coordinate, _out_ AX_INT32 *length , _in_ AX_INT32 prevLength)
{
    AX_ERROR_CODE status = AX_BAD_PARAM;

    if((aniObj != NULL) && (coordinate != NULL) && (length != NULL))
    {
        status = AX_OK;
        /* To make sure the change in animation is linear from the center of the animated object */
        if(*length % 2 == 1)
        {
            if((*length - prevLength) > 1)
            {
                /* Do not modify the distance for the last frame,
                since Animagik has to show the last frame as per given target dimensions */
                if(aniObj->nCounter != (aniObj->max_refresh_cycles - 1))
                {
                    (*length)--;
                }
            }
            else
            {
                *coordinate = prevLength / 2;
                *length = prevLength;
            }
        }
    }
    return status;
}

/*****************************************************************************************
*  Function Name : SlideAnimation
*  Description   : Does slide aniamtion wrt given animation object
*  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj
*                  _out_ AX_RECT *aniObjOutputRect
*                  _out_ AX_RECT *aniObjInRect
*  Changes       :
*  Returns       : returns appropriate error code
*****************************************************************************************/
static AX_ERROR_CODE SlideAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect, _out_ AX_RECT *aniObjInRect )
{
    AX_ERROR_CODE	er_code = AX_BAD_PARAM;
    AX_INT32 slideRange = 0;
	AX_INT32 slideMovement = 0;


    if(aniObj != NULL && aniObjOutputRect != NULL && aniObjInRect != NULL)
    {
		if(aniObj->nCounter >= 0 && aniObj->nCounter < aniObj->max_refresh_cycles)
		{
		 	er_code = AX_OK;
		    switch (aniObj->configuration.typeOfAnimation.slideAnimation.slideDirection)
		    {
		        case AX_SLIDE_DIRECTION_UP:
		        case AX_SLIDE_DIRECTION_DOWN:
	                slideRange  = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight;
		        break;
		        case AX_SLIDE_DIRECTION_LEFT:
		        case AX_SLIDE_DIRECTION_RIGHT:
	                slideRange  = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth;
		       	break;
	            default:
					AX_DEBUG_LEVEL_1(("axcore.c: Slide Animation: Invalid slide direction \n"));
	            	break;
		    }

			/* Sometimes 1 pixel is lost when a floating value is converted to int. This is the fix to avoid this.
				We are avoiding the calculation for the last frame */
            if(aniObj->nCounter == aniObj->max_refresh_cycles - 1)
            {
				slideMovement = slideRange;
            }

			else
			{
				animationEasingEffect(aniObj, &aniObj->subAnimObj.slideAnimation.progress, MAX_PROGRESS, &aniObj->subAnimObj.slideAnimation.prevDistEffect);
			    slideMovement = ((aniObj->subAnimObj.slideAnimation.progress/SCALE_FACTOR)* slideRange)/MAX_PROGRESS;
			}

            switch (aniObj->configuration.typeOfAnimation.slideAnimation.slideAction)
            {
                case AX_SLIDE_IN_ACTION:
                {
                    switch (aniObj->configuration.typeOfAnimation.slideAnimation.slideDirection)
                    {
                        case AX_SLIDE_DIRECTION_UP:
                        {
                            aniObjInRect->x                 = aniObj->configuration.srcImage.inputRect.x;
                            aniObjInRect->width             = aniObj->configuration.srcImage.inputRect.width;
                            aniObjOutputRect->x             = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX;
                            aniObjOutputRect->width         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth;

                            aniObjInRect->y                 = aniObj->configuration.srcImage.inputRect.y;
                            aniObjOutputRect->y             = (aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY
                                                                + aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight)
                                                                - (slideMovement);

                            if ((slideMovement) <= aniObj->configuration.outputHeight)/* for slide effect */
		                    {
                                aniObjOutputRect->height    = slideMovement;
                                aniObjInRect->height        = (aniObj->configuration.srcImage.inputRect.height*(slideMovement))
		                                                        /aniObj->configuration.outputHeight;
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {
		                        aniObjOutputRect->height    = aniObj->configuration.outputHeight;
		                        aniObjInRect->height        = aniObj->configuration.srcImage.inputRect.height;
		                    }
		                }
		                break;

		                case AX_SLIDE_DIRECTION_DOWN:
		                {
		                    aniObjOutputRect->x             = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX;
		                    aniObjOutputRect->width         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth;
		                    aniObjInRect->x                 = aniObj->configuration.srcImage.inputRect.x;
		                    aniObjInRect->width             = aniObj->configuration.srcImage.inputRect.width;


                            if ((slideMovement) <= aniObj->configuration.outputHeight)/* for slide effect */
		                    {
		                        aniObjOutputRect->y         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY;
                                aniObjOutputRect->height    = slideMovement;
		                        aniObjInRect->height        = aniObjOutputRect->height*aniObj->configuration.srcImage.inputRect.height
		                                                        /aniObj->configuration.outputHeight;
		                        aniObjInRect->y             = aniObj->configuration.srcImage.inputRect.y + aniObj->configuration.srcImage.inputRect.height-aniObjInRect->height;
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {

		                        aniObjInRect->y             = aniObj->configuration.srcImage.inputRect.y;
		                        aniObjInRect->height        = aniObj->configuration.srcImage.inputRect.height;
		                        aniObjOutputRect->height    = aniObj->configuration.outputHeight;

                                aniObjOutputRect->y         = ((slideMovement)-aniObj->configuration.outputHeight)
		                                                        + aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY;
		                    }
		                }
		                break;

		                case AX_SLIDE_DIRECTION_LEFT:
		                {
		                    aniObjOutputRect->y         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY;
		                    aniObjOutputRect->height    = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight;
		                    aniObjInRect->y             = aniObj->configuration.srcImage.inputRect.y;
		                    aniObjInRect->height        = aniObj->configuration.srcImage.inputRect.height;
		                    aniObjInRect->x             = aniObj->configuration.srcImage.inputRect.x;
		                    aniObjOutputRect->x         = ((aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX
		                                                        + aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth)
                                                                - (slideMovement));

                            if ((slideMovement) <= aniObj->configuration.outputWidth)/* for slide effect */
		                    {
                                aniObjOutputRect->width = slideMovement;
                                aniObjInRect->width     = (aniObj->configuration.srcImage.inputRect.width*(slideMovement))/
		                                                    aniObj->configuration.outputWidth;
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {
		                        aniObjOutputRect->width = aniObj->configuration.outputWidth;
		                        aniObjInRect->width     = aniObj->configuration.srcImage.inputRect.width;
		                    }
		                }
		                break;

		                case AX_SLIDE_DIRECTION_RIGHT:
		                {
		                    aniObjOutputRect->y         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY;
		                    aniObjOutputRect->height    = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight;
		                    aniObjInRect->y             = aniObj->configuration.srcImage.inputRect.y;
		                    aniObjInRect->height        = aniObj->configuration.srcImage.inputRect.height;

                            if ((slideMovement) <= aniObj->configuration.outputWidth)/* for slide effect */
		                    {
		                        aniObjOutputRect->x     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX;
                                aniObjOutputRect->width = slideMovement;
		                        aniObjInRect->width     = aniObjOutputRect->width*aniObj->configuration.srcImage.inputRect.width
		                                                    /aniObj->configuration.outputWidth;

		                        aniObjInRect->x         = aniObj->configuration.srcImage.inputRect.x + aniObj->configuration.srcImage.inputRect.width-aniObjInRect->width;
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {
		                        aniObjInRect->x         = aniObj->configuration.srcImage.inputRect.x;
		                        aniObjInRect->width     = aniObj->configuration.srcImage.inputRect.width;
                                aniObjOutputRect->x     = ((slideMovement) -aniObj->configuration.outputWidth)
		                                                    + aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX;

		                        aniObjOutputRect->width = aniObj->configuration.outputWidth;
		                    }
		                }
		                    break;
		            }
		        }
		        break;

		        case AX_SLIDE_OUT_ACTION:
		        {
		            switch (aniObj->configuration.typeOfAnimation.slideAnimation.slideDirection)
		            {
		                case AX_SLIDE_DIRECTION_UP:
		                {
		                    aniObjOutputRect->x         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX;
		                    aniObjOutputRect->width     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth;

		                    aniObjInRect->x             = aniObj->configuration.srcImage.inputRect.x;
		                    aniObjInRect->width         = aniObj->configuration.srcImage.inputRect.width;

                            if ((aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight - (slideMovement))
		                        < (aniObj->configuration.outputHeight))/* for slide effect */
		                    {
		                        aniObjOutputRect->height    = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight
                                                                - (slideMovement);

		                        aniObjInRect->height        = aniObjOutputRect->height*aniObj->configuration.srcImage.inputRect.height
		                                                        / aniObj->configuration.outputHeight;

		                        aniObjInRect->y             = aniObj->configuration.srcImage.inputRect.y + aniObj->configuration.srcImage.inputRect.height - aniObjInRect->height;
		                        aniObjOutputRect->y         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY;
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {
		                        aniObjOutputRect->height    = aniObj->configuration.outputHeight;
		                        aniObjInRect->height        = aniObj->configuration.srcImage.inputRect.height;
		                        aniObjInRect->y             = aniObj->configuration.srcImage.inputRect.y;
		                        aniObjOutputRect->y         = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY
		                                                        + aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight
                                                                - aniObj->configuration.outputHeight - (slideMovement);
		                    }
		                }
		                break;

		                case AX_SLIDE_DIRECTION_DOWN:
		                {
		                    aniObjOutputRect->x     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX;
		                    aniObjOutputRect->width = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth;

		                    aniObjInRect->x         = aniObj->configuration.srcImage.inputRect.x;
		                    aniObjInRect->width     = aniObj->configuration.srcImage.inputRect.width;

		                    aniObjInRect->y         = aniObj->configuration.srcImage.inputRect.y;
                            aniObjOutputRect->y     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY + (slideMovement);

                            if ((aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight - (slideMovement))
		                        < (aniObj->configuration.outputHeight))/* for slide effect */
		                    {
		                        AX_INT32 tempOffset             = aniObj->configuration.outputHeight
                                                                - (aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight - (slideMovement));

		                        aniObjInRect->height        = (AX_INT16)(aniObj->configuration.srcImage.inputRect.height
		                                                        - ((tempOffset* aniObj->configuration.srcImage.inputRect.height)/aniObj->configuration.outputHeight));

                                aniObjOutputRect->height    = (aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight - (slideMovement));
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {
		                        aniObjOutputRect->height    = aniObj->configuration.outputHeight;
		                        aniObjInRect->height        = aniObj->configuration.srcImage.inputRect.height;
		                    }
		                }
		                break;

		                case AX_SLIDE_DIRECTION_LEFT:
		                {
		                    aniObjOutputRect->y = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY;
		                    aniObjOutputRect->height = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight;

		                    aniObjInRect->y = aniObj->configuration.srcImage.inputRect.y;
		                    aniObjInRect->height = aniObj->configuration.srcImage.inputRect.height;

                            if ((aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth - (slideMovement))
		                        < (aniObj->configuration.outputWidth))/* for slide effect */
		                    {
                                aniObjOutputRect->width = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth - (slideMovement);
		                        aniObjInRect->width     = aniObjOutputRect->width*aniObj->configuration.srcImage.inputRect.width
		                                                    / aniObj->configuration.outputWidth;

		                        aniObjInRect->x         = aniObj->configuration.srcImage.inputRect.x + aniObj->configuration.srcImage.inputRect.width - aniObjInRect->width;
		                        aniObjOutputRect->x     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX;
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {

		                        aniObjOutputRect->width = aniObj->configuration.outputWidth;
		                        aniObjInRect->width     = aniObj->configuration.srcImage.inputRect.width;
		                        aniObjInRect->x         = aniObj->configuration.srcImage.inputRect.x;
		                        aniObjOutputRect->x     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX
		                                                    + aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth
                                                            - aniObj->configuration.outputWidth - (slideMovement);
		                    }
		                }
		                break;

		                case AX_SLIDE_DIRECTION_RIGHT:
		                {
		                    aniObjOutputRect->y     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectY;
		                    aniObjOutputRect->height= aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectHeight;

		                    aniObjInRect->y         = aniObj->configuration.srcImage.inputRect.y;
		                    aniObjInRect->height    = aniObj->configuration.srcImage.inputRect.height;

		                    aniObjInRect->x         = aniObj->configuration.srcImage.inputRect.x;
                            aniObjOutputRect->x     = aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectX + (slideMovement);

                            if ((aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth- (slideMovement))
		                        < (aniObj->configuration.outputWidth))/* for slide effect */
		                    {
		                        AX_INT32 tempOffset         = aniObj->configuration.outputWidth
                                                            - (aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth- (slideMovement));

		                        aniObjInRect->width     = (AX_INT16)(aniObj->configuration.srcImage.inputRect.width
		                                                    - ((tempOffset* aniObj->configuration.srcImage.inputRect.width)/aniObj->configuration.outputWidth));

                                aniObjOutputRect->width = (aniObj->configuration.typeOfAnimation.slideAnimation.viewportRectWidth - (slideMovement));
		                    }
		                    else/* for move effect in a bigger viewport */
		                    {
		                        aniObjOutputRect->width = aniObj->configuration.outputWidth;
		                        aniObjInRect->width     = aniObj->configuration.srcImage.inputRect.width;
		                    }
		                }
		                break;
		            }
		        }
		        break;
		 	}

		}
        AX_DEBUG_LEVEL_3(("axcore.c: *****************slide******************  tag[%d] counter[%d] InRect x[%d] y[%d] w[%d] h[%d], outrect x[%d] y[%d] w[%d] h[%d] \n",
                                                aniObj->tag,
                                                aniObj->nCounter,
                                                aniObjInRect->x,
                                                aniObjInRect->y,
                                                aniObjInRect->width,
                                                aniObjInRect->height,
                                                aniObjOutputRect->x,
                                                aniObjOutputRect->y,
                                                aniObjOutputRect->width,
                                                aniObjOutputRect->height));

    }
    return er_code;
}


/*****************************************************************************************
*  Function Name : WindowAnimation
*  Description   : Window animation provides flexibility to the application to produce a variety
* 				  of animation effects like wipe, pan, shrink, stretch , zoom etc.,
*  Parameters    :    _in_  AX_ANIMATION_INT_CFG *aniObj
*                     _out_ AX_RECT *aniObjOutputRect
*                     _out_ AX_RECT *aniObjInRect
*  Returns       : returns appropriate error code
*****************************************************************************************/

static AX_ERROR_CODE WindowAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_  AX_RECT *aniObjOutputRect, _out_ AX_RECT *aniObjInRect )
{
    AX_ERROR_CODE       er_code = AX_BAD_PARAM;
    AX_RECT             windowSrcRectRange = {0}, windowDestRectRange = {0};
	AX_INT32 currSourceX = 0, currSourceY = 0, currSourceWidth = 0, currSourceHeight = 0;
	AX_INT32 currDestX = 0, currDestY = 0, currDestWidth = 0, currDestHeight = 0;

    if(aniObj != NULL && aniObjOutputRect != NULL && aniObjInRect != NULL)
    {
      	if(aniObj->nCounter >= 0 && aniObj->nCounter < aniObj->max_refresh_cycles)
     	{
            er_code = AX_OK;
			if(aniObj->nCounter == aniObj->max_refresh_cycles - 1)
			{
				AX_RECT             windowDestEndRect = {0};
				AX_RECT             windowSrcEndRect = {0};
				windowDestEndRect = aniObj->configuration.typeOfAnimation.windowAnimation.endDestWindow;
				windowSrcEndRect = aniObj->configuration.typeOfAnimation.windowAnimation.endSourceWindow;

				aniObjInRect->x         =  windowSrcEndRect.x ;
				aniObjInRect->y         =  windowSrcEndRect.y ;
				aniObjInRect->width     =  windowSrcEndRect.width ;
				aniObjInRect->height    =  windowSrcEndRect.height ;
				aniObjOutputRect->x     =  windowDestEndRect.x ;
				aniObjOutputRect->y     =  windowDestEndRect.y ;
				aniObjOutputRect->width =  windowDestEndRect.width ;
				aniObjOutputRect->height =  windowDestEndRect.height;
			}
			else
            {
                er_code = updateWindowAnimationRanges (aniObj, &windowSrcRectRange, &windowDestRectRange );
             if(er_code == AX_OK)
                {
                    /* Update the offset values of the source and destination rectangles for the current frame */
					AX_RECT             windowSrcStartRect = {0};
					AX_RECT             windowDestStartRect = {0};
					windowSrcStartRect  = aniObj->configuration.typeOfAnimation.windowAnimation.startSourceWindow;
					windowDestStartRect = aniObj->configuration.typeOfAnimation.windowAnimation.startDestWindow;
					animationEasingEffect(aniObj, &aniObj->subAnimObj.windowAnimation.progress, MAX_PROGRESS, &aniObj->subAnimObj.windowAnimation.prevDistEffect);
					currSourceX = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowSrcRectRange.x)/MAX_PROGRESS;
					currSourceY = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowSrcRectRange.y)/MAX_PROGRESS;
					currSourceWidth = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowSrcRectRange.width)/MAX_PROGRESS;
					currSourceHeight = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowSrcRectRange.height)/MAX_PROGRESS;


					currDestX = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowDestRectRange.x)/MAX_PROGRESS;
					currDestY = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowDestRectRange.y)/MAX_PROGRESS;
					currDestWidth = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowDestRectRange.width)/MAX_PROGRESS;
					currDestHeight = ((aniObj->subAnimObj.windowAnimation.progress / SCALE_FACTOR) * windowDestRectRange.height)/MAX_PROGRESS;
                    /* **************************************************************************** */

					aniObjInRect->x         =  windowSrcStartRect.x + currSourceX;
					aniObjInRect->y         =  windowSrcStartRect.y + currSourceY;
					aniObjInRect->width     =  windowSrcStartRect.width + currSourceWidth;
					aniObjInRect->height    =  windowSrcStartRect.height + currSourceHeight;
					aniObjOutputRect->x     =  windowDestStartRect.x + currDestX;
					aniObjOutputRect->y     =  windowDestStartRect.y + currDestY;
					aniObjOutputRect->width =  windowDestStartRect.width + currDestWidth;
					aniObjOutputRect->height =  windowDestStartRect.height + currDestHeight;
                }
            }
     	}
        AX_DEBUG_LEVEL_3(("axcore.c: *****************Window******************  tag[%d] counter[%d] InRect x[%d] y[%d] w[%d] h[%d], outrect x[%d] y[%d] w[%d] h[%d] \n",
                                                aniObj->tag,
                                                aniObj->nCounter,
                                                aniObjInRect->x,
                                                aniObjInRect->y,
                                                aniObjInRect->width,
                                                aniObjInRect->height,
                                                aniObjOutputRect->x,
                                                aniObjOutputRect->y,
                                                aniObjOutputRect->width,
                                                aniObjOutputRect->height));


   }
   return er_code;
}



/*****************************************************************************************
*  Function Name : updateWindowAnimationRanges
*  Description   : Updates The maximun range of displacement in x, y , width, height.
*  Parameters    :     _in_  AX_ANIMATION_INT_CFG *aniObj
*                      _out_ AX_RECT *windowSrcRectRange
*                      _out_ AX_RECT *windowDestRectRange
*  Returns       : returns appropriate error code AX_BAD_PARAM/AX_OK
*****************************************************************************************/

static AX_ERROR_CODE updateWindowAnimationRanges ( _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *windowSrcRectRange, _out_ AX_RECT *windowDestRectRange )
{
    AX_ERROR_CODE  status = AX_BAD_PARAM;

    if(aniObj != 0 && windowSrcRectRange != NULL && windowDestRectRange != NULL)
    {
    	status = AX_OK;
        /* Claculating x, y , width, and height ranges(displacement) of the source rectangle */
        windowSrcRectRange->x = (aniObj->configuration.typeOfAnimation.windowAnimation.endSourceWindow.x
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startSourceWindow.x);

        windowSrcRectRange->y = (aniObj->configuration.typeOfAnimation.windowAnimation.endSourceWindow.y
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startSourceWindow.y);

        windowSrcRectRange->width = (aniObj->configuration.typeOfAnimation.windowAnimation.endSourceWindow.width
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startSourceWindow.width);

        windowSrcRectRange->height = (aniObj->configuration.typeOfAnimation.windowAnimation.endSourceWindow.height
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startSourceWindow.height);

        /* ********************************************************************* */

        /* Claculating x, y , width, and height ranges(displacement) of the destination rectangle */
        windowDestRectRange->x = (aniObj->configuration.typeOfAnimation.windowAnimation.endDestWindow.x
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startDestWindow.x);

        windowDestRectRange->y = (aniObj->configuration.typeOfAnimation.windowAnimation.endDestWindow.y
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startDestWindow.y);

        windowDestRectRange->width = (aniObj->configuration.typeOfAnimation.windowAnimation.endDestWindow.width
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startDestWindow.width);

        windowDestRectRange->height = (aniObj->configuration.typeOfAnimation.windowAnimation.endDestWindow.height
                            - aniObj->configuration.typeOfAnimation.windowAnimation.startDestWindow.height);

        /* ********************************************************************** */

    }

    return status;

}

/*****************************************************************************************
 *  Function Name : MultiFrameAnimation
 *  Description   : Does frame aniamtion wrt given animation object
 *  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj
 *  Changes       :
 *  Returns       : returns appropriate error code
 *****************************************************************************************/
static AX_ERROR_CODE MultiFrameAnimation (_in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *aniObjOutputRect, _out_ AX_IMAGE_STRUCT *currentSrc)
{
    AX_INT8            signval = 1;
    AX_ERROR_CODE   er_code = AX_BAD_PARAM;
    AX_UINT16 currentFrameIndex = 0;

    if(aniObj != NULL && aniObjOutputRect != NULL && currentSrc != NULL)
    {
        AX_DEBUG_LEVEL_2((" MultiFrameAnimation tag[%d]   aniObj->nCounter[%d]  \n", aniObj->tag, aniObj->nCounter));
        /* Do next frame index calc, till max_refresh_cycle_count goes to zero*/
        if (aniObj->nCounter >= 0 && aniObj->nCounter < aniObj->max_refresh_cycles)
        {
            er_code = AX_OK;
            /* Calculate the next frame value wrt current refresh_cycle counter => to meet the duration specified */
            currentFrameIndex = (AX_UINT16)(signval*((aniObj->nCounter * aniObj->configuration.typeOfAnimation.frameAnimation.noOfSrcFrames-1)/(aniObj->max_refresh_cycles - 1)));
	        *currentSrc = aniObj->configuration.typeOfAnimation.frameAnimation.srcFrameCfgList[currentFrameIndex].srcImage;


             AX_DEBUG_LEVEL_3(("MultiFrameAnimation currentFrameIndex[%d] nCounter[%d]  noOfSrcFrames[%d] \n",
                              currentFrameIndex,
                              aniObj->nCounter,
                              aniObj->configuration.typeOfAnimation.frameAnimation.noOfSrcFrames));
            if(currentFrameIndex < aniObj->configuration.typeOfAnimation.frameAnimation.noOfSrcFrames)
            {
                aniObjOutputRect->x        = aniObj->configuration.startAniX;
                aniObjOutputRect->y        =   aniObj->configuration.startAniY;
                aniObjOutputRect->width    = aniObj->configuration.outputWidth;
                aniObjOutputRect->height   = aniObj->configuration.outputHeight;

                 AX_DEBUG_LEVEL_2(("MultiFrameAnimation currentFrameIndex[%d] \n", currentFrameIndex));

            }
            else
            {
                AX_DEBUG_LEVEL_2(("MultiFrameAnimation max_frame_index exceeded[%d]", currentFrameIndex));
            }
       	}
    }
    return er_code;
 }

/*****************************************************************************************
 *  Function Name : ComputeCurrentAnimationAtrribs
 *  Description   : Computes current frame attribs wrt given animation object
 *  Parameters    : _in_out_ AX_ANIMATION_INT_CFG *curAniCfg
 *  Changes       :
 *  Returns       : returns appropriate error code
 *****************************************************************************************/
 AX_ERROR_CODE AXComputeCurrentAnimationAtrribs( AX_CLIENT_ID clientId, _in_out_ AX_ANIMATION_INT_CFG  *curAniCfg)
{
    AX_ERROR_CODE er_code = AX_OK;
    AX_INT32         x = 0;
    AX_INT32         y = 0;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(er_code != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("AXComputeCurrentAnimationAtrribs: status - [%X] clientId [%d] is not valid \n", er_code, clientId));
        return er_code;
    }
    curAniCfg->currentSrc = curAniCfg->configuration.srcImage;

     AX_DEBUG_LEVEL_0(("axcore.c: AXComputeCurrentAnimationAtrribs clientId[%d] tag[%d] counter[%d] aniType[0x%x] \n inrect x[%d] y[%d] w[%d] h[%d] \n outrect x[%d] y[%d] w[%d] h[%d] \n",
                                           clientId,
                                           curAniCfg->tag,
                                           curAniCfg->nCounter,
                                           curAniCfg->configuration.animationType,
                                           curAniCfg->configuration.srcImage.inputRect.x,
                                           curAniCfg->configuration.srcImage.inputRect.y,
                                           curAniCfg->configuration.srcImage.inputRect.width,
                                           curAniCfg->configuration.srcImage.inputRect.height,
                                           curAniCfg->currentOutRect.x,
                                           curAniCfg->currentOutRect.y,
                                           curAniCfg->currentOutRect.width,
                                           curAniCfg->currentOutRect.height));

    curAniCfg->currentClipRect = axClientContext->axClient.animBuffer.inputRect;  /* Destination buffer area */
    AX_DEBUG_LEVEL_0(("axcore.c: AXComputeCurrentAnimationAtrribs clientId[%d] cliprect/DestinationBufferRect x[%d] y[%d] w[%d] h[%d] \n",
                                                   clientId,
                                                   curAniCfg->currentClipRect.x,
                                                   curAniCfg->currentClipRect.y,
                                                   curAniCfg->currentClipRect.width,
                                                   curAniCfg->currentClipRect.height));

    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_CLIP)
    {
        er_code |= ClipAnimation (clientId, curAniCfg, &(curAniCfg->currentClipRect) );
    }
    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_FADE)
    {
        er_code |= FadeAnimation (curAniCfg, &(curAniCfg->currentOutRect));
    }

    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_MULTIFRAME)
    {
        er_code |= MultiFrameAnimation (curAniCfg, &(curAniCfg->currentOutRect), &(curAniCfg->currentSrc));
    }

    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_MOVE)
    {
       er_code |= MoveAnimation (curAniCfg, &(curAniCfg->currentOutRect));
       x = curAniCfg->currentOutRect.x;
       y = curAniCfg->currentOutRect.y;
    }

    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_ZOOM)
    {
        er_code |= ZoomAnimation (curAniCfg, &(curAniCfg->currentOutRect));
        /* On mixing ZOOM with MOVE, MOVE animation's x & y co-ordinates will overide zoom animations x & y(Zoom Anchor points are not considred)  */
        if((curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_MOVE) == AX_ANIMATION_TYPE_MOVE )
        {
            curAniCfg->currentOutRect.x = x;
            curAniCfg->currentOutRect.y = y;
        }

    }

    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_SLIDE)
    {
        /* assign the current input rect */
        er_code |= SlideAnimation (curAniCfg, &(curAniCfg->currentOutRect), &(curAniCfg->currentSrc.inputRect));
    }
    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_RECTANGLE)
    {
        er_code |= RectangleAnimation(curAniCfg, &(curAniCfg->currentOutRect));

    }
    if(curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_WINDOW)
    {
            er_code |= WindowAnimation (curAniCfg, &(curAniCfg->currentOutRect), &(curAniCfg->currentSrc.inputRect));

    }
	curAniCfg->previousAcceleratiomType = curAniCfg->currentAcceleratiomType;
    return er_code;
}

/*****************************************************************************************
 *  Function Name : AXCore_ComputeNextFrames
 *  Description   : Computes next frame attribs for active animations and
 *                  clears the previous dirty rect and updates the new dirty rect area
 *  Parameters    : _in_out_ AX_ANIMATION_INT_CFG *curAniCfg
 *  Changes       :
 *  Returns       : returns appropriate error code
 *****************************************************************************************/
AX_ERROR_CODE AXCore_ComputeNextFrames(_in_ AX_CLIENT_ID clientId)
{
    AX_ERROR_CODE er_code = AX_OK;
    AX_ANIMATION_OBJECT *aniObj;
    AX_ANIMATION_INT_CFG  *curAniCfg=NULL;
    AX_GROUP_ANI_NODE_STRUCT *temp = NULL, *next = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL, *nextGrpNode = NULL;
    AX_RECT tempRect = {0};
    AX_BOOL renderFrame = AX_TRUE;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(er_code != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("axcore.c:AXCore_ComputeNextFrames: status - [%X] clientId [%d] is not valid \n", er_code, clientId));
        return er_code;
    }
    aniObj = axClientContext->ax_cfg.aniObj;
    /* Clear the previous dirty area */
    AXSys_ClearDirtyRect(clientId);
    tempGrpNode = axClientContext->ax_cfg.grpHeadNode;
    while (tempGrpNode != NULL)
    {
        nextGrpNode = tempGrpNode->grpNextNode;
        if ((tempGrpNode->grpState == AX_USED) && (tempGrpNode->grpAnimationState != AX_GROUP_DESTROYED))
        {
            temp = tempGrpNode->animationHeadNode;
            while (temp != NULL)
            {
                next = temp->nextAnimationNode;
                curAniCfg = &(aniObj[temp->aniTag].orgObj);
                if( (isRenderingRequired(clientId, curAniCfg, &renderFrame) == AX_OK) && (renderFrame == AX_TRUE) )
                {
                    if(IS_ANIMATION_RUNNING(curAniCfg) && curAniCfg->delayCounter)
                    {
                        temp = next;
                        continue;
                    }
                    AX_DEBUG_LEVEL_2(("AXCore_ComputeNextFrames :: clientId[%d] slot [%d] animType: %d\n", clientId, temp->aniTag, curAniCfg->configuration.animationType));
                    curAniCfg->previousOutRect = curAniCfg->currentOutRect;
                    er_code = AXComputeCurrentAnimationAtrribs(clientId, curAniCfg);

                    AX_DEBUG_LEVEL_0(("axcore.c: AXCore_ComputeNextFrames clientId[%d] tag[%d] counter[%d] aniType[0x%x] \n inrect x[%d] y[%d] w[%d] h[%d] \n outrect x[%d] y[%d] w[%d] h[%d] \n",
                                                   clientId,
                                                   curAniCfg->tag,
                                                   curAniCfg->nCounter,
                                                   curAniCfg->configuration.animationType,
                                                   curAniCfg->currentSrc.inputRect.x,
                                                   curAniCfg->currentSrc.inputRect.y,
                                                   curAniCfg->currentSrc.inputRect.width,
                                                   curAniCfg->currentSrc.inputRect.height,
                                                   curAniCfg->currentOutRect.x,
                                                   curAniCfg->currentOutRect.y,
                                                   curAniCfg->currentOutRect.width,
                                                   curAniCfg->currentOutRect.height));

                    AX_DEBUG_LEVEL_0(("axcore.c: AXCore_ComputeNextFrames clientId[%d] clipRect x[%d] y[%d] w[%d] h[%d] \n",
                                               clientId,
                                               curAniCfg->currentClipRect.x,
                                               curAniCfg->currentClipRect.y,
                                               curAniCfg->currentClipRect.width,
                                               curAniCfg->currentClipRect.height));

                    AXSys_UpdateDirtyRect (clientId, &(curAniCfg->currentOutRect));
                    er_code = updateAnimationCounter(curAniCfg);
                }
                temp = next;
            }
        }
        tempGrpNode = nextGrpNode;
        if (nextGrpNode != NULL)
        {
            nextGrpNode = nextGrpNode->grpNextNode;
        }
    }
    tempRect = axClientContext->ax_cfg.dirtyRect;
    /* BRB-772- ULive00480513-Need to clear the animation dirty rectangle on every refresh cycle.
     * Update the current dirty rect with previous dirty rect to refresh the previous dirty area,
     * which would get cleared on following render call
     */
    AXSys_UpdateDirtyRect (clientId, &axClientContext->ax_cfg.prevDirtyRect);
    axClientContext->ax_cfg.prevDirtyRect = tempRect;
    return er_code;
}

/*****************************************************************************************
*  Function Name : AXCore_DoAnimation
*  Description   : Renders active animations which got computed by AXCore_ComputeNextFrames() and
*                   removes/frees the animation and animation group which are in occupied slot with AX_OBNJECT/GROUP_DESTROYED state
*  Parameters    :
*  Changes       :
*  Returns       : returns appropriate error code
*****************************************************************************************/
AX_ERROR_CODE AXCore_DoAnimation(_in_ AX_CLIENT_ID clientId)
{
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_ERROR_CODE er_code = AX_ERROR;
    AX_ANIMATION_OBJECT *aniObj;
    AX_ANIMATION_INT_CFG  *curAniCfg=NULL;
    AX_GROUP_ANI_NODE_STRUCT *temp = NULL, *next = NULL;
    AX_GROUP_STRUCT *tempGrpNode = NULL, *nextGrpNode = NULL;
    AX_BOOL renderFrame = AX_FALSE;
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(er_code != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("axcore.c:AXCore_DoAnimation: status - [%X] clientId [%d] is not valid \n", er_code, clientId));
        return er_code;
    }
    aniObj = axClientContext->ax_cfg.aniObj;
    tempGrpNode = axClientContext->ax_cfg.grpHeadNode;
    /*In non shared surface model, Clear all previous frames with unioned previous dirty rectangle*/
    clearDirtyAnimationPlane(clientId);
    while (tempGrpNode != NULL)
    {
        nextGrpNode = tempGrpNode->grpNextNode;
        if ((tempGrpNode->grpState == AX_USED) && (tempGrpNode->grpAnimationState != AX_GROUP_DESTROYED))
        {
            temp = tempGrpNode->animationHeadNode;
            while (temp != NULL)
            {
                next = temp->nextAnimationNode;
                curAniCfg = &(aniObj[temp->aniTag].orgObj);
                next = temp->nextAnimationNode;
                curAniCfg = &(aniObj[temp->aniTag].orgObj);
                /*in Shared suface mode, Clears the previous frame of the individival animation */
                er_code = clearPreviousFrameArea(clientId, curAniCfg);
                if( (isRenderingRequired(clientId, curAniCfg, &renderFrame) == AX_OK) && (renderFrame == AX_TRUE) )
                {
                    if(IS_ANIMATION_RUNNING(curAniCfg) && curAniCfg->delayCounter)
                    {
                        if(curAniCfg->animationState != AX_OBJECT_PAUSED)
                        {
                            curAniCfg->delayCounter--;
                        }
                        temp = next;
                        continue;
                    }
                    /* reset axBlitStructArray to zero */
                    memset((void *) &axBlitStructArray, 0, sizeof(axBlitStructArray));
                    AX_DEBUG_LEVEL_3(("AXCore_DoAnimation :: clientId[%d] slot [%d] animType: %d\n", clientId, temp->aniTag, curAniCfg->configuration.animationType));
                    if(aniObj[temp->aniTag].orgObj.isHidden == AX_FALSE)
                    {
                        renderAnimationFrame(clientId, temp->aniTag);
                    	/*Check whether anim bounds exist or not */
                        if(curAniCfg->isOutOfBoundRegistered == AX_TRUE)
						{
                            AX_BOOL isAnimationInsideBoundary;
                            isAnimationInsideBoundary = AXUtil_AreRectanglesIntersecting(curAniCfg->currentOutRect, curAniCfg->animationBoundary);
                            if((isAnimationInsideBoundary == AX_FALSE) && (curAniCfg->isAnimationInsideBoundOnPrevFrame == AX_TRUE))/* OOB will be sent when the animations moves out of the bounds, not if the animation is outside the bounds*/
                            {
                                AX_DEBUG_LEVEL_0((" AX_OBJECT_OUT_OF_BOUND clientId[%d] tag[%d]\n", clientId, curAniCfg->tag));
                                if (axClientContext->ax_cfg.pfAnimationStatusUpdate != NULL)
                                {
                                    (axClientContext->ax_cfg.pfAnimationStatusUpdate)(clientId, curAniCfg->tag, AX_OBJECT_OUT_OF_BOUND, AX_TRUE);
                                }            
                            }
                            curAniCfg->isAnimationInsideBoundOnPrevFrame = isAnimationInsideBoundary;
                        }                    
                     }
                    if (IS_ANIMATION_COMPLETED(curAniCfg))
                    {
                        curAniCfg->isUserStopped = AX_FALSE;
                        AX_DEBUG_LEVEL_2((" ANIMATION_STOPPED but frame retained clientId[%d] tag[%d]\n", clientId, curAniCfg->tag));
                        /* notify the client only once, even on retain frame case */
                        if (curAniCfg->animationState != AX_OBJECT_STOPPED)
                        {
                            AX_DEBUG_LEVEL_0((" ANIMATION_STOPPED clientId[%d] tag[%d]\n", clientId, curAniCfg->tag));
                            curAniCfg->animationState = AX_OBJECT_STOPPED;
                            if (axClientContext->ax_cfg.pfAnimationStatusUpdate != NULL)
                            {
                                (axClientContext->ax_cfg.pfAnimationStatusUpdate)(clientId, curAniCfg->tag, AX_OBJECT_STOPPED, AX_TRUE);
                            }
                        }
                     }
					
                }
                else if(IS_ANIMATION_DESTROYED(curAniCfg))
                {
                    if (curAniCfg->groupId != AX_GROUP_INVALID_GROUP_ID)
                    {
                        er_code = AXGroup_DeleteAnimation (clientId, aniObj[temp->aniTag].orgObj.groupId, temp->aniTag);
                    }
                }
                temp = next;
            }
        }
        else if ((tempGrpNode->grpAnimationState == AX_GROUP_DESTROYED)
                && (tempGrpNode->grpState == AX_USED))
        {
            /*Call Appropriate API.*/
            er_code= AXGroup_Delete (clientId, tempGrpNode->grpID);
        }
        tempGrpNode = nextGrpNode;
        if (nextGrpNode != NULL)
        {
            nextGrpNode = nextGrpNode->grpNextNode;
        }
    }
    return er_code;
}

/*****************************************************************************************
*  Function Name : AxCore_RenderLastFrameToAppBuffer
*  Description   : Caculates and renders the last frame of animation object to retain(application) buffer
*  Parameters    : _in_ AX_ANIMATION_INT_CFG *aniObj
*  Changes       :
*  Returns       : returns appropriate error code
*****************************************************************************************/
AX_ERROR_CODE AxCore_RenderLastFrameToAppBuffer (_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_INT_CFG *aniObj,  _in_out_ AX_IMAGE_STRUCT *cacheImage)
{
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_ERROR_CODE er_code = AX_ERROR;

    AX_DEBUG_LEVEL_0(("AxCore_RenderLastFrameToAppBuffer :: entry bitmap[0x%x]\n ", cacheImage->bitmap));
    /* check whether appBuffer is set */
    if ((aniObj != NULL) && (cacheImage->bitmap != NULL))
    {
        AX_BOOL IsClippedAreaVisible = AX_FALSE;
        /* assign the last counter value, to get the last frame */
        aniObj->nCounter = aniObj->max_refresh_cycles - 1;

        AX_DEBUG_LEVEL_0(("AxCore_RenderLastFrameToAppBuffer :: aniTag [%d] animType: %d\n", aniObj->tag, aniObj->configuration.animationType));

        AXComputeCurrentAnimationAtrribs(clientId, aniObj);
        AX_DEBUG_LEVEL_0(("axcore.c: AxCore_RenderLastFrameToAppBuffer clientId[%d] tag[%d] counter[%d] aniType[0x%x] \n inrect x[%d] y[%d] w[%d] h[%d] \n outrect x[%d] y[%d] w[%d] h[%d] \n",
                                                   clientId, aniObj->tag,
                                                   aniObj->nCounter,
                                                   aniObj->configuration.animationType,
                                                   aniObj->currentSrc.inputRect.x,
                                                   aniObj->currentSrc.inputRect.y,
                                                   aniObj->currentSrc.inputRect.width,
                                                   aniObj->currentSrc.inputRect.height,
                                                   aniObj->currentOutRect.x,
                                                   aniObj->currentOutRect.y,
                                                   aniObj->currentOutRect.width,
                                                   aniObj->currentOutRect.height));
        axBlitStructArray.srcArea1          = aniObj->currentSrc;
        /*axBlitStructArray.srcArea2        = NULL;*/
        axBlitStructArray.dstArea           = *cacheImage;
        axBlitStructArray.clipRect.x        = 0;
        axBlitStructArray.clipRect.y        = 0;
        axBlitStructArray.clipRect.width    = cacheImage->bitmapWidth;
        axBlitStructArray.clipRect.height   = cacheImage->bitmapHeight;
        axBlitStructArray.outputRect.x      = aniObj->currentOutRect.x;
        axBlitStructArray.outputRect.y      = aniObj->currentOutRect.y;
        axBlitStructArray.outputRect.width  = aniObj->currentOutRect.width;
        axBlitStructArray.outputRect.height = aniObj->currentOutRect.height;
        axBlitStructArray.blendMode         = AX_BLEND_MODE_SRC_OVER;
        axBlitStructArray.blitMode          = AX_BLIT_MODE_RESIZE_BLEND_AREA;
        axBlitStructArray.globalAlpha       = aniObj->currentAlpha;
        er_code = applyClipOnSourceAndDestination(aniObj->currentClipRect , &(axBlitStructArray.srcArea1.inputRect), &(axBlitStructArray.outputRect), &IsClippedAreaVisible);
        if((er_code == AX_OK) && (IsClippedAreaVisible == AX_TRUE))
        {
            er_code = AXHost_RenderImageList(axBlitStructArray, 1);
        }
        else
        {
            AX_DEBUG_LEVEL_0(("axcore.c: AxCore_RenderLastFrameToAppBuffer(): No need to proceed further, since either source or destination area is not valid after applying clip"));
        }
        AX_DEBUG_LEVEL_2(("RenderLastFrame funptr alpha[%d] er_code[%d] \n", axBlitStructArray.globalAlpha, er_code));
        if(er_code!=AX_OK)
        {
            AX_DEBUG_LEVEL_2(("axcore.c:  clientId[%d], tag[%d] counter[%d] aniType[0x%x] inrect x[%d] y[%d] w[%d] h[%d] outrect x[%d] y[%d] w[%d] h[%d] \n",
                                        clientId, aniObj->tag,
                                        aniObj->nCounter,
                                        aniObj->configuration.animationType,
                                        axBlitStructArray.srcArea1.inputRect.x,
                                        axBlitStructArray.srcArea1.inputRect.y,
                                        axBlitStructArray.srcArea1.inputRect.width,
                                        axBlitStructArray.srcArea1.inputRect.height,
                                        axBlitStructArray.outputRect.x,
                                        axBlitStructArray.outputRect.y,
                                        axBlitStructArray.outputRect.width,
                                        axBlitStructArray.outputRect.height
                                        ));
        }
    }
    AX_DEBUG_LEVEL_0(("RenderLastFrame er_code[%d] \n", er_code));
    return er_code;
}


/*****************************************************************************************
*  Function Name : updateAnimationCounter
*  Description   : Updates the animation direction and counter of animation.
*  Parameters    : _in_out_ AX_ANIMATION_INT_CFG  *curAniCfg
*  Returns       : returns appropriate error code AX_BAD_PARAM/AX_OK
*****************************************************************************************/
static AX_ERROR_CODE updateAnimationCounter(_in_out_ AX_ANIMATION_INT_CFG  *curAniCfg)
{
	AX_ERROR_CODE er_code = AX_OK;

	if(curAniCfg == NULL)
	{
		return AX_BAD_PARAM;
	}
	if((curAniCfg->animationState != AX_OBJECT_PAUSED)  && (curAniCfg->animationState != AX_OBJECT_STOPPED))
	{
		curAniCfg->nCounter = curAniCfg->nCounter + curAniCfg->counterDirection;
		if(IS_ANIMATION_CYCLE_COMPLETED(curAniCfg) == AX_FALSE)		
		{
			switch(curAniCfg->configuration.animationLoopPlay)
			{
				case AX_NO_LOOP_PLAY:			
					curAniCfg->nCounter = curAniCfg->max_refresh_cycles - 1;
					curAniCfg->configuration.loopCount = 0;
				break;
				case AX_LOOP_PLAY_TO_AND_FRO:
            	{
					if(curAniCfg->nCounter >= curAniCfg->max_refresh_cycles)
					{
						curAniCfg->counterDirection = DIRECTION_NEGATIVE;
						/*In reverse loop play, last/nth frame should not be rendered twice */
						curAniCfg->nCounter = (curAniCfg->max_refresh_cycles - 1) + curAniCfg->counterDirection;
					}
					else
					{
						curAniCfg->counterDirection = DIRECTION_POSITIVE;		
						/*In reverse loop play, first frame should not be rendered twice */	
						curAniCfg->nCounter = 0  + curAniCfg->counterDirection;
						if(curAniCfg->isLoopInfinite == AX_FALSE)
						{
							curAniCfg->configuration.loopCount--;/*one loop completed AX_REVERSE_LOOP_PLAY*/
							if(curAniCfg->configuration.loopCount == 0)
							{
								curAniCfg->nCounter  = 0; /*First frame should be shown, when the animation is stopped/completed and if last frame needs to be shown*/
							}															
						}														
					}
				}
				break;
				case AX_LOOP_PLAY_FORWARD:		
				{
					/*Reached to last frame of animation object*/
					curAniCfg->nCounter = 0;
					if(curAniCfg->isLoopInfinite == AX_FALSE)
					{
						curAniCfg->configuration.loopCount--;/*one loop completed AX_LOOP_PLAY_FORWARD*/
						if(curAniCfg->configuration.loopCount == 0)
						{
							curAniCfg->nCounter = curAniCfg->max_refresh_cycles - 1;
						}
					}														
					break;
				}    
				default:	er_code = AX_BAD_PARAM;
			}
		}
	}
	return er_code;
}
/*****************************************************************************************
*  Function Name : isRenderingRequired
*  Description   : Decides whether to process the animation configuration for rendering or not and for Non shared Buffer model sets  LastFrameCleared flag also if required.
*  Parameters    : _in_ AX_ANIMATION_INT_CFG  *curAniCfg, _out_ AX_BOOL *renderFrame
*  Returns       : returns appropriate error code AX_BAD_PARAM/AX_OK
*****************************************************************************************/
static AX_ERROR_CODE isRenderingRequired(_in_ AX_CLIENT_ID clientId, _in_ AX_ANIMATION_INT_CFG  *curAniCfg, _out_ AX_BOOL *renderFrame)
{
    AX_ERROR_CODE er_code = AX_BAD_PARAM;
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_DEBUG_LEVEL_3(("axcore.c : isRenderingRequired: curAniCfg [%x]  renderFrame[%x] \n",curAniCfg,renderFrame));
    if((curAniCfg != NULL) && (renderFrame != NULL))
    {
        *renderFrame = AX_FALSE;
        er_code = AX_OK;
        AXSys_GetClientContextInfo(clientId, &axClientContext);
        AX_DEBUG_LEVEL_3(("axcore.c : isRenderingRequired: isSharedBufferSupported  [%d] isAnimationRunning -[%d] isRetainLastFrame -[%d]  slotAvailability is [%d],animationState -[%d],animationRetainRequired -[%d],isLastFrameCleared -[%d] \n",
        axClientContext->axClient.isSharedBufferSupport, IS_ANIMATION_RUNNING(curAniCfg), IS_RETAIN_LASTFRAME(curAniCfg), curAniCfg->slotAvailability,
        curAniCfg->animationState, curAniCfg->configuration.animationRetain, curAniCfg->isLastFrameCleared));
        if(axClientContext->axClient.isSharedBufferSupport == AX_TRUE)
        {
            if(IS_ANIMATION_RUNNING(curAniCfg))
            {
                *renderFrame = AX_TRUE;
            }
        }
        else if(IS_ANIMATION_RUNNING(curAniCfg) || IS_RETAIN_LASTFRAME(curAniCfg))
        {
            *renderFrame = AX_TRUE;
        }
        else if ((curAniCfg->slotAvailability == AX_USED) && (curAniCfg->animationState == AX_OBJECT_STOPPED) 
        && (curAniCfg->configuration.animationRetain == AX_FALSE) && (curAniCfg->isLastFrameCleared ==  AX_FALSE))
        {
            curAniCfg->isLastFrameCleared = AX_TRUE;
        }
    }
    AX_DEBUG_LEVEL_3(("axcore.c : isRenderingRequired :status - [%X] renderFrame -[%d]\n",er_code,*renderFrame));
    return er_code;
}

/*****************************************************************************************
*  Function Name : clearDirtyAnimationPlane
*  Description   : in Non-Shared surface mode, clears all previous frames with unioned dirty rectangle.
*  Parameters    : _in_ AX_ANIMATION_INT_CFG  *curAniCfg
*  Returns       : returns appropriate error code AX_BAD_PARAM/AX_OK
*****************************************************************************************/
static AX_ERROR_CODE clearDirtyAnimationPlane(_in_ AX_CLIENT_ID clientId)
{
    AX_ERROR_CODE er_code = AX_BAD_PARAM;
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_CLIENT_CONTEXT *axClientContext = NULL;

    er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
    if(er_code != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("axcore.c:clearDirtyAnimationPlane: status - [%X] clientId [%d] is not valid \n", er_code, clientId));
        return er_code;
    }
    if((axClientContext->axClient.isSharedBufferSupport == AX_FALSE) && (axClientContext->axClient.isClearAniBufRequired == AX_TRUE))
    {
        axBlitStructArray.dstArea = axClientContext->axClient.animBuffer;
        axBlitStructArray.clipRect = axClientContext->axClient.animBuffer.inputRect;
        axBlitStructArray.outputRect = axClientContext->ax_cfg.dirtyRect;
        axBlitStructArray.color = AX_TRANSPARENT_COLOUR;
        axBlitStructArray.blitMode = AX_BLIT_MODE_FILL_AREA;
        axBlitStructArray.blendMode = AX_BLEND_MODE_SRC_OVER;
        axBlitStructArray.globalAlpha = AX_ALPHA_MAX;
        if ((axClientContext->axClient.isClearAniBufRequired == AX_TRUE) && (axClientContext->ax_cfg.dirtyRect.width > 0)
            && (axClientContext->ax_cfg.dirtyRect.height > 0))
        {
            er_code = AXHost_RenderImageList( axBlitStructArray, 1 );
            if(er_code!=AX_OK)
            {
                AX_DEBUG_LEVEL_0(("axcore.c:  Clear AnimPlane clientId[%d], Area x[%d] y[%d] w[%d] h[%d] \n",
                                        clientId,
                                        axClientContext->ax_cfg.dirtyRect.x,
                                        axClientContext->ax_cfg.dirtyRect.y,
                                        axClientContext->ax_cfg.dirtyRect.width,
                                        axClientContext->ax_cfg.dirtyRect.height));
            }
        }
    }
    return er_code;
}
/*****************************************************************************************
*  Function Name : clearPreviousFrameArea
*  Description   : in Shared surface mode, clears the animation area for
*                  the given animation configuration's currentOutRect dimension.
*                  this is done considering performance.
*  Parameters    :_in_ AX_ANIMATION_INT_CFG  *curAniCfg
*  Returns       : returns appropriate error code AX_BAD_PARAM/AX_OK
*****************************************************************************************/
static AX_ERROR_CODE clearPreviousFrameArea(_in_ AX_CLIENT_ID clientId, AX_ANIMATION_INT_CFG *curAniCfg)
{
   AX_ERROR_CODE er_code = AX_BAD_PARAM;
   AX_CLIENT_CONTEXT *axClientContext = NULL;
   if(curAniCfg != NULL)
   {
        er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(er_code != AX_OK)
        {
            AX_DEBUG_LEVEL_0(("axcore.c:clearPreviousFrameArea: status - [%X] clientId [%d] is not valid \n", er_code, clientId));
            return er_code;
        }
        if((axClientContext->axClient.isSharedBufferSupport == AX_TRUE) && (axClientContext->axClient.isClearAniBufRequired == AX_TRUE))
        {
            if((curAniCfg->animationState == AX_OBJECT_STARTED))
            {
                er_code = clearAnimation(clientId, curAniCfg);
                AXSys_UpdateDirtyRect (clientId, &(curAniCfg->previousOutRect));
            }
            else if(curAniCfg->animationState == AX_OBJECT_STOPPED)
            {
                if(curAniCfg->isLastFrameCleared == AX_FALSE)
                {
                    if(curAniCfg->configuration.animationRetain == AX_FALSE)
                    {
                        curAniCfg->isLastFrameCleared = AX_TRUE;
                        er_code = clearAnimation(clientId, curAniCfg);
                        AXSys_UpdateDirtyRect (clientId, &(curAniCfg->previousOutRect));
                    }
                }
            }
        }
   }
   return er_code;
}
/*****************************************************************************************
*  Function Name : clearAnimation
*  Description   : clears the animation area for the given animation configuration's currentOutRect dimension.
*  Parameters    : _in_ AX_ANIMATION_INT_CFG  *curAniCfg
*  Returns       : returns appropriate error code AX_BAD_PARAM/AX_OK
*****************************************************************************************/
static AX_ERROR_CODE clearAnimation(_in_ AX_CLIENT_ID clientId, AX_ANIMATION_INT_CFG *curAniCfg)
{
   AX_ERROR_CODE er_code = AX_BAD_PARAM;
   AX_BLIT_STRUCT axBlitStructArray = {{0}};
   AX_CLIENT_CONTEXT *axClientContext = NULL;
   AX_BOOL areIntersected = AX_FALSE;
   if(curAniCfg != NULL)
    {
        er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(er_code != AX_OK)
        {
            AX_DEBUG_LEVEL_0(("axcore.c:clearAnimation: status - [%X] clientId [%d] is not valid \n", er_code, clientId));
            return er_code;
        }
        axBlitStructArray.dstArea = axClientContext->axClient.animBuffer;
        axBlitStructArray.clipRect = axClientContext->axClient.animBuffer.inputRect;
        axBlitStructArray.outputRect = curAniCfg->previousOutRect;
        er_code = AXUtil_GetIntersectionRectangle(axBlitStructArray.outputRect, axBlitStructArray.clipRect, &(axBlitStructArray.outputRect), &areIntersected);
        if((er_code == AX_OK) && (areIntersected == AX_TRUE))
        {
            axBlitStructArray.color = AX_TRANSPARENT_COLOUR;
            axBlitStructArray.blitMode = AX_BLIT_MODE_FILL_AREA;
            axBlitStructArray.blendMode = AX_BLEND_MODE_SRC_OVER;
            axBlitStructArray.globalAlpha = AX_ALPHA_MAX;
            er_code = AXHost_RenderImageList(axBlitStructArray, 1);
            AX_DEBUG_LEVEL_0(("axcore.c: clientId[%d] tag[%d] Clear AnimPlane Area x[%d] y[%d] w[%d] h[%d] \n",
                               clientId,
                               curAniCfg->tag,
                               curAniCfg->previousOutRect.x,
                               curAniCfg->previousOutRect.y,
                               curAniCfg->previousOutRect.width,
                               curAniCfg->previousOutRect.height));
        }
    }
   return er_code;
}

/* Adjust the clip values */
static void trimClipValues(AX_CLIENT_ID clientId,  AX_RECT *axRect)
{
    AX_CLIENT_CONTEXT *axClientContext = NULL;
    AX_ERROR_CODE er_code = AX_BAD_PARAM;

    if(axRect != NULL)
    {
        er_code = AXSys_GetClientContextInfo(clientId, &axClientContext);
        if(er_code == AX_OK)
        {
            if((axRect->x + axRect->width) > axClientContext->axClient.animBuffer.bitmapWidth)
            {
                axRect->width = axClientContext->axClient.animBuffer.bitmapWidth - axRect->x;
            }

            if((axRect->y + axRect->height) > axClientContext->axClient.animBuffer.bitmapHeight)
            {
                axRect->height = axClientContext->axClient.animBuffer.bitmapHeight - axRect->y;
            }

            if(axRect->x < 0 )
            {
                /* correct the width accordingly */
                axRect->width = axRect->width + axRect->x;
                axRect->x = 0;
            }

            if(axRect->y < 0 )
            {
                /* correct the height accordingly */
                axRect->height = axRect->height + axRect->y;
                axRect->y = 0;
            }
        }
        else
        {
            AX_DEBUG_LEVEL_0(("axcore.c:trimClipValues: status - [%X] clientId [%d] is not valid \n", er_code, clientId));
        }
    }
    else
    {
        AX_DEBUG_LEVEL_0(("axcore.c:trimClipValues: status - [%X] axRect is not valid \n", er_code));
    }
}
/*****************************************************************************************
*  Function Name : ClipAnimation
*  Description      : API to compute the current clip area
*  Parameters    :    _in_  AX_ANIMATION_INT_CFG *aniObj
*                     _out_ AX_RECT *currentClipRect
*  Returns       : returns appropriate error code
*****************************************************************************************/
static AX_ERROR_CODE ClipAnimation(AX_CLIENT_ID clientId, _in_ AX_ANIMATION_INT_CFG *aniObj, _out_ AX_RECT *currentClipRect)
{
    AX_ERROR_CODE er_code = AX_BAD_PARAM;

    if((aniObj != NULL) && (currentClipRect != NULL))
    {
        if((aniObj->nCounter >= 0) && (aniObj->nCounter < aniObj->max_refresh_cycles))
        {
            AX_RECT startArea = {0};
            AX_RECT endArea = {0};
            er_code = AX_OK;
            startArea = aniObj->configuration.typeOfAnimation.clipAnimation.startArea;
            endArea = aniObj->configuration.typeOfAnimation.clipAnimation.endArea;

            if(aniObj->nCounter == aniObj->max_refresh_cycles - 1)
            {
                *currentClipRect = endArea;
            }
            else
            {
                AX_RECT offsetClipRect = {0};
                AX_RECT clipRectRange = {0};

                clipRectRange.x = (endArea.x - startArea.x);
                clipRectRange.y = (endArea.y - startArea.y);
                clipRectRange.width = (endArea.width - startArea.width);
                clipRectRange.height = (endArea.height - startArea.height);
                animationEasingEffect(aniObj, &aniObj->subAnimObj.clipAnimation.progress, MAX_PROGRESS, &aniObj->subAnimObj.clipAnimation.prevDistEffect);
                offsetClipRect.x = ((aniObj->subAnimObj.clipAnimation.progress/SCALE_FACTOR) * clipRectRange.x) / MAX_PROGRESS;
                offsetClipRect.y = ((aniObj->subAnimObj.clipAnimation.progress/SCALE_FACTOR) * clipRectRange.y) / MAX_PROGRESS;
                offsetClipRect.width= ((aniObj->subAnimObj.clipAnimation.progress/SCALE_FACTOR) * clipRectRange.width) / MAX_PROGRESS;
                offsetClipRect.height = ((aniObj->subAnimObj.clipAnimation.progress/SCALE_FACTOR) * clipRectRange.height) / MAX_PROGRESS;

                currentClipRect->x = startArea.x + offsetClipRect.x;
                currentClipRect->y = startArea.y + offsetClipRect.y;
                currentClipRect->width = startArea.width + offsetClipRect.width;
                currentClipRect->height = startArea.height + offsetClipRect.height;
            }
            trimClipValues(clientId, currentClipRect);
        }
        AX_DEBUG_LEVEL_3(("axcore.c: *****************ClipAnimation 1 ******************  clientId[%d] tag[%d] counter[%d]  CurrentClipRect x[%d] y[%d] w[%d] h[%d] \n",
                                clientId,
                                aniObj->tag,
                                aniObj->nCounter,
                                currentClipRect->x,
                                currentClipRect->y,
                                currentClipRect->width,
                                currentClipRect->height));
   }
   return er_code;
}

/*****************************************************************************************
*  Function Name : renderAnimationFrame
*  Description   :
*  Parameters    :    _in_ AX_CONFIG *ax_cfg
*                     _in_ AX_ANIMATION_INT_CFG *aniObj
*                     _in_ AX_UINT32 animtionTag
*  Returns       : returns appropriate error code
*****************************************************************************************/
static AX_ERROR_CODE renderAnimationFrame(_in_ AX_UINT8 clientTag, _in_ AX_UINT32 animationTag)
{
    AX_BLIT_STRUCT axBlitStructArray = {{0}};
    AX_ANIMATION_INT_CFG *curAniCfg=NULL;
    AX_ERROR_CODE er_code = AX_BAD_PARAM;
    AX_ANIMATION_OBJECT *aniObj = NULL;
    AX_CLIENT_CONTEXT  *axCCxt = {0};
    AX_BOOL IsClippedAreaVisible = AX_FALSE;

    er_code = AXSys_GetClientContextInfo(clientTag,&axCCxt);
    if(er_code != AX_OK)
    {
        AX_DEBUG_LEVEL_0(("axcore.c:renderAnimationFrame: status - [%X] clientId [%d] is not valid \n", er_code, clientTag));
        return er_code;
    }
    aniObj = axCCxt->ax_cfg.aniObj;
    curAniCfg = &(aniObj[animationTag].orgObj);
    memset((void *) &axBlitStructArray, 0, sizeof(axBlitStructArray));
    axBlitStructArray.srcArea1          = curAniCfg->currentSrc;
    axBlitStructArray.dstArea           = axCCxt->axClient.animBuffer;
    axBlitStructArray.clipRect          = curAniCfg->currentClipRect;
    axBlitStructArray.outputRect        = curAniCfg->currentOutRect;
    axBlitStructArray.blendMode         = AX_BLEND_MODE_SRC_OVER;
    axBlitStructArray.globalAlpha       = curAniCfg->currentAlpha;
    AX_DEBUG_LEVEL_ERROR(("axcore.c:  <<<<<1>>>>clientId[%d] animBuffer.userData[0x%x]\n",clientTag, axCCxt->axClient.animBuffer.userData));

   er_code = applyClipOnSourceAndDestination(axBlitStructArray.clipRect , &(axBlitStructArray.srcArea1.inputRect), &(axBlitStructArray.outputRect), &IsClippedAreaVisible);
   if((er_code == AX_OK) && (IsClippedAreaVisible == AX_TRUE))
    {
        if((curAniCfg->configuration.animationType & AX_ANIMATION_TYPE_RECTANGLE) != AX_ANIMATION_TYPE_RECTANGLE)
        {
            axBlitStructArray.blitMode          = AX_BLIT_MODE_RESIZE_BLEND_AREA;
        }
        else
        {
            axBlitStructArray.color             = curAniCfg->subAnimObj.rectangleAnimation.curFillColor;
            axBlitStructArray.blitMode          = AX_BLIT_MODE_FILL_AREA;
        }

        AX_DEBUG_LEVEL_3((" <<1>> " RENDER_DBG_ARGUMENTS));

        er_code = AXHost_RenderImageList(axBlitStructArray, 1);
        AX_DEBUG_LEVEL_2(("renderAnimationFrame(): funptr alpha[%d] er_code[%d] \n", axBlitStructArray.globalAlpha, er_code));
        if(er_code!=AX_OK)
        {
            AX_DEBUG_LEVEL_0((" <<2>> " RENDER_DBG_ARGUMENTS));
        }
    }
    return er_code;
}
/*****************************************************************************************
*  Function Name : applyClipOnSourceAndDestination
*  Description : this function updates source and destination areas properly depending on clip area.
*  Parameters    :    _in_ AX_RECT clipRect,
*                           _in_out_ AX_RECT *srcRect,
*                           _in_out_ AX_RECT *destRect 
*                           _out_ AX_BOOL *IsClippedAreaVisible - indicates whether the clip is applied or not.
*  Returns       : returns appropriate error code AX_OK/AX_BAD_PARAM
*****************************************************************************************/
static AX_ERROR_CODE  applyClipOnSourceAndDestination(_in_ AX_RECT clipRect, _in_out_ AX_RECT *srcRect, _in_out_ AX_RECT *destRect, _out_ AX_BOOL *IsClippedAreaVisible)
{
    AX_ERROR_CODE er_code = AX_OK;
    AX_RECT currentDest = {0};
    AX_BOOL areIntersected = AX_FALSE;

	if(destRect == NULL)
	{   
            *IsClippedAreaVisible = AX_FALSE;       	
            return AX_BAD_PARAM;
	}
	/* Intersected area of clip area and destnation area is visible and that is current destination area */
	er_code = AXUtil_GetIntersectionRectangle(*destRect, clipRect, &currentDest, &areIntersected); 
      	/* ****************************************************************************** */
      if((er_code == AX_OK) && (srcRect != NULL))             /* Fill operation don't need to have a source. Ex: Rectangle Animtion */           
      {
            /* Calculate/update proper source area depending on the current/intersected destination area */
            if(areIntersected == AX_TRUE)
            {
                srcRect->x += (srcRect->width  * ( currentDest.x - destRect->x) / destRect->width);
                srcRect->y += (srcRect->height * (currentDest.y - destRect->y) / destRect->height);
                srcRect->width = (srcRect->width * currentDest.width )/ (destRect->width);
                srcRect->height = (srcRect->height * currentDest.height) / (destRect->height);
             }
            else
            {
                memset(srcRect, 0 , sizeof(*srcRect));
            }
            /* *************************************************************************** */
       }
        /* dest area becomes clipped destination area  */
        *destRect = currentDest;
        /* ****************************************** */
        *IsClippedAreaVisible = areIntersected;        
	return er_code;
}





