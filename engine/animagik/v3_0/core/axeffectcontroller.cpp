/* ***********************************************************************************
*  Copyright (c) 2012  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
***************************************************************************************
*
*  Task/Module Name	:	Animagik
*  File Name        :	AXEffectController.cpp
*  Description		:	Interface to define macros for logging
*  Author		    :	Isha Dave
*
**************************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axinterpolator.hpp"
#include "axrect.hpp"
#include "nativeanimobject.hpp"
#include "aximage.hpp"
#include "dynamicarray.hpp"
#include "axeffectcontroller.hpp"
#include "axtransitioncontroller.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axutil.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"


void AXEffectController::doReverse(AX_UINT32 pOSTime, AXBasicAnimation *animObj)
{
	AX_INT32 loopCount, currentLoopCount;
	
	// 1. Update start time and end time
	timeElapsed = pOSTime - this->startTime + timeElapsedAtPause;//find the actual time elapsed
	timeElapsed = (timeElapsed > duration) ? duration : timeElapsed;//perform error correction, incase elapsed is more than animation duration. Happens during the STOP state.
	timeElapsed = duration - timeElapsed;//Inverse timeElapsed to reverse the progression
	this->timeElapsedAtPause = 0;//there is no pause in inversed elapsed time
	startTime = pOSTime - timeElapsed ;	//update the start time with new elapsed time
	endTime = duration + startTime - 1; //update end accordingly	
	// 2. Update loop count
	/* get the loopcount from the configuration */
	if (animObj->getAnimationConfig().loopPlayMode == AX_NO_LOOP_PLAY)
		loopCount = 0;
	else if (animObj->getAnimationConfig().loopPlayMode == AX_LOOP_PLAY_TO_AND_FRO)
		loopCount = (2 * animObj->getAnimationConfig().loopCount); // for to-and-fro it should be double
	else  
		loopCount = animObj->getAnimationConfig().loopCount;
	
	/* get the current loop count of the animation*/
	currentLoopCount = this->loopCount;
	if((loopCount - currentLoopCount) == loopCount) // when the animation is stopped
	{
		currentLoopCount = loopCount;
	}
	else
	{
		currentLoopCount = loopCount - currentLoopCount + 1;
	}
	this->loopCount = currentLoopCount;
	// 3. Update Animation direction
	this->loopDirection = (this->loopDirection == AX_FORWARD)? AX_REVERSE : AX_FORWARD;
    DBG((CVR_FRQ, MOD_EFFECT, "Elapsed:%d CurProgression:%d StartTime:%d EndTime:%d\n", timeElapsed, currentTimeProgression, startTime, endTime));
    return;
}

void AXEffectController::updateStart(AX_UINT32 pOSTime, AXBasicAnimation *animObj)
{
	this->startTime = pOSTime;
	this->endTime = this->duration + this->startTime - 1; /*get in ticks the time taken from animobj*/
	this->currentTimeProgression = 0;
	this->timeElapsed = 0;
	this->timeElapsedAtPause = 0;
    
	if (animObj->getAnimationConfig().loopPlayMode == AX_LOOP_PLAY_TO_AND_FRO)
	{
        if (((this->loopCount) && (this->loopCount < (2 * animObj->getAnimationConfig().loopCount))) || animObj->isLoopInfinite) // for to-and-fro loopcount should be double of the set
		{
			this->currentTimeProgression = this->previousTimeProgression;
			this->startTime = this->startTime  + (2 * this->timeBeforeEnd);	/* 0------10-----0 and not 0------1010----0 not required pls check with reviewers*/
		}
	}
	DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d \n", this->timeElapsed, this->currentTimeProgression));
	return;
}

void AXEffectController::updateCruise(AX_UINT32 pOSTime, AXBasicAnimation *animObj)
{
	this->previousTimeProgression = this->currentTimeProgression;
	this->previousTimeElapsed = this->timeElapsed;
    
    if(duration)
	    this->currentTimeProgression = this->interpolator.interpolate(this->duration, animObj->getAnimationConfig().progressionType, this->timeElapsed);

	if (this->loopDirection == AX_REVERSE)
	{
		this->currentTimeProgression = this->duration - this->currentTimeProgression;
	}

	DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d \n", this->timeElapsed, this->currentTimeProgression));
	return;
}

