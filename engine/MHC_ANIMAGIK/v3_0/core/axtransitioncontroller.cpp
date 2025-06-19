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
*  File Name        :	AXTransitionController.cpp
*  Description		:	Interface to define macros for logging
*  Author		    :	Isha Dave
*
**************************************************************************************/
#include "axtype.h"
#include "axbase.hpp"
#include "axcompositetype.hpp"
#include "axrect.hpp"
#include "axinterpolator.hpp"
#include "nativeanimobject.hpp"
#include "axinterpolator.hpp"
#include "axclient.hpp"
#include "aximage.hpp"
#include "dynamicarray.hpp"
#include "axeffectcontroller.hpp"
#include "axabstractanimation.hpp"
#include "axparallelanimation.hpp"
#include "axanimatorstate.hpp"
#include "axtransitioncontroller.hpp"
#include "axanimator.hpp"
#include "axeffectlist.hpp"
#include "axanimationconfiguration.hpp"
#include "axabstractanimation.hpp"
#include "axbasicanimation.hpp"
#include "axutil.hpp"
#include "axsys.hpp"
#include "axlogger.hpp"


void AXTransitionController::updateStart()
{
    startTime = AXSys::pfOSTime();
    endTime = duration + startTime - 1; /*get in ticks the time taken from animobj*/
    currentTimeProgression = 0;
    timeElapsed = 0;

    DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d \n", timeElapsed, currentTimeProgression));
    return;
}

void AXTransitionController::updateCruise()
{
    if(duration)
        currentTimeProgression = interpolator.interpolate(duration, AX_ANIMATION_SPEED_CONTROL_TYPE_LINEAR, timeElapsed);

    DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d \n", timeElapsed, currentTimeProgression));
    return;
}

void AXTransitionController::updateEnd()
{
    currentTimeProgression = endTime - startTime + 1;
    timeElapsed = endTime - startTime;

    DBG((CVR_FRQ, MOD_EFFECT, "timeElapsed-%d, currentTimeProgression-%d\n", timeElapsed, currentTimeProgression));
    return;
}

AX_UINT32 AXTransitionController::getCurrentProgressionTime(AXAnimator*animObj)
{
    AX_BOOL er_code = AX_TRUE;
    AX_UINT32 timeLeft = 0;

    //PDdbg_msg("Time Elapsed 1: %d\n", timeElapsed );

    if(timeElapsed == 0)
    {
        updateStart();
        timeElapsed++;
    }
    else
    {
        timeElapsed = AXSys::pfOSTime() - startTime;
        //PDdbg_msg("Time Elapsed2: %d\n", timeElapsed );

        if ((endTime - startTime) > timeElapsed) /* this is if the timeElapsed is more than duration*/
            timeLeft = (endTime - startTime) - timeElapsed;

        //PDdbg_msg("timeLeft : %d\n", timeLeft);

        if (timeLeft == 0) /*this is the end of  one way and updating value for reverse way */
        {
            updateEnd();
            animObj->setAnimTransitionEnd();
        }
        else /*this is running one way*/
        {
            updateCruise();
        }
    }

    //PDdbg_msg("currentT-%d\n", (currentTimeProgression * DURATION_IN_TICKS));
    DBG((CVR_API, MOD_EFFECT, "currentT-%d\n", (currentTimeProgression)));
    return (currentTimeProgression);//return in ms as duration
}

AXTransitionController::AXTransitionController()
{
    endTime = startTime = 0;
    timeElapsed = 0;
    currentTimeProgression = 0;
}

AXTransitionController::~AXTransitionController()
{

}

void AXTransitionController::setDuration(AX_UINT32 duration)
{
    endTime = startTime = 0;
    timeElapsed = 0;
    currentTimeProgression = 0;
    duration = duration * 10;
}
