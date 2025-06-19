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
*  File Name        :	AXEffectController.hpp
*  Description		:	Interface to get the current progression time for the time based animation effect
*  Author		    :	Isha Dave
*
***************************************************************************************
*
*  Last Modification
*  -------------------------------------------------------
*  $Revision: 05  $$Author:ishab     $$Date: 2012 Jan 14    $
*
***************************************************************************************/


#ifndef __AXEFFECTCONTROLLER_HPP__
#define __AXEFFECTCONTROLLER_HPP__

class AXBasicAnimation;
class AXInterpolator;

class AXEffectController : public AXBase
{
    public:
        AXEffectController(void);
        AX_UINT32 getCurrentProgressionTime(AX_UINT32 pCurOSTime, AXBasicAnimation *animObj);
        AX_UINT8 getDirection();
        void notifyAnimationEnd(AX_BOOL endFlag);
        void setState(AXNativeObjectState state);
        AXNativeObjectState getState();
		void resetInterpolatorParameters();

    private:
        void updateStart(AX_UINT32 pOSTime, AXBasicAnimation *animObj);
        void updateEnd(AXBasicAnimation *animObj);
        void updateCruise(AX_UINT32 pOSTime, AXBasicAnimation *animObj);
        void updateResume(AX_UINT32 pOSTime, AXBasicAnimation *animObj);
        void updatePause(AX_UINT32 pOSTime);
        void setLooping(AXBasicAnimation *animObj);
        void doReverse(AX_UINT32 pOSTime, AXBasicAnimation *animObj);

		AXInterpolator interpolator;
        AX_UINT32 startTime;
        AX_UINT32 endTime;
        AX_UINT32 previousTimeProgression;
        AX_UINT32 currentTimeProgression;
        AX_UINT32 timeElapsed;
		AX_UINT32 previousTimeElapsed;
        AX_UINT32 timeBeforeEnd;
		AX_UINT32 duration;
        AX_DIRECTION loopDirection;
        AX_INT32 loopCount;
        AX_UINT8 force;
        AX_BOOL previousFlag;
        AX_UINT32 timeElapsedAtPause;
        AXNativeObjectState nativeState;

};



#endif  //__AXEFFECTCONTROLLER_HPP__