void AXEffectController::updateEnd(AXBasicAnimation *animObj)
{
    this->previousTimeProgression = this->currentTimeProgression;
    this->previousTimeElapsed = this->timeElapsed;
    this->currentTimeProgression = this->duration;
    this->timeElapsed = this->duration;
    
    if (this->loopDirection == AX_REVERSE)
    {
        this->currentTimeProgression = this->duration - this->currentTimeProgression;
    }

    DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d\n", this->timeElapsed, this->currentTimeProgression));
    return;
}

void AXEffectController::updatePause(AX_UINT32 pOSTime)
{
    if ((this->previousTimeElapsed == this->timeElapsed) && (this->timeElapsed != 0))
	{
        this->timeElapsed = pOSTime - this->startTime;
		this->timeElapsedAtPause = this->timeElapsed + this->timeElapsedAtPause;
	}
	/*do not update elapse time because it is pause and u need to return current time without calculating*/
	DBG((CVR_FRQ, MOD_EFFECT, " timeElapsed-%d, currentTimeProgression-%d \n",  this->timeElapsed, this->currentTimeProgression));
	return;
}

void AXEffectController::updateResume(AX_UINT32 pOSTime, AXBasicAnimation *animObj)
{
    this->startTime = pOSTime;
    this->endTime = this->startTime + this->duration - 1;
    this->currentTimeProgression = this->currentTimeProgression  + (this->currentTimeProgression - this->previousTimeProgression);	//this is to 0--2(pause)resume should be from 3
    //this->startTime = this->startTime + this->timeElapsed + (this->timeElapsed - this->previousTimeElapsed);
    if(currentTimeProgression > duration)
    {
        currentTimeProgression = duration;
    }

    DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d\n", this->timeElapsed, this->currentTimeProgression));
    return;
}

void AXEffectController::setLooping(AXBasicAnimation *animObj)
{
    AX_UINT32 tempTime = 0;
    AX_UINT8 loopCount = 0;

    /*Loop is not set to infinite*/
    if(animObj->isLoopInfinite != AX_TRUE)
    {
        if (this->loopCount)
        {
            this->loopCount--; /*First decrement because setlooping is called at end*/
        }    

        if (this->loopCount)
        {
            this->startTime = 0;
            
            if (animObj->getAnimationConfig().loopPlayMode == AX_LOOP_PLAY_TO_AND_FRO)
            {
                this->loopDirection = (this->loopDirection == AX_FORWARD)? AX_REVERSE : AX_FORWARD;
            }
        }
        else
        {
            animObj->setAnimEnd();
        }
        
        DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d\n", this->timeElapsed, this->currentTimeProgression));

    }
    else /*Loop is set to infinite*/
    {
        this->startTime = 0;
        if (animObj->getAnimationConfig().loopPlayMode == AX_LOOP_PLAY_TO_AND_FRO)
        {
			this->loopDirection = (this->loopDirection == AX_FORWARD)? AX_REVERSE : AX_FORWARD;
        }
    }
    animObj->notifyLoopCompletion();
	this->resetInterpolatorParameters();
    return;
}

AX_UINT32 AXEffectController::getCurrentProgressionTime(AX_UINT32 pCurOSTime, AXBasicAnimation *animObj)
{
	AX_BOOL er_code = AX_TRUE;
    AX_UINT32 timeLeft = 0;
	AX_UINT8 hackObjState = 0;

	this->duration = animObj->getUpdatedDuration(); /*duration taken in ticks*/

	DBG((CVR_FRQ, MOD_EFFECT, "Animation:%d nativeState:%d\n", animObj->getState(), nativeState));

    //PDdbg_msg("CPT: State: %d\n", nativeState);
	switch(nativeState)
	{
		case ANIM_STATE_START:
			updateStart(pCurOSTime, animObj);
			if (animObj->getAnimationConfig().loopPlayMode == AX_NO_LOOP_PLAY)
				loopCount = 0;
			else if (animObj->getAnimationConfig().loopPlayMode == AX_LOOP_PLAY_TO_AND_FRO)
				loopCount = (2 * animObj->getAnimationConfig().loopCount); // for to-and-fro it should be double
			else  
    			loopCount = animObj->getAnimationConfig().loopCount;
    			
            this->loopDirection = AX_FORWARD; // default direction is forward(i.e animation happens from start cfg to end cfg)
            nativeState = ANIM_STATE_RUNNING; /*change the state to running*/
			break;

		case ANIM_STATE_RUNNING:
            this->timeElapsed = pCurOSTime + this->timeElapsedAtPause  - this->startTime; // if resume then add the paused time to get the correct time

			if (this->startTime == 0) /*This is for internal looping in case of to and fro*/
			{
                updateStart(pCurOSTime, animObj);
                updateCruise(pCurOSTime, animObj);
				return (this->currentTimeProgression);
			}

			if ((this->endTime - this->startTime) > this->timeElapsed) /* this is if the this->timeElapsed is more than duration*/
				timeLeft = (this->endTime - this->startTime) - this->timeElapsed;
			else
			{
				this->timeBeforeEnd = timeLeft;
				timeLeft = 0;
			}

            //PDdbg_msg("ANIM_STATE_RUNNING Tag[%d] timeElapsed[%d] endTime[%x] startTime[%x] timeLeft[%d]\n", animObj->getUserTag(), timeElapsed, endTime, startTime, timeLeft);
            DBG((CVR_FRQ, MOD_EFFECT,"ANIM_STATE_RUNNING Tag[%d] timeElapsed[%d] endTime[%x] startTime[%x] timeLeft[%d]\n", animObj->getUserTag(), timeElapsed, endTime, startTime, timeLeft));

			if (timeLeft == 0) /*this is the end of  one way and updating value for reverse way */
			{
				updateEnd(animObj);
				setLooping(animObj);
			}
			else /*this is running one way*/
			{
                updateCruise(pCurOSTime, animObj);
			}
			break;

		case ANIM_STATE_STOPPED:
			updateEnd(animObj);/* stop of animation */
			break;

		case ANIM_STATE_PAUSED:
			updatePause(pCurOSTime); /* pause of animation do nothing*/
			break;

		case ANIM_STATE_RESUME:
			updateResume(pCurOSTime, animObj);
			this->nativeState = ANIM_STATE_RUNNING; /*change the state to running*/
			break;

        case ANIM_STATE_REVERSE:
        {
            AX_UINT32 nextProgressionTime = this->currentTimeProgression - this->previousTimeProgression;

			/* update the startTime, animation direction, and loopcount*/
			doReverse(pCurOSTime, animObj);

			
            nativeState = ANIM_STATE_RUNNING; /*change the state to running*/

            /*Set the duration as the elapsed for reverse*/
            if(duration)
                this->currentTimeProgression = this->interpolator.interpolate(this->duration, animObj->getAnimationConfig().progressionType, timeElapsed);

            if (this->loopDirection == AX_REVERSE)
            {
                this->currentTimeProgression = this->duration - this->currentTimeProgression;
            }

            /*Computing the next possible progression time*/
            currentTimeProgression += nextProgressionTime;

            if(currentTimeProgression > duration)
            {
                currentTimeProgression = duration;
            }
        }
            break;
		default:
			er_code = AX_FALSE;
			break;
	}
	DBG((CVR_FRQ, MOD_EFFECT, "diff-%d\n",this->currentTimeProgression - this->previousTimeProgression));

    DBG((CVR_API, MOD_EFFECT, "Tag[%d] currentT %d\n", animObj->getUserTag(), this->currentTimeProgression));
	return (this->currentTimeProgression);//return in ms as duration
}

AXEffectController::AXEffectController(void)
{
	this->startTime = 0;
    this->endTime = 0;
    this->timeElapsed = 0;
    this->timeBeforeEnd = 0;
    this->currentTimeProgression = 0;
    this->previousTimeProgression = 0;
	this->previousTimeElapsed = 0;
	this->loopCount = 0;
    this->loopDirection = AX_FORWARD;
	this->interpolator.resetInterpolatorParameters();
    this->previousFlag = AX_FALSE;
    this->timeElapsedAtPause = 0;
    nativeState = ANIM_STATE_INVALID;
}

void AXEffectController::setState(AXNativeObjectState state)
{
    nativeState = state; // set the native object state
}

AXNativeObjectState AXEffectController::getState()
{
    return nativeState; // get the native object state
}


void AXEffectController::resetInterpolatorParameters()
{
	this->interpolator.resetInterpolatorParameters();
}

